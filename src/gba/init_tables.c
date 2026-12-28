// Tables covered at start-up.
#include "../addresses.h"
#include <stdint.h>

#define KEEP(value) __asm__ volatile("" : "+r"(value))

// The table is loaded before the object address and stays in r0, as in the original;
// run_initializers does nothing about it.
#define SET_TABLE(address, methods)                                                                \
    do {                                                                                           \
        table = methods;                                                                           \
        KEEP(table);                                                                               \
        *(volatile uint32_t *)(address) = table;                                                   \
    } while (0)

uint32_t init_08023a08(void) {
    uint32_t table;
    SET_TABLE(RAM_empty_timed, TABLE_TimedEvent);
    volatile uint32_t *second = (volatile uint32_t *)RAM_empty_actor;
    KEEP(second);
    SET_TABLE(second, TABLE_Sprite);
    return table;
}
