"""Sound sources: songs as text, samples as WAV.

python3 tools/music.py --build   write build/music.bin and .csv

Sources:
- data/music/songs/NN.txt: tempo, speed, orders, then patterns. One text line per pattern line:

      07  1 C-4 05 40 A06 | 3 = . 32 . | 4 ^^^ . . .

  A cell holds: track (1 to 15), note (C-0 to B-9, ^^^ cuts), instrument, volume (0 to 64), effect
  (S3M letter and hexadecimal parameter; @ = effect 27, delayed note). "=" repeats the previous value
  of the track, "." means no field. The number that starts the line is only a marker.
- assets/music/instruments/NN.wav and assets/music/sounds/NN.wav: 8-bit mono, at their own rate.
- data/music/instruments.csv and sounds.csv: playback mode and loop start (the loop ends with the WAV).
- data/music/effects.csv, slides.csv, addresses.csv, symbols.csv: pointer tables, by name.
- data/music/masks.txt: common cell masks.
"""
import csv
import math
import struct
import sys
import wave
import assets
from pathlib import Path

HERE = Path(__file__).resolve().parent.parent
DATA, ASSETS, BUILD = HERE / 'data/music', HERE / 'assets/music', HERE / 'build'
BASE = 0x08000000

# Fixed places: the code and the other tables point to them.
SOUNDS, RECORDS_SOUNDS, SOUND_COUNT = 0x082b9bb0, 0x083192a8, 64
INSTRUMENTS, RECORDS_INSTRUMENTS, INSTRUMENT_COUNT = 0x083195a8, 0x0836d18c, 79
MASKS, MASK_COUNT = 0x0836d540, 14
PARTITIONS, RECORDS_SONGS, SONG_COUNT = 0x0836d54e, 0x083bb78c, 53
SERVICES, SERVICE_COUNT, ADDRESS_MUSIC = 0x087b5b80, 6, 0x087b6720
PERIODS, EFFECTS, SLIDES = 0x087b6724, 0x087b6904, 0x087b6ec4
ADDRESSES, SINE, COSECANTS = 0x087b6edc, 0x087b6eec, 0x087b72ec

NOTES = ['C-', 'C#', 'D-', 'D#', 'E-', 'F-', 'F#', 'G-', 'G#', 'A-', 'A#', 'B-']
FIELDS = (1, 2, 4, 8)       # note, instrument, volume, effect; the four high bits mean "same value"
MODES = {'once': 0, 'loop': 1, 'back_forth': 3}


class Error(Exception):
    pass


# --- Computed tables ---

def rounded(x):
    return math.floor(x + .5)


def table_periods():
    """Frequency ratio of each note on 14 bits. Note 60 plays the sample at its own rate."""
    return struct.pack('<120I', *(rounded(2 ** (14 + (n - 60) / 12)) for n in range(120)))


def table_up(stride, bits, count):
    return struct.pack(f'<{count}H', *(rounded(2 ** (bits + i / stride)) for i in range(count)))


def table_down(stride, count):
    return struct.pack(f'<{count}H', *(min(65535, rounded(2 ** (16 - i / stride))) for i in range(count)))


def table_vibrato():
    return struct.pack('<64b', *(rounded(64 * math.sin(i * math.pi / 32)) for i in range(64)))


def table_sine():
    return struct.pack('<256i', *(math.trunc(65536 * math.sin(i * math.pi / 128)) for i in range(256)))


def table_cosecants():
    """65536 / sin in single precision, with the rounded pi of the converter. Angle 128 gives a meaningless value, kept as is."""
    simple = lambda x: struct.unpack('<f', struct.pack('<f', x))[0]
    pi = simple(math.pi)
    return struct.pack('<256I', 0, *(math.trunc(simple(65536 / math.sin(i * pi / 128))) & 0xffffffff
                                     for i in range(1, 256)))


COMPUTED = [(PERIODS, table_periods, 'periods'),
             (0x087b6984, lambda: table_up(768, 15, 64), 'up_fine'),
             (0x087b6a04, lambda: table_up(192, 14, 256), 'up'),
             (0x087b6c04, lambda: table_down(768, 64), 'down_fine'),
             (0x087b6c84, lambda: table_down(192, 256), 'down'),
             (0x087b6e84, table_vibrato, 'vibrato'),
             (SINE, table_sine, 'sine'),
             (COSECANTS, table_cosecants, 'cosecants')]


# --- Cells ---

def text_note(n):
    if n == 255:
        return '^^^'
    if n >= 120:
        raise Error(f'note {n} outside the frequency table')
    return f'{NOTES[n % 12]}{n // 12}'


def value_note(t):
    return 255 if t == '^^^' else NOTES.index(t[:2]) + 12 * int(t[2:])


def text_effect(e, p):
    if e == 27:
        return f'@{p:02X}'
    if not 1 <= e <= 26:
        raise Error(f'effect {e} unknown')
    return f'{chr(64 + e)}{p:02X}'


def value_effect(t):
    return 27 if t[0] == '@' else ord(t[0]) - 64, int(t[1:], 16)


def decode_pattern(data, a, masks):
    """Pattern at a: (lines of cells (track, note, instrument, volume, effect) as text, position after it)."""
    count, a = data[a], a + 1
    last, lines = {}, []
    for _ in range(count):
        line = []
        while data[a]:
            head, a = data[a], a + 1
            track, kind = head & 15, head >> 4
            if kind == 0:
                mask, a = data[a], a + 1
                last[track] = mask
            elif kind == 1:
                mask = last[track]
            else:
                mask = masks[kind - 2]
            fields = []
            for bit in FIELDS:
                if mask & bit and mask & bit << 4:
                    raise Error(f'mask {mask:02x}: field both read and repeated')
                if mask & bit << 4:
                    fields.append('=')
                elif not mask & bit:
                    fields.append('.')
                elif bit == 8:
                    fields.append(text_effect(data[a], data[a + 1]))
                    a += 2
                else:
                    fields.append(text_note(data[a]) if bit == 1 else f'{data[a]:02d}')
                    a += 1
            line.append((track, *fields))
        lines.append(line)
        a += 1
    return lines, a


def encode_pattern(lines, masks):
    """Rule of the original converter: common mask, else previous mask of the track, else explicit."""
    if not 1 <= len(lines) <= 255:
        raise Error(f'{len(lines)} lines in a pattern')
    out, last = bytearray([len(lines)]), {}
    for line in lines:
        for track, *fields in line:
            if not 1 <= track <= 15:
                raise Error(f'track {track}')
            mask, values = 0, bytearray()
            for bit, field in zip(FIELDS, fields):
                if field == '=':
                    mask |= bit << 4
                elif field != '.':
                    mask |= bit
                    if bit == 1:
                        values.append(value_note(field))
                    elif bit == 8:
                        values.extend(value_effect(field))
                    else:
                        values.append(int(field))
            if mask in masks:
                out.append(masks.index(mask) + 2 << 4 | track)
            elif last.get(track) == mask:
                out.append(0x10 | track)
            else:
                out += bytes([track, mask])
                last[track] = mask
            out += values
        out.append(0)
    return bytes(out)


def read_song(path):
    song, pattern = {'patterns': []}, None
    for number, line in enumerate(path.read_text().splitlines(), 1):
        words = line.split()
        if not words or line.startswith('#'):
            continue
        try:
            if words[0] in ('tempo', 'speed'):
                song[words[0]] = int(words[1])
            elif words[0] == 'orders':
                song['orders'] = [int(x) for x in words[1:]]
            elif words[0] == 'pattern':
                pattern = (int(words[1]), [])
                song['patterns'].append(pattern)
            else:
                cells = []
                for cell in ' '.join(words[1:]).split('|'):
                    fields = cell.split()
                    if fields:
                        if len(fields) != 5:
                            raise Error('five fields expected')
                        cells.append((int(fields[0]), *fields[1:]))
                pattern[1].append(cells)
        except (Error, ValueError, TypeError, IndexError) as e:
            raise Error(f'{path.name}, line {number} : {e}') from e
    return song


# --- Files ---

def write_csv(name, header, lines):
    DATA.mkdir(parents=True, exist_ok=True)
    with (DATA / name).open('w', newline='') as f:
        w = csv.writer(f, lineterminator='\n')
        w.writerow(header)
        w.writerows(lines)


def read_csv(name):
    with (DATA / name).open(newline='') as f:
        return list(csv.DictReader(f))


def write_wav(path, data, frequency):
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(1)
        w.setframerate(frequency)
        w.writeframes(bytes(b ^ 128 for b in data))     # 8-bit WAV is unsigned


def read_wav(path):
    with wave.open(str(path), 'rb') as w:
        if w.getnchannels() != 1 or w.getsampwidth() != 1:
            raise Error(f'{path.name}: 8-bit mono WAV expected')
        return bytes(b ^ 128 for b in w.readframes(w.getnframes())), w.getframerate()


# --- Extraction ---

# Names from src/gameplay/sound.c and addresses of its functions (bit 0: Thumb).
FUNCTIONS = {
    'start_note': 0x0803e4e5, 'effect_speed': 0x0803e575, 'effect_jump': 0x0803e58b,
    'effect_volume_slide': 0x0803e609, 'effect_slide_down': 0x0803e6ab, 'effect_slide_up': 0x0803e739,
    'effect_reach': 0x0803e849, 'effect_vibrato': 0x0803e905, 'effect_vibrato_volume': 0x0803e9a9,
    'effect_reach_volume': 0x0803ea6d, 'effect_offset': 0x0803eb6d, 'effect_retrigger': 0x0803ebc5,
    'effect_tempo': 0x0803ec3d, 'effect_fine_vibrato': 0x0803ec5b, 'effect_pan': 0x0803eca7,
    'effect_delay': 0x0803ec11, 'reach_down': 0x0803e7c5, 'reach_up': 0x0803e807,
    'reach_up_louder': 0x0803ecc7, 'reach_down_louder': 0x0803ed2b, 'reach_up_softer': 0x0803edbd,
    'reach_down_softer': 0x0803ee21,
}
MEMORY = {'SAVE': 0x03004a68, 'INTERRUPTIONS': 0x03000fb0, 'CONTROLLER': 0x03003300,
           'SOUND': 0x03003898, 'MUSIC': 0x030038a4, 'MULTIPLAYER': 0x03004a8c}


def extract(rom):
    word = lambda a: struct.unpack_from('<I', rom, a - BASE)[0]
    read = lambda a, n: rom[a - BASE:a - BASE + n]
    names = {v: k for k, v in {**FUNCTIONS, **MEMORY}.items()}
    write_csv('symbols.csv', ['name', 'address'],
               [(k, f'{v:08x}') for k, v in {**FUNCTIONS, **MEMORY}.items()])

    for name, start, table, count in (('instruments', INSTRUMENTS, RECORDS_INSTRUMENTS, INSTRUMENT_COUNT),
                                      ('sounds', SOUNDS, RECORDS_SOUNDS, SOUND_COUNT)):
        kinds = {v: k for k, v in MODES.items()}
        lines, a = [], start
        for i in range(count):
            data, mode, zero, loop, end, frequency = struct.unpack('<IBBHHH', read(table + 12 * i, 12))
            if data != a or zero:
                raise Error(f'{name} {i}: unexpected record')
            write_wav(ASSETS / name / f'{i:02d}.wav', read(data, end), frequency)
            lines.append((i, kinds[mode], loop, end, frequency))
            a += end
        if any(read(a, table - a)) or table - a > 3:
            raise Error(f'{name}: unknown bytes before the table')
        write_csv(f'{name}.csv', ['number', 'mode', 'loop_start', 'length', 'frequency'], lines)

    masks = read(MASKS, MASK_COUNT)
    DATA.mkdir(parents=True, exist_ok=True)
    (DATA / 'masks.txt').write_text(
        '# Masks of kinds 2 to 15: 1 note, 2 instrument, 4 volume, 8 effect; the same x 16: repeated value.\n'
        + ' '.join(f'{m:02x}' for m in masks) + '\n')

    a = PARTITIONS
    (DATA / 'songs').mkdir(exist_ok=True)
    for k in range(SONG_COUNT):
        patterns, orders, records, current, tempo, speed, zero = struct.unpack(
            '<4IBBH', read(RECORDS_SONGS + 20 * k, 20))
        after = word(RECORDS_SONGS + 20 * (k + 1) + 4) if k + 1 < SONG_COUNT else RECORDS_SONGS
        if (orders, records, current, zero) != (a, RECORDS_INSTRUMENTS, MASKS, 0) or (after - patterns) % 4:
            raise Error(f'song {k}: unexpected record')
        a = rom.index(255, orders - BASE) + BASE
        sequence, a = list(read(orders, a - orders)), a + 1
        lines = [f'# Song {k:02d}. Cell: track note instrument volume effect; = repeated value, . none.',
                  f'tempo {tempo}', f'speed {speed}', 'orders ' + ' '.join(map(str, sequence)), '']
        for i in range((after - patterns) // 4):
            if word(patterns + 4 * i) != a:
                raise Error(f'song {k}, pattern {i}: unexpected place')
            pattern, end = decode_pattern(rom, a - BASE, masks)
            if encode_pattern(pattern, masks) != rom[a - BASE:end]:
                raise Error(f'song {k}, pattern {i}: different coding')
            a = end + BASE
            lines.append(f'pattern {i}')
            lines += [f'{n:02d}  ' + ' | '.join(' '.join(map(str, c)) for c in l) if l else f'{n:02d}'
                       for n, l in enumerate(pattern)]
            lines.append('')
        if patterns - a > 3 or any(read(a, patterns - a)):
            raise Error(f'song {k}: unknown bytes before the pattern table')
        a = after
        (DATA / f'songs/{k:02d}.txt').write_text('\n'.join(lines))

    write_csv('effects.csv', ['effect', 'letter', 'function'],
               [(i, '' if not i or i > 27 else text_effect(i, 0)[0], names[word(EFFECTS + 4 * i)]) for i in range(32)])
    write_csv('slides.csv', ['target', 'volume', 'function'],
               [(('above', 'below')[i // 3], ('fixed', 'rises', 'falls')[i % 3],
                 names[word(SLIDES + 4 * i)]) for i in range(6)])
    write_csv('addresses.csv', ['place', 'name'],
               [(f'{a:08x}', names[word(a)]) for a in (*range(SERVICES, SERVICES + 4 * SERVICE_COUNT, 4), ADDRESS_MUSIC,
                                                      *range(ADDRESSES, SINE, 4))])


# --- Build ---

def zone(start, end, blocks, name):
    """Store blocks (data, name, alignment) one after another. Return their addresses and the pieces, padding set to zero."""
    a, addresses, out = start, [], []
    for data, title, stride in blocks:
        empty = -a % stride
        if empty:
            out.append((a, bytes(empty), f'{name}/alignment'))
            a += empty
        payload = data(a, addresses) if callable(data) else data
        place = a if a + len(payload) <= end else assets.fresh()         # area full: stored after the end of the game
        addresses.append(place)
        out.append((place, payload, title))
        if place == a:
            a += len(payload)
    if a < end:
        out.append((a, bytes(end - a), f'{name}/rest'))
    return addresses, out


def build(symbols=None):
    """All sound bytes. symbols: {name: address} that replaces those of symbols.csv (functions that moved)."""
    names = {l['name']: int(l['address'], 16) for l in read_csv('symbols.csv')}
    names.update(symbols or {})
    pointers = lambda listing: struct.pack(f'<{len(listing)}I', *(names[n] for n in listing))
    out = []

    for name, start, table, count in (('instruments', INSTRUMENTS, RECORDS_INSTRUMENTS, INSTRUMENT_COUNT),
                                      ('sounds', SOUNDS, RECORDS_SOUNDS, SOUND_COUNT)):
        lines = read_csv(f'{name}.csv')
        if [int(l['number']) for l in lines] != list(range(count)):
            raise Error(f'{name}.csv: numbers 0 to {count - 1} expected')
        sons = [read_wav(ASSETS / name / f'{i:02d}.wav') for i in range(count)]
        addresses, songs = zone(start, table, [(d, f'{name}/{i:02d}', 1) for i, (d, _) in enumerate(sons)], name)
        out += songs
        records = bytearray()
        for i, (l, a, (data, frequency)) in enumerate(zip(lines, addresses, sons)):
            loop = int(l['loop_start'])
            if not (loop < len(data) < 65536 and frequency < 65536):
                raise Error(f'{name}/{i:02d}.wav: {len(data)} samples at {frequency} Hz, loop at {loop}')
            records += struct.pack('<IBBHHH', a, MODES[l['mode']], 0, loop, len(data), frequency)
        out.append((table, bytes(records), f'{name}/records'))

    masks = bytes.fromhex((DATA / 'masks.txt').read_text().splitlines()[1])
    if len(masks) != MASK_COUNT:
        raise Error(f'masks.txt: {MASK_COUNT} masks expected')
    out.append((MASKS, masks, 'songs/masks'))

    blocks, markers, settings = [], [], []
    for k in range(SONG_COUNT):
        m = read_song(DATA / f'songs/{k:02d}.txt')
        count = len(m['patterns'])
        if [i for i, _ in m['patterns']] != list(range(count)):
            raise Error(f'song {k}: patterns 0 to {count - 1} expected, in order')
        if not m['orders'] or any(not 0 <= o < count for o in m['orders']):
            raise Error(f'song {k}: order without a pattern')
        title, first = f'songs/{k:02d}', len(blocks)
        blocks.append((bytes(m['orders'] + [255]), f'{title}/orders', 1))
        for i, lines in m['patterns']:
            for l in lines:
                for c in l:
                    if c[2] not in ('=', '.') and int(c[2]) >= INSTRUMENT_COUNT:
                        raise Error(f'song {k}, pattern {i} : instrument {c[2]}')
            blocks.append((encode_pattern(lines, masks), f'{title}/pattern {i:02d}', 1))
        table = lambda a, addresses, p=first + 1, n=count: struct.pack(f'<{n}I', *addresses[p:p + n])
        markers.append((len(blocks), first))
        blocks.append((table, f'{title}/patterns', 4))
        settings.append((m['tempo'], m['speed']))
    addresses, songs = zone(PARTITIONS, RECORDS_SONGS, blocks, 'songs')
    out += songs
    out.append((RECORDS_SONGS, b''.join(
        struct.pack('<4IBBH', addresses[patterns], addresses[orders], RECORDS_INSTRUMENTS, MASKS, *r, 0)
        for (patterns, orders), r in zip(markers, settings)), 'songs/records'))

    out += [(a, f(), f'tables/{name}') for a, f, name in COMPUTED]
    effects, slides = ([l['function'] for l in read_csv(f)] for f in ('effects.csv', 'slides.csv'))
    if len(effects) != 32 or len(slides) != 6:
        raise Error('32 effects and 6 slides expected')
    out += [(EFFECTS, pointers(effects), 'tables/effects'), (SLIDES, pointers(slides), 'tables/slides')]
    out += [(int(l['place'], 16), pointers([l['name']]), f'addresses/{l["name"]}') for l in read_csv('addresses.csv')]

    out.sort()
    for (a, data, name), (b, _, other) in zip(out, out[1:]):
        if a + len(data) > b:
            raise Error(f'{name} overflows into {other}')
    return out


def ranges(songs):
    out = []
    for a, data, _ in songs:
        if out and out[-1][1] == a:
            out[-1][1] += len(data)
        else:
            out.append([a, a + len(data)])
    return out


def main():
    if '--check' in sys.argv or '--build' in sys.argv:
        songs = build()
        total = sum(len(d) for _, d, _ in songs)
        if '--check' in sys.argv:
            rom = (HERE / 'reference/us.gba').read_bytes()
            wrong = [(a, n) for a, d, n in songs if rom[a - BASE:a - BASE + len(d)] != d]
            for a, n in wrong:
                print(f'different: {a:08x} {n}')
            for start, end in ranges(songs):
                print(f'{start:08x}-{end:08x} : {end - start} bytes')
            print(f'{len(songs)} songs, {total} bytes, {len(wrong)} different')
            return bool(wrong)
        BUILD.mkdir(exist_ok=True)
        (BUILD / 'music.bin').write_bytes(b''.join(d for _, d, _ in songs))
        with (BUILD / 'music.csv').open('w', newline='') as f:
            w = csv.writer(f, lineterminator='\n')
            w.writerow(['address', 'size', 'name'])
            w.writerows((f'{a:08x}', len(d), n) for a, d, n in songs)
        print(f'{len(songs)} songs, {total} bytes')
        return 0
    extract((HERE / 'reference/us.gba').read_bytes())
    print(f'{SONG_COUNT} songs, {INSTRUMENT_COUNT} instruments, {SOUND_COUNT} sounds')
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main())
    except Error as e:
        sys.exit(f'music: {e}')
