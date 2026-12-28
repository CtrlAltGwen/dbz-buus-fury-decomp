"""Game data: project files to build/data.bin, which the assembler includes instead of the cartridge.

    python3 tools/assets.py                      build build/data.bin and build/coverage.csv
    python3 tools/assets.py --finish ROM         fix the pointers to the resources that moved
    python3 tools/assets.py --extract [family]   read the cartridge, write the sources, then data/rest.txt

A family is a module `tools/<family>.py` with two functions:
    extract(rom)   writes its sources (assets/, data/) from the bytes of the cartridge;
    build()        returns [(address, bytes, name)] from these sources alone.
A piece that outgrows its place, or a new one (address taken from fresh()), is stored after the end of the game.
The ROM grows to 16 MB if needed. `--finish ROM` then fixes the pointers, once the code is assembled.
Whatever no family claims is written to data/rest.txt, one record per line: `address: words`, where a word is a
function, an address `@...`, a number, `0x...`, bytes `b:...` or a string. The text after `#` tells who uses the
record and is not read back. Each line keeps its length.
"""
import csv
import importlib
import re
import sys
from bisect import bisect_right
from collections import Counter
from itertools import count
from pathlib import Path
from struct import iter_unpack, pack_into

BASE, SIZE = 0x08000000, 0x800000
# Everything that is not code assembled from asm/: header, data, end of the cartridge.
CODE_C = 0x800000, 0x900000    # space reserved for the compiled C (tools/rom.py)
ZONES = ((0x4, 0xC0), (0x55000, 0x7B79A4), (0x7B89A8, SIZE))
FRESH = 0x0E400000          # temporary addresses: no word of the game falls in this range
FAMILIES = "maps", "sprites", "music", "texts", "images", "records", "behaviors"
REST = Path("data/rest.txt")


def functions():
    """Name of each known function, by address."""
    return {int(r["address"], 16): r["name"] for r in csv.DictReader(open("data/code/functions.csv"))}


def write_rest(chunks, rom, found):
    """data/rest.txt: one line per record, cut at each address the ROM uses, with its users."""
    names = functions()
    unique = Counter(names.values())
    heads, spans, closed = sorted(names), [(a + BASE, len(b), f"{f} {n}", (f, n)) for a, b, f, n in found], packed()
    starts = [p[0] for p in spans]
    inside = [(a, a + len(b)) for a, b in chunks]
    edges, users = [a for a, _ in inside], {}

    def owner(at):
        if at < BASE + ZONES[1][0]:
            return names[heads[max(bisect_right(heads, at) - 1, 0)]], False
        k = bisect_right(starts, at) - 1
        if k >= 0 and at < starts[k] + spans[k][1]:
            return spans[k][2], closed(*spans[k][3])
        return "", False
    for i, (v,) in enumerate(iter_unpack("<I", rom[:ZONES[1][1]])):
        k = bisect_right(edges, v) - 1
        if k >= 0 and v < inside[k][1] and not v & 1:
            who, shut = owner(BASE + 4 * i)
            if not shut and not who.startswith("sprites"):
                users.setdefault(v, []).append(who)

    def word(v):
        if v & 1 and unique.get(names.get(v & ~1)) == 1:
            return names[v & ~1]
        if ZONES[1][0] <= v - BASE < ZONES[1][1]:
            return f"@{v:08x}"
        n = v - (v >> 31 << 32)
        return str(n) if abs(n) < 0x10000 else f"0x{v:08x}"
    out = []
    for a, body in chunks:
        cuts = sorted({a, a + len(body)} | {v for v in users if a < v < a + len(body)})
        for s, e in zip(cuts, cuts[1:] or cuts):
            share = body[s - a:e - a]
            text = share.rstrip(b"\0")
            if len(text) > 5 and all(32 <= c < 127 for c in text) and b'"' not in text:
                line = f'"{text.decode()}" b:{share[len(text):].hex()}' if len(share) > len(text) else f'"{text.decode()}"'
            elif s & 3 or len(share) & 3:
                line = "b:" + share.hex()
            else:
                line = " ".join(word(v) for v, in iter_unpack("<I", share))
            who = list(dict.fromkeys(w for w in users.get(s, []) if w))
            note = f"  # {', '.join(who[:3])}{'...' if len(who) > 3 else ''}" if who else ""
            out.append(f"{s:08x}: {line}{note}")
        if not body:
            out.append(f"{a:08x}:")
    REST.write_text("\n".join(out) + "\n", "utf-8")


def read_rest():
    """{address: bytes} from data/rest.txt, with adjacent records joined."""
    out, now, start = {}, bytearray(), None
    codes = {}
    for a, n in functions().items():
        codes[n] = None if n in codes else a | 1
    for k, line in enumerate(REST.read_text("utf-8").splitlines(), 1):
        head, _, line = line.partition(":")
        if not head.strip() or head.startswith("#"):
            continue
        at = int(head, 16)
        if start is None or at != start + len(now):
            start, now = at, bytearray()
            out[at] = now
        for w in re.findall(r'"[^"]*"|#.*|\S+', line):
            if w[0] == "#":
                break
            try:
                if w[0] == '"':
                    now += w[1:-1].encode("ascii")
                elif w[:2] == "b:":
                    now += bytes.fromhex(w[2:])
                else:
                    v = int(w[1:], 16) if w[0] == "@" else codes[w] if w in codes else int(w, 0)
                    now += (v & 0xFFFFFFFF).to_bytes(4, "little")
            except (ValueError, AttributeError, TypeError):
                sys.exit(f"{REST} line {k}: '{w}' is not a function with a unique name, an address or a number")
    return out


_fresh = count(FRESH, 4)


def fresh():
    """Temporary address of a new piece: the build gives it a real place and fixes what points to it."""
    return next(_fresh)


def pieces():
    """[(start, bytes, family, name)] of every family, sorted."""
    out = []
    for name in FAMILIES:
        if Path(f"tools/{name}.py").exists():
            out += [(a - BASE, bytes(b), name, what) for a, b, what in importlib.import_module(name).build() if len(b)]
    out.sort(key=lambda p: p[0])
    for p, q in zip(out, out[1:]):
        if p[0] == q[0]:
            sys.exit(f"two sources for {p[0] + BASE:08x} : {p[2]} {p[3]} and {q[2]} {q[3]}")
    for a, b, name, what in out:
        if a < FRESH - BASE and not any(s <= a < e for s, e in ZONES):
            sys.exit(f"outside the data: {name} {what} ({a + BASE:08x}, {len(b)} bytes)")
    return out


def fixed():
    """Tell whether a block must stay in place: fixed-size tables that the game also reads from the middle, or from
    the address of a neighbor."""
    pictures = {r["name"] for r in csv.DictReader(open("data/images/resources.csv", encoding="utf-8"), delimiter=";")
                if r["coding"] in ("block", "stream")}         # uncompressed images keep their size
    known = {("texts", "system/texts"), ("behaviors", "table"), ("music", "sounds/records")}
    return lambda family, name: ((family, name) in known or family == "records" or family == "images" and name not in pictures
                                 or family == "music" and name.startswith("tables/"))


def split(found, rest):
    """(pieces that fit in place, [(piece, room)] to move). The room of a piece extends to the next one."""
    old = [p for p in found if p[0] < FRESH - BASE]
    starts = sorted([p[0] for p in old] + [a - BASE for a in rest] + [e for _, e in ZONES])
    stuck = fixed()
    stay, move = [], [(p, 0) for p in found if p[0] >= FRESH - BASE]
    for p in old:
        room = starts[bisect_right(starts, p[0])] - p[0]
        if len(p[1]) > room:
            if stuck(*p[2:]):
                sys.exit(f"{p[2]} {p[3]} : {len(p[1])} bytes, {room} at most; this block cannot be moved")
            move.append((p, room))
        else:
            stay.append(p)
    return stay, move


def gaps(found):
    """Ranges of ZONES that these pieces do not cover."""
    for s, e in ZONES:
        for a, b, *_ in found:
            if s <= a < e:
                if a > s:
                    yield s, a
                s = a + len(b)
        if s < e:
            yield s, e


def extract(names):
    rom = Path("reference/us.gba").read_bytes()
    for name in names or FAMILIES:
        if Path(f"tools/{name}.py").exists():
            importlib.import_module(name).extract(rom)
    found = pieces()
    for a, b, name, what in found:
        if rom[a:a + len(b)] != b:
            k = next(i for i, v in enumerate(b) if rom[a + i] != v)
            sys.exit(f"{name} {what} ({a + BASE:08x}) does not match the cartridge from {a + k + BASE:08x}")
    # The cartridge ends with FF bytes: only what comes before them is kept.
    write_rest([(s + BASE, rom[s:e].rstrip(b"\xff") if e == SIZE else rom[s:e]) for s, e in gaps(found)], rom, found)


def build():
    rest = read_rest()
    stay, move = split(pieces(), rest)
    end = max(a - BASE + len(b) for a, b in rest.items() if a - BASE >= ZONES[-1][0])
    free, moved = end + 3 & ~3, []
    for (a, b, name, what), room in move:
        if free + len(b) > CODE_C[0] and free < CODE_C[1]:
            free = CODE_C[1]
        moved.append((a, free, b, name, what, room))
        free = free + len(b) + 3 & ~3
    size = SIZE
    while size < free:
        size *= 2
    if size > 0x1000000:                                # beyond 16 MB, the save memory (0D000000) would stop responding
        sys.exit(f"{free - 0x1000000} bytes too many: the ROM cannot exceed 16 MB")
    image = bytearray(b"\xff" * size)
    held = [(a, b"\0" * room) for a, _, _, _, _, room in moved if room]
    raw, freed = 0, 0
    for s, e in gaps(sorted([p[:2] for p in stay] + held)):
        body = rest.pop(s + BASE, None)
        if body is None:                                # shorter resource: the end of its place is empty
            body = bytes(e - s)
            freed += e - s
        elif len(body) != e - s and e != SIZE:
            sys.exit(f"{REST} @{s + BASE:08x} : {len(body)} bytes, {e - s} expected")
        else:
            raw += len(body)
        image[s:s + len(body)] = body
    if rest:
        sys.exit(f"{REST} : @{min(rest):08x} matches no gap")
    for a, b in held + [p[:2] for p in stay] + [(new, b) for _, new, b, *_ in moved]:
        image[a:a + len(b)] = b
    Path("build").mkdir(exist_ok=True)
    Path("build/data.bin").write_bytes(image)
    write_csv("build/coverage.csv", ("address", "bytes", "family", "name"),
              sorted([(f"{a + BASE:08x}", len(b), name, what) for a, b, name, what in stay]
                     + [(f"{new + BASE:08x}", len(b), name, what) for _, new, b, name, what, _ in moved]
                     + [(f"{a:08x}", len(b), "rest", "tables") for a, b in read_rest().items()]))
    write_csv("build/moved.csv", ("old", "new", "bytes", "place", "family", "name"),
              [(f"{a + BASE:08x}", f"{new + BASE:08x}", len(b), room, name, what) for a, new, b, name, what, room in moved])
    known = {name: sum(len(p[1]) for p in stay if p[2] == name) for name in FAMILIES}
    print("Data:", ", ".join(f"{k} {v}" for k, v in known.items() if v) or "no family", f"; text tables {raw} bytes",
          *([f"; {len(moved)} resources moved, {sum(len(m[2]) for m in moved)} bytes"] if moved else []), *([f"; {freed} bytes freed"] if freed else []))


def write_csv(path, head, rows):
    with open(path, "w", encoding="utf-8") as out:
        csv.writer(out, lineterminator="\n").writerows([head, *rows])


def packed():
    """Tell whether a piece holds pixels, sound or compressed bytes, where a word that looks like an address is not one."""
    maps = {r["name"] for r in csv.DictReader(open("data/maps/index.csv")) if r["digest"]}
    pictures = {r["name"] for r in csv.DictReader(open("data/images/resources.csv", encoding="utf-8"), delimiter=";")}
    return lambda family, name: (
        family == "sprites" and name.startswith("pixels") or family == "maps" and (name in maps or name.startswith("new_"))
        or family == "images" and name in pictures or family == "texts" and name.startswith("dialogues/bank")
        or family == "music" and not re.search("records|tables|patterns|addresses", name))


def finish(path, strict=True):
    """Fix, in the whole ROM and its code, the pointers to what build() moved."""
    moves = list(csv.DictReader(open("build/moved.csv", encoding="utf-8")))
    if not moves:
        return
    rom, closed = bytearray(Path(path).read_bytes()), packed()
    spans = [(int(r["address"], 16) - BASE, int(r["bytes"]), r["family"], r["name"])
             for r in csv.DictReader(open("build/coverage.csv", encoding="utf-8"))]
    skip = bytearray(len(rom) // 4 + 1)
    for a, n, family, name in spans:
        if closed(family, name):
            skip[a + 3 >> 2:a + n >> 2] = b"\1" * ((a + n >> 2) - (a + 3 >> 2))
    new = {int(m["old"], 16): int(m["new"], 16) for m in moves}
    keys = sorted((int(m["old"], 16), int(m["place"]), m["name"]) for m in moves)
    starts, uses = [k[0] for k in keys], dict.fromkeys(new, 0)
    for i, (v,) in enumerate(iter_unpack("<I", rom[:len(rom) & ~3])):
        if skip[i] or not starts[0] <= v < starts[-1] + max(4, keys[-1][1]):
            continue
        if v in new:
            pack_into("<I", rom, 4 * i, new[v])
            uses[v] += 1
        elif not v & 3:
            a, room, name = keys[bisect_right(starts, v) - 1]
            if v < a + room:
                print(f"to check: {BASE + 4 * i:08x} contains {v:08x}, inside {name}, which moved")
    for m in moves:
        n = uses[int(m["old"], 16)]
        if not strict:
            continue
        if not n:
            sys.exit(f"{m['family']} {m['name']} : {m['bytes']} bytes for {m['place']}, and nothing points to it: "
                     "it cannot be moved")
        print(f"moved: {m['family']} {m['name']}, {m['bytes']} bytes to {m['new']}, pointers fixed: {n}")
    Path(path).write_bytes(rom)


if __name__ == "__main__":
    if "--finish" in sys.argv:
        finish(sys.argv[-1])
    else:
        if "--extract" in sys.argv:
            extract([a for a in sys.argv[1:] if not a.startswith("-")])
        build()
