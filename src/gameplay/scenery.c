// Scenery, labels and destructible objects.
#include "../addresses.h"
#include <stdint.h>

typedef struct Effect Effect;
typedef struct Piece Piece;

typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int32_t x, y, z;
} Point3;

typedef struct {
    uint8_t unknown0[0x18];
    Rect camera;  // +18: visible part, in pixels
    Point origin; // +28: corner of the screen, including a shake
    uint8_t unknown30[0x60];
    int32_t perspective; // +90: not zero on the map of the world
    uint8_t unknown94[0x14];
    uint32_t *walls, *unknownAC, *occupied; // +A8: grids of squares, bit raised = free
} Map;

typedef struct {
    int32_t count;
    void *items[];
} List;

// Shared tiles, counted per user; tile is -1 when returned.
typedef struct {
    uint8_t users, pad1;
    int16_t tile;
} SharedTile;

typedef struct {
    uint32_t place, tile;
} Sprite; // attributes 0 and 1, then attribute 2

// Four sprites have a rotation matrix in their last half-word.
typedef struct {
    struct {
        int16_t sprite[3], value;
    } cell[4];
} Matrix;

typedef struct {
    Sprite *sprites;  // +0: next free sprite
    Matrix *matrices; // +4
    int32_t count;    // +8: matrices used, 16 at most
} DrawList;

typedef struct {
    uint8_t align, spacing, outline, colour;
    int32_t x, y;                 // +4
    const void *font;             // +12
    Rect clip;                    // +16
    uintptr_t put;                // +32: drawing of a letter
    uint8_t *pixels;              // +36
    int32_t width, height, bytes; // +40
} Canvas;

typedef struct {
    uint32_t packing, bytes; // pixels compressed afterwards
} Packed;

typedef void (*Void1)(void *);
typedef int (*Int1)(void *);

// Common header of sprites that have their own tiles.
typedef struct {
    uintptr_t methods;
    int32_t bottom; // +4: display order
    uint8_t flags, pad9[3];
    uint16_t tile, tile_bytes; // +12
} OwnSprite;

typedef struct {
    OwnSprite sprite;
    uint8_t timer, pad11[3]; // +10: images left
    int32_t shown, text;     // +14: drawn text, text requested
    Canvas canvas;           // +1C
} Caption;

typedef struct {
    uint16_t x, y;
    uint8_t target; // +4: number of the decor to which it is linked (message 8)
    uint8_t colour; // +5: 2, nothing written
    uint8_t number; // +6
} LabelEntry;

typedef struct {
    OwnSprite sprite;
    OwnSprite *target;       // +10: only methods, order and flags are read
    const LabelEntry *entry; // +14
} Label;

typedef struct {
    uintptr_t methods;
    int32_t bottom; // +4
    uint8_t flags, pad9[3];
    SharedTile *tiles; // +0C: placed by 08011874
    const void *pixels;
    uint32_t bytes;
    int32_t life;          // +18
    Point position, speed; // +1C, +24: in 1/256 of pixel
    Point screen;          // +2C
} Shard;

typedef struct {
    Rect box;             // +0: in the map
    uint32_t attributes;  // +10
    uint16_t tile;        // +14: from the first tile of the group
    uint8_t flags, shown; // +16
} PieceKind;

typedef struct {
    uint8_t unknown0[40];
    const PieceKind *kinds; // +28
    const Packed *image;    // +2C
} PieceGroup;

struct Piece {
    uintptr_t methods;
    int32_t bottom; // +4
    uint8_t flags, pad9[3];
    Effect *effect;        // +0C
    Piece *self;           // +10: carrier of the effect
    uint16_t number, tile; // +14: NO_TILE tile when returned
    int32_t unknown18;     // +18: zeroed
    int32_t shown;         // +1C
    const PieceKind *kind; // +20
    Rect box;              // +24
};

typedef struct FlatPiece {
    Piece piece;
    union {
        const PieceGroup *group;
        struct FlatPiece *first;
    } link; // +34
} FlatPiece;

// Piece of the world map, reduced according to its distance.
typedef struct ScaledPiece {
    Piece piece;
    int32_t width, height;      // +34
    int32_t anchor_x, anchor_y; // +3C: from the projected point to the middle of the image, × 256
    int32_t x, y;               // +44: point projected, in map
    int32_t screen_x, screen_y; // +4C
    int32_t z;                  // +54: height of point, in 1/1024
    int32_t scale;              // +58: 256 = real size
    union {
        const PieceGroup *group;
        struct ScaledPiece *first;
    } link; // +5C
} ScaledPiece;

typedef struct BreakableEntry {
    uintptr_t condition;          // +0: assessed by the caller
    uint8_t target;               // +4: number of the piece (message 8)
    uint8_t hits;                 // +5: kicks to give
    uint16_t weapons;             // +6: one bit by genre and type of blow
    void (*broken)(const void *); // +8: receives the address of this field
} BreakableEntry;

typedef struct {
    uintptr_t methods;
    int32_t bottom; // +4
    uint8_t flags, pad9[3];
    uint8_t hits, padD;          // +0C
    uint16_t weapons;            // +0E
    int32_t direction;           // +10: from the last shot
    Rect solid;                  // +14: low half of opaque pixels, in the map
    int32_t shake;               // +24: still tremor images
    const BreakableEntry *entry; // +28
    Piece *target;               // +2C
} Breakable;

// Time before breaking, in the event line; at zero, the +12 method is called.
typedef struct {
    uintptr_t methods;
    int32_t delay;
    Breakable *owner;
} BreakTimer;

typedef struct {
    uint8_t energy, type;
} Attack; // see src/gameplay/actor.c

// Messages 0 (wrap) and 2 (ask if the blow would be a good one).
typedef struct {
    uint8_t kind, pad1[3];
    Rect area;                   // +4
    uint8_t direction, pad15[3]; // +14
    int32_t scale;               // +18
    const Attack *attack;        // +1C
} Strike;

typedef struct {
    int32_t width, height;
    uint32_t attributes; // +8
    const void *pixels;  // +12: compressed
} Picture;

typedef struct {
    OwnSprite sprite;
    uint32_t attributes;    // +10
    const Picture *picture; // +14
    Rect box;               // +18: in the map
    Point screen;           // +28
} Still;

#define SEPARATE __attribute__((no_icf)) // keeps his own address despite an identical body
#define INLINE static inline __attribute__((always_inline))
#define METHOD(object, offset)                                                                     \
    (*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset)))
#define INVOKE(object, offset) ((Void1)METHOD(object, offset))(object)
#define ASK(object, offset) ((Int1)METHOD(object, offset))(object)
#define DESTROY(object) ((void (*)(void *, int))METHOD(object, 0))(object, 1)
#define ACTORS ((uint8_t *)RAM_actors)
#define EVENTS ((List *)(ACTORS + 0x610))
#define MAP ((Map *)RAM_display)
#define CLOCK (((const volatile int32_t *)RAM_scenes)[1])
#define TILES (MEM_VRAM + 0x10000)
#define NO_TILE 0xFFFF
#define TEXTS ((const uint16_t *const *)DATA_texts)
#define PLAIN_LETTER (ROM_draw_letter_shadow | 1)
#define SINE ((const int32_t *)DATA_sine)
#define DIRECTIONS ((const Point *)DATA_directions_07268c)
#define SPRITE_TABLE TABLE_TiledSprite
#define ROOT_TABLE TABLE_Sprite
#define allocate ((void *(*)(unsigned))(ROM_allocate_block | 1))
#define RELEASE ((Void1)(ROM_free_block | 1))
#define take_tiles ((int (*)(void *, unsigned))(ROM_take_tiles | 1))
#define make_room ((void (*)(void *, unsigned))(ROM_make_tile_room | 1))
#define free_tiles ((void (*)(void *, unsigned))(ROM_free_tiles | 1))
#define retake_sprite ((Void1)(ROM_retake_tiles | 1))
#define largest_free ((int (*)(void *))(ROM_largest_free_tiles | 1))
#define add_actor ((void (*)(void *, void *))(ROM_append_actor | 1))
#define remove_actor ((void (*)(void *, void *))(ROM_remove_actor | 1))
#define replace_actor ((void (*)(void *, void *, void *))(ROM_replace_actor | 1))
#define first_response ((void *(*)(void *, int, int))(ROM_first_response | 1))
#define create_holder                                                                              \
    ((void (*)(void *, SharedTile *, const void *, unsigned))(ROM_create_tile_holder | 1))
#define holder_message ((int (*)(void *, int, void *))(ROM_tile_holder_message | 1))
#define effect_message ((int (*)(Effect **, int))(ROM_commands_message | 1))
#define create_flash                                                                               \
    ((void *(*)(void *, const Point *, const void *, int, int, int, int))(ROM_create_flash | 1))
#define project                                                                                    \
    ((void (*)(const Map *, const Point3 *, int32_t *, Point *, int32_t *))(ROM_project | 1))
#define fill_cells ((void (*)(const Rect *, uint32_t *, int))(ROM_fill_cells | 1))
#define random_below ((int (*)(int))(ROM_random_below | 1))
#define copy_bytes ((void (*)(void *, const void *, unsigned))(ROM_copy_words | 1))
#define fill_bytes ((void (*)(void *, int, unsigned))(ROM_fill_bytes | 1))
#define unpack ((void (*)(const void *, void *))(ROM_unpack_03d940 | 1))
#define create_canvas ((void (*)(Canvas *, int, int))(ROM_create_canvas | 1))
#define destroy_canvas ((void (*)(Canvas *, int))(ROM_destroy_canvas | 1))
#define draw_text ((void (*)(Canvas *, const uint16_t *))(ROM_draw_text | 1))
#define print ((void (*)(Canvas *, const uint16_t *, ...))(ROM_draw_format | 1))
#define canvas_to_tiles ((void (*)(const Canvas *, void *))(ROM_canvas_to_tiles_03f9b8 | 1))
#define area_to_tiles ((void (*)(const Canvas *, void *, const Rect *))(ROM_area_to_tiles | 1))
#define CAPTION_TABLE TABLE_Caption
#define CAPTION_FONT ((const void *)DATA_button_font)
#define CAPTION_BACK ((const void *)DATA_title_picture)
#define CAPTION_AREA ((const Rect *)DATA_caption_area) // 32 × 16
#define LABEL_TABLE TABLE_FloatingNumber
#define LABEL_FONT ((const void *)DATA_label_font)
#define NUMBER_FORMAT ((const uint16_t *)DATA_number_format) // '%d' in UTF-16
#define SHARD_TABLE TABLE_Shard
#define SHARD_TILES ((SharedTile *)RAM_shard_tiles)
#define SHARD_IMAGE ((const void *)DATA_shard_image)
#define SHARD_SCREEN ((const Rect *)DATA_shard_screen) // -7, -7, 240, 160
#define PIECE_TABLE TABLE_Piece
#define FLAT_TABLE TABLE_FlatPiece
#define FLAT_GROUP_TABLE TABLE_FlatGroup
#define SCALED_BASE_TABLE TABLE_ScaledBase
#define SCALED_TABLE TABLE_ScaledPiece
#define SCALED_GROUP_TABLE TABLE_ScaledGroup
#define BREAKABLE_TABLE TABLE_Breakable
#define BREAK_TIMER_TABLE TABLE_BreakTimer
#define SHARD_SPEEDS ((const Point *)DATA_shard_speeds_072558)
#define BREAK_FLASH ((const void *)DATA_flash_frames)
#define BREAK_POINT ((Point *)RAM_event_point) // middle and bottom of broken object
#define BREAK_SPEED ((Point *)RAM_event_speed) // direction of the blow, × 256
#define STILL_TABLE TABLE_Still
#define STILL_COUNT (*(int32_t *)RAM_still_count) // live fixed images
void load_scaled_group(const ScaledPiece *p);
void load_flat_group(const FlatPiece *p);
Caption *create_caption(Caption *c);
Piece *create_piece(Piece *p, const PieceKind *kind, int number);
uintptr_t piece_message(Piece *p, int kind, int32_t argument);

INLINE void *tile_address(int tile) { return (void *)(TILES + tile * 32); }

INLINE int claim_tiles(unsigned bytes) {
    int tile = take_tiles(ACTORS, bytes);
    if (tile == -1) {
        make_room(ACTORS, bytes);
        tile = take_tiles(ACTORS, bytes);
    }
    return tile;
}

INLINE uint32_t at_point(uint32_t attributes, int32_t x, int32_t y) {
    return (attributes & 0xFE00FF00) | (uint32_t)x << 23 >> 7 | (uint8_t)y;
}

INLINE uint32_t second_word(uint32_t old, unsigned flags, unsigned tile) {
    return (old & ~0xFFFu) | (flags >> 4 & 3) << 10 | (tile & 0x3FF);
}

INLINE void put_sprite(DrawList *out, uint32_t place, unsigned flags, unsigned tile) {
    Sprite *s = out->sprites++;
    s->place = place;
    s->tile = second_word(s->tile, flags, tile);
}

INLINE int overlap(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

INLINE int contains(const Rect *r, int32_t x, int32_t y) {
    return x >= r->left && x < r->right && y >= r->top && y < r->bottom;
}

INLINE void mark_solid(const Rect *box, int free) {
    fill_cells(box, MAP->walls, free);
    fill_cells(box, MAP->occupied, free);
}

INLINE Rect moved(const Rect *r, int32_t x, int32_t y) {
    return (Rect){r->left + x, r->top + y, r->right + x, r->bottom + y};
}

// Frame of non-zero pixels of a tile image placed in (left, top), reduced to its low half.
INLINE void opaque_half(Rect *r, const uint8_t *pixels, int left, int top, int width, int height) {
    for (int row = 0; row < height; ++row) {
        for (int column = 0; column < width; ++column) {
            if (!pixels[((row >> 3) * width + (row & 7)) * 8 + (column >> 3) * 64 + (column & 7)])
                continue;
            int x = left + column, y = top + row;
            if (x < r->left)
                r->left = x;
            if (y < r->top)
                r->top = y;
            if (x + 1 > r->right)
                r->right = x + 1;
            if (y + 1 > r->bottom)
                r->bottom = y + 1;
        }
    }
    r->top = (r->top + r->bottom) >> 1;
}

INLINE void open_sprite(OwnSprite *s, unsigned bytes) {
    s->methods = SPRITE_TABLE;
    s->tile_bytes = bytes;
    s->tile = claim_tiles(bytes);
}

INLINE void init_piece(Piece *p, const PieceKind *kind, int number) {
    p->methods = ROOT_TABLE;
    p->effect = 0;
    p->methods = PIECE_TABLE;
    p->kind = kind;
    p->self = p;
    p->box = kind->box;
    p->flags = kind->flags;
    p->bottom = kind->box.bottom;
    p->shown = kind->shown != 0;
    p->number = number;
    p->unknown18 = 0;
}

INLINE void load_piece(const Piece *p, const PieceGroup *group) {
    void *pixels = allocate(group->image->bytes);
    unpack(group->image, pixels);
    copy_bytes(tile_address(p->tile), pixels, group->image->bytes);
    RELEASE(pixels);
}

INLINE void destroy_piece(Piece *p, int self, uintptr_t methods) {
    p->methods = methods;
    if (p->tile != NO_TILE)
        free_tiles(ACTORS, p->tile);
    if (p->effect)
        DESTROY(p->effect);
    p->methods = ROOT_TABLE;
    if (self)
        RELEASE(p);
}

INLINE void release_piece(Piece *p) {
    free_tiles(ACTORS, p->tile);
    p->tile = NO_TILE;
}

// Put the original piece back in the list, then destroys.
INLINE void restore_target(Breakable *b) {
    replace_actor(ACTORS, b, b->target);
    b->target = 0;
    if (b)
        DESTROY(b);
}

INLINE int attack_mask(const Attack *a) { return 1 << a->energy | 1 << a->type; }

INLINE int bios_divide(int value, int by) {
    register int r0 __asm__("r0") = value;
    register int r1 __asm__("r1") = by;
    __asm__ volatile("svc 6" : "+r"(r0), "+r"(r1) : : "r3", "cc", "memory");
    return r0;
}

INLINE void fill_scaled_group(ScaledPiece *p) {
    p->piece.tile = take_tiles(ACTORS, p->link.group->image->bytes);
    load_scaled_group(p);
}

INLINE void refill_scaled_group(ScaledPiece *p) {
    if (p->piece.tile == NO_TILE)
        fill_scaled_group(p);
}

// Message 4: Number × 2 + visible. Message 8: Makes the piece of this number. Effects pass first.
INLINE uintptr_t answer_piece(Piece *p, int kind, int32_t argument) {
    int reply = effect_message(&p->effect, kind);
    if (reply)
        return reply - 1;
    if (kind == 4) {
        if (argument >> 1 != p->number)
            return 0;
        p->shown = argument & 1;
        return 1;
    }
    return kind == 8 && p->number == argument ? (uintptr_t)p : 0;
}

INLINE void fill_flat_group(FlatPiece *p) {
    p->piece.tile = take_tiles(ACTORS, p->link.group->image->bytes);
    load_flat_group(p);
}

INLINE void refill_flat_group(FlatPiece *p) {
    if (p->piece.tile == NO_TILE)
        fill_flat_group(p);
}

// 0800C06C
void replace_by_caption(void *title) {
    remove_actor(ACTORS, title);
    if (MAP->perspective)
        add_actor(ACTORS, create_caption(0));
}

// 0800C094
int title_message(void *title, int kind) {
    if (kind == 11)
        ((Void1)(ROM_draw_title | 1))(title);
    return 0;
}

// 0800C0C8
Caption *create_caption(Caption *c) {
    if (!c) {
        c = allocate(sizeof(Caption));
        if (!c)
            return 0;
    }
    open_sprite(&c->sprite, 240 * 16);
    c->sprite.methods = CAPTION_TABLE;
    create_canvas(&c->canvas, 240, 16);
    c->timer = 0;
    c->text = 0;
    c->shown = 0;
    c->sprite.bottom = 0;
    c->sprite.flags = 17;
    c->canvas.font = CAPTION_FONT;
    c->canvas.x = 120;
    c->canvas.y = 11;
    c->canvas.colour = 2;
    c->canvas.outline = 1;
    c->canvas.put = PLAIN_LETTER;
    c->canvas.align = 1;
    return c;
}

// 0800C144
void draw_caption(Caption *c) {
    unpack(CAPTION_BACK, c->canvas.pixels);
    draw_text(&c->canvas, TEXTS[(uint16_t)c->text]);
    c->shown = c->text;
    Rect area = *CAPTION_AREA;
    for (int i = 0; i < 7; ++i) {
        area_to_tiles(&c->canvas, (uint8_t *)tile_address(c->sprite.tile) + i * 512, &area);
        area.left += 32;
        area.right += 32;
    }
    area.right = 240;
    area_to_tiles(&c->canvas, (uint8_t *)tile_address(c->sprite.tile) + 7 * 512, &area);
}

// 0800C1BC
void tick_caption(Caption *c) {
    if (!c->timer)
        return;
    --c->timer;
    if (c->text != c->shown)
        draw_caption(c);
}

// 0800C1E0
int draw_caption_sprites(const Caption *c, DrawList *out) {
    Sprite *s = out->sprites;
    for (int i = 0; i < 7; ++i, ++s) {
        s->place = 0x80006088 | i << 21;
        s->tile = second_word(s->tile, c->sprite.flags, c->sprite.tile + i * 16);
    }
    s->place = 0x40E02088;
    s->tile = second_word(s->tile, c->sprite.flags, c->sprite.tile + 7 * 16);
    out->sprites = s + 2; // a sprite of too much is reserved, as in the original
    return 0;
}

// 0800C254
int caption_message(Caption *c, int kind, int32_t text) {
    if (kind == 11) {
        draw_caption(c);
        return 0;
    }
    if (kind != 23)
        return 0;
    c->timer = 2;
    c->text = text;
    return 1;
}

// 0800C298
void redraw_label(const Label *l) {
    Canvas c;
    create_canvas(&c, 32, 16);
    c.colour = l->entry->colour;
    c.outline = 1;
    c.put = PLAIN_LETTER;
    c.font = LABEL_FONT;
    c.x = 16;
    c.y = 12;
    c.align = 1;
    fill_bytes(c.pixels, 0, c.bytes);
    if (l->entry->colour != 2)
        print(&c, NUMBER_FORMAT, l->entry->number);
    canvas_to_tiles(&c, tile_address(l->sprite.tile));
    destroy_canvas(&c, 0);
}

// 0800C300
Label *create_map_label(Label *l, const LabelEntry *entry) {
    if (!l) {
        l = allocate(sizeof(Label));
        if (!l)
            return 0;
    }
    open_sprite(&l->sprite, 32 * 16);
    l->sprite.methods = LABEL_TABLE;
    l->entry = entry;
    OwnSprite *target = first_response(ACTORS, 8, entry->target);
    l->target = target;
    l->sprite.bottom = target->bottom + 1;
    l->sprite.flags = target->flags;
    redraw_label(l);
    return l;
}

// 0800C378
int draw_map_label(const Label *l, DrawList *out) {
    int32_t wave = SINE[CLOCK & 255] >> 14;
    const Point *view = &MAP->origin;
    put_sprite(out,
               at_point(0x80006000, l->entry->x - view->x - 16, l->entry->y + wave - view->y - 8),
               l->sprite.flags, l->sprite.tile);
    return 0;
}

// 0800C3EC
int answer_label(const Label *l, int question) {
    (void)l;
    return question >= 4 ? 2 : 0;
}

// 0800C3F8
void show_label(Label *l) {
    retake_sprite(l);
    redraw_label(l);
}

// 0800C408
int label_message(Label *l, int kind) {
    if (kind == 11)
        redraw_label(l);
    else if (kind == 31)
        remove_actor(ACTORS, l);
    return 0;
}

// 0800C454.
Shard *create_shard(Shard *s, const Point *at, const Point *speed) {
    if (!s) {
        s = allocate(sizeof(Shard));
        if (!s)
            return 0;
    }
    create_holder(s, SHARD_TILES, SHARD_IMAGE, 64);
    s->methods = SHARD_TABLE;
    s->position.x = (at->x - 4) << 8;
    s->position.y = (at->y - 4) << 8;
    s->speed = *speed;
    s->life = 32;
    s->flags = 0x38;
    return s;
}

// 0800C4A6
void tick_shard(Shard *s) {
    if (!--s->life) {
        remove_actor(ACTORS, s);
        return;
    }
    s->speed.x += 1;
    s->speed.y += 2;
    s->position.x += s->speed.x;
    s->position.y += s->speed.y;
}

// 0800C4DA
int place_shard(Shard *s) {
    const Point *view = &MAP->origin;
    int32_t y = s->position.y >> 8;
    s->bottom = y;
    s->screen.x = (s->position.x >> 8) - view->x;
    s->screen.y = y - view->y;
    return contains(SHARD_SCREEN, s->screen.x, s->screen.y);
}

// 0800C532
int draw_shard(const Shard *s, DrawList *out) {
    Sprite *o = out->sprites++;
    o->place = at_point(0x2000, s->screen.x, s->screen.y);
    o->tile = (o->tile & ~0x3FFu) | 0xC00 | (SHARD_TILES->tile & 0x3FF);
    return 0;
}

// 0800C574
int shard_message(Shard *s, int kind, void *argument) {
    if (kind != 12)
        return holder_message(s, kind, argument);
    INVOKE(s, 8);
    return 0;
}

// 0800C58E
int answer_shard(const Shard *s, int question) {
    (void)s;
    return question >= 3 ? 2 : 0;
}

// 0800C5A8
void unmount_breakable(Breakable *b) { restore_target(b); }

// 0800C5CE
void break_breakable(Breakable *b) {
    const BreakableEntry *entry = b->entry;
    mark_solid(&b->solid, 1);
    restore_target(b);
    entry->broken(&entry->broken);
}

// 0800C61E
const Point *breakable_direction(const Breakable *b) { return &DIRECTIONS[b->direction]; }

// 0800C628
void finish_break(const BreakTimer *t) {
    const Breakable *b = t->owner;
    Point at = {(b->solid.left + b->solid.right) >> 1, b->solid.bottom};
    *BREAK_POINT = at;
    const Point *step = &DIRECTIONS[t->owner->direction];
    BREAK_SPEED->y = step->y << 8;
    BREAK_SPEED->x = step->x << 8;
    break_breakable(t->owner);
}

// 0800C65E
Breakable *create_breakable(Breakable *b, const BreakableEntry *entry, Piece *target) {
    if (!b) {
        b = allocate(sizeof(Breakable));
        if (!b)
            return 0;
    }
    uint8_t pixels[4096] __attribute__((aligned(4)));
    b->methods = BREAKABLE_TABLE;
    b->entry = entry;
    b->hits = entry->hits;
    b->weapons = entry->weapons;
    b->target = target;
    b->flags = target->flags;
    b->bottom = target->bottom;
    b->shake = 0;
    b->direction = 0;
    const Rect *box = &target->kind->box;
    int width = box->right - box->left, height = box->bottom - box->top;
    copy_bytes(pixels, tile_address(target->tile), width * height);
    b->solid = (Rect){box->right, box->bottom, box->left, box->top};
    opaque_half(&b->solid, pixels, box->left, box->top, width, height);
    if (target->shown)
        mark_solid(&b->solid, 0);
    return b;
}

// 0800C7B6
void destroy_breakable(Breakable *b, int self) {
    b->methods = BREAKABLE_TABLE;
    if (b->target)
        DESTROY(b->target);
    b->methods = ROOT_TABLE;
    if (self)
        RELEASE(b);
}

// 0800C7E2
Breakable *place_breakable(const BreakableEntry *entry) {
    Piece *target = first_response(ACTORS, 8, entry->target);
    const List *actors = (const List *)(ACTORS + 4);
    for (int i = 0; i < actors->count; ++i) {
        if (actors->items[i] != target)
            continue;
        Breakable *b = create_breakable(0, entry, target);
        replace_actor(ACTORS, target, b);
        return b;
    }
    return 0;
}

// 0800C858
void tick_breakable(Breakable *b) {
    if (!b->shake)
        return;
    int left = --b->shake;
    if (!left) {
        b->target->box = b->target->kind->box;
        return;
    }
    if (left & 2)
        return;
    int dx = random_below(5) - 2;
    int dy = random_below(3) - 1;
    b->target->box = moved(&b->target->kind->box, dx, dy);
}

// 0800C8C2
int breakable_visible(const Breakable *b) { return ASK(b->target, 12); }

// 0800C8D2
int draw_breakable(const Breakable *b, DrawList *out) {
    return ((int (*)(Piece *, DrawList *))METHOD(b->target, 16))(b->target, out);
}

// 0800C8E2
int answer_breakable(const Breakable *b, int question) {
    return ((int (*)(Piece *, int))METHOD(b->target, 24))(b->target, question);
}

// 0800C8F2
void hide_breakable(const Breakable *b) { INVOKE(b->target, 28); }

// 0800C902
void show_breakable(const Breakable *b) { INVOKE(b->target, 32); }

// 0800C912
void hit_breakable(Breakable *b) {
    Point centre = {(b->solid.left + b->solid.right) >> 1, (b->solid.top + b->solid.bottom) >> 1};
    add_actor(ACTORS, create_shard(0, &centre, &SHARD_SPEEDS[0]));
    add_actor(ACTORS, create_shard(0, &centre, &SHARD_SPEEDS[1]));
    add_actor(ACTORS, create_shard(0, &centre, &SHARD_SPEEDS[2]));
    add_actor(ACTORS, create_shard(0, &centre, &SHARD_SPEEDS[3]));
    if (--b->hits) {
        b->shake = 23;
        return;
    }
    b->target->shown = 0;
    if (largest_free(ACTORS) >= 1024) {
        int speed = random_below(4096) + 4096;
        add_actor(ACTORS, create_flash(0, &centre, BREAK_FLASH, 4, speed, 1024, 56));
    }
    BreakTimer *t = allocate(sizeof(BreakTimer));
    if (t) {
        t->delay = 16;
        t->methods = BREAK_TIMER_TABLE;
        t->owner = b;
    }
    EVENTS->items[EVENTS->count++] = t; // even if the allowance is refused
}

// 0800CA0A
int breakable_message(Breakable *b, int kind, void *argument) {
    Piece *target = b->target;
    const Strike *strike = argument;
    if (kind == 0) {
        if (!target->shown || !strike->scale || !overlap(&b->solid, &strike->area))
            return 0;
        b->direction = strike->direction;
        if (!(b->weapons & attack_mask(strike->attack)))
            return 0;
        hit_breakable(b);
        return 1;
    }
    if (kind == 2) {
        if (!target->shown || !strike->kind || !overlap(&b->solid, &strike->area))
            return 0;
        return attack_mask(strike->attack) & b->weapons;
    }
    int reply = ((int (*)(Piece *, int, void *))METHOD(target, 36))(target, kind, argument);
    if (kind == 4)
        mark_solid(&b->solid, !b->target->shown);
    return reply;
}

// 0800CB14
ScaledPiece *create_scaled_base(ScaledPiece *p, const PieceKind *kind, int number) {
    if (!p) {
        p = allocate(sizeof(ScaledPiece) - 4);
        if (!p)
            return 0;
    }
    create_piece(&p->piece, kind, number);
    p->piece.methods = SCALED_BASE_TABLE;
    p->piece.flags = 0x38;
    p->piece.bottom = kind->box.bottom;
    const Rect *box = &p->piece.box;
    p->x = (box->left + box->right) >> 1;
    p->width = box->right - box->left;
    p->y = box->bottom;
    p->height = box->bottom - box->top;
    p->anchor_x = 0;
    p->anchor_y = p->height << 7;
    p->z = 0xF000;
    if (p->piece.kind->flags == 40)
        p->z = 0x1B800;
    if (p->piece.kind->flags == 60) {
        if (p->width > 16) { // point taken from the bottom quarter of the image
            p->y = (box->bottom * 3 + box->top) >> 2;
            p->anchor_y /= 2;
        }
        p->z = 0;
    }
    return p;
}

// 0800CBA8
int place_scaled_piece(ScaledPiece *p) {
    if (!p->piece.shown || !contains(&MAP->camera, p->x, p->y))
        return 0;
    Point3 at = {p->x << 10, p->y << 10, p->z};
    int32_t visible, depth;
    Point screen;
    project(MAP, &at, &visible, &screen, &depth);
    if (!visible)
        return 0;
    p->scale = depth * 10 >> 12;
    if (p->scale < 128)
        p->scale = 128;
    p->screen_x = screen.x - bios_divide(p->anchor_x, p->scale) - p->width;
    if (p->screen_x >= 240 || p->screen_x < -(p->width << 1))
        return 0;
    p->screen_y = screen.y - bios_divide(p->anchor_y, p->scale) - p->height;
    if (p->screen_y >= 160 || p->screen_y < -(p->height << 1))
        return 0;
    p->piece.bottom = -depth;
    return 1;
}

// 0800CC6C
int draw_scaled_piece(const ScaledPiece *p, DrawList *out) {
    int n = out->count;
    if (n >= 16)
        return 0;
    Sprite *s = out->sprites++;
    Matrix *m = out->matrices++;
    out->count = n + 1;
    s->place =
        (at_point(p->piece.kind->attributes | 0x300, p->screen_x, p->screen_y) & ~(31u << 25)) |
        (uint32_t)n << 27 >> 2;
    s->tile = second_word(s->tile, p->piece.flags, p->piece.tile);
    m->cell[0].value = p->scale;
    m->cell[1].value = 0;
    m->cell[2].value = 0;
    m->cell[3].value = p->scale;
    return 0;
}

// 0800CD00
void load_scaled_group(const ScaledPiece *p) { load_piece(&p->piece, p->link.group); }

// 0800CD36
void take_scaled_group(ScaledPiece *p) { fill_scaled_group(p); }

// 0800CD52
int scaled_group_tile(ScaledPiece *p) {
    refill_scaled_group(p);
    return p->piece.tile;
}

// 0800CD78
ScaledPiece *create_scaled_piece(ScaledPiece *p, const PieceKind *kind, ScaledPiece *first,
                                 int number) {
    if (!p) {
        p = allocate(sizeof(ScaledPiece));
        if (!p)
            return 0;
    }
    create_scaled_base(p, kind, number);
    p->piece.methods = SCALED_TABLE;
    p->link.first = first;
    refill_scaled_group(first);
    p->piece.tile = first->piece.tile + p->piece.kind->tile;
    return p;
}

// 0800CDE8
SEPARATE void release_scaled_piece(ScaledPiece *p) { (void)p; }

// 0800CDEA
void restore_scaled_piece(ScaledPiece *p) {
    ScaledPiece *first = p->link.first;
    refill_scaled_group(first);
    p->piece.tile = first->piece.tile + p->piece.kind->tile;
}

// 0800CE1A
ScaledPiece *create_scaled_group(ScaledPiece *p, const PieceGroup *group) {
    if (!p) {
        p = allocate(sizeof(ScaledPiece));
        if (!p)
            return 0;
    }
    create_scaled_base(p, group->kinds, 0);
    p->piece.methods = SCALED_GROUP_TABLE;
    p->link.group = group;
    fill_scaled_group(p);
    return p;
}

// 0800CE5A
void destroy_scaled_group(ScaledPiece *p, int self) {
    destroy_piece(&p->piece, self, SCALED_GROUP_TABLE);
}

// 0800CE96
SEPARATE void release_scaled_group(ScaledPiece *p) { release_piece(&p->piece); }

// 0800CEAC
void restore_scaled_group(ScaledPiece *p) { refill_scaled_group(p); }

// 0800CED0
uintptr_t scaled_group_message(ScaledPiece *p, int kind, int32_t argument) {
    if (kind != 11)
        return piece_message(&p->piece, kind, argument);
    load_scaled_group(p);
    return 0;
}

// 0800CEF4
Piece *create_piece(Piece *p, const PieceKind *kind, int number) {
    if (!p) {
        p = allocate(sizeof(Piece));
        if (!p)
            return 0;
    }
    init_piece(p, kind, number);
    return p;
}

// 0800CF42
int flat_piece_visible(const Piece *p) { return p->shown && overlap(&p->box, &MAP->camera); }

// 0800CF7A
int draw_flat_piece(const Piece *p, DrawList *out) {
    const Point *view = &MAP->origin;
    put_sprite(out, at_point(p->kind->attributes, p->box.left - view->x, p->box.top - view->y),
               p->flags, p->tile);
    return 0;
}

// 0800CFE0
uintptr_t piece_message(Piece *p, int kind, int32_t argument) {
    return answer_piece(p, kind, argument);
}

// 0800D026
void load_flat_group(const FlatPiece *p) { load_piece(&p->piece, p->link.group); }

// 0800D05C
void take_flat_group(FlatPiece *p) { fill_flat_group(p); }

// 0800D078
int flat_group_tile(FlatPiece *p) {
    refill_flat_group(p);
    return p->piece.tile;
}

// 0800D09E
FlatPiece *create_flat_piece(FlatPiece *p, const PieceKind *kind, FlatPiece *first, int number) {
    if (!p) {
        p = allocate(sizeof(FlatPiece));
        if (!p)
            return 0;
    }
    init_piece(&p->piece, kind, number);
    p->piece.methods = FLAT_TABLE;
    p->link.first = first;
    refill_flat_group(first);
    p->piece.tile = first->piece.tile + p->piece.kind->tile;
    return p;
}

// 0800D128
SEPARATE void release_flat_piece(FlatPiece *p) { (void)p; }

// 0800D12A
void restore_flat_piece(FlatPiece *p) {
    FlatPiece *first = p->link.first;
    refill_flat_group(first);
    p->piece.tile = first->piece.tile + p->piece.kind->tile;
}

// 0800D15A
FlatPiece *create_flat_group(FlatPiece *p, const PieceGroup *group) {
    if (!p) {
        p = allocate(sizeof(FlatPiece));
        if (!p)
            return 0;
    }
    create_piece(&p->piece, group->kinds, 0);
    p->piece.methods = FLAT_GROUP_TABLE;
    p->link.group = group;
    fill_flat_group(p);
    return p;
}

// 0800D1BC
void destroy_flat_group(FlatPiece *p, int self) {
    destroy_piece(&p->piece, self, FLAT_GROUP_TABLE);
}

// 0800D1F8
SEPARATE void release_flat_group(FlatPiece *p) { release_piece(&p->piece); }

// 0800D20E
void restore_flat_group(FlatPiece *p) { refill_flat_group(p); }

// 0800D232
uintptr_t flat_group_message(FlatPiece *p, int kind, int32_t argument) {
    if (kind != 11)
        return answer_piece(&p->piece, kind, argument);
    load_flat_group(p);
    return 0;
}

// 0800D918
void load_still(const Still *s) {
    Canvas c;
    create_canvas(&c, s->picture->width, s->picture->height);
    unpack(s->picture->pixels, c.pixels);
    Rect area = {0, 0, s->picture->width, s->picture->height};
    area_to_tiles(&c, tile_address(s->sprite.tile), &area);
    destroy_canvas(&c, 0);
}

// 0800D960
Still *create_still(Still *s, const Picture *picture, const Point *at) {
    if (!s) {
        s = allocate(sizeof(Still));
        if (!s)
            return 0;
    }
    open_sprite(&s->sprite, picture->width * picture->height);
    s->sprite.methods = STILL_TABLE;
    s->picture = picture;
    s->attributes = picture->attributes;
    s->box = (Rect){at->x, at->y, at->x + picture->width, at->y + picture->height};
    s->sprite.bottom = s->box.bottom;
    load_still(s);
    ++STILL_COUNT;
    return s;
}

// 0800D9F0
void destroy_still(Still *s, int self) {
    s->sprite.methods = STILL_TABLE;
    --STILL_COUNT;
    s->sprite.methods = SPRITE_TABLE;
    if (s->sprite.tile != NO_TILE)
        free_tiles(ACTORS, s->sprite.tile);
    s->sprite.methods = ROOT_TABLE;
    if (self)
        RELEASE(s);
}

// 0800DA26
void place_on_ground(Point *out, const Picture *picture, const Point *at) {
    int x = at->x - (picture->width >> 1), y = at->y - picture->height;
    out->y = y;
    out->x = x;
}

// 0800DA3E
int place_still(Still *s) {
    s->screen.x = s->box.left - MAP->origin.x;
    s->screen.y = s->box.top - MAP->origin.y;
    return overlap(&s->box, &MAP->camera);
}

// 0800DAE6
void move_still(Still *s, const Point *at) {
    s->box = (Rect){at->x, at->y, at->x + s->picture->width, at->y + s->picture->height};
    s->sprite.bottom = s->box.bottom;
}

// 0800DB42
void retake_still(Still *s) {
    retake_sprite(s);
    load_still(s);
}

// 0800DB52
__attribute__((noipa)) int still_message(Still *s, int kind, int32_t argument) {
    (void)argument;
    if (kind == 11)
        load_still(s);
    return 0;
}

// 0800DB64
void opaque_bounds(Rect *out, const Still *s) {
    uint8_t pixels[4096] __attribute__((aligned(4)));
    const Rect *box = &s->box;
    Rect r = {box->right, box->bottom, box->left, box->top};
    int width = box->right - box->left, height = box->bottom - box->top;
    copy_bytes(pixels, tile_address(s->sprite.tile), width * height);
    opaque_half(&r, pixels, box->left, box->top, width, height);
    *out = r;
}
