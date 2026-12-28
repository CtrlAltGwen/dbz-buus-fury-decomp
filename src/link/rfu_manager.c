// Wireless adapter: Liaison manager (rfu_LMAN).
#include "../addresses.h"
#include <stdint.h>

typedef struct {
    uint16_t id;             // +00
    uint8_t slot, multiboot; // +02
    uint16_t serial;         // +04: game number
    uint8_t game[15];        // +06
    uint8_t user[11];        // +15: player name, 8 characters
} Partner;

#define SLOTS 4 // one console speaks to four others at most

typedef struct {
    uint8_t role;                                  // +00
    uint8_t connected_count;                       // +01
    uint8_t connected, lost;                       // +02: one bit per box
    uint8_t sending_ni, receiving_ni, sending_uni; // +04
    uint8_t named;                                 // +07: son whose name is received
    uint8_t found_count;                           // +08: parents found
    uint8_t watch_interval;                        // +09
    uint8_t strength[SLOTS];                       // +0A
    uint8_t unknownE;
    uint8_t parent_room;       // +0F: free bytes per consignment
    uint8_t child_room[SLOTS]; // +10
    Partner partners[SLOTS];   // +14
    Partner self;              // +94
} LinkStatus;

typedef void (*RequestCallback)(uint16_t command, uint16_t result);
typedef void (*MasterCallback)(uint16_t command);
typedef void (*ManagerCallback)(uint8_t message, uint8_t parameter_count);

// Half (sending or receiving) of an NI exchange.
typedef struct {
    uint16_t state;    // +00: bit 15 = ongoing
    uint16_t failures; // +02
    uint8_t unknown4[0x16];
    uint8_t slots; // +1A
    uint8_t unknown1B[0x12];
    uint8_t data_type; // +2D: 1 = name of the game and player
    uint8_t unknown2E[6];
} Transfer;

typedef struct {
    Transfer send, receive;                // +00, +34
    uint32_t receive_buffer, receive_size; // +68
} ReliableSlot;

typedef struct {
    uint16_t state;          // +00
    uint8_t unknown2, slots; // +03
    uint8_t unknown4[16];
    uint32_t receive_buffer, receive_size; // +14
} FastSlot;

typedef struct {
    uint8_t max_frames, clock_timer; // +00
    uint16_t open_slots;             // +02
    uint8_t multiboot, pad5;         // +04
    uint16_t serial;                 // +06
    const uint8_t *game, *user;      // +08
    uint8_t fast_search;             // +10
    uint8_t recovery_enabled;        // +11
    uint16_t recovery_period;        // +12: in images
    uint16_t failure_limit;          // +14
} LinkSettings;

typedef struct {
    uint8_t active, pad1; // +0: one bit per box
    uint16_t period;      // +2
    uint16_t left[SLOTS]; // +4
} SlotTimer;

typedef struct {
    uint8_t accepted, accepted_count; // +00
    uint8_t clock;                    // +02
    uint8_t acknowledged;             // +03: son who acknowledged receipt
    uint8_t stage, next_stage;        // +04
    uint8_t role;                     // +06
    uint8_t switching;                // +07: parent and son alternation, 0 = without
    uint8_t adapter_seen;             // +08
    uint8_t recovery_enabled;         // +09
    uint8_t recovery_started;         // +0A
    uint8_t fast_search;              // +0B
    uint8_t connected_before;         // +0C
    uint8_t rejected;                 // +0D: wire to be cut
    uint8_t busy;                     // +0E: a manager request is in progress
    uint8_t in_master_callback;       // +0F
    uint8_t child_slot;               // +10
    uint8_t saved_stages[2];          // +11
    uint8_t pad13;
    uint16_t parameters[2];         // +14: read by the reminder
    uint16_t failure_limit;         // +18
    uint16_t period, parent_period; // +1A
    uint16_t work;                  // +1E
    const uint16_t *serials;        // +20: games accepted, finished with 0xFFFF
    SlotTimer names;                // +24: waiting for the name
    SlotTimer recovery;             // +30
    const LinkSettings *settings;   // +3C
    ManagerCallback callback;       // +40
    MasterCallback master_callback; // +44
} Manager;

typedef struct {
    uint8_t unknown0, kind, value; // +1: 1 = choice of player
    uint8_t unknown3[21];
} Packet;

typedef struct {
    uint8_t empty;              // +0
    uint8_t first, last, count; // +1: next package to read, next place to fill
    Packet packets[4];          // +4
} PacketQueue;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))
#define END_OF_LIST 0xFFFF
#define ADAPTER_ID 0x8001
enum { ROLE_CHILD = 0, ROLE_PARENT = 1, ROLE_NONE = 0xFF };

// Manager steps: each initiates a query except 0, 8, 15, 20, 22 and 24.
enum {
    STAGE_READY = 0,
    STAGE_CHECK_ID,
    STAGE_RESET,
    STAGE_CONFIGURE,
    STAGE_SEND_GAME,
    STAGE_START_CHILD_SEARCH,
    STAGE_CHILD_SEARCH,
    STAGE_END_CHILD_SEARCH,
    STAGE_WAIT_NAMES,
    STAGE_START_PARENT_SEARCH,
    STAGE_PARENT_SEARCH,
    STAGE_END_PARENT_SEARCH,
    STAGE_START_CONNECT,
    STAGE_CONNECT,
    STAGE_END_CONNECT,
    STAGE_SEND_NAME,
    STAGE_START_RECOVERY,
    STAGE_RECOVERY,
    STAGE_END_RECOVERY,
    STAGE_CHANGE_CLOCK,
    STAGE_CONNECTED_CLOCK,
    STAGE_POWER_DOWN,
    STAGE_RECOVERED,
    STAGE_FORCED_RESET,
    STAGE_NAME_FAILED
};

enum { CLOCK_MASTER = 0, CLOCK_SLAVE = 1, CLOCK_LEAVING_SLAVE = 2 };

// Messages from the manager.
enum {
    MESSAGE_READY = 0,
    MESSAGE_CHILD_ASKS = 0x10,
    MESSAGE_CHILD_ACCEPTED,
    MESSAGE_CHILD_REJECTED,
    MESSAGE_CHILD_SEARCH_ENDED,
    MESSAGE_NAMES_ENDED,
    MESSAGE_PARENT_FOUND = 0x20,
    MESSAGE_PARENT_SEARCH_ENDED,
    MESSAGE_CONNECTED,
    MESSAGE_CONNECT_FAILED,
    MESSAGE_NAME_SENT,
    MESSAGE_NAME_FAILED,
    MESSAGE_LINK_LOST = 0x30,
    MESSAGE_RECOVERING,
    MESSAGE_RECOVERED,
    MESSAGE_RECOVERY_FAILED,
    MESSAGE_DISCONNECTED = 0x40,
    MESSAGE_CLOCK_SLAVE,
    MESSAGE_POWERED_DOWN,
    MESSAGE_STOPPED,
    MESSAGE_RESET,
    MESSAGE_CLOCK_MASTER,
    MESSAGE_DATA_RECEIVED = 0x50,
    MESSAGE_REQUEST_ERROR = 0xF0,
    MESSAGE_WATCHDOG,
    MESSAGE_CLOCK_ERROR,
    MESSAGE_MISUSE,
    MESSAGE_FATAL = 0xFF
};

// Adapter requests, as reminders receive them.
enum {
    REQUEST_RESET = 0x10,
    REQUEST_GAME = 0x16,
    REQUEST_SYSTEM = 0x17,
    REQUEST_CHILD_SEARCH = 0x19,
    REQUEST_CHILD_POLL,
    REQUEST_CHILD_END,
    REQUEST_PARENT_SEARCH,
    REQUEST_PARENT_POLL,
    REQUEST_PARENT_END,
    REQUEST_CONNECT,
    REQUEST_CONNECT_POLL,
    REQUEST_CONNECT_END,
    REQUEST_SEND = 0x24,
    REQUEST_RECEIVE = 0x26,
    REQUEST_CHANGE_CLOCK,
    REQUEST_SEND_AND_CHANGE,
    REQUEST_LINK_LOST,
    REQUEST_DISCONNECT = 0x30,
    REQUEST_RECOVER = 0x32,
    REQUEST_RECOVER_POLL,
    REQUEST_RECOVER_END,
    REQUEST_RESUME = 0x36,
    REQUEST_STOP = 0x3D,
    REQUEST_ALL = 0xFF
};

#define MANAGER ((Manager *)RAM_lman)
#define LINK (*(LinkStatus **)RAM_link)
#define RELIABLE ((ReliableSlot **)RAM_reliable)
#define FAST ((FastSlot **)RAM_fast)
#define API_MEMORY ((uint8_t *)RAM_api_memory)
#define REG_TIMER2_START (*(volatile uint16_t *)IO_TM2CNT_L)
#define REG_IE (*(volatile uint16_t *)IO_IE)
#define REG_IME (*(volatile uint16_t *)IO_IME)
#define INTERRUPT_TIMER3 0x40
#define INTERRUPT_SERIAL 0x80
#define CLEAR_BYTES(to, value, bytes)                                                              \
    CALL(void (*)(void *, int, unsigned), ROM_fill_halves)(to, value, bytes)
#define DIVIDE(by, value) CALL(int (*)(int, int), ROM_divide)(by, value)
#define COPY_BYTES(to, from, bytes)                                                                \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_halves)(to, from, bytes)

// Library suite, in src/link/rfu_packets.c.
#define IS_CLOCK_MASTER() CALL(uint8_t (*)(void), ROM_rfu_getMasterSlave)()

#define SYNC_VBLANK() CALL(int (*)(void), ROM_rfu_syncVBlank)()

#define WATCH_LINK(command, lost, reason, back)                                                    \
    CALL(uint16_t (*)(uint16_t, uint8_t *, uint8_t *, uint8_t *), ROM_rfu_REQBN_watchLink)         \
    (command, lost, reason, back)

#define REQUEST_CUT(slots) CALL(void (*)(uint8_t), ROM_rfu_REQ_disconnect)(slots)
#define START_RECOVERY(slots) CALL(void (*)(uint8_t), ROM_rfu_REQ_CHILD_startConnectRecovery)(slots)
#define POLL_RECOVERY() CALL(void (*)(void), ROM_rfu_REQ_CHILD_pollConnectRecovery)()
#define RECOVERY_STATUS(status)                                                                    \
    CALL(uint16_t (*)(uint8_t *), ROM_rfu_CHILD_getConnectRecoveryStatus)(status)
#define END_RECOVERY() CALL(void (*)(void), ROM_rfu_REQ_CHILD_endConnectRecovery)()
#define CHANGE_CLOCK() CALL(void (*)(void), ROM_rfu_REQ_changeMasterSlave)()
#define CLEAR_SLOT(kinds, slot) CALL(uint16_t (*)(uint8_t, uint8_t), ROM_rfu_clearSlot)(kinds, slot)
#define SEND_GAME_NAME(slot, size)                                                                 \
    CALL(uint16_t (*)(uint8_t, uint8_t), ROM_rfu_NI_CHILD_setSendGameName)(slot, size)
#define SET_TARGETS(kind, slot, targets)                                                           \
    CALL(uint16_t (*)(uint8_t, uint8_t, uint8_t), ROM_rfu_changeSendTarget)(kind, slot, targets)
#define STOP_RECEIVING(slot) CALL(uint16_t (*)(uint8_t), ROM_rfu_NI_stopReceivingData)(slot)
#define SEND_DATA(change_clock) CALL(void (*)(uint8_t), ROM_rfu_REQ_sendData)(change_clock)
#define KIND_SEND 4 // genera of CLEAR_SLOT
#define KIND_RECEIVE 8
#define KIND_NI 0x20 // type of SET_TARGETS
#define ON_REQUEST (ROM_rfu_LMAN_REQ_callback | 1)
#define ON_MASTER_CHANGE (ROM_rfu_LMAN_MSC_callback | 1)
#define PLAYER_CHOICE (*(uint8_t *)RAM_players_seen)
void rfu_clearAllSlot(void);
void rfu_clearAllSlot(void);
int rfu_initializeAPI(uint8_t *memory, uint16_t size, void *interrupt_table, uint8_t code_in_ram);
int rfu_initializeAPI(uint8_t *memory, uint16_t size, void *interrupt_table, uint8_t code_in_ram);
uint8_t *rfu_getSTWIRecvBuffer(void);
uint8_t *rfu_getSTWIRecvBuffer(void);
int rfu_UNI_PARENT_getDRAC_ACK(uint8_t *acknowledged);
int rfu_UNI_PARENT_getDRAC_ACK(uint8_t *acknowledged);
void rfu_setTimerInterrupt(uint8_t timer, void *interrupt_table);
void rfu_setTimerInterrupt(uint8_t timer, void *interrupt_table);
void rfu_setMSCCallback(MasterCallback callback);
void rfu_setMSCCallback(MasterCallback callback);
void rfu_setREQCallback(RequestCallback callback);
void rfu_setREQCallback(RequestCallback callback);
uint16_t rfu_waitREQComplete(void);
uint16_t rfu_waitREQComplete(void);
void rfu_REQ_RFUStatus(void);
void rfu_REQ_RFUStatus(void);
int rfu_getRFUStatus(uint8_t *status);
int rfu_getRFUStatus(uint8_t *status);
void rfu_REQ_stopMode(void);
void rfu_REQ_stopMode(void);
int rfu_REQBN_softReset_and_checkID(void);
int rfu_REQBN_softReset_and_checkID(void);
void rfu_REQ_reset(void);
void rfu_REQ_reset(void);
void rfu_REQ_configSystem(uint16_t open_slots, uint8_t max_frames, uint8_t clock_timer);
void rfu_REQ_configSystem(uint16_t open_slots, uint8_t max_frames, uint8_t clock_timer);
void rfu_REQ_configGameData(uint8_t multiboot, uint16_t serial, const uint8_t *game,
                            const uint8_t *user);
void rfu_REQ_configGameData(uint8_t multiboot, uint16_t serial, const uint8_t *game,
                            const uint8_t *user);
void rfu_REQ_startSearchChild(void);
void rfu_REQ_startSearchChild(void);
void rfu_REQ_pollSearchChild(void);
void rfu_REQ_pollSearchChild(void);
void rfu_REQ_endSearchChild(void);
void rfu_REQ_endSearchChild(void);
void rfu_REQ_startSearchParent(void);
void rfu_REQ_startSearchParent(void);
void rfu_REQ_pollSearchParent(void);
void rfu_REQ_pollSearchParent(void);
void rfu_REQ_endSearchParent(void);
void rfu_REQ_endSearchParent(void);
void rfu_REQ_startConnectParent(uint16_t id);
void rfu_REQ_startConnectParent(uint16_t id);
void rfu_REQ_pollConnectParent(void);
void rfu_REQ_pollConnectParent(void);
int rfu_getConnectParentStatus(uint8_t *status, uint8_t *slot);
int rfu_getConnectParentStatus(uint8_t *status, uint8_t *slot);
void rfu_REQ_endConnectParent(void);
void rfu_REQ_endConnectParent(void);
void rfu_LMAN_occureCallback(uint8_t message, uint8_t parameter_count);
void rfu_LMAN_disconnect(uint8_t slots);
void rfu_LMAN_becomeClockMaster(void);
int rfu_LMAN_linkWatcher(uint16_t command);
void stop_slot_transfers(uint8_t slots);
int rfu_LMAN_REQBN_softReset_and_checkID(void);
void rfu_LMAN_CHILD_checkNameSent(void);
ALWAYS uint16_t pause_interrupts(void) {
    uint16_t before = REG_IME;
    REG_IME = 0;
    return before;
}

// The original calls CpuSet without preparing arguments: the source is 0, which the BIOS refuses.
// So nothing happens.
ALWAYS void empty_cpu_set(void) {
    register uint32_t from asm("r0") = 0;
    asm volatile("svc 0x0B" : "+r"(from) : : "r1", "r2", "r3", "memory");
}

ALWAYS void set_stages(uint8_t stage, uint8_t next) {
    MANAGER->next_stage = next;
    MANAGER->stage = stage;
}

// Report a bad use of the API and return its number.
ALWAYS int misuse(int error) {
    MANAGER->parameters[0] = error;
    rfu_LMAN_occureCallback(MESSAGE_MISUSE, 1);
    return error;
}

ALWAYS void stop_timer(SlotTimer *timer, int slot) {
    timer->active &= ~(1 << slot);
    timer->left[slot] = 0;
}

// Found parents whose game is accepted; four parents are enough to finish a quick search.
ALWAYS void parents_polled(void) {
    Manager *lman = MANAGER;
    uint8_t found = 0;
    for (int i = 0; i < LINK->found_count; i++)
        for (const uint16_t *serial = lman->serials; *serial != END_OF_LIST; serial++)
            if (LINK->partners[i].serial == *serial)
                found |= 1 << i;
    lman->parameters[0] = found;
    if (found)
        rfu_LMAN_occureCallback(MESSAGE_PARENT_FOUND, 1);
    if (lman->fast_search && lman->period != 1 && LINK->found_count == SLOTS) {
        rfu_REQ_endSearchParent();
        rfu_waitREQComplete();
        lman->stage = STAGE_START_PARENT_SEARCH;
        lman->fast_search = 1;
    }
}

ALWAYS void parent_search_ended(void) {
    Manager *lman = MANAGER;
    lman->stage = lman->next_stage;
    if (!lman->switching) {
        if (!lman->next_stage)
            rfu_LMAN_occureCallback(MESSAGE_PARENT_SEARCH_ENDED, 0);
    } else if (lman->switching != 7) {
        lman->stage = STAGE_START_CHILD_SEARCH;
        lman->switching = 5;
    }
}

ALWAYS void connect_ended(void) {
    Manager *lman = MANAGER;
    uint8_t status;
    if (rfu_getConnectParentStatus(&status, &lman->child_slot))
        return;
    if (!status) {
        set_stages(STAGE_CHANGE_CLOCK, STAGE_SEND_NAME);
        lman->work = MESSAGE_CONNECTED;
        lman->parameters[0] = lman->child_slot;
    } else {
        set_stages(STAGE_READY, STAGE_READY);
        lman->work = MESSAGE_CONNECT_FAILED;
        lman->parameters[0] = status;
        if (lman->switching) {
            lman->switching = 3;
            lman->stage = STAGE_START_PARENT_SEARCH;
        }
    }
    rfu_LMAN_occureCallback(lman->work, 1);
    lman->work = 0;
}

ALWAYS void recovery_started(void) {
    Manager *lman = MANAGER;
    lman->parameters[0] = LINK->lost;
    set_stages(STAGE_RECOVERY, STAGE_RECOVERY);
    for (lman->child_slot = 0; lman->child_slot < SLOTS; lman->child_slot++)
        if (LINK->lost & 1 << lman->child_slot)
            break;
}

ALWAYS void recovery_ended(void) {
    Manager *lman = MANAGER;
    uint8_t status;
    if (RECOVERY_STATUS(&status))
        return;
    if (!status) {
        set_stages(STAGE_CHANGE_CLOCK, STAGE_RECOVERED);
        lman->work = MESSAGE_RECOVERED;
    } else {
        set_stages(STAGE_READY, STAGE_READY);
        rfu_LMAN_disconnect(LINK->lost);
        lman->work = MESSAGE_RECOVERY_FAILED;
    }
    lman->recovery.left[lman->child_slot] = 0;
    lman->recovery.active = 0;
    lman->recovery_started = 0;
    rfu_LMAN_occureCallback(lman->work, 1);
    lman->work = 0;
}

// The console now follows the adapter clock: resumes the guarded step, or sends its name to the
// parent.
ALWAYS void clock_changed(void) {
    Manager *lman = MANAGER;
    if (lman->next_stage == STAGE_RECOVERED) {
        lman->stage = lman->saved_stages[0];
        lman->next_stage = lman->saved_stages[1];
        lman->clock = CLOCK_SLAVE;
        rfu_LMAN_occureCallback(MESSAGE_CLOCK_SLAVE, 0);
    } else if (lman->next_stage == STAGE_SEND_NAME) {
        lman->stage = STAGE_SEND_NAME;
        lman->clock = CLOCK_SLAVE;
        rfu_LMAN_occureCallback(MESSAGE_CLOCK_SLAVE, 0);
        lman->names.active |= 1 << lman->child_slot;
        lman->names.left[lman->child_slot] = lman->names.period;
        CLEAR_SLOT(KIND_SEND, lman->child_slot);
        uint8_t error = SEND_GAME_NAME(lman->child_slot, 14);
        if (error) {
            set_stages(STAGE_READY, STAGE_READY);
            rfu_LMAN_becomeClockMaster();
            rfu_LMAN_disconnect(LINK->connected | LINK->lost);
            lman->parameters[0] = error;
            rfu_LMAN_occureCallback(MESSAGE_NAME_FAILED, 1);
        }
    }
}

// Further to a request from the manager: next step. Poll requests also count their time.
ALWAYS void advance_stage(int command, int result) {
    Manager *lman = MANAGER;
    uint8_t status;
    switch (command) {
    case REQUEST_RESET:
        if (!result)
            set_stages(lman->next_stage, STAGE_SEND_GAME);
        break;
    case REQUEST_SYSTEM:
        if (!result)
            set_stages(lman->next_stage, STAGE_READY);
        break;
    case REQUEST_GAME:
        if (!result) {
            set_stages(STAGE_READY, STAGE_READY);
            rfu_LMAN_occureCallback(MESSAGE_READY, 0);
        }
        break;
    case REQUEST_CHILD_SEARCH:
        if (!result)
            set_stages(STAGE_CHILD_SEARCH, STAGE_CHILD_SEARCH);
        break;
    case REQUEST_CHILD_POLL:
        if (lman->period && --lman->period == 0)
            set_stages(STAGE_END_CHILD_SEARCH, STAGE_WAIT_NAMES);
        break;
    case REQUEST_CHILD_END:
        if (!result) {
            set_stages(lman->next_stage, STAGE_READY);
            if (!lman->switching)
                rfu_LMAN_occureCallback(MESSAGE_CHILD_SEARCH_ENDED, 0);
        }
        break;
    case REQUEST_PARENT_SEARCH:
        if (!result) {
            if (lman->fast_search == 1 && lman->period > 1)
                lman->period--;
            set_stages(STAGE_PARENT_SEARCH, STAGE_PARENT_SEARCH);
        }
        break;
    case REQUEST_PARENT_POLL:
        if (!result)
            parents_polled();
        if (lman->period && --lman->period == 0)
            set_stages(STAGE_END_PARENT_SEARCH, STAGE_READY);
        break;
    case REQUEST_PARENT_END:
        if (!result)
            parent_search_ended();
        break;
    case REQUEST_CONNECT:
        if (!result)
            set_stages(STAGE_CONNECT, STAGE_CONNECT);
        break;
    case REQUEST_CONNECT_POLL:
        if (!result && !rfu_getConnectParentStatus(&status, &lman->child_slot) && !status)
            lman->stage = STAGE_END_CONNECT;
        if (lman->period && --lman->period == 0)
            lman->stage = STAGE_END_CONNECT;
        break;
    case REQUEST_CONNECT_END:
        if (!result)
            connect_ended();
        break;
    case REQUEST_RECOVER:
        if (!result)
            recovery_started();
        break;
    case REQUEST_RECOVER_POLL: {
        if (!result && !RECOVERY_STATUS(&status) && status < 2)
            lman->stage = STAGE_END_RECOVERY;
        uint16_t *left = &lman->recovery.left[lman->child_slot];
        if (*left && --*left == 0)
            lman->stage = STAGE_END_RECOVERY;
        break;
    }
    case REQUEST_RECOVER_END:
        if (!result)
            recovery_ended();
        break;
    case REQUEST_CHANGE_CLOCK:
        if (!result)
            clock_changed();
        break;
    case REQUEST_STOP:
        if (!result) {
            set_stages(STAGE_READY, STAGE_READY);
            rfu_LMAN_occureCallback(MESSAGE_POWERED_DOWN, 0);
        }
        break;
    }
}

// A query from a son fails during the clock exchange: if the adapter says the connection is cut,
// write in its response the loss of all the boxes and have it processed. Returns 1 in this case.
ALWAYS int link_cut_by_parent(void) {
    uint8_t status;
    rfu_REQ_RFUStatus();
    rfu_waitREQComplete();
    rfu_getRFUStatus(&status);
    if (status || LINK->role != ROLE_CHILD)
        return 0;
    uint8_t *data = rfu_getSTWIRecvBuffer() + 4;
    data[0] = LINK->connected;
    data[1] = 1;
    rfu_LMAN_linkWatcher(REQUEST_LINK_LOST);
    return 1;
}

ALWAYS void reset_accepted(void) {
    Manager *lman = MANAGER;
    lman->rejected = 0;
    lman->accepted_count = 0;
    lman->accepted = 0;
    lman->role = ROLE_NONE;
    rfu_LMAN_becomeClockMaster();
}

// Cut boxes: stop their exchanges and deadlines, remove them from accepted yarns, revive the
// alternation of roles.
ALWAYS void slots_disconnected(void) {
    Manager *lman = MANAGER;
    lman->parameters[0] = rfu_getSTWIRecvBuffer()[8];
    stop_slot_transfers(lman->parameters[0]);
    if (lman->recovery.active) {
        lman->recovery.active &= ~lman->parameters[0];
        for (int i = 0; i < SLOTS; i++)
            if (lman->parameters[0] & 1 << i)
                lman->recovery.left[i] = 0;
        if (lman->role == ROLE_CHILD)
            set_stages(STAGE_READY, STAGE_READY);
    }
    uint8_t gone = lman->accepted & lman->parameters[0];
    for (int i = 0; i < SLOTS; i++)
        if (gone & 1 << i && lman->accepted_count)
            lman->accepted_count--;
    lman->accepted &= ~lman->parameters[0];
    if (lman->switching && LINK->role == ROLE_NONE) {
        if (lman->switching == 8) {
            lman->period = lman->parent_period;
            lman->switching = 6;
            lman->stage = STAGE_CHILD_SEARCH;
        } else if (lman->stage != STAGE_CHILD_SEARCH && lman->stage != STAGE_END_CHILD_SEARCH) {
            lman->switching = 1;
            lman->stage = STAGE_START_CHILD_SEARCH;
        }
    }
    if (LINK->role == ROLE_NONE && lman->stage == STAGE_READY)
        lman->role = ROLE_NONE;
    if (!lman->busy)
        rfu_LMAN_occureCallback(MESSAGE_DISCONNECTED, 1);
}

ALWAYS int serial_is_accepted(uint16_t serial) {
    for (const uint16_t *s = MANAGER->serials; *s != END_OF_LIST; s++)
        if (serial == *s)
            return 1;
    return 0;
}

// Launch the request of the current step.
ALWAYS void start_stage(void) {
    Manager *lman = MANAGER;
    const LinkSettings *settings;
    switch (lman->stage) {
    case STAGE_CHECK_ID:
        if (rfu_LMAN_REQBN_softReset_and_checkID() == ADAPTER_ID)
            set_stages(lman->next_stage, STAGE_CONFIGURE);
        else {
            set_stages(STAGE_READY, STAGE_READY);
            rfu_LMAN_occureCallback(MESSAGE_FATAL, 0);
        }
        break;
    case STAGE_RESET:
        rfu_REQ_reset();
        break;
    case STAGE_CONFIGURE:
        settings = lman->settings;
        rfu_REQ_configSystem(settings->open_slots, settings->max_frames, settings->clock_timer);
        break;
    case STAGE_SEND_GAME:
        settings = lman->settings;
        rfu_REQ_configGameData(settings->multiboot, settings->serial, settings->game,
                               settings->user);
        break;
    case STAGE_START_CHILD_SEARCH:
        rfu_REQ_startSearchChild();
        break;
    case STAGE_CHILD_SEARCH:
        rfu_REQ_pollSearchChild();
        break;
    case STAGE_END_CHILD_SEARCH:
        rfu_REQ_endSearchChild();
        break;
    case STAGE_START_PARENT_SEARCH:
        rfu_REQ_startSearchParent();
        break;
    case STAGE_PARENT_SEARCH:
        rfu_REQ_pollSearchParent();
        break;
    case STAGE_END_PARENT_SEARCH:
        rfu_REQ_endSearchParent();
        break;
    case STAGE_START_CONNECT:
        rfu_REQ_startConnectParent(lman->work);
        break;
    case STAGE_CONNECT:
        rfu_REQ_pollConnectParent();
        break;
    case STAGE_END_CONNECT:
        rfu_REQ_endConnectParent();
        break;
    case STAGE_START_RECOVERY:
        START_RECOVERY(LINK->lost);
        break;
    case STAGE_RECOVERY:
        POLL_RECOVERY();
        break;
    case STAGE_END_RECOVERY:
        END_RECOVERY();
        break;
    case STAGE_CHANGE_CLOCK:
        CHANGE_CLOCK();
        break;
    case STAGE_POWER_DOWN:
        rfu_REQ_stopMode();
        break;
    case STAGE_FORCED_RESET: {
        int id = rfu_LMAN_REQBN_softReset_and_checkID();
        set_stages(STAGE_READY, STAGE_READY);
        rfu_LMAN_occureCallback(id == ADAPTER_ID ? MESSAGE_RESET : MESSAGE_FATAL, 0);
        break;
    }
    }
}

// 08042278
int rfu_LMAN_REQBN_softReset_and_checkID(void) {
    Manager *lman = MANAGER;
    int id = rfu_REQBN_softReset_and_checkID();
    if (id == ADAPTER_ID)
        lman->adapter_seen = 1;
    if (lman->stage != STAGE_FORCED_RESET && lman->stage != STAGE_CHECK_ID)
        set_stages(STAGE_READY, STAGE_READY);
    lman->switching = 0;
    lman->rejected = 0;
    lman->accepted_count = 0;
    lman->accepted = 0;
    lman->role = ROLE_NONE;
    rfu_LMAN_becomeClockMaster();
    return id;
}

// 080422B0
void rfu_LMAN_REQ_sendData(uint8_t change_clock) {
    if (LINK->role == ROLE_CHILD)
        change_clock = MANAGER->clock == CLOCK_SLAVE;
    else
        MANAGER->acknowledged = 0;
    SEND_DATA(change_clock);
}

// 080422D4
void stop_slot_transfers(uint8_t slots) {
    if (LINK->sending_ni)
        for (int i = 0; i < SLOTS; i++) {
            const Transfer *send = &RELIABLE[i]->send;
            if (send->state & 0x8000 && send->slots & slots)
                SET_TARGETS(KIND_NI, i, send->slots & ~slots);
        }
    if (LINK->receiving_ni)
        for (int i = 0; i < SLOTS; i++) {
            const Transfer *receive = &RELIABLE[i]->receive;
            if (receive->state & 0x8000 && receive->slots & slots)
                STOP_RECEIVING(i);
        }
    if (LINK->sending_uni) {
        LINK->sending_uni &= ~slots;
        for (int i = 0; i < SLOTS; i++)
            if (FAST[i]->state == 0x8024 && FAST[i]->slots & slots)
                FAST[i]->slots &= ~slots;
    }
}

// 08042372
int rfu_LMAN_linkWatcher(uint16_t command) {
    Manager *lman = MANAGER;
    SlotTimer *recovery = &lman->recovery;
    uint8_t lost, reason, back;
    int cut = 0;
    WATCH_LINK(command, &lost, &reason, &back);
    if (lost) {
        lman->parameters[0] = lost;
        lman->parameters[1] = reason;
        if (!lman->recovery_enabled) {
            rfu_LMAN_disconnect(lost);
            cut = 1;
            rfu_LMAN_occureCallback(MESSAGE_LINK_LOST, 2);
        } else {
            lman->recovery_started = 1;
            if (lman->role == ROLE_CHILD && reason == 0) { // the parent cut: nothing to take back
                lman->recovery_started = 0;
                rfu_LMAN_disconnect(lost);
                cut = 1;
                rfu_LMAN_occureCallback(MESSAGE_RECOVERY_FAILED, 1);
            } else {
                for (int i = 0; i < SLOTS; i++)
                    if (lost & 1 << i) {
                        recovery->active |= 1 << i;
                        recovery->left[i] = recovery->period;
                    }
                rfu_LMAN_occureCallback(MESSAGE_RECOVERING, 1);
            }
        }
        rfu_LMAN_becomeClockMaster();
    }
    if (LINK->role == ROLE_PARENT) {
        if (back) {
            for (int i = 0; i < SLOTS; i++)
                if (recovery->active & back & 1 << i)
                    recovery->left[i] = 0;
            recovery->active &= ~back;
            lman->parameters[0] = back;
            rfu_LMAN_occureCallback(MESSAGE_RECOVERED, 1);
        }
        if (recovery->active) {
            uint8_t expired = 0;
            for (int i = 0; i < SLOTS; i++)
                if (recovery->active & 1 << i && recovery->left[i] && --recovery->left[i] == 0) {
                    recovery->active &= ~(1 << i);
                    expired |= 1 << i;
                }
            if (expired) {
                rfu_LMAN_disconnect(expired);
                cut = 1;
                lman->parameters[0] = expired;
                rfu_LMAN_occureCallback(MESSAGE_RECOVERY_FAILED, 1);
            }
        }
        if (!recovery->active)
            lman->recovery_started = 0;
    }
    return cut;
}

// 080424B2
void rfu_LMAN_REQ_callback(uint16_t command, uint16_t result) {
    Manager *lman = MANAGER;
    if (lman->busy) {
        lman->busy = 0;
        advance_stage(command, result);
        lman->busy = 1;
    } else if (result == 3 && lman->in_master_callback &&
               (command == REQUEST_SEND || command == REQUEST_RECEIVE ||
                command == REQUEST_CHANGE_CLOCK)) {
        if (link_cut_by_parent())
            result = 0;
    }

    switch (command) {
    case REQUEST_RESET:
    case REQUEST_STOP:
        if (result)
            break;
        reset_accepted();
        if (command == REQUEST_STOP) {
            empty_cpu_set();
            lman->role = ROLE_NONE;
        }
        return;
    case REQUEST_DISCONNECT:
        if (!result)
            slots_disconnected();
        break;
    case REQUEST_RECEIVE:
        rfu_LMAN_CHILD_checkNameSent();
        if (LINK->role != ROLE_NONE)
            rfu_LMAN_occureCallback(MESSAGE_DATA_RECEIVED, 0);
        break;
    }
    if (result) {
        if (command == REQUEST_PARENT_SEARCH && lman->switching == 4) {
            // The search for a parent is refused because the threads are still connected: cut them all.
            LINK->role = ROLE_PARENT;
            LINK->connected = 15;
            rfu_LMAN_disconnect(15);
            rfu_waitREQComplete();
            return;
        }
        lman->parameters[0] = command;
        lman->parameters[1] = result;
        if (lman->busy)
            set_stages(STAGE_READY, STAGE_READY);
        rfu_LMAN_occureCallback(MESSAGE_REQUEST_ERROR, 2);
        rfu_LMAN_becomeClockMaster();
    }
    if (command == REQUEST_ALL) {
        rfu_LMAN_occureCallback(MESSAGE_CLOCK_ERROR, 0);
        rfu_LMAN_becomeClockMaster();
    }
}

// 08042A4E
void rfu_LMAN_MSC_callback(uint16_t command) {
    Manager *lman = MANAGER;
    uint8_t busy = lman->busy, acknowledged;
    lman->busy = 0;
    lman->in_master_callback = 1;
    if (LINK->role == ROLE_CHILD) {
        rfu_LMAN_linkWatcher(command);
        if (lman->clock != CLOCK_SLAVE) {
            rfu_LMAN_becomeClockMaster();
            goto done;
        }
    } else if (!rfu_UNI_PARENT_getDRAC_ACK(&acknowledged))
        lman->acknowledged |= acknowledged;
    if (lman->master_callback) {
        lman->master_callback(command);
        rfu_waitREQComplete();
        if (lman->clock == CLOCK_LEAVING_SLAVE)
            rfu_LMAN_becomeClockMaster();
    }
done:
    lman->in_master_callback = 0;
    lman->busy = busy;
}

// 08042AAA
int rfu_LMAN_initializeManager(ManagerCallback callback, MasterCallback master_callback) {
    Manager *lman = MANAGER;
    if (!callback)
        return 4;
    empty_cpu_set(); // probably wanted to set the manager to zero
    lman->role = ROLE_NONE;
    lman->callback = callback;
    lman->master_callback = master_callback;
    rfu_setMSCCallback((MasterCallback)ON_MASTER_CHANGE);
    rfu_setREQCallback((RequestCallback)ON_REQUEST);
    return 0;
}

// 08042ADA
void rfu_LMAN_clearVariables(void) {
    Manager *lman = MANAGER;
    set_stages(STAGE_READY, STAGE_READY);
    lman->role = ROLE_NONE;
    lman->switching = 0;
    lman->child_slot = 0;
    lman->connected_before = 0;
    lman->names.active = 0;
    lman->recovery.active = 0;
    for (int i = 0; i < SLOTS; i++)
        lman->names.left[i] = lman->recovery.left[i] = 0;
}

// 08042B0A
void rfu_LMAN_initializeRFU(const LinkSettings *settings) {
    Manager *lman = MANAGER;
    rfu_LMAN_clearVariables();
    set_stages(STAGE_CHECK_ID, STAGE_RESET);
    lman->settings = settings;
    lman->recovery_enabled = settings->recovery_enabled;
    lman->recovery.period = settings->recovery_period;
    lman->failure_limit = settings->failure_limit;
    if (settings->fast_search)
        lman->fast_search = 1;
}

// 08042B34
void rfu_LMAN_powerDownRFU(void) { MANAGER->stage = STAGE_POWER_DOWN; }

// 08042B3C
int rfu_LMAN_establishConnection(uint8_t role, uint16_t period, uint16_t name_period,
                                 const uint16_t *serials) {
    Manager *lman = MANAGER;
    if (lman->stage != STAGE_READY && !(lman->stage == STAGE_WAIT_NAMES && role == ROLE_PARENT))
        return misuse(1);
    if (!IS_CLOCK_MASTER())
        return misuse(2);
    int count = 0;
    while (count < 16 && serials[count] != END_OF_LIST)
        count++;
    if (count == 16)
        return misuse(4);
    if (role > ROLE_PARENT) {
        role = ROLE_PARENT;
        period = 0;
        lman->switching = 1;
    } else
        lman->switching = 0;
    if (role == ROLE_PARENT)
        lman->stage = STAGE_START_CHILD_SEARCH;
    else {
        lman->stage = STAGE_START_PARENT_SEARCH;
        if (lman->fast_search)
            lman->fast_search = 2;
    }
    lman->role = role;
    lman->period = period;
    lman->names.period = name_period;
    lman->serials = serials;
    return 0;
}

// 08042BF8
int rfu_LMAN_CHILD_connectParent(uint16_t id, uint16_t period) {
    Manager *lman = MANAGER;
    if (lman->stage != STAGE_READY &&
        (lman->stage < STAGE_START_PARENT_SEARCH || lman->stage > STAGE_END_PARENT_SEARCH))
        return misuse(1);
    if (!IS_CLOCK_MASTER())
        return misuse(2);
    const LinkStatus *link = LINK;
    int i = 0;
    while (i < link->found_count && link->partners[i].id != id)
        i++;
    if (i == link->found_count)
        return misuse(3);
    if (lman->stage == STAGE_READY || lman->stage == STAGE_START_PARENT_SEARCH)
        set_stages(STAGE_START_CONNECT, STAGE_CONNECT);
    else
        set_stages(STAGE_END_PARENT_SEARCH, STAGE_START_CONNECT); // finish the search first
    lman->work = id;
    lman->period = period;
    if (lman->switching)
        lman->switching = 7;
    return 0;
}

// 08042C98
void rfu_LMAN_PARENT_stopWaitLinkRecoveryAndDisconnect(uint8_t slots) {
    Manager *lman = MANAGER;
    if (!(lman->recovery.active & slots))
        return;
    lman->recovery.active &= ~slots;
    for (int i = 0; i < SLOTS; i++)
        if (slots & 1 << i)
            lman->recovery.left[i] = 0;
    uint8_t lost = LINK->lost & slots;
    if (lost)
        rfu_LMAN_disconnect(lost);
    lman->parameters[0] = lost;
    rfu_LMAN_occureCallback(MESSAGE_RECOVERY_FAILED,
                            lost); // the boxes instead of the number of parameters
}

// 08042CE6
void rfu_LMAN_stopManager(uint8_t reset) {
    Manager *lman = MANAGER;
    uint8_t message = 0;
    lman->switching = 0;
    if (reset) {
        rfu_LMAN_clearVariables();
        lman->stage = STAGE_FORCED_RESET;
        return;
    }
    switch (lman->stage) {
    case STAGE_START_CHILD_SEARCH: // Waiting for names will end up on its own
        set_stages(STAGE_WAIT_NAMES, STAGE_READY);
        message = MESSAGE_CHILD_SEARCH_ENDED; // never sent: step is not 0
        break;
    case STAGE_CHILD_SEARCH:
    case STAGE_END_CHILD_SEARCH:
        set_stages(STAGE_END_CHILD_SEARCH, STAGE_WAIT_NAMES);
        break;
    case STAGE_WAIT_NAMES:
    case STAGE_SEND_NAME:
        break;
    case STAGE_START_PARENT_SEARCH:
        set_stages(STAGE_READY, STAGE_READY);
        message = MESSAGE_PARENT_SEARCH_ENDED;
        break;
    case STAGE_PARENT_SEARCH:
    case STAGE_END_PARENT_SEARCH:
        set_stages(STAGE_END_PARENT_SEARCH, STAGE_READY);
        break;
    case STAGE_START_CONNECT:
        set_stages(STAGE_READY, STAGE_READY);
        message = MESSAGE_CONNECT_FAILED;
        break;
    case STAGE_CONNECT:
    case STAGE_END_CONNECT:
        lman->stage = STAGE_END_CONNECT;
        break;
    case STAGE_START_RECOVERY:
        set_stages(lman->saved_stages[0], lman->saved_stages[1]);
        rfu_LMAN_disconnect(LINK->lost);
        lman->parameters[0] = LINK->lost;
        rfu_LMAN_occureCallback(MESSAGE_RECOVERY_FAILED, 1);
        return;
    case STAGE_RECOVERY:
    case STAGE_END_RECOVERY:
        lman->stage = STAGE_END_RECOVERY;
        break;
    default:
        set_stages(STAGE_READY, STAGE_READY);
        message = MESSAGE_STOPPED;
    }
    if (lman->stage == STAGE_READY)
        rfu_LMAN_occureCallback(message, 0);
}

// 08042D84
void rfu_LMAN_syncVBlank(void) {
    if (SYNC_VBLANK()) {
        rfu_LMAN_occureCallback(MESSAGE_WATCHDOG, 0);
        rfu_LMAN_becomeClockMaster();
    }
}

// 08042D9C
void rfu_LMAN_checkNIFailures(void) {
    Manager *lman = MANAGER;
    if (!lman->failure_limit)
        return;
    if (LINK->sending_ni)
        for (int i = 0; i < SLOTS; i++) {
            if (!(RELIABLE[i]->send.state & 0x8000))
                continue;
            uint8_t failed = 0;
            for (int j = 0; j < SLOTS; j++) {
                uint8_t slots = RELIABLE[i]->send.slots;
                if (slots & 1 << j && RELIABLE[j]->send.failures > lman->failure_limit)
                    failed |= 1 << j;
                // Bizarre of the original: redone in each box, the exclusive or the exclusive can put back a box
                // already removed.
                if (failed)
                    SET_TARGETS(KIND_NI, i, slots ^ failed);
            }
        }
    if (LINK->receiving_ni)
        for (int i = 0; i < SLOTS; i++) {
            const Transfer *receive = &RELIABLE[i]->receive;
            if (receive->state & 0x8000 && receive->failures > lman->failure_limit)
                STOP_RECEIVING(i);
        }
}

// 08042E3E
void rfu_LMAN_requestClockMaster(void) {
    Manager *lman = MANAGER;
    if (lman->clock == CLOCK_MASTER)
        rfu_LMAN_occureCallback(MESSAGE_CLOCK_MASTER, 0);
    else if (lman->clock == CLOCK_SLAVE)
        lman->clock = CLOCK_LEAVING_SLAVE;
}

// 08042E5E
void rfu_LMAN_CHILD_checkSendChildName(void) {
    Manager *lman = MANAGER;
    uint16_t enabled = pause_interrupts();
    if (lman->stage == STAGE_SEND_NAME && (--lman->names.left[lman->child_slot] == 0 ||
                                           RELIABLE[lman->child_slot]->send.state == 0x27)) {
        rfu_LMAN_requestClockMaster();
        lman->stage = STAGE_NAME_FAILED;
        CLEAR_SLOT(KIND_SEND, lman->child_slot);
        stop_timer(&lman->names, lman->child_slot);
    }
    REG_IME = enabled;
    if (lman->stage != STAGE_NAME_FAILED)
        return;
    if (lman->clock == CLOCK_SLAVE)
        rfu_LMAN_requestClockMaster();
    if (lman->clock == CLOCK_MASTER) {
        set_stages(STAGE_READY, STAGE_READY);
        rfu_LMAN_disconnect(LINK->connected | LINK->lost);
        lman->parameters[0] = 0;
        rfu_LMAN_occureCallback(MESSAGE_NAME_FAILED, 1);
    }
}

// 08042EEC
void rfu_LMAN_PARENT_checkRecvChildName(void) {
    Manager *lman = MANAGER;
    if (lman->stage < STAGE_START_CHILD_SEARCH || lman->stage > STAGE_WAIT_NAMES)
        return;
    uint8_t connected = LINK->connected;
    uint8_t new = (lman->connected_before ^ connected) & connected & ~LINK->named;
    lman->connected_before = connected;
    if (new) {
        lman->parameters[0] = new;
        rfu_LMAN_occureCallback(MESSAGE_CHILD_ASKS, 1);
    }
    uint8_t accepted = 0;
    for (int i = 0; i < SLOTS; i++) {
        uint8_t bit = 1 << i;
        int ended = 0, refused = 0;
        if (new &bit) {
            lman->names.left[i] = lman->names.period;
            lman->names.active |= bit;
        } else if (lman->names.active & bit) {
            const Transfer *receive = &RELIABLE[i]->receive;
            if (receive->state == 0x46) { // completed reception
                if (receive->data_type == 1) {
                    ended = 1;
                    if (serial_is_accepted(LINK->partners[i].serial)) {
                        lman->accepted |= bit;
                        lman->accepted_count++;
                        accepted |= bit;
                    } else
                        refused = 1;
                }
            } else if (--lman->names.left[i] == 0)
                ended = refused = 1;
            if (ended) {
                stop_timer(&lman->names, i);
                CLEAR_SLOT(KIND_RECEIVE, i);
            }
            if (refused)
                lman->rejected |= bit;
        }
    }
    if (accepted) {
        lman->parameters[0] = accepted;
        rfu_LMAN_occureCallback(MESSAGE_CHILD_ACCEPTED, 1);
    }
    // Waits for the accepted yarns to have accused the current shipment before cutting.
    if (lman->rejected &&
        (!LINK->sending_uni || (lman->acknowledged & lman->accepted) == lman->accepted)) {
        rfu_LMAN_disconnect(lman->rejected);
        lman->parameters[0] = lman->rejected;
        lman->rejected = 0;
        rfu_LMAN_occureCallback(MESSAGE_CHILD_REJECTED, 1);
    }
    if (lman->names.active || lman->stage != STAGE_WAIT_NAMES)
        return;
    if (!lman->switching) {
        set_stages(STAGE_READY, STAGE_READY);
        rfu_LMAN_occureCallback(MESSAGE_NAMES_ENDED, 0);
        return;
    }
    if (lman->switching == 2) {
        lman->switching = 3;
        lman->stage = STAGE_START_PARENT_SEARCH;
    } else {
        lman->switching = 1;
        lman->stage = STAGE_START_CHILD_SEARCH;
    }
    if (lman->accepted) { // a son is there: to remain a parent
        lman->period = 0;
        lman->switching = 8;
        lman->stage = STAGE_START_CHILD_SEARCH;
    }
}

// 08043098
void rfu_LMAN_settingPCSWITCH(uint16_t random) {
    Manager *lman = MANAGER;
    if (lman->switching == 5) {
        lman->role = ROLE_PARENT;
        lman->stage = STAGE_START_CHILD_SEARCH;
        lman->period = lman->parent_period;
        lman->switching = lman->period ? 6 : 1;
    }
    if (lman->switching == 1) {
        lman->role = ROLE_PARENT;
        lman->stage = STAGE_START_CHILD_SEARCH;
        lman->period = random % 140;
        lman->parent_period = 140 - lman->period;
        lman->switching = lman->period ? 2 : 3;
    }
    if (lman->switching == 3) {
        lman->role = ROLE_CHILD;
        lman->period = 40;
        lman->switching = 4;
        lman->stage = STAGE_START_PARENT_SEARCH;
    }
}

// 080430FE
void rfu_LMAN_manager_entity(uint16_t random) {
    Manager *lman = MANAGER;
    if (!lman->callback && lman->stage) { // Without a reminder, nothing can begin
        lman->stage = STAGE_READY;
        return;
    }
    if (lman->switching)
        rfu_LMAN_settingPCSWITCH(random);
    if (lman->stage)
        do { // end of recovery and clock change: without waiting for the next image
            rfu_waitREQComplete();
            lman->busy = 1;
            start_stage();
            rfu_waitREQComplete();
            lman->busy = 0;
        } while (lman->stage == STAGE_END_RECOVERY || lman->stage == STAGE_CHANGE_CLOCK);
    if (LINK->role == ROLE_PARENT && rfu_LMAN_linkWatcher(0))
        return;
    rfu_LMAN_PARENT_checkRecvChildName();
    rfu_LMAN_CHILD_checkSendChildName();
    if (lman->role == ROLE_CHILD && lman->recovery_started == 1) {
        lman->saved_stages[0] = lman->stage;
        lman->saved_stages[1] = lman->next_stage;
        set_stages(STAGE_START_RECOVERY, STAGE_RECOVERY);
        lman->recovery_started = 2;
    }
    rfu_LMAN_checkNIFailures();
}

// 08043260
void rfu_LMAN_setMSCCallback(MasterCallback callback) {
    MANAGER->master_callback = callback;
    rfu_setMSCCallback((MasterCallback)ON_MASTER_CHANGE);
}

// 0804326E
void rfu_LMAN_setLMANCallback(ManagerCallback callback) { MANAGER->callback = callback; }

// 08043274
int rfu_LMAN_setLinkRecovery(uint8_t enable, uint16_t period) {
    Manager *lman = MANAGER;
    if (lman->recovery_enabled && !enable && lman->recovery.active)
        return 5;
    uint16_t enabled = pause_interrupts();
    lman->recovery_enabled = enable;
    lman->recovery.period = period;
    REG_IME = enabled;
    return 0;
}

// 080432A0
int rfu_LMAN_setNIFailCounterLimit(uint16_t limit) {
    if (LINK->sending_ni | LINK->receiving_ni)
        return misuse(6);
    MANAGER->failure_limit = limit;
    return 0;
}

// 080432C8
int rfu_LMAN_setFastSearchParent(uint8_t enable) {
    Manager *lman = MANAGER;
    if (lman->stage == STAGE_START_PARENT_SEARCH || lman->stage == STAGE_PARENT_SEARCH ||
        lman->stage == STAGE_END_PARENT_SEARCH)
        return misuse(7);
    lman->fast_search = enable != 0;
    return 0;
}

// 080432FA
void rfu_LMAN_forceChangeSP(void) {
    Manager *lman = MANAGER;
    if (!lman->switching)
        return;
    switch (lman->stage) {
    case STAGE_START_CHILD_SEARCH:
        lman->switching = 3;
        lman->stage = STAGE_START_PARENT_SEARCH;
        break;
    case STAGE_CHILD_SEARCH:
        lman->switching = 2;
        lman->period = 1;
        break;
    case STAGE_END_CHILD_SEARCH:
    case STAGE_WAIT_NAMES:
        lman->switching = 2;
        break;
    case STAGE_START_PARENT_SEARCH:
    case STAGE_PARENT_SEARCH:
        lman->period = 40;
        break;
    case STAGE_END_PARENT_SEARCH:
        lman->period = 40;
        lman->stage = STAGE_PARENT_SEARCH;
        break;
    }
}

// 0804333C
void rfu_LMAN_occureCallback(uint8_t message, uint8_t parameter_count) {
    Manager *lman = MANAGER;
    if (lman->callback)
        lman->callback(message, parameter_count);
    lman->parameters[1] = 0;
    lman->parameters[0] = 0;
}

// 08043368
void rfu_LMAN_becomeClockMaster(void) {
    if (MANAGER->clock) {
        MANAGER->clock = CLOCK_MASTER;
        rfu_LMAN_occureCallback(MESSAGE_CLOCK_MASTER, 0);
    }
}

// 0804337C
void rfu_LMAN_disconnect(uint8_t slots) {
    Manager *lman = MANAGER;
    uint8_t busy = lman->busy;
    lman->busy = 1;
    REQUEST_CUT(slots);
    rfu_waitREQComplete();
    lman->busy = busy;
}

// 08043392
void rfu_LMAN_CHILD_checkNameSent(void) {
    Manager *lman = MANAGER;
    if (lman->stage != STAGE_SEND_NAME || RELIABLE[lman->child_slot]->send.state != 0x26)
        return;
    set_stages(STAGE_READY, STAGE_READY);
    CLEAR_SLOT(KIND_SEND, lman->child_slot);
    stop_timer(&lman->names, lman->child_slot);
    rfu_LMAN_occureCallback(MESSAGE_NAME_SENT, 0);
}

// 080433E0
void rfu_CpuSet(const void *from, void *to, uint32_t control) {
    register const void *r0 asm("r0") = from;
    register void *r1 asm("r1") = to;
    register uint32_t r2 asm("r2") = control;
    asm volatile("svc 0x0B" : "+r"(r0), "+r"(r1), "+r"(r2) : : "r3", "memory");
}

// 080433E6
int rfu_divide(int value, int by) { return DIVIDE(by, value); }

// 080433F4
void start_wireless(void) {
    REG_IME = 0;
    REG_IE &= ~(INTERRUPT_SERIAL | INTERRUPT_TIMER3);
    REG_IME = 1;
    uint32_t *handlers =
        *(uint32_t *const *)DATA_in_start_wireless; // Table of interruptions, 03000FB0
    rfu_initializeAPI(API_MEMORY, 0x504, &handlers[7], 0);
    rfu_setTimerInterrupt(3, &handlers[6]);
    handlers[6] |= 1; // Thumb address
    REG_TIMER2_START = 0x8300;
    REG_IME = 0;
    REG_IE = REG_IE | INTERRUPT_SERIAL | INTERRUPT_TIMER3;
    REG_IME = 1;
}

// 0804344A
void stop_wireless(void) {
    rfu_clearAllSlot();
    rfu_waitREQComplete();
    rfu_LMAN_stopManager(1);
    rfu_waitREQComplete();
    rfu_LMAN_powerDownRFU();
    rfu_waitREQComplete();
    REG_IME = 0;
    REG_IE &= ~(INTERRUPT_SERIAL | INTERRUPT_TIMER3);
    REG_IME = 1;
}

// 0804347E
void init_packets(PacketQueue *queue) {
    CLEAR_BYTES(queue, 0, sizeof *queue);
    queue->empty = 1;
}

// 08043490
int push_packet(PacketQueue *queue, const Packet *packet) {
    if (!queue->empty && queue->first == queue->last)
        return 1;
    COPY_BYTES(&queue->packets[queue->last], packet, sizeof *packet);
    queue->count++;
    queue->last = (queue->last + 1) & 3;
    queue->empty = 0;
    return 0;
}

// 080434CC
int take_packet(PacketQueue *queue, Packet *packet) {
    if (queue->empty)
        return 0;
    REG_IME = 0;
    COPY_BYTES(packet, &queue->packets[queue->first], sizeof *packet);
    CLEAR_BYTES(&queue->packets[queue->first], 0, sizeof *packet);
    queue->count--;
    queue->first = (queue->first + 1) & 3;
    if (queue->first == queue->last)
        queue->empty = 1;
    REG_IME = 1;
    return 1;
}

// 08043528
void read_packet(void *screen, const Packet *packet) {
    if (packet->kind == 1)
        PLAYER_CHOICE = packet->value;
}
