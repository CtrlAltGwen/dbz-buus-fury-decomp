# Dragon Ball Z: Buu's Fury

![GBA · BG3E](.github/badges/cart.svg)
![C + Python](.github/badges/code.svg)
![Source only](.github/badges/chip.svg)
[![Noncommercial](.github/badges/heart.svg)](LICENSE)

Build an editable Game Boy Advance project from your own US cartridge dump.
This repository contains the engine in C, Python extraction tools and build
rules. You supply the game data once. After extraction, you can edit and
rebuild the game offline.

## Quick start

Use an unmodified **US BG3E revision 0** dump (8 MiB). The extractor checks
its SHA-256 before writing any files.

```text
940ad5f01db4465b8877dfe739510cbf34f4ea3d390f3df13519808bc36f059e
```

You need Python 3.10 or later, Pillow, GNU Make, Arm GCC and binutils. The
build was tested with **GCC 14.2.1**. On Debian or Ubuntu, run the following
from the repository root. Replace the example path with the path to your dump.

```sh
sudo apt install python3 python3-pil make gcc gcc-arm-none-eabi binutils-arm-none-eabi
python3 tools/extract_project.py /path/to/buus-fury.gba
```

Open **`editable/build/rom.gba`** in a GBA emulator. The extractor copies the
engine into `editable/src/`, disassembles the original code, extracts the
resources and removes its temporary copy of the dump before compiling. It also
checks that the extracted files rebuild your cartridge byte for byte. The
original file stays untouched.

Without any edits, GCC 14.2.1 produces this SHA-256.

```text
52594546bd2d762a1713c95ad5b839f64094c01c32a9f9c5f42abe2fad0bed32
```

### If your dump is rejected

A modified dump of this game circulates, with SHA-256 `15df2fbb…01be4b64`.
Five instructions between 08008B66 and 08008B90 are blanked. They belong to a
copy protection check that writes two patterns at 0E000000, where a real
cartridge has no memory. All other bytes match. The extractor recognizes this
dump and refuses it. Dump your cartridge again to get an intact copy.

## Make your first edit

1. Open `editable/assets/text/dialogues.csv` in a UTF-8 CSV editor.
2. Change a line in the `text` column. Keep identifiers and control codes
   intact.
3. Save the CSV and run the following command from the repository root.

```sh
make -C editable compile
```

Reopen `editable/build/rom.gba` to test the change.

| What to edit | Where to start |
| --- | --- |
| Dialogue and menus | `editable/assets/text/` |
| Event scripts and enemy behavior | `editable/assets/text/scripts/`, `editable/assets/behaviors/` |
| Enemies, items and equipment | `editable/assets/records/` |
| Maps and sprites | `editable/assets/maps/`, `editable/assets/sprites/` |
| Screens, portraits and fonts | `editable/assets/images/` |
| Sound and music | `editable/assets/music/`, `editable/data/music/` |
| Gameplay | `editable/src/` |

See the [editing guide](tools/project/README.md) for formats and limits.
Changes to the repository's top-level `src/` apply to future extractions.
To change an existing project, edit its own copy of `src/`.

**Back up your edits.** Git ignores `editable/` and `editable-backup/`.
The extractor refuses to overwrite an existing folder. To start over safely,
pass `--out /path/to/new-project` and use that path with `make -C`. Keep custom
output folders outside the repository or add them to your local Git excludes.

## Other tools

| Command | Result |
| --- | --- |
| `make` | Compile the C sources into `build/`. |
| `make clean` | Remove the top-level `build/` folder. |
| `make -C editable verify` | Rebuild the assembly version of an unedited project and compare it with the cartridge. |
| `python3 tools/extract_graphics.py /path/to/buus-fury.gba` | Export the 9,265 resources of the [graphics index](tools/graphics.csv) into a separate `assets/` directory. |

Only `make -C editable compile` incorporates edits made in `editable/`.

## Reading the sources

- Start with the [main loop](src/core/main.c) and [scene stack](src/core/scenes.c).
- [Gameplay](src/gameplay) includes actors, combat, maps, menus and scripts.
- [Attacks](src/attacks) and [enemies](src/enemies) cover combat behavior.
- [GBA](src/gba) covers hardware and runtime routines. [Link](src/link)
  handles multiplayer communication.
- The [function index](docs/functions.csv) maps cartridge addresses to
  function names, source files and results from the original test harness.

## Build status and coverage

The build makes two images from the extracted files.

- `editable/build/base.gba` uses the original code in assembly. Without edits,
  it is identical to the cartridge.
- `editable/build/rom.gba` is the 16 MiB game with 3,964 functions replaced by
  their C version. It is not a byte-for-byte copy.

The C sources cover 4,173 identified Thumb functions. In the original research
tests, 4,037 matched, 82 had partial coverage, 52 were never exercised and two
differed. The tests cover specific inputs and execution paths, and were made
with the modified dump described above. The one function affected by the
difference, `map_load`, was corrected and tested again with an intact image.

### Known limitations

- 209 functions still run in assembly: 75 have too little space and 134 need
  more testing. Editing their C has no effect. The ARM routines (startup,
  interrupts, fast copies) are assembly only.
- The C does not take the same time as the original code, which shifts some
  frames and random draws. In a local mGBA comparison of 10,000 frames,
  1,007 video frames differed from the cartridge at the same position, and
  112 had no match within three frames. Most per-frame audio buffers
  differed. Nobody has reviewed the sound by ear.
- Scripted fights in 222 rooms and two save and reload runs showed no freeze
  and no large gap with the cartridge. The game was not played from start to
  finish, on real hardware or in multiplayer.
- Some source comments were translated automatically, and many names are
  provisional.
- Extraction and builds were tested on Linux only.

See [GBA Decompilation Tools](https://github.com/CtrlAltGwen/gba-decomp-tools)
for header inspection and binary comparisons.

## Acknowledgments

AI tools provided substantial help with decompilation, code review,
translation and documentation.

## License

You can use, modify and share CtrlAltGwen’s original contributions for
noncommercial purposes under the [PolyForm Noncommercial License 1.0.0](LICENSE).
When sharing a copy, include the license or its URL and retain any required notices.

This license grants no rights to the original game code, ROMs, graphics,
audio, dialogue or trademarks.
