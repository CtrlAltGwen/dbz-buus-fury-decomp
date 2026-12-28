// Shooting of enemies: bullets, small shot, sticky shot, bell projectile.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Animation Animation;
typedef struct Command Command;
typedef struct Commands Commands;
typedef struct Display Display;
typedef struct FaceCommand FaceCommand;
typedef struct Hit Hit;
typedef struct Rule Rule;
typedef struct RuleA RuleA;
typedef struct Sheet Sheet;
typedef struct Shot Shot;

struct Animation {
    int32_t count; // +0: number of images
};
_Static_assert(sizeof(Animation) == 4, "Animation");

struct Sheet {
    uint8_t animations; // +0
    uint8_t unknown1[87];
    const Animation *second; // +88: second animation, none if missing
};
_Static_assert(sizeof(Sheet) == 92, "Sheet");

struct Command {
    uintptr_t methods; // +0 destroy, +4 start, +8 move, +12 finish?, +16 can stay the last?
    Command *next;     // +4
};

struct Commands {
    Command *first; // +0
    void *owner;    // +4: sequence of orders and its actor
};
_Static_assert(sizeof(Commands) == 8, "Commands");

typedef struct {
    int32_t x, y;
} Point;

// Image of an actor: only the fields read here are named.
typedef struct {
    uint32_t pieces;
    int8_t dx, dy;         // +4: from the actor point to the corner of the picture
    uint8_t width, height; // +6
} ActorFrame;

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
    const void *remap; // +56: color conversion table in place
    uint8_t unknown60[20];
    const Animation *animation; // +80
    const ActorFrame *current;  // +84
    const Sheet *sheet;         // +88: chart
    uint8_t unknown92[16];
    Point screen; // +108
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
    uint8_t unknown428[4];
    uint16_t strength;       // +432
    uint16_t power;          // +434
    uint16_t defense;        // +436
    uint16_t energy_defense; // +438
    uint8_t unknown440[16];
    int32_t guarding;   // +456
    int32_t vulnerable; // +460
    uint8_t unknown464[20];
    int32_t order; // +484: here, not asked to a ring (0: none); elsewhere, stage of the fight
    uint8_t unknown488[8];
    Actor *followers; // +496
    Actor *leader;    // +500
    uint8_t unknown504[12];
    int32_t safe_time; // +516: images before a piece of enemy with rings becomes vulnerable again
    uint8_t unknown520[12];
    int32_t context[4]; // +532: variables specific to the game's programs
};
_Static_assert(sizeof(Actor) == 548, "Actor");

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

// Image piece of a shot or a flash.
typedef struct {
    int8_t x, y;
    uint8_t width, height;
    uint32_t attributes; // +4
    const void *pixels;  // +8
} Frame;

// Base of fire (08019B04).
struct Shot {
    uintptr_t methods; // +0
    int32_t depth;     // +4
    uint8_t flags;     // +8
    uint8_t unknown9[3];
    uint16_t tile;       // +12
    uint16_t tile_bytes; // +14
    uint8_t direction;   // +16
    uint8_t side;        // +17
    uint8_t unknown18[2];
    const Frame *uploaded; // +20
    const Frame *frame;    // +24
    union {
        Actor *volatile owner; // +28: zero when missing; original read it again after each test
        Actor *owner_actor;    // +28
    };
    Point place;  // +32: in 1/256 of pixel
    Rect box;     // +40: on the map
    Point screen; // +56
};
_Static_assert(sizeof(Shot) == 64, "Shot");

typedef struct {
    uint8_t energy, type;
} Attack; // 0 physical stroke, 1 energy

struct Hit {
    uint8_t direction; // +0
    uint8_t unknown1[3];
    int32_t scale;        // +4: out of 1024
    const Attack *attack; // +8
    void *source;         // +12
    int32_t critical;     // +16
    uint32_t raw;         // +20
    int32_t damage;       // +24: in 1/1024 of life point
};
_Static_assert(sizeof(Hit) == 28, "Hit");

struct Display {
    uint8_t unknown0[24];
    Rect camera; // +24: visible part, in pixels
    uint8_t unknown40[28];
    int32_t matrix[4]; // +68: out of 1024
    uint8_t unknown84[64];
    int32_t width;  // +148: map, pixels
    int32_t height; // +152: map, in pixels
    uint8_t unknown156[16];
    const uint32_t *shot_cells; // +172: free boxes for shooting
};
_Static_assert(sizeof(Display) == 176, "Display");

struct FaceCommand {
    uintptr_t methods; // +0: 0804AE70, made by 0801599C
    void *next;        // +4: 0804AE70, made by 0801599C
    Actor *target;     // +8: 0804AE70, made by 0801599C
};
_Static_assert(sizeof(FaceCommand) == 12, "FaceCommand");

// The enemy rule in ROM (see src/enemies/rules.c), whose value +C is here another rule.
struct Rule {
    void *(*create)(const Rule *, Actor *); // +0
    void *receive;                          // +4
    void *finish;                           // +8
    const Rule *inner;                      // +12
};
_Static_assert(sizeof(Rule) == 16, "Rule");

typedef void (*SetNumber)(void *, int);
typedef int (*AskNumber)(void *, int);

typedef struct {
    int32_t count;
    const ActorFrame *frames[][4]; // +4: per image, then by direction
} AnimationA;

// Message 0: A hit on a map area.
typedef struct {
    uint8_t kind, pad1[3]; // 0, 1 or 2: which can be affected
    Rect area;             // +04
    Hit hit;               // +14
    void *sender;          // +30
} Strike;

typedef struct Manager {
    uint32_t unknown0;
    struct {
        int32_t count;
        void *items[128];
    } active; // +004
    uint8_t unknown208[0x9F0];
    struct Manager *paused; // +BF8: Hanging scene manager
} Manager;

// Sheet of a character in the analyser (232 sheets).
typedef struct {
    uint16_t name, description; // +0: numbers in TEXTS
    int32_t sheet;              // +4: graphic number
    int32_t portrait;           // +8: 0 if none
    int32_t definition;         // +C: DEFINITIONS line; negative for who is not an enemy
} Card;

typedef struct {
    uint8_t unknown0[28];
} Definition; // enemy, see src/gameplay/actor.c
typedef struct {
    Shot shot;
    Point velocity;
    int32_t age;
} LineShot; // +40, +48

// Action that takes place only if its condition is true (base 080342A8, condition in method +20).
typedef struct {
    uintptr_t methods; // 0804A120
    void *inner;       // +4
    int32_t running;   // +8
} ConditionalAction;

// The bomb launch state; this is allocated every time.
typedef struct {
    uintptr_t methods;
    Point velocity;
} LaunchState;

typedef struct {
    uintptr_t methods;
} Object;

typedef struct {
    uint8_t unknown0[0x54];
    const Animation *animations[]; // +54
} SheetA;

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
    Shot shot;
    Point velocity; // +64
    int32_t age;    // +72
} SmallShot;

typedef struct {
    Shot shot;
    Point velocity;      // +64
    int32_t age;         // +72
    const Frame *images; // +76: three images
    int32_t stuck;       // +80: hanging on to the player
    int32_t stick_in;    // +84: images before hanging, 0 otherwise
    Point offset;        // +88: from shooting to player, 1/256 pixel
} StickyShot;

typedef struct {
    uintptr_t methods;
} State;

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
} ManagerB;

struct RuleA {
    void *(*create)(const RuleA *, Actor *);
    int (*receive)(const RuleA *, Actor *, const Hit *);
    void (*finish)(const RuleA *, Actor *, const Hit *);
    union { // +0C
        int32_t value;
        const RuleA *child;
        const void *script;
        uint8_t code[4]; // program of the stack machine, which continues after
    };
    int32_t event; // +10
};

typedef struct {
    uintptr_t methods;
    void *action;   // +4
    int32_t active; // +8: action entered; set to 0 when entering (080342A8)
} Condition;

typedef struct {
    Shot shot;    // 0804CE50
    Point speed;  // +40: in 1/256 pixel, added twice per image
    int32_t left; // +48: flight images
} Lob;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define IN_STATE(a, n) METHOD(AskNumber, a, 52)(a, n)
#define STATE_IDLE 0
#define DISPLAY ((const Display *)RAM_display)
#define ACTORS ((Manager *)RAM_actors)
#define PLAYER (*(Actor **)RAM_player)
#define TARGET (*(Actor *const *)RAM_target) // Targeted by enemies
#define EFFECTS RAM_sound_effects            // 03003898 + 0x5C4
#define DEFINITIONS ((const Definition *)DATA_definitions)
#define ENERGY_ATTACK ((const void *)DATA_energy_attack)
#define BLAST_FRAMES ((const Frame *)DATA_blast_frames)
#define SOUND(n) (DATA_sound + 12 * (n))
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define PLAY(n)                                                                                    \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, SOUND(n), 64, 0)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define REMOVE_ACTOR(o) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, o)
#define FIRST_RESPONSE(kind, m)                                                                    \
    CALL(void *(*)(void *, int, void *), ROM_first_response)(ACTORS, kind, m)
#define LARGEST_FREE() CALL(int (*)(const void *), ROM_largest_free_tiles)(ACTORS)
#define TILES_CLEAR(area, cells)                                                                   \
    CALL(int (*)(const Rect *, const uint32_t *), ROM_tiles_clear)(area, cells)
#define FIND_SHEET(n) CALL(const Sheet *(*)(int), ROM_actor_sheet)(n)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define ACTOR_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds)(out, a)
#define INIT_SHOT(s, bytes, owner)                                                                 \
    CALL(void (*)(void *, unsigned, Actor *), ROM_init_shot)(s, bytes, owner)
#define SHOT_BOUNDS(s) CALL(void (*)(void *), ROM_shot_bounds)(s)
#define SHOT_MESSAGE(s, kind, m)                                                                   \
    CALL(int (*)(void *, int, const void *), ROM_shot_message)(s, kind, m)

// (bright or 0, point, images, number, images by 1/65536 d'image de jeu, bytes de tiles, flags)
#define CREATE_FLASH                                                                               \
    CALL(void *(*)(void *, const Point *, const Frame *, int, int, int, int), ROM_create_flash)

#define CREATE_BOMB(p, speed, a)                                                                   \
    CALL(void *(*)(void *, const Point *, const Point *, Actor *), ROM_create_bomb)(0, p, speed, a)
#define CREATE_WAVE(p, direction, a)                                                               \
    CALL(void *(*)(void *, const Point *, int, Actor *), ROM_create_ray)(0, p, direction, a)
#define CARDS ((const Card *)DATA_records)
#define CARD_COUNT 232
#define SHARED_ACTION_80499FC ((void *)RAM_shared_action_80499_fc)
#define BULLET_STATE ((void *)RAM_bullet_state)
#define BULLET_ACTION ((void *)RAM_bullet_action)
#define WAVE_STATE ((void *)RAM_wave_state)
#define LAST_WAVE (*(void **)RAM_last_wave)
#define WAVE_ACTION ((void *)RAM_wave_action)
#define ROCKET_STATE ((void *)RAM_rocket_state)
#define ROCKET_ACTION ((void *)RAM_rocket_action_002fdc)
#define BOMB_ACTION ((void *)RAM_bomb_action)
#define ANIMATION_SHOOT 18
#define ANIMATION_WAVE 19
#define LINE_FRAMES ((const Frame *)DATA_line_frames) // one by direction, then three by trail
#define STATE_STAND 0
#define KEY_ARROWS 0xF0
#define KEYS ((const Keys *)RAM_input)
#define PLAYER_B (*(Player **)RAM_player)
#define FIRST_RESPONSE_B(kind, m)                                                                  \
    CALL(int (*)(void *, int, const void *), ROM_first_response)(ACTORS, kind, m)
#define COUNT_RESPONSES(kind)                                                                      \
    CALL(int (*)(void *, int, const void *), ROM_count_event)(ACTORS, kind, 0)
#define PLAY_B(sound)                                                                              \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, sound, 64, 0)
#define HIT_BOX(out, a) CALL(void (*)(Rect *, const Actor *), ROM_hit_box)(out, a)
#define SET_ACTOR_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)

// At least `count` presses on these keys during the last `frames` images.
#define PRESSED_OFTEN(keys, mask, count, frames)                                                   \
    CALL(int (*)(const Keys *, int, int, int), ROM_pressed_often)(keys, mask, count, frames)

#define BURST_FRAMES ((const Frame *)DATA_blast_frames)
#define SHOT_ATTACK ((const Attack *)DATA_energy_attack)
#define INIT_SHOT_B(s, bytes, owner)                                                               \
    CALL(void *(*)(Shot *, unsigned, Actor *), ROM_init_shot)(s, bytes, owner)
#define SMALL_SHOT_FRAMES ((const Frame *)DATA_small_shot_frames) // 2 images
#define SMALL_SHOT_SPEEDS ((const Point *)DATA_small_shot_speeds) // 1.75 pixel per image
#define SHOOTING ((void *)RAM_shooting)
#define SMALL_SHOT_MUZZLES ((const Point *)DATA_small_shot_muzzles) // by direction
#define STICKY_FRAMES                                                                              \
    ((const Frame *)DATA_sticky_frames) // three verticals, three horizontals, then diagonals
#define STICKY_SPEEDS                                                                              \
    ((const Point(*)[2])DATA_sticky_speeds) // by direction: straight, then diagonal
#define STICKY_HEIGHTS ((const int32_t *)DATA_sticky_heights) // eight hook heights, in pixels
#define NEXT_HEIGHT (*(int32_t *)RAM_next_height)
#define ASK_STICKY 36                                       // Message: How many of these shots?
#define ASK_STUCK 37                                        // message: how many hangers?
#define THROWING ((void *)RAM_throwing)                     // state, table 0804CCF4
#define THROWING_AROUND ((void *)RAM_throwing_around)       // state, table 0804D7AC
#define STICKY_MUZZLES ((const Point *)DATA_sticky_muzzles) // by direction
#define AROUND_MUZZLES                                                                             \
    ((const Point(*)[2])DATA_around_muzzles) // by direction: straight, then diagonal
enum {
    ANIMATION_BEAM = 3,
    ANIMATION_LOB = 4,
    ANIMATION_BITTEN = 9,
    ANIMATION_BITE = 18,
    ANIMATION_LOBBING = 19
};
enum {
    MESSAGE_HIT = 0,
    MESSAGE_HIT_1 = 1,
    MESSAGE_COUNT_SHEET = 5,
    MESSAGE_FIND_SHEET = 6,
    MESSAGE_MERGED = 32
};
#define ACTORS_B ((ManagerB *)RAM_actors)
#define FLASH_FRAMES ((const Frame *)DATA_flash_frames)
#define ATTACK_LOB ((const Attack *)DATA_energy_attack)
#define FACE_ACTOR(command, list) CALL(int (*)(void *, void *), ROM_tick_face_actor)(command, list)
#define LOB_TIME 22
#define LOB_GRAVITY 32
#define LOB_FRAME ((const Frame *)DATA_lob_frame)
#define LOB_REACH ((const Point *)DATA_lob_reach)     // {12, 12}
#define LOB_OFFSETS ((const Point *)DATA_lob_offsets) // by direction
#define LOB_PROGRAM ((const void *)DATA_lob_program)
LineShot *create_bullet(LineShot *s, const Point *at, int direction, Actor *owner);
LineShot *create_line_shot(LineShot *s, const Point *at, int direction, Actor *owner);
Lob *create_lob(Lob *s, const Point *from, const Point *to, Actor *owner);

ALWAYS int overlap(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

ALWAYS Point to_pixels(Point p) { return (Point){p.x >> 8, p.y >> 8}; }
ALWAYS int distance(int n) { return n < 0 ? -n : n; }

// The cartridge makes the scenario control "turn towards" on the stack, executes it once and
// destroys it.
ALWAYS void face_player(Actor *a) {
    FaceCommand look = {TABLE_FaceActorCommand, 0, PLAYER};
    CALL(void (*)(const FaceCommand *, const Commands *), ROM_tick_face_actor)
    (&look, a ? &a->commands : 0);
}

ALWAYS void begin_shooting(Actor *a, int animation, void *state) {
    face_player(a);
    SET_ANIMATION(a, animation);
    SET_STATE(a, state);
}

ALWAYS void enter_shooting(Actor *a) {
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
    SET_ANIMATION(a, ANIMATION_SHOOT);
}

// Where the fire starts, according to the enemy direction.
ALWAYS Point muzzle(const Actor *a, const Point *offsets) {
    Point p = to_pixels(a->place);
    return (Point){p.x + offsets[a->direction].x, p.y + offsets[a->direction].y};
}

ALWAYS LaunchState *new_launch_state(LaunchState *s, const Point *v) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    s->methods = TABLE_LaunchState;
    s->velocity.x = v->x * 1821 >> 8;
    s->velocity.y = v->y * 1821 >> 8;
    return s;
}

ALWAYS int clamp(int n, int low, int high) { return n < low ? low : n > high ? high : n; }

ALWAYS LineShot *new_line_shot(LineShot *s, const Point *at, int direction, Actor *owner, int bytes,
                               uintptr_t methods, const Frame *frames, const Point *speeds) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    INIT_SHOT(s, bytes, owner);
    s->shot.methods = methods;
    s->shot.place = (Point){at->x << 8, at->y << 8};
    s->age = 0;
    s->shot.frame = &frames[direction];
    s->velocity = speeds[direction];
    s->shot.flags = 56;
    SHOT_BOUNDS(s);
    return s;
}

ALWAYS void add_blast(const Point *p) {
    if (LARGEST_FREE() >= 1024)
        ADD_ACTOR(CREATE_FLASH(0, p, BLAST_FRAMES, 4, 0x2000, 1024, 56));
}

ALWAYS void strike_with(Strike *m, int kind, Shot *s) {
    m->hit.source = s->owner;
    m->hit.direction = s->direction;
    m->hit.attack = ENERGY_ATTACK;
    m->hit.scale = 1024;
    m->area = s->box;
    m->kind = kind;
    m->sender = s;
}

ALWAYS void advance(LineShot *s) {
    s->shot.place.x += s->velocity.x;
    s->shot.place.y += s->velocity.y;
    SHOT_BOUNDS(s);
}

ALWAYS int struck_by(const LineShot *s, const Strike *m) {
    return m->sender != s && overlap(&m->area, &s->shot.box);
}

ALWAYS Point pixel_place(const Actor *a) { return (Point){a->x >> 8, a->y >> 8}; }
ALWAYS Point add(Point p, const Point *offset) { return (Point){p.x + offset->x, p.y + offset->y}; }

ALWAYS int in_view_and_free(const Shot *s) {
    return overlap(&DISPLAY->camera, &s->box) && TILES_CLEAR(&s->box, DISPLAY->shot_cells);
}

// The shot of an enemy shot at his box. True if anyone answered.
ALWAYS int strike_with_shot(Shot *s, Strike *m) {
    m->hit.source = s->owner_actor;
    m->hit.direction = s->direction;
    m->hit.attack = SHOT_ATTACK;
    m->hit.scale = 1024;
    m->area = s->box;
    m->kind = 0;
    m->sender = s;
    return FIRST_RESPONSE_B(0, m);
}

ALWAYS int less(int speed, int loss) { return speed < loss ? 0 : speed - loss; }

// Common entrance; the state immediately ends if there is `most` shooting.
ALWAYS void enter_throw(Actor *a, int most) {
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
    SET_ANIMATION(a, 18);
    if (COUNT_RESPONSES(ASK_STICKY) >= most)
        a->timer = 24;
}

// Three images of eight; true at the beginning of the second, when to shoot.
ALWAYS int tick_throw(Actor *a) {
    if (++a->timer >= 24) {
        CHANGE_STATE(a, STATE_STAND);
        return 0;
    }
    a->frame = a->timer >> 3;
    return a->timer == 8;
}

ALWAYS Point pixels(const Point *place) { return (Point){place->x >> 8, place->y >> 8}; }

ALWAYS void request_program(const void *program, Actor *a) {
    Request *r = ALLOCATE(sizeof *r);
    if (r) {
        r->delay = 1;
        r->methods = TABLE_Request;
        r->program = program;
        r->actor = a;
    }
    ACTORS_B->requests.items[ACTORS_B->requests.count++] = r;
}

ALWAYS void face_player_b(FaceCommand *face, Actor *a) {
    *face = (FaceCommand){TABLE_FaceActorCommand, 0, PLAYER};
    FACE_ACTOR(face, a ? a->commands_bytes8 : 0);
}

ALWAYS void drop_face_command(FaceCommand *face) {
    face->methods = TABLE_Command;
    if (face->next)
        METHOD(SetNumber, face->next, 0)(face->next, 1);
}

ALWAYS void *new_condition(uintptr_t methods, const RuleA *rule, Actor *a) {
    void *action = rule->child->create(rule->child, a);
    Condition *c = ALLOCATE(sizeof *c);
    if (c) {
        c->methods = methods;
        c->action = action;
    }
    return c;
}

ALWAYS void move_lob(Lob *s) {
    s->shot.place.x += s->speed.x;
    s->shot.place.y += s->speed.y;
}

// 080264CC
void *shared_action_80499fc(void) { return SHARED_ACTION_80499FC; }

// 080264D4
void enter_bullet_state(void *state, Actor *a) {
    (void)state;
    enter_shooting(a);
}

// 080264EA
void tick_bullet_state(void *state, Actor *a) {
    (void)state;
    if (++a->timer >= 16) {
        CHANGE_STATE(a, STATE_IDLE);
        return;
    }
    a->frame = a->timer >> 2;
    if (a->timer != 4 || LARGEST_FREE() < 128)
        return;
    Point p = muzzle(a, (const Point *)DATA_in_tick_bullet_state);
    ADD_ACTOR(create_bullet(0, &p, a->direction, a));
    PLAY(28);
}

// 08026588
void begin_bullet(void *action, Actor *a) {
    (void)action;
    begin_shooting(a, ANIMATION_SHOOT, BULLET_STATE);
}

// 080265D6
int bullet_done(void *action, const Actor *a) {
    (void)action;
    return a->state != BULLET_STATE;
}

// 080265E8
void *shared_bullet(void) { return BULLET_ACTION; }

// 0802660C
void enter_wave_state(void *state, Actor *a) {
    (void)state;
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
}

// 08026618
void tick_wave_state(void *state, Actor *a) {
    (void)state;
    if (++a->timer >= 32) {
        for (int i = 0; i < ACTORS->active.count; ++i)
            if (ACTORS->active.items[i] == LAST_WAVE)
                return;
        CHANGE_STATE(a, STATE_IDLE);
        return;
    }
    a->frame = a->timer >> 3;
    if (a->frame > 2)
        a->frame = ((a->frame + 1) & 1) + 1;
    if (a->timer != 8 || LARGEST_FREE() < 128)
        return;
    Point p = muzzle(a, (const Point *)DATA_in_tick_wave_state);
    LAST_WAVE = CREATE_WAVE(&p, a->direction, a);
    ADD_ACTOR(LAST_WAVE);
}

// 080266D8
void begin_wave(void *action, Actor *a) {
    (void)action;
    begin_shooting(a, ANIMATION_WAVE, WAVE_STATE);
}

// 08026726
int wave_done(void *action, const Actor *a) {
    (void)action;
    return a->state != WAVE_STATE;
}

// 08026738
void *shared_wave(void) { return WAVE_ACTION; }

// 08026754
void enter_rocket_state(void *state, Actor *a) {
    (void)state;
    enter_shooting(a);
}

// 0802676A
void tick_rocket_state(void *state, Actor *a) {
    (void)state;
    if (++a->timer >= 32) {
        CHANGE_STATE(a, STATE_IDLE);
        return;
    }
    a->frame = a->timer >> 3;
    if (a->timer != 8 || LARGEST_FREE() < 128)
        return;
    Point p = muzzle(a, (const Point *)DATA_in_tick_rocket_state);
    ADD_ACTOR(create_line_shot(0, &p, a->direction, a));
    PLAY(28);
}

// 08026808
void begin_rocket(void *action, Actor *a) {
    (void)action;
    begin_shooting(a, ANIMATION_SHOOT, ROCKET_STATE);
}

// 08026856
int rocket_done(void *action, const Actor *a) {
    (void)action;
    return a->state != ROCKET_STATE;
}

// 08026868
void *shared_rocket(void) { return ROCKET_ACTION; }

// 0802688C
int aligned_with_target(void *action, const Actor *a) {
    (void)action;
    const Actor *target = TARGET;
    if (!target || !target->vulnerable)
        return 0;
    Rect box;
    ACTOR_BOUNDS(&box, target);
    Point to = centre(&box);
    ACTOR_BOUNDS(&box, a);
    Point from = centre(&box);
    return distance(to.x - from.x) < 16 || distance(to.y - from.y) < 16;
}

// 0802692C
void *create_when_aligned(const Rule *r, Actor *a) {
    void *inner = r->inner->create(r->inner, a);
    ConditionalAction *c = ALLOCATE(sizeof *c);
    if (c) {
        c->methods = TABLE_WhenAlignedCondition;
        c->inner = inner;
    }
    return c;
}

// 08026954
LaunchState *init_launch_state(LaunchState *s, const Point *v) { return new_launch_state(s, v); }

// 0802697E
void enter_launch_state(void *state, Actor *a) {
    (void)state;
    enter_shooting(a);
}

// 08026994
void tick_launch_state(LaunchState *s, Actor *a) {
    if (++a->timer >= 24) {
        CHANGE_STATE(a, STATE_IDLE);
        return;
    }
    a->frame = a->timer >> 3;
    if (a->timer != 16 || LARGEST_FREE() < 256)
        return;
    Point p = muzzle(a, (const Point *)DATA_in_tick_launch_state);
    ADD_ACTOR(CREATE_BOMB(&p, &s->velocity, a));
}

// 08026A26
void begin_bomb(void *action, Actor *a) {
    (void)action;
    face_player(a);
    Point to = to_pixels(PLAYER->place), from = to_pixels(a->place);
    Point throw = {to.x - from.x, to.y - from.y};
    if (a->direction < 2)
        throw.x = 0;
    else
        throw.y = 0;
    throw.x = clamp(throw.x, -128, 128);
    throw.y = clamp(throw.y, -128, 128);
    LaunchState *s = new_launch_state(0, &throw);
    SET_ANIMATION(a, ANIMATION_SHOOT);
    SET_STATE(a, s);
}

// 08026B1A
int bomb_done(void *action, Actor *a) {
    (void)action;
    return IN_STATE(a, STATE_IDLE);
}

// 08026B2C
void *shared_bomb(void) { return BOMB_ACTION; }

// 080274B4
LineShot *create_bullet(LineShot *s, const Point *at, int direction, Actor *owner) {
    return new_line_shot(s, at, direction, owner, 128, TABLE_Bullet,
                         (const Frame *)DATA_effet_effet_0874e968_0,
                         (const Point *)DATA_in_create_bullet);
}

// 08027516
void burst_bullet(LineShot *s) {
    Point p = to_pixels(s->shot.place);
    REMOVE_ACTOR(s);
    add_blast(&p);
}

// 08027562
void tick_bullet(LineShot *s, int hits) {
    if ((++s->age & 3) == 0) {
        switch (s->age >> 2 & 3) {
        case 1:
        case 2:
            s->shot.frame += 4;
            break;
        default:
            s->shot.frame -= 4;
            break;
        }
    }
    advance(s);
    if (!overlap(&DISPLAY->camera, &s->shot.box)) {
        REMOVE_ACTOR(s);
        return;
    }
    if (!TILES_CLEAR(&s->shot.box, DISPLAY->shot_cells)) {
        burst_bullet(s);
        return;
    }
    if (!hits || !s->shot.owner)
        return;
    Strike m;
    strike_with(&m, 0, &s->shot);
    if (FIRST_RESPONSE(0, &m))
        burst_bullet(s);
}

// 0802764E
int bullet_message(LineShot *s, int kind, void *data) {
    if (kind != 0)
        return SHOT_MESSAGE(s, kind, data);
    if (!struck_by(s, data))
        return 0;
    burst_bullet(s);
    return 1;
}

// 080276A8
LineShot *create_line_shot(LineShot *s, const Point *at, int direction, Actor *owner) {
    return new_line_shot(s, at, direction, owner, 256, TABLE_LineShot, LINE_FRAMES,
                         (const Point *)DATA_in_create_line_shot);
}

// 0802770C
void burst_line_shot(LineShot *s) {
    Point p = to_pixels(s->shot.place);
    REMOVE_ACTOR(s);
    PLAY(46);
    add_blast(&p);
}

// 0802776E
void tick_line_shot(LineShot *s, int hits) {
    if ((++s->age & 3) == 0 && LARGEST_FREE() >= 64) {
        Point p = {(s->shot.place.x - (s->velocity.x * 2048 >> 8)) >> 8,
                   (s->shot.place.y - (s->velocity.y * 2048 >> 8)) >> 8};
        ADD_ACTOR(CREATE_FLASH(0, &p, LINE_FRAMES + 4, 3, 0x2AAA, 64, 56));
    }
    advance(s);
    if (!overlap(&DISPLAY->camera, &s->shot.box)) {
        REMOVE_ACTOR(s);
        return;
    }
    if (!TILES_CLEAR(&s->shot.box, DISPLAY->shot_cells)) {
        burst_line_shot(s);
        return;
    }
    if (!hits || !s->shot.owner)
        return;
    Strike m;
    strike_with(&m, 0, &s->shot);
    if (!FIRST_RESPONSE(0, &m))
        return;
    PLAY(RANDOM_BELOW(2) + 48);
    burst_line_shot(s);
}

// 080278E2
int line_shot_message(LineShot *s, int kind, void *data) {
    if (kind != 0)
        return SHOT_MESSAGE(s, kind, data);
    if (!struck_by(s, data))
        return 0;
    burst_line_shot(s);
    return 1;
}

// 08027948
int find_enemy_kind(const Sheet *sheet, const Definition *definition) {
    if (FIND_SHEET(149) == sheet)
        sheet = FIND_SHEET(146);
    for (int i = 0; i < CARD_COUNT; ++i) {
        const Card *c = &CARDS[i];
        if (FIND_SHEET(c->sheet) != sheet)
            continue;
        if (definition ? c->definition >= 0 && &DEFINITIONS[c->definition] == definition
                       : c->definition < 0)
            return i;
    }
    for (int i = 0; i < CARD_COUNT; ++i) {
        const Card *c = &CARDS[i];
        if (definition && (c->definition < 0 || &DEFINITIONS[c->definition] != definition))
            continue;
        if (FIND_SHEET(c->sheet) == sheet)
            return i;
    }
    return -1;
}

// 0802C790
SmallShot *create_small_shot(SmallShot *s, const Point *origin, int direction, Actor *owner) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    INIT_SHOT_B(&s->shot, 64, owner);
    s->shot.methods = TABLE_SmallShot;
    s->age = 0;
    s->shot.place = (Point){origin->x * 256, origin->y * 256};
    s->shot.frame = SMALL_SHOT_FRAMES;
    s->velocity = SMALL_SHOT_SPEEDS[direction];
    s->shot.flags = 56;
    SHOT_BOUNDS(&s->shot);
    return s;
}

// 0802C7EA
void tick_small_shot(SmallShot *s, int hits) {
    s->shot.place.x += s->velocity.x;
    s->shot.place.y += s->velocity.y;
    s->shot.frame = SMALL_SHOT_FRAMES + (++s->age >> 3 & 1);
    SHOT_BOUNDS(&s->shot);
    if (!in_view_and_free(&s->shot)) {
        REMOVE_ACTOR(s);
        return;
    }
    if (!hits || !s->shot.owner_actor)
        return;
    Strike m;
    if (strike_with_shot(&s->shot, &m))
        REMOVE_ACTOR(s);
}

// 0802C8AE
int small_shot_message(SmallShot *s, int kind, const void *argument) {
    if (kind)
        return SHOT_MESSAGE(&s->shot, kind, argument);
    const Strike *m = argument;
    if (m->sender == s || !overlap(&m->area, &s->shot.box))
        return 0;
    REMOVE_ACTOR(s);
    return 1;
}

// 0802C074
void enter_small_shot(void *state, Actor *a) {
    (void)state;
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
    SET_ANIMATION(a, 19);
}

// 0802C08A
void tick_small_shot_state(void *state, Actor *a) {
    (void)state;
    if (++a->timer >= 32) {
        CHANGE_STATE(a, STATE_STAND);
        return;
    }
    a->frame = a->timer >> 3;
    if (a->timer != 8 || LARGEST_FREE() < 128)
        return;
    Point p = add(pixel_place(a), &SMALL_SHOT_MUZZLES[a->direction]);
    ADD_ACTOR(create_small_shot(0, &p, a->direction, a));
    PLAY_B(SOUND(61));
}

// 0802C12E
void begin_small_shot(void *action, Actor *a) {
    (void)action;
    face_player(a);
    SET_ANIMATION(a, 19);
    SET_ACTOR_STATE(a, SHOOTING);
}

int small_shot_done(void *action, const Actor *a) {
    (void)action;
    return a->state != SHOOTING;
}

void *shared_small_shot(void) { return (void *)RAM_small_shot_action; }

// ---------------------------------------------------------------------------
// Sticky shot by Mummy and Pharaoh Totenhotep (table 0804A830): he hangs on the player and slows
// him down until he shakes the arrows.

// 0802D79C
StickyShot *create_sticky_shot(StickyShot *s, const Point *origin, int direction, Actor *owner,
                               int diagonal) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    INIT_SHOT_B(&s->shot, 256, owner);
    s->shot.methods = TABLE_StickyShot;
    s->age = 0;
    s->shot.place = (Point){origin->x * 256, origin->y * 256};
    s->images = STICKY_FRAMES + 3 * (direction >> 1) + (diagonal ? 6 : 0);
    s->shot.frame = s->images;
    s->stuck = 0;
    s->stick_in = 0;
    s->velocity = STICKY_SPEEDS[direction][diagonal ? 1 : 0];
    s->shot.flags = 55;
    SHOT_BOUNDS(&s->shot);
    return s;
}

// 0802D826
void stick_to_player(StickyShot *s) {
    s->shot.place.x = PLAYER_B->actor.x + 1024;
    s->shot.place.y = PLAYER_B->actor.y - STICKY_HEIGHTS[NEXT_HEIGHT] * 256;
    NEXT_HEIGHT = (NEXT_HEIGHT + 1) & 7;
    s->images = STICKY_FRAMES + 3;
    s->stuck = 1;
    s->offset = (Point){PLAYER_B->actor.x - s->shot.place.x, PLAYER_B->actor.y - s->shot.place.y};
}

// 0802D89A
void burst_sticky_shot(StickyShot *s) {
    Point p = {s->shot.place.x >> 8, s->shot.place.y >> 8};
    REMOVE_ACTOR(s);
    if (LARGEST_FREE() < 1024)
        return;
    ADD_ACTOR(CREATE_FLASH(0, &p, BURST_FRAMES, 4, 8192, 1024, 56));
}

// 0802D8E6
void slow_player(void) {
    Player *p = PLAYER_B;
    if (!p || !p->actor.vulnerable)
        return;
    METHOD(void (*)(Object *, Player *), p->form, 0)(p->form, p);
    int loss = COUNT_RESPONSES(ASK_STUCK) * 48;
    p->walk_speed = less(p->walk_speed, loss);
    p->dash_speed = less(p->dash_speed, loss);
}

// 0802D940
void tick_sticky_shot(StickyShot *s, int hits) {
    slow_player();
    s->shot.frame = s->images + (s->age >> 3);
    if (s->stuck) {
        s->shot.place = (Point){PLAYER_B->actor.x - s->offset.x, PLAYER_B->actor.y - s->offset.y};
        if (PRESSED_OFTEN(KEYS, KEY_ARROWS, 8, 60)) {
            REMOVE_ACTOR(s);
            slow_player();
            return;
        }
    } else {
        s->shot.place.x += s->velocity.x;
        s->shot.place.y += s->velocity.y;
        if (++s->age == 24)
            s->age = 0;
    }
    SHOT_BOUNDS(&s->shot);
    if (s->stick_in && --s->stick_in == 0)
        stick_to_player(s);
    if (s->stuck || s->stick_in > 0)
        return;
    if (!in_view_and_free(&s->shot)) {
        REMOVE_ACTOR(s);
        return;
    }
    if (!hits || !s->shot.owner_actor)
        return;
    Strike m;
    if (!strike_with_shot(&s->shot, &m))
        return;
    int stuck = COUNT_RESPONSES(ASK_STUCK);
    Rect box;
    HIT_BOX(&box, &PLAYER_B->actor);
    if (overlap(&m.area, &box)) {
        PLAY_B(SOUND(RANDOM_BELOW(2) + 48));
        if (stuck < 8) {
            s->stick_in = 4;
            return;
        }
    }
    burst_sticky_shot(s);
}

// 0802DB10
int sticky_shot_message(StickyShot *s, int kind, const void *argument) {
    switch (kind) {
    case 0: {
        const Strike *m = argument;
        if (m->sender == s || !overlap(&m->area, &s->shot.box) || s->stuck)
            return 0;
        burst_sticky_shot(s);
        return 1;
    }
    case ASK_STICKY:
        return 1;
    case ASK_STUCK:
        return s->stuck;
    }
    return SHOT_MESSAGE(&s->shot, kind, argument);
}

// 0802D0B0
void enter_sticky_throw(void *state, Actor *a) {
    (void)state;
    enter_throw(a, 12);
}

// 0802D0DC
void tick_sticky_throw(void *state, Actor *a) {
    (void)state;
    if (!tick_throw(a) || LARGEST_FREE() < 128)
        return;
    Point p = add(pixel_place(a), &STICKY_MUZZLES[a->direction]);
    ADD_ACTOR(create_sticky_shot(0, &p, a->direction, a, 0));
}

// 0802D16C
void begin_sticky_throw(void *action, Actor *a) {
    (void)action;
    face_player(a);
    SET_ANIMATION(a, 18);
    SET_ACTOR_STATE(a, THROWING);
}

int sticky_throw_done(void *action, const Actor *a) {
    (void)action;
    return a->state != THROWING;
}

void *shared_sticky_throw(void) { return (void *)RAM_sticky_throw_action; }

// 0802D1E8
void enter_sticky_ring(void *state, Actor *a) {
    (void)state;
    enter_throw(a, 32);
}

// 0802D214
void tick_sticky_ring(void *state, Actor *a) {
    (void)state;
    if (!tick_throw(a))
        return;
    for (int i = 0; i < 4; i++) {
        if (LARGEST_FREE() < 256)
            return;
        for (int diagonal = 0; diagonal < 2; diagonal++) {
            Point p = add(pixel_place(a), &AROUND_MUZZLES[i][diagonal]);
            ADD_ACTOR(create_sticky_shot(0, &p, i, a, diagonal));
        }
    }
}

// 0802D2F0
void begin_sticky_ring(void *action, Actor *a) {
    (void)action;
    SET_ANIMATION(a, 18);
    SET_ACTOR_STATE(a, THROWING_AROUND);
}

int sticky_ring_done(void *action, const Actor *a) {
    (void)action;
    return a->state != THROWING_AROUND;
}

void *shared_sticky_ring(void) { return (void *)RAM_sticky_ring_action; }

// 08033D84
void enter_lob_state(State *s, Actor *a) {
    (void)s;
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
    SET_ANIMATION(a, ANIMATION_LOBBING);
}

// 08033D9A
void tick_lob_state(State *s, Actor *a) {
    (void)s;
    if (++a->timer >= 32) {
        CHANGE_STATE(a, STATE_IDLE);
        return;
    }
    a->frame = a->timer >> 3;
    if (a->timer != 8)
        return;
    Actor *p = PLAYER;
    if (!p)
        return;
    int miss_x = RANDOM_BELOW(64) - 32;
    int miss_y = RANDOM_BELOW(64) - 32;
    if (LARGEST_FREE() < 128)
        return;
    Point from = pixels(&a->place);
    from.x += LOB_OFFSETS[a->direction].x;
    from.y += LOB_OFFSETS[a->direction].y;
    Rect r;
    ACTOR_BOUNDS(&r, p);
    Point to = centre(&r);
    to.x += miss_x;
    to.y += miss_y;
    ADD_ACTOR(create_lob(0, &from, &to, a));
}

// 08033E78
void enter_lob_action(void *action, Actor *a) {
    (void)action;
    FaceCommand face;
    face_player_b(&face, a);
    State *s = ALLOCATE(sizeof *s);
    if (s)
        s->methods = TABLE_LobState;
    SET_ANIMATION(a, ANIMATION_LOB);
    SET_ACTOR_STATE(a, s);
    drop_face_command(&face);
}

// 08033ED6
int tick_lob_action(void *action, Actor *a) {
    (void)action;
    return IN_STATE(a, STATE_IDLE);
}

// 08033EE8.
void *shared_lob(void) { return (void *)RAM_lob_action; }

// 08033F04
void *create_if_ground_clear(const RuleA *rule, Actor *a) {
    return new_condition(TABLE_IfGroundClearCondition, rule, a);
}

// 08033F28
Lob *create_lob(Lob *s, const Point *from, const Point *to, Actor *owner) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    INIT_SHOT(s, 64, owner);
    s->shot.methods = TABLE_Lob;
    s->left = LOB_TIME;
    s->shot.place = (Point){from->x << 8, from->y << 8};
    s->speed.x = (to->x - from->x) * 1491 >> 8; // 1491: 65536 / 44
    s->speed.y = (((to->y - from->y) * 1491 - 47712) >> 8) - 512;
    s->shot.frame = LOB_FRAME;
    s->shot.flags = 56;
    SHOT_BOUNDS(s);
    return s;
}

// 08033FA4
void tick_lob(Lob *s, int hits) {
    s->speed.y += LOB_GRAVITY;
    move_lob(s);
    s->speed.y += LOB_GRAVITY;
    move_lob(s);
    SHOT_BOUNDS(s);
    if (--s->left)
        return;
    if (hits) {
        Point at = pixels(&s->shot.place);
        Strike m;
        m.kind = 0;
        m.area = (Rect){at.x - LOB_REACH->x, at.y - LOB_REACH->y, at.x + LOB_REACH->x,
                        at.y + LOB_REACH->y};
        m.hit.source = s->shot.owner_actor;
        m.hit.direction = s->shot.direction;
        m.hit.scale = 0;
        m.hit.attack = ATTACK_LOB;
        m.sender = s;
        if (FIRST_RESPONSE(MESSAGE_HIT_1, &m))
            request_program(LOB_PROGRAM, 0);
    }
    if (LARGEST_FREE() >= 1024) {
        int speed = RANDOM_BELOW(0x1000) + 0x1000;
        Point p = pixels(&s->shot.place);
        ADD_ACTOR(CREATE_FLASH(0, &p, FLASH_FRAMES, 4, speed, 1024, 56));
    }
    REMOVE_ACTOR(s);
}
