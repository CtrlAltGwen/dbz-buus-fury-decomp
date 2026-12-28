// Images of the keys.
#include "../addresses.h"
#include <stdint.h>

typedef void (*Void1)(void *);
typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;
typedef struct {
    uint8_t unknown0[4];
    const void *images[3];
} KeyImages; // Released, pressed, turned off

typedef struct {
    uint16_t unknown0, key;         // +2: hardware mask
    uint8_t width, height, pad6[2]; // +4
    const KeyImages *images;        // +8
} KeySpec;

typedef struct {
    uintptr_t methods; // +20: action(screen, element, action)
    uint8_t unknown4[0x104];
    void *pushed;         // +108: part pressed
    int32_t focus, drawn; // +110: 0 for re-designing
} Screen;

typedef struct {
    uintptr_t methods;
    Screen *screen;           // +4
    int32_t enabled, repeats; // +8
    int32_t visible, action;  // +10
    int32_t delay, interval;  // +18: images before the next rehearsal, and between two
    const KeySpec *spec;      // +20
    Rect area;                // +24
    int32_t bytes;            // +34: per image
    uint8_t *pixels;          // +38: three images
} KeyButton;

// Effect attached to an actor; the following effects form a chain.
typedef struct Effect {
    uintptr_t methods;
    struct Effect *next;
} Effect;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, slot)                                                                 \
    ((type)(*(uintptr_t *)(object) + *(uintptr_t *)(*(uintptr_t *)(object) + (slot))))

#define KEYS ((const volatile Keys *)RAM_input)
#define KEY_SPECS ((const KeySpec *)DATA_key_specs)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define FREE(block) CALL(Void1, ROM_free_block)(block)
#define UNPACK_IMAGE(to, from) CALL(void (*)(void *, const void *), ROM_unpack)(to, from)
#define TAKE_FOCUS(b) CALL(Void1, ROM_take_focus)(b)
#define RELEASE_FOCUS(b) CALL(Void1, ROM_release_focus)(b)
#define DRAW_IMAGE(canvas, pixels, area)                                                           \
    CALL(void (*)(void *, const void *, const Rect *), ROM_copy_rect_packed)(canvas, pixels, area)

ALWAYS void send_action(KeyButton *b) {
    b->screen->drawn = 0;
    METHOD(void (*)(Screen *, KeyButton *, int), b->screen, 0x20)(b->screen, b, b->action);
}

// 08013F0C
void move_key_button(KeyButton *b, int x, int y) {
    b->area.left = x;
    b->area.top = y;
    b->area.right = x + b->spec->width;
    b->area.bottom = y + b->spec->height;
}

// 08013E64
KeyButton *create_key_button(KeyButton *b, Screen *screen, int key, int x, int y, int action,
                             int enabled, int repeats) {
    if (!b) {
        b = ALLOCATE(sizeof *b);
        if (!b)
            return b;
    }
    b->screen = screen;
    b->methods = TABLE_KeyButton;
    b->enabled = enabled;
    b->repeats = repeats;
    b->visible = 1;
    b->action = action;
    b->spec = &KEY_SPECS[key];
    b->area.left = x;
    b->area.top = y;
    b->area.right = x + b->spec->width;
    b->area.bottom = y + b->spec->height;
    b->bytes = b->spec->width * b->spec->height;
    b->pixels = ALLOCATE(b->bytes * 3);
    for (int i = 0; i < 3; i++)
        UNPACK_IMAGE(b->pixels + i * b->bytes, b->spec->images->images[i]);
    return b;
}

// 08013EEC
void destroy_key_button(KeyButton *b, int self) {
    b->methods = TABLE_KeyButton;
    FREE(b->pixels);
    b->methods = TABLE_Element;
    if (self)
        FREE(b);
}

// 08013F24
void draw_key_button(const KeyButton *b, void *canvas) {
    if (!b->visible)
        return;
    int image = !b->enabled ? 2 : b->screen->pushed == b;
    DRAW_IMAGE(canvas, b->pixels + image * b->bytes, &b->area);
}

// 08013F58
void press_key_button(KeyButton *b) {
    if (b->enabled)
        send_action(b);
}

// 08013F7C
int tick_key_button(KeyButton *b) {
    int key = b->spec->key;
    if (b->screen->pushed == b) {
        if (KEYS->released & key) {
            RELEASE_FOCUS(b);
            if (b->enabled)
                send_action(b);
        } else if (b->repeats && !--b->delay) {
            if (b->interval > 4)
                b->interval /= 2;
            b->delay = b->interval;
            if (b->enabled)
                send_action(b);
        }
        return 1;
    }
    if (KEYS->pressed & key && b->enabled) {
        b->interval = b->delay = 16;
        TAKE_FOCUS(b);
        b->screen->drawn = 0;
    }
    return 0;
}

// 080192BA
void append_effect(Effect *effect, Effect **link) {
    while (*link)
        link = &(*link)->next;
    *link = effect;
}
