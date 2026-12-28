"""The game with the C sources and the edited resources: build/rom.gba, without reading the cartridge.

    python3 tools/game.py              put the C on build/base.gba (assembly and resources, see tools/assets.py)
    python3 tools/game.py --assembly   list the functions that still run in assembly, where editing the C has no effect

The C is compiled at 08800000. data/code/placement.csv tells how each original function gives way to it:
    jump    its first bytes jump to the C;
    place   the C fits in the original space and is copied there;
    relay   too small for a jump: a short branch to a relay stored in the old code of a replaced neighbor.
"""
import csv
import os
import re
import shutil
import subprocess
import sys
from bisect import bisect_right
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from struct import pack, pack_into, unpack_from

import assets

ROM, OUT = 0x08000000, 0x08800000
LIMIT = assets.CODE_C[1]
CODE = Path("data/code")
CROSS = os.environ.get("CROSS", "arm-none-eabi-")
# Same flags as the Makefile of the repository.
FLAGS = """-mcpu=arm7tdmi -mthumb -Os -ffreestanding -fno-strict-aliasing -fwrapv -fno-jump-tables
-ffunction-sections -fkeep-static-functions -fno-inline -fno-ipa-ra -fno-ipa-icf -fno-ipa-vrp -fno-ipa-cp
-fno-ipa-bit-cp -fno-ipa-pure-const -fno-ipa-modref -fno-ipa-sra -fno-delete-null-pointer-checks
-fno-tree-loop-distribute-patterns -Wno-builtin-declaration-mismatch""".split()


def read_csv(name):
    with open(CODE / name, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def tool(name, *args, **options):
    result = subprocess.run([CROSS + name, *map(str, args)], capture_output=True, text=True, **options)
    if result.returncode:
        sys.exit(result.stderr or f"{name} failed")
    return result.stdout


def by_ip(target):
    """Jump that keeps r0 to r3: bx pc, then in ARM ldr ip and bx ip. Needs an address that is a multiple of 4."""
    return bytes.fromhex("7847c046" "00c09fe5" "1cff2fe1") + pack("<I", target)


def by_r3(target):
    return bytes.fromhex("004b1847") + pack("<I", target)


def jump(a, target, wide):
    return (b"" if a % 4 == 0 else b"\xc0\x46") + (by_ip if wide else by_r3)(target)


def compile_sources(folder):
    """Bytes of the C linked at OUT, and {(file, function): (address, size)}."""
    build = Path("build/c")
    shutil.rmtree(build, ignore_errors=True)
    build.mkdir(parents=True)
    files = [(f, build / f"{f.parent.name}_{f.stem}.o") for f in sorted(folder.glob("*/*.c"))]
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        list(pool.map(lambda job: tool("gcc", *FLAGS, "-c", job[0], "-o", job[1]), files))
    library = tool("gcc", *FLAGS, "-print-libgcc-file-name").strip()
    far = {r["name"]: int(r["address"], 16) | 1 for r in read_csv("externs.csv")}
    addresses, blob = {}, bytearray()
    for source, o in files:                             # each file on its own: some internal names repeat
        base = OUT + len(blob)
        e, relay, binary = (o.with_suffix(s) for s in (".elf", ".relay", ".bin"))
        # Relays to functions of other files, by their original address. They keep r0 to r3.
        wanted = [n for n in tool("nm", "-u", o).split()[1::2] if n in far]
        stubs = "".join(f".globl {n}\n.balign 4\n.thumb_func\n{n}: bx pc\nnop\n.arm\nldr ip, 1f\nbx ip\n"
                        f"1: .word {far[n]:#x}\n.thumb\n" for n in wanted)
        tool("as", "-mcpu=arm7tdmi", "-mthumb", "-o", relay, input=".syntax unified\n.section .text\n" + stubs)
        tool("ld", f"-Ttext={base:#x}", "-e", f"{base:#x}", o, relay, library, "-o", e)
        tool("objcopy", "-O", "binary", e, binary)
        blob += binary.read_bytes()
        blob += bytes(-len(blob) % 16)
        for line in tool("nm", "-S", "--defined-only", e).splitlines():
            p = line.split()
            if len(p) == 4 and p[2] in "tT":
                addresses[f"{source.parent.name}/{source.name}", p[3]] = int(p[0], 16) & ~1, int(p[1], 16)
    return bytes(blob), addresses


def movable(blob, at, size, home):
    """True if this body does not depend on its address: no call, and its constants inside it with the same alignment."""
    for i in range(at, at + size, 2):
        h, = unpack_from("<H", blob, i)
        if h >> 11 in (0x1E, 0x1F) or h >> 12 == 13 and not at <= i + 4 + 2 * ((h & 255) - (h >> 7 & 1) * 256) < at + size:
            return False
        if h >> 11 in (9, 0x14) and ((at ^ home) & 3 or (i & ~3) + 4 + 4 * (h & 255) >= at + size):
            return False
    return True


def moved(moves, address):
    """New address, also from the middle of a resource."""
    i = bisect_right(moves, (address, 1 << 32)) - 1
    return address + moves[i][2] - moves[i][0] if i >= 0 and address < moves[i][0] + moves[i][1] else address


def sources():
    """Folder of the C. If resources moved, a copy whose addresses.h gives the new addresses."""
    with open("build/moved.csv", newline="", encoding="utf-8") as f:
        moves = sorted((int(m["old"], 16), int(m["place"]), int(m["new"], 16)) for m in csv.DictReader(f))
    if not moves:
        return Path("src")
    copy = Path("build/src")
    shutil.rmtree(copy, ignore_errors=True)
    shutil.copytree("src", copy)
    head = copy / "addresses.h"
    head.write_text(re.sub(r"0x(\w{8})\b", lambda m: f"0x{moved(moves, int(m[1], 16)):08x}",
                           head.read_text(encoding="utf-8")), encoding="utf-8")
    return copy


def place(base):
    """Bytes of the game: `base` with the C on it."""
    rom = bytearray(base)
    blob, addresses = compile_sources(sources())
    if OUT + len(blob) > ROM + LIMIT:
        sys.exit(f"the C takes {len(blob)} bytes, {ROM + LIMIT - OUT} at most")
    rom.extend(b"\xff" * (max(0x1000000, len(rom)) - len(rom)))
    methods, relays, left = Counter(), [], []
    for r in read_csv("placement.csv"):
        a, method = int(r["address"], 16) - ROM, r["method"]
        key = r["file"].removeprefix("src/"), r["name"]
        if key not in addresses:
            sys.exit(f"{r['file']}: function {r['name']} is missing")
        at, size = addresses[key]
        body = at - OUT
        if method in ("relay", "none") and size <= int(r["room"]) and movable(blob, body, size, a):
            method = "place"
            rom[a:a + size] = blob[body:body + size]
        elif method == "jump":
            code = jump(a, at | 1, int(r["wide"]))
            rom[a:a + len(code)] = code
        elif method == "relay":
            relays.append((a, int(r["relay"], 16) - ROM, at | 1))
        else:
            left.append(f"{r['file']} {r['name']}")
        methods[method] += 1
    for a, relay, target in relays:                     # after the jumps: relays live in the old code of a neighbor
        pack_into("<H", rom, a, 0xE000 | (relay - a - 4 >> 1) & 0x7FF)
        rom[relay:relay + 16] = by_ip(target)
    rom[OUT - ROM:OUT - ROM + len(blob)] = blob
    return bytes(rom), methods, len(blob), left


def main():
    rom, methods, size, left = place(Path("build/base.gba").read_bytes())
    methods.pop("none", None)
    known = {r["name"] for r in read_csv("placement.csv")}
    left += [f"{r['file']} {r['name']}" for r in read_csv("functions.csv") if r["name"] not in known]
    Path("build/assembly.txt").write_text("\n".join(sorted(left)) + "\n", encoding="utf-8")
    if "--assembly" in sys.argv:
        return print(*sorted(left), sep="\n")
    Path("build/rom.gba").write_bytes(rom)
    print(f"build/rom.gba: {sum(methods.values())} functions in C ({', '.join(f'{k} {v}' for k, v in methods.items())}), "
          f"{size} bytes; {len(left)} left in assembly, listed in build/assembly.txt")


if __name__ == "__main__":
    main()
