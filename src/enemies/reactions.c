// Disappearance, withdrawal of the map, retreat, reinforcements and response to the shots.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Rule Rule;

typedef void (*SetNumber)(void *, int);
typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int32_t x, y, z;
} Point3;
typedef struct {
    int32_t count;
} Animation;

typedef struct {
    uint8_t unknown0[8];
    uint8_t width, height; // +08: ground grip
    uint8_t unknown10[74];
    const Animation *animations[]; // +54
} Sheet;

struct Actor {
    uintptr_t methods;         // +000
    int32_t depth;             // +004
    uint8_t flags, pad9[3];    // +008
    uint16_t tile, tile_bytes; // +00C
    uint8_t direction, frame;  // +010: 0 low, 1 high, 2 left, 3 right
    uint16_t timer;            // +012
    void *state;               // +014
    uint8_t unknown18[0x20];
    const uint8_t *remap; // +038: color conversion
    uint8_t unknown3c[0x14];
    const Animation *animation; // +050
    uint8_t unknown54[4];
    const Sheet *sheet; // +058: chart
    uint8_t unknown5c[0x10];
    int32_t screen_x, screen_y; // +06C
    uint8_t unknown74[0x100];
    int16_t offset_x, offset_y; // +174: image shift
    uint8_t unknown178[0x14];
    uint8_t commands[8]; // +18C
    uint8_t unknown194[12];
    Point place; // +1A0: in 1/256 of pixel
    uint8_t unknown1a8[0x24];
    int32_t vulnerable; // +1CC
    uint8_t unknown1d0[0x20];
    Actor *followers, *leader; // +1F0
    Actor *next, *previous;    // +1F8: followers of the same leader
    int32_t unknown200;
    int32_t follower_count; // +204
};

typedef struct {
    uint8_t direction, pad1[3];
    int32_t scale;      // +04: out of 1024
    const void *attack; // +08
    void *source;       // +0C
    int32_t critical;   // +10
    uint32_t raw;
    int32_t damage; // +18: × 1024
} Hit;

// Message 0: A hit on a map area.
typedef struct {
    uint8_t kind, pad1[3];
    Rect area;    // +04
    Hit hit;      // +14
    void *sender; // +30
} Strike;

// Order given following orders from an actor: turning to someone.
typedef struct {
    uintptr_t methods;
    void *next;
    const Actor *target;
} FaceCommand;

struct Rule {
    void *(*create)(const Rule *, Actor *);
    uintptr_t answer, died;
};

typedef struct {
    Rule rule;
    int32_t speed;
    int32_t x, y;
} GoRule; // +0C; place in pixels
typedef struct {
    Rule rule;
    int32_t speed;
} BackAwayRule;

typedef struct {
    uintptr_t methods;
    int32_t speed;    // +04
    int32_t unknown8; // +08: 50
    uint32_t unknownc[2];
    int32_t unknown14;
    uint8_t turn, pad19[3]; // +18: 0-7, see 0803BB48
    Point target;           // +1C: in 1/256 of pixel
} GoAction;

typedef struct {
    uintptr_t methods;
    int32_t speed;
} BackAwayAction;
typedef struct {
    uintptr_t methods;
    int32_t wait;
} SummonAction;

typedef struct {
    uintptr_t methods;
    int32_t hit;   // +04: the last shot was
    uint16_t wait; // +08
    int32_t armed; // +0C
} CounterAction;

// Actor States.
typedef struct {
    uintptr_t methods;
    uint32_t unknown4;
    int32_t fired;
} RocketState;

typedef struct {
    uintptr_t methods;
    void *object;
} HoldState;

// Placement of an enemy, such as create_enemy (0800F68C) the bed.
typedef struct {
    uint32_t unknown0[2];
    int32_t kind;              // +08
    int16_t x, y;              // +0C
    int32_t sheet;             // +10
    uintptr_t finish, path[2]; // +14
} Placement;

typedef struct {
    uint8_t unknown0[28];
} Definition;

typedef struct {
    Point3 eye;           // +00
    int32_t angle, pitch; // +0C: heading, inclination
    int32_t farthest;     // +14: depth beyond which nothing is shown
    Rect view;            // +18: in pixels
    uint8_t unknown28[0x1C];
    int32_t matrix[6];   // +44: plane; 0 to 3 rotation, 4 and 5 translation
    int32_t matrix3[12]; // +5C: space
    uint8_t unknown8c[0x20];
    const uint32_t *shot_cells; // +AC: free boxes for shooting
} Display;

typedef struct {
    int32_t count;
    void *items[];
} ActorList;
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define SEND(a, kind, m) METHOD(int (*)(void *, int, void *), a, 36)(a, kind, m)
#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define SHOW_STATE_FRAME(a, n, frame) METHOD(void (*)(void *, int, int), a, 48)(a, n, frame)
#define PASS_CELLS(a, on) METHOD(SetNumber, a, 72)(a, on) // his own cells no longer bother him
#define FITS_AT(a, p) METHOD(int (*)(void *, const Point *), a, 84)(a, p)
enum { DOWN, UP, LEFT, RIGHT };

// Animation rangs in the graphic sheet.
enum {
    ANIMATION_STAND,
    ANIMATION_WALK,
    ANIMATION_PUFF = 3,
    ANIMATION_STRIKE = 4,
    ANIMATION_ACT = 18,
    ANIMATION_FROZEN = 21,
};

#define STATE_IDLE 0
#define STATE_STRIKE 4
enum {
    MESSAGE_STRIKE = 0,
    MESSAGE_HAS_SHEET = 5,
    MESSAGE_FRAME = 12,
    MESSAGE_HIDE_TIME = 28,
    MESSAGE_SHOT_BACK,
    MESSAGE_SHOT_IGNORED
};
#define DISPLAY ((const Display *)RAM_display)
#define ACTORS ((void *)RAM_actors)
#define ACTIVE_ACTORS ((const ActorList *)(RAM_actors + 4))
#define TARGET (*(Actor **)RAM_target) // Character targeted by enemies
#define PLAYER (*(Actor **)RAM_player)
#define EFFECTS RAM_sound_effects // 03003898 + 0x5C4
#define DEFINITIONS ((const Definition *)DATA_definitions)
#define SOUND(n) (DATA_sound + 12 * (n))
enum {
    SOUND_DRAIN = 19,
    SOUND_MOVE = 39,
    SOUND_CHOOSE,
    SOUND_HIT = 48,
    SOUND_SWING = 62,
    SOUND_PUFF
};
#define ACT_ONCE ((void *)RAM_hovering)
#define VANISH_ACTION ((void *)RAM_vanish_action)
#define APPEAR_ACTION ((void *)RAM_appear_action)
#define PUFFING ((void *)RAM_puffing_0030e0)
#define PUFF_ACTION ((void *)RAM_puff_action_0030e4)
#define ROCKET_ACTION ((void *)RAM_rocket_action_0030e8)
#define DROP_IN_ACTION ((void *)RAM_drop_in_action)
#define REMOVE_FROM_MAP_ACTION ((void *)RAM_remove_from_map_action)
#define WALKING_BACK ((void *)RAM_walking_back)
#define HOLDING ((HoldState *)RAM_holding)
#define HOLD_ACTION ((void *)RAM_hold_action)
#define LEAVE_GROUP_ACTION ((void *)RAM_leave_group_action)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define COPY_BYTES(to, from, bytes)                                                                \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define DIVIDE(by, value) CALL(int (*)(int, int), ROM_divide)(by, value)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define PLAY(n)                                                                                    \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, SOUND(n), 64, 0)
#define STOP(n)                                                                                    \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_stop_exact_effect)(EFFECTS, SOUND(n), 64, 0)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define FIRST_RESPONSE(kind, m)                                                                    \
    CALL(void *(*)(void *, int, const void *), ROM_first_response)(ACTORS, kind, m)
#define LARGEST_FREE() CALL(int (*)(const void *), ROM_largest_free_tiles)(ACTORS)
#define PLACE_CLEAR(at, size)                                                                      \
    CALL(int (*)(const Display *, const Point *, const uint8_t *), ROM_box_clear_third)            \
    (DISPLAY, at, size)
#define ACTOR_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds)(out, a)
#define HIT_BOX(out, a) CALL(void (*)(Rect *, const Actor *), ROM_hit_box)(out, a)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_STATE(a, state) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, state)
#define REST(a) CALL(void (*)(Actor *), ROM_rest_actor)(a)
#define IS_RESTING(a) CALL(int (*)(const Actor *), ROM_is_resting)(a)
#define CHANGE_SHEET(a, sheet) CALL(void (*)(Actor *, const Sheet *), ROM_change_sheet)(a, sheet)
#define FIND_SHEET(n) CALL(const Sheet *(*)(int), ROM_actor_sheet)(n)
#define CREATE_ENEMY(p, d)                                                                         \
    CALL(Actor *(*)(void *, const Placement *, const Definition *, int), ROM_create_enemy)         \
    (0, p, d, -1)
#define TICK_ONCE(s, a) CALL(void (*)(void *, Actor *), ROM_tick_once)(s, a)
#define TICK_FACE(command, commands)                                                               \
    CALL(void (*)(FaceCommand *, void *), ROM_tick_face_actor)(command, commands)
#define TICK_GO(s, a) CALL(void (*)(GoAction *, Actor *), ROM_tick_going)(s, a)
#define CREATE_ROCKET(at, direction, a)                                                            \
    CALL(void *(*)(void *, const Point *, int, Actor *), ROM_create_rocket)(0, at, direction, a)
#define CREATE_HELD_SHOT(at, direction, a)                                                         \
    CALL(void *(*)(void *, const Point *, int, Actor *), ROM_create_ray)(0, at, direction, a)
#define SPAWN_PUFF(at, a) CALL(void (*)(const Point *, Actor *), ROM_spawn_puff)(at, a)

// Graphics: ghost erased, then visible.
enum {
    SHEET_GHOST_FADED = 94,
    SHEET_GHOST = 96,
    SHEET_PHANTOM_FADED = 219,
    SHEET_PHANTOM,
    SHEET_POLTERGEIST_FADED = 228,
    SHEET_POLTERGEIST,
};

ALWAYS int magnitude(int v) { return v < 0 ? -v : v; }

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

ALWAYS Point pixels_from(const Actor *a, const Point *offset) {
    return (Point){(a->place.x >> 8) + offset->x, (a->place.y >> 8) + offset->y};
}

// Turns towards the player, without going through subsequent commands.
ALWAYS void face_player(Actor *a) {
    FaceCommand face = {TABLE_FaceActorCommand, 0, PLAYER};
    TICK_FACE(&face, a ? a->commands : 0);
}

// Middle of the right-of-way to the ground.
ALWAYS Point ground_centre(const Actor *a) {
    Rect r;
    ACTOR_BOUNDS(&r, a);
    return centre(&r);
}

ALWAYS int try_place(Actor *a, Point p) {
    if (!FITS_AT(a, &p))
        return 0;
    a->place = p;
    return 1;
}

ALWAYS int is_listed(const ActorList *list, const void *object) {
    for (int i = 0, count = list->count; i < count; i++)
        if (list->items[i] == object)
            return 1;
    return 0;
}

// 0802E036
void *vanish_action(void) { return VANISH_ACTION; }

// 0802E040
int tick_appear(void *s, Actor *a) {
    (void)s;
    if (IS_RESTING(a)) {
        const Sheet *sheet = a->sheet;
        if (sheet == FIND_SHEET(SHEET_GHOST_FADED))
            sheet = FIND_SHEET(SHEET_GHOST);
        else if (sheet == FIND_SHEET(SHEET_PHANTOM_FADED))
            sheet = FIND_SHEET(SHEET_PHANTOM);
        else if (sheet == FIND_SHEET(SHEET_POLTERGEIST_FADED))
            sheet = FIND_SHEET(SHEET_POLTERGEIST);
        CHANGE_SHEET(a, sheet);
    }
    return IS_RESTING(a);
}

// 0802E09E
void *appear_action(void) { return APPEAR_ACTION; }

// 0802E0A8
int tick_go_to_place(GoAction *s, Actor *a) {
    TICK_GO(s, a);
    return magnitude(s->target.x - a->place.x) < 8 << 8 &&
           magnitude(s->target.y - a->place.y) < 8 << 8;
}

// 0802E104
GoAction *create_go_to_place(const GoRule *rule) {
    int speed = rule->speed, x = rule->x, y = rule->y;
    GoAction *s = ALLOCATE(sizeof *s);
    if (s) {
        s->unknown8 = 50;
        s->speed = speed;
        s->unknown14 = 0;
        s->methods = TABLE_GoToPlaceAction;
        s->target = (Point){x << 8, y << 8};
    }
    return s;
}

// 0802E130
void enter_short_puff(void *s, Actor *a) {
    (void)s;
    a->timer = 0;
    a->flags = 0x38;
    a->frame = 0;
    SET_ANIMATION(a, ANIMATION_PUFF);
}

// 0802E146
void tick_short_puff(void *s, Actor *a) {
    (void)s;
    if (++a->timer >= 48) {
        CHANGE_STATE(a, STATE_IDLE);
        return;
    }
    a->frame = a->timer >> 2;
    if (a->frame > 2)
        a->frame = 2;
    Point at = pixels_from(a, (const Point *)DATA_in_tick_short_puff + a->direction);
    SPAWN_PUFF(&at, a);
}

// 0802E1BA
void leave_short_puff(void) { STOP(SOUND_PUFF); }

// 0802E1D8
void start_short_puff(void *s, Actor *a) {
    (void)s;
    face_player(a);
    SET_ANIMATION(a, ANIMATION_PUFF);
    SET_STATE(a, PUFFING);
    PLAY(SOUND_PUFF);
}

// 0802E242
int tick_short_puff_action(void *s, const Actor *a) {
    (void)s;
    return a->state != PUFFING;
}

// 0802E254
void *short_puff_action(void) { return PUFF_ACTION; }

// 0802E278
void tick_missile_state(RocketState *s, Actor *a) {
    TICK_ONCE(s, a);
    if (a->frame != 2 || s->fired || LARGEST_FREE() < 128)
        return;
    Point at = pixels_from(a, (const Point *)DATA_in_tick_missile_state + a->direction);
    ADD_ACTOR(CREATE_ROCKET(&at, a->direction, a));
    s->fired = 1;
}

// 0802E2F2
void *rocket_action(void) { return ROCKET_ACTION; }

// 0802E300
int tick_drop_in(void *s, Actor *a) {
    (void)s;
    if (a->sheet->animations[ANIMATION_ACT] != a->animation) {
        SET_ANIMATION(a, ANIMATION_ACT);
        SET_STATE(a, ACT_ONCE);
    }
    if (a->offset_y >= 0)
        return 1;
    a->offset_y++;
    return 0;
}

// 0802E33A
void *drop_in_action(void) { return DROP_IN_ACTION; }

// 0802F21C
void *remove_from_map_action(void) { return REMOVE_FROM_MAP_ACTION; }

// 0802F224
void tick_walk_back(void *s, Actor *a) {
    (void)s;
    int time = a->timer - 1;
    if (time < 0)
        time = a->animation->count * 8 - 1;
    a->timer = time;
    a->frame = time >> 3;
}

// 0802F23A
int tick_back_away_facing(BackAwayAction *s, Actor *a) {
    Actor *target = TARGET;
    if (!target)
        return 1;
    Point to = ground_centre(target), from = ground_centre(a);
    int dx = to.x - from.x, dy = to.y - from.y, longest;
    if (magnitude(dx) > magnitude(dy)) {
        longest = magnitude(dx);
        a->direction = dx < 0 ? LEFT : RIGHT;
        dy = -dy;
    } else {
        longest = magnitude(dy);
        a->direction = dy < 0 ? UP : DOWN;
        dx = -dx;
    }
    if (!longest)
        return 0;
    if (a->state != WALKING_BACK) {
        SET_ANIMATION(a, ANIMATION_WALK);
        SET_STATE(a, WALKING_BACK);
    }
    PASS_CELLS(a, 1);
    int x = DIVIDE(longest << 8, ((dx << 8) * s->speed >> 8) << 8);
    int y = DIVIDE(longest << 8, ((dy << 8) * s->speed >> 8) << 8);
    int moved = try_place(a, (Point){a->place.x - x, a->place.y - y}) ||
                try_place(a, (Point){a->place.x - (dx < 0 ? -s->speed : s->speed), a->place.y}) ||
                try_place(a, (Point){a->place.x, a->place.y - (dy < 0 ? -s->speed : s->speed)});
    PASS_CELLS(a, 0);
    return !moved;
}

// 0802F434
BackAwayAction *create_back_away_facing(const BackAwayRule *rule) {
    int speed = rule->speed;
    BackAwayAction *s = ALLOCATE(sizeof *s);
    if (s)
        *s = (BackAwayAction){TABLE_BackAwayFacingAction, speed};
    return s;
}

// 0802F458
int summon_follower(SummonAction *s, Actor *a) {
    enum { SUMMONED_KIND = 24, SUMMONED_SHEET = 87 };
    (void)s;
    const Point offsets[2] = {{0, 0}, {16 * 256, -8 * 256}};
    const Point *offset = &offsets[RANDOM_BELOW(2)];
    Point at = {a->place.x + offset->x, a->place.y + offset->y};
    PASS_CELLS(a, 1);
    if (!PLACE_CLEAR(&at, &FIND_SHEET(SUMMONED_SHEET)->width)) {
        PASS_CELLS(a, 0);
        return 0;
    }
    Placement placement;
    COPY_BYTES(&placement, (const void *)DATA_in_summon_follower, sizeof placement);
    placement.x = at.x >> 8;
    placement.y = at.y >> 8;
    Actor *new = CREATE_ENEMY(&placement, &DEFINITIONS[SUMMONED_KIND]);
    ADD_ACTOR(new);
    new->leader = a;
    if (!a->followers) {
        a->followers = new;
    } else {
        Actor *last = a->followers;
        while (last->next)
            last = last->next;
        last->next = new;
        new->previous = last;
    }
    PASS_CELLS(a, 0);
    return 1;
}

// 0802F570
void enter_summon(SummonAction *s, Actor *a) {
    s->wait = 120;
    a->follower_count = 0;
}

// 0802F580
int tick_summon(SummonAction *s, Actor *a) {
    if (a->follower_count == 8) {
        s->wait = 480;
        return 0;
    }
    if (s->wait)
        s->wait--;
    if (!s->wait && summon_follower(s, a)) {
        a->follower_count++;
        s->wait = 120;
    }
    return 0;
}

// 0802F5C2
void leave_summon(void) {}

// 0802F5C4
SummonAction *create_summon(void) {
    SummonAction *s = ALLOCATE(sizeof *s);
    if (s)
        s->methods = TABLE_SummonAction;
    return s;
}

// 0802F5EC
void enter_held_shot(void *s, Actor *a) {
    (void)s;
    a->timer = 0;
    a->flags = 0x38;
    a->frame = 0;
}

// 0802F5F8
void tick_held_shot(void *s, Actor *a) {
    (void)s;
    if (++a->timer >= 16) {
        if (!is_listed(ACTIVE_ACTORS, HOLDING->object))
            CHANGE_STATE(a, STATE_IDLE);
        return;
    }
    a->frame = a->timer >> 3;
    if (a->timer != 1 || LARGEST_FREE() < 128)
        return;
    Point at = pixels_from(a, (const Point *)DATA_in_tick_held_shot + a->direction);
    HOLDING->object = CREATE_HELD_SHOT(&at, a->direction, a);
    ADD_ACTOR(HOLDING->object);
}

// 0802F6A8
void start_held_shot(void *s, Actor *a) {
    (void)s;
    face_player(a);
    SET_ANIMATION(a, ANIMATION_ACT);
    SET_STATE(a, HOLDING);
}

// 0802F6F6
int tick_held_shot_action(void *s, const Actor *a) {
    (void)s;
    return a->state != HOLDING;
}

// 0802F708
void *held_shot_action(void) { return HOLD_ACTION; }

// 0802F724
int tick_leave_group(void *s, Actor *a) {
    (void)s;
    if (a->leader)
        a->leader->follower_count--;
    return 1;
}

// 0802F742
void *leave_group_action(void) { return LEAVE_GROUP_ACTION; }

// 0802F74C
void enter_counter(CounterAction *s, Actor *a) {
    Actor *target = TARGET;
    if (!target || !target->vulnerable)
        return;
    SHOW_STATE_FRAME(a, STATE_STRIKE, 0);
    s->armed = 1;
    s->wait = 60;
}

// 0802F77C
int counter_strike(CounterAction *s, Actor *a) {
    Actor *target = TARGET;
    if (!target || !target->vulnerable)
        return 0;
    PLAY(SOUND_SWING);
    Rect theirs, own;
    HIT_BOX(&theirs, target);
    HIT_BOX(&own, a);
    Point from = centre(&own), to = centre(&theirs);
    int dx = to.x - from.x, dy = to.y - from.y;
    Strike m;
    if (magnitude(dx) > magnitude(dy)) {
        m.area.top = from.y;
        m.area.bottom = own.bottom + 3;
        if (dx > 0) {
            a->direction = RIGHT;
            m.area.left = from.x;
            m.area.right = own.right + 3;
        } else {
            a->direction = LEFT;
            m.area.left = own.left - 4;
            m.area.right = from.x;
        }
    } else {
        Rect ground;
        ACTOR_BOUNDS(&ground, a);
        m.area.left = ground.left;
        m.area.right = ground.right;
        m.area.top = own.top;
        if (dy > 0) {
            a->direction = DOWN;
            m.area.bottom = own.bottom - 6;
        } else {
            a->direction = UP;
            m.area.bottom = ground.top;
        }
    }
    m.hit.source = a;
    m.hit.direction = a->direction;
    m.hit.attack = (const void *)DATA_touch_attack;
    m.hit.scale = 1024;
    m.kind = 0;
    m.sender = a;
    s->hit = SEND(target, MESSAGE_STRIKE, &m);
    if (s->hit)
        PLAY(RANDOM_BELOW(2) + SOUND_HIT);
    CHANGE_STATE(a, STATE_STRIKE);
    return 1;
}

// 0802F8DA
int tick_counter(CounterAction *s, Actor *a) {
    if (s->armed) {
        if (s->wait)
            s->wait--;
        if (!s->wait)
            s->armed = 1 - counter_strike(s, a);
    }
    return a->sheet->animations[ANIMATION_STRIKE] != a->animation;
}

// 0802F918
CounterAction *create_counter(void) {
    CounterAction *s = ALLOCATE(sizeof *s);
    if (s)
        s->methods = TABLE_CounterAction;
    return s;
}

// 0802FF28
void enter_shrug(void *s, Actor *a) {
    (void)s;
    a->timer = 0;
    a->flags = 0x38;
    a->frame = 2;
}

// 0802FF36
void tick_shrug(void *s, Actor *a) {
    (void)s;
    if (++a->timer != 4)
        return;
    a->frame = 4;
    REST(a);
}

// 0802FF50
void *shrug_action(void) { return (void *)RAM_shrug_action; }

// 0802FF54
int ignore_shots(const Rule *rule, Actor *a) {
    (void)rule;
    FIRST_RESPONSE(MESSAGE_SHOT_IGNORED, a);
    return 1;
}

// 0802FF70
void enter_two_frames(void *s, Actor *a) {
    (void)s;
    a->timer = 0;
    a->flags = 0x38;
    a->frame = 0;
}

// 0802FF7C
void tick_two_frames(void *s, Actor *a) {
    (void)s;
    if (a->timer < 8) {
        a->frame = a->timer >> 2;
        a->timer++;
    } else {
        REST(a);
    }
}

// 0802FF96
void *two_frames_action(void) { return (void *)RAM_two_frames_action; }

// 0802FFA0
void enter_send_back(void *s, Actor *a) {
    (void)s;
    a->timer = 0;
    a->flags = 0x38;
    a->frame = 2;
}

// 0802FFAE
void tick_send_back(void *s, Actor *a) {
    (void)s;
    if (a->timer >= 12)
        return;
    a->frame = (a->timer >> 2) + 2;
    if (a->frame == 4) {
        a->frame = 1;
        REST(a);
    }
    a->timer++;
}

// 0802FFD8
void *send_back_action(void) { return (void *)RAM_send_back_action; }

// 0802FFDC
int send_back_shots(const Rule *rule, Actor *a) {
    (void)rule;
    FIRST_RESPONSE(MESSAGE_SHOT_BACK, a);
    return 1;
}

// 0802FFF8
void *animation_14_action(void) { return (void *)RAM_animation14_action; }
