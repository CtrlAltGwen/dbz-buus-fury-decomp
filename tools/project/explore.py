"""Inventory of the code: walk from startup, constants and method tables."""
import csv
import hashlib
import sys
from collections import Counter
from pathlib import Path
from struct import iter_unpack, unpack_from

import disassembler
from disassembler import SWITCH, Walk, signed

SHA = "940ad5f01db4465b8877dfe739510cbf34f4ea3d390f3df13519808bc36f059e"
ROM, RAM = 0x08000000, 0x03000000
END = 0x55000                    # only data beyond
CTORS = (0x48ED8, 0x49114)
FAST, FAST_LEN = 0x7B79A4, 0x1004
FALSE = Path("data/code/false_starts.csv")            # function middles mistaken for starts: address,function,reason


def load():
    d = Path("reference/us.gba").read_bytes()
    if hashlib.sha256(d).hexdigest() != SHA:
        raise SystemExit("Expected the US BG3E revision 0 ROM.")
    return d


class Explorer(Walk):
    """Walk that recognizes switch tables: cmp rX,#n; b..; add rT,pc,#k; ldrb/ldrh; lsl; add pc,rT."""

    def follow_thumb(self, begin):
        super().follow_thumb(begin)
        while self.doubts:
            a, why = self.doubts.pop()
            if why != "add pc" or not self.cell(a):
                self.unknown[a] = why

    def nature_ok(self, a):
        return a not in self.words and a not in self.thumb and a + 2 not in self.thumb

    def cell(self, a):
        n = size = table = None
        for i in range(a - 2, max(a - 32, 0), -2):
            o = self.h(i)
            if size is None and o >> 9 == 0x2E:
                size = 1
            elif size is None and o >> 9 == 0x2D:
                size = 2
            elif table is None and o >> 11 == 0x14:                         # add r3, pc, #k
                table = (i + 4 & ~3) + (o & 255) * 4
            elif table is not None and o >> 11 == 5:                        # cmp rX, #n
                cond = next((self.h(j) >> 8 & 15 for j in range(i + 2, i + 10, 2) if self.h(j) >> 12 == 13), None)
                n = (o & 255) + (cond in (8, 9))
                break
        if not (size and n and table):
            return False
        dest = [a + 4 + 2 * (self.d[table + k] if size == 1 else self.h(table + 2 * k)) for k in range(n)]
        if not all(a < x < a + 0x4000 for x in dest):
            return False
        SWITCH[a] = (table, size, n)
        self.switch[a] = dest
        for c in dest:
            self.to(a, c, "switch")
            self.rest.append((c, 0))
            self.inside.add(c)
        return True


def plausible(p, a):
    """Plausible Thumb function start: a push, or decoded code that returns within a few instructions."""
    if not 0x158 <= a < p.end:
        return False
    if a in p.thumb:
        return True
    o = p.h(a)
    if o >> 9 == 0x5A:
        return True
    for i in range(a, a + 80, 2):
        o = p.h(i)
        if o == 0x4770:
            return True
        if o >> 12 == 15 or o >> 8 == 0xDE or o >> 11 == 0x1D or o == 0 or o >> 8 in (0xB1, 0xB2, 0xB3):
            return False
        if o >> 11 == 0x1C:
            return plausible(p, i + 4 + signed(o & 0x7FF, 11) * 2) if i == a else False
    return False


CACHE = {}
RODATA = (0x49290, 0x4E500)     # method tables and constants, between the constructors and the library


def vtable(p, d, t):
    """Relative method table: odd signed words, added to the address of the table."""
    slots = []
    for k in range(64):
        if t + 4 * k + 4 > len(d):
            break
        v = unpack_from("<i", d, t + 4 * k)[0]
        if v == 0 and k < 63:
            slots.append(None)
            continue
        x = t + v
        if RODATA[0] <= t < RODATA[1]:              # address loaded by the code, inside the table area
            ok = v & 1 and 0x158 <= x < p.end and not RODATA[0] - 0x400 <= x < RODATA[1]
            if not ok or x - 1 in p.ban or not (x - 1 in p.thumb or k < 2 or boundary(p, x - 1) and plausible(p, x - 1)):
                slots.append(None)                  # unreadable slot: go on, the next table bounds this one
                continue
        else:
            ok = v & 1 and plausible(p, x - 1)
        if not ok or x - 1 in p.ban:
            break
        slots.append(x - 1)
    while slots and slots[-1] is None:
        slots.pop()
    return slots


# Serial port interrupt, in ARM, entry 08046A28: rfu copies it to RAM (source loaded at 08045E20), nothing calls it in place.
COPIED = 0x462AC, 0x462B0, 0x46A28


def explore_once(d, end, ban):
    SWITCH.clear()
    p = Explorer(d, end)
    p.unknown, p.inside, p.ban, origin, tables = {}, set(), ban, {}, {}

    def add(a, arm, why):
        if a in ban:
            return
        origin.setdefault((a, arm), why)
    add(0xC0, 1, "reset")
    add(0x419C, 0, "main")
    for a in COPIED:
        add(a, 1, "main")
    if Path("data/code/functions.csv").exists():         # functions already written in C
        for r in csv.DictReader(open("data/code/functions.csv")):
            origin[int(r["address"], 16) - ROM, 0] = "known"
    for s in range(*CTORS, 4):                      # constructors: offset relative to the slot
        v = s + unpack_from("<i", d, s)[0]
        if v & 1 and plausible(p, v - 1):
            add(v - 1, 0, "constructor")
    ram = Explorer(d[FAST:FAST + FAST_LEN], FAST_LEN, RAM)
    ram.unknown, ram.inside = {}, set()
    ram_roots = set()
    while True:
        before = len(p.thumb) + len(p.arm) + len(origin) + len(ram.arm) + len(ram.thumb)
        p.follow(origin)
        ram.follow(ram_roots)
        for q, base in ((p, 0), (ram, FAST)):
            for m, users in list(q.words.items()):
                if not 0 <= m <= q.end - 4:
                    continue
                v = q.w(m)
                x = v - ROM
                if 0x158 <= x < end:
                    if x & 1 and plausible(p, x - 1):
                        add(x - 1, 0, "literal")
                    elif not x & 3 and x not in tables:
                        s = vtable(p, d, x)
                        if sum(y is not None for y in s) >= (1 if RODATA[0] <= x < RODATA[1] else 2):
                            tables[x] = s
                elif x < len(d) and x >= end and not x & 3 and x not in tables:
                    s = vtable(p, d, x)
                    if sum(y is not None for y in s) >= 2:
                        tables[x] = s
                elif RAM <= v < RAM + FAST_LEN and not v & 3 and any(u in q.thumb or u in q.arm for u in users):
                    w = ram.w(v - RAM)
                    if w >> 28 == 14 and w >> 25 & 7 in (0, 1, 2, 4):
                        ram_roots.add((v - RAM, 1))
        starts = sorted(tables)
        for t, nxt in zip(starts, [*starts[1:], len(d)]):       # a table stops where the next one starts
            tables[t] = (vtable(p, d, t) if RODATA[0] <= t < RODATA[1] else tables[t])[:max(1, (nxt - t) // 4)]
            while len(tables[t]) > 1 and tables[t][-1] is None:
                tables[t].pop()
            for y in tables[t]:
                if y is not None:
                    add(y, 0, "method")
        if len(p.thumb) + len(p.arm) + len(origin) + len(ram.arm) + len(ram.thumb) == before:
            if pointers(p, d, end, origin) or prologues(p, end, origin):
                continue
            return p, ram, origin, tables


def boundary(p, a):
    """Does `a` follow the end of a function or a literal pool?"""
    o = p.h(a - 2)
    if a - 4 in p.words or o == 0 and a - 6 in p.words or a - 4 in p.thumb and p.thumb[a - 4] == 4:
        return a - 4 not in p.thumb or p.thumb[a - 4] != 4
    if o in (0, 0x46C0):
        o = p.h(a - 4)
    return o >> 8 in (0xBD, 0x47) or o >> 11 == 0x1C


def pointers(p, d, end, origin):
    """Functions pointed to by absolute address from the data (map objects, scripts)."""
    new = 0
    if "ptr" not in CACHE:
        CACHE["ptr"] = sorted({v - ROM - 1 for (v,) in iter_unpack("<I", d[end & ~3:]) if v & 1 and 0x158 <= v - ROM - 1 < end})
    for x in CACHE["ptr"]:
        if ((x, 0) not in origin and x not in p.ban and x not in p.thumb and boundary(p, x) and plausible(p, x)):
            origin[x, 0] = "data"
            new += 1
    return new


def prologues(p, end, origin):
    """Last resort: a push right after the end of a function that nothing references. From left to right."""
    seen, new = coverage(p), 0
    for a in range(0x158, end, 2):
        if p.h(a) >> 8 == 0xB5 and not seen[a] and a not in p.thumb and a not in p.words and a not in p.ban \
                and not RODATA[0] <= a < RODATA[1] and boundary(p, a):
            origin[a, 0] = "prologue"
            p.follow([(a, 0)])
            new += 1
    return new


def false_starts():
    """{false start: function that contains it}."""
    return {int(r["address"], 16) - ROM: int(r["function"], 16) - ROM for r in csv.DictReader(open(FALSE))} if FALSE.exists() else {}


def body(p, start):
    """Instructions reached from `start` without following calls."""
    got, todo = set(), [start]
    while todo:
        a = todo.pop()
        while a in p.thumb and a not in got:
            got.add(a)
            o = p.h(a)
            if a in p.switch:
                todo += p.switch[a]
                break
            if o >> 12 == 0xD and (o >> 8 & 15) < 14:
                todo.append(a + 4 + signed(o & 255, 8) * 2)
            elif o >> 11 == 0x1C and p.thumb[a] == 2:
                a += 4 + signed(o & 0x7FF, 11) * 2
                continue
            elif o >> 8 in (0xBD, 0x47, 0xDE) or o & 0xFF87 == 0x4687:
                break
            a += p.thumb[a]
    return got


def discard(p, origin, false):
    """Remove the false starts, after checking that each one is inside the function given for it."""
    for a, start in false.items():
        calls = [x for x, why in p.targets.get(a, ()) if why == "bl" and x + 4 != a]     # "bl" to the next instruction: empty optional call
        if origin.get((a, 0)) == "known" or a == start or a not in body(p, start) or calls:
            raise SystemExit(f"{FALSE} : {ROM + a:08x} is not a false start of {ROM + start:08x}")
        p.entries.discard((a, 0))
        origin.pop((a, 0), None)


def explore(d, end):
    """Start again without the false methods: targets in a literal pool (`hard`), or read from a table that
    turned out to be shorter (`soft`). A `soft` target found in a final table comes back."""
    false = false_starts()
    hard, soft, back = set(false), set(), set()
    for _ in range(30):
        p, ram, origin, tables = explore_once(d, end, hard | soft)
        bad = {int(h, 16) for h, why in conflicts(p, origin) if why not in ("call", "reset", "main", "known")}
        starts = sorted(t for t in tables if RODATA[0] <= t < RODATA[1])
        inside = set()
        for t, nxt in zip(starts, [*starts[1:], RODATA[1]]):
            for x in range(t, nxt, 4):
                v = t + unpack_from("<i", d, x)[0]
                if not v & 1 or not 0x158 <= v < end:
                    break
                inside.add(v - 1)
        kept = inside | {y for t in tables.values() for y in t if y is not None}
        stale = {a for (a, arm), why in origin.items() if why == "method" and a not in kept and a not in p.targets}
        again = (soft & inside) - hard - back
        back |= again
        new = (bad - hard) | (stale - soft - back)
        hard |= bad
        soft = (soft | stale) - again
        if not new and not again:
            break
    discard(p, origin, false)
    return p, ram, origin, tables


def conflicts(p, origin):
    """Literal words also decoded as instructions, with the closest entry before them."""
    heads = sorted(a for a, arm in p.entries if not arm)
    from bisect import bisect_right
    out = {}
    for m in p.words:
        if m in p.thumb or m + 2 in p.thumb:
            h = heads[bisect_right(heads, m) - 1]
            out.setdefault((hex(h), origin.get((h, 0), "call")), []).append(hex(m))
    for a, n in p.thumb.items():                    # lone half of a call: not code
        if n == 2 and p.h(a) >> 11 >= 29:
            h = heads[bisect_right(heads, a) - 1]
            out.setdefault((hex(h), origin.get((h, 0), "call")), []).append(hex(a) + "!")
    return out


def coverage(p):
    seen = bytearray(p.end + 8)
    for a, n in p.thumb.items():
        seen[a:a + n] = b"\1" * n
    for a in p.arm:
        seen[a:a + 4] = b"\1" * 4
    for a in p.words:
        if 0 <= a < p.end:
            seen[a:a + 4] = b"\2" * 4
    for a, c in p.switch.items():
        t, s, _ = SWITCH[a]
        seen[t:t + s * len(c)] = b"\3" * (s * len(c))
    return seen[:p.end]


def refs(d, p, seen, end, gaps):
    """Where unreached functions come from: absolute or relative words, calls from unreached code."""
    heads = {i for a, n, _, _ in gaps for i in range(a + a % 2, a + n, 2) if d[i + 1] == 0xB5}
    absolute = Counter()
    where = {}
    for i, (v,) in enumerate(iter_unpack("<I", d)):
        if v & 1 and v - ROM - 1 in heads:
            absolute[v - ROM - 1] += 1
            where.setdefault((4 * i) >> 12, []).append(v - ROM - 1)
    called = set()
    for a in range(0x158, end - 2, 2):
        if not seen[a] and p.h(a) >> 11 == 30 and p.h(a + 2) >> 11 == 31:
            called.add(a + 4 + signed((p.h(a) & 0x7FF) << 12 | (p.h(a + 2) & 0x7FF) << 1, 23))
    print("unreached prologues", len(heads), "absolute pointers", len(absolute), "called by unreached code", len(heads & called))
    print("without any reference", [hex(x) for x in sorted(heads - set(absolute) - called)][:60])


def main():
    d = load()
    end = int(sys.argv[1], 16) if len(sys.argv) > 1 else END
    p, ram, origin, tables = explore(d, end)
    seen = coverage(p)
    for t, s in tables.items():
        if t < end:
            seen[t:t + 4 * len(s)] = b"\4" * (4 * len(s))
    funcs = sorted(a for a in p.entries if a[0] not in p.inside)
    print(len(funcs), "functions", Counter(origin.get(f, "call") for f in funcs))
    print("rejected", len(p.ban))
    print("bytes", Counter(seen), "last instruction", hex(max(p.thumb)), "switch", len(p.switch), "tables", len(tables),
          "RAM", len(ram.arm) * 4, "/", FAST_LEN)
    print("unresolved", {hex(a): w for a, w in list(p.unknown.items())[:30]}, len(p.unknown))
    c = conflicts(p, origin)
    print("conflicts", len(c), list(c.items())[:20])
    for b in range(0, end, 0x4000):
        print(hex(b), Counter(seen[b:b + 0x4000])[0], end=" | ")
    print()
    Path("build").mkdir(exist_ok=True)
    with open("build/functions.csv", "w") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["address", "mode", "origin"])
        for a, arm in funcs:
            w.writerow([f"{ROM + a:08x}", "arm" if arm else "thumb", origin.get((a, arm), "call")])
    with open("build/vtables.csv", "w") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["address", "slots", "methods"])
        for t, s in sorted(tables.items()):
            w.writerow([f"{ROM + t:08x}", len(s), " ".join("-" if y is None else f"{ROM + y:08x}" for y in s)])
    gaps, a = [], 0x158
    while a < end:
        b = a
        while b < end and not seen[b]:
            b += 1
        if b - a >= 4 and any(d[a:b]):
            gaps.append((a, b - a, sum(d[i + 1] == 0xB5 for i in range(a + a % 2, b - 1, 2)), d[a:min(b, a + 16)].hex()))
        a = max(b, a + 1)
    with open("build/gaps.csv", "w") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["address", "bytes", "pushes", "head"])
        w.writerows([f"{ROM + a:08x}", n, k, h] for a, n, k, h in gaps)
    print("gaps", len(gaps), sum(g[1] for g in gaps), "pushes", sum(g[2] for g in gaps))
    refs(d, p, seen, end, gaps)
    for g in sorted(gaps, key=lambda g: -g[1])[:25]:
        print(hex(g[0]), g[1], g[2], g[3])


if __name__ == "__main__":
    main()
