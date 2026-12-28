// Script reading: context and registers.
#include "../addresses.h"
#include <stdint.h>

typedef struct {
    int32_t status, values[16], loops, counters[4];
} Value;

// The following entries transform the top or consume arguments. Use the Thumb entry points of the
// ROM for engine services.
typedef uint32_t Word;

typedef Word (*Fn1)(Word);
typedef Word (*Fn2)(Word, Word);
typedef Word (*Fn3)(Word, Word, Word);
#define CONTEXT (*(const int32_t **)RAM_context)
#define GLOBALS ((const uint8_t *const *)DATA_globals)
#define GLOBAL(i) ((Word)GLOBALS[i])
#define ALLOC(n) ((Word * (*)(Word))(ROM_allocate_block | 1))(n)
#define RUN(scene) ((void (*)(Word))(ROM_run_modal_scene | 1))((Word)(scene))

static inline void push(Value *v, int32_t x) { v->values[v->status++] = x; }

static inline int32_t pop(Value *v) { return v->values[--v->status]; }
static inline int32_t *top(Value *v) { return &v->values[v->status - 1]; }
static inline Word find_actor(int id) { return ((Fn1)(ROM_find_script_actor | 1))(id); }

static void pan(int x, int y, int duration) {
    int point[] = {x, y};
    RUN(((Fn3)(ROM_create_pan_wait | 1))(0, (Word)point, duration));
}

static void fade_out(int duration) { RUN(((Fn2)(ROM_new_palette_fade | 1))(0, duration)); }

void get_context0(Value *v) { push(v, CONTEXT[0]); }

void get_context1(Value *v) { push(v, CONTEXT[1]); }

void get_context2(Value *v) { push(v, CONTEXT[2]); }

void get_context3(Value *v) { push(v, CONTEXT[3]); }

void script_random(Value *v) { *top(v) = ((Fn1)(ROM_random_below | 1))(*top(v)); }

void script_chance(Value *v) {
    // The product overflows 32 bits before the arithmetic shift.
    int32_t scaled = (int32_t)((Word)*top(v) * 0x28f5d);
    *top(v) = ((Fn1)(ROM_random_test | 1))(scaled >> 8);
}

void script_pan(Value *v) {
    int duration = pop(v);
    int y = pop(v);
    pan(pop(v), y, duration);
}

void script_pan_actor(Value *v) {
    int duration = pop(v);
    int box[4];
    ((Fn2)(ROM_actor_bounds | 1))((Word)box, find_actor(pop(v)));
    pan(((box[0] + box[2]) >> 1) - 120, ((box[1] + box[3]) >> 1) - 80, duration);
}

void script_fade_out(Value *v) { fade_out(pop(v)); }

void script_scene_25474(Value *v) {
    int arg = pop(v);
    Word *scene = ALLOC(0x40c);
    if (scene) {
        ((Fn1)(ROM_init_palette_fade | 1))((Word)scene);
        scene[0] = TABLE_FadeToWhite;
        scene[0x404 / 4] = 0;
        scene[0x408 / 4] = arg;
    }
    RUN(scene);
}

void script_layer_control(Value *v) {
    int control = pop(v);
    ((Fn3)(ROM_unequip | 1))(GLOBAL(5), pop(v), control);
}
