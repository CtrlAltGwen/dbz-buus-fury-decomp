// Spopovich and Yamu: hold the player and steal his energy.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Command Command;
typedef struct Rule Rule;
typedef struct RuleA RuleA;

typedef struct {
    int32_t x, y;
} Point;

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
    uint8_t unknown28[28];
    const uint8_t *remap; // +56: color conversion
    uint8_t unknown60[20];
    const Animation *animation; // +80
    uint8_t unknown84[4];
    const Sheet *sheet; // +88: chart
    uint8_t unknown92[16];
    int32_t screen_x; // +108
    int32_t screen_y; // +112
    uint8_t unknown116[256];
    int16_t offset_x;    // +372: image shift
    int16_t offset_y;    // +374: image shift
    Point shadow_offset; // +376
    uint8_t unknown384[12];
    union {
        Commands commands;          // +396
        uint8_t commands_bytes8[8]; // +396
    };
    uint8_t unknown404[12];
    union {
        Point place; // +416: in 1/256 of pixel
        struct {
            int32_t x; // +416: 1/256 of pixel
            int32_t y; // +420: 1/256 of pixel
        };
    };
    int32_t z; // +424: 1/256 of pixel
    uint8_t unknown428[28];
    int32_t guarding;   // +456
    int32_t vulnerable; // +460
    uint8_t unknown464[20];
    int32_t order; // +484: here, not asked to a ring (0: none); elsewhere, stage of the fight
    uint8_t unknown488[8];
    Actor *followers; // +496
    Actor *leader;    // +500
    Actor *next;      // +504: followers of the same leader
    Actor *previous;  // +508: followers of the same leader
    uint8_t unknown512[4];
    int32_t safe_time; // +516: images before a piece of enemy with rings becomes vulnerable again
    uint8_t unknown520[28];
};
_Static_assert(sizeof(Actor) == 548, "Actor");

// Behavioural rule: creates an action for an actor, or responds to a blow.
struct Rule {
    uintptr_t create;  // +0
    uintptr_t receive; // +4
    uintptr_t finish;  // +8
    int32_t value;     // +12
};
_Static_assert(sizeof(Rule) == 16, "Rule");

typedef void (*SetNumber)(void *, int);
typedef int (*AskNumber)(void *, int);
typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    uintptr_t methods;
} Object;

typedef struct {
    Actor actor;
    uint8_t unknown224[8];
    Object *
        form; // +22C: its +0 method (form, player) recalculates the characteristics, including speeds
    uint8_t unknown230[8];
    int32_t walk_speed, dash_speed; // +238
} Player;

typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;

typedef struct {
    uintptr_t methods;
    Actor *yamu;         // +4: found by his card
    int32_t efforts;     // +8
    Point from;          // +12: player's place before taking
    uint8_t phase, left; // +20: 0 held, 1 released; images before the end
} HoldAction;

// Player's position in relation to the enemy: Static local variable, filled in first passage.
typedef struct {
    int32_t ready;
    Point offset;
} HoldPlace;

typedef struct {
    uintptr_t methods;
    int32_t speed;  // +4: 1/256 of pixel per image
    int32_t detour; // +8: no remaining side, negative left or top
} ChaseAction;

typedef void (*Void1)(void *);

typedef struct {
    uint8_t flags; // +00: bit 0 present, bit 1 can be chosen
    uint8_t unknown1[19];
    uint8_t form; // +14: FORMS line
    uint8_t unknown15;
    int16_t hp, max_hp, ep, max_ep; // +16
    uint8_t unknown1e[74];
} Member;

typedef struct {
    uint8_t unknown0[8];
    uint8_t width, height; // +08: ground grip
    uint8_t unknown10[74];
    const Animation *animations[]; // +54
} SheetB;

struct RuleA {
    void *(*create)(const RuleA *, Actor *);
    uintptr_t answer, died;
};

typedef struct {
    RuleA rule;
    const RuleA *inner;
} PartnerRule;
typedef struct {
    uintptr_t methods;
    void *inner;
    uint32_t unknown8;
} PartnerAction;
typedef struct {
    uintptr_t methods;
} Path;
typedef struct {
    uint32_t head;
    int16_t x, y;
    uint16_t speed;
} PathCommand;

typedef struct {
    uintptr_t methods;
    Actor *partner;          // +04
    int32_t ready;           // +08: a free space is found
    Point place;             // +0C: in 1/256 of pixel
    uint8_t phase, pad15[3]; // +14
    Path *path;              // +18
    int32_t floor;           // +1C: EP where the flight stops
    uint8_t timer, pad21[3]; // +20
} DrainAction;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define IN_STATE(a, n) METHOD(AskNumber, a, 52)(a, n)
#define PASS_CELLS(a, on) METHOD(SetNumber, a, 72)(a, on) // his own cells no longer bother him
#define FITS_AT(a, place) METHOD(int (*)(void *, const Point *), a, 84)(a, place)
#define STATE_STAND 0
#define STATE_WALK 1
#define STATE_HURT 9
#define KEY_ARROWS 0xF0
#define ACTORS ((uint8_t *)RAM_actors)
#define KEYS ((const Keys *)RAM_input)
#define PLAYER (*(Player **)RAM_player)
#define TARGET (*(Actor **)RAM_target) // Character targeted by enemies
#define IDLE ((void *)RAM_idle_001b00) // waiting state on a fixed image
#define FIND_SHEET(n) CALL(const Sheet *(*)(int), ROM_actor_sheet)(n)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define FIRST_RESPONSE(kind, m)                                                                    \
    CALL(int (*)(void *, int, const void *), ROM_first_response)(ACTORS, kind, m)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define DIVIDE(by, value) CALL(int (*)(int, int), ROM_divide)(by, value)
#define ACTOR_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds)(out, a)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_ACTOR_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define SHOWS_STATE(a, n) CALL(int (*)(const Actor *, int), ROM_shows_state)(a, n)

// At least `count` presses on these keys during the last `frames` images.
#define PRESSED_OFTEN(keys, mask, count, frames)                                                   \
    CALL(int (*)(const Keys *, int, int, int), ROM_pressed_often)(keys, mask, count, frames)

#define YAMU_SHEET 303
#define EFFORTS 5
#define HOLD_PLACE ((HoldPlace *)RAM_hold_place)
#define MEMBER_OF(a) METHOD(Member *(*)(void *), a, 128)(a)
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

#define STATE_DRAIN 9 // role derived from energy flight action only
enum {
    MESSAGE_STRIKE = 0,
    MESSAGE_HAS_SHEET = 5,
    MESSAGE_FRAME = 12,
    MESSAGE_HIDE_TIME = 28,
    MESSAGE_SHOT_BACK,
    MESSAGE_SHOT_IGNORED
};
enum { DRAIN_COMING, DRAIN_RUNNING, DRAIN_ENDING };
#define PLAYER_B (*(Actor **)RAM_player)
#define EFFECTS RAM_sound_effects // 03003898 + 0x5C4
#define SOUND(n) (DATA_sound + 12 * (n))
enum {
    SOUND_DRAIN = 19,
    SOUND_MOVE = 39,
    SOUND_CHOOSE,
    SOUND_HIT = 48,
    SOUND_SWING = 62,
    SOUND_PUFF
};
#define ACT_THEN_REST ((void *)RAM_act_then_rest) // animation 18, then rest
#define DRAINING ((void *)RAM_draining)
#define PLAY(n)                                                                                    \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, SOUND(n), 64, 0)
#define FIRST_RESPONSE_B(kind, m)                                                                  \
    CALL(void *(*)(void *, int, const void *), ROM_first_response)(ACTORS, kind, m)
#define SET_STATE(a, state) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, state)
#define CREATE_PATH(command, a)                                                                    \
    CALL(Path *(*)(const PathCommand *, Actor *), ROM_create_own_path)(command, a)
#define SHEET_SPOPOVICH 252
#define END_PATH(path) METHOD(Void1, path, 4)(path)
#define FOLLOW_PATH(path, a) METHOD(int (*)(void *, Actor *), path, 8)(path, a)
ALWAYS int absolute(int v) { return v < 0 ? -v : v; }

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

ALWAYS void move_to(Actor *a, const Point *p) {
    a->x = p->x;
    a->y = p->y;
}

// The player takes over his seat and Spopovich moves to the wounded state.
static void let_go(HoldAction *k, Actor *a) {
    move_to(&PLAYER->actor, &k->from);
    CHANGE_STATE(PLAYER, STATE_STAND);
    CHANGE_STATE(a, STATE_HURT);
    k->phase = 1;
    k->left = 60;
}

ALWAYS int try_place(Actor *a, int x, int y) {
    Point p = {x, y};
    if (!FITS_AT(a, &p))
        return 0;
    move_to(a, &p);
    return 1;
}

ALWAYS int part_of(int d, int speed, int distance) {
    return DIVIDE(distance * 256, (d * 256 * speed >> 8) * 256);
}

ALWAYS int try_beside_partner(DrainAction *s, Actor *a, int offset) {
    s->place = s->partner->place;
    s->place.x += offset;
    s->place.y += 1 << 8;
    if (!FITS_AT(a, &s->place))
        return 0;
    PASS_CELLS(a, 0);
    return 1;
}

// ---------------------------------------------------------------------------
// Spopovich holds the player while Yamu acts (table 0804B1E0).

// 0802C4C8
void begin_hold(HoldAction *k, Actor *a) {
    k->from = (Point){PLAYER->actor.x, PLAYER->actor.y};
    if (!HOLD_PLACE->ready) {
        HOLD_PLACE->ready = 1;
        HOLD_PLACE->offset = (Point){8 * 256, -16 * 256};
    }
    SET_ANIMATION(&PLAYER->actor, 20);
    PLAYER->actor.frame = 0;
    SET_ACTOR_STATE(&PLAYER->actor, IDLE);
    Point p = {a->x + HOLD_PLACE->offset.x, a->y + HOLD_PLACE->offset.y};
    move_to(&PLAYER->actor, &p);
    PLAYER->actor.flags--;
    k->efforts = 0;
    k->left = 0;
    k->phase = 0;
    k->yamu = (Actor *)FIRST_RESPONSE(5, FIND_SHEET(YAMU_SHEET));
}

// 0802C564
__attribute__((noipa)) int tick_held(HoldAction *k, Actor *a) {
    if (IN_STATE(k->yamu, STATE_HURT)) {
        let_go(k, a);
        return 0;
    }
    if (SHOWS_STATE(k->yamu, 17))
        return 0;
    if (KEYS->pressed & KEY_ARROWS)
        PLAYER->actor.frame ^= 1;
    if (PRESSED_OFTEN(KEYS, KEY_ARROWS, 20, 90) && ++k->efforts == EFFORTS)
        let_go(k, a);
    return 0;
}

// 0802C630
int tick_released(HoldAction *k) { return k->left-- == 0; }

// 0802C644
int tick_hold(HoldAction *k, Actor *a) {
    if (!k->yamu)
        return 1;
    switch (k->phase) {
    case 0:
        return tick_held(k, a);
    case 1:
        return k->left-- == 0;
    }
    return 1;
}

// 0802C672
HoldAction *create_hold(void) {
    HoldAction *k = ALLOCATE(sizeof *k);
    if (k)
        k->methods = TABLE_HoldAction;
    return k;
}

// ---------------------------------------------------------------------------
// Spopovich goes to the target character (table 0804C670).

// 0802CDE8
int tick_chase_around(ChaseAction *k, Actor *a) {
    if (a->frame == 1 || a->frame == 4 || !TARGET)
        return 0;
    Rect other, own;
    ACTOR_BOUNDS(&other, TARGET);
    Point to = centre(&other);
    ACTOR_BOUNDS(&own, a);
    Point from = centre(&own);
    int dx = to.x - from.x, dy = to.y - from.y;
    int wide = absolute(dx), high = absolute(dy), distance;
    if (wide > high) {
        distance = wide;
        a->direction = dx > 0 ? 3 : 2;
    } else {
        distance = high;
        a->direction = dy > 0 ? 0 : 1;
    }
    if (distance < 8)
        return 0;
    if (!IN_STATE(a, STATE_WALK))
        CHANGE_STATE(a, STATE_WALK);
    PASS_CELLS(a, 1);
    int step_x = part_of(dx, k->speed, distance), step_y = part_of(dy, k->speed, distance);
    int moved = 0;
    if (!k->detour)
        moved = try_place(a, a->x + step_x, a->y + step_y) ||
                (absolute(step_x) > 1024 && try_place(a, a->x + step_x, a->y)) ||
                (absolute(step_y) > 1024 && try_place(a, a->x, a->y + step_y));
    if (!moved) {
        if (!k->detour)
            k->detour = RANDOM_BELOW(32) - 16;
        int side = k->speed;
        if (k->detour < 0) {
            side = -side;
            k->detour++;
        } else {
            k->detour--;
        }
        int along_x = wide < high;
        if (!try_place(a, a->x + (along_x ? side : 0), a->y + (along_x ? 0 : side)))
            k->detour = 0;
    }
    PASS_CELLS(a, 0);
    return 0;
}

// 0802D090
ChaseAction *create_chase_around(const Rule *r) {
    int speed = r->value;
    ChaseAction *k = ALLOCATE(sizeof *k);
    if (k) {
        k->methods = TABLE_ChaseAroundAction;
        k->speed = speed;
        k->detour = 0;
    }
    return k;
}

// 0802F944
int partner_is_waiting(void) {
    const Actor *partner = FIRST_RESPONSE_B(MESSAGE_HAS_SHEET, FIND_SHEET(SHEET_SPOPOVICH));
    return partner && partner->state == ACT_THEN_REST && SHOWS_STATE(partner, 18);
}

// 0802F976
PartnerAction *create_partner_action(const PartnerRule *rule, Actor *a) {
    void *inner = rule->inner->create(rule->inner, a);
    PartnerAction *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = TABLE_PartnerCondition;
        s->inner = inner;
    }
    return s;
}

// 0802F9A0
int find_partner(DrainAction *s, Actor *a) {
    enum { BESIDE = 40 << 8 };
    s->partner = FIRST_RESPONSE_B(MESSAGE_HAS_SHEET, FIND_SHEET(SHEET_SPOPOVICH));
    if (!s->partner)
        return 0;
    PASS_CELLS(a, 1);
    s->place = s->partner->place;
    if (a->place.x > s->partner->place.x && try_beside_partner(s, a, BESIDE))
        return 1;
    return try_beside_partner(s, a, -BESIDE);
}

// 0802FA70
int tick_drain_coming(DrainAction *s, Actor *a) {
    if (!s->ready) {
        s->ready = find_partner(s, a);
        if (!s->partner)
            return 1;
        if (s->ready) {
            PathCommand command;
            command.speed = 256;
            command.x = s->place.x >> 8;
            command.y = s->place.y >> 8;
            s->path = CREATE_PATH(&command, a);
        }
    }
    if (IN_STATE(s->partner, STATE_DRAIN)) {
        if (s->path)
            END_PATH(s->path);
        return 1;
    }
    if (!s->ready || !FOLLOW_PATH(s->path, a))
        return 0;
    a->direction = a->place.x > s->partner->place.x ? LEFT : RIGHT;
    s->phase = DRAIN_RUNNING;
    END_PATH(s->path);
    SET_ANIMATION(a, ANIMATION_ACT);
    SET_STATE(a, DRAINING);
    Actor *player = PLAYER_B;
    int ep = MEMBER_OF(player)->ep;
    if (ep > MEMBER_OF(player)->max_ep >> 2) {
        ep = MEMBER_OF(player)->ep;
        s->floor = ep - (MEMBER_OF(player)->max_ep >> 2);
    } else {
        s->floor = 0;
    }
    return 0;
}

// 0802FB9C
int tick_drain_running(DrainAction *s, Actor *a) {
    Actor *player = PLAYER_B;
    if (MEMBER_OF(player)->ep == s->floor) {
        CHANGE_STATE(a, STATE_DRAIN);
        s->phase = DRAIN_ENDING;
        s->timer = 60;
        return 0;
    }
    if (!(++s->timer & 7)) {
        volatile int16_t *ep = &MEMBER_OF(player)->ep;
        int16_t left = *ep - 1;
        do
            *ep = left;
        while (*ep != left); // protected value: written until reread
    }
    if (!(s->timer & 31))
        PLAY(SOUND_DRAIN);
    return 0;
}

// 0802FC3C
int tick_drain_ending(DrainAction *s) { return s->timer-- == 0; }

// 0802FC52
void enter_drain(DrainAction *s) {
    s->ready = 0;
    s->phase = DRAIN_COMING;
    s->path = 0;
}

// 0802FC5C
int tick_drain(DrainAction *s, Actor *a) {
    switch (s->phase) {
    case DRAIN_COMING:
        return tick_drain_coming(s, a);
    case DRAIN_RUNNING:
        return tick_drain_running(s, a);
    case DRAIN_ENDING:
        return s->timer-- == 0;
    }
    return 1;
}

// 0802FC88
void leave_drain(void) {}

// 0802FC8A
DrainAction *create_drain(void) {
    DrainAction *s = ALLOCATE(sizeof *s);
    if (s)
        s->methods = TABLE_DrainAction;
    return s;
}
