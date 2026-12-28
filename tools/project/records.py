"""Numeric records: items, equipment, character forms, scanner, enemies, levels.

`assets/records/<table>.csv`, one line per record. An `...image` column holds the name of an image of the
`images` family, a `..._text` column a text number. `preview` shows the English name and is not read back.
"""
import csv
import sys
from pathlib import Path
from struct import calcsize, error, pack_into, unpack_from

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import images  # noqa: E402

ASSETS, BASE, TEXTS = ROOT / "assets/records", 0x08000000, 0x0806BCE8

# table: (address, count, columns); column "form:name", x = address or bits in hexadecimal, p = image by name.
TABLES = {
    "items": (0x083BD2F8, 83, "B:flags B:byte_1 H:short_name_text H:name_text H:plural_text H:description_text H:word_10 "
               "i:width i:height x:attributes p:image i:small_width i:small_height x:small_attributes p:small_image "
               "i:price x:effect"),
    "equipment": (0x086F82EC, 162, "H:name_text H:description_text i:width i:height x:attributes p:image B:slot "
                    "B:level b:strength b:power b:endurance b:endurance_energy b:speed B:byte_27 i:experience i:price B:marks "
                    "B:byte_37 B:byte_38 B:byte_39 x:program"),
    "forms": (0x086B82EC, 54, "B:flags B:byte_1 H:name_text H:capitals_name_text H:word_6 x:factory B:character "
               "B:byte_13 H:graphic_record B:portrait_1 B:portrait_2 B:portrait_3 B:portrait_4 B:portrait_5 B:portrait_6 "
               "B:next B:fallback"),
    "scanner": (0x0874D380, 232, "H:name_text H:description_text i:graphic_record i:portrait i:enemy"),
    "enemies": (0x08711274, 150, "i:experience i:hp i:behavior B:level B:strength B:power B:defense B:blow_share "
                "B:energy_share B:byte_18 B:byte_19 x:reaction x:program"),
    "levels": (0x086B7084, 151, "I:experience"),
    "growth": (0x086B72E0, 8, "i:hp_spread i:hp_minimum i:hp_share_spread i:hp_share_minimum i:ep_spread i:ep_minimum "
                   "i:ep_share_spread i:ep_share_minimum"),
}


def columns(text):
    """[(struct format, name, category)] and size of a record."""
    out = [(("I" if c[0] in "xp" else c[0]), c[2:], c[0]) for c in text.split()]
    return out, calcsize("<" + "".join(c[0] for c in out))


def extract(rom):
    names = {a: n for n, a in images.addresses().items()}

    def text(n):
        a, out = unpack_from("<I", rom, TEXTS - BASE + 4 * n)[0] - BASE, ""
        while c := unpack_from("<H", rom, a + 2 * len(out))[0]:
            out += chr(c)
        return out

    ASSETS.mkdir(parents=True, exist_ok=True)
    for table, (address, count, description) in TABLES.items():
        fields, size = columns(description)
        named = next((k for k, c in enumerate(fields) if c[1] == "name_text"), None)
        with open(ASSETS / f"{table}.csv", "w", newline="", encoding="utf-8") as f:
            w = csv.writer(f, delimiter=";", lineterminator="\n")
            w.writerow(["number", *(["preview"] if named is not None else []), *(c[1] for c in fields)])
            for i in range(count):
                v = unpack_from("<" + "".join(c[0] for c in fields), rom, address - BASE + size * i)
                line = [f"{x:08x}" if c[2] == "x" else (names[x] if x else "") if c[2] == "p" else x
                         for x, c in zip(v, fields)]
                w.writerow([i, *([text(v[named])] if named is not None else []), *line])


def build():
    names, output = images.addresses(), []
    for table, (address, count, description) in TABLES.items():
        fields, size = columns(description)
        with open(ASSETS / f"{table}.csv", newline="", encoding="utf-8") as f:
            lines = list(csv.DictReader(f, delimiter=";"))
        if [l["number"] for l in lines] != [str(i) for i in range(count)]:
            raise ValueError(f"{table}.csv: {count} numbered lines expected")
        payload = bytearray(size * count)
        for i, l in enumerate(lines):
            place = size * i
            for form, name, category in fields:
                try:
                    v = int(l[name], 16) if category == "x" else (names[l[name]] if l[name] else 0) if category == "p" else int(l[name])
                    pack_into("<" + form, payload, place, v)
                except (ValueError, KeyError, error) as e:
                    raise ValueError(f"{table}.csv, line {i}, {name}: '{l[name]}' rejected ({e})") from None
                place += calcsize("<" + form)
        output.append((address, bytes(payload), table))
    return output
