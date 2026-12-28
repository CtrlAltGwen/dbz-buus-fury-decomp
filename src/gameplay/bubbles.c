// Speech bubbles and map markers.
#include "../addresses.h"
#include <stdint.h>

typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;

// 52 bytes drawing area, with its text.
typedef struct {
    uint8_t align, line_height;  // +0: 0 left, 1 centered, 2 right
    uint8_t shadow, colour;      // +2
    int32_t x, y;                // +4
    uintptr_t font;              // +12
    Rect clip;                   // +16
    uintptr_t plot;              // +32: Draws a letter
    uint8_t *pixels;             // +36
    int32_t width, height, size; // +40
} Canvas;

typedef struct {
    uint32_t place, tile;
} Sprite; // attributes 0 and 1, then attribute 2
typedef struct {
    Sprite *sprites;
} DrawList; // +0: next free sprite

// Mother class of all that has tiles (table 08049680).
typedef struct {
    uintptr_t methods;
    int32_t order;             // +4: display order
    uint8_t flags, pad9[3];    // +8: bits 4 and 5, priority
    uint16_t tile, tile_bytes; // +12: 0xffff without tiles
} Drawn;

typedef struct Actor {
    Drawn drawn;
    uint8_t direction; // +0x10
    uint8_t unknown17[0x17b];
    void *effect; // +0x18c
    uint8_t unknown190[0x10];
    int32_t x, y; // +0x1a0: position in 1/256 of pixel
    uint8_t unknown1a8[8];
} Actor;

// Compressed image; +4: size once decompressed.
typedef struct {
    uint32_t unknown0;
    int32_t bytes;
    uint8_t data[];
} Emote;

typedef struct EmoteCommand {
    uintptr_t methods;
    uint32_t next;
    int32_t emote, done;
} EmoteCommand;

typedef struct {
    Drawn drawn;
    Actor *owner;                 // +16
    struct EmoteCommand *waiting; // +20: command to be notified at the end, or zero
    int32_t time, frames;         // +24: eight game images per bubble image
    int32_t shown;                // +32: image presented in video memory, -1 at the beginning
    uint8_t *pixels;              // +36: 64 bytes per image
    Point place;                  // +40: on screen
} EmoteActor;

typedef struct {
    uint32_t unknown0;
    Actor *actor;
} Context;

// Hand flashing to the place given by another object: +0 passes an image, +4 makes the place.
typedef struct {
    Drawn drawn;
    int32_t time; // +16
    void *target; // +20
} Pointer;

typedef void (*Void1)(void *);
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, slot)                                                                 \
    ((type)(*(uintptr_t *)(object) + *(uintptr_t *)(*(uintptr_t *)(object) + (slot))))

#define ACTORS ((void *)RAM_actors)
#define EMOTES ((const Emote *const *)DATA_emotes) // five bubbles
#define EMOTE_VIEW ((const Rect *)DATA_emote_view) // {-7, -7, 240, 160}
#define HAND_IMAGE ((const void *)DATA_hand_image) // hand of 16 × 16
#define TILES (MEM_VRAM + 0x10000)                 // sprite tiles, 32 bytes each
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define RELEASE(block) CALL(Void1, ROM_free_block)(block)
#define UNPACK(from, to) CALL(void (*)(const void *, void *), ROM_unpack_03d940)(from, to)
#define CREATE_CANVAS(c, width, height)                                                            \
    CALL(Canvas *(*)(Canvas *, int, int), ROM_create_canvas)(c, width, height)
#define DESTROY_CANVAS(c) CALL(void (*)(Canvas *, int), ROM_destroy_canvas)(c, 0)
#define CANVAS_TILES(c, to) CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles_03f9b8)(c, to)
#define COPY_BYTES(to, from, bytes)                                                                \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define TAKE_TILES(bytes) CALL(int (*)(void *, unsigned), ROM_take_tiles)(ACTORS, bytes)
#define MAKE_ROOM(bytes) CALL(void (*)(void *, unsigned), ROM_make_tile_room)(ACTORS, bytes)
#define FREE_TILES(tile) CALL(void (*)(void *, unsigned), ROM_free_tiles)(ACTORS, tile)
#define APPEND_ACTOR(a) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, a)
#define REMOVE_ACTOR(a) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, a)
#define ROOT_TABLE TABLE_Sprite // mother class of all others
#define DRAWN_TABLE TABLE_TiledSprite
#define EMOTE_TABLE TABLE_Emote

// 08016304
EmoteActor *create_emote(EmoteActor *e, int kind, Actor *owner, EmoteCommand *waiting) {
    if (!e) {
        e = ALLOCATE(sizeof *e);
        if (!e)
            return 0;
    }
    e->drawn.methods = DRAWN_TABLE;
    e->drawn.tile_bytes = 64;
    int tile = TAKE_TILES(64);
    if (tile == -1) {
        MAKE_ROOM(64);
        tile = TAKE_TILES(64);
    }
    e->drawn.tile = tile;
    e->drawn.methods = EMOTE_TABLE;
    e->owner = owner;
    e->waiting = waiting;
    const Emote *emote = EMOTES[kind];
    e->frames = emote->bytes / 64;
    e->pixels = ALLOCATE(emote->bytes);
    UNPACK(emote, e->pixels);
    e->time = 0;
    e->shown = -1;
    return e;
}

// 080162CC
void command_emote_wait(EmoteCommand *k, const Context *x) {
    APPEND_ACTOR(create_emote(0, k->emote, x->actor, k));
}

// 080162E6
void command_emote(const EmoteCommand *k, const Context *x) {
    APPEND_ACTOR(create_emote(0, k->emote, x->actor, 0));
}

// 08016384
void destroy_emote(EmoteActor *e, int self) {
    e->drawn.methods = EMOTE_TABLE;
    if (e->waiting)
        e->waiting->done = 1;
    RELEASE(e->pixels);
    e->drawn.methods = DRAWN_TABLE;
    if (e->drawn.tile != 0xffff)
        FREE_TILES(e->drawn.tile);
    e->drawn.methods = ROOT_TABLE;
    if (self)
        RELEASE(e);
}

// 080163C4
void tick_emote(EmoteActor *e) {
    e->time++;
    if (e->time / 8 >= e->frames)
        REMOVE_ACTOR(e);
}

// 080163E6
int emote_visible(EmoteActor *e) {
    Point p;
    METHOD(void (*)(Point *, Actor *), e->owner, 56)(&p, e->owner);
    e->place = p;
    return p.x >= EMOTE_VIEW->left && p.x < EMOTE_VIEW->right && p.y >= EMOTE_VIEW->top &&
           p.y < EMOTE_VIEW->bottom;
}

// 08016428
int draw_emote(EmoteActor *e, DrawList *list) {
    Sprite *s = list->sprites++;
    s->place = 0x2000 | (e->place.x & 0x1ff) << 16 | (e->place.y & 0xff);
    s->tile =
        (s->tile & ~0xfffu) | (e->owner->drawn.flags >> 4 & 3) << 10 | (e->drawn.tile & 0x3ff);
    int frame = e->time / 8;
    if (e->shown != frame) {
        COPY_BYTES((void *)(TILES + e->drawn.tile * 32), e->pixels + frame * 64, 64);
        e->shown = frame;
    }
    return 0;
}

// 080164A0
int emote_message(EmoteActor *e, int message) {
    if (message == 12)
        METHOD(void (*)(EmoteActor *), e, 8)(e);
    return 0;
}

// ---------------------------------------------------------------------------
// Hand flashing on the map (dialogues, 0800AF88 and 08030E90).

// 080178C8
Pointer *create_pointer(Pointer *p, void *target) {
    Canvas c;
    if (!p) {
        p = ALLOCATE(sizeof *p);
        if (!p)
            return 0;
    }
    p->drawn.methods = DRAWN_TABLE;
    p->drawn.tile_bytes = 256;
    int tile = TAKE_TILES(256);
    if (tile == -1) {
        MAKE_ROOM(256);
        tile = TAKE_TILES(256);
    }
    p->drawn.tile = tile;
    p->drawn.methods = TABLE_BlinkingHand;
    p->time = 0;
    p->target = target;
    CREATE_CANVAS(&c, 16, 16);
    UNPACK(HAND_IMAGE, c.pixels);
    CANVAS_TILES(&c, TILES + p->drawn.tile * 32);
    p->drawn.order = 1;
    p->drawn.flags = 0;
    DESTROY_CANVAS(&c);
    return p;
}

// 0801794C
int pointer_visible(Pointer *p) {
    p->time++;
    if (p->time & 8)
        return 0;
    return METHOD(int (*)(void *), p->target, 0)(p->target);
}

// 0801796A
int draw_pointer(const Pointer *p, DrawList *list) {
    Point place;
    Sprite *s = list->sprites++;
    s->place = 0x40002000;
    s->tile = (s->tile & ~0xfffu) | (p->drawn.tile & 0x3ff);
    METHOD(void (*)(Point *, void *), p->target, 4)(&place, p->target);
    s->place = 0x40002000 | ((place.x - 16) & 0x1ff) << 16 | ((place.y - 12) & 0xff);
    return 0;
}
