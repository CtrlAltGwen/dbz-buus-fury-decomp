"""Texts and scripts: extraction, then rebuild without the cartridge.

    python3 tools/texts.py           build and print the sizes

assets/text/system.csv      texts of menus, places and items (table 0806BCE8)
assets/text/dialogues.csv   texts of the scripts: script, line, speaker, text
assets/text/scripts/*.txt   522 scripts (table 0879B704), fifty per file
data/texts/                 original places and original compressed streams
"""
import csv
import re
import sys
from bisect import bisect_right
from pathlib import Path
from struct import pack, unpack_from

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import assets
import expressions
import codec

BASE = 0x08000000
TEXTS, SCRIPTS, DATA = ROOT / "assets/text", ROOT / "assets/text/scripts", ROOT / "data/texts"
SYSTEM, TABLE_SYSTEM, SYSTEM_COUNT = 0x0805792C, 0x0806BCE8, 1534
SCENES, TABLE_SCRIPTS, SCRIPT_COUNT = 0x0877C510, 0x0879B704, 522
BANKS, TABLE_BANKS, BANK_COUNT = 0x0879BF2C, 0x087B5B64, 7
BANK_MAX = 32768                      # letters: the start of a text fits in 15 bits
KINDS = {0: "compute", 3: "panel", 4: "compute_compressed", 5: "text", 6: "values", 7: "jump"}
CODES = {name: kind for kind, name in KINDS.items()}


class Error(ValueError):
    pass


# --- 16-bit letters; \n, \v (next page), {cN} (color N) and {XXXX} for the rest ---

def readable(text):
    def one(m):
        t = m[0]
        if len(t) == 2:
            return f"{{c{ord(t[1])}}}"
        return {"\n": "\\n", "\v": "\\v"}.get(t) or f"{{{ord(t):04X}}}"
    return re.sub("\x08[\x01-\x07]|[\x01-\x1f\\\\{}\x7f-\xa0]", one, text)


def letters(text):
    def one(m):
        if m[1]:
            return "\x08" + chr(int(m[1]))
        if m[2]:
            return chr(int(m[2], 16))
        if m[0] in ("\\n", "\\v"):
            return "\n" if m[0] == "\\n" else "\v"
        raise Error(f"'{m[0]}' alone in {text[:40]!r} (write \\n, \\v, {{cN}} or {{XXXX}})")
    out = re.sub(r"\{c([1-7])\}|\{([0-9A-Fa-f]{4})\}|\\[nv]|[\\{}]", one, text.replace("\r", "").replace("\n", "\\n"))
    if "\0" in out or any(ord(c) > 0xFFFF for c in out):
        raise Error(f"forbidden letter in {text[:40]!r}")
    return out


def encode(text):
    return text.encode("utf-16-le", "surrogatepass")


def write_csv(path, header, lines):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(header)
        w.writerows(lines)


def read_csv(path):
    with path.open(encoding="utf-8-sig", newline="") as f:
        return list(csv.DictReader(f))


# --- Extraction ---

def extract(rom):
    word = lambda a: unpack_from("<I", rom, a - BASE)[0]

    def string(a):
        end = a - BASE
        while rom[end] or rom[end + 1]:
            end += 2
        return rom[a - BASE:end].decode("utf-16-le", "surrogatepass"), end + 2 + BASE

    write_csv(TEXTS / "system.csv", ("number", "text"),
               [(n, readable(string(word(TABLE_SYSTEM + 4 * n))[0])) for n in range(SYSTEM_COUNT)])

    banks, a = [], BANKS
    for n in range(BANK_COUNT):
        if word(TABLE_BANKS + 4 * n) != a:
            raise Error(f"bank {n}: unexpected place")
        data, end = codec.block(rom, a - BASE)
        banks.append(data.decode("utf-16-le", "surrogatepass"))
        a = end + BASE
    DATA.mkdir(parents=True, exist_ok=True)
    (DATA / "banks.bin").write_bytes(rom[BANKS - BASE:a - BASE])

    tables = [word(TABLE_SCRIPTS + 4 * n) for n in range(SCRIPT_COUNT)]
    citations = {}
    for a in range(BASE, BASE + len(rom) - 3, 4):
        v = word(a)
        if SCENES <= v < TABLE_SCRIPTS and not SCENES <= a < BANKS:
            citations.setdefault(v, []).append(a)

    places, stream, dialogues, files = [], bytearray(), [], {}
    a = SCENES                                              # commands follow one another, then comes their table
    for n, table in enumerate(tables):
        out = files.setdefault(n // 50, [])
        where = citations.get(table, [])
        out.append(f"script {n}" + (f"  # used at {', '.join(f'{x:08x}' for x in where[:4])}{'...' if len(where) > 4 else ''}"
                                    if where else ""))
        limite = tables[n + 1] if n + 1 < SCRIPT_COUNT else TABLE_SCRIPTS
        line = 0
        while True:
            v = word(table + 4 * line)
            if v >= 65536 and not a <= v < table:           # first command of the next script
                break
            if v < 65536:
                # A table always ends with a result: the next word is a command if a later line points to it.
                if table + 4 * line >= start_next(word, tables, n):
                    break
                out.append(f"  {line}: end {v}")
                line += 1
                continue
            following, kind, who = unpack_from("<HBB", rom, v - BASE)
            p, code, compressed = v - BASE + 4, None, 0
            head = f"  {line}: {KINDS[kind]} next={following}"
            if kind == 0:
                code, p = expressions.disassemble(rom, v - BASE + 3)
            elif kind == 4:
                plain, p = codec.decode(rom, p, 2048)
                code, rest = expressions.disassemble(plain)
                if rest != len(plain):
                    raise Error(f"script {n}, line {line} : {len(plain) - rest} bytes after the expression")
                compressed = p - (v - BASE + 4)
                stream += rom[v - BASE + 4:p]
            elif kind == 7:
                head += f" to={tables.index(word(v + 4))}"
                p += 4
            else:
                if kind == 3:
                    text, p = string(v + 4)
                    p -= BASE
                else:
                    x, p = word(v + 4), p + 4
                    start = x >> 6 & 0x7FFF
                    text = banks[x & 63][start:start + (x >> 21)]
                    if kind == 6:
                        code, p = expressions.disassemble(rom, p)
                plain = readable(text)
                dialogues.append((n, line, who, plain))
                note = f"  # {plain[:90]}{'...' if len(plain) > 90 else ''}"
            if who and kind in (4, 7):
                raise Error(f"script {n}, line {line}: byte 3 unknown")
            out.append(head + (" {" if code is not None else "") + (note if kind in (3, 5, 6) else ""))
            if code is not None:
                out += ["      " + l for l in code] + ["  }"]
            if v - a > 3 or any(rom[a - BASE:v - BASE]):
                raise Error(f"script {n}, line {line}: unknown bytes before {v:08x}")
            places.append((n, line, f"{v:08x}", compressed))
            a = p + BASE
            line += 1
        if table - a > 3 or any(rom[a - BASE:table - BASE]):
            raise Error(f"script {n}: unknown bytes before {table:08x}")
        places.append((n, "table", f"{table:08x}", 0))
        a = table + 4 * line
        out.append("")
    if a != TABLE_SCRIPTS:
        raise Error(f"scripts: unexpected end at {a:08x}")
    SCRIPTS.mkdir(parents=True, exist_ok=True)
    for f in SCRIPTS.glob("*.txt"):
        f.unlink()
    for k, lines in files.items():
        (SCRIPTS / f"{50 * k:03d}-{min(50 * k + 49, SCRIPT_COUNT - 1):03d}.txt").write_text("\n".join(lines), encoding="utf-8")
    write_csv(TEXTS / "dialogues.csv", ("script", "line", "who", "text"), dialogues)
    write_csv(DATA / "places.csv", ("script", "line", "address", "compressed"), places)
    (DATA / "stream.bin").write_bytes(stream)


def start_next(word, tables, n):
    """First command of the next script, which ends table n."""
    if n + 1 == len(tables):
        return TABLE_SCRIPTS
    a = tables[n + 1]
    while word(a) < 65536:
        a += 4
    return min(word(a), tables[n + 1])


# --- Build ---

HEAD = re.compile(r"  (\d+): (\w+)((?: \w+=\d+)*)( \{)?\s*(?:#.*)?$")


def read_scripts():
    """[[(kind, {field: value}, code or None) or a result]] by script number."""
    scripts = {}
    for path in sorted(SCRIPTS.glob("*.txt")):
        lines, i, script = path.read_text(encoding="utf-8").splitlines(), 0, None
        while i < len(lines):
            l, here = lines[i], f"{path.name}, line {i + 1}"
            i += 1
            if not l.strip() or l.lstrip().startswith("#"):
                continue
            if m := re.match(r"script (\d+)\s*(?:#.*)?$", l):
                if int(m[1]) in scripts:
                    raise Error(f"{here}: script {m[1]} duplicated")
                script = scripts[int(m[1])] = []
                continue
            end = re.match(r"  (\d+): end (\d+)\s*(?:#.*)?$", l)
            m = end or HEAD.match(l)
            if not m or script is None or int(m[1]) != len(script):
                raise Error(f"{here}: not understood or wrongly numbered: {l.strip()[:60]!r}")
            if end:
                if int(m[2]) > 65535:
                    raise Error(f"{here}: result too large")
                script.append(int(m[2]))
                continue
            fields, code = {k: int(v) for k, v in (c.split("=") for c in m[3].split())}, None
            if m[2] not in CODES or set(fields) - {"next", "to"} or "next" not in fields:
                raise Error(f"{here}: unknown command or extra field")
            if m[4]:
                start = i
                while i < len(lines) and lines[i].rstrip() != "  }":
                    i += 1
                if i == len(lines):
                    raise Error(f"{here}: '}}' missing, alone on its line after two spaces")
                try:
                    code = expressions.assembler("\n".join(lines[start:i]))
                except expressions.Error as e:
                    raise Error(f"{here} : {e}") from None
                i += 1
            kind = CODES[m[2]]
            if (code is not None) != (kind in (0, 4, 6)) or ("to" in fields) != (kind == 7):
                raise Error(f"{here}: block or 'to' missing or unexpected")
            script.append((kind, fields, code))
    if sorted(scripts) != list(range(SCRIPT_COUNT)):
        raise Error(f"scripts 0 to {SCRIPT_COUNT - 1} expected")
    return [scripts[n] for n in range(SCRIPT_COUNT)]


class Banks:
    """Texts in the order of their first appearance, each one once."""

    def __init__(self):
        self.texts, self.places = [""], {}

    def arrange(self, text):
        if text not in self.places:
            if len(text) > 2047:
                raise Error(f"text of {len(text)} letters, 2047 at most: {text[:40]!r}")
            if len(self.texts[-1]) + len(text) > BANK_MAX:
                self.texts.append("")
            self.places[text] = (len(self.texts) - 1) | len(self.texts[-1]) << 6 | len(text) << 21
            self.texts[-1] += text
        return self.places[text]

    def build(self):
        if len(self.texts) > 64:                       # 6-bit bank number
            raise Error(f"dialogues: {len(self.texts)} banks, 64 at most")
        origin, formers, a = (DATA / "banks.bin").read_bytes(), {}, 0
        while a < len(origin):
            data, end = codec.block(origin, a)
            formers[data] = origin[a:end]
            a = end
        blocks = [formers.get(encode(t)) or codec.encode_block(encode(t)) for t in self.texts]
        out, table, a = [], [], BANKS
        for n, b in enumerate(blocks):
            table.append(a if a + len(b) <= TABLE_BANKS else assets.fresh())
            out.append((table[-1], b, f"dialogues/bank {n}"))
            if table[-1] == a:
                a += len(b)
        out.append((a, bytes(TABLE_BANKS - a), "dialogues/rest"))
        table += [table[-1]] * (BANK_COUNT - len(table))
        return out + [(TABLE_BANKS, pack(f"<{len(table)}I", *table), "dialogues/table")]


def build_system():
    lines = read_csv(TEXTS / "system.csv")
    if [int(l["number"]) for l in lines] != list(range(SYSTEM_COUNT)):
        raise Error(f"system.csv: numbers 0 to {SYSTEM_COUNT - 1} expected")
    body, table, outside, place = bytearray(), [], [], TABLE_SYSTEM - SYSTEM
    for l in lines:
        text = encode(letters(l["text"])) + b"\0\0"
        if len(body) + len(text) <= place:
            table.append(SYSTEM + len(body))
            body += text
        else:
            table.append(assets.fresh())
            outside.append((table[-1], text, f"system/{l['number']}"))
    return [(SYSTEM, bytes(body).ljust(place, b"\0"), "system/texts"), *outside,
            (TABLE_SYSTEM, pack(f"<{SYSTEM_COUNT}I", *table), "system/table")]


def build_scripts():
    scripts, places, stream, p = read_scripts(), {}, {}, 0
    origin = (DATA / "stream.bin").read_bytes()
    for l in read_csv(DATA / "places.csv"):
        key = int(l["script"]), l["line"]
        places[key], n = int(l["address"], 16), int(l["compressed"])
        if n:
            stream[key], p = origin[p:p + n], p + n
    tables = [places[n, "table"] for n in range(SCRIPT_COUNT)]
    order = sorted(places.values()) + [TABLE_SCRIPTS]
    dialogues = {}
    for l in read_csv(TEXTS / "dialogues.csv"):
        dialogues[int(l["script"]), int(l["line"])] = int(l["who"]), letters(l["text"])
    banks, out = Banks(), []

    def put(key, data, what):
        a = places.setdefault(key, 0) or assets.fresh()                 # line added to the script
        places[key] = a
        free = order[bisect_right(order, a)] - a if a < TABLE_SCRIPTS else 0
        out.append((a, data.ljust(free, b"\0"), what))

    for n, script in enumerate(scripts):
        words = []
        for i, command in enumerate(script):
            if isinstance(command, int):
                words.append(command)
                continue
            what, key = f"scripts/{n}, line {i}", (n, str(i))
            kind, fields, code = command
            who, body = 0, b""
            if kind in (3, 5, 6):
                if (n, i) not in dialogues:
                    raise Error(f"{what}: missing from dialogues.csv")
                who, text = dialogues.pop((n, i))
                body = encode(text) + b"\0\0" if kind == 3 else pack("<I", banks.arrange(text)) + (code or b"")
            elif kind == 7:
                if fields["to"] >= SCRIPT_COUNT:
                    raise Error(f"{what}: script {fields['to']} unknown")
                body = pack("<I", tables[fields["to"]])
            elif kind == 4:
                if len(code) > 2048:
                    raise Error(f"{what} : {len(code)} bytes once decompressed, 2048 at most")
                former = stream.get(key)
                loaded = former and codec.decode(former, 0, 2048)
                body = former if loaded and loaded[0] == code else codec.encode(code)
            if not (fields["next"] < 65536 and who < 256):
                raise Error(f"{what}: 'next' or 'who' too large")
            head = pack("<HB", fields["next"], kind)
            put(key, head + (code if kind == 0 else bytes((who,)) + body), what)
            words.append(places[key])
        put((n, "table"), pack(f"<{len(words)}I", *words), f"scripts/{n}, table")
    if dialogues:
        raise Error(f"dialogues.csv: {len(dialogues)} lines without a command, including script {next(iter(dialogues))}")
    out.append((TABLE_SCRIPTS, pack(f"<{SCRIPT_COUNT}I", *tables), "scripts/table"))
    return out + banks.build()


def build():
    return sorted(build_system() + build_scripts())


if __name__ == "__main__":
    try:
        pieces = build()
    except Error as e:
        sys.exit(f"texts: {e}")
    wrong = 0
    if "--check" in sys.argv:
        rom = codec.read_rom()
        for a, d, name in pieces:
            if rom[a - BASE:a - BASE + len(d)] != d:
                wrong += 1
                print(f"different: {a:08x} {name}")
    print(f"{len(pieces)} pieces, {sum(len(d) for _, d, _ in pieces)} bytes, {wrong} different")
    sys.exit(bool(wrong))
