// End credits.
#include "../addresses.h"
#include <stdint.h>

typedef void (*Void1)(void *);
typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;
typedef uint16_t Letter;
typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;

typedef struct {
    uint8_t align, line_height;  // +00: 0 left, 1 centered, 2 right
    uint8_t shadow, colour;      // +02
    int32_t x, y;                // +04
    uintptr_t font;              // +0C
    Rect clip;                   // +10
    uintptr_t plot;              // +20: draw a letter
    uint8_t *pixels;             // +24
    int32_t width, height, size; // +28
} Canvas;

typedef struct {
    uintptr_t methods; // 08049338
    int32_t clock;     // +04: 160 images per pair
    int32_t leaving;   // +08: closes at next melt
    int32_t locked;    // +0C: neither A nor B closes it
    int32_t text;      // +10: number in TEXTS
    Canvas canvas;     // +14
} Credits;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))
#define KEY_A 1
#define KEY_B 2
#define KEY_DOWN 128

// Numbers in TEXTS.
enum {
    TEXT_CANCEL = 26,
    TEXT_STATS = 55, // by characteristic: equal, higher, lower
    TEXT_LEVEL_LOW = 67,
    TEXT_LEVEL_OK, // "RqLvl" in two colors
    TEXT_ZENIE = 153,
    TEXT_PRICE,
    TEXT_SELL = 156,
    TEXT_QUANTITY,
    TEXT_CREDITS = 1355,
    TEXT_CREDITS_END = 1449,
};

#define KEYS ((const volatile Keys *)RAM_input)
#define EFFECTS RAM_sound_effects // 03003898 + 0x5C4
#define TEXTS ((const Letter *const *)DATA_texts)
#define CREDITS_FONT DATA_dialogue_font
#define CREDITS_SMALL_FONT DATA_button_font
#define DRAW_SHADOW (ROM_draw_letter_shadow | 1)
#define SCREEN_PALETTE ((const void *)DATA_palette)
#define SOUND(n) (DATA_sound + 12 * (n))
enum { SOUND_REFUSED = 38, SOUND_MOVE = 39, SOUND_SOLD = 41, SOUND_PUNCH = 62 };
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define RELEASE(block) CALL(Void1, ROM_free_block)(block)
#define COPY_WORDS(to, from, bytes)                                                                \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_halves)(to, from, bytes)
#define FILL_WORDS(to, value, bytes)                                                               \
    CALL(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_words)(to, value, bytes)
#define FILL_BYTES(to, value, bytes)                                                               \
    CALL(void (*)(void *, int, int), ROM_fill_bytes)(to, value, bytes)
#define PLAY(sound)                                                                                \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, sound, 64, 0)
#define NUMBER_CELLS(cells, map, first)                                                            \
    CALL(void (*)(const Rect *, uintptr_t, int), ROM_number_map_cells)(cells, map, first)
#define CREATE_CANVAS(c, width, height)                                                            \
    CALL(void (*)(Canvas *, int, int), ROM_create_canvas)(c, width, height)
#define DESTROY_CANVAS(c) CALL(void (*)(Canvas *, int), ROM_destroy_canvas)(c, 0)
#define SHOW_CANVAS(c, to) CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles)(c, to)
#define DRAW_TEXT(c, text) CALL(void (*)(Canvas *, const Letter *), ROM_draw_text)(c, text)
#define PALETTE_BG MEM_PALETTE
#define PALETTE_SPRITES (MEM_PALETTE + 0x200)
#define VIDEO MEM_VRAM
#define REG16(offset) (*(volatile uint16_t *)(IO_DISPCNT + (offset)))
#define REG8(offset) (*(volatile uint8_t *)(IO_DISPCNT + (offset)))
enum { CREDITS_HOLD = 127, CREDITS_NEXT, CREDITS_FADED = 144, CREDITS_SHOWN = 160 };
void draw_credits_role(Credits *s, const Letter *text);
void draw_credits_name(Credits *s, const Letter *text);
ALWAYS Point pixels(const Point *place) { return (Point){place->x >> 8, place->y >> 8}; }

ALWAYS void draw_credits(Credits *s, const Letter *text, uintptr_t font, int y, int line_height,
                         uintptr_t to) {
    Canvas *c = &s->canvas;
    FILL_BYTES(c->pixels, 0, c->size);
    c->font = font;
    c->x = 120;
    c->y = y;
    c->line_height = line_height;
    if (text)
        DRAW_TEXT(c, text);
    SHOW_CANVAS(c, to);
}

ALWAYS void draw_credits_pair(Credits *s) {
    draw_credits_name(s, TEXTS[s->text]);
    draw_credits_role(s, TEXTS[s->text + 1]);
}

// 080335BC
Credits *create_credits(Credits *s, int locked) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    s->methods = TABLE_Credits;
    CREATE_CANVAS(&s->canvas, 240, 64);
    s->text = TEXT_CREDITS;
    s->clock = CREDITS_FADED;
    s->leaving = 0;
    s->locked = locked;
    s->canvas.colour = 2;
    s->canvas.shadow = 1;
    s->canvas.plot = DRAW_SHADOW;
    s->canvas.align = 1;
    return s;
}

// 08033606
void destroy_credits(Credits *s, int release) {
    s->methods = TABLE_Credits;
    DESTROY_CANVAS(&s->canvas);
    s->methods = TABLE_Scene;
    if (release)
        RELEASE(s);
}

// 0803362A
void draw_credits_role(Credits *s, const Letter *text) {
    draw_credits(s, text, CREDITS_SMALL_FONT, 16, 8, VIDEO + 0x3C40);
}

// 08033664.
void draw_credits_name(Credits *s, const Letter *text) {
    draw_credits(s, text, CREDITS_FONT, 24, 16, VIDEO + 0x40);
}

// 0803369E
void open_credits(Credits *s) {
    FILL_WORDS(PALETTE_SPRITES, 0, 512);
    FILL_WORDS(PALETTE_BG, 0, 512);
    FILL_WORDS(VIDEO, 0, 0x18000);
    FILL_WORDS(VIDEO, 0, 64);
    FILL_WORDS(VIDEO + 0xF000, 0, 0x1000);
    Rect name_cells = {0, 6, 30, 14}, role_cells = {0, 10, 30, 18};
    NUMBER_CELLS(&name_cells, VIDEO + 0xF800, 1);
    NUMBER_CELLS(&role_cells, VIDEO + 0xF000, 241);
    REG16(0x08) = 0x1E83;
    REG16(0x0A) = 0x1F83;
    REG8(0x52) = 0;
    REG8(0x53) = 0;
    REG16(0x10) = 0;
    REG16(0x12) = 0;
    REG16(0x14) = 0;
    REG16(0x16) = 0;
    REG16(0x50) = 0x2043; // the two planes mingle in the bottom
    REG16(0x00) = 0x300;
    draw_credits_pair(s);
    COPY_WORDS(PALETTE_BG, SCREEN_PALETTE, 512);
    COPY_WORDS(PALETTE_SPRITES, SCREEN_PALETTE, 512);
}

// 0803377A
void close_credits(void) {}

// 0803377C
int tick_credits(Credits *s) {
    if (!s->locked && !s->leaving && KEYS->pressed & (KEY_A | KEY_B)) {
        s->leaving = 1;
        PLAY(SOUND(SOUND_REFUSED));
    }
    s->clock++;
    if (s->clock < CREDITS_NEXT) {
        if (s->leaving || KEYS->held & KEY_DOWN)
            s->clock = CREDITS_HOLD;
    } else if (s->clock == CREDITS_NEXT) {
        s->text += 2;
        if (s->text >= TEXT_CREDITS_END) {
            s->leaving = 1;
            s->text = TEXT_CREDITS;
        }
    } else if (s->clock <= CREDITS_FADED) {
        REG8(0x52) = CREDITS_FADED - s->clock;
        if (s->clock == CREDITS_FADED) {
            if (s->leaving)
                return 1;
            draw_credits_pair(s);
        }
    } else if (s->clock <= CREDITS_SHOWN) {
        REG8(0x52) = s->clock - CREDITS_FADED;
        if (s->clock == CREDITS_SHOWN)
            s->clock = 0;
    }
    return 0;
}
