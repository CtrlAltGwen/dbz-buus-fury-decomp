// Vampires: walking, bite and shape change.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Hit Hit;
typedef struct Rule Rule;

typedef struct {
    void *first;
    Actor *actor;
} Commands; // command sequence and its actor
typedef struct {
    int32_t x, y;
} Point;

typedef struct {
    int32_t count; // +00: number of images
} Animation;

typedef struct {
    uint8_t unknown0[84];
    const Animation *animations[20]; // +54
} Sheet;

struct Actor {
    uintptr_t methods; // +0
    int32_t depth;     // +4
    uint8_t flags;     // +8: bits 4 and 5 = priority
    uint8_t unknown9[3];
    uint16_t tile;       // +12
    uint16_t tile_bytes; // +14
    uint8_t direction;   // +16
    uint8_t frame;       // +17
    uint16_t timer;      // +18: images passed in the state
    void *state;         // +20
    void *motion;        // +24
    uint8_t unknown28[52];
    const Animation *animation; // +80
    uint8_t unknown84[4];
    const Sheet *sheet; // +88: chart
    uint8_t unknown92[280];
    int16_t offset_x; // +372: image shift
    int16_t offset_y; // +374: image shift
    uint8_t unknown376[20];
    union {
        Commands commands;          // +396
        uint8_t commands_bytes8[8]; // +396
    };
    uint8_t unknown404[12];
    Point place;             // +416: in 1/256 of pixel
    int32_t height;          // +424: flight view; heading: one turn = 256 × 1024
    int32_t heading;         // +428: flight view; heading: one turn = 256 × 1024
    uint16_t strength;       // +432
    uint16_t power;          // +434
    uint16_t defense;        // +436
    uint16_t energy_defense; // +438
    uint8_t unknown440[20];
    int32_t vulnerable; // +460
    uint8_t unknown464[56];
    Point home; // +520: where the enemy was before disappearing
    uint8_t unknown528[4];
    union {
        int32_t context[4];   // +532: variables specific to the game's programs
        int32_t variables[1]; // +532: context for its programmes
    };
};
_Static_assert(sizeof(Actor) == 548, "Actor");

typedef struct {
    uint8_t energy, type;
} Attack; // +0: 0 physical stroke, 1 energy

struct Hit {
    uint8_t direction; // +0
    uint8_t unknown1[3];
    int32_t scale;        // +4: out of 1024
    const Attack *attack; // +8
    const Actor *source;  // +12
    int32_t critical;     // +16
    uint32_t raw;         // +20
    int32_t damage;       // +24: in 1/1024 of life point
};
_Static_assert(sizeof(Hit) == 28, "Hit");

typedef void (*SetNumber)(void *, int);

typedef struct {
    uint8_t unknown0[22];
    int16_t hp, max_hp; // +16
    uint8_t unknown1a[78];
} Member;

typedef struct {
    Actor actor;
    uint8_t unknown224[0x68];
    int32_t health;                 // +28C: life points × 1024
    uint8_t hit_direction, removed; // +290: direction of last shot; removed from map
    uint8_t pad292[2];
    int32_t last_critical, last_type3; // +294
} Enemy;

typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;
typedef struct {
    uintptr_t methods;
} State;

// Bite: The vampire stands against the player and takes life until he fights.
typedef struct {
    uintptr_t methods; // 0804AB04
    int32_t last;      // +4: last key pressed; written to the first one only
    int32_t struggles; // +8: keys pressed within ten images of deviation
} BiteAction;

typedef int (*AskNumber)(void *, int);
typedef struct {
    int32_t left, top, right, bottom;
} Rect;

struct Rule {
    void *(*create)(const Rule *, Actor *);
    int (*receive)(const Rule *, Actor *, const Hit *);
    void (*finish)(const Rule *, Actor *, const Hit *);
    union {
        int32_t value;
        const Rule *child;
    }; // +0C: according to the rule
};

typedef struct {
    uintptr_t methods;
    int32_t speed;
} ApproachAction; // 0804B6A8
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define KEY_ANY 243 // A, B and arrows
#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define WOUND(a, hit) METHOD(void (*)(void *, const Hit *), a, 92)(a, hit)
#define HEAL(a, amount) METHOD(void (*)(void *, const int32_t *), a, 96)(a, amount)
#define MEMBER_OF(a) METHOD(const Member *(*)(void *), a, 128)(a)
#define STATE_IDLE 0
#define STATE_HURT 9
enum {
    ANIMATION_BEAM = 3,
    ANIMATION_LOB = 4,
    ANIMATION_BITTEN = 9,
    ANIMATION_BITE = 18,
    ANIMATION_LOBBING = 19
};
#define PLAYER (*(Actor **)RAM_player)
#define KEYS ((const volatile Keys *)RAM_input)
#define CLOCK (*(const volatile int32_t *)RAM_clock)
#define IDLE_STATE ((void *)RAM_idle_001b00) // common state where the actor does nothing
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_ACTOR_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define CHANGE_SHEET(a, sheet) CALL(void (*)(Actor *, const void *), ROM_change_sheet)(a, sheet)
#define FIND_SHEET(n) CALL(const uint8_t *(*)(int), ROM_actor_sheet)(n)
#define REMOVE_FROM_MAP(e) CALL(void (*)(Actor *), ROM_remove_from_map)(e)
#define RETURN_TO_MAP(e) CALL(int (*)(Actor *), ROM_return_to_map)(e)

enum {
    SHEET_NOSFERATU = 202,
    SHEET_NOSFERATU_AWAY,
    SHEET_VAMPIRE = 274,
    SHEET_VAMPIRE_AWAY = 276,
    SHEET_VLAD = 288,
    SHEET_VLAD_AWAY,
};

enum { DOWN, UP, LEFT, RIGHT }; // directions; ^ 1 gives the opposite
#define IN_STATE(a, n) METHOD(AskNumber, a, 52)(a, n)
#define PASS_CELLS(a, on) METHOD(SetNumber, a, 72)(a, on) // his own cells no longer bother him
#define FITS_AT(a, p) METHOD(int (*)(void *, const Point *), a, 84)(a, p)
#define STATE_WALK 1
#define TARGET (*(Actor **)RAM_target) // Character targeted by enemies
#define DIVIDE(by, value) CALL(int (*)(int, int), ROM_divide)(by, value)
#define ACTOR_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds)(out, a)

ALWAYS int swap_sheet(Actor *a, int from, int to) {
    const void *sheet = a->sheet;
    if (sheet != FIND_SHEET(from))
        return 0;
    CHANGE_SHEET(a, FIND_SHEET(to));
    return 1;
}

ALWAYS int distance(int v) { return v < 0 ? -v : v; }

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

ALWAYS Point ground_centre(const Actor *a) {
    Rect r;
    ACTOR_BOUNDS(&r, a);
    return centre(&r);
}

// Difference between the ground-level environments, in pixels: from `a` to `to`.
ALWAYS Point gap_to(const Actor *to, const Actor *a) {
    Point goal = ground_centre(to), own = ground_centre(a);
    return (Point){goal.x - own.x, goal.y - own.y};
}

ALWAYS int try_place(Actor *a, int x, int y) {
    Point p = {x, y};
    if (!FITS_AT(a, &p))
        return 0;
    a->place = p;
    return 1;
}

// 08033908
void leave_vampire_return(void *action, Actor *a) {
    (void)action;
    if (!swap_sheet(a, SHEET_VAMPIRE_AWAY, SHEET_VAMPIRE) &&
        !swap_sheet(a, SHEET_NOSFERATU_AWAY, SHEET_NOSFERATU))
        swap_sheet(a, SHEET_VLAD_AWAY, SHEET_VLAD);
    RETURN_TO_MAP(a);
}

// 0803396E.
void *shared_vampire_return(void) { return (void *)RAM_vampire_return_action; }

// 08033978
void enter_bite_state(State *s, Actor *a) {
    (void)s;
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
}

// 08033984
void tick_bite_state(State *s, Actor *a) {
    (void)s;
    if (++a->timer >= 32)
        a->timer = 16;
    a->frame = a->timer >> 3;
}

// 0803399E
void enter_bite(BiteAction *k, Actor *a) {
    k->struggles = 0;
    Actor *p = PLAYER;
    SET_ANIMATION(p, ANIMATION_BITTEN);
    p->frame = 0;
    p->direction = a->direction ^ 1;
    SET_ACTOR_STATE(p, IDLE_STATE);
    const Point *step = &((const Point *)DATA_in_enter_bite)[a->direction]; // 16 pixels
    a->place = (Point){p->place.x - step->x, p->place.y - step->y};
    State *s = ALLOCATE(sizeof *s);
    if (s)
        s->methods = TABLE_BiteState;
    SET_ANIMATION(a, ANIMATION_BITE);
    SET_ACTOR_STATE(a, s);
}

// 08033A2A
int tick_bite(BiteAction *k, Actor *a) {
    Actor *p = PLAYER;
    if (!p)
        return 1;
    if (MEMBER_OF(p)->hp <= 0)
        return 1;
    if (p->state != IDLE_STATE)
        return 1;
    if (KEYS->pressed & KEY_ANY) {
        k->last = CLOCK;
        if (++k->struggles > 8) {
            CHANGE_STATE(PLAYER, STATE_IDLE);
            return 1;
        }
    } else if (CLOCK - k->last > 10) {
        k->struggles = 0;
    }
    if (!(CLOCK & 15)) {
        Hit hit; // other fields not filled
        hit.critical = 0;
        hit.damage = a->power << 10;
        WOUND(p, &hit);
        HEAL(a, &hit.damage);
    }
    return MEMBER_OF(p)->hp <= 0;
}

// 08033AF6
void leave_bite(BiteAction *k, Enemy *e) {
    (void)k;
    e->last_critical = 0;
    e->hit_direction = e->actor.direction ^ 1;
    CHANGE_STATE(e, STATE_HURT);
}

// 08033B20.
void *create_bite(void) {
    BiteAction *k = ALLOCATE(sizeof *k);
    if (k)
        k->methods = TABLE_BiteAction;
    return k;
}

// 08033B4C
void leave_vampire_vanish(void *action, Actor *a) {
    (void)action;
    if (!swap_sheet(a, SHEET_VAMPIRE, SHEET_VAMPIRE_AWAY) &&
        !swap_sheet(a, SHEET_NOSFERATU, SHEET_NOSFERATU_AWAY))
        swap_sheet(a, SHEET_VLAD, SHEET_VLAD_AWAY);
    REMOVE_FROM_MAP(a);
}

// 08033BB2.
void *shared_vampire_vanish(void) { return (void *)RAM_vampire_vanish_action; }

// 08033BBC
void *shared_guarded_animation(void) { return (void *)RAM_guarded_animation_action; }

// 08034ED8
int tick_approach(const ApproachAction *k, Actor *a) {
    if (!TARGET)
        return 0;
    Point d = gap_to(TARGET, a);
    int longest;
    if (distance(d.x) > distance(d.y)) {
        longest = distance(d.x);
        a->direction = d.x > 0 ? RIGHT : LEFT;
    } else {
        longest = distance(d.y);
        a->direction = d.y > 0 ? DOWN : UP;
    }
    if (longest < 8)
        return 0;
    if (!IN_STATE(a, STATE_WALK))
        CHANGE_STATE(a, STATE_WALK);
    PASS_CELLS(a, 1);
    int x = (d.x << 8) * k->speed >> 8, y = (d.y << 8) * k->speed >> 8;
    x = DIVIDE(longest << 8, x << 8);
    y = DIVIDE(longest << 8, y << 8);
    int blocked = !try_place(a, a->place.x + x, a->place.y + y);
    PASS_CELLS(a, 0);
    return blocked;
}

// 08035050.
void *create_approach(const Rule *rule) {
    int speed = rule->value;
    ApproachAction *k = ALLOCATE(sizeof *k);
    if (k)
        *k = (ApproachAction){TABLE_ApproachAction, speed};
    return k;
}
