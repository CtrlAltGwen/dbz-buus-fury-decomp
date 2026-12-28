// Select targets on screen, for Instant Transmission.
#include "../addresses.h"
#include <stdint.h>

typedef void (*Void1)(void *);
typedef void (*Void2)(void *, int);
typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;

// Touches: masks of the material.
typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;

typedef struct {
    uint32_t place, tile;
} Sprite; // attributes 0 and 1, then attribute 2
typedef struct {
    Sprite *sprites;
} DrawList; // +0: next free sprite

typedef struct {
    uintptr_t methods;
    int32_t order;             // +4
    uint8_t flags, pad9[3];    // +8
    uint16_t tile, tile_bytes; // +12
} Drawn;

typedef struct {
    int8_t dx, dy;
    uint8_t width, height;
    uint32_t attributes; // +4: attributes 0 and 1
    const void *pixels;  // +8
} Picture;

typedef struct {
    Drawn drawn;
    uint8_t unknown10[16];
    Point screen;            // +20
    const Picture *shown;    // +28: image in video memory
    Point place;             // +2C: on the map, in pixels
    const Picture *pictures; // +34
    uint32_t time;           // +38
} TargetMark;

typedef struct {
    TargetMark mark;
    Point place; // +3C: 1/256 pixel
    Point speed; // +44
} TargetCursor;

// Possible target: an actor (message 25) or a zone (08012846).
typedef struct {
    Rect box;
    int32_t taken;
    uint32_t kind;
    void *object;
} Target;

typedef struct {
    int32_t count;
    Target entries[16];
} TargetList;
typedef struct {
    int32_t count;
    struct {
        uint32_t kind;
        void *object;
    } entries[];
} ChosenList;

typedef struct {
    uintptr_t methods;
    int32_t left;          // +4: targets still to be chosen
    TargetCursor *cursor;  // +8: removed once all is selected
    TargetList targets;    // +0C
    ChosenList *chosen;    // +1D0: provided by the caller
    int32_t mark_count;    // +1D4: cursor included
    TargetMark *marks[10]; // +1D8
} TargetChoice;

typedef struct {
    int32_t count;
    void *zones[48]; // +4
    uint32_t unknownc4;
    int32_t changes; // +C8: increases with each list load
} ZoneList;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, slot)                                                                 \
    ((type)(*(uintptr_t *)(object) + *(uintptr_t *)(*(uintptr_t *)(object) + (slot))))

#define KEYS ((const volatile Keys *)RAM_input)
enum { KEY_A = 1, KEY_B = 2, KEY_RIGHT = 16, KEY_LEFT = 32, KEY_UP = 64, KEY_DOWN = 128 };
#define SPRITE_TILES (MEM_VRAM + 0x10000)       // sprite tiles, 32 bytes each
#define VIEW ((const Rect *)(RAM_display + 24)) // part of the map shown, in pixels
#define ACTORS ((void *)RAM_actors)
#define ZONES ((ZoneList *)RAM_zones)

// Three animations of four 16 × 16 images; only the high half is drawn.
#define CURSOR_PICTURES ((const Picture *)DATA_cursor_pictures)

#define CHOSEN_PICTURES ((const Picture *)DATA_chosen_pictures)
#define THIRD_PICTURES ((const Picture *)DATA_third_pictures)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define COPY_BYTES(to, from, bytes)                                                                \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)((uintptr_t)(to), from, bytes)
#define APPEND_ACTOR(a) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, a)
#define REMOVE_ACTOR(a) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, a)
#define DRAW_ACTORS() CALL(Void1, ROM_draw_actors)(ACTORS)
#define SHOW_ACTORS() CALL(Void1, ROM_show_actors)(ACTORS)
#define BROADCAST(event, data)                                                                     \
    CALL(void (*)(void *, int, void *), ROM_broadcast_event)(ACTORS, event, data)
#define LIST_ZONE_TARGETS(targets)                                                                 \
    CALL(void (*)(ZoneList *, TargetList *), ROM_list_zone_targets)(ZONES, targets)
#define TAKE_TILES(bytes) CALL(int (*)(void *, int), ROM_take_tiles)(ACTORS, bytes)
#define MAKE_TILE_ROOM(bytes) CALL(void (*)(void *, int), ROM_make_tile_room)(ACTORS, bytes)
TargetCursor *create_target_cursor(TargetCursor *c, const Point *at);
TargetMark *create_target_mark(TargetMark *m, const Point *at);
void mark_as_chosen(TargetMark *m);

ALWAYS void add_mark(TargetChoice *s, void *mark) { s->marks[s->mark_count++] = mark; }

// Forget the cursor, without removing it from the display.
ALWAYS void forget_cursor(TargetChoice *s) {
    int i = 0;
    while (i < s->mark_count && s->marks[i] != &s->cursor->mark)
        i++;
    if (i >= s->mark_count)
        i = -1; // never the case: the cursor is added first
    int after = --s->mark_count - i;
    if (after)
        COPY_BYTES(&s->marks[i], &s->marks[i + 1], after * 4);
}

// First free target under the cursor, or zero.
ALWAYS Target *target_under(TargetChoice *s, Point at) {
    for (int i = 0; i < s->targets.count; i++) {
        Target *t = &s->targets.entries[i];
        if (at.x >= t->box.left && at.x < t->box.right && at.y >= t->box.top &&
            at.y < t->box.bottom && !t->taken)
            return t;
    }
    return 0;
}

ALWAYS void upload_picture(const TargetMark *m) {
    COPY_BYTES(SPRITE_TILES + m->drawn.tile * 32, m->shown->pixels,
               m->shown->width * m->shown->height);
}

// Four images, four game images each.
ALWAYS void animate_mark(TargetMark *m) {
    m->time++;
    const Picture *p = &m->pictures[m->time >> 2 & 3];
    if (m->shown == p)
        return;
    m->shown = p;
    upload_picture(m);
}

ALWAYS void put_sprite(Sprite *s, uint32_t attributes, int x, int y, unsigned tile) {
    s->place = (attributes & 0xfe00ff00) | (x & 0x1ff) << 16 | (y & 0xff);
    s->tile = (s->tile & 0xfffff000) | (tile & 0x3ff);
}

// Keep a co-ordinate between two edges; on one edge, the speed falls.
ALWAYS void keep_between(int32_t *at, int32_t *fine, int32_t *speed, int low, int high) {
    if (*at < low) {
        *at = low;
        *fine = low << 8;
        *speed = 0;
    }
    if (*at > high) {
        *at = high;
        *fine = high << 8;
        *speed = 0;
    }
}

// 080220D8
TargetChoice *create_target_choice(TargetChoice *s, const Point *start, ChosenList *chosen,
                                   int left) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return s;
    s->methods = TABLE_TargetChoice;
    s->targets.count = 0;
    s->chosen = chosen;
    s->mark_count = 0;
    s->left = left;
    s->cursor = create_target_cursor(0, start);
    APPEND_ACTOR(s->cursor);
    add_mark(s, s->cursor);
    BROADCAST(25, &s->targets);
    LIST_ZONE_TARGETS(&s->targets);
    return s;
}

// 0802214A
void enter_target_choice(TargetChoice *s) { (void)s; }

// 0802214C
void leave_target_choice(TargetChoice *s) {
    for (int i = 0; i < s->mark_count; i++)
        REMOVE_ACTOR(s->marks[i]);
    if (s)
        METHOD(Void2, s, 0)(s, 1);
}

// 08022186
void show_target_choice(TargetChoice *s) {
    Target *t = s->left ? target_under(s, s->cursor->mark.place) : 0;
    if (t) {
        t->taken = 1;
        int n = s->chosen->count++;
        s->chosen->entries[n].object = t->object;
        s->chosen->entries[n].kind = t->kind;
        Point middle = {(t->box.left + t->box.right) >> 1, (t->box.top + t->box.bottom) >> 1};
        TargetMark *mark = create_target_mark(0, &middle);
        mark_as_chosen(mark);
        APPEND_ACTOR(mark);
        add_mark(s, mark);
        if (!--s->left) {
            forget_cursor(s);
            REMOVE_ACTOR(s->cursor);
        }
    }
    for (int i = 0; i < s->mark_count; i++)
        METHOD(Void1, s->marks[i], 8)(s->marks[i]);
    DRAW_ACTORS();
}

// 080222C2
int finish_target_choice(TargetChoice *s) {
    (void)s;
    SHOW_ACTORS();
    return !(KEYS->held & KEY_B);
}

// 080222E0
TargetMark *create_target_mark(TargetMark *m, const Point *at) {
    if (!m && !(m = ALLOCATE(sizeof *m)))
        return m;
    int bytes = CURSOR_PICTURES->width * CURSOR_PICTURES->height;
    m->drawn.tile_bytes = bytes;
    m->drawn.methods = TABLE_TiledSprite; // Mother class, during the reservation of tiles
    int tile = TAKE_TILES(bytes);
    if (tile == -1) {
        MAKE_TILE_ROOM(bytes);
        tile = TAKE_TILES(bytes);
    }
    m->drawn.tile = tile;
    m->drawn.flags = 8;
    m->shown = CURSOR_PICTURES;
    upload_picture(m);
    m->drawn.methods = TABLE_TargetMark;
    m->place = *at;
    m->pictures = m->shown;
    m->time = 0;
    return m;
}

// 08022368
void mark_as_chosen(TargetMark *m) { m->pictures = CHOSEN_PICTURES; }

// 0802236E
void mark_as_cursor(TargetMark *m) { m->pictures = CURSOR_PICTURES; }

// 08022376
void mark_as_third(TargetMark *m) { m->pictures = THIRD_PICTURES; }

// 0802237C.
void tick_target_mark(TargetMark *m) { animate_mark(m); }

// 080223B2
int draw_target_mark(TargetMark *m, DrawList *list) {
    enum { FLIPPED = 1 << 29 };
    const Picture *p = m->shown;
    m->screen.x = m->place.x - VIEW->left - p->dx;
    m->screen.y = m->place.y - VIEW->top - p->dy;
    Sprite *s = list->sprites;
    put_sprite(&s[0], p->attributes, m->screen.x, m->screen.y, m->drawn.tile);
    put_sprite(&s[1], p->attributes | FLIPPED, m->screen.x, m->screen.y + p->height, m->drawn.tile);
    list->sprites = s + 2;
    return 0;
}

// 08022470
TargetCursor *create_target_cursor(TargetCursor *c, const Point *at) {
    if (!c && !(c = ALLOCATE(sizeof *c)))
        return c;
    create_target_mark(&c->mark, at);
    c->mark.drawn.methods = TABLE_TargetCursor;
    c->place.x = at->x << 8;
    c->place.y = at->y << 8;
    c->speed.x = 0;
    c->speed.y = 0;
    return c;
}

// 080224AE
void tick_target_cursor(TargetCursor *c) {
    animate_mark(&c->mark);
    c->speed.x = (c->speed.x * 3 << 8) / 1024;
    c->speed.y = (c->speed.y * 3 << 8) / 1024;
    if (KEYS->held & KEY_LEFT)
        c->speed.x -= 256;
    if (KEYS->held & KEY_RIGHT)
        c->speed.x += 256;
    if (KEYS->held & KEY_UP)
        c->speed.y -= 256;
    if (KEYS->held & KEY_DOWN)
        c->speed.y += 256;
    c->place.x += c->speed.x;
    c->place.y += c->speed.y;
    c->mark.place.x = c->place.x >> 8;
    c->mark.place.y = c->place.y >> 8;
    Rect view = *VIEW;
    keep_between(&c->mark.place.x, &c->place.x, &c->speed.x, view.left, view.right);
    keep_between(&c->mark.place.y, &c->place.y, &c->speed.y, view.top, view.bottom);
}
