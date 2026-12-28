// Button state and input history.
#include "../addresses.h"
#include <stdint.h>

#define PRESSES 64

typedef struct {
    uint8_t next, pad1;               // +00: place of next support
    uint16_t held, pressed, released; // +02
    uint16_t presses[PRESSES];        // +08: last support, ring
    int32_t times[PRESSES];           // +88: image of each
} KeyHistory;

#define ALWAYS static inline __attribute__((always_inline))
#define GAME_FRAME (*(const int32_t *)RAM_clock)
ALWAYS unsigned last_press(const KeyHistory *k) { return (k->next + PRESSES - 1) % PRESSES; }

// 0804023C
void update_keys(KeyHistory *k, unsigned held) {
    uint16_t changed = k->held ^ held;
    uint16_t pressed = held & changed;
    k->pressed = pressed;
    k->released = k->held & changed;
    k->held = held;
    if (!pressed)
        return;
    k->presses[k->next] = pressed;
    k->times[k->next] = GAME_FRAME;
    if (++k->next >= PRESSES)
        k->next = 0;
}

// 08040284
int pressed_often(const KeyHistory *k, unsigned mask, int count, int frames) {
    if (!k->pressed)
        return 0;
    int since = GAME_FRAME - frames, i = k->next, seen = 0;
    while (count) {
        if (seen++ >= PRESSES)
            return 0;
        if (--i < 0)
            i = PRESSES - 1;
        if (k->presses[i] & mask) {
            if (k->times[i] < since)
                return 0;
            --count;
        }
    }
    return 1;
}

// 080402D6
void reset_keys(KeyHistory *k) {
    k->next = 0;
    k->held = k->pressed = k->released = 0;
}

// 080402E2
int pressed_sequence(const KeyHistory *k, int count, const uint16_t *sequence) {
    if (!k->pressed)
        return 0;
    int i = k->next;
    do {
        if (--i < 0)
            i = PRESSES - 1;
        if (sequence[--count] != k->presses[i])
            return 0;
    } while (count);
    return 1;
}

// 08040314
int last_pressed_keys(const KeyHistory *k) { return k->presses[last_press(k)]; }

// 08040322
int last_pressed_key(const KeyHistory *k) {
    unsigned keys = k->presses[last_press(k)];
    for (int i = 0; i < 10; ++i)
        if (keys & 1 << i)
            return i;
    return -1;
}

// 08040346
int last_press_time(const KeyHistory *k) { return k->times[last_press(k)]; }
