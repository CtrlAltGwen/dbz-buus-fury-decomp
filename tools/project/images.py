"""Still images and interface: screens, portraits, items, menus, fonts.

python3 tools/assets.py --extract images   extract assets/images/ and data/images/ (cartridge required)
python3 tools/images.py                    summarize what `build()` returns

Sources read by the build:
  data/images/resources.csv    one line per image, palette, cell map or font: address, form, file
  data/images/tables.txt       descriptor tables, with pointers written by name
  data/images/origin.bin       original bytes of the images, cells and palettes
  assets/images/               indexed PNG, palettes, cell maps and fonts as CSV
"""
import csv, struct, sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import codec

BASE = codec.BASE
DATA, ASSETS = ROOT / "data/images", ROOT / "assets/images"
FIELDS = ["address", "name", "coding", "form", "width", "height", "views", "bytes", "palette",
          "file", "x", "y", "place", "origin", "length"]
# coding: "half" uncompressed, 4 bits per pixel (16 colors); "block" header (format, size) then stream; "stream" without header; "raw"; "buffer"
#         16-bit width and height, then pixels.
# form:   "lines" pixels line by line; "tiles" views side by side, each made of 8 x 8 tiles;
#         "cells" halfwords as CSV; "palette" BGR555; "palette24" red, green, blue; "font".

BACKGROUND, SCENERY, SPRITES = "palette-background", "palette-items", "palette-items"
PALETTES = {BACKGROUND: 0x0805632c, SCENERY: 0x0805652c}
# Fonts: structure (letters, width beyond 254). The letters come first, except for the error screen.
FONTS = {"font-small": 0x0807012c, "font-buttons": 0x0806e050, "font-dialogue": 0x0806ee6c,
           "font-digits": 0x0806f150, "font-time": 0x0806f4f4, "font-error": 0x087b5ba4}
PORTRAITS = 0x086f393c


# --- Pixels ---

def to_lines(payload, width, height, views=1):
    """Views made of 8 x 8 tiles stored one after another -> pixels line by line, views side by side."""
    total = width * views
    output, at = bytearray(total * height), 0
    for v in range(views):
        for y in range(0, height, 8):
            for x in range(v * width, (v + 1) * width, 8):
                for k in range(8):
                    p = (y + k) * total + x
                    line = payload[at:at + 8]
                    output[p:p + len(line)] = line
                    at += 8
    return bytes(output)


def to_tiles(pixels, width, height, views=1):
    total = width * views
    return b"".join(pixels[(y + k) * total + x:(y + k) * total + x + 8]
                    for v in range(views) for y in range(0, height, 8)
                    for x in range(v * width, (v + 1) * width, 8) for k in range(8))


def unfold(payload):
    """4-bit pixels, the first in the low half -> one byte per pixel."""
    return bytes(v for o in payload for v in (o & 15, o >> 4))


def colors(payload):
    """BGR555 palette -> list of 8-bit triplets, as a PNG stores them."""
    output = []
    for (v,) in struct.iter_unpack("<H", payload):
        output.append(tuple(c << 3 | c >> 2 for c in (v & 31, v >> 5 & 31, v >> 10 & 31)))
    return output + [(0, 0, 0)] * (256 - len(output))


def flat(palette):
    return [c for triplet in palette for c in triplet]


# --- Text tables ---

def read_tables(text):
    """[(address, name, lines)]. A table starts with "@address name"."""
    tables = []
    for number, line in enumerate(text.splitlines(), 1):
        line = line.split("#")[0].split()
        if not line:
            continue
        if line[0][0] == "@":
            tables.append((int(line[0][1:], 16), line[1], []))
        else:
            tables[-1][2].append((number, line))
    return tables


def all_tables():
    return [t for t in read_tables((DATA / "tables.txt").read_text("utf-8"))]


def assembler(lines, names):
    """"=name" or "=name+n": address; "h:n", "b:n": 16 and 8 bits; "code:n": game function;
    lines "cells ..." (halfwords) and "bytes ..." in hexadecimal; any other number takes 32 bits."""
    output = bytearray()
    for number, words in lines:
        try:
            if words[0] == "cells":
                output += b"".join(struct.pack("<H", int(m, 16)) for m in words[1:])
                continue
            if words[0] == "bytes":
                output += bytes.fromhex("".join(words[1:]))
                continue
            if words[0] == "align":
                output += bytes(-len(output) % 4)
                continue
            for m in words:
                if m[0] == "=":
                    name, _, plus = m[1:].partition("+")
                    if name not in names:
                        raise ValueError(f"unknown name: {name}")
                    output += struct.pack("<I", names[name] + int(plus or "0", 0))
                elif m[:5] == "code:":
                    output += struct.pack("<I", int(m[5:], 16))
                elif m[:2] == "h:":
                    output += struct.pack("<H", int(m[2:], 0) & 0xffff)
                elif m[:2] == "b:":
                    output += struct.pack("<B", int(m[2:], 0) & 0xff)
                else:
                    output += struct.pack("<I", int(m, 0) & 0xffffffff)
        except (ValueError, struct.error) as e:
            raise ValueError(f"line {number} : {e}") from None
    return bytes(output)


# --- Build ---

class Source:
    """Resource files, each read only once."""

    def __init__(self):
        with open(DATA / "resources.csv", newline="", encoding="utf-8") as f:
            self.lines = list(csv.DictReader(f, delimiter=";"))
        for r in self.lines:
            r["address"] = int(r["address"], 16)
            for c in ("width", "height", "views", "bytes", "x", "y", "place", "origin", "length"):
                r[c] = int(r[c] or 0)
        self.origin = (DATA / "origin.bin").read_bytes()
        self.images, self.palettes = {}, {}
        for r in self.lines:
            if r["form"] == "palette":
                current = colors(read_palette(ASSETS / r["file"]))
                self.palettes[r["name"]] = [current, colors(self.bytes_origin(r))]
        for r in self.lines:                       # a sheet has a single palette
            if r["file"].endswith(".png") and r["form"] != "font":
                self.images.setdefault(r["file"], r["palette"])

    def bytes_origin(self, r):
        return self.origin[r["origin"]:r["origin"] + r["length"]]

    def image(self, source_file):
        """(width, indices or None, triplets) of a sheet."""
        if isinstance(self.images[source_file], str):
            im = Image.open(ASSETS / source_file)
            known = self.palettes[self.images[source_file]]
            indices = None
            if im.mode == "P":
                p = (im.getpalette("RGB") + [0] * 768)[:768]
                if any(p == flat(c) for c in known):
                    indices = im.tobytes()
            rgb = None if indices else im.convert("RGB").tobytes()
            self.images[source_file] = (im.width, im.height, indices, rgb, known[0])
        return self.images[source_file]

    def pixels(self, r, before):
        """Indices of a resource. In a PNG whose palette changed, each pixel is found again by its color: the
        original index if it has the same color, otherwise the first one that does."""
        total, height = r["width"] * r["views"], r["height"]
        width, top, indices, rgb, palette = self.image(r["file"])
        if r["x"] + total > width or r["y"] + height > top:
            raise ValueError(f"{r['file']}: image too small for {r['name']}")
        starts = [(r["y"] + y) * width + r["x"] for y in range(height)]
        if indices:
            return b"".join(indices[d:d + total] for d in starts)
        rank = {}
        for i, c in enumerate(palette):
            rank.setdefault(c, i)
        output = bytearray()
        for y, d in enumerate(starts):
            for x in range(total):
                c = tuple(rgb[3 * (d + x):3 * (d + x) + 3])
                if palette[before[len(output)]] == c:
                    output.append(before[len(output)])
                elif c in rank:
                    output.append(rank[c])
                else:
                    raise ValueError(f"{r['file']}: color {c} missing from {r['palette']} at "
                                     f"({r['x'] + x}, {r['y'] + y})")
        return bytes(output)


def read_palette(path):
    output = b""
    with open(path, newline="", encoding="utf-8") as f:
        for l in csv.DictReader(f, delimiter=";"):
            r, v, b = int(l["red"]), int(l["green"]), int(l["blue"])
            if max(r, v, b) > 31 or min(r, v, b) < 0:
                raise ValueError(f"{path.name}: component outside 0 to 31, index {l['index']}")
            output += struct.pack("<H", r | v << 5 | b << 10 | int(l["bit15"]) << 15)
    return output


def read_palette24(path):
    with open(path, newline="", encoding="utf-8") as f:
        return bytes(int(l[c]) for l in csv.DictReader(f, delimiter=";") for c in ("red", "green", "blue"))


def read_cells(path):
    with open(path, newline="", encoding="utf-8") as f:
        return b"".join(struct.pack("<H", int(c, 16)) for l in csv.reader(f, delimiter=";") for c in l)


def read_font(path):
    """PNG of 16 x 16 letters and CSV (code, width, same letter as) -> bytes of the font.
    256 letter ranks as halfwords, then for each letter: width, one 16-bit column per pixel, zero."""
    im = Image.open(path).convert("L")
    stride, points = im.width // 16, im.load()
    ranks, sequence = [0] * 256, []
    with open(path.with_suffix(".csv"), newline="", encoding="utf-8") as f:
        lines = list(csv.DictReader(f, delimiter=";"))
    for l in lines:
        code, width = int(l["code"], 16), int(l["width"])
        if width >= stride:
            raise ValueError(f"{path.name}: letter {code:02x} too wide ({width}, {stride - 1} at most)")
        ranks[code] = 256 + len(sequence)
        x, y = code % 16 * stride, code // 16 * 16
        sequence += [width] + [sum(1 << k for k in range(16) if points[x + i, y + k] > 127)
                              for i in range(width)] + [0]
    for l in lines:
        for c in l["same"].split():
            ranks[int(c, 16)] = ranks[int(l["code"], 16)]
    return struct.pack(f"<{256 + len(sequence)}H", *ranks, *sequence)


def encode(payload, r):
    if not hasattr(codec, "encode"):
        raise ValueError(f"{r['name']} was edited: codec.encode is required")
    stream = codec.encode(payload)
    reread = codec.decode(stream)
    if not reread or reread[0] != payload:
        raise ValueError(f"{r['name']}: the encoded stream does not read back")
    return stream


def bytes_resource(source, r):
    path, form, coding = ASSETS / r["file"], r["form"], r["coding"]
    if form == "palette":
        return read_palette(path)
    if form == "palette24":
        return read_palette24(path)
    if form == "font":
        return read_font(path)
    origin = source.bytes_origin(r)
    if coding == "block":
        before = codec.block(origin, 0)[0]
    elif coding == "stream":
        before = codec.decode(origin)[0]
    else:
        before = origin[4:] if coding == "buffer" else unfold(origin) if coding == "half" else origin
    if form == "cells":
        payload = read_cells(path)
        if len(payload) != r["bytes"]:
            raise ValueError(f"{r['file']} : {len(payload)} cell bytes instead of {r['bytes']}")
    else:
        view_shape = r["width"], r["height"], r["views"]
        lines_before = to_lines(before, *view_shape) if form == "tiles" else before
        payload = source.pixels(r, lines_before)
        if form == "tiles":
            payload = to_tiles(payload, *view_shape)[:r["bytes"]]
    if coding == "half":
        if max(payload) > 15:
            raise ValueError(f"{r['name']}: 16-color image, indices 0 to 15 only")
        return bytes(a | b << 4 for a, b in zip(payload[::2], payload[1::2]))
    if coding == "raw":
        return payload
    if coding == "buffer":
        return struct.pack("<HH", r["width"], r["height"]) + payload
    if payload == before:
        return origin                              # unchanged: original bytes
    if coding == "stream":
        return encode(payload, r)
    return struct.pack("<iI", struct.unpack_from("<i", origin)[0] or 1, len(payload)) + encode(payload, r)


def addresses(source=None, tables=None):
    """{name: address} of the whole family, for the tables of other modules."""
    source, tables, names = source or Source(), tables or all_tables(), {}
    for address, name in [(r["address"], r["name"]) for r in source.lines] + [t[:2] for t in tables]:
        if name in names:
            raise ValueError(f"duplicate name: {name}")
        names[name] = address
    return names


def build():
    """Sorted [(address, bytes, name)], without reading the cartridge."""
    source, tables = Source(), all_tables()
    names, pieces = addresses(source, tables), []
    for r in source.lines:
        payload = bytes_resource(source, r)
        pieces.append((r["address"], payload.ljust(r["place"], b"\0"), r["name"]))
    pieces += [(address, assembler(lines, names), name) for address, name, lines in tables]
    return sorted(pieces)


# --- Extraction ---

class Survey:
    """Resources and tables found by following the addresses of the game."""

    def __init__(self, rom):
        self.rom, self.resources, self.names, self.tables = rom, [], {}, []

    def word(self, address):
        return struct.unpack_from("<I", self.rom, address - BASE)[0]

    def words(self, address, n, form="I"):
        return struct.unpack_from(f"<{n}{form}", self.rom, address - BASE)

    def add(self, address, name, coding, form, width, height, sheet, palette=SCENERY, views=1, payload=0):
        if address in self.names:                    # shared image: the first one is enough
            return
        at, size = address - BASE, payload or width * height * views
        if coding == "block":
            content, end = codec.block(self.rom, at)
        elif coding == "stream":
            content, end = codec.decode(self.rom, at)
        elif coding == "buffer":
            assert struct.unpack_from("<HH", self.rom, at) == (width, height), name
            content, end = self.rom[at + 4:at + 4 + size], at + 4 + size
        elif coding == "half":
            content, end = unfold(self.rom[at:at + size // 2]), at + size // 2
        else:
            content, end = self.rom[at:at + size], at + size
        assert len(content) == size, f"{name} : {len(content)} bytes, {size} expected"
        self.names[address] = name
        self.resources.append(dict(
            address=address, name=name, coding=coding, form=form, width=width, height=height, views=views,
            bytes=size, palette=palette, file=sheet, x=0, y=0, place=end - at, content=content,
            raw=b"" if form in ("font", "palette24") else self.rom[at:end]))

    def table(self, address, name, lines, comment=""):
        """lines: templates, one per line, where "p" is a pointer, "w" a number, "x" a hexadecimal number,
        "f" a function, "h" 16 bits and "b" 8 bits."""
        text, at = ([f"# {comment}"] if comment else []) + [f"@{address:08x} {name}"], address - BASE
        for template in lines:
            words = []
            for letter in template:
                form = {"h": "h", "b": "B", "w": "i"}.get(letter, "I")
                v, = struct.unpack_from("<" + form, self.rom, at)
                at += struct.calcsize(form)
                if letter == "p" and v:
                    words.append(("=", v))
                else:
                    words.append({"h": f"h:{v}", "b": f"b:{v}", "x": f"0x{v:08x}", "f": f"code:{v:08x}" if v else "0"}
                                .get(letter, str(v)))
            text.append(words)
        self.names[address] = name
        self.tables.append((address, text))
        return at + BASE

    def write_tables(self, tables):
        output = []
        for _, text in sorted(tables, key=lambda t: t[0]):
            for line in text:
                if isinstance(line, str):
                    output.append(line)
                else:
                    output.append("    " + " ".join(m if isinstance(m, str) else "=" + self.names[m[1]]
                                                    for m in line))
            output.append("")
        return "\n".join(output)


def states(r, address, name, width, height, sheet, palette=SCENERY):
    """List "count, pointers" of streams without header."""
    n = r.word(address)
    for i, a in enumerate(r.words(address + 4, n)):
        r.add(a, f"{name}-{i}", "stream", "lines", width, height, sheet, palette)
    r.table(address, name, ["w"] + ["p" * n])


def survey_screens(r):
    for a, name, palette in ((0x08055620, "legal-notice", SCENERY), (0x083be3d4, "title", SCENERY), (0x086f9ec8, "atari", SCENERY),
                            (0x086fa398, "funimation", SCENERY), (0x086fabf4, "webfoot", SCENERY),
                            (0x087319e0, "database", SCENERY), (0x08732384, "map-character", BACKGROUND)):
        r.add(a, f"screen-{name}", "block", "lines", 240, 160, f"screens/{name}.png", palette)
    r.add(0x08732604, "screen-world-map", "block", "tiles", 240, 160, "screens/world-map.png", BACKGROUND)


def survey_menus(r):
    menu, sprite = "menus/items.png", "menus/sprites.png"

    def A(a, name, width, height, coding="block", form="lines", sheet=menu, palette=SCENERY, views=1):
        r.add(a, name, coding, form, width, height, sheet, palette, views)
    # Dialogue windows: WindowStyle +16.
    for i in range(2):
        A(r.word(0x08071740 + 20 * i), f"window-{i}", 160, 64)
    r.table(0x08071730, "windows", ["wwwwp"] * 2, "Windows: lines, width, place of the text, image (0800AE74).")
    A(0x0807248c, "banner-title", 240, 16)
    A(0x086b7e8c, "main", 16, 16)
    for i, a in enumerate(r.words(0x086b8028, 3)):
        A(a, f"icon-goal-{i}", 16, 16)
    r.table(0x086b8028, "icons-goals", ["ppp"], "Journal icons (08014000).")
    A(0x086b8294, "bars-hp-ep", 53, 9)
    A(0x0874f058, "frame-technique", 24, 11)
    for i, name in enumerate(("a", "b", "top", "bottom", "left", "right", "l", "r")):
        width, height = r.rom[0x6b77a4 + 12 * i + 4:0x6b77a4 + 12 * i + 6]
        a = r.word(0x086b77a4 + 12 * i + 8)
        states(r, a, f"key-{name}", width, height, "menus/keys.png")
    r.table(0x086b77a4, "keys", ["hhbbhp"] * 8,
            "Drawn keys: number, hardware mask, size, images released, pressed, off (08013E64).")
    r.table(0x0874ea68, "keys-fusion", ["pppppp"], "Keys asked by the fusion dance (08028144).")
    for i, a in enumerate(r.words(0x08758208, 8)):
        A(a, f"piece-{i}", 64, 64, "stream", sheet="menus/piece.png")
    r.table(0x08758208, "pieces", ["p" * 8], "Piece of scenery that spins or disappears (08030AB0).")

    # Sprites, by tiles.
    def S(a, name, width, height, views=1, coding="raw", sheet=sprite):
        A(a, name, width, height, coding, "tiles", sheet, SCENERY, views)
    for i, a in enumerate(r.words(0x086b8128, 5)):
        S(a, f"bubble-{i}", 8, 8, r.word(a + 4) // 64, "block")
    r.table(0x086b8128, "bubbles", ["ppppp"], "Bubbles above an actor (080162CC).")
    S(0x080725f0, "point-anchor", 8, 8, 2)
    S(0x0874cf2c, "map-markers", 8, 8, 4)
    S(0x0874d044, "map-sight", 32, 32, 3, "block")
    S(0x0874d25c, "arrows-vertical", 8, 8, 2)
    S(0x0874d2dc, "arrows-horizontal", 8, 8, 2)
    for i in range(4):
        attributes, a = r.words(0x0874cb04 + 8 * i, 2)
        S(a, f"map-arrow-{i}", *((16, 8) if attributes >> 14 & 3 == 1 else (8, 16)), 4)
    r.table(0x0874cb04, "map-arrows", ["xp"] * 4, "Map arrows: attributes, four images (08026BBC).")
    compass = "menus/compass.png"
    S(0x08753008, "compass-background", 32, 32, sheet=compass)
    for i in range(5):
        _, a, size, _, attributes = r.words(0x08752fa4 + 20 * i, 5)
        dimensions = {(1, 0): (16, 8), (2, 0): (8, 16), (0, 1): (16, 16)}[attributes >> 14 & 3, attributes >> 30]
        S(a, f"compass-{i}", *dimensions, 3, sheet=compass)
    r.table(0x08752fa4, "compass", ["wpwbbhx"] * 5, "Compass: place, three images, bytes, x, y, attributes (0802BB40).")

    # Shadows: size, bytes, pixels, shared tiles, attributes.
    for i in range(4):
        a, _, attributes = r.words(0x086b759c + 16 * i + 4, 3)
        dimensions = {(0, 0): (8, 8), (1, 0): (16, 8), (1, 1): (32, 8), (1, 2): (32, 16)}[attributes >> 14 & 3, attributes >> 30]
        S(a, f"shadow-{i}", *dimensions, coding="raw" if attributes & 0x2000 else "half", sheet="menus/shadows.png")
    r.table(0x086b759c, "shadows", ["bbhpxx"] * 4, "Actor shadows: width, height, bytes, pixels, place in memory, attributes.")

    # Scenery with two buttons (08024A9C).
    scene = "menus/scene.png"
    A(0x087315e8, "scene-tiles", 320, 8, "block", "tiles", scene, BACKGROUND)
    A(0x087318b4, "scene-button-l", 16, 16, "block", "tiles", scene, BACKGROUND, 2)
    A(0x08731914, "scene-button-r", 16, 16, "block", "tiles", scene, BACKGROUND, 2)
    A(0x0873198c, "scene-corner", 8, 8, "raw", "tiles", scene, BACKGROUND)
    r.add(0x087317c8, "scene-cells", "block", "cells", 32, 32, "cells/scene.csv", "", payload=2048)

    # Gauges, sprites by tiles.
    gauges = "menus/gauges.png"
    S(0x087137d8, "gauges-bottom", 32, 24, sheet=gauges)
    S(0x08713ad8, "gauges-reserve", 32, 40, sheet=gauges)
    S(0x08713fd8, "gauges-stamina", 32, 40, sheet=gauges)
    S(0x087144d8, "badge", 16, 16, 4, sheet=gauges)
    S(0x087196e4, "bar-side", 8, 64, sheet=gauges)
    S(0x08757b68, "strength-marker", 8, 16, sheet=gauges)
    S(0x08757be8, "strength-bar", 96, 8, sheet=gauges)
    for i in range(24):
        for k, a in enumerate(r.words(0x0871daf8 + 24 * i + 4, 2)):
            S(a, f"technique-{i:02d}-{k}", 32, 16, sheet="menus/techniques.png")
    r.table(0x0871daf8, "techniques", ["bbhpphhff"] * 24,
            "Techniques: levels, ready and unavailable icons, name and description, condition, start (01A000).")

    # Loot: 24-byte record followed by four images.
    for i, a in enumerate(r.words(0x086fc250, 4)):
        width, height = r.rom[a - BASE:a - BASE + 2]
        r.table(a, f"loot-{i}-record", ["bbbbwwwwx"])
        end = ([*r.words(0x086fc250, 4), 0x086fccd0])[i + 1]
        S(a + 24, f"loot-{i}", width, height, (end - a - 24) // (width * height), sheet="items/loot.png")
    r.table(0x086fc250, "loot", ["pppp"], "Loot: size, shadow, offset, value, bytes per image, attributes (08018284).")


def survey_settings(r):
    """Small layout tables of the interface."""
    T = r.table
    T(0x08071cb0, "gauge-hp-points", ["wwww"] * 41, "Pixels to clear per step: HP, EP, experience, charge (0800B99C).")
    T(0x08071f40, "gauge-ep-points", ["wwww"] * 41)
    T(0x080721d0, "gauge-experience-points", ["ww"] * 72)
    T(0x087198e4, "bar-side-points", ["wwww"] * 53, "Pixels to turn off per step of the side bar (0801967C).")
    T(0x08071ca8, "gauge-charge-counts", ["b" * 8])
    T(0x08072410, "gauge-charge-points", ["w" * 8] * 3)
    T(0x08757ee8, "strength-points", ["hhhh"] * 85, "Pixels to turn off per strength point (030000).")


def survey_items(r):
    """Images of the 83 ground items and 162 pieces of equipment. The records themselves are in `records`."""
    for n in range(83):
        f = r.words(0x083bd2f8 + 52 * n + 12, 8)
        for (width, height, _, a), place in ((f[0:4], "ground"), (f[4:8], "raised")):
            if a:
                r.add(a, f"item-{n:02d}-{place}", "block", "lines", width, height, "items/ground.png")
    for n in range(162):
        width, height, _, a = r.words(0x086f82ec + 44 * n + 4, 4)
        if a:
            r.add(a, f"equipment-{n:03d}", "block", "lines", width, height, "items/equipment.png")


def survey_portraits(r):
    """Table read by 08011F20: one 64 x 64 portrait per number."""
    n = 0
    while r.word(PORTRAITS + 4 * n) == 0 or 0x086b8000 < r.word(PORTRAITS + 4 * n) < PORTRAITS:
        n += 1
    while not r.word(PORTRAITS + 4 * n - 4):
        n -= 1
    for i, a in enumerate(r.words(PORTRAITS, n)):
        if a:
            r.add(a, f"portrait-{i:03d}", "block", "lines", 64, 64, "portraits.png")
    r.table(PORTRAITS, "portraits", ["p"] * n, "Portraits by number, 0 without image.")


def survey_palettes(r):
    for name, a in PALETTES.items():
        r.add(a, name, "raw", "palette", 256, 1, f"palettes/{name[8:]}.csv", "", payload=512)
    r.add(0x087b5b98, "palette-error", "raw", "palette", 6, 1, "palettes/error.csv", "", payload=12)
    # Color remaps: 256 indices, shown as 16 x 16 squares.
    for i in range(18):
        r.add(0x0805672c + 256 * i, f"tints-{i:02d}", "raw", "lines", 16, 16, "palettes/remaps.png")
    r.table(0x0874d360, "tints-cycle", ["p" * 8], "Sequence of color remaps (08027484).")
    r.table(0x080725ac, "tints-blink", ["ppp"])


def survey_fonts(r):
    for name, record in FONTS.items():
        a = r.word(record)
        ranks = r.words(a, 256, "H")
        last = max(ranks)
        end = 2 * (last + r.words(a + 2 * last, 1, "H")[0] + 2)
        r.add(a, name, "raw", "font", 0, 0, f"fonts/{name[5:]}.png", "", payload=end)
        r.table(record, f"{name}-record", ["pw"])


def expression(r, address, name, tables):
    """Expression of the script engine (08008308), ended by code 11 then aligned; original bytes."""
    rom, at = r.rom, address - BASE

    def count(p):
        while rom[p] & 0x80:
            p += 1
        return p + 1
    while True:
        code = rom[at]
        at += 1
        if code == 0x11:
            break
        if code == 1:
            at = count(at)
        elif code == 0x1d:
            times = rom[at]
            at += 1
            for _ in range(times):
                at = count(at)
        elif code in (0, 2, 3, 0x12, 0x13, 0x1c) or 0x15 <= code <= 0x1a:
            at += 1
        elif code > 0x1d:
            raise ValueError(f"{name} : code {code:02x} unknown")
    payload = rom[address - BASE:at].hex(" ").split()
    r.names[address] = name
    tables.append((address, [f"@{address:08x} {name}"] +
                   ["    bytes " + " ".join(payload[i:i + 32]) for i in range(0, len(payload), 32)] + ["    align"]))


def write_sheets(resources, palettes):
    """Arrange the images of a sheet in shelves, in survey order."""
    sheets = {}
    for r in resources:
        if r["form"] in ("lines", "tiles"):
            sheets.setdefault(r["file"], []).append(r)
    for source_file, images in sheets.items():
        large = max([512 if len(images) > 1 else 0] + [r["width"] * r["views"] for r in images])
        x = y = shelf = 0
        for r in images:
            total = r["width"] * r["views"]
            if x + total > large:
                x, y, shelf = 0, y + shelf, 0
            r["x"], r["y"] = x, y
            x, shelf = x + total, max(shelf, r["height"])
        im = Image.new("P", (max(r["x"] + r["width"] * r["views"] for r in images), y + shelf))
        assert len({r["palette"] for r in images}) == 1, source_file
        im.putpalette(palettes[images[0]["palette"]])
        for r in images:
            pixels = r["content"]
            if r["form"] == "tiles":
                pixels = to_lines(pixels, r["width"], r["height"], r["views"])
            im.paste(Image.frombytes("P", (r["width"] * r["views"], r["height"]), pixels), (r["x"], r["y"]))
        (ASSETS / source_file).parent.mkdir(parents=True, exist_ok=True)
        im.save(ASSETS / source_file)


def write_csv(path, lines):
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", newline="", encoding="utf-8") as f:
        csv.writer(f, delimiter=";", lineterminator="\n").writerows(lines)


def write_font(r):
    payload = r["content"]
    v = struct.unpack(f"<{len(payload) // 2}H", payload)
    letters = {}
    for code, rank in enumerate(v[:256]):
        if rank:
            letters.setdefault(rank, []).append(code)
    stride = max(v[rank] for rank in letters) + 1
    im = Image.new("P", (16 * stride, 256))
    im.putpalette([0, 0, 0, 255, 255, 255])
    lines, expected = [["code", "letter", "width", "same"]], 256
    for rank, codes in sorted(letters.items()):
        assert rank == expected, f"{r['name']}: gap before letter {codes[0]:02x}"
        width, code = v[rank], codes[0]
        expected = rank + width + 2
        assert v[expected - 1] == 0
        for i in range(width):
            for k in range(16):
                if v[rank + 1 + i] >> k & 1:
                    im.putpixel((code % 16 * stride + i, code // 16 * 16 + k), 1)
        letter = bytes([code]).decode("cp1252", "replace")
        lines.append([f"{code:02x}", letter if letter.isprintable() and letter != "\ufffd" else "", width,
                       " ".join(f"{c:02x}" for c in codes[1:])])
    assert expected == len(v)
    (ASSETS / r["file"]).parent.mkdir(parents=True, exist_ok=True)
    im.save(ASSETS / r["file"])
    write_csv((ASSETS / r["file"]).with_suffix(".csv"), lines)


def extract(rom):
    r = Survey(rom)
    survey_palettes(r)
    survey_fonts(r)
    survey_screens(r)
    survey_menus(r)
    survey_settings(r)
    survey_items(r)
    survey_portraits(r)
    palettes = {}
    for e in r.resources:
        path = ASSETS / e["file"]
        if e["form"] == "palette":
            palettes[e["name"]] = flat(colors(e["content"]))
            write_csv(path, [["index", "red", "green", "blue", "bit15"]] + [
                [i, v & 31, v >> 5 & 31, v >> 10 & 31, v >> 15]
                for i, (v,) in enumerate(struct.iter_unpack("<H", e["content"]))])
        elif e["form"] == "palette24":
            write_csv(path, [["index", "red", "green", "blue"]] + [
                [i, *e["content"][3 * i:3 * i + 3]] for i in range(e["bytes"] // 3)])
        elif e["form"] == "cells":
            v = struct.unpack(f"<{e['bytes'] // 2}H", e["content"])
            write_csv(path, [[f"{c:04x}" for c in v[i:i + e["width"]]] for i in range(0, len(v), e["width"])])
        elif e["form"] == "font":
            write_font(e)
    write_sheets(r.resources, palettes)

    DATA.mkdir(parents=True, exist_ok=True)
    origin, lines = bytearray(), [FIELDS]
    for e in sorted(r.resources, key=lambda e: e["address"]):
        e["origin"], e["length"] = len(origin) if e["raw"] else "", len(e["raw"]) or ""
        origin += e["raw"]
        lines.append([f"{e['address']:08x}" if c == "address" else e[c] for c in FIELDS])
    write_csv(DATA / "resources.csv", lines)
    (DATA / "origin.bin").write_bytes(origin)
    (DATA / "tables.txt").write_text(r.write_tables(r.tables), "utf-8")
    print(f"{len(r.resources)} resources, {len(r.tables)} tables")


if __name__ == "__main__":
    pieces = build()
    print(f"{len(pieces)} pieces, {sum(len(o) for _, o, _ in pieces)} bytes")
