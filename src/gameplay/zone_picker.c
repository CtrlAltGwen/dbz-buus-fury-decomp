// Choosing a place on the world map.
#include "../addresses.h"
#include <stdint.h>

typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int16_t x, y;
} Point16;
typedef uint16_t Letter;
typedef struct {
    int32_t count;
} Animation;

typedef struct {
    uintptr_t methods;         // +000
    int32_t depth;             // +004
    uint8_t flags, pad9[3];    // +008: bits 4 and 5 = priority
    uint16_t tile, tile_bytes; // +00C
    uint8_t direction, frame;  // +010
    uint16_t timer;            // +012: images passed in the state
    void *state, *motion;      // +014
    uint8_t unknown1C[0x34];
    const Animation *animation; // +050
    uint8_t unknown54[0x138];
    uint32_t commands[2]; // +18C: sequence of orders
    uint8_t unknown194[8];
    uint32_t footprint; // +19C: right-of-way to the ground, read by 080097C2
    Point place;        // +1A0: 1/256 pixel
    int32_t z;          // +1A8
    uint8_t unknown1AC[28];
    int32_t guarding;   // +1C8
    int32_t vulnerable; // +1CC
    uint8_t side;       // +1D0: camp copied in the shots
} Actor;

// Common start of displayed objects.
typedef struct {
    uintptr_t methods;
    int32_t depth;             // +4
    uint8_t flags, pad9[3];    // +8: bits 4 and 5 = priority
    uint16_t tile, tile_bytes; // +C
} Sprite;

typedef struct {
    int32_t x, y, height;   // +0: 1/1024 of pixel
    int32_t heading, pitch; // +C: 1/1024 of 256th tower
    int32_t unknown14;
    Rect camera;  // +18: visible part, in pixels
    Point corner; // +28: the same corner, with the shaking
    uint8_t unknown30[0x60];
    int32_t flying; // +90
    uint8_t unknown94[0x14];
    const uint32_t *cells[3]; // +A8: free cells; second for shooting
} Display;

typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;
typedef struct {
    int32_t count;
    void *items[];
} List;

typedef struct {
    uintptr_t methods;
    int16_t left, top, right, bottom; // +4: right and bottom are counted 15 and 7 pixels too short
} Zone;

typedef struct {
    Sprite sprite;
    Zone *zone;        // +10: chosen
    int32_t timer;     // +14
    int32_t names[32]; // +18: text of each zone, -1: none; numbered since last
    int32_t name;      // +98: text shown, -1: none
} ZonePicker;

// 52 bytes drawing area, with its text (src/gameplay/menu_parts.c).
typedef struct {
    uint8_t align, line_height;  // +0: 1 centered
    uint8_t shadow, colour;      // +2
    int32_t x, y;                // +4
    uintptr_t font;              // +C
    Rect clip;                   // +10
    uintptr_t plot;              // +20: draw a letter
    uint8_t *pixels;             // +24
    int32_t width, height, size; // +28
} Canvas;

typedef struct {
    int32_t number, name;
} ZoneName;
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

enum { DOWN, UP, LEFT, RIGHT }; // directions; ^ 1 gives the opposite
enum {
    KEY_A = 1,
    KEY_RIGHT = 16,
    KEY_LEFT = 32,
    KEY_UP = 64,
    KEY_DOWN = 128,
    KEYS_A_B_ARROWS = 0xF3
};
#define DISPLAY ((Display *)RAM_display)
#define PLAYER (*(Actor **)RAM_player)
#define ACTORS ((void *)RAM_actors)
#define KEYS ((const Keys *)RAM_input)
#define TEXTS ((const Letter *const *)DATA_texts)
#define DIRECTIONS ((const Point *)DATA_directions_07268c) // a pixel down, up, left, right
#define TILES(tile) ((MEM_VRAM + 0x10000) + (tile) * 32)
#define SPRITE_TABLE TABLE_TiledSprite
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define TAKE_TILES(bytes) CALL(int (*)(void *, unsigned), ROM_take_tiles)(ACTORS, bytes)
#define MAKE_ROOM(bytes) CALL(void (*)(void *, unsigned), ROM_make_tile_room)(ACTORS, bytes)
#define ZONES ((const List *)RAM_zones)
#define PICKER_TABLE TABLE_ZonePicker
#define PICKER_BYTES 0xF40 // one corner (2 tiles), then the text, 240 × 16
#define CORNER_PIXELS ((const void *)DATA_corner_pixels)
#define CREATE_CANVAS(c, width, height)                                                            \
    CALL(void (*)(Canvas *, int, int), ROM_create_canvas)(c, width, height)
#define DESTROY_CANVAS(c) CALL(void (*)(Canvas *, int), ROM_destroy_canvas)(c, 0)
#define UNPACK(from, to) CALL(void (*)(const void *, void *), ROM_unpack_03d940)(from, to)
#define DRAW_TEXT(c, text) CALL(void (*)(Canvas *, const Letter *), ROM_draw_text)(c, text)
#define CANVAS_PART(c, to, area)                                                                   \
    CALL(void (*)(const Canvas *, uintptr_t, const Rect *), ROM_area_to_tiles)(c, to, area)
#define NAME_TOP 136

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

ALWAYS int magnitude(int v) { return v < 0 ? -v : v; }

// Tiles of an object: if the space is missing, the manager releases it first.
static void take_sprite_tiles(Sprite *s, unsigned bytes) {
    s->methods = SPRITE_TABLE;
    s->tile_bytes = bytes;
    int tile = TAKE_TILES(bytes);
    if (tile == -1) {
        MAKE_ROOM(bytes);
        tile = TAKE_TILES(bytes);
    }
    s->tile = tile;
}

// A material sprite; the place in the palette already written in memory is kept.
ALWAYS void put_sprite(uint32_t *o, uint32_t attributes, int x, int y, unsigned flags,
                       unsigned tile) {
    o[0] = (attributes & 0xFE00FF00) | (uint32_t)x << 23 >> 7 | (uint8_t)y;
    o[1] = (o[1] & ~0xFFFu) | (flags >> 4 & 3) << 10 | (tile & 1023);
}

ALWAYS Rect zone_area(const Zone *z) {
    return (Rect){z->left, z->top, z->right + 15, z->bottom + 7};
}

ALWAYS Point zone_centre(const Zone *z) {
    Rect r = zone_area(z);
    return centre(&r);
}

// 0803643C
ZonePicker *create_zone_picker(ZonePicker *p, int number) {
    if (!p && !(p = ALLOCATE(sizeof *p)))
        return 0;
    take_sprite_tiles(&p->sprite, PICKER_BYTES);
    p->sprite.methods = PICKER_TABLE;
    p->timer = 0;
    p->sprite.flags = 0x11;
    p->zone = ZONES->items[ZONES->count - number - 1];
    COPY(TILES(p->sprite.tile), CORNER_PIXELS, 64);
    for (int i = 0; i < 32; i++)
        p->names[i] = -1;
    p->name = -1;
    return p;
}

// 080364C6
void draw_zone_name(const ZonePicker *p) {
    Canvas c;
    CREATE_CANVAS(&c, 240, 16);
    UNPACK((const void *)DATA_title_picture, c.pixels);
    c.font = DATA_button_font;
    c.x = 120;
    c.y = 11;
    c.colour = 2;
    c.shadow = 1;
    c.plot = (ROM_draw_letter_shadow | 1);
    c.align = 1;
    DRAW_TEXT(&c, TEXTS[p->name]);
    Rect part = {0, 0, 32, 16}; // 0875A790
    for (int i = 0; i < 7; i++) {
        CANVAS_PART(&c, TILES(p->sprite.tile) + i * 512 + 64, &part);
        part.left += 32;
        part.right += 32;
    }
    part.right = 240;
    CANVAS_PART(&c, TILES(p->sprite.tile) + 7 * 512 + 64, &part);
    DESTROY_CANVAS(&c);
}

// 0803656C
void pick_next_zone(ZonePicker *p, int direction) {
    const Zone *start = p->zone;
    Point from = zone_centre(start);
    const Point *d = &DIRECTIONS[direction];
    int best = 0x7FFFFFFF;
    for (int i = 0; i < ZONES->count; i++) {
        Zone *z = ZONES->items[i];
        if (z == start)
            continue;
        Point to = zone_centre(z);
        int dx = to.x - from.x, dy = to.y - from.y;
        int ahead = dx * d->x + dy * d->y;
        int aside = magnitude(dx * d->y + dy * d->x);
        if (ahead < aside)
            continue;
        int score = ahead * ahead + aside * aside * 9;
        if (score >= best)
            continue;
        best = score;
        p->zone = z;
        p->name = p->names[ZONES->count - i - 1];
    }
    if (p->name != -1)
        draw_zone_name(p);
}

// 0803669E
void tick_zone_picker(ZonePicker *p) {
    if (KEYS->pressed & KEY_LEFT)
        pick_next_zone(p, LEFT);
    if (KEYS->pressed & KEY_RIGHT)
        pick_next_zone(p, RIGHT);
    if (KEYS->pressed & KEY_UP)
        pick_next_zone(p, UP);
    if (KEYS->pressed & KEY_DOWN)
        pick_next_zone(p, DOWN);
    if (KEYS->pressed & KEY_A)
        METHOD(void (*)(Zone *, Actor *), p->zone, 4)(p->zone, PLAYER);
}

// 08036730
int project_zone_picker(ZonePicker *p) {
    p->sprite.depth = zone_centre(p->zone).y;
    return 1;
}

// 08036780
void draw_picker_corner(const ZonePicker *p, uint32_t **cursor, const Point16 *at,
                        uint32_t attributes) {
    int x = at->x - DISPLAY->corner.x, y = at->y - DISPLAY->corner.y;
    if (x < -8 || x >= 240 || y < -8 || y >= 160)
        return;
    put_sprite(*cursor, attributes, x, y, p->sprite.flags, p->sprite.tile);
    *cursor += 2;
}

// 08036804
int draw_zone_picker(ZonePicker *p, uint32_t **cursor) {
    uint32_t *o = *cursor;
    if (++p->timer & 16) {
        Rect r = zone_area(p->zone);
        Point16 at = {r.left, r.top};
        draw_picker_corner(p, &o, &at, 0x00002000);
        at.y = r.bottom - 8;
        draw_picker_corner(p, &o, &at, 0x20002000);
        at.x = r.right - 8;
        draw_picker_corner(p, &o, &at, 0x30002000);
        at.y = r.top;
        draw_picker_corner(p, &o, &at, 0x10002000);
    }
    if (p->name != -1) {
        for (int i = 0; i < 7; i++, o += 2)
            put_sprite(o, 0x80006000, i * 32, NAME_TOP, p->sprite.flags,
                       p->sprite.tile + 2 + i * 16);
        put_sprite(o, 0x40002000, 224, NAME_TOP, p->sprite.flags, p->sprite.tile + 2 + 7 * 16);
        o += 2;
    }
    *cursor = o;
    return 0;
}

// 08036914
int zone_picker_message(ZonePicker *p, int kind, const ZoneName *m) {
    if (kind == 11) {
        COPY(TILES(p->sprite.tile), CORNER_PIXELS, 64);
        return 0;
    }
    if (kind != 35)
        return 0;
    p->names[m->number] = m->name;
    if (ZONES->items[ZONES->count - m->number - 1] == p->zone) {
        p->name = m->name;
        draw_zone_name(p);
    }
    return 1;
}
