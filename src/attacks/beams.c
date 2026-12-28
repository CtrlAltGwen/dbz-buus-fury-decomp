// Player beam attacks.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Command Command;
typedef struct Display Display;
typedef struct Flame Flame;
typedef struct Frame Frame;
typedef struct Hit Hit;
typedef struct Sprite Sprite;
typedef struct Strike Strike;

struct Frame {
    int8_t x;              // +0
    int8_t y;              // +1
    uint8_t width;         // +2
    uint8_t height;        // +3
    uint32_t attributes;   // +4
    const uint8_t *pixels; // +8
};
_Static_assert(sizeof(Frame) == 12, "Frame");

typedef struct {
    int32_t x, y;
} Point;

struct Command {
    uintptr_t methods; // +0 destroy, +4 start, +8 move, +12 finish?, +16 can stay the last?
    Command *next;     // +4
};

typedef struct {
    Command *first;
    void *owner; // +4
} Commands;

typedef struct {
    int32_t count;
} Animation;

typedef struct {
    uint8_t unknown0[0x54];
    const Animation *animations[]; // +54
} Sheet;

// See docs/tranches/00e000.md.
struct Actor {
    uintptr_t methods; // +0
    int32_t depth;     // +4
    uint8_t flags;     // +8: bits 4 and 5 = priority
    uint8_t unknown9[3];
    uint16_t tile;       // +12
    uint16_t tile_bytes; // +14
    uint8_t direction;   // +16: 0 low, 1 high, 2 left, 3 right
    uint8_t frame;       // +17: 0 low, 1 high, 2 left, 3 right
    uint16_t timer;      // +18: images passed in the state
    void *state;         // +20
    void *motion;        // +24
    uint8_t unknown28[52];
    const Animation *animation; // +80
    uint8_t unknown84[4];
    const Sheet *sheet; // +88
    uint8_t unknown92[280];
    int16_t offset_x;    // +372: image shift
    int16_t offset_y;    // +374: image shift
    Point shadow_offset; // +376
    uint8_t unknown384[12];
    union {
        Commands commands;           // +396
        uint32_t commands_uword2[2]; // +396: sequence of orders
    };
    uint8_t unknown404[8];
    uint32_t footprint; // +412: right-of-way to the ground, read by 080097C2
    union {
        Point place; // +416: 1/256 of pixel
        struct {
            int32_t x; // +416: 1/256 pixel; z in 1/1024 for flight routes
            int32_t y; // +420: 1/256 pixel; z in 1/1024 for flight routes
        };
    };
    int32_t z;       // +424: 1/256 pixel; z in 1/1024 for flight routes
    int32_t heading; // +428: heading, 1024 for a round
    uint8_t unknown432[24];
    int32_t guarding;   // +456
    int32_t vulnerable; // +460
    uint8_t side;       // +464: camp, copied in the genre of the blows
    uint8_t unknown465[19];
    int32_t order; // +484: here, not asked to a ring (0: none); elsewhere, stage of the fight
    uint8_t unknown488[8];
    Actor *followers; // +496: first follower, leader
    Actor *leader;    // +500: first follower, leader
    Actor *next;      // +504: in the list of followers
    Actor *previous;  // +508: in the list of followers
    uint8_t unknown512[4];
    int32_t
        safe_time; // +516: here, place of a follower on the circle; elsewhere, number of living followers
    uint8_t unknown520[8];
    int32_t mark; // +528: time noted, read by rule 08039876
    uint8_t unknown532[16];
};
_Static_assert(sizeof(Actor) == 548, "Actor");

typedef struct {
    uint8_t energy, type;
} Attack;

struct Hit {
    uint8_t direction; // +0
    uint8_t unknown1[3];
    int32_t scale;        // +4: out of 1024
    const Attack *attack; // +8
    void *source;         // +12
    int32_t critical;     // +16
    uint32_t raw;         // +20
    int32_t damage;       // +24: 1/1024 point
};
_Static_assert(sizeof(Hit) == 28, "Hit");

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

// Messages 0 (flick a zone) and 1 (flick a given actor).
struct Strike {
    uint8_t kind; // +0: 0: an enemy hit, 1: a player hit
    uint8_t unknown1[3];
    Rect area;    // +4
    Hit hit;      // +20
    void *sender; // +48
};
_Static_assert(sizeof(Strike) == 52, "Strike");

struct Display {
    int32_t x;       // +0: 1/1024 of pixel
    int32_t y;       // +4: 1/1024 of pixel
    int32_t height;  // +8: 1/1024 of pixel
    int32_t heading; // +12: 1/1024 of 256th tower
    int32_t pitch;   // +16: 1/1024 of 256th tower
    uint8_t unknown20[4];
    Rect camera;  // +24: visible part, in pixels
    Point origin; // +40: corner of the view, including shaking
    uint8_t unknown48[96];
    int32_t flight; // +144: not zero on the map overflew
    uint8_t unknown148[20];
    union {
        const uint32_t *cells[3]; // +168: free cells; second for shooting
        struct {
            uint8_t skip168_14[4];
            const uint32_t *shot_cells; // +172: boxes that the shots pass through
        };
    };
};
_Static_assert(sizeof(Display) == 180, "Display");

// Common start of displayed objects.
struct Sprite {
    uintptr_t methods; // +0
    int32_t depth;     // +4
    uint8_t flags;     // +8: bits 4 and 5 = priority
    uint8_t unknown9[3];
    uint16_t tile;       // +12
    uint16_t tile_bytes; // +14
};
_Static_assert(sizeof(Sprite) == 16, "Sprite");

typedef void (*Void1)(void *);
typedef void (*SetNumber)(void *, int);

typedef struct {
    uint8_t direction, pad1[3];
    int32_t scale;       // +4: out of 1024
    const void *attack;  // +8
    const Actor *source; // +12
    int32_t critical;
    uint32_t raw;
    int32_t damage; // +24
} HitA;

// Message 0: A hit on a map area.
typedef struct {
    uint8_t kind, pad1[3];
    Rect area;          // +4
    HitA hit;           // +20
    const void *sender; // +48
} StrikeA;

// Images of a direction. The seconds of each pair alternate in the same tiles.
enum {
    PART_START = 0,
    PART_START_SIDE = 2,
    PART_BODY_8 = 3,
    PART_BODY_16 = 4,
    PART_BODY = 5,
    PART_TIP = 7,
    PART_TIP_SIDE = 9,
    PART_BURST = 10,
    PART_BURST_SIDE = 12,
    PART_END = 13,
    PART_END_SIDE = 15,
    PARTS = 16
};

typedef struct {
    uint8_t steps[2];            // +0: length of a piece of the body, vertical and then horizontal
    uint16_t power;              // +2: scale of the coup, on 1024
    uint8_t sides;               // +4: parts made of two sprites
    uint8_t cycle;               // +5: how to animate, 0 to 2
    uint8_t attack;              // +6: ATTACKS line
    const Frame *charge;         // +8: three images
    const Frame (*parts)[PARTS]; // +12: by direction
} BeamKind;

typedef struct {
    uintptr_t methods;
    int32_t depth;                 // +4
    uint8_t flags, pad9[3];        // +8: bits 4 and 5 = priority
    uint16_t tile, tile_bytes;     // +12
    uint8_t phase, blocked;        // +16; +17: tip stopped
    uint8_t step, pad19;           // +18: length of a piece of the body
    int32_t spark_time;            // +20: clock before which no flash is added
    int32_t timer, shown;          // +24; +28: image uploaded, -1: none
    Point place, screen;           // +32: pixels, +40
    Point unit;                    // +48: one pixel forward
    int32_t length, direction;     // +56
    const BeamKind *kind;          // +64
    const Frame *uploaded, *frame; // +68: image of the load
    const Frame *parts;            // +76
    const Actor *owner;            // +80
} Beam;

typedef struct {
    const Frame *frames; // +0: departure and body, by direction
    int32_t width;       // +4: half width, open
    int32_t strength;    // +8: scale of the coup, on 1024
} FlashKind;

typedef struct {
    Sprite sprite;
    uint8_t phase, pad11[3];   // +10
    int32_t spark_time;        // +14: clock before which the sound of the blow does not repeat
    int32_t opening;           // +18: out of 256
    Point place, screen;       // +1C: pixels; +24
    Point unit;                // +2C: a pixel forward
    int32_t length, direction; // +34
    const Frame *frames;       // +3C
    const FlashKind *kind;     // +40
    Actor *owner;              // +44
} FinalFlash;

// Display list received by method +16.
typedef struct {
    uint32_t *sprites; // +0
    int16_t *matrix;   // +4: next matrix, its four coefficients at half-words 3, 7, 11 and 15
    int32_t matrices;  // +8
} DrawList;

typedef struct {
    uint32_t place, tile;
} SpriteA; // attributes 0 and 1, then attribute 2

typedef struct {
    uintptr_t methods;
    int32_t depth; // +4
    uint8_t flags, pad9[3];
    uint16_t tile, tile_bytes; // +12
    uint8_t fading, pad11[3];  // +16: shortens from the back until disappearing
    uint32_t unknown14;        // +14: zeroed
    int32_t age;               // +18
    Point place;               // +1C: rear, in pixels
    Point start;               // +24
    Point screen;              // +2C
    Point step;                // +34
    int32_t length;            // +3C: 8 to 48
    int32_t direction;         // +40
    const Frame *frames;       // +44: back, body, head
    Actor *owner;              // +48
} VolleyBeam;

typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;

typedef struct {
    uintptr_t methods;
    int32_t depth; // +4
    uint8_t flags, pad9[3];
    uint16_t tile, tile_bytes;         // +12
    uint8_t direction, side, pad18[2]; // +16
    const Frame *uploaded;             // +20
    const Frame *frame;                // +24
    Actor *owner;                      // +28
    Point place;                       // +32: 1/256 of pixel
    Rect box;                          // +40
    Point screen;                      // +56
} Shot;

typedef struct {
    const Frame *start;  // +0: starting image, in the hand
    const Frame *frames; // +4: seven images per direction
    int32_t scale;       // +8: force of the blow, on 1024
} FlameRow;

struct Flame {
    Shot shot;
    int32_t time;        // +64
    int32_t number;      // +68: row in the chain
    int32_t left;        // +72: flames still to be created; 0: tip
    int32_t image;       // +76
    Flame *next;         // +80
    const Keys *keys;    // +84
    Point base;          // +88: no deviation, in pixels
    const FlameRow *row; // +96
};

#define INLINE static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define CHANGE_STATE(o, n) METHOD(SetNumber, o, 40)(o, n)
#define DISPLAY ((Display *)RAM_display)
#define ACTORS ((void *)RAM_actors)
#define SHOTS_LEAVE_VIEW                                                                           \
    (*(const int32_t *)RAM_forced) // non-zero: the shots continue out of the screen
#define CLOCK (*(const volatile int32_t *)RAM_clock)
#define EFFECTS RAM_sound_effects                          // 03003898 + 0x5C4
#define DIRECTIONS ((const Point *)DATA_directions_07268c) // a pixel down, up, left, right
#define ATTACKS ((const uint8_t(*)[8])DATA_attacks_6b8088)
#define SOUND(n) (DATA_sound + 12 * (n))
#define TILES(tile) ((MEM_VRAM + 0x10000) + (tile) * 32)
#define NO_TILE 0xFFFF
#define SPRITE_TABLE TABLE_TiledSprite
#define ROOT_TABLE TABLE_Sprite
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define RELEASE(block) CALL(Void1, ROM_free_block)(block)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define PLAY(sound)                                                                                \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, sound, 64, 0)
#define STOP_SOUND(sound) CALL(void (*)(uintptr_t, uintptr_t), ROM_stop_effect)(EFFECTS, sound)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define TAKE_TILES(bytes) CALL(int (*)(void *, unsigned), ROM_take_tiles)(ACTORS, bytes)
#define FREE_TILES(tile) CALL(void (*)(void *, unsigned), ROM_free_tiles)(ACTORS, tile)
#define MAKE_ROOM(bytes) CALL(void (*)(void *, unsigned), ROM_make_tile_room)(ACTORS, bytes)
#define LARGEST_FREE() CALL(int (*)(void *), ROM_largest_free_tiles)(ACTORS)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define REMOVE_ACTOR(o) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, o)
#define BROADCAST(kind, m)                                                                         \
    CALL(int (*)(void *, int, const void *), ROM_broadcast_event)(ACTORS, kind, m)
#define TILES_CLEAR(area, cells)                                                                   \
    CALL(int (*)(const Rect *, const uint32_t *), ROM_tiles_clear)(area, cells)
#define OVERLAP(a, b) CALL(int (*)(const Rect *, const Rect *), ROM_rects_overlap)(a, b)
enum { SIDE_START = 1, SIDE_END = 2, SIDE_TIP = 4, SIDE_BURST = 8 }; // BeamKind.sides
enum { BEAM_CHARGE, BEAM_FIRE, BEAM_END };
#define BEAM_TABLE TABLE_Beam
#define BEAM_BYTES 0x300
#define NOWHERE ((const Point *)DATA_nowhere)    // two zeros
#define BEAM_VIEW ((const Rect *)DATA_beam_view) // 0, 0, 240, 160
#define ALWAYS static inline __attribute__((always_inline))
enum { DOWN, UP, LEFT, RIGHT };                           // directions; ^ 1 gives the opposite
#define TICK(o, on) METHOD(SetNumber, o, 40)(o, on)       // method +40 of objects displayed
#define FLASH_KINDS ((const FlashKind *)DATA_flash_kinds) // by level: 41, 164 and 328
enum { FLASH_OPENS, FLASH_CLOSES = 2 };
#define FLASH_TABLE TABLE_FinalFlash
#define FLASH_SOUND SOUND(32)
#define ORIGIN ((const Point *)DATA_origin) // two zeros
#define SCREEN ((const Rect *)DATA_screen)  // 0, 0, 240, 160
#define VOLLEY_ATTACK ((const Attack *)DATA_volley_attack)
#define TILE_ADDRESS(tile) ((MEM_VRAM + 0x10000) + (tile) * 32)
#define VOLLEY_FRAMES ((const Frame *)DATA_volley_frames) // three per direction
#define KEY_RIGHT 0x10
#define KEY_LEFT 0x20
#define KEY_UP 0x40
#define KEY_DOWN 0x80
#define FIRST_RESPONSE(kind, m)                                                                    \
    CALL(int (*)(void *, int, const void *), ROM_first_response)(ACTORS, kind, m)
#define FLAME_ATTACK ((const Attack *)DATA_flame_attack)
#define INIT_SHOT(s, bytes, owner)                                                                 \
    CALL(void *(*)(Shot *, unsigned, Actor *), ROM_init_shot)(s, bytes, owner)
#define SHOT_BOUNDS(s) CALL(void (*)(Shot *), ROM_shot_bounds)(s)
#define FLAME_STEPS ((const Point *)DATA_flame_steps) // 16 pixels per direction

static void reserve_tiles(uint16_t *tile, unsigned bytes) {
    int got = TAKE_TILES(bytes);
    if (got == -1) {
        MAKE_ROOM(bytes);
        got = TAKE_TILES(bytes);
    }
    *tile = got;
}

INLINE void upload(unsigned tile, const Frame *f) {
    COPY(TILES(tile), f->pixels, f->width * f->height);
}

// A material sprite; the place in the palette already written in memory is kept.
INLINE void put_sprite(uint32_t *o, uint32_t attributes, int x, int y, unsigned flags,
                       unsigned tile) {
    o[0] = (attributes & 0xFE00FF00) | ((uint32_t)x << 23 >> 7) | (uint8_t)y;
    o[1] = (o[1] & ~0xFFFu) | (flags >> 4 & 3) << 10 | (tile & 1023);
}

static void block_beam(Beam *b) {
    if (b->blocked)
        return;
    b->blocked = 1;
    b->shown = -1;
}

// The tip moves as far as it is in the visible part.
static void lengthen_beam(Beam *b, const Rect *tip) {
    if (SHOTS_LEAVE_VIEW || OVERLAP(&DISPLAY->camera, tip))
        b->length += 3;
}

// Sclat at the touch point, with one sound, all four to eight images.
static void spark_beam(Beam *b, Point at) {
    int now = CLOCK;
    if (now - b->spark_time <= 0)
        return;
    b->spark_time = now + RANDOM_BELOW(5) + 3;
    PLAY(SOUND(RANDOM_BELOW(2) + 48));
    if (LARGEST_FREE() <= 1024)
        return;
    at.x += RANDOM_BELOW(32) - 16;
    at.y += RANDOM_BELOW(32) - 16;
    int speed = RANDOM_BELOW(0x4000) + 0x1000;
    ADD_ACTOR(
        CALL(void *(*)(void *, const Point *, const Frame *, int, int, int, int),
             ROM_create_flash)(0, &at, (const Frame *)DATA_blast_frames, 4, speed, 1024, 0x38));
}

INLINE int smaller(int a, int b) { return a < b ? a : b; }
INLINE int larger(int a, int b) { return a > b ? a : b; }

static void extend_beam(Beam *b, int hits) {
    Point tip = {b->place.x + b->unit.x * b->length, b->place.y + b->unit.y * b->length};
    Rect box = {tip.x - 8, tip.y - 8, tip.x + 8, tip.y + 8};
    if (!hits) {
        if (TILES_CLEAR(&box, DISPLAY->shot_cells))
            lengthen_beam(b, &box);
        else
            block_beam(b);
        return;
    }
    StrikeA m;
    m.sender = b;
    m.hit.source = b->owner;
    m.hit.direction = b->direction;
    m.hit.attack = ATTACKS[b->kind->attack];
    m.hit.scale = b->kind->power;
    m.kind = b->owner->side;
    m.area = box;
    if (!TILES_CLEAR(&m.area, DISPLAY->shot_cells)) {
        block_beam(b);
    } else if (BROADCAST(0, &m)) {
        if (!b->blocked)
            LARGEST_FREE(); // answer ignored by the original
        spark_beam(b, (Point){tip.x + b->unit.x * 4, tip.y + b->unit.y * 4});
        block_beam(b);
    } else {
        lengthen_beam(b, &m.area);
    }
    // Second, all the way along; the tip is the one before the advance.
    m.area.left = smaller(tip.x, b->place.x) - 6;
    m.area.top = smaller(tip.y, b->place.y) - 6;
    m.area.right = larger(tip.x, b->place.x) + 6;
    m.area.bottom = larger(tip.y, b->place.y) + 6;
    BROADCAST(0, &m);
}

// Suite 0, 1, 2, 1 of the third cycle.
INLINE int swing(int step) { return (step & 3) == 3 ? 1 : step & 3; }

// An animated image all four game images.
static void animate_beam(Beam *b) {
    int step = ++b->timer >> 2;
    if (b->shown == step)
        return;
    b->shown = step;
    const Frame *parts = b->parts;
    int cycle = b->kind->cycle, odd = step & 1;
    if (cycle == 0 || cycle == 1) {
        upload(b->tile, &parts[(b->phase == BEAM_FIRE ? PART_START : PART_END) + odd]);
        COPY(TILES(b->tile) + 0x200, parts[(b->blocked ? PART_BURST : PART_TIP) + odd].pixels,
             0x100);
    } else if (cycle == 2) {
        int n = swing(step);
        COPY(TILES(b->tile), parts[PART_START].pixels + n * 64, 64);
        if (b->blocked)
            COPY(TILES(b->tile) + 0x200, parts[PART_BURST + (n & 1)].pixels, 0x80);
        else
            COPY(TILES(b->tile) + 0x200, parts[PART_TIP].pixels + n * 64, 64);
    }
    uintptr_t body = TILES(b->tile) + 0x100;
    if (cycle == 0)
        COPY(body, parts[PART_BODY + odd].pixels, 0x100);
    else if (cycle == 1)
        COPY(body, parts[PART_BODY].pixels + (step & 3) * 64, 0x100);
    else if (cycle == 2)
        COPY(body, parts[PART_BODY].pixels + swing(step) * 256, 0x100);
}

static void draw_charge(const Beam *b, uint32_t **cursor) {
    const Frame *f = b->frame;
    Rect r;
    r.left = b->screen.x - f->x;
    r.top = b->screen.y - f->y;
    r.right = r.left + f->width;
    r.bottom = r.top + f->height;
    if (!OVERLAP(&r, (const Rect *)DATA_in_draw_charge))
        return;
    uint32_t *o = *cursor;
    *cursor = o + 2;
    put_sprite(o, f->attributes, r.left, r.top, b->flags, b->tile);
}

// The tiles of short pieces are taken from the body image.
static int body_tile(const Beam *b, int part) {
    return 8 + ((b->parts[part].pixels - b->parts[PART_BODY].pixels) >> 5);
}

INLINE Point along(const Beam *b, int distance) {
    return (Point){b->unit.x * distance, b->unit.y * distance};
}

ALWAYS int overlap(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

ALWAYS Rect around(Point p, int reach) {
    return (Rect){p.x - reach, p.y - reach, p.x + reach, p.y + reach};
}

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

ALWAYS void destroy_sprite(Sprite *s, int release) {
    s->methods = SPRITE_TABLE;
    if (s->tile != NO_TILE)
        FREE_TILES(s->tile);
    s->methods = ROOT_TABLE;
    if (release)
        RELEASE(s);
}

static void play_blow(void) { PLAY(SOUND(RANDOM_BELOW(2) + 48)); }

ALWAYS int bios_divide(int value, int by) {
    register int r0 __asm__("r0") = value;
    register int r1 __asm__("r1") = by;
    __asm__ volatile("svc 6" : "+r"(r0), "+r"(r1) : : "r3", "cc", "memory");
    return r0;
}

ALWAYS int least(int a, int b) { return a < b ? a : b; }
ALWAYS int most(int a, int b) { return a > b ? a : b; }

ALWAYS Point along_b(int direction_x, int direction_y, int length) {
    return (Point){direction_x * length, direction_y * length};
}

ALWAYS void put_sprite_b(SpriteA **cursor, const Frame *f, int x, int y, unsigned tile,
                         unsigned flags) {
    SpriteA *o = (*cursor)++;
    o->place = (f->attributes & 0xFE00FF00) | (x & 511) << 16 | (y & 255);
    o->tile = (o->tile & 0xFFFFF000) | (flags >> 4 & 3) << 10 | (tile & 1023);
}

// Draw the image if it touches the screen.
ALWAYS void put_if_visible(SpriteA **cursor, const Frame *f, const Point *screen,
                           const Point *offset, unsigned tile, unsigned flags) {
    int x = screen->x + f->x + offset->x, y = screen->y + f->y + offset->y;
    if (x < 240 && x + f->width > 0 && y < 160 && y + f->height > 0)
        put_sprite_b(cursor, f, x, y, tile, flags);
}

// Common destructor of tiled objects: both tables are those of the basic classes.
ALWAYS void destroy_sprite_b(void *object, uint16_t tile, int release) {
    *(uintptr_t *)object = TABLE_TiledSprite;
    if (tile != NO_TILE)
        FREE_TILES(tile);
    *(uintptr_t *)object = TABLE_Sprite;
    if (release)
        RELEASE(object);
}

// Reserve tiles, making room if needed.
ALWAYS int claim_tiles(int bytes) {
    int tile = CALL(int (*)(void *, int), ROM_take_tiles)(ACTORS, bytes);
    if (tile != -1)
        return tile;
    CALL(void (*)(void *, int), ROM_make_tile_room)(ACTORS, bytes);
    return CALL(int (*)(void *, int), ROM_take_tiles)(ACTORS, bytes);
}

ALWAYS Point add(Point p, const Point *offset) { return (Point){p.x + offset->x, p.y + offset->y}; }
ALWAYS int less(int speed, int loss) { return speed < loss ? 0 : speed - loss; }

// Move the square from a half square of row (pixel) to the hold key, without exceeding that
// square.
ALWAYS void bend(int32_t *place, int base, int most, int less, int more) {
    if (less) {
        *place -= most * 128;
        if ((base * 256 - *place) >> 8 > most)
            *place = (base - most) * 256;
    } else if (more) {
        *place += most * 128;
        if ((*place - base * 256) >> 8 > most)
            *place = (base + most) * 256;
    }
}

// 080206B8
Beam *create_beam(Beam *b, const Point *origin, int flags, const Actor *owner,
                  const BeamKind *kind) {
    if (!b && !(b = ALLOCATE(sizeof *b)))
        return 0;
    b->methods = SPRITE_TABLE;
    b->tile_bytes = BEAM_BYTES;
    reserve_tiles(&b->tile, BEAM_BYTES);
    b->methods = BEAM_TABLE;
    b->place = *origin;
    b->flags = flags;
    b->depth = origin->y;
    b->owner = owner;
    b->timer = 0;
    b->blocked = 0;
    b->phase = BEAM_CHARGE;
    b->length = 8;
    b->kind = kind;
    b->step = kind->steps[owner->direction >> 1];
    b->parts = b->frame = b->uploaded = kind->charge;
    b->spark_time = CLOCK;
    b->shown = -1;
    COPY(TILES(b->tile), kind->charge->pixels, 64);
    PLAY(SOUND(3));
    return b;
}

// 08020768.
void destroy_beam(Beam *b, int release) {
    b->methods = BEAM_TABLE;
    if (b->phase >= BEAM_FIRE) {
        STOP_SOUND(SOUND(32));
        PLAY(SOUND(33));
    } else {
        STOP_SOUND(SOUND(3));
    }
    b->methods = SPRITE_TABLE;
    if (b->tile != NO_TILE)
        FREE_TILES(b->tile);
    b->methods = ROOT_TABLE;
    if (release)
        RELEASE(b);
}

// 080207D2
void fire_beam(Beam *b, int direction, const Point *origin) {
    b->direction = direction;
    b->place = *origin;
    b->parts = b->frame = b->kind->parts[direction];
    b->unit = DIRECTIONS[direction];
    b->phase = BEAM_FIRE;
    STOP_SOUND(SOUND(3));
    PLAY(SOUND(32));
}

// 0802082A
void end_beam(Beam *b) {
    if (b->phase == BEAM_CHARGE) {
        REMOVE_ACTOR(b);
    } else if (b->phase == BEAM_FIRE) {
        b->phase = BEAM_END;
        b->shown = -1;
    }
}

// 0802084C
void tick_beam(Beam *b, int hits) {
    switch (b->phase) {
    case BEAM_CHARGE: {
        if (++b->timer < 4)
            return;
        const Frame *f = &b->parts[1 + (b->timer >> 2 & 1)];
        b->frame = f;
        if (f == b->uploaded)
            return;
        b->uploaded = f;
        upload(b->tile, f);
        return;
    }
    case BEAM_FIRE:
        extend_beam(b, hits);
        break;
    case BEAM_END:
        b->place.x += b->unit.x * 3;
        b->place.y += b->unit.y * 3;
        b->length -= 3;
        if (b->length < 0) {
            REMOVE_ACTOR(b);
            return;
        }
        break;
    }
    animate_beam(b);
}

// 08020CB8.
void update_beam(Beam *b) { CHANGE_STATE(b, 1); }

// 08020CC8
int project_beam(Beam *b) {
    b->screen = (Point){b->place.x - DISPLAY->camera.left, b->place.y - DISPLAY->camera.top};
    return 1;
}

// 08020CF4
void draw_beam_part(const Beam *b, int part, uint32_t **cursor, int tile, const Point *offset) {
    const Frame *f = &b->parts[part];
    Rect r;
    r.left = b->screen.x + f->x + offset->x;
    r.top = b->screen.y + f->y + offset->y;
    r.right = r.left + f->width;
    r.bottom = r.top + f->height;
    if (!OVERLAP(&r, BEAM_VIEW))
        return;
    put_sprite(*cursor, f->attributes, r.left, r.top, b->flags, b->tile + tile);
    *cursor += 2;
}

// 08020DAC
int draw_beam(Beam *b, uint32_t **cursor) {
    if (b->phase == BEAM_CHARGE) {
        draw_charge(b, cursor);
        return 0;
    }
    if (b->phase != BEAM_FIRE && b->phase != BEAM_END)
        return 0;
    uint32_t *out = *cursor;
    int sides = b->kind->sides;
    if (b->phase == BEAM_FIRE) {
        draw_beam_part(b, PART_START, &out, 0, NOWHERE);
        if (sides & SIDE_START)
            draw_beam_part(b, PART_START_SIDE, &out, 0, NOWHERE);
    } else {
        draw_beam_part(b, PART_END, &out, 0, NOWHERE);
        if (sides & SIDE_END)
            draw_beam_part(b, PART_END_SIDE, &out, 0, NOWHERE);
    }
    Point at = along(b, b->length);
    if (b->blocked) {
        draw_beam_part(b, PART_BURST, &out, 16, &at);
        if (sides & SIDE_BURST)
            draw_beam_part(b, PART_BURST_SIDE, &out, 16, &at);
    } else {
        draw_beam_part(b, PART_TIP, &out, 16, &at);
        if (sides & SIDE_TIP)
            draw_beam_part(b, PART_TIP_SIDE, &out, 16, &at);
    }
    int done = 0;
    for (; done < b->length + 7 - b->step; done += b->step) {
        at = along(b, done);
        draw_beam_part(b, PART_BODY, &out, 8, &at);
    }
    if (done < b->length - 9) {
        at = along(b, done);
        draw_beam_part(b, PART_BODY_16, &out, body_tile(b, PART_BODY_16), &at);
        done += 16;
    }
    if (done < b->length - 1) {
        at = along(b, done);
        draw_beam_part(b, PART_BODY_8, &out, body_tile(b, PART_BODY_8), &at);
    }
    *cursor = out;
    return 0;
}

// 08020FC4
int receive_beam(Beam *b, int kind, const StrikeA *m) {
    if (kind == 12) {
        CHANGE_STATE(b, 0);
        return 0;
    }
    if (kind != 0 || m->sender == b || m->hit.direction != (b->direction ^ 1))
        return 0;
    int x = b->place.x + b->unit.x * b->length, y = b->place.y + b->unit.y * b->length;
    Rect tip = {x - 12, y - 12, x + 12, y + 12};
    return OVERLAP(&m->area, &tip) != 0;
}

// 0802105C.
int beam_answer(const Beam *b, int question) {
    (void)b;
    return question >= 3;
}

// ---------------------------------------------------------------------------
// Flame flames Kamehameha (table 0804C99C): a chain of flames, each one gives rise to the next.
// The arrows held spread them, all the more as they are far away.

// 0802DB6C
Flame *create_flame(Flame *s, const Keys *keys, Actor *owner, const Point *origin,
                    const Point *base, const FlameRow *row, int number, int left) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    INIT_SHOT(&s->shot, left ? 256 : 1024, owner);
    s->shot.methods = TABLE_Flame;
    s->time = 0;
    s->image = 0;
    s->keys = keys;
    s->row = row;
    s->base = *base;
    s->shot.place = (Point){origin->x * 256, origin->y * 256};
    s->number = number;
    s->left = left;
    s->shot.flags = 55;
    s->next = 0;
    s->shot.frame = row->frames;
    SHOT_BOUNDS(&s->shot);
    return s;
}

// 0802DBDE
void destroy_flame(Flame *s, int release) {
    s->shot.methods = TABLE_Flame;
    if (s->next)
        REMOVE_ACTOR(s->next);
    s->shot.methods = TABLE_TiledSprite;
    if (s->shot.tile != NO_TILE)
        FREE_TILES(s->shot.tile);
    s->shot.methods = TABLE_Sprite;
    if (release)
        RELEASE(s);
}

// 0802DC1A
void tick_flame(Flame *s, int hits) {
    s->time++;
    s->image = s->time >> 2;
    if (s->left) {
        if (s->time == 8) {
            const Point *step = &FLAME_STEPS[s->shot.direction];
            Point p = add((Point){s->shot.place.x >> 8, s->shot.place.y >> 8}, step);
            Point base = add(s->base, step);
            s->next = create_flame(0, s->keys, s->shot.owner, &p, &base, s->row, s->number + 1,
                                   s->left - 1);
            ADD_ACTOR(s->next);
        }
        if (s->image >= 4) {
            s->image &= 3;
            if (!s->image)
                s->image = 2;
        }
    } else if (s->image >= 7) {
        s->image = (s->image & 3) + 4;
        if (s->image == 7)
            s->image = 5;
    }
    s->shot.frame = s->row->frames + 7 * s->shot.direction + s->image;
    if (hits) {
        int most = (s->number + 1) * (s->number + 1);
        unsigned held = s->keys->held;
        if (s->shot.direction < 2)
            bend(&s->shot.place.x, s->base.x, most, held & KEY_LEFT, held & KEY_RIGHT);
        else
            bend(&s->shot.place.y, s->base.y, most, held & KEY_UP, held & KEY_DOWN);
        Strike m;
        m.hit.source = s->shot.owner;
        m.hit.direction = s->shot.direction;
        m.hit.attack = FLAME_ATTACK;
        m.hit.scale = s->row->scale;
        m.area = s->shot.box;
        m.kind = 1;
        m.sender = s;
        if (FIRST_RESPONSE(0, &m))
            PLAY(SOUND(RANDOM_BELOW(2) + 48));
    }
    SHOT_BOUNDS(&s->shot);
}

// 08036F6C.
void upload_final_flash(const FinalFlash *f) {
    for (int i = 0; i < 2; i++) {
        const Frame *part = &f->frames[i];
        COPY(TILES(f->sprite.tile) + i * 512, part->pixels, part->width * part->height);
    }
}

// 08036FA2
FinalFlash *create_final_flash(FinalFlash *f, const Point *place, Actor *owner, int level) {
    if (!f && !(f = ALLOCATE(sizeof *f)))
        return 0;
    take_sprite_tiles(&f->sprite, 1536);
    f->sprite.methods = FLASH_TABLE;
    f->place = *place;
    f->direction = owner->direction;
    f->sprite.flags = 0x37;
    f->sprite.depth = place->y;
    f->owner = owner;
    f->opening = 32;
    f->phase = FLASH_OPENS;
    f->length = 8;
    const Point *unit = &DIRECTIONS[f->direction];
    Rect probe = around(*place, 12);
    while (TILES_CLEAR(&probe, DISPLAY->cells[1])) {
        int dx = unit->x * 8, dy = unit->y * 8;
        probe.left += dx;
        probe.top += dy;
        probe.right += dx;
        probe.bottom += dy;
        f->length += 8;
    }
    f->kind = &FLASH_KINDS[level];
    f->frames = f->kind->frames + f->direction * 2;
    f->spark_time = CLOCK;
    f->unit = *unit;
    upload_final_flash(f);
    PLAY(FLASH_SOUND);
    return f;
}

// 080370CC
void destroy_final_flash(FinalFlash *f, int release) {
    f->sprite.methods = FLASH_TABLE;
    STOP_SOUND(FLASH_SOUND);
    destroy_sprite(&f->sprite, release);
}

// 08037106
void end_final_flash(FinalFlash *f) { f->phase = FLASH_CLOSES; }

// 0803710C
void tick_final_flash_beam(FinalFlash *f, int hits) {
    if (f->phase == FLASH_CLOSES) {
        f->opening -= 32;
        if (!f->opening)
            REMOVE_ACTOR(f);
        return;
    }
    if (f->phase == FLASH_OPENS && f->opening < 256)
        f->opening += 32;
    if (!hits)
        return;
    Point tip = {f->place.x + f->unit.x * f->length, f->place.y + f->unit.y * f->length};
    int reach = f->kind->width * f->opening >> 8;
    Strike m;
    m.hit.source = f->owner;
    m.hit.direction = f->direction;
    m.hit.attack = (const Attack *)DATA_in_tick_final_flash_beam;
    m.hit.scale = f->kind->strength;
    m.kind = f->owner->side;
    m.sender = f;
    m.area.left = smaller(tip.x, f->place.x) - reach;
    m.area.top = smaller(tip.y, f->place.y) - reach;
    m.area.right = larger(tip.x, f->place.x) + reach;
    m.area.bottom = larger(tip.y, f->place.y) + reach;
    if (!BROADCAST(0, &m))
        return;
    int now = CLOCK;
    if (now - f->spark_time <= 0)
        return;
    f->spark_time = now + RANDOM_BELOW(5) + 3;
    play_blow();
}

// 08037264
void update_final_flash(FinalFlash *f) { TICK(f, 1); }

// 08037274
int project_final_flash(FinalFlash *f) {
    f->screen = (Point){f->place.x - DISPLAY->camera.left, f->place.y - DISPLAY->camera.top};
    f->sprite.depth = f->place.y;
    return 1;
}

// 080372A4
void draw_final_flash_part(const FinalFlash *f, int part, uint32_t **cursor, int tile,
                           const Point *offset, int matrix) {
    const Frame *image = &f->frames[part];
    Rect r;
    r.left = f->screen.x - image->x + offset->x;
    r.top = f->screen.y - image->y + offset->y;
    r.right = r.left + image->width;
    r.bottom = r.top + image->height;
    if (!overlap(&r, SCREEN))
        return;
    uint32_t attributes = image->attributes;
    if (matrix != -1)
        attributes = (attributes & ~(31u << 25)) | 0x100 | (matrix & 31) << 25;
    put_sprite(*cursor, attributes, r.left, r.top, f->sprite.flags, f->sprite.tile + tile);
    *cursor += 2;
}

// 08037376
int draw_final_flash(const FinalFlash *f, DrawList *list) {
    uint32_t *cursor = list->sprites;
    int matrix = -1;
    if (f->opening != 256) {
        int16_t *m = list->matrix;
        list->matrix = m + 16;
        matrix = list->matrices++;
        int narrow = bios_divide(0x10000, f->opening);
        int across = narrow, down = narrow;
        switch (f->direction) {
        case DOWN:
            down = -128;
            break;
        case UP:
            down = 256;
            break;
        case LEFT:
            across = -128;
            break;
        case RIGHT:
            across = 256;
            break;
        }
        if ((unsigned)f->direction <= RIGHT) {
            m[3] = across;
            m[7] = 0;
            m[11] = 0;
            m[15] = down;
        }
    }
    draw_final_flash_part(f, 0, &cursor, 0, ORIGIN, matrix);
    for (int at = 16; at < f->length - 1; at += 32) {
        Point offset = {f->unit.x * at, f->unit.y * at};
        draw_final_flash_part(f, 1, &cursor, 16, &offset, matrix);
    }
    list->sprites = cursor;
    return 0;
}

// 08037446
int final_flash_message(FinalFlash *f, int kind) {
    if (kind == 11)
        upload_final_flash(f);
    else if (kind == 12)
        TICK(f, 0);
    return 0;
}

// 0803746C
int final_flash_yields(const FinalFlash *f, int attempt) {
    (void)f;
    return attempt >= 3;
}

// ---------------------------------------------------------------------------
// Volleyball Ray (table 0804C55C), created by `tick_volleyball` (0801C63E).

// 080383D4.
VolleyBeam *create_volley_beam(VolleyBeam *s, const Point *at, Actor *owner) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    s->methods = TABLE_TiledSprite;
    s->tile_bytes = 192;
    s->tile = claim_tiles(192);
    s->methods = TABLE_VolleyBeam;
    s->start = *at;
    s->age = 0;
    s->flags = 56;
    s->direction = owner->direction;
    s->depth = s->direction ? at->y : at->y + 44;
    s->unknown14 = 0;
    s->owner = owner;
    s->fading = 0;
    s->length = 8;
    s->place = *at;
    s->frames = VOLLEY_FRAMES + 3 * s->direction;
    s->step = DIRECTIONS[s->direction];
    PLAY(SOUND(34));
    COPY(TILE_ADDRESS(s->tile), s->frames->pixels, 192);
    return s;
}

// 08038498
void destroy_volley_beam(VolleyBeam *s, int release) { destroy_sprite_b(s, s->tile, release); }

// 080384C2
void advance_volley_beam(VolleyBeam *s, int hits) {
    if (s->fading) {
        if (s->fading != 1)
            return;
        s->place.x += s->step.x * 4;
        s->place.y += s->step.y * 4;
        s->length -= 4;
        if (s->length <= 0)
            REMOVE_ACTOR(s);
        return;
    }
    if (!hits)
        return;
    Point tip = along_b(s->step.x, s->step.y, s->length);
    tip.x += s->place.x;
    tip.y += s->place.y;
    Strike m;
    m.hit.source = s->owner;
    m.hit.direction = s->direction;
    m.hit.attack = VOLLEY_ATTACK;
    m.hit.scale = 1024;
    m.kind = 1;
    m.sender = s;
    m.area = (Rect){least(tip.x, s->place.x) - 2, least(tip.y, s->place.y) - 2,
                    most(tip.x, s->place.x) + 2, most(tip.y, s->place.y) + 2};
    if (!TILES_CLEAR(&m.area, DISPLAY->shot_cells) || BROADCAST(0, &m)) {
        s->fading = 1;
        return;
    }
    if (s->length < 48) {
        s->length += 4;
    } else {
        s->place.x += s->step.x * 4;
        s->place.y += s->step.y * 4;
    }
    if (++s->age > 240)
        s->fading = 1;
}

// 080385F2
void tick_volley_beam(VolleyBeam *s) { METHOD(void (*)(VolleyBeam *, int), s, 40)(s, 1); }

// 08038602
int project_volley_beam(VolleyBeam *s) {
    s->screen.x = s->place.x - DISPLAY->camera.left;
    s->screen.y = s->place.y - DISPLAY->camera.top;
    return 1;
}

// 0803862E
void draw_volley_piece(const VolleyBeam *s, int piece, SpriteA **cursor, int tile,
                       const Point *offset) {
    put_if_visible(cursor, &s->frames[piece], &s->screen, offset, s->tile + tile, s->flags);
}

// 0803870C
int draw_volley_beam(const VolleyBeam *s, SpriteA **cursor) {
    SpriteA *next = *cursor;
    Point p = {0, 0};
    draw_volley_piece(s, 0, &next, 0, &p);
    for (int i = 8; i < s->length - 9; i += 8) {
        p = along_b(s->step.x, s->step.y, i);
        draw_volley_piece(s, 1, &next, 2, &p);
    }
    p = along_b(s->step.x, s->step.y, s->length - 8);
    draw_volley_piece(s, 2, &next, 4, &p);
    *cursor = next;
    return 0;
}

// 0803878E
int volley_beam_message(VolleyBeam *s, int kind) {
    if (kind == 11)
        COPY(TILE_ADDRESS(s->tile), s->frames->pixels, 192);
    else if (kind == 12)
        METHOD(void (*)(VolleyBeam *, int), s, 40)(s, 0);
    return 0;
}

// 080387C6
int yield_volley_beam_tiles(const VolleyBeam *s, int attempt) {
    (void)s;
    return attempt >= 3;
}
