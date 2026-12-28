// Wireless session on the host.
#include "../addresses.h"
#include <stdint.h>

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

typedef struct {
    uint16_t id;
    uint8_t slot, multiboot; // +2
    uint16_t serial;         // +4
    uint8_t names[26];       // +6
} Partner;

#define SLOTS 4

typedef struct {
    uint8_t role, count;     // +00: role 1 parent, 0 son, FF none
    uint8_t connected, lost; // +02: one bit per box
    uint8_t unknown4[4];
    uint8_t parents_found; // +08
    uint8_t unknown9[11];
    Partner partners[SLOTS]; // +14
    Partner self;            // +94
} RadioStatus;

typedef struct {
    uint16_t send_state; // +00
    uint8_t unknown2[24];
    uint8_t slots; // +1A: remaining cells
    uint8_t unknown1B[17];
    uint8_t first_slots, pad2D[7]; // +2C: boxes initially specified
    uint16_t receive_state;        // +34
} NiSlot;

typedef struct {
    uint8_t unknown0[18], fresh;
} UniSlot; // +12: new data

typedef struct {
    uint8_t accepted, accepted_count;
    uint8_t child_clock_slave; // +02
    uint8_t acknowledged;      // +03: boxes which have acknowledged receipt
    uint8_t unknown4[16];
    uint16_t parameters[2]; // +14
} LinkManager;

// List of players, sent by the parent to all the sons before the game.
typedef struct {
    uint8_t unknown0, closed; // +00: the game starts
    uint8_t present, count;   // +02: bit 0 parent, bit 1 + n box n
    uint8_t unknown4[50];
    uint16_t ids[5]; // +36: parent, then each box
} Players;

typedef struct {
    uint8_t number, step, players, pad3;
    uint32_t words[1 + SLOTS]; // +4: parent, then each box
} Frame;

typedef struct {
    uint8_t number, step, pad2[2];
    uint32_t word;
} Reply;

typedef struct {
    uint8_t empty, first, last, count;
    Frame frames[4];
} FrameQueue;

typedef struct {
    uint8_t busy;                   // +00: shipment requested, not yet completed
    uint8_t joined, announced;      // +01: boxes of the yarns, then those of the last ad
    uint8_t slot;                   // +03: first box occupied; it is she who carries the shipment
    uint8_t announce;               // +04: ANNOUNCE_...
    uint8_t dropped;                // +05: boxes to cut after missed ad
    uint8_t phase, closing;         // +06: closing asks the end of the game
    uint8_t step, unknown9;         // +08
    uint8_t received, acknowledged; // +0A: like Players.present
    uint8_t unknownC, late;         // +0C: late: a son did not acknowledge receipt
    uint8_t leaving, cut;           // +0E: yarns that leave, then cut
    uint8_t link_lost;              // +10
    uint8_t send_ready;             // +11
    uint8_t pause;                  // +12: asks for the dialogue break
    uint8_t unknown13, sent_count;  // +13
    uint8_t unheard_answers, lost_answers; // +15: incomplete exchange meters
    uint8_t pad17;
    uint32_t late_count;                                  // +18
    uint8_t last_number[SLOTS];                           // +1C
    uint8_t missed[SLOTS], repeated[SLOTS], older[SLOTS]; // +20, +24, +28
    Frame outgoing;                                       // +2C
    Reply replies[SLOTS];                                 // +44
    FrameQueue queue;                                     // +64
    Frame frame;                                          // +C8
} Parent;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

// Function of this given slice as a reminder: the original address, whether or not the C is
// placed.
#define HERE(address) ((address) | 1)

#define TIMER2 (*(volatile int16_t *)IO_TM2CNT_L)
#define FILL_BYTES(to, value, bytes)                                                               \
    CALL(void (*)(void *, int, unsigned), ROM_fill_halves)(to, value, bytes)
#define BASE ((LinkBase *)RAM_base)
#define LINK ((Link *)RAM_exchange)
#define rfu_LMAN_REQ_sendData(change_clock)                                                        \
    CALL(void (*)(int), ROM_rfu_LMAN_REQ_sendData)(change_clock)
#define rfu_LMAN_initializeRFU(settings)                                                           \
    CALL(void (*)(const RadioSettings *), ROM_rfu_LMAN_initializeRFU)(settings)
#define rfu_LMAN_powerDownRFU() CALL(void (*)(void), ROM_rfu_LMAN_powerDownRFU)()

#define rfu_LMAN_establishConnection(role, period, name_period, serials)                           \
    CALL(int (*)(int, int, int, const uint16_t *), ROM_rfu_LMAN_establishConnection)               \
    (role, period, name_period, serials)

#define rfu_LMAN_stopManager(reset) CALL(void (*)(int), ROM_rfu_LMAN_stopManager)(reset)
#define rfu_LMAN_manager_entity(random)                                                            \
    CALL(void (*)(unsigned), ROM_rfu_LMAN_manager_entity)(random)
#define rfu_LMAN_setMSCCallback(f) CALL(void (*)(uintptr_t), ROM_rfu_LMAN_setMSCCallback)(f)
#define rfu_LMAN_setLMANCallback(f) CALL(void (*)(uintptr_t), ROM_rfu_LMAN_setLMANCallback)(f)
#define rfu_REQ_stopMode() CALL(void (*)(void), ROM_rfu_clearAllSlot)()
#define rfu_REQ_PARENT_resumeRetransmitAndChange()                                                 \
    CALL(void (*)(void), ROM_rfu_REQ_PARENT_resumeRetransmitAndChange)()
#define rfu_waitREQComplete() CALL(void (*)(void), ROM_rfu_waitREQComplete)()
#define rfu_REQ_disconnect(slots) CALL(void (*)(int), ROM_rfu_REQ_disconnect)(slots)
#define rfu_clearSlot(kind, slot) CALL(void (*)(int, int), ROM_rfu_clearSlot)(kind, slot)
#define rfu_setRecvBuffer(kind, slot, to, bytes)                                                   \
    CALL(void (*)(int, int, void *, int), ROM_rfu_setRecvBuffer)(kind, slot, to, bytes)
#define rfu_NI_setSendData(slots, frame, from, bytes)                                              \
    CALL(int (*)(int, int, const void *, int), ROM_rfu_NI_setSendData)(slots, frame, from, bytes)
#define rfu_UNI_setSendData(slots, from, bytes)                                                    \
    CALL(int (*)(int, const void *, int), ROM_rfu_UNI_setSendData)(slots, from, bytes)
#define rfu_UNI_changeAndReadySendData(slot, from, bytes)                                          \
    CALL(void (*)(int, const void *, int), ROM_rfu_UNI_changeAndReadySendData)(slot, from, bytes)
#define rfu_UNI_readySendData(slot) CALL(void (*)(int), ROM_rfu_UNI_readySendData)(slot)
#define rfu_UNI_clearRecvNewDataFlag(slot)                                                         \
    CALL(void (*)(int), ROM_rfu_UNI_clearRecvNewDataFlag)(slot)
#define rfu_REQ_recvData() CALL(void (*)(void), ROM_rfu_REQ_recvData)()
#define OPEN_RADIO() CALL(void (*)(void), ROM_start_wireless)()
#define CLOSE_RADIO() CALL(void (*)(void), ROM_stop_wireless)()
enum { KIND_NI_SEND = 4, KIND_NI_RECEIVE = 8, KIND_UNI_RECEIVE = 16, KIND_NI_BUFFER = 32 };
enum {
    NI_SENT = 0x26,
    NI_SEND_FAILED = 0x27,
    NI_RECEIVED = 0x46,
    NI_RECEIVED_SENDER_UNKNOWN = 0x47,
    NI_RECEIVE_FAILED = 0x48
};
#define RADIO (*(const RadioStatus *const volatile *)RAM_link)
#define NI_SLOTS ((const volatile NiSlot *const *)RAM_reliable)
#define UNI_SLOTS ((const volatile UniSlot *const *)RAM_fast)
#define LMAN ((volatile LinkManager *)RAM_lman)
#define PLAYERS_SEEN                                                                               \
    (*(volatile uint8_t *)RAM_players_seen) // last list of players processed; read by 042000
#define PLAYERS ((Players *)RAM_players)
#define SLOT_BIT(slot) (2 << (slot))

// Common step between the two roles.
#define STATE (*(volatile uint8_t *)RAM_state)

#define NEXT_STATE (*(volatile uint8_t *)RAM_next_state) // taken after RADIO_SWITCH

enum {
    RADIO_IDLE = 0,
    RADIO_START = 1,
    RADIO_STARTING = 2,
    RADIO_HOST = 3,
    RADIO_HOSTING = 4,
    RADIO_SEARCH = 5,
    RADIO_SEARCHING = 6,
    RADIO_JOIN = 7,
    RADIO_JOINING = 8,
    RADIO_STOP = 9,
    RADIO_STOPPING = 10,
    RADIO_POWER_DOWN = 11,
    RADIO_POWERING_DOWN = 12,
    RADIO_NAMING = 13,
    RADIO_RECOVERING = 14,
    RADIO_LEAVE = 16,
    RADIO_ANNOUNCE = 34,
    RADIO_WAIT_PLAYERS = 37,
    RADIO_PARENT_PLAY = 48,
    RADIO_CHILD_PLAY = 49,
    RADIO_END = 50,
    RADIO_LOST = 51,
    RADIO_FAILED = 52,
    RADIO_SWITCH = 63,
};

// Messages from the liaison manager.
enum {
    MESSAGE_INITIALIZED = 0x00,
    MESSAGE_PARENT_FOUND = 0x20,
    MESSAGE_SEARCH_EXPIRED,
    MESSAGE_CONNECTED,
    MESSAGE_CONNECT_FAILED,
    MESSAGE_NAME_SENT,
    MESSAGE_NAME_FAILED,
    MESSAGE_LOST = 0x30,
    MESSAGE_RECOVERING,
    MESSAGE_RECOVERED,
    MESSAGE_RECOVERY_FAILED,
    MESSAGE_DISCONNECTED = 0x40,
    MESSAGE_POWER_DOWN = 0x42,
    MESSAGE_STOPPED,
    MESSAGE_RESET,
    MESSAGE_RECEIVED = 0x50,
    MESSAGE_REQUEST_ERROR = 0xF0,
    MESSAGE_WATCHDOG,
    MESSAGE_CLOCK_ERROR,
    MESSAGE_FATAL = 0xFF,
};

// Dialogue of the game. The parent sends a frame to all, each son answers by a package that
// resumes the step.
enum {
    STEP_NONE = 0,
    STEP_PLAY = 1,
    STEP_PAUSE = 2,
    STEP_RESUME = 4,
    STEP_RESUMING = 5,
    STEP_CHILD_LEAVES = 6,
    STEP_PARENT_LEAVES = 7,
    STEP_PAUSED = 0x83,
    STEP_LEAVING = 0x88,
    STEP_CLOSED = 0x8F,
};

#define CLEAR_QUEUE(q) CALL(void (*)(FrameQueue *), ROM_init_packets)(q)
#define PUSH_FRAME(q, frame) CALL(void (*)(FrameQueue *, const Frame *), ROM_push_packet)(q, frame)
#define TAKE_FRAME(q, to) CALL(int (*)(FrameQueue *, Frame *), ROM_take_packet)(q, to)
#define NOTE_PLAYERS(s, frame) CALL(void (*)(void *, const Frame *), ROM_read_packet)(s, frame)
#define RECEIVE(packet)                                                                            \
    METHOD(void (*)(void *, const void *), LINK->channel, 4)(LINK->channel, packet)
enum { PHASE_NEW, PHASE_CONNECTING, PHASE_CONNECTED, PHASE_PLAYING };
enum {
    ANNOUNCE_PENDING = 1,
    ANNOUNCE_RUNNING = 2,
    ANNOUNCE_CHANGED = 4,
    ANNOUNCE_FINAL = 0x40,
    ANNOUNCE_DONE = 0x80
};
#define PARENT ((Parent *)RAM_parent)
#define PLAY_COUNTDOWN (*(int32_t *)RAM_play_countdown)

// The channel writes in the common package, here a single word.
ALWAYS uint32_t next_word(void) {
    METHOD(void (*)(void *, void *), LINK->channel, 8)(LINK->channel, &BASE->sent);
    return BASE->sent.word;
}

ALWAYS void disconnect_slots(int slots) {
    rfu_REQ_disconnect(slots);
    rfu_waitREQComplete();
}

ALWAYS int all_slots(void) { return RADIO->connected | RADIO->lost; }

ALWAYS unsigned random_seed(void) {
    // The original reads the half-word whose address is the extended timer 2 in sign: probably a
    // de-reference of too much.
    return *(const volatile uint16_t *)(intptr_t)TIMER2;
}

// ---------------------------------------------------------------------------
// Wireless session, parent side (table 0804B868).

// 0804185C
void reset_parent_session(void) { PARENT->phase = PHASE_NEW; }

// 08041864
void open_parent_session(void) {
    OPEN_RADIO();
    PARENT->phase = PHASE_NEW;
}

// 08041872
void close_parent_session(void) { CLOSE_RADIO(); }

// 0804187A
void prepare_parent_frame(void) {
    Parent *p = PARENT;
    Frame *out = &p->outgoing;
    if (p->step == STEP_CLOSED || PLAYERS->present & ~p->acknowledged)
        return;

    int step = out->step, number = out->number;
    if (step == STEP_PLAY)
        PUSH_FRAME(&p->queue, out);
    p->send_ready = 0;
    FILL_BYTES(out, 0, sizeof *out);
    unsigned present = PLAYERS->present;
    for (int i = 0; i < SLOTS; ++i) {
        if (!(present & SLOT_BIT(i)))
            continue;
        const Reply *r = &p->replies[i];
        if (r->step == STEP_PLAY || r->step == STEP_RESUMING || r->step == STEP_CHILD_LEAVES)
            out->words[1 + i] = r->word;
        if (r->step == STEP_CHILD_LEAVES)
            p->leaving |= SLOT_BIT(i);
    }

    if (!p->closing) {
        if (p->cut) {
            disconnect_slots(p->cut >> 1);
            p->leaving ^= p->cut;
            p->cut = 0;
        }
        switch (step) {
        case STEP_RESUMING:
            p->step = STEP_PLAY;
            // fall through
        case STEP_PLAY:
            if (p->pause) {
                p->step = STEP_PAUSE;
                p->pause = 0;
            }
            out->words[0] = next_word();
            break;
        case STEP_PAUSE:
            p->step = STEP_PAUSED;
            break;
        case STEP_RESUME:
            p->step = STEP_RESUMING;
            break;
        }
        out->step = p->step == STEP_PAUSED ? STEP_RESUME : p->step;
        out->players = PLAYERS->present;
        if (p->leaving) {
            out->players &= ~p->leaving;
            p->cut = p->leaving;
        }
        out->number = number + 1;
        p->acknowledged = p->received = 1;
        ++p->sent_count;
    } else if (p->step != STEP_PARENT_LEAVES) {
        p->step = STEP_PARENT_LEAVES;
        p->unknown9 = 0;
        out->step = STEP_PARENT_LEAVES;
        out->players = present;
        p->acknowledged = 1;
    } else {
        p->step = STEP_LEAVING;
    }
    if (PLAYERS->count > 1 && !(p->step & 0x80))
        p->send_ready = 1;
}

// 080419D6
int update_parent_play(RadioSession *s) {
    Parent *p = PARENT;
    if (PLAY_COUNTDOWN-- == 0) {
        PLAY_COUNTDOWN = 7200;
        return 1;
    }
    // Wait until the end of the shipment. The original does not read the memory: it would remain
    // blocked if the shipment still lasted.
    unsigned busy = p->busy;
    while (busy == 1)
        __asm__ volatile("" : "+l"(busy));

    rfu_LMAN_manager_entity(0);
    if (p->link_lost && p->late) {
        p->late = 0;
        p->acknowledged = p->received = 1;
        p->link_lost = 0;
    }
    prepare_parent_frame();

    if (!RADIO->lost && STATE == RADIO_PARENT_PLAY && p->send_ready) {
        p->busy = 1;
        if (!p->late) {
            rfu_UNI_changeAndReadySendData(p->slot, &p->outgoing, sizeof p->outgoing);
            rfu_LMAN_REQ_sendData(1);
        } else {
            rfu_REQ_PARENT_resumeRetransmitAndChange();
        }
    }

    if (TAKE_FRAME(&p->queue, &p->frame)) {
        RECEIVE(&p->frame.words[1]); // the answer of the first son
        NOTE_PLAYERS(s, &p->frame);
    }
    if (p->step == STEP_LEAVING && p->queue.empty == 1) {
        p->step = STEP_CLOSED;
        if (PLAYERS->count != 1)
            disconnect_slots(all_slots());
        STATE = RADIO_END;
    }

    switch (STATE) {
    case RADIO_POWER_DOWN:
        rfu_LMAN_powerDownRFU();
        STATE = RADIO_POWERING_DOWN;
        break;
    case RADIO_SWITCH:
        STATE = NEXT_STATE;
        break;
    case RADIO_END:
        rfu_REQ_stopMode();
        return 0;
    case RADIO_FAILED:
        return 0;
    }
    return 1;
}

// 08041B10
void parent_play_sent(void) { rfu_REQ_recvData(); }

// 08041B18
void collect_replies(void) {
    Parent *p = PARENT;
    if (p->step == STEP_CLOSED)
        return;
    for (int i = 0; i < SLOTS; ++i) {
        if (!(PLAYERS->present & SLOT_BIT(i)) || !UNI_SLOTS[i]->fresh)
            continue;
        p->received |= SLOT_BIT(i);
        rfu_UNI_clearRecvNewDataFlag(i);
        Reply *r = &p->replies[i];
        uint8_t last = p->last_number[i];
        if (r->number != (uint8_t)(last + 1)) {
            if (r->number == last) {
                ++p->repeated[i];
                r->word = 0;
            } else if (r->number == (uint8_t)(last - 1)) {
                ++p->older[i];
                r->word = 0;
            } else {
                ++p->missed[i];
            }
        }
        p->last_number[i] = r->number;
    }
    int silent = PLAYERS->present & ~p->received, unheard = PLAYERS->present & ~p->acknowledged;
    if (!silent && unheard)
        ++p->unheard_answers;
    if (silent && !unheard)
        ++p->lost_answers;
}

// 08041BDC
void check_acknowledgements(void) {
    Parent *p = PARENT;
    p->acknowledged |= LMAN->acknowledged << 1;
    if (PLAYERS->present & ~p->acknowledged) {
        p->late = 1;
        ++p->late_count;
    } else {
        p->late = 0;
        p->send_ready = 0;
    }
}

// 08041C0A
void parent_play_message(int message) {
    Parent *p = PARENT;
    switch (message) {
    case MESSAGE_LOST:
    case MESSAGE_RECOVERY_FAILED:
        p->link_lost = 1;
        STATE = RADIO_POWER_DOWN;
        break;
    case MESSAGE_DISCONNECTED:
    case MESSAGE_RESET:
        STATE = RADIO_POWER_DOWN;
        break;
    case MESSAGE_POWER_DOWN:
        STATE = RADIO_FAILED;
        break;
    case MESSAGE_RECEIVED:
        check_acknowledgements();
        collect_replies();
        p->busy = 0;
        break;
    case MESSAGE_REQUEST_ERROR:
        if (LMAN->parameters[0] == 0x26) { // refusal: no gravity when no one is present
            if (p->step == STEP_CLOSED || PLAYERS->count == 1)
                LMAN->parameters[1] = 0;
            break;
        }
        if (!LMAN->parameters[1])
            break;
        // fall through
    case MESSAGE_WATCHDOG:
    case MESSAGE_CLOCK_ERROR:
        STATE = RADIO_END;
        p->busy = 0;
        break;
    case MESSAGE_FATAL:
        STATE = RADIO_SWITCH;
        NEXT_STATE = RADIO_FAILED;
        p->busy = 0;
        break;
    }
}

// 08041CE4
void start_parent_play(void) {
    Parent *p = PARENT;
    p->unknownC = 0;
    FILL_BYTES(&p->outgoing, 0, sizeof p->outgoing);
    FILL_BYTES(p->replies, 0, sizeof p->replies);
    CLEAR_QUEUE(&p->queue);
    p->leaving = p->cut = p->link_lost = p->late = 0;
    p->late_count = 0;
    p->closing = p->unknown13 = p->sent_count = p->unheard_answers = p->lost_answers = p->pause = 0;
    for (int i = 0; i < SLOTS; ++i)
        p->last_number[i] = p->repeated[i] = p->missed[i] = p->older[i] = 0;
    p->received = p->acknowledged = 1;
    p->step = STEP_PLAY;

    PLAYERS_SEEN = PLAYERS->present;
    PLAYERS->present = RADIO->connected << 1 | 1;
    p->outgoing.players = PLAYERS->present;
    p->outgoing.number = 1;
    p->outgoing.step = STEP_PLAY;
    p->send_ready = 1;
    rfu_LMAN_setLMANCallback(HERE(ROM_parent_play_message)); // parent_play_message
    rfu_LMAN_setMSCCallback(HERE(ROM_parent_play_sent));     // parent_play_sent
    for (int i = 0; i < SLOTS; ++i)
        if (PLAYERS->present & SLOT_BIT(i))
            rfu_setRecvBuffer(KIND_UNI_RECEIVE, i, &p->replies[i], sizeof p->replies[i]);
    if (!rfu_UNI_setSendData(PLAYERS->present >> 1, &p->outgoing, sizeof p->outgoing)) {
        for (p->slot = 0; p->slot < SLOTS && !(PLAYERS->present & SLOT_BIT(p->slot)); ++p->slot) {
        }
        rfu_UNI_readySendData(p->slot);
    }
    STATE = RADIO_PARENT_PLAY;
}

// 08041E08
void finish_announcement(void) {
    Parent *p = PARENT;
    if (!(p->announce & ANNOUNCE_RUNNING))
        return;
    const volatile NiSlot *ni = NI_SLOTS[p->slot];
    int missed = 0;
    if (ni->send_state == NI_SENT) {
        missed = ni->first_slots ^ ni->slots;
        rfu_clearSlot(KIND_NI_SEND, p->slot);
        p->announce &= ~ANNOUNCE_RUNNING;
        if (p->announce & ANNOUNCE_FINAL)
            p->announce |= ANNOUNCE_DONE;
    } else if (ni->send_state == NI_SEND_FAILED) {
        missed = ni->first_slots ^ ni->slots;
        rfu_clearSlot(KIND_NI_SEND, p->slot);
        p->announce = 0;
        if (STATE == RADIO_ANNOUNCE)
            STATE = RADIO_HOST;
    }
    p->dropped |= missed;
}

// 08041E82
void write_players(void) {
    Players *l = PLAYERS;
    unsigned joined;
    FILL_BYTES(l, 0, sizeof *l);
    l->closed = (PARENT->announce & ANNOUNCE_FINAL) != 0;
    l->count = 1;
    joined = PARENT->joined;
    for (int i = 0; i < SLOTS; ++i)
        if (joined >> i & 1)
            ++l->count;
    l->present = joined << 1 | 1;
    const RadioStatus *radio = RADIO;
    l->ids[0] = radio->self.id;
    for (int i = 0; i < SLOTS; ++i)
        if (joined >> i & 1)
            l->ids[1 + i] = radio->partners[i].id;
}

// 08041EF6
int announce_players(void) {
    Parent *p = PARENT;
    int changed = 0;
    if (p->announce & ANNOUNCE_RUNNING || RADIO->lost || p->announce & ANNOUNCE_DONE)
        return 0;
    if (STATE == RADIO_ANNOUNCE && !(p->announce & ANNOUNCE_FINAL))
        p->announce |= ANNOUNCE_FINAL | ANNOUNCE_CHANGED | ANNOUNCE_PENDING;
    if (p->announced != p->joined) {
        p->announce |= ANNOUNCE_CHANGED;
        if (RADIO->connected)
            p->announce |= ANNOUNCE_PENDING;
    }
    p->announced = p->joined;
    if (p->announce & ANNOUNCE_CHANGED) {
        write_players();
        p->announce &= ~ANNOUNCE_CHANGED;
        changed = 1;
    }
    if (p->announce & ANNOUNCE_PENDING &&
        !rfu_NI_setSendData(p->joined, 67, PLAYERS, sizeof *PLAYERS)) {
        int slot = 0;
        while (slot < SLOTS && !(RADIO->connected >> slot & 1))
            ++slot;
        p->slot = slot;
        p->announce = (p->announce & ~ANNOUNCE_PENDING) | ANNOUNCE_RUNNING;
    }
    return changed;
}

// 08041F98
int update_parent_connection(RadioSession *s) {
    Parent *p = PARENT;
    unsigned busy = p->busy;
    while (busy == 1)
        __asm__ volatile("" : "+l"(busy)); // as in update_parent_play

    rfu_LMAN_manager_entity(random_seed());
    if (p->dropped) {
        disconnect_slots(p->dropped);
        p->dropped = 0;
    }
    if (RADIO->role == 1) {
        p->busy = 1;
        rfu_LMAN_REQ_sendData(1);
    }
    announce_players();
    finish_announcement();
    if (STATE == RADIO_HOSTING && p->joined && RADIO->connected == p->joined)
        STATE = RADIO_STOP;

    switch (STATE) {
    case RADIO_START:
        rfu_LMAN_initializeRFU(&s->settings);
        STATE = RADIO_STARTING;
        break;
    case RADIO_HOST:
        if (!rfu_LMAN_establishConnection(1, 0, 120,
                                          (const uint16_t *)DATA_in_update_parent_connection))
            STATE = RADIO_HOSTING;
        break;
    case RADIO_STOP:
        rfu_LMAN_stopManager(0);
        STATE = RADIO_STOPPING;
        break;
    case RADIO_POWER_DOWN:
        rfu_LMAN_powerDownRFU();
        STATE = RADIO_POWERING_DOWN;
        break;
    case RADIO_ANNOUNCE:
        if (p->announce & ANNOUNCE_DONE) {
            uint32_t until = BASE->clock + 8;
            while (BASE->clock < until) {
            }
            p->phase = PHASE_CONNECTED;
        }
        break;
    case RADIO_FAILED:
        rfu_REQ_stopMode();
        return 0;
    case RADIO_SWITCH:
        STATE = NEXT_STATE;
        break;
    }
    return 1;
}
