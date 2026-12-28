CROSS ?= arm-none-eabi-
CC := $(CROSS)gcc
CFLAGS := -mcpu=arm7tdmi -mthumb -Os -ffreestanding -fno-strict-aliasing -fwrapv \
          -fno-jump-tables -ffunction-sections -fkeep-static-functions -fno-inline \
          -fno-ipa-ra -fno-ipa-icf -fno-ipa-vrp -fno-ipa-cp -fno-ipa-bit-cp \
          -fno-ipa-pure-const -fno-ipa-modref -fno-ipa-sra -fno-delete-null-pointer-checks \
          -fno-tree-loop-distribute-patterns -Wno-builtin-declaration-mismatch -MMD -MP
C_SOURCES := $(wildcard src/*/*.c)
OBJECTS := $(patsubst src/%.c,build/%.o,$(C_SOURCES))

.PHONY: all clean
all: $(OBJECTS)

build/%.o: src/%.c Makefile
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf build

-include $(OBJECTS:.o=.d)
