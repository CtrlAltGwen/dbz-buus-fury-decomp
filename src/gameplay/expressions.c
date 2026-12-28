// Script expressions: evaluation and operators.
#include "../addresses.h"
#include <stdint.h>

// Expression stacking machine (detail in src/gameplay/saves.c).
typedef struct {
    int32_t count, values[16];  // +0, +4
    int32_t loops, counters[4]; // +68, +72: remaining loop turns open
    int32_t *context;           // +88
    int32_t locals[4];          // +92
} Program;

typedef const uint8_t *Code;
typedef void (*Getter)(Program *);
typedef void (*Setter)(int32_t);
typedef void (*Opcode)(Program *, const uint8_t **);

typedef struct {
    uintptr_t methods;
    union {
        const uint8_t *code;
        uintptr_t commands;
        uint8_t bytes[4];
    };
} Action;

#define INLINE static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))
#define GETTERS ((const Getter *)DATA_getters)
#define SETTERS ((const Setter *)DATA_setters)
#define DIVIDE                                                                                     \
    CALL(int64_t (*)(int, int), ROM_divide) // (Divisor, dividend): quotient in r0, remains in r1
#define CONTEXT (*(int32_t **)RAM_context)
#define RUNNING                                                                                    \
    (*(struct {                                                                                    \
        int32_t count;                                                                             \
        Program *items[];                                                                          \
    } *)RAM_running_programs)
#define OPCODES ((const Opcode *)DATA_opcodes)
#define ALLOC CALL(void *(*)(unsigned), ROM_allocate_block)
#define FREE CALL(void (*)(void *), ROM_free_block)
#define FAIL CALL(void (*)(uintptr_t, const char *, int, int), ROM_fail)
#define EXPAND CALL(void (*)(void *, const void *), ROM_unpack)
#define RUN_DIALOGUE CALL(void (*)(uintptr_t, int32_t *), ROM_run_dialogue)
void evaluate(Program *p, const uint8_t *code, int32_t *context);
INLINE int32_t pop(Program *p) { return p->values[--p->count]; }
INLINE void push(Program *p, int32_t value) { p->values[p->count++] = value; }
INLINE int32_t *top(Program *p) { return &p->values[p->count - 1]; }

// The ROM integrates this reading into the following two operators.
INLINE int32_t packed_number(Code *code) {
    int value = 0;
    uint8_t byte;
    do {
        byte = *(*code)++;
        value = (value << 7) + (byte & 127);
    } while (byte & 128);
    return value & 1 ? -(value >> 1) : value >> 1;
}

// Distance from a jump: 16 bits, strong byte first, counted from its own address.
INLINE unsigned jump_offset(Code at) { return at[0] << 8 | at[1]; }

INLINE void evaluate_new(Program *p, const uint8_t *code, int32_t *context) {
    p->count = 0;
    p->loops = 0;
    evaluate(p, code, context);
}

// ---------------------------------------------------------------------------
// Expression Operators, table 080554C0.

// 08003C50
int read_packed_number(Code *code) {
    int value = 0;
    uint8_t byte;
    do {
        byte = *(*code)++;
        value = (value << 7) + (byte & 127);
    } while (byte & 128);
    return value & 1 ? -(value >> 1) : value >> 1;
}

// 08003C8A
void op_number(Program *p, Code *code) { push(p, packed_number(code)); }

// 08003FEE
void op_numbers(Program *p, Code *code) {
    unsigned n = *(*code)++;
    do
        push(p, packed_number(code));
    while (--n);
}

// 08003CBE
void op_get(Program *p, Code *code) {
    unsigned index = *(*code)++;
    GETTERS[index](p);
}

// 08003CD4
void op_set(Program *p, Code *code) {
    unsigned index = *(*code)++;
    SETTERS[index](pop(p));
}

// 08003CF6
void op_and(Program *p) {
    int32_t b = pop(p);
    *top(p) = *top(p) && b;
}

// 08003D16
void op_or(Program *p) {
    int32_t b = pop(p);
    *top(p) = (*top(p) | b) != 0;
}

// 08003D30
void op_negate(Program *p) { *top(p) = -*top(p); }

// 08003D3E
void op_add(Program *p) {
    int32_t b = pop(p);
    *top(p) += b;
}

// 08003D52
void op_subtract(Program *p) {
    int32_t b = pop(p);
    *top(p) -= b;
}

// 08003D66
void op_multiply(Program *p) {
    int32_t b = pop(p);
    *top(p) *= b;
}

// 08003D7A
void op_divide(Program *p) {
    int32_t b = pop(p);
    *top(p) = (int32_t)DIVIDE(b, *top(p));
}

// 08003D92
void op_modulo(Program *p) {
    int32_t b = pop(p);
    *top(p) = (int32_t)(DIVIDE(b, *top(p)) >> 32);
}

// 08003DAA
void op_equal(Program *p) {
    int32_t b = pop(p);
    *top(p) = *top(p) == b;
}

// 08003DC4
void op_different(Program *p) {
    int32_t b = pop(p);
    *top(p) = *top(p) != b;
}

// 08003DDE
void op_greater(Program *p) {
    int32_t b = pop(p);
    *top(p) = *top(p) > b;
}

// 08003DF8
void op_greater_equal(Program *p) {
    int32_t b = pop(p);
    *top(p) = *top(p) >= b;
}

// 08003E12
void op_less(Program *p) {
    int32_t b = pop(p);
    *top(p) = *top(p) < b;
}

// 08003E2C
void op_less_equal(Program *p) {
    int32_t b = pop(p);
    *top(p) = *top(p) <= b;
}

// 08003E46
void op_jump(Program *p, Code *code) {
    (void)p;
    *code += jump_offset(*code);
}

// 08003E56
void op_jump_zero(Program *p, Code *code) {
    if (pop(p) == 0)
        *code += jump_offset(*code);
    else
        *code += 2;
}

// 08003E7C
void op_drop(Program *p) { p->count--; }

// 08003E84
void op_increment(Program *p, Code *code) {
    unsigned index = *(*code)++;
    GETTERS[index](p);
    SETTERS[index](pop(p) + 1);
}

// 08003EB4
void op_pre_increment(Program *p, Code *code) {
    unsigned index = *(*code)++;
    GETTERS[index](p);
    SETTERS[index](++*top(p));
}

// 08003EE4
void op_post_increment(Program *p, Code *code) {
    unsigned index = *(*code)++;
    GETTERS[index](p);
    SETTERS[index](*top(p) + 1);
}

// 08003F10
void op_decrement(Program *p, Code *code) {
    unsigned index = *(*code)++;
    GETTERS[index](p);
    SETTERS[index](pop(p) - 1);
}

// 08003F48
void op_pre_decrement(Program *p, Code *code) {
    unsigned index = *(*code)++;
    GETTERS[index](p);
    SETTERS[index](--*top(p));
}

// 08003F78
void op_post_decrement(Program *p, Code *code) {
    unsigned index = *(*code)++;
    GETTERS[index](p);
    SETTERS[index](*top(p) - 1);
}

// 08003FA4
void op_loop(Program *p) {
    int32_t turns = pop(p);
    p->counters[p->loops++] = turns;
}

// 08003FC0
void op_repeat(Program *p, Code *code) {
    if (--p->counters[p->loops - 1]) {
        *code -= jump_offset(*code);
    } else {
        *code += 2;
        p->loops--;
    }
}

// 08004038
void evaluate(Program *p, const uint8_t *code, int32_t *context) {
    RUNNING.items[RUNNING.count++] = p;
    if (!context)
        context = p->locals;
    p->context = context;
    CONTEXT = context;
    p->count = 0;
    p->loops = 0;
    for (;;) {
        Opcode op = OPCODES[*code++];
        if (!op)
            break;
        op(p, &code);
    }
    if (--RUNNING.count)
        CONTEXT = RUNNING.items[RUNNING.count - 1]->context;
}

// 08004098
Program *evaluate_command(Program *p, const uint8_t *const *command, int32_t *context) {
    if (!p) {
        p = ALLOC(sizeof *p);
        if (!p)
            return p;
    }
    p->count = 0;
    p->loops = 0;
    int kind = command[0][2];
    if (kind == 0) {
        evaluate(p, command[0] + 3, context);
    } else if (kind == 4) {
        uint8_t *code = ALLOC(2048);
        EXPAND(code, command[0] + 4);
        evaluate(p, code, context);
        FREE(code);
    } else {
        FAIL(TEXT_expected_digit, (const char *)SOURCE_bytecode_interpreter, 60, 0);
    }
    return p;
}

// 08004102
void detach_context(int32_t *context) {
    if (!RUNNING.count)
        return;
    int32_t *kept = 0;
    for (int i = 0; i < RUNNING.count; i++) {
        Program *p = RUNNING.items[i];
        if (p->context != context)
            continue;
        if (!kept) {
            for (int k = 0; k < 4; k++)
                p->locals[k] = context[k];
            kept = p->locals;
        }
        p->context = kept;
    }
    CONTEXT = RUNNING.items[RUNNING.count - 1]->context;
}

// 0800421C.
void action_nothing(void) {}

// 0800421E
void action_evaluate(const Action *a) {
    Program p;
    evaluate_new(&p, a->code, 0);
}

// 08004236
void action_evaluate_inline(const Action *a) {
    Program p;
    evaluate_new(&p, a->bytes, 0);
}

// 0800424E
void action_dialogue(const Action *a) { RUN_DIALOGUE(a->commands, 0); }
