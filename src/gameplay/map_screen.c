// Map screen and its areas.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;

typedef struct {
    int16_t x, y;
} Point16;

// Animation image: signed offset, size, OAM attributes, pixels.
typedef struct {
    int8_t dx, dy;
    uint8_t width, height;
    uint32_t attributes;    // +4: attributes 0 and 1 of the OAM
    const uint32_t *pixels; // +8: null word then raw pixels, otherwise compressed
} Frame;

// Effect attached to an actor; the following effects form a chain.
typedef struct Effect {
    uintptr_t methods;
    struct Effect *next;
} Effect;

struct Actor {
    uintptr_t methods;              // +0
    int32_t bottom;                 // +4: bottom of the picture in the world
    uint8_t flags, pad9[3];         // +8: bits 4 and 5 = OAM priority
    uint16_t tile, tile_bytes;      // +12, +14
    uint8_t direction, pad17;       // +16
    uint16_t timer;                 // +18: images passed in the state
    uint16_t frame, pad22;          // +20
    void *state;                    // +24: current condition (methods object)
    void *motion;                   // +28
    const Frame *shown;             // +32: Last image uploaded
    const uint8_t *dictionary;      // +36: if not zero, pixels in second compressed format
    const uint8_t *remap;           // +40: Index conversion table
    const uint8_t *base_dictionary; // +44: dictionary of origin
    uintptr_t vram;                 // +48
    uintptr_t source;               // +52
    uint32_t bytes;                 // +56
    const Frame *current;           // +60
    int32_t screen_x, screen_y;     // +64, +68
    const uint8_t *sheet;           // +72: character profile (boxes in +12, animations)
    const Frame *const *animations; // +76: a list of images by direction
    uint8_t mapped[256];            // +80: dictionary after conversion
    Effect *child;                  // +336: current effect
    uint8_t size[4];                // +340: ground right-of-way, for can_stand
    int32_t x256, y256;             // +344, +348: position in 1/256 of pixel
    uint8_t strength, power, endurance, modifiers[2], pad357[3];
    int32_t vulnerable;             // +360
    int32_t neutral;                // +364: 1 after init_neutral
    int32_t hit_time;               // +368: Last damage displayed
    struct Number *hit_number;      // +372
    int32_t heal_time;              // +376
    struct Number *heal_number;     // +380
    void *controller;               // +384
    uint32_t form_timer;            // +388
    int32_t walk_speed, dash_speed; // +392, +396
    int32_t reset[4];               // +400: reset to zero at player creation
};

// Common heading of sprites.
typedef struct {
    uintptr_t methods;
    int32_t bottom; // +4
    uint8_t flags, pad9[3];
    uint16_t tile, tile_bytes; // +12, +14
} Sprite;

// Display list: sprites, matrices and number of the next matrix.
typedef struct {
    uint32_t *oam;
    uint16_t *affine;
    uint32_t index;
} DrawList;

// 56 bytes drawing area, with its text.
typedef struct {
    uint8_t mode, pad1[3];
    int32_t x, y;   // +4
    uintptr_t font; // +12
    uint32_t unknown16[4];
    uintptr_t plot;                   // +32
    uint32_t pixels;                  // +36
    uint8_t colour, border, pad42[2]; // +40
    uint32_t unknown44[2];
    uint32_t size; // +52
} Canvas;

// Horizontal bar 60 steps, which follows the PV of an actor and slides from the edge.
typedef struct {
    Sprite sprite;
    Actor *actor;               // +16
    uint8_t shown, start, span; // +20: length displayed, value zero, extended
    int8_t speed;               // +23
    int8_t y;                   // +24
    uint8_t pad25[3];
} SideBar;

// Title in large letters in the middle of the screen, which opens and then disappears.
typedef struct {
    Sprite sprite;
    uint8_t timer, pad17[3]; // +16: images remaining
    int32_t text;            // +20
} Banner;

// Text of 128 × 8, shown as long as its meter is not zero.
typedef struct {
    Sprite sprite;
    uint8_t timer, pad17[3]; // +16
    int32_t text;            // +20
    Canvas canvas;           // +24
} Caption;

// Card action area, created from a descriptor (rectangle in +8).
typedef struct {
    uintptr_t methods;
    int16_t left, top, right, bottom;
    uintptr_t source; // +12: rendered by the +4 function of the descriptor
} Zone;

typedef struct {
    uintptr_t create, source;
    int16_t left, top, right, bottom;
    uintptr_t data; // +16: by type of zone
} ZoneEntry;

// Crossing to another map: direction requested, then map and place of arrival.
typedef struct {
    uintptr_t create, source;
    int16_t left, top, right, bottom;
    uint8_t direction;      // +16: bits 4 to 7, direction of arrival + 1
    uint8_t map[2], option; // +17
    Point16 place;          // +20
} PassageEntry;

typedef struct {
    Zone zone;
    uint8_t direction, key;    // +16: direction and keys that open
    const PassageEntry *entry; // +20
} Passage;

// Zone that evaluates a script expression, with four words to it.
typedef struct {
    Zone zone;
    uintptr_t code;     // +16
    int32_t context[4]; // +20
} ExpressionZone;

// Area that initiates dialogue.
typedef struct {
    Zone zone;
    uint16_t result, pad18; // +16
    uintptr_t script;       // +20
} ScriptZone;

typedef struct {
    Zone zone;
    uintptr_t text; // +16
} SignalZone;

#define CALL(type, address) ((type)(address))
#define ALLOC (ROM_allocate_block | 1)
#define ACTORS ((void *)RAM_actors) // list of actors
#define REMOVE_ACTOR CALL(void (*)(void *, void *), (ROM_remove_actor | 1))

static void *allocate(unsigned bytes) { return CALL(void *(*)(unsigned), ALLOC)(bytes); }

// The same, keeping the priority already written.
static inline uint32_t *put_kept(uint32_t *o, uint32_t attributes, unsigned tile) {
    o[0] = attributes;
    o[1] = (o[1] & ~0x3ffu) | (tile & 0x3ff);
    return o + 2;
}

static void *new_zone(const ZoneEntry *entry, unsigned bytes, uintptr_t methods) {
    Zone *z = allocate(bytes);
    if (!z)
        return 0;
    CALL(void (*)(Zone *, const ZoneEntry *), (ROM_create_zone | 1))(z, entry);
    z->methods = methods;
    return z;
}

static Passage *new_passage(const PassageEntry *entry, uintptr_t methods, unsigned direction) {
    Passage *p = new_zone((const ZoneEntry *)entry, 24, methods);
    if (!p)
        return 0;
    p->entry = entry;
    p->direction = direction;
    p->key = ((const uint8_t *)DATA_facing_keys)[direction];
    return p;
}

// 08019628
void tick_side_bar(SideBar *b) {
    b->y += b->speed;
    if (b->y < -8) {
        REMOVE_ACTOR(ACTORS, b);
    } else if (b->y > 8) {
        b->y = 8;
        b->speed = 0;
    }
}

// 0800BFCE
int draw_banner(const Banner *b, DrawList *list) {
    uint32_t *o = list->oam;
    uint16_t *m = list->affine;
    list->affine = m + 16;
    uint32_t group = list->index++ << 27 >> 2;
    unsigned tile = b->sprite.tile;
    for (uint32_t x = 0; x < 7u << 21; x += 1 << 21, tile += 16)
        o = put_kept(o, (0x80006180 + x) | group, tile);
    list->oam = put_kept(o, 0x40e02180 | group, tile);
    m[3] = 256;
    m[7] = 0;
    m[11] = 0;
    m[15] = b->timer > 16
                ? 256
                : CALL(unsigned (*)(unsigned, unsigned), (ROM_divide_unsigned | 1))(b->timer, 4096);
    return 0;
}

// 0800C060
int answer_from_2(const void *object, int question) {
    (void)object;
    return question >= 2 ? 2 : 0;
}

// 0800C1D2
int caption_visible(const Caption *c) { return c->timer != 0; }

// 080072CC
Passage *create_passage(const PassageEntry *entry) {
    return new_passage(entry, TABLE_Passage, entry->direction);
}

// 08007386
ExpressionZone *create_expression_zone(const ZoneEntry *entry) {
    ExpressionZone *z = new_zone(entry, 36, TABLE_ExpressionZone);
    if (!z)
        return 0;
    z->code = entry->data;
    for (int i = 0; i < 4; i++)
        z->context[i] = 0;
    return z;
}

// 0800742C
ScriptZone *create_script_zone(const ZoneEntry *entry) {
    ScriptZone *z = new_zone(entry, 24, TABLE_ScriptZone);
    if (!z)
        return 0;
    z->script = entry->data;
    z->result = 0;
    return z;
}

// 080076C4
SignalZone *create_signal_zone(const ZoneEntry *entry) {
    SignalZone *z = new_zone(entry, 20, TABLE_SignalZone);
    if (z)
        z->text = entry->data;
    return z;
}
