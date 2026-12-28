// Small games: fusion dance, five keys, forcebar, punch.
#include "../addresses.h"
#include <stdint.h>

typedef struct FusionDance FusionDance;
typedef struct KeyImage KeyImage;
typedef struct Packed Packed;
typedef struct Sprite Sprite;
typedef struct SpriteList SpriteList;

// Simplest object displayed: tiles to it.
struct Sprite {
    uintptr_t methods; // +0
    int32_t depth;     // +4
    uint8_t flags;     // +8
    uint8_t unknown9[3];
    uint16_t tile;       // +12
    uint16_t tile_bytes; // +14
};
_Static_assert(sizeof(Sprite) == 16, "Sprite");

// Compressed image: size once developed in +4.
struct Packed {
    union {
        uint32_t kind;  // +0
        int32_t format; // +0
    };
    union {
        uint32_t bytes;     // +4
        int32_t bytes_word; // +4
    };
};
_Static_assert(sizeof(Packed) == 8, "Packed");

struct KeyImage {
    uint8_t unknown0[4];
    const void *pixels; // +4: 16 × 16
};
_Static_assert(sizeof(KeyImage) == 8, "KeyImage");

// List of image sprites: next sprite, next matrix (32 bytes, mixed with sprites), matrix number.
struct SpriteList {
    uint32_t *sprites;    // +0
    int16_t *matrix;      // +4
    int32_t matrix_count; // +8
};
_Static_assert(sizeof(SpriteList) == 12, "SpriteList");

typedef void (*Void1)(void *);
typedef void (*SetNumber)(void *, int);
typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;

// List sprite: attributes 0 and 1, then attribute 2; the 16 bits of the top of the second word
// belong to the matrices.
typedef struct {
    uint32_t place, tile;
} SpriteA;

typedef struct {
    SpriteA *next;
} SpriteListA;

// Scene waiting for some images (006000).
typedef struct {
    uintptr_t methods;
    int32_t frames;
} WaitScene;

typedef struct {
    uintptr_t methods;
    int32_t depth;             // +04
    uint8_t flags, pad9[3];    // +08
    uint16_t tile, tile_bytes; // +0C
    Point place;               // +10
    int32_t shown;             // +18: force sent to the screen, -1: none
    int32_t marker;            // +1C: marker place, -1: hidden
    int32_t level;             // +20: columns lit
} Gauge;

typedef struct {
    Gauge gauge;
    int32_t done;
} MashGauge; // table 0804D5BC

typedef struct {
    Gauge gauge;
    int32_t position, speed; // +24: in 1/256 point
    int32_t stopped;         // +2C
} SwingGauge;                // table 0804D20C

typedef struct {
    uintptr_t methods;
    MashGauge *gauge;
} MashGame; // table 0804B5D8

typedef struct {
    uintptr_t methods;
    int32_t depth;             // +04
    uint8_t flags, pad9[3];    // +08
    uint16_t tile, tile_bytes; // +0C
    int32_t width;             // +10: multiple of 32
    Point place;               // +14: top left corner on screen
} TextStrip;                   // table 0804AF78, 16 pixels high

typedef struct {
    uintptr_t methods;
    SwingGauge *gauge;
    TextStrip *label;
} PunchGame; // table 0804D8F0
typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef uint16_t Letter;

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

#define DANCE_KEYS 5

struct FusionDance {
    uintptr_t methods;           // +00
    int32_t depth;               // +04
    uint8_t flags, pad9[3];      // +08
    uint16_t tile, tile_bytes;   // +0C
    int32_t result;              // +10: 0 in progress, 1 successful, 2 failed
    int32_t open;                // +14: panel opening, 0-8
    int32_t index;               // +18
    int32_t delay, pace;         // +1C: images before next key
    uint8_t wanted[DANCE_KEYS];  // +24
    uint8_t given[DANCE_KEYS];   // +29
    void (*step)(FusionDance *); // +30
    Canvas canvas, backdrop;     // +34, +68
};

typedef struct Manager {
    uint32_t unknown0;
    struct {
        int32_t count;
        void *items[128];
    } active; // +004
    uint8_t unknown208[0x9F0];
    struct Manager *paused; // +BF8: Hanging scene manager
} Manager;

#define KEY_TOTAL 5

typedef struct FusionWindow {
    Sprite sprite;   // table 0804C9C8
    int32_t result;  // +10: 0 in progress, then FUSION_...
    int32_t opening; // +14: 0-8, then 8 to 0 by closing
    int32_t clock;   // +18: row of the key, or past images
    int32_t wait;    // +1C
    int32_t pace;    // +20: images per key shown, 3 × (8 - level)
    uint8_t wanted[KEY_TOTAL], given[KEY_TOTAL], pad46[2]; // +24, +29
    uintptr_t step;                                        // +30: function called to each image
    Canvas canvas, blank; // +34, +68: 160 on 64; blank: the empty frame
} FusionWindow;

typedef struct {
    uintptr_t methods;
    FusionWindow *window;
} FusionGame; // table 0804A3E8
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define TICK(o) METHOD(Void1, o, 8)(o)
enum { MESSAGE_HIT = 0, MESSAGE_SHEET = 5, MESSAGE_PAUSED_FRAME = 12 };
#define KEY_A 1
#define KEY_B 2
#define KEY_ARROWS 240
#define KEYS_MASHED (KEY_A | KEY_B | KEY_ARROWS)
#define ACTORS ((void *)RAM_actors)
#define KEYS ((const volatile Keys *)RAM_input)
#define CLOCK (*(const volatile int32_t *)RAM_clock)
#define TILES(tile) ((MEM_VRAM + 0x10000) + (tile) * 32)
#define SPRITE_TABLE TABLE_TiledSprite
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_words)((void *)(to), from, bytes)
#define TAKE_TILES(bytes) CALL(int (*)(void *, unsigned), ROM_take_tiles)(ACTORS, bytes)
#define MAKE_ROOM(bytes) CALL(void (*)(void *, unsigned), ROM_make_tile_room)(ACTORS, bytes)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define REMOVE_ACTOR(o) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, o)
#define BROADCAST(kind, m)                                                                         \
    CALL(int (*)(void *, int, const void *), ROM_broadcast_event)(ACTORS, kind, m)
#define RUN_SCENE(s) CALL(int (*)(void *), ROM_run_modal_scene)(s)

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

#define GAUGE_FULL 85
#define GAUGE_BYTES (96 * 8)
#define MARKER_BYTES (8 * 16)
#define MARKER_PIXELS ((const void *)DATA_marker_pixels_757b68)
#define GAUGE_PIXELS ((const void *)DATA_gauge_pixels)
#define GAUGE_COLUMNS                                                                              \
    ((const uint16_t(*)[4])DATA_gauge_columns) // four pixels to be extinguished per point of force
#define TEXTS ((const Letter *const *)DATA_texts)
#define BIG_FONT DATA_title_font
#define DRAW_OUTLINE                                                                               \
    (ROM_draw_letter_outline | 1) // other drawing of letters; name after the place, without proof
#define EXPAND(to, from) CALL(void (*)(void *, const void *), ROM_unpack)(to, from)
#define UNPACK(from, to) CALL(void (*)(const void *, void *), ROM_unpack_03d940)(from, to)
#define DIVIDE(by, value) CALL(int (*)(int, int), ROM_divide)(by, value)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define CREATE_CANVAS(c, width, height)                                                            \
    CALL(void (*)(Canvas *, int, int), ROM_create_canvas)(c, width, height)
#define DRAW_IMAGE(c, pixels, area, width)                                                         \
    CALL(void (*)(Canvas *, const void *, const Rect *, int), ROM_copy_rect)(c, pixels, area, width)
#define DRAW_ICON(c, pixels, area)                                                                 \
    CALL(void (*)(Canvas *, const void *, const Rect *), ROM_copy_rect_packed)(c, pixels, area)
#define DRAW_TEXT(c, text) CALL(void (*)(Canvas *, const Letter *), ROM_draw_text)(c, text)
#define KEY_IMAGES ((const KeyImage *const *)DATA_key_images) // A, B, right, left, top, bottom
#define DANCE_BACKDROP ((const Packed *)DATA_frame_packed)    // 160 × 64 pixels
enum { TEXT_WATCH = 148, TEXT_YOUR_TURN = 149 };
#define UPLOAD_DANCE(d) CALL(void (*)(FusionDance *), ROM_blit_window)(d)
#define DANCE_WAIT_KEYS ((void (*)(FusionDance *))(ROM_step_fusion_answer | 1))
#define DANCE_SHOW_KEYS ((void (*)(FusionDance *))(ROM_show_dance_keys | 1))
#define DANCE_OPEN ((void (*)(FusionDance *))(ROM_open_dance | 1))
#define KEYS_PLAYED 0xF3 // A, B and the four directions
#define COPY_BYTES(to, from, bytes)                                                                \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)((uintptr_t)(to), from, bytes)
#define DIFFERENT(a, b, bytes)                                                                     \
    CALL(int (*)(const void *, const void *, int), ROM_compare_bytes)(a, b, bytes)
#define RESUME_ACTORS() CALL(Void1, ROM_resume_actors)(ACTORS)
#define SHOW_ACTORS() CALL(Void1, ROM_show_actors)(ACTORS)
#define DRAW_ACTORS() CALL(Void1, ROM_draw_actors)(ACTORS)
#define CANVAS_PART(c, to, area)                                                                   \
    CALL(void (*)(Canvas *, uintptr_t, const Rect *), ROM_area_to_tiles)(c, to, area)
enum { FUSION_FAILED = 1, FUSION_DONE };
#define CREATE_FUSION_WINDOW(level)                                                                \
    CALL(FusionWindow *(*)(void *, int), ROM_create_fusion_dance)(0, level)
#define FUSION_CHEAT ((const uint8_t *)DATA_fusion_cheat) // 4, 1, 3, 5, 0
#define FRAME_PACKED ((const Packed *)DATA_frame_packed)
#define PRESSED_KEY(keys)                                                                          \
    CALL(int (*)(const volatile Keys *), ROM_last_pressed_key)(keys) // rank of his bit, -1 if none
TextStrip *create_centred_text(int text, const Point *middle);
TextStrip *create_centred_text(int text, const Point *middle);
MashGauge *create_mash_gauge(MashGauge *g);
Gauge *create_gauge(Gauge *g, const Point *place);
SwingGauge *create_swing_gauge(SwingGauge *g, int speed);

ALWAYS void destroy(void *o) {
    if (o)
        METHOD(SetNumber, o, 0)(o, 1);
}

static void reserve_tiles(uint16_t *tile, unsigned bytes) {
    int got = TAKE_TILES(bytes);
    if (got == -1) {
        MAKE_ROOM(bytes);
        got = TAKE_TILES(bytes);
    }
    *tile = got;
}

ALWAYS void wait_half_second(void) {
    WaitScene *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = TABLE_WaitingScene;
        s->frames = 30;
    }
    RUN_SCENE(s);
}

ALWAYS void put_sprite(SpriteListA *list, uint32_t attributes, int x, int y, unsigned tile,
                       unsigned priority) {
    SpriteA *s = list->next++;
    s->place = attributes | (x & 511) << 16 | (y & 255);
    s->tile = (s->tile & ~0xFFFu) | priority << 10 | (tile & 1023);
}

ALWAYS void dance_text(FusionDance *d, int text) {
    d->canvas.x = 80;
    d->canvas.y = 28;
    DRAW_TEXT(&d->canvas, TEXTS[text]);
}

ALWAYS Rect key_place(int column) {
    int x = 24 * column + 20;
    return (Rect){x, 44, x + 16, 60};
}

// One third of the panel. Pallet bits and the matrix index already in memory in word 1 are kept.
ALWAYS void put_dance_part(uint32_t *o, uint32_t attributes, int x, int tile, int matrix) {
    o[0] = attributes;
    uint32_t place = (attributes & 0xFE00FF00) | (uint32_t)x << 23 >> 7 | 48;
    o[0] = place;
    o[1] = (o[1] & ~1023u) | (tile & 1023);
    o[0] = (place & ~(31u << 25)) | (uint32_t)matrix << 27 >> 2;
}

ALWAYS uintptr_t tile_address(unsigned tile) { return (MEM_VRAM + 0x10000) + tile * 32; }

// Three slices of 64, 64 and 32 pixels: one object d-OAM each.
ALWAYS void blit_slices(const FusionWindow *w, Canvas *c) {
    Rect r = {0, 0, 64, 64};
    CANVAS_PART(c, tile_address(w->sprite.tile), &r);
    r = (Rect){64, 0, 128, 64};
    CANVAS_PART(c, tile_address(w->sprite.tile) + 0x1000, &r);
    r = (Rect){128, 0, 160, 64};
    CANVAS_PART(c, tile_address(w->sprite.tile) + 0x2000, &r);
}

// "Merge-Ha!"). The scene only carries the window; it is created by 08028144 and changes from one
// function to another.

// 08027DB0
FusionGame *create_fusion_game(FusionGame *g, int level) {
    if (!g && !(g = ALLOCATE(sizeof *g)))
        return 0;
    g->methods = TABLE_FusionGame;
    MAKE_ROOM(0x2800);
    g->window = CREATE_FUSION_WINDOW(level);
    ADD_ACTOR(g->window);
    return g;
}

// 08027DEE
void open_fusion_game(void) {}

// 08027DF0
void close_fusion_game(FusionGame *g) {
    REMOVE_ACTOR(g->window);
    RESUME_ACTORS();
    if (g)
        METHOD(SetNumber, g, 0)(g, 1);
}

// 08027E16
void tick_fusion_game(FusionGame *g) {
    METHOD(Void1, g->window, 8)(g->window);
    DRAW_ACTORS();
}

// 08027E2E
int show_fusion_game(FusionGame *g) {
    SHOW_ACTORS();
    return g->window->result;
}

// 08027E48
void blit_window(FusionWindow *w) { blit_slices(w, &w->canvas); }

// 08027EB0
void step_fusion_close(FusionWindow *w) {
    if (--w->opening)
        return;
    if (!DIFFERENT(w->given, FUSION_CHEAT, KEY_TOTAL) || !DIFFERENT(w->given, w->wanted, KEY_TOTAL))
        w->result = FUSION_DONE;
    else
        w->result = FUSION_FAILED;
}

// 08027EEE
void step_fusion_blink(FusionWindow *w) {
    if (++w->clock >= 32)
        w->step = (ROM_step_fusion_close | 1);
    if (w->clock & 7)
        return;
    if (w->clock & 8)
        blit_slices(w, &w->blank);
    else
        blit_window(w);
}

// 08027F74
void step_fusion_shout(FusionWindow *w) {
    if (++w->clock < 16)
        return;
    COPY_BYTES(w->canvas.pixels, w->blank.pixels, FRAME_PACKED->bytes);
    w->canvas.x = 80;
    w->canvas.y = 28;
    DRAW_TEXT(&w->canvas, TEXTS[150]);
    blit_window(w);
    w->step = (ROM_step_fusion_blink | 1);
    w->clock = 0;
}

// 08027FB8
void step_fusion_answer(FusionWindow *w) {
    if (!(KEYS->pressed & KEYS_PLAYED))
        return;
    int left = w->clock * 24 + 20;
    Rect place = {left, 44, left + 16, 60};
    int key = PRESSED_KEY(KEYS);
    if (key >= 2)
        key -= 2; // Select and Start don't count
    w->given[w->clock++] = key;
    uint8_t pixels[256];
    EXPAND(pixels, KEY_IMAGES[key]->pixels);
    DRAW_ICON(&w->canvas, pixels, &place);
    blit_window(w);
    if (w->clock != KEY_TOTAL)
        return;
    w->step = (ROM_step_fusion_shout | 1);
    w->clock = 0;
}

// 08028034
void show_dance_keys(FusionDance *d) {
    if (--d->delay)
        return;
    if (d->index >= 2 * DANCE_KEYS) {
        COPY(d->canvas.pixels, d->backdrop.pixels, DANCE_BACKDROP->bytes_word);
        dance_text(d, TEXT_YOUR_TURN);
        UPLOAD_DANCE(d);
        d->step = DANCE_WAIT_KEYS;
        d->index = 0;
        return;
    }
    if (d->index < DANCE_KEYS) {
        uint8_t pixels[16 * 16];
        EXPAND(pixels, KEY_IMAGES[d->wanted[d->index]]->pixels);
        Rect at = key_place(d->index);
        DRAW_ICON(&d->canvas, pixels, &at);
    } else {
        Rect at = key_place(d->index - DANCE_KEYS);
        DRAW_IMAGE(&d->canvas, d->backdrop.pixels + d->backdrop.width * at.top + at.left, &at, 160);
    }
    UPLOAD_DANCE(d);
    d->index++;
    d->delay = d->pace;
}

// 0802812C
void open_dance(FusionDance *d) {
    if (++d->open < 8)
        return;
    d->step = DANCE_SHOW_KEYS;
    d->index = 0;
    d->delay = 1;
}

// 08028144
FusionDance *create_fusion_dance(FusionDance *d, int level) {
    if (!d && !(d = ALLOCATE(sizeof *d)))
        return 0;
    d->methods = SPRITE_TABLE;
    d->tile_bytes = 160 * 64;
    reserve_tiles(&d->tile, 160 * 64);
    d->methods = TABLE_FusionDance;
    CREATE_CANVAS(&d->canvas, 160, 64);
    CREATE_CANVAS(&d->backdrop, 160, 64);
    d->result = 0;
    d->flags = 0;
    d->depth = 0;
    d->pace = (8 - level) * 3;
    d->open = 0;
    d->step = DANCE_OPEN;
    UNPACK(DANCE_BACKDROP, d->backdrop.pixels);
    COPY(d->canvas.pixels, d->backdrop.pixels, DANCE_BACKDROP->bytes_word);
    UPLOAD_DANCE(d);
    for (int i = 0; i < DANCE_KEYS; i++)
        d->wanted[i] = RANDOM_BELOW(6);
    d->canvas.colour = 2;
    d->canvas.shadow = 1;
    d->canvas.plot = DRAW_OUTLINE;
    d->canvas.align = 1;
    d->canvas.font = BIG_FONT;
    dance_text(d, TEXT_WATCH);
    return d;
}

// 0802821A
void tick_dance(FusionDance *d) { d->step(d); }

// 08028224
int draw_dance(FusionDance *d, SpriteList *list) {
    if (!d->open)
        return 0;
    uint32_t *o = list->sprites;
    int16_t *m = list->matrix;
    list->matrix += 16;
    int matrix = list->matrix_count++;
    int shrink = DIVIDE(d->open, 2048); // 256: real size
    int missing = d->open - 8;
    put_dance_part(o, 0xC0002100, (d->open * 40 + missing * 32 - missing * 120) / 8, d->tile,
                   matrix);
    put_dance_part(o + 2, 0xC0002100, (d->open * 104 + missing * 32 - missing * 120) / 8,
                   d->tile + 128, matrix);
    put_dance_part(o + 4, 0xC000A100, (d->open * 168 + missing * 16 - missing * 120) / 8,
                   d->tile + 256, matrix);
    m[3] = shrink;
    m[7] = 0;
    m[11] = 0;
    m[15] = shrink;
    list->sprites = o + 6;
    return 0;
}

// 08030000
void open_mash_game(MashGame *s) {
    s->gauge = create_mash_gauge(0);
    ADD_ACTOR(s->gauge);
}

// 08030018
void close_mash_game(MashGame *s) {
    REMOVE_ACTOR(s->gauge);
    destroy(s);
}

// 08030038
int tick_mash_game(MashGame *s) {
    BROADCAST(MESSAGE_PAUSED_FRAME, 0);
    TICK(s->gauge);
    if (!s->gauge->done)
        return 0;
    wait_half_second();
    return 1;
}

// 0803018C.
MashGauge *create_mash_gauge(MashGauge *g) {
    if (!g && !(g = ALLOCATE(sizeof *g)))
        return 0;
    create_gauge(&g->gauge, (const Point *)DATA_in_create_mash_gauge);
    g->gauge.methods = TABLE_MashGauge;
    g->gauge.level = 0;
    g->gauge.marker = 0;
    g->done = 0;
    return g;
}

// 080301B8
void tick_mash_gauge(MashGauge *g) {
    if (!(KEYS->pressed & KEYS_MASHED)) {
        g->gauge.level = (g->gauge.level * 31) >> 5;
        return;
    }
    g->gauge.level += 10;
    if (g->gauge.level >= GAUGE_FULL) {
        g->gauge.level = GAUGE_FULL;
        g->done = 1;
    }
    if (g->gauge.marker < g->gauge.level)
        g->gauge.marker = g->gauge.level;
}

// 080301F8
Gauge *create_gauge(Gauge *g, const Point *place) {
    if (!g && !(g = ALLOCATE(sizeof *g)))
        return 0;
    g->methods = SPRITE_TABLE;
    g->tile_bytes = GAUGE_BYTES + MARKER_BYTES;
    reserve_tiles(&g->tile, GAUGE_BYTES + MARKER_BYTES);
    g->methods = TABLE_Gauge;
    g->place = *place;
    g->level = GAUGE_FULL;
    g->shown = -1;
    g->marker = -1;
    g->flags = 16;
    g->depth = g->place.y;
    COPY(TILES(g->tile) + GAUGE_BYTES, MARKER_PIXELS, MARKER_BYTES);
    return g;
}

// 08030274
int draw_gauge(Gauge *g, SpriteListA *list) {
    if (g->level != g->shown) {
        uint8_t pixels[GAUGE_BYTES];
        g->shown = g->level;
        COPY(pixels, GAUGE_PIXELS, GAUGE_BYTES);
        for (int i = g->level; i < GAUGE_FULL; i++)
            for (int k = 0; k < 4; k++)
                pixels[GAUGE_COLUMNS[i][k]] = 1;
        COPY(TILES(g->tile), pixels, GAUGE_BYTES);
    }
    if (g->marker != -1) // 8 × 16
        put_sprite(list, 0xA000, g->place.x + g->marker + 1, g->place.y - 3,
                   g->tile + GAUGE_BYTES / 32, 1);
    for (int i = 0; i < 3; i++) // 32 × 8
        put_sprite(list, 0x40006000, g->place.x + 32 * i, g->place.y, g->tile + 8 * i, 1);
    return 0;
}

// 08030384
PunchGame *create_punch_game(PunchGame *s, int speed) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    s->methods = TABLE_PunchGame;
    s->gauge = create_swing_gauge(0, speed);
    Point middle = {120, 148};
    s->label = create_centred_text(TEXT_PUNCH, &middle);
    return s;
}

// 080303C4
void open_punch_game(PunchGame *s) {
    ADD_ACTOR(s->gauge);
    ADD_ACTOR(s->label);
}

// 080303DC
void close_punch_game(PunchGame *s) {
    REMOVE_ACTOR(s->label);
    REMOVE_ACTOR(s->gauge);
    destroy(s);
}

// 08030404
int tick_punch_game(PunchGame *s) {
    TICK(s->gauge);
    if (!s->gauge->stopped)
        return 0;
    wait_half_second();
    return s->gauge->gauge.marker + 1;
}

// 080309F4
SwingGauge *create_swing_gauge(SwingGauge *g, int speed) {
    if (!g && !(g = ALLOCATE(sizeof *g)))
        return 0;
    create_gauge(&g->gauge, (const Point *)DATA_in_create_swing_gauge);
    g->gauge.methods = TABLE_SwingGauge;
    g->position = 0;
    g->stopped = 0;
    g->speed = (speed * 656) >> 8;
    return g;
}

// 08030A2C
int show_swing_gauge(SwingGauge *g) {
    if (g->stopped)
        g->gauge.marker = CLOCK & 4 ? g->position >> 8 : -1;
    return 1;
}

// 08030A4C
void tick_swing_gauge(SwingGauge *g) {
    if (g->stopped)
        return;
    if (KEYS->pressed & KEY_A) {
        g->stopped = 1;
        return;
    }
    g->position += g->speed;
    if (g->position < 0) {
        g->position = -g->position;
        g->speed = -g->speed;
    } else if (g->position > GAUGE_FULL << 8) {
        g->position = 2 * (GAUGE_FULL << 8) - g->position;
        g->speed = -g->speed;
    }
    g->gauge.marker = g->position >> 8;
}
