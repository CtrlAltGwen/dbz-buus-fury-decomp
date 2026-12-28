// Matrix, square roots and quaternions.
#include "../addresses.h"
#include <stdint.h>

typedef struct {
    int32_t x, y;
} Point;

typedef struct {
    const uint16_t
        *glyphs;        // glyphs[letter]: place of its width, followed by its columns; 0 if absent
    int32_t wide_width; // +4: common width of letters from 256
    const uint16_t *wide_columns; // +8: their columns, after
} Font;

typedef struct {
    int32_t a, b, c, d, x, y;
} Matrix;
typedef struct {
    int32_t w, x, y, z;
} Quaternion; // 32768 = 1
typedef struct {
    int32_t cells[12];
} Matrix3;
#define SINE ((const int32_t *)DATA_sine) // 256 angles, 16 bits

// Two records returned: the rest in r0, the quotient in r1.
#define DIVISION(value, by)                                                                        \
    ((uint64_t)(uint32_t)((value) / (by)) << 32 | (uint32_t)((value) % (by)))

#define ALWAYS static inline __attribute__((always_inline))
#define ONE 1024

static inline void set_rotation(Matrix *m, int cosine, int sine) {
    m->a = m->d = cosine;
    m->b = -sine;
    m->c = sine;
    m->x = m->y = 0;
}

// a × b - c × d, rounded.
ALWAYS int32_t minor(int32_t a, int32_t b, int32_t c, int32_t d) {
    return ((int64_t)a * b - (int64_t)c * d + 512) >> 10;
}

// 0803FAF6
unsigned square_root(uint32_t n) {
    uint32_t twice = 0;
    for (int i = 15; i >= 0; i--) {
        uint32_t square = ((1u << i) + twice) << i;
        if (square > n)
            continue;
        n -= square;
        twice |= 2u << i;
    }
    return twice >> 1;
}

// 0803FB1E
uint32_t square_root_64(uint64_t n) {
    uint32_t twice = 0;
    for (int i = 31; i >= 0; i--) {
        uint64_t square = (uint64_t)((1u << i) + twice) << i;
        if (square > n)
            continue;
        n -= square;
        twice |= 2u << i;
    }
    return twice >> 1;
}

// 0803FCCA
void matrix_turn(Matrix *m, int angle) {
    set_rotation(m, SINE[(angle + 64) & 255] >> 6, SINE[angle & 255] >> 6);
}

// 0803FCF4
void matrix_turn_fine(Matrix *m, const int32_t *angle) {
    int step = *angle >> 10, after = *angle & 1023, before = 1024 - after;
    int sine = SINE[step & 255] * before + SINE[(step + 1) & 255] * after;
    int cosine = SINE[(step + 64) & 255] * before + SINE[(step + 65) & 255] * after;
    set_rotation(m, cosine >> 16, sine >> 16);
}

// 0803FD4A
void matrix_move(Matrix *m, const Point *by) {
    m->x += by->x << 10;
    m->y += by->y << 10;
}

// 0803FD60
void matrix_move_back(Matrix *m, const Point *by) {
    m->x -= by->x << 10;
    m->y -= by->y << 10;
}

// 0803FE9A
void matrix_scale(Matrix *m, const int32_t *scale) {
    int by = *scale;
    m->a = m->a * by >> 10;
    m->b = m->b * by >> 10;
    by = *scale;
    m->c = m->c * by >> 10;
    m->d = m->d * by >> 10;
    by = *scale;
    m->x = m->x * by >> 10;
    m->y = m->y * by >> 10;
}

int text_width(const Font *f, const uint16_t *text) {
    int width = 0;
    for (; *text; text++)
        width += (*text < 255 ? f->glyphs[f->glyphs[*text]] : f->wide_width) + 1;
    return width;
}

// 0804035C
void set_matrix3_identity(Matrix3 *m) {
    for (int i = 0; i < 12; ++i)
        m->cells[i] = 0;
    m->cells[0] = m->cells[4] = m->cells[8] = ONE;
}

// 08040382
void scale_matrix3(Matrix3 *m, const int32_t *scale) {
    for (int i = 0; i < 12; ++i)
        m->cells[i] = m->cells[i] * *scale >> 10;
}

// 080403EC
void invert_matrix3(Matrix3 *out, const Matrix3 *from) {
    const int32_t *m = from->cells;
    Matrix3 r;
    int32_t *c = r.cells;
    c[0] = minor(m[4], m[8], m[5], m[7]);
    c[3] = minor(m[5], m[6], m[3], m[8]);
    c[6] = minor(m[3], m[7], m[4], m[6]);
    c[1] = minor(m[2], m[7], m[1], m[8]);
    c[4] = minor(m[0], m[8], m[2], m[6]);
    c[7] = minor(m[1], m[6], m[0], m[7]);
    c[2] = minor(m[1], m[5], m[2], m[4]);
    c[5] = minor(m[2], m[3], m[0], m[5]);
    c[8] = minor(m[0], m[4], m[1], m[3]);

    int64_t determinant = (int64_t)c[0] * m[0] + (int64_t)c[1] * m[3] + (int64_t)c[2] * m[6];
    int64_t inverse = (1LL << 50) / determinant;
    for (int i = 0; i < 9; ++i)
        c[i] = (inverse * c[i] + (1 << 29)) >> 30;
    for (int i = 0; i < 3; ++i)
        c[9 + i] = -(
            ((int64_t)c[i] * m[9] + (int64_t)c[3 + i] * m[10] + (int64_t)c[6 + i] * m[11] + 512) >>
            10);
    *out = r;
}

// 08052F08
void multiply_quaternions(Quaternion *out, const Quaternion *a, const Quaternion *b) {
    enum { HALF = 1 << 14 };
    *out = (Quaternion){
        (a->w * b->w - a->x * b->x - a->y * b->y - a->z * b->z + HALF) >> 15,
        (a->w * b->x + a->x * b->w + a->y * b->z - a->z * b->y + HALF) >> 15,
        (a->w * b->y + a->y * b->w + a->z * b->x - a->x * b->z + HALF) >> 15,
        (a->w * b->z + a->z * b->w + a->x * b->y - a->y * b->x + HALF) >> 15,
    };
}

// Divisions by a constant, which the original makes in ARM by a multiplication of 64 bits.
// Attention to order: the rest is
// in r0 and the quotient in r1, in contrast to the general division (08046E58). The signed
// remainder takes the sign of the value.

// 08053010
uint64_t divide_by_10(int32_t value) { return DIVISION(value, 10); }

// 08053034
uint64_t divide_by_100(int32_t value) { return DIVISION(value, 100); }

// 08053058
uint64_t divide_by_1000(int32_t value) { return DIVISION(value, 1000); }

// 08053080
uint64_t divide_by_12(int32_t value) { return DIVISION(value, 12); }

// 080530A4
uint64_t divide_by_3(int32_t value) { return DIVISION(value, 3); }

// 080530C8
uint64_t divide_by_3600(int32_t value) { return DIVISION(value, 3600); }

// 080530F4
uint64_t divide_by_60(int32_t value) { return DIVISION(value, 60); }

// 0805311C
uint64_t divide_by_10_unsigned(uint32_t value) { return DIVISION(value, 10u); }

// 0805313C
uint64_t divide_by_60_unsigned(uint32_t value) { return DIVISION(value, 60u); }

// 0805315C
uint64_t divide_by_6000_unsigned(uint32_t value) { return DIVISION(value, 6000u); }

// 08053180
// control (0803FC4E).
uint64_t divide_by_65521_unsigned(uint32_t value) { return DIVISION(value, 65521u); }
