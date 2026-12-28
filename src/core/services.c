// Memory allocation, random numbers and shared services.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Voice Voice;

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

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

typedef int (*Int1)(void *);

// Source: table of methods, then clean data.
typedef struct {
    uintptr_t methods;
    union {
        uint8_t value;
        int32_t last;
    };
} Source;

// Block of the heap: 16 bit links, in words since 02000000; size in words, without header.
typedef struct {
    uint16_t next, size, previous;
    uint8_t used, pad7;
    uint16_t next_free, previous_free; // +8: only when the block is free
} Block;

// Scenes (03000F90): active scene, past images, stack of suspended scenes. Methods: +4 input, +8
// output, +12 image, +16 frame return, +20 result.
typedef struct {
    void *current;
    uint32_t frames;
    int32_t depth;
    void *suspended[]; // +12
} Scenes;

// Compressed data: format, size, and content.
typedef struct {
    int32_t kind, size;
    uint8_t data[];
} Packed;

// Sample: loop terminals and frequency.
typedef struct {
    uint32_t data;
    uint8_t mode, pad5;
    uint16_t start, end, rate; // +6
} Sample;

struct Voice {
    int32_t position, step; // 1/16384 d
    uint32_t data;          // +8
    uint16_t left, right;   // +12: volumes
    uint8_t changes;        // +16: 1 active, 2 frequency, 4 starting, 8 sample, 16 volume
    uint8_t mode;           // +17: 1 loop, 2 round trip, 4 back
    uint8_t volume;         // +18
    int8_t pan;             // +19
    uint16_t rate, pad22;   // +20
    uintptr_t mix;          // +24
    int32_t speed;          // +28: absolute step value
    int32_t start, end;     // +32
    const Sample *sample;   // +40
    uint8_t *owner;         // +44
    uint32_t pitch;         // +48
    uint8_t master;         // +52
};

#define CALL(type, address) ((type)(address))

// Keep a value in its registry: otherwise, CCG folds addresses and constants.
#define KEEP(value) __asm__ volatile("" : "+r"(value))

// Same value, without CCG knowing which one.
#define SAME(value)                                                                                \
    ({                                                                                             \
        KEEP(value);                                                                               \
        value;                                                                                     \
    })

// GCC options for functions set to the exact place of the original: loops as written, then
// scripts in the order of text.
#define LOOPS                                                                                      \
    __attribute__((optimize("no-ivopts", "no-tree-loop-optimize", "no-schedule-insns2", "no-gcse", \
                            "no-tree-pre", "no-tree-fre", "no-tree-dominator-opts", "no-tree-ch",  \
                            "no-tree-sink", "no-reorder-blocks")))

#define PLACED                                                                                     \
    __attribute__((noinline,                                                                       \
                   optimize("Os", "no-store-merging", "no-schedule-insns2", "no-reorder-blocks",   \
                            "no-tree-fre", "no-tree-pre", "no-tree-dominator-opts", "no-gcse")))

#define HEAP ((Block *)(MEM_EWRAM + 0x800))
#define FREE_BLOCKS (*(Block **)RAM_free_blocks)
#define BLOCK(link) ((Block *)(MEM_EWRAM + (link) * 4))
#define LINK(block) ((uint16_t)((uintptr_t)(block) >> 2))
#define SCENES ((volatile Scenes *)RAM_scenes)
#define NO_SCENE ((void *)RAM_no_scene) // empty scene, during the changes

// Mixture count samples; 08046AA6 contains "bx r3".
#define MIX(count)                                                                                 \
    CALL(void (*)(Voice *, uint32_t *, int, uintptr_t), (ROM_call_via_r3 | 1))                     \
    (v, out, count, v->mix)

// A copy without effect, therefore an instruction: replaces a jump that CCG does not have to
// make.
#define WAIT_ONE()                                                                                 \
    do {                                                                                           \
        int copy = count;                                                                          \
        KEEP(copy);                                                                                \
    } while (0)

// Block order: the rare case goes further.
#define RARE(test) __builtin_expect(test, 0)

#define OFTEN(test) __builtin_expect(test, 1)

// The voice reaches a limit: mixes the preceding one, then resumes to the given position.
#define MIX_PART(back)                                                                             \
    do {                                                                                           \
        int next = (back);                                                                         \
        uint32_t *from = out;                                                                      \
        KEEP(next);                                                                                \
        out += part;                                                                               \
        count -= part;                                                                             \
        CALL(void (*)(Voice *, uint32_t *, int, uintptr_t), (ROM_call_via_r3 | 1))                 \
        (v, from, part, v->mix);                                                                   \
        v->position = next;                                                                        \
    } while (0)

// The methods are arranged in offsets relative to the beginning of their table.
static inline uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const int32_t *)(table + offset);
}

#pragma GCC push_options
#pragma GCC optimize("O2")
static inline int ask(void *object, void *argument) {
    return CALL(int (*)(void *, void *), method(object, 4))(object, argument);
}
#pragma GCC pop_options

#pragma GCC push_options
#pragma GCC optimize("O2")
static inline __attribute__((always_inline)) int call(void *object, unsigned offset) {
    return CALL(Int1, method(object, offset))(object);
}
#pragma GCC pop_options

#pragma GCC push_options
#pragma GCC optimize("O2")
static inline void take(Block *b) {
    unsigned next = b->next_free, previous = b->previous_free;
    b->used = 1;
    if (previous)
        BLOCK(previous)->next_free = next;
    else
        FREE_BLOCKS = next ? BLOCK(next) : 0;
    if (next)
        BLOCK(next)->previous_free = previous;
}
#pragma GCC pop_options

#pragma GCC push_options
#pragma GCC optimize("O2")
static inline void push(Block *b) {
    Block *first = FREE_BLOCKS;
    if (first) {
        b->next_free = LINK(first);
        first->previous_free = LINK(b);
    } else {
        b->next_free = 0;
    }
    b->previous_free = 0;
    FREE_BLOCKS = b;
}
#pragma GCC pop_options

#pragma GCC push_options
#pragma GCC optimize("O2")
static inline void absorb(Block *b, const Block *next) {
    b->size += next->size + 2;
    unsigned after = next->next;
    b->next = after;
    if (after)
        BLOCK(after)->previous = next->previous;
}
#pragma GCC pop_options

#pragma GCC push_options
#pragma GCC optimize("O2")
static inline void absorb_free(Block *b, const Block *next) {
    unsigned self = next->previous;
    absorb(b, next);
    unsigned before = next->previous_free, after = next->next_free;
    b->previous_free = before;
    if (before)
        BLOCK(before)->next_free = self;
    else
        FREE_BLOCKS = b;
    b->next_free = after;
    if (after)
        BLOCK(after)->previous_free = self;
}
#pragma GCC pop_options

// BIOS Division.
#pragma GCC push_options
#pragma GCC optimize("O2")
static inline __attribute__((always_inline)) int divide(int value, int by) {
    register int r0 __asm__("r0") = value;
    register int r1 __asm__("r1") = by;
    __asm__ volatile("svc 6" : "+r"(r0), "+r"(r1) : : "r3", "cc");
    return r0;
}
#pragma GCC pop_options

#pragma GCC push_options
#pragma GCC optimize("O2")

// 0800773E
int source_faces(const Source *s, const Actor *actor) { return s->value == actor->direction; }

// 080125E8
int source_always(const Source *s, void *zone, void *actor) {
    (void)s;
    return ask(zone, actor);
}

// 0803D4D0
PLACED void init_heap(void) {
    register Block *b __asm__("r0") = HEAP;
    register Block **first __asm__("r1") = &FREE_BLOCKS;
    register int size __asm__("r2") = 0xfdfe;
    KEEP(b);
    KEEP(first);
    KEEP(size);
    *first = b;
    register int zero __asm__("r1") = 0;
    b->next = SAME(zero);
    b->size = size;
    b->previous = SAME(zero);
    b->used = SAME(zero);
    b->next_free = SAME(zero);
    b->previous_free = SAME(zero);
}

// 0803D4E8
void take_block(Block *b) { take(b); }

// 0803D520
void push_block(Block *b) { push(b); }

// 0803D56A
void absorb_free_block(Block *b, const Block *next) { absorb_free(b, next); }

// 0803D5B8
void *allocate_block(int bytes) {
    int words = (bytes + 3) >> 2, smallest = 0x7fffffff;
    Block *b = FREE_BLOCKS, *best = 0;
    for (;;) {
        int size = b->size;
        if (size < smallest) {
            if (size == words) {
                take(b);
                return (uint8_t *)b + 8;
            }
            if (size > words) {
                best = b;
                smallest = size;
            }
        }
        unsigned next = b->next_free;
        if (!next)
            break;
        b = BLOCK(next);
    }
    int rest = best->size - words - 2;
    if (rest <= 0) {
        take(best);
        return (uint8_t *)best + 8;
    }
    Block *made = (Block *)((uint8_t *)best + rest * 4 + 8);
    unsigned after = best->next;
    made->next = after;
    if (after)
        BLOCK(after)->previous = LINK(made);
    made->size = words;
    made->previous = LINK(best);
    made->used = 1;
    best->next = LINK(made);
    best->size = rest;
    return (uint8_t *)made + 8;
}

// 0803D63C
void free_block(void *data) {
    if (!data)
        return;
    Block *b = (Block *)((uint8_t *)data - 8);
    b->used = 0;
    Block *next = b->next ? BLOCK(b->next) : 0, *previous = b->previous ? BLOCK(b->previous) : 0;
    int before = previous && !previous->used;
    if (next && !next->used) {
        if (before) {
            take(next);
            previous->size += b->size + next->size + 4;
            unsigned after = next->next;
            previous->next = after;
            if (after)
                BLOCK(after)->previous = b->previous;
        } else {
            absorb_free(b, next);
        }
    } else if (before) {
        absorb(previous, b);
    } else if (next || previous) {
        push(b);
    } else { // last block: the heap becomes whole again
        FREE_BLOCKS = b;
        b->next_free = b->previous_free = 0;
    }
}

// 0803D850
void change_scene(void *scene) {
    void *old = SCENES->current;
    SCENES->current = NO_SCENE;
    call(old, 8);
    call(scene, 4);
    SCENES->current = scene;
}

// 0803D8A0
int run_modal_scene(void *scene) {
    int depth = SCENES->depth;
    void *old = SCENES->current;
    SCENES->depth = depth + 1;
    SCENES->suspended[depth] = old;
    SCENES->current = NO_SCENE;
    call(scene, 4);
    SCENES->current = scene;
    int result = CALL(int (*)(void), (ROM_run_scene | 1))();
    if (SCENES->depth) { // null if close_scenes has all closed
        void *last = SCENES->current;
        SCENES->current = NO_SCENE;
        call(last, 8);
        depth = SCENES->depth - 1;
        SCENES->depth = depth;
        SCENES->current = SCENES->suspended[depth];
    }
    return result;
}

// 0803D8F2
void close_scenes(void) {
    void *scene = SCENES->current;
    SCENES->current = NO_SCENE;
    call(scene, 8);
    while (SCENES->depth) {
        int depth = SCENES->depth - 1;
        SCENES->depth = depth;
        call(SCENES->suspended[depth], 8);
    }
}

// 0803D940
__attribute__((optimize("no-schedule-insns2"))) void unpack(const Packed *from, void *to) {
    int kind = from->kind;
    const uint8_t *data = from->data;
    KEEP(data);
    if (__builtin_expect(kind == 0, 0))
        goto plain;
    if (kind == 1)
        goto packed;
    KEEP(kind);
    if (__builtin_expect(kind != 2, 0))
        return;
packed:
    CALL(void (*)(void *, const void *), (ROM_unpack | 1))(to, data);
    return;
plain:
    CALL(void (*)(void *, const void *, int), DATA_in_optimize)(to, data, from->size);
}

// 0803DA10
LOOPS void number_map_cells(const Rect *r, uint16_t *map, unsigned value) {
    int left = r->left;
    KEEP(left);
    register int right __asm__("r4") = r->right;
    KEEP(right);
    int columns = 32;
    KEEP(columns);
    right -= left;
    KEEP(right);
    right = columns - right; // from the end of a line to the beginning of the next
    KEEP(right);
    int row = r->top;
    KEEP(row);
    int first = row; // copy replaces the "bx lr" of the original: same duration
    KEEP(first);
    first *= 32;
    KEEP(first);
    uint16_t *cell = (uint16_t *)((first + left) * 2 + (uintptr_t)map);
    KEEP(cell);
    if (r->bottom <= row)
        return;
    register int step __asm__("r6") = right * 2;
    KEEP(step);
    do {
        int x = r->left;
        KEEP(x);
        right = r->right;
        KEEP(right);
        if (right > x) {
            do {
                unsigned number = value;
                KEEP(number);
                *cell = number;
                right = r->right;
                KEEP(right);
                cell++;
                KEEP(cell);
                value++;
                KEEP(value);
                x++;
                KEEP(x);
            } while (right > x);
        }
        int bottom = r->bottom;
        KEEP(bottom);
        cell = (uint16_t *)((uint8_t *)cell + step);
        KEEP(cell);
        row++;
        KEEP(row);
        if (bottom <= row)
            break;
    } while (1);
}

// 0803E0B6
__attribute__((optimize("no-schedule-insns2", "no-gcse", "no-tree-pre", "no-tree-fre",
                        "no-tree-dominator-opts", "no-tree-sink", "no-reorder-blocks",
                        "no-crossjumping", "no-cse-follow-jumps"))) void
update_voice(Voice *v) {
    int changes = v->changes;
    KEEP(changes);
    int active = changes; // copy replaces the "bx lr" of the original: same duration
    KEEP(active);
    if (!(active & 1))
        return;
    if (changes & 16) {
        int volume = v->master;
        KEEP(volume);
        volume *= v->volume;
        int pan = v->pan;
        KEEP(pan);
        int left = 64;
        KEEP(left);
        left -= pan;
        KEEP(left);
        pan += 64;
        KEEP(pan);
        left = left * volume >> 10;
        KEEP(left);
        left = (uint16_t)left;
        KEEP(left);
        int right = pan * volume >> 10;
        KEEP(right);
        right = (uint16_t)right;
        KEEP(right);
        v->left = left;
        v->right = right;
        KEEP(right);
        if (!(right | left)) {
            v->mix = (ROM_sound_nothing_1fe84 | 1); // mute: immediate return
            KEEP(v);
        } else {
            v->mix = RAM_code_mix;
        }
    }
    if (changes & 8) {
        const Sample *s = v->sample;
        v->data = s->data;
        v->start = s->start << 14;
        v->end = s->end << 14;
        v->rate = s->rate;
        v->mode = s->mode;
    }
    if (changes & 4) {
        v->position = 0;
        int mode = v->mode, backwards = 4;
        KEEP(backwards);
        v->mode = mode & ~backwards;
    }
    if (changes & 2) {
        int speed = ((v->pitch * v->rate >> 14) * 0x1063 + 0x7ff) >> 12;
        KEEP(speed);
        v->speed = speed;
        if (v->mode & 4) {
            v->step = -speed;
            KEEP(v);
        } else {
            v->step = speed;
        }
    }
    v->changes = 1;
}

// 0803E152
__attribute__((optimize("O2", "no-schedule-insns2", "no-gcse", "no-tree-pre", "no-tree-fre",
                        "no-tree-dominator-opts", "no-tree-sink", "no-crossjumping",
                        "no-cse-follow-jumps", "no-tree-ch", "no-tree-loop-optimize",
                        "no-tree-tail-merge"))) void
mix_voice(Voice *v, uint32_t *out, int count) {
    int position, target, part;
    int changes = v->changes;
    KEEP(changes);
    if (!(changes & 1))
        return;
    int mode = v->mode;
    KEEP(mode);
    if (RARE(!(mode & 1)))
        goto once;
    if (RARE(!(mode & 2)))
        goto loop;
    do { // round-trip
        position = v->position;
        target = v->step * count;
        target += position;
        KEEP(target);
        if (v->mode & 4) {
            int start = v->start;
            KEEP(start);
            if (OFTEN(start <= target)) {
                MIX(count);
                v->position = target;
                return;
            }
            part = divide(position + v->speed - 1 - start, v->speed);
            KEEP(part);
            MIX_PART(v->start * 2 - v->position + v->speed * part);
            v->mode &= ~4;
            v->step = v->speed;
        } else {
            int end = v->end;
            KEEP(end);
            if (OFTEN(end > target)) {
                MIX(count);
                v->position = target;
                return;
            }
            part = divide(end + v->speed - 1 - position, v->speed);
            KEEP(part);
            MIX_PART(v->end * 2 - v->position - v->speed * part - 1);
            v->mode |= 4;
            v->step = -v->speed;
        }
    } while (count > 0);
    return;
loop:
    KEEP(v);
    do {
        position = v->position;
        target = v->step * count;
        target += position;
        KEEP(target);
        int end = v->end;
        KEEP(end);
        if (RARE(end > target))
            goto whole;
        part = divide(end + v->speed - 1 - position, v->speed);
        KEEP(part);
        MIX_PART(v->position + v->speed * part - (v->end - v->start));
        WAIT_ONE();
        if (count <= 0)
            return;
        WAIT_ONE();
        WAIT_ONE();
        WAIT_ONE();
    } while (1);
whole: // no bounds reached
    MIX(count);
    v->position = target;
    return;
once:
    WAIT_ONE();
    KEEP(v);
    position = v->position;
    target = v->step * count;
    target += position;
    KEEP(target);
    int end = v->end;
    KEEP(end);
    if (RARE(end > target))
        goto whole;
    WAIT_ONE();
    WAIT_ONE();
    WAIT_ONE();
    WAIT_ONE();
    WAIT_ONE();
    WAIT_ONE();
    WAIT_ONE();
    part = divide(end + v->speed - 1 - position, v->speed);
    KEEP(part);
    MIX(part);
    v->changes = 0; // end of sound
    if (v->owner)
        v->owner[74] &= ~4;
}

#pragma GCC pop_options
