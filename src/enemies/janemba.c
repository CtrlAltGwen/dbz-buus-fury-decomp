// Janemba, Super Janemba, Mini-Janemba and Janemba's hand.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Commands Commands;
typedef struct Hit Hit;
typedef struct Placement Placement;
typedef struct Rule Rule;
typedef struct RuleB RuleB;
typedef struct Sheet Sheet;
typedef struct Strike Strike;

typedef struct {
    int32_t count;
} Animation;

struct Sheet {
    uint8_t unknown0[84];
    const Animation *animations[20]; // +84
};
_Static_assert(sizeof(Sheet) == 164, "Sheet");

struct Commands {
    void *first;  // +0: sequence of commands and its actor
    Actor *owner; // +4: sequence of orders and its actor
};
_Static_assert(sizeof(Commands) == 8, "Commands");

typedef struct {
    int32_t x, y;
} Point;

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
    uint8_t unknown28[52];
    const Animation *animation; // +80
    uint8_t unknown84[4];
    const Sheet *sheet; // +88
    uint8_t unknown92[280];
    int16_t offset_x; // +372: image shift
    int16_t offset_y; // +374: image shift
    uint8_t unknown376[20];
    Commands commands; // +396
    uint8_t unknown404[12];
    union {
        Point place; // +416: in 1/256 of pixel
        struct {
            int32_t x; // +416: 1/256 pixel; z in 1/1024 for flight routes
            int32_t y; // +420: 1/256 pixel; z in 1/1024 for flight routes
        };
    };
    int32_t z;       // +424: 1/256 pixel; z in 1/1024 for flight routes
    int32_t heading; // +428: flight view; heading: one turn = 256 × 1024
    uint8_t unknown432[28];
    int32_t vulnerable; // +460
    uint8_t side;       // +464: camp copied in the blows
    uint8_t unknown465[31];
    Actor *followers;       // +496: first follower, leader
    Actor *leader;          // +500: first follower, leader
    Actor *next;            // +504: in the list of followers
    Actor *previous;        // +508: in the list of followers
    const Sheet *own_sheet; // +512: here, sheet to be taken back at the end of the treat
    int32_t
        rank; // +516: here, place of a follower on the circle; elsewhere, number of living followers
    Point home;   // +520: where the enemy was before disappearing
    int32_t mark; // +528: time noted, read by rule 08039876
    union {
        int32_t variables[1]; // +532: context for its programmes
        int32_t spot;         // +532: here, row of the designated place (0-4)
    };
    uint8_t unknown536[120];
    uint8_t hit_direction; // +656: enemy only; direction of last shot received
    uint8_t unknown657[3];
};
_Static_assert(sizeof(Actor) == 660, "Actor");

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
    int32_t damage;       // +24
};
_Static_assert(sizeof(Hit) == 28, "Hit");

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

// Messages 0 (flick a zone) and 1 (flick a given actor).
struct Strike {
    uint8_t kind; // +0: 0: an enemy hit, 1: a player hit
    uint8_t unknown1[3];
    Rect area;    // +4
    Hit hit;      // +20
    void *sender; // +48
};
_Static_assert(sizeof(Strike) == 52, "Strike");

typedef struct {
    int16_t x, y;
} Point16;

// Placement of an enemy, as in the map data.
struct Placement {
    uint8_t unknown0[8];
    int32_t kind;     // +8
    Point16 position; // +12
    int32_t sheet;    // +16
    uint8_t unknown20[12];
};
_Static_assert(sizeof(Placement) == 32, "Placement");

typedef void (*SetNumber)(void *, int);

typedef struct {
    int8_t x, y;
    uint8_t width, height;
    uint32_t attributes; // +4
    const void *pixels;  // +8
} Frame;

// Base of fire (08019B04).
typedef struct {
    uintptr_t methods;
    int32_t depth;                     // +04
    uint8_t flags, pad9[3];            // +08
    uint16_t tile, tile_bytes;         // +0C
    uint8_t direction, side, pad18[2]; // +10
    const Frame *uploaded, *frame;     // +14
    Actor *volatile owner;             // +1C: zero when it disappeared
    Point place;                       // +20: in 1/256 of pixel
    Rect box;                          // +28: on the map
    Point screen;                      // +38
} Shot;

// Map display; the first five fields are the flight view.
typedef struct {
    Point eye;             // +00: in 1/1024 of pixel
    int32_t eye_height;    // +08
    int32_t heading, tilt; // +0C: one round = 256 × 1024
    uint8_t unknown14[4];
    Rect camera; // +18: visible part of the map, in pixels
    uint8_t unknown28[0x84];
    const uint32_t *shot_cells; // +AC: free boxes for shooting
} Display;

typedef struct {
    uint32_t unknown0;
    int32_t count;
    void *items[128];
} Manager; // active actors
typedef struct {
    uintptr_t methods;
    void *next;
    Actor *target;
} FaceCommand; // 0804AE70

struct Rule {
    void *(*create)(const Rule *, Actor *);
    int (*receive)(const Rule *, Actor *, const Hit *);
    void (*finish)(const Rule *, Actor *, const Hit *);
    union {
        int32_t value;
        const Rule *child;
    }; // +0C: according to the rule
};

typedef struct {
    uintptr_t methods;
    void *action;   // +4
    int32_t active; // +8: action entered
} Condition;

typedef struct {
    uintptr_t methods;
    int32_t side;
} TeleportState; // 0804DF9C
typedef struct {
    uintptr_t methods;
    int32_t count;
} TeleportAction; // 0804D69C
typedef struct {
    uintptr_t methods;
    Point step;
} HopAction; // 0804C184

// A rising air blade, which moves straight and breaks out on an obstacle.
typedef struct {
    Shot shot;
    Point step;
} SlashWave; // 0804B9B4

typedef struct {
    uint8_t unknown0[0x54];
    const Animation *animations[]; // +54
} SheetA;

typedef struct {
    uintptr_t methods;
} Action;
typedef Action *(*CreateAction)(const RuleB *, Actor *);

struct RuleB {
    CreateAction create;
    int (*receive)(const RuleB *, Actor *, const Hit *);
    void *finish;
    union {
        int32_t value;
        const RuleB *only;
    };                  // +12
    const RuleB *child; // +16
};

typedef struct {
    int32_t experience, health;
    int32_t behavior; // +8
    uint8_t unknown12[16];
} Definition;

typedef struct {
    uintptr_t methods;
    int32_t started;
} Start;

typedef struct {
    uintptr_t methods;
    int32_t landed;   // +4: images from the arrival on the ground
    int32_t arrivals; // +8: Mini-Janemba to create
} CrashState;

typedef void (*Void1)(void *);
typedef int (*AskNumber)(void *, int);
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
    int32_t touched;
} PunchState;
typedef struct {
    uintptr_t methods;
    Actor *copy;
} PortalState; // the hand that comes out
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

enum { DOWN, UP, LEFT, RIGHT }; // directions; ^ 1 gives the opposite
#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define PASS_CELLS(a, on) METHOD(SetNumber, a, 72)(a, on) // his own cells no longer bother him
#define FITS_AT(a, p) METHOD(int (*)(void *, const Point *), a, 84)(a, p)
#define STATE_IDLE 0
enum { MESSAGE_HIT = 0, MESSAGE_PAUSED_FRAME = 12, MESSAGE_AREA = 33, MESSAGE_CANCEL_BEAM = 38 };
#define DISPLAY ((Display *)RAM_display)
#define TARGET (*(Actor **)RAM_target) // Character targeted by enemies
#define PLAYER (*(Actor **)RAM_player)
#define ACTORS ((Manager *)RAM_actors)
#define SINE ((const int32_t *)DATA_sine) // 256 values out of 65536
#define ATTACK_LIGHT ((const Attack *)DATA_attacks_6b8088)
#define ATTACK_STRONG ((const Attack *)DATA_energy_attack)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define DIVIDE(by, value) CALL(int (*)(int, int), ROM_divide)(by, value)
#define RANDOM_TEST(chance) CALL(int (*)(uint32_t), ROM_random_test)(chance) // luck on 65536
#define LARGEST_FREE() CALL(int (*)(const void *), ROM_largest_free_tiles)(ACTORS)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define REMOVE_ACTOR(o) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, o)
#define BROADCAST(kind, m) CALL(int (*)(void *, int, void *), ROM_broadcast_event)(ACTORS, kind, m)
#define FIRST_RESPONSE(kind, m)                                                                    \
    CALL(int (*)(void *, int, void *), ROM_first_response)(ACTORS, kind, m)
#define TILES_CLEAR(area, cells)                                                                   \
    CALL(int (*)(const Rect *, const uint32_t *), ROM_tiles_clear)(area, cells)

#define FIND_FREE_PLACE(out, from, size)                                                           \
    CALL(void (*)(Rect *, const Display *, const Point *, const Point *), ROM_find_free_place)     \
    (out, DISPLAY, from, size)

#define ACTOR_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds)(out, a)
#define HIT_BOX(out, a) CALL(void (*)(Rect *, const Actor *), ROM_hit_box)(out, a)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_ACTOR_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define SHOWS_STATE(a, n) CALL(int (*)(const Actor *, int), ROM_shows_state)(a, n)
#define INIT_SHOT(s, bytes, owner)                                                                 \
    CALL(void (*)(void *, unsigned, Actor *), ROM_init_shot)(s, bytes, owner)
#define SHOT_BOUNDS(s) CALL(void (*)(void *), ROM_shot_bounds)(s)
#define SHOT_MESSAGE(s, kind, m)                                                                   \
    CALL(int (*)(void *, int, const void *), ROM_shot_message)(s, kind, m)

// (object or 0, point, images, number, speed on 65536, bytes of tiles, flags)
#define CREATE_FLASH                                                                               \
    CALL(void *(*)(void *, const Point *, const Frame *, int, int, int, int), ROM_create_flash)

#define TELEPORT_ACTION ((TeleportAction *)RAM_teleport_action_003224)
#define ANIMATION_VANISH 18
#define ANIMATION_APPEAR 20
#define BOUNCE_STATE ((void *)RAM_bounce_state)   // 0804D968
#define BOUNCE_ACTION ((void *)RAM_bounce_action) // 0804BD48
#define BOUNCE_STEPS                                                                               \
    ((const Point *)DATA_bounce_steps) // {1, 1}, {-1, -1}, {-1, 1}, {1, -1}, in 1/256 pixel
#define RETURN_ACTION ((void *)RAM_return_action) // 0804D934
#define SLASH_STATE ((void *)RAM_slash_state)     // 0804DBCC
#define SLASH_ACTION ((void *)RAM_slash_action)   // 0804CB70
#define WAVE_BYTES 2048
#define SLASH_POINTS ((const Point *)DATA_slash_points)
#define POUNCE_ACTION ((void *)RAM_pounce_action)       // 0804BD38
#define POUNCE_STEPS ((const Point *)DATA_pounce_steps) // three times BOUNCE_STEPS
#define WAVE_FRAMES ((const Frame *)DATA_wave_frames)
#define WAVE_STEPS ((const Point *)DATA_wave_steps) // 672: a little over two and a half pixels
#define WAVE_BURST ((const Frame *)DATA_blast_frames)
#define IN_STATE(a, n) METHOD(int (*)(const Actor *, int), a, 52)(a, n)
#define STATE_STAND 0
#define STATE_HURT 9
#define FIND_SHEET(n) CALL(const SheetA *(*)(int), ROM_actor_sheet)(n)
#define COUNT_RESPONSES(kind, m)                                                                   \
    CALL(int (*)(void *, int, const void *), ROM_count_event)(ACTORS, kind, m)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define DEFINITIONS ((const Definition *)DATA_definitions)
#define MINI_JANEMBA_SHEET 153
#define COUNT_MINI_JANEMBA() COUNT_RESPONSES(5, FIND_SHEET(MINI_JANEMBA_SHEET))
#define ARRIVALS ((const Point *)DATA_arrivals) // five fixed seats in the hall
#define MINI_JANEMBA ((const Placement *)DATA_mini_janemba)
#define FLASH_FRAMES DATA_flash_frames

// (brightness or 0, point, images, number, speed on 65536, bytes, flags)
#define CREATE_FLASH_B                                                                             \
    CALL(void *(*)(void *, const Point *, uintptr_t, int, int, int, int), ROM_create_flash)

#define JANEMBA_PARTS ((const Placement *)DATA_janemba_parts) // forms 147, 148 and 152
#define EFFECTS RAM_sound_effects                             // 03003898 + 0x5C4
#define SOUND(n) (DATA_sound + 12 * (n))
#define DEFINITION(kind) (DATA_definitions + 28 * (kind))
#define STATE_WALK 1
#define RELEASE(block) CALL(Void1, ROM_free_block)(block)
#define PLAY(sound)                                                                                \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, sound, 64, 0)
#define REST_ACTOR(a) CALL(void (*)(Actor *), ROM_rest_actor)(a)
#define COPY_B(to, from, bytes)                                                                    \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_words)(to, from, bytes)

#define CREATE_ENEMY(placement, index)                                                             \
    CALL(Actor *(*)(void *, const Placement *, uintptr_t, int), ROM_create_enemy)                  \
    (0, placement, DEFINITION((placement)->kind), index)

#define TOUCH_ATTACK ((const Attack *)DATA_touch_attack)
#define HAND_PLACEMENT ((const Placement *)DATA_hand_placement) // type 54, graphic sheet 150
SlashWave *create_slash_wave(SlashWave *w, const Point *place, int direction, Actor *owner);
ALWAYS int distance(int v) { return v < 0 ? -v : v; }

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

ALWAYS Point ground_centre(const Actor *a) {
    Rect r;
    ACTOR_BOUNDS(&r, a);
    return centre(&r);
}

// Difference between the ground-level environments, in pixels: from `a` to `to`.
ALWAYS Point gap_to(const Actor *to, const Actor *a) {
    Point goal = ground_centre(to), own = ground_centre(a);
    return (Point){goal.x - own.x, goal.y - own.y};
}

ALWAYS int overlap(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

// Point next to the actor, in pixels, according to his direction.
ALWAYS Point beside(const Actor *a, const Point *offsets) {
    const Point *o = &offsets[a->direction];
    return (Point){(a->place.x >> 8) + o->x, (a->place.y >> 8) + o->y};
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

// One step, if the place is free.
ALWAYS void step_by(Actor *a, int dx, int dy) {
    PASS_CELLS(a, 1);
    try_place(a, a->place.x + dx, a->place.y + dy);
    PASS_CELLS(a, 0);
}

ALWAYS void begin_facing_player(FaceCommand *look, Actor *a) {
    *look = (FaceCommand){TABLE_FaceActorCommand, 0, PLAYER};
    CALL(void (*)(FaceCommand *, Commands *), ROM_tick_face_actor)(look, a ? &a->commands : 0);
}

ALWAYS void end_facing(FaceCommand *look) { // destruction of local control
    look->methods = TABLE_Command;
    if (look->next)
        METHOD(SetNumber, look->next, 0)(look->next, 1);
}

ALWAYS void *new_condition(uintptr_t methods, const Rule *rule, Actor *a) {
    void *action = rule->child->create(rule->child, a);
    Condition *c = ALLOCATE(sizeof *c);
    if (c) {
        c->methods = methods;
        c->action = action;
    }
    return c;
}

// Two or three words whose creation fills only the table.
ALWAYS void *new_action(unsigned bytes, uintptr_t methods) {
    uintptr_t *action = ALLOCATE(bytes);
    if (action)
        *action = methods;
    return action;
}

ALWAYS void enter_vanishing(Actor *a) {
    start_state(a);
    SET_ANIMATION(a, ANIMATION_VANISH);
    a->vulnerable = 0;
}

// 32 pixels from the player, or the nearest free spot.
ALWAYS void appear_beside_player(int side, Actor *a) {
    Point offsets[4] = {{0, 8192}, {0, -8192}, {-8192, 0}, {8192, 0}};
    const Actor *p = PLAYER;
    Point from = {(p->place.x + offsets[side].x) >> 8, (p->place.y + offsets[side].y) >> 8};
    Rect r;
    ACTOR_BOUNDS(&r, a);
    Point size = {r.right - r.left, r.bottom - r.top};
    FIND_FREE_PLACE(&r, &from, &size);
    a->place = (Point){r.left << 8, r.top << 8};
}

// Nine images of four to disappear, as much to appear again; again vulnerable to half of the
// return.
ALWAYS void show_teleport(Actor *a) { a->frame = (a->timer < 36 ? a->timer : a->timer - 36) >> 2; }

ALWAYS void start_teleport(Actor *a, int side) {
    TeleportState *s = ALLOCATE(sizeof *s);
    if (s)
        *s = (TeleportState){TABLE_JanembaTeleportState, side};
    SET_ACTOR_STATE(a, s);
}

// Sixteen images on the ground, then sixteen in the air, up to eight pixels. The counter advances
// by eight per image, up to 256.
ALWAYS int bounce_image(Actor *a) {
    int t = a->timer;
    a->frame = 0;
    if (t >= 128) {
        t -= 128;
        a->offset_y = -SINE[t & 255] >> 13;
        a->frame = t < 64 ? 1 : 2;
    }
    return a->timer = a->timer + 8;
}

// Direction diagonally towards the player; nothing changes if it is exactly in the axis.
ALWAYS void aim_diagonally(Actor *a) {
    Point d = gap_to(PLAYER, a);
    if (d.x > 0) {
        if (d.y > 0)
            a->direction = 0;
        else if (d.y < 0)
            a->direction = 3;
    } else if (d.x < 0) {
        if (d.y > 0)
            a->direction = 2;
        else if (d.y < 0)
            a->direction = 1;
    }
}

// Not to the player, `speed` 1/256 pixel on the longest axis; it will be cut off. The enemy turns
// his back on the player.
ALWAYS void aim_away(HopAction *k, Actor *a, int speed) {
    Point d = gap_to(PLAYER, a);
    int longest;
    if (distance(d.x) > distance(d.y)) {
        longest = distance(d.x);
        a->direction = d.x > 0 ? LEFT : RIGHT;
    } else {
        longest = distance(d.y);
        a->direction = d.y > 0 ? UP : DOWN;
    }
    if (!longest)
        longest = 1;
    int x = (d.x << 8) * speed >> 8, y = (d.y << 8) * speed >> 8;
    k->step.x = DIVIDE(longest << 8, x << 8);
    k->step.y = DIVIDE(longest << 8, y << 8);
}

// If the step is blocked, try at full speed on one axis and then on the other.
ALWAYS void move_away(const HopAction *k, Actor *a, int speed) {
    int x = a->place.x - k->step.x, y = a->place.y - k->step.y;
    PASS_CELLS(a, 1);
    if (!try_place(a, x, y) &&
        !try_place(a, a->place.x - (k->step.x < 0 ? -speed : speed), a->place.y))
        try_place(a, a->place.x, a->place.y - (k->step.y < 0 ? -speed : speed));
    PASS_CELLS(a, 0);
}

ALWAYS int least(int a, int b) { return a < b ? a : b; }
ALWAYS int most(int a, int b) { return a > b ? a : b; }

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

ALWAYS void lift_parts(Actor *a) {
    Actor *part = a->followers;
    part->offset_y = a->offset_y;
    part = part->next;
    part->offset_y = a->offset_y;
    part = part->next;
    part->offset_y = a->offset_y;
}

ALWAYS void begin_state(Actor *a) {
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
ALWAYS int shows_animation(const Actor *a, int n) {
    return a->sheet->animations[n] == a->animation;
}

// Smuggling to the player alone by the body of an enemy; true if the player received it.
static int touch_player(Actor *a) {
    Strike m;
    HIT_BOX(&m.area, a);
    m.hit.source = a;
    m.hit.direction = a->direction;
    m.hit.attack = TOUCH_ATTACK;
    m.hit.scale = 1024;
    m.kind = 0;
    m.sender = a;
    return METHOD(int (*)(void *, int, const Strike *), PLAYER, 36)(PLAYER, 0, &m);
}

// Picture taken from the counter, eight game images each; at the end of the animation, the actor
// rested.
ALWAYS void show_or_stand(Actor *a) {
    a->frame = a->timer >> 3;
    if (a->animation->count == a->frame)
        CHANGE_STATE(a, STATE_STAND);
}

ALWAYS void remove_copy(PortalState *s) {
    if (s->copy) {
        CHANGE_STATE(s->copy, STATE_STAND);
        REMOVE_ACTOR(s->copy);
    }
    RELEASE(s);
}

ALWAYS Actor *spawn_hand(int offset) {
    Point p = {PLAYER->place.x + offset, PLAYER->place.y};
    Placement placement;
    COPY_B(&placement, HAND_PLACEMENT, sizeof placement);
    placement.position = (Point16){p.x >> 8, p.y >> 8};
    Actor *hand = CREATE_ENEMY(&placement, -1);
    ADD_ACTOR(hand);
    return hand;
}

// In the sixteenth picture the hand comes out and knocks; it disappears as soon as it is
// finished.
ALWAYS void tick_portal(PortalState *s, Actor *a, Actor *(*spawn)(void), int direction,
                        int animation) {
    if (++a->timer == 16) {
        s->copy = spawn();
        s->copy->direction = direction;
        Actor *hand = s->copy;
        void *punch = new_object(sizeof(PunchState), TABLE_PortalPunchState);
        SET_ANIMATION(hand, animation);
        SET_ACTOR_STATE(hand, punch);
    }
    if (s->copy && IN_STATE(s->copy, STATE_STAND)) {
        REMOVE_ACTOR(s->copy);
        s->copy = 0;
    }
    show_or_stand(a);
}

ALWAYS int punch_with(StartAction *k, Actor *hand, uintptr_t state) {
    if (!k->started) {
        k->started = 1;
        void *s = new_object(sizeof(PortalState), state);
        SET_ANIMATION(hand, 18);
        SET_ACTOR_STATE(hand, s);
    }
    return !shows_animation(hand, 18);
}

ALWAYS void place_from(Actor *a, const Actor *leader, int x, int y) {
    a->place = (Point){leader->place.x + x, leader->place.y + y};
}

// The three pieces either climb or descend with the leader's image.
ALWAYS void lift_parts_b(Actor *a, const int32_t *heights) {
    a->place.y += heights[a->leader->frame];
    a->next->place.y += heights[a->leader->frame];
    a->next->next->place.y += heights[a->leader->frame];
}

// 080343A8
void enter_janemba_teleport(TeleportState *s, Actor *a) {
    (void)s;
    enter_vanishing(a);
}

// 080343C6
void tick_janemba_teleport(TeleportState *s, Actor *a) {
    int t = ++a->timer;
    if (t == 36) {
        a->frame = 0;
        SET_ANIMATION(a, ANIMATION_APPEAR);
        appear_beside_player(s->side, a);
    } else if (t >= 72) {
        CHANGE_STATE(a, STATE_IDLE);
        return;
    } else if (t >= 54) {
        a->vulnerable = 1;
    }
    show_teleport(a);
}

// 080344CA
void enter_teleports(TeleportAction *action, Actor *a) {
    (void)action;
    a->home = a->place;
    start_teleport(a, TELEPORT_ACTION->count & 3);
}

// 08034502
int tick_teleports(TeleportAction *action, Actor *a) {
    (void)action;
    if (SHOWS_STATE(a, 17) || SHOWS_STATE(a, 19))
        return 0;
    if (++TELEPORT_ACTION->count >= 12)
        TELEPORT_ACTION->count = 0;
    int side = TELEPORT_ACTION->count & 3;
    if (!side)
        return 1;
    start_teleport(a, side);
    return 0;
}

// 0803455C.
void *shared_teleports(void) { return TELEPORT_ACTION; }

// 08034574
int target_within_48(const Condition *c, const Actor *a) {
    (void)c;
    const Actor *t = TARGET;
    if (!t || !t->vulnerable)
        return 0;
    Rect target, own;
    HIT_BOX(&target, t);
    HIT_BOX(&own, a);
    Point to = centre(&target), from = centre(&own);
    return distance(to.x - from.x) < 48 && distance(to.y - from.y) < 48;
}

// 080345FC.
void *create_if_within_48(const Rule *rule, Actor *a) {
    return new_condition(TABLE_IfWithin48Condition, rule, a);
}

// 08034624
void enter_bounce(void *state, Actor *a) {
    (void)state;
    start_state(a);
}

// 08034630
void tick_bounce(void *state, Actor *a) {
    (void)state;
    if (bounce_image(a) >= 256)
        a->timer = 0;
}

// 0803467A
void start_bounce(void *action, Actor *a) {
    (void)action;
    SET_ANIMATION(a, 18);
    SET_ACTOR_STATE(a, BOUNCE_STATE);
    if (PLAYER)
        aim_diagonally(a);
}

// 080346FC
int tick_bounce_action(void *action, Actor *a) {
    (void)action;
    if (!PLAYER)
        return 0;
    if (a->timer == 0 && RANDOM_TEST(0x4000))
        aim_diagonally(a);
    if (a->timer > 128) {
        const Point *step = &BOUNCE_STEPS[a->direction];
        step_by(a, step->x * 128 >> 8, step->y * 128 >> 8);
    }
    return 0;
}

// 08034816.
void *shared_bounce(void) { return BOUNCE_ACTION; }

// 0803481C
int tick_hop_away(HopAction *k, Actor *a) {
    if (!PLAYER)
        return 1;
    if (a->timer == 0)
        aim_away(k, a, 128);
    if (a->timer > 128)
        move_away(k, a, 128);
    return 0;
}

// 08034A0A.
void *create_hop_away(void) { return new_action(sizeof(HopAction), TABLE_HopAwayAction); }

// 08034A20
void enter_return(void *state, Actor *a) {
    (void)state;
    if (!SHOWS_STATE(a, 19)) {
        SET_ANIMATION(a, ANIMATION_APPEAR);
        a->timer = 71;
        a->frame = 8;
    }
    a->vulnerable = 0;
}

// 08034A4A
void tick_return(void *state, Actor *a) {
    (void)state;
    if (a->timer)
        a->timer--;
    if (a->timer == 35) {
        SET_ANIMATION(a, ANIMATION_VANISH);
        a->place = a->home;
    } else if (a->timer == 0) {
        CHANGE_STATE(a, STATE_IDLE);
        return;
    }
    show_teleport(a);
}

// 08034AA4.
void *shared_return(void) { return RETURN_ACTION; }

// 08034AAC
void enter_slash(void *state, Actor *a) {
    (void)state;
    start_state(a);
}

// 08034AB8
void tick_slash(void *state, Actor *a) {
    (void)state;
    int t = ++a->timer;
    if (t >= 40) {
        CHANGE_STATE(a, STATE_IDLE);
        return;
    }
    a->frame = t >> 3;
    if (t != 24 || LARGEST_FREE() < WAVE_BYTES)
        return;
    Point at = beside(a, SLASH_POINTS);
    ADD_ACTOR(create_slash_wave(0, &at, a->direction, a));
}

// 08034B46
void start_slash(void *action, Actor *a) {
    (void)action;
    FaceCommand look;
    begin_facing_player(&look, a);
    SET_ANIMATION(a, 19);
    SET_ACTOR_STATE(a, SLASH_STATE);
    end_facing(&look);
}

// 08034B94
int slash_done(void *action, const Actor *a) {
    (void)action;
    return a->state != SLASH_STATE;
}

// 08034BA6.
void *shared_slash(void) { return SLASH_ACTION; }

// 08034BC0
void enter_janemba_random_teleport(TeleportState *s, Actor *a) {
    (void)s;
    enter_vanishing(a);
}

// 08034BDE
void tick_janemba_random_teleport(TeleportState *s, Actor *a) {
    int t = ++a->timer;
    if (t == 36) {
        a->frame = 0;
        SET_ANIMATION(a, ANIMATION_APPEAR);
        appear_beside_player(s->side, a);
    } else if (t == 72) {
        CHANGE_STATE(a, STATE_IDLE);
        return;
    } else if (t >= 54) {
        a->vulnerable = 1;
    }
    show_teleport(a);
}

// 08034CE2
void *shared_random_teleport(void) { return (void *)RAM_random_teleport_action; }

// 08034CF8
void enter_pounce(void *state, Actor *a) {
    (void)state;
    start_state(a);
    Point d = gap_to(PLAYER, a);
    if (d.x > 0)
        a->direction = d.y > 0 ? 0 : 3;
    else
        a->direction = d.y > 0 ? 2 : 1;
}

// 08034D86
void tick_pounce(void *state, Actor *a) {
    (void)state;
    int t = a->timer;
    a->frame = 0;
    if (t == 0)
        SET_ANIMATION(a, 18);
    else if (t == 192)
        SET_ANIMATION(a, 19);
    if (t >= 128) {
        t -= 128;
        a->offset_y = t >= 128 ? 0 : -SINE[t] >> 11;
        a->frame = t < 64 ? 1 : t >> 5 & 1;
    }
    a->timer += 8;
}

// 08034DE8
int tick_pounce_action(void *action, Actor *a) {
    (void)action;
    int t = a->timer;
    if (t == 256) {
        Strike m;
        m.hit.source = a;
        m.hit.direction = a->direction;
        m.hit.attack = ATTACK_LIGHT;
        m.hit.scale = 1024;
        HIT_BOX(&m.area, a);
        m.kind = 0;
        m.sender = a;
        BROADCAST(MESSAGE_HIT, &m);
        return 1;
    }
    if (t > 128 && t < 256) {
        const Point *step = &POUNCE_STEPS[a->direction];
        step_by(a, step->x * 128 >> 8, step->y * 128 >> 8);
    }
    return 0;
}

// 08034EC0.
void *shared_pounce(void) { return POUNCE_ACTION; }

// 080359D4.
SlashWave *create_slash_wave(SlashWave *w, const Point *place, int direction, Actor *owner) {
    if (!w && !(w = ALLOCATE(sizeof *w)))
        return 0;
    INIT_SHOT(w, WAVE_BYTES, owner);
    w->shot.methods = TABLE_SlashWave;
    w->shot.place = (Point){place->x << 8, place->y << 8};
    w->shot.frame = WAVE_FRAMES + direction;
    w->step = WAVE_STEPS[direction];
    w->shot.flags = 56;
    SHOT_BOUNDS(w);
    return w;
}

// 08035A34
void burst_slash_wave(SlashWave *w) {
    Point at = {w->shot.place.x >> 8, w->shot.place.y >> 8};
    REMOVE_ACTOR(w);
    if (LARGEST_FREE() < 1024)
        return;
    ADD_ACTOR(CREATE_FLASH(0, &at, WAVE_BURST, 4, 8192, 1024, 56));
}

// 08035A80
void tick_slash_wave(SlashWave *w, int hits) {
    w->shot.place.x += w->step.x;
    w->shot.place.y += w->step.y;
    SHOT_BOUNDS(w);
    if (!overlap(&DISPLAY->camera, &w->shot.box)) {
        REMOVE_ACTOR(w);
        return;
    }
    if (!TILES_CLEAR(&w->shot.box, DISPLAY->shot_cells)) {
        burst_slash_wave(w);
        return;
    }
    if (!hits || !w->shot.owner)
        return;
    Strike m;
    m.hit.source = w->shot.owner;
    m.hit.direction = w->shot.direction;
    m.hit.attack = ATTACK_STRONG;
    m.hit.scale = 1024;
    m.area = w->shot.box;
    m.kind = 0;
    m.sender = w;
    if (FIRST_RESPONSE(MESSAGE_HIT, &m))
        burst_slash_wave(w);
}

// 08035B34
int slash_wave_message(SlashWave *w, int kind, const Strike *m) {
    if (kind != MESSAGE_HIT)
        return SHOT_MESSAGE(w, kind, m);
    if (m->sender == w || m->hit.attack->energy != 1 || !overlap(&m->area, &w->shot.box))
        return 0;
    burst_slash_wave(w);
    return 1;
}

// 080398A4
int mini_janemba_gone(void) { return COUNT_MINI_JANEMBA() == 0; }

// 080398C4.
void *shared_wait_mini_janemba(void) { return (void *)RAM_wait_mini_janemba_action; }

// 080398D0
void enter_leap(void *state, Actor *a) {
    (void)state;
    begin_still(a);
}

// 080398DC
void tick_leap(void *state, Actor *a) {
    (void)state;
    a->frame = least(a->timer >> 3, 2);
    if (a->frame)
        a->offset_y = most(24 - 3 * a->timer, -200);
    lift_parts(a);
    a->timer++;
}

// 08039956
int tick_leap_action(Start *action, Actor *a) {
    if (!action->started) {
        SET_ANIMATION(a, 19);
        SET_ACTOR_STATE(a, (void *)RAM_leap_state);
        action->started = 1;
    }
    return a->timer > 128;
}

// 08039982.
Action *create_leap_action(void) {
    Action *action = ALLOCATE(sizeof(Start));
    if (action)
        action->methods = TABLE_LeapAction;
    return action;
}

// 0803999C
int shake_parts(const RuleB *rule, Actor *a) {
    (void)rule;
    if (a->leader)
        return 0;
    Actor *part = a->followers;
    if (!part)
        return 0;
    SET_ANIMATION(part, 9);
    SET_ACTOR_STATE(part, (void *)RAM_janemba_part_state);
    part = part->next;
    if (!part)
        return 0;
    CHANGE_STATE(part, STATE_HURT);
    part = part->next;
    if (part)
        CHANGE_STATE(part, STATE_HURT);
    return 0;
}

// 080399F8
void enter_crash(CrashState *s, Actor *a) {
    a->timer = 16;
    a->flags = 56;
    a->frame = 2;
    a->offset_y = -200;
    s->landed = 0;
    s->arrivals = 0;
}

// 08039A16
void tick_crash(CrashState *s, Actor *a) {
    if (a->offset_y < 0)
        a->offset_y += 3;
    if (a->offset_y >= 0) {
        a->offset_y = 0;
        if (a->timer)
            a->timer--;
        a->frame = a->timer >> 3;
    }
    lift_parts(a);
    if (a->timer)
        return;
    if (s->landed == 0) {
        CALL(void (*)(int, int), ROM_start_camera_shake)(70, 30);
        s->arrivals = 5 - COUNT_MINI_JANEMBA();
        for (int i = 0; i < s->arrivals; i++) {
            if (LARGEST_FREE() < 1024)
                continue;
            int speed = RANDOM_BELOW(4096) + 4096;
            ADD_ACTOR(CREATE_FLASH_B(0, &ARRIVALS[i], FLASH_FRAMES, 4, speed, 1024, 55));
        }
    } else if (s->landed == 16) {
        for (int i = 0; i < s->arrivals; i++)
            spawn_enemy(MINI_JANEMBA, ARRIVALS[i].x, ARRIVALS[i].y);
        CHANGE_STATE(a, STATE_STAND);
        return;
    }
    s->landed++;
}

// 08039B74
int tick_crash_action(Start *action, Actor *a) {
    if (!action->started) {
        CrashState *state = ALLOCATE(sizeof *state);
        if (state)
            state->methods = TABLE_CrashState;
        SET_ANIMATION(a, 19);
        SET_ACTOR_STATE(a, state);
        action->started = 1;
    }
    return a->animation != a->sheet->animations[19];
}

// 08039BBA.
Action *create_crash_action(void) {
    Action *action = ALLOCATE(sizeof(Start));
    if (action)
        action->methods = TABLE_CrashAction;
    return action;
}

// 08039BE0
int hurt_over(void *action, const Actor *a) {
    (void)action;
    return !IN_STATE(a, STATE_HURT);
}

// 08039BFC.
Action *create_hurt_action(void) {
    Action *action = ALLOCATE(sizeof *action);
    if (action)
        action->methods = TABLE_HurtAction;
    return action;
}

// 08039C14
int create_janemba_parts(void *action, Actor *a) {
    (void)action;
    Point at[3] = {
        {a->x - 4096, a->y - 4096}, {a->x + 12288, a->y - 4096}, {a->x + 4096, a->y - 10240}};
    Actor *left = spawn_enemy(&JANEMBA_PARTS[0], at[0].x >> 8, at[0].y >> 8);
    Actor *right = spawn_enemy(&JANEMBA_PARTS[1], at[1].x >> 8, at[1].y >> 8);
    Actor *top = spawn_enemy(&JANEMBA_PARTS[2], at[2].x >> 8, at[2].y >> 8);
    top->flags--;
    top->leader = left->leader = right->leader = a;
    a->followers = top;
    top->next = left;
    left->next = right;
    left->previous = top;
    right->previous = left;
    return 1;
}

// 08039D7A.
void *shared_create_parts(void) { return (void *)RAM_create_parts_action; }

// 0803A08C
void enter_portal_punch(PunchState *s, Actor *a) {
    begin_state(a);
    s->touched = 0;
}

// 0803A09A
void tick_portal_punch(PunchState *s, Actor *a) {
    a->timer++;
    if (!s->touched && a->timer >= 16 && a->timer < 56 && touch_player(a)) {
        PLAY(SOUND(48 + RANDOM_BELOW(2)));
        s->touched = 1;
    }
    show_or_stand(a);
}

// 0803A138
void enter_first_portal(PortalState *s, Actor *a) {
    begin_state(a);
    s->copy = 0;
}

void enter_second_portal(PortalState *s, Actor *a) {
    begin_state(a);
    s->copy = 0;
}

// 0803A146
void release_first_portal(PortalState *s) { remove_copy(s); }

void release_second_portal(PortalState *s) { remove_copy(s); }

// 0803A16E
Actor *spawn_hand_right(void) { return spawn_hand(1024); }

Actor *spawn_hand_left(void) { return spawn_hand(-5120); }

// 0803A1E0
void tick_first_portal(PortalState *s, Actor *a) { tick_portal(s, a, spawn_hand_right, 2, 19); }

// 0803A398
void tick_second_portal(PortalState *s, Actor *a) { tick_portal(s, a, spawn_hand_left, 3, 18); }

// 0803A266
int tick_punch_right(StartAction *k, const Actor *a) {
    return punch_with(k, a->followers->next, TABLE_FirstPortalState);
}

void leave_punch_right(void) {}

StartAction *create_punch_right(void) {
    return new_object(sizeof(StartAction), TABLE_PunchRightAction);
}

// 0803A41E
int tick_punch_left(StartAction *k, const Actor *a) {
    return punch_with(k, a->followers->next->next, TABLE_SecondPortalState);
}

void leave_punch_left(void) {}

StartAction *create_punch_left(void) {
    return new_object(sizeof(StartAction), TABLE_PunchLeftAction);
}

// 0803B2EC
void tick_hand_leaving(void *state, Actor *a) {
    (void)state;
    if (!a->timer) {
        CHANGE_STATE(a, STATE_WALK);
        return;
    }
    a->timer--;
    a->frame = a->timer >> 3;
}

// 0803B30E
int tick_hand_leaving_action(StateAction *k, Actor *a) {
    if (!shows_animation(a, 18))
        return 1;
    if (!k->started) {
        k->state = new_object(4, TABLE_HandLeavingState);
        SET_ACTOR_STATE(a, k->state);
        k->started = 1;
    }
    return a->state != k->state;
}

StateAction *create_hand_leaving(void) {
    return new_object(sizeof(StateAction), TABLE_HandLeavingAction);
}

// 0803B370
void enter_hand_punch(PunchState *s, Actor *a) {
    begin_state(a);
    s->touched = 0;
}

// 0803B37E
void tick_hand_punch(PunchState *s, Actor *a) {
    a->timer++;
    if (!s->touched && a->timer >= 80 && a->timer < 104 && touch_player(a)) {
        PLAY(SOUND(48 + RANDOM_BELOW(2)));
        s->touched = 1;
    }
    if (a->timer == 104)
        REST_ACTOR(a);
    else
        a->frame = a->timer >> 3;
}

// 0803B410
void begin_hand_punch(StateAction *k) {
    k->state = 0;
    k->started = 0;
}

// 0803B418
int tick_hand_punch_action(StateAction *k, Actor *a) {
    if (!k->started) {
        if (RANDOM_BELOW(2)) {
            a->place = (Point){PLAYER->place.x + 1024, PLAYER->place.y};
            a->direction = 2;
        } else {
            a->place = (Point){PLAYER->place.x - 5120, PLAYER->place.y};
            a->direction = 3;
        }
        k->started = 1;
        k->state = new_object(sizeof(PunchState), TABLE_HandPunchState);
        SET_ANIMATION(a, 18);
        SET_ACTOR_STATE(a, k->state);
    }
    return a->state != k->state;
}

// 0803B4C8
StateAction *create_hand_punch(void) {
    return new_object(sizeof(StateAction), TABLE_HandPunchAction);
}

// 0803CE94
void place_parts(void *k, Actor *a) {
    (void)k;
    place_from(a, a->leader, 16 << 8, -40 << 8);
    place_from(a->next, a->leader, -12 << 8, -21 << 8);
    place_from(a->next->next, a->leader, 44 << 8, -21 << 8);
    a->flags = a->leader->flags - 1;
}

// 0803CF46
void place_parts_animation_9(void *k, Actor *a) {
    const int32_t heights[] = {-1 << 8, -2 << 8, -1 << 8};
    place_parts(k, a);
    lift_parts_b(a, heights);
}

// 0803CFC2
void place_parts_standing(void *k, Actor *a) {
    const int32_t heights[] = {0, 1 << 8, 0, -1 << 8};
    place_parts(k, a);
    lift_parts_b(a, heights);
}

// 0803D046
void place_parts_animation_19(void *k, Actor *a) {
    const int32_t heights[] = {15 << 8, -3 << 8, -5 << 8};
    place_parts(k, a);
    lift_parts_b(a, heights);
}

// 0803D0C4
int tick_parts(void *k, Actor *a) {
    if (!a->leader)
        return 0;
    if (shows_animation(a->leader, 9))
        place_parts_animation_9(k, a);
    else if (shows_animation(a->leader, 19))
        place_parts_animation_19(k, a);
    else
        place_parts_standing(k, a);
    return 0;
}

// 0803D0FA
void *shared_parts(void) { return (void *)RAM_parts_action; }
