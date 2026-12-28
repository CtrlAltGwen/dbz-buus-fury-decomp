// Actor: creation, drawing, condition, movement, ground grip.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct ActorA ActorA;
typedef struct Effect Effect;
typedef struct Enemy Enemy;
typedef struct Frame Frame;
typedef struct Hit Hit;
typedef struct Map Map;
typedef struct Number Number;
typedef struct Piece Piece;
typedef struct Rule Rule;
typedef struct Shadow Shadow;
typedef struct Sheet Sheet;

// Piece of an image: a material sprite.
struct Piece {
    int8_t dx;              // +0
    uint8_t dy;             // +1
    uint8_t width;          // +2
    uint8_t height;         // +3
    uint32_t attributes;    // +4: attributes 0 and 1 of the OAM
    const uint32_t *pixels; // +8: null word then raw pixels, otherwise compressed
};
_Static_assert(sizeof(Piece) == 12, "Piece");

// Tiles shared between several actors, counted per user.
typedef struct {
    uint8_t users, pad;
    uint16_t tile;
} SharedTile;

struct Shadow {
    uint8_t width;       // +0
    uint8_t height;      // +1
    uint16_t bytes;      // +2
    const void *pixels;  // +4
    SharedTile *tiles;   // +8
    uint32_t attributes; // +12
};
_Static_assert(sizeof(Shadow) == 16, "Shadow");

struct Sheet {
    uint32_t words[2]; // +0
    uint8_t width;     // +8: size displayed, to center view in perspective
    uint8_t height;    // +9: size displayed, to center the view in perspective
    uint8_t more[2];   // +10
    int8_t shadow_dx;  // +12
    int8_t shadow_dy;  // +13
    uint8_t unknown14[2];
};
_Static_assert(sizeof(Sheet) == 16, "Sheet");

// Movement of an actor: table of relative methods (+0 beginning, +12 end).
typedef struct {
    uintptr_t methods;
} Movement;

// Animation image: signed offset, size, OAM attributes, pixels.
struct Frame {
    int8_t dx;              // +0
    int8_t dy;              // +1
    uint8_t width;          // +2
    uint8_t height;         // +3
    uint32_t attributes;    // +4: attributes 0 and 1 of the OAM
    const uint32_t *pixels; // +8: null word then raw pixels, otherwise compressed
};
_Static_assert(sizeof(Frame) == 12, "Frame");

// Effect attached to an actor; the following effects form a chain.
struct Effect {
    uintptr_t methods;
    struct Effect *next;
};

// Number that floats over an actor; its fields are in src/gameplay/actor_paths.c.
struct Number {
    uint8_t unknown0[20];
    int32_t value; // +20
};
_Static_assert(sizeof(Number) == 24, "Number");

struct Actor {
    uintptr_t methods; // +0
    int32_t bottom;    // +4: bottom of the picture in the world
    uint8_t flags;     // +8: bits 4 and 5 = OAM priority
    uint8_t unknown9[3];
    uint16_t tile;       // +12
    uint16_t tile_bytes; // +14
    uint8_t direction;   // +16
    uint8_t unknown17[1];
    uint16_t timer; // +18: images passed in the state
    uint16_t frame; // +20
    uint8_t unknown22[2];
    Movement *state;                // +24: current condition (methods object)
    void *motion;                   // +28
    const Frame *shown;             // +32: Last image uploaded
    const uint8_t *dictionary;      // +36: if not zero, pixels in second compressed format
    const uint8_t *remap;           // +40: Index conversion table
    const uint8_t *base_dictionary; // +44: dictionary of origin
    uintptr_t vram;                 // +48
    uintptr_t source;               // +52
    uint32_t bytes;                 // +56
    const Frame *current;           // +60
    int32_t screen_x;               // +64
    int32_t screen_y;               // +68
    const uint8_t *sheet;           // +72: character profile (boxes in +12, animations)
    const Frame *const *animations; // +76: a list of images by direction
    uint8_t mapped[256];            // +80: dictionary after conversion
    Effect *child;                  // +336: current effect
    uint8_t size[4];                // +340: ground right-of-way, for can_stand
    int32_t x256;                   // +344: position in 1/256 of pixel
    int32_t y256;                   // +348: position in 1/256 of pixel
    uint8_t strength;               // +352
    uint8_t power;                  // +353
    uint8_t endurance;              // +354
    uint8_t modifiers[2];           // +355
    uint8_t unknown357[3];
    int32_t vulnerable;  // +360
    int32_t neutral;     // +364: 1 after init_neutral
    int32_t hit_time;    // +368: Last damage displayed
    Number *hit_number;  // +372
    int32_t heal_time;   // +376
    Number *heal_number; // +380
    void *controller;    // +384
    uint32_t form_timer; // +388
    int32_t walk_speed;  // +392
    int32_t dash_speed;  // +396
    int32_t reset[4];    // +400: reset to zero at player creation
};
_Static_assert(sizeof(Actor) == 416, "Actor");

typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;

// Card displayed.
struct Map {
    int32_t x; // +0
    int32_t y; // +4
    uint8_t unknown8[4];
    int32_t angle; // +12: 1/1024 step, 256 step per turn
    uint8_t unknown16[8];
    Rect camera; // +24: visible part, in pixels
    union {
        Point origin; // +40
        struct {
            int32_t camera_x; // +40
            int32_t camera_y; // +44
        };
    };
    uint8_t unknown48[96];
    int32_t perspective; // +144: Not zero on the map of the world
    int32_t width;       // +148
    int32_t height;      // +152
    uint8_t unknown156[20];
    uint32_t *occupied; // +176: one box per actor placed
};
_Static_assert(sizeof(Map) == 180, "Map");

typedef struct {
    int16_t x, y;
} Point16;

// A GBA sprite makes 8 bytes: attributes 0 and 1, then attribute 2.
typedef struct {
    uint32_t place, tile;
} Sprite;

// Four sprites have a rotation matrix in their last half-word.
typedef struct {
    struct {
        int16_t sprite[3], value;
    } cell[4];
} Matrix;

typedef struct {
    Sprite *sprites;  // +0: next free sprite
    Matrix *matrices; // +4: next free matrix
    int32_t count;    // +8: matrices used, 16 at most
} DrawList;

typedef struct {
    int32_t count;
    int8_t x, y;           // +4: image place in relation to the actor
    uint8_t width, height; // +6
    Piece pieces[];        // +8
} Image;

typedef struct {
    int32_t count;
    const Image *images[][4]; // +4: one image per direction
} Animation;

typedef struct {
    int8_t x, y;
} Anchor;
typedef Anchor AnchorRow[4];

// A character's file.
typedef struct {
    uint8_t unknown0[2];
    uint16_t bytes;                      // +2: bytes of tiles
    const uint8_t *dictionary;           // +4
    uint8_t width, height;               // +8: ground right-of-way
    uint8_t shadow_width, shadow_height; // +10
    int8_t shadow_x, shadow_y;           // +12
    uint8_t pad14[2];
    Rect boxes[4];                   // +16: directional collision box
    const AnchorRow *const *anchors; // +80: one table per animation, or zero
    const Animation *animations[];   // +84
} SheetA;

// Status or movement: +0 enter, +4 move, +8 follow, +12 exit, +16 message 15, +24 question, +36
// end.
typedef struct {
    uintptr_t methods;
} State;

struct ActorA {
    uintptr_t methods;               // +000
    int32_t bottom;                  // +004: order of display
    uint8_t flags, pad9[3];          // +008: bits 4 and 5 = priority
    uint16_t tile, tile_bytes;       // +00C
    uint8_t direction, frame;        // +010
    uint16_t timer;                  // +012: images passed in the state
    State *state, *motion;           // +014, +018
    uint32_t kept_frame, kept_timer; // +01C: status set aside by freeze_actor
    State *kept_state;               // +024
    const Animation *kept_animation; // +028
    const AnchorRow *kept_anchors;   // +02C
    const Image *shown;              // +030: last image uploaded
    const uint8_t *dictionary;       // +034: dictionary used
    const uint8_t *remap;            // +038: conversion requested
    const uint8_t *base_dictionary;  // +03C
    uint8_t *buffer;                 // +040: uncompressed pixels
    const void *source;              // +044
    uint32_t bytes;                  // +048
    const AnchorRow *anchors;        // +04C: attachment point by image and direction; x = 80: none
    const Animation *animation;      // +050
    const Image *current;            // +054
    const SheetA *sheet;             // +058
    const Shadow *shadow;            // +05C
    int32_t visible, shadow_visible; // +060
    int32_t scale;                   // +068
    int32_t screen_x, screen_y;      // +06C
    uint8_t mapped[256];             // +074
    uint16_t offset_x, offset_y;     // +174
    int32_t shadow_dx, shadow_dy;    // +178
    int32_t rotation;                // +180
    int32_t shadow_screen_x, shadow_screen_y; // +184
    Effect *effect;                           // +18C
    ActorA *effect_owner;                     // +190
    uint8_t unknown194[4];
    int32_t index;                                     // +198: number in the map, -1 without number
    uint8_t width, height;                             // +19C: ground right-of-way
    uint8_t center_x, center_y;                        // +19E
    int32_t x, y, z;                                   // +1A0: position in 1/256 of pixel
    uint32_t angle;                                    // +1AC
    uint16_t strength, power, defense, energy_defense; // +1B0
    uint8_t blow_share, energy_share; // +1B8: share of damage sustained, 80 = integer
    uint8_t pad1BA[2];
    int32_t critical;    // +1BC: chance of criticism added
    int32_t guard_share; // +1C0: part of 65536 in custody
    int32_t reflected;   // +1C4: part returned, out of 256
    int32_t guarding;    // +1C8
    int32_t vulnerable;  // +1CC
    int32_t neutral;     // +1D0
    int32_t hit_time;    // +1D4
    Number *hit_number;  // +1D8
    int32_t heal_time;   // +1DC
    Number *heal_number; // +1E0
    int32_t unknown1E4;
    int32_t created, unknown1EC; // +1E8: clock at creation
    ActorA *followers, *leader;  // +1F0
    ActorA *next, *previous;     // +1F8: followers of the same leader
    int32_t unknown200, unknown204, unknown208[2];
    int32_t unknown210;
    int32_t context[4]; // +214: variables specific to the game programs
};

typedef struct {
    uint8_t energy; // 0: physical stroke, otherwise energy
    uint8_t type;   // +1: 3 = never critical
    uint8_t pad2[2];
    int32_t power; // +4
} Attack;

struct Hit {
    uint8_t direction, pad1[3];
    int32_t scale;        // +4: out of 1024
    const Attack *attack; // +8
    ActorA *source;       // +12
    int32_t critical;     // +16
    uint32_t raw;         // +20: damage × 1024 before custody and shares
    int32_t damage;       // +24: damage × 1024
};

struct Rule {
    uintptr_t create, receive;
    void (*finish)(const Rule *, ActorA *, const Hit *);
};

// Kind of enemy, 28 bytes, table 08711274.
typedef struct {
    int32_t experience, health;
    int32_t behavior;                                           // +8
    uint8_t level;                                              // +12
    uint8_t strength, power, defense, blow_share, energy_share; // +13
    uint8_t pad18[2];
    const Rule *reaction; // +20
    const void *program;  // +24: program of his death
} Definition;

typedef struct {
    ActorA *owner;
    int32_t depth;
    uintptr_t stack[10];
    int32_t pending; // +30
    void *retired[7];
} Controller;

struct Enemy {
    ActorA actor;
    const Definition *definition;        // +224
    void (*const *finish)(const void *); // +228: called after his death, given by the placement
    void *path;                          // +22C
    uint8_t unknown230[8];
    Controller controller; // +238
    uint8_t pad288[4];
    int32_t health;              // +28C: life points × 1024
    uint8_t unknown290, removed; // +290: removed from the card
    uint8_t pad292[2];
    int32_t last_critical, last_type3; // +294
};

// Message 6: actors who have a given card.
typedef struct {
    const SheetA *sheet;
    int32_t count;
    ActorA *actors[16];
} SheetSearch;

typedef struct {
    int32_t count;
    void *items[];
} List;

// The game program assessor (range 004,000), placed on the caller's stack.
typedef struct {
    int32_t count, stack[16], loops; // +44
    int32_t unknown48[9];
} Program;

typedef void (*Void1)(void *);
typedef void (*Void2)(void *, void *);
typedef int (*Int1)(void *);
typedef void (*SetNumber)(ActorA *, int);

typedef struct {
    uintptr_t methods;
    uint32_t kind;                       // +4: first argument of 0800F866
    Point position, step;                // +8, +16
    const void *program;                 // +24: evaluated with a new context
    void (*const *finish)(const void *); // +28: then called, given by the placement
    Enemy *enemy;                        // +32
} DeathEvent;

typedef struct {
    int32_t count;
    int8_t dx, dy;         // +4: whole box, relative to position
    uint8_t width, height; // +6
    Piece pieces[];        // +8
} FrameA;

typedef struct {
    uint32_t header;
    const FrameA *frames[][4]; // +4: per image, then by direction
} AnimationB;

typedef struct {
    uintptr_t methods;
} Object;

// Behavior of the form (+556 player): +0 input, +4 output, +8 image, +12 message 26.
typedef struct {
    uintptr_t methods;
    Object *style; // +4: +4, +8 methods (stopping) and +12 (rest state)
} Form;

// Card player. 444 bytes for one item, 576 for the player, 680 with his own card.
typedef struct ActorB {
    uintptr_t methods;
    int32_t depth;             // +4: sorting key
    uint8_t flags, pad9[3];    // +8: bits 4 and 5 = OAM priority
    uint16_t tile, tile_bytes; // +12, +14
    uint8_t direction, frame;  // +16, +17
    uint16_t timer;            // +18
    Object *state, *motion;    // +20, +24
    uint8_t unknown28[52];
    const AnimationB *animation;          // +80
    const FrameA *current;                // +84
    const Sheet *sheet;                   // +88
    const Shadow *shadow;                 // +92
    int32_t visible, shadow_visible;      // +96, +100
    int32_t scale;                        // +104: 1/256
    int32_t screen_x, screen_y;           // +108, +112
    uint8_t mapped[256];                  // +116
    int16_t shift_x, shift_y;             // +372
    int32_t shadow_base_x, shadow_base_y; // +376, +380
    uint32_t unknown384;
    int32_t shadow_x, shadow_y; // +388, +392
    uint32_t unknown396[2];
    int32_t distance;      // +404: in the perspective view
    uintptr_t tag;         // +408: compared to message 7
    uint8_t width, height; // +412: ground right-of-way
    int8_t foot_x, foot_y; // +414: centre of right-of-way, relative to the position
    int32_t x256, y256, z; // +416, +420, +424
    int32_t heading;       // +428: angle, 1/1024
    uint32_t commands[4];  // +432: sequence of commands (figurants) or forces (combatants)
    int32_t guard_ratio, reflect_ratio; // +448, +452: /16 and /8
    int32_t guarding;                   // +456
    int32_t vulnerable;                 // +460
    uint32_t unknown464[21];
    Object *hit_handler; // +548: +0 stroke, +4 death, +8 end, +12 retreat
    int32_t wound;       // +552: damage not yet removed, in 1/1024
    Form *form;          // +556
    uint16_t unknown560, pad562;
    int32_t unknown564, unknown568[2];
} ActorB;

typedef struct {
    int32_t kind, unknown4, direction;
    Point screen; // +12
    uint32_t unknown20[5];
} Visible;

typedef struct {
    int32_t count;
    Visible entries[];
} VisibleList;

typedef int (*Int3)(void *, int, void *);
typedef struct {
    int32_t x, y, z;
} Point3;

// Fixed images of the map and objects to pick up.
typedef struct {
    int32_t width, height;
    uint32_t attributes; // +8
    const void *pixels;  // +12: compressed
} Picture;

typedef struct {
    uintptr_t methods;
    int32_t bottom; // +4
    uint8_t flags, pad9[3];
    uint16_t tile, tile_bytes;  // +12, +14
    uint32_t attributes;        // +16
    const Picture *picture;     // +20
    Rect box;                   // +24: in the world
    int32_t screen_x, screen_y; // +40, +44
} Still;

typedef void (*Hook)(void *movement, Actor *actor);
#define METHOD(object, offset)                                                                     \
    (*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset)))
#define INVOKE_FOR(object, offset, other) ((Void2)METHOD(object, offset))(object, other)
#define ASK(object, offset) ((Int1)METHOD(object, offset))(object)
#define CHANGE_STATE(a, n) ((SetNumber)METHOD(a, 40))(a, n)
#define ON_SCREEN(a) ASK(a, 12)
#define ACTORS ((uint8_t *)RAM_actors)
#define MAP ((Map *)RAM_display)
#define IDLE ((State *)RAM_idle_001b00)
#define RESTING ((State *)RAM_resting)            // status and movement without effect
#define EVENT_ACTOR (*(ActorA **)RAM_event_actor) // enemy whose death event is ongoing
#define ANCHOR_TILES ((SharedTile *)RAM_anchor_tiles)
#define ANCHOR_IMAGE ((const void *)DATA_anchor_image) // 128 bytes
#define STATE_ANIMATIONS ((const uint8_t *)DATA_state_animations)
#define SPRITE_TABLE TABLE_TiledSprite // Mother class: an object and its tiles
#define ROOT_TABLE TABLE_Sprite
#define ACTOR_TABLE TABLE_Actor
#define EFFECT_ACTOR_TABLE TABLE_EffectActor
#define PLACED_TABLE TABLE_Placed
#define allocate ((void *(*)(unsigned))(ROM_allocate_block | 1))
#define RELEASE ((Void1)(ROM_free_block | 1))
#define take_tiles ((int (*)(void *, unsigned))(ROM_take_tiles | 1))
#define make_room ((void (*)(void *, unsigned))(ROM_make_tile_room | 1))
#define free_tiles ((void (*)(void *, unsigned))(ROM_free_tiles | 1))
#define keep_tiles ((int (*)(ActorA *, int))(ROM_default_answer | 1))
#define free_sprite ((Void1)(ROM_free_sprite_tiles | 1))
#define retake_sprite ((Void1)(ROM_retake_tiles | 1))
#define resize_sprite ((void (*)(ActorA *, unsigned))(ROM_resize_tiles | 1))
#define acquire_shared                                                                             \
    ((void (*)(SharedTile *, const void *, unsigned))(ROM_acquire_shared_tiles | 1))
#define release_shared ((void (*)(SharedTile *))(ROM_release_shared_tiles | 1))
#define find_shadow ((const Shadow *(*)(int, int))(ROM_find_shadow | 1))
#define evaluate ((void (*)(Program *, const void *, int32_t *))(ROM_evaluate | 1))
#define copy_bytes ((void (*)(void *, const void *, unsigned))(ROM_copy_words | 1))
#define unpack ((void (*)(const uint32_t *, void *, const uint8_t *))(ROM_unpack_through | 1))
#define build_array ((void (*)(void *, void *, unsigned, uintptr_t))(ROM_construct_array | 1))
#define rotate ((void (*)(int32_t *, const int32_t *))(ROM_matrix_turn_fine | 1))
#define effect_message ((int (*)(Effect **, int))(ROM_commands_message | 1))
#define INLINE static inline __attribute__((always_inline))
#define AFFINE 0x100u
#define DOUBLE 0x200u
#define MATRIX_BITS (0x1Fu << 25)
#define CALL(type, address) ((type)(address))
#define BASE_MESSAGE(a, kind, argument) CALL(Int3, ROM_effect_actor_message | 1)(a, kind, argument)
#define PROJECT                                                                                    \
    CALL(void (*)(Map *, const Point3 *, int32_t *, Point *, int32_t *), ROM_project | 1)
#define METHOD_B(o, offset) ((Hook)((o)->methods + *(const uintptr_t *)((o)->methods + (offset))))
void set_actor_state(ActorA *a, State *state);

INLINE void enter(State **slot, State *next, ActorA *a) {
    INVOKE_FOR(*slot, 12, a);
    *slot = next;
    INVOKE_FOR(next, 0, a);
}

INLINE void acquire_shadow(const Shadow *s) {
    if (s)
        acquire_shared(s->tiles, s->pixels, s->bytes);
}

INLINE void release_shadow(const Shadow *s) {
    if (s)
        release_shared(s->tiles);
}

INLINE const Image *frame_image(const ActorA *a) {
    return a->animation->images[a->frame][a->direction];
}

// BIOS Division.
INLINE int bios_divide(int value, int by) {
    register int r0 __asm__("r0") = value;
    register int r1 __asm__("r1") = by;
    __asm__ volatile("svc 6" : "+r"(r0), "+r"(r1) : : "r3", "cc", "memory");
    return r0;
}

INLINE uint32_t at_x(uint32_t place, int x) {
    return (place & 0xFE00FFFF) | (uint32_t)x << 23 >> 7;
}

INLINE uint32_t at_y(uint32_t place, int y) { return (place & ~0xFFu) | (y & 0xFF); }

INLINE uint32_t with_tile(uint32_t word, const ActorA *a, unsigned tile) {
    word = (word & ~0xC00u) | (a->flags >> 4 & 3) << 10;
    return (word & ~0x3FFu) | (tile & 0x3FF);
}

INLINE void set_matrix(Matrix *m, int a, int b, int c, int d) {
    m->cell[0].value = a;
    m->cell[1].value = b;
    m->cell[2].value = c;
    m->cell[3].value = d;
}

INLINE int wrap(int position, int size) {
    if (position < 0)
        return position + (size << 8);
    if (position >> 8 >= size)
        return position - (size << 8);
    return position;
}

static inline uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const int32_t *)(table + offset);
}

static inline int inside(int32_t value, int32_t low, int32_t high) {
    return value >= low && value <= high;
}

// Flight view: the aircraft and its shadow on the ground are projected and scaled.
static inline int place_in_perspective(ActorB *a) {
    int32_t x = a->x256 >> 8, y = a->y256 >> 8;
    const Rect *view = &MAP->camera;
    if (x < view->left || x >= view->right || y < view->top || y >= view->bottom)
        return 0;

    CALL(Void1, method(a, 68))(a);
    a->current = a->animation->frames[a->frame][a->direction];
    Point3 world = {a->x256 << 2, a->y256 << 2, a->z};
    Point screen, ground;
    PROJECT(MAP, &world, &a->visible, &screen, &a->distance);
    if (a->visible) {
        if (inside(screen.x, -64, 304) && inside(screen.y, -64, 224)) {
            a->screen_x = screen.x - (a->sheet->width >> 1);
            a->screen_y = screen.y - (a->sheet->height >> 1);
        } else {
            a->visible = 0;
        }
    }
    a->scale = a->distance * 0x222 >> 17;
    if (a->scale < 128)
        a->scale = 128;
    a->depth = -a->distance;

    if (!a->shadow) {
        a->shadow_visible = 0;
    } else {
        world.z = 0;
        PROJECT(MAP, &world, &a->shadow_visible, &ground, &a->distance);
        if (a->shadow_visible) {
            if (inside(ground.x, -32, 272) && inside(ground.y, -32, 192)) {
                a->shadow_x = 0;
                a->shadow_y = ground.y - screen.y;
            } else {
                a->shadow_visible = 0;
            }
        }
    }
    return a->visible || a->shadow_visible;
}

static inline int in_view(int32_t x, int32_t y, int width, int height) {
    const Rect *view = &MAP->camera;
    return x < view->right && view->left < x + width && y < view->bottom && view->top < y + height;
}

// 0800E00A
void tick_open_loop(State *s, ActorA *a) {
    unsigned t = a->timer = a->timer + 1;
    if (t >= 176)
        INVOKE_FOR(s, 36, a);
    else if (t >= 160)
        a->frame = 4;
    else if (t < 32)
        a->frame = t >> 4;
    else
        a->frame = (t >> 4 & 1) + 2;
}

// 0800E044
void end_to_idle(State *s, ActorA *a) {
    (void)s;
    set_actor_state(a, IDLE);
}

// 0800E050
void end_to_first(State *s, ActorA *a) {
    (void)s;
    CHANGE_STATE(a, 0);
}

// 0800EB60
ActorA *create_actor(ActorA *a, const SheetA *sheet, State *state) {
    if (!a && !(a = allocate(0x18C)))
        return 0;
    unsigned bytes = sheet->bytes;
    a->methods = SPRITE_TABLE;
    a->tile_bytes = bytes;
    int tile = take_tiles(ACTORS, bytes);
    if (tile == -1) {
        make_room(ACTORS, bytes);
        tile = take_tiles(ACTORS, bytes);
    }
    a->tile = tile;
    a->methods = ACTOR_TABLE;
    a->state = state;
    a->sheet = sheet;
    a->kept_state = 0;
    a->anchors = 0;
    if (sheet->anchors) {
        a->anchors = sheet->anchors[0];
        acquire_shared(ANCHOR_TILES, ANCHOR_IMAGE, 128);
    }
    a->animation = sheet->animations[0];
    a->offset_x = a->offset_y = 0;
    a->rotation = 0;
    a->motion = RESTING;
    a->shown = 0;
    a->remap = 0;
    a->shadow_dx = a->shadow_dy = 0;
    a->dictionary = a->sheet->dictionary;
    a->base_dictionary = a->sheet->dictionary;
    a->direction = 0;
    a->buffer = allocate(a->sheet->bytes);
    a->shadow = find_shadow(a->sheet->shadow_width, a->sheet->shadow_height);
    acquire_shadow(a->shadow);
    INVOKE_FOR(a->state, 0, a);
    return a;
}

// 0800EC34
void destroy_actor(ActorA *a, int self) {
    a->methods = ACTOR_TABLE;
    release_shadow(a->shadow);
    if (a->sheet->anchors)
        release_shared(ANCHOR_TILES);
    if (a->kept_state)
        INVOKE_FOR(a->kept_state, 12, a);
    INVOKE_FOR(a->state, 12, a);
    INVOKE_FOR(a->motion, 12, a);
    RELEASE(a->buffer);
    a->methods = SPRITE_TABLE;
    if (a->tile != 0xFFFF)
        free_tiles(ACTORS, a->tile);
    a->methods = ROOT_TABLE;
    if (self)
        RELEASE(a);
}

// 0800ECB0
void set_shadow(ActorA *a, const int32_t *size) {
    release_shadow(a->shadow);
    a->shadow = find_shadow(size[0], size[1]);
    acquire_shadow(a->shadow);
}

// 0800ECDA
void set_animation(ActorA *a, int n) {
    a->animation = a->sheet->animations[n];
    if (a->sheet->anchors)
        a->anchors = a->sheet->anchors[n];
}

// 0800ECF0
void change_state(ActorA *a, int n) {
    set_animation(a, STATE_ANIMATIONS[n]);
    ((SetNumber)METHOD(a, 44))(a, n);
}

// 0800ED18
void set_actor_state(ActorA *a, State *state) { enter(&a->state, state, a); }

// 0800ED3E
void show_state_frame(ActorA *a, int n, int frame) {
    int row = STATE_ANIMATIONS[n];
    a->animation = a->sheet->animations[row];
    if (a->sheet->anchors)
        a->anchors = a->sheet->anchors[row];
    enter(&a->state, IDLE, a);
    a->frame = frame;
}

// 0800EDA6
void reset_motion(ActorA *a) {
    if (a->dictionary != a->base_dictionary) {
        a->dictionary = a->base_dictionary;
        a->remap = 0;
        a->shown = 0;
    }
    enter(&a->motion, RESTING, a);
}

// 0800EDF8
void change_sheet(ActorA *a, const SheetA *sheet) {
    if (a->sheet->anchors)
        release_shared(ANCHOR_TILES);
    const uint8_t *dictionary = sheet->dictionary;
    a->base_dictionary = dictionary;
    if (a->dictionary != dictionary) {
        a->dictionary = dictionary;
        a->remap = 0;
        a->shown = 0;
    }
    enter(&a->motion, RESTING, a);
    if (a->sheet->bytes != sheet->bytes) {
        RELEASE(a->buffer);
        a->buffer = allocate(sheet->bytes);
        resize_sprite(a, sheet->bytes);
    }
    a->sheet = sheet;
    if (sheet->anchors)
        acquire_shared(ANCHOR_TILES, ANCHOR_IMAGE, 128);
    else
        a->anchors = 0;
}

// 0800EE78
void rest_actor(ActorA *a) { enter(&a->state, RESTING, a); }

// 0800EE9E
int is_resting(const ActorA *a) { return a->state == RESTING; }

// 0800EEB0
int shows_state(const ActorA *a, int n) {
    return a->sheet->animations[STATE_ANIMATIONS[n]] == a->animation;
}

// 0800EECC
void remap_actor(ActorA *a, const uint8_t *map) {
    a->remap = map;
    if (!a->base_dictionary) {
        a->dictionary = map;
    } else if (!map) {
        a->dictionary = a->base_dictionary;
    } else {
        a->dictionary = a->mapped;
        for (int i = 0; i < 256; ++i)
            a->mapped[i] = map[a->base_dictionary[i]];
    }
    a->shown = 0;
}

// 0800EF08
void tick_base_actor(ActorA *a) {
    INVOKE_FOR(a->motion, 4, a);
    INVOKE_FOR(a->state, 4, a);
    INVOKE_FOR(a->state, 8, a);
}

// 0800EF38
int place_fixed(ActorA *a) {
    a->current = frame_image(a);
    a->shadow_screen_y = a->shadow_dy;
    a->shadow_screen_x = a->shadow_dx;
    a->visible = 1;
    a->shadow_visible = 1;
    return 1;
}

// 0800EF66
void fixed_head(Point *out, const ActorA *a) {
    const Image *image = frame_image(a);
    out->y = a->screen_y + image->y;
    out->x = a->screen_x + a->sheet->width - 8;
}

// 0800EF94
int draw_actor(ActorA *a, DrawList *list) {
    uint8_t pixels[4096] __attribute__((aligned(4)));
    int32_t turn[6];
    int affine = 0, index = 0;
    const Map *map = MAP;
    if (map->perspective || a->rotation) {
        if (list->count >= 16)
            return 0;
        affine = 1;
        Matrix *m = list->matrices++;
        index = list->count++;
        build_array(turn, turn + 6, 8, (ROM_construct_pair | 1));
        rotate(turn, &a->rotation);
        if (map->perspective) { // actor does not spin: only scale serves
            set_matrix(m, a->scale, 0, 0, a->scale);
            if (a->current->pieces[0].attributes & 1u << 28)
                m->cell[0].value = -m->cell[0].value;
        } else {
            set_matrix(m, turn[0] >> 2, turn[2] >> 2, turn[1] >> 2, turn[3] >> 2);
        }
    }
    uint32_t matrix = (index & 31u) << 25;
    if (a->visible) {
        if (a->anchors) {
            Sprite *s = list->sprites++; // reserved even without attaching to this image
            const Anchor *anchor = &a->anchors[a->frame][a->direction];
            if ((uint8_t)anchor->x != 0x80) {
                if (affine) {
                    s->place = 0x6000 | AFFINE | DOUBLE | matrix;
                    s->place =
                        at_x(s->place, bios_divide(anchor->x * 192, a->scale) + a->screen_x - 8);
                    s->place =
                        at_y(s->place, bios_divide(anchor->y * 192, a->scale) + a->screen_y - 12);
                } else {
                    s->place = at_x(0x6000, a->screen_x + anchor->x);
                    s->place = at_y(s->place, a->screen_y + anchor->y);
                }
                s->tile = with_tile(s->tile, a, ANCHOR_TILES->tile);
            }
        }
        unsigned tile = a->tile;
        for (int i = 0; i < a->current->count; ++i) {
            const Piece *piece = &a->current->pieces[i];
            Sprite *s = list->sprites++;
            uint32_t place = piece->attributes;
            int x = a->screen_x + a->offset_x + piece->dx,
                y = a->screen_y + a->offset_y + piece->dy;
            if (affine) { // double size: the sprite exceeds half of each side
                place = ((place | AFFINE | DOUBLE) & ~MATRIX_BITS) | matrix;
                x -= piece->width >> 1;
                y -= piece->height >> 1;
            }
            s->place = at_y(at_x(place, x), y);
            s->tile = with_tile(s->tile, a, tile);
            tile += piece->width * piece->height / 32;
        }
    }
    if (a->shadow && a->shadow_visible) {
        const Shadow *shadow = a->shadow;
        int x = a->screen_x + a->sheet->shadow_x + a->shadow_screen_x;
        int y = a->screen_y + a->sheet->shadow_y + a->shadow_screen_y;
        Sprite *s = list->sprites++;
        uint32_t place = at_y(at_x(shadow->attributes, x), y);
        s->place = place;
        s->tile = with_tile(s->tile, a, shadow->tiles->tile) & ~0xF000u;
        if (map->perspective)
            s->place = ((place | AFFINE) & ~MATRIX_BITS) | matrix;
    }
    const Image *image = a->current;
    if (a->shown == image)
        return 0;
    a->shown = image;
    a->bytes = image->width * image->height;
    if (!a->dictionary && image->count == 1 && !image->pieces[0].pixels[0]) {
        a->source = image->pieces[0].pixels + 2;
        return 1;
    }
    uint8_t *to = a->buffer;
    a->source = to;
    for (int i = 0; i < a->current->count; ++i) {
        const Piece *piece = &a->current->pieces[i];
        unpack(piece->pixels, pixels, a->dictionary);
        int size = piece->width * piece->height;
        copy_bytes(to, pixels, size);
        to += size;
    }
    return 1;
}

// 0800F3F8
void upload_actor(const ActorA *a) {
    copy_bytes((void *)((MEM_VRAM + 0x10000) + a->tile * 32), a->source, a->bytes);
}

// 0800F40E
uintptr_t actor_message(ActorA *a, int kind, void *argument) {
    switch (kind) {
    case 5:
        return a->sheet == argument ? (uintptr_t)a : 0;
    case 6: {
        SheetSearch *search = argument;
        if (a->sheet == search->sheet && search->count != 16)
            search->actors[search->count++] = a;
        return 0;
    }
    case 10:
        if (a->sheet->anchors)
            release_shared(ANCHOR_TILES);
        release_shadow(a->shadow);
        return 0;
    case 11:
        if (a->sheet->anchors)
            acquire_shared(ANCHOR_TILES, ANCHOR_IMAGE, 128);
        acquire_shadow(a->shadow);
        a->shown = 0;
        return 0;
    case 15:
        INVOKE_FOR(a->state, 16, a);
        return 0;
    }
    return 0;
}

// 0800F4C0
// from step 13 out of the screen, 14 on the screen (see 08011732).
int yield_tiles(ActorA *a, int step) {
    if (ON_SCREEN(a))
        return step >= 14 ? 2 : 0;
    return step >= 13 ? 2 : 0;
}

// 0800F4E6
void take_back_tiles(ActorA *a) {
    retake_sprite(a);
    if (a->sheet->anchors)
        acquire_shared(ANCHOR_TILES, ANCHOR_IMAGE, 128);
    acquire_shadow(a->shadow);
    a->shown = 0;
}

// 0800F516
void give_up_tiles(ActorA *a) {
    if (a->sheet->anchors)
        release_shared(ANCHOR_TILES);
    release_shadow(a->shadow);
    free_sprite(a);
}

// 0800F53C
void freeze_actor(ActorA *a) {
    a->kept_frame = a->frame;
    a->kept_timer = a->timer;
    a->kept_state = a->state;
    a->kept_animation = a->animation;
    a->kept_anchors = a->anchors;
    a->state = RESTING;
}

// 0800F558
void unfreeze_actor(ActorA *a) {
    INVOKE_FOR(a->state, 12, a);
    a->state = a->kept_state;
    a->frame = a->kept_frame;
    a->timer = a->kept_timer;
    a->animation = a->kept_animation;
    a->anchors = a->kept_anchors;
    a->kept_state = 0;
}

// 0800F58C
ActorA *create_effect_actor(ActorA *a, const SheetA *sheet, State *state) {
    if (!a && !(a = allocate(0x194)))
        return 0;
    create_actor(a, sheet, state);
    a->effect = 0;
    a->methods = EFFECT_ACTOR_TABLE;
    a->effect_owner = a;
    return a;
}

// 0800F5C6
uintptr_t effect_actor_message(ActorA *a, int kind, void *argument) {
    if (kind == 12) {
        INVOKE_FOR(a->state, 4, a);
        INVOKE_FOR(a->motion, 4, a);
    }
    int answer = effect_message(&a->effect, kind);
    return answer ? (uintptr_t)(answer - 1) : actor_message(a, kind, argument);
}

// 0800F60E
int yield_unless_dying(ActorA *a, int step) {
    return a == EVENT_ACTOR ? keep_tiles(a, step) : yield_tiles(a, step);
}

// 0800F62C
void run_death(DeathEvent *event) {
    Program program;
    *(Point *)RAM_event_point = event->position;
    *(Point *)RAM_event_speed = event->step;
    const List *active = (const List *)(ACTORS + 4);
    for (int i = 0; i < active->count; ++i) {
        if (active->items[i] == event->enemy) {
            EVENT_ACTOR = &event->enemy->actor;
            break;
        }
    }
    if (event->program) {
        program.count = 0;
        program.loops = 0;
        evaluate(&program, event->program, 0);
    }
    (*event->finish)(event->finish);
    EVENT_ACTOR = 0;
}

// 0800FD74
ActorA *create_placed(ActorA *a, const SheetA *sheet, State *state, const Point16 *position,
                      int index) {
    if (!a && !(a = allocate(0x1B0)))
        return 0;
    create_effect_actor(a, sheet, state);
    a->methods = PLACED_TABLE;
    a->z = 0xF000;
    a->angle = 0;
    a->index = index;
    a->width = a->sheet->width;
    a->height = a->sheet->height;
    a->x = position->x << 8;
    a->y = position->y << 8;
    a->center_x = a->sheet->shadow_x + (a->sheet->shadow_width >> 1);
    a->center_y = a->sheet->shadow_y + (a->sheet->shadow_height >> 1);
    return a;
}

// 0800FDFA
void actor_bounds(Rect *out, const ActorA *a) {
    int x = a->x >> 8, y = a->y >> 8;
    *out = (Rect){x, y, x + a->width, y + a->height};
}

// 0800FE34
void image_bounds(Rect *out, const ActorA *a) {
    const Image *image = a->current;
    int x = (a->x >> 8) + image->x, y = (a->y >> 8) + image->y;
    *out = (Rect){x, y, x + image->width, y + image->height};
}

// 0800FE78
void hit_box(Rect *out, const ActorA *a) {
    const Rect *box = &a->sheet->boxes[a->direction];
    int x = a->x >> 8, y = a->y >> 8;
    *out = (Rect){box->left + x, box->top + y, box->right + x, box->bottom + y};
}

// 0800FEE2
void wrap_position(ActorA *a) {
    a->x = wrap(a->x, MAP->width);
    a->y = wrap(a->y, MAP->height);
}

// 0800FF44
void front_point(Point *out, const ActorA *a) {
    Rect box;
    hit_box(&box, a);
    Point p = {(box.left + box.right) >> 1, (box.top + box.bottom) >> 1};
    if (a->direction == 0)
        p.y = a->y >> 8;
    else if (a->direction == 2)
        p.x = box.left;
    else if (a->direction == 3)
        p.x = box.right;
    *out = p;
}

// 0800FFA2
void placed_head(Point *out, const ActorA *a) {
    const Image *image = frame_image(a);
    int x = (a->x >> 8) - MAP->origin.x, y = (a->y >> 8) - MAP->origin.y;
    out->x = x + a->sheet->width - 8;
    out->y = y + image->y;
}

// 08010010
void face_heading(ActorB *a) {
    static const uint8_t directions[8] = {1, 3, 3, 0, 0, 2, 2, 1};
    int32_t angle = (a->heading >> 10) - (MAP->angle >> 10);
    a->direction = directions[(angle & 255) >> 5];
}

// 0801003A
int place_actor(ActorB *a) {
    if (MAP->perspective)
        return place_in_perspective(a);

    const FrameA *f = a->animation->frames[a->frame][a->direction];
    a->current = f;
    int32_t x = a->x256 >> 8, y = a->y256 >> 8;
    a->depth = y + (a->height >> 1);
    Point foot = {x + a->foot_x, y + a->foot_y};
    a->visible = in_view(x + f->dx + a->shift_x, y + f->dy + a->shift_y, f->width, f->height);
    a->screen_x = x - MAP->camera_x;
    a->screen_y = y - MAP->camera_y;

    if (!a->shadow) {
        a->shadow_visible = 0;
    } else {
        a->shadow_x = a->shadow_base_x;
        // 080099A4
        a->shadow_y = CALL(int (*)(Map *, const Point *, int), ROM_display_level_at | 1)(MAP, &foot,
                                                                                         a->flags) +
                      a->shadow_base_y;
        a->shadow_visible =
            in_view(x + a->sheet->shadow_dx + a->shadow_x, y + a->sheet->shadow_dy + a->shadow_y,
                    a->shadow->width, a->shadow->height);
    }
    return a->visible || a->shadow_visible;
}

// 080102D8
uintptr_t box_message(ActorB *a, int kind, void *argument) {
    if (kind == 7)
        return a->tag == (uintptr_t)argument ? (uintptr_t)a : 0;
    if (kind != 22)
        return BASE_MESSAGE(a, kind, argument);
    if (!CALL(Int1, method(a, 12))(a))
        return 0;
    int found = CALL(int (*)(const Sheet *, int), ROM_find_enemy_kind | 1)(a->sheet, 0);
    if (found == -1)
        return 0;
    VisibleList *list = argument;
    Visible *v = &list->entries[list->count++];
    v->kind = found;
    v->unknown4 = -1;
    v->direction = a->direction;
    v->screen.x = (a->x256 >> 8) - MAP->camera_x;
    v->screen.y = (a->y256 >> 8) - MAP->camera_y;
    return 0;
}

// 0800ED80
void set_movement(Actor *a, Movement *m) {
    METHOD_B(a->state, 12)(a->state, a);
    a->state = m;
    METHOD_B(m, 0)(m, a);
}

// 0801155C
int default_answer(const Actor *a, int question) {
    (void)a;
    return question == 15 ? 2 : 0;
}

// 0804FBB0
int effect_done_12(const uint32_t *words) { return words[3] == 0; }

// 0800DA92
int draw_still(const Still *s, uint32_t **oam) {
    uint32_t *o = *oam;
    *oam = o + 2;
    o[0] = (s->attributes & 0xfe00ff00) | ((uint32_t)s->screen_x << 23 >> 7) | (uint8_t)s->screen_y;
    o[1] = (o[1] & ~0xfffu) | ((uint32_t)s->flags << 26 >> 30 << 10) | (s->tile & 0x3ff);
    return 0;
}

// 0800DB1C
int ask_still(Still *s, int question) {
    int visible = CALL(Int1, method(s, 12))(s);
    return question >= (visible ? 9 : 8) ? 2 : 0;
}

// 08009324
unsigned tiles_clear(const Rect *r, const uint32_t *mask) {
    if (r->left < 0 || r->top < 0 || r->right > 2048 || r->bottom > 2048)
        return 0;
    for (int y = r->top >> 3; y < (r->bottom + 7) >> 3; ++y)
        for (int x = r->left >> 3; x < (r->right + 7) >> 3; ++x)
            if (!(mask[8 * y + (x >> 5)] & (1u << (x & 31))))
                return 0;
    return 1;
}
