// Camera movement and state stack.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Display Display;

typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;

// Display card (030019A4); positions in 1/1024 pixel.
struct Display {
    int32_t x; // +0: 1/1024 of pixel
    int32_t y; // +4: 1/1024 of pixel
    uint8_t unknown8[4];
    int32_t angle; // +12: 256 × 1024 per tower
    uint8_t unknown16[8];
    union {
        Rect camera; // +24
        struct {
            int32_t left; // +24: corner of screen, in pixels
            int32_t top;  // +28: corner of the screen, in pixels
        };
    };
    Point origin; // +40: the same corner, with the shaking
    int32_t dx;   // +48: tremor shift
    int32_t dy;   // +52: tremor shift
    uint8_t unknown56[88];
    int32_t flight; // +144: not zero on the world map overflew
    uint8_t unknown148[24];
    const uint32_t *shot_cells; // +172: boxes that the shots pass through
};
_Static_assert(sizeof(Display) == 176, "Display");

// Start of an actor; see docs/tranches/00e000.md.
struct Actor {
    uintptr_t methods; // +0
    uint8_t unknown4[12];
    uint8_t direction; // +16: 0 low, 1 high, 2 left, 3 right
    uint8_t unknown17[399];
    union {
        Point place; // +416: 1/256 of pixel
        struct {
            int32_t x256; // +416
            int32_t y256; // +420
        };
    };
    uint8_t unknown424[40];
    uint8_t side; // +464: camp, copied in the genre of the blows
    uint8_t unknown465[67];
    int32_t script_context[4]; // +532: variables lent to dialogues
    uint8_t unknown548[12];
    uint16_t kept; // +560: saved with state 2; meaning unknown
    uint8_t unknown562[2];
};
_Static_assert(sizeof(Actor) == 564, "Actor");

typedef void (*Void1)(void *);
typedef struct {
    uintptr_t methods;
} Object;
typedef struct Command {
    uintptr_t methods;
    struct Command *next;
} Command;
typedef struct {
    Command *first;
    Actor *owner;
} Commands;

typedef struct {
    int32_t unknown0, unknown4;
    Object *motion;   // +8
    int32_t saved;    // +12
    Object *stack[5]; // +16
} Camera;

typedef struct {
    Command base;
    int32_t unknown8;
    Actor *actor;
} FollowCommand;
typedef struct {
    uintptr_t methods;
    Actor *actor;
    int32_t unknown8;
} FollowMotion; // +8: in flight only

// Command which is also a camera movement: its second table is in +8.
typedef struct {
    Command base;
    Object motion;         // +8
    Point target;          // +12: pixels
    int32_t speed;         // +20: 100ths of pixel per image
    Point velocity, place; // +24, +32: 1/1024 of pixel
    int32_t steps, done;   // +40
} PanCommand;

typedef struct {
    uintptr_t methods;
    const Actor *actor;
} Follow;

typedef struct {
    uintptr_t methods;
    Point step;        // +04
    int32_t remaining; // +0C
} Pan;

typedef struct {
    uintptr_t methods;
    uint8_t strength, period, countdown, pad7;
    int32_t remaining; // +08
    Point offset;      // +0C
} Shake;

#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define DISPLAY ((Display *)RAM_display)
#define CAMERA ((Camera *)RAM_camera)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)

#define PLAN_PATH(from, to, steps, velocity, speed)                                                \
    CALL(void (*)(const Point *, const Point *, int32_t *, Point *, int), ROM_plan_path)           \
    (from, to, steps, velocity, speed)

#define NO_MOTION ((Object *)RAM_no_motion)
#define PAN_TABLE TABLE_PanCommand
#define FN(type, address) ((type)((address) | 1))
#define MOVE_DISPLAY FN(void (*)(Display *, const Point *), ROM_display_move)
#define SHIFT_DISPLAY FN(void (*)(Display *, const Point *), ROM_display_shift)
#define DIVIDE FN(int (*)(int, int), ROM_divide)  // divider, dividend
#define RANDOM FN(int (*)(void), ROM_next_random) // 0 to 65535
#define START_MOTION FN(void (*)(void *, void *), ROM_camera_start)
#define END_MOTION FN(Void1, ROM_camera_stop)
#define PUSH_MOTION FN(Void1, ROM_camera_suspend)
#define POP_MOTION FN(Void1, ROM_camera_resume)

static void set_motion(Camera *c, Object *motion) {
    METHOD(Void1, c->motion, 8)(c->motion);
    c->motion = motion;
    METHOD(Void1, motion, 4)(motion);
}

static int magnitude(int x) { return x < 0 ? -x : x; }
static int shake_axis(const Shake *s) { return ((RANDOM() - 0x8000) * s->strength) >> 19; }

// ---------------------------------------------------------------------------
// Camera movements (03002BD8: +8 current motion, +C number then battery). +C method: one image.

// 080077EC
void camera_follow(const Follow *f) {
    Rect box;
    FN(void (*)(Rect *, const Actor *), ROM_actor_bounds)(&box, f->actor);
    int x = ((box.left + box.right) / 2 - 120) * 1024;
    int y = ((box.top + box.bottom) / 2 - 84) * 1024;
    Point next = {DISPLAY->x + (((x - DISPLAY->x) * 3) >> 6),
                  DISPLAY->y + (((y - DISPLAY->y) * 9) >> 7)};
    MOVE_DISPLAY(DISPLAY, &next);
}

// 08007858
Pan *create_camera_pan(Pan *p, const Point *target, int speed) {
    if (!p && !(p = ALLOCATE(sizeof *p)))
        return 0;
    p->methods = TABLE_CameraPan;
    int dx = target->x * 1024 - DISPLAY->x, dy = target->y * 1024 - DISPLAY->y;
    int ax = magnitude(dx), ay = magnitude(dy);
    p->remaining = (DIVIDE(speed, ax > ay ? ax : ay) >> 10) + 1;
    int steps = p->remaining * 1024;
    int step_x = DIVIDE(steps, dx * 1024);
    p->step.y = DIVIDE(steps, dy * 1024);
    p->step.x = step_x;
    return p;
}

// 08007916.
void camera_tick_pan(Pan *p) {
    Point next = {DISPLAY->x + p->step.x, DISPLAY->y + p->step.y};
    if (DISPLAY->flight) {
        DISPLAY->x = next.x;
        DISPLAY->y = next.y;
        FN(void (*)(Display *), ROM_compute_flight)(DISPLAY);
    } else {
        MOVE_DISPLAY(DISPLAY, &next);
    }
    if (!--p->remaining)
        END_MOTION(CAMERA);
}

// 0800797C
void start_camera_shake(int length, int strength) {
    Shake *s = ALLOCATE(sizeof *s);
    if (s)
        s->methods = TABLE_CameraShake;
    s->remaining = length;
    s->strength = strength;
    s->period = (100 - strength) / 16 + 1;
    s->countdown = 1;
    PUSH_MOTION(CAMERA);
    START_MOTION(CAMERA, s);
}

// 080079BC
void camera_tick_shake(Shake *s) {
    if (!--s->remaining) {
        Point still = {0, 0};
        SHIFT_DISPLAY(DISPLAY, &still);
        POP_MOTION(CAMERA);
        return;
    }
    if (!--s->countdown) {
        s->countdown = s->period;
        s->offset.x = shake_axis(s);
        s->offset.y = shake_axis(s);
    }
    SHIFT_DISPLAY(DISPLAY, &s->offset);
}

// 08021068.
Camera *create_camera(Camera *c) {
    if (!c && !(c = ALLOCATE(sizeof *c)))
        return 0;
    c->unknown0 = 0;
    c->saved = 0;
    c->motion = NO_MOTION;
    return c;
}

// 08021084.
int camera_moving(const Camera *c) { return c->motion != NO_MOTION; }

// 08021094.
void camera_start(Camera *c, Object *motion) { set_motion(c, motion); }

// 080210B6.
void camera_stop(Camera *c) { set_motion(c, NO_MOTION); }

// 080210D6
void camera_suspend(Camera *c) {
    c->stack[c->saved++] = c->motion;
    c->motion = NO_MOTION;
}

// 080210F2
void camera_resume(Camera *c) {
    METHOD(Void1, c->motion, 8)(c->motion);
    c->motion = c->stack[--c->saved];
}

// 0802111C
void command_follow(const FollowCommand *k, Commands *list) {
    (void)list;
    Actor *actor = k->actor;
    FollowMotion *f;
    if (DISPLAY->flight) {
        f = ALLOCATE(12);
        if (f) {
            f->methods = TABLE_FlightFollow;
            f->actor = actor;
            f->unknown8 = -1;
        }
    } else {
        f = ALLOCATE(8);
        if (f) {
            f->methods = TABLE_FollowMotion;
            f->actor = actor;
        }
    }
    camera_start(CAMERA, (Object *)f);
}

// 08021174.
PanCommand *create_pan(PanCommand *k, const Point *target, int speed) {
    if (!k && !(k = ALLOCATE(sizeof *k)))
        return 0;
    k->base.next = 0;
    k->base.methods = PAN_TABLE;
    k->motion.methods = PAN_TABLE + 0x2C;
    k->target = *target;
    k->speed = speed;
    k->done = 0;
    return k;
}

// 080211A8
void start_pan(PanCommand *k) {
    Point from = {DISPLAY->camera.left, DISPLAY->camera.top}, velocity;
    k->place = (Point){from.x << 10, from.y << 10};
    PLAN_PATH(&from, &k->target, &k->steps, &velocity, k->speed);
    k->velocity = (Point){velocity.x << 2, velocity.y << 2};
    camera_start(CAMERA, &k->motion);
}

// 080211FA
void tick_pan(PanCommand *k) {
    k->place.x += k->velocity.x;
    k->place.y += k->velocity.y;
    if (--k->steps == 0) {
        k->done = 1;
        camera_stop(CAMERA);
        k->place = (Point){k->target.x << 10, k->target.y << 10};
    }
    if (DISPLAY->flight) {
        DISPLAY->x = k->place.x;
        DISPLAY->y = k->place.y;
        CALL(Void1, ROM_compute_flight)(DISPLAY);
    } else {
        CALL(void (*)(Display *, const Point *), ROM_display_move)(DISPLAY, &k->place);
    }
}

// 08021270
void command_stop_camera(void) { camera_stop(CAMERA); }
