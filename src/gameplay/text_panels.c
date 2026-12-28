// Text panels, with or without choice, reviews.
#include "../addresses.h"
#include <stdint.h>

typedef struct Canvas Canvas;
typedef struct Panel Panel;

typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    const uint16_t *glyphs;
    int32_t default_width;
} Font; // glyphs[letter]: place of its width in glyphs

struct Canvas {
    uint8_t align;       // +0: 0 left, 1 centered, 2 right
    uint8_t line_height; // +1: 0 left, 1 centered, 2 right
    uint8_t shadow;      // +2
    uint8_t colour;      // +3
    int32_t x;           // +4
    int32_t y;           // +8
    union {
        uintptr_t font;        // +12
        const Font *font_font; // +12
    };
    Rect clip;       // +16
    uintptr_t plot;  // +32: Draws a letter
    uint8_t *pixels; // +36
    int32_t width;   // +40
    int32_t height;  // +44
    int32_t size;    // +48
};
_Static_assert(sizeof(Canvas) == 52, "Canvas");

typedef void (*Void1)(void *);
typedef struct {
    int32_t x, y;
} Point;
typedef uint16_t Letter;

typedef struct {
    uint8_t unknown0[60];
    volatile int32_t equipment[4];                              // +3C: numbers in EQUIPMENT
    uint16_t strength, power, endurance, energy_defence, speed; // +4C: with equipment
    uint8_t unknown56[18];
} Member;

#define ITEM_COUNT 83

typedef struct {
    uint8_t active, unknown1;  // +000: Character played
    uint8_t items[ITEM_COUNT]; // +002: quantities
    uint8_t unknown55[0x49F];
    volatile int32_t zenie; // +4F4
    Member members[9];      // +4F8
} GameData;

typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;

// List sprite: attributes 0 and 1, then attribute 2; the 16 bits of the top of the second word
// belong to the matrices.
typedef struct {
    uint32_t place, tile;
} Sprite;

typedef struct {
    Sprite *next;
} SpriteList;
typedef struct {
    const Letter *start, *end;
    int32_t width, last;
} Line; // result of 0803DE6A

typedef struct {
    uintptr_t methods;
    int32_t depth;             // +04
    uint8_t flags, pad9[3];    // +08
    uint16_t tile, tile_bytes; // +0C
    int32_t width;             // +10: multiple of 32
    Point place;               // +14: top left corner on screen
} TextStrip;                   // table 0804AF78, 16 pixels high

struct Panel {
    uintptr_t methods; // +00: 0804ABD8
    int32_t depth;     // +04
    uint8_t flags, pad9[3];
    uintptr_t target_methods; // +0C: 0804AC04, what the hand (080178C8) questions
    int32_t choice_count;     // +10
    Point choices[8];         // +14: in the panel
    void *pointer;            // +54: hand, only with choices
    int32_t fade;             // +58: 0 transparent, 16 opaque
    int32_t fades;            // +5C: False if the card already uses the color mix
    int (*step)(Panel *);     // +60: true when the panel is finished
};

// Steps: Addresses of the cartridge, as in the original.
typedef int (*PanelStep)(Panel *);

typedef struct {
    uint32_t unknown0;
    int32_t count;
    void *items[128];
} Manager; // active actors

typedef struct {
    uintptr_t methods;         // 0804B3D8
    int32_t depth;             // +04
    uint8_t flags, pad9[3];    // +08
    uint16_t tile, tile_bytes; // +0C
    int32_t width;             // +10: multiple of 32
    int32_t x, y;              // +14: corner on screen
} Notice;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))
#define KEY_A 1
#define KEY_B 2
#define KEY_UP 64
#define KEY_DOWN 128
#define GAME ((GameData *)RAM_game)
#define DISPLAY ((void *)RAM_display)
#define ACTORS ((void *)RAM_actors)
#define KEYS ((const volatile Keys *)RAM_input)
#define ANSWER (*(volatile int32_t *)RAM_answer) // choice made, or -1
#define TEXTS ((const Letter *const *)DATA_texts)
#define PANEL_FONT ((const Font *)DATA_dialogue_font)
#define DRAW_SHADOW (ROM_draw_letter_shadow | 1)
#define DRAW_OUTLINE                                                                               \
    (ROM_draw_letter_outline | 1) // other drawing of letters; name after the place, without proof
#define TILES(tile) ((MEM_VRAM + 0x10000) + (tile) * 32)
#define SPRITE_TABLE TABLE_TiledSprite
#define ROOT_TABLE TABLE_Sprite
#define HARDWARE(address) (*(volatile uint16_t *)(address))
#define BG_CONTROL(n) HARDWARE(IO_BG0CNT + 2 * (n))
#define BG_SCROLL ((volatile uint16_t *)IO_BG0HOFS)
#define BLEND_CONTROL HARDWARE(IO_BLDCNT)
#define BLEND_FRONT (*(volatile uint8_t *)IO_BLDALPHA)
#define BLEND_BACK (*(volatile uint8_t *)0x04000053)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define RELEASE(block) CALL(Void1, ROM_free_block)(block)
#define FILL_WORDS(to, value, bytes)                                                               \
    CALL(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_words)(to, value, bytes)
#define FILL_BYTES(to, value, bytes)                                                               \
    CALL(void (*)(void *, int, int), ROM_fill_bytes)(to, value, bytes)
#define RECOLOUR(to, from, map, bytes)                                                             \
    CALL(void (*)(void *, const void *, const void *, unsigned), ROM_recolour)(to, from, map, bytes)
#define TAKE_TILES(bytes) CALL(int (*)(void *, unsigned), ROM_take_tiles)(ACTORS, bytes)
#define MAKE_ROOM(bytes) CALL(void (*)(void *, unsigned), ROM_make_tile_room)(ACTORS, bytes)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define REMOVE_ACTOR(o) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, o)
#define HIDE_LAYER(n) CALL(void (*)(void *, int), ROM_display_hide_layer)(DISPLAY, n)
#define SHOW_LAYER(n) CALL(void (*)(void *, int), ROM_display_show_layer)(DISPLAY, n)
#define CREATE_POINTER(target) CALL(void *(*)(void *, void *), ROM_create_pointer)(0, target)
#define NUMBER_CELLS(cells, map, first)                                                            \
    CALL(void (*)(const Rect *, uintptr_t, int), ROM_number_map_cells)(cells, map, first)
#define CREATE_CANVAS(c, width, height)                                                            \
    CALL(void (*)(Canvas *, int, int), ROM_create_canvas)(c, width, height)
#define DESTROY_CANVAS(c) CALL(void (*)(Canvas *, int), ROM_destroy_canvas)(c, 0)
#define SHOW_CANVAS(c, to) CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles)(c, to)
#define CANVAS_PART(c, to, area)                                                                   \
    CALL(void (*)(Canvas *, uintptr_t, const Rect *), ROM_area_to_tiles)(c, to, area)
#define FILL_RECT(c, area, colour)                                                                 \
    CALL(void (*)(Canvas *, const Rect *, int), ROM_fill_rect)(c, area, colour)
#define FILL_STRIPES(c, x, y, width, height)                                                       \
    CALL(void (*)(Canvas *, int, int, int, int), ROM_fill_stripes)(c, x, y, width, height)
#define DRAW_FRAME(c, area) CALL(void (*)(Canvas *, const Rect *), ROM_draw_frame)(c, area)
#define DRAW_LETTER(c, letter) CALL(void (*)(Canvas *, int), ROM_draw_glyph)(c, letter)
#define DRAW_TEXT(c, text) CALL(void (*)(Canvas *, const Letter *), ROM_draw_text)(c, text)
#define PRINT(c, format, value)                                                                    \
    CALL(void (*)(Canvas *, const Letter *, int), ROM_draw_format)(c, format, value)
#define CUT_LINE(c, text, width, line)                                                             \
    CALL(void (*)(Canvas *, const Letter *, int, Line *), ROM_cut_line)(c, text, width, line)
#define TEXT_WIDTH(font, text)                                                                     \
    CALL(int (*)(const Font *, const Letter *), ROM_text_width)(font, text)

enum {
    TEXT_CANCEL = 26,
    TEXT_STATS = 55, // STR, POW, END, SPD: three colors each (equal, better, less good)
    TEXT_LEVEL_OK = 67,
    TEXT_LEVEL_TOO_LOW, // level requested
    TEXT_PUNCH = 152,   // « Press A Button To Punch »
    TEXT_ZENIE,
    TEXT_PRICE,
    TEXT_BUY,
};

#define PANEL_AREA                                                                                 \
    ((const volatile Rect *)RAM_panel_area) // on screen: 72, 8, 240, 160 at the start
#define PANEL_ZENIE                                                                                \
    (*(const volatile int32_t *)                                                                   \
         RAM_panel_zenie) // true to write the zenies at the bottom of the panel
#define PANEL_FIRST_TILE (*(const volatile uint16_t *)RAM_tiles)
#define PANEL_MAP (MEM_VRAM + 0xe000)
#define PANEL_COLOURS ((const void *)DATA_panel_colours) // conversion of the panel colors
#define PANEL_CLOSED ((PanelStep)(ROM_panel_closed | 1))
#define PANEL_FADES_OUT ((PanelStep)(ROM_fade_panel_out | 1))
#define PANEL_WAITS ((PanelStep)(ROM_choose_in_panel | 1))
#define PANEL_FADES_IN ((PanelStep)(ROM_fade_panel_in | 1))
#define OBJECT_TILES (MEM_VRAM + 0x10000)
#define TEXT_WIDTH_B(font, text)                                                                   \
    CALL(int (*)(uintptr_t, const Letter *), ROM_text_width)(font, text)
#define NOTICE_FONT DATA_notice_font

static void reserve_tiles(uint16_t *tile, unsigned bytes) {
    int got = TAKE_TILES(bytes);
    if (got == -1) {
        MAKE_ROOM(bytes);
        got = TAKE_TILES(bytes);
    }
    *tile = got;
}

ALWAYS void put_sprite(SpriteList *list, uint32_t attributes, int x, int y, unsigned tile,
                       unsigned priority) {
    Sprite *s = list->next++;
    s->place = attributes | (x & 511) << 16 | (y & 255);
    s->tile = (s->tile & ~0xFFFu) | priority << 10 | (tile & 1023);
}

ALWAYS void set_panel_blend(int fade) {
    BLEND_FRONT = fade;
    BLEND_BACK = 16 - fade;
}

ALWAYS void leave_panel(Panel *p) {
    if (p->pointer)
        REMOVE_ACTOR(p->pointer);
    p->step = p->fades ? PANEL_FADES_OUT : PANEL_CLOSED;
}

ALWAYS int letter_width(const Font *f, int letter) {
    return letter >= 255 ? f->default_width : f->glyphs[f->glyphs[letter]];
}

ALWAYS uintptr_t tile_address(int tile) { return OBJECT_TILES + tile * 32; }

// Tiles of an object: if the space is missing, the manager releases it first.
ALWAYS int reserve_tiles_b(unsigned bytes) {
    int tile = TAKE_TILES(bytes);
    if (tile == -1) {
        MAKE_ROOM(bytes);
        tile = TAKE_TILES(bytes);
    }
    return tile;
}

// Adds a song to the list of display; the input rotation bits do not change.
ALWAYS void put_sprite_b(uint32_t **cursor, uint32_t attributes, int x, int y, int tile,
                         int priority) {
    uint32_t *o = *cursor;
    o[0] = (attributes & 0xFE00FF00) | (x & 0x1FF) << 16 | (y & 0xFF);
    o[1] = (o[1] & ~0xFFFu) | (tile & 0x3FF) | priority << 10;
    *cursor = o + 2;
}

// 0802BECC
Notice *create_notice(Notice *n, int width, const Letter *text, const Point *at) {
    if (!n && !(n = ALLOCATE(sizeof *n)))
        return 0;
    n->methods = SPRITE_TABLE;
    n->tile_bytes = width * 32;
    n->tile = reserve_tiles_b(width * 32);
    n->methods = TABLE_NoticeStrip;
    n->width = width;
    Canvas c;
    CREATE_CANVAS(&c, width, 32);
    c.font = NOTICE_FONT;
    c.align = 1;
    c.colour = 2;
    c.shadow = 1;
    c.plot = DRAW_OUTLINE;
    c.x = n->width / 2;
    c.y = 22;
    FILL_BYTES(c.pixels, 0, c.size);
    DRAW_TEXT(&c, text);
    n->x = at->x - n->width / 2;
    n->y = at->y - 16;
    for (int x = 0; x < n->width; x += 32) {
        Rect cell = {x, 0, x + 32, 32};
        CANVAS_PART(&c, tile_address(n->tile) + x * 32, &cell);
    }
    n->depth = 0;
    n->flags = 0;
    DESTROY_CANVAS(&c);
    return n;
}

// 0802BFBC
Notice *show_notice(int text, const Point *at) {
    const Letter *letters = TEXTS[text];
    int width = (TEXT_WIDTH_B(NOTICE_FONT, letters) + 33) >> 5 << 5;
    MAKE_ROOM(width * 32);
    return create_notice(0, width, letters, at);
}

// 0802BFEC
int draw_text_notice(const Notice *n, uint32_t **cursor) {
    uint32_t *at = *cursor;
    for (int x = 0; x < n->width; x += 32)
        put_sprite_b(&at, 0x80002000, n->x + x, n->y, n->tile + x, 0);
    *cursor = at;
    return 0;
}

// ---------------------------------------------------------------------------
// Text at the bottom of the screen (table 0804B3D8, created by 0802BFBC).

// 0802C040
int text_strip_message(void *strip, int kind) {
    if (kind == 39)
        REMOVE_ACTOR(strip);
    return 0;
}

// 08030860
TextStrip *create_text_strip(TextStrip *t, int width, const Letter *text, const Point *middle) {
    if (!t && !(t = ALLOCATE(sizeof *t)))
        return 0;
    t->methods = SPRITE_TABLE;
    t->tile_bytes = width * 16;
    reserve_tiles(&t->tile, width * 16);
    t->methods = TABLE_TextStrip;
    t->width = width;
    Canvas c;
    CREATE_CANVAS(&c, width, 16);
    c.font_font = PANEL_FONT;
    c.align = 1;
    c.colour = 2;
    c.shadow = 1;
    c.plot = DRAW_OUTLINE;
    c.x = t->width / 2;
    c.y = 12;
    FILL_BYTES(c.pixels, 0, c.size);
    DRAW_TEXT(&c, text);
    t->place = (Point){middle->x - t->width / 2, middle->y - 8};
    for (int x = 0; x < t->width; x += 32) {
        Rect part = {x, 0, x + 32, 16};
        CANVAS_PART(&c, TILES(t->tile) + x * 16, &part);
    }
    t->depth = 0;
    t->flags = 0;
    DESTROY_CANVAS(&c);
    return t;
}

// 08030950
TextStrip *create_centred_text(int text, const Point *middle) {
    const Letter *letters = TEXTS[text];
    int width = (unsigned)(TEXT_WIDTH(PANEL_FONT, letters) + 33) >> 5 << 5;
    MAKE_ROOM(width * 16);
    return create_text_strip(0, width, letters, middle);
}

// 08030980
int draw_text_strip(const TextStrip *t, SpriteList *list) {
    for (int x = 0; x < t->width; x += 32)
        put_sprite(list, 0x80006000, t->place.x + x, t->place.y, t->tile + x / 2, 0);
    return 0;
}

// 08030B20.
int panel_closed(void) { return 1; }

// 08030B24.
int fade_panel_out(Panel *p) {
    p->fade--;
    set_panel_blend(p->fade);
    return p->fade == 0;
}

// 08030B46
void close_panel(Panel *p) { leave_panel(p); }

// 08030B6C
int choose_in_panel(Panel *p) {
    int pressed = KEYS->pressed;
    if (p->choice_count) {
        if (pressed & KEY_UP && --ANSWER < 0)
            ANSWER = p->choice_count - 1;
        if (pressed & KEY_DOWN && ++ANSWER >= p->choice_count)
            ANSWER = 0;
    }
    if (pressed & KEY_B) {
        ANSWER = -1;
        leave_panel(p);
    }
    if (KEYS->pressed & KEY_A)
        leave_panel(p);
    return 0;
}

// 08030BF4.
int fade_panel_in(Panel *p) {
    p->fade++;
    set_panel_blend(p->fade);
    if (p->fade >= 16)
        p->step = PANEL_WAITS;
    return 0;
}

// 08030C16
Panel *create_panel(Panel *p, const Letter *text) {
    if (!p && !(p = ALLOCATE(sizeof *p)))
        return 0;
    p->methods = TABLE_Panel;
    p->target_methods = DATA_in_create_panel;
    p->choice_count = 0;
    p->pointer = 0;
    FILL_WORDS(PANEL_MAP, 0, 0x800);
    const volatile Rect *area = PANEL_AREA;
    Rect cells = {0, 0, (area->right - area->left) / 8, (area->bottom - area->top) / 8};
    int first = PANEL_FIRST_TILE;
    NUMBER_CELLS(&cells, PANEL_MAP, first);
    uintptr_t tiles = MEM_VRAM + first * 64;
    FILL_WORDS(tiles, 0, (area->right - area->left) * (area->bottom - area->top));

    Canvas c;
    CREATE_CANVAS(&c, area->right - area->left, area->bottom - area->top);
    c.font_font = PANEL_FONT;
    c.line_height = 14;
    c.colour = 2;
    c.shadow = 1;
    c.plot = DRAW_SHADOW;
    Rect r = {c.width - 8, 0, c.width, c.height - 8};
    FILL_RECT(&c, &r, 0);
    r = (Rect){0, c.height - 8, c.width, c.height};
    FILL_RECT(&c, &r, 0);
    FILL_STRIPES(&c, 4, 4, c.width - 16, c.height - 16);
    r = (Rect){0, 0, c.width - 8, c.height - 8};
    DRAW_FRAME(&c, &r);

    int y = 20, left = 8, width = 0, new_line = 1;
    do {
        if (new_line) { // the continuation of a cut line keeps the withdrawal from its beginning
            width = area->right - area->left - 24;
            left = 8;
            for (; *text == 8; text += 2)
                c.colour = text[1];
            if (*text == '-') {
                do
                    text++;
                while (*text == ' ');
                width -= 16;
                left += 16;
                p->choices[p->choice_count++] = (Point){left, y};
            }
        }
        Line line;
        CUT_LINE(&c, text, width, &line);
        int x = left;
        for (const Letter *l = line.start; l != line.end; l++) {
            if (*l == 8) {
                c.colour = *++l;
                continue;
            }
            c.x = x;
            c.y = y;
            DRAW_LETTER(&c, *l);
            x += letter_width(c.font_font, *l) + 1;
        }
        text = line.end;
        new_line = *text == '\n';
        y += 14;
        if (new_line)
            while (*++text == '\n')
                y += 14;
    } while (*text);

    if (PANEL_ZENIE) {
        c.align = 2;
        c.x = c.width - 16;
        c.y = c.height - 16;
        PRINT(&c, TEXTS[TEXT_ZENIE], GAME->zenie);
    }
    if (p->choice_count) {
        ANSWER = 0;
        p->pointer = CREATE_POINTER(&p->target_methods);
        ADD_ACTOR(p->pointer);
    }
    RECOLOUR(c.pixels, c.pixels, PANEL_COLOURS,
             (area->right - area->left) * (area->bottom - area->top));
    BG_SCROLL[0] = -area->left;
    BG_SCROLL[1] = -area->top;
    if (BLEND_CONTROL & 63) {
        p->step = PANEL_WAITS;
        p->fades = 0;
    } else {
        p->step = PANEL_FADES_IN;
        p->fades = 1;
        BLEND_FRONT = 0;
        BLEND_BACK = 16;
        p->fade = 0;
        BLEND_CONTROL = 0x3E41;
    }
    BG_CONTROL(0) = 0x1C80;
    SHOW_CANVAS(&c, tiles);
    SHOW_LAYER(0);
    DESTROY_CANVAS(&c);
    return p;
}

// 08030F78
void destroy_panel(Panel *p, int release) {
    p->methods = TABLE_Panel;
    p->target_methods = DATA_in_create_panel;
    HIDE_LAYER(0);
    if (p->fades) {
        BLEND_CONTROL = 0x1040;
        BLEND_FRONT = 16;
        BLEND_BACK = 16;
    }
    p->methods = ROOT_TABLE;
    if (release)
        RELEASE(p);
}

// 08030FB4
int draw_panel(void) { return 0; }

// 08030FB8
void panel_choice_place(Point *out, const Panel *p) {
    const Point *choice = &p->choices[ANSWER];
    *out = (Point){choice->x + PANEL_AREA->left, choice->y + PANEL_AREA->top};
}
