// Short actions: freeze, tremble, drift, change the graphic sheet.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Command Command;

typedef void (*SetNumber)(void *, int);
typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    uintptr_t methods;
} Object;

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
    Point shadow_offset;        // +178
    uint8_t unknown180[12];
    Commands commands; // +18C
    uint8_t unknown194[12];
    int32_t x, y, z; // +1A0: 1/256 pixel
    uint8_t unknown1AC[28];
    int32_t guarding;   // +1C8
    int32_t vulnerable; // +1CC
    uint8_t unknown1D0[20];
    int32_t order; // +1E4: here, not asked to a ring (0: none); elsewhere, stage of combat
    uint8_t unknown1E8[8];
    Actor *followers, *leader; // +1F0
    uint8_t unknown1F8[12];
    int32_t safe_time; // +204: images before a piece of enemy with rings becomes vulnerable again
    uint8_t unknown208[28];
};

typedef struct {
    Actor actor;
    uint8_t unknown224[8];
    Object *
        form; // +22C: its +0 method (form, player) recalculates the characteristics, including speeds
    uint8_t unknown230[8];
    int32_t walk_speed, dash_speed; // +238
} Player;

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

// Messages 0 (flick a zone) and 1 (flick a given actor).
typedef struct {
    uint8_t kind, pad1[3]; // 0: an enemy hit, 1: a player hit
    Rect area;             // +4
    Hit hit;               // +20
    void *sender;          // +48
} Strike;

typedef struct {
    uintptr_t methods;
    void *next;
    const Actor *target;
} FaceCommand;

typedef struct {
    int8_t x, y;
    uint8_t width, height;
    uint32_t attributes; // +4
    const void *pixels;  // +8
} Frame;

// "Scramb" state: table 0804BECC.
typedef struct {
    uintptr_t methods;
    Point origin; // +4: actor's place at the entrance
} ShakeState;

typedef struct {
    uintptr_t methods;
    ShakeState *state; // +4: created at entry, by 0804E9E8
} ShakeAction;

typedef struct {
    uintptr_t methods;
    Point step;   // +4: 1/256 of pixel per image
    int32_t done; // +12: never written in this slice, except 0
    int32_t back; // +16: back images after a shot
} DriftAction;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define PASS_CELLS(a, on) METHOD(SetNumber, a, 72)(a, on) // his own cells no longer bother him
#define FITS_AT(a, place) METHOD(int (*)(void *, const Point *), a, 84)(a, place)
#define STATE_STAND 0
#define ACTORS ((uint8_t *)RAM_actors)
#define PLAYER (*(Player **)RAM_player)
#define IDLE ((void *)RAM_idle_001b00)    // waiting state on a fixed image
#define SINE ((const int32_t *)DATA_sine) // 256 values
#define FIND_SHEET(n) CALL(const Sheet *(*)(int), ROM_actor_sheet)(n)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define LARGEST_FREE() CALL(int (*)(const void *), ROM_largest_free_tiles)(ACTORS)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define IMAGE_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_image_bounds)(out, a)
#define HIT_BOX(out, a) CALL(void (*)(Rect *, const Actor *), ROM_hit_box)(out, a)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_ACTOR_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define CHANGE_SHEET(a, s) CALL(void (*)(Actor *, const Sheet *), ROM_change_sheet)(a, s)

// (brightness or 0, point, images, number, speed on 65536, bytes, flags)
#define CREATE_FLASH                                                                               \
    CALL(void *(*)(void *, const Point *, const Frame *, int, int, int, int), ROM_create_flash)

#define FLASH_FRAMES ((const Frame *)DATA_flash_frames)
#define TOUCH_ATTACK ((const Attack *)DATA_touch_attack)
#define LEAP_MINIMUM (70 * 256)
#define POSING                                                                                     \
    ((void *)RAM_posing) // plays once animation, eight game images per image (table 0804CCCC)
ALWAYS int absolute(int v) { return v < 0 ? -v : v; }

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

ALWAYS void move_to(Actor *a, const Point *p) {
    a->x = p->x;
    a->y = p->y;
}

// The cartridge makes the scenario control "turn towards" on the stack, executes it once and
// destroys it.
ALWAYS void face_player(Actor *a) {
    FaceCommand look = {TABLE_FaceActorCommand, 0, &PLAYER->actor};
    CALL(void (*)(const FaceCommand *, const Commands *), ROM_tick_face_actor)
    (&look, a ? &a->commands : 0);
}

// Sclat in the center of the actor's image, randomly drawn speed, if there are 1 kB of tiles
// left.
static void flash_on(const Actor *a) {
    if (LARGEST_FREE() < 1024)
        return;
    int speed = RANDOM_BELOW(4096) + 4096;
    Rect box;
    IMAGE_BOUNDS(&box, a);
    Point p = centre(&box);
    ADD_ACTOR(CREATE_FLASH(0, &p, FLASH_FRAMES, 4, speed, 1024, 55));
}

// Smuggling to the player alone by the body of an enemy; true if the player received it.
static int touch_player(Actor *a) {
    Strike m;
    m.hit.source = a;
    m.hit.direction = a->direction;
    m.hit.attack = TOUCH_ATTACK;
    m.sender = a;
    m.hit.scale = 1024;
    m.kind = 0;
    HIT_BOX(&m.area, a);
    return METHOD(int (*)(void *, int, const Strike *), PLAYER, 36)(PLAYER, 1, &m);
}

// True if the actor had the 'from' card.
static int swap_sheet(Actor *a, int from, int to) {
    if (a->sheet != FIND_SHEET(from))
        return 0;
    CHANGE_SHEET(a, FIND_SHEET(to));
    return 1;
}

static int has_sheet(const Actor *a, int n) { return a->sheet == FIND_SHEET(n); }

// 0802C1B0
void freeze_on_random_frame(void *action, Actor *a) {
    (void)action;
    SET_ANIMATION(a, 18);
    a->frame = RANDOM_BELOW(a->animation->count);
    SET_ACTOR_STATE(a, IDLE);
}

void *shared_freeze(void) { return (void *)RAM_freeze_action; }

// 0802C1DC
int tick_random_teleport(void *action, Actor *a) {
    (void)action;
    PASS_CELLS(a, 1);
    for (int tries = 0; tries < 16; tries++) {
        int dx, dy;
        do {
            dx = (RANDOM_BELOW(201) - 100) * 256;
            dy = (RANDOM_BELOW(201) - 100) * 256;
        } while (absolute(dx) < LEAP_MINIMUM && absolute(dy) < LEAP_MINIMUM);
        Point p = {a->x + dx, a->y + dy};
        if (FITS_AT(a, &p)) {
            flash_on(a);
            move_to(a, &p);
            flash_on(a);
            break;
        }
    }
    PASS_CELLS(a, 0);
    return 1;
}

// 0802C33C
void *shared_teleport(void) { return (void *)RAM_teleport_action_003080; }

// 0802C350
void enter_shake(ShakeState *s, Actor *a) {
    s->origin = (Point){a->x, a->y};
    a->timer = 0;
    a->flags = 56;
}

// 0802C36A
void tick_shake_state(ShakeState *s, Actor *a) {
    if (!(++a->timer & 1)) {
        int dx = (RANDOM_BELOW(3) - 1) * 256;
        int dy = (RANDOM_BELOW(3) - 1) * 256;
        a->x = s->origin.x + dx;
        a->y = s->origin.y + dy;
    }
    if (a->timer == 64)
        CHANGE_STATE(a, STATE_STAND);
}

// 0802C3D2
int tick_shake_action(const ShakeAction *k, const Actor *a) {
    if (a->state == k->state)
        return 0;
    flash_on(a);
    return 1;
}

// 0802C446
ShakeAction *create_shake_action(void) {
    ShakeAction *k = ALLOCATE(sizeof *k);
    if (k)
        k->methods = TABLE_ShakeAction;
    return k;
}

// 0802C464
void begin_pose(void *action, Actor *a) {
    (void)action;
    face_player(a);
    SET_ANIMATION(a, 18);
    SET_ACTOR_STATE(a, POSING);
}

void *shared_pose(void) { return (void *)RAM_pose_action; }

// ---------------------------------------------------------------------------
// Blood Cell: drift in a random direction (table 0804B640); the entrance removes the enemy from
// the boxes of the map.

// 0802C69C
DriftAction *create_drift(DriftAction *k) {
    if (!k && !(k = ALLOCATE(sizeof *k)))
        return 0;
    k->methods = TABLE_DriftAction;
    int speed = RANDOM_BELOW(3) + 1;
    int angle = RANDOM_BELOW(256);
    k->step.x = SINE[(angle + 64) & 255] * speed >> 10;
    k->step.y = SINE[angle & 255] * speed >> 10;
    k->done = 0;
    k->back = 0;
    return k;
}

// 0802C6EC
int tick_drift(DriftAction *k, Actor *a) {
    if (k->done || !PLAYER)
        return 1;
    if (k->back) {
        k->back--;
        a->x -= k->step.x;
        a->y -= k->step.y;
        return 0;
    }
    a->x += k->step.x;
    a->y += k->step.y;
    if (touch_player(a))
        k->back = 16;
    return 0;
}

// 0802C77A
DriftAction *create_drift_action(void) { return create_drift(0); }

// 0802CD20
void take_first_sheet(void *action, Actor *a) {
    (void)action;
    if (!a)
        return;
    if (!swap_sheet(a, 176, 175) && !swap_sheet(a, 257, 178))
        swap_sheet(a, 86, 172);
}

void *shared_first_sheet(void) { return (void *)RAM_first_sheet_action; }

// 0802CD84
void take_second_sheet(void *action, Actor *a) {
    (void)action;
    if (!a)
        return;
    if (!swap_sheet(a, 175, 176) && !swap_sheet(a, 178, 257))
        swap_sheet(a, 172, 86);
}

void *shared_second_sheet(void) { return (void *)RAM_second_sheet_action; }

// 0802D3BC
void take_third_sheet(void *action, Actor *a) {
    (void)action;
    if (!a)
        return;
    if (has_sheet(a, 176) || has_sheet(a, 175))
        CHANGE_SHEET(a, FIND_SHEET(177));
    else if (has_sheet(a, 257) || has_sheet(a, 178))
        CHANGE_SHEET(a, FIND_SHEET(256));
    else if (has_sheet(a, 86) || has_sheet(a, 172))
        CHANGE_SHEET(a, FIND_SHEET(85));
    flash_on(a);
}

void *shared_third_sheet(void) { return (void *)RAM_third_sheet_action; }
