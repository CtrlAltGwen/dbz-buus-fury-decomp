// Fullscreen images.
#include "../addresses.h"
#include <stdint.h>

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

typedef struct {
    uint8_t align, line_height, pad2[2];
    int32_t x, y;   // +4
    uintptr_t font; // +12
    Rect clip;      // +16
    uintptr_t draw; // +32
} Text;

typedef struct {
    Text text;
    uint8_t *pixels;                 // +36
    uint8_t shadow, shade, pad42[2]; // +40
    int32_t width, height, size;     // +44
} Canvas;

typedef struct {
    uintptr_t methods;
    int32_t time, length;
} Timer;

typedef struct {
    uintptr_t methods;
    int32_t time;
    Canvas canvas; // +8: only for the title
} Intro;

#define CALL(type, address) ((type)(address))
#define ALLOC (ROM_allocate_block | 1)
#define REG8(a) (*(volatile uint8_t *)(a))
#define DIVIDE CALL(int (*)(int, int), (ROM_divide | 1)) // (Divisor, dividend)

static void *allocate(unsigned bytes) { return CALL(void *(*)(unsigned), ALLOC)(bytes); }

static int advance_level(int32_t *time) {
    int now = ++time[0];
    return DIVIDE(time[1], now << 8);
}

static void whiten(int level) { CALL(void (*)(int), (ROM_world_to_white | 1))(level); }

// 08017806
int fade_plain_in(Timer *t) {
    CALL(void (*)(int), (ROM_world_from_black | 1))(advance_level(&t->time));
    return t->time >= t->length;
}

// 0801785C
int fade_plain_out(Timer *t) {
    whiten(256 - advance_level(&t->time));
    return t->time >= t->length;
}

// 08017888
int flash_plain(Timer *t) {
    int now = ++t->time, length = t->length;
    if (now > length)
        now = length * 2 - now;
    whiten(DIVIDE(length, now << 8));
    return t->time >= t->length * 2;
}

// 08004E0C
Intro *create_logo(Intro *s) {
    if (!s) {
        s = allocate(8);
        if (!s)
            return s;
    }
    s->methods = TABLE_Logo;
    s->time = 0;
    return s;
}

// 08004EA6
int tick_logo(Intro *s) {
    int t = ++s->time;
    if (t <= 16)
        REG8(IO_BLDALPHA) = t;
    else if (t > 150 && t <= 166)
        REG8(IO_BLDALPHA) = 166 - t;
    return t >= 180;
}
