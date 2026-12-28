"""Maps: 452 rooms, their layouts and tiles, and the 55 region maps.

python3 tools/maps.py --build      build/maps.bin and build/maps.csv
"""
import argparse
import csv
import hashlib
import json
import re
import sys
import xml.etree.ElementTree as ET
from collections import Counter
from pathlib import Path
from struct import pack, unpack, unpack_from

sys.path.insert(0, str(Path(__file__).resolve().parent))
import assets
import codec
from codec import BASE

ROOT = Path(__file__).resolve().parent.parent
ASSETS, DATA = ROOT / 'assets/maps', ROOT / 'data/maps'
ROOMS, ROOM_COUNT, PAGES, PAGE_COUNT = 0x0808E2E0, 452, 0x08179764, 187
REGIONS, PALETTE = 0x0874CA24, 0x080701B0

# --- Structures ---
# One field per "name:code". Codes: B H h I i = integer; pt = two 16-bit
# integers; bN, hN, iN = N bytes, N halfwords or N signed words; +t = pointer
# to an element of type t; ? = condition; ! = number or expression;
# s = trigger source; =word = constant; #field = length of the list named by
# this field; [t = pointers that follow, preceded by their count.
WAITS = {
    'path_careful': (0x0800A1AF, 'to:pt speed:I'), 'path': (0x0800A1D5, 'to:pt speed:I'),
    'path_flight': (0x08039F09, 'to:pt height:h speed:h'), 'circle_flight': (0x0803A053, 'center:pt radius:I'),
    'wait': (0x0800A223, 'duration:h direction:B zero:B'),
    'walk_careful': (0x0800A75B, 'speed:I'), 'walk_reserved': (0x0800A7A1, 'speed:I bounds:h4'),
    'walk': (0x0800A7DF, 'speed:I'), 'walk_bounded': (0x0800A811, 'speed:I bounds:h4'),
    'walk_grids': (0x0800A82D, 'speed:I'), 'walk_bounded_again': (0x0800A85F, 'speed:I bounds:h4'),
    'look_rest': (0x0800A8E9, 'duration:I'), 'look_walk': (0x0800A90F, 'duration:I'),
    'rule_expression': (0x0800421F, 'code:+expression'), 'rule_dialogue': (0x0800424F, 'script:+script'),
}
ACTORS = {
    'character': (0x08017DA3, 'if:? place:pt script:+script image:I behaviors:[behavior'),
    'enemy': (0x0800FD55, 'if:? kind:I place:pt image:I after:+behavior behaviors:[behavior'),
    'extra': (0x080111A9, 'if:? place:pt image:I behaviors:[behavior'),
}
ZONES = {
    'passage': (0x080072CD, 'source:s zone:h4 direction:B to:b2 variant:B arrival:pt'),
    'exit': (0x08007675, 'source:s zone:h4 direction:B to:b2 variant:B arrival:pt'),
    'zone_expression': (0x08007387, 'source:s zone:h4 code:+expression'),
    'zone_dialogue': (0x0800742D, 'source:s zone:h4 script:+script'),
    'zone_save': (0x08007499, 'source:s zone:h4'),
    'zone_screen': (0x08007543, 'source:s zone:h4'),
    'zone_title': (0x080076C5, 'source:s zone:h4 text:I'),
    'zone_inert': (0x08024A55, 'source:s zone:h4'),
}
LAYERS = {
    'layer_tiles': (0x08008087, 'scale:i2 origin:i2 size:b2 zero:H blocks:*block'),
    'layer_fixed': (0x0800897B, 'scale:i2 origin:i2 speed:i2 block:+block'),
    'layer_tilted': (0x080088BD, 'size:b2 zero:H blocks:*block'),
    'layer_sky': (0x08007B63, 'left:+block right:+block'),
    'layer_empty': (0x08007A41, ''),
}
FAMILIES = {'behavior': WAITS, 'actor': ACTORS, 'zone': ZONES, 'layer': LAYERS}
RECORDS = {
    'room': 'group:B number:B variants_n:#variants zones_n:#zones actors_n:#actors breakables_n:#breakables '
             'items_n:#items labels_n:#labels in_game:I title:! zones:+zones actors:+actors '
             'breakables:+breakables items:+items labels:+labels music:! variant:+expression '
             'variants:+maps entry:+expression departure:+expression',
    'map': 'blend:H alpha:b2 priorities:b4 camera:pt animations_n:N#animations animations:+animations '
             'layers:4+layer pieces_n:N#pieces pieces:+pieces image_pieces:+pixels departure:pt '
             'ground:+grid shots:+grid flight:I zones_n:N#zones zones:+zone_list tiles:+tiles pages:+pages',
    'animation': 'images_n:#images tiles:B first:H images:*image',
    'breakable': 'if:? target:B blows:B weapons:B zero:B action:a code:d',
    'item': 'if:? kind:I place:i2 action:a code:d',
    'region': 'tiles:+pixels code:+expression pieces_n:N#pieces pieces:+pieces image_pieces:+pixels '
              'places_n:N#places places:*place',
    'atlas': 'regions_n:N#regions regions:+region_list',
}
LISTINGS = {'actors': 'actor', 'breakables': 'breakable', 'items': 'item', 'maps': 'map',
          'animations': 'animation', 'zone_list': 'zone', 'region_list': 'region', 'pages': 'page'}
TABLES = {  # lists of records that nothing points to
    'zones': ('if:? zone:+zone', 8), 'labels': ('place:pt target:B color:B count:B member:B', 8),
    'pieces': ('box:i4 attributes:x tile:H flags:B visible:B', 24),
}
SOURCES = {'hold_up': 0x080071A7, 'hold_down': 0x080071AB, 'hold_left': 0x080071B1, 'hold_right': 0x080071B7,
           'act': 0x0800770D, 'act_up': 0x0800774F, 'act_down': 0x08007753, 'act_right': 0x08007759,
           'act_left': 0x0800775F, 'always': 0x0800776D, 'enter': 0x08007791, 'once': 0x080077DF,
           'button_a': 0x0802266F, 'flight_down': 0x08034355, 'flight_middle': 0x0803436F}
ACTIONS = {'nothing': 0x0800421D, 'expression': 0x0800421F, 'dialogue': 0x0800424F}
CONDITIONS = {1: 'flag', 2: 'not_flag', 3: 'flag_cleared'}
NAME_SOURCE = {v: k for k, v in SOURCES.items()}
NAME_ACTION = {v: k for k, v in ACTIONS.items()}
FUNCTION = {t: f for d in FAMILIES.values() for t, (f, _) in d.items()}
TYPE = {(fam, f): t for fam, d in FAMILIES.items() for t, (f, _) in d.items()}
FIELDS = dict(RECORDS)
for _d in FAMILIES.values():
    FIELDS.update({t: c for t, (_, c) in _d.items()})
COMPRESSED = ('block', 'grid', 'tiles', 'pixels', 'page', 'image')
SCALARS = {'B': 1, 'H': 2, 'h': 2, 'I': 4, 'i': 4}

EMPTY, ANIM, COLLISION = 1, 50001, 60001      # first numbers of the Tiled tile sets
TOTAL_TILES = PAGE_COUNT * 256


def fields(text):
    return [c.split(':', 1) for c in text.split()]


def digest(payload):
    return hashlib.sha1(payload).hexdigest()[:16]


def pad4(payload):
    return payload + bytes(-len(payload) % 4)


def json_key(e):
    return json.dumps(e, ensure_ascii=False, separators=(', ', ': '))


# --- Reading the cartridge ---

class Reader:
    """Follow the pointers from the root tables, one element per address."""

    def __init__(self, rom):
        self.rom = rom
        self.by_address = {}       # address -> element
        self.names = Counter()
        self.context = ''

    def u(self, code, a):
        return unpack_from('<' + code, self.rom, a - BASE)

    def w(self, a):
        return self.u('I', a)[0]

    def label(self, base):
        self.names[base] += 1
        n = self.names[base]
        return base if n == 1 else f'{base}_{n}'

    def add(self, a, kind, name, size=0, **rest):
        e = dict(name=name, type=kind, **rest)
        self.by_address[a] = [e, size, self.context]
        return e

    def reference(self, a, expected, role=''):
        """Name of the element pointed to, reading it if needed."""
        if not a:
            return None
        if expected == 'script':
            return f's_{a:08x}'
        if expected == 'expression':
            return f'code_{a:08x}'
        if a not in self.by_address:
            if not self.known(a, expected):
                return f'ext_{a:08X}'
            self.read(a, expected, role)
        return self.by_address[a][0]['name']

    def known(self, a, expected):
        return expected != 'behavior' or 0x08072000 <= a < ROOMS

    def read(self, a, kind, role=''):
        prefix = self.context
        if kind in FAMILIES:
            f = self.w(a)
            if (kind, f) not in TYPE:
                raise ValueError(f'{kind} unknown at {a:08X}: function {f:08X}')
            kind = TYPE[kind, f]
            name = self.label(f'{prefix}_{kind}')
            e = self.add(a, kind, name)
            start = a
            a += 4
        elif kind in COMPRESSED:
            name = self.label(f'{prefix}_{role or kind}'.lstrip('_'))
            self.add(a, kind, name)
            head = 4 if kind == 'image' else 0
            r = codec.decode(self.rom, a + 4 - BASE) if head else codec.block(self.rom, a - BASE)
            payload, end = r
            end = (end + 3) & ~3
            self.by_address[a][0]['bytes'] = payload
            self.by_address[a][1] = end - (a - BASE)
            return
        elif kind == 'place':
            name = self.label(f'{prefix}_place')
            g, m, flag = self.u('BBH', a)
            cache, visited = list(self.u('4i', a + 4)), list(self.u('4i', a + 20))
            at, blocks = a + 36, []
            for r in (cache, visited):
                l, h = r[2] - r[0], r[3] - r[1]
                blocks.append([list(self.u(f'{l}H', at + 2 * l * y)) for y in range(h)] if l else [])
                at += 2 * l * h
            self.add(a, 'place', name, (at - a + 3) & ~3, room=[g, m], flag=flag, box=cache,
                         visited_box=visited, cells=blocks[0], visited_cells=blocks[1])
            return
        else:
            name = self.label(f'{prefix}_{kind}' if prefix else kind)
            e = self.add(a, kind, name)
            start = a
        a = self.read_fields(a, FIELDS[kind], e)
        self.by_address[start][1] = (a - start + 3) & ~3

    def read_fields(self, a, text, e):
        listings = {}
        for name, code in fields(text):
            if code in SCALARS:
                e[name] = self.u(code, a)[0]
                a += SCALARS[code]
            elif code == 'x':
                e[name] = f'{self.w(a):08X}'
                a += 4
            elif code == 'pt':
                e[name] = list(self.u('hh' if name != 'camera' else 'HH', a))
                a += 4
            elif code[0] in 'bhi':
                n = int(code[1:])
                f = {'b': 'B', 'h': 'h', 'i': 'i'}[code[0]]
                e[name] = list(self.u(f'{n}{f}', a))
                a += n * SCALARS[f]
            elif code[0] == '#':
                listings[code[1:]] = self.u('B', a)[0]
                a += 1
            elif code[:2] == 'N#':
                listings[code[2:]] = self.w(a)
                a += 4
            elif code == '?':
                e[name] = self.condition(self.w(a))
                a += 4
            elif code == '!':
                v = self.w(a)
                e[name] = self.reference(v, 'expression') if v >> 16 else v
                a += 4
            elif code == 's':
                e[name] = NAME_SOURCE[self.w(a)]
                a += 4
            elif code == 'a':
                e[name] = NAME_ACTION[self.w(a)]
                a += 4
            elif code == 'd':
                if not e['action'].startswith('nothing'):
                    e[name] = self.reference(self.w(a), 'script' if e['action'][0] == 'd' else 'expression')
                    a += 4
            elif code[0] == '[':
                n = self.w(a)
                e[name] = [self.reference(self.w(a + 4 + 4 * i), code[1:]) for i in range(n)]
                a += 4 + 4 * n
            elif code[0] == '4':
                e[name] = [self.reference(self.w(a + 4 * i), code[2:]) for i in range(4)]
                a += 16
            elif code[0] == '*':
                n = listings[name] if name in listings else e['size'][0] * e['size'][1]
                if code == '*image':
                    e[name] = [[self.reference(self.w(a + 4 * i), 'image'), self.w(self.w(a + 4 * i))] for i in range(n)]
                else:
                    e[name] = [self.reference(self.w(a + 4 * i), code[1:]) for i in range(n)]
                a += 4 * n
            elif code[0] == '+':
                e[name] = self.pointer(self.w(a), code[1:], name, listings.get(name))
                a += 4
            else:
                raise ValueError(code)
        return a

    def pointer(self, a, kind, role, n):
        if kind == 'pages':
            n = PAGE_COUNT
        if kind in LISTINGS or kind in TABLES:
            if not a or not n:
                if a or n:
                    raise ValueError(f'listing {kind} : pointer {a:08X}, count {n}')
                return None
            if a not in self.by_address:
                name = self.label(f'{self.context}_{role}' if self.context else role)
                e = self.add(a, kind, name, 4 * n)
                if kind in LISTINGS:
                    e['listing'] = [self.reference(self.w(a + 4 * i), LISTINGS[kind]) for i in range(n)]
                else:
                    text, stride = TABLES[kind]
                    self.by_address[a][1] = n * stride
                    e['listing'] = []
                    for i in range(n):
                        line = {}
                        self.read_fields(a + stride * i, text, line)
                        e['listing'].append(line)
            elif len(self.by_address[a][0]['listing']) != n:
                raise ValueError(f'shared list with different lengths at {a:08X}')
            return self.by_address[a][0]['name']
        return self.reference(a, kind, role)

    def condition(self, v):
        if v >> 16 > 3:
            return self.reference(v, 'expression')
        return f'{CONDITIONS[v >> 16]} {v & 0xffff}' if v >> 16 else v

    def whole(self):
        self.context = ''
        self.pointer(PAGES, 'pages', 'pages', PAGE_COUNT)
        seen = Counter()
        for i in range(ROOM_COUNT):
            a = ROOMS + 56 * i
            g, m = self.u('BB', a)
            seen[g, m] += 1
            name = f'room_{g:02d}_{m:02d}' + (f'_again{seen[g, m]}' if seen[g, m] > 1 else '')
            self.context = name
            e = self.add(a, 'room', name, 56)
            self.read_fields(a, FIELDS['room'], e)
        self.context = ''
        a = REGIONS
        e = self.add(a, 'atlas', 'atlas', 8)
        listing = self.w(a + 4)
        self.add(listing, 'region_list', 'regions', 4 * self.w(a), listing=[])
        for i in range(self.w(a)):
            self.context = f'region_{i:02d}'
            r = self.w(listing + 4 * i)
            if r not in self.by_address:
                e2 = self.add(r, 'region', self.context)
                self.by_address[r][1] = self.read_fields(r, FIELDS['region'], e2) - r
            self.by_address[listing][0]['listing'].append(self.by_address[r][0]['name'])
        e['regions'] = 'regions'


# --- Tiles and images ---

def palette_png(half):
    """Colors 0 to 255 (scenery) or 256 to 511 (sprites) of the world palette, for display."""
    return read_palette()[768 * half:768 * half + 768]


def read_palette():
    lines = (DATA / 'world_palette.txt').read_text().split()
    if len(lines) != 512:
        raise ValueError('world_palette.txt: 512 colors expected')
    return bytes.fromhex(''.join(lines))


def open_png(path):
    from PIL import Image
    im = Image.open(path)
    if im.mode != 'P':
        raise ValueError(f'{path}: indexed PNG expected, not {im.mode}')
    return im


def put_tiles(tiles, places, size, palette):
    """Indexed image made of 64-byte tiles, tile i at places[i] (in cells)."""
    from PIL import Image
    l, h = size
    pixels = bytearray(l * h * 64)
    stride = l * 8
    for i, (x, y) in enumerate(places):
        p = (y * stride + x) * 8
        for r in range(8):
            pixels[p + r * stride:p + r * stride + 8] = tiles[64 * i + 8 * r:64 * i + 8 * r + 8]
    im = Image.frombytes('P', (l * 8, h * 8), bytes(pixels))
    im.putpalette(palette)
    return im


def take_tiles(im, places):
    pixels, stride = im.tobytes(), im.width
    out = bytearray()
    for x, y in places:
        p = (y * stride + x) * 8
        if x * 8 + 8 > im.width or y * 8 + 8 > im.height:
            raise ValueError('image too small')
        for r in range(8):
            out += pixels[p + r * stride:p + r * stride + 8]
    return bytes(out)


def rows(n, large):
    return [(i % large, i // large) for i in range(n)], (large, (n + large - 1) // large)


def places_pieces(pieces, n):
    """Pieces laid out on a sheet 32 cells wide. A tile shared by two pieces appears only in the first one.
    Tiles that belong to no piece follow."""
    places, x, y, top = {}, 0, 0, 0
    for m in pieces:
        g, t, d, b = m['box']
        l, h, base = (d - g) // 8, (b - t) // 8, m['tile'] // 2
        numbers = range(base, base + l * h)
        if l < 1 or h < 1 or l > 32 or m['tile'] & 1 or numbers[-1] >= n or all(k in places for k in numbers):
            continue
        if x + l > 32:
            x, y, top = 0, y + top, 0
        for i, k in enumerate(numbers):
            places.setdefault(k, (x + i % l, y + i // l))
        x, top = x + l, max(top, h)
    y += top
    rest = [k for k in range(n) if k not in places]
    for i, k in enumerate(rest):
        places[k] = (i % 32, y + i // 32)
    return [places[k] for k in range(n)], (32, max(1, y + (len(rest) + 31) // 32))


# --- Room layouts, in Tiled format ---

def cells_layer(layer, blocks, map_tiles, animated):
    """Tiled numbers of a layer, (width, height, lines). blocks: decoded bytes or None."""
    kind = layer['type']
    if kind == 'layer_empty':
        return 0, 0, []
    lb, hb = layer.get('size', [2, 1] if kind == 'layer_sky' else [1, 1])
    lines = [[0] * (32 * lb) for _ in range(32 * hb)]
    for i, payload in enumerate(blocks):
        if payload is None:
            continue
        x0, y0 = i % lb * 32, i // lb * 32
        cells = payload if kind == 'layer_tilted' else unpack('<1024H', payload)
        for y in range(32):
            lines[y0 + y][x0:x0 + 32] = [
                number_tiled(c, map_tiles, animated, kind == 'layer_tilted')
                for c in cells[32 * y:32 * y + 32]]
    return 32 * lb, 32 * hb, lines


def number_tiled(cell, tiles, animated, byte):
    t = cell if byte else cell & 1023
    if t in animated:
        gid = ANIM + t
    elif t < len(tiles):
        gid = tiles[t] + EMPTY
    else:
        raise ValueError(f'tile {t} without image')
    if not byte:
        if cell >> 12:
            raise ValueError(f'cell {cell:04X}')
        gid |= (cell >> 10 & 1) << 31 | (cell >> 11 & 1) << 30
    return gid


def expand(payload):
    """List of the tiles of a map: first number, then differences minus one."""
    n = unpack(f'<{len(payload) // 2}H', payload)
    out = [n[0]]
    for x in n[1:]:
        out.append((x + out[-1] + 1) & 0xffff)
    return out


def fold(tiles):
    return pack(f'<{len(tiles)}H', *[tiles[0]] + [(b - a - 1) & 0xffff for a, b in zip(tiles, tiles[1:])])


def write_tmx(path, room_map, layers, grids, width, height, anim):
    out = ['<?xml version="1.0" encoding="UTF-8"?>',
           f'<map version="1.10" orientation="orthogonal" renderorder="right-down" width="{width}" '
           f'height="{height}" tilewidth="8" tileheight="8" infinite="0">',
           f' <tileset firstgid="{EMPTY}" name="tiles" tilewidth="8" tileheight="8" tilecount="{TOTAL_TILES}" '
           f'columns="64"><image source="../tiles.png" width="512" height="{TOTAL_TILES // 8}"/></tileset>']
    if anim:
        out.append(f' <tileset firstgid="{ANIM}" name="animations" tilewidth="8" tileheight="8" tilecount="1024" '
                   f'columns="32"><image source="../previews/animations/{room_map["name"]}.png" width="256" height="256"/>'
                   '</tileset>')
    out.append(f' <tileset firstgid="{COLLISION}" name="occupied" tilewidth="8" tileheight="8" tilecount="1" '
               'columns="1"><image source="../occupied.png" width="8" height="8"/></tileset>')

    def layer(number, name, l, h, lines, properties, attributes=''):
        out.append(f' <layer id="{number}" name="{name}" width="{width}" height="{height}"{attributes}>')
        out.append('  <properties>' + ''.join(
            f'<property name="{k}" type="int" value="{v}"/>' for k, v in properties.items()) + '</properties>')
        empty = ','.join('0' * width)
        text = [','.join(map(str, r + [0] * (width - l))) if any(r) else empty for r in lines]
        text += [empty] * (height - h)
        out.append('  <data encoding="csv">\n' + ',\n'.join(text) + '\n</data>\n </layer>')

    # Layer 3 is the farthest. Tiled draws in file order.
    order = sorted(range(4), key=lambda i: (-(room_map['priorities'][i] & 3), -i))
    for i in order:
        l, h, lines = layers[i]
        if l:
            layer(i + 1, f'layer_{i}', l, h, lines, {'width': l, 'height': h})
    for i, (name, (outside, _, _, bits)) in enumerate(grids.items()):
        bits = bits + [bits[-1]] * (height - 256)
        l = min(width, 256)
        lines = [[0 if b >> x & 1 else COLLISION for x in range(l)] for b in bits[:height]]
        layer(5 + i, name, l, height, lines, {'outside_free': outside}, ' opacity="0.4" visible="0"')
    out.append('</map>\n')
    path.write_text('\n'.join(out))


def read_tmx(path):
    """{name: (properties, width, height, lines)}"""
    root = ET.parse(path).getroot()
    out = {}
    for c in root.iter('layer'):
        p = {q.get('name'): int(q.get('value')) for q in c.iter('property')}
        l, h = int(c.get('width')), int(c.get('height'))
        d = c.find('data')
        if d.get('encoding') != 'csv':
            raise ValueError(f'{path}: save the layers as CSV')
        n = list(map(int, d.text.replace('\n', '').split(',')))
        if len(n) != l * h:
            raise ValueError(f'{path}, {c.get("name")} : {len(n)} cells instead of {l * h}')
        out[c.get('name')] = p, l, h, [n[i * l:i * l + l] for i in range(h)]
    return out


def read_grid(payload):
    """Grid of 256 x 256 bits (set = free): outside value, then useful width and height."""
    bits = [int.from_bytes(payload[32 * y:32 * y + 32], 'little') for y in range(256)]
    outside = bits[255] >> 255 & 1
    full = (1 << 256) - 1 if outside else 0
    gaps = [b ^ full for b in bits]
    h = max([y + 1 for y in range(256) if gaps[y]] or [1])
    l = max([e.bit_length() for e in gaps] + [1])
    return outside, l, h, bits


def lines_to_grid(outside, lines, l, h):
    out = bytearray()
    for y in range(256):
        v = (1 << 256) - 1 if outside else 0
        if y < h:
            for x in range(min(l, 256)):
                v = v & ~(1 << x) if lines[y][x] else v | 1 << x
        out += v.to_bytes(32, 'little')
    return bytes(out)


# --- Extraction ---

def extract(rom):
    from PIL import Image
    reader = Reader(rom)
    reader.whole()
    items = reader.by_address
    names = {e['name']: (a, e) for a, (e, _, _) in items.items()}
    if len(names) != len(items):
        raise ValueError('duplicate names')
    for d in (ASSETS, ASSETS / 'layouts', ASSETS / 'animations', ASSETS / 'pieces', ASSETS / 'regions',
              ASSETS / 'previews/animations', DATA):
        d.mkdir(parents=True, exist_ok=True)
    raw = rom[PALETTE - BASE:PALETTE - BASE + 1536]
    colors = [raw[i:i + 3].hex() for i in range(0, 1536, 3)]
    (DATA / 'world_palette.txt').write_text(''.join(' '.join(colors[i:i + 16]) + '\n' for i in range(0, 512, 16)))
    scenery, sprites = palette_png(0), palette_png(1)
    # Menu colors (`images` family), only to display the region maps.
    menus = [bytes(c >> k * 5 << 3 & 0xf8 for c in unpack_from('<256H', rom, a - BASE) for k in range(3))
             for a in (0x0805632C, 0x0805652C)]

    # Index: address of each element. The original compressed bytes follow each other in a single file.
    index, compressed, place = [], bytearray(), 0
    for a in sorted(items):
        e, size, _ = items[a]
        line = [e['name'], f'{a:08X}', size, e['type'], '', '', '']
        if e['type'] in COMPRESSED:
            line[4:] = [place, len(e['bytes']), digest(e['bytes'])]
            compressed += rom[a - BASE:a - BASE + size]
            place += size
        index.append(line)
    index.append(['world_palette', f'{PALETTE:08X}', 1536, 'palette', '', '', ''])
    with (DATA / 'index.csv').open('w', newline='') as f:
        output = csv.writer(f, lineterminator='\n')
        output.writerow(['name', 'address', 'size', 'type', 'position', 'bytes', 'digest'])
        output.writerows(index)
    (DATA / 'compressed.bin').write_bytes(compressed)

    def payload(name):
        return names[name][1]['bytes'] if name else None

    # Tiles shared by all maps.
    pages = b''.join(payload(n).ljust(16384, b'\0') for n in names['pages'][1]['listing'])
    put_tiles(pages, *rows(TOTAL_TILES, 64), scenery).save(ASSETS / 'tiles.png', optimize=True)
    im = Image.new('P', (8, 8), 1)
    im.putpalette([0, 0, 0, 255, 0, 0])
    im.save(ASSETS / 'occupied.png')

    maps = [(a, e) for a, (e, _, _) in sorted(items.items()) if e['type'] == 'map']
    sheets = {}
    for _, c in maps:
        tiles = expand(payload(c['tiles']))
        anims = [names[n][1] for n in names[c['animations']][1]['listing']] if c['animations'] else []
        animated = {t for x in anims for t in range(x['first'], x['first'] + x['tiles'])}
        layers, used = [], {0}
        for n in c['layers']:
            layer = names[n][1]
            blocks = [payload(b) for b in blocks_layer(layer)]
            l, h, lines = cells_layer(layer, blocks, tiles, animated)
            layers.append((l, h, lines))
            for r in lines:
                used.update((g & 0x3fffffff) - EMPTY for g in r if g and g & 0x3fffffff < ANIM)
        if sorted(used) != tiles:
            c['imposed_tiles'] = tiles
        grids = {}
        for n in ('ground', 'shots'):
            grids[n] = read_grid(payload(c[n]))
        width = max([x[0] for x in layers] + [g[1] for g in grids.values()])
        height = max([x[1] for x in layers] + [g[2] for g in grids.values()])
        write_tmx(ASSETS / f'layouts/{c["name"]}.tmx', c, layers, grids, width, height, anims)
        if anims:
            view = bytearray(65536)
            for x in anims:
                d, p = payload(x['images'][0][0]), x['first'] * 64
                view[p:p + 64 * x['tiles']] = d[:64 * x['tiles']]
            put_tiles(view, *rows(1024, 32), scenery).save(
                ASSETS / f'previews/animations/{c["name"]}.png', optimize=True)
        for x in anims:
            sheets.setdefault(x['name'], x)
        if c['image_pieces']:
            sheet_pieces(names, c, 'image_pieces', 'pieces', sprites)
    # Animated images: one sheet per animation, one image per line. A shared image is written only once.
    done = {}
    for x in sheets.values():
        fresh = [n for n, _ in x['images'] if n not in done]
        for i, n in enumerate(dict.fromkeys(fresh)):
            done[n] = [x['name'], i]
        fresh = list(dict.fromkeys(fresh))
        if fresh:
            l = x['tiles']
            put_tiles(b''.join(payload(n) for n in fresh), *rows(l * len(fresh), l), scenery).save(
                ASSETS / f'animations/{x["name"]}.png', optimize=True)
    for e, _, _ in items.values():
        if e['type'] == 'region':
            sheet_region(names, e, *menus)

    # Sources: one record per line, one file per group of rooms.
    files = {}
    for a in sorted(items):
        e, _, context = items[a]
        if e['type'] in COMPRESSED:
            continue
        group = re.match(r'(room_\d\d|region)', context or ('region' if e['type'] == 'region_list' or
                                                             e['type'] == 'atlas' else 'common'))
        files.setdefault({'region': 'regions'}.get(group[1], group[1]) if group else 'common', []).append(e)
    for former in DATA.glob('*.json'):
        former.unlink()
    for name, listing in files.items():
        (DATA / f'{name}.json').write_text('[\n' + ',\n'.join(map(json_key, listing)) + '\n]\n')
    (DATA / 'animated_images.json').write_text('{\n' + ',\n'.join(
        f'"{n}": {json.dumps(v)}' for n, v in done.items()) + '\n}\n')
    return items, reader


def blocks_layer(layer):
    kind = layer['type']
    return layer['blocks'] if 'blocks' in layer else [layer['block']] if kind == 'layer_fixed' else \
        [layer['left'], layer['right']] if kind == 'layer_sky' else []


def sheet_pieces(names, e, field, folder, palette):
    payload = names[e[field]][1]['bytes']
    if len(payload) % 64:
        raise ValueError(e['name'])
    places = places_pieces(names[e['pieces']][1]['listing'] if e['pieces'] else [], len(payload) // 64)
    put_tiles(payload, *places, palette).save(ASSETS / folder / f'{e[field]}.png', optimize=True)


def sheet_region(names, e, scenery, sprites):
    payload = names[e['tiles']][1]['bytes']
    put_tiles(payload, *rows(len(payload) // 64, 16), scenery).save(
        ASSETS / f'regions/{e["tiles"]}.png', optimize=True)
    if e['image_pieces']:
        sheet_pieces(names, e, 'image_pieces', 'regions', sprites)


# --- Build ---

class Builder:
    """Read the sources back. symbols: {name: address} from the other families, for scripts that moved."""

    def __init__(self, symbols=None):
        self.items, self.usage = {}, {}
        for f in sorted(DATA.glob('*.json')):
            if f.name == 'animated_images.json':
                continue
            for e in json.loads(f.read_text()):
                if e['name'] in self.items:
                    raise ValueError(f'{f} : {e["name"]} defined twice')
                self.items[e['name']] = e
        self.index = {}
        with (DATA / 'index.csv').open() as f:
            for l in csv.DictReader(f):
                self.index[l['name']] = l
        self.origin = (DATA / 'compressed.bin').read_bytes()
        self.symbols = {n.lower(): a for n, a in (symbols or {}).items()}
        self.addresses = {}

    # Decoded content of each compressed resource, from the images and layouts.
    def contents(self):
        out = {}

        def put(name, payload, origins):
            if name in out and out[name][0] != payload:
                raise ValueError(f'{name} is shared by {out[name][1]} and {origins}, which give two versions of it: '
                                 'edit both, or use a new name in the record')
            out.setdefault(name, (payload, origins))

        im = open_png(ASSETS / 'tiles.png')
        every_tile = take_tiles(im, rows(TOTAL_TILES, 64)[0])
        for i, n in enumerate(self.items['pages']['listing']):
            end = int(self.index[n]['bytes'])
            page = every_tile[16384 * i:16384 * i + 16384]
            put(n, page[:end] if not any(page[end:]) else page, 'tiles.png')
        images = json.loads((DATA / 'animated_images.json').read_text())
        sheets = {}
        for e in list(self.items.values()):
            if e['type'] == 'animation':
                for n, _ in e['images']:
                    source, i = images[n]
                    if source not in sheets:
                        sheets[source] = open_png(ASSETS / f'animations/{source}.png')
                    l = e['tiles']
                    put(n, take_tiles(sheets[source], [(x, i) for x in range(l)]), e['name'])
            elif e['type'] == 'map':
                self.content_map(e, put)
                self.content_pieces(e, 'pieces', put)
            elif e['type'] == 'region':
                n = int(self.index[e['tiles']]['bytes']) // 64
                im = open_png(ASSETS / f'regions/{e["tiles"]}.png')
                put(e['tiles'], take_tiles(im, rows(n, 16)[0]), e['name'])
                self.content_pieces(e, 'regions', put)
        return out

    def content_pieces(self, e, folder, put):
        if not e['image_pieces']:
            return
        name = e['image_pieces']
        n = int(self.index[name]['bytes']) // 64
        places, _ = places_pieces(self.items[e['pieces']]['listing'] if e['pieces'] else [], n)
        put(name, take_tiles(open_png(ASSETS / folder / f'{name}.png'), places), e['name'])

    def content_map(self, c, put):
        path = ASSETS / f'layouts/{c["name"]}.tmx'
        layout = read_tmx(path)
        first = min([self.items[n]['first'] for n in self.items[c['animations']]['listing']],
                       default=1024) if c['animations'] else 1024
        layers, used = [], {0}
        for i, n in enumerate(c['layers']):
            layer = self.items[n]
            blocks = blocks_layer(layer)
            if not blocks:
                continue
            p, l, h, lines = layout[f'layer_{i}']
            lb = layer.get('size', [2 if layer['type'] == 'layer_sky' else 1])[0]
            if l < 32 * lb or h < 32 * (len(blocks) // lb):
                raise ValueError(f'{path}, layer_{i}: layout smaller than its blocks')
            for k, b in enumerate(blocks):
                x0, y0 = k % lb * 32, k // lb * 32
                cells = [g for r in lines[y0:y0 + 32] for g in r[x0:x0 + 32]]
                if b is None:
                    if any(cells):
                        raise ValueError(f'{path}, layer_{i}: block {k} ({x0}, {y0}) was empty; '
                                         f'give it a new name in record {n}')
                    continue
                layers.append((layer, b, i, cells))
                for g in cells:
                    t = g & 0x1fffffff
                    if t and t < ANIM:
                        used.add(t - EMPTY)
        tiles = c.get('imposed_tiles') or sorted(used)
        if 'imposed_tiles' not in c and len(tiles) > min(first, 896):
            raise ValueError(f'{path} : {len(tiles)} different tiles, {min(first, 896)} at most')
        number = {}
        for i, t in enumerate(tiles):
            number.setdefault(t, i)
        put(c['tiles'], fold(tiles), c['name'])
        for layer, b, i, cells in layers:
            v = []
            for g in cells:
                t = g & 0x1fffffff
                if g >> 29 & 1 or t >= COLLISION:
                    raise ValueError(f'{path}, layer_{i}: rotated or foreign tile ({g})')
                k = 0 if not t else t - ANIM if t >= ANIM else number.get(t - EMPTY, -1)
                if k < 0:
                    raise ValueError(f'{path}, layer_{i}: tile {t - EMPTY} missing from imposed_tiles')
                v.append(k | (g >> 31 & 1) << 10 | (g >> 30 & 1) << 11)
            if layer['type'] == 'layer_tilted':
                if max(v) > 255:
                    raise ValueError(f'{path}, layer_{i}: a tilted layer only takes the first 256 tiles')
                put(b, bytes(v), c['name'])
            else:
                put(b, pack('<1024H', *v), c['name'])
        for n in ('ground', 'shots'):
            p, l, h, lines = layout[n]
            put(c[n], lines_to_grid(p['outside_free'], lines, l, h), c['name'])

    def compress(self, name, payload, duration):
        """Bytes to place: the original ones as long as the content did not change."""
        l = self.index.get(name)
        head = b'' if duration is None else pack('<I', duration)
        if l and l['digest'] == digest(payload):
            at = int(l['position'])
            origin = self.origin[at:at + int(l['size'])]
            return head + origin[len(head):]
        stream = codec.encode(payload)
        return pad4(head + stream if duration is not None else pack('<iI', 1, len(payload)) + stream)

    def installer(self, name):
        l = self.index.get(name)
        self.addresses[name] = int(l['address'], 16) if l else assets.fresh()     # tools/assets.py moves what does not fit

    def address(self, name):
        if name is None:
            return 0
        if name in self.addresses:
            return self.addresses[name]
        if name.lower() in self.symbols:
            return self.symbols[name.lower()]
        m = re.fullmatch(r'(?:ext|s|code)_([0-9A-Fa-f]{8})', name)
        if m:
            return int(m[1], 16)
        raise ValueError(f'unknown name: {name}')

    def words(self, names):
        return b''.join(pack('<I', self.address(n)) for n in names)

    def condition(self, v):
        if isinstance(v, int):
            return v
        if ' ' in v:
            kind, n = v.split()
            return {b: a for a, b in CONDITIONS.items()}[kind] << 16 | int(n)
        return self.address(v)

    def record(self, e):
        kind = e['type']
        if kind in LISTINGS:
            return self.words(e['listing'])
        if kind in TABLES:
            return b''.join(self.fields(x, TABLES[kind][0]) for x in e['listing'])
        if kind == 'place':
            out = pack('<BBH8i', *e['room'], e['flag'], *e['box'], *e['visited_box'])
            for b, cells in ((e['box'], e['cells']), (e['visited_box'], e['visited_cells'])):
                if [len(r) for r in cells] != [b[2] - b[0]] * (b[3] - b[1]) and (cells or b[2] - b[0]):
                    raise ValueError(f'{e["name"]}: cells and box do not match')
                out += b''.join(pack(f'<{len(r)}H', *r) for r in cells)
            return pad4(out)
        head = pack('<I', FUNCTION[kind]) if kind in FUNCTION else b''
        return pad4(head + self.fields(e, FIELDS[kind]))

    def length(self, e, name):
        v = e[name]
        return 0 if v is None else len(v) if isinstance(v, list) else len(self.items[v]['listing'])

    def fields(self, e, text):
        out = b''
        for name, code in fields(text):
            if code in SCALARS:
                out += pack('<' + code, e[name])
            elif code == 'x':
                out += pack('<I', int(e[name], 16))
            elif code == 'pt':
                out += pack('<hh' if name != 'camera' else '<HH', *e[name])
            elif code[0] in 'bhi':
                out += pack(f'<{int(code[1:])}' + {'b': 'B', 'h': 'h', 'i': 'i'}[code[0]], *e[name])
            elif code[0] == '#':
                out += pack('<B', self.length(e, code[1:]))
            elif code[:2] == 'N#':
                out += pack('<I', self.length(e, code[2:]))
            elif code in '?!':
                out += pack('<I', self.condition(e[name]))
            elif code == 's':
                out += pack('<I', SOURCES[e[name]])
            elif code == 'a':
                out += pack('<I', ACTIONS[e[name]])
            elif code == 'd':
                if name in e:
                    out += self.words([e[name]])
            elif code[0] == '[':
                out += pack('<I', len(e[name])) + self.words(e[name])
            elif code[0] == '4':
                out += self.words(e[name])
            elif code[0] == '*':
                if 'size' in e and len(e[name]) != e['size'][0] * e['size'][1]:
                    raise ValueError(f'{e["name"]}: number of blocks')
                out += self.words(x[0] if code == '*image' else x for x in e[name])
            elif code[0] == '+':
                out += self.words([e[name]])
        return out

    def build(self):
        contents = self.contents()
        durations = {}
        for e in self.items.values():
            if e['type'] == 'animation':
                for n, d in e['images']:
                    if durations.setdefault(n, d) != d:
                        raise ValueError(f'{n}: two durations, {durations[n]} and {d}')
        pieces = {n: self.compress(n, o, durations.get(n)) for n, (o, _) in contents.items()}
        for n, o in pieces.items():
            self.installer(n)
        for n, e in self.items.items():
            self.installer(n)
        for n, e in self.items.items():
            pieces[n] = self.record(e)
        out = [(self.addresses[n], o, n) for n, o in pieces.items()]
        out.append((PALETTE, read_palette(), 'world_palette'))
        return sorted(out)


def build(symbols=None):
    """Sorted [(address, bytes, name)], without reading the cartridge."""
    return Builder(symbols).build()


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--build', action='store_true')
    p.add_argument('--check', action='store_true')
    o = p.parse_args()
    if not (o.build or o.check):
        items, reader = extract(codec.read_rom())
        print(f'{len(items)} elements')
        return 0
    pieces = build()
    if o.build:
        (ROOT / 'build').mkdir(exist_ok=True)
        with (ROOT / 'build/maps.bin').open('wb') as b, (ROOT / 'build/maps.csv').open('w') as c:
            c.write('address,size,position,name\n')
            for a, payload, name in pieces:
                c.write(f'{a:08X},{len(payload)},{b.tell()},{name}\n')
                b.write(payload)
        print(f'{len(pieces)} pieces, {sum(len(x[1]) for x in pieces)} bytes')
    if o.check:
        rom = codec.read_rom()
        wrong = [(a, n) for a, x, n in pieces if rom[a - BASE:a - BASE + len(x)] != x]
        total, ranges = 0, []
        for a, x, _ in pieces:
            total += len(x)
            if ranges and ranges[-1][1] == a:
                ranges[-1][1] = a + len(x)
            else:
                ranges.append([a, a + len(x)])
        for a, n in wrong[:20]:
            print(f'different: {n} at {a:08X}')
        print(f'{len(pieces)} pieces, {total} bytes, {len(wrong)} different')
        print('ranges: ' + ', '.join(f'{a:08X}-{b:08X}' for a, b in ranges[:20]) +
              (f' and {len(ranges) - 20} others' if len(ranges) > 20 else ''))
        return 1 if wrong else 0
    return 0


if __name__ == '__main__':
    sys.exit(main())
