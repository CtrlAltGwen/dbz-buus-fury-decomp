// Actor Manager: list, drawing order, tiles.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Manager Manager;

typedef struct {
    int32_t count;
    void *items[128];
} List;

typedef struct {
    int32_t count;
    void *items[32];
} ShortList;

// Tile range, in blocks of 64 bytes; 255 = none.
typedef struct {
    uint8_t used, pad;
    uint16_t start, size;   // +2, +4
    uint8_t after, before;  // +6, +7
    uint8_t next, previous; // +8, +9
} Range;

struct Manager {
    uint8_t free;   // +0: first beaches free and unused
    uint8_t unused; // +1: first beaches free and unused
    uint8_t unknown2[2];
    List actors;        // +4
    List drawn;         // +520: actors drawn in this image
    List waiting;       // +1036: actors who have returned their tiles
    ShortList timed;    // +1552: metered objects (+4)
    Range ranges[138];  // +1684
    Manager *saved;     // +3064: copy of this object
    void *saved_sounds; // +3068: current sounds
    uint8_t owner[512]; // +3072: range taken starting at this block
};
_Static_assert(sizeof(Manager) == 3584, "Manager");

typedef void (*Void1)(void *);
typedef int (*Int1)(void *);
typedef int (*Int2)(void *, void *);

// Meter object: +4 ready, +8 destruction, +12 action.
typedef struct {
    uintptr_t methods;
    int32_t left;
} Timed;

// Common heading of sprites.
typedef struct {
    uintptr_t methods;
    uint32_t unknown4[2];
    uint16_t tile, bytes; // +12, +14
} Sprite;

// Tiles shared between several objects, counted per user.
typedef struct {
    uint8_t users, unused;
    int16_t tile;
} SharedTile;

// An object that retains shared tiles while it exists, 24 bytes.
typedef struct {
    uintptr_t methods;
    uint32_t unknown4[2];
    SharedTile *tiles; // +12
    const void *image;
    unsigned bytes; // +20
} TileHolder;

// Animation image: signed offset, size, OAM attributes, pixels.
typedef struct {
    int8_t dx, dy;
    uint8_t width, height;
    uint32_t attributes;    // +4: attributes 0 and 1 of the OAM
    const uint32_t *pixels; // +8: null word then raw pixels, otherwise compressed
} Frame;

// Effect attached to an actor; the following effects form a chain.
typedef struct Effect {
    uintptr_t methods;
    struct Effect *next;
} Effect;

struct Actor {
    uintptr_t methods;              // +0
    int32_t bottom;                 // +4: bottom of the picture in the world
    uint8_t flags, pad9[3];         // +8: bits 4 and 5 = OAM priority
    uint16_t tile, tile_bytes;      // +12, +14
    uint8_t direction, pad17;       // +16
    uint16_t timer;                 // +18: images passed in the state
    uint16_t frame, pad22;          // +20
    void *state;                    // +24: current condition (methods object)
    void *motion;                   // +28
    const Frame *shown;             // +32: Last image uploaded
    const uint8_t *dictionary;      // +36: if not zero, pixels in second compressed format
    const uint8_t *remap;           // +40: Index conversion table
    const uint8_t *base_dictionary; // +44: dictionary of origin
    uintptr_t vram;                 // +48
    uintptr_t source;               // +52
    uint32_t bytes;                 // +56
    const Frame *current;           // +60
    int32_t screen_x, screen_y;     // +64, +68
    const uint8_t *sheet;           // +72: character profile (boxes in +12, animations)
    const Frame *const *animations; // +76: a list of images by direction
    uint8_t mapped[256];            // +80: dictionary after conversion
    Effect *child;                  // +336: current effect
    uint8_t size[4];                // +340: ground right-of-way, for can_stand
    int32_t x256, y256;             // +344, +348: position in 1/256 of pixel
    uint8_t strength, power, endurance, modifiers[2], pad357[3];
    int32_t vulnerable;             // +360
    int32_t neutral;                // +364: 1 after init_neutral
    int32_t hit_time;               // +368: Last damage displayed
    struct Number *hit_number;      // +372
    int32_t heal_time;              // +376
    struct Number *heal_number;     // +380
    void *controller;               // +384
    uint32_t form_timer;            // +388
    int32_t walk_speed, dash_speed; // +392, +396
    int32_t reset[4];               // +400: reset to zero at player creation
};

typedef int (*Int3)(void *, int, void *);

typedef struct {
    uint32_t *oam;  // OAM buffer (08072824)
    uint8_t *sound; // audible motor (030026BC (LoG2)), track in +0x5C4
    Manager *manager;
} Engine;

typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;
#define CALL(type, address) ((type)(address))
#define ALLOC(size) CALL(void *(*)(unsigned), ROM_allocate_block | 1)(size)
#define FREE(block) CALL(Void1, ROM_free_block | 1)(block)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_block | 1)(to, from, bytes)
#define COPY_WORDS(to, from, bytes)                                                                \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_words | 1)(to, from, bytes)
#define FILL_WORDS(to, value, bytes)                                                               \
    CALL(void (*)(void *, uint32_t, unsigned), ROM_fill_words | 1)(to, value, bytes)
#define NONE 255
#define RANGES 138
#define MANAGER ((Manager *)RAM_actors)
#define OAM ((uint32_t *)RAM_oam)
#define SOUND_CHANNELS ((void *)(RAM_sound + 0x5c4))
#define RELEASE_TILES(tile) CALL(void (*)(Manager *, int), ROM_free_tiles | 1)(MANAGER, tile)
#define TAKE_TILES(bytes) CALL(int (*)(Manager *, int), ROM_take_tiles | 1)(MANAGER, bytes)
#define LARGEST_FREE(m) CALL(int (*)(const Manager *), ROM_largest_free_tiles | 1)(m)
#define ERASE(list, index) CALL(void (*)(void *, int), ROM_erase_from_list | 1)(list, index)
#define BROADCAST(m, kind)                                                                         \
    CALL(int (*)(Manager *, int, void *), ROM_broadcast_event | 1)(m, kind, 0)
#define EMPTY_ACTOR RAM_empty_actor // neutral objects of free cells
#define EMPTY_TIMED RAM_empty_timed

#define ACQUIRE_SHARED(tiles, image, bytes)                                                        \
    CALL(void (*)(SharedTile *, const void *, unsigned), ROM_acquire_shared_tiles | 1)             \
    (tiles, image, bytes)

#define ENGINE ((const Engine *)DATA_engine)
#define FAST __attribute__((optimize("O2")))
void make_tile_room(Manager *m, int bytes);

static inline uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const int32_t *)(table + offset);
}

static inline void append(List *list, void *item) { list->items[list->count++] = item; }

static inline void show(Manager *m) {
    CALL(Void1, ROM_show_sprites | 1)(OAM);
    for (int i = m->drawn.count - 1; i >= 0; i--) {
        void *actor = m->drawn.items[i];
        CALL(Void1, method(actor, 20))(actor);
    }
    m->drawn.count = 0;
}

static inline int take_or_make(int bytes) {
    int tile = TAKE_TILES(bytes);
    if (tile == -1) {
        make_tile_room(MANAGER, bytes);
        tile = TAKE_TILES(bytes);
    }
    return tile;
}

static inline void release_shared(SharedTile *t) {
    if (--t->users || (uint16_t)t->tile == 0xffff)
        return;
    RELEASE_TILES(t->tile);
    t->tile = -1;
}

// Remove a counter object that has reached zero, then run (+12) and destroy (+8).
static inline void fire_timed(ShortList *list, int i) {
    Timed *object = list->items[i];
    int left = --list->count - i;
    if (left)
        COPY_WORDS(&list->items[i], &list->items[i + 1], left * 4);
    CALL(Void1, method(object, 12))(object);
    CALL(Void1, method(object, 8))(object);
}

static inline void destroy_all(void *list, unsigned slot) {
    List *l = list;
    for (int i = l->count - 1; i >= 0; i--) {
        void *object = l->items[i];
        CALL(Void1, method(object, slot))(object);
    }
}

static int find(const List *list, const void *item) {
    for (int i = 0; i < list->count; i++)
        if (list->items[i] == item)
            return i;
    return -1;
}

static int count_list(const List *list, int kind, void *arg) {
    int total = 0;
    for (int i = list->count - 1; i >= 0; i--) {
        void *actor = list->items[i];
        if (CALL(Int3, method(actor, 36))(actor, kind, arg))
            total++;
    }
    return total;
}

static inline void swap_actors(Actor **a, Actor **b) {
    Actor *temp = *a;
    *a = *b;
    *b = temp;
}

// 0801142A
void free_tiles(Manager *m, int tile) {
    const uintptr_t unlink = ROM_unlink_range | 1, push = ROM_push_free_range | 1,
                    drop = ROM_drop_range | 1, merge = ROM_merge_ranges | 1;
    typedef void (*Edit)(Manager *, int);
    unsigned index = m->owner[tile >> 1];
    Range *r = &m->ranges[index];
    r->used = 0;
    unsigned next = r->after, last = r->before;
    Range *after = next == NONE ? 0 : &m->ranges[next],
          *before = last == NONE ? 0 : &m->ranges[last];

    if (before &&
        !before->used) { // the previous range absorbs this one, and the next if it is free
        if (after && !after->used) {
            CALL(Edit, unlink)(m, next);
            before->size += r->size + after->size;
            before->after = after->after;
            if (after->after != NONE)
                m->ranges[after->after].before = r->before;
            CALL(Edit, drop)(m, r->after);
        } else {
            before->size += r->size;
            before->after = r->after;
            if (after)
                after->before = r->before;
        }
        CALL(Edit, drop)(m, index);
    } else if (after && !after->used) {
        CALL(void (*)(Manager *, int, int), merge)(m, index, next);
    } else if (after || before) {
        CALL(Edit, push)(m, index);
    } else { // unique range: all memory
        m->free = index;
        r->next = NONE;
        r->previous = NONE;
    }
}

// 0801157E
void show_actors(Manager *m) { show(m); }

// 080115B0
// The original unfolds here the first level of 080531A4.
void draw_actors(Manager *m) {
    struct {
        uint32_t *next, *start;
        int32_t matrices;
    } oam;
    List seen;
    seen.count = 0;
    for (int i = m->actors.count - 1; i >= 0; i--) {
        void *actor = m->actors.items[i];
        if (CALL(Int1, method(actor, 12))(actor))
            append(&seen, actor);
    }
    if (seen.count > 1)
        CALL(void (*)(void **, void **), ROM_sort_visible_actors | 1)
        (seen.items, seen.items + seen.count - 1);
    CALL(Void1, ROM_hide_sprites | 1)(OAM);
    oam.next = OAM;
    oam.start = OAM;
    oam.matrices = 0;
    for (int i = 0; i < seen.count; i++)
        if (CALL(Int2, method(seen.items[i], 16))(seen.items[i], &oam))
            append(&m->drawn, seen.items[i]);
}

// 08011732
void make_tile_room(Manager *m, int bytes) {
    if (LARGEST_FREE(m) >= bytes)
        return;
    int urgency = 0;
    do {
        for (int i = m->actors.count - 1; i >= 0; i--) {
            void *actor = m->actors.items[i];
            int answer = CALL(int (*)(void *, int), method(actor, 24))(actor, urgency);
            if (answer == 1) {
                CALL(Void1, method(actor, 4))(actor);
            } else if (answer == 2) {
                CALL(Void1, method(actor, 28))(actor);
                append(&m->waiting, actor);
            } else {
                continue;
            }
            ERASE(&m->actors, i);
            if (urgency >= 11 && LARGEST_FREE(m) >= bytes)
                break;
        }
        urgency++;
    } while (LARGEST_FREE(m) < bytes);
    draw_actors(m);
    show(m);
}

// 08011818
void retake_tiles(Sprite *s) { s->tile = take_or_make(s->bytes); }

// 0801183E
void resize_tiles(Sprite *s, int bytes) {
    s->bytes = bytes;
    if (s->tile == 0xffff)
        return;
    RELEASE_TILES(s->tile);
    s->tile = take_or_make(s->bytes);
}

// 08011874
TileHolder *create_tile_holder(TileHolder *h, SharedTile *tiles, const void *image,
                               unsigned bytes) {
    h->tiles = tiles;
    h->image = image;
    h->bytes = bytes;
    h->methods = TABLE_TileHolder;
    ACQUIRE_SHARED(tiles, image, bytes);
    return h;
}

// 08011890
void change_tile_holder(TileHolder *h, SharedTile *tiles, const void *image, unsigned bytes) {
    release_shared(h->tiles);
    h->tiles = tiles;
    h->image = image;
    h->bytes = bytes;
    ACQUIRE_SHARED(tiles, image, bytes);
}

// 080118D4
int tile_holder_message(TileHolder *h, int kind) {
    if (kind == 10)
        release_shared(h->tiles);
    else if (kind == 11)
        ACQUIRE_SHARED(h->tiles, h->image, h->bytes);
    return 0;
}

// 0801192C
void erase_actor(Manager *m, int index) {
    ERASE(&m->actors, index);
    m->actors.items[m->actors.count] = (void *)EMPTY_ACTOR;
}

// 08011A1E
void tick_actors(Manager *m) {
    for (int i = m->timed.count - 1; i >= 0; i--) {
        Timed *object = m->timed.items[i];
        if (--object->left == 0)
            fire_timed(&m->timed, i);
    }
    for (int i = m->actors.count - 1; i >= 0; i--) {
        void *actor = m->actors.items[i];
        CALL(Void1, method(actor, 8))(actor);
    }
}

// 08011AA0
void tick_timed(Manager *m) {
    for (int i = m->timed.count - 1; i >= 0; i--) {
        Timed *object = m->timed.items[i];
        if (CALL(Int1, method(object, 4))(object) && --object->left == 0)
            fire_timed(&m->timed, i);
    }
}

// 08011B04
void clear_actors(Manager *m) {
    destroy_all(&m->actors, 4);
    destroy_all(&m->waiting, 4);
    destroy_all(&m->timed, 8);
    FILL_WORDS(m->actors.items, EMPTY_ACTOR, sizeof(m->actors.items));
    FILL_WORDS(m->drawn.items, EMPTY_ACTOR, sizeof(m->drawn.items));
    FILL_WORDS(m->waiting.items, EMPTY_ACTOR, sizeof(m->waiting.items));
    FILL_WORDS(m->timed.items, EMPTY_TIMED, sizeof(m->timed.items));
    m->actors.count = 0;
    m->drawn.count = 0;
    m->waiting.count = 0;
    m->timed.count = 0;
    FILL_WORDS(m->ranges, 0xffffffff, sizeof(m->ranges));
    m->ranges[0].used = 0;
    m->ranges[0].start = 0;
    m->ranges[0].size = 512;
    for (int i = 1; i < RANGES; i++) {
        m->ranges[i].after = i + 1;
        m->ranges[i].before = i - 1;
    }
    m->ranges[1].before = NONE;
    m->ranges[RANGES - 1].after = NONE;
    m->free = 0;
    m->unused = 1;
}

// 08011D36
void purge_timed(Manager *m) {
    ShortList kept;
    kept.count = 0;
    FILL_WORDS(kept.items, EMPTY_TIMED, sizeof(kept.items));
    for (int i = 0; i < m->timed.count; i++) {
        void *object = m->timed.items[i];
        if (CALL(Int1, method(object, 4))(object))
            CALL(Void1, method(object, 8))(object);
        else
            kept.items[kept.count++] = object;
    }
    COPY(&m->timed, &kept, sizeof(kept));
}

// 08011DB4
void suspend_actors(Manager *m) {
    BROADCAST(m, 10);
    purge_timed(m);
    m->saved_sounds = CALL(void *(*)(void *), ROM_suspend_effects | 1)(SOUND_CHANNELS);
    Manager *copy = ALLOC(sizeof(Manager));
    if (copy)
        COPY(copy, m, sizeof(Manager));
    m->saved = copy;
    m->timed.count = 0;
    m->actors.count = 0;
    m->waiting.count = 0;
    clear_actors(m);
}

// 08011E0E
void restore_actors(Manager *m) {
    for (int i = 0; i < m->timed.count; i++) {
        ShortList *timed = &m->saved->timed;
        timed->items[timed->count++] = m->timed.items[i];
    }
    m->timed.count = 0;
    clear_actors(m);
    Manager *copy = m->saved;
    COPY(m, copy, sizeof(Manager));
    FREE(copy);
    CALL(void (*)(void *, void *), ROM_resume_effects | 1)(SOUND_CHANNELS, m->saved_sounds);
    BROADCAST(m, 11);
}

// 08011EC8
// it gives the index -1 to 0804FE54, like the ROM.
void suspend_actor(Manager *m, void *actor) {
    int index = -1;
    for (int i = 0; i < m->actors.count; i++)
        if (m->actors.items[i] == actor) {
            index = i;
            break;
        }
    CALL(Void1, method(actor, 28))(actor);
    ERASE(&m->actors, index);
    append(&m->waiting, actor);
}

// 08011346
void push_free_range(Manager *m, int index) {
    Range *r = &m->ranges[index];
    r->used = 0;
    r->previous = NONE;
    unsigned head = m->free;
    r->next = head;
    if (head != NONE)
        m->ranges[head].previous = index;
    m->free = index;
}

// 0801137C
void drop_range(Manager *m, int index) {
    Range *r = &m->ranges[index];
    r->used = NONE;
    r->before = NONE;
    unsigned head = m->unused;
    r->after = head;
    if (head != NONE)
        m->ranges[head].before = index;
    m->unused = index;
}

// 080113B0
void merge_ranges(Manager *m, int index, int next) {
    Range *r = &m->ranges[index], *n = &m->ranges[next];
    r->size += n->size;
    r->after = n->after;
    if (n->after != NONE)
        m->ranges[n->after].before = index;
    r->previous = n->previous;
    if (n->previous != NONE)
        m->ranges[n->previous].next = index;
    else
        m->free = index;
    r->next = n->next;
    if (n->next != NONE)
        m->ranges[n->next].previous = index;
    drop_range(m, next);
}

// 08011200
void unlink_range(Manager *m, int index) {
    const Range *r = &m->ranges[index];
    if (r->previous == NONE)
        m->free = r->next;
    else
        m->ranges[r->previous].next = r->next;
    if (r->next != NONE)
        m->ranges[r->next].previous = r->previous;
}

// 08011568
void free_sprite_tiles(Actor *a) {
    free_tiles(ENGINE->manager, a->tile);
    a->tile = 0xffff;
}

// 0801124C
FAST int take_tiles(Manager *m, int bytes) {
    int size = bytes >> 6, best_size = 0x7fffffff;
    unsigned best = NONE, index = m->free;
    if (index == NONE)
        return -1;
    Range *r;
    do {
        r = &m->ranges[index];
        int n = r->size;
        if (n < best_size) {
            if (n == size) {
                best = index;
                goto whole;
            }
            if (n > size) {
                best = index;
                best_size = n;
            }
        }
        index = r->next;
    } while (index != NONE);
    if (best == NONE)
        return -1;
    r = &m->ranges[best];
    unsigned fresh = m->unused;
    if (fresh == NONE) { // more descriptor: the whole range
    whole:
        r->used = 1;
        unlink_range(m, best);
        m->owner[r->start] = best;
        return r->start * 2;
    }
    Range *f = &m->ranges[fresh];
    unsigned head = f->after;
    m->unused = head;
    if (head != NONE)
        m->ranges[head].before = NONE;
    f->before = best;
    f->after = r->after;
    if (r->after != NONE)
        m->ranges[r->after].before = fresh;
    r->after = fresh;
    r->size -= size;
    f->used = 1;
    f->start = r->start + r->size;
    f->size = size;
    m->owner[f->start] = fresh;
    return f->start * 2;
}

// 0801191A
void append_actor(Manager *m, void *actor) { append(&m->actors, actor); }

// 08011944
void remove_actor(Manager *m, void *actor) {
    List *list = &m->actors;
    int index = find(list, actor);
    if (index == -1) {
        list = &m->waiting;
        index = find(list, actor);
    }
    ERASE(list, index);
    list->items[list->count] = (void *)EMPTY_ACTOR;
    CALL(Void1, method(actor, 4))(actor);
}

// 080119BC
void replace_actor(Manager *m, void *old, void *actor) {
    int index = find(&m->actors, old);
    if (index != -1) {
        m->actors.items[index] = actor;
        return;
    }
    ERASE(&m->waiting, find(&m->waiting, old));
    append(&m->actors, actor);
}

// 080116FC
int largest_free_tiles(const Manager *m) {
    if (m->actors.count == 128)
        return 0;
    int best = 0;
    for (unsigned i = m->free; i != NONE; i = m->ranges[i].next)
        if (m->ranges[i].size > best)
            best = m->ranges[i].size;
    return best << 6;
}

// 08011CCA
int count_event(Manager *m, int kind, void *arg) {
    int total = count_list(&m->actors, kind, arg);
    return total + count_list(&m->waiting, kind, arg);
}

// 08011E94
void resume_actors(Manager *m) {
    for (int i = m->waiting.count - 1; i >= 0; i--) {
        void *actor = m->waiting.items[i];
        append(&m->actors, actor);
        CALL(Void1, method(actor, 32))(actor);
    }
    m->waiting.count = 0;
}

// The comparison covers all +8 byte, including OAM-off-priority bits.
int actor_draws_after(Actor *const *a, Actor *const *b) {
    if ((*a)->flags != (*b)->flags)
        return (*a)->flags > (*b)->flags;
    return (*a)->bottom < (*b)->bottom;
}

// Both terminals are included. Keep the exchanges of the original sorting even for the equal
// keys, because the order of the superimposed sprites is visible.
__attribute__((optimize("O2"))) void sort_visible_actors(Actor **first, Actor **last) {
    while (first < last) {
        Actor **middle = first + (last - first) / 2;
        if (actor_draws_after(middle, first))
            swap_actors(middle, first);
        if (actor_draws_after(first, last))
            swap_actors(first, last);
        if (middle == first)
            return;

        Actor **left = first, **right = last;
        for (;;) {
            while (actor_draws_after(right, first))
                --right;
            do
                ++left;
            while (left < right && actor_draws_after(first, left));
            if (left >= right)
                break;
            swap_actors(left, right);
            --right;
        }
        swap_actors(first, right);

        // Only the smallest partition uses an additional stack level.
        if (right - first < last - right) {
            if (right - first > 1)
                sort_visible_actors(first, right - 1);
            first = right + 1;
        } else {
            if (last - right > 1)
                sort_visible_actors(right + 1, last);
            last = right - 1;
        }
    }
}

Point *add_points(Point *out, const Point *a, const Point *b) {
    *out = (Point){a->x + b->x, a->y + b->y};
    return out;
}

Rect *translate_rect(Rect *out, const Rect *rect, const Point *delta) {
    *out = (Rect){rect->left + delta->x, rect->top + delta->y, rect->right + delta->x,
                  rect->bottom + delta->y};
    return out + 1;
}
