// Compiler library and shutdown.
#include "../addresses.h"
#include <stdint.h>

typedef uintptr_t Word;
typedef void (*Constructor)(void *);
typedef void (*CopyConstructor)(void *, const void *);
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Function tables without argument; each word is function + 1 - word address.
#define INITIALIZERS ((const int32_t *)DATA_initializers)

#define FINALIZERS ((const int32_t *)DATA_finalizers)
#define FINALIZERS_END ((const int32_t *)DATA_finalizers_end)
#define ERROR_ADDRESS CALL(int32_t *(*)(void), ROM_error_address) // ARM relay: renders 03005298

// Signs from the library.
enum { SIGNAL_ARITHMETIC = 2, SIGNAL_REDIRECT = 8, SIGNAL_HEAP = 9, SIGNALS = 13 };

#define SIGNAL_NAMES                                                                               \
    ((const char(*)[23])DATA_signal_names) // "Abnormal termination", "Arithmetic exception:"...
#define DEBUG_CHARACTER CALL(void (*)(int), ROM_debug_character)

ALWAYS void run_entry(const int32_t *entry) { ((void (*)(void))((uintptr_t)entry + *entry))(); }

ALWAYS void debug_text(const char *text) {
    while (*text)
        DEBUG_CHARACTER(*text++);
}

static void raise_runtime_signal(unsigned number, Word detail) {
    ((void (*)(unsigned, Word))DATA_in_raise_runtime_signal)(number, detail);
}

// 08046AC0
void run_finalizers(void) {
    for (const int32_t *entry = FINALIZERS_END; entry != FINALIZERS;)
        run_entry(--entry);
}

// 08046AB0
// refers to the following instruction (08046AB6), which is therefore not a start of function.
void finish_runtime(void) { run_finalizers(); }

// 08046AEC
void run_initializers(void) {
    for (const int32_t *entry = INITIALIZERS; entry != FINALIZERS; entry++)
        run_entry(entry);
}

// 08046C54
int compare_bytes(const uint8_t *a, const uint8_t *b, uint32_t size) {
    for (; size; size--, a++, b++)
        if (*a != *b)
            return *a - *b;
    return 0;
}

// 08047688
int read_error(void) { return *ERROR_ADDRESS(); }

// 08047696
void write_error(int code) { *ERROR_ADDRESS() = code; }

// 08048054
int print_signal(unsigned number, uint32_t detail) {
    const char *name = "Unknown signal", *cause = "";
    if (number - 1 < SIGNALS) {
        name = SIGNAL_NAMES[number - 1];
        if (number == SIGNAL_ARITHMETIC) {
            if (detail & 1 << 26)
                cause = "Invalid Operation";
            else if (detail & (1 << 27 | 2))
                cause = "Divide By Zero";
            else if (detail & 1 << 28)
                cause = "Overflow";
            else if (detail & 1 << 29)
                cause = "Underflow";
            else if (detail & 1 << 30)
                cause = "Inexact Result";
        } else if (number == SIGNAL_REDIRECT) {
            cause = (const char *)detail;
        } else if (number == SIGNAL_HEAP && detail == 1) {
            name = ": Heap memory corrupted";
        }
    }
    DEBUG_CHARACTER('\n');
    debug_text(name);
    debug_text(cause);
    DEBUG_CHARACTER('\n');
    return 1;
}

// 08047FF4
int dispatch_signal(unsigned number, uint32_t detail) { return print_signal(number, detail); }

// 08046FF4
void construct_array(Word first, Word end, Word stride, Constructor init) {
    for (; first != end; first += stride)
        init((void *)first);
}

void copy_construct_array(Word dest, Word first, Word end, Word stride, CopyConstructor init) {
    for (; first < end; first += stride, dest += stride)
        init((void *)dest, (const void *)first);
}

// 08048174
void debug_character(uint8_t value) {
    register Word op __asm__("r0") = 3;
    register uint8_t *address __asm__("r1") = &value;
    __asm__ volatile("svc 0xab" : "+r"(op), "+r"(address) : : "memory", "cc");
}

// 08047A08
int raise_simple_signal(unsigned number) {
    raise_runtime_signal(number, 0);
    return 0;
}

int pure_virtual_call(void) { return raise_simple_signal(12); }

// 08047F6C
uint64_t arithmetic_fault(Word, Word, Word, Word, Word detail) {
    raise_runtime_signal(2, detail & 0x7c000000);
    return 0;
}
