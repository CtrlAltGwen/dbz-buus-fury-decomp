// Flight view: projection and camera.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Display Display;

typedef struct {
    int32_t x, y, z;
} Point3;
typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int32_t left, top, right, bottom;
} Rect;

// Map display; the first five fields are the flight view.
struct Display {
    union {
        Point3 eye; // +0
        struct {
            Point eye_point; // +0: in 1/1024 of pixel
            int32_t height;  // +8: 1/1024 of pixel
        };
        struct {
            int32_t x; // +0: 1/1024 of pixel
            int32_t y; // +4: 1/1024 of pixel
        };
    };
    int32_t angle;    // +12: 1/1024 of 256th tower
    int32_t pitch;    // +16: 1/1024 of 256th tower
    int32_t farthest; // +20: depth beyond which nothing is shown
    Rect camera;      // +24: visible part of the map, in pixels
    Point corner;     // +40: the same corner, with the shaking
    uint8_t unknown48[20];
    int32_t matrix[6];   // +68: plane; 0 to 3 rotation, 4 and 5 translation
    int32_t matrix3[12]; // +92: space
    uint8_t unknown140[4];
    int32_t flying; // +144
    uint8_t unknown148[20];
    union {
        const uint32_t *cells[3]; // +168: free cells; second for shooting
        struct {
            uint8_t skip168_25[4];
            const uint32_t *shot_cells; // +172: free boxes for shooting
        };
    };
};
_Static_assert(sizeof(Display) == 180, "Display");

typedef void (*Void1)(void *);
typedef struct {
    uintptr_t methods;
    void *next;
    int32_t x, y, height;
} EyeCommand; // +8, in pixels
typedef struct {
    uintptr_t methods;
    void *next;
    int32_t value;
} NumberCommand; // +8
typedef struct {
    int32_t count;
} Animation;

typedef struct {
    uint8_t unknown0[84];
    const Animation *animations[20]; // +54
} Sheet;

typedef struct {
    void *first;
    Actor *actor;
} Commands; // command sequence and its actor

struct Actor {
    uintptr_t methods;         // +000
    int32_t depth;             // +004
    uint8_t flags, pad9[3];    // +008
    uint16_t tile, tile_bytes; // +00C
    uint8_t direction, frame;  // +010
    uint16_t timer;            // +012: images passed in the state
    void *state, *motion;      // +014
    uint8_t unknown1c[0x34];
    const Animation *animation; // +050
    uint8_t unknown54[4];
    const Sheet *sheet; // +058
    uint8_t unknown5c[0x118];
    int16_t offset_x, offset_y; // +174: image shift
    uint8_t unknown178[0x14];
    Commands commands; // +18C
    uint8_t unknown194[12];
    Point place;             // +1A0: in 1/256 of pixel
    int32_t height, heading; // +1A8: flight view; heading: one turn = 256 × 1024
    uint8_t unknown1b0[0x1C];
    int32_t vulnerable; // +1CC
    uint8_t unknown1d0[0x38];
    Point home; // +208: where the enemy was before disappearing
    uint8_t unknown210[4];
    int32_t variables[1]; // +214: context for its programmes
};

typedef struct {
    uintptr_t methods;  // 0804E324
    const Actor *actor; // +4
    int32_t height;     // +8: height for which inclination is calculated
} FlightFollow;

typedef struct {
    int32_t w, x, y, z;
} Quaternion; // 32768 = 1
typedef struct {
    int32_t cells[6];
} Matrix;
typedef struct {
    int32_t cells[12];
} Matrix3;
#define CALL(type, address) ((type)((address) | 1))
#define DISPLAY ((Display *)RAM_display)
#define CAMERA ((void *)RAM_camera)
#define STOP_CAMERA() CALL(Void1, ROM_camera_stop)(CAMERA)
#define COMPUTE_FLIGHT() CALL(void (*)(Display *), ROM_compute_flight)(DISPLAY)

// Floating Virgulate of the cartridge.
#define TO_FLOAT(n) CALL(float (*)(int), ROM_int_to_float)(n)

#define TIMES(a, b) CALL(float (*)(float, float), ROM_float_multiply)(a, b)
#define TO_DOUBLE(x) CALL(double (*)(float), ROM_float_to_double)(x)
#define ARC_SINE(x) CALL(double (*)(double), ROM_arc_sine)(x)
#define TO_SINGLE(x) CALL(float (*)(double), ROM_double_to_float)(x)
#define TO_INT(x) CALL(int (*)(float), ROM_float_to_int)(x)
#define ALWAYS static inline __attribute__((always_inline))
#define SINE ((const int32_t *)DATA_sine) // 256 values out of 65536
#define COSECANT ((const int32_t *)DATA_cosecant)
#define MATRIX_IDENTITY(m) CALL(void (*)(int32_t *), ROM_matrix_identity)(m)
#define MATRIX_ROTATION(m, angle)                                                                  \
    CALL(void (*)(int32_t *, const int32_t *), ROM_matrix_turn_fine)(m, angle)
#define MATRIX_MULTIPLY(out, a, b)                                                                 \
    CALL(void (*)(int32_t *, const int32_t *, const int32_t *), ROM_matrix_multiply)(out, a, b)
#define MATRIX3_IDENTITY(m) CALL(void (*)(int32_t *), ROM_set_matrix3_identity)(m)
#define MATRIX3_MULTIPLY(out, a, b)                                                                \
    CALL(void (*)(int32_t *, const int32_t *, const int32_t *), ROM_multiply_matrices)(out, a, b)
#define TRANSFORM(out, p, m)                                                                       \
    CALL(void (*)(Point3 *, const Point3 *, const int32_t *), ROM_transform_point)(out, p, m)

#define QUATERNION_MULTIPLY(out, a, b)                                                             \
    CALL(void (*)(Quaternion *, const Quaternion *, const Quaternion *), ROM_multiply_quaternions) \
    (out, a, b)

#define FLOAT_TO_INT(bits) CALL(int (*)(uint32_t), ROM_float_to_int)(bits)
#define INCLUDE_POINT(box, p) CALL(void (*)(Rect *, const Point *), ROM_rect_include)(box, p)
#define QUARTER 64
#define ANGLE_BITS 10

// Sine interpolated between two table values; one round = 256 × 1024.
ALWAYS int sine_at(int step, int fraction) {
    return (SINE[step & 255] * (1024 - fraction) + SINE[(step + 1) & 255] * fraction) >> 16;
}

ALWAYS int sine_of(int angle) { return sine_at(angle >> 10, angle & 1023); }
ALWAYS int cosine_of(int angle) { return sine_at((angle >> 10) + 64, angle & 1023); }

// BIOS Division.
ALWAYS int bios_divide(int value, int by) {
    register int r0 __asm__("r0") = value;
    register int r1 __asm__("r1") = by;
    __asm__ volatile("svc 6" : "+r"(r0), "+r"(r1) : : "r3", "cc", "memory");
    return r0;
}

// Value of a 256-step table, between two steps; fraction "bits" in the angle.
ALWAYS int interpolate(const int32_t *table, int at, int turn, int bits) {
    int i = (at >> bits) + turn, part = at & ((1 << bits) - 1);
    return (int)((uint32_t)table[i & 255] * ((1 << bits) - part) +
                 (uint32_t)table[(i + 1) & 255] * part) >>
           16;
}

// Half-angle of a quaternion, in 1/32768. The cosine of 0 overflows and becomes -32768: same
// rotation to the near sign.
ALWAYS void half_turn(int angle, int32_t *cosine, int32_t *sine) {
    int half = (angle << 5) / 2;
    *cosine = interpolate(SINE, half, QUARTER, 15);
    *sine = interpolate(SINE, half, 0, 15);
}

ALWAYS int twice_product(int a, int b) { return a * 2 * b >> 15; }

// Rotation of a quaternion, in 1/1024, without translation.
ALWAYS void quaternion_matrix(int32_t *m, const Quaternion *q) {
    int wx = twice_product(q->x, q->w), wy = twice_product(q->y, q->w),
        wz = twice_product(q->z, q->w);
    int xx = twice_product(q->x, q->x), xy = twice_product(q->y, q->x),
        xz = twice_product(q->z, q->x);
    int yy = twice_product(q->y, q->y), yz = twice_product(q->z, q->y),
        zz = twice_product(q->z, q->z);
    m[0] = (32768 - (yy + zz)) >> 5;
    m[1] = (xy - wz) >> 5;
    m[2] = (xz + wy) >> 5;
    m[3] = (xy + wz) >> 5;
    m[4] = (32768 - (xx + zz)) >> 5;
    m[5] = (yz - wx) >> 5;
    m[6] = (xz - wy) >> 5;
    m[7] = (yz + wx) >> 5;
    m[8] = (32768 - (xx + yy)) >> 5;
    m[9] = m[10] = m[11] = 0;
}

// Plan matrix: translation of the eye at the beginning, then heading.
ALWAYS void compute_plane_matrix(Display *d) {
    Matrix rotation, product;
    MATRIX_ROTATION(rotation.cells, &d->angle);
    MATRIX_IDENTITY(d->matrix);
    d->matrix[4] -= d->eye.x;
    d->matrix[5] -= d->eye.y;
    MATRIX_MULTIPLY(product.cells, d->matrix, rotation.cells);
    *(Matrix *)d->matrix = product;
}

// Space matrix: eye, cape, quarter tower (the ground becomes the horizon), tilt; width doubled
// and height of image rendered independent of depth.
ALWAYS void compute_space_matrix(Display *d) {
    int32_t *m = d->matrix3;
    MATRIX3_IDENTITY(m);
    m[9] -= d->eye.x;
    m[10] -= d->eye.y;
    m[11] -= d->eye.z;
    Quaternion heading, quarter, tilt, both, all;
    heading.x = heading.y = 0;
    quarter.y = quarter.z = 0;
    tilt.y = tilt.z = 0;
    half_turn(d->angle, &heading.w, &heading.z);
    quarter.w = quarter.x = FLOAT_TO_INT(0x46B504F7); // 32768 / root of 2
    half_turn(d->pitch, &tilt.w, &tilt.x);
    QUATERNION_MULTIPLY(&both, &heading, &quarter);
    QUATERNION_MULTIPLY(&all, &both, &tilt);
    Matrix3 rotation, product;
    quaternion_matrix(rotation.cells, &all);
    MATRIX3_MULTIPLY(product.cells, m, rotation.cells);
    *(Matrix3 *)m = product;
    m[0] *= 2;
    m[3] *= 2;
    m[9] *= 2;
    m[6] = 0;
    m[7] = 1024;
    m[8] = 0;
}

ALWAYS void include(Rect *box, int x, int y) {
    Point p = {x, y};
    INCLUDE_POINT(box, &p);
}

// Rectangle of the map where the objects are to be shown: the point looked at at the bottom of
// the screen, 224 pixels in front, 112 on each side, and 224 pixels in 20 steps on either side of
// the heading.
ALWAYS void compute_flight_view(Display *d) {
    enum { AHEAD = 224, BESIDE = 112, SPREAD = 20 };
    const int32_t *m = d->matrix;
    d->farthest = d->eye.z * interpolate(COSECANT, d->pitch - 0x2F80, 0, ANGLE_BITS) >> 10;
    int low = d->pitch + 0x7EF9, cosecant = interpolate(COSECANT, low, 0, ANGLE_BITS);
    int distance =
        ((d->eye.z * interpolate(SINE, low, QUARTER, ANGLE_BITS) >> 10) * cosecant >> 10) - 1024;
    int x = (d->eye.x - (distance * m[1] >> 10)) >> 10,
        y = (d->eye.y - (distance * m[3] >> 10)) >> 10;
    Rect *box = &d->camera;
    *box = (Rect){x, y, x, y};
    include(box, x - (m[1] * AHEAD >> 10), y - (m[3] * AHEAD >> 10));
    include(box, x - (m[0] * BESIDE >> 10), y - (m[2] * BESIDE >> 10));
    include(box, x + (m[0] * BESIDE >> 10), y + (m[2] * BESIDE >> 10));
    int heading = d->angle >> 10;
    for (int side = -SPREAD; side <= SPREAD; side += 2 * SPREAD) {
        int step = heading + side;
        include(box, x + (SINE[step & 255] * AHEAD >> 16),
                y - (SINE[(step + QUARTER) & 255] * AHEAD >> 16));
    }
    box->right++;
    box->bottom++;
}

// 0802ED98
void compute_flight(Display *d) {
    compute_plane_matrix(d);
    compute_space_matrix(d);
    compute_flight_view(d);
}

// 0802F1C6
void project(const Display *d, const Point3 *p, int32_t *visible, Point *screen, int32_t *depth) {
    *visible = 0;
    Point3 v;
    TRANSFORM(&v, p, d->matrix3);
    if (v.z <= 0 || v.z > d->farthest)
        return;
    *visible = 1;
    *depth = v.z;
    screen->x = bios_divide(v.x * 120, v.z) + 120;
    screen->y = bios_divide(v.y * -80, v.z) + 80;
}

// 08034124
void tick_flight_follow(FlightFollow *f) {
    Display *d = DISPLAY;
    d->angle = f->actor->heading;
    if (f->height != f->actor->height) {
        f->height = f->actor->height;
        int64_t h = f->actor->height;
        d->pitch = (h * h / 3511 + h * 218 + 0x010F3333) >> 10;
    }
    int up = sine_of(d->pitch), flat = cosine_of(d->pitch);
    const Actor *a = f->actor;
    int x = a->place.x * 4 - (flat * sine_of(a->heading) * 30 >> 10);
    int y = a->place.y * 4 + (flat * cosine_of(a->heading) * 30 >> 10);
    d->height = a->height + up * 30;
    d->eye_point = (Point){x, y};
    COMPUTE_FLIGHT();
}

// ---------------------------------------------------------------------------
// Scenario controls that place the eye of the view in flight (method +4; tables 0804C7EC,
// 0804E0D4

// 08036D84
void command_eye_height(const NumberCommand *c) {
    STOP_CAMERA();
    DISPLAY->height = c->value << 10;
    float angle = TO_SINGLE(ARC_SINE(TO_DOUBLE(TIMES(TO_FLOAT(c->value), 0x1.6fcec4p-8f))));
    DISPLAY->pitch = TO_INT(TIMES(TIMES(angle, 0x1.45f3b6p5f), 1024.0f)) + (17 << 10); // 256 / 2π
    COMPUTE_FLIGHT();
}

// 08036DD6
void command_eye_heading(const NumberCommand *c) {
    STOP_CAMERA();
    DISPLAY->angle = c->value << 10;
    COMPUTE_FLIGHT();
}

// 08036DF2
void command_eye_place(const EyeCommand *c) {
    STOP_CAMERA();
    if (DISPLAY->flying) {
        DISPLAY->x = c->x << 10;
        DISPLAY->y = c->y << 10;
        COMPUTE_FLIGHT();
    } else {
        CALL(void (*)(Display *, const Point *), ROM_map_clamp)(DISPLAY, (const Point *)&c->x);
    }
}

// 08036E2A
void command_eye(const EyeCommand *c) {
    STOP_CAMERA();
    DISPLAY->x = c->x << 10;
    DISPLAY->y = c->y << 10;
    DISPLAY->height = c->height << 10;
    COMPUTE_FLIGHT();
}
