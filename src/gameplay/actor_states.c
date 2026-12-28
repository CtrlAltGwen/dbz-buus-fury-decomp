// Simple states of actors: animation played once, looped, waiting.
#include "../addresses.h"
#include <stdint.h>

typedef struct Effect Effect;

typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;

typedef struct {
    uint8_t unknown0[0x18];
    Rect camera;  // +18: visible part, in pixels
    Point origin; // +28: corner of the screen, including a shake
    uint8_t unknown30[0x60];
    int32_t perspective; // +90: not zero on the map of the world
    uint8_t unknown94[0x14];
    uint32_t *walls, *unknownAC, *occupied; // +A8: grids of squares, bit raised = free
} Map;

typedef void (*Void1)(void *);
typedef void (*Void2)(void *, void *);
typedef struct {
    int32_t count;
} Animation;
typedef struct {
    uintptr_t methods;
} State;

typedef struct {
    uintptr_t methods;
    int32_t bottom;            // +004
    uint8_t flags, pad9[3];    // +008: bits 4 and 5 = priority
    uint16_t tile, tile_bytes; // +00C
    uint8_t direction, frame;  // +010
    uint16_t timer;            // +012: images passed in the state
    State *state, *motion;     // +014
    uint8_t unknown1C[0x1C];
    const uint8_t *remap; // +038: color conversion requested
    uint8_t unknown3C[0x14];
    const Animation *animation; // +050
    uint8_t unknown54[0x138];
    Effect *effect; // +18C
    uint8_t unknown190[12];
    uint8_t width, height, center_x, center_y; // +19C: ground right-of-way
    Point position;                            // +1A0: in 1/256 of pixel
} Actor;

typedef struct {
    uintptr_t methods;
    uint8_t shift; // +4: an animation image lasts 2 power shift images
} TimedState;

// Passenger movement: the actor flashes between three color conversions.
typedef struct {
    uintptr_t methods;
    uint8_t left; // +4: images remaining, 12 at most
} BlinkMotion;

#define SEPARATE __attribute__((no_icf)) // keeps his own address despite an identical body
#define INLINE static inline __attribute__((always_inline))
#define METHOD(object, offset)                                                                     \
    (*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset)))
#define INVOKE(object, offset) ((Void1)METHOD(object, offset))(object)
#define INVOKE_FOR(object, offset, other) ((Void2)METHOD(object, offset))(object, other)
#define MAP ((Map *)RAM_display)
#define SOUND RAM_sound
#define RELEASE ((Void1)(ROM_free_block | 1))
#define can_stand ((int (*)(const Map *, const Point *, const uint8_t *))(ROM_can_stand | 1))
#define random_below ((int (*)(int))(ROM_random_below | 1))
#define play_effect ((void (*)(uintptr_t, uintptr_t, int, int))(ROM_play_effect | 1))
#define IDLE ((State *)RAM_idle_001b00)
#define BLINK_COLOURS ((const uint8_t *const *)DATA_blink_colours)
#define STEPS_BACK                                                                                 \
    ((const Point *)DATA_steps_back)   // three quarters of pixel, opposite to each direction
#define ENTRY_SOUNDS DATA_entry_sounds // sounds 50 and 51, 12 bytes each
#define set_actor_state ((void (*)(Actor *, State *))(ROM_set_actor_state | 1))
#define reset_motion ((void (*)(Actor *))(ROM_reset_motion | 1))
#define rest_actor ((void (*)(Actor *))(ROM_rest_actor | 1))
#define remap_actor ((void (*)(Actor *, const uint8_t *))(ROM_remap_actor | 1))
#define CHANGE_STATE(a, n) ((void (*)(Actor *, int))METHOD(a, 40))(a, n)

INLINE void enter_state(Actor *a, int flags) {
    a->timer = 0;
    a->flags = flags;
    a->frame = 0;
}

// 0800DE28
void tick_blink(BlinkMotion *m, Actor *a) {
    if (!--m->left) {
        reset_motion(a);
        return;
    }
    const uint8_t *colours = BLINK_COLOURS[m->left >> 2];
    if (a->remap != colours)
        remap_actor(a, colours);
}

// 0800DE54
void leave_blink(BlinkMotion *m) { RELEASE(m); }

// 0800DE60
void enter_plain_state(State *s, Actor *a) {
    (void)s;
    enter_state(a, 0x38);
}

// 0800DE6C
void tick_once(TimedState *s, Actor *a) {
    int frame = ++a->timer >> s->shift;
    if (a->animation->count <= frame)
        INVOKE_FOR(s, 36, a);
    else
        a->frame = frame;
}

// 0800DE94
SEPARATE void end_state_de94(State *s, Actor *a) {
    (void)s;
    CHANGE_STATE(a, 0);
}

// 0800DEA6
void rest_from_state(State *s, Actor *a) {
    (void)s;
    rest_actor(a);
}

// 0800DEB0
void tick_loop(TimedState *s, Actor *a) {
    int frame = ++a->timer >> s->shift;
    if (a->animation->count <= frame) {
        a->timer = 0;
        frame = 0;
    }
    a->frame = frame;
}

// 0800DED0
void end_state_ded0(State *s, Actor *a) {
    (void)s;
    set_actor_state(a, IDLE);
}

// 0800DEDC
void enter_front_state(State *s, Actor *a) {
    (void)s;
    enter_state(a, 0x24);
}

// 0800DEE8
void enter_with_sound(State *s, Actor *a) {
    (void)s;
    enter_state(a, 0x38);
    play_effect(SOUND + 0x5C4, ENTRY_SOUNDS + 12 * random_below(2), 64, 0);
}

// 0800DF1C
void step_back(State *s, Actor *a) {
    (void)s;
    const Point *step = &STEPS_BACK[a->direction];
    Point next = {a->position.x - step->x, a->position.y - step->y};
    INVOKE(a, 60); // leaves his cells
    Point pixel = {next.x >> 8, next.y >> 8};
    if (can_stand(MAP, &pixel, &a->width))
        a->position = next;
    INVOKE(a, 64); // take them back
}

// 0800DF8A
void tick_slow_loop(State *s, Actor *a) {
    (void)s;
    int frame = ++a->timer >> 5;
    if (frame >= a->animation->count) {
        a->timer = 64;
        frame = 2;
    }
    a->frame = frame;
}

// 0800DFAC
SEPARATE void end_state_dfac(State *s, Actor *a) {
    (void)s;
    CHANGE_STATE(a, 0);
}

// 0800DFBE
void enter_waiting(State *s, Actor *a) {
    (void)s;
    a->timer = random_below(255);
    a->flags = 0x38;
    a->frame = 0;
}

// 0800DFD4
void tick_waiting(State *s, Actor *a) {
    (void)s;
    unsigned time = ++a->timer;
    int count = a->animation->count;
    if (count == 2) {
        a->frame = (uint8_t)time > 240;
        return;
    }
    uint8_t frame = time >> 3;
    a->frame = frame;
    if (frame >= count) {
        a->frame = 0;
        a->timer = 0;
    }
}
