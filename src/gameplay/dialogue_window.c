// Dialogue window.
#include "../addresses.h"
#include <stdint.h>

typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef uint16_t Letter;
typedef struct {
    uint32_t place, tile;
} Sprite; // attributes 0 and 1, attribute 2

typedef struct {
    Sprite *sprites;    // +0: next free sprite
    uint16_t *matrices; // +4: next free matrix, 16 half-words each
    int32_t count;      // +8: matrices used
} DrawList;

typedef struct {
    const uint16_t *glyphs;
    int32_t wide;
} Font; // +4: letter width beyond 254

typedef struct {
    uint8_t align, spacing, shadow, colour; // +0
    int32_t x, y;                           // +4
    const Font *font;                       // +12
    Rect clip;                              // +16
    uintptr_t plot;                         // +32: Draws a letter
    uint8_t *pixels;                        // +36
    int32_t width, height, size;            // +40
} Canvas;

typedef struct {
    const Letter *start, *end;
    int32_t width, last;
} Line;

// Framework for dialogue.
typedef struct {
    int32_t lines, width; // +0
    int32_t x, y;         // +8
    const void *picture;  // +16
} WindowStyle;

// Dialogue window. A line that starts with "-" is a choice; code 8 changes color.
typedef struct Window {
    uintptr_t methods;
    int32_t depth;              // +4
    uint8_t flags, pad9[3];     // +8
    uintptr_t target_methods;   // +12: second object, which follows the choice cursor
    const Letter *page;         // +16: start of text
    const Letter *cursor, *end; // +20: next letter, end of line
    int32_t lines, page_full;   // +28
    int32_t portrait, centered; // +36
    int32_t first, pressed;     // +44: first line of the page, A or B key
    int32_t choice, choices;    // +52
    int32_t marked;             // +60: already written choices
    struct {
        uint8_t x, y;
    } marks[4];                      // +64
    void *pointer;                   // +72: choice cursor
    const WindowStyle *style;        // +76
    int32_t open, width, tick;       // +80: opening, from 1 to 8
    int32_t x, y;                    // +92
    uint8_t pen_x, pen_y, pad102[2]; // +100
    int32_t sprite_x[4];             // +104: the last is the portrait
    uint16_t tiles[4];               // +120
    Canvas canvas;                   // +128
    int (*state)(struct Window *);   // +180
} Window;

typedef struct {
    uint16_t unknown0, held, pressed;
} Keys;
#define INLINE static inline __attribute__((always_inline))
enum { KEY_A = 1, KEY_B = 2, KEY_UP = 64, KEY_DOWN = 128, KEY_R = 256, KEY_L = 512 };
#define FN(type, address) ((type)((address) | 1))
#define ACTORS ((void *)RAM_actors)
#define KEYS ((const Keys *)RAM_input)
#define TEXT_SPEED (*(const uint8_t *)RAM_options)
#define ANSWER (*(int32_t *)RAM_answer) // choice made, or -1
#define OBJ_TILES (MEM_VRAM + 0x10000)
#define DIALOGUE_FONT ((const Font *)DATA_dialogue_font)
#define STYLES ((const WindowStyle *)DATA_styles)
#define ALLOCATE FN(void *(*)(uint32_t), ROM_allocate_block)
#define FREE FN(void (*)(void *), ROM_free_block)
#define UNPACK FN(void (*)(const void *, void *), ROM_unpack_03d940)
#define DIVIDE FN(int (*)(int, int), ROM_divide)           // divider, dividend
#define DIVIDE_BOTH FN(uint64_t (*)(int, int), ROM_divide) // quotient, then stays in the high half
#define COPY_HALVES FN(void (*)(void *, const void *, uint32_t), ROM_copy_halves)
#define FREE_TILES(tile) FN(void (*)(void *, int), ROM_free_tiles)(ACTORS, tile)
#define APPEND_ACTOR(a) FN(void (*)(void *, void *), ROM_append_actor)(ACTORS, a)
#define REMOVE_ACTOR(a) FN(void (*)(void *, void *), ROM_remove_actor)(ACTORS, a)
#define CREATE_POINTER                                                                             \
    FN(void *(*)(void *, void *), ROM_create_pointer) // cursor following an object
#define CREATE_CANVAS FN(Canvas *(*)(Canvas *, int, int), ROM_create_canvas)
#define DESTROY_CANVAS FN(void (*)(Canvas *, int), ROM_destroy_canvas)
#define DRAW_GLYPH FN(void (*)(Canvas *, unsigned), ROM_draw_glyph)
#define CUT_LINE FN(void (*)(Canvas *, const Letter *, int, Line *), ROM_cut_line)
#define COPY_AREA FN(void (*)(Canvas *, uintptr_t, const Rect *), ROM_area_to_tiles)
int skip_choice_mark(Window *w, const Letter **text, int apply);
INLINE uintptr_t tile_address(int tile) { return OBJ_TILES + tile * 32; }

INLINE int glyph_width(const Font *f, unsigned letter) {
    return (letter < 255 ? f->glyphs[f->glyphs[letter]] : f->wide) + 1;
}

// First line of a page: count lines and choices, then place the pen in height.
INLINE void start_page(Window *w) {
    int count = 0;
    Line line;
    line.end = w->cursor;
    w->choices = 0;
    w->marked = 0;
    do {
        int width = w->style->width;
        if (skip_choice_mark(w, &line.end, 0)) {
            w->choices++;
            if (!w->centered)
                width -= 20;
        }
        CUT_LINE(&w->canvas, line.end, width, &line);
        count++;
    } while (count < w->style->lines && !line.last);
    w->pen_y = w->centered ? w->style->y + (w->style->lines - count) * 7 : w->style->y;
    if (w->choices && !w->pointer) {
        w->pointer = CREATE_POINTER(0, w ? &w->target_methods : 0);
        APPEND_ACTOR(w->pointer);
    }
}

INLINE void start_line(Window *w) {
    if (w->first)
        start_page(w);
    else
        w->pen_y += 14;

    int width = w->style->width;
    int choice = skip_choice_mark(w, &w->cursor, 1);
    if (choice && !w->centered)
        width -= 20;
    Line line;
    CUT_LINE(&w->canvas, w->cursor, width, &line);
    w->page_full = line.last;
    w->cursor = line.start;
    w->end = line.end;
    if (w->centered)
        w->pen_x = w->style->x + ((width - line.width) >> 1);
    else
        w->pen_x = choice ? w->style->x + 20 : w->style->x;
    if (choice) {
        int i = w->marked++;
        w->marks[i].x = w->pen_x;
        w->marks[i].y = w->pen_y;
    }
    w->first = 0;
    if (++w->lines >= w->style->lines)
        w->page_full = 1;
}

// The page is written and a key is pressed: next page, or end and answer.
INLINE void leave_page(Window *w) {
    if (w->pointer) {
        REMOVE_ACTOR(w->pointer);
        w->pointer = 0;
    }
    w->pressed = 0;
    if (*w->end) {
        UNPACK(w->style->picture, w->canvas.pixels);
        w->page_full = 0;
        w->lines = 0;
        w->cursor = w->end;
        w->first = 1;
        return;
    }
    if (w->choices)
        ANSWER = KEYS->pressed & KEY_B ? -1 : w->choice;
    w->state = FN(int (*)(Window *), ROM_close_window);
}

INLINE void resize_canvas(Canvas *c, int width, int height) {
    c->width = width;
    c->height = height;
    c->size = width * height;
    c->clip.right = width;
    c->clip.bottom = height;
}

// 64 pixels high, spread from the center according to the opening (eighths).
INLINE Sprite *write_slice(Sprite *s, uint32_t attributes, const Window *w, int i, int half,
                           uint32_t matrix) {
    int k = w->open - 8;
    int x = (w->sprite_x[i] * w->open + k * half - w->x * k) / 8;
    s->place = attributes | (x & 511u) << 16 | ((w->y + 224) & 255) | matrix;
    s->tile = (s->tile & ~0x3ffu) | (w->tiles[i] & 0x3ff);
    return s + 1;
}

// 0800ADA0
void show_window_text(Window *w) {
    Rect r = {0, 0, 64, 64};
    COPY_AREA(&w->canvas, tile_address(w->tiles[0]), &r);
    r = (Rect){64, 0, 128, 64};
    COPY_AREA(&w->canvas, tile_address(w->tiles[1]), &r);
    r = (Rect){128, 0, 160, 64};
    COPY_AREA(&w->canvas, tile_address(w->tiles[2]), &r);
}

// 0800AE00
int skip_choice_mark(Window *w, const Letter **text, int apply) {
    if (**text == '\n')
        ++*text;
    else if (*text != w->page)
        return 0;
    while (**text == 8) {
        if (apply)
            w->canvas.colour = (*text)[1];
        *text += 2;
    }
    if (**text != '-')
        return 0;
    ++*text;
    while (**text == ' ')
        ++*text;
    return 1;
}

// 0800AE64
int close_window(Window *w) { return --w->open == 0; }

// 0800AE74
void type_letter(Window *w) {
    if (w->page_full && w->cursor == w->end) {
        if (w->pressed) {
            leave_page(w);
            return;
        }
    } else if (w->cursor == w->end) {
        start_line(w);
    }
    if (w->cursor == w->end)
        return;
    while (*w->cursor == 8) {
        w->canvas.colour = w->cursor[1];
        w->cursor += 2;
        if (w->cursor == w->end)
            return;
    }
    w->canvas.x = w->pen_x;
    w->canvas.y = w->pen_y;
    DRAW_GLYPH(&w->canvas, *w->cursor);
    w->pen_x += glyph_width(w->canvas.font, *w->cursor);
    w->cursor++;
}

// 0800B0A8
int write_window(Window *w) {
    w->pressed = (KEYS->pressed & (KEY_A | KEY_B)) != 0;
    if (w->choices) {
        if (KEYS->pressed & KEY_UP && w->choice)
            w->choice--;
        if (KEYS->pressed & KEY_DOWN && w->choice < w->choices - 1)
            w->choice++;
    }
    if (KEYS->held & KEY_L && w->y > 34)
        w->y -= 2;
    if (KEYS->held & KEY_R && w->y < 126)
        w->y += 2;
    int speed = TEXT_SPEED, letters = 1;
    if (speed >= 4)
        letters = speed - 3;
    else if (!w->pressed && DIVIDE_BOTH(5 - speed, ++w->tick) >> 32)
        return 0;
    do
        type_letter(w);
    while (--letters);
    show_window_text(w);
    return 0;
}

// 0800B156
int open_window(Window *w) {
    if (++w->open >= 8) {
        if (!w->portrait)
            w->centered = 1;
        if (*w->cursor == '^') {
            w->cursor++;
            w->centered = 1;
        }
        w->end = w->cursor;
        w->page = w->cursor;
        w->state = FN(int (*)(Window *), ROM_write_window);
    }
    return 0;
}

// 0800B188
Window *create_window(Window *w, const uint16_t *tiles, const Letter *text, const Point *at,
                      int style, const void *portrait, int portrait_left) {
    if (!w && !(w = ALLOCATE(sizeof *w)))
        return w;
    w->methods = TABLE_Window;
    w->target_methods = DATA_in_create_window;
    Canvas *c = &w->canvas;
    CREATE_CANVAS(c, 160, 64);
    w->cursor = text;
    w->centered = 0;
    w->lines = 0;
    w->first = 1;
    w->x = at->x;
    w->y = at->y;
    w->page_full = 0;
    w->choice = 0;
    w->choices = 0;
    w->pointer = 0;
    w->flags = 0;
    w->depth = 0;
    w->tick = 0;
    c->font = DIALOGUE_FONT;
    c->spacing = 15;
    COPY_HALVES(w->tiles, tiles, sizeof w->tiles);
    w->portrait = 0;
    if (portrait) {
        w->portrait = 1;
        w->width = 224;
        // The canvas is first used to unfold the portrait, 64 × 64.
        resize_canvas(c, 64, 64);
        UNPACK(portrait, c->pixels);
        Rect all = {0, 0, 64, 64};
        COPY_AREA(c, tile_address(w->tiles[3]), &all);
        resize_canvas(c, 160, 64);
        int x = w->x - 112;
        if (portrait_left) {
            w->sprite_x[3] = x;
            w->sprite_x[0] = x + 64;
            w->sprite_x[1] = x + 128;
            w->sprite_x[2] = x + 192;
        } else {
            w->sprite_x[0] = x;
            w->sprite_x[1] = x + 64;
            w->sprite_x[2] = x + 128;
            w->sprite_x[3] = x + 160;
        }
    } else {
        w->width = 160;
        int x = w->x - 80;
        w->sprite_x[0] = x;
        w->sprite_x[1] = x + 64;
        w->sprite_x[2] = x + 128;
    }
    w->style = &STYLES[style];
    UNPACK(w->style->picture, c->pixels);
    c->colour = 2;
    show_window_text(w);
    w->open = 1;
    w->state = FN(int (*)(Window *), ROM_open_window);
    return w;
}

// 0800B2BE
void destroy_window(Window *w, int release) {
    w->methods = TABLE_Window;
    w->target_methods = DATA_in_create_window;
    for (int i = w->portrait + 2; i >= 0; i--)
        FREE_TILES(w->tiles[i]);
    if (w->pointer)
        REMOVE_ACTOR(w->pointer);
    DESTROY_CANVAS(&w->canvas, 0);
    w->methods = TABLE_Sprite;
    if (release)
        FREE(w);
}

// 0800B32C
int tick_window(Window *w) {
    if (KEYS->pressed & KEY_B) {
        ANSWER = -1;
        w->state = FN(int (*)(Window *), ROM_close_window);
    }
    return w->state(w);
}

// 0800B354
void choice_place(Point *out, const Window *w) {
    int x = w->sprite_x[0] + w->marks[w->choice].x;
    out->y = w->y + w->marks[w->choice].y - 32;
    out->x = x;
}

// 0800B374
int draw_window(const Window *w, DrawList *list) {
    if (!w->open)
        return 0;
    uint16_t *matrix = list->matrices;
    list->matrices += 16;
    uint32_t number = (list->count++ & 31u) << 25;
    int scale = DIVIDE(w->open, 0x800);
    Sprite *next = write_slice(list->sprites, 0xc0002100, w, 0, 32, number);
    next = write_slice(next, 0xc0002100, w, 1, 32, number);
    next = write_slice(next, 0xc000a100, w, 2, 16, number);
    if (w->portrait)
        next = write_slice(next, 0xc0002100, w, 3, 32, number);
    matrix[3] = scale;
    matrix[7] = 0;
    matrix[11] = 0;
    matrix[15] = scale;
    list->sprites = next;
    return 0;
}
