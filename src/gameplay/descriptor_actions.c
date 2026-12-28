// Actions described by a sheet.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;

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

// --- Behaviours created by a descriptor: function, then data ---
typedef struct {
    uintptr_t function;
    int32_t data;
} Rule;

#define CALL(type, address) ((type)(address))
#define ALLOC (ROM_allocate_block | 1)
#define ALLOCATE CALL(void *(*)(unsigned), ALLOC)

// The methods are arranged in offsets relative to the beginning of their table.
static inline uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const int32_t *)(table + offset);
}

static void change_state(Actor *a, int state) {
    CALL(void (*)(Actor *, int), method(a, 40))(a, state);
}

// Subject whose update is turn_toward_player (0800A888); +4: duration.
static void *new_turn(const Rule *rule) {
    int32_t left = rule->data;
    uintptr_t *o = ALLOCATE(8);
    if (o) {
        o[0] = TABLE_Turn;
        o[1] = left;
    }
    return o;
}

// 0800A8E8
void *start_turn_state0(const Rule *rule, Actor *a) {
    change_state(a, 0);
    return new_turn(rule);
}

// 0800A90E
void *start_turn_state1(const Rule *rule, Actor *a) {
    change_state(a, 1);
    return new_turn(rule);
}
