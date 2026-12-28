// Enemy melee attacks.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct ActorA ActorA;
typedef struct ActorB ActorB;
typedef struct Hit Hit;
typedef struct Placement Placement;
typedef struct Rule Rule;
typedef struct RuleA RuleA;
typedef struct RuleB RuleB;
typedef struct RuleC RuleC;
typedef struct Sheet Sheet;

struct Sheet {
    uint8_t unknown0[8];
    uint8_t size[2]; // +8: width and height of the right-of-way to the ground
};

typedef struct {
    int32_t x, y;
} Point;

typedef struct {
    int32_t count; // +00: number of images
} Animation;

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
    int16_t shift_x; // +372: image shift
    int16_t shift_y; // +374: image shift
    uint8_t unknown376[20];
    union {
        uint8_t commands[8];         // +396
        uint32_t commands_uword2[2]; // +396: sequence of orders
    };
    uint8_t unknown404[8];
    uint32_t footprint; // +412: right-of-way to the ground, read by 080097C2
    Point place;        // +416: in 1/256 of pixel
    int32_t z;          // +424
    uint8_t unknown428[4];
    uint16_t strength;       // +432
    uint16_t power;          // +434
    uint16_t defense;        // +436
    uint16_t energy_defense; // +438
    uint8_t unknown440[16];
    int32_t guarding;   // +456
    int32_t vulnerable; // +460
    uint8_t side;       // +464: camp copied in the blows
    uint8_t unknown465[51];
    int32_t push; // +516: during action 0804CB80, direction of last hit received: PUSHED; 0, none
    uint8_t unknown520[12];
    int32_t context[4]; // +532: variables specific to the game's programs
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
    void *source;         // +12
    int32_t critical;     // +16
    uint32_t raw;         // +20
    int32_t damage;       // +24: in 1/1024 of life point
};
_Static_assert(sizeof(Hit) == 28, "Hit");

typedef void *Create(const Rule *, Actor *);

// Enemy rules: +0 create action, +4 respond to a blow, +8 dead, then values.
struct Rule {
    Create *create;    // +0
    uintptr_t receive; // +4
    uintptr_t finish;  // +8
};
_Static_assert(sizeof(Rule) == 12, "Rule");

typedef struct {
    int16_t x, y;
} Point16;

// Placement of an enemy, as in the data of a map.
struct Placement {
    uint8_t unknown0[8];
    int32_t kind; // +8: DEFINITIONS line
    union {
        Point16 position; // +12: in pixels
        struct {
            int16_t x; // +12: in pixels
            int16_t y; // +14: in pixels
        };
    };
    int32_t sheet;    // +16
    uintptr_t finish; // +20: called after his death
    uint32_t path[2]; // +24
};
_Static_assert(sizeof(Placement) == 32, "Placement");

typedef void (*SetNumber)(void *, int);
typedef struct {
    int32_t left, top, right, bottom;
} Rect;

// Message 0: A hit on a map area.
typedef struct {
    uint8_t kind, pad1[3]; // 0: an enemy hit
    Rect area;             // +04
    Hit hit;               // +14
    void *sender;          // +30
} Strike;

struct RuleA {
    void *(*create)(const RuleA *, Actor *);
    int (*receive)(const RuleA *, Actor *, const Hit *);
    void (*finish)(const RuleA *, Actor *, const Hit *);
    union {
        int32_t value;
        const RuleA *child;
    }; // +0C
};

typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;
typedef struct {
    uintptr_t methods;
    uint8_t unknown4, pad5[3];
} GrabState; // 0804C284

typedef struct {
    uintptr_t methods;         // 0804B788
    Point step;                // +4: one pixel per image on each axis
    uint8_t dashing, pad13[3]; // +C
} SwoopState;

typedef struct {
    uintptr_t methods;
    Point speed;
} GlideAction; // table 0804CB80, zeroed when entering (0804EB5C)
typedef struct {
    int32_t value, ready;
} LazyNumber;

typedef struct {
    uintptr_t methods; // Table 0804CFDC
    Point speed;       // +04
    int32_t force;     // +0C: value of the rule
    int32_t frames;    // +10: images that remain
} BounceAction;

typedef int (*AskNumber)(void *, int);

typedef struct {
    Actor actor;
    uint8_t unknown224[0x68];
    int32_t health;                 // +28C: life points × 1024
    uint8_t hit_direction, removed; // +290: direction of last shot; removed from map
    uint8_t pad292[2];
    int32_t last_critical, last_type3; // +294
} Enemy;

typedef struct {
    uint8_t bytes[28];
} Definition; // kind of enemy, a line of DEFINITIONS

typedef struct {
    uint8_t unknown0[0x610];
    struct {
        int32_t count;
        void *items[32];
    } requests; // +610
} Manager;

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
    int32_t turn_wait;
} StalkAction; // 08049E20
typedef struct {
    uintptr_t methods;
    uint8_t shift;
} PunchState; // 0804CCA4

typedef struct {
    uint8_t unknown0[0x54];
    const Animation *animations[]; // +54
} SheetA;

typedef struct {
    void *first, *owner;
} Commands;

struct ActorA {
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
    const SheetA *sheet; // +058
    uint8_t unknown5C[0x130];
    Commands commands; // +18C
    uint8_t unknown194[12];
    Point place; // +1A0: 1/256 pixel
    uint8_t unknown1A8[0x48];
    ActorA *followers, *leader; // +1F0: first follower, leader
    ActorA *next;               // +1F8: next follower
    uint8_t unknown1FC[0x18];
    int32_t spot; // +214: here, row of the designated place (0-4)
    uint8_t unknown218[12];
};

struct RuleC {
    void *(*create)(const RuleC *, ActorA *);
    int (*receive)(const RuleC *, ActorA *, const Hit *);
    uintptr_t finish;
    union {
        int32_t value;
        const RuleC *child;
    }; // +12
};

typedef struct {
    uintptr_t methods;
    int32_t started;
} StartAction; // actions that prepare for their first image
typedef struct {
    uintptr_t methods;
    int32_t started;
    void *state;
} StateAction;
typedef struct {
    uintptr_t methods;
    void *beam;
} FlashState; // 0804D438

struct ActorB {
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
    const SheetA *sheet; // +058
    uint8_t unknown5C[0x130];
    Commands commands; // +18C
    uint8_t unknown194[12];
    Point place; // +1A0: 1/256 pixel
    uint8_t unknown1A8[0x24];
    int32_t vulnerable; // +1CC
    uint8_t unknown1D0[0x24];
    ActorB *leader, *next; // +1F4: leader, next follower
    uint8_t unknown1FC[4];
    const SheetA *own_sheet; // +200: here, sheet to be taken back at the end of the treat
    uint8_t unknown204[0x8C];
    uint8_t hit_direction; // +290: enemy only; direction of last shot received
};

typedef struct {
    uintptr_t methods;
    uint8_t hurts;
} CandyEndAction;
typedef struct {
    uintptr_t methods;
    void *next;
    ActorB *target;
} FaceCommand; // 0804AE70
typedef struct {
    Rule rule;
    const Rule *child;
} WrapRule; // +C

// Condition that envelops an action (base 080342A8) ; method +20: is it true?
typedef struct {
    uintptr_t methods;
    void *action;   // +4
    int32_t active; // +8: action entered; set to 0 when entering
} Condition;

typedef struct {
    Condition base;
    int32_t strength;       // +C: times the ordinary force
    int32_t keep_direction; // +10: the gaze changes only during the calculation
} StrikeCondition;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

enum { DOWN, UP, LEFT, RIGHT }; // directions; ^ 1 gives the opposite
#define PUSHED 128
#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define PASS_CELLS(a, on) METHOD(SetNumber, a, 72)(a, on) // his own cells no longer bother him
#define FILL_CELLS(a, area, on) METHOD(void (*)(void *, const Rect *, int), a, 76)(a, area, on)
#define FITS_RECT(a, area) METHOD(int (*)(void *, const Rect *), a, 80)(a, area)
#define FITS_AT(a, p) METHOD(int (*)(void *, const Point *), a, 84)(a, p)
#define TELL(a, kind, m) METHOD(int (*)(void *, int, const void *), a, 36)(a, kind, m)
#define STATE_IDLE 0
enum { MESSAGE_HIT = 0, MESSAGE_SHEET = 5, MESSAGE_PAUSED_FRAME = 12 };
#define KEY_A 1
#define KEY_B 2
#define KEY_ARROWS 240
#define KEYS_MASHED (KEY_A | KEY_B | KEY_ARROWS)
#define DISPLAY ((void *)RAM_display)
#define ACTORS ((void *)RAM_actors)
#define KEYS ((const volatile Keys *)RAM_input)
#define PLAYER (*(Actor *volatile *)RAM_player)
#define TARGET (*(Actor *volatile *)RAM_target) // Character targeted by enemies
#define IDLE ((void *)RAM_idle_001b00)          // waiting state on a fixed image
#define EFFECTS RAM_sound_effects               // 03003898 + 0x5C4
#define SINE ((const int32_t *)DATA_sine)       // 256 values
#define SOUND(n) (DATA_sound + 12 * (n))
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_words)((void *)(to), from, bytes)
#define FLOAT_TO_INT(bits) CALL(int (*)(uint32_t), ROM_float_to_int)(bits)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define PLAY(n)                                                                                    \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, SOUND(n), 64, 0)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define FIRST_RESPONSE(kind, m)                                                                    \
    CALL(int (*)(void *, int, const void *), ROM_first_response)(ACTORS, kind, m)
#define PLACE_CLEAR(p, size)                                                                       \
    CALL(int (*)(const void *, const Point *, const uint8_t *), ROM_box_clear_third)               \
    (DISPLAY, p, size)
#define FIND_SHEET(n) CALL(const Sheet *(*)(int), ROM_actor_sheet)(n)
#define ACTOR_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds)(out, a)
#define HIT_BOX(out, a) CALL(void (*)(Rect *, const Actor *), ROM_hit_box)(out, a)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_ACTOR_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define REST_ACTOR(a) CALL(void (*)(Actor *), ROM_rest_actor)(a)
#define SET_HIT_HANDLER(player, h) CALL(void (*)(Actor *, void *), ROM_set_hit_handler)(player, h)

#define CREATE_ENEMY(e, placement, definition, index)                                              \
    CALL(void *(*)(void *, const Placement *, const void *, int), ROM_create_enemy)                \
    (e, placement, definition, index)

// At least `count` presses on these keys during the last `frames` images.
#define PRESSED_OFTEN(mask, count, frames)                                                         \
    CALL(int (*)(const volatile Keys *, int, int, int), ROM_pressed_often)                         \
    (KEYS, mask, count, frames)

#define HELPER ((const Placement *)DATA_helper) // type 14, chart 45
#define HELPER_DEFINITION ((const void *)DATA_helper_definition)
#define HELPER_SHEET 45
#define GRAB_STATE ((void *)RAM_grab_state)
#define GRABBED_HANDLER                                                                            \
    ((void *)RAM_grabbed_handler) // player's response to shots during the take (table 08049EAC)
#define DEFAULT_HANDLER ((void *)RAM_default_hit_handler)
#define ANIMATION_GRAB 18
#define ANIMATION_DASH 14
#define DASH_REACH 32
#define TOP_SPEED 128
#define ACCELERATION ((LazyNumber *)RAM_acceleration) // static variable calculated at first passage
#define TOUCH_ATTACK ((const Attack *)DATA_touch_attack)
#define BOUNCE_SPEEDS ((const int32_t *)DATA_bounce_speeds) // -8, 8, 8, -8: opposite of direction
#define BACKING_STATE ((void *)RAM_backing)
#define IN_STATE(a, n) METHOD(AskNumber, a, 52)(a, n)
#define SEND(a, kind, m) METHOD(int (*)(void *, int, void *), a, 36)(a, kind, m)
#define DIE(a, event, hit) METHOD(void (*)(void *, int, const Hit *), a, 116)(a, event, hit)
#define STATE_WALK 1
enum { MESSAGE_HIT_1 = 1, MESSAGE_COUNT_SHEET = 5, MESSAGE_FIND_SHEET = 6, MESSAGE_MERGED = 32 };
#define PLAYER_B (*(Actor **)RAM_player)
#define DEFINITIONS ((const Definition *)DATA_definitions)
enum { SOUND_REFUSED = 38, SOUND_MOVE = 39, SOUND_SOLD = 41, SOUND_PUNCH = 62 };
#define ATTACK_PUNCH ((const Attack *)DATA_touch_attack)
#define PLAY_B(sound)                                                                              \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, sound, 64, 0)
#define LARGEST_FREE() CALL(int (*)(const void *), ROM_largest_free_tiles)(ACTORS)
#define REMOVE_ACTOR(o) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, o)
#define IMAGE_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_image_bounds)(out, a)

#define CREATE_ENEMY_B(placement, kind)                                                            \
    CALL(Enemy *(*)(Enemy *, const Placement *, const Definition *, int), ROM_create_enemy)        \
    (0, placement, &DEFINITIONS[kind], -1)

#define CREATE_BURST(p, flags)                                                                     \
    CALL(void *(*)(void *, const Point *, int), ROM_create_burst_flash)(0, p, flags)
#define TURN_WAIT 60
#define STALK_STEP 64    // in 1/256 of pixel per image
#define STALK_PROBE 2048 // one test every eight pixels
#define GANG_KINDS                                                                                 \
    ((const int32_t(*)[3])DATA_gang_kinds) // by family, then by force: DEFINITIONS lines
#define GANG_SHEETS ((const int32_t(*)[3])DATA_gang_sheets)
#define IDLE_B ((void *)RAM_hovering) // common state that animates loop
#define DEFINITION(kind) (DATA_definitions + 28 * (kind))
#define HEAL(a, amount) METHOD(void (*)(void *, const int32_t *), a, 96)(a, amount)
#define STATE_STAND 0
#define FIND_SHEET_B(n) CALL(const SheetA *(*)(int), ROM_actor_sheet)(n)
#define COUNT_RESPONSES(kind, m)                                                                   \
    CALL(int (*)(void *, int, const void *), ROM_count_event)(ACTORS, kind, m)
#define SET_ANIMATION_B(a, n) CALL(void (*)(ActorA *, int), ROM_set_animation)(a, n)
#define SET_ACTOR_STATE_B(a, s) CALL(void (*)(ActorA *, void *), ROM_set_actor_state)(a, s)
#define REST_ACTOR_B(a) CALL(void (*)(ActorA *), ROM_rest_actor)(a)

#define CREATE_ENEMY_C(placement, index)                                                           \
    CALL(ActorA *(*)(void *, const Placement *, uintptr_t, int), ROM_create_enemy)                 \
    (0, placement, DEFINITION((placement)->kind), index)

#define FOUR_FRAMES ((void *)RAM_four_frames)
#define HELPER_PLACEMENT ((const Placement *)DATA_helper_placement) // gender 146, chart 301
#define HELPER_PLACES ((const Point *)DATA_helper_places)
#define HELPERS 5
#define SHEET_HELPER 301
#define CREATE_FINAL_FLASH(p, a, level)                                                            \
    CALL(void *(*)(void *, const Point *, ActorA *, int), ROM_create_final_flash)(0, p, a, level)
#define PLAYER_C (*(ActorB **)RAM_player)
#define HIT_BOX_B(out, a) CALL(void (*)(Rect *, const ActorB *), ROM_hit_box)(out, a)
#define ACTOR_BOUNDS_B(out, a) CALL(void (*)(Rect *, const ActorB *), ROM_actor_bounds)(out, a)
#define IMAGE_BOUNDS_B(out, a) CALL(void (*)(Rect *, const ActorB *), ROM_image_bounds)(out, a)
#define SET_ANIMATION_C(a, n) CALL(void (*)(ActorB *, int), ROM_set_animation)(a, n)
#define SET_ACTOR_STATE_C(a, s) CALL(void (*)(ActorB *, void *), ROM_set_actor_state)(a, s)
#define CHANGE_SHEET(a, sheet) CALL(void (*)(ActorB *, const SheetA *), ROM_change_sheet)(a, sheet)
#define ROLL_DAMAGE(a, hit) CALL(void (*)(ActorB *, Hit *), ROM_roll_damage)(a, hit)

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

#define CREATE_FLASH(centre, flags)                                                                \
    CALL(void *(*)(void *, const Point *, int), ROM_create_burst_flash)(0, centre, flags)
#define DIRECTIONS ((const Point *)DATA_directions_07268c) // one pixel towards each direction
#define THUG_PUNCH ((void *)RAM_thug_punch)
#define MESSAGE(o, kind, m) METHOD(int (*)(void *, int, void *), o, 36)(o, kind, m)
#define HEAVY_BLOW_STATE ((void *)RAM_heavy_blow_state)

ALWAYS int overlap(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

ALWAYS Point bounds_centre(const Actor *a) {
    Rect r;
    ACTOR_BOUNDS(&r, a);
    return centre(&r);
}

ALWAYS int absolute(int v) { return v < 0 ? -v : v; }
ALWAYS int sign(int v) { return v > 0 ? 1 : -1; }

// Direction diagonally; a zero difference counts as negative.
ALWAYS Point diagonal(Point d, int size) { return (Point){sign(d.x) * size, sign(d.y) * size}; }

ALWAYS int approach(int speed, int distance) {
    if (distance > 0)
        return speed < TOP_SPEED ? speed + ACCELERATION->value : speed;
    return speed > -TOP_SPEED ? speed - ACCELERATION->value : speed;
}

ALWAYS int magnitude(int v) { return v < 0 ? -v : v; }

// From the middle of an actor's grip to that of the player, in pixels.
ALWAYS Point way_to_player(const Actor *a) {
    Rect r;
    ACTOR_BOUNDS(&r, PLAYER_B);
    Point player = centre(&r);
    ACTOR_BOUNDS(&r, a);
    Point own = centre(&r);
    return (Point){player.x - own.x, player.y - own.y};
}

ALWAYS void burst_on(const Rect *image) {
    if (LARGEST_FREE() < 1024)
        return;
    Point p = centre(image);
    ADD_ACTOR(CREATE_BURST(&p, 56));
}

ALWAYS void ensure_state(Actor *a, int state) {
    if (!IN_STATE(a, state))
        CHANGE_STATE(a, state);
}

ALWAYS Point stepped(Point p, int direction, int length) {
    switch (direction) {
    case DOWN:
        p.y += length;
        break;
    case UP:
        p.y -= length;
        break;
    case LEFT:
        p.x -= length;
        break;
    case RIGHT:
        p.x += length;
        break;
    }
    return p;
}

ALWAYS void choose_gang(int strength, Placement *p, int family) {
    p->kind = GANG_KINDS[family][strength];
    p->sheet = GANG_SHEETS[family][strength];
}

ALWAYS void add_gang_member(int strength, int x, int y) {
    Placement p;
    COPY(&p, (const void *)DATA_in_add_gang_member, sizeof p);
    p.x = x;
    p.y = y;
    choose_gang(strength, &p, RANDOM_BELOW(2));
    ADD_ACTOR(CREATE_ENEMY_B(&p, p.kind));
}

ALWAYS void begin_state(ActorA *a) {
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
}

// Creates a state or action of `bytes` bytes; only its table is filled, as in the original.
ALWAYS void *new_object(unsigned bytes, uintptr_t methods) {
    uintptr_t *s = ALLOCATE(bytes);
    if (s)
        *s = methods;
    return s;
}

// The animation n of his card is still the one he shows?
ALWAYS int shows_animation(const ActorA *a, int n) {
    return a->sheet->animations[n] == a->animation;
}

ALWAYS int slide(StartAction *k, ActorA *a, uintptr_t state, int step) {
    if (!k->started) {
        k->started = 1;
        SET_ANIMATION_B(a, 18);
        SET_ACTOR_STATE_B(a, (void *)state);
    }
    a->place.y += step;
    return !shows_animation(a, 18);
}

ALWAYS void begin_state_b(ActorB *a) {
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
}

// The animation n of his card is still the one he shows?
ALWAYS int shows_animation_b(const ActorB *a, int n) {
    return a->sheet->animations[n] == a->animation;
}

// Half of the enemy turned towards his target, a little enlarged: what a punch hit. `box` is his
// area of blows.
ALWAYS void punch_area(Rect *area, const Rect *box, ActorB *a) {
    if (a->direction == LEFT || a->direction == RIGHT) {
        Point middle = centre(box);
        area->top = middle.y;
        area->bottom = box->bottom + 3;
        area->left = a->direction == RIGHT ? middle.x : box->left - 4;
        area->right = a->direction == RIGHT ? box->right + 3 : middle.x;
    } else {
        Rect ground;
        ACTOR_BOUNDS_B(&ground, a);
        area->left = ground.left;
        area->right = ground.right;
        area->top = box->top;
        area->bottom = a->direction == DOWN ? box->bottom - 6 : ground.top;
    }
}

// Turns along a gap; evenly, high or low.
ALWAYS void face(ActorB *a, int dx, int dy) {
    if (magnitude(dx) > magnitude(dy))
        a->direction = dx > 0 ? RIGHT : LEFT;
    else
        a->direction = dy > 0 ? DOWN : UP;
}

ALWAYS int strike(ActorB *a, ActorB *target, Strike *m, int scale) {
    m->hit.source = a;
    m->hit.direction = a->direction;
    m->hit.attack = TOUCH_ATTACK;
    m->hit.scale = scale;
    m->kind = 0;
    m->sender = a;
    return METHOD(int (*)(void *, int, const Strike *), target, 36)(target, 0, m);
}

ALWAYS void play_punch(void) { PLAY_B(SOUND(48 + RANDOM_BELOW(2))); }

// Sclat in the middle of the image, with its noise, if there are enough tiles left.
ALWAYS void flash_over(ActorB *a) {
    if (LARGEST_FREE() < 1024)
        return;
    Rect image;
    IMAGE_BOUNDS_B(&image, a);
    Point middle = centre(&image);
    ADD_ACTOR(CREATE_FLASH(&middle, 55));
    PLAY_B(SOUND(46));
}

// Turns the enemy towards the player and hits the area ahead of him. True if the player has been
// hit. Same calculation as
// enter_melee (0802A0C4), without sounds.
ALWAYS int strike_player(Actor *a, Actor *player, int scale, int keep_direction) {
    Rect other, box, ground;
    Strike m;
    int before = a->direction;
    HIT_BOX(&other, player);
    HIT_BOX(&box, a);
    Point from = centre(&box), to = centre(&other);
    int dx = to.x - from.x, dy = to.y - from.y;
    if (magnitude(dx) > magnitude(dy)) {
        m.area.top = from.y;
        m.area.bottom = box.bottom + 3;
        if (dx > 0) {
            a->direction = RIGHT;
            m.area.left = from.x;
            m.area.right = box.right + 3;
        } else {
            a->direction = LEFT;
            m.area.left = box.left - 4;
            m.area.right = from.x;
        }
    } else {
        ACTOR_BOUNDS(&ground, a);
        m.area.left = ground.left;
        m.area.right = ground.right;
        m.area.top = box.top;
        if (dy > 0) {
            a->direction = DOWN;
            m.area.bottom = box.bottom - 6;
        } else {
            a->direction = UP;
            m.area.bottom = ground.top;
        }
    }
    m.kind = 0;
    m.hit.source = a;
    m.hit.direction = a->direction;
    m.hit.attack = TOUCH_ATTACK;
    m.hit.scale = scale;
    m.sender = a;
    if (keep_direction)
        a->direction = before;
    return MESSAGE(player, 0, &m);
}

static void play_blow(void) { PLAY_B(SOUND(RANDOM_BELOW(2) + 48)); }

ALWAYS void *new_strike(uintptr_t methods, const Rule *rule, Actor *a, int strength,
                        int keep_direction) {
    const Rule *child = ((const WrapRule *)rule)->child;
    void *action = child->create(child, a);
    StrikeCondition *c = ALLOCATE(sizeof *c);
    if (c) {
        c->base.methods = methods;
        c->base.action = action;
        c->strength = strength;
        c->keep_direction = keep_direction;
    }
    return c;
}

ALWAYS void *new_condition(uintptr_t methods, const Rule *rule, Actor *a) {
    const Rule *child = ((const WrapRule *)rule)->child;
    void *action = child->create(child, a);
    Condition *c = ALLOCATE(sizeof *c);
    if (c) {
        c->methods = methods;
        c->action = action;
    }
    return c;
}

// 0803044C
int receive_spawn_helper(const RuleA *rule, const Actor *a) {
    (void)rule;
    if (FIRST_RESPONSE(MESSAGE_SHEET, FIND_SHEET(HELPER_SHEET)))
        return 1;
    Point below = {a->place.x, a->place.y + (64 << 8)};
    if (!PLACE_CLEAR(&below, FIND_SHEET(HELPER_SHEET)->size))
        return 1;
    Placement p;
    COPY(
        &p, HELPER,
        sizeof p); // The created enemy keeps the address of p.path, on the heap: default of the original
    p.position.x = a->place.x >> 8;
    p.position.y = a->place.y >> 8;
    ADD_ACTOR(CREATE_ENEMY(0, &p, HELPER_DEFINITION, -1));
    return 1;
}

// 080304E4
void enter_grab(GrabState *s, Actor *a) {
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
    a->shift_y = 0;
    PASS_CELLS(a, 1);
    a->place = PLAYER->place;
    a->place.y += 256;
    PASS_CELLS(a, 0);
    s->unknown4 = 0;
}

// 08030538
void tick_grab(GrabState *s, Actor *a) {
    (void)s;
    if (KEYS->pressed & KEY_ARROWS)
        a->timer += 2;
    if (!PRESSED_OFTEN(KEYS_MASHED, 16, 90))
        return;
    CHANGE_STATE(PLAYER, STATE_IDLE);
    a->frame = 0;
    a->timer = 0;
    CHANGE_STATE(a, STATE_IDLE);
}

// 08030584
void animate_grab(GrabState *s, Actor *a) {
    (void)s;
    if (++a->timer <= 7)
        return;
    a->timer = 0;
    if (++a->frame > 5)
        a->frame = 4;
}

// 080305AA
void enter_grab_action(void *action, Actor *a) {
    (void)action;
    Actor *p = PLAYER;
    p->frame = 0;
    SET_ANIMATION(p, 0);
    SET_ACTOR_STATE(p, IDLE);
    SET_HIT_HANDLER(PLAYER, GRABBED_HANDLER);
    SET_ANIMATION(a, ANIMATION_GRAB);
    SET_ACTOR_STATE(a, GRAB_STATE);
}

// 080305E2
void leave_grab_action(void) {
    CHANGE_STATE(PLAYER, STATE_IDLE);
    SET_HIT_HANDLER(PLAYER, DEFAULT_HANDLER);
}

// 080305FE
void *shared_grab(void) { return (void *)RAM_grab_action; }

// 08030618
void enter_swoop(SwoopState *s, Actor *a) {
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
    METHOD(void (*)(SwoopState *, Actor *), s, 8)(s, a);
}

// 08030630
void tick_swoop(SwoopState *s, Actor *a) {
    Actor *t = TARGET;
    if (!t)
        return;
    if (a->timer == 0) {
        Point target = bounds_centre(t), own = bounds_centre(a);
        Point away = {target.x - own.x, target.y - own.y};
        s->step = diagonal(away, 256);
        Point reach = diagonal(away, DASH_REACH);
        target = bounds_centre(t);
        own = bounds_centre(a);
        Point after =
            diagonal((Point){target.x - (own.x + reach.x), target.y - (own.y + reach.y)}, 256);
        s->dashing = (s->step.x * after.x) >> 8 < 0 && (s->step.y * after.y) >> 8 < 0;
        a->frame = 0;
        if (s->dashing) {
            SET_ANIMATION(a, ANIMATION_DASH);
        } else {
            a->timer = 0;
            SET_ANIMATION(a, 0);
        }
    }
    Point step = s->step;
    if (s->dashing)
        step = (Point){step.x << 9 >> 8, step.y << 9 >> 8};
    Point to = {a->place.x + step.x, a->place.y + step.y};
    PASS_CELLS(a, 1);
    if (FITS_AT(a, &to))
        a->place = to;
    PASS_CELLS(a, 0);
    Rect own, player;
    HIT_BOX(&own, a);
    HIT_BOX(&player, PLAYER);
    if (overlap(&own, &player))
        REST_ACTOR(a);
}

// 080307FA
void animate_swoop(SwoopState *s, Actor *a) {
    if (s->dashing == 0) {
        a->frame = 0;
        a->shift_y = -SINE[a->timer & 255] >> 13;
    } else if (s->dashing == 1) {
        a->shift_y = -SINE[a->timer & 255] >> 11;
        if (a->timer == 48)
            a->frame = 1;
        else if (a->timer == 80)
            a->frame = 2;
    }
    a->timer = (a->timer + 8) & 127;
}

// 0803084C
void *shared_swoop(void) { return (void *)RAM_swoop_action; }

// 08031004
int tick_glide(GlideAction *s, Actor *a) {
    const Actor *t = TARGET;
    if (!t)
        return 0;
    if (a->push) {
        switch (a->push & ~PUSHED) {
        case DOWN:
            s->speed.y += 1024;
            break;
        case UP:
            s->speed.y -= 1024;
            break;
        case LEFT:
            s->speed.x -= 1024;
            break;
        case RIGHT:
            s->speed.x += 1024;
            break;
        }
        // Vertical speed is restricted only if the horizontal has not been.
        if (s->speed.x > TOP_SPEED)
            s->speed.x = TOP_SPEED;
        else if (s->speed.x < -TOP_SPEED)
            s->speed.x = -TOP_SPEED;
        else if (s->speed.y > TOP_SPEED)
            s->speed.y = TOP_SPEED;
        else if (s->speed.y < -TOP_SPEED)
            s->speed.y = -TOP_SPEED;
        a->push = 0;
    }
    Point target = bounds_centre(t), own = bounds_centre(a);
    if (!ACCELERATION->ready) {
        ACCELERATION->ready = 1;
        ACCELERATION->value = FLOAT_TO_INT(0x4219999A); // 38,4f: 0,15 pixel per image
    }
    s->speed.x = approach(s->speed.x, target.x - own.x);
    s->speed.y = approach(s->speed.y, target.y - own.y);
    if (absolute(s->speed.x) > absolute(s->speed.y))
        a->direction = s->speed.x > 0 ? RIGHT : LEFT;
    else
        a->direction = s->speed.y > 0 ? DOWN : UP;

    PASS_CELLS(a, 1);
    Point to = {a->place.x + s->speed.x, a->place.y + s->speed.y};
    if (FITS_AT(a, &to)) {
        a->place = to;
    } else {
        Point slide = {to.x, a->place.y};
        if (FITS_AT(a, &slide)) {
            a->place = slide;
        } else {
            slide = (Point){a->place.x, to.y};
            if (FITS_AT(a, &slide))
                a->place = slide;
        }
    }
    PASS_CELLS(a, 0);
    return 0;
}

// 08031228.
void *create_glide(void) {
    GlideAction *s = ALLOCATE(sizeof *s);
    if (s)
        s->methods = TABLE_GlideAction;
    return s;
}

// 0803123A
int receive_glide(const RuleA *rule, Actor *a, const Hit *hit) {
    (void)rule;
    a->push = hit->direction | PUSHED;
    return 1;
}

// 0803125C
void strike_target(void *action, Actor *a) {
    (void)action;
    Actor *t = TARGET;
    if (!t)
        return;
    Rect target_box, box;
    HIT_BOX(&target_box, t);
    HIT_BOX(&box, a);
    Point own = centre(&box), target = centre(&target_box);
    int dx = target.x - own.x, dy = target.y - own.y;
    Strike m;
    if (absolute(dx) > absolute(dy)) {
        m.area.top = own.y;
        m.area.bottom = box.bottom + 3;
        if (dx > 0) {
            a->direction = RIGHT;
            m.area.left = own.x;
            m.area.right = box.right + 3;
        } else {
            a->direction = LEFT;
            m.area.left = box.left - 4;
            m.area.right = own.x;
        }
    } else {
        Rect ground;
        ACTOR_BOUNDS(&ground, a);
        m.area.left = ground.left;
        m.area.right = ground.right;
        m.area.top = box.top;
        if (dy > 0) {
            a->direction = DOWN;
            m.area.bottom = box.bottom - 6;
        } else {
            a->direction = UP;
            m.area.bottom = ground.top;
        }
    }
    m.hit.source = a;
    m.hit.direction = a->direction;
    m.hit.attack = TOUCH_ATTACK;
    m.hit.scale = 1024;
    m.kind = 0;
    m.sender = a;
    if (TELL(t, MESSAGE_HIT, &m))
        PLAY(48 + RANDOM_BELOW(2));
}

// 08031388
void enter_bounce_off(BounceAction *s, Actor *a) {
    METHOD(void (*)(void *, Actor *), s, 16)(s, a);
    int direction = a->direction;
    int speed = (unsigned)((RANDOM_BELOW(64) + 96) * s->force) >> 7;
    int back = BOUNCE_SPEEDS[direction] * speed;
    int aside = ((RANDOM_BELOW(0x8000) - 0x4000) * speed) >> 12;
    s->speed = direction >> 1 ? (Point){back, aside} : (Point){aside, back};
    a->direction = direction;
}

// 080313EA
int tick_bounce_off(BounceAction *s, Actor *a) {
    if (--s->frames == 0)
        return 1;
    if (a->state != BACKING_STATE) {
        SET_ANIMATION(a, 1);
        SET_ACTOR_STATE(a, BACKING_STATE);
    }
    Rect before, after;
    ACTOR_BOUNDS(&before, a);
    a->place.x += s->speed.x;
    a->place.y += s->speed.y;
    ACTOR_BOUNDS(&after, a);
    FILL_CELLS(a, &before, 1);
    if (FITS_RECT(a, &after)) {
        FILL_CELLS(a, &after, 0);
    } else {
        a->place.x -= s->speed.x;
        a->place.y -= s->speed.y;
        FILL_CELLS(a, &before, 0);
    }
    return 0;
}

// 080314A6.
void *create_bounce_off(const RuleA *rule) {
    int force = rule->value;
    BounceAction *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = TABLE_BounceOffAction;
        s->force = force;
        s->frames = 48;
    }
    return s;
}

// 08032824
void enter_stalk(StalkAction *k) { k->turn_wait = 0; }

// 0803282A
int stalk_turn(StalkAction *k, Actor *a, int direction) {
    if (a->direction == direction)
        return 1;
    if (k->turn_wait)
        return 0;
    ensure_state(a, STATE_IDLE);
    k->turn_wait = TURN_WAIT;
    if ((a->direction ^ 1) == direction)
        return 0;
    a->direction = direction;
    return 1;
}

// 0803287E
void stalk_walk(StalkAction *k, Actor *a, int direction) {
    if (!stalk_turn(k, a, direction))
        return;
    Point to = stepped(a->place, a->direction, STALK_STEP);
    PASS_CELLS(a, 1);
    if (FITS_AT(a, &to)) {
        a->place = to;
        ensure_state(a, STATE_WALK);
    } else {
        ensure_state(a, STATE_IDLE);
    }
    PASS_CELLS(a, 0);
}

// 08032948
int stalk_is_open(const StalkAction *k, Actor *a, int direction) {
    (void)k;
    int kept = a->direction;
    PASS_CELLS(a, 1);
    a->direction = direction;
    int distance =
        direction == DOWN ? PLAYER_B->place.y - a->place.y : PLAYER_B->place.x - a->place.x;
    int steps = (magnitude(distance) >> 8) / 8;
    Point at = a->place;
    for (int i = 0; i < steps; i++) {
        at = stepped(at, direction, STALK_PROBE);
        if (!FITS_AT(a, &at)) {
            a->direction = kept;
            PASS_CELLS(a, 0);
            return 0;
        }
    }
    a->direction = kept;
    PASS_CELLS(a, 0);
    return 1;
}

// 08032A64
int tick_stalk(StalkAction *k, Actor *a) {
    if (k->turn_wait)
        k->turn_wait--;
    if (!PLAYER_B)
        return 0;
    Point way = way_to_player(a);
    int aligned = (way.x >= -1 && way.x <= 1) || (way.y >= -1 && way.y <= 1);
    int across = way.x < 0 ? LEFT : RIGHT, along = way.y < 0 ? UP : DOWN;
    if (magnitude(way.x) >= magnitude(way.y)) {
        int swap = across;
        across = along;
        along = swap;
    }
    if (!aligned) {
        if (stalk_is_open(k, a, across))
            stalk_walk(k, a, across);
        else if (stalk_is_open(k, a, along))
            stalk_walk(k, a, along);
        else
            aligned = 1;
    }
    if (aligned)
        stalk_turn(k, a, along);
    return 0;
}

// 08032B7C.
void *create_stalk(void) {
    StalkAction *k = ALLOCATE(sizeof *k);
    if (k)
        k->methods = TABLE_StalkAction;
    return k;
}

// 080333A8
void choose_gang_member(int strength, Placement *p, int family) {
    choose_gang(strength, p, family);
}

// 080333C4
void finish_into_gang(const RuleB *rule, Actor *a, const Hit *hit) {
    Rect image;
    IMAGE_BOUNDS(&image, a);
    int16_t x = a->place.x >> 8, y = a->place.y >> 8;
    DIE(a, rule->event, hit);
    REMOVE_ACTOR(a);
    burst_on(&image);
    add_gang_member(rule->value, x, y);
    add_gang_member(rule->value, x + 24, y);
    add_gang_member(rule->value, x + 24, y + 24);
    add_gang_member(rule->value, x, y + 24);
}

// 08033BC4
void punch_player(PunchState *s, Actor *a) {
    (void)s;
    Actor *p = PLAYER_B;
    if (!p || !p->vulnerable)
        return;
    Rect target, own;
    HIT_BOX(&target, p);
    HIT_BOX(&own, a);
    Point middle = centre(&own), to = centre(&target);
    int dx = to.x - middle.x, dy = to.y - middle.y;
    Strike m;
    if (magnitude(dx) > magnitude(dy)) {
        m.area.top = middle.y;
        m.area.bottom = own.bottom + 3;
        if (dx > 0) {
            a->direction = RIGHT;
            m.area.left = middle.x;
            m.area.right = own.right + 3;
        } else {
            a->direction = LEFT;
            m.area.left = own.left - 4;
            m.area.right = middle.x;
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
    m.kind = 0;
    m.hit.source = a;
    m.hit.direction = a->direction;
    m.hit.attack = ATTACK_PUNCH;
    m.hit.scale = 1024;
    m.sender = a;
    if (SEND(p, MESSAGE_HIT, &m))
        PLAY_B(SOUND(SOUND_PUNCH));
}

// 08033CF0
void tick_punch(PunchState *s, Actor *a) {
    int timer = ++a->timer;
    int count = a->animation->count, frame;
    int end = ((count - 2) << s->shift) + 32;
    if (timer < 32) {
        frame = 0;
        a->vulnerable = 1;
    } else if (timer < end) {
        frame = ((timer - 32) >> s->shift) + 1;
        a->vulnerable = 0;
    } else {
        frame = count - 1 + ((timer - end) >> 5);
        a->vulnerable = 1;
    }
    if (frame >= a->animation->count) {
        METHOD(void (*)(void *, Actor *), s, 36)(s, a);
        return;
    }
    if (frame == 1 && a->frame == 0)
        punch_player(s, a);
    a->frame = frame;
}

// 08033D60
void *shared_punch(void) { return (void *)RAM_punch_action; }

// 08033D7C
// 0804F6CC).
void *shared_vulnerable_again(void) { return (void *)RAM_vulnerable_again_action; }

// 08036044
int tick_heavy_blow(void *action, Actor *a) {
    (void)action;
    if (a->state != HEAVY_BLOW_STATE)
        return 1;
    if (a->timer != 140)
        return 0;
    Actor *player = PLAYER_B;
    if (player && player->vulnerable && strike_player(a, player, 1536, 0))
        play_blow();
    return 0;
}

// 08036192.
void *shared_heavy_blow(void) { return (void *)RAM_heavy_blow_action; }

// 080361B8
int strike_lands(const StrikeCondition *c, Actor *a) {
    Actor *player = PLAYER_B;
    if (!player || !strike_player(a, player, c->strength * 1024, c->keep_direction))
        return 0;
    play_blow();
    return 1;
}

// 08036302
void *create_if_strike_lands(const Rule *rule, Actor *a) {
    return new_strike(TABLE_IfStrikeLandsCondition, rule, a, 1, 0);
}

void *create_if_double_strike_lands(const Rule *rule, Actor *a) {
    return new_strike(TABLE_IfDoubleStrikeLandsCondition, rule, a, 2, 0);
}

void *create_if_strike_lands_sideways(const Rule *rule, Actor *a) {
    return new_strike(TABLE_IfStrikeLandsSidewaysCondition, rule, a, 1, 1);
}

// ---------------------------------------------------------------------------
// Die immediately: shared action 03003280 (table 0804C1B4), response to a blow, dead.

// 08036E60.
int tick_die(void *action, Actor *a) {
    (void)action;
    DIE(a, 1, 0);
    return 1;
}

// 08036E76.
void *shared_die(void) { return (void *)RAM_die_action; }

// 08036E7A.
int receive_die(const Rule *rule, Actor *a, const Hit *hit) {
    (void)rule;
    DIE(a, 1, hit);
    return 1;
}

// 08036E8E.
void finish_die(const Rule *rule, Actor *a, const Hit *hit) {
    (void)rule;
    DIE(a, 1, hit);
}

// 08036EA4
int player_is_near_in_space(const Condition *c, const Actor *a) {
    (void)c;
    const Actor *player = PLAYER_B;
    if (!player)
        return 0;
    int dx = (player->place.x >> 8) - (a->place.x >> 8),
        dy = (player->place.y >> 8) - (a->place.y >> 8);
    if (magnitude(dx) > 16 || magnitude(dy) > 16)
        return 0;
    return magnitude((player->z - a->z) >> 10) < 16;
}

// 08036F44.
void *create_if_near_in_space(const Rule *rule, Actor *a) {
    return new_condition(TABLE_IfNearInSpaceCondition, rule, a);
}

// 0803A498
void enter_reversed(void *state, ActorA *a) {
    (void)state;
    a->timer = a->animation->count * 8 - 1;
    a->flags = 56;
    a->frame = a->animation->count - 1;
}

// 0803A4AE
void tick_reversed(void *state, ActorA *a) {
    (void)state;
    if (!a->timer) {
        CHANGE_STATE(a, STATE_STAND);
        return;
    }
    a->timer--;
    a->frame = a->timer >> 3;
}

// 0803A4D0
int tick_slide_down(StartAction *k, ActorA *a) { return slide(k, a, RAM_reversed_state, 128); }

StartAction *create_slide_down(void) {
    return new_object(sizeof(StartAction), TABLE_SlideDownAction);
}

// 0803A52C
void enter_four_frames(void *state, ActorA *a) {
    (void)state;
    begin_state(a);
}

void tick_four_frames(void *state, ActorA *a) {
    (void)state;
    unsigned frame = ++a->timer >> 3;
    if (frame == 4)
        REST_ACTOR_B(a);
    else
        a->frame = frame;
}

// 0803A556
int tick_four_frames_action(StartAction *k, ActorA *a) {
    if (!k->started) {
        k->started = 1;
        SET_ANIMATION_B(a, 19);
        SET_ACTOR_STATE_B(a, FOUR_FRAMES);
    }
    return a->state != FOUR_FRAMES;
}

StartAction *create_four_frames_action(void) {
    return new_object(sizeof(StartAction), TABLE_FourFramesAction);
}

// 0803A5A0
void enter_reveal(void *state, ActorA *a) {
    (void)state;
    begin_state(a);
}

void tick_reveal(void *state, ActorA *a) {
    (void)state;
    int frame = ++a->timer >> 3;
    if (a->animation->count == frame) {
        SET_ANIMATION_B(a, 20);
        SET_ACTOR_STATE_B(a, IDLE_B);
    } else {
        a->frame = frame;
    }
}

// 0803A5DA
int tick_slide_up(StartAction *k, ActorA *a) { return slide(k, a, RAM_reveal_state, -128); }

StartAction *create_slide_up(void) { return new_object(sizeof(StartAction), TABLE_SlideUpAction); }

// 0803A638
int spawn_helpers(void) {
    for (int i = 0; i < HELPERS; i++) {
        Placement placement;
        COPY(&placement, HELPER_PLACEMENT, sizeof placement);
        placement.position.x = HELPER_PLACES[i].x;
        placement.position.y = HELPER_PLACES[i].y;
        ActorA *helper = CREATE_ENEMY_C(&placement, -1);
        ADD_ACTOR(helper);
    }
    return 1;
}

// 0803A68E
void *shared_spawn_helpers(void) { return (void *)RAM_spawn_helpers_action; }

// 0803A6A0
void tick_flash_shot(FlashState *s, ActorA *a) {
    int time = a->timer + 1;
    int count = a->animation->count;
    a->timer = time;
    if (count * 8 == a->timer) {
        if (LARGEST_FREE() < 1536) {
            REST_ACTOR_B(a);
            return;
        }
        a->direction = 0;
        Point p = {(a->place.x >> 8) + 32, (a->place.y >> 8) - 16};
        s->beam = CREATE_FINAL_FLASH(&p, a, 2);
        ADD_ACTOR(s->beam);
    } else if (count > time >> 3) {
        a->frame = time >> 3;
    } else if (a->timer > 300) {
        REST_ACTOR_B(a);
    }
}

// 0803A736
int tick_flash_shot_action(StateAction *k, ActorA *a) {
    if (!shows_animation(a, 19))
        return 1;
    if (!k->started) {
        k->started = 1;
        k->state = new_object(sizeof(FlashState), TABLE_FlashShotState);
        SET_ACTOR_STATE_B(a, k->state);
    }
    return a->state != k->state;
}

StateAction *create_flash_shot_action(void) {
    return new_object(sizeof(StateAction), TABLE_FlashShotAction);
}

// 0803A79C
int receive_heal(const RuleC *r, ActorA *a, const Hit *hit) {
    if (hit->scale) {
        int32_t amount = hit->damage * r->value >> 16;
        HEAL(a, &amount);
    }
    return 1;
}

// 0803A7CC
int helpers_are_gone(void) { return !COUNT_RESPONSES(5, FIND_SHEET_B(SHEET_HELPER)); }

void *shared_wait_helpers(void) { return (void *)RAM_wait_helpers_action; }

// 0803C678
void begin_candy_slide(void *k, ActorB *a) {
    (void)k;
    if (PLAYER_C)
        a->direction = PLAYER_C->direction;
    CHANGE_STATE(a, STATE_WALK);
}

// 0803C696
int tick_candy_slide(void *k, ActorB *a) {
    (void)k;
    Point step = DIRECTIONS[a->direction];
    Point pixels = {(a->place.x >> 8) + step.x * 2, (a->place.y >> 8) + step.y * 2};
    PASS_CELLS(a, 1);
    Point place = {pixels.x << 8, pixels.y << 8};
    if (FITS_AT(a, &place)) {
        a->place = place;
        PASS_CELLS(a, 0);
        return 0;
    }
    PASS_CELLS(a, 0);
    return 1;
}

// 0803C72E
void *create_candy_slide(void) { return new_object(4, TABLE_CandySlideAction); }

// 0803C74C
void begin_candy_end(const CandyEndAction *k, ActorB *a) {
    CHANGE_SHEET(a, a->own_sheet);
    flash_over(a);
    ActorB *player = PLAYER_C;
    if (player && k->hurts) {
        Hit hit;
        hit.source = player;
        hit.direction = player->direction;
        hit.attack = TOUCH_ATTACK;
        hit.scale = 4096;
        ROLL_DAMAGE(a, &hit);
        METHOD(void (*)(void *, const Hit *), a, 88)(a, &hit);
    }
}

// 0803C7FA
int candy_end_is_over(void) { return 1; }

int candy_start_is_over(void) { return 1; }

// 0803C7FE
void *create_candy_end(const RuleC *rule) {
    int hurts = (uint8_t)rule->value;
    CandyEndAction *k = ALLOCATE(sizeof *k);
    if (k) {
        k->methods = TABLE_CandyEndAction;
        k->hurts = hurts;
    }
    return k;
}

// 0803C82C
void begin_candy_start(void *k, ActorB *a) {
    (void)k;
    a->own_sheet = a->sheet;
    CHANGE_SHEET(a, FIND_SHEET_B(290));
    CHANGE_STATE(a, STATE_STAND);
    flash_over(a);
}

// 0803C8BE
void *create_candy_start(void) { return new_object(4, TABLE_CandyStartAction); }

// ---------------------------------------------------------------------------
// Thug: a 48-image shot, stronger (shared state 030032F4, action 030032F8).

// 0803CB44
void enter_thug_punch(void *s, ActorB *a) {
    (void)s;
    begin_state_b(a);
}

// 0803CB50
void tick_thug_punch(void *s, ActorB *a) {
    (void)s;
    a->timer++;
    int frame = a->timer < 48 ? 0 : (a->timer - 48) >> 3;
    if (a->animation->count <= frame)
        CHANGE_STATE(a, STATE_STAND);
    else
        a->frame = frame;
}

// 0803CB82
void begin_thug_punch(void *k, ActorB *a) {
    (void)k;
    FaceCommand look = {TABLE_FaceActorCommand, 0, PLAYER_C};
    CALL(void (*)(const FaceCommand *, const Commands *), ROM_tick_face_actor)
    (&look, a ? &a->commands : 0);
    SET_ANIMATION_C(a, 4);
    SET_ACTOR_STATE_C(a, THUG_PUNCH);
}

// 0803CBD0
int tick_thug_punch_action(void *k, ActorB *a) {
    (void)k;
    if (!shows_animation_b(a, 4))
        return 1;
    if (a->timer != 48)
        return 0;
    ActorB *player = PLAYER_C;
    if (!player || !player->vulnerable)
        return 0;
    Rect other, box;
    Strike m;
    HIT_BOX_B(&other, player);
    HIT_BOX_B(&box, a);
    Point from = centre(&box), to = centre(&other);
    face(a, to.x - from.x, to.y - from.y);
    punch_area(&m.area, &box, a);
    if (strike(a, player, &m, 1536))
        play_punch();
    return 0;
}

// 0803CD1E
void *shared_thug_punch(void) { return (void *)RAM_thug_punch_action; }
