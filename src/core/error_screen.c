// Error screen and console.
#include "../addresses.h"
#include <stdint.h>

typedef struct Text Text;

typedef void (*Void1)(void *);
typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;
typedef uint16_t Letter;
typedef struct {
    const uint16_t *glyphs;
    int32_t wide;
} Font; // +0: place of each letter, in half words, then width and

struct Text {
    uint8_t align; // +0: 0 left, 1 centered, 2 right; bit 2: stop at first line
    uint8_t line_height, shadow, colour;     // +1
    int32_t x, y;                            // +4: y, 12 pixels below the top of the letters
    const Font *font;                        // +12
    Rect clip;                               // +16
    void (*draw)(Text *, unsigned, Point *); // +32: Draws a letter and advances
};

typedef struct {
    Text text;
    uint8_t *pixels;             // +36
    int32_t width, height, size; // +40
} Canvas;

typedef struct {
    int32_t position, step;    // 1/16384 d
    uint32_t data;             // +8
    uint16_t left, right;      // +12
    uint8_t changes;           // +16: 1 active, 2 frequency, 4 starting, 8 sample, 16 volume
    uint8_t mode;              // +17: 1 loop, 2 round trip, 4 back
    uint8_t volume;            // +18
    int8_t pan;                // +19
    uint16_t rate, pad22;      // +20
    uintptr_t mix;             // +24
    int32_t speed, start, end; // +28
    uintptr_t sample;          // +40
    void *owner;               // +44
    uint32_t pitch;            // +48: 1 << 14 = original speed
    uint8_t master, pad53[3];  // +52
    uint32_t pad56[2];
} Voice;

typedef struct {
    Voice voice;
    uint32_t pitch, target; // +64: frequency without vibrato, slide goal
    int8_t volume;          // +72
    uint8_t pan;            // +73
    uint8_t flags;          // +74: bits 0 and 1 effect at each step, 4 current note, 8 goal set
    uint8_t step;           // +75: not volume
    uint8_t volume_slide, slide, retrigger; // +76: last non-zero parameters
    uint8_t speed, depth, phase;            // +79: vibrato
    uint8_t wait, pad83;                    // +82
    uintptr_t tick;                         // +84: effect of each step
    uint8_t mask, last_mask;                // +88: 0x11 note, 0x22 sample, 0x44 volume, 0x88 effect
    uint8_t note, sample, row_volume, effect, param, byte95; // +90
} Track;

typedef struct {
    const uint8_t *const *patterns;
    const uint8_t *order;
    uintptr_t samples; // +8: 12 byte cards
    const uint8_t *masks;
    uint8_t tempo, speed;
} Song;

#define TRACKS 15

typedef struct {
    uint8_t ticks, row, rows, speed, tempo, playing; // ticks: not remaining in line
    uint16_t length, left;                           // +6: step samples, remaining
    uint16_t pad10;
    const Song *song;     // +12
    int32_t order;        // +16
    const uint8_t *data;  // +20
    Track tracks[TRACKS]; // +24
} Player;

#define EFFECTS_COUNT 16

typedef struct {
    int32_t busy, now, done;
    Player music;                 // +12
    Voice effects[EFFECTS_COUNT]; // +0x5C4
} Sound;

typedef struct {
    uintptr_t handlers[14];
} Interrupts;

typedef struct {
    uint8_t unknown0[2];
    uint16_t held; // +2: keys held
} Keys;

#define CALL(type, address) ((type)((address) | 1))
#define SOUND_SYSTEM ((void *)RAM_sound)
#define REGISTER(offset) (*(volatile uint16_t *)(IO_DISPCNT + (offset)))
#define DISPLAY_CONTROL REGISTER(0)
#define INTERRUPT_MASTER REGISTER(0x208)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define ERROR_PALETTE ((const void *)DATA_error_palette) // 16 colours
#define ERROR_FONT ((const Font *)DATA_error_font)
#define TEXT_TITLE ((const Letter *)DATA_text_title)         // "Failure to Assertion!"
#define TEXT_NARROW ((const Letter *)DATA_text_narrow)       // « %S »
#define TEXT_FILE ((const Letter *)DATA_text_file)           // File
#define TEXT_LINE ((const Letter *)DATA_text_line)           // Line
#define TEXT_NUMBER ((const Letter *)DATA_text_number)       // « %d »
#define TEXT_CONDITION ((const Letter *)DATA_text_condition) // "Condition"
#define TEXT_ERROR ((const Letter *)DATA_text_error)         // "Error"
enum { COLOUR_VALUE = 2, COLOUR_LABEL, COLOUR_TITLE };
#define REG16(address) (*(volatile uint16_t *)(address))
#define SOUND ((Sound *)RAM_sound)
#define INTERRUPTS ((Interrupts *)RAM_interrupts)
#define KEYS ((Keys *)RAM_input)
#define UPDATE_KEYS(k) CALL(void (*)(Keys *), ROM_poll_pad)(k)
#define WAIT_INTERRUPT(mask) CALL(void (*)(Interrupts *, int), ROM_wait_interrupt)(INTERRUPTS, mask)
#define WAKE_KEYS 0x304 // Select, L and R
void draw_format(Text *t, const Letter *format, ...);
void format_letters(Letter *out, const Letter *format, ...);
void draw_text(Text *t, const Letter *text);
void draw_wrapped(Text *t, int width, const Letter *text);

// 0803DF14
void fail(const Letter *message, const char *file, int line, int is_condition) {
    INTERRUPT_MASTER = 0;
    CALL(Void1, ROM_cut_sound)(SOUND_SYSTEM);
    CALL(void (*)(void), ROM_init_heap)(); // the heap goes empty
    DISPLAY_CONTROL = 0x404;               // mode 4, background 2
    REGISTER(0x20) = 256;                  // bottom 2 at scale 1, without offset
    REGISTER(0x22) = 0;
    REGISTER(0x24) = 0;
    REGISTER(0x26) = 256;
    *(volatile uint32_t *)IO_BG2X = 0;
    *(volatile uint32_t *)IO_BG2Y = 0;

    Canvas c;
    Text *t = &c.text;
    CALL(void (*)(Canvas *, int, int), ROM_create_canvas)(&c, 240, 160);
    CALL(void (*)(void *, int, int), ROM_fill_bytes)(c.pixels, 0, c.size);
    t->font = ERROR_FONT;
    t->shadow = 1;
    t->draw = CALL(void (*)(Text *, unsigned, Point *), ROM_draw_letter_shadow);
    t->line_height = 10;
    t->y = 10;
    t->x = 120;
    t->align = 1;
    t->colour = COLOUR_TITLE;
    draw_text(t, TEXT_TITLE);

    Letter name[256];
    format_letters(name, TEXT_NARROW, file);
    t->y = 30;
    t->x = 3;
    t->align = 0;
    t->colour = COLOUR_LABEL;
    draw_text(t, TEXT_FILE);
    t->colour = COLOUR_VALUE;
    draw_wrapped(t, 220, name);
    t->colour = COLOUR_LABEL;
    t->x = 3;
    draw_text(t, TEXT_LINE);
    t->colour = COLOUR_VALUE;
    draw_format(t, TEXT_NUMBER, line);
    t->colour = COLOUR_LABEL;
    draw_text(t, is_condition ? TEXT_CONDITION : TEXT_ERROR);
    t->colour = COLOUR_VALUE;
    draw_wrapped(t, 220, message);

    CALL(void (*)(void *, const void *, unsigned), ROM_copy_halves)
    ((void *)MEM_PALETTE, ERROR_PALETTE, 32);
    COPY((void *)MEM_VRAM, c.pixels, 240 * 160);
    for (;;) {
    }
}

// 0803FA0C
void restart_console(void) {
    CALL(void (*)(Sound *), ROM_stop_sound)(SOUND);
    REG16(IO_IME) = 0;
    REG16(IO_DISPCNT) = 0x80;
    for (uintptr_t at = IO_BG0HOFS; at < IO_BG2PA; at += 2)
        REG16(at) = 0; // scrolling layers
    __asm__ volatile("svc 0" : : : "r0", "r1", "r2", "r3", "cc", "memory");
}

// 0803FA38
void sleep_console(void) {
    unsigned enabled = REG16(IO_IE), shown = REG16(IO_DISPCNT);
    REG16(IO_DISPCNT) = 0x80;
    for (int i = 0; i < 30; i++)
        WAIT_INTERRUPT(1);
    REG16(IO_IE) = 0x3000; // keys and cartridge
    REG16(IO_KEYCNT) = 0xC000 | WAKE_KEYS;
    __asm__ volatile("svc 3" : : : "r0", "r1", "r2", "r3", "cc", "memory");
    REG16(IO_IE) = enabled;
    REG16(IO_KEYCNT) = 0;
    REG16(IO_DISPCNT) = shown;
    do {
        WAIT_INTERRUPT(1);
        UPDATE_KEYS(KEYS);
    } while (KEYS->held & WAKE_KEYS);
}
