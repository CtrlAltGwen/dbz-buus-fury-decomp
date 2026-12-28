// Palette fades, mosaic effects and delays.
#include "../addresses.h"
#include <stdint.h>

typedef void (*SetNumber)(void *, int);

typedef struct {
    uintptr_t methods;
    int32_t time, length; // +4: images
} MosaicScene;

// Folded from the whole palette.
typedef struct {
    uintptr_t methods;
    uint16_t colours[512]; // +4: palette at the start
    int32_t time, length;  // +0x404
} PaletteFade;

typedef struct {
    uintptr_t methods;
    int32_t value;
} Action;
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define DIVIDE(by, value) CALL(int (*)(int, int), ROM_divide)(by, value)
#define COPY_HALVES(to, from, bytes)                                                               \
    CALL(void (*)(uintptr_t, uintptr_t, unsigned), ROM_copy_halves)(to, from, bytes)
#define FILL(to, value, bytes)                                                                     \
    CALL(void (*)(uintptr_t, unsigned, unsigned), ROM_fill_words)(to, value, bytes)
#define BACKGROUND_CONTROLS ((volatile uint16_t *)IO_BG0CNT)
#define BACKGROUND_MOSAIC 0x40
#define PALETTES MEM_PALETTE
#define SPRITE_PALETTES (MEM_PALETTE + 0x200)
#define COPY_WORDS(to, from, bytes)                                                                \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_halves)(to, from, bytes)
#define BACKGROUND_COLOURS ((void *)MEM_PALETTE)
#define SPRITE_COLOURS ((void *)(MEM_PALETTE + 0x200))

ALWAYS void put_mosaic(int level) {
    *(volatile uint8_t *)IO_MOSAIC = level * 17;
    *(volatile uint8_t *)0x0400004D = level * 17;
}

ALWAYS void mosaic_on(void) {
    for (int i = 0; i < 4; i++)
        BACKGROUND_CONTROLS[i] |= BACKGROUND_MOSAIC;
}

ALWAYS void mosaic_off(void) {
    for (int i = 0; i < 4; i++)
        BACKGROUND_CONTROLS[i] &= ~BACKGROUND_MOSAIC;
}

ALWAYS int clamp_level(int level) { return level > 256 ? 256 : level < 0 ? 0 : level; }

ALWAYS uint16_t mix(int colour, int level, int added) {
    int red = ((colour & 31) * level + added) >> 8;
    int green = ((colour >> 5 & 31) * level + added) >> 8;
    int blue = ((colour >> 10 & 31) * level + added) >> 8;
    return red | green << 5 | blue << 10;
}

ALWAYS void show_palette(const uint16_t *colours) {
    COPY_WORDS(BACKGROUND_COLOURS, colours, 512);
    COPY_WORDS(SPRITE_COLOURS, colours + 256, 512);
}

// 080176AC
PaletteFade *init_palette_fade(PaletteFade *f) {
    f->methods = TABLE_PaletteFade;
    COPY_WORDS(f->colours, BACKGROUND_COLOURS, 512);
    COPY_WORDS(f->colours + 256, SPRITE_COLOURS, 512);
    return f;
}

// 080176D6
void show_from_black(const PaletteFade *f, int level) {
    uint16_t out[512];
    level = clamp_level(level);
    for (int i = 0; i < 512; i++)
        out[i] = mix(f->colours[i], level, 0);
    show_palette(out);
}

// 0801774C
void show_to_white(const PaletteFade *f, int level) {
    uint16_t out[512];
    level = clamp_level(level);
    for (int i = 0; i < 512; i++)
        out[i] = mix(f->colours[i], 256 - level, 31 * level);
    show_palette(out);
}

// 080177D2
int fade_to_black(PaletteFade *f) {
    f->time++;
    show_from_black(f, 256 - DIVIDE(f->length, f->time << 8));
    return f->time >= f->length;
}

// 0801782C
int fade_to_white(PaletteFade *f) {
    f->time++;
    show_to_white(f, DIVIDE(f->length, f->time << 8));
    return f->time >= f->length;
}

// 0801957C
int wait_button(void) { return (*(const volatile uint16_t *)0x03003304 & 3) != 0; }

// 08019594
int wait_frames(Action *scene) { return --scene->value == 0; }

// ---------------------------------------------------------------------------
// Entrance and exit of a mosaic world scene (tables 0804A070 and 0804A5B4).

// 0802C90C
void set_mosaic(int level) { put_mosaic(level); }

// 0802C918
void enable_mosaic(void) { mosaic_on(); }

void disable_mosaic(void) { mosaic_off(); }

// 0802C964
int tick_mosaic_in(MosaicScene *s) {
    if (++s->time >= s->length)
        return 1;
    put_mosaic(15 - DIVIDE(s->length, s->time * 16));
    return 0;
}

// 0802C98E
void open_mosaic_in(void) {
    put_mosaic(15);
    mosaic_on();
    COPY_HALVES(PALETTES, DATA_palette_fond, 512);
    COPY_HALVES(SPRITE_PALETTES, DATA_palette, 512);
}

// 0802C9DA
void close_mosaic_in(MosaicScene *s) {
    put_mosaic(0);
    mosaic_off();
    if (s)
        METHOD(SetNumber, s, 0)(s, 1);
}

// 0802CA1C
int tick_mosaic_out(MosaicScene *s) {
    if (++s->time >= s->length)
        return 1;
    put_mosaic(DIVIDE(s->length, s->time * 16));
    return 0;
}

// 0802CA42
void open_mosaic_out(void) {
    put_mosaic(0);
    mosaic_on();
}

// 0802CA72
void close_mosaic_out(MosaicScene *s) {
    FILL(PALETTES, 0, 512);
    FILL(SPRITE_PALETTES, 0, 512);
    if (s)
        METHOD(SetNumber, s, 0)(s, 1);
}
