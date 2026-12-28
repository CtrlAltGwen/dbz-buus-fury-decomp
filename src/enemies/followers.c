// Followers called one by one, who place themselves in a circle.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Rule Rule;

typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int16_t x, y;
} Point16;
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
    uint8_t unknown178[0x28];
    int32_t x, y, z; // +1A0: 1/256 pixel; z in 1/1024 for flight routes
    int32_t heading; // +1AC: heading, 1024 for a lap
    uint8_t unknown1B0[32];
    uint8_t side, pad1D1[3]; // +1D0: camp copied in the shots
    uint8_t unknown1D4[28];
    Actor *followers, *leader; // +1F0: first follower, leader
    Actor *next, *previous;    // +1F8: in the list of followers
    uint8_t unknown200[4];
    int32_t
        rank; // +204: here, place of a follower on the circle; elsewhere, number of living followers
    uint8_t unknown208[8];
    int32_t mark; // +210: time noted, read by rule 08039876
    uint8_t unknown214[16];
};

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

typedef struct {
    uintptr_t methods;
} Action;
typedef Action *(*CreateAction)(const Rule *, Actor *);

struct Rule {
    CreateAction create;
    int (*receive)(const Rule *, Actor *, const Hit *);
    void *finish;
    union {
        int32_t value;
        const Rule *only;
    };                 // +12
    const Rule *child; // +16
};

// Action that envelops another, advanced as long as its +20 method is true (080342A8).
typedef struct {
    uintptr_t methods;
    Action *child;   // +4
    int32_t entered; // +8
    int32_t value;   // +12
} Condition;

typedef struct {
    int32_t experience, health;
    int32_t behavior; // +8
    uint8_t unknown12[16];
} Definition;

typedef struct {
    uint32_t unknown0[2];
    int32_t kind;     // +8
    Point16 position; // +12
    int32_t sheet;    // +16
    uint32_t unknown20[3];
} Placement;

// Rewritten rule for `create_go_to_place` (0802E104).
typedef struct {
    uint32_t unknown0[4];
    Point place;
} GoRule;

typedef struct {
    uintptr_t methods;
    Action *go;
} GoAround;
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define CHANGE_STATE(a, n) METHOD(void (*)(Actor *, int), a, 40)(a, n)
#define STATE_STAND 0
#define ACTORS ((uint8_t *)RAM_actors)
#define PLAYER (*(Actor **)RAM_player)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define DEFINITIONS ((const Definition *)DATA_definitions)
#define FOLLOWER ((const Placement *)DATA_follower)
#define FOLLOWER_OFFSETS ((const Point16 *)DATA_follower_offsets) // by direction
#define CREATE_GO(rule, a)                                                                         \
    CALL(Action *(*)(const GoRule *, Actor *), ROM_create_go_to_place)(rule, a)

ALWAYS Action *create_valued_condition(const Rule *rule, Actor *a, uintptr_t methods) {
    int value = rule->value;
    Action *child = rule->child->create(rule->child, a);
    Condition *c = ALLOCATE(sizeof *c);
    if (c) {
        c->methods = methods;
        c->child = child;
        c->value = value;
    }
    return (Action *)c;
}

ALWAYS void begin_still(Actor *a) {
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
}

// Creates an enemy after his model, in this place in pixels. As in the original, he keeps in +22C
// the address of the path of this placement, therefore of the heap.
ALWAYS Actor *spawn_enemy(const Placement *model, int x, int y) {
    Placement p;
    COPY((uintptr_t)&p, model, sizeof p);
    p.position = (Point16){x, y};
    Actor *enemy = CALL(Actor * (*)(void *, const Placement *, const Definition *, int),
                        ROM_create_enemy)(0, &p, &DEFINITIONS[p.kind], -1);
    ADD_ACTOR(enemy);
    return enemy;
}

ALWAYS GoAround *create_go_around(GoAround *s, Actor *a, const Actor *middle, const Point *circle,
                                  GoRule *rule, uintptr_t methods) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    s->methods = methods;
    rule->place =
        (Point){(middle->x >> 8) + circle[a->rank].x, (middle->y >> 8) + circle[a->rank].y};
    s->go = CREATE_GO(rule, a);
    return s;
}

// 08039214
int has_follower_count(const Condition *condition, const Actor *a) {
    int count = 0;
    for (const Actor *f = a->followers; f; f = f->next)
        count++;
    return condition->value == count;
}

// 0803923A
Action *create_if_follower_count(const Rule *rule, Actor *a) {
    return create_valued_condition(rule, a, TABLE_IfFollowerCountCondition);
}

// 08039260
void enter_call_follower(void *state, Actor *a) {
    (void)state;
    begin_still(a);
}

// 0803926C
void tick_call_follower(void *state, Actor *a) {
    (void)state;
    a->frame = a->timer >> 3;
    if (a->frame > 4)
        a->frame = 3 + ((a->frame + 1) & 1);
    if (a->timer == 40) {
        const Point16 *offset = &FOLLOWER_OFFSETS[a->direction];
        Actor *new = spawn_enemy(FOLLOWER, (a->x >> 8) + offset->x, (a->y >> 8) + offset->y);
        new->leader = a;
        new->direction = a->direction;
        if (!a->followers) {
            a->followers = new;
        } else {
            Actor *last = a->followers;
            while (last->next)
                last = last->next;
            last->next = new;
            new->previous = last;
        }
    }
    if (a->timer >= 72)
        CHANGE_STATE(a, STATE_STAND);
    a->timer++;
}

// 0803934A
void *shared_call_follower(void) { return (void *)RAM_call_follower_action; }

// 0803935C
void *shared_animation_18(void) { return (void *)RAM_animation18_action; }

// 08039364
// counts from 1 to 8, or 08039444 gives rows from 0 to 7: the row 0 reads two null words before
// the table, therefore the player's place.
GoAround *create_go_around_player(GoAround *s, Actor *a) {
    return create_go_around(s, a, PLAYER, (const Point *)DATA_in_create_go_around_player,
                            (GoRule *)0x03000F60, TABLE_GoAroundPlayerAction);
}

// 080393BE.
GoAround *go_around_player_action(const Rule *rule, Actor *a) {
    (void)rule;
    return create_go_around_player(0, a);
}

// 080393D4
GoAround *create_go_across(GoAround *s, Actor *a) {
    return create_go_around(s, a, a, (const Point *)DATA_in_create_go_across, (GoRule *)0x03000F78,
                            TABLE_GoAroundStartAction);
}

// 0803942A.
GoAround *go_across_action(const Rule *rule, Actor *a) {
    (void)rule;
    return create_go_across(0, a);
}

// 0803943C
void *shared_action_32ac(void) { return (void *)RAM_wait_rank_action; }

// 08039444
int number_followers(void *action, const Actor *a) {
    (void)action;
    Actor *f = a->followers;
    int rank = RANDOM_BELOW(8);
    for (; f; f = f->next)
        f->rank = ++rank & 7;
    return 1;
}

// 08039472.
void *shared_number_followers(void) { return (void *)RAM_number_followers_action; }
