// Objects on the map.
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

// Common heading of sprites.
typedef struct {
    uintptr_t methods;
    int32_t bottom; // +4
    uint8_t flags, pad9[3];
    uint16_t tile, tile_bytes; // +12, +14
} Sprite;

// Number that climbs for 16 images.
typedef struct Number {
    Sprite sprite;
    int32_t life, value, colour, large; // +16
    int32_t x8, y8;                     // +32: in 1/8 of pixel
} Number;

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

// Floating label above a point on the map.
typedef struct {
    uint16_t x, y;
    uint8_t target; // +4: number given to message 6
    uint8_t colour; // +5: 2 always hides the number
    uint8_t number; // +6
    uint8_t member; // +7: character that must be available
} LabelEntry;

typedef struct {
    Sprite sprite;
    Actor *target;           // +16: actor designated by the label
    const LabelEntry *entry; // +20
} Label;

#define CALL(type, address) ((type)(address))

// The methods are arranged in offsets relative to the beginning of their table.
static inline uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const int32_t *)(table + offset);
}

// 0800C368
int label_visible(const Label *l) { return CALL(Int1, method(l->target, 12))(l->target); }
