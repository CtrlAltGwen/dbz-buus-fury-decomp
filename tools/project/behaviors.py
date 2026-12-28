"""Enemy behaviors: rules and reactions.

assets/behaviors/rules.txt        one rule per line: `r_<address>: word word ...`, read by the build
assets/behaviors/behaviors.csv    number, rule and reaction, read by the build; `enemy` is a reminder
assets/behaviors/trees.txt        each behavior unfolded, by enemy; never read back

A rule can change length, and new ones can be added under a new name (`n_my_name: ...`, used the same way).
tools/assets.py stores them elsewhere.

A word is the name of a C function, another rule (`r_...`), a data address (`@...`), a decimal number or `0x...`.
"""
import csv
import re
import sys
from collections import Counter
from pathlib import Path
from struct import iter_unpack, pack, unpack_from

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import assets  # noqa: E402

BASE = 0x08000000
START, TABLE, END = 0x086FDA00, 0x0870F514, 0x08711274
DATA = 0x08055000, 0x087B89A8
FOLDER = ROOT / "assets/behaviors"
RECORDS = ROOT / "assets/records"


def names():
    """{odd address: name} of the functions whose name is unique."""
    everyone = assets.functions()
    amount = Counter(everyone.values())
    return {a | 1: n if amount[n] == 1 else f"{n}@{a:08x}" for a, n in everyone.items()}


def write(v, functions, starts):
    if v in functions:
        return functions[v]
    if v in starts:
        return f"r_{v:08x}"
    if DATA[0] <= v < DATA[1]:
        return f"@{v:08x}"
    s = v - (v >> 31 << 32)
    return str(s) if abs(s) < 0x10000 else f"0x{v:08x}"


def read(word, addresses, starts, where):
    if word in addresses:
        return addresses[word]
    if word in starts:
        return starts[word]
    try:
        if word[0] == "@":
            return int(word[1:], 16)
        return int(word, 0) & 0xFFFFFFFF
    except ValueError:
        pass
    sys.exit(f"{where}: '{word}' is not a function, a rule or a number")


def enemies():
    """{behavior number: enemy name}: a kind runs from its first number to that of the next kind."""
    lines = list(csv.DictReader(open(RECORDS / "enemies.csv", encoding="utf-8"), delimiter=";"))
    who = {}
    for r in csv.DictReader(open(RECORDS / "scanner.csv", encoding="utf-8"), delimiter=";"):
        if r["preview"] not in who.setdefault(int(r["enemy"]), []):
            who[int(r["enemy"])].append(r["preview"])
    firsts = {}
    for r in lines:
        firsts.setdefault(int(r["behavior"]), []).append(int(r["number"]))
    out, name = {}, ""
    for i in range((END - TABLE) // 8):
        if i in firsts:
            name = " / ".join(dict.fromkeys(f"{', '.join(who.get(g, [])) or 'unnamed'} (kind {g})" for g in firsts[i]))
        out[i] = name
    return out


def extract(rom):
    words = [v for v, in iter_unpack("<I", rom[:DATA[1] - BASE])]
    starts = sorted({START} | {v for v in words if START <= v < TABLE and not v & 3})
    functions, known = names(), set(starts)

    def block(a, b):
        return [write(v, functions, known) for v, in iter_unpack("<I", rom[a - BASE:b - BASE])]
    blocks = {a: block(a, b) for a, b in zip(starts, starts[1:] + [TABLE])}
    FOLDER.mkdir(parents=True, exist_ok=True)
    (FOLDER / "rules.txt").write_text("".join(f"r_{a:08x}: {' '.join(m)}\n" for a, m in blocks.items()), "utf-8")
    who = enemies()
    pairs = [block(a, a + 8) for a in range(TABLE, END, 8)]
    with open(FOLDER / "behaviors.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, delimiter=";", lineterminator="\n")
        w.writerow(["number", "rule", "reaction", "enemy"])
        w.writerows([i, *p, who[i]] for i, p in enumerate(pairs))

    def outside(word):
        """Rule stored elsewhere: its function, and its values as long as they do not run into the next one."""
        a = int(word[1:], 16) - BASE
        return write(unpack_from("<I", rom, a)[0], functions, known)

    def tree(word, margin, out, seen):
        if word[:2] == "r_":
            a = int(word[2:], 16)
            m = blocks[a]
            children = [x for x in m[1:] if x[0] == "@" or x[:2] == "r_"]
            own = [x for x in m if x not in children and x != "0"]
            out.append("  " * margin + " ".join(own or ["empty"]))
            if a in seen:
                out[-1] += " (loop)"
                return
            for x in children:
                tree(x, margin + 1, out, seen | {a})
        elif word[0] == "@":
            out.append("  " * margin + f"{outside(word)} ({word})")
        else:
            out.append("  " * margin + word)
    out, before = ["# Unfolded behaviors, one indent per level. Written by the extraction, never read back.", ""], None
    for i, (rule, reaction) in enumerate(pairs):
        if who[i] != before:
            before = who[i]
            out += [f"## {before or 'before the first kind'}", ""]
        out.append(f"[{i}]")
        tree(rule, 1, out, frozenset())
        out.append("  reaction")
        tree(reaction, 2, out, frozenset())
        out.append("")
    (FOLDER / "trees.txt").write_text("\n".join(out), "utf-8")


def build():
    lines = [(k, line.split("#")[0].split()) for k, line in
              enumerate((FOLDER / "rules.txt").read_text("utf-8").splitlines(), 1)]
    lines = [(k, m) for k, m in lines if m]
    addresses = {n: a for a, n in names().items()}
    starts, out = {}, []
    for k, (name, *words) in lines:
        if not re.fullmatch(r"r_[0-9a-f]{8}:|n_\w+:", name) or name[:-1] in starts or not words:
            sys.exit(f"rules.txt line {k}: '{name}' expected as r_<address>: or n_<name>:, only once")
        starts[name[:-1]] = int(name[2:-1], 16) if name[0] == "r" else assets.fresh()
    for k, (name, *words) in lines:
        out.append((starts[name[:-1]], b"".join(pack("<I", read(m, addresses, starts, f"rules.txt line {k}")) for m in words), name[:-1]))
    pairs = list(csv.DictReader(open(FOLDER / "behaviors.csv", encoding="utf-8"), delimiter=";"))
    if len(pairs) != (END - TABLE) // 8 or any(int(p["number"]) != i for i, p in enumerate(pairs)):
        sys.exit(f"behaviors.csv: {(END - TABLE) // 8} lines expected, in order")
    out.append((TABLE, b"".join(pack("<I", read(p[c], addresses, starts, f"behavior {p['number']}"))
                                for p in pairs for c in ("rule", "reaction")), "table"))
    return out
