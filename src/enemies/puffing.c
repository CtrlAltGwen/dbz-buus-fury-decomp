// Smoke throws from an enemy.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;

typedef struct {
    uintptr_t methods;
    int32_t order;             // +4
    uint8_t flags, pad9[3];    // +8
    uint16_t tile, tile_bytes; // +12
} Drawn;

typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int32_t count;
} Animation; // number of images
typedef struct {
    uint8_t unknown0[8];
    uint8_t width, height;
} Sheet; // +8: ground right-of-way

// Screen of the fighter's choice.
struct Actor {
    Drawn drawn;       // +0
    uint8_t direction; // +16: 0 low, 1 high, 2 left, 3 right
    uint8_t frame;     // +17: 0 low, 1 high, 2 left, 3 right
    uint16_t timer;    // +18
    void *state;       // +20
    uint8_t unknown24[56];
    const Animation *animation; // +80
    uint8_t unknown84[4];
    const Sheet *sheet; // +88
    uint8_t unknown92[16];
    Point screen; // +108
    uint8_t unknown116[260];
    Point shadow; // +376: shadow offset, in pixels
    uint8_t unknown384[12];
    uint8_t context[20]; // +396: context of its commands; +4: actor
    Point place;         // +416: 1/256 of pixel
    uint8_t unknown424[36];
    int32_t vulnerable; // +460
};
_Static_assert(sizeof(Actor) == 464, "Actor");

typedef void (*Void2)(void *, int);
typedef struct {
    uintptr_t methods;
    void *next;
    const Actor *target;
} FaceCommand;
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, slot)                                                                 \
    ((type)(*(uintptr_t *)(object) + *(uintptr_t *)(*(uintptr_t *)(object) + (slot))))

#define PLAYER (*(Actor **)RAM_player)
#define EFFECTS ((void *)(RAM_sound + 0x5c4))
#define SOUNDS ((const uint8_t(*)[12])DATA_sound)
enum { SOUND_MOVE = 39, SOUND_CHOOSE = 40, SOUND_PUFF = 63 };
#define PLAY(sound)                                                                                \
    CALL(void (*)(void *, const void *, int, int), ROM_play_effect)(EFFECTS, SOUNDS[sound], 64, 0)
#define STOP(sound)                                                                                \
    CALL(void (*)(void *, const void *, int, int), ROM_stop_exact_effect)                          \
    (EFFECTS, SOUNDS[sound], 64, 0)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_STATE(a, state) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, state)
#define SPAWN_PUFF(at, from) CALL(void (*)(const Point *, Actor *), ROM_spawn_puff)(at, from)
#define PUFFING ((void *)RAM_puffing_002fa8)
#define PUFF_OFFSETS ((const Point *)DATA_puff_offsets) // where the smoke comes from, in direction
enum { PUFF_ANIMATION = 18, PUFF_FRAMES = 128 };
#define PUFF_ACTION ((void *)RAM_puff_action_002fac)

// ---------------------------------------------------------------------------
// Smoke jet: status 03002FA8 (table 0804C6FC) and action 03002FAC (table 0804AD58) of an enemy.

// 08023EF8
void enter_puffing(void *state, Actor *a) {
    (void)state;
    a->timer = 0;
    a->drawn.flags = 0x38;
    a->frame = 0;
    SET_ANIMATION(a, PUFF_ANIMATION);
}

// 08023F0E
void tick_puffing(void *state, Actor *a) {
    (void)state;
    if (++a->timer >= PUFF_FRAMES) {
        METHOD(Void2, a, 40)(a, 0);
        return;
    }
    if (a->timer < 4) {
        a->frame = 0;
        return;
    }
    a->frame = a->timer >> 2 & 3;
    if (!a->frame)
        a->frame = 2;
    const Point *offset = &PUFF_OFFSETS[a->direction];
    Point at = {(a->place.x >> 8) + offset->x, (a->place.y >> 8) + offset->y};
    SPAWN_PUFF(&at, a);
}

// 08023F8A
void leave_puffing(void) { STOP(SOUND_PUFF); }

// 08023FA8
void start_puffing(void *action, Actor *a) {
    (void)action;
    FaceCommand face = {TABLE_FaceActorCommand, 0, PLAYER};
    CALL(void (*)(FaceCommand *, void *), ROM_tick_face_actor)(&face, a ? a->context : 0);
    SET_ANIMATION(a, PUFF_ANIMATION);
    SET_STATE(a, PUFFING);
    PLAY(SOUND_PUFF);
    face.methods = TABLE_Command; // Mother class, then destruction of the sequel: none here
    if (face.next)
        METHOD(Void2, face.next, 0)(face.next, 1);
}

// ---------------------------------------------------------------------------
// End of action "smoking jet" (table 0804AD58, beginning in 08023FA8).

// 08024012
int puffing_finished(void *action, const Actor *a) {
    (void)action;
    return a->state != PUFFING;
}

// 08024024
void *puffing_action(void) { return PUFF_ACTION; }
