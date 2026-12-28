// Wireless session on the client.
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
    uint8_t slot;                           // +00: box given by the parent
    uint8_t found_mask;                     // +01: parents found
    uint8_t kept_state;                     // +02: step during a reconnection
    uint8_t unknown3;                       // +03: received 5
    uint8_t found_count, phase;             // +04
    uint8_t step, index;                    // +06: dialog step; rank in player list, 0-4
    uint8_t unknown8, sent_count;           // +08
    uint8_t last_number[SLOTS];             // +0A: only the first serves
    uint8_t missed[SLOTS], repeated[SLOTS]; // +0E, +12
    uint8_t found[10];                      // +16: rank of each parent found
    Reply reply;                            // +20
    Frame incoming;                         // +28
    FrameQueue queue;                       // +40
    Frame frame;                            // +A4
} Child;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

// Function of this given slice as a reminder: the original address, whether or not the C is
// placed.
#define HERE(address) ((address) | 1)

#define REG16(address) (*(volatile uint16_t *)(address))
#define TIMER2 (*(volatile int16_t *)IO_TM2CNT_L)
#define TIMER2_CONTROL REG16(IO_TM2CNT_L) // written on 16 bits: only the starting value changes
#define FILL_BYTES(to, value, bytes)                                                               \
    CALL(void (*)(void *, int, unsigned), ROM_fill_halves)(to, value, bytes)
#define BASE ((LinkBase *)RAM_base)
#define LINK ((Link *)RAM_exchange)
#define rfu_LMAN_REQ_sendData(change_clock)                                                        \
    CALL(void (*)(int), ROM_rfu_LMAN_REQ_sendData)(change_clock)
#define rfu_LMAN_initializeManager(lman, msc)                                                      \
    CALL(int (*)(uintptr_t, uintptr_t), ROM_rfu_LMAN_initializeManager)(lman, msc)
#define rfu_LMAN_initializeRFU(settings)                                                           \
    CALL(void (*)(const RadioSettings *), ROM_rfu_LMAN_initializeRFU)(settings)
#define rfu_LMAN_powerDownRFU() CALL(void (*)(void), ROM_rfu_LMAN_powerDownRFU)()

#define rfu_LMAN_establishConnection(role, period, name_period, serials)                           \
    CALL(int (*)(int, int, int, const uint16_t *), ROM_rfu_LMAN_establishConnection)               \
    (role, period, name_period, serials)

#define rfu_LMAN_CHILD_connectParent(id, period)                                                   \
    CALL(int (*)(int, int), ROM_rfu_LMAN_CHILD_connectParent)(id, period)
#define rfu_LMAN_stopManager(reset) CALL(void (*)(int), ROM_rfu_LMAN_stopManager)(reset)
#define rfu_LMAN_requestChangeAgbClockMaster()                                                     \
    CALL(void (*)(void), ROM_rfu_LMAN_requestClockMaster)()
#define rfu_LMAN_manager_entity(random)                                                            \
    CALL(void (*)(unsigned), ROM_rfu_LMAN_manager_entity)(random)
#define rfu_LMAN_setMSCCallback(f) CALL(void (*)(uintptr_t), ROM_rfu_LMAN_setMSCCallback)(f)
#define rfu_LMAN_setLMANCallback(f) CALL(void (*)(uintptr_t), ROM_rfu_LMAN_setLMANCallback)(f)
#define rfu_REQ_stopMode() CALL(void (*)(void), ROM_rfu_clearAllSlot)()
#define rfu_waitREQComplete() CALL(void (*)(void), ROM_rfu_waitREQComplete)()
#define rfu_REQ_disconnect(slots) CALL(void (*)(int), ROM_rfu_REQ_disconnect)(slots)
#define rfu_clearSlot(kind, slot) CALL(void (*)(int, int), ROM_rfu_clearSlot)(kind, slot)
#define rfu_setRecvBuffer(kind, slot, to, bytes)                                                   \
    CALL(void (*)(int, int, void *, int), ROM_rfu_setRecvBuffer)(kind, slot, to, bytes)
#define rfu_UNI_setSendData(slots, from, bytes)                                                    \
    CALL(int (*)(int, const void *, int), ROM_rfu_UNI_setSendData)(slots, from, bytes)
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
#define CHILD ((Child *)RAM_child)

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

ALWAYS void switch_state(int next) {
    STATE = RADIO_SWITCH;
    NEXT_STATE = next;
}

ALWAYS void set_radio_settings(RadioSettings *r, int slots) {
    r->frames = 4;
    r->timer = 32;
    r->slots = slots;
    r->multiboot = 0;
    r->serial = 0x7FF9;
    r->game = (const char *)DATA_in_set_radio_settings_7b76fc; // "Testing"
    r->user = (const char *)DATA_in_set_radio_settings_041844; // SPAGHETTI
    r->recovery = 1;
    r->recovery_period = 240;
    r->failure_limit = 240;
}

// ---------------------------------------------------------------------------
// Wireless session, wire side (table 0804B254).

// 08041134
void reset_child_session(void) { CHILD->phase = PHASE_NEW; }

// 0804113C
void open_child_session(void) {
    OPEN_RADIO();
    CHILD->phase = PHASE_NEW;
}

// 0804114A
void close_child_session(void) { CLOSE_RADIO(); }

// 08041152
int update_child_play(RadioSession *s) {
    Child *c = CHILD;
    rfu_LMAN_manager_entity(0);
    if (TAKE_FRAME(&c->queue, &c->frame)) {
        RECEIVE(&c->frame.words[0]);
        NOTE_PLAYERS(s, &c->frame);
    }
    if (c->step == STEP_LEAVING && c->queue.empty == 1) {
        c->step = STEP_CLOSED;
        disconnect_slots((uint8_t)(1 << c->slot));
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

// 080411EE
int exchange_child_frame(void) {
    Child *c = CHILD;
    Frame *in = &c->incoming;
    if (c->step == STEP_CLOSED || !UNI_SLOTS[c->slot]->fresh)
        return 0;

    int answer = 1, leave = 0;
    switch (c->step) {
    case STEP_NONE:
    case STEP_PLAY:
        if (in->step == STEP_PARENT_LEAVES)
            leave = 1;
        else if (in->step == STEP_PAUSE)
            c->step = STEP_PAUSED;
        else if (in->step == STEP_PLAY)
            c->step = STEP_PLAY;
        break;
    case STEP_RESUMING:
        if (in->step == STEP_RESUMING)
            c->step = STEP_PLAY;
        break;
    case STEP_CHILD_LEAVES: // the parent removed from his list
        if (!(in->players & 1 << c->index))
            leave = 1;
        break;
    case STEP_PAUSED:
        if (in->step == STEP_RESUME)
            c->step = STEP_RESUMING;
        break;
    }
    if (leave) {
        c->step = STEP_LEAVING;
        answer = 0;
        rfu_LMAN_requestChangeAgbClockMaster();
    }
    rfu_UNI_clearRecvNewDataFlag(c->slot);

    uint8_t last = c->last_number[0], expected = last + 1;
    if (in->number != expected) {
        if (in->number == last)
            ++c->repeated[0];
        else if (in->step != STEP_PARENT_LEAVES)
            ++c->missed[0];
    }
    if (in->step == STEP_PLAY && in->number == expected)
        PUSH_FRAME(&c->queue, in);
    c->last_number[0] = in->number;

    if (answer) {
        ++c->reply.number;
        c->reply.step = c->step;
        c->reply.word = next_word();
        ++c->sent_count;
    }
    return answer;
}

// 080412F8
void answer_parent(void) {
    if (exchange_child_frame())
        rfu_UNI_readySendData(CHILD->slot);
    rfu_LMAN_REQ_sendData(1);
}

// 08041312
void child_play_message(int message) {
    Child *c = CHILD;
    switch (message) {
    case MESSAGE_LOST:
    case MESSAGE_RECOVERY_FAILED:
    case MESSAGE_WATCHDOG:
    case MESSAGE_CLOCK_ERROR:
        STATE = RADIO_END;
        break;
    case MESSAGE_RECOVERING:
        c->kept_state = STATE;
        STATE = RADIO_RECOVERING;
        break;
    case MESSAGE_RECOVERED:
        STATE = c->kept_state;
        break;
    case MESSAGE_POWER_DOWN:
        STATE = RADIO_FAILED;
        break;
    case MESSAGE_RECEIVED:
        if (exchange_child_frame())
            rfu_UNI_readySendData(c->slot);
        rfu_LMAN_REQ_sendData(1);
        break;
    case MESSAGE_REQUEST_ERROR: {
        unsigned request = LMAN->parameters[0], error = LMAN->parameters[1];
        // Request 30 (disconnection) refused because the parent has already left: without gravity.
        if (request == 0x30 && c->step == STEP_CLOSED && error == 3)
            LMAN->parameters[1] = 0;
        if (error)
            STATE = RADIO_END;
        break;
    }
    case MESSAGE_FATAL:
        STATE = RADIO_SWITCH;
        NEXT_STATE = RADIO_FAILED;
        break;
    }
}

// 080413F4
void child_play_sent(void) { rfu_REQ_recvData(); }

// 080413FC
void start_child_play(void) {
    Child *c = CHILD;
    unsigned id = RADIO->self.id;
    for (c->index = 0; c->index < 5 && PLAYERS->ids[c->index] != id; ++c->index) {
    }
    FILL_BYTES(&c->reply, 0, sizeof c->reply);
    FILL_BYTES(&c->incoming, 0, sizeof c->incoming);
    CLEAR_QUEUE(&c->queue);
    c->unknown8 = c->sent_count = 0;
    for (int i = 0; i < SLOTS; ++i)
        c->last_number[i] = c->repeated[i] = c->missed[i] = 0;
    c->step = STEP_NONE;
    PLAYERS_SEEN = PLAYERS->present;
    c->reply.number = 0;
    rfu_LMAN_setMSCCallback(HERE(ROM_child_play_sent));     // child_play_sent
    rfu_LMAN_setLMANCallback(HERE(ROM_child_play_message)); // child_play_message
    rfu_setRecvBuffer(KIND_UNI_RECEIVE, c->slot, &c->incoming, sizeof c->incoming);
    rfu_UNI_setSendData((uint8_t)(1 << c->slot), &c->reply, sizeof c->reply);
    STATE = RADIO_CHILD_PLAY;
}

// 080414AC
void list_parents(RadioSession *s, unsigned mask) {
    Child *c = CHILD;
    const RadioStatus *radio = RADIO;
    (void)s;
    c->found_count = 0;
    for (int i = 0; i < radio->parents_found; ++i)
        if (mask >> i & 1 && radio->partners[i].slot < SLOTS)
            c->found[c->found_count++] = i;
}

// 08041504
int update_child_connection(RadioSession *s) {
    Child *c = CHILD;
    c->found_mask = 0;
    rfu_LMAN_manager_entity(random_seed());
    if (STATE == RADIO_SEARCHING && c->found_count)
        STATE = RADIO_JOIN;
    switch (STATE) {
    case RADIO_START:
        rfu_LMAN_initializeRFU(&s->settings);
        STATE = RADIO_STARTING;
        break;
    case RADIO_SEARCH:
        if (!rfu_LMAN_establishConnection(0, 0, 120,
                                          (const uint16_t *)DATA_in_update_child_connection)) {
            c->found_mask = 0;
            STATE = RADIO_SEARCHING;
        }
        break;
    case RADIO_SEARCHING:
        list_parents(s, c->found_mask);
        break;
    case RADIO_JOIN:
        STATE = rfu_LMAN_CHILD_connectParent(RADIO->partners[c->found[0]].id, 120) ? RADIO_SEARCH
                                                                                   : RADIO_JOINING;
        break;
    case RADIO_STOP:
        rfu_LMAN_stopManager(0);
        break;
    case RADIO_POWER_DOWN:
        rfu_LMAN_powerDownRFU();
        STATE = RADIO_POWERING_DOWN;
        break;
    case RADIO_LEAVE:
        if (!LMAN->child_clock_slave)
            disconnect_slots(all_slots());
        break;
    case RADIO_WAIT_PLAYERS: {
        unsigned state = NI_SLOTS[c->slot]->receive_state;
        if (state == NI_RECEIVED) {
            rfu_clearSlot(KIND_NI_RECEIVE, c->slot);
            if (PLAYERS->closed)
                c->phase = PHASE_CONNECTED;
        } else if (state == NI_RECEIVED_SENDER_UNKNOWN || state == NI_RECEIVE_FAILED) {
            rfu_clearSlot(KIND_NI_RECEIVE, c->slot);
            NEXT_STATE = RADIO_LOST;
            STATE = RADIO_SWITCH;
        }
        break;
    }
    case RADIO_LOST:
        if (all_slots()) {
            STATE = RADIO_LEAVE;
            rfu_LMAN_requestChangeAgbClockMaster();
        } else {
            STATE = RADIO_SEARCH;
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

// 08041654
void child_connection_sent(void) { rfu_REQ_recvData(); }

// 0804168C
void child_connection_message(int message) {
    Child *c = CHILD;
    uint8_t parameter = LMAN->parameters[0];
    switch (message) {
    case MESSAGE_INITIALIZED:
    case MESSAGE_SEARCH_EXPIRED:
    case MESSAGE_DISCONNECTED:
    case MESSAGE_STOPPED:
        STATE = RADIO_SEARCH;
        break;
    case MESSAGE_PARENT_FOUND:
        c->found_mask = parameter;
        break;
    case MESSAGE_CONNECTED:
        c->slot = parameter;
        rfu_setRecvBuffer(KIND_NI_BUFFER, parameter, PLAYERS, sizeof *PLAYERS);
        STATE = RADIO_NAMING;
        break;
    case MESSAGE_NAME_SENT:
        STATE = RADIO_WAIT_PLAYERS;
        break;
    case MESSAGE_CONNECT_FAILED:
    case MESSAGE_NAME_FAILED:
    case MESSAGE_LOST:
    case MESSAGE_RECOVERY_FAILED:
        switch_state(RADIO_SEARCH);
        break;
    case MESSAGE_RECOVERING:
        c->kept_state = STATE;
        STATE = RADIO_RECOVERING;
        break;
    case MESSAGE_RECOVERED:
        STATE = c->kept_state;
        break;
    case MESSAGE_POWER_DOWN:
        STATE = RADIO_FAILED;
        break;
    case MESSAGE_RESET:
        STATE = RADIO_POWER_DOWN;
        break;
    case MESSAGE_RECEIVED:
        rfu_LMAN_REQ_sendData(1);
        break;
    case MESSAGE_REQUEST_ERROR:
        switch_state(RADIO_START);
        break;
    case MESSAGE_WATCHDOG:
    case MESSAGE_CLOCK_ERROR:
        STATE = RADIO_START;
        break;
    case MESSAGE_FATAL:
        switch_state(RADIO_FAILED);
        break;
    }
}

// 08041786
void set_open_radio_settings(RadioSession *s) { set_radio_settings(&s->settings, 4); }

// 080417AC
void prepare_child_connection(RadioSession *s) {
    CHILD->slot = 0;
    set_radio_settings(&s->settings, 0);
    rfu_LMAN_initializeManager(
        HERE(ROM_child_connection_message),
        HERE(ROM_child_connection_sent)); // child_connection_message, child_connection_sent
    TIMER2_CONTROL = 0x8300;
    STATE = RADIO_START;
    CHILD->unknown3 = 5;
}

// 080417F0
int update_child_session(RadioSession *s) {
    Child *c = CHILD;
    switch (c->phase) {
    case PHASE_NEW:
        prepare_child_connection(s);
        c->phase = PHASE_CONNECTING;
        break;
    case PHASE_CONNECTING:
        return update_child_connection(s);
    case PHASE_CONNECTED:
        start_child_play();
        c->phase = PHASE_PLAYING;
        break;
    case PHASE_PLAYING:
        return update_child_play(s);
    }
    return 1;
}
