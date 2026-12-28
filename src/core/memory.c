// Copies and decompression to video memory.
#include "../addresses.h"
#include <stdint.h>

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

// Compressed data: 0 raw, 1 compressed; size, then content.
typedef struct {
    int32_t kind, size;
    uint8_t data[];
} Packed;

#define CALL(type, address) ((type)((address) | 1))
#define REGISTER(offset) (*(volatile uint16_t *)(IO_DISPCNT + (offset)))
#define DISPLAY_CONTROL REGISTER(0)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define SECOND_PAGE_SHOWN (DISPLAY_CONTROL & 16)

// 0803D966
void unpack_through(const Packed *from, void *to, const uint8_t *table) {
    if (!table) {
        if (from->kind == 0)
            COPY(to, from->data, from->size);
        else if (from->kind == 1)
            CALL(void (*)(void *, const void *), ROM_unpack)(to, from->data);
    } else if (from->kind == 0) {
        CALL(void (*)(void *, const void *, const uint8_t *, int), ROM_recolour)
        (to, from->data, table, from->size);
    } else if (from->kind == 1) {
        CALL(void (*)(void *, const void *, const uint8_t *), ROM_unpack_mapped)
        (to, from->data, table);
    }
}

// 0803D9A4
void *hidden_page(void) { return (void *)(SECOND_PAGE_SHOWN ? MEM_VRAM : (MEM_VRAM + 0xa000)); }

// 0803D9B8
void *shown_page(void) { return (void *)(SECOND_PAGE_SHOWN ? (MEM_VRAM + 0xa000) : MEM_VRAM); }

// 0803D9CC
void fill_map_rect(const Rect *cells, uint16_t *map, unsigned value) {
    for (int y = cells->top; y < cells->bottom; y++)
        for (int x = cells->left; x < cells->right; x++)
            map[y * 32 + x] = value;
}

// 0803DA54
void hide_sprites(uint16_t *sprites) {
    CALL(void (*)(void *, unsigned, unsigned), ROM_fill_words)(sprites, 512, 1024);
}

// 0803DA62
void show_sprites(const uint16_t *sprites) { COPY((void *)MEM_OAM, sprites, 1024); }
