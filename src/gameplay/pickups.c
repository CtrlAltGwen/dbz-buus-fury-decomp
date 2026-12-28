// Objects to be collected, objects dropped, zenies.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Display Display;
typedef struct Drop Drop;
typedef struct DropKind DropKind;
typedef struct Effect Effect;
typedef struct Pickup Pickup;
typedef struct PickupZone PickupZone;
typedef struct SharedTile SharedTile;

// Shared tiles, counted per user; tile is -1 when returned.
struct SharedTile {
    uint8_t users; // +0
    uint8_t unknown1[1];
    union {
        int16_t tile;        // +2
        uint16_t tile_uhalf; // +2
    };
};
_Static_assert(sizeof(SharedTile) == 4, "SharedTile");

typedef struct {
    void *first;
    Actor *actor;
} Commands; // command sequence and its actor
typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    uintptr_t methods;
} State;
typedef struct {
    int32_t count;
} Animation;

typedef struct {
    uint8_t animation_count;
    uint8_t unknown1[83];
    const Animation *animations[]; // +54
} Sheet;

struct Actor {
    uintptr_t methods; // +0
    int32_t bottom;    // +4
    uint8_t flags;     // +8: bits 4 and 5 = priority
    uint8_t unknown9[3];
    uint16_t tile;       // +12
    uint16_t tile_bytes; // +14
    uint8_t direction;   // +16: 0 low, 1 high, 2 left, 3 right
    uint8_t frame;       // +17: 0 low, 1 high, 2 left, 3 right
    uint16_t timer;      // +18: images passed in the state
    State *state;        // +20
    State *motion;       // +24
    uint8_t unknown28[28];
    const uint8_t *remap; // +56: color conversion requested
    uint8_t unknown60[20];
    const Animation *animation; // +80
    uint8_t unknown84[4];
    const Sheet *sheet; // +88
    uint8_t unknown92[280];
    int16_t offset_x; // +372: image shift
    int16_t offset_y; // +374: image shift
    uint8_t unknown376[8];
    int32_t rotation; // +384
    uint8_t unknown388[8];
    union {
        Commands commands; // +396
        Effect *effect;    // +396
    };
    uint8_t unknown404[8];
    uint8_t width;       // +412: ground right-of-way
    uint8_t height;      // +413: ground right-of-way
    uint8_t center_x;    // +414: ground right-of-way
    uint8_t center_y;    // +415: ground right-of-way
    Point place;         // +416: in 1/256 of pixel
    int32_t height_word; // +424
    int32_t heading;     // +428
    uint16_t strength;   // +432
    uint16_t power;      // +434
    uint8_t unknown436[24];
    int32_t vulnerable; // +460
    uint8_t unknown464[24];
    int32_t mark1; // +488: images of the clock; +1E8 is placed at the creation
    int32_t mark2; // +492: images of the clock; +1E8 is placed at the creation
};
_Static_assert(sizeof(Actor) == 496, "Actor");

// Zenies released on the map (following their code: 018000, same structures).
struct DropKind {
    uint8_t width;          // +0
    uint8_t height;         // +1
    uint8_t shadow_size[2]; // +2: width, height
    Point offset;           // +4: shadow from ground point
    int32_t value;          // +12: 5, 25, 50 or 100
    int32_t bytes;          // +16: bytes per image
};
_Static_assert(sizeof(DropKind) == 20, "DropKind");

// Mother class of all that has tiles (table 08049680).
typedef struct {
    uintptr_t methods;
    int32_t order;             // +4: display order
    uint8_t flags, pad9[3];    // +8: bits 4 and 5, priority
    uint16_t tile, tile_bytes; // +12: 0xffff without tiles
} Drawn;

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

typedef struct DropZone {
    uintptr_t methods;
    int16_t left, top, right, bottom; // +4
    void *source;                     // +12: what triggers it
    Drop *drop;                       // +16
} DropZone;

struct Drop {
    Drawn drawn;          // +0
    const void *shadow;   // +16
    Rect ground;          // +20: Dark place on the map
    int32_t age;          // +36
    uint32_t clock;       // +40: animation counter, randomly fired at the start
    int32_t moved;        // +44: motion images
    int32_t height;       // +48: height and speed, 1/256 pixel
    int32_t rise;         // +52: height and speed, 1/256 pixel
    Rect box;             // +56: image place; only left and right are written here
    Point place;          // +72: ground point, in pixels
    Point place256;       // +80
    Point speed;          // +88
    const DropKind *kind; // +96
    int32_t shown;        // +100: image uploaded, -1: none
    DropZone *zone;       // +104
};
_Static_assert(sizeof(Drop) == 108, "Drop");

// Display: visible part and grids of free cells.
struct Display {
    int32_t x; // +0
    int32_t y; // +4
    uint8_t unknown8[16];
    Rect camera;  // +24
    Point origin; // +40
    uint8_t unknown48[20];
    int32_t matrix[4]; // +68: out of 1024
    uint8_t unknown84[60];
    int32_t flying; // +144
    uint8_t unknown148[20];
    const uint32_t *drop_cells; // +168: used by the objects released
    const uint32_t *shot_cells; // +172: free boxes for shooting
};
_Static_assert(sizeof(Display) == 176, "Display");

typedef struct {
    uint8_t unknown0[0x18];
    Rect camera;  // +18: visible part, in pixels
    Point origin; // +28: corner of the screen, including a shake
    uint8_t unknown30[0x60];
    int32_t perspective; // +90: not zero on the map of the world
    uint8_t unknown94[0x14];
    uint32_t *walls, *unknownAC, *occupied; // +A8: grids of squares, bit raised = free
} Map;

typedef struct {
    int32_t count;
    void *items[];
} List;
typedef struct {
    uint32_t place, tile;
} Sprite; // attributes 0 and 1, then attribute 2

// Four sprites have a rotation matrix in their last half-word.
typedef struct {
    struct {
        int16_t sprite[3], value;
    } cell[4];
} Matrix;

typedef struct {
    Sprite *sprites;  // +0: next free sprite
    Matrix *matrices; // +4
    int32_t count;    // +8: matrices used, 16 at most
} DrawList;

typedef void (*Void1)(void *);
typedef void (*Void2)(void *, void *);

// Common header of sprites that have their own tiles.
typedef struct {
    uintptr_t methods;
    int32_t bottom; // +4: display order
    uint8_t flags, pad9[3];
    uint16_t tile, tile_bytes; // +12
} OwnSprite;

typedef struct {
    int32_t width, height;
    uint32_t attributes; // +8
    const void *pixels;  // +12: compressed
} Picture;

typedef struct {
    OwnSprite sprite;
    uint32_t attributes;    // +10
    const Picture *picture; // +14
    Rect box;               // +18: in the map
    Point screen;           // +28
} Still;

typedef struct {
    uint8_t width, height;
    uint16_t bytes;      // +2
    const void *pixels;  // +4
    SharedTile *tiles;   // +8
    uint32_t attributes; // +12
} Shadow;

// Kind of a decorating object, positive numbers.
typedef struct {
    uint8_t flags,
        unknown1[11]; // bit 1: Launches its program, bit 2: takes it with the action button
    Picture picture;  // +0C
    uint8_t unknown1C[20];
    const void *program; // +30
} PickupKind;

// Object of the inventory, negative numbers.
typedef struct {
    uint32_t unknown0;
    Picture picture; // +04
    uint8_t unknown14[24];
} Item;

// The object is dropped: it simmers, bounces, then stays on the ground.
struct Pickup {
    Still still;
    int32_t height, rise;           // +30: height and speed, in 1/1024 pixel
    int32_t unknown38;              // +38: set to zero
    PickupZone *zone;               // +3C
    int32_t landed;                 // +40
    int32_t by_button;              // +44: is taken by the area, not in contact
    int32_t kind;                   // +48
    const Shadow *shadow;           // +4C
    Point shadow_at, shadow_screen; // +50, +58
    Point position, speed;          // +60, +68: in 1/256 of pixel
    Rect solid;                     // +70: low half of opaque pixels, compared to the corner
};

// Area where the d-action button acts (the same as in src/gameplay/menus.c).
struct PickupZone {
    uintptr_t methods;
    int16_t left, top, right, bottom; // +4
    void *condition;                  // +0C
    Pickup *owner;                    // +10
};

// Object placed by the card.
typedef struct {
    uintptr_t condition;         // +0: assessed by the caller
    int32_t kind;                // +4
    Point at;                    // +8
    void (*taken)(const void *); // +10: receives the address of this field
} PickupEntry;

typedef struct {
    Pickup pickup;
    const PickupEntry *entry; // +80
} PlacedPickup;

// Still object, which blocks the passage.
typedef struct {
    Still still;
    const PickupEntry *entry; // +30
    Rect solid;               // +34
} FixedPickup;

// Message 3: An actor touches an area.
typedef struct {
    Rect area;
    Actor *actor; // +10
} Touch;

// Effect that announces a received object.
typedef struct {
    uintptr_t methods;
    Effect *next;
    int32_t unknown8, kind; // +8
    int32_t unknown10;      // Never written here
} FoundEffect;

typedef struct {
    int16_t x, y;
} Point16;

typedef struct {
    uintptr_t methods;
    int32_t depth;             // +4
    uint8_t flags, pad9[3];    // +8: bits 4 and 5 = priority
    uint16_t tile, tile_bytes; // +12
    const Shadow *shadow;      // +16
    Rect ground;               // +20: Dark place on the map
} Shadowed;

typedef struct {
    uint8_t width, height;
    uint8_t shadow_width, shadow_height;
    Point offset;        // +4
    int32_t value;       // +12: 5, 25, 50 or 100
    uint32_t bytes;      // +16: bytes per image
    uint32_t attributes; // +20
    uint8_t pixels[];    // +24
} DropKindA;

typedef struct {
    uintptr_t methods;
    Point16 corner, end;
} Zone;

typedef struct {
    Shadowed base;
    int32_t age;           // +36
    int32_t clock;         // +40: animation counter, randomly fired at the start
    int32_t moved;         // +44: motion images, 60 at most
    int32_t height, rise;  // +48: height and speed, 1/256 pixel
    Rect box;              // +56: image place on the map
    Point place;           // +72: ground point, in pixels
    Point place256, speed; // +80, +88
    const DropKindA *kind; // +96
    int32_t shown;         // +100: image uploaded, -1: none
    Zone *zone;            // +104: action zone that allows to collect it
} DropA;

typedef void (*SetNumber)(void *, int);
typedef struct {
    uint32_t unknown0;
    int32_t count;
    void *items[128];
} Manager; // active actors

typedef struct {
    uintptr_t methods;
    int32_t depth;             // +04
    uint8_t flags, pad9[3];    // +08
    uint16_t tile, tile_bytes; // +0C
    uint8_t unknown10[8];
    Rect box; // +18
    uint8_t unknown28[8];
    int32_t time; // +30
} ShownItem;

typedef struct {
    uintptr_t methods;
    void *next;
    int32_t value;
} ValueCommand;

typedef struct {
    uintptr_t methods; // 0804C83C
    void *next;
    int32_t time;   // +08
    int32_t item;   // +0C: line of objects, or the opposite of a line of equipment
    int32_t frozen; // +10: the actor's state is set aside
} ReceiveCommand;

// Object of the decor that the commands move (Pice de src/gameplay/scenery.c).
typedef struct {
    uintptr_t methods;
    int32_t depth; // +4
    uint8_t unknown8[16];
    int32_t depth_offset; // +24
    uint8_t unknown28[8];
    Rect box; // +36
} Scenery;

typedef struct {
    uintptr_t methods; // 0804DD08
    void *next;
    Point to;              // +08: finish corner
    Point size;            // +10
    Point velocity, place; // +18, +20: 1/256 pixel
    int32_t left, done;    // +28, +2C
} SceneryJump;

typedef struct {
    uint8_t unknown0[12];
    uint8_t skill_count; // +12
    uint8_t unknown13[9];
    int16_t hp, max_hp, ep, max_ep; // +22
    uint8_t unknown30[16];
    struct {
        uint8_t level, unknown1;
    } skills[7];          // +46: seven after the square, without proof
    int32_t equipment[4]; // +60: numbers in EQUIPMENT
    uint16_t strength, power, endurance, energy_defence, speed; // +76
    uint8_t unknown86[18];
} Character;

#define ITEM_COUNT 83

typedef struct {
    uint8_t member, unknown1;
    uint8_t items[ITEM_COUNT]; // +2: quantities
    uint8_t unknown85[0x49f];
    int32_t zenie;      // +0x4f4
    Character party[8]; // +0x4f8
} GameData;

#define INLINE static inline __attribute__((always_inline))
#define METHOD(object, offset)                                                                     \
    (*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset)))
#define INVOKE_FOR(object, offset, other) ((Void2)METHOD(object, offset))(object, other)
#define ACTORS ((uint8_t *)RAM_actors)
#define PARTY ((void *)RAM_game)
#define MAP ((Map *)RAM_display)
#define ZONES ((List *)RAM_zones) // map action areas
#define PLAYER (*(Actor **)RAM_player)
#define EFFECTS ((void *)RAM_dialogues)
#define TILES (MEM_VRAM + 0x10000)
#define allocate ((void *(*)(unsigned))(ROM_allocate_block | 1))
#define RELEASE ((Void1)(ROM_free_block | 1))
#define take_tiles ((int (*)(void *, unsigned))(ROM_take_tiles | 1))
#define free_tiles ((void (*)(void *, unsigned))(ROM_free_tiles | 1))
#define free_sprite ((Void1)(ROM_free_sprite_tiles | 1))
#define remove_actor ((void (*)(void *, void *))(ROM_remove_actor | 1))
#define delete_item ((void (*)(List *, void *))(ROM_remove_zone | 1))
#define find_shadow ((const Shadow *(*)(int, int))(ROM_find_shadow | 1))
#define add_effect ((void (*)(void *, void *, Effect **))(ROM_give_command | 1))
#define receive_kind ((void (*)(const PickupKind *, int, Actor *))(ROM_give_item | 1))
#define add_item ((void (*)(void *, int))(ROM_add_item | 1))
#define zone_condition ((void *(*)(void))(ROM_get_source_always | 1))
#define fill_cells ((void (*)(const Rect *, uint32_t *, int))(ROM_fill_cells | 1))
#define tiles_clear ((int (*)(const Rect *, uint32_t *))(ROM_tiles_clear | 1))
#define random_below ((int (*)(int))(ROM_random_below | 1))
#define copy_bytes ((void (*)(void *, const void *, unsigned))(ROM_copy_words | 1))
#define PICKUP_TABLE TABLE_Pickup
#define PLACED_PICKUP_TABLE TABLE_PlacedPickup
#define FIXED_PICKUP_TABLE TABLE_FixedPickup
#define ZONE_TABLE TABLE_Zone
#define PICKUP_ZONE_TABLE TABLE_PickupZone
#define FOUND_EFFECT_TABLE TABLE_ReceiveCommand
#define KINDS ((const PickupKind *)DATA_items)
#define ITEMS ((const Item *)DATA_equipment)
#define draw_still ((int (*)(const Still *, DrawList *))(ROM_draw_still | 1))
#define CALL(type, address) ((type)((address) | 1))
#define DISPLAY ((const Display *)RAM_display)
#define ZONES_B ((int32_t *)RAM_zones) // counts, then 48 pointers
#define CLOCK (*(const volatile int32_t *)RAM_clock)
#define TILES_B(tile) ((MEM_VRAM + 0x10000) + (tile) * 32)
#define NO_TILE 0xFFFF
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define TAKE_TILES(bytes) CALL(int (*)(void *, unsigned), ROM_take_tiles)(ACTORS, bytes)
#define FREE_TILES(tile) CALL(void (*)(void *, unsigned), ROM_free_tiles)(ACTORS, tile)
#define MAKE_ROOM(bytes) CALL(void (*)(void *, unsigned), ROM_make_tile_room)(ACTORS, bytes)
#define LARGEST_FREE() CALL(int (*)(const void *), ROM_largest_free_tiles)(ACTORS)
#define FREE_SPRITE(o) CALL(Void1, ROM_free_sprite_tiles)(o)
#define RETAKE_SPRITE(o) CALL(Void1, ROM_retake_tiles)(o)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define REMOVE_ACTOR(o) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, o)
#define TILES_CLEAR(area, cells)                                                                   \
    CALL(int (*)(const Rect *, const uint32_t *), ROM_tiles_clear)(area, cells)
#define SPRITE_TABLE TABLE_TiledSprite
#define ROOT_TABLE TABLE_Sprite
#define SHADOWED_TABLE TABLE_Shadowed
#define DROP_KINDS ((const DropKindA *const *)DATA_drop_kinds)

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD_B(type, object, offset)                                                             \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define CHANGE_STATE(a, n) METHOD_B(SetNumber, a, 40)(a, n)
enum { STATE_IDLE, STATE_WALK, STATE_ATTACK = 4 }; // three strokes: 4, 5, 6
#define EFFECTS_B RAM_sound_effects                // 03003898 + 0x5C4
#define ITEM_IMAGE(n) ((const void *)(DATA_items + 52 * (n) + 12))
#define EQUIPMENT_IMAGE(n) ((const void *)(DATA_equipment + 44 * (n) + 4))
#define SOUND(n) (DATA_sound + 12 * (n))
#define PLAY(n)                                                                                    \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS_B, SOUND(n), 64, 0)
#define FREEZE_ACTOR(a) CALL(Void1, ROM_freeze_actor)(a)
#define UNFREEZE_ACTOR(a) CALL(Void1, ROM_unfreeze_actor)(a)
#define IMAGE_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_image_bounds)(out, a)
#define PLACE_ON_GROUND(out, image, at)                                                            \
    CALL(void (*)(Point *, const void *, const Point *), ROM_place_on_ground)(out, image, at)
#define CREATE_STILL(o, image, at)                                                                 \
    CALL(void *(*)(void *, const void *, const Point *), ROM_create_still)(o, image, at)
#define PLACE_STILL(o) CALL(int (*)(void *), ROM_place_still)(o)
#define ANIMATION_RECEIVE 13
#define JUMP_TIME 44
#define PER_FRAME 1491 // 65536 / 44, by excess
#define ALWAYS static inline __attribute__((always_inline))
#define GAME ((GameData *)RAM_game)
#define SOUNDS ((const uint8_t(*)[12])DATA_sound)
#define SOUND_ZENIE 44
#define REMOVE_ZONE(list, zone)                                                                    \
    CALL(void (*)(List *, void *), ROM_remove_zone)(list, zone) // remove and destroy
#define NEXT_RANDOM() CALL(uint32_t (*)(void), ROM_next_random)()
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
Still *create_still(Still *s, const Picture *picture, const Point *at);
Still *create_still(Still *s, const Picture *picture, const Point *at);
void destroy_still(Still *s, int self);
void destroy_still(Still *s, int self);
void place_on_ground(Point *out, const Picture *picture, const Point *at);
void place_on_ground(Point *out, const Picture *picture, const Point *at);
void move_still(Still *s, const Point *at);
void move_still(Still *s, const Point *at);
void opaque_bounds(Rect *out, const Still *s);
void opaque_bounds(Rect *out, const Still *s);
void retake_still(Still *s);
void retake_still(Still *s);
__attribute__((noipa)) int still_message(Still *s, int kind, int32_t argument);
int still_message(Still *s, int kind, int32_t argument);
ShownItem *create_shown_item(ShownItem *o, const void *image, const Point *at);

INLINE void *tile_address(int tile) { return (void *)(TILES + tile * 32); }

INLINE void acquire(SharedTile *s, const void *pixels, unsigned bytes) {
    if (s->users++)
        return;
    int tile = (int16_t)take_tiles(ACTORS, bytes);
    s->tile = tile;
    copy_bytes(tile_address(tile), pixels, bytes);
}

INLINE void let_go(SharedTile *s) {
    if (--s->users || s->tile == -1)
        return;
    free_tiles(ACTORS, s->tile);
    s->tile = -1;
}

INLINE uint32_t at_point(uint32_t attributes, int32_t x, int32_t y) {
    return (attributes & 0xFE00FF00) | (uint32_t)x << 23 >> 7 | (uint8_t)y;
}

INLINE uint32_t second_word(uint32_t old, unsigned flags, unsigned tile) {
    return (old & ~0xFFFu) | (flags >> 4 & 3) << 10 | (tile & 0x3FF);
}

INLINE void put_sprite(DrawList *out, uint32_t place, unsigned flags, unsigned tile) {
    Sprite *s = out->sprites++;
    s->place = place;
    s->tile = second_word(s->tile, flags, tile);
}

INLINE int overlap(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

INLINE void mark_solid(const Rect *box, int free) {
    fill_cells(box, MAP->walls, free);
    fill_cells(box, MAP->occupied, free);
}

INLINE Rect moved(const Rect *r, int32_t x, int32_t y) {
    return (Rect){r->left + x, r->top + y, r->right + x, r->bottom + y};
}

// The area exceeds the 15 pixels frame on the left and 7 on the top.
INLINE void set_zone(PickupZone *z, const Rect *box) {
    z->left = box->left - 15;
    z->top = box->top - 7;
    z->right = box->right;
    z->bottom = box->bottom;
}

INLINE const Picture *kind_picture(int kind) {
    return kind >= 0 ? &KINDS[kind].picture : &ITEMS[-kind].picture;
}

// A material sprite; the place in the palette and the reversal already written in memory are
// kept.
static inline __attribute__((always_inline)) void
put_sprite_b(uint32_t **cursor, uint32_t attributes, int x, int y, unsigned flags, unsigned tile) {
    uint32_t *o = *cursor;
    *cursor = o + 2;
    o[0] = (attributes & 0xFE00FF00) | ((uint32_t)x << 23 >> 7) | (uint8_t)y;
    o[1] = (o[1] & ~0xFFFu) | (flags >> 4 & 3) << 10 | (tile & 1023);
}

static void release_shadow(const Shadow *s) {
    if (!s)
        return;
    SharedTile *t = s->tiles;
    if (--t->users == 0 && t->tile_uhalf != NO_TILE) {
        FREE_TILES((int16_t)t->tile_uhalf);
        t->tile_uhalf = NO_TILE;
    }
}

static void acquire_shadow(const Shadow *s) {
    if (!s)
        return;
    SharedTile *t = s->tiles;
    if (t->users++ == 0) {
        t->tile_uhalf = TAKE_TILES(s->bytes);
        COPY(TILES_B((int16_t)t->tile_uhalf), s->pixels, s->bytes);
    }
}

// Step forward if the place is free, and move the collection area with the object.
static void slide_drop(DropA *d) {
    Point next = {d->place256.x + d->speed.x, d->place256.y + d->speed.y};
    Point p = {next.x >> 8, next.y >> 8};
    if (p.x == d->place.x && p.y == d->place.y)
        return;
    int dx = p.x - d->place.x, dy = p.y - d->place.y;
    Rect *g = &d->base.ground;
    Rect moved = {g->left + dx, g->top + dy, g->right + dx, g->bottom + dy};
    if (!TILES_CLEAR(&moved, DISPLAY->drop_cells))
        return;
    d->place256 = next;
    d->place = p;
    d->box.left = p.x - (d->kind->width >> 1);
    d->box.right = d->box.left + d->kind->width;
    d->base.depth = p.y;
    *g = moved;
    d->zone->corner = (Point16){g->left - 19, g->top - 11};
    d->zone->end = (Point16){g->right + 4, g->bottom + 4};
}

static void reserve_tiles(uint16_t *tile, unsigned bytes) {
    int got = TAKE_TILES(bytes);
    if (got == -1) {
        MAKE_ROOM(bytes);
        got = TAKE_TILES(bytes);
    }
    *tile = got;
}

ALWAYS void place_drop(Drop *drop, const Point *to) {
    drop->place = *to;
    drop->box.left = to->x - drop->kind->width / 2;
    drop->box.right = drop->box.left + drop->kind->width;
    drop->drawn.order = to->y;
}

ALWAYS Point shadow_corner(const DropKind *kind, const Point *at) {
    return (Point){at->x + kind->offset.x - kind->width / 2, at->y + kind->offset.y};
}

// 0800D290
PickupZone *create_pickup_zone(PickupZone *z, Pickup *owner, const Rect *box) {
    if (!z) {
        z = allocate(sizeof(PickupZone));
        if (!z)
            return 0;
    }
    void *condition = zone_condition();
    z->methods = ZONE_TABLE;
    set_zone(z, box);
    z->methods = PICKUP_ZONE_TABLE;
    z->condition = condition;
    z->owner = owner;
    return z;
}

// 0800D2D4
void use_pickup_zone(PickupZone *z, Actor *a) {
    INVOKE_FOR(z->owner, 40, a);
    delete_item(ZONES, z);
}

// 0800D2F0
const Picture *pickup_picture(int kind) { return kind_picture(kind); }

// 0800D30E
Pickup *create_pickup(Pickup *p, int kind, const Point *at, const Point *speed) {
    if (!p) {
        p = allocate(sizeof(Pickup));
        if (!p)
            return 0;
    }
    const Picture *picture = kind_picture(kind);
    Point corner;
    place_on_ground(&corner, picture, at);
    create_still(&p->still, picture, &corner);
    p->still.sprite.methods = PICKUP_TABLE;
    p->kind = kind;
    p->position.x = p->still.box.left << 8;
    p->position.y = p->still.box.top << 8;
    p->speed.x = ((random_below(256) - 128) * speed->y >> 8) + speed->x;
    p->speed.y = ((random_below(256) - 128) * speed->x >> 8) + speed->y;
    p->speed.x = (random_below(64) + 224) * p->speed.x >> 8;
    p->speed.y = (random_below(64) + 224) * p->speed.y >> 8;
    p->shadow_at.x = at->x - 8;
    p->shadow_at.y = at->y - 6;
    p->height = 0x2000;
    p->rise = 0x800;
    p->unknown38 = 0;
    p->landed = 0;
    p->shadow = find_shadow(10, 4);
    acquire(p->shadow->tiles, p->shadow->pixels, p->shadow->bytes);
    p->still.sprite.flags = 0x38;
    p->by_button = p->kind >= 0 ? KINDS[kind].flags >> 2 & 1 : 0;
    p->zone = 0;
    Rect bounds;
    opaque_bounds(&bounds, &p->still);
    p->solid = moved(&bounds, -p->still.box.left, -p->still.box.top);
    if (p->by_button) {
        PickupZone *z = allocate(sizeof(PickupZone));
        if (z) {
            z->condition = zone_condition();
            set_zone(z, &bounds);
            z->methods = PICKUP_ZONE_TABLE;
            z->owner = p;
        }
        p->zone = z;
        ZONES->items[ZONES->count++] = z;
    }
    return p;
}

// 0800D4D0
void destroy_pickup(Pickup *p, int self) {
    p->still.sprite.methods = PICKUP_TABLE;
    let_go(p->shadow->tiles);
    destroy_still(&p->still, 0);
    if (self)
        RELEASE(p);
}

// 0800D538
int place_pickup(Pickup *p) {
    Still *s = &p->still;
    if (!p->landed) {
        Point next = {p->position.x + p->speed.x, p->position.y + p->speed.y};
        Point corner = {next.x >> 8, next.y >> 8};
        Rect area = moved(&p->solid, corner.x, corner.y);
        if (tiles_clear(&area, MAP->walls)) {
            p->position = next;
            move_still(s, &corner);
            p->shadow_at.x = ((s->box.left + s->box.right) >> 1) - 8;
            p->shadow_at.y = s->box.bottom - 6;
            if (p->zone)
                set_zone(p->zone, &area);
        }
        p->rise -= 128;
        p->height += p->rise;
        if (p->height < 0) {
            p->height = -p->height >> 1;
            p->rise = -p->rise >> 1;
            if (p->rise < 512) {
                p->height = 0;
                p->landed = 1;
            }
        }
    }
    const Point *view = &MAP->origin;
    p->shadow_screen.x = p->shadow_at.x - view->x;
    p->shadow_screen.y = p->shadow_at.y - view->y;
    s->screen.x = s->box.left - view->x;
    s->screen.y = s->box.top - view->y;
    s->screen.y -= p->height >> 10;
    return overlap(&s->box, &MAP->camera);
}

// 0800D6D2
int draw_pickup(const Pickup *p, DrawList *out) {
    int reply = draw_still(&p->still, out);
    put_sprite(out, at_point(p->shadow->attributes, p->shadow_screen.x, p->shadow_screen.y),
               p->still.sprite.flags, p->shadow->tiles->tile);
    return reply;
}

// 0800D72E
void take_pickup(Pickup *p, Actor *a) {
    int kind = p->kind;
    remove_actor(ACTORS, p);
    if (kind >= 0) {
        receive_kind(&KINDS[kind], kind, a);
        return;
    }
    add_item(PARTY, -kind);
    FoundEffect *e = allocate(sizeof(FoundEffect));
    if (e) {
        e->methods = FOUND_EFFECT_TABLE;
        e->next = 0;
        e->unknown8 = 0;
        e->kind = kind;
    }
    add_effect(EFFECTS, e, PLAYER ? &PLAYER->effect : 0);
}

// 0800D78A
int pickup_message(Pickup *p, int kind, int32_t argument) {
    const Shadow *shadow = p->shadow;
    switch (kind) {
    case 3: {
        const Touch *touch = (const Touch *)argument;
        if (p->by_button || !overlap(&p->still.box, &touch->area))
            return 0;
        INVOKE_FOR(p, 40, touch->actor);
        return 1;
    }
    case 10:
        if (shadow)
            let_go(shadow->tiles);
        break;
    case 11:
        if (shadow)
            acquire(shadow->tiles, shadow->pixels, shadow->bytes);
        break;
    case 24:
        return p->kind == argument;
    }
    return still_message(&p->still, kind, argument);
}

// 0800D894
void show_pickup(Pickup *p) {
    retake_still(&p->still);
    if (p->shadow)
        acquire(p->shadow->tiles, p->shadow->pixels, p->shadow->bytes);
}

// 0800D8D2
void hide_pickup(Pickup *p) {
    if (p->shadow)
        let_go(p->shadow->tiles);
    free_sprite(p);
}

// 0800DCDC
PlacedPickup *create_placed_pickup(PlacedPickup *p, const PickupEntry *entry, const Point *at,
                                   const Point *speed) {
    if (!p) {
        p = allocate(sizeof(PlacedPickup));
        if (!p)
            return 0;
    }
    create_pickup(&p->pickup, entry->kind, at, speed);
    p->pickup.still.sprite.methods = PLACED_PICKUP_TABLE;
    p->entry = entry;
    return p;
}

// 0800DD10
void take_placed_pickup(PlacedPickup *p, Actor *a) {
    const PickupEntry *entry = p->entry;
    take_pickup(&p->pickup, a);
    entry->taken(&entry->taken);
}

// 0800DD2C
FixedPickup *create_fixed_pickup(FixedPickup *p, const PickupEntry *entry) {
    if (!p) {
        p = allocate(sizeof(FixedPickup));
        if (!p)
            return 0;
    }
    create_still(&p->still, &KINDS[entry->kind].picture, &entry->at);
    p->still.sprite.methods = FIXED_PICKUP_TABLE;
    p->entry = entry;
    p->still.sprite.flags = 0x38;
    opaque_bounds(&p->solid, &p->still);
    mark_solid(&p->solid, 0);
    return p;
}

// 0800DD90
int fixed_pickup_message(FixedPickup *p, int kind, int32_t argument) {
    if (kind != 3)
        return still_message(&p->still, kind, argument);
    const Touch *touch = (const Touch *)argument;
    if (!overlap(&p->solid, &touch->area))
        return 0;
    const PickupEntry *entry = p->entry;
    const PickupKind *given = &KINDS[entry->kind];
    mark_solid(&p->solid, 1);
    remove_actor(ACTORS, p);
    receive_kind(given, entry->kind, touch->actor);
    entry->taken(&entry->taken);
    return 1;
}

// 08017E64
DropZone *create_drop_zone(DropZone *z, Drop *drop) {
    if (!z) {
        z = ALLOCATE(sizeof *z);
        if (!z)
            return 0;
    }
    Rect area = {drop->ground.left - 4, drop->ground.top - 4, drop->ground.right + 4,
                 drop->ground.bottom + 4};
    void *source = CALL(void *(*)(void), ROM_get_source_always)();
    z->methods = TABLE_DropZone;
    z->left = area.left - 15;
    z->top = area.top - 7;
    z->right = area.right;
    z->bottom = area.bottom;
    z->drop = drop;
    z->source = source;
    return z;
}

// 08017EC2
void collect_drop(Drop *drop) {
    volatile int32_t *zenie = &GAME->zenie;
    int total = *zenie + drop->kind->value;
    do
        *zenie = total;
    while (*zenie != total);
    PLAY(SOUND_ZENIE);
    REMOVE_ACTOR(drop);
}

// 08017EFE
void enter_drop_zone(DropZone *z) {
    collect_drop(z->drop);
    REMOVE_ZONE(ZONES, z);
}

// 08017F14
void set_drop_place(Drop *drop, const Point *to) { place_drop(drop, to); }

// 08017F38
void drop_shadow_corner(Point *out, const DropKind *kind, const Point *at) {
    *out = shadow_corner(kind, at);
}

// 08017F5A
Drop *create_drop(Drop *drop, const DropKind *kind, const Point *at, const Point *speed) {
    if (!drop) {
        drop = ALLOCATE(sizeof *drop);
        if (!drop)
            return 0;
    }
    Point corner = shadow_corner(kind, at);
    CALL(void (*)(Drop *, int, const Point *, const uint8_t *), ROM_create_shadowed)
    (drop, kind->bytes, &corner, kind->shadow_size);
    drop->drawn.methods = TABLE_Drop;
    drop->shown = -1;
    drop->kind = kind;
    drop->age = 0;
    drop->moved = 0;
    drop->clock = NEXT_RANDOM();
    drop->place256.x = at->x * 256;
    drop->place256.y = at->y * 256;
    drop->speed.x = ((RANDOM_BELOW(256) - 128) * speed->y >> 8) + speed->x;
    drop->speed.y = ((RANDOM_BELOW(256) - 128) * speed->x >> 8) + speed->y;
    drop->speed.x = (RANDOM_BELOW(64) + 224) * drop->speed.x >> 8;
    drop->speed.y = (RANDOM_BELOW(64) + 224) * drop->speed.y >> 8;
    drop->drawn.flags = 0x38;
    drop->height = 0;
    drop->rise = 128;
    drop->zone = create_drop_zone(0, drop);
    ZONES->items[ZONES->count++] = drop->zone;
    place_drop(drop, at);
    return drop;
}

// 08018078
void tick_drop(DropA *d) {
    if (++d->age <= 600)
        return;
    CALL(void (*)(int32_t *, Zone *), ROM_remove_zone)(ZONES_B, d->zone);
    REMOVE_ACTOR(d);
}

// 0801809E
int drop_visible(DropA *d) {
    if (d->moved < 60) {
        d->moved++;
        slide_drop(d);
        d->rise -= 4;
        d->height += d->rise;
        if (d->height <= 0) {
            d->height = -d->height;
            d->rise = 128;
        }
    } else {
        d->height = 0;
    }
    d->box.bottom = d->place.y - (d->height >> 8);
    d->box.top = d->box.bottom - d->kind->height;
    Rect all = d->base.ground;
    if (all.left > d->box.left)
        all.left = d->box.left;
    if (all.top > d->box.top)
        all.top = d->box.top;
    if (all.right < d->box.right)
        all.right = d->box.right;
    if (all.bottom < d->box.bottom)
        all.bottom = d->box.bottom;
    if (d->age > 480 && CLOCK & 4)
        return 0;
    return overlap(&all, &DISPLAY->camera);
}

// 08018284
void draw_drop(DropA *d, uint32_t **cursor) {
    int frame = (uint8_t)++d->clock >> 3;
    if (frame > 3)
        frame = 0;
    const DropKindA *k = d->kind;
    if (d->shown != frame) {
        d->shown = frame;
        COPY(TILES_B(d->base.tile), k->pixels + k->bytes * frame, k->bytes);
    }
    put_sprite_b(cursor, k->attributes, d->box.left - DISPLAY->origin.x,
                 d->box.top - DISPLAY->origin.y, d->base.flags, d->base.tile);
    CALL(int (*)(Shadowed *, uint32_t **), ROM_draw_ground_shadow)(&d->base, cursor);
}

// 0801832E
int drop_message(DropA *d, int kind) {
    if (kind == 11)
        d->shown = -1;
    return CALL(int (*)(Shadowed *, int), ROM_shadowed_message)(&d->base, kind);
}

// 08018346
void spawn_drop(const Point *place, int kind, const Point *speeds) {
    const DropKindA *k = DROP_KINDS[kind];
    if (LARGEST_FREE() < 0x3000 || 48 - ZONES_B[0] <= 8)
        return;
    ADD_ACTOR(CALL(DropA * (*)(DropA *, const DropKindA *, const Point *, const Point *),
                   ROM_create_drop)(0, k, place, speeds));
}

// 080184C0
void set_ground_shadow(Shadowed *o, int width, int height) {
    release_shadow(o->shadow);
    const Shadow *s = CALL(const Shadow *(*)(int, int), ROM_find_shadow)(width, height);
    o->shadow = s;
    if (!s) {
        o->ground.right = o->ground.left;
        o->ground.bottom = o->ground.top;
        return;
    }
    acquire_shadow(s);
    o->ground.right = o->ground.left + s->width;
    o->ground.bottom = o->ground.top + s->height;
}

// 08018550
Shadowed *create_shadowed(Shadowed *o, unsigned bytes, const Point *corner, const uint8_t *size) {
    if (!o && !(o = ALLOCATE(sizeof *o)))
        return 0;
    o->methods = SPRITE_TABLE;
    o->tile_bytes = bytes;
    reserve_tiles(&o->tile, bytes);
    o->methods = SHADOWED_TABLE;
    o->shadow = 0;
    o->ground.left = corner->x;
    o->ground.top = corner->y;
    set_ground_shadow(o, size[0], size[1]);
    o->depth = corner->y;
    return o;
}

// 080185B8
void destroy_shadowed(Shadowed *o, int release) {
    o->methods = SHADOWED_TABLE;
    release_shadow(o->shadow);
    o->methods = SPRITE_TABLE;
    if (o->tile != NO_TILE)
        FREE_TILES(o->tile);
    o->methods = ROOT_TABLE;
    if (release)
        RELEASE(o);
}

// 08018614
int draw_ground_shadow(const Shadowed *o, uint32_t **cursor) {
    const Shadow *s = o->shadow;
    if (s)
        put_sprite_b(cursor, s->attributes, o->ground.left - DISPLAY->origin.x,
                     o->ground.top - DISPLAY->origin.y, o->flags, s->tiles->tile_uhalf);
    return 0;
}

// 08018696
void retake_shadowed(Shadowed *o) {
    RETAKE_SPRITE(o);
    acquire_shadow(o->shadow);
}

void yield_shadowed(Shadowed *o) {
    release_shadow(o->shadow);
    FREE_SPRITE(o);
}

// 0801870E
int shadowed_message(Shadowed *o, int kind) {
    if (kind == 10)
        release_shadow(o->shadow);
    else if (kind == 11)
        acquire_shadow(o->shadow);
    return 0;
}

// 0802BC70
void start_receive(ReceiveCommand *k, const Commands *list) {
    PLAY(45);
    Actor *a = list->actor;
    k->frozen = METHOD_B(int (*)(void *), a->state, 20)(a->state);
    if (k->frozen)
        FREEZE_ACTOR(a);
    METHOD_B(void (*)(void *, int, int), a, 48)(a, ANIMATION_RECEIVE, 1);
    const void *image = k->item < 0 ? EQUIPMENT_IMAGE(-k->item) : ITEM_IMAGE(k->item);
    Rect box;
    IMAGE_BOUNDS(&box, a);
    Point top = {(box.left + box.right) >> 1, box.top};
    ADD_ACTOR(create_shown_item(0, image, &top));
}

// 0802BD04
int receive_done(ReceiveCommand *k, const Commands *list) {
    if (++k->time < 60)
        return 0;
    if (k->frozen)
        UNFREEZE_ACTOR(list->actor);
    else
        CHANGE_STATE(list->actor, STATE_IDLE);
    return 1;
}

// 0802BD4C
ShownItem *create_shown_item(ShownItem *o, const void *image, const Point *at) {
    if (!o && !(o = ALLOCATE(sizeof *o)))
        return 0;
    Point corner;
    PLACE_ON_GROUND(&corner, image, at);
    CREATE_STILL(o, image, &corner);
    o->methods = TABLE_ShownItem;
    o->time = 0;
    o->flags = 40;
    return o;
}

// 0802BD90
int show_item(ShownItem *o) {
    if (++o->time > 60) {
        REMOVE_ACTOR(o);
        return 0;
    }
    if ((o->time & 15) == 15) {
        o->box.top--;
        o->box.bottom--;
    }
    return PLACE_STILL(o);
}

// 0802BDCC
void start_set_angle(const ValueCommand *k, const Commands *list) {
    int angle = k->value << 10;
    if (DISPLAY->flying)
        list->actor->heading = angle;
    else
        list->actor->rotation = angle;
}

// 0802BDF4
void start_scenery_jump(SceneryJump *k, const Commands *list) {
    const Rect *box = &((const Scenery *)list->actor)->box;
    k->size = (Point){box->right - box->left, box->bottom - box->top};
    int dx = k->to.x - box->left, dy = k->to.y - box->top;
    k->place = (Point){box->left * 256, box->top * 256};
    k->left = JUMP_TIME;
    k->velocity.x = dx * PER_FRAME >> 8;
    k->velocity.y = ((dy * PER_FRAME - 47712) >> 8) - 512;
}

// 0802BE5A
void tick_scenery_jump(SceneryJump *k, const Commands *list) {
    k->velocity.y += 32;
    k->place.x += k->velocity.x;
    k->place.y += k->velocity.y;
    if (--k->left == 0) {
        k->done = 1;
        k->place = (Point){k->to.x * 256, k->to.y * 256};
    }
    Scenery *o = (Scenery *)list->actor;
    o->box.left = k->place.x >> 8;
    o->box.top = k->place.y >> 8;
    o->box.right = o->box.left + k->size.x;
    o->box.bottom = o->box.top + k->size.y;
    o->depth = o->box.bottom + o->depth_offset;
}
