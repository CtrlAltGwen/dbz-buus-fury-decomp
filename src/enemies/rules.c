// Rules and actions of enemies: common base, follow-ups and groups.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct ActorA ActorA;
typedef struct Command Command;
typedef struct Rule Rule;
typedef struct RuleB RuleB;

struct Command {
    uintptr_t methods; // +0 destroy, +4 start, +8 move, +12 finish?, +16 can stay the last?
    Command *next;     // +4
};

// A sequence of commands of an object: the first, then the object itself.
typedef struct {
    Command *first;
    void *owner; // +4
} Commands;

typedef struct {
    int32_t count;
} Animation;

struct Actor {
    uintptr_t methods; // +0
    int32_t depth;     // +4
    uint8_t flags;     // +8
    uint8_t unknown9[3];
    uint16_t tile;       // +12
    uint16_t tile_bytes; // +14
    uint8_t direction;   // +16: 0 low, 1 high, 2 left, 3 right
    uint8_t frame;       // +17: 0 low, 1 high, 2 left, 3 right
    uint16_t timer;      // +18
    void *state;         // +20
    void *motion;        // +24
    uint8_t unknown28[52];
    const Animation *animation; // +80
    uint8_t unknown84[312];
    Commands commands; // +396
    uint8_t unknown404[12];
    int32_t x256; // +416: 1/256 of pixel
    int32_t y256; // +420: 1/256 of pixel
    int32_t z;    // +424: 1/256 of pixel
    uint8_t unknown428[28];
    int32_t guarding;   // +456
    int32_t vulnerable; // +460
    uint8_t side;       // +464: copied in the genre of the shots sent
    uint8_t unknown465[31];
    Actor *followers; // +496
    uint8_t unknown500[28];
    int32_t guard_start; // +528: clock at the beginning of the guard
    uint8_t unknown532[16];
};
_Static_assert(sizeof(Actor) == 548, "Actor");

typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;
typedef void (*Void1)(void *);
typedef void (*Void2)(void *, void *);
typedef int (*Int2)(void *, void *);
typedef void (*SetNumber)(void *, int);
typedef int (*AskNumber)(void *, int);
typedef struct {
    uintptr_t methods;
} Object;

typedef struct {
    Actor actor;
    uint8_t unknown224[0x6C];
    uint8_t hit_direction, removed, pad292[2]; // +290: direction of last hit received
    int32_t last_critical, last_type3;         // +294
} Enemy;

typedef struct {
    uint8_t energy, type; // +0: 0 physical stroke, 1 energy
} Attack;

typedef struct {
    uint8_t direction, pad1[3];
    int32_t scale;        // +4: out of 1024
    const Attack *attack; // +8
    void *source;         // +12
    int32_t critical;     // +16
    uint32_t raw;
    int32_t damage; // +24
} Hit;

// Message 0: A hit on a map area.
typedef struct {
    uint8_t kind, pad1[3];
    Rect area;    // +4
    Hit hit;      // +20
    void *sender; // +48
} Strike;

struct Rule {
    void *(*create)(const Rule *, Actor *);
    int (*receive)(const Rule *, Actor *, const Hit *);
    void (*finish)(const Rule *, Actor *, const Hit *);
    int32_t value;          // +12: value, probability or number of girls' rules
    const Rule *children[]; // +16
};

typedef struct {
    uintptr_t methods;
    int32_t value;
} Action;
typedef struct {
    uintptr_t methods;
    void *child;
    int32_t running, chance;
} ChanceAction;

// Back off after a blow.
typedef struct {
    uintptr_t methods;
    int32_t step[2];  // +4: x, y in 1/256 of pixel per image
    int32_t strength; // +12
    int32_t left;     // +16
} Recoil;

typedef struct {
    uintptr_t methods;
    int32_t index, count;
    Object *items[];
} Sequence;
typedef struct {
    uintptr_t methods;
    int32_t count;
    Object *items[];
} Group;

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

typedef void (*Void2B)(void *, uintptr_t);
typedef int (*Int2B)(void *, uintptr_t);

struct RuleB {
    void *(*create)(const RuleB *, ActorA *);
    int (*receive)(const RuleB *, ActorA *, void *hit);
    void (*visit)(const RuleB *, ActorA *);
    uint32_t argument;       // +12: value, or number of girls rules
    const RuleB *children[]; // +16
};

typedef struct {
    uintptr_t methods;
    int32_t index, count;
    Object *items[];
} SequenceAction;
typedef struct {
    uintptr_t methods;
    int32_t count;
    Object *items[];
} GroupAction;
#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define IN_STATE(a, n) METHOD(AskNumber, a, 52)(a, n)
#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define PASS_CELLS(a, on) METHOD(SetNumber, a, 72)(a, on) // his own cells no longer bother him
#define FILL_CELLS(a, area, on) METHOD(void (*)(void *, const Rect *, int), a, 76)(a, area, on)
#define FITS_RECT(a, area) METHOD(int (*)(void *, const Rect *), a, 80)(a, area)
#define FITS_AT(a, place) METHOD(int (*)(void *, const Point *), a, 84)(a, place)
#define STATE_IDLE 0
#define STATE_GUARD 7
#define STATE_HURT 9
#define ACTORS ((uint8_t *)RAM_actors)
#define TARGET (*(Actor **)RAM_target) // Character targeted by enemies
#define CLOCK (*(const volatile int32_t *)RAM_clock)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define LARGEST_FREE() CALL(int (*)(const void *), ROM_largest_free_tiles)(ACTORS)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define REMOVE_ACTOR(o) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, o)
#define BROADCAST(kind, m) CALL(int (*)(void *, int, void *), ROM_broadcast_event)(ACTORS, kind, m)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define DIVIDE(by, value) CALL(int (*)(int, int), ROM_divide)(by, value)
#define ACTOR_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds)(out, a)
#define IMAGE_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_image_bounds)(out, a)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_ACTOR_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define REPLACE_BEHAVIOR(a, n) METHOD(SetNumber, a, 104)(a, n)
#define PUSH_BEHAVIOR(a, n) METHOD(SetNumber, a, 108)(a, n)
#define POP_BEHAVIOR(a) METHOD(Void1, a, 112)(a)
#define BACKING ((void *)RAM_backing)
#define CALL_B(type, address) ((type)(address))
#define FREE (ROM_free_block | 1)
#define ALLOC (ROM_allocate_block | 1)

static inline __attribute__((always_inline)) Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

static inline __attribute__((always_inline)) Action *new_action(uintptr_t methods, int32_t value) {
    Action *action = ALLOCATE(sizeof *action);
    if (action) {
        action->methods = methods;
        action->value = value;
    }
    return action;
}

static int absolute(int x) { return x < 0 ? -x : x; }

static int part_of(int delta, int speed, int distance) {
    return DIVIDE(distance << 8, delta * 256 * speed >> 8 << 8);
}

static int try_place(Actor *a, int x, int y) {
    Point p = {x, y};
    if (!FITS_AT(a, &p))
        return 0;
    a->x256 = p.x;
    a->y256 = p.y;
    return 1;
}

static Group *make_group(const Rule *r, Actor *a, uintptr_t methods) {
    Group *g = ALLOCATE(4 * r->value + 12);
    if (g) {
        CALL(Group * (*)(Group *, const Rule *, Actor *), ROM_init_group)(g, r, a);
        g->methods = methods;
    }
    return g;
}

// The methods are arranged in offsets relative to the beginning of their table.
static inline uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const int32_t *)(table + offset);
}

static inline void notify(void *object, ActorA *a, unsigned offset) {
    CALL_B(Void2B, method(object, offset))(object, (uintptr_t)a);
}

static inline int advance(void *object, ActorA *a) {
    return CALL_B(Int2B, method(object, 4))(object, (uintptr_t)a);
}

static inline void *alloc(unsigned bytes) { return CALL_B(void *(*)(unsigned), ALLOC)(bytes); }
static inline void destroy(void *object) { CALL_B(Void1, method(object, 12))(object); }

// 080187A4
int receive_damage(const Rule *r, Enemy *e, const Hit *hit) {
    (void)r;
    if (!hit->scale)
        return 0;
    e->hit_direction = hit->direction;
    return METHOD(Int2, e, 88)(e, (void *)hit) ? 2 : 1;
}

// 080187D4
void enter_enemy_guard(void *action, Actor *a) {
    (void)action;
    CHANGE_STATE(a, STATE_GUARD);
    a->guarding = 1;
}

// 080187F0
int tick_enemy_guard(void *action, Actor *a) {
    (void)action;
    if (!IN_STATE(a, STATE_GUARD)) {
        CHANGE_STATE(a, STATE_GUARD);
        a->guarding = 1;
    }
    return 1;
}

// 08018820
void leave_enemy_guard(void *action, Actor *a) {
    (void)action;
    a->guarding = 0;
    a->guard_start = CLOCK;
}

// 08018836
void *shared_guard(void) { return (void *)RAM_enemy_guard_action; }

// 0801883A
int receive_guard(const Rule *r, Actor *a) {
    (void)r;
    CHANGE_STATE(a, STATE_GUARD);
    a->guarding = 1;
    return 1;
}

// 08018860
int tick_push_behavior(const Action *action, Actor *a) {
    PUSH_BEHAVIOR(a, action->value);
    return 0;
}

// 08018876
Action *create_push_behavior(const Rule *r) {
    return new_action(TABLE_PushBehaviorAction, r->value);
}

// 0801888C
int receive_push_behavior(const Rule *r, Actor *a) {
    PUSH_BEHAVIOR(a, r->value);
    return 1;
}

// 080188A8
ChanceAction *create_chance(const Rule *r, Actor *a) {
    int32_t chance = r->value;
    void *child = r->children[0]->create(r->children[0], a);
    ChanceAction *action = ALLOCATE(sizeof *action);
    if (action) {
        action->methods = TABLE_ChanceCondition;
        action->child = child;
        action->chance = chance;
    }
    return action;
}

// 080188F4
int tick_replace_behavior(const Action *action, Actor *a) {
    REPLACE_BEHAVIOR(a, action->value);
    return 1;
}

// 0801890A
Action *create_replace_behavior(const Rule *r) {
    return new_action(TABLE_ReplaceBehaviorAction, r->value);
}

// 08018920
int receive_replace_behavior(const Rule *r, Actor *a) {
    REPLACE_BEHAVIOR(a, r->value);
    return 1;
}

void finish_replace_behavior(const Rule *r, Actor *a) { REPLACE_BEHAVIOR(a, r->value); }

// 08018950
void defeat_with_flash(const Rule *r, Actor *a, const Hit *hit) {
    while (a) {
        Actor *next = a->followers;
        Rect box;
        IMAGE_BOUNDS(&box, a);
        METHOD(void (*)(Actor *, int, const Hit *), a, 116)(a, r->value, hit);
        REMOVE_ACTOR(a);
        if (LARGEST_FREE() >= 1024) {
            Point p = centre(&box);
            ADD_ACTOR(
                CALL(void *(*)(void *, const Point *, int), ROM_create_burst_flash)(0, &p, 56));
        }
        a = next;
    }
}

// 080189CC
int tick_defeat(const Action *action, Actor *a) {
    Hit hit;
    hit.direction = a->direction ^ 1;
    defeat_with_flash((const Rule *)action->value, a, &hit);
    return 0;
}

// 08018A08
void enter_recoil(Recoil *r, Enemy *e) {
    r->left = 16;
    if (e->last_critical)
        r->strength *= 4;
    int direction = e->hit_direction ^ 1, across = direction >> 1;
    uint32_t speed = (uint32_t)((RANDOM_BELOW(64) + 96) * r->strength) >> 7;
    r->step[across ^ 1] = ((const int32_t *)DATA_r_086fda20)[direction] * speed;
    r->step[across] = (int32_t)((RANDOM_BELOW(0x8000) - 0x4000) * speed) >> 12;
    e->actor.direction = direction;
    if (!e->actor.guarding)
        CHANGE_STATE(e, STATE_HURT);
}

// 08018A92
int tick_recoil(Recoil *r, Enemy *e) {
    Actor *a = &e->actor;
    if (a->guarding) {
        if (!IN_STATE(a, STATE_GUARD))
            CHANGE_STATE(a, STATE_GUARD);
        if (--r->left == 0)
            return 1;
    } else if (!IN_STATE(a, STATE_HURT)) {
        return 1;
    }
    Rect before, after;
    ACTOR_BOUNDS(&before, a);
    a->x256 += r->step[0];
    a->y256 += r->step[1];
    ACTOR_BOUNDS(&after, a);
    FILL_CELLS(a, &before, 1);
    if (FITS_RECT(a, &after)) {
        FILL_CELLS(a, &after, 0);
        return 0;
    }
    a->x256 -= r->step[0];
    a->y256 -= r->step[1];
    FILL_CELLS(a, &before, 0);
    if (!e->last_critical && !e->last_type3)
        return 0;
    Strike m;
    m.area = after;
    m.hit.source = a;
    m.hit.direction = e->hit_direction;
    m.hit.attack = (const Attack *)DATA_in_tick_recoil;
    m.hit.scale = 409;
    m.kind = 1;
    m.sender = a;
    a->vulnerable = 0;
    BROADCAST(0, &m);
    a->vulnerable = 1;
    return 1;
}

// 08018BCA
Recoil *create_recoil(const Rule *r) {
    int32_t strength = r->value;
    Recoil *action = ALLOCATE(sizeof *action);
    if (action) {
        action->methods = TABLE_RecoilAction;
        action->strength = strength;
    }
    return action;
}

// 08018BF0
int tick_wait(Action *action) { return action->value == 0 || --action->value == 0; }

// 08018C08
Action *create_wait(const Rule *r) { return new_action(TABLE_WaitAction, r->value); }

// 08018C24
void tick_backwards(void *state, Actor *a) {
    (void)state;
    int timer = a->timer - 1;
    if (timer < 0)
        timer = a->animation->count * 8 - 1;
    a->timer = timer;
    a->frame = timer >> 3;
}

// 08018C3A
int back_away(const Action *action, Actor *a) {
    if (!TARGET)
        return 1;
    Rect other, own;
    ACTOR_BOUNDS(&other, TARGET);
    ACTOR_BOUNDS(&own, a);
    Point to = centre(&other), from = centre(&own);
    int dx = to.x - from.x, dy = to.y - from.y;
    int wide = absolute(dx), high = absolute(dy), distance = wide;
    if (wide > high) {
        a->direction = dx < 0 ? 2 : 3;
    } else {
        distance = high;
        a->direction = dy < 0;
    }
    if (!distance)
        return 0;
    if (a->state != BACKING) {
        SET_ANIMATION(a, 1);
        SET_ACTOR_STATE(a, BACKING);
    }
    PASS_CELLS(a, 1);
    int speed = action->value;
    int step_x = part_of(dx, speed, distance), step_y = part_of(dy, speed, distance);
    int moved = try_place(a, a->x256 - step_x, a->y256 - step_y) ||
                try_place(a, a->x256 - (dx < 0 ? -speed : speed), a->y256) ||
                try_place(a, a->x256, a->y256 - (dy < 0 ? -speed : speed));
    PASS_CELLS(a, 0);
    return !moved;
}

// 08018E28
Action *create_back_away(const Rule *r) { return new_action(TABLE_BackAwayAction, r->value); }

// 08018E4C
int tick_pop_behavior(void *action, Actor *a) {
    (void)action;
    POP_BEHAVIOR(a);
    return 0;
}

// 08018E5E
void *shared_pop_behavior(void) { return (void *)RAM_pop_behavior_action; }

// 08018E62
int receive_pop_behavior(const Rule *r, Actor *a) {
    (void)r;
    POP_BEHAVIOR(a);
    return 2;
}

void finish_pop_behavior(const Rule *r, Actor *a) {
    (void)r;
    POP_BEHAVIOR(a);
}

// 08018F0C
int tick_sequence(Sequence *s, Actor *a) {
    if (s->index < s->count) {
        Object *o = s->items[s->index];
        if (!METHOD(Int2, o, 4)(o, a))
            return 0;
        o = s->items[s->index];
        METHOD(Void2, o, 8)(o, a);
        if (++s->index < s->count) {
            o = s->items[s->index];
            METHOD(Void2, o, 0)(o, a);
            return 0;
        }
    }
    s->index = 0;
    return 1;
}

// 08018FDA
int receive_first(const Rule *r, Actor *a, const Hit *hit) {
    for (int i = 0; i < r->value; i++) {
        int answer = r->children[i]->receive(r->children[i], a, hit);
        if (answer)
            return answer;
    }
    return 0;
}

// 0801900A
int receive_all(const Rule *r, Actor *a, const Hit *hit) {
    int done = 1;
    for (int i = 0; i < r->value; i++) {
        int answer = r->children[i]->receive(r->children[i], a, hit);
        if (answer == 2)
            return 2;
        done &= answer;
    }
    return (uint8_t)done;
}

// 08019042
void finish_all(const Rule *r, Actor *a, const Hit *hit) {
    for (int i = 0; i < r->value; i++)
        r->children[i]->finish(r->children[i], a, hit);
}

// 080191E8
Group *create_group_any(const Rule *r, Actor *a) { return make_group(r, a, TABLE_AnyOfGroup); }

// 0801920E
Group *create_group_first(const Rule *r, Actor *a) { return make_group(r, a, TABLE_FirstOfGroup); }

// 08019240
int tick_enemy_idle(void *action, Actor *a) {
    (void)action;
    if (!IN_STATE(a, STATE_IDLE))
        CHANGE_STATE(a, STATE_IDLE);
    return 1;
}

// 08019268
void *shared_idle(void) { return (void *)RAM_enemy_idle_action; }

// 0801926C
int receive_idle(const Rule *r, Actor *a) {
    (void)r;
    CHANGE_STATE(a, STATE_IDLE);
    return 1;
}

// 08018E88
void free_sequence(SequenceAction *o, int release) {
    o->methods = TABLE_Sequence;
    for (int i = 0; i < o->count; ++i)
        destroy(o->items[i]);
    if (release)
        CALL_B(Void1, FREE)(o);
}

// 08018EBE
SequenceAction *init_sequence(SequenceAction *o, const RuleB *r, ActorA *a) {
    o->methods = TABLE_Sequence;
    o->index = 0;
    o->count = r->argument;
    for (int i = 0; i < o->count; ++i)
        o->items[i] = r->children[i]->create(r->children[i], a);
    return o;
}

// 08018F90
void *create_sequence(const RuleB *r, ActorA *a) {
    SequenceAction *o = alloc(4 * r->argument + 16);
    return o ? init_sequence(o, r, a) : 0;
}

// 08019074
void free_group(GroupAction *o, int release) {
    o->methods = TABLE_AllOfGroup;
    for (int i = 0; i < o->count; ++i)
        destroy(o->items[i]);
    if (release)
        CALL_B(Void1, FREE)(o);
}

// 080190AA
GroupAction *init_group(GroupAction *o, const RuleB *r, ActorA *a) {
    o->methods = TABLE_AllOfGroup;
    o->count = r->argument;
    for (int i = 0; i < o->count; ++i)
        o->items[i] = r->children[i]->create(r->children[i], a);
    return o;
}

// 080190DE
void begin_group(GroupAction *o, ActorA *a) {
    for (int i = 0; i < o->count; ++i)
        notify(o->items[i], a, 0);
}

// 08019108
int tick_group_all(GroupAction *o, ActorA *a) {
    int done = 1;
    for (int i = 0; i < o->count; ++i)
        done &= advance(o->items[i], a);
    return done;
}

// 08019138
void end_group(GroupAction *o, ActorA *a) {
    for (int i = 0; i < o->count; ++i)
        notify(o->items[i], a, 8);
}

// 08019162
int tick_group_any(GroupAction *o, ActorA *a) {
    int done = 0;
    for (int i = 0; i < o->count; ++i)
        done |= advance(o->items[i], a);
    return done;
}

// 08019192
int tick_group_first(GroupAction *o, ActorA *a) {
    for (int i = 0; i < o->count; ++i)
        if (advance(o->items[i], a))
            return 1;
    return 0;
}

// 080191C6
void *create_group_all(const RuleB *r, ActorA *a) {
    GroupAction *o = alloc(4 * r->argument + 12);
    if (o)
        init_group(o, r, a);
    return o;
}
