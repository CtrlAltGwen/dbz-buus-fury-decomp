"""Write asm/*.s from the cartridge: readable Thumb and ARM code, method tables and constants."""
import csv
from pathlib import Path

from disassembler import Listing
from explore import CTORS, END, FAST, FAST_LEN, RAM, ROM, explore, load

STEP = 0x4000
RESERVED = {"mod", "div", "and", "or", "not", "eq", "ne", "lsl", "lsr", "asr", "ror", "shl", "shr", "xor", "abs"}   # words reserved by gas


def main():
    d = load()
    p, ram, origin, tables = explore(d, END)
    names, ram_names = {}, {}
    with open("data/code/names.csv") as f:
        for r in csv.DictReader(f):
            a = int(r["address"], 16)
            if r["name"] in RESERVED:
                r["name"] += "_"
            if a >= ROM:
                names[a - ROM] = r["name"]
            else:
                ram_names[a - RAM] = r["name"]
    for t in tables:
        if t < END:
            names.setdefault(t, f"methods_{ROM + t:08x}")
    outside = set()

    def value(_, v, a):
        if ROM + 0xC0 <= v < ROM + END:
            b = v - ROM
            if v & 1 and b - 1 in p.thumb:
                return rom_text.place(b - 1) + " + 1"
            if not v & 1 or b in rom_text.labels:
                return rom_text.place(b)
        elif RAM <= v < RAM + FAST_LEN:
            return ram_text.place(v - RAM)
        elif v == ROM + FAST:
            return "fast_ram_rom"
        elif ROM + END <= v < ROM + len(d):
            outside.add(v)
            return f"D_{v:08x}"
        return str(v) if v < 10 else hex(v)

    forced = {0: (0xC0, '.arm\n    b reset\n    .incbin "build/data.bin", 4, 0xbc')}
    rom_text = Listing(p, names, {}, "L", value, forced)
    ram_text = Listing(ram, ram_names, {}, "R_", value)
    for t, slots in tables.items():
        for k, m in enumerate(slots):
            if m is not None and t + 4 * k < END and p.nature_ok(t + 4 * k):
                forced[t + 4 * k] = 4, f".word {rom_text.place(m)} + 1 - {names[t]}"
    for a in range(*CTORS, 4):
        m = (p.w(a) + a - 1) & 0xFFFFFFFF
        if m in p.thumb:
            forced[a] = 4, f".word {rom_text.place(m)} + 1 - ."
    for _ in range(3):
        lines, ram_lines = rom_text.write(), ram_text.write()
    out = Path("asm")
    out.mkdir(exist_ok=True)
    for f in out.glob("*.s"):
        f.unlink()
    chunks = {}
    for a, line in lines:
        chunks.setdefault(a // STEP * STEP, []).append(line)
    index = ["@ Written by tools/write_asm.py.", ".syntax unified", ".cpu arm7tdmi", '.include "asm/externs.inc"', ".text"]
    for a, text in sorted(chunks.items()):
        (out / f"code_{a:06x}.s").write_text(f"@ {ROM + a:08x} to {ROM + min(a + STEP, END):08x}\n" + "\n".join(text) + "\n")
        index.append(f'.include "asm/code_{a:06x}.s"')
    (out / "fast_ram.s").write_text(f"@ Copied at startup from {ROM + FAST:08x} to {RAM:08x}\n" + "\n".join(x for _, x in ram_lines) + "\n")
    index += [f'.incbin "build/data.bin", {END:#x}, {FAST - END:#x}', '.section .fast_ram, "ax"',
              '.include "asm/fast_ram.s"', '.section .tail, "a"', f'.incbin "build/data.bin", {FAST + FAST_LEN:#x}', ""]
    (out / "rom.s").write_text("\n".join(index))
    (out / "externs.inc").write_text(f".set fast_ram_rom, {ROM + FAST:#010x}\n"
                                     + "".join(f".set D_{v:08x}, {v:#010x}\n" for v in sorted(outside)))
    print(len(lines) + len(ram_lines), "lines,", len(names), "names,", len(outside), "data addresses,",
          sum(b - a for a, b in rom_text.unknown), "unclassified bytes of code or data")


if __name__ == "__main__":
    main()
