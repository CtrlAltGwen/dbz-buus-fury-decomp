// Travel of enemies: flee, pursue, follow, wander.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct ActorA ActorA;
typedef struct ChildRule ChildRule;
typedef struct Commands Commands;
typedef struct Definition Definition;
typedef struct FaceCommand FaceCommand;
typedef struct Frame Frame;
typedef struct Rule Rule;

struct Commands {
    void *first;  // +0: sequence of commands and its actor
    Actor *actor; // +4: sequence of orders and its actor
};
_Static_assert(sizeof(Commands) == 8, "Commands");

typedef struct {
    int32_t x, y;
} Point;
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
    int32_t depth;     // +4
    uint8_t flags;     // +8
    uint8_t unknown9[3];
    uint16_t tile;       // +12
    uint16_t tile_bytes; // +14
    uint8_t direction;   // +16: 0 low, 1 high, 2 left, 3 right
    uint8_t frame;       // +17: 0 low, 1 high, 2 left, 3 right
    uint16_t timer;      // +18: images passed in the state
    void *state;         // +20
    void *motion;        // +24
    uint8_t unknown28[28];
    const uint8_t *remap; // +56: color conversion
    uint8_t unknown60[20];
    const Animation *animation; // +80
    uint8_t unknown84[4];
    const Sheet *sheet; // +88: chart
    uint8_t unknown92[280];
    int16_t offset_x; // +372: image shift
    int16_t offset_y; // +374: image shift
    uint8_t unknown376[8];
    int32_t rotation; // +384
    uint8_t unknown388[8];
    Commands commands; // +396
    uint8_t unknown404[8];
    uint8_t foot_width;  // +412: ground right-of-way
    uint8_t foot_height; // +413: ground right-of-way
    int8_t foot_x;       // +414
    int8_t foot_y;       // +415
    Point place;         // +416: in 1/256 of pixel
    int32_t height;      // +424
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

typedef struct {
    uint8_t direction, pad1[3];
    int32_t scale;      // +04: out of 1024
    const void *attack; // +08
    void *source;       // +0C
    int32_t critical;   // +10
    uint32_t raw;
    int32_t damage; // +18: × 1024
} Hit;

struct Rule {
    union {
        uintptr_t create;                                     // +0
        void *(*create_voidruleactor)(const Rule *, Actor *); // +0
    };
    union {
        uintptr_t receive;                                                  // +4
        int (*receive_intruleactorhit)(const Rule *, Actor *, const Hit *); // +4
    };
    union {
        uintptr_t finish;                                                    // +8
        void (*finish_voidruleactorhit)(const Rule *, Actor *, const Hit *); // +8
    };
    int32_t value;  // +12
    int32_t value2; // +16
};
_Static_assert(sizeof(Rule) == 20, "Rule");

struct FaceCommand {
    uintptr_t methods; // +0
    void *next;        // +4
    Actor *target;     // +8
};
_Static_assert(sizeof(FaceCommand) == 12, "FaceCommand");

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

typedef void (*SetNumber)(void *, int);
typedef int (*AskNumber)(void *, int);
typedef struct {
    int32_t left, top, right, bottom;
} Rect;

// Message 0: A hit on a map area.
typedef struct {
    uint8_t kind, pad1[3];
    Rect area;    // +04
    Hit hit;      // +14
    void *sender; // +30
} Strike;

typedef struct {
    uint32_t unknown0;
    int32_t count;
    void *items[128];
} Manager; // active actors

// Follow a calculated path to the player; the fields +0C to +1B are those of the functions
// 0803BB00
typedef struct {
    uintptr_t methods;    // 08049DA8
    int32_t speed, range; // +04: range = 50
    uint8_t unknownc[8];
    int32_t steps;          // +14: 0, no path
    uint8_t turn, pad19[3]; // +18: row that spreads the calculations over eight images
    Point goal;             // +1C: in 1/256 of pixel
} ChaseAction;

typedef struct {
    uintptr_t methods;
    int32_t kinds;
} MeleeAction; // 080497C4

typedef struct {
    uintptr_t methods;           // 08049C98
    int32_t depth;               // +04
    uint8_t flags, pad9[3];      // +08
    uint16_t tile, tile_bytes;   // +0C
    uint8_t ending, pad11[3];    // +10
    int32_t clock, shown;        // +14: image clock, image uploaded
    int32_t age;                 // +1C
    Point place, origin, screen; // +20: in pixels; origin no longer serves after creation
    Point step;                  // +38
    int32_t length, direction;   // +40
    const Frame *frames;         // +48: two images of the tip, then the body
    Actor *owner;                // +4C
} Ray;

struct ChildRule {
    void *(*create)(const void *, Actor *);
    int (*receive)(const void *, Actor *, const Hit *);
    uintptr_t finish;
};

typedef struct {
    uintptr_t create, receive, finish;
    const ChildRule *child;
} WrapRule;
typedef struct {
    uintptr_t methods;
    void *child;
    uint32_t unknown8;
} WrapAction;
typedef struct {
    uintptr_t methods;
    int32_t range;
    const Actor *partner;
} FollowAction; // 0804BC68
typedef struct {
    uintptr_t methods;
    int32_t speed;
    uint32_t chance;
} WanderAction; // 08049A6C
typedef struct {
    uintptr_t methods;
    int32_t speed;
} MoveAction; // speed in 1/256 of pixel per image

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

struct Definition {
    void *(*create)(const Definition *, ActorA *);
    int (*receive)(const Definition *, ActorA *, void *);
    void (*finish)(const Definition *, ActorA *);
    uint32_t value;               // +12
    const Definition *children[]; // +16
};

typedef struct {
    uintptr_t methods;
    uint32_t value;
} Action;
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define RECEIVE(a, kind, m) METHOD(int (*)(void *, int, void *), a, 36)(a, kind, m)
#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define IN_STATE(a, n) METHOD(AskNumber, a, 52)(a, n)
#define PASS_CELLS(a, on) METHOD(SetNumber, a, 72)(a, on) // his own cells no longer bother him
#define FITS_AT(a, p) METHOD(int (*)(void *, const Point *), a, 84)(a, p)
enum { STATE_ATTACK = 4 };
#define ENEMY_TARGET (*(Actor **)RAM_target) // Character targeted by enemies
#define PLAYER (*(Actor **)RAM_player)
#define ACTORS ((Manager *)RAM_actors)
#define EFFECTS RAM_sound_effects // 03003898 + 0x5C4
#define SOUND(n) (DATA_sound + 12 * (n))
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define DIVIDE(by, value) CALL(int (*)(int, int), ROM_divide)(by, value)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define RANDOM_TEST(chance) CALL(int (*)(uint32_t), ROM_random_test)(chance) // luck on 65536
#define PLAY(n)                                                                                    \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, SOUND(n), 64, 0)
#define LARGEST_FREE() CALL(int (*)(const void *), ROM_largest_free_tiles)(ACTORS)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define FIRST_RESPONSE(kind, m)                                                                    \
    CALL(void *(*)(void *, int, const void *), ROM_first_response)(ACTORS, kind, m)
#define FIND_SHEET(n) CALL(const Sheet *(*)(int), ROM_actor_sheet)(n)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define ACTOR_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds)(out, a)
#define HIT_BOX(out, a) CALL(void (*)(Rect *, const Actor *), ROM_hit_box)(out, a)
#define FRONT_POINT(out, a) CALL(void (*)(Point *, const Actor *), ROM_front_point)(out, a)
#define LAUNCH_ENERGY_SHOT(p, a, speed)                                                            \
    CALL(void (*)(const Point *, Actor *, int), ROM_launch_energy_shot)(p, a, speed)
#define MELEE_ATTACK ((const void *)DATA_touch_attack)
#define RAY_BYTES 128
#define RAY_STATE ((void *)RAM_ray_state)
#define ENERGY_STATE ((void *)RAM_energy_state)
#define BOSS_SHEET 43
#define RAY_POINTS ((const Point *)DATA_ray_points)
#define DIRECTIONS ((const Point *)DATA_directions_752eb4) // one pixel, in 1/256, in each direction
#define STATE_IDLE 0
#define STATE_WALK 1
#define ALLOC (ROM_allocate_block | 1)
Ray *create_ray(Ray *r, const Point *at, int direction, Actor *owner);

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

ALWAYS Point ground_centre(const Actor *a) {
    Rect r;
    ACTOR_BOUNDS(&r, a);
    return centre(&r);
}

ALWAYS int distance(int v) { return v < 0 ? -v : v; }

// Point next to the actor, in pixels, according to his direction.
ALWAYS Point beside(const Actor *a, const Point *offsets) {
    const Point *o = &offsets[a->direction];
    return (Point){(a->place.x >> 8) + o->x, (a->place.y >> 8) + o->y};
}

ALWAYS int has_animation(const Sheet *s, int n) {
    return s->animation_count > n && s->animations[n];
}

ALWAYS WrapAction *create_wrap(const WrapRule *r, Actor *a, uintptr_t methods) {
    void *child = r->child->create(r->child, a);
    WrapAction *k = ALLOCATE(sizeof *k);
    if (k) {
        k->methods = methods;
        k->child = child;
    }
    return k;
}

// Command played right away: turn to the player.
ALWAYS void face_player(Actor *a) {
    FaceCommand look = {TABLE_FaceActorCommand, 0, PLAYER};
    CALL(void (*)(const FaceCommand *, const Commands *), ROM_tick_face_actor)
    (&look, a ? &a->commands : 0);
    if (look.next)
        METHOD(SetNumber, look.next, 0)(look.next, 1);
}

ALWAYS void start_state(Actor *a) {
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
}

ALWAYS int try_place(Actor *a, int x, int y) {
    Point p = {x, y};
    if (!FITS_AT(a, &p))
        return 0;
    a->place = p;
    return 1;
}

ALWAYS MoveAction *new_move(uintptr_t methods, int speed) {
    MoveAction *m = ALLOCATE(sizeof *m);
    if (m) {
        m->methods = methods;
        m->speed = speed;
    }
    return m;
}

ALWAYS void stand(Actor *a) {
    if (IN_STATE(a, STATE_WALK))
        CHANGE_STATE(a, STATE_IDLE);
}

// The cartridge makes the scenario control "turn towards" on the stack, executes it once and
// destroys it.
ALWAYS void face_player_b(Actor *a) {
    FaceCommand look = {TABLE_FaceActorCommand, 0, PLAYER};
    CALL(void (*)(const FaceCommand *, const Commands *), ROM_tick_face_actor)
    (&look, a ? &a->commands : 0);
}

static Action *new_action(uintptr_t methods, uint32_t value) {
    Action *action = CALL(Action * (*)(unsigned), ALLOC)(8);
    if (action) {
        action->methods = methods;
        action->value = value;
    }
    return action;
}

// 0801CBA0
int tick_flee(const MoveAction *m, Actor *a) {
    if (!PLAYER)
        return 1;
    Point to = ground_centre(PLAYER), from = ground_centre(a);
    int dx = to.x - from.x, dy = to.y - from.y;
    int longest;
    if (distance(dx) > distance(dy)) {
        longest = distance(dx);
        a->direction = dx > 0 ? 2 : 3;
    } else {
        longest = distance(dy);
        a->direction = dy > 0 ? 1 : 0;
    }
    if (!longest)
        return 0;
    if (!IN_STATE(a, STATE_WALK))
        CHANGE_STATE(a, STATE_WALK);
    PASS_CELLS(a, 1);
    int x = (dx << 8) * m->speed >> 8, y = (dy << 8) * m->speed >> 8;
    x = DIVIDE(longest << 8, x << 8);
    y = DIVIDE(longest << 8, y << 8);
    int moved = try_place(a, a->place.x - x, a->place.y - y) ||
                try_place(a, a->place.x - (dx >= 0 ? m->speed : -m->speed), a->place.y) ||
                try_place(a, a->place.x, a->place.y - (dy >= 0 ? m->speed : -m->speed));
    PASS_CELLS(a, 0);
    return !moved;
}

// 0801CDA0
void *create_flee(const Rule *r) { return new_move(TABLE_FleeAction, r->value); }

// 0801CDC0
int tick_line_up(const MoveAction *m, Actor *a) {
    if (!PLAYER)
        return 0;
    Point to = ground_centre(PLAYER), from = ground_centre(a);
    int dx = to.x - from.x, dy = to.y - from.y;
    Point step = {0, 0};
    if (distance(dx) > distance(dy)) {
        if (distance(dy) < 3) {
            stand(a);
            a->direction = dx > 0 ? 3 : 2;
            return 1;
        }
        a->direction = dy > 0 ? 0 : 1;
        step.y = dy > 0 ? m->speed : -m->speed;
    } else {
        if (distance(dx) < 3) {
            stand(a);
            a->direction = dy > 0 ? 0 : 1;
            return 1;
        }
        a->direction = dx > 0 ? 3 : 2;
        step.x = dx > 0 ? m->speed : -m->speed;
    }
    const void *sheet = a->sheet;
    if ((FIND_SHEET(78) == sheet || FIND_SHEET(17) == sheet || FIND_SHEET(76) == sheet) &&
        (a->timer == 0 || a->timer == 16))
        PLAY(52);
    PASS_CELLS(a, 1);
    Point next = {a->place.x + step.x, a->place.y + step.y};
    if (FITS_AT(a, &next)) {
        if (!IN_STATE(a, STATE_WALK))
            CHANGE_STATE(a, STATE_WALK);
        a->place = next;
        PASS_CELLS(a, 0);
        return 0;
    }
    stand(a);
    PASS_CELLS(a, 0);
    return 1;
}

// 0801CFDA
void *create_line_up(const Rule *r) { return new_move(TABLE_LineUpAction, r->value); }

// 0801D004
int tick_face_player(void *action, Actor *a) {
    (void)action;
    face_player_b(a);
    return 1;
}

// 0801D046
void *shared_face_player(void) { return (void *)RAM_face_player_action; }

// 0801D04A
int receive_face_player(const Rule *r, Actor *a) {
    (void)r;
    face_player_b(a);
    return 1;
}

// 0801D09C
void *shared_nothing(void) { return (void *)RAM_nothing_action; }

// 0801D0A0
int receive_stop(void) { return 2; }

// 0802A00C
void enter_chase(ChaseAction *k, Actor *a) {
    if (!PLAYER)
        return;
    k->goal = PLAYER->place;
    CALL(void (*)(ChaseAction *, Actor *), ROM_begin_going)(k, a);
}

// 0802A028
int tick_chase(ChaseAction *k, Actor *a) {
    if (!PLAYER)
        return 0;
    k->goal = PLAYER->place;
    int dx = k->goal.x - a->place.x, dy = k->goal.y - a->place.y;
    if ((dx * dx >> 8) + (dy * dy >> 8) <= 1024) {
        CHANGE_STATE(a, STATE_IDLE);
        return 0;
    }
    return CALL(int (*)(ChaseAction *, Actor *), ROM_tick_going)(k, a);
}

// 0802A09E
ChaseAction *create_chase(const Rule *r) {
    int speed = r->value;
    ChaseAction *k = ALLOCATE(sizeof *k);
    if (k) {
        k->range = 50;
        k->speed = speed;
        k->steps = 0;
        k->methods = TABLE_ChaseAction;
    }
    return k;
}

// 0802A0C4
void enter_melee(MeleeAction *k, Actor *a) {
    Actor *target = ENEMY_TARGET;
    if (!target || !target->vulnerable)
        return;
    Rect other, box, ground;
    HIT_BOX(&other, target);
    HIT_BOX(&box, a);
    Point from = centre(&box), to = centre(&other);
    int dx = to.x - from.x, dy = to.y - from.y;
    Strike strike;
    if (distance(dx) > distance(dy)) {
        strike.area.top = from.y;
        strike.area.bottom = box.bottom + 3;
        if (dx > 0) {
            a->direction = 3;
            strike.area.left = from.x;
            strike.area.right = box.right + 3;
        } else {
            a->direction = 2;
            strike.area.left = box.left - 4;
            strike.area.right = from.x;
        }
    } else {
        ACTOR_BOUNDS(&ground, a);
        strike.area.left = ground.left;
        strike.area.right = ground.right;
        strike.area.top = box.top;
        if (dy > 0) {
            a->direction = 0;
            strike.area.bottom = box.bottom - 6;
        } else {
            a->direction = 1;
            strike.area.bottom = ground.top;
        }
    }
    strike.kind = 0;
    strike.hit.source = a;
    strike.hit.direction = a->direction;
    strike.hit.attack = MELEE_ATTACK;
    strike.hit.scale = 1024;
    strike.sender = a;
    if (RECEIVE(target, 0, &strike)) {
        const Sheet *sheet = a->sheet;
        if (FIND_SHEET(96) == sheet || FIND_SHEET(229) == sheet || FIND_SHEET(220) == sheet)
            PLAY(30);
        else if (FIND_SHEET(238) == sheet || FIND_SHEET(244) == sheet || FIND_SHEET(237) == sheet)
            PLAY(62);
        else
            PLAY(48 + RANDOM_BELOW(2));
    }
    CHANGE_STATE(a, (uint8_t)(RANDOM_BELOW(k->kinds) + STATE_ATTACK));
}

// 0802A276
int tick_melee(const MeleeAction *k, Actor *a) {
    (void)k;
    return IN_STATE(a, STATE_IDLE);
}

// 0802A288
MeleeAction *create_melee(const Rule *r, const Actor *a) {
    (void)r;
    int kinds = 3;
    if (!has_animation(a->sheet, 6))
        kinds = 2;
    if (kinds >= 2 && !has_animation(a->sheet, 5))
        kinds = 1;
    if (kinds >= 1 && !has_animation(a->sheet, 4))
        kinds = 0;
    MeleeAction *k = ALLOCATE(sizeof *k);
    if (k)
        *k = (MeleeAction){TABLE_MeleeAction, kinds};
    return k;
}

// 0802B3D0
void enter_follow_partner(FollowAction *k) {
    k->partner = FIRST_RESPONSE(5, FIND_SHEET(BOSS_SHEET));
}

// 0802B3EA
int tick_follow_partner(FollowAction *k, Actor *a) {
    if (!k->partner)
        return 0;
    Point to = ground_centre(k->partner), from = ground_centre(a);
    int dx = to.x - from.x, dy = to.y - from.y, longest;
    if (distance(dx) > distance(dy)) {
        longest = distance(dx);
        a->direction = dx > 0 ? 3 : 2;
    } else {
        longest = distance(dy);
        a->direction = dy > 0 ? 0 : 1;
    }
    if (k->range > longest)
        return 0;
    PASS_CELLS(a, 1);
    int x = a->place.x + DIVIDE(longest << 8, dx << 16),
        y = a->place.y + DIVIDE(longest << 8, dy << 16);
    if (!try_place(a, x, y) && !(distance(x - a->place.x) > 1024 && try_place(a, x, a->place.y)) &&
        distance(y - a->place.y) > 1024)
        try_place(a, a->place.x, y);
    PASS_CELLS(a, 0);
    return 0;
}

// 0802B590
FollowAction *create_follow_partner(const Rule *r) {
    int range = r->value;
    FollowAction *k = ALLOCATE(sizeof *k);
    if (k) {
        k->methods = TABLE_FollowPartnerAction;
        k->range = range;
    }
    return k;
}

// 0802B5B0
WrapAction *create_if_aloft(const WrapRule *r, Actor *a) {
    return create_wrap(r, a, TABLE_IfAloftCondition);
}

// 0802B5D4
void enter_ray_state(void *state, Actor *a) {
    (void)state;
    start_state(a);
    SET_ANIMATION(a, 20);
}

// 0802B5EA
void tick_ray_state(void *state, Actor *a) {
    (void)state;
    int t = ++a->timer;
    if (t < 16) {
        a->frame = t >> 3;
        if (a->timer != 8 || LARGEST_FREE() < RAY_BYTES)
            return;
        Point at = beside(a, RAY_POINTS);
        ADD_ACTOR(create_ray(0, &at, a->direction, a));
    } else if (t > 64) {
        a->frame = 2;
        if (a->timer >= 72)
            CHANGE_STATE(a, STATE_IDLE);
    }
}

// 0802B684
void start_ray(void *action, Actor *a) {
    (void)action;
    face_player(a);
    SET_ANIMATION(a, 20);
    SET_STATE(a, RAY_STATE);
}

// 0802B6D2
int ray_done(const void *action, const Actor *a) {
    (void)action;
    return a->state != RAY_STATE;
}

// 0802B6E4
void *get_ray_action(void) { return (void *)RAM_ray_action; }

// 0802B700
void *get_action_3064(void) { return (void *)RAM_animation19_action; }

// 0802B708
int tick_random_walk(const WanderAction *k, Actor *a) {
    if (!IN_STATE(a, STATE_WALK))
        CHANGE_STATE(a, STATE_WALK);
    if (RANDOM_TEST(k->chance))
        a->direction = RANDOM_BELOW(4);
    const Point *d = &DIRECTIONS[a->direction];
    Point to = {a->place.x + (d->x * k->speed >> 8), a->place.y + (d->y * k->speed >> 8)};
    PASS_CELLS(a, 1);
    if (FITS_AT(a, &to))
        a->place = to;
    else
        a->direction = RANDOM_BELOW(4);
    PASS_CELLS(a, 0);
    return 0;
}

// 0802B7C6
WanderAction *create_wander(const Rule *r) {
    int chance = r->value, speed = r->value2;
    WanderAction *k = ALLOCATE(sizeof *k);
    if (k)
        *k = (WanderAction){TABLE_WanderAction, speed, chance};
    return k;
}

// 0802B7E8
void enter_energy_state(void *state, Actor *a) {
    (void)state;
    start_state(a);
    SET_ANIMATION(a, 3);
}

// 0802B7FE
void tick_energy_state(void *state, Actor *a) {
    (void)state;
    int t = ++a->timer;
    if (t >= 32) {
        CHANGE_STATE(a, STATE_IDLE);
        return;
    }
    a->frame = t >> 4;
    if (a->timer != 16)
        return;
    Point at;
    FRONT_POINT(&at, a);
    LAUNCH_ENERGY_SHOT(&at, a, 1);
}

// 0802B844
void start_energy(void *action, Actor *a) {
    (void)action;
    face_player(a);
    SET_STATE(a, ENERGY_STATE);
}

// 0802B88A
int energy_done(const void *action, const Actor *a) {
    (void)action;
    return a->state != ENERGY_STATE;
}

// 0802B89C
void *get_energy_action(void) { return (void *)RAM_energy_action; }

// 0802B8B4
void *get_action_3070(void) { return (void *)RAM_animation18_to3_action; }

// 080188CA
int chance_reaction(const Definition *d, ActorA *a, void *hit) {
    if (!CALL(int (*)(uint32_t), (ROM_random_test | 1))(d->value))
        return 0;
    const Definition *child = d->children[0];
    return child->receive(child, a, hit);
}

// 080189E8
void *create_defeat_action(const Definition *d) {
    return new_action(TABLE_DefeatAction, (uint32_t)d);
}
