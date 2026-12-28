// Liaison session and its packages.
#include "../addresses.h"
#include <stdint.h>

typedef void (*Void1)(void *);

typedef struct {
    uint8_t id, pad1[3];    // +00: cable console number, FF unknown
    uintptr_t idle_channel; // +04: channel that does nothing
    uintptr_t idle_alarm;   // +08: alert that does nothing
    union {
        uint16_t halves[2];
        uint32_t word;
    } sent;                  // +0C
    volatile int32_t other;  // +10: row of the other console in `received`, 1 for the master
    volatile uint32_t clock; // +14: VBlank of the session
    union {
        uint16_t halves[2];
        uint32_t word;
    } received[2];            // +18
    void *session;            // +20
    volatile uint32_t status; // +24: result of cable_main
    uint8_t ready, pad29[3];  // +28: the other console replied
    int32_t open;             // +2C
} LinkBase;

typedef struct {
    void *channel;           // +0
    void *alarm;             // +4
    void *kept_alarm;        // +8: set aside during access to EEPROM
    volatile uint32_t heard; // +C: last beat where the other console answered
} Link;

typedef struct {
    uintptr_t methods;
    int32_t wait;
} CableSession; // +4: images before believing the connection

// Settings given to rfu_LMAN_initializeRFU.
typedef struct {
    uint8_t frames, timer;         // +0
    uint16_t slots;                // +2
    uint8_t multiboot, pad5;       // +4
    uint16_t serial;               // +6
    const char *game, *user;       // +8
    uint8_t fast_search, recovery; // +10
    uint16_t recovery_period;      // +12
    uint16_t failure_limit;        // +14
} RadioSettings;

typedef struct {
    uintptr_t methods;
    RadioSettings settings;
} RadioSession;
#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define BASE ((LinkBase *)RAM_base)
#define LINK ((Link *)RAM_exchange)

// 08040048
void set_link_session(void *session) {
    void *old = BASE->session;
    if (old) {
        METHOD(Void1, old, 0x10)(old);
        BASE->session = session;
        METHOD(void (*)(void *, int), old, 0)(old, 1);
    } else {
        BASE->session = session;
    }
    session = BASE->session;
    METHOD(Void1, session, 0x0C)(session);
    BASE->clock = 0;
    LINK->heard = BASE->clock;
}

// 08040096
void open_cable_session(void) {
    CableSession *s = ALLOCATE(sizeof *s);
    if (s)
        s->methods = TABLE_CableSession;
    set_link_session(s);
}

// 080400AC
void open_radio_parent_session(void) {
    RadioSession *s = ALLOCATE(sizeof *s);
    if (s)
        s->methods = TABLE_RadioParentSession;
    set_link_session(s);
}

// 080400C2
void open_radio_child_session(void) {
    RadioSession *s = ALLOCATE(sizeof *s);
    if (s)
        s->methods = TABLE_RadioChildSession;
    set_link_session(s);
}

// 080400D8
void open_idle_session(void) {
    uintptr_t *s = ALLOCATE(sizeof *s);
    if (s)
        *s = TABLE_IdleSession;
    set_link_session(s);
}

// 080400EE
void clear_cable_packets(void) {
    for (int i = 0; i < 2; ++i) {
        BASE->sent.halves[i] = 0;
        for (int j = 0; j < 2; ++j)
            BASE->received[j].halves[i] = 0xFFFF;
    }
}

// 0804011A
void fill_sent_packet(void) {
    METHOD(void (*)(void *, void *), LINK->channel, 8)(LINK->channel, &BASE->sent);
}

// 08040130
void deliver_received_packet(void) {
    METHOD(void (*)(void *, const void *), LINK->channel, 4)
    (LINK->channel, &BASE->received[BASE->other]);
}

// 0804014E
void report_link_loss(void) { METHOD(Void1, LINK->alarm, 4)(LINK->alarm); }

// 08040160
void set_link_channel(void *channel) {
    METHOD(Void1, LINK->channel, 0x10)(LINK->channel);
    LINK->channel = channel;
    METHOD(Void1, channel, 0x0C)(channel);
}

// 08040182
void close_link_channel(void) {
    METHOD(Void1, LINK->channel, 0x10)(LINK->channel);
    LINK->channel = &BASE->idle_channel;
}

// 0804019A
void set_link_alarm(void *alarm) {
    METHOD(Void1, LINK->alarm, 0x0C)(LINK->alarm);
    LINK->heard = BASE->clock;
    LINK->alarm = alarm;
    METHOD(Void1, alarm, 8)(alarm);
}

// 080401C2
void clear_link_alarm(void) {
    METHOD(Void1, LINK->alarm, 0x0C)(LINK->alarm);
    LINK->alarm = &BASE->idle_alarm;
}

// 080401DA
void suspend_link_alarm(void) {
    void *alarm = LINK->alarm;
    LINK->kept_alarm = alarm;
    METHOD(Void1, alarm, 0x0C)(alarm);
    LINK->alarm = &BASE->idle_alarm;
}

// 080401F4
void resume_link_alarm(void) {
    void *kept = LINK->kept_alarm;
    METHOD(Void1, LINK->alarm, 0x0C)(LINK->alarm);
    LINK->heard = BASE->clock;
    LINK->alarm = kept;
    METHOD(Void1, kept, 8)(kept);
}
