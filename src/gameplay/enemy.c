// Enemy: creation, life, death, experience given.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Controller Controller;
typedef struct Effect Effect;
typedef struct Enemy Enemy;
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

struct Controller {
    Actor *owner;        // +0
    int32_t depth;       // +4
    uintptr_t stack[10]; // +8
    int32_t pending;     // +48
    void *retired[7];    // +52
};
_Static_assert(sizeof(Controller) == 80, "Controller");

typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int16_t x, y;
} Point16;
typedef struct {
    int16_t current, maximum;
} Gauge;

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

struct Enemy {
    Actor actor;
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

// Placing an enemy in the map data.
typedef struct {
    uint8_t unknown0[8];
    int32_t kind;                        // +8
    Point16 position;                    // +12
    int32_t sheet;                       // +16
    void (*const *finish)(const void *); // +20
    uint8_t path[];                      // +24
} Placement;

// Messages 0 (wrap) and 2 (ask if the blow would be a good one).
typedef struct {
    uint8_t kind, pad1[3]; // 1 or 2: Aims at enemies
    Rect area;             // +4
    Hit hit;               // +20
} Strike;

// Message 22: Known enemies present on the screen.
typedef struct {
    int32_t count;
    struct {
        int32_t kind, health, direction;
        Point screen;
        int32_t unknown[5];
    } entries[];
} EnemyList;

// Message 25: Targets on screen, 16 at most.
typedef struct {
    int32_t count;
    struct {
        Rect box;
        int32_t distance;
        uint8_t chosen, pad[3];
        Actor *actor;
    } entries[16];
} TargetList;

typedef struct {
    uint8_t unknown0[3];
    uint8_t number;    // +3: character number
    int32_t unknown4;  // +4: decrease as long as the form is not a transformation
    int32_t countdown; // +8: images before ON_COUNTDOWN, -1: never
    uint8_t unknown12[7];
    uint8_t dirty; // +13: bit 0, characteristics to be recalculated
    uint8_t form;  // +14
    uint8_t unknown15;
    Gauge health, ki;           // +16, +1A
    uint16_t reserve, reserve2; // +1E, +20: empty during transformation
    uint8_t unknown22[42];
    uint16_t strength, power, defense, energy_defense, speed; // +4C
    uint8_t unknown56[2];
    int16_t experience_rate; // +58: out of 256
    uint16_t unknown5A;
    int16_t reflected;                // +5C
    uint16_t unknown5E, guard_share;  // +60
    uint16_t unknown62, regeneration; // +64: life rendered by image, out of 256
    int8_t critical;                  // +66: also changes speed
    uint8_t protected;                // +67
} Member;

typedef struct {
    uint8_t active;
    uint8_t unknown1[0x4F7];
    Member roster[9]; // +4F8
} Party;

typedef struct {
    uint8_t unknown0[0x18];
    Rect camera;  // +18: visible part, in pixels
    Point origin; // +28
    uint8_t unknown30[0x60];
    int32_t perspective;   // +90: not zero on the map of the world
    int32_t width, height; // +94
    uint8_t unknown9C[0x14];
    uint32_t *occupied; // +B0: one box per actor placed
} Map;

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
typedef int (*Int1)(void *);

typedef struct {
    uintptr_t methods;
    uint32_t kind;                       // +4: first argument of 0800F866
    Point position, step;                // +8, +16
    const void *program;                 // +24: evaluated with a new context
    void (*const *finish)(const void *); // +28: then called, given by the placement
    Enemy *enemy;                        // +32
} DeathEvent;

typedef struct {
    uintptr_t methods;
    int32_t kind, amount;
} ExperienceEvent;
typedef void (*Mark)(Enemy *, int);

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
} ControllerA;

typedef struct {
    uintptr_t table;
    uint32_t value;
} Action;
typedef struct {
    uintptr_t table;
    int32_t index, count;
    Action *items[];
} Sequence;
#define METHOD(object, offset)                                                                     \
    (*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset)))
#define INVOKE(object, offset) ((Void1)METHOD(object, offset))(object)
#define ASK(object, offset) ((Int1)METHOD(object, offset))(object)
#define ON_SCREEN(a) ASK(a, 12)
#define ACTORS ((uint8_t *)RAM_actors)
#define EVENTS ((List *)(ACTORS + 0x610))
#define PARTY ((Party *)RAM_game)
#define MAP ((Map *)RAM_display)
#define ENEMIES ((List *)RAM_enemies)
#define STANDING ((State *)RAM_idle_001b0c)
#define STATES ((State *const *)DATA_states_0726b8)
#define DIRECTIONS ((const Point *)DATA_directions_07268c)
#define DEFINITIONS ((const Definition *)DATA_definitions)
#define ON_ENEMY_HIT ((const void *)DATA_on_enemy_hit) // gets kind, type, damage, critique
#define ENEMY_TABLE TABLE_Enemy
#define allocate ((void *(*)(unsigned))(ROM_allocate_block | 1))
#define RELEASE ((Void1)(ROM_free_block | 1))
#define evaluate_command                                                                           \
    ((Program * (*)(Program *, const void *, int32_t *))(ROM_evaluate_command | 1))
#define copy_bytes ((void (*)(void *, const void *, unsigned))(ROM_copy_words | 1))
#define fill_cells ((void (*)(const Rect *, uint32_t *, int))(ROM_fill_cells | 1))
#define tiles_clear ((int (*)(const Rect *, uint32_t *))(ROM_tiles_clear | 1))
#define place_clear                                                                                \
    ((int (*)(const Map *, const Point *, const uint8_t *))(ROM_box_clear_third | 1))
#define create_path ((void *(*)(void *, const void *))(ROM_map_sequence | 1))
#define destroy_controller ((void (*)(Controller *, int))(ROM_destroy_control | 1))
#define push_behavior ((void (*)(Controller *, int))(ROM_push_behavior | 1))
#define update_behavior ((void (*)(Controller *))(ROM_update_behavior | 1))
#define dispatch_hit ((void (*)(Controller *, Hit *))(ROM_dispatch_hit | 1))
#define find_sheet ((const Sheet *(*)(int))(ROM_actor_sheet | 1))
#define find_enemy_kind ((int (*)(const Sheet *, const Definition *))(ROM_find_enemy_kind | 1))
#define broadcast ((void (*)(void *, int, void *))(ROM_broadcast_event | 1))
#define placed_message ((uintptr_t(*)(Actor *, int, void *))(ROM_box_message | 1))
#define INLINE static inline __attribute__((always_inline))
void hit_box(Rect *out, const Actor *a);
void hit_box(Rect *out, const Actor *a);
void actor_bounds(Rect *out, const Actor *a);
void actor_bounds(Rect *out, const Actor *a);
void set_actor_state(Actor *a, State *state);
void set_actor_state(Actor *a, State *state);
void destroy_fighter(Actor *a, int self);
void destroy_fighter(Actor *a, int self);
void roll_damage(Actor *a, Hit *hit);
void tick_base_actor(Actor *a);

Actor *create_defined_fighter(Actor *a, const Sheet *sheet, State *state, const Definition *d,
                              const Point16 *position, int index);

int shows_state(const Actor *a, int n);
int show_damage(Actor *a, const Hit *hit);
void show_healing(Actor *a, const int32_t *amount);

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

INLINE int overlap(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

INLINE void fill_bounds(Enemy *e, int free) {
    Rect box;
    actor_bounds(&box, &e->actor);
    fill_cells(&box, MAP->occupied, free);
}

INLINE int struck(const Enemy *e, const Strike *strike) {
    if ((strike->kind != 1 && strike->kind != 2) || !e->actor.vulnerable)
        return 0;
    Rect box;
    hit_box(&box, &e->actor);
    return overlap(&strike->area, &box);
}

static inline __attribute__((always_inline)) uintptr_t method(const void *object, unsigned offset) {
    const uintptr_t *table = *(const uintptr_t *const *)object;
    return (uintptr_t)table + table[offset / 4];
}

static void notify(Action *child, ActorBytes *actor, unsigned offset) {
    ((void (*)(Action *, ActorBytes *))method(child, offset))(child, actor);
}

// 0800F68C
Enemy *create_enemy(Enemy *e, const Placement *placement, const Definition *d, int index) {
    if (!e && !(e = allocate(sizeof(Enemy))))
        return 0;
    Actor *a = &e->actor;
    create_defined_fighter(a, find_sheet(placement->sheet), STANDING, d, &placement->position,
                           index);
    a->methods = ENEMY_TABLE;
    create_path(&e->path, placement->path);
    e->controller.depth = 0;
    e->controller.pending = 0;
    e->definition = d;
    e->finish = placement->finish;
    e->removed = 0;
    e->unknown290 = 0;
    e->health = d->health << 10;
    Rect box;
    actor_bounds(&box, a);
    fill_cells(&box, MAP->occupied, 0);
    e->controller.owner = a;
    push_behavior(&e->controller, e->definition->behavior);
    append(ENEMIES, e);
    return e;
}

// 0800F740
void mark_enemy(Enemy *e, int free) {
    if (!e->removed)
        fill_bounds(e, free);
}

// 0800F76E
void destroy_enemy(Enemy *e, int self) {
    e->actor.methods = ENEMY_TABLE;
    if (!e->removed)
        fill_bounds(e, 1);
    withdraw(ENEMIES, e);
    destroy_controller(&e->controller, 0);
    if (e->path)
        INVOKE(e->path, 4);
    destroy_fighter(&e->actor, 0);
    if (self)
        RELEASE(e);
}

// 0800F80C
void give_experience(const Enemy *e) {
    int amount = e->definition->experience;
    if (!amount)
        return;
    amount = (amount * PARTY->roster[PARTY->active].experience_rate + 255) >> 8;
    if (!amount)
        return;
    ExperienceEvent *event = allocate(sizeof(ExperienceEvent));
    if (event) {
        event->kind = 1;
        event->methods = TABLE_ExperienceEvent;
        event->amount = amount;
    }
    append(EVENTS, event);
}

// 0800F866
void kill_enemy(Enemy *e, uint32_t kind, const uint8_t *direction) {
    Rect box;
    Point step = {0, 0};
    actor_bounds(&box, &e->actor);
    if (direction) {
        step.x = DIRECTIONS[*direction].x << 8;
        step.y = DIRECTIONS[*direction].y << 8;
    }
    const void *program = e->definition->program;
    void (*const *finish)(const void *) = e->finish;
    DeathEvent *event = allocate(sizeof(DeathEvent));
    if (event) {
        event->kind = kind;
        event->methods = TABLE_EnemyDeath;
        event->position.x = (box.left + box.right) >> 1;
        event->position.y = box.bottom;
        event->step = step;
        event->enemy = e;
        event->program = program;
        event->finish = finish;
    }
    append(EVENTS, event);
    give_experience(e);
}

// 0800F924
void remove_from_map(Enemy *e) {
    if (e->removed)
        return;
    e->removed = 1;
    fill_bounds(e, 1);
}

// 0800F954
int return_to_map(Enemy *e) {
    if (!e->removed)
        return 1;
    Rect box;
    actor_bounds(&box, &e->actor);
    int blocked = 1 - tiles_clear(&box, MAP->occupied);
    e->removed = 0;
    actor_bounds(&box, &e->actor);
    fill_cells(&box, MAP->occupied, 0);
    return blocked;
}

// 0800F9A2
void mark_enemy_rect(Enemy *e, const Rect *rect, int free) {
    if (!e->removed)
        fill_cells(rect, MAP->occupied, free);
}

// 0800F9C2
int fits_rect(const Enemy *e, const Rect *rect) {
    return e->removed || tiles_clear(rect, MAP->occupied);
}

// 0800F9EE
int fits_at(const Enemy *e, const Point *position) {
    return e->removed || place_clear(MAP, position, &e->actor.width);
}

// 0800FA16
void set_definition(Enemy *e, int kind) { e->definition = &DEFINITIONS[kind]; }

// 0800FA2A
int damage_enemy(Enemy *e, const Hit *hit) {
    if (!e->health)
        return 1;
    show_damage(&e->actor, hit);
    e->health -= hit->damage;
    if (e->health > 0)
        return 0;
    e->health = 0;
    broadcast(ACTORS, 17, e);
    const Rule *reaction = e->definition->reaction;
    reaction->finish(reaction, &e->actor, hit);
    return 1;
}

// 0800FA80
void heal_enemy(Enemy *e, const int32_t *amount) {
    show_healing(&e->actor, amount);
    e->health += (*amount + 1023) >> 10 << 10;
    int maximum = e->definition->health << 10;
    if (e->health > maximum)
        e->health = maximum;
}

// 0800FAB6
void enter_enemy_state(Enemy *e, int n) { set_actor_state(&e->actor, STATES[n]); }

// 0800FAC6
int enemy_in_state(const Enemy *e, int n) {
    return e->actor.state == STATES[n] && shows_state(&e->actor, n);
}

// 0800FAE6
void tick_enemy(Enemy *e) {
    tick_base_actor(&e->actor);
    update_behavior(&e->controller);
}

// 0800FAFA
uintptr_t enemy_message(Enemy *e, int kind, void *argument) {
    Actor *a = &e->actor;
    Rect box;
    switch (kind) {
    case 0: {
        Strike *strike = argument;
        if (!struck(e, strike))
            return 0;
        Hit *hit = &strike->hit;
        roll_damage(a, hit);
        if (hit->damage) {
            Program program;
            int32_t values[4] = {hit->attack->energy, hit->attack->type, (hit->damage + 1023) >> 10,
                                 hit->critical};
            evaluate_command(&program, ON_ENEMY_HIT, values);
        }
        e->last_critical = hit->critical;
        e->last_type3 = hit->attack->type == 3;
        dispatch_hit(&e->controller, hit);
        return 1;
    }
    case 2: {
        const Strike *strike = argument;
        if (!struck(e, strike))
            break;
        return (strike->hit.attack->energy ? a->energy_share : a->blow_share) != 0;
    }
    case 22: {
        EnemyList *list = argument;
        if (!ON_SCREEN(a))
            return 0;
        int found = find_enemy_kind(a->sheet, e->definition);
        if (found == -1)
            return 0;
        __typeof__(list->entries[0]) *entry = &list->entries[list->count++];
        entry->kind = found;
        entry->health = (e->health + 1023) >> 10;
        entry->direction = a->direction;
        entry->screen.x = (a->x >> 8) - MAP->origin.x;
        entry->screen.y = (a->y >> 8) - MAP->origin.y;
        return 0;
    }
    case 25: {
        TargetList *list = argument;
        hit_box(&box, a);
        if (!overlap(&box, &MAP->camera) || list->count == 16)
            return 0;
        __typeof__(list->entries[0]) *entry = &list->entries[list->count++];
        entry->distance = 0;
        entry->box = box;
        entry->chosen = 0;
        entry->actor = a;
        return 0;
    }
    }
    return placed_message(a, kind, argument);
}

// 0800FD34
void leave_cells(Enemy *e) { ((Mark)METHOD(e, 72))(e, 1); }

// 0800FD44
void take_cells(Enemy *e) { ((Mark)METHOD(e, 72))(e, 0); }

// 0800FD54
Enemy *place_enemy(const Placement *placement, int index) {
    return create_enemy(0, placement, &DEFINITIONS[placement->kind], index);
}

// 08018EF6
void sequence_enter(Sequence *seq, ActorBytes *actor) { notify(seq->items[seq->index], actor, 0); }

void sequence_exit(Sequence *seq, ActorBytes *actor) {
    if (seq->index < seq->count)
        notify(seq->items[seq->index], actor, 8);
}

// 0800AA4A
void replace_behavior(ControllerA *controller, unsigned index) {
    const Behavior *next = (const Behavior *)DATA_behaviors + index;
    typedef uintptr_t *(*Create)(const RuleA *, ActorBytes *);
    uintptr_t *instance = ((Create)next->action->create)(next->action, controller->owner);
    Slot *slot = &controller->stack[controller->depth - 1];
    notify((Action *)slot->instance, controller->owner, 8);
    controller->retired[controller->pending++] = slot->instance;
    *slot = (Slot){instance, next};
    notify((Action *)instance, controller->owner, 0);
}
