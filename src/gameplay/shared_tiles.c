// Tiles shared between several actors.
#include "../addresses.h"
#include <stdint.h>

typedef struct SharedTile SharedTile;

struct SharedTile {
    uint8_t users; // +0: fabric = FFFF: none
    uint8_t unknown1[1];
    union {
        int16_t tile;        // +2: number in memory of objects
        uint16_t tile_uhalf; // +2: tile = FFFF: none
    };
};
_Static_assert(sizeof(SharedTile) == 4, "SharedTile");

// Object whose image is shared; only this part is read here.
typedef struct {
    uint32_t unknown0[3];
    SharedTile *tiles;  // +0C
    const void *pixels; // +10
    uint32_t bytes;     // +14
} SharedPicture;

typedef void (*SetNumber)(void *, int);
typedef struct {
    uint8_t unknown0[12];
    SharedTile *tiles;
} TileHolder;
typedef struct {
    int32_t count;
    void *items[];
} List;
typedef struct {
    const uint16_t *glyphs;
    int32_t wide;
} Font; // glyphs: place of the letter, where its width begins; wide: letters beyond 254
#define SEPARATE __attribute__((no_icf)) // keeps his own address despite an identical body
#define CALL(type, address) ((type)((address) | 1))
#define TILE_POOL (*(void **)DATA_tile_pool)
#define OBJECT_TILES (MEM_VRAM + 0x10000)
#define TAKE_TILES CALL(int (*)(void *, unsigned), ROM_take_tiles)
#define COPY_WORDS CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)
#define ALWAYS static inline __attribute__((always_inline))
#define ACTORS ((void *)RAM_actors)

ALWAYS void drop_user(SharedTile *t) {
    if (--t->users || t->tile_uhalf == 0xFFFF)
        return;
    CALL(SetNumber, ROM_free_tiles)(ACTORS, (int16_t)t->tile_uhalf);
    t->tile_uhalf = 0xFFFF;
}

// 0804E490
void acquire_shared_tiles(SharedTile *s, const void *pixels, unsigned bytes) {
    if (s->users++)
        return;
    s->tile = TAKE_TILES(TILE_POOL, bytes);
    COPY_WORDS(OBJECT_TILES + s->tile * 32, pixels, bytes);
}

// 0804E4CC
void retake_shared_tiles(SharedPicture *o) { acquire_shared_tiles(o->tiles, o->pixels, o->bytes); }

// 0804E4D8
SEPARATE void nothing_4e4d8(void) {}

SEPARATE void nothing_4e4dc(void) {}

SEPARATE void nothing_4e4e0(void) {}

SEPARATE void nothing_4e4e4(void) {}

SEPARATE void nothing_4e4e8(void) {}

SEPARATE void nothing_4e4ec(void) {}

SEPARATE void nothing_4e4f0(void) {}

SEPARATE void nothing_4e4f4(void) {}

SEPARATE void nothing_4e4f8(void) {}

SEPARATE void nothing_4e4fc(void) {}

// 0804FE20
void release_shared_tiles(SharedTile *t) { drop_user(t); }

// 0804FDE8
void release_spark(const TileHolder *s) { drop_user(s->tiles); }

// 0804FE54
void erase_from_list(List *list, int index) {
    int after = --list->count - index;
    if (after)
        CALL(void (*)(void *, const void *, unsigned), ROM_copy_words)
        (&list->items[index], &list->items[index + 1], after * 4);
}

// 0804F9A4
int letter_width(const Font *font, unsigned letter) {
    if (letter >= 255)
        return font->wide + 1;
    return font->glyphs[font->glyphs[letter]] + 1;
}

// 0804F078
void unused_nothing(void) {}

// 0804F550
int unused_zero(void) { return 0; }

// 0804FD70
// 0804947C.
void frame_no_member(void) {}
