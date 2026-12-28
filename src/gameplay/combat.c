// Warfare: damage, care, statistics.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Effect Effect;
typedef struct Hit Hit;
typedef struct Rule Rule;
typedef struct RuleA RuleA;

typedef struct {
    int8_t x, y;
} Anchor;
typedef Anchor AnchorRow[4];

// Status or movement: +0 enter, +4 move, +8 follow, +12 exit, +16 message 15, +24 question, +36
// end.
typedef struct {
    uintptr_t methods;
} State;

// Image fragment: a sprite.
typedef struct {
    int8_t dx;
    uint8_t dy;
    uint8_t width, height;
    uint32_t attributes;    // +4: attributes 0 and 1
    const uint32_t *pixels; // +8: null word then raw pixels, otherwise compressed
} Piece;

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
    int32_t left, top, right, bottom;
} Rect;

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
} Sheet;

// Tiles shared between several actors, counted per user.
typedef struct {
    uint8_t users, pad;
    uint16_t tile;
} SharedTile;

typedef struct {
    uint8_t width, height;
    uint16_t bytes;      // +2
    const void *pixels;  // +4
    SharedTile *tiles;   // +8
    uint32_t attributes; // +12
} Shadow;

// Number that floats over an actor; its fields are in src/gameplay/actor_paths.c.
typedef struct {
    uint8_t unknown0[20];
    int32_t value;
} Number;

struct Actor {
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
    const Sheet *sheet;              // +058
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
    Actor *effect_owner;                      // +190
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
    Actor *followers, *leader;   // +1F0
    Actor *next, *previous;      // +1F8: followers of the same leader
    int32_t unknown200, unknown204, unknown208[2];
    int32_t unknown210;
    int32_t context[4]; // +214: variables specific to the game programs
};

typedef uint8_t ActorBytes;

typedef struct {
    uint8_t energy; // 0: physical stroke, otherwise energy
    uint8_t type;   // +1: 3 = never critical
    uint8_t pad2[2];
    int32_t power; // +4
} Attack;

struct Hit {
    union {
        uint32_t direction;      // +0
        uint8_t direction_bytes; // +0
    };
    union {
        int32_t scale;        // +4: out of 1024
        uint32_t scale_uword; // +4
    };
    union {
        const Attack *attack;        // +8
        const uint8_t *attack_bytes; // +8
    };
    union {
        Actor *source;                 // +12
        ActorBytes *source_actorbytes; // +12
    };
    union {
        int32_t result[3]; // +16
        struct {
            int32_t critical; // +16
            uint32_t raw;     // +20: damage × 1024 before custody and shares
            int32_t damage;   // +24: damage × 1024
        };
    };
};
_Static_assert(sizeof(Hit) == 28, "Hit");

// An enemy's reaction (combat.c): +8 called at his death.
struct Rule {
    uintptr_t create;                                   // +0
    uintptr_t receive;                                  // +4
    void (*finish)(const Rule *, Actor *, const Hit *); // +8
};
_Static_assert(sizeof(Rule) == 12, "Rule");

typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int16_t x, y;
} Point16;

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
    int32_t count;
    void *items[];
} List;
typedef void (*Void1)(void *);
typedef struct {
    State state;
    uint8_t remaining;
} ShakeMotion;

struct RuleA {
    uintptr_t create;
    unsigned (*receive)(const RuleA *, ActorBytes *, Hit *);
    uintptr_t finish;
    uint32_t argument;
    const RuleA *children[];
};

typedef struct {
    const RuleA *action, *reaction;
} Behavior;
typedef struct {
    uintptr_t *instance;
    const Behavior *definition;
} Slot;

typedef struct {
    ActorBytes *owner;
    int32_t depth;
    Slot stack[5];
    int32_t pending;
    uintptr_t *retired[];
} Controller;

#define METHOD(object, offset)                                                                     \
    (*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset)))
#define CLOCK (*(volatile int32_t *)RAM_clock)
#define COMPANIONS ((List *)RAM_companions) // created by 0800E6B8; role to be confirmed
#define FIGHTER_TABLE TABLE_Fighter
#define COMPANION_TABLE TABLE_Companion
#define allocate ((void *(*)(unsigned))(ROM_allocate_block | 1))
#define RELEASE ((Void1)(ROM_free_block | 1))
#define detach_context ((void (*)(void *))(ROM_detach_context | 1))
#define random_below ((int (*)(int))(ROM_random_below | 1))
#define random_test ((int (*)(unsigned))(ROM_random_test | 1))
#define copy_bytes ((void (*)(void *, const void *, unsigned))(ROM_copy_words | 1))
#define refresh_number ((void (*)(Number *))(ROM_draw_number | 1))
#define spawn_number ((Number * (*)(const Point *, const int32_t *, int, int))(ROM_show_number | 1))
#define set_motion ((void (*)(Actor *, State *))(ROM_set_movement | 1))
#define INLINE static inline __attribute__((always_inline))
void hit_box(Rect *out, const Actor *a);
void hit_box(Rect *out, const Actor *a);
Actor *create_placed(Actor *a, const Sheet *sheet, State *state, const Point16 *position,
                     int index);

Actor *create_placed(Actor *a, const Sheet *sheet, State *state, const Point16 *position,
                     int index);

void destroy_actor(Actor *a, int self);
void destroy_actor(Actor *a, int self);
Actor *create_fighter(Actor *a, const Sheet *sheet, State *state, const Point16 *position);
void destroy_fighter(Actor *a, int self);

INLINE void append(List *list, void *item) { list->items[list->count++] = item; }

// An actor absent from the list gives the row -1, as in the cartridge; the case should not
// happen.
INLINE void withdraw(List *list, const void *item) {
    int i = 0;
    while (i < list->count && list->items[i] != item)
        ++i;
    if (i >= list->count)
        i = -1;
    int after = --list->count - i;
    if (after)
        copy_bytes(&list->items[i], &list->items[i + 1], after * 4);
}

static inline __attribute__((always_inline)) uintptr_t method(const void *object, unsigned offset) {
    const uintptr_t *table = *(const uintptr_t *const *)object;
    return (uintptr_t)table + table[offset / 4];
}

// 0800E6B8
Actor *create_companion(Actor *a, const Sheet *sheet, State *state, const Point16 *position) {
    if (!a && !(a = allocate(sizeof(Actor))))
        return 0;
    create_fighter(a, sheet, state, position);
    a->methods = COMPANION_TABLE;
    append(COMPANIONS, a);
    return a;
}

// 0800E6F8
void destroy_companion(Actor *a, int self) {
    a->methods = COMPANION_TABLE;
    withdraw(COMPANIONS, a);
    destroy_fighter(a, 0);
    if (self)
        RELEASE(a);
}

// 0800E754
Actor *create_defined_fighter(Actor *a, const Sheet *sheet, State *state, const Definition *d,
                              const Point16 *position, int index) {
    if (!a && !(a = allocate(sizeof(Actor))))
        return 0;
    create_placed(a, sheet, state, position, index);
    a->methods = FIGHTER_TABLE;
    a->neutral = 0;
    a->hit_time = 0;
    a->hit_number = 0;
    a->heal_time = 0;
    a->heal_number = 0;
    a->vulnerable = 1;
    a->guarding = 0;
    a->strength = d->strength;
    a->power = d->power;
    a->defense = d->defense;
    a->energy_defense = d->defense;
    a->blow_share = d->blow_share;
    a->energy_share = d->energy_share;
    a->critical = 0;
    a->guard_share = 4096;
    a->reflected = 0;
    a->unknown1E4 = 0;
    a->created = CLOCK;
    a->unknown1EC = a->created;
    a->unknown204 = 0;
    a->leader = 0;
    a->followers = 0;
    a->next = 0;
    a->previous = 0;
    a->unknown210 = 0;
    a->context[0] = a->context[1] = a->context[2] = a->context[3] = 0;
    return a;
}

// 0800E7F6
Actor *create_fighter(Actor *a, const Sheet *sheet, State *state, const Point16 *position) {
    if (!a && !(a = allocate(sizeof(Actor))))
        return 0;
    create_placed(a, sheet, state, position, -1);
    a->methods = FIGHTER_TABLE;
    a->neutral = 1;
    a->vulnerable = 1;
    a->guarding = 0;
    a->hit_time = 0;
    a->hit_number = 0;
    a->heal_time = 0;
    a->heal_number = 0;
    a->unknown1E4 = 0;
    a->context[0] = a->context[1] = a->context[2] = a->context[3] = 0;
    a->leader = 0;
    a->followers = 0;
    a->next = 0;
    a->previous = 0;
    return a;
}

// 0800E85E
void destroy_fighter(Actor *a, int self) {
    a->methods = FIGHTER_TABLE;
    detach_context(a->context);
    if (a->leader && a->leader->followers == a)
        a->leader->followers = a->next;
    if (a->previous)
        a->previous->next = a->next;
    if (a->next)
        a->next->previous = a->previous;
    for (Actor *f = a->followers; f; f = f->next)
        f->leader = 0;
    if (a->effect)
        ((void (*)(Effect *, int))METHOD(a->effect, 0))(a->effect, 1);
    destroy_actor(a, 0);
    if (self)
        RELEASE(a);
}

// 0800E8E6
int show_damage(Actor *a, const Hit *hit) {
    ShakeMotion *motion = allocate(sizeof(ShakeMotion));
    if (motion) {
        motion->state.methods = TABLE_BlinkState;
        motion->remaining = 12;
    }
    set_motion(a, &motion->state);
    Rect box;
    hit_box(&box, a);
    Point above = {(box.left + box.right) >> 1, box.top};
    int now = CLOCK;
    if (now - a->hit_time < 8 && a->hit_number) {
        a->hit_number->value += hit->damage;
        refresh_number(a->hit_number);
    } else {
        a->hit_time = now;
        a->hit_number = hit->critical ? spawn_number(&above, &hit->damage, 4, 1)
                                      : spawn_number(&above, &hit->damage, 3, 0);
    }
    return 0;
}

// 0800E970
int take_reflected(Actor *a, const Hit *hit) {
    return ((int (*)(Actor *, const Hit *))METHOD(a, 88))(a, hit);
}

// 0800E97E
void show_healing(Actor *a, const int32_t *amount) {
    Rect box;
    hit_box(&box, a);
    Point above = {(box.left + box.right) >> 1, box.top - 2};
    int now = CLOCK;
    if (now - a->heal_time < 8 && a->heal_number) {
        a->heal_number->value += *amount;
        refresh_number(a->heal_number);
    } else {
        a->heal_time = now;
        a->heal_number = spawn_number(&above, amount, 6, 0);
    }
}

// 0800E9D8
void roll_damage(Actor *a, Hit *hit) {
    const Attack *attack = hit->attack;
    Actor *author = hit->source, *source = hit->source;
    int power = attack->power, stat, share, defense;
    if (!attack->energy) {
        stat = source->strength;
        hit->critical = attack->type == 3 ? 0 : random_test(stat * 82 + author->critical);
        if (hit->critical)
            power += power >> 1;
        power = power * source->strength * 3277 >> 16;
        share = a->blow_share;
        defense = a->defense;
    } else {
        stat = source->power;
        share = a->energy_share;
        defense = a->energy_defense;
        hit->critical = 0;
    }
    if (defense >= 200) {
        defense = defense / 4 + 150;
        if (defense > 220)
            defense = 220;
    }
    int base = (stat * stat * (stat + 100) >> 13) + stat;
    int scaled = ((power * (221 - defense) * 297 >> 16) * hit->scale + 1023) >> 10;
    hit->raw = base * ((uint32_t)(scaled * (random_below(26) + 256)) >> 8);
    hit->damage = ((int64_t)share * (int32_t)hit->raw + 127) >> 7;
    if (a->guarding && (hit->direction_bytes ^ 1) == a->direction && hit->damage)
        hit->damage = (int64_t)a->guard_share * hit->damage >> 16;
    if (hit->attack->energy || !hit->damage)
        return;
    int back = (int64_t)a->reflected * hit->damage >> 8;
    if (!back)
        return;
    Hit reply;
    reply.damage = back;
    reply.raw = back;
    reply.critical = 0;
    reply.source = a;
    reply.direction_bytes = hit->direction_bytes ^ 1;
    ((void (*)(Actor *, Hit *))METHOD(author, 92))(author, &reply);
}

// 0800EB44
void copy_stats(Actor *to, const Actor *from) {
    to->strength = from->strength;
    to->power = from->power;
    to->defense = from->defense;
    to->energy_defense = from->energy_defense;
}

// 08029A40
unsigned filter_hit(const RuleA *rule, ActorBytes *actor, Hit *hit) {
    uint8_t kind = rule->argument;
    if (kind != hit->attack_bytes[1] && kind != hit->attack_bytes[0])
        return 0;
    const RuleA *child = rule->children[0];
    return child->receive(child, actor, hit);
}

// 0800A9D0
void release_behaviors(Controller *controller) {
    for (int32_t i = 0; i < controller->pending; ++i) {
        uintptr_t *item = controller->retired[i];
        ((void (*)(uintptr_t *))method(item, 12))(item);
    }
    controller->pending = 0;
}

// 0800AB0C
void update_behavior(Controller *controller) {
    release_behaviors(controller);
    uintptr_t *item = controller->stack[controller->depth - 1].instance;
    ((void (*)(uintptr_t *, ActorBytes *))method(item, 4))(item, controller->owner);
}

void dispatch_hit(Controller *controller, Hit *hit) {
    release_behaviors(controller);
    const RuleA *rule = controller->stack[controller->depth - 1].definition->reaction;
    rule->receive(rule, controller->owner, hit);
}
