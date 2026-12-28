// Conditions of enemy rules: when an action or reaction takes place.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct ActorA ActorA;
typedef struct ChildRule ChildRule;
typedef struct Commands Commands;
typedef struct Condition Condition;
typedef struct Hit Hit;
typedef struct Rule Rule;
typedef struct RuleA RuleA;
typedef struct RuleB RuleB;
typedef struct RuleC RuleC;
typedef struct RuleD RuleD;
typedef struct RuleE RuleE;
typedef struct Sheet Sheet;
typedef struct WrapRule WrapRule;

struct Commands {
    void *first;  // +0: sequence of commands and its actor
    Actor *owner; // +4: sequence of orders and its actor
};
_Static_assert(sizeof(Commands) == 8, "Commands");

typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int32_t count;
} Animation;

struct Sheet {
    uint8_t unknown0[8];
    uint8_t size[2]; // +8: width and height of the right-of-way to the ground
    uint8_t unknown10[74];
    const Animation *animations[20]; // +84
};
_Static_assert(sizeof(Sheet) == 164, "Sheet");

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
    uint8_t unknown92[280];
    int16_t offset_x; // +372: image shift
    int16_t offset_y; // +374: image shift
    uint8_t unknown376[8];
    int32_t rotation; // +384
    uint8_t unknown388[8];
    union {
        Commands commands;           // +396
        uint8_t commands_bytes8[8];  // +396
        uint32_t commands_uword2[2]; // +396: sequence of orders
    };
    uint8_t unknown404[8];
    uint32_t footprint; // +412: right-of-way to the ground, read by 080097C2
    union {
        Point place; // +416: in 1/256 of pixel
        struct {
            int32_t x; // +416: 1/256 pixel; z in 1/1024 for flight routes
            int32_t y; // +420: 1/256 pixel; z in 1/1024 for flight routes
        };
    };
    int32_t z;               // +424: 1/256 pixel; z in 1/1024 for flight routes
    int32_t heading;         // +428: flight view; heading: one turn = 256 × 1024
    uint16_t strength;       // +432
    uint16_t power;          // +434
    uint16_t defense;        // +436
    uint16_t energy_defense; // +438
    uint8_t unknown440[16];
    int32_t guarding;   // +456
    int32_t vulnerable; // +460
    uint8_t side;       // +464: camp copied in the blows
    uint8_t unknown465[19];
    int32_t step;     // +484: number of rules set, increase and compare
    int32_t mark1;    // +488: images of the clock; +1E8 is placed at the creation
    int32_t mark2;    // +492: images of the clock; +1E8 is placed at the creation
    Actor *followers; // +496: first follower, leader
    Actor *leader;    // +500: first follower, leader
    Actor *next;      // +504: in the list of followers
    Actor *previous;  // +508: in the list of followers
    uint8_t unknown512[4];
    int32_t rank; // +516: during action 0804CB80, direction of last hit received: PUSHED; 0, none
    Point home;   // +520: where the enemy was before disappearing
    int32_t mark; // +528: time noted, read by rule 08039876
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

struct Rule {
    union {
        void *(*create)(const Rule *, Actor *); // +0
        uintptr_t create_uintptr_t;             // +0
    };
    union {
        int (*receive)(const Rule *, Actor *, const Hit *); // +4
        uintptr_t receive_uintptr_t;                        // +4
    };
    union {
        void (*finish)(const Rule *, Actor *, const Hit *); // +8
        uintptr_t finish_uintptr_t;                         // +8
    };
    int32_t value; // +12
    union {
        const Rule *child; // +16
        int32_t value2;    // +16
    };
};
_Static_assert(sizeof(Rule) == 20, "Rule");

typedef struct {
    uintptr_t methods;
} Action;

// Action that envelops another, advanced as long as its +20 method is true (080342A8).
struct Condition {
    uintptr_t methods; // +0
    Action *action;    // +4
    int32_t active;    // +8: action entered
    int32_t value;     // +12
};
_Static_assert(sizeof(Condition) == 16, "Condition");

struct ChildRule {
    void *(*create)(const void *, Actor *);
    int (*receive)(const void *, Actor *, const Hit *);
    uintptr_t finish;
};

struct WrapRule {
    uintptr_t create;       // +0
    uintptr_t receive;      // +4
    uintptr_t finish;       // +8
    const ChildRule *child; // +12
};
_Static_assert(sizeof(WrapRule) == 16, "WrapRule");

typedef void (*SetNumber)(void *, int);
typedef int (*AskNumber)(void *, int);
typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    volatile uint8_t level;
    uint8_t max;
} SkillLevel; // level: written and then reread until match

typedef struct {
    uint8_t unknown0[20];
    uint8_t form; // +14: FORMS line
    uint8_t unknown15;
    int16_t hp, max_hp; // +16
    uint8_t unknown1a[20];
    SkillLevel skills[7]; // +2E
    uint8_t unknown3c[44];
} Member;

typedef struct {
    Actor actor;
    uint8_t unknown224[12];
    uint16_t last_arrow, pad232; // +230: last arrow pressed
    int32_t last_arrow_time;     // +234
    int32_t walk_speed;          // +238: in 1/256 of pixel per image
} Player;

typedef struct {
    void *current;
    int8_t index;
    const void *list;
} MotionList; // 0800A93C

typedef struct {
    Actor actor;
    uint8_t unknown224[8];
    MotionList motions; // +22C
    uint8_t unknown238[0x54];
    int32_t health;        // +28C: life points × 1024
    uint8_t hit_direction; // +290: direction of last hit received
} Enemy;

// Rule worthless: the wrapped rule takes its place.
typedef struct {
    void *(*create)(const Rule *, Actor *);
    int (*receive)(const Rule *, Actor *, const Hit *);
    void (*finish)(const Rule *, Actor *, const Hit *);
    const Rule *child; // +0C
} PlainRule;

typedef struct {
    uintptr_t methods;
    void *action;   // +4
    int32_t active; // +8: action entered; set to 0 when entering (080342A8)
} ConditionA;

typedef struct {
    ConditionA base;
    int32_t value;
} ValueCondition; // 16 bytes
typedef struct {
    ConditionA base;
    int32_t fraction, threshold;
} HealthCondition; // 20 bytes
typedef struct {
    uintptr_t methods;
    int32_t value;
} NumberAction;

// Equive: 24 images, two pixels per image, on the side.
typedef struct {
    uintptr_t methods;
    int32_t direction;
} DodgeState; // 0804A758

typedef struct {
    uintptr_t methods;
    DodgeState *state;
} DodgeAction; // 080497B4
typedef struct {
    uintptr_t methods;
    void *next;
    Actor *target;
} FaceCommand; // 0804AE70

// Enemy hung on the player, who loses a life point every 64 images.
typedef struct {
    uintptr_t methods;         // 0804C314
    uint8_t unknown4, pad5[3]; // +4: read by 0800DEB0 (image unscratch); 3
    Point offset;              // +8: the enemy's place since the player's place
} ClingState;

// Back of an enemy hit, with a side spread at random.
typedef struct {
    uintptr_t methods; // 0804C640
    int32_t step[2];   // +4: x, y, in 1/256 pixel per image
    int32_t speed;     // +C: 128, 1/32 pixel
} KnockAction;

typedef void *Create(const RuleC *, Actor *);
struct RuleC {
    Create *create;
    uintptr_t receive, finish;
};
typedef struct {
    RuleC rule;
    const RuleC *child;
} WrapRuleA; // +C
typedef struct {
    RuleC rule;
    int32_t presses, window;
    const RuleC *child;
} MashRule; // +C, +10, +14

typedef struct {
    int32_t x, y, height;   // +0: 1/1024 of pixel
    int32_t heading, pitch; // +C: 1/1024 of 256th tower
    int32_t unknown14;
    Rect camera;  // +18: visible part, in pixels
    Point corner; // +28: the same corner, with the shaking
    uint8_t unknown30[0x60];
    int32_t flying; // +90
    uint8_t unknown94[0x14];
    const uint32_t *cells[3]; // +A8: free cells; second for shooting
} Display;

typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;

typedef struct {
    ConditionA base;
    int32_t last;            // +C: last support clock
    int32_t presses, needed; // +10
    int32_t window;          // +18: pause allowed, in images
} MashCondition;

typedef struct {
    uintptr_t methods;
    Point place;
} TrembleAction; // +4: place noted when entering (0804E824)

// An object that plays a program after a few images.
typedef struct {
    uintptr_t methods;
    int32_t delay;
    const void *program;
    Actor *actor;
} Request;

typedef struct {
    uint8_t unknown0[0x610];
    struct {
        int32_t count;
        void *items[32];
    } requests; // +610
} Manager;

// Cellar machine of expressions.
typedef struct {
    int32_t count, stack[16], loops, unknown48[9];
} Program;

struct RuleB {
    void *(*create)(const RuleB *, Actor *);
    int (*receive)(const RuleB *, Actor *, const Hit *);
    void (*finish)(const RuleB *, Actor *, const Hit *);
    union { // +0C
        int32_t value;
        const RuleB *child;
        const void *script;
        uint8_t code[4]; // program of the stack machine, which continues after
    };
    int32_t event; // +10
};

typedef struct {
    uintptr_t methods;
    const uint8_t *code;
} EvaluateAction; // 08049DC8
typedef struct {
    uintptr_t methods;
    const void *script;
} ScriptAction; // 08049A0C

typedef struct {
    uint8_t animation_count;
    uint8_t unknown1[83];
    const Animation *animations[]; // +54
} SheetA;

typedef struct {
    uintptr_t create, receive, finish;
    int32_t delay;          // +0C: images
    const ChildRule *child; // +10
} DelayRule;

typedef struct {
    uintptr_t methods;
    void *child; // +04
    uint32_t unknown8;
    int32_t delay; // +0C
} DelayAction;

typedef struct {
    uintptr_t methods;
    void *child;
    uint32_t unknown8;
} WrapAction;

struct RuleA {
    void *(*create)(const RuleA *, Actor *);
    int (*receive)(const RuleA *, Actor *, const Hit *);
    void (*finish)(const RuleA *, Actor *, const Hit *);
    union {
        int32_t value;
        const RuleA *child;
    }; // +0C
};

typedef void (*Void1)(void *);

typedef struct {
    uint8_t unknown0[0x54];
    const Animation *animations[]; // +54
} SheetB;

typedef Action *(*CreateAction)(const RuleD *, Actor *);

struct RuleD {
    CreateAction create;
    int (*receive)(const RuleD *, Actor *, const Hit *);
    void *finish;
    union {
        int32_t value;
        const RuleD *only;
    };                  // +12
    const RuleD *child; // +16
};

struct ActorA {
    uintptr_t methods;         // +000
    int32_t depth;             // +004
    uint8_t flags, pad9[3];    // +008: bits 4 and 5 = priority
    uint16_t tile, tile_bytes; // +00C
    uint8_t direction, frame;  // +010
    uint16_t timer;            // +012: images passed in the state
    void *state, *motion;      // +014
    uint8_t unknown1C[0x34];
    const Animation *animation; // +050
    uint8_t unknown54[4];
    const SheetB *sheet; // +058
    uint8_t unknown5C[0x130];
    Commands commands; // +18C
    uint8_t unknown194[12];
    Point place; // +1A0: 1/256 pixel
    uint8_t unknown1A8[0x24];
    int32_t vulnerable; // +1CC
    uint8_t unknown1D0[0x24];
    ActorA *leader, *next; // +1F4: leader, next follower
    uint8_t unknown1FC[4];
    const SheetB *own_sheet; // +200: here, sheet to be taken back at the end of the treat
    uint8_t unknown204[0x8C];
    uint8_t hit_direction; // +290: enemy only; direction of last shot received
};

struct RuleE {
    void *(*create)(const RuleE *, ActorA *);
    int (*receive)(const RuleE *, ActorA *, const Hit *);
    uintptr_t finish;
    union {
        int32_t value;
        const RuleE *child;
    }; // +12
};

typedef struct {
    uintptr_t methods;
    void *action;
    int32_t unknown8;
} ConditionB; // +8: not filled here
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

enum { DOWN, UP, LEFT, RIGHT }; // directions; ^ 1 gives the opposite
#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define IN_STATE(a, n) METHOD(AskNumber, a, 52)(a, n)
#define PASS_CELLS(a, on) METHOD(SetNumber, a, 72)(a, on) // his own cells no longer bother him
#define FILL_CELLS(a, area, on) METHOD(void (*)(void *, const Rect *, int), a, 76)(a, area, on)
#define FITS_RECT(a, area) METHOD(int (*)(void *, const Rect *), a, 80)(a, area)
#define FITS_AT(a, p) METHOD(int (*)(void *, const Point *), a, 84)(a, p)
#define WOUND(a, hit) METHOD(void (*)(void *, const Hit *), a, 92)(a, hit)
#define MEMBER_OF(a) METHOD(const Member *(*)(void *), a, 128)(a)
#define MAX_HEALTH(e) METHOD(int (*)(void *), e, 128)(e) // d
#define STATE_IDLE 0
#define STATE_HURT 9
#define PLAYER (*(Player **)RAM_player)
#define TARGET (*(Actor **)RAM_target)               // Character targeted by enemies
#define PUNCH_STATE ((void *)RAM_punch_state_001b50) // common condition at three shots (4-6)
#define CLOCK (*(const volatile int32_t *)RAM_clock)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define ACTOR_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds)(out, a)
#define HIT_BOX(out, a) CALL(void (*)(Rect *, const Actor *), ROM_hit_box)(out, a)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_ACTOR_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define ENTER_PLAIN_STATE(s, a) CALL(void (*)(void *, Actor *), ROM_enter_plain_state)(s, a)
#define RESET_MOTION(a) CALL(void (*)(Actor *), ROM_reset_motion)(a)
#define FACE_ACTOR(command, list) CALL(int (*)(void *, void *), ROM_tick_face_actor)(command, list)
#define ADVANCE_MOTIONS(list, a) CALL(int (*)(MotionList *, Actor *), ROM_map_advance)(list, a)
#define DODGE_STEPS ((const Point *)DATA_dodge_steps) // by direction, in pixels
#define ANIMATION_DODGE 18
#define STILL_STATE ((void *)RAM_still_state_002ff0)    // Table 0804985C: empty entry
#define KNOCK_SIGNS ((const int32_t *)DATA_knock_signs) // -8, 8, 8, -8: opposite to each direction
#define SHOW_STATE_FRAME(a, n, frame) METHOD(void (*)(void *, int, int), a, 48)(a, n, frame)
enum { STATE_ATTACK = 4 };
enum {
    KEY_A = 1,
    KEY_RIGHT = 16,
    KEY_LEFT = 32,
    KEY_UP = 64,
    KEY_DOWN = 128,
    KEYS_A_B_ARROWS = 0xF3
};
#define DISPLAY ((Display *)RAM_display)
#define PLAYER_B (*(Actor **)RAM_player)
#define KEYS ((const Keys *)RAM_input)
#define SHOWS_STATE(a, n) CALL(int (*)(const Actor *, int), ROM_shows_state)(a, n)
#define MASH_TABLE TABLE_IfMashingCondition

// Squad on the move: shared action 03003288 (table 0804AD88) of Samurai.
#define LUNGE_STEPS ((const Point *)DATA_lunge_steps) // 4 pixels per image

enum {
    MESSAGE_HIT = 0,
    MESSAGE_HIT_1 = 1,
    MESSAGE_COUNT_SHEET = 5,
    MESSAGE_FIND_SHEET = 6,
    MESSAGE_MERGED = 32
};
#define ACTORS ((Manager *)RAM_actors)
#define SHEET_KID_BUU 47
#define EVALUATE(p, code, context)                                                                 \
    CALL(void (*)(Program *, const void *, int32_t *), ROM_evaluate)(p, code, context)
#define RUN_SCRIPT(program, context)                                                               \
    CALL(void (*)(const void *, int32_t *), ROM_run_dialogue)(program, context)
#define COUNT_RESPONSES(kind, m)                                                                   \
    CALL(int (*)(void *, int, const void *), ROM_count_event)(ACTORS, kind, m)
#define FIND_SHEET(n) CALL(const uint8_t *(*)(int), ROM_actor_sheet)(n)
#define CANDY_TIME                                                                                 \
    (*(const volatile int32_t *)                                                                   \
         RAM_candy_time) // images that the player still goes through in candy

ALWAYS int overlap(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

ALWAYS void *new_value_condition(uintptr_t methods, const Rule *rule, Actor *a) {
    int value = rule->value;
    void *action = rule->child->create(rule->child, a);
    ValueCondition *c = ALLOCATE(sizeof *c);
    if (c) {
        c->base.methods = methods;
        c->base.action = action;
        c->value = value;
    }
    return c;
}

ALWAYS void *new_condition(uintptr_t methods, const PlainRule *rule, Actor *a) {
    void *action = rule->child->create(rule->child, a);
    ConditionA *c = ALLOCATE(sizeof *c);
    if (c) {
        c->methods = methods;
        c->action = action;
    }
    return c;
}

// Square of the distance between the environments of the ground rights-of-way, in pixels.
ALWAYS int distance_to_target(const Actor *a) {
    Rect r;
    ACTOR_BOUNDS(&r, TARGET);
    Point target = centre(&r);
    ACTOR_BOUNDS(&r, a);
    Point own = centre(&r);
    int dx = target.x - own.x, dy = target.y - own.y;
    return dx * dx + dy * dy;
}

// The cartridge makes the scenario control "turn towards" on the stack, executes it once and
// destroys it.
ALWAYS void begin_facing(FaceCommand *look, Actor *a) {
    *look = (FaceCommand){TABLE_FaceActorCommand, 0, PLAYER_B};
    CALL(void (*)(FaceCommand *, void *), ROM_tick_face_actor)(look, a ? a->commands_uword2 : 0);
}

ALWAYS void end_facing(FaceCommand *look) {
    look->methods = TABLE_Command;
    if (look->next)
        METHOD(SetNumber, look->next, 0)(look->next, 1);
}

ALWAYS void init_mash(MashCondition *c, void *action, int needed, int window) {
    c->base.methods = MASH_TABLE;
    c->base.action = action;
    c->window = window;
    c->needed = needed;
    c->presses = 0;
    c->last = CLOCK - window - 1;
}

ALWAYS void *new_condition_b(uintptr_t methods, const RuleC *rule, Actor *a) {
    const RuleC *child = ((const WrapRuleA *)rule)->child;
    void *action = child->create(child, a);
    ConditionA *c = ALLOCATE(sizeof *c);
    if (c) {
        c->methods = methods;
        c->action = action;
    }
    return c;
}

ALWAYS void request_program(const void *program, Actor *a) {
    Request *r = ALLOCATE(sizeof *r);
    if (r) {
        r->delay = 1;
        r->methods = TABLE_Request;
        r->program = program;
        r->actor = a;
    }
    ACTORS->requests.items[ACTORS->requests.count++] = r;
}

ALWAYS void *new_condition_c(uintptr_t methods, const RuleB *rule, Actor *a) {
    void *action = rule->child->create(rule->child, a);
    ConditionA *c = ALLOCATE(sizeof *c);
    if (c) {
        c->methods = methods;
        c->action = action;
    }
    return c;
}

ALWAYS void evaluate_for(Program *p, const uint8_t *code, Actor *a) {
    p->count = 0;
    p->loops = 0;
    EVALUATE(p, code, a->context);
}

ALWAYS DelayAction *create_delay(const DelayRule *r, Actor *a, uintptr_t methods) {
    int delay = r->delay;
    void *child = r->child->create(r->child, a);
    DelayAction *k = ALLOCATE(sizeof *k);
    if (k) {
        k->methods = methods;
        k->child = child;
        k->delay = delay;
    }
    return k;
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

ALWAYS Action *create_valued_condition(const RuleD *rule, Actor *a, uintptr_t methods) {
    int value = rule->value;
    Action *child = rule->child->create(rule->child, a);
    Condition *c = ALLOCATE(sizeof *c);
    if (c) {
        c->methods = methods;
        c->action = child;
        c->value = value;
    }
    return (Action *)c;
}

ALWAYS void *new_condition_d(uintptr_t methods, const RuleE *rule, ActorA *a) {
    void *action = rule->child->create(rule->child, a);
    ConditionB *c = ALLOCATE(sizeof *c);
    if (c) {
        c->methods = methods;
        c->action = action;
    }
    return c;
}

// 080295DC
int target_is_far(const ValueCondition *c, const Actor *a) {
    return TARGET && distance_to_target(a) > c->value;
}

// 08029660.
void *create_if_far(const Rule *rule, Actor *a) {
    return new_value_condition(TABLE_IfFarCondition, rule, a);
}

// 0802968C
void *create_set_step(const Rule *rule) {
    int value = rule->value;
    NumberAction *action = ALLOCATE(sizeof *action);
    if (action) {
        action->methods = TABLE_SetStepAction;
        action->value = value;
    }
    return action;
}

// 080296A2
int receive_set_step(const Rule *rule, Actor *a) {
    a->step = rule->value;
    return 0;
}

// 080296B4
void enter_dodge(DodgeState *s, Actor *a) {
    (void)s;
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
}

// 080296C0
void tick_dodge(DodgeState *s, Actor *a) {
    if (++a->timer >= 24) {
        CHANGE_STATE(a, STATE_IDLE);
        return;
    }
    a->frame = a->timer >> 3;
    if (a->frame < 1)
        return;
    a->frame = 1;
    PASS_CELLS(a, 1);
    Point to = {a->place.x + (DODGE_STEPS[s->direction].x << 8),
                a->place.y + (DODGE_STEPS[s->direction].y << 8)};
    if (FITS_AT(a, &to)) {
        a->place = to;
    } else {
        PASS_CELLS(a, 0);
        CHANGE_STATE(a, STATE_IDLE);
    }
    PASS_CELLS(a, 0);
}

// 08029778
void enter_dodge_action(DodgeAction *action, Actor *a) {
    FaceCommand face = {TABLE_FaceActorCommand, 0, &PLAYER->actor};
    FACE_ACTOR(&face, a ? a->commands_bytes8 : 0);
    const Actor *p = &PLAYER->actor;
    int direction = 0; // not initialized in original if p->direction exceeds 3
    switch (p->direction) {
    case DOWN:
    case UP:
        direction = p->place.x > a->place.x ? LEFT : RIGHT;
        break;
    case LEFT:
    case RIGHT:
        direction = p->place.y > a->place.y ? UP : DOWN;
        break;
    }
    DodgeState *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = TABLE_DodgeState;
        s->direction = direction;
    }
    action->state = s;
    SET_ANIMATION(a, ANIMATION_DODGE);
    SET_ACTOR_STATE(a, s);
    face.methods = TABLE_Command; // destruction of local control
    if (face.next)
        METHOD(SetNumber, face.next, 0)(face.next, 1);
}

// 08029824
int tick_dodge_action(const DodgeAction *action, const Actor *a) {
    return a->state != action->state;
}

// 08029836.
void *create_dodge(void) {
    DodgeAction *action = ALLOCATE(sizeof *action);
    if (action)
        action->methods = TABLE_DodgeAction;
    return action;
}

// 08029860
void enter_cling(ClingState *s, Actor *a) {
    const Actor *p = &PLAYER->actor;
    s->offset = (Point){a->place.x - p->place.x, a->place.y - p->place.y};
    ENTER_PLAIN_STATE(s, a);
    a->flags = 55;
}

// 080298A2
void tick_cling(const ClingState *s, Actor *a) {
    const Actor *p = &PLAYER->actor;
    a->place = (Point){p->place.x + s->offset.x, p->place.y + s->offset.y};
}

// 080298D8
void enter_cling_action(void *action, Actor *a) {
    (void)action;
    ClingState *s = ALLOCATE(sizeof *s);
    if (s) {
        s->unknown4 = 3;
        s->methods = TABLE_ClingState;
    }
    SET_ANIMATION(a, 1);
    SET_ACTOR_STATE(a, s);
}

// 08029902
int tick_cling_action(void) {
    Actor *t = TARGET;
    if (!t || !t->vulnerable)
        return 1;
    if (MEMBER_OF(t)->hp <= 0)
        return 1;
    if ((CLOCK & 63) == 0) {
        Hit hit; // other fields not filled
        hit.damage = 1024;
        hit.critical = 0;
        WOUND(t, &hit);
    }
    return 0;
}

// 0802995E.
void *shared_cling(void) { return (void *)RAM_cling_action; }

// 08029978
int tick_motions_action(void *action, Enemy *e) {
    (void)action;
    ADVANCE_MOTIONS(&e->motions, &e->actor);
    return 0;
}

// 08029988
void leave_motions_action(void *action, Enemy *e) {
    (void)action;
    void *motion = e->motions.current;
    if (motion)
        METHOD(void (*)(void *, Enemy *), motion, 12)(motion, e);
}

// 080299A2.
void *shared_motions(void) { return (void *)RAM_motions_action; }

// 080299AC
void begin_pause(void *action, Actor *a) {
    (void)action;
    SET_ACTOR_STATE(a, STILL_STATE);
    RESET_MOTION(a);
}

// 080299C0
int pause_is_done(void) { return 1; }

// 080299C4.
void *shared_pause(void) { return (void *)RAM_pause_action; }

// 080299CA
int receive_pause(const Rule *rule, Actor *a) {
    (void)rule;
    SET_ACTOR_STATE(a, STILL_STATE);
    return 1;
}

// 080299DC
// compared to 0804EDD8.
void *create_if_weak(const Rule *rule, Actor *a) {
    int fraction = rule->value;
    void *action = rule->child->create(rule->child, a);
    HealthCondition *c = ALLOCATE(sizeof *c);
    if (c) {
        c->base.methods = TABLE_IfWeakCondition;
        c->base.action = action;
        c->fraction = fraction;
    }
    return c;
}

// 080299FE
int receive_if_weak(const Rule *rule, Enemy *e, const Hit *hit) {
    int limit = (rule->value * MAX_HEALTH(e)) >> 16;
    if (e->health >= limit << 10)
        return 0;
    return rule->child->receive(rule->child, &e->actor, hit);
}

// 08029A60
// The condition of the ball or radius makes it true (species 0804DE7C, 0804D05C, 0804DF18...).
int target_is_shooting(const ConditionA *c, const Actor *a) {
    (void)c;
    Actor *t = TARGET;
    if (!t || a->direction != (t->direction ^ 1))
        return 0;
    if (!METHOD(int (*)(void *, Actor *), t->state, 28)(t->state, t))
        return 0;
    Rect line, own;
    HIT_BOX(&line, t);
    HIT_BOX(&own, a);
    switch (t->direction) {
    case DOWN:
        line.left -= 4;
        line.right += 4;
        line.bottom += 240;
        break;
    case UP:
        line.left -= 4;
        line.right += 4;
        line.top -= 240;
        break;
    case LEFT:
        line.top -= 4;
        line.bottom += 4;
        line.left -= 240;
        break;
    case RIGHT:
        line.top -= 4;
        line.bottom += 4;
        line.right += 240;
        break;
    }
    return overlap(&own, &line);
}

// 08029B30.
void *create_if_shooting(const PlainRule *rule, Actor *a) {
    return new_condition(TABLE_IfShootingCondition, rule, a);
}

// 08029B58
int target_is_punching(const ConditionA *c, const Actor *a) {
    (void)c;
    const Actor *t = TARGET;
    if (!t || t->state != PUNCH_STATE)
        return 0;
    Rect target, own;
    HIT_BOX(&target, t);
    HIT_BOX(&own, a);
    own.left -= 8;
    own.top -= 8;
    own.right += 8;
    own.bottom += 8;
    return overlap(&own, &target);
}

// 08029BB6.
void *create_if_punching(const PlainRule *rule, Actor *a) {
    return new_condition(TABLE_IfPunchingCondition, rule, a);
}

// 08029BE0
int target_is_near(const ValueCondition *c, const Actor *a) {
    return TARGET && distance_to_target(a) <= c->value;
}

// 08029C64.
void *create_if_near(const Rule *rule, Actor *a) {
    return new_value_condition(TABLE_IfNearCondition, rule, a);
}

// 08029C90
__attribute__((noipa)) int target_is_near2(const ValueCondition *c, const Actor *a) {
    return TARGET && distance_to_target(a) <= c->value;
}

void *create_if_near2(const Rule *rule, Actor *a) {
    return new_value_condition(TABLE_IfNearCondition2, rule, a);
}

// 08029D40
void enter_knock(KnockAction *k, Enemy *e) {
    int direction = e->hit_direction ^ 1;
    int across = direction >> 1; // The distance axis: x for top and bottom
    int speed = (unsigned)((RANDOM_BELOW(64) + 96) * k->speed) >> 7;
    k->step[across ^ 1] = KNOCK_SIGNS[direction] * speed;
    k->step[across] = (RANDOM_BELOW(0x8000) - 0x4000) * speed >> 12;
    e->actor.direction = direction;
    CHANGE_STATE(e, STATE_HURT);
}

// 08029DAE
int tick_knock(KnockAction *k, Actor *a) {
    if (!IN_STATE(a, STATE_HURT))
        return 1;
    Rect before, after;
    ACTOR_BOUNDS(&before, a);
    a->place.x += k->step[0];
    a->place.y += k->step[1];
    ACTOR_BOUNDS(&after, a);
    FILL_CELLS(a, &before, 1);
    if (FITS_RECT(a, &after)) {
        FILL_CELLS(a, &after, 0);
    } else {
        a->place.x -= k->step[0];
        a->place.y -= k->step[1];
        FILL_CELLS(a, &before, 0);
    }
    return 0;
}

// 08029E5C.
void *create_knock(const Rule *rule) {
    int speed = rule->value;
    KnockAction *k = ALLOCATE(20);
    if (k) {
        k->methods = TABLE_KnockAction;
        k->speed = speed;
    }
    return k;
}

// 08029E7C
void *create_if_step(const Rule *rule, Actor *a) {
    return new_value_condition(TABLE_IfStepCondition, rule, a);
}

// 08029E9E
int receive_if_step(const Rule *rule, Actor *a, const Hit *hit) {
    if (a->step != rule->value)
        return 0;
    return rule->child->receive(rule->child, a, hit);
}

// 08029EC0
void *shared_next_step(void) { return (void *)RAM_next_step_action; }

// 08029EC4
int receive_next_step(const Rule *rule, Actor *a) {
    (void)rule;
    a->step++;
    return 0;
}

// 08029ED8
int melee_range(const ConditionA *c, Actor *a) {
    (void)c;
    const Actor *t = TARGET;
    if (!t || !t->vulnerable)
        return 0;
    Rect target, own;
    HIT_BOX(&target, t);
    HIT_BOX(&own, a);
    Point middle = centre(&own);
    Rect reach = {own.left - 4, own.top, own.right + 3, own.bottom - 6};
    if (!overlap(&reach, &target))
        return 0;

    Point to = centre(&target);
    int dx = to.x - middle.x, dy = to.y - middle.y;
    if ((dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy)) {
        reach.top = middle.y;
        reach.bottom = own.bottom + 3;
        if (dx > 0) {
            a->direction = RIGHT;
            reach.left = middle.x;
        } else {
            a->direction = LEFT;
            reach.right = middle.x;
        }
    } else {
        Rect ground;
        ACTOR_BOUNDS(&ground, a);
        reach.left = ground.left;
        reach.right = ground.right;
        if (dy > 0) {
            a->direction = DOWN;
        } else {
            a->direction = UP;
            reach.bottom = ground.top;
        }
    }
    return overlap(&reach, &target);
}

// 08029FE6.
void *create_if_melee(const PlainRule *rule, Actor *a) {
    return new_condition(TABLE_IfMeleeCondition, rule, a);
}

// 0802AA0C
int receive_mark1(const Rule *r, Actor *a) {
    (void)r;
    a->mark1 = CLOCK;
    return 0;
}

// 0802AA1A
void *get_mark1_action(void) { return (void *)RAM_first_mark_action; }

// 0802AA1E
int receive_mark2(const Rule *r, Actor *a) {
    (void)r;
    a->mark2 = CLOCK;
    return 0;
}

// 0802AA2C
void *get_mark2_action(void) { return (void *)RAM_second_mark_action; }

// 0802AA3C
DelayAction *create_after_mark1(const DelayRule *r, Actor *a) {
    return create_delay(r, a, TABLE_AfterFirstMarkCondition);
}

// 0802AA5E
int receive_after_mark1(const DelayRule *r, Actor *a, const Hit *hit) {
    return CLOCK - a->mark1 > r->delay ? r->child->receive(r->child, a, hit) : 0;
}

// 0802AA80
DelayAction *create_after_mark2(const DelayRule *r, Actor *a) {
    return create_delay(r, a, TABLE_AfterSecondMarkCondition);
}

// 0802AAA2
int receive_after_mark2(const DelayRule *r, Actor *a, const Hit *hit) {
    return CLOCK - a->mark2 > r->delay ? r->child->receive(r->child, a, hit) : 0;
}

// 0802AAD0
WrapAction *create_if_candy(const WrapRule *r, Actor *a) {
    return create_wrap(r, a, TABLE_IfCandyCondition);
}

// 0802AAEE
int receive_if_candy(const WrapRule *r, Actor *a, const Hit *hit) {
    return CANDY_TIME > 0 ? r->child->receive(r->child, a, hit) : 0;
}

// 08030084
// genre 4 (method +32: Energy Blast alone, 0804DC14, returns it, as long as its shot exists), and
// the enemy touches a 240 pixels band in front of it.
int target_is_aiming(const ConditionA *c, const Actor *a) {
    (void)c;
    const Actor *t = TARGET;
    if (!t)
        return 0;
    if (a->direction != (t->direction ^ 1))
        return 0;
    if (METHOD(int (*)(void *, const Actor *), t->state, 32)(t->state, t) != 4)
        return 0;
    Rect line, own;
    HIT_BOX(&line, t);
    HIT_BOX(&own, a);
    switch (t->direction) {
    case DOWN:
        line.left -= 4;
        line.right += 4;
        line.bottom += 240;
        break;
    case UP:
        line.left -= 4;
        line.right += 4;
        line.top -= 240;
        break;
    case LEFT:
        line.top -= 4;
        line.bottom += 4;
        line.left -= 240;
        break;
    case RIGHT:
        line.top -= 4;
        line.bottom += 4;
        line.right += 240;
        break;
    }
    return overlap(&own, &line);
}

// 08030156
void *create_if_aiming(const RuleA *rule, Actor *a) {
    void *action = rule->child->create(rule->child, a);
    ConditionA *c = ALLOCATE(sizeof *c);
    if (c) {
        c->methods = TABLE_IfAimingCondition;
        c->action = action;
    }
    return c;
}

// 0803017C
void *shared_recolour(void) { return (void *)RAM_recolour_action; }

// 08030184
void *shared_recolour_pose(void) { return (void *)RAM_recolour_pose_action; }

// is true (080342AE). Methods: +0 enter, +4 advance (true: finished), +8 exit, +12 destroy, +20
// is true? Answer to one blow: 0 nothing, 1 fact, 2 done and the group stops.

// 080327E0
int kid_buu_is_alone(void) {
    return COUNT_RESPONSES(MESSAGE_COUNT_SHEET, FIND_SHEET(SHEET_KID_BUU)) == 1;
}

// 080327FE.
void *create_if_alone(const RuleB *rule, Actor *a) {
    return new_condition_c(TABLE_IfAloneCondition, rule, a);
}

// 08033308
int tick_evaluate(const EvaluateAction *k, Actor *a) {
    Program p;
    evaluate_for(&p, k->code, a);
    return p.count != 1 || p.stack[0] != 0;
}

// 0803333C.
void *create_evaluate(const RuleB *rule) {
    EvaluateAction *k = ALLOCATE(sizeof *k);
    if (k) {
        k->methods = TABLE_EvaluateAction;
        k->code = rule->code;
    }
    return k;
}

// 08033354
int receive_evaluate(const RuleB *rule, Actor *a) {
    Program p;
    evaluate_for(&p, rule->code, a);
    return p.count == 1 ? (uint8_t)p.stack[0] : 0;
}

// 08033384.
void finish_evaluate(const RuleB *rule, Actor *a) {
    Program p;
    evaluate_for(&p, rule->code, a);
}

// 0803388C
int tick_script(const ScriptAction *k, Actor *a) {
    request_program(k->script, a);
    return 1;
}

// 080338C4.
void *create_script_action(const RuleB *rule) {
    const void *script = rule->script;
    ScriptAction *k = ALLOCATE(sizeof *k);
    if (k) {
        k->methods = TABLE_ScriptAction;
        k->script = script;
    }
    return k;
}

// 080338DA.
int receive_script(const RuleB *rule, Actor *a) {
    RUN_SCRIPT(rule->script, a->context);
    return 1;
}

// 080338EC.
void finish_script(const RuleB *rule, Actor *a) { RUN_SCRIPT(rule->script, a->context); }

// 08034108
int receive_if_facing(const RuleA *rule, Actor *a, const Hit *hit) {
    if (a->direction != (hit->direction ^ 1))
        return 0;
    return rule->child->receive(rule->child, a, hit);
}

// 08034294
// (0805249C...).
void destroy_condition(Condition *c) {
    c->methods = TABLE_Condition;
    METHOD(Void1, c->action, 12)(c->action);
}

// 080342A8
void enter_condition(Condition *c) { c->active = 0; }

// 080342AE
int tick_condition(Condition *c, Actor *a) {
    if (!METHOD(int (*)(Condition *, Actor *), c, 20)(c, a)) {
        if (c->active) {
            c->active = 0;
            METHOD(void (*)(void *, Actor *), c->action, 8)(c->action, a);
        }
        return 0;
    }
    if (!c->active) {
        c->active = 1;
        METHOD(void (*)(void *, Actor *), c->action, 0)(c->action, a);
    }
    return METHOD(int (*)(void *, Actor *), c->action, 4)(c->action, a);
}

// 08034306
void leave_condition(Condition *c, Actor *a) {
    if (c->active)
        METHOD(void (*)(void *, Actor *), c->action, 8)(c->action, a);
}

// 0803431C
void delete_condition(Condition *c) {
    if (c)
        METHOD(SetNumber, c, 16)(c, 1);
}

// 08036394
MashCondition *init_mash_condition(MashCondition *c, void *action, int needed, int window) {
    if (!c && !(c = ALLOCATE(sizeof *c)))
        return 0;
    init_mash(c, action, needed, window);
    return c;
}

// 080363C4
int player_mashes(MashCondition *c) {
    int pressed = KEYS->pressed & KEYS_A_B_ARROWS, now = CLOCK;
    if (pressed) {
        c->last = now;
        return ++c->presses > c->needed;
    }
    if (now - c->last > c->window)
        c->presses = 0;
    return 0;
}

// 080363FA.
void *create_if_mashing(const RuleC *rule, Actor *a) {
    const MashRule *r = (const MashRule *)rule;
    void *action = r->child->create(r->child, a);
    int needed = r->presses, window = r->window;
    MashCondition *c = ALLOCATE(sizeof *c);
    if (c)
        init_mash(c, action, needed, window);
    return c;
}

// 080379C8
int enemy_is_in_view(const ConditionA *c, const Actor *a) {
    (void)c;
    Rect box;
    HIT_BOX(&box, a);
    return overlap(&DISPLAY->camera, &box);
}

// 08037A04.
void *create_if_in_view(const RuleC *rule, Actor *a) {
    return new_condition_b(TABLE_IfInViewCondition, rule, a);
}

// 08037A2C
// code only 0802F224.
void tick_reversed_state(void *s, Actor *a) {
    (void)s;
    int time = a->timer - 1;
    if (time < 0)
        time = a->animation->count * 8 - 1;
    a->timer = time;
    a->frame = time >> 3;
}

// 08037A42.
void enter_lunge(void *action, Actor *a) {
    (void)action;
    SHOW_STATE_FRAME(a, STATE_ATTACK, 0);
}

// 08037A56
int tick_lunge(void *action, Actor *a) {
    (void)action;
    if (!PLAYER_B)
        return 1;
    FaceCommand look;
    begin_facing(&look, a);
    Point step = LUNGE_STEPS[a->direction];
    if (SHOWS_STATE(a, STATE_ATTACK)) {
        PASS_CELLS(a, 1);
        Point to = {a->place.x + (step.x << 8), a->place.y + (step.y << 8)};
        if (FITS_AT(a, &to))
            a->place = to;
        PASS_CELLS(a, 0);
    }
    end_facing(&look);
    return 0;
}

// 08037B2E.
void *shared_lunge(void) { return (void *)RAM_lunge_action; }

// 08037B48
int touches_player(const ConditionA *c, const Actor *a) {
    (void)c;
    Rect other, box;
    HIT_BOX(&other, PLAYER_B);
    other.left += 6;
    other.right -= 6;
    HIT_BOX(&box, a);
    return overlap(&other, &box);
}

// 08037B96.
void *create_if_touching(const RuleC *rule, Actor *a) {
    return new_condition_b(TABLE_IfTouchingCondition, rule, a);
}

// 08037BBC
int tick_tremble_action(const TrembleAction *action, Actor *a) {
    int dx = (RANDOM_BELOW(3) - 1) << 8, dy = (RANDOM_BELOW(3) - 1) << 8;
    a->place = (Point){action->place.x + dx, action->place.y + dy};
    return 0;
}

// 08037C06.
void *create_tremble_action(void) {
    TrembleAction *action = ALLOCATE(sizeof *action);
    if (action)
        action->methods = TABLE_TrembleAction;
    return action;
}

// ---------------------------------------------------------------------------
// Rule "more than +12 images from the time recorded in actor +210" (table 08049DD8).

// 08039854.
Action *create_after_mark(const RuleD *rule, Actor *a) {
    return create_valued_condition(rule, a, TABLE_AfterMarkCondition);
}

// 08039876
int receive_after_mark(const RuleD *rule, Actor *a, const Hit *hit) {
    if (CLOCK - a->mark <= rule->value)
        return 0;
    return rule->child->receive(rule->child, a, hit);
}

// ---------------------------------------------------------------------------
// 0803C8E0

int receive_note_direction(const RuleE *rule, ActorA *a, const Hit *hit) {
    (void)rule;
    a->hit_direction = hit->direction;
    return 1;
}

// 0803CE70
void *create_unless_aloft(const RuleE *rule, ActorA *a) {
    return new_condition_d(TABLE_UnlessAloftCondition, rule, a);
}
