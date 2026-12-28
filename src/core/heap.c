// Heap usage.
#include "../addresses.h"
#include <stdint.h>

typedef struct {
    uint16_t next, size, previous; // links and size in words, since 02000000
    uint8_t used, pad7;
    uint16_t next_free, previous_free; // +8: only when the block is free
} Block;

#define HEAP ((const Block *)(MEM_EWRAM + 0x800))
#define FREE_BLOCKS (*(const Block **)RAM_free_blocks)
#define BLOCK(link) ((const Block *)(MEM_EWRAM + (link) * 4))

// 0803D712
int free_heap_bytes(void) {
    int bytes = 0;
    for (const Block *b = FREE_BLOCKS;; b = BLOCK(b->next_free)) {
        bytes += b->size * 4;
        if (!b->next_free)
            return bytes;
    }
}

// 0803D740
int count_heap_blocks(void) {
    int count = 1;
    for (const Block *b = HEAP; b->next; b = BLOCK(b->next))
        count++;
    return count;
}

// 0803D756
int largest_heap_block(void) {
    int words = 0;
    for (const Block *b = FREE_BLOCKS; b; b = b->next_free ? BLOCK(b->next_free) : 0)
        if (b->size > words)
            words = b->size;
    return words * 4;
}
