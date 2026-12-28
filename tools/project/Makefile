# Build a BG3E ROM from src/, asm/, data/ and assets/.
CROSS ?= arm-none-eabi-
export CROSS
DIGEST = 940ad5f01db4465b8877dfe739510cbf34f4ea3d390f3df13519808bc36f059e

.PHONY: compile base verify clean
compile: base
	python3 -B tools/game.py

# The game in assembly, with the resources of data/ and assets/ but without the C of src/.
base:
	@mkdir -p build
	python3 -B tools/assets.py
	$(CROSS)as -mcpu=arm7tdmi asm/rom.s -o build/rom.o
	$(CROSS)ld -T game.ld build/rom.o -o build/base.elf
	$(CROSS)objcopy -O binary build/base.elf build/base.gba
	python3 -B tools/assets.py --finish build/base.gba

# Without any edit, build/base.gba is the cartridge, byte for byte.
verify: base
	@echo "$(DIGEST)  build/base.gba" | sha256sum -c --quiet
	@echo "build/base.gba is identical to the cartridge."

clean:
	rm -rf build
