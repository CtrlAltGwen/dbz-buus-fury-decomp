// Walks at random.
#include "../addresses.h"
#include <stdint.h>

typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int32_t left, top, right, bottom;
} Rect;

typedef struct Actor {
    uintptr_t methods;
    uint8_t unknown4[12];
    uint8_t direction; // +16: 0 low, 1 high, 2 left, 3 right
    uint8_t unknown17[399];
    Point at; // +416: in 1/256 of pixel
} Actor;

typedef struct {
    uintptr_t methods;
    int32_t left;
} Countdown;

// Random walk. Additional methods: +16 journeys allowed, +20 arrival, +24 walking, +28 at rest.
typedef struct {
    uintptr_t methods;
    uint8_t direction, distance; // +4, +5: length of the journey in pixels
    int32_t left, steps;         // +8: not remaining, +12: not by route
    uint32_t chance;             // +16: on 65536, in each image
    int32_t speed;               // +20
    Point step, end;             // +24, +32: arrival in pixels
    Rect from, ahead;            // +40: right-of-way at departure, +56: at arrival
} Wander;

typedef struct {
    Wander base;
    Rect limit;
} BoundWander; // +72
typedef struct {
    uintptr_t create;
    int32_t speed;
    uint16_t limit[4];
} WanderRule;

typedef struct {
    uint8_t unknown0[24];
    Rect view;    // +24
    Point camera; // +40
    uint8_t unknown48[96];
    int32_t flight; // +144
    uint8_t unknown148[20];
    uint32_t *grids[3]; // +168: free cells
} Display;

#define INLINE static inline __attribute__((always_inline))
#define TWIN __attribute__((noipa)) // same body as another function: CCG must not assemble them
#define FN(type, address) ((type)((address) | 1))
#define PLAYER (*(Actor **)RAM_player)
#define DISPLAY ((Display *)RAM_display)
#define DEFAULT_BEHAVIOR ((void *)RAM_default_behavior)
#define ALLOCATE FN(void *(*)(uint32_t), ROM_allocate_block)
#define RANDOM_TEST FN(int (*)(uint32_t), ROM_random_test)
#define RANDOM_BELOW FN(int (*)(int), ROM_random_below)
#define INIT_WANDER FN(Wander *(*)(Wander *, int32_t), ROM_init_wander)
#define CREATE_BOUND_WANDER                                                                        \
    FN(BoundWander *(*)(BoundWander *, const WanderRule *), ROM_create_bound_wander)
#define TILES_CLEAR FN(int (*)(const Rect *, const uint32_t *), ROM_tiles_clear)
#define FILL_CELLS FN(void (*)(const Rect *, uint32_t *, int), ROM_fill_cells)
#define ACTOR_BOUNDS FN(void (*)(Rect *, const Actor *), ROM_actor_bounds)

// The methods are arranged in offsets relative to the beginning of their table.
INLINE uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const int32_t *)(table + offset);
}

INLINE int overlap(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

INLINE void enter_state(Actor *a, int state) { ((void (*)(Actor *, int))method(a, 40))(a, state); }

INLINE void need_state(Actor *a, int state) {
    if (!((int (*)(Actor *, int))method(a, 52))(a, state))
        enter_state(a, state);
}

// Each actor knows how to book and test boxes in the grids that concern him; 1 = free.
INLINE void mark_cells(Actor *a, const Rect *r, int free) {
    ((void (*)(Actor *, const Rect *, int))method(a, 76))(a, r, free);
}

INLINE int cells_free(Actor *a, const Rect *r) {
    return ((int (*)(Actor *, const Rect *))method(a, 80))(a, r);
}
INLINE void mark_own_cells(Actor *a, int free) { ((void (*)(Actor *, int))method(a, 72))(a, free); }

INLINE int wander_event(Wander *w, unsigned offset, Actor *a) {
    return ((int (*)(Wander *, Actor *))method(w, offset))(w, a);
}

INLINE int inside_limit(const BoundWander *w) {
    const Rect *r = &w->base.ahead;
    return w->limit.left <= r->left && w->limit.top <= r->top && w->limit.right >= r->right &&
           w->limit.bottom >= r->bottom;
}

INLINE void fill_both(const Rect *r, int free) {
    Display *d = DISPLAY;
    FILL_CELLS(r, d->grids[0], free);
    FILL_CELLS(r, d->grids[2], free);
}

INLINE BoundWander *make_bound_wander(BoundWander *w, const WanderRule *rule, uintptr_t methods) {
    if (!w && !(w = ALLOCATE(sizeof *w)))
        return w;
    INIT_WANDER(&w->base, rule->speed);
    w->base.methods = methods;
    w->limit = (Rect){rule->limit[0], rule->limit[1], rule->limit[2], rule->limit[3]};
    return w;
}

INLINE int take_own_cells(const Wander *w, Actor *a) {
    mark_cells(a, &w->from, 1);
    int free = cells_free(a, &w->ahead);
    mark_cells(a, free ? &w->ahead : &w->from, 0);
    return free;
}

INLINE Wander *start_free_wander(const WanderRule *rule, Actor *a, uintptr_t methods) {
    enter_state(a, 0);
    Wander *w = ALLOCATE(sizeof *w);
    if (!w)
        return w;
    INIT_WANDER(w, rule->speed);
    w->methods = methods;
    return w;
}

// 0800A2A8
int tick_wander(Wander *w, Actor *a) {
    if (!w->left) {
        if (!RANDOM_TEST(w->chance))
            return 0;
        ACTOR_BOUNDS(&w->from, a);
        int direction = RANDOM_BELOW(5);
        if (direction < 4)
            a->direction = direction; // Once in five, straight ahead
        int dx = 0, dy = 0;
        w->end.x = a->at.x >> 8;
        w->end.y = a->at.y >> 8;
        switch (a->direction) {
        case 0:
            w->step = (Point){0, w->speed};
            dy = w->distance;
            break;
        case 1:
            w->step = (Point){0, -w->speed};
            dy = -w->distance;
            break;
        case 2:
            w->step = (Point){-w->speed, 0};
            dx = -w->distance;
            break;
        case 3:
            w->step = (Point){w->speed, 0};
            dx = w->distance;
            break;
        }
        w->end.x += dx;
        w->end.y += dy;
        w->ahead =
            (Rect){w->from.left + dx, w->from.top + dy, w->from.right + dx, w->from.bottom + dy};
        if (wander_event(w, 16, a)) {
            w->left = w->steps;
            w->direction = a->direction;
            wander_event(w, 24, a);
        }
        if (!w->left)
            return 0;
    }
    a->at.x += w->step.x;
    a->at.y += w->step.y;
    a->direction = w->direction;
    if (--w->left) {
        wander_event(w, 24, a);
    } else {
        a->at.x = w->end.x << 8;
        a->at.y = w->end.y << 8;
        wander_event(w, 20, a);
        wander_event(w, 28, a);
    }
    return 0;
}

// 0800A446
void wander_walk(const Wander *w, Actor *a) {
    (void)w;
    need_state(a, 1);
}

void wander_rest(const Wander *w, Actor *a) {
    (void)w;
    need_state(a, 0);
}

// 0800A492
int wander_free(const Wander *w) { return TILES_CLEAR(&w->ahead, DISPLAY->grids[0]); }

// 0800A4F0
int bound_wander_free(const BoundWander *w) {
    return inside_limit(w) ? TILES_CLEAR(&w->base.ahead, DISPLAY->grids[0]) : 0;
}

// 0800A526
int wander_take(const Wander *w) {
    if (PLAYER) {
        Rect player;
        ACTOR_BOUNDS(&player, PLAYER);
        if (overlap(&player, &w->ahead))
            return 0;
    }
    fill_both(&w->from, 1);
    int free = TILES_CLEAR(&w->ahead, DISPLAY->grids[0]);
    fill_both(free ? &w->ahead : &w->from, 0);
    return free;
}

// 0800A5A8
void wander_settle(const Wander *w, const Actor *a) {
    Rect own;
    fill_both(&w->ahead, 1);
    ACTOR_BOUNDS(&own, a);
    fill_both(&own, 0);
}

// 0800A5EE
BoundWander *create_shy_bound_wander(BoundWander *w, const WanderRule *rule) {
    return make_bound_wander(w, rule, TABLE_ShyBoundWander);
}

// 0800A624
int bound_wander_take(const BoundWander *w) { return inside_limit(w) ? wander_take(&w->base) : 0; }

// 0800A64A
int own_wander_take(const Wander *w, Actor *a) { return take_own_cells(w, a); }

// 0800A692
void own_wander_settle(const Wander *w, Actor *a) {
    mark_cells(a, &w->ahead, 1);
    mark_own_cells(a, 0);
}

// 0800A6B8
BoundWander *create_own_bound_wander(BoundWander *w, const WanderRule *rule) {
    return make_bound_wander(w, rule, TABLE_OwnBoundWander);
}

// 0800A6EE
int own_bound_wander_take(const BoundWander *w, Actor *a) {
    return inside_limit(w) ? take_own_cells(&w->base, a) : 0;
}

// 0800A75A
Wander *start_shy_wander(const WanderRule *rule, Actor *a) {
    return start_free_wander(rule, a, TABLE_ShyWander);
}

Wander *start_wander(const WanderRule *rule, Actor *a) {
    return start_free_wander(rule, a, TABLE_Wander);
}

Wander *start_own_wander(const WanderRule *rule, Actor *a) {
    return start_free_wander(rule, a, TABLE_OwnWander);
}

// 0800A810
BoundWander *start_bound_wander(const WanderRule *rule, Actor *a) {
    enter_state(a, 0);
    return CREATE_BOUND_WANDER(0, rule);
}

TWIN BoundWander *start_bound_wander_copy(const WanderRule *rule, Actor *a) {
    enter_state(a, 0);
    return CREATE_BOUND_WANDER(0, rule);
}

// 0800A888
int turn_toward_player(Countdown *c, Actor *a) {
    if (PLAYER) {
        int dx = PLAYER->at.x - a->at.x, dy = PLAYER->at.y - a->at.y;
        int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        if (ax >= ay)
            a->direction = dx > 0 ? 3 : 2;
        else
            a->direction = dy > 0 ? 0 : 1;
    }
    return --c->left < 0;
}

// 0800A9B0
void *get_default_behavior(void) { return DEFAULT_BEHAVIOR; }

TWIN int refuse_hit(void) { return 0; }

int receive_own_hit(const void *rule, Actor *a, void *hit) {
    (void)rule;
    return ((int (*)(Actor *, int, void *))method(a, 116))(a, 1, hit);
}
