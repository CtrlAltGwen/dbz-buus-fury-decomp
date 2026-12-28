// Save data and checksum calculation.
#include "../addresses.h"
#include <stdint.h>

typedef struct {
    int32_t position, step;    // 1/16384 d
    uint32_t data;             // +8
    uint16_t left, right;      // +12
    uint8_t changes;           // +16: 1 active, 2 frequency, 4 starting, 8 sample, 16 volume
    uint8_t mode;              // +17: 1 loop, 2 round trip, 4 back
    uint8_t volume;            // +18
    int8_t pan;                // +19
    uint16_t rate, pad22;      // +20
    uintptr_t mix;             // +24
    int32_t speed, start, end; // +28
    uintptr_t sample;          // +40
    void *owner;               // +44
    uint32_t pitch;            // +48: 1 << 14 = original speed
    uint8_t master, pad53[3];  // +52
    uint32_t pad56[2];
} Voice;

typedef struct {
    Voice voice;
    uint32_t pitch, target; // +64: frequency without vibrato, slide goal
    int8_t volume;          // +72
    uint8_t pan;            // +73
    uint8_t flags;          // +74: bits 0 and 1 effect at each step, 4 current note, 8 goal set
    uint8_t step;           // +75: not volume
    uint8_t volume_slide, slide, retrigger; // +76: last non-zero parameters
    uint8_t speed, depth, phase;            // +79: vibrato
    uint8_t wait, pad83;                    // +82
    uintptr_t tick;                         // +84: effect of each step
    uint8_t mask, last_mask;                // +88: 0x11 note, 0x22 sample, 0x44 volume, 0x88 effect
    uint8_t note, sample, row_volume, effect, param, byte95; // +90
} Track;

typedef struct {
    const uint8_t *const *patterns;
    const uint8_t *order;
    uintptr_t samples; // +8: 12 byte cards
    const uint8_t *masks;
    uint8_t tempo, speed;
} Song;

#define TRACKS 15

typedef struct {
    uint8_t ticks, row, rows, speed, tempo, playing; // ticks: not remaining in line
    uint16_t length, left;                           // +6: step samples, remaining
    uint16_t pad10;
    const Song *song;     // +12
    int32_t order;        // +16
    const uint8_t *data;  // +20
    Track tracks[TRACKS]; // +24
} Player;

#define EFFECTS_COUNT 16

typedef struct {
    int32_t busy, now, done;
    Player music;                 // +12
    Voice effects[EFFECTS_COUNT]; // +0x5C4
} Sound;

#define CALL(type, address) ((type)((address) | 1))
#define REG16(address) (*(volatile uint16_t *)(address))
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define COPY_HALVES(to, from, bytes)                                                               \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_halves)(to, from, bytes)
#define SOUND ((Sound *)RAM_sound)
#define PAUSE_SOUND(s) CALL(void (*)(Sound *), ROM_pause_sound)(s)
#define SAVE_COPY (*(uint8_t **)RAM_save_copy)
#define SAVE_BYTES 0x2000
#define IDENTIFY_EEPROM(kilobits)                                                                  \
    CALL(int (*)(int), ROM_select_storage_chip)(kilobits) // 0 if everything's okay
#define READ_PAGE(page, to) CALL(int (*)(uint16_t, uint8_t *), ROM_read_page)(page, to)
#define PROGRAM_PAGE(page, from)                                                                   \
    CALL(int (*)(uint16_t, const uint8_t *), ROM_program_page)(page, from)

// Nothing should cut accesses: its stop, 080401DA changes the object stored in 03000FF4, cut
// interruptions.
static inline void begin_access(void) {
    PAUSE_SOUND(SOUND);
    CALL(void (*)(void), ROM_suspend_link_alarm)();
    REG16(IO_IME) = 0;
}

static inline void end_access(void) {
    REG16(IO_IME) = 1;
    CALL(void (*)(void), ROM_resume_link_alarm)();
    CALL(void (*)(Sound *), ROM_resume_sound)(SOUND);
}

// 0803FB7C
void load_save(int32_t *present) {
    *present = !IDENTIFY_EEPROM(64);
    if (!*present)
        return;
    uint8_t *copy = ALLOCATE(SAVE_BYTES);
    SAVE_COPY = copy;
    begin_access();
    for (int i = 0; i < SAVE_BYTES; i += 8)
        READ_PAGE(i >> 3, copy + i);
    end_access();
}

// 0803FBDE
void write_storage(const int32_t *present, int offset, const uint8_t *from, int size) {
    if (!*present)
        return;
    COPY_HALVES(SAVE_COPY + offset, from, size);
    begin_access();
    for (int i = 0; i < size; i += 8)
        PROGRAM_PAGE((offset + i) >> 3, from + i);
    end_access();
}

// 0803FC3A
void read_storage(const int32_t *present, void *to, int offset, unsigned size) {
    (void)present;
    COPY_HALVES(to, SAVE_COPY + offset, size);
}

// 0803FC4E
uint32_t save_checksum(const uint8_t *data, int length) {
    uint32_t a = 1, b = 0;
    while (length > 0) {
        int count = length > 5552 ? 5552 : length;
        length -= count;
        while (count--) {
            a += *data++;
            b += a;
        }
        a %= 65521;
        b %= 65521;
    }
    return a | (b << 16);
}
