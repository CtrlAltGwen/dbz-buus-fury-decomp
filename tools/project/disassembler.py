"""Reading of the original code (extraction only): walk, then readable assembly.

The walk starts from known entries and follows branches, calls and switch tables. It separates Thumb code,
ARM code, literal pools and data. Nothing is guessed: whatever no entry reaches stays data. The instruction
text comes from objdump, and addresses become labels.
"""
import re
import subprocess
import tempfile
from pathlib import Path
from struct import pack, unpack_from

ROM = 0x08000000
# Switch tables inside the code: "add pc, r3" instruction: (table, size of a case, count)
SWITCH = {}  # filled by explore.py


def signed(v, n):
    return v - (1 << n) if v >> n - 1 & 1 else v


class Walk:
    """`base`: address where this code runs. All internal addresses are positions in `data`."""

    def __init__(self, data, end, base=ROM):
        self.d, self.end, self.base = data, end, base
        self.thumb, self.arm, self.words, self.adr, self.switch = {}, {}, {}, {}, {}
        self.targets, self.entries, self.doubts = {}, set(), []

    def h(self, a):
        return unpack_from("<H", self.d, a)[0]

    def w(self, a):
        return unpack_from("<I", self.d, a)[0]

    def follow(self, roots):
        self.rest = list(roots)
        while self.rest:
            a, arm = self.rest.pop()
            if 0 <= a < self.end:
                self.entries.add((a, arm))
                (self.follow_arm if arm else self.follow_thumb)(a)
        return self

    def to(self, a, target, kind):
        self.targets.setdefault(target, []).append((a, kind))

    def follow_thumb(self, start):
        stack = [start]
        while stack:
            a = stack.pop()
            while 0 <= a < self.end and a not in self.thumb:
                o = self.h(a)
                self.thumb[a] = 2
                if o >> 11 == 0x1E and self.h(a + 2) >> 11 == 0x1F:
                    c = a + 4 + signed((o & 0x7FF) << 12 | (self.h(a + 2) & 0x7FF) << 1, 23)
                    self.thumb[a] = 4
                    self.to(a, c, "bl")
                    self.rest.append((c, 0))
                    a += 4
                    continue
                if o >> 12 == 0xD and (o >> 8 & 15) < 14:
                    c = a + 4 + signed(o & 255, 8) * 2
                    self.to(a, c, "b")
                    stack.append(c)
                elif o >> 11 == 0x1C:
                    c = a + 4 + signed(o & 0x7FF, 11) * 2
                    self.to(a, c, "b")
                    stack.append(c)
                    break
                elif o >> 8 == 0xBD:
                    break
                elif o & 0xFF00 == 0x4700:
                    if o == 0x4778:                     # bx pc: what follows is ARM
                        self.rest.append((a + 4 & ~3, 1))
                    break
                elif o >> 11 == 9:
                    self.words.setdefault((a + 4 & ~3) + (o & 255) * 4, set()).add(a)
                elif o >> 11 == 0x14:
                    self.adr[a] = (a + 4 & ~3) + (o & 255) * 4
                elif o & 0xFF87 == 0x4487:
                    if a not in SWITCH or self.base != ROM:
                        self.doubts.append((a, "add pc"))
                        break
                    table, size, n = SWITCH[a]
                    k = 0
                    while n is None and table + 2 * k < min(self.switch.get(a, [self.end])) or n is not None and k < n:
                        v = self.d[table + k] if size == 1 else self.h(table + 2 * k)
                        c = a + 4 + 2 * v
                        self.switch.setdefault(a, []).append(c)
                        self.to(a, c, "switch")
                        stack.append(c)
                        k += 1
                    break
                elif o >> 8 == 0xDE or o >> 11 == 0x1D or o & 0xFF87 == 0x4687:
                    self.doubts.append((a, hex(o)))
                    break
                a += 2

    def follow_arm(self, start):
        stack = [start]
        while stack:
            a = stack.pop()
            while 0 <= a < self.end and a not in self.arm:
                o = self.w(a)
                self.arm[a] = 4
                always = o >> 28 == 14
                if o & 0x0E000000 == 0x0A000000:
                    c = a + 8 + signed(o & 0xFFFFFF, 24) * 4
                    self.to(a, c, "arm")
                    stack.append(c)
                    if always and not o >> 24 & 1:
                        break
                if o & 0x0F7F0000 in (0x051F0000, 0x059F0000) or o & 0x0F3F0000 == 0x051F0000:
                    self.words.setdefault(a + 8 + (o & 0xFFF) * (1 if o >> 23 & 1 else -1), set()).add(a)
                    if always and o >> 12 & 15 == 15:
                        break
                if always and (o & 0x0FFFFFF0 == 0x012FFF10 or o & 0x0E108000 == 0x08108000
                                 or o & 0x0FFFF000 == 0x01A0F000):
                    break
                a += 4


def mnemonics(data, arm):
    """Text of each different instruction, without address: {code: text}."""
    size, form = (4, "<I") if arm else (2, "<H")
    codes = sorted(set(data))
    if not codes:
        return {}
    with tempfile.NamedTemporaryFile(suffix=".bin") as f:
        f.write(b"".join(pack(form, c) for c in codes))
        f.flush()
        mode = [] if arm else ["-Mforce-thumb"]
        output = subprocess.run(["arm-none-eabi-objdump", "-D", "-z", "-b", "binary", "-marm", *mode, f.name],
                                capture_output=True, text=True, check=True).stdout
    texts = {}
    for line in output.splitlines():
        m = re.match(r"\s*([0-9a-f]+):\t([0-9a-f ]+)\t(.*)", line)
        if m:
            code = codes[int(m[1], 16) // size]
            texts[code] = re.sub(r"\s*[@;].*", "", m[3]).replace("\t", " ", 1).strip()
    assert texts.keys() == set(codes), [hex(c) for c in codes if c not in texts]
    return texts


CONDITIONS = "eq ne cs cc mi pl vs vc hi ls ge lt gt le".split()


class Listing:
    """Assembly of a walked area. `placements`: {position: (bytes, lines)} for what the caller supplies."""

    def __init__(self, walk, names, placements, prefix, value, lines=None):
        self.p, self.placements, self.prefix, self.value = walk, placements, prefix, value
        p = walk
        self.names = names
        self.forced = lines or {}                     # {position: (bytes, text)}: data of known layout
        alone = {p.h(a) for a, n in p.thumb.items() if n == 2}
        self.t = mnemonics([o for o in alone if o >> 11 < 29], False)
        self.t.update({o: f".inst.n {o:#06x}" for o in alone if o >> 11 >= 29})
        self.a = mnemonics([p.w(a) for a in p.arm], True)
        self.nature = [None] * (p.end + 4)
        for a, n in p.thumb.items():
            self.nature[a:a + n] = ["t"] * n
        for a in p.arm:
            self.nature[a:a + 4] = "aaaa"
        for a in p.words:
            if a < p.end and self.nature[a] is None:
                self.nature[a:a + 4] = "mmmm"
        for a, switch in p.switch.items():
            table, size, _ = SWITCH[a]
            self.nature[table:table + size * len(switch)] = "c" * (size * len(switch))
        self.labels = set(names)      # positions that will get a label
        self.middle = {x: d for t in (self.placements, self.forced) for d, (n, _) in t.items() for x in range(d + 1, d + n)}
        self.lines, self.unknown = [], []

    def place(self, a):
        """Name of a position in the area."""
        if a in self.names:
            return self.names[a]
        if a in self.middle:                            # inside a supplied body
            d = self.middle[a]
            return f"{self.place(d)} + {a - d}"
        self.labels.add(a)
        return f"{self.prefix}{a + self.p.base:08x}"

    def instruction(self, a):
        p, o = self.p, self.p.h(a)
        if p.thumb[a] == 4:
            return "bl " + self.place(a + 4 + signed((o & 0x7FF) << 12 | (p.h(a + 2) & 0x7FF) << 1, 23))
        if o >> 12 == 0xD and (o >> 8 & 15) < 14:
            return f"b{CONDITIONS[o >> 8 & 15]} " + self.place(a + 4 + signed(o & 255, 8) * 2)
        if o >> 11 == 0x1C:
            return "b " + self.place(a + 4 + signed(o & 0x7FF, 11) * 2)
        if o >> 11 == 9:
            c = (a + 4 & ~3) + (o & 255) * 4
            return f"ldr r{o >> 8 & 7}, {self.place(c)}"
        if o >> 11 == 0x14:
            return f"adr r{o >> 8 & 7}, {self.place(p.adr[a])}"
        if o >> 9 == 0x0E and o >> 3 & 7 == o & 7:      # "adds r0, r0, #1": gas would pick the other encoding
            return f".inst.n {o:#06x}  @ {self.t[o]}"
        return self.t[o]

    def instruction_arm(self, a):
        p, o = self.p, self.p.w(a)
        if o & 0x0E000000 == 0x0A000000:
            word = self.a[o].split()[0]
            return f"{word} " + self.place(a + 8 + signed(o & 0xFFFFFF, 24) * 4)
        if o & 0x0F3F0000 == 0x051F0000:
            c = a + 8 + (o & 0xFFF) * (1 if o >> 23 & 1 else -1)
            return re.sub(r"\[.*", self.place(c), self.a[o])
        return self.a[o]

    def data(self, a, end):
        """Data without a known structure, up to `end`: strings, pointers, then words and bytes."""
        d = self.p.d
        while a < end:
            self.put_label(a)
            m = re.compile(rb"[\x20-\x7e\t\n]{4,}\0").match(d, a, end)
            bound = min([e for e in self.labels if a < e < end], default=end)
            if m and m.end() <= bound:
                self.line(f".asciz {string(m[0][:-1])}")
                a = m.end()
            elif a % 2 == 0 and (m := re.compile(rb"(?:[\x20-\x7e\n]\0){2,}\0\0").match(d, a, bound)):
                text = m[0][:-2].decode("utf-16le")
                self.line(".hword " + ", ".join(str(ord(c)) for c in text + "\0") + f"  @ {text!r}")
                a = m.end()
            elif a % 4 == 0 and a + 4 <= bound:
                self.line(".word " + self.value(self, self.p.w(a), a))
                a += 4
            elif a % 2 == 0 and a + 2 <= bound:
                self.line(f".hword {self.p.h(a):#x}")
                a += 2
            else:
                self.line(f".byte {d[a]:#x}")
                a += 1

    def line(self, text):
        self.lines.append((self.here, "    " + text))

    def put_label(self, a):
        self.here = a
        self.lines.append((a, None))

    def write(self, start=0):
        """Return [(position, line)]. Two passes, the first one collects the labels."""
        for _ in range(3):
            before = len(self.labels)
            self.lines, self.unknown = [], []
            self.sweep(start)
            if len(self.labels) == before:
                break
        output = []
        for a, line in self.lines:
            if line is not None:
                output.append((a, line))
            elif a in self.names:
                output += [(a, ""), (a, self.names[a] + ":")]
            elif a in self.labels:
                output.append((a, f"{self.prefix}{a + self.p.base:08x}:"))
        return output

    def sweep(self, a):
        p, mode = self.p, None
        for switch, targets in p.switch.items():
            for c in targets:
                self.place(c)
        while a < p.end:
            self.put_label(a)
            if a in self.placements:
                n, lines = self.placements[a]
                if mode != "t":
                    self.line(".thumb")
                    mode = "t"
                for b in range(a + 1, a + n):           # other entries in the same body
                    if b in self.names:
                        self.line(f".set {self.names[b]}, . + {b - a}")
                for x in lines:
                    self.line(x)
                a += n
                continue
            if a in self.forced:
                n, text = self.forced[a]
                if ".arm" in text:
                    mode = "a"
                for x in text.split("\n"):
                    self.line(x)
                a += n
                continue
            k = self.nature[a]
            if k == "t" and a in p.thumb:
                if mode != "t":
                    self.line(".thumb")
                    mode = "t"
                self.line(self.instruction(a))
                a += p.thumb[a]
            elif k == "a" and a in p.arm:
                if mode != "a":
                    self.line(".arm")
                    mode = "a"
                self.line(self.instruction_arm(a))
                a += 4
            elif k == "m" and a in p.words:
                self.line(".word " + self.value(self, p.w(a), a))
                a += 4
            elif k == "c":
                x = next(x for x in p.switch if SWITCH[x][0] <= a < SWITCH[x][0] + SWITCH[x][1] * len(p.switch[x]))
                table, size, _ = SWITCH[x]
                for c in p.switch[x][(a - table) // size:]:
                    self.line(f"{'.byte' if size == 1 else '.hword'} ({self.place(c)} - {self.place(x)} - 4) / 2")
                    a += size
            elif k in ("t", "m", "a"):                  # half left by a body supplied before it
                self.line(f"{'.inst.n' if k == 't' else '.hword'} {p.h(a):#06x}  @ end of a "
                           + ("cut instruction" if k == "t" else "cut literal"))
                a += 2
            else:
                end = a + 1
                while end < p.end and self.nature[end] is None and end not in self.placements and end not in self.forced:
                    end += 1
                if set(p.d[a:end]) == {0} and end - a < 4 and a % 4:
                    self.line(f".space {end - a}")
                else:
                    if mode == "t" and p.h(a) == 0x46C0 and end - a == 2:
                        self.line("nop")
                    else:
                        self.unknown.append((a, end))
                        self.data(a, end)
                a = end


def string(payload):
    s = payload.decode("latin-1").replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n").replace("\t", "\\t").replace("\0", "\\000")
    return f'"{s}"'
