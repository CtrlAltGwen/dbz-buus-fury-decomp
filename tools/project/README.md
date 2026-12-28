# Editable BG3E project

Run `make compile` here to build `build/rom.gba` from these files. You need
GNU Make, arm-none-eabi GCC 14.2 and binutils, Python 3 and Pillow. No
cartridge is needed after extraction. Keep a backup of this folder before
editing.

| Edit | Location |
| --- | --- |
| Dialogue | `assets/text/dialogues.csv` |
| Menus, places and item names | `assets/text/system.csv` |
| Event scripts | `assets/text/scripts/*.txt` |
| Enemies, items, equipment, forms and levels | `assets/records/*.csv` |
| Enemy behavior | `assets/behaviors/rules.txt`, `behaviors.csv` |
| Room layouts (Tiled) and tiles | `assets/maps/layouts/*.tmx`, `assets/maps/` |
| Room contents | `data/maps/room_*.json` |
| Characters, shots and effects | `assets/sprites/`, `data/sprites/` |
| Screens, portraits, icons and fonts | `assets/images/`, `data/images/` |
| Songs | `data/music/songs/*.txt` |
| Instruments and sound effects | `assets/music/` |
| Game logic | `src/` |

| Command | Result |
| --- | --- |
| `make compile` | Build the game with the C of `src/` into `build/rom.gba`. |
| `make verify` | Rebuild the assembly version and check that it is the cartridge, byte for byte. This only passes while `asm/`, `assets/` and `data/` are unedited. Edits in `src/` do not affect it. |
| `make clean` | Remove `build/`. |

## Text

Keep identifiers and quoting intact, and save as UTF-8. The US version only
contains English text. In dialogue, `\n` starts a new line, `\v` starts a new
page, `{c3}` selects color 3 and `{XXXX}` is a raw 16-bit letter. A dialogue
text holds up to 2,047 letters. Text that outgrows its place moves to free ROM
space automatically.

## Scripts and behavior

Text after `#` is a reminder and is not read back. A script can grow, but the
number of scripts is fixed. A behavior rule can grow too, and you can add
rules under a new name, such as `n_my_rule: create_wait 0 0 77`. Another rule
or `behaviors.csv` must use it, or the build stops. The number of behaviors is
fixed. The build does not check that a rule passes the right
values to its function. `assets/behaviors/trees.txt` is for reading only.

## Graphics, maps and sound

- Keep image dimensions. Keep PNG files indexed and use the colors of their
  palette.
- Keep Tiled layers in CSV format. A map can use up to 896 different tiles.
- An edit to a resource shared by several maps must be made in all of them,
  or the build stops and names them.
- `assets/maps/previews` is for viewing only.
- Resources that no longer fit are moved after the end of the game and their
  pointers are updated. Uncompressed images and fixed tables keep their size.
- The ROM cannot exceed 16 MiB.

## Code

`data/code/placement.csv` tells how each C function is installed.

- `jump` and `relay` functions run from new ROM space and can grow freely.
  All the C together can take up to 1 MiB.
- `none` functions are used only if their compiled code fits in the original
  space. Otherwise the original assembly stays.
- `build/assembly.txt` lists the 209 functions that still run in assembly in
  an unedited build. **Editing their C has no effect on the game.**
- For those functions, and for the ARM routines, edit `asm/` instead. Most
  other functions in `asm/` are replaced by their C version.

C sources refer to data by address through `src/addresses.h`. When a resource
moves, the build updates those addresses in a temporary copy.
