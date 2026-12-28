// Combat actions for Buu, Super Buu and Kid Buu.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Commands Commands;
typedef struct Hit Hit;
typedef struct Manager Manager;
typedef struct Rule Rule;
typedef struct RuleB RuleB;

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

typedef struct {
    uint8_t animation_count;
    uint8_t unknown1[83];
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
    const Sheet *sheet; // +88
    uint8_t unknown92[280];
    int16_t offset_x; // +372: image shift
    int16_t offset_y; // +374: image shift
    uint8_t unknown376[8];
    int32_t rotation; // +384
    uint8_t unknown388[8];
    Commands commands; // +396
    uint8_t unknown404[12];
    Point place;       // +416: in 1/256 of pixel
    int32_t height;    // +424
    int32_t heading;   // +428
    uint16_t strength; // +432
    uint16_t power;    // +434
    uint8_t unknown436[24];
    int32_t vulnerable; // +460
    uint8_t unknown464[24];
    int32_t mark1;    // +488: images of the clock; +1E8 is placed at the creation
    int32_t mark2;    // +492: images of the clock; +1E8 is placed at the creation
    Actor *followers; // +496: first follower, leader
    Actor *leader;    // +500: leader, follower next
    Actor *next;      // +504: leader, next follower
    uint8_t unknown508[4];
    const Sheet *own_sheet; // +512: here, sheet to be taken back at the end of the treat
    uint8_t unknown516[16];
    int32_t spot; // +532: here, row of the designated place (0-4)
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
    void *source;         // +12
    int32_t critical;     // +16
    uint32_t raw;         // +20
    int32_t damage;       // +24: in 1/1024 of life point
};
_Static_assert(sizeof(Hit) == 28, "Hit");

struct Manager {
    uint8_t unknown0[4];
    int32_t count;    // +4: active actors
    void *items[128]; // +8: active actors
};
_Static_assert(sizeof(Manager) == 520, "Manager");

typedef void (*SetNumber)(void *, int);
typedef struct {
    int16_t x, y;
} Point16;

// A character's file.
typedef struct {
    uint8_t unknown0[19];
    uint8_t dirty;        // +13: bit 0, characteristics to be recalculated
    uint8_t form, attack; // +14
    volatile int16_t hp;  // +16: written and then reread until match
    uint8_t unknown24[80];
} Member;

typedef struct {
    uint8_t active; // +000: Character played
    uint8_t unknown1[0x4F7];
    Member members[9]; // +4F8
} GameData;

typedef struct {
    uint8_t bytes[24];
} Form;
typedef struct {
    uintptr_t methods;
    void *shot;
} ShotState;
typedef struct {
    uintptr_t methods;
    void *next;
    Actor *target;
} FaceCommand;
typedef struct {
    uintptr_t methods;
    Point place;
} PlacedState; // 0804C2CC
typedef struct {
    uintptr_t methods;
    Actor *actor;
} FollowMotion; // 0804D300
typedef struct {
    int32_t left, top, right, bottom;
} Rect;

typedef struct ActorA {
    uintptr_t methods;         // +000
    int32_t depth;             // +004
    uint8_t flags, pad9[3];    // +008: bits 4 and 5 = priority
    uint16_t tile, tile_bytes; // +00C
    uint8_t direction, frame;  // +010
    uint16_t timer;            // +012
    void *state, *motion;      // +014
    uint8_t unknown1c[0x34];
    const Animation *animation; // +050
    uint8_t unknown54[4];
    const void *sheet; // +058: chart
    uint8_t unknown5c[0x130];
    uint8_t commands[8]; // +18C
    uint8_t unknown194[12];
    Point place; // +1A0: in 1/256 of pixel
    uint8_t unknown1a8[8];
    uint16_t strength, power, defense, energy_defense; // +1B0
    uint8_t unknown1b8[0x14];
    int32_t vulnerable; // +1CC
    uint8_t unknown1d0[0x44];
    int32_t context[4]; // +214: variables specific to the game programs
} ActorA;

typedef struct {
    ActorA actor;
    uint8_t unknown224[0x68];
    int32_t health;                 // +28C: life points × 1024
    uint8_t hit_direction, removed; // +290: direction of last shot; removed from map
    uint8_t pad292[2];
    int32_t last_critical, last_type3; // +294
} Enemy;

typedef struct {
    uint8_t bytes[28];
} Definition; // kind of enemy, a line of DEFINITIONS

// Placement of an enemy, as in the data of a map.
typedef struct {
    uint32_t unknown0[2];
    int32_t kind;     // +08: DEFINITIONS line
    int16_t x, y;     // +0C: in pixels
    int32_t sheet;    // +10
    uintptr_t finish; // +14: called after his death
    uint32_t path[2]; // +18
} Placement;

typedef struct {
    int8_t x, y;
    uint8_t width, height;
    uint32_t attributes; // +4
    const void *pixels;  // +8
} Frame;

typedef struct {
    uint8_t unknown0[0x610];
    struct {
        int32_t count;
        void *items[32];
    } requests; // +610
} ManagerA;

struct Rule {
    void *(*create)(const Rule *, ActorA *);
    int (*receive)(const Rule *, ActorA *, const Hit *);
    void (*finish)(const Rule *, ActorA *, const Hit *);
    union { // +0C
        int32_t value;
        const Rule *child;
        const void *script;
        uint8_t code[4]; // program of the stack machine, which continues after
    };
    int32_t event; // +10
};

typedef struct {
    const void *sheet;
    int32_t count;
    Enemy *found[16];
} SheetSearch; // message 6
typedef void (*Void1)(void *);

typedef struct {
    uint8_t unknown0[0x54];
    const Animation *animations[]; // +54
} SheetB;

typedef struct {
    uintptr_t methods;
    void *ball;
    int32_t wait;
} ThrowState; // 0804D6CC
typedef struct {
    Point offset;
    int32_t flags;
} BallStart;
typedef struct {
    uintptr_t methods;
    Point velocity;
    int32_t left;
} WalkAction; // 0804B678

struct RuleB {
    void *(*create)(const RuleB *, Actor *);
    int (*receive)(const RuleB *, Actor *, const Hit *);
    uintptr_t finish;
    union {
        int32_t value;
        const RuleB *child;
    }; // +12
};

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define TAKE_HIT(a, h) METHOD(void (*)(void *, Hit *), a, 92)(a, h)
#define HEAL(a, amount) METHOD(void (*)(void *, const int32_t *), a, 96)(a, amount)
#define MEMBER_OF(a) METHOD(const Member *(*)(void *), a, 128)(a)
enum { STATE_IDLE, STATE_WALK, STATE_ATTACK = 4 }; // three strokes: 4, 5, 6
#define GAME ((GameData *)RAM_game)
#define PLAYER (*(Actor **)RAM_player)
#define ACTORS ((Manager *)RAM_actors)
#define CAMERA ((void *)RAM_camera)
#define EFFECTS RAM_sound_effects // 03003898 + 0x5C4
#define FORMS ((const Form *)DATA_forms)
#define SOUND(n) (DATA_sound + 12 * (n))
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define PLAY(n)                                                                                    \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, SOUND(n), 64, 0)
#define LARGEST_FREE() CALL(int (*)(const void *), ROM_largest_free_tiles)(ACTORS)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define REMOVE_ACTOR(o) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, o)
#define FIRST_RESPONSE(kind, m)                                                                    \
    CALL(void *(*)(void *, int, const void *), ROM_first_response)(ACTORS, kind, m)
#define FIND_SHEET(n) CALL(const Sheet *(*)(int), ROM_actor_sheet)(n)
#define FORM_SHEET(f) CALL(const Sheet *(*)(const Form *), ROM_form_sheet)(f)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define CHANGE_SHEET(a, sheet) CALL(void (*)(Actor *, const Sheet *), ROM_change_sheet)(a, sheet)
#define CREATE_PLAYER(sheet, at)                                                                   \
    CALL(Actor *(*)(void *, const Sheet *, const Point16 *, int), ROM_create_player)               \
    (0, sheet, at, 1)
#define REFRESH_MEMBER(m) CALL(void (*)(Member *), ROM_refresh_member)(m)
#define START_CAMERA(motion) CALL(void (*)(void *, void *), ROM_camera_start)(CAMERA, motion)

// (snack or 0, point, direction, launcher); src/enemies/enemies_conditions.c
#define CREATE_LONG_SHOT CALL(void *(*)(void *, const Point *, int, Actor *), ROM_create_candy_beam)

#define CREATE_HEAVY_SHOT                                                                          \
    CALL(void *(*)(void *, const Point *, int, Actor *), ROM_create_energy_beam)
#define HEAVY_SHOT_STATE ((ShotState *)RAM_heavy_shot_state)
#define LONG_SHOT_STATE ((ShotState *)RAM_long_shot_state)
#define RISE_STATE ((void *)RAM_rise_state)
#define SPIN_STATE ((void *)RAM_spin_state)
#define LAND_STATE ((void *)RAM_land_state)
#define LOOP_STATE ((void *)RAM_loop_state)
#define SWALLOW_STATE ((void *)RAM_swallow_state)
#define ALOFT                                                                                      \
    (*(volatile int32_t *)RAM_aloft) // 0: The enemy is rising; 1: it is passed into LOOP_STATE
#define HEAVY_SHOT_POINTS ((const Point *)DATA_heavy_shot_points)   // form 43
#define HEAVY_SHOT_POINTS2 ((const Point *)DATA_heavy_shot_points2) // other
#define BOSS_SHEET 43
#define PLAYER_DIED                                                                                \
    (*(volatile int32_t *)RAM_player_died) // handed over to 0 by 0804EAD4, PlacedState entrance
#define PLAYER_PLACE (*(Point *)RAM_player_place) // where the player was
#define MOUTHS ((const Point *)DATA_mouths)       // one per direction
#define SWALLOWED_SHEET 54

// Write a protected value: the original starts again until the rereading returns.
#define STORE(field, new)                                                                          \
    do {                                                                                           \
        __typeof__(field) v_ = (new);                                                              \
        do                                                                                         \
            field = v_;                                                                            \
        while (field != v_);                                                                       \
    } while (0)

#define LONG_SHOT_POINTS ((const Point *)DATA_long_shot_points)   // form 43
#define LONG_SHOT_POINTS2 ((const Point *)DATA_long_shot_points2) // other
#define PASS_CELLS(a, on) METHOD(SetNumber, a, 72)(a, on) // his own cells no longer bother him
#define RECEIVE_HIT(a, hit) METHOD(int (*)(void *, const Hit *), a, 88)(a, hit)
#define DIE(a, event, hit) METHOD(void (*)(void *, int, const Hit *), a, 116)(a, event, hit)
#define FINISH_OF(a) METHOD(uintptr_t (*)(void *), a, 120)(a)
enum {
    MESSAGE_HIT = 0,
    MESSAGE_HIT_1 = 1,
    MESSAGE_COUNT_SHEET = 5,
    MESSAGE_FIND_SHEET = 6,
    MESSAGE_MERGED = 32
};
#define DISPLAY ((const void *)RAM_display)
#define DEFINITIONS ((const Definition *)DATA_definitions)
#define FLASH_FRAMES ((const Frame *)DATA_flash_frames)
#define SHEET_KID_BUU 47
#define KIND_KID_BUU 61
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define BROADCAST(kind, m) CALL(int (*)(void *, int, void *), ROM_broadcast_event)(ACTORS, kind, m)
#define COUNT_RESPONSES(kind, m)                                                                   \
    CALL(int (*)(void *, int, const void *), ROM_count_event)(ACTORS, kind, m)
#define IMAGE_BOUNDS(out, a) CALL(void (*)(Rect *, const ActorA *), ROM_image_bounds)(out, a)
#define FIND_SHEET_B(n) CALL(const uint8_t *(*)(int), ROM_actor_sheet)(n)

// Free space for the right-of-way of a plug (two bytes in +8).
#define BOX_CLEAR(at, size)                                                                        \
    CALL(int (*)(const void *, const Point *, const uint8_t *), ROM_box_clear_third)               \
    (DISPLAY, at, size)

#define CREATE_ENEMY(placement, kind)                                                              \
    CALL(Enemy *(*)(Enemy *, const Placement *, const Definition *, int), ROM_create_enemy)        \
    (0, placement, &DEFINITIONS[kind], -1)

#define CREATE_BURST(p, flags)                                                                     \
    CALL(void *(*)(void *, const Point *, int), ROM_create_burst_flash)(0, p, flags)

// (0, place, images, number, speed on 65536, bytes, flags)
#define CREATE_FLASH                                                                               \
    CALL(void *(*)(void *, const Point *, const Frame *, int, int, int, int), ROM_create_flash)

#define IDLE ((void *)RAM_hovering) // common state that animates loop
#define STATE_STAND 0
#define RELEASE(block) CALL(Void1, ROM_free_block)(block)
#define SQUARE_ROOT(n) CALL(int (*)(unsigned), ROM_square_root)(n)
#define DIVIDE(by, value) CALL(int (*)(int, int), ROM_divide)(by, value)
#define SET_ACTOR_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define BALL_STARTS ((const BallStart *)DATA_ball_starts) // by direction
#define THROWN_BALL ((const void *)DATA_thrown_ball)

// (ball or 0, point, flags, launcher, model)
#define CREATE_BALL                                                                                \
    CALL(void *(*)(void *, const Point *, int, Actor *, const void *), ROM_create_ball)

#define THROW_TOWARDS CALL(void (*)(void *, int, Point, int), ROM_throw_ball_towards)
#define SPOT (*(int32_t *)RAM_spot) // last place ranked
#define SPOTS ((const Point *)DATA_spots)
#define SPOT_COUNT 5

ALWAYS int is_active(const void *object) {
    for (int i = 0; i < ACTORS->count; i++)
        if (ACTORS->items[i] == object)
            return 1;
    return 0;
}

// Point next to the actor, in pixels, according to his direction.
ALWAYS Point beside(const Actor *a, const Point *offsets) {
    const Point *o = &offsets[a->direction];
    return (Point){(a->place.x >> 8) + o->x, (a->place.y >> 8) + o->y};
}

// Command played right away: turn to the player.
ALWAYS void face_player(Actor *a) {
    FaceCommand look = {TABLE_FaceActorCommand, 0, PLAYER};
    CALL(void (*)(const FaceCommand *, const Commands *), ROM_tick_face_actor)
    (&look, a ? &a->commands : 0);
    if (look.next)
        METHOD(SetNumber, look.next, 0)(look.next, 1);
}

ALWAYS int player_can_be_hit(void) { return MEMBER_OF(PLAYER)->hp > 0 && PLAYER->vulnerable; }

ALWAYS void start_state(Actor *a) {
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
}

ALWAYS Member *active_member(void) { return &GAME->members[GAME->active]; }

ALWAYS void follow_with_camera(Actor *a) {
    FollowMotion *m = ALLOCATE(sizeof *m);
    if (m)
        *m = (FollowMotion){TABLE_FollowMotion, a};
    START_CAMERA(m);
}

// The player takes the graphic 54 and leaves towards the mouth.
ALWAYS void catch_player(const Actor *a) {
    PLAYER_PLACE = PLAYER->place;
    const Sheet *sheet = FIND_SHEET(SWALLOWED_SHEET);
    CHANGE_SHEET(PLAYER, sheet);
    Actor *player = PLAYER;
    Point mouth = beside(a, MOUTHS);
    PlacedState *s = ALLOCATE(sizeof *s);
    if (s)
        *s = (PlacedState){TABLE_PlacedState, {mouth.x << 8, mouth.y << 8}};
    SET_ANIMATION(player, 0);
    SET_STATE(player, s);
}

// Take a quarter of the enemy's power from the player, without killing him immediately, and
// return these points to the enemy.
ALWAYS void chew_player(Actor *a) {
    Member *m = active_member();
    int bite = a->power >> 2;
    if (m->hp <= bite)
        bite = m->hp;
    STORE(m->hp, m->hp - bite);
    if (m->hp == 0) {
        STORE(m->hp, 1);
        PLAYER_DIED = 1;
    }
    if (m->dirty & 1)
        REFRESH_MEMBER(m);
    int32_t healed = bite << 10;
    HEAL(a, &healed);
}

// Re-create the player where he was; if his points were exhausted, one last shot of a point ends.
ALWAYS void release_player(void) {
    Point16 at = {PLAYER_PLACE.x >> 8, PLAYER_PLACE.y >> 8};
    const Sheet *sheet = FORM_SHEET(&FORMS[active_member()->form]);
    ADD_ACTOR(CREATE_PLAYER(sheet, &at));
    follow_with_camera(PLAYER);
    sheet = FORM_SHEET(&FORMS[active_member()->form]);
    CHANGE_SHEET(PLAYER, sheet);
    Actor *player = PLAYER;
    uintptr_t *idle = ALLOCATE(8);
    if (idle)
        *idle = TABLE_IdleState;
    SET_ANIMATION(player, 0);
    SET_STATE(player, idle);
    if (PLAYER_DIED) {
        Hit hit;
        hit.critical = 0;
        hit.damage = 1024;
        TAKE_HIT(PLAYER, &hit);
    }
}

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

ALWAYS Point pixels(const Point *place) { return (Point){place->x >> 8, place->y >> 8}; }

// Sclat of four images, at random speed, on the middle of the actor's image.
ALWAYS void flash_over(const ActorA *a) {
    if (LARGEST_FREE() < 1024)
        return;
    int speed = RANDOM_BELOW(0x1000) + 0x1000;
    Rect r;
    IMAGE_BOUNDS(&r, a);
    Point p = centre(&r);
    ADD_ACTOR(CREATE_FLASH(0, &p, FLASH_FRAMES, 4, speed, 1024, 55));
}

ALWAYS void burst_on(const Rect *image) {
    if (LARGEST_FREE() < 1024)
        return;
    Point p = centre(image);
    ADD_ACTOR(CREATE_BURST(&p, 56));
}

ALWAYS int magnitude(int v) { return v < 0 ? -v : v; }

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

// 0802AB10
void enter_heavy_shot(void *state, Actor *a) {
    (void)state;
    start_state(a);
}

// 0802AB1C
void tick_heavy_shot(void *state, Actor *a) {
    (void)state;
    int t = ++a->timer;
    if (t < 8) {
        a->frame = 0;
    } else if (t < 56) {
        a->frame = ((t + 8) >> 3 & 1) + 1;
    } else if (t < 72) {
        a->frame = ((t - 56) >> 3) + 3;
        if (a->timer != 64)
            return;
        const Point *points =
            FIND_SHEET(BOSS_SHEET) == a->sheet ? HEAVY_SHOT_POINTS : HEAVY_SHOT_POINTS2;
        if (LARGEST_FREE() < 192)
            return;
        Point at = beside(a, points);
        HEAVY_SHOT_STATE->shot = CREATE_HEAVY_SHOT(0, &at, a->direction, a);
        ADD_ACTOR(HEAVY_SHOT_STATE->shot);
        PLAY(8);
    } else if (!is_active(HEAVY_SHOT_STATE->shot)) {
        CHANGE_STATE(a, STATE_IDLE);
    }
}

// 0802AC80
void leave_heavy_shot(void) {
    void *shot = HEAVY_SHOT_STATE->shot;
    if (is_active(shot))
        FIRST_RESPONSE(38, shot);
}

// 0802ACB2
void start_heavy_shot(void *action, Actor *a) {
    (void)action;
    if (!player_can_be_hit())
        return;
    face_player(a);
    SET_ANIMATION(a, 19);
    SET_STATE(a, HEAVY_SHOT_STATE);
}

// 0802AD22
int heavy_shot_done(const void *action, const Actor *a) {
    (void)action;
    return a->state != HEAVY_SHOT_STATE;
}

// 0802AD34
void *get_heavy_shot_action(void) { return (void *)RAM_heavy_shot_action; }

// 0802AD58
void tick_rise(void *state, Actor *a) {
    (void)state;
    if (a->offset_y > -50)
        a->offset_y--;
    if (++a->timer >= 24)
        a->timer = 8;
    a->frame = a->timer >> 3;
}

// 0802AD88
void start_rise(void *action, Actor *a) {
    (void)action;
    SET_ANIMATION(a, 19);
    SET_STATE(a, RISE_STATE);
    ALOFT = 0;
    a->vulnerable = 0;
}

// 0802ADAA
int rise_done(void) { return 0; }

// 0802ADAE
void *get_rise_action(void) { return (void *)RAM_rise_action; }

// 0802ADBC
void enter_spin(void *state, Actor *a) {
    (void)state;
    start_state(a);
}

// 0802ADC8
void tick_spin(void *state, Actor *a) {
    (void)state;
    int t = ++a->timer;
    if (t >= 96)
        CHANGE_STATE(a, STATE_IDLE);
    else
        a->frame = t >> 3 & 3;
}

// 0802ADF0
void start_spin(void *action, Actor *a) {
    (void)action;
    SET_ANIMATION(a, 21);
    SET_STATE(a, SPIN_STATE);
}

// 0802AE06
int spin_done(const void *action, const Actor *a) {
    (void)action;
    return a->state != SPIN_STATE;
}

// 0802AE18
void *get_spin_action(void) { return (void *)RAM_spin_action; }

// 0802AE24
void enter_land(void *state, Actor *a) {
    (void)state;
    start_state(a);
    SET_ANIMATION(a, 19);
}

// 0802AE3A
void tick_land(void *state, Actor *a) {
    (void)state;
    if (a->offset_y < 0) {
        a->offset_y++;
    } else if (++a->timer >= 8) {
        CHANGE_STATE(a, STATE_IDLE);
        return;
    }
    a->frame = a->timer >> 3;
}

// 0802AE76
void start_land(void *action, Actor *a) {
    (void)action;
    if (a->sheet->animations[19] != a->animation)
        return;
    SET_ANIMATION(a, 19);
    SET_STATE(a, LAND_STATE);
}

// 0802AE98
int land_done(const void *action, const Actor *a) {
    (void)action;
    return a->state != LAND_STATE;
}

// 0802AEAA
void *get_land_action(void) { return (void *)RAM_land_action; }

// 0802AEB4
void enter_loop(void *state, Actor *a) {
    (void)state;
    start_state(a);
}

// 0802AEC0
void tick_looping(void *state, Actor *a) {
    (void)state;
    if (++a->timer >= 32)
        a->timer = 0;
    a->frame = a->timer >> 3;
}

// 0802AEDA
void start_loop(void *action, Actor *a) {
    (void)action;
    SET_ANIMATION(a, 20);
    SET_STATE(a, LOOP_STATE);
    ALOFT = 1;
}

// 0802AEF8
void *get_loop_action(void) { return (void *)RAM_loop_action; }

// 0802AF04
void enter_swallow(void *state, Actor *a) {
    (void)state;
    start_state(a);
}

// 0802AF10
void tick_swallow(void *state, Actor *a) {
    (void)state;
    if (a->timer == 0)
        catch_player(a);
    int t = ++a->timer;
    if (t < 24) {
        if (t == 8) {
            follow_with_camera(a);
            REMOVE_ACTOR(PLAYER);
        }
        a->frame = a->timer >> 3;
    } else if (t < 112) {
        a->frame = ((t + 8) >> 3 & 1) + 3;
        if ((a->timer & 7) == 0)
            chew_player(a);
        if ((a->timer & 31) == 0)
            PLAY(11);
    } else if (t < 128) {
        a->frame = ((t - 112) >> 3) + 5;
        if (a->timer == 120)
            release_player();
    } else if (t >= 160) {
        CHANGE_STATE(a, STATE_IDLE);
    }
}

// 0802B19C
void start_swallow(void *action, Actor *a) {
    (void)action;
    face_player(a);
    SET_ANIMATION(a, 20);
    SET_STATE(a, SWALLOW_STATE);
}

// 0802B1EA
int swallow_done(const void *action, const Actor *a) {
    (void)action;
    return a->state != SWALLOW_STATE;
}

// 0802B1FC
void *get_swallow_action(void) { return (void *)RAM_swallow_action; }

// ---------------------------------------------------------------------------
// Launch the candy ray (080286D4) and wait for its end.

// 0802B214
void enter_long_shot(void *state, Actor *a) {
    (void)state;
    start_state(a);
}

// 0802B220
void tick_long_shot(void *state, Actor *a) {
    (void)state;
    int t = ++a->timer;
    if (t >= 32) {
        if (!is_active(LONG_SHOT_STATE->shot))
            CHANGE_STATE(a, STATE_IDLE);
        return;
    }
    a->frame = t >> 3;
    if (a->timer != 16)
        return;
    const Point *points = FIND_SHEET(BOSS_SHEET) == a->sheet ? LONG_SHOT_POINTS : LONG_SHOT_POINTS2;
    if (LARGEST_FREE() < 192)
        return;
    Point at = beside(a, points);
    LONG_SHOT_STATE->shot = CREATE_LONG_SHOT(0, &at, a->direction, a);
    ADD_ACTOR(LONG_SHOT_STATE->shot);
}

// 0802B332
void start_long_shot(void *action, Actor *a) {
    (void)action;
    if (!player_can_be_hit())
        return;
    face_player(a);
    SET_ANIMATION(a, 18);
    SET_STATE(a, LONG_SHOT_STATE);
}

// 0802B3A2
int long_shot_done(const void *action, const Actor *a) {
    (void)action;
    return a->state != LONG_SHOT_STATE;
}

// 0802B3B4
void *get_long_shot_action(void) { return (void *)RAM_long_shot_action; }

// 08032B98
int split_kid_buu(void *action, Enemy *e) {
    (void)action;
    ActorA *a = &e->actor;
    Point first, second;
    PASS_CELLS(a, 1);
    int tries;
    for (tries = 0; tries < 16; tries++) {
        Point shift;
        shift.x = RANDOM_BELOW(192) - 96;
        shift.y = RANDOM_BELOW(192) - 96;
        first = (Point){a->place.x + shift.x, a->place.y + shift.y};
        second = (Point){a->place.x - shift.x, a->place.y - shift.y};
        if (BOX_CLEAR(&first, FIND_SHEET_B(SHEET_KID_BUU) + 8) &&
            BOX_CLEAR(&second, FIND_SHEET_B(SHEET_KID_BUU) + 8))
            break;
    }
    if (tries == 16) {
        PASS_CELLS(a, 0);
        return 0;
    }
    flash_over(a);
    a->place = first;
    PASS_CELLS(a, 0);
    e->health = (e->health + 1024) >> 1;

    Placement p;
    COPY(&p, (const void *)DATA_in_split_kid_buu, sizeof p); // type 61, form 47
    p.finish = FINISH_OF(a);
    p.x = second.x >> 8;
    p.y = second.y >> 8;
    Enemy *twin = CREATE_ENEMY(&p, KIND_KID_BUU);
    ADD_ACTOR(twin);
    if (twin)
        twin->health = e->health;
    return 1;
}

// 08032D28
int tick_split(void *action, Enemy *e) { return split_kid_buu(action, e); }

// 08032D2A.
void *shared_split(void) { return (void *)RAM_split_action; }

// 08032D44
void finish_kid_buu(const Rule *rule, ActorA *a, const Hit *hit) {
    (void)rule;
    if (COUNT_RESPONSES(MESSAGE_COUNT_SHEET, FIND_SHEET_B(SHEET_KID_BUU)) > 1) {
        Rect image;
        IMAGE_BOUNDS(&image, a);
        REMOVE_ACTOR(a);
        burst_on(&image);
    } else {
        DIE(a, 1, hit);
    }
}

// 08032DC8
int merge_kid_buu(void *action, Enemy *e) {
    (void)action;
    ActorA *a = &e->actor;
    SheetSearch search;
    search.count = 0;
    search.sheet = FIND_SHEET_B(SHEET_KID_BUU);
    FIRST_RESPONSE(MESSAGE_FIND_SHEET, &search);
    Enemy *other = search.found[0];
    if (other == e)
        other = search.found[1];
    e->health += other->health;
    // Half in a fixed comma, as the original: the places remain far from overflowing.
    Point middle = {((a->place.x + other->actor.place.x) << 8) / 512,
                    ((a->place.y + other->actor.place.y) << 8) / 512};
    if (!BOX_CLEAR(&middle, FIND_SHEET_B(SHEET_KID_BUU) + 8))
        middle = a->place;
    PASS_CELLS(a, 1);
    a->place = middle;
    PASS_CELLS(a, 0);
    flash_over(a);
    flash_over(&other->actor);
    REMOVE_ACTOR(other);
    BROADCAST(MESSAGE_MERGED, e);
    return 1;
}

// 08032F6C.
void *shared_merge(void) { return (void *)RAM_merge_action; }

// 08032F7C
void *shared_animation_12(void) { return (void *)RAM_animation12_action; }

// 08032F84
int receive_quarter_from_behind(const Rule *rule, Enemy *e, const Hit *hit) {
    (void)rule;
    if (!hit->scale)
        return 0;
    Hit weaker = *hit;
    e->hit_direction = hit->direction;
    if (e->actor.direction == hit->direction)
        weaker.damage /= 4;
    return RECEIVE_HIT(e, &weaker) ? 2 : 1;
}

// ---------------------------------------------------------------------------
// Super Buu: throws a ball towards the player (shares 0804C140), and walks between five places
// (0804B678).

// 0803BD94
void enter_throw(ThrowState *s, Actor *a) {
    a->timer = 0;
    a->flags = 36;
    a->frame = 0;
    const BallStart *start = &BALL_STARTS[a->direction];
    Point p = {(a->place.x >> 8) + start->offset.x, (a->place.y >> 8) + start->offset.y};
    s->ball = CREATE_BALL(0, &p, start->flags, a, THROWN_BALL);
    ADD_ACTOR(s->ball);
    s->wait = 60;
}

// 0803BE02
void throw_nothing(void) {}

// 0803BE04
void tick_throw(ThrowState *s, Actor *a) {
    if (a->timer) {
        if (++a->timer >= 32) {
            CHANGE_STATE(a, STATE_STAND);
            a->flags = 36;
        }
        return;
    }
    if (s->wait--)
        return;
    Point way = {PLAYER->place.x - a->place.x, PLAYER->place.y - a->place.y};
    int x = way.x >> 8, y = way.y >> 8, distance = SQUARE_ROOT(x * x + y * y);
    way.x = DIVIDE(distance, way.x);
    way.y = DIVIDE(distance, way.y);
    a->timer = 1;
    a->frame = 1;
    THROW_TOWARDS(s->ball, a->direction, way, distance);
    s->ball = 0;
}

// 0803BEB2
void release_throw(ThrowState *s) {
    if (s->ball)
        REMOVE_ACTOR(s->ball);
    RELEASE(s);
}

// 0803BED0
void begin_throw_action(void *action, Actor *a) {
    (void)action;
    void *s = new_object(sizeof(ThrowState), TABLE_ThrowState);
    SET_ANIMATION(a, 16);
    SET_ACTOR_STATE(a, s);
}

int throw_is_over(void *action, const Actor *a) {
    (void)action;
    return !shows_animation(a, 16);
}

void *shared_throw(void) { return (void *)RAM_throw_action; }

// 0803BF28
void begin_spot_walk(WalkAction *k, Actor *a) {
    if (RANDOM_BELOW(2))
        SPOT++;
    else
        SPOT--;
    if (SPOT < 0)
        SPOT = SPOT_COUNT - 1;
    else if (SPOT >= SPOT_COUNT)
        SPOT = 0;
    Point way = {SPOTS[SPOT].x - a->place.x, SPOTS[SPOT].y - a->place.y};
    k->velocity.x = DIVIDE(60 << 8, way.x << 8);
    k->velocity.y = DIVIDE(60 << 8, way.y << 8);
    k->left = 60;
    a->spot = SPOT;
    a->flags = 36;
    int x = k->velocity.x, y = k->velocity.y;
    if (magnitude(x) >= magnitude(y))
        a->direction = x > 0 ? 3 : 2;
    else
        a->direction = y > 0 ? 0 : 1;
}

// 0803BFFC
int tick_spot_walk(WalkAction *k, Actor *a) {
    if (!shows_animation(a, 15)) {
        SET_ANIMATION(a, 15);
        SET_ACTOR_STATE(a, IDLE);
        a->flags = 36;
    }
    if (!k->left--)
        return 1;
    a->place.x += k->velocity.x;
    a->place.y += k->velocity.y;
    return 0;
}

// 0803C04A
void leave_spot_walk(void *k, Actor *a) {
    (void)k;
    a->place = SPOTS[SPOT];
    CHANGE_STATE(a, STATE_STAND);
    a->flags = 36;
}

// 0803C07A
void *create_spot_walk(void) { return new_object(16, TABLE_SpotWalkAction); }

// 0803C08C
int receive_player_shows_19(const RuleB *rule, Actor *a) {
    (void)rule;
    if (!shows_animation(PLAYER, 19))
        return 2;
    a->flags = 56;
    return 1;
}

// 0803C0BC
void *shared_buu_pose(void) { return (void *)RAM_buu_pose_action; }
