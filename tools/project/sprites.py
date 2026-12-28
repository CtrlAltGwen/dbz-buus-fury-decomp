"""Images of characters, shots and effects.

    python3 tools/assets.py --extract sprites   write assets/sprites and data/sprites from the cartridge
    python3 tools/sprites.py                    summarize what `build()` returns

`build()` does not read the cartridge. Character pixels keep their original compressed bytes as long as the
image on the sheet did not change. Effect pixels are written uncompressed.
"""
import csv
import re
import sys
from pathlib import Path
from struct import iter_unpack, pack, unpack_from

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import codec  # noqa: E402

ASSETS, DATA = ROOT / "assets/sprites", ROOT / "data/sprites"
BASE = 0x08000000
PALETTE = 0x0805652C                        # object colors, from the `images` family
RECORDS, COUNT, FIRST = 0x086B6BDC, 297, 10       # record number n is at entry n - 10
FORMS, FORM_COUNT = 0x086B82EC, 54      # 24 bytes: +2 name, +14 graphic record number
MAPS, CARD_COUNT = 0x0874D380, 232     # 16 bytes: +0 name, +4 graphic record number
TEXTS = 0x0806BCE8
DIRECTIONS = ("down", "up", "left", "right")
# Where to look for the uncompressed images of shots and effects.
RANGES = (0x08055000, 0x08057000), (0x086F0000, 0x0879B000)

# Image sequences that the C names. The others use their address.
EFFECTS = {
    0x08055000: "small-spot", 0x0805500C: "large-spot", 0x086FD9D0: "flash", 0x08712FDC: "explosion",
    0x0871370C: "shot-energy", 0x087137CC: "spark", 0x0871E630: "rocket", 0x0871E984: "bomb",
    0x087202E8: "glow", 0x0872509C: "reticle", 0x0872D6B8: "puff", 0x0874E614: "line", 0x087501EC: "ball",
    0x08750204: "ball-flash", 0x0875043C: "beam", 0x08754A1C: "small-shot", 0x087571F4: "shot-sticky",
    0x087593D8: "lob", 0x08759620: "beam-short", 0x0875A6A8: "wave", 0x0876CBD8: "sword", 0x0876DFF8: "claw",
    0x0876E264: "volley", 0x08770D0C: "big-bang", 0x0877AD10: "dragon",
}


# --- Pixels: tiles of 8 x 8 bytes, stored line by line ---

def to_lines(tiles, l, h):
    out = bytearray(l * h)
    for y in range(h):
        for tx in range(l // 8):
            s = ((y // 8) * (l // 8) + tx) * 64 + (y % 8) * 8
            out[y * l + tx * 8:y * l + tx * 8 + 8] = tiles[s:s + 8]
    return bytes(out)


def to_tiles(lines, l, h):
    out = bytearray(l * h)
    for y in range(h):
        for tx in range(l // 8):
            s = ((y // 8) * (l // 8) + tx) * 64 + (y % 8) * 8
            out[s:s + 8] = lines[y * l + tx * 8:y * l + tx * 8 + 8]
    return bytes(out)


def flip(im, orientation):
    """orientation: bit 0 left-right, bit 1 up-down, like the OAM attributes."""
    if orientation & 1:
        im = im.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
    return im.transpose(Image.Transpose.FLIP_TOP_BOTTOM) if orientation & 2 else im


def write_sheet(path, rows, palette):
    """rows: lists of cells, a cell being [(dx, dy, pixels, tiles)]. Store sheet, x, y in pixels."""
    y, places, width = 0, [], 8
    for row in rows:
        x = 0
        for cell in row:
            left, top = min(c[0] for c in cell), min(c[1] for c in cell)
            for dx, dy, p, tiles in cell:
                p.update(sheet=path.relative_to(ASSETS).as_posix(), x=x + dx - left, y=y + dy - top)
                places.append((p, tiles))
            x += max(dx - left + p["width"] for dx, _, p, _ in cell)
        width = max(width, x)
        y += max(dy - min(c[1] for c in cell) + p["height"] for cell in row for _, dy, p, _ in cell)
    im = Image.new("P", (width, y), 0)
    im.putpalette(palette)
    for p, tiles in places:
        l, h = p["width"], p["height"]
        piece = Image.frombytes("P", (l, h), to_lines(tiles, l, h))
        im.paste(flip(piece, p["flip"]), (p["x"], p["y"]))
    path.parent.mkdir(parents=True, exist_ok=True)
    im.save(path, transparency=0, optimize=False)


def write_csv(name, fields, lines):
    DATA.mkdir(parents=True, exist_ok=True)
    with open(DATA / name, "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fields, lineterminator="\n", extrasaction="ignore")
        w.writeheader()
        w.writerows(lines)


def read_csv(name):
    with open(DATA / name, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


# Shape and size of the OAM attributes for each object dimension.
SIZES = {(0, 0): (8, 8), (0, 1): (16, 16), (0, 2): (32, 32), (0, 3): (64, 64),
           (1, 0): (16, 8), (1, 1): (32, 8), (1, 2): (32, 16), (1, 3): (64, 32),
           (2, 0): (8, 16), (2, 1): (8, 32), (2, 2): (16, 32), (2, 3): (32, 64)}


def dimensions(attributes):
    """Width and height shown by the console, from bits 14-15 and 30-31."""
    return SIZES[attributes >> 14 & 3, attributes >> 30]


# --- Extraction ---

class Reader:
    def __init__(self, rom):
        self.rom = rom

    def read(self, form, a):
        return unpack_from("<" + form, self.rom, a - BASE)

    def words(self, a, n):
        return self.read(f"{n}I", a)

    def text(self, n):
        a, out = self.words(TEXTS + 4 * n, 1)[0], ""
        while c := self.read("H", a + 2 * len(out))[0]:
            out += chr(c)
        return out

    def image(self, a):
        dx, dy, l, h, attributes, pixels = self.read("bbBBII", a)
        return dict(dx=dx, dy=dy, width=l, height=h, attributes=f"{attributes:08x}"), pixels


def colors(rom, dictionary=None):
    raw = [c for c, in iter_unpack("<H", rom[PALETTE - BASE:PALETTE - BASE + 512])]
    rgb = [tuple((c >> d & 31) * 255 // 31 for d in (0, 5, 10)) for c in raw]
    return [v for i in range(256) for v in rgb[dictionary[i] if dictionary else i]]


def record_names(reader):
    """Record number -> name: player forms, scanner cards, then data/sprites/names.csv (what the image shows)."""
    names = {}
    for table, n, stride, place in (FORMS, FORM_COUNT, 24, 14), (MAPS, CARD_COUNT, 16, 4):
        for i in range(n):
            text, record = reader.read("H", table + stride * i + (2 if stride == 24 else 0))[0], \
                reader.read("H", table + stride * i + place)[0]
            name = re.sub(r"[^a-z0-9]+", "-", reader.text(text).lower()).strip("-")
            if name:
                names.setdefault(record, name)
    for l in read_csv("names.csv"):
        names.setdefault(int(l["record"]), l["name"])
    return names


def extract_characters(reader):
    rom, names = reader.rom, record_names(reader)
    records = []
    for i, a in enumerate(reader.words(RECORDS, COUNT)):
        n, o2, o3, dictionary, el, eh, o10, o11, ox, oy, o14, o15 = reader.read("HBBI4BbbBB", a)
        number = i + FIRST
        records.append(dict(name=f"{number:03}" + (f"-{names[number]}" if number in names else ""), number=number, address=a,
                           byte2=o2, byte3=o3, dictionary=dictionary, extent_w=el, extent_h=eh, byte10=o10,
                           byte11=o11, shadow_dx=ox, shadow_dy=oy, byte14=o14, byte15=o15,
                           points=reader.words(a + 80, 1)[0], animations=reader.words(a + 84, n)))
    by_address = sorted(records, key=lambda f: f["address"])
    dictionaries = {}
    for f in by_address:
        if f["dictionary"]:
            dictionaries.setdefault(f["dictionary"], f"dictionary-{f['name']}")

    animations, steps, images, pieces, pixels = {}, [], {}, [], {}
    for f in by_address:
        a, rows, rank = f["dictionary"], [], 0
        for n, p in enumerate(f["animations"]):
            if not p or p in animations:
                continue
            name = animations[p] = f"{f['name']}/{n:02}"
            count = reader.words(p, 1)[0]
            assert 0 < count < 64
            phase = reader.words(p + 4, 4 * count)
            for d in range(4):
                row = []
                for k in range(count):
                    q = phase[4 * k + d]
                    if q in images:
                        continue
                    total, dx, dy, l, h = reader.read("IbbBB", q)
                    assert 0 < total < 9
                    image = images[q] = dict(name=f"{name}-{DIRECTIONS[d]}-{k:02}", address=q, dx=dx, dy=dy,
                                             width=l, height=h)
                    cell = []
                    for m in range(total):
                        piece, source = reader.image(q + 8 + 12 * m)
                        attributes = int(piece["attributes"], 16)
                        assert dimensions(attributes) == (piece["width"], piece["height"])
                        if source not in pixels:
                            content, end = codec.block(rom, source - BASE)
                            assert len(content) == piece["width"] * piece["height"]
                            pixels[source] = dict(name=f"{f['name']}/{rank:03}", address=source, format=1,
                                                  bytes=end - (source - BASE), width=piece["width"],
                                                  height=piece["height"], flip=attributes >> 28 & 3)
                            rank += 1
                            cell.append((piece["dx"], piece["dy"], pixels[source], content))
                        pieces.append(dict(image=image["name"], **piece, pixels=pixels[source]["name"]))
                    if len(cell) > 1 and overlapping(cell):
                        row += [[c] for c in cell]
                    elif cell:
                        row.append(cell)
                if row:
                    rows.append(row)
            steps += [dict(animation=name, image=k, **{d: images[q]["name"] for d, q in
                                                      zip(DIRECTIONS, phase[4 * k:4 * k + 4])}) for k in range(count)]
        if rows:
            write_sheet(ASSETS / "characters" / f"{f['name']}.png", rows,
                           colors(rom, rom[a - BASE:a - BASE + 256] if a else None))

    boxes, usages, points = [], [], []
    for f in records:
        b = reader.read("16i", f["address"] + 16)
        boxes += [dict(record=f["name"], direction=d, left=b[4 * i], up=b[4 * i + 1], right=b[4 * i + 2],
                        down=b[4 * i + 3]) for i, d in enumerate(DIRECTIONS)]
        listings = reader.words(f["points"], len(f["animations"])) if f["points"] else [0] * len(f["animations"])
        for n, (p, q) in enumerate(zip(f["animations"], listings)):
            usages.append(dict(record=f["name"], line=n, animation=animations.get(p, ""), points=f"{q:08x}" if q else ""))
            if q:                               # per image and direction, a point relative to the actor
                for k in range(reader.words(p, 1)[0]):
                    v = reader.read("8b", q + 8 * k)
                    points.append(dict(address=f"{q:08x}", image=k, **{f"{d}_{c}": v[2 * i + j] for i, d in
                                                                    enumerate(DIRECTIONS) for j, c in enumerate("xy")}))
        f["dictionary"] = dictionaries.get(f["dictionary"], "")
        f["points"] = f"{f['points']:08x}" if f["points"] else ""
        f["address"] = f"{f['address']:08x}"
    write_csv("records.csv", FIELDS_RECORD, records)
    write_csv("boxes.csv", ["record", "direction", "left", "up", "right", "down"], boxes)
    write_csv("lines.csv", ["record", "line", "animation", "points"], usages)
    write_csv("points.csv", ["address", "image", *(f"{d}_{c}" for d in DIRECTIONS for c in "xy")], points)
    write_csv("animations.csv", ["name", "address"], [dict(name=n, address=f"{a:08x}") for a, n in sorted(animations.items())])
    write_csv("steps.csv", ["animation", "image", *DIRECTIONS], steps)
    write_csv("images.csv", ["name", "address", "dx", "dy", "width", "height"],
               [dict(i, address=f"{i['address']:08x}") for i in images.values()])
    write_csv("pieces.csv", ["image", "dx", "dy", "width", "height", "attributes", "pixels"], pieces)
    write_csv("dictionaries.csv", ["name", "address", "table"],
               [dict(name=n, address=f"{a:08x}", table=rom[a - BASE:a - BASE + 256].hex(" "))
                for a, n in sorted(dictionaries.items())])
    return list(pixels.values())


FIELDS_RECORD = ["name", "number", "address", "byte2", "byte3", "dictionary", "extent_w", "extent_h", "byte10",
                "byte11", "shadow_dx", "shadow_dy", "byte14", "byte15", "points"]


def overlapping(cell):
    return any(a[0] < b[0] + b[2]["width"] and b[0] < a[0] + a[2]["width"] and
               a[1] < b[1] + b[2]["height"] and b[1] < a[1] + a[2]["height"]
               for i, a in enumerate(cell) for b in cell[:i])


def sequences_effects(reader):
    """Sequences of uncompressed images: 12 bytes each, recognized by their attributes; [[(address, image, source)]].
    Up to three hollow places, without size or pixels, are accepted between two images of a sequence."""
    def kind(a):
        image, source = reader.image(a)
        attributes, l, h = int(image["attributes"], 16), image["width"], image["height"]
        valid = 0x08055000 <= source < 0x087B0000
        if attributes & 0x0FFF3FFF == 0x2000 and attributes >> 14 & 3 != 3 and 0 < l <= 64 and 0 < h <= 64:
            return image, source, "full" if valid else "hollow" if not source else ""
        return image, source, "hollow" if not (attributes or l or h) and (valid or not source) else ""

    sequences = []
    for start, end in RANGES:
        a = start
        while a < end:
            image, source, category = kind(a)
            if category != "full":
                a += 4
                continue
            hollow, p = [], a - 12
            while sequences and len(hollow) < 4 and p > sequences[-1][-1][0] and kind(p)[2] == "hollow":
                hollow.insert(0, (p, *kind(p)[:2]))
                p -= 12
            if sequences and p == sequences[-1][-1][0] and a not in EFFECTS:
                sequences[-1] += hollow
            else:
                sequences.append([])
            sequences[-1].append((a, image, source))
            a += 12
    return sequences


def extract_effects(reader):
    rom, images, blocks, hollow = reader.rom, [], {}, []
    for sequence in sequences_effects(reader):
        name = EFFECTS.get(sequence[0][0], f"effect-{sequence[0][0]:08x}")
        for rank, (a, image, source) in enumerate(sequence):
            line = dict(effect=name, rank=rank, address=f"{a:08x}", pixels="", offset=0, **image)
            if source:
                line["source"] = source
                attributes = int(image["attributes"], 16)
                l, h = dimensions(attributes)
                if l * h != image["width"] * image["height"]:    # copied area differs from the displayed one
                    l, h = image["width"], image["height"]
                if not l * h:                       # place without size: its 16 x 16 pixels remain
                    hollow.append((name, source))
                    images.append(line)
                    continue
                b = blocks.get(source)
                if not b or b["width"] * b["height"] < l * h:
                    blocks[source] = dict(effect=b["effect"] if b else name, address=source, format="raw", width=l,
                                         height=h, bytes=l * h, flip=attributes >> 28 & 3)
            images.append(line)
    for name, a in hollow:
        if a not in blocks and not any(a < b < a + 256 or b <= a < b + p["bytes"] for b, p in blocks.items()):
            blocks[a] = dict(effect=name, address=a, format="raw", width=16, height=16, bytes=256, flip=0)
    pixels = {}
    for a, b in sorted(blocks.items()):          # an image taken from a larger one refers to it
        large = next((p for p in reversed(pixels.values()) if p["address"] <= a < p["address"] + p["bytes"]), None)
        if large:
            assert a + b["bytes"] <= large["address"] + large["bytes"], f"{a:08x} straddles two images"
        else:
            pixels[a] = b
    groups = {}
    for p in pixels.values():
        groups.setdefault(p["effect"], []).append(p)
    for name, group in groups.items():
        rows = []
        for i, p in enumerate(group):
            p["name"] = f"{name}/{i:03}"
            if not rows or len(rows[-1]) == 8:
                rows.append([])
            rows[-1].append([(0, 0, p, rom[p["address"] - BASE:p["address"] - BASE + p["bytes"]])])
        write_sheet(ASSETS / "effects" / f"{name}.png", rows, colors(rom))
    for i in images:
        if "source" in i:
            p = next((p for p in pixels.values() if p["address"] <= i["source"] < p["address"] + p["bytes"]), None)
            i["pixels"], i["offset"] = (p["name"], i["source"] - p["address"]) if p else (f"{i['source']:08x}", 0)
    write_csv("effects.csv", ["effect", "rank", "address", "dx", "dy", "width", "height", "attributes", "pixels",
                              "offset"], images)
    return list(pixels.values())


def extract(rom):
    reader = Reader(rom)
    for folder in (ASSETS / "characters", ASSETS / "effects"):     # sheets from an earlier extraction
        for f in folder.glob("*.png") if folder.exists() else ():
            f.unlink()
    pixels = sorted(extract_characters(reader) + extract_effects(reader), key=lambda p: p["address"])
    raw = bytearray()
    for p in pixels:
        p["origin"] = ""
        if p["format"] == 1:
            p["origin"] = len(raw)
            raw += rom[p["address"] - BASE:p["address"] - BASE + p["bytes"]]
        p["address"] = f"{p['address']:08x}"
    (DATA / "pixels.bin").write_bytes(raw)
    write_csv("pixels.csv", ["name", "address", "format", "bytes", "origin", "width", "height", "flip",
                              "sheet", "x", "y"], pixels)


# --- Build ---

def bytes_image(i, address):
    return pack("<bbBBII", int(i["dx"]), int(i["dy"]), int(i["width"]), int(i["height"]), int(i["attributes"], 16),
                address)


def bytes_pixels(p, sheets, origin):
    if p["sheet"] not in sheets:
        im = Image.open(ASSETS / p["sheet"])
        if im.mode != "P":
            raise ValueError(f"{p['sheet']}: the image must stay indexed")
        sheets[p["sheet"]] = im
    im = sheets[p["sheet"]]
    l, h, x, y, place = (int(p[k]) for k in ("width", "height", "x", "y", "bytes"))
    if x + l > im.width or y + h > im.height:
        raise ValueError(f"{p['sheet']}: sheet too small")
    piece = im.crop((x, y, x + l, y + h))
    tiles = to_tiles(flip(piece, int(p["flip"])).tobytes(), l, h)
    if p["format"] == "raw":
        return tiles
    block = origin[int(p["origin"]):int(p["origin"]) + place]
    if codec.block(block + bytes(8), 0)[0] == tiles:
        return block
    block = codec.encode_block(tiles)
    return block.ljust(place, b"\0")


def build():
    """Sorted [(address, bytes, name)], without reading the cartridge."""
    output, addresses, sheets, errors = [], {"": 0}, {}, []
    origin = (DATA / "pixels.bin").read_bytes()

    def put(address, payload, name):
        output.append((int(address, 16), payload, name))
        return int(address, 16)

    for p in read_csv("pixels.csv"):
        try:
            addresses[p["name"]] = put(p["address"], bytes_pixels(p, sheets, origin), f"pixels {p['name']}")
        except ValueError as e:
            errors.append(str(e))
    if errors:
        raise ValueError("modified images rejected:\n  " + "\n  ".join(errors))

    for i in read_csv("effects.csv"):
        put(i["address"], bytes_image(i, (addresses[i["pixels"]] if i["pixels"] in addresses else int(i["pixels"], 16))
                                          + int(i["offset"])),
              f"effect {i['effect']}/{i['rank']}")

    content = {}
    for m in read_csv("pieces.csv"):
        if dimensions(int(m["attributes"], 16)) != (int(m["width"]), int(m["height"])):
            raise ValueError(f"image {m['image']}: attributes conflict with {m['width']} x {m['height']}")
        content.setdefault(m["image"], []).append(bytes_image(m, addresses[m["pixels"]]))
    for i in read_csv("images.csv"):
        m = content[i["name"]]
        head = pack("<IbbBB", len(m), *(int(i[k]) for k in ("dx", "dy", "width", "height")))
        addresses["image " + i["name"]] = put(i["address"], head + b"".join(m), f"image {i['name']}")
    steps = {}
    for e in read_csv("steps.csv"):
        steps.setdefault(e["animation"], []).append([addresses["image " + e[d]] for d in DIRECTIONS])
    for a in read_csv("animations.csv"):
        sequence = steps[a["name"]]
        addresses["animation " + a["name"]] = put(
            a["address"], pack(f"<{1 + 4 * len(sequence)}I", len(sequence), *sum(sequence, [])), f"animation {a['name']}")
    for d in read_csv("dictionaries.csv"):
        table = bytes.fromhex(d["table"])
        if len(table) != 256:
            raise ValueError(f"{d['name']}: 256 bytes expected")
        addresses[d["name"]] = put(d["address"], table, d["name"])
    points = {}
    for p in read_csv("points.csv"):
        points.setdefault(p["address"], []).append(
            pack("<8b", *(int(p[f"{d}_{c}"]) for d in DIRECTIONS for c in "xy")))
    for a, sequence in points.items():
        put(a, b"".join(sequence), f"points {a}")

    boxes, lines, table = {}, {}, []
    for b in read_csv("boxes.csv"):
        boxes.setdefault(b["record"], []).extend(int(b[k]) for k in ("left", "up", "right", "down"))
    for l in read_csv("lines.csv"):
        lines.setdefault(l["record"], []).append(l)
    for f in read_csv("records.csv"):
        sequence = lines.get(f["name"], [])
        payload = pack("<HBBI4BbbBB16iI", len(sequence), int(f["byte2"]), int(f["byte3"]), addresses[f["dictionary"]],
                      *(int(f[k]) for k in FIELDS_RECORD[6:14]), *boxes[f["name"]], int(f["points"] or "0", 16))
        payload += pack(f"<{len(sequence)}I", *(addresses["animation " + l["animation"]] if l["animation"] else 0 for l in sequence))
        table.append((int(f["number"]), put(f["address"], payload, f"record {f['name']}")))
        if f["points"]:
            put(f["points"], pack(f"<{len(sequence)}I", *(int(l["points"] or "0", 16) for l in sequence)), f"points {f['name']}")
    if [n for n, _ in table] != list(range(FIRST, FIRST + len(table))):
        raise ValueError("records.csv: consecutive numbers expected")
    output.append((RECORDS, pack(f"<{len(table)}I", *(a for _, a in table)), "record table"))
    return sorted(output)


if __name__ == "__main__":
    pieces = build()
    print(f"{len(pieces)} pieces, {sum(len(o) for _, o, _ in pieces)} bytes")
