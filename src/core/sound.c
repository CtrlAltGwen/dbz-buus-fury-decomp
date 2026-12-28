// Audio channels and sound effects.
#include "../addresses.h"
#include <stdint.h>

typedef struct Interrupts Interrupts;
typedef struct Sound Sound;
typedef struct Track Track;

// Sound voice, as in services.c.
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
    uint32_t pitch;            // +48
    uint8_t master, pad53[3];  // +52
    uint32_t pad56[2];
} Voice;

// Music track: one voice, the state of the effects, then the line read (from +88).
struct Track {
    Voice voice;          // +0
    uint32_t pitch;       // +64: frequency without vibrato, slide goal
    uint32_t target;      // +68: frequency without vibrato, slide goal
    int8_t volume;        // +72
    uint8_t pan;          // +73
    uint8_t flags;        // +74: bits 0 and 1 effect at each step, 4 current note, 8 goal set
    uint8_t step;         // +75: not volume
    uint8_t volume_slide; // +76: last non-zero parameters
    uint8_t slide;        // +77: last non-zero parameters
    uint8_t retrigger;    // +78: last non-zero parameters
    uint8_t speed;        // +79: vibrato
    uint8_t depth;        // +80: vibrato
    uint8_t phase;        // +81: vibrato
    uint8_t wait;         // +82
    uint8_t unknown83[1];
    uintptr_t tick;     // +84: effect of each step
    uint8_t mask;       // +88: 0x11 note, 0x22 sample, 0x44 volume, 0x88 effect
    uint8_t last_mask;  // +89: 0x11 note, 0x22 sample, 0x44 volume, 0x88 effect
    uint8_t note;       // +90
    uint8_t sample;     // +91
    uint8_t row_volume; // +92
    uint8_t effect;     // +93
    uint8_t param;      // +94
    uint8_t byte95;     // +95
};
_Static_assert(sizeof(Track) == 96, "Track");

#define TRACKS 15

typedef struct {
    const uint8_t *const *patterns; // number of lines, then lines
    const uint8_t *order;           // +4: 255 at the end
    uintptr_t samples;              // +8: 12 byte cards
    const uint8_t *masks;           // +12: common masks
    uint8_t tempo, speed;           // +16
} Song;

typedef struct {
    uint8_t ticks, row, rows, speed, tempo, playing; // ticks: not remaining in line
    uint16_t length, left;                           // +6: step samples, remaining
    uint16_t pad10;
    const Song *song;     // +12
    int32_t order;        // +16
    const uint8_t *data;  // +20
    Track tracks[TRACKS]; // +24
} Player;

// Sound engine (030026BC (LoG2)).
struct Sound {
    volatile int32_t busy; // +0: now: bytes played, advanced by the interruption of the DMA
    volatile int32_t now;  // +4: now: bytes played, advanced by the interruption of the DMA
    int32_t done;          // +8
    Player music;          // +12
    Voice effects[16];     // +1476
    uint32_t buffer[512];  // +2500
};
_Static_assert(sizeof(Sound) == 4548, "Sound");

struct Interrupts {
    uintptr_t handlers[14]; // +0
};
_Static_assert(sizeof(Interrupts) == 56, "Interrupts");

// Table of interruptions (03000E3C (LoG2)).
typedef struct {
    uintptr_t handlers[14];
    union {
        int16_t seen; // +56: interruptions since the beginning of the waiting period
        volatile uint16_t seen_bits;
    };
    int16_t pad58;
    volatile int32_t slack; // +60
} InterruptsA;

// Addresses of these two, placed in the cartridge.
typedef struct {
    InterruptsA *interrupts;
    Sound *sound;
} Places;

typedef struct {
    uint16_t count, control;
} Timer;
typedef struct {
    uint16_t enabled, seen, wait, pad6, master;
} InterruptControl;
typedef struct {
    uint16_t control, green, status;
    volatile uint8_t line, pad7;
} Display;

typedef struct {
    int32_t a, b, c, d, x, y;
} Matrix;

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
} TrackA;

typedef struct {
    uint8_t ticks, row, rows, speed, tempo, playing; // ticks: not remaining in line
    uint16_t length, left;                           // +6: step samples, remaining
    uint16_t pad10;
    const Song *song;      // +12
    int32_t order;         // +16
    const uint8_t *data;   // +20
    TrackA tracks[TRACKS]; // +24
} PlayerB;

#define EFFECTS_COUNT 16

typedef struct {
    int32_t busy, now, done;
    PlayerB music;                // +12
    Voice effects[EFFECTS_COUNT]; // +0x5C4
} SoundA;

#define CALL(type, address) ((type)(address))
#define REG16(address) (*(volatile uint16_t *)(address))
#define PLACES ((Places *const)DATA_places)

// Keep an address or index in a registry: CCG no longer folds it in each access.
#define HOLD(value) __asm__ volatile("" : "+l"(value))

// Cut a block: CCG forgets the constants already loaded. No code.
#define CUT(label)                                                                                 \
    __asm__ goto("" : : : : label);                                                                \
    __asm__ volatile("");                                                                          \
    label:

// Copy to a second registry, like the original compiler.
#define COPY(to, from) __asm__ volatile("" : "=&l"(to) : "0"(from), "l"(from))

#define PERIODS ((const uint32_t *)DATA_periods)
#define UP ((const uint16_t *)DATA_up)           // 14 bit reports
#define DOWN ((const uint16_t *)DATA_down)       // 16 bits
#define FINE_UP ((const uint16_t *)DATA_fine_up) // 15 bits
#define FINE_DOWN ((const uint16_t *)DATA_fine_down)
#define WAVE ((const int8_t *)DATA_wave)
#define EFFECT_TABLE ((const uintptr_t *)DATA_effect_table)
#define SLIDES ((const uintptr_t *)DATA_slides)
#define TICK_DELAY (ROM_delay_note | 1)
#define UPDATE_VOICE CALL(void (*)(Voice *), (ROM_update_voice | 1))
#define MIX_VOICE CALL(void (*)(Voice *, uint32_t *, int), (ROM_mix_voice | 1))
#define DIVIDE CALL(int (*)(int, int), (ROM_divide | 1)) // second argument divided by the first
#define COPY_MIX CALL(void (*)(uintptr_t, uintptr_t, const uint32_t *, int), (ROM_split_sound | 1))

// Non-volatile records: each entry passes through WRITE, which keeps it order without extending
// the short values.
#define WRITE(place, value)                                                                        \
    do {                                                                                           \
        (place) = (value);                                                                         \
        __asm__("" : : : "memory");                                                                \
    } while (0)

#define TIMER_0 ((Timer *)IO_TM0CNT_L)
#define INTERRUPT_CONTROL ((InterruptControl *)IO_IE)
#define DISPLAY ((Display *)IO_DISPCNT)
#define CALL_B(type, address) ((type)((address) | 1))
#define REG32(address) (*(volatile uint32_t *)(address))
#define ALLOCATE(bytes) CALL_B(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define RELEASE(block) CALL_B(void (*)(void *), ROM_free_block)(block)
#define FILL(to, value, bytes)                                                                     \
    CALL_B(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_words)(to, value, bytes)
#define COPY_B(to, from, bytes)                                                                    \
    CALL_B(void (*)(void *, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define SOUND ((SoundA *)RAM_sound)
#define MUSIC (&SOUND->music)
#define INTERRUPTS ((Interrupts *)RAM_interrupts)
#define CLEAR_EFFECTS(v) CALL_B(void (*)(Voice *), ROM_clear_effects)(v)
#define SET_EFFECTS_VOLUME(v, n) CALL_B(void (*)(Voice *, int), ROM_set_effects_volume)(v, n)
#define LOWER_VOLUME(t) CALL_B(void (*)(TrackA *), ROM_lower_volume)(t)
#define RAISE_VOLUME(t) CALL_B(void (*)(TrackA *), ROM_raise_volume)(t)
#define VIBRATE(t) CALL_B(void (*)(TrackA *), ROM_vibrate)(t)
#define CLEAR_TRACKS(p) CALL_B(void (*)(PlayerB *), ROM_clear_tracks)(p)
#define SET_MUSIC_VOLUME(p, n) CALL_B(void (*)(PlayerB *, int), ROM_set_music_volume)(p, n)
#define WAIT_INTERRUPT(mask)                                                                       \
    CALL_B(void (*)(Interrupts *, int), ROM_wait_interrupt)(INTERRUPTS, mask)

// Functions arranged in a track, called at each step.
#define TICK_VOLUME_DOWN (ROM_lower_volume | 1)

#define TICK_VOLUME_UP (ROM_raise_volume | 1)
#define TICK_SLIDE_DOWN (ROM_slide_down | 1)
#define TICK_SLIDE_UP (ROM_slide_up | 1)
#define TICK_REACH_DOWN (ROM_reach_down | 1)
#define TICK_REACH_UP (ROM_reach_up | 1)
#define TICK_VIBRATO (ROM_vibrate | 1)
#define TICK_VIBRATO_DOWN (ROM_vibrate_down | 1)
#define TICK_VIBRATO_UP (ROM_vibrate_up | 1)
#define TICK_RETRIGGER (ROM_retrigger | 1)
enum { SLIDE_UNKNOWN = -1, SLIDE_DONE, SLIDE_UP, SLIDE_DOWN };
void raise_volume(Track *t);
void lower_volume(Track *t);
void retrigger(Track *t);

#pragma GCC push_options
#pragma GCC optimize("O2")
static inline void set_pitch(Track *t, uint32_t pitch) {
    t->pitch = pitch;
    t->voice.pitch = pitch;
    t->voice.changes |= 2;
}
#pragma GCC pop_options

#pragma GCC push_options
#pragma GCC optimize("O2")
static inline void set_volume(Track *t, unsigned volume) {
    t->volume = volume;
    t->voice.volume = volume;
    t->voice.changes |= 16;
}
#pragma GCC pop_options

// Volume parameter: x0 rises, 0x descends, xF and Fx only once. Returns 1 (mount) or 2 (down) if
// the effect continues at each step, 0 if it is finished, -1 if the parameter does not mean
// anything.
#pragma GCC push_options
#pragma GCC optimize("O2")
static int read_volume_slide(Track *t) {
    unsigned p = t->volume_slide, low = p & 15, high = p >> 4;
    if (!low) {
        t->step = high;
        return 1;
    }
    if (!high) {
        t->step = p;
        return 2;
    }
    if (low == 15) {
        t->step = high;
        raise_volume(t);
        return 0;
    }
    if (high == 15) {
        t->step = low;
        lower_volume(t);
        return 0;
    }
    return -1;
}
#pragma GCC pop_options

// A step of 15 is also taking action right away.
#pragma GCC push_options
#pragma GCC optimize("O2")
static void slide_at_once(Track *t, int way) {
    if (t->step != 15)
        return;
    if (way == 1)
        raise_volume(t);
    else
        lower_volume(t);
}
#pragma GCC pop_options

// Track i, without multiplication.
static inline __attribute__((always_inline)) Track *track_at(Player *p, int i) {
    int at = i * 2;
    HOLD(at);
    at = (at + i) << 5;
    HOLD(at);
    uint8_t *t = (uint8_t *)p + at;
    HOLD(t);
    return (Track *)(t + 24);
}

// Copy cut by the end of a ring: the preceding end, then the continuation.
static inline __attribute__((always_inline)) void copy_first(int at, int over,
                                                             const uint32_t *mixed,
                                                             volatile int *first,
                                                             volatile int *rest, uintptr_t base) {
    int wrapped = base == (MEM_EWRAM + 0x200); // the ROM then pulls the left of the right
    HOLD(over);
    HOLD(base);
    *rest = over;
    uintptr_t right = at + base;
    HOLD(right);
    uintptr_t left = wrapped ? base << 16 : MEM_EWRAM;
    HOLD(left);
    HOLD(mixed);
    left += at;
    HOLD(left);
    int count = *first;
    HOLD(count);
    COPY_MIX(left, right, mixed, count);
}

static inline __attribute__((always_inline)) void copy_rest(Sound *s, int first, uintptr_t left,
                                                            uintptr_t right, volatile int *rest) {
    int left_first = left == MEM_EWRAM;
    int offset = 0x9c4; // mixture, after already copied samples
    HOLD(offset);
    const uint32_t *mixed = (const uint32_t *)((uint8_t *)s + first * 4 + offset);
    HOLD(mixed);
    if (left_first)
        HOLD(left);
    HOLD(right);
    if (!left_first)
        HOLD(left);
    int count = *rest;
    HOLD(count);
    COPY_MIX(left, right, mixed, count);
}

static inline int64_t multiply(int a, int b) {
    return CALL(int64_t(*)(int, int), DATA_in_multiply)(a, b);
}

static inline int sum_products(int a, int b, int c, int d) {
    return (multiply(a, b) + multiply(c, d)) >> 10;
}

static inline void invert_move(Matrix *r, const Matrix *m) {
    r->x = (-m->x * r->a >> 10) - (m->y * r->c >> 10);
    r->y = (-m->x * r->b >> 10) - (m->y * r->d >> 10);
}

static inline int looping(const Voice *v) { return v->changes & 1 && v->mode & 1; }

static inline void set_pitch_b(TrackA *t, uint32_t pitch) {
    t->pitch = pitch;
    t->voice.pitch = pitch;
    t->voice.changes |= 2;
}

static inline void set_volume_b(TrackA *t, int volume) {
    t->volume = volume;
    t->voice.volume = volume;
    t->voice.changes |= 16;
}

// Volume parameter: x0 rises, 0x descends at each step; xF and Fx act once, here.
static int read_volume_slide_b(TrackA *t) {
    unsigned p = t->volume_slide, low = p & 15, high = p >> 4;
    if (!low) {
        t->step = high;
        return SLIDE_UP;
    }
    if (!high) {
        t->step = p;
        return SLIDE_DOWN;
    }
    if (low == 15) {
        t->step = high;
        RAISE_VOLUME(t);
        return SLIDE_DONE;
    }
    if (high == 15) {
        t->step = low;
        LOWER_VOLUME(t);
        return SLIDE_DONE;
    }
    return SLIDE_UNKNOWN;
}

// A step of 15 is also taking action right away.
static void slide_at_once_b(TrackA *t, int way) {
    if (t->step != 15)
        return;
    if (way == SLIDE_UP)
        RAISE_VOLUME(t);
    else
        LOWER_VOLUME(t);
}

// Vibrato parameter: speed, then depth; a null digit keeps the old value.
static inline void begin_vibrato(TrackA *t, int scale) {
    if (t->mask & 0x11)
        t->phase = 0;
    unsigned p = t->param;
    if (p & 15)
        t->depth = (p & 15) * scale;
    if (p >> 4)
        t->speed = p >> 4;
    t->tick = TICK_VIBRATO;
    t->flags |= 1;
    VIBRATE(t);
}

// Sliding towards the goal and volume together (effect 12, table 087B6EC4). Goal achieved:
// remains the volume. Volume at the end: the original always installs the descent towards the
// goal, even as it climbs.
static inline __attribute__((always_inline)) void reach_with_volume(TrackA *t, uint32_t pitch,
                                                                    int passed, int louder) {
    set_pitch_b(t, pitch);
    if (passed) {
        set_pitch_b(t, t->target);
        t->flags &= ~8;
        t->tick = louder ? TICK_VOLUME_UP : TICK_VOLUME_DOWN;
        if (louder)
            RAISE_VOLUME(t);
        else
            LOWER_VOLUME(t);
        return;
    }
    int volume = (int8_t)(louder ? t->volume + t->step : t->volume - t->step);
    if (louder ? volume >= 64 : volume <= 0) {
        volume = louder ? 64 : 0;
        t->tick = TICK_REACH_DOWN;
    }
    set_volume_b(t, volume);
}

// 0803E0B4
void sound_nothing_1fe84(void) {}

// 0803E2D6
void start_voice(Voice *v, uintptr_t sample, int volume, int pan) {
    v->sample = sample;
    v->pitch = 1 << 14;
    v->volume = volume;
    v->pan = pan;
    v->changes = 31;
}

// 0803E302
void stop_effect(Voice *voices, uintptr_t sample) {
    for (int i = EFFECTS_COUNT - 1; i >= 0; i--) {
        Voice *v = &voices[i];
        if (v->changes & 1 && v->sample == sample) {
            v->changes &= ~1;
            return;
        }
    }
}

// 0803E32C
void stop_exact_effect(Voice *voices, uintptr_t sample, int volume, int pan) {
    for (int i = EFFECTS_COUNT - 1; i >= 0; i--) {
        Voice *v = &voices[i];
        if (v->changes & 1 && v->sample == sample && v->volume == volume && v->pan == pan) {
            v->changes &= ~1;
            return;
        }
    }
}

// 0803E3A8
void add_effect_voice(Voice *voices, const Voice *from) {
    for (int i = 0; i < EFFECTS_COUNT; i++) {
        if (voices[i].changes & 1)
            continue;
        COPY_B(&voices[i], from, sizeof(Voice));
        return;
    }
}

// 0803E3CA
int count_effects(const Voice *voices) {
    int count = 0;
    for (int i = 0; i < EFFECTS_COUNT; i++)
        count += voices[i].changes & 1;
    return count;
}

// 0803E44C
Voice *suspend_effects(Voice *voices) {
    Voice *saved = ALLOCATE(EFFECTS_COUNT * sizeof(Voice)), *to = saved;
    for (int i = 0; i < EFFECTS_COUNT; i++)
        saved[i].changes = 0;
    for (int i = 0; i < EFFECTS_COUNT; i++) {
        Voice *v = &voices[i];
        if (!looping(v))
            continue;
        v->changes &= ~1;
        COPY_B(to, v, sizeof(Voice));
        to->changes |= 1;
        to++;
    }
    return saved;
}

// 0803E4A0
void resume_effects(Voice *voices, Voice *saved) {
    for (int i = 0; i < EFFECTS_COUNT; i++)
        if (looping(&saved[i]))
            add_effect_voice(voices, &saved[i]);
    RELEASE(saved);
}

// ---------------------------------------------------------------------------
// Effects of music: table 087B6904, called in the first step of a line.

// 0803E4E4
void start_note(TrackA *t) {
    unsigned mask = t->mask;
    if (mask & 0x11) {
        if (t->note == 255) { // end of note
            t->flags &= ~4;
            t->voice.changes &= ~1;
            return;
        }
        uint32_t pitch = PERIODS[t->note];
        t->volume = t->row_volume;
        t->pitch = pitch;
        t->flags = 4;
        if (mask & 0x20) { // Same sample
            t->voice.pitch = pitch;
            t->voice.volume = t->volume;
            t->voice.changes |= 23;
        } else {
            t->voice.sample = MUSIC->song->samples + t->sample * 12;
            t->voice.pitch = pitch;
            t->voice.volume = t->volume;
            t->voice.changes |= 31;
        }
    } else if (mask & 0x44) {
        set_volume_b(t, t->row_volume);
    }
}

// 0803E574
void effect_speed(TrackA *t) {
    start_note(t);
    MUSIC->speed = t->param;
}

// 0803E58A
void effect_jump(TrackA *t) {
    start_note(t);
    MUSIC->row = MUSIC->rows - 1;
    MUSIC->order = t->param - 1;
}

// 0803E608
void effect_volume_slide(TrackA *t) {
    start_note(t);
    if (t->param)
        t->volume_slide = t->param;
    int way = read_volume_slide_b(t);
    if (way <= 0)
        return;
    t->tick = way == SLIDE_UP ? TICK_VOLUME_UP : TICK_VOLUME_DOWN;
    t->flags |= 1;
    slide_at_once_b(t, way);
}

// 0803E6AA
void effect_slide_down(TrackA *t) {
    start_note(t);
    if (t->param)
        t->slide = t->param;
    if (!(t->flags & 4))
        return;
    unsigned p = t->slide, high = p >> 4;
    if (high == 15) {
        set_pitch_b(t, t->pitch * DOWN[p & 15] >> 16);
    } else if (high == 14) {
        set_pitch_b(t, t->pitch * FINE_DOWN[p & 15] >> 16);
    } else {
        t->tick = TICK_SLIDE_DOWN;
        t->flags |= 1;
    }
}

// 0803E738
void effect_slide_up(TrackA *t) {
    start_note(t);
    if (t->param)
        t->slide = t->param;
    if (!(t->flags & 4))
        return;
    unsigned p = t->slide, high = p >> 4;
    if (high == 15) {
        set_pitch_b(t, t->pitch * UP[p & 15] >> 14);
    } else if (high == 14) {
        set_pitch_b(t, t->pitch * FINE_UP[p & 15] >> 15);
    } else {
        t->tick = TICK_SLIDE_UP;
        t->flags |= 1;
    }
}

// 0803E848
void effect_reach(TrackA *t) {
    if (t->param)
        t->slide = t->param;
    if (!(t->flags & 4))
        return;
    int moving = t->flags & 8;
    if (t->mask & 0x11) {
        moving = t->note != 255;
        if (moving) {
            t->target = PERIODS[t->note];
            t->flags |= 8;
        }
    }
    if (moving) {
        t->tick = t->target > t->pitch ? TICK_REACH_UP : TICK_REACH_DOWN;
        t->flags |= 1;
    }
    if (t->mask & 0x44)
        set_volume_b(t, t->row_volume);
}

// 0803E904
void effect_vibrato(TrackA *t) {
    start_note(t);
    if (t->flags & 4)
        begin_vibrato(t, 4);
}

// 0803E954
void vibrate_down(TrackA *t) {
    int volume = (int8_t)(t->volume - t->step);
    if (volume <= 0) {
        volume = 0;
        t->tick = TICK_VIBRATO;
    }
    set_volume_b(t, volume);
    VIBRATE(t);
}

// 0803E97E
void vibrate_up(TrackA *t) {
    int volume = (int8_t)(t->volume + t->step);
    if (volume >= 64) {
        volume = 64;
        t->tick = TICK_VIBRATO;
    }
    set_volume_b(t, volume);
    VIBRATE(t);
}

// 0803E9A8
void effect_vibrato_volume(TrackA *t) {
    start_note(t);
    if (t->param)
        t->volume_slide = t->param;
    if (!(t->flags & 4))
        return;
    if (t->mask & 0x11)
        t->phase = 0;
    int way = read_volume_slide_b(t);
    if (way > 0) {
        t->tick = way == SLIDE_UP ? TICK_VIBRATO_UP : TICK_VIBRATO_DOWN;
        slide_at_once_b(t, way);
    } else if (way == SLIDE_DONE) {
        t->tick = TICK_VIBRATO;
    }
    t->flags |= 1;
    VIBRATE(t);
}

// 0803EB6C
void effect_offset(TrackA *t) {
    start_note(t);
    if (!(t->mask & 0x11))
        return;
    t->voice.position = t->param << 22;
    t->voice.changes &= ~4;
    t->voice.mode &= ~4;
}

// 0803EBC4
void effect_retrigger(TrackA *t) {
    start_note(t);
    if (t->param)
        t->retrigger = t->param;
    t->tick = TICK_RETRIGGER;
    t->wait = t->retrigger & 15;
    t->flags = (t->flags & ~3) + 2;
}

// 0803EBF8
void delay_note(TrackA *t) {
    if (!--t->wait)
        start_note(t);
}

// 0803EC3C
void effect_tempo(TrackA *t) {
    start_note(t);
    PlayerB *p = MUSIC;
    p->tempo = t->param;
    p->length = DIVIDE(t->param, 40000);
}

// 0803EC5A
void effect_fine_vibrato(TrackA *t) {
    start_note(t);
    begin_vibrato(t, 1);
}

// 0803ECA6
void effect_pan(TrackA *t) {
    start_note(t);
    t->pan = t->param;
    t->voice.pan = t->param;
    t->voice.changes |= 16;
}

// 0803ECC6
void reach_up_louder(TrackA *t) {
    uint32_t pitch = t->pitch * UP[t->slide] >> 14;
    reach_with_volume(t, pitch, pitch < t->target, 1);
}

// 0803ED2A
void reach_down_louder(TrackA *t) {
    uint32_t pitch = t->pitch * DOWN[t->slide] >> 16;
    reach_with_volume(t, pitch, pitch < t->target, 1);
}

// 0803EDBC
void reach_up_softer(TrackA *t) {
    uint32_t pitch = t->pitch * UP[t->slide] >> 14;
    reach_with_volume(t, pitch, pitch > t->target, 0);
}

// 0803EE20
void reach_down_softer(TrackA *t) {
    uint32_t pitch = t->pitch * DOWN[t->slide] >> 16;
    reach_with_volume(t, pitch, pitch < t->target, 0);
}

// 0803F15A
void skip_pattern(PlayerB *p) {
    for (int i = 0; i < TRACKS; i++) {
        TrackA *t = &p->tracks[i];
        t->flags = 0;
        t->byte95 = 0;
        t->mask = 0;
        t->voice.changes = 0;
        t->voice.owner = t;
    }
    p->row = p->rows;
    p->ticks = 1;
}

// 0803F1B8
void start_sound(SoundA *s) {
    s->now = 0;
    s->done = 0;
    s->busy = 0;
    FILL(MEM_EWRAM, 0, 0x800);
    CLEAR_EFFECTS(s->effects);
    CLEAR_TRACKS(&s->music);
    REG16(IO_SOUNDCNT_X) = 0x80; // sound on
    REG16(IO_SOUNDCNT_H) = 0x9A0E;
    REG32(IO_DMA1SAD) = MEM_EWRAM; // DMA 1: left buffer to file A
    REG32(IO_DMA1DAD) = IO_FIFO_A;
    REG16(IO_DMA1CNT_L) = 4;
    REG16(IO_DMA1CNT_H) = 0xB660;
    REG32(IO_DMA2SAD) = (MEM_EWRAM + 0x600); // DMA 2: Right buffer to B-line
    REG32(IO_DMA2DAD) = IO_FIFO_B;
    REG16(IO_DMA2CNT_L) = 4;
    REG16(IO_DMA2CNT_H) = 0xF660;
    REG16(IO_SOUNDCNT_L) = 0;
    INTERRUPTS->handlers[10] = RAM_code_sound_transfer; // end of DMA 2: routine copied in IWRAM
    REG16(IO_IE) |= 0x400;
    REG16(IO_TM0CNT_L) = 0xFBE6; // 1,050 cycles per sample
    REG16(IO_TM0CNT_H) = 0x80;
    SET_MUSIC_VOLUME(&s->music, 4);
    SET_EFFECTS_VOLUME(s->effects, 8);
}

// 0803F24A
void stop_sound(void) {
    WAIT_INTERRUPT(0x400);
    REG16(IO_TM0CNT_H) = 0;
    REG16(IO_DMA1CNT_H) = 0;
    REG16(IO_DMA2CNT_H) = 0;
    REG16(IO_SOUNDCNT_X) = 0;
}

// 0803F28E
void resume_sound(SoundA *s) {
    (void)s;
    REG16(IO_TM0CNT_H) = 0x80;
}

// 0803F3D8
void ignore_interrupt(void) {}

void stop_effects(Voice *v) {
    for (int i = 0; i < EFFECTS_COUNT; i++, v++)
        v->changes &= ~1;
}

// 0803E378
Voice *play_effect(Voice *v, uintptr_t sample, int volume, int pan) {
    for (int i = 0; i < EFFECTS_COUNT; i++) {
        HOLD(i);
        if (__builtin_expect((v[i].changes << 31) != 0, 0))
            continue;
        HOLD(i);
        v += i;
        int pitch = 1 << 14;
        HOLD(pitch);
        v->sample = sample;
        v->pitch = pitch;
        v->volume = volume;
        v->pan = pan;
        v->changes = 31;
        int spare; // one copy too: the return of the ROM (pop, bx) lasts as much more
        COPY(spare, i);
        return v;
    }
    return 0;
}

// 0803E3E4
void clear_effects(Voice *v) {
    for (int i = 0; i < EFFECTS_COUNT; i++) {
        HOLD(i);
        v[i].changes = 0;
    }
}

// 0803E3F6
void update_effects(Voice *v) {
    for (int i = 0; i < EFFECTS_COUNT; i++) {
        HOLD(i);
        UPDATE_VOICE(&v[i]);
    }
}

// 0803E40C
void mix_effects(Voice *v, uint32_t *out, int count) {
    for (int i = 0; i < EFFECTS_COUNT; i++) {
        HOLD(i);
        MIX_VOICE(&v[i], out, count);
    }
}

// 0803E42A
void set_effects_volume(Voice *v, int volume) {
    for (int i = 0; i < EFFECTS_COUNT; i++, v++) {
        v->master = volume;
        v->changes |= 16;
    }
}

#pragma GCC push_options
#pragma GCC optimize("O2")

// 0803E5AC
void lower_volume(Track *t) {
    int volume = (int8_t)(t->volume - t->step);
    if (volume <= 0) {
        volume = 0;
        t->flags &= ~3;
    }
    set_volume(t, volume);
}

// 0803E5DA
void raise_volume(Track *t) {
    int volume = (int8_t)(t->volume + t->step);
    if (volume >= 64) {
        volume = 64;
        t->flags &= ~3;
    }
    set_volume(t, volume);
}

// 0803E68C
void slide_down(Track *t) { set_pitch(t, t->pitch * DOWN[t->slide] >> 16); }

// 0803E71A
void slide_up(Track *t) { set_pitch(t, t->pitch * UP[t->slide] >> 14); }

// 0803E7C4
void reach_down(Track *t) {
    uint32_t pitch = t->pitch * DOWN[t->slide] >> 16;
    if (pitch < t->target) {
        pitch = t->target;
        t->flags &= ~11;
    }
    set_pitch(t, pitch);
}

// 0803E806
void reach_up(Track *t) {
    uint32_t pitch = t->pitch * UP[t->slide] >> 14;
    if (pitch > t->target) {
        pitch = t->target;
        t->flags &= ~11;
    }
    set_pitch(t, pitch);
}

// 0803E8BC
void vibrate(Track *t) {
    unsigned phase = (t->phase + t->speed) & 63;
    t->phase = phase;
    int offset = t->depth * WAVE[phase] >> 6;
    t->voice.pitch =
        offset < 0 ? t->pitch * FINE_DOWN[-offset] >> 16 : t->pitch * FINE_UP[offset] >> 15;
    t->voice.changes |= 2;
}

// 0803EA6C
void effect_reach_volume(Track *t) {
    if (t->param)
        t->volume_slide = t->param;
    if (!(t->flags & 4))
        return;
    if (t->mask & 0x44)
        set_volume(t, t->row_volume);
    int way = read_volume_slide(t);
    if (way > 0)
        slide_at_once(t, way);
    else
        way = 0;
    if (t->mask & 0x11) {
        if (t->note == 255)
            return;
        t->target = PERIODS[t->note];
        t->flags |= 8;
    }
    // Without a goal, the ROM first chooses the volume alone, then crushes this choice.
    t->tick = SLIDES[t->target > t->pitch ? way : way + 3];
    t->flags |= 1;
}

// 0803EB98
void retrigger(Track *t) {
    if (--t->wait)
        return;
    t->voice.changes |= 5;
    t->wait = t->retrigger & 15;
    t->flags |= 4;
}

// 0803EC10
void effect_delay(Track *t) {
    t->wait = t->param;
    t->tick = TICK_DELAY;
    t->flags = (t->flags & ~3) + 2;
}

// 0803EC2A
void set_tempo(Player *p, int tempo) {
    p->tempo = tempo;
    p->length = DIVIDE(tempo, 40000);
}

void play_track_row(Track *t) {
    unsigned flags = t->flags & ~3;
    t->flags = flags;
    if (flags & 4 && t->voice.pitch != t->pitch) { // end of vibrato
        t->voice.pitch = t->pitch;
        t->voice.changes |= 2;
    }
    if (t->mask)
        CALL(void (*)(Track *), EFFECT_TABLE[t->mask & 0x88 ? t->effect : 0])(t);
}

// 0803EEC8
void tick_track(Track *t) {
    unsigned flags = t->flags, kind = flags & 3;
    if (kind && (kind != 1 || flags & 4))
        CALL(void (*)(Track *), t->tick)(t);
}

// 0803EEE4
void read_row(Player *p) {
    const uint8_t *data;
    if (++p->row >= p->rows) {
        const Song *song = p->song;
        int order = p->order + 1;
        if (song->order[order] == 255)
            order = 0;
        p->order = order;
        data = song->patterns[song->order[order]];
        p->row = 0;
        p->rows = *data++;
    } else {
        data = p->data;
    }
    for (int i = 0; i < TRACKS; i++)
        p->tracks[i].mask = 0;
    unsigned head;
    while ((head = *data++)) {
        Track *t = &p->tracks[(int)(head & 15) - 1];
        unsigned mask, kind = head >> 4;
        if (!kind)
            t->last_mask = mask = *data++;
        else if (kind == 1)
            mask = t->last_mask;
        else
            mask = p->song->masks[kind - 2];
        t->mask = mask;
        if (mask & 1)
            t->note = *data++;
        if (mask & 2)
            t->sample = *data++;
        if (mask & 4)
            t->row_volume = *data++;
        if (mask & 8) {
            t->effect = *data++;
            t->param = *data++;
        }
    }
    p->data = data;
}

// 0803EFD0
void tick_music(Player *p) {
    if (!--p->ticks) {
        read_row(p);
        for (int i = 0; i < TRACKS; i++)
            play_track_row(&p->tracks[i]);
        p->ticks = p->speed;
    } else {
        for (int i = 0; i < TRACKS; i++)
            tick_track(&p->tracks[i]);
    }
    for (int i = 0; i < TRACKS; i++)
        UPDATE_VOICE(&p->tracks[i].voice);
}

// 0803F058
void mix_tracks(Player *p, uint32_t *out, int count) {
    for (int i = 0; i < TRACKS; i++)
        MIX_VOICE(&p->tracks[i].voice, out, count);
}

#pragma GCC pop_options

// 0803F07C
void mix_music(Player *p, uint32_t *out, int count) {
    if (p->playing != 1)
        return;
    for (;;) {
        int left = p->left;
        if (__builtin_expect(left >= count, 1)) {
            for (int i = 0; i < TRACKS; i++) {
                HOLD(i);
                MIX_VOICE(&track_at(p, i)->voice, out, count);
            }
            p->left -= count;
            return;
        }
        if (left) {
            volatile int part = left; // in the stack
            for (int i = 0; i < TRACKS; i++) {
                HOLD(i);
                Track *t = track_at(p, i);
                HOLD(t);
                MIX_VOICE(&t->voice, out, part);
            }
            left = p->left;
            out += left;
            count -= left;
        }
        tick_music(p);
        p->left = p->length;
    }
}

// 0803F0E6
void clear_tracks(Player *p) {
    int i = 0, zero = 0;
    HOLD(i);
    HOLD(zero);
    Player *from; // one copy too: the return of the ROM (pop, bx) lasts as much more
    COPY(from, p);
    do {
        Track *t = track_at(from, i);
        HOLD(t);
        int flags = 74; // far from the track: three separate addresses
        HOLD(flags);
        ((uint8_t *)t)[flags] = zero;
        HOLD(zero);
        uint8_t *line = (uint8_t *)t + 80;
        HOLD(line);
        line[15] = zero;
        HOLD(zero);
        line[8] = zero;
        HOLD(zero);
        t->voice.changes = zero;
        i++;
        HOLD(i);
        t->voice.owner = t;
    } while (i < TRACKS);
}

// 0803F110
void start_music(Player *p, const Song *song) {
    p->rows = 1;
    p->ticks = 1;
    p->row = 0;
    p->song = song;
    p->speed = song->speed;
    p->order = -1;
    clear_tracks(p);
    set_tempo(p, song->tempo);
    p->playing = 1;
}

// 0803F18C
void set_music_volume(Player *p, int volume) {
    Track *t = p->tracks;
    for (int i = 0; i < TRACKS; i++, t++) {
        t->voice.master = volume;
        t->voice.changes |= 16;
    }
}

// 0803F3F4
void wait_interrupt(InterruptsA *v, int mask) {
    if (mask << 31 < 0) { // bit 0: image
        if (__builtin_expect(v->seen_bits << 31 < 0, 1)) {
            v->slack = 100; // image already passed
        } else {
            Display *display = DISPLAY;
            HOLD(display);
            int line = display->line;
            line -= 160;
            if (line < 0) {
                HOLD(line);
                line += 227;
            }
            v->slack = line * 0x70e4 >> 16;
        }
    }
    v->seen = 0;
    do
        __asm__ volatile("svc 2" : : : "r0", "r1", "r2", "r3", "cc", "memory");
    while (!(v->seen & mask));
    v->seen_bits &= ~mask;
}

// 0803F26A
void cut_sound(void) {
    REG16(IO_TM0CNT_H) = 0;
    REG16(IO_DMA1CNT_H) = 0;
    REG16(IO_DMA2CNT_H) = 0;
}

// 0803F278
void pause_sound(Sound *s) {
    (void)s;
    wait_interrupt(PLACES->interrupts, 0x400);
    Timer *timer = TIMER_0;
    HOLD(timer);
    WRITE(timer->control, 0);
}

// 0803F296
void mix_sound(Sound *s) {
    volatile int remaining, stop, first, rest; // in the stack, like the ROM
    Voice *volatile voices;
    s->busy = 1;
    int now = s->now, at = s->done;
    int count = (unsigned)(now - at) << 22 >> 22;
    HOLD(count);
    remaining = count;
    if (count < 64)
        goto end;
    s->done = now;
    Voice *effects = s->effects;
    HOLD(effects);
    voices = effects;
    update_effects(effects);
    Player *music = &s->music;
    uint32_t *mixed = s->buffer;
    HOLD(mixed);
    do {
        int half = 1;
        HOLD(half);
        int part = remaining;
        half <<= 9; // 512
        HOLD(half);
        if (part > half)
            part = half;
        mix_music(music, mixed, part);
        mix_effects(voices, mixed, part);
        int stopped = at + part, limit = 1024;
        HOLD(stopped);
        HOLD(limit);
        stop = stopped;
        if (stopped > limit) {
            first = limit - at;
            copy_first(at, stopped - limit, mixed, &first, &rest, (MEM_EWRAM + 0x200));
            copy_rest(s, first, MEM_EWRAM, (MEM_EWRAM + 0x600), &rest);
        } else if (limit = 512, at < limit) {
            HOLD(limit);
            if (stopped > limit) {
                first = limit - at;
                copy_first(at, stopped - limit, mixed, &first, &rest, (MEM_EWRAM + 0x600));
                copy_rest(s, first, (MEM_EWRAM + 0x200), (MEM_EWRAM + 0x400), &rest);
            } else {
                uintptr_t base = (MEM_EWRAM + 0x600);
                HOLD(base);
                COPY_MIX(at + MEM_EWRAM, at + base, mixed, part);
            }
        } else {
            uintptr_t base = (MEM_EWRAM + 0x200);
            HOLD(base);
            COPY_MIX(at + (base << 16), at + base, mixed, part);
        }
        unsigned high = (unsigned)stop << 22;
        HOLD(high);
        count = remaining;
        HOLD(count);
        at = high >> 22;
        HOLD(at);
        remaining = count -= part;
    } while (count);
    CUT(end);
    s->busy = 0;
}

// 0803F3DA
void start_interrupts(void) {
    volatile uint32_t *end = (volatile uint32_t *)0x03007fc0;
    InterruptControl *control = INTERRUPT_CONTROL;
    HOLD(end);
    end[15] = RAM_code_interrupts;
    HOLD(control);
    WRITE(control->enabled, 0x2000);
    int one = 1;
    WRITE(control->master, one);
    HOLD(one);
    WRITE(((Display *)(one << 26))->status, 24);
}

// 0803FCB4
void matrix_identity(Matrix *m) {
    m->a = m->d = 1024;
    m->b = m->c = m->x = m->y = 0;
}

// 0803FD76
void matrix_multiply(Matrix *out, const Matrix *m, const Matrix *n) {
    Matrix r;
    r.a = sum_products(m->a, n->a, m->b, n->c);
    r.b = sum_products(m->a, n->b, m->b, n->d);
    r.c = sum_products(m->c, n->a, m->d, n->c);
    r.d = sum_products(m->c, n->b, m->d, n->d);
    r.x = sum_products(m->x, n->a, m->y, n->c) + n->x;
    r.y = sum_products(m->x, n->b, m->y, n->d) + n->y;
    *out = r;
}

// 0803FED2
void matrix_invert(Matrix *out, const Matrix *m) {
    Matrix r;
    int area = (m->a * m->d >> 10) - (m->b * m->c >> 10);
    r.a = DIVIDE(area, m->d << 10);
    r.b = DIVIDE(area, -m->b << 10);
    r.c = DIVIDE(area, -m->c << 10);
    r.d = DIVIDE(area, m->a << 10);
    invert_move(&r, m);
    *out = r;
}

// 0803FF7C
void matrix_invert_unit(Matrix *out, const Matrix *m) {
    Matrix r = {m->d, -m->b, -m->c, m->a, 0, 0};
    invert_move(&r, m);
    *out = r;
}
