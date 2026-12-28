// Worm: the head and its rings.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Command Command;

typedef void (*SetNumber)(void *, int);
typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int16_t x, y;
} Point16;
typedef struct {
    uintptr_t methods;
} Object;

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

struct Actor {
    uintptr_t methods;         // +000
    int32_t depth;             // +004
    uint8_t flags, pad9[3];    // +008: bits 4 and 5 = priority
    uint16_t tile, tile_bytes; // +00C
    uint8_t direction, frame;  // +010: 0 low, 1 high, 2 left, 3 right
    uint16_t timer;            // +012: images passed in the state
    void *state, *motion;      // +014
    uint8_t unknown1C[0x34];
    const Animation *animation; // +050
    uint8_t unknown54[4];
    const Sheet *sheet; // +058
    uint8_t unknown5C[0x118];
    int16_t offset_x, offset_y; // +174: image shift
    Point shadow_offset;        // +178
    uint8_t unknown180[12];
    Commands commands; // +18C
    uint8_t unknown194[12];
    int32_t x, y, z; // +1A0: 1/256 pixel
    uint8_t unknown1AC[28];
    int32_t guarding;   // +1C8
    int32_t vulnerable; // +1CC
    uint8_t unknown1D0[20];
    int32_t order; // +1E4: here, not asked to a ring (0: none); elsewhere, stage of combat
    uint8_t unknown1E8[8];
    Actor *followers, *leader; // +1F0
    uint8_t unknown1F8[12];
    int32_t safe_time; // +204: images before a piece of enemy with rings becomes vulnerable again
    uint8_t unknown208[28];
};

typedef struct {
    Actor actor;
    uint8_t unknown224[0x6D];
    uint8_t removed; // +291: removed from the card, its boxes no longer count
} Enemy;

typedef struct {
    Actor actor;
    uint8_t unknown224[8];
    Object *
        form; // +22C: its +0 method (form, player) recalculates the characteristics, including speeds
    uint8_t unknown230[8];
    int32_t walk_speed, dash_speed; // +238
} Player;

// Behavioural rule: creates an action for an actor, or responds to a blow.
typedef struct {
    uintptr_t create, receive, finish;
    int32_t value; // +12
} Rule;

typedef struct {
    uint8_t energy, type;
} Attack; // 0 physical stroke, 1 energy

typedef struct {
    uint8_t direction, pad1[3];
    int32_t scale;        // +4: out of 1024
    const Attack *attack; // +8
    void *source;         // +12
    int32_t critical;     // +16
    uint32_t raw;
    int32_t damage; // +24
} Hit;

// Messages 0 (flick a zone) and 1 (flick a given actor).
typedef struct {
    uint8_t kind, pad1[3]; // 0: an enemy hit, 1: a player hit
    Rect area;             // +4
    Hit hit;               // +20
    void *sender;          // +48
} Strike;

// Placing an enemy in the map data.
typedef struct {
    uint8_t unknown0[8];
    int32_t kind;     // +8
    Point16 position; // +12
    int32_t sheet;    // +16
    uintptr_t finish; // +20
    uint32_t path[2]; // +24
} Placement;

typedef struct {
    uintptr_t methods;
    int32_t wait; // +4: images before you can hit again
} HeadAction;

typedef struct {
    uintptr_t methods;
    uint8_t path[12]; // +4: last 12 steps requested
    int32_t index;    // +16
    int32_t wait;     // +20
} RingAction;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define ORDER_GIVEN 128
#define SAFE_TIME 15
#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define PASS_CELLS(a, on) METHOD(SetNumber, a, 72)(a, on) // his own cells no longer bother him
#define FITS_AT(a, place) METHOD(int (*)(void *, const Point *), a, 84)(a, place)
#define STATE_WALK 1
#define ACTORS ((uint8_t *)RAM_actors)
#define PLAYER (*(Player **)RAM_player)
#define FIND_SHEET(n) CALL(const Sheet *(*)(int), ROM_actor_sheet)(n)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define HIT_BOX(out, a) CALL(void (*)(Rect *, const Actor *), ROM_hit_box)(out, a)
#define CHANGE_SHEET(a, s) CALL(void (*)(Actor *, const Sheet *), ROM_change_sheet)(a, s)
#define SET_DEFINITION(a, n) CALL(void (*)(Actor *, int), ROM_set_definition)(a, n)
#define REMOVE_FROM_MAP(a) CALL(void (*)(Actor *), ROM_remove_from_map)(a)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define TOUCH_ATTACK ((const Attack *)DATA_touch_attack)
#define RINGS 5
#define RING_KIND 143
#define HEAD_KIND 142
#define HEAD_SHEET 296
#define TAIL_SHEET 298
#define DEFINITION(n) (DATA_definitions + 28 * (n))
#define TOUCH_WAIT 20
#define HEAD_STEPS ((const Point *)DATA_head_steps) // one pixel per direction
#define RING_STEPS ((const Point *)DATA_ring_steps) // the same
ALWAYS Point add(Point p, const Point *offset) { return (Point){p.x + offset->x, p.y + offset->y}; }

ALWAYS void move_to(Actor *a, const Point *p) {
    a->x = p->x;
    a->y = p->y;
}

// Smuggling to the player alone by the body of an enemy; true if the player received it.
static int touch_player(Actor *a) {
    Strike m;
    m.hit.source = a;
    m.hit.direction = a->direction;
    m.hit.attack = TOUCH_ATTACK;
    m.sender = a;
    m.hit.scale = 1024;
    m.kind = 0;
    HIT_BOX(&m.area, a);
    return METHOD(int (*)(void *, int, const Strike *), PLAYER, 36)(PLAYER, 1, &m);
}

ALWAYS void recover(Actor *a) {
    if (a->safe_time)
        a->safe_time--;
    else
        a->vulnerable = 1;
}

ALWAYS void touch_or_wait(Actor *a, int32_t *wait) {
    if (*wait)
        --*wait;
    else if (touch_player(a))
        *wait = TOUCH_WAIT;
}

// 0802CBD4
void begin_rings(void *action, Actor *a) {
    (void)action;
    Placement place;
    COPY(&place, (const void *)DATA_in_begin_rings, sizeof place);
    place.position = (Point16){a->x >> 8, a->y >> 8};
    a->leader = 0;
    Actor *previous = a;
    for (int i = 0; i < RINGS; i++) {
        place.position.y -= 12;
        Actor *ring = CALL(Actor * (*)(Enemy *, const Placement *, uintptr_t, int),
                           ROM_create_enemy)(0, &place, DEFINITION(RING_KIND), -1);
        ADD_ACTOR(ring);
        previous->followers = ring;
        ring->leader = previous;
        previous = ring;
    }
    previous->followers = 0;
}

// 0802CCFE
Object *create_rings_action(void) {
    Object *k = ALLOCATE(sizeof *k);
    if (k)
        k->methods = TABLE_RingsAction;
    return k;
}

// 0802D328
int receive_ring_hit(const Rule *r, Actor *a) {
    (void)r;
    if (!a->leader) {
        a->direction ^= 1;
        for (Actor *e = a; e; e = e->followers) {
            e->vulnerable = 0;
            e->safe_time = SAFE_TIME;
        }
        return 1;
    }
    Actor *head = a;
    do
        head = head->leader;
    while (head->leader);
    for (Actor *e = head; e; e = e->followers) {
        e->vulnerable = 0;
        a->safe_time = SAFE_TIME;
    }
    a->leader->followers = 0;
    a->leader = 0;
    CHANGE_SHEET(a, FIND_SHEET(HEAD_SHEET));
    SET_DEFINITION(a, HEAD_KIND);
    CHANGE_STATE(a, STATE_WALK);
    return 1;
}

// 0802D4B0
int tick_ring_head(HeadAction *k, Actor *a) {
    if (a->followers)
        a->followers->order = 0;
    recover(a);
    Enemy *e = (Enemy *)a;
    if (e->removed) {
        e->removed = 0;
        if (!FITS_AT(a, (const Point *)&a->x)) {
            e->removed = 1;
            return 0;
        }
    }
    CHANGE_SHEET(a, FIND_SHEET(HEAD_SHEET));
    PASS_CELLS(a, 1);
    int direction = a->direction;
    if (RANDOM_BELOW(200) == 0) {
        direction ^= 2;
        if (RANDOM_BELOW(2) == 0)
            direction ^= 1;
    }
    for (int i = 0; i < 4; i++) {
        Point p = add((Point){a->x, a->y}, &HEAD_STEPS[direction]);
        if (FITS_AT(a, &p)) {
            move_to(a, &p);
            a->direction = direction;
            if (a->followers)
                a->followers->order = a->direction | ORDER_GIVEN;
            PASS_CELLS(a, 0);
            touch_or_wait(a, &k->wait);
            return 0;
        }
        direction = (direction + 1) & 3;
    }
    if (a->followers)
        a->followers->order = 0;
    return 0;
}

// 0802D62C
HeadAction *create_ring_head(void) {
    HeadAction *k = ALLOCATE(sizeof *k);
    if (k)
        k->methods = TABLE_RingHeadAction;
    return k;
}

// 0802D650
int tick_ring(RingAction *k, Actor *a) {
    recover(a);
    if (!a->followers) {
        CHANGE_SHEET(a, FIND_SHEET(TAIL_SHEET));
        CHANGE_STATE(a, STATE_WALK);
    }
    int order = a->order;
    if (!order)
        return 0;
    a->direction = k->path[k->index];
    k->path[k->index] = order & ~ORDER_GIVEN;
    a->order = 0;
    if (++k->index == 12)
        k->index = 0;
    PASS_CELLS(a, 1);
    const Point *step = &RING_STEPS[a->direction];
    a->x += step->x;
    a->y += step->y;
    PASS_CELLS(a, 0);
    if (a->followers)
        a->followers->order = a->direction | ORDER_GIVEN;
    touch_or_wait(a, &k->wait);
    return 0;
}

// 0802D76C
RingAction *create_ring(const Rule *r, Actor *a) {
    (void)r;
    RingAction *k = ALLOCATE(sizeof *k);
    if (!k)
        return 0;
    k->methods = TABLE_RingAction;
    REMOVE_FROM_MAP(a);
    return k;
}
