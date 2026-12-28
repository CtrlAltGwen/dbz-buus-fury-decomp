// Actors' routes, bypassing obstacles, flight routes.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct ActorA ActorA;
typedef struct PathCommand PathCommand;
typedef struct Rule Rule;

typedef struct {
    void *first, *owner;
} Commands;
typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int32_t count;
} Animation;

typedef struct {
    uint8_t unknown0[0x54];
    const Animation *animations[]; // +54
} Sheet;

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
    int16_t offset_x; // +372: image shift
    int16_t offset_y; // +374: image shift
    uint8_t unknown376[20];
    Commands commands; // +396
    uint8_t unknown404[12];
    union {
        Point place; // +416: in 1/256 of pixel
        struct {
            int32_t x; // +416: 1/256 pixel; z in 1/1024 for flight routes
            int32_t y; // +420: 1/256 pixel; z in 1/1024 for flight routes
        };
    };
    int32_t z;       // +424: 1/256 pixel; z in 1/1024 for flight routes
    int32_t heading; // +428: heading, 1024 for a round
    uint8_t unknown432[32];
    uint8_t side; // +464: camp copied in the blows
    uint8_t unknown465[31];
    Actor *followers; // +496: first follower, leader
    Actor *leader;    // +500: first follower, leader
    Actor *next;      // +504: in the list of followers
    Actor *previous;  // +508: in the list of followers
    uint8_t unknown512[4];
    int32_t
        rank; // +516: here, place of a follower on the circle; elsewhere, number of living followers
    uint8_t unknown520[8];
    int32_t mark; // +528: time noted, read by rule 08039876
    int32_t spot; // +532: here, row of the designated place (0-4)
    uint8_t unknown536[12];
};
_Static_assert(sizeof(Actor) == 548, "Actor");

// Screnified movement of an actor.
struct PathCommand {
    union {
        uint32_t head;    // +0
        uintptr_t create; // +0
    };
    int16_t x;      // +4
    int16_t y;      // +6
    uint16_t speed; // +8
    uint8_t unknown10[2];
};
_Static_assert(sizeof(PathCommand) == 12, "PathCommand");

typedef void (*SetNumber)(void *, int);
typedef int (*AskNumber)(void *, int);

typedef struct {
    uintptr_t methods;
    int32_t speed;          // +04: 1/256 of pixel per image
    int32_t range;          // +08: number of pixels examined
    Point step;             // +0C: place to reach first
    int32_t found;          // +14: the place +0C is valid
    uint8_t turn, pad19[3]; // +18: images before recalculating
    Point goal;             // +1C
} GoAction;

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

typedef struct {
    uintptr_t create;
    int16_t x, y, z; // +4: in pixels
    uint16_t speed;  // +10: in 1/256 of pixel per image
} FlightLeg;

typedef struct {
    uintptr_t methods;              // table 0804A800
    int16_t x, y, z, pad10;         // +4
    int32_t step_x, step_y, step_z; // +12
    int32_t frames;                 // +24: images left
} Flight;

typedef struct {
    uintptr_t create;
    int16_t x, y, radius; // +4
} OrbitLeg;

typedef struct {
    uintptr_t methods; // Table 0804ABC8
    Point centre;      // +4: in pixels
    int32_t radius;    // +12
    int32_t limit;     // +16: (ray + 384); not read here
} Orbit;

typedef struct {
    int16_t x, y;
} Point16;

// Animated tiles. An image begins with its duration; the rest is compressed.
typedef struct {
    uint32_t delay;
    uint8_t data[];
} TileImage;

typedef struct {
    uint8_t count, tiles;
    uint16_t first;
    const TileImage *images[];
} TileImages;

// Layer: methods 0 destroy, 4 display, 8 follow the camera, 16 look for a tile under a point.
typedef struct {
    uintptr_t methods;
} Layer;

typedef struct LayerSpec {
    Layer *(*create)(int index, const struct LayerSpec *spec);
} LayerSpec;

// Set of decor on the map, 24 bytes.
typedef struct {
    uint8_t bytes[24];
} Part;

// Action zone. Method 0: Destroy.
typedef struct ZoneSpec {
    void *(*create)(const struct ZoneSpec *spec);
} ZoneSpec;

// Map chart (one per variant).
typedef struct {
    uint16_t blend;                      // +0
    uint8_t alpha_a, alpha_b;            // +2
    uint8_t layer_control[4];            // +4
    uint16_t max_x, max_y;               // +8: camera terminals plus one
    int32_t animation_count;             // +12
    const TileImages *const *animations; // +16
    const LayerSpec *layers[4];          // +20
    int32_t part_count;                  // +36
    const Part *parts;                   // +40
    int32_t unknown44[2];
    const void *grids[2];           // +52: compressed collision grids
    int32_t flight;                 // +60: 1 for overflight maps
    int32_t zone_count;             // +64
    const ZoneSpec *const *zones;   // +68
    const uint32_t *tile_index;     // +72: compressed list of tiles; its size in bytes is in +4
    const void *const *tile_blocks; // +76: compressed blocks of 256 tiles
} MapSpec;

// Map display and camera. 1/1024 pixel positions, 1/1024 pitch angles (256 steps per turn).
typedef struct {
    int32_t x, y, height; // +0
    int32_t angle, pitch; // +12: heading, inclination
    int32_t unknown20;
    int32_t left, top, right, bottom; // +24: screen in pixels
    int32_t draw_x, draw_y;           // +40: offset screen
    int32_t dx, dy;                   // +48: shaking
    int32_t last_left, last_top;      // +56
    int32_t frames;                   // +64
    int32_t matrix[6];                // +68: plan
    int32_t matrix3[12];              // +92: space
    const MapSpec *map;               // +140
    int32_t flight;                   // +144
    int32_t width, map_height;        // +148
    uint16_t max_x, max_y;            // +156
    uint8_t alpha_b, alpha_a;         // +160
    uint16_t control;                 // +162: DISPCNT
    uint16_t blend, pad166;           // +164
    uint32_t *grids[3];               // +168: 256 × 256 bits, one per 8 pixels box, raised if free
    int32_t layer_control[4];         // +180
} Display;

typedef struct {
    uintptr_t methods;
    Point step;         // +4
    Point16 end;        // +12: arrival in pixels
    uint16_t remaining; // +16
    uint8_t direction;  // +18
} Path;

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

struct ActorA {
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

typedef void (*Void1)(void *);

struct Rule {
    void *(*create)(const Rule *, ActorA *);
    int (*receive)(const Rule *, ActorA *, void *);
};

typedef struct {
    const Rule *action, *reaction;
} Behavior;

typedef struct {
    ActorA *owner;
    int32_t depth;
    struct {
        void *instance;
        const Behavior *definition;
    } stack[5];
    int32_t pending; // +48
    void *retired[];
} Control;

// --- Walk at random, one box of at least 8 pixels at a time ---
typedef struct {
    uintptr_t methods;
    uint8_t direction, distance; // +4, +5: length of the journey in pixels
    int32_t left, steps;         // +8: not remaining, +12: not by route
    uint32_t chance;             // +16: on 65536, in each image
    int32_t speed;               // +20
    Point step, end;             // +24, +32
    Rect from, ahead;            // +40: starting right-of-way, +56: boxes to be taken
} Wander;

typedef struct {
    Wander base;
    Rect limit;
} BoundWander; // +72
typedef struct {
    uint32_t zero;
    int32_t speed;
    uint16_t limit[4];
} WanderRule;

// Movement: +0 and +4 destroy, +8 an image (real: finished), +12 interrupt.
typedef struct {
    uintptr_t methods;
} Movement;

typedef struct {
    uintptr_t methods;
    int32_t left;
} Countdown;
typedef struct {
    uintptr_t create;
    int16_t delay;
    uint8_t direction;
} CountdownRule;
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define EFFECTS RAM_sound_effects // 03003898 + 0x5C4
#define PLAYER (*(Actor **)RAM_player)
#define SOUND(n) (DATA_sound + 12 * (n))
#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define IN_STATE(a, n) METHOD(AskNumber, a, 52)(a, n)
#define PASS_CELLS(a, on) METHOD(SetNumber, a, 72)(a, on) // his own cells no longer bother him
#define FITS_AT(a, place) METHOD(int (*)(void *, const Point *), a, 84)(a, place)
#define STATE_WALK 1
#define FIND_SHEET(n) CALL(const Sheet *(*)(int), ROM_actor_sheet)(n)
#define DIVIDE(by, value) CALL(int (*)(int, int), ROM_divide)(by, value)
#define PLAY(sound)                                                                                \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, sound, 64, 0)
#define DETOUR 256
#define NEXT_TURN (*(uint8_t *)RAM_next_turn)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define SQUARE_ROOT(n) CALL(int (*)(unsigned), ROM_square_root)(n)

// Floating computing library; numbers pass as they are in entire registers.
#define TO_FLOAT(n) CALL(uint32_t (*)(int), ROM_int_to_float)(n)

#define TO_DOUBLE(f) CALL(uint64_t (*)(uint32_t), ROM_float_to_double)(f)
#define ARC_TANGENT(y, x) CALL(uint64_t (*)(uint64_t, uint64_t), ROM_arc_tangent)(y, x)
#define TO_SINGLE(d) CALL(uint32_t (*)(uint64_t), ROM_double_to_float)(d)
#define MULTIPLY(a, b) CALL(uint32_t (*)(uint32_t, uint32_t), ROM_float_multiply)(a, b)
#define TO_INTEGER(f) CALL(int (*)(uint32_t), ROM_float_to_int)(f)
#define ONE_TURN 0x3E22F984 // 1 / 2π
#define FLOAT_1024 0x44800000
#define DISPLAY ((Display *)RAM_display)

// Functions of other tranches.
#define FN(type, address) ((type)((address) | 1))

#define ACTOR_BOUNDS FN(void (*)(Rect *, const Actor *), ROM_actor_bounds)
#define TILES_CLEAR FN(int (*)(const Rect *, const uint32_t *), ROM_tiles_clear)
#define FILL_CELLS FN(void (*)(const Rect *, uint32_t *, int), ROM_fill_cells)
#define CALL_B(type, address) ((type)(address))
#define FREE (ROM_free_block | 1)
#define ALLOC (ROM_allocate_block | 1)
#define BEHAVIORS ((const Behavior *)DATA_behaviors)
#define INLINE static inline __attribute__((always_inline))
#define NO_MOVEMENT ((Movement *)RAM_no_movement)
#define INIT_PATH FN(Path *(*)(Path *, const PathCommand *, Actor *), ROM_init_path)
BoundWander *create_shy_bound_wander(BoundWander *w, const WanderRule *rule);
int plan_step(GoAction *k, Actor *a, Point goal);
Wander *init_wander(Wander *w, int32_t speed);
ALWAYS int magnitude(int v) { return v < 0 ? -v : v; }

// Direction of the look along a gap; at even, high or low.
ALWAYS int direction_of(int x, int y) {
    if (magnitude(x) > magnitude(y))
        return x > 0 ? 3 : 2;
    return y > 0 ? 0 : 1;
}

ALWAYS int fits_offset(Actor *a, const Point *p, const Point *way) {
    Point q = {p->x + way->x, p->y + way->y};
    return FITS_AT(a, &q);
}

// Longen a wall: go on `way`, the wall being on `wall` side. True when the side of the wall is
// free.
ALWAYS int follow_wall(Actor *a, Point *p, Point way, Point wall) {
    for (int i = 0; i < DETOUR; i++) {
        p->x += way.x;
        p->y += way.y;
        if (!FITS_AT(a, p)) {
            p->x -= way.x;
            p->y -= way.y;
            Point blocked = way;
            way = (Point){-wall.x, -wall.y};
            wall = blocked;
        } else if (fits_offset(a, p, &wall)) {
            return 1;
        }
    }
    return 0;
}

ALWAYS int pixel_distance(const Point *from, const Point *to) {
    int x = (to->x - from->x) >> 8, y = (to->y - from->y) >> 8;
    return x * x + y * y;
}

// A step; true if it is possible, otherwise the place does not change.
ALWAYS int try_step(Actor *a, Point *p, const Point *way) {
    p->x += way->x;
    p->y += way->y;
    if (FITS_AT(a, p))
        return 1;
    p->x -= way->x;
    p->y -= way->y;
    return 0;
}

ALWAYS void plan_again(GoAction *k, Actor *a) {
    PASS_CELLS(a, 1);
    int found = plan_step(k, a, k->goal);
    PASS_CELLS(a, 0);
    if (!found)
        k->found = 0;
}

ALWAYS int absolute(int v) { return v < 0 ? -v : v; }
ALWAYS int most(int a, int b) { return a > b ? a : b; }

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

// The methods are arranged in offsets relative to the beginning of their table.
static inline __attribute__((always_inline)) uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const int32_t *)(table + offset);
}

static int distance(int v) { return v < 0 ? -v : v; }

static int overlaps(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

// Makes the boxes of an actor free or occupied in grids 0 and 2.
static void mark_cells(const Rect *box, int free) {
    FILL_CELLS(box, DISPLAY->grids[0], free);
    FILL_CELLS(box, DISPLAY->grids[2], free);
}

// Switch to 0 (stop) or 1 (on) if the actor is not already there: methods 52 and 40.
static void set_walking(Actor *a, int walking) {
    if (!((int (*)(Actor *, int))method(a, 52))(a, walking))
        ((void (*)(Actor *, int))method(a, 40))(a, walking);
}

// The methods are arranged in offsets relative to the beginning of their table.
static inline uintptr_t method_b(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const int32_t *)(table + offset);
}

static void change_state(ActorA *a, int state) {
    CALL_B(void (*)(ActorA *, int), method_b(a, 40))(a, state);
}

static void tell(void *instance, unsigned offset, ActorA *a) {
    CALL_B(void (*)(void *, ActorA *), method_b(instance, offset))(instance, a);
}

static void wander_event(Wander *w, unsigned offset, ActorA *a) {
    CALL_B(void (*)(Wander *, ActorA *), method_b(w, offset))(w, a);
}

static BoundWander *make_bound(BoundWander *w, const WanderRule *rule, uintptr_t methods) {
    if (!w) {
        w = ALLOCATE(sizeof *w);
        if (!w)
            return w;
    }
    init_wander(&w->base, rule->speed);
    w->base.methods = methods;
    w->limit = (Rect){rule->limit[0], rule->limit[1], rule->limit[2], rule->limit[3]};
    return w;
}

INLINE void enter_state(Actor *a, int state) { ((void (*)(Actor *, int))method(a, 40))(a, state); }

INLINE void need_state(Actor *a, int state) {
    if (!((int (*)(Actor *, int))method(a, 52))(a, state))
        enter_state(a, state);
}

// Each actor knows how to book and test boxes in the grids that concern him; 1 = free.
INLINE void mark_cells_b(Actor *a, const Rect *r, int free) {
    ((void (*)(Actor *, const Rect *, int))method(a, 76))(a, r, free);
}

INLINE int cells_free(Actor *a, const Rect *r) {
    return ((int (*)(Actor *, const Rect *))method(a, 80))(a, r);
}
INLINE void mark_own_cells(Actor *a, int free) { ((void (*)(Actor *, int))method(a, 72))(a, free); }

INLINE Path *new_path(const PathCommand *c, Actor *a, uintptr_t methods) {
    Path *p = ALLOCATE(sizeof *p);
    if (!p)
        return p;
    INIT_PATH(p, c, a);
    p->methods = methods;
    return p;
}

// 08009D24
Path *init_path(Path *p, const PathCommand *c, Actor *a) {
    p->methods = TABLE_SolidPath;
    int dx = c->x * 256 - a->place.x, dy = c->y * 256 - a->place.y;
    int ax = distance(dx), ay = distance(dy), longest;
    p->end.x = c->x;
    p->end.y = c->y;
    if (ax >= ay) {
        longest = ax;
        p->direction = dx < 0 ? 2 : 3;
    } else {
        longest = ay;
        p->direction = dy < 0 ? 1 : 0;
    }
    p->remaining = DIVIDE(c->speed, longest << 8) >> 8;
    a->direction = p->direction;
    if (p->remaining) {
        int steps = p->remaining << 8;
        p->step.x = DIVIDE(steps, dx << 8);
        p->step.y = DIVIDE(steps, dy << 8);
    } else {
        p->step.x = p->step.y = 0;
        p->remaining = 1;
    }
    return p;
}

// 08009E18
int path_step(Path *p, Actor *a) {
    a->place.x += p->step.x;
    a->place.y += p->step.y;
    if (--p->remaining)
        return 0;
    a->place.x = p->end.x << 8;
    a->place.y = p->end.y << 8;
    return 1;
}

// 08009E54
int solid_path_step(Path *p, Actor *a) {
    Rect before, after, box;
    ACTOR_BOUNDS(&before, a);
    a->place.x += p->step.x;
    a->place.y += p->step.y;
    ACTOR_BOUNDS(&after, a);
    if (PLAYER) {
        ACTOR_BOUNDS(&box, PLAYER);
        box.left &= ~7;
        box.top &= ~7;
        box.right = (box.right + 7) & ~7;
        box.bottom = (box.bottom + 7) & ~7;
        if (overlaps(&box, &before) || overlaps(&box, &after)) {
            a->place.x -= p->step.x;
            a->place.y -= p->step.y;
            return 0;
        }
    }
    mark_cells(&before, 1);
    if (!TILES_CLEAR(&after, DISPLAY->grids[0])) {
        mark_cells(&before, 0);
        set_walking(a, 0);
        a->place.x -= p->step.x;
        a->place.y -= p->step.y;
        return 0;
    }
    set_walking(a, 1);
    a->direction = p->direction;
    mark_cells(&after, 0);
    if (--p->remaining)
        return 0;
    ACTOR_BOUNDS(&box, a);
    mark_cells(&box, 1);
    a->place.x = p->end.x << 8;
    a->place.y = p->end.y << 8;
    ACTOR_BOUNDS(&box, a);
    mark_cells(&box, 0);
    return 1;
}

// 0800A01C
int own_path_step(Path *p, Actor *a) {
    Rect before, after;
    ACTOR_BOUNDS(&before, a);
    a->place.x += p->step.x;
    a->place.y += p->step.y;
    ACTOR_BOUNDS(&after, a);
    mark_cells_b(a, &before, 1);
    if (!cells_free(a, &after)) {
        mark_cells_b(a, &before, 0);
        need_state(a, 0);
        a->place.x -= p->step.x;
        a->place.y -= p->step.y;
        return 0;
    }
    need_state(a, 1);
    a->direction = p->direction;
    mark_cells_b(a, &after, 0);
    if (--p->remaining)
        return 0;
    mark_own_cells(a, 1);
    a->place.x = p->end.x << 8;
    a->place.y = p->end.y << 8;
    mark_own_cells(a, 0);
    return 1;
}

// 0800A134
Path *create_walk_path(const PathCommand *c, Actor *a) {
    Path *p = new_path(c, a, TABLE_WalkPath);
    if (p)
        enter_state(a, 1);
    return p;
}

// 0800A168
Path *create_run_path(const PathCommand *c, Actor *a) {
    Path *p = new_path(c, a, TABLE_WalkPath);
    if (!p)
        return p;
    enter_state(a, 1);
    p->methods = TABLE_RunPath;
    enter_state(a, 15);
    return p;
}

// 0800A1AE
Path *create_careful_path(const PathCommand *c, Actor *a) {
    return new_path(c, a, TABLE_CarefulPath);
}

// 0800A1D4
Path *create_own_path(const PathCommand *c, Actor *a) {
    Path *p = new_path(c, a, TABLE_OwnPath);
    if (p)
        enter_state(a, 1);
    return p;
}

// 0800A218
int countdown_done(Countdown *c) { return --c->left < 0; }

// 0800A222
Countdown *create_countdown(const CountdownRule *rule, Actor *a) {
    need_state(a, 0);
    a->direction = rule->direction;
    int delay = rule->delay;
    Countdown *c = ALLOCATE(sizeof *c);
    if (c) {
        c->methods = TABLE_Pause;
        c->left = delay;
    }
    return c;
}

// 0800A268
void ignore_destroy(void) {}

int never_done(void) { return 0; }

// 0800A26E
Movement *get_no_movement(void) { return NO_MOVEMENT; }

// ---------------------------------------------------------------------------
// In-flight aircraft movements, given by ROM routes (08072CD4 et seq.).

// 08039D98
Flight *create_flight(Flight *s, const FlightLeg *leg, Actor *a) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    s->methods = TABLE_Flight;
    s->x = leg->x;
    s->y = leg->y;
    s->z = leg->z;
    int dx = leg->x - (a->x >> 8), dy = leg->y - (a->y >> 8), dz = leg->z - (a->z >> 10);
    int longest = most(absolute(dx), most(absolute(dy), absolute(dz)));
    s->frames = DIVIDE(leg->speed, longest << 8);
    if (s->frames <= 0) {
        s->frames = 1;
        return s;
    }
    int frames = s->frames;
    s->step_x = DIVIDE(frames, dx << 8);
    s->step_y = DIVIDE(frames, dy << 8);
    s->step_z = DIVIDE(frames, dz << 10);
    uint32_t y = TO_FLOAT(dy);
    uint64_t x = TO_DOUBLE(TO_FLOAT(dx));
    uint32_t angle = TO_SINGLE(ARC_TANGENT(TO_DOUBLE(y), x));
    a->heading = TO_INTEGER(MULTIPLY(MULTIPLY(angle, ONE_TURN), FLOAT_1024));
    return s;
}

// 08039EB8
int tick_flight(Flight *s, Actor *a) {
    if (--s->frames == 0) {
        a->x = s->x << 8;
        a->y = s->y << 8;
        a->z = s->z << 10;
        return 1;
    }
    a->x += s->step_x;
    a->y += s->step_y;
    a->z += s->step_z;
    return 0;
}

// 08039F08.
Flight *start_flight(const FlightLeg *leg, Actor *a) { return create_flight(0, leg, a); }

// 08039F18.
Orbit *create_orbit(Orbit *s, const OrbitLeg *leg) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    s->methods = TABLE_Orbit;
    s->centre = (Point){leg->x, leg->y};
    s->radius = leg->radius;
    s->limit = (leg->radius + 384) * (leg->radius + 384);
    return s;
}

// 08039F4E
int tick_orbit(const Orbit *s, Actor *a) {
    const Actor *player = PLAYER;
    if (!player)
        return 0;
    a->z = player->z;
    int dx = (player->x >> 8) - s->centre.x, dy = (player->y >> 8) - s->centre.y;
    int distance = SQUARE_ROOT(dx * dx + dy * dy);
    int x = DIVIDE(distance, dx * s->radius), y = DIVIDE(distance, dy * s->radius);
    a->x = (s->centre.x + x) << 8;
    a->y = (s->centre.y + y) << 8;
    if (absolute(dx) > absolute(dy)) {
        if (dx > 0)
            a->heading = dy > 0 ? 0x50 : 0x30;
        else
            a->heading = dy > 0 ? 0xB0 : 0xD0;
    } else {
        if (dy > 0)
            a->heading = dx > 0 ? 0x70 : 0x90;
        else
            a->heading = dx > 0 ? 0x10 : 0xF0;
    }
    return 0;
}

// Keeps the side that comes out of it. Serves in pursuit of the player (0802A00C) and on routes
// (0802E0A8).

// 0803B4FC
int find_detour(GoAction *k, Actor *a, Point from, Point way, Point goal, int left) {
    (void)left;
    Point first = from, second = from;
    int first_out = follow_wall(a, &first, (Point){-way.y, way.x}, way);
    int second_out = follow_wall(a, &second, (Point){way.y, -way.x}, way);
    if (first_out && !second_out)
        k->step = first;
    else if (second_out && !first_out)
        k->step = second;
    else
        k->step = pixel_distance(&first, &goal) < pixel_distance(&second, &goal) ? first : second;
    k->found = 1;
    return first_out | second_out;
}

// 0803B6EA
int plan_step(GoAction *k, Actor *a, Point goal) {
    Point start = a->place, p = start, straight, diagonal = {256, 256};
    int across = magnitude(goal.x - start.x), along = magnitude(goal.y - start.y), length, side;
    if (across >= along) {
        length = across >> 8;
        side = along >> 8;
        straight = (Point){256, 0};
    } else {
        length = along >> 8;
        side = across >> 8;
        straight = (Point){0, 256};
    }
    if (start.x > goal.x) {
        straight.x = -straight.x;
        diagonal.x = -256;
    }
    if (start.y > goal.y) {
        straight.y = -straight.y;
        diagonal.y = -256;
    }
    int error = 2 * side - length, count = k->range;
    if (length + 1 < count)
        count = length;
    for (int left = count - 1; left > 0; left--) {
        if (error < 0) {
            error += 2 * side;
            if (!try_step(a, &p, &straight))
                return find_detour(k, a, p, straight, goal, left);
            continue;
        }
        error += 2 * (side - length);
        if (try_step(a, &p, &diagonal))
            continue;
        Point other = {diagonal.x, 0};
        if (straight.x == diagonal.x)
            other = (Point){0, diagonal.y};
        if (!try_step(a, &p, &straight))
            return find_detour(k, a, p, straight, goal, left);
        p.x += other.x;
        p.y += other.y;
        if (!FITS_AT(a, &p)) {
            p.x -= diagonal.x;
            p.y -= diagonal.y;
            return find_detour(k, a, p, other, goal, left);
        }
    }
    k->step = goal;
    k->found = 1;
    return 1;
}

// 0803B934
void walk_step(const GoAction *k, Actor *a) {
    // The original turns to "the player", placed for a moment on the box in question: if `a` is the
    // player, the gap is zero.
    volatile Point *target = &PLAYER->place;
    Point kept = {target->x, target->y};
    target->x = k->step.x;
    target->y = k->step.y;
    int x = (target->x >> 8) - (a->place.x >> 8), y = (target->y >> 8) - (a->place.y >> 8);
    target->x = kept.x;
    target->y = kept.y;
    int longest = magnitude(x) > magnitude(y) ? magnitude(x) : magnitude(y);
    a->direction = direction_of(x, y);
    if (!longest)
        longest = 1;
    if (!IN_STATE(a, STATE_WALK))
        CHANGE_STATE(a, STATE_WALK);
    PASS_CELLS(a, 1);
    Point next;
    next.x = a->place.x + DIVIDE(longest << 8, ((x << 8) * k->speed >> 8) << 8);
    next.y = a->place.y + DIVIDE(longest << 8, ((y << 8) * k->speed >> 8) << 8);
    if (FITS_AT(a, &next)) {
        a->place = next;
    } else {
        Point slid = {next.x, a->place.y};
        if (next.x != a->place.x && FITS_AT(a, &slid)) {
            a->place = slid;
        } else {
            slid = (Point){a->place.x, next.y};
            if (next.y != a->place.y && FITS_AT(a, &slid))
                a->place = slid;
        }
    }
    PASS_CELLS(a, 0);
}

// 0803BB00
void begin_going(GoAction *k, Actor *a) {
    k->turn = NEXT_TURN;
    NEXT_TURN = (k->turn + 1) & 7;
    plan_again(k, a);
}

// 0803BB48
int tick_going(GoAction *k, Actor *a) {
    if (!k->turn)
        plan_again(k, a);
    k->turn = (k->turn + 7) & 7;
    walk_step(k, a);
    const Sheet *sheet = a->sheet;
    if (FIND_SHEET(78) == sheet || FIND_SHEET(17) == sheet || FIND_SHEET(76) == sheet) {
        if (a->timer == 0 || a->timer == 16)
            PLAY(SOUND(52));
    } else if (FIND_SHEET(164) == sheet || FIND_SHEET(68) == sheet || FIND_SHEET(191) == sheet) {
        if (a->timer == 8 || a->timer == 24)
            PLAY(SOUND(52));
    }
    return 0;
}

// 08019284
void *create_numbered(const int32_t *rule, ActorA *a) {
    const Rule *next = BEHAVIORS[rule[3]].action;
    return next->create(next, a);
}

int receive_numbered(const int32_t *rule, ActorA *a, void *hit) {
    const Rule *next = BEHAVIORS[rule[3]].reaction;
    return next->receive(next, a, hit);
}

// 0800A9FE
void destroy_control(Control *c, int release) {
    CALL_B(Void1, (ROM_release_behaviors | 1))(c);
    for (int i = 0; i < c->depth; i++) {
        tell(c->stack[i].instance, 8, c->owner);
        void *instance = c->stack[i].instance;
        CALL_B(Void1, method_b(instance, 12))(instance);
    }
    if (release)
        CALL_B(Void1, FREE)(c);
}

// 0800AA9C
void push_behavior(Control *c, int number) {
    if (c->depth >= 5)
        return;
    const Behavior *next = BEHAVIORS + number;
    void *instance = next->action->create(next->action, c->owner);
    int depth = c->depth++;
    c->stack[depth].instance = instance;
    c->stack[depth].definition = next;
    tell(instance, 0, c->owner);
}

// 0800AAD8
void pop_behavior(Control *c) {
    int depth = --c->depth;
    tell(c->stack[depth].instance, 8, c->owner);
    c->retired[c->pending++] = c->stack[depth].instance;
}

// 0800A278
Wander *init_wander(Wander *w, int32_t speed) {
    w->methods = TABLE_BoundWander;
    int32_t distance = (speed * 32 + 0x7ff) & ~0x7ff;
    w->distance = distance >> 8;
    w->speed = speed;
    w->steps = DIVIDE(speed, distance + speed - 1);
    w->left = 0;
    w->chance = speed << 4;
    return w;
}

// 0800A432
void end_wander(Wander *w, ActorA *a) {
    if (w->left)
        wander_event(w, 20, a);
}

// 0800A4A4
BoundWander *create_bound_wander(BoundWander *w, const WanderRule *rule) {
    w = make_bound(w, rule, TABLE_RestlessBoundWander);
    if (w)
        w->base.chance *= 8;
    return w;
}

BoundWander *start_shy_bound_wander(const WanderRule *rule, ActorA *a) {
    change_state(a, 0);
    return create_shy_bound_wander(0, rule);
}
