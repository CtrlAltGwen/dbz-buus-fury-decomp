// Wireless adapter: queries (rfu_REQ) and ordering purposes.
#include "../addresses.h"
#include <stdint.h>

typedef struct FastSlot FastSlot;
typedef struct LinkStatus LinkStatus;
typedef struct Partner Partner;
typedef struct ReliableSlot ReliableSlot;
typedef struct Transfer Transfer;

struct Partner {
    uint16_t id;       // +0: number given by the adapter
    uint8_t slot;      // +2
    uint8_t multiboot; // +3
    uint16_t serial;   // +4: game number, first of 26 bytes exchanged
    uint8_t game[15];  // +6
    uint8_t user[11];  // +21: player name, 8 characters
};
_Static_assert(sizeof(Partner) == 32, "Partner");

struct LinkStatus {
    uint8_t role;            // +0: MODE_...
    uint8_t connected_count; // +1
    uint8_t connected;       // +2: one bit per connected space
    uint8_t lost;            // +3: one bit per location with a disconnected link
    uint8_t sending_ni;      // +4
    uint8_t receiving_ni;    // +5
    uint8_t sending_uni;     // +6
    uint8_t named;           // +7: son whose name is received
    uint8_t found_count;     // +8: parents found
    uint8_t watch_interval;  // +9: images between two link controls
    uint8_t strength[4];     // +10: signal force, 0 = lost
    uint8_t frame_ready;     // +14: a song waits to be sent
    uint8_t parent_room;     // +15: bytes still free in sending the parent
    uint8_t child_room[4];   // +16: and in that of each child
    Partner partners[4];     // +20
    Partner self;            // +148
};
_Static_assert(sizeof(LinkStatus) == 180, "LinkStatus");

// An NI transfer: a 7-byte record (genus, size of a piece, total size) and then the data, in four
// phases that overlap. Each piece is repeated until all recipients have acknowledged receipt of
// it.
struct Transfer {
    union {
        volatile uint16_t state; // +0
        uint16_t state_uhalf;    // +0: bit 15 = ongoing
    };
    uint16_t failures;       // +2: images in a row without moving
    const uint8_t *next[4];  // +4: place of each phase
    uint32_t left;           // +20
    uint16_t error;          // +24
    uint8_t slots;           // +26
    uint8_t acknowledged[4]; // +27: per phase, one bit per recipient
    uint8_t is_ack;          // +31
    uint8_t phase;           // +32
    uint8_t number[4];       // +33: number of the song of each phase, on 2 bits
    uint8_t unknown37[3];
    const void *source;  // +40
    uint8_t first_slots; // +44: recipients at the start
    uint8_t data_type;   // +45: start of the sheet; 1 = game name, 0 = data
    uint16_t piece_size; // +46
    uint32_t size;       // +48
};
_Static_assert(sizeof(Transfer) == 52, "Transfer");

struct ReliableSlot {
    Transfer send;           // +0
    Transfer receive;        // +52
    uint32_t receive_buffer; // +104
    uint32_t receive_size;   // +108
};
_Static_assert(sizeof(ReliableSlot) == 112, "ReliableSlot");

typedef struct {
    uint16_t state; // +00
    uint8_t ready;  // +02
    uint8_t slots;  // +03
    uint16_t size;  // +04
    uint8_t unknown06[2];
    const void *source; // +08
} FastSend;

typedef struct {
    uint16_t state; // +00
    uint16_t error; // +02
    uint16_t size;  // +04
    uint8_t fresh;  // +06: data not yet read by the game
    uint8_t keep;   // +07: refuse to overwrite unread data
} FastReceive;

struct FastSlot {
    union {
        FastSend send; // +0
        struct {
            uint16_t state; // +0
            uint8_t skip2_4[1];
            uint8_t slots; // +3
        };
    };
    FastReceive receive;     // +12
    uint32_t receive_buffer; // +20
    uint32_t receive_size;   // +24
};
_Static_assert(sizeof(FastSlot) == 28, "FastSlot");

#define SLOTS 4 // one console speaks to four others at most

typedef struct {
    uint8_t flags; // +00
    uint8_t unknown1;
    uint8_t received; // +02
    uint8_t unknown3[3];
    uint8_t watch_left; // +06
    uint8_t unknown7[2];
    uint8_t searching;          // +09: search for threads started
    uint8_t emergencies[SLOTS]; // +0A
    uint8_t sightings[SLOTS];   // +0E: when a box was taken, before admitting it
    uint16_t ids[SLOTS];        // +12
    uint16_t emergency_limit;   // +1A
    uint16_t result;            // +1C: from last query
    uint16_t tried_id;          // +1E: parent requested
    uint8_t unknown20[8];
} ApiState;

typedef void (*RequestCallback)(uint16_t command, uint16_t result);
typedef void (*MasterCallback)(uint16_t command);

typedef struct {
    RequestCallback callback;      // +00
    uintptr_t fast_copy;           // +04
    uint16_t fast_copy_code[0x6A]; // +08: only 0x30 half-words receive quick copy
    uint8_t *reply; // +DC: Adapter response (command, number of words, 2 bytes, then data)
} FixedMemory;

typedef struct {
    uint8_t unknown0[6];
    uint8_t command; // +06
    uint8_t unknown7[3];
    uint8_t timer; // +0A
    uint8_t unknownB[7];
    uint16_t error; // +12
    uint8_t unknown14[0x10];
    const uint8_t *request; // +24: package sent
    uint8_t unknown28[4];
    uint8_t busy; // +2C
} WireState;

// Cutting of memory given to the library.
typedef struct {
    LinkStatus link;              // +000
    ApiState api;                 // +0B4
    FixedMemory fixed;            // +0DC
    ReliableSlot reliable[SLOTS]; // +1BC
    FastSlot fast[SLOTS];         // +37C
    uint8_t reply[];              // +3EC: Adapter response, then serial layer condition
} ApiMemory;

typedef struct {
    uint16_t id;
    uint8_t slot, unknown3;
} ChildEntry;
typedef struct {
    uint16_t id;
    uint8_t slot, status;
} ConnectReply;

typedef struct {
    uint8_t
        flags; // +00: 2 clock at the adapter, 4 time-keeping on, 8 reminder, 0x80 child role: the place is counted by location
    uint8_t last_received;     // +01: one bit per location whose last piece has arrived
    uint8_t renewed;           // +02: bits 0 to 3 forward sending, bits 4 to 7 forward receiving
    uint8_t was_active;        // +03: transfers were in progress at the last request for receipt
    uint8_t receive_errors;    // +04: bits 0 to 3 NI, bits 4 to 7 UNI
    uint8_t recovery_slots;    // +05: locations covered by the current cut-off or pick-up
    uint8_t watch_left;        // +06: images before next check
    uint8_t idle_frames;       // +07: images without anything to send
    uint8_t extra_frames;      // +08: empty shipments still due after transfer
    uint8_t searching;         // +09: search for children open
    uint8_t weak_count[SLOTS]; // +0A: follow-up controls without signal
    uint8_t unknown0E[4];
    uint16_t partner_ids[SLOTS]; // +12: number of each child, kept after a cut
    uint16_t weak_limit;         // +1A
    uint16_t last_result;        // +1C
    uint8_t unknown1E[2];
    uint16_t watchdog; // +20: images
    uint8_t unknown22[2];
    uint32_t packet_size; // +24
} LinkState;

typedef void (*CommandCallback)(int command, int result);
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))
#define ADAPTER_ID 0x8001
enum { ROLE_CHILD = 0, ROLE_PARENT = 1, ROLE_NONE = 0xFF };
enum { API_CALLBACK_ON = 8, API_LINKED = 0x80 };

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

// Mistakes made.
enum { ERROR_NOT_REPLY = 0x10, ERROR_NO_PARENT = 0x100, ERROR_NOT_PARENT = 0x300 };

#define LINK (*(LinkStatus **)RAM_link)
#define API (*(ApiState **)RAM_api)
#define FIXED (*(FixedMemory **)RAM_fixed)
#define RELIABLE ((ReliableSlot **)RAM_reliable)
#define FAST ((FastSlot **)RAM_fast)
#define WIRE (*(WireState **)RAM_adapter)
#define REG_TIMER(n) (*(volatile uint32_t *)(IO_TM0CNT_L + 4 * (n)))
#define REG_SERIAL (*(volatile uint16_t *)IO_SIOCNT)
#define REG_IME (*(volatile uint16_t *)IO_IME)

// Series layer (STWI), same slice.
#define CHECK_ADAPTER(tries) CALL(int (*)(uint8_t), ROM_AgbRFU_checkID)(tries)

#define SET_MASTER_CALLBACK(f) CALL(void (*)(uintptr_t), ROM_STWI_set_Callback_S)((uintptr_t)(f))
#define SET_REQUEST_CALLBACK(f) CALL(void (*)(uintptr_t), ROM_STWI_set_Callback_M)(f)
#define INIT_WIRE(reply, table, in_ram)                                                            \
    CALL(void (*)(void *, void *, uint8_t), ROM_STWI_init_all)(reply, table, in_ram)
#define INIT_WIRE_TIMER(table, timer)                                                              \
    CALL(void (*)(void *, uint8_t), ROM_STWI_init_timer)(table, timer)
#define RESET_ADAPTER() CALL(void (*)(void), ROM_AgbRFU_SoftReset)()
#define WAIT_REPLY() CALL(uint16_t (*)(void), ROM_STWI_poll_CommandEnd)()
#define SEND_RESET() CALL(void (*)(void), ROM_STWI_send_ResetREQ)()
#define SEND_SLOT_STATUS() CALL(void (*)(void), ROM_STWI_send_LinkStatusREQ)()
#define SEND_SYSTEM_STATUS() CALL(void (*)(void), ROM_STWI_send_SystemStatusREQ)()
#define SEND_GAME(packet, user)                                                                    \
    CALL(void (*)(const uint8_t *, const uint8_t *), ROM_STWI_send_GameConfigREQ)(packet, user)
#define SEND_SYSTEM_CONFIG(mode, frames, timer)                                                    \
    CALL(void (*)(uint16_t, uint8_t, uint8_t), ROM_STWI_send_SystemConfigREQ)(mode, frames, timer)
#define SEND_CHILD_SEARCH() CALL(void (*)(void), ROM_STWI_send_SC_StartREQ)()
#define SEND_CHILD_POLL() CALL(void (*)(void), ROM_STWI_send_SC_PollingREQ)()
#define SEND_CHILD_END() CALL(void (*)(void), ROM_STWI_send_SC_EndREQ)()
#define SEND_PARENT_SEARCH() CALL(void (*)(void), ROM_STWI_send_SP_StartREQ)()
#define SEND_PARENT_POLL() CALL(void (*)(void), ROM_STWI_send_SP_PollingREQ)()
#define SEND_PARENT_END() CALL(void (*)(void), ROM_STWI_send_SP_EndREQ)()
#define SEND_CONNECT(id) CALL(void (*)(uint16_t), ROM_STWI_send_CP_StartREQ)(id)
#define SEND_CONNECT_POLL() CALL(void (*)(void), ROM_STWI_send_CP_PollingREQ)()
#define SEND_CONNECT_END() CALL(void (*)(void), ROM_STWI_send_CP_EndREQ)()
#define SEND_RESUME() CALL(void (*)(void), ROM_STWI_send_ResumeRetransmitAndChangeREQ)()
#define SEND_STOP() CALL(void (*)(void), ROM_STWI_send_StopModeREQ)()
#define DEFAULT_DONE (ROM_rfu_CB_defaultCallback | 1)
#define REQUEST_DONE (ROM_rfu_STC_REQ_callback | 1)
#define GAME_DONE (ROM_rfu_CB_configGameData | 1)
#define CHILD_POLL_DONE (ROM_rfu_CB_pollAndEndSearchChild | 1)
#define CONNECT_POLL_DONE (ROM_rfu_CB_pollConnectParent | 1)
#define STOP_DONE (ROM_rfu_CB_stopMode | 1)
#define RESET_DONE (ROM_rfu_CB_reset | 1)
#define CHILD_SEARCH_DONE (ROM_rfu_CB_startSearchChild | 1)
#define PARENT_SEARCH_DONE (ROM_rfu_CB_startSearchParent | 1)
#define PARENT_POLL_DONE (ROM_rfu_CB_pollSearchParent | 1)
void rfu_CpuSet(const void *from, void *to, uint32_t control);
void rfu_CpuSet(const void *from, void *to, uint32_t control);

// Fills with zeros (CpuSet, bit 24 = fixed source).
ALWAYS void clear_halfwords(void *to, unsigned count) {
    uint16_t zero = 0;
    rfu_CpuSet(&zero, to, 1 << 24 | count);
}

#define CLEAR(object) clear_halfwords(&(object), sizeof(object) / 2)
#define REG16(address) (*(volatile uint16_t *)(address))
#define SIO_CONTROL REG16(IO_SIOCNT)

enum {
    IRQ_TIMER0 = 8,
    IRQ_SERIAL = 0x80,
    SIO_32BIT = 0x1000,
    SIO_MULTI = 0x2000,
    SIO_IRQ = 0x4000,
    SIO_START = 0x80,
    SIO_READY = 0x5003, // 32 bits, interruption, internal clock at 2 MHz, free
};

enum { MODE_CHILD = 0, MODE_PARENT = 1, MODE_NEUTRAL = 255 };

// States of a shipment or reception. Bit 15: ongoing; the four low bits travel in the header of
// the song.
enum {
    SEND_START = 0x8021,
    SENDING = 0x8022,
    SEND_LAST = 0x8023,
    SEND_NULL = 0x8020,
    SEND_UNI = 0x8024,
    RECV_START = 0x8041,
    RECEIVING = 0x8042,
    RECV_LAST = 0x8043,
    SEND_SUCCESS = 38,
    SEND_FAILED = 39,
    RECV_SUCCESS = 70,
    RECV_FAILED = 71,
    RECV_SUCCESS_UNCONFIRMED = 72,
    RECV_IGNORED = 73,
    ACTIVE = 0x8000,
};

#define STATE (*(LinkState **)RAM_api)

enum {
    CMD_RESET = 0x10,
    CMD_LINK_STATUS,
    CMD_VERSION,
    CMD_SYSTEM_STATUS,
    CMD_SLOT_STATUS,
    CMD_CONFIG_STATUS,
    CMD_GAME_CONFIG,
    CMD_SYSTEM_CONFIG,
    CMD_SEARCH_CHILD_START = 0x19,
    CMD_SEARCH_CHILD_POLL,
    CMD_SEARCH_CHILD_END,
    CMD_SEARCH_PARENT_START,
    CMD_SEARCH_PARENT_POLL,
    CMD_SEND = 0x24,
    CMD_SEND_AND_CHANGE = 0x25,
    CMD_CHANGE_CLOCK = 0x27,
    CMD_LINK_LOST = 0x29,
    CMD_DISCONNECT = 0x30,
    CMD_35 = 0x35,
    CMD_RESEND_AND_CHANGE = 0x37,
    CMD_NONE = 0xFF,
    CMD_LINK_LOST_ANSWER = 0x136,
};

#define CLEAR_VARIABLES CALL(void (*)(void), ROM_rfu_STC_clearAPIVariables)
#define REQUEST_CALLBACK CALL(CommandCallback, ROM_rfu_STC_REQ_callback)
#define CLEAR_LINK CALL(void (*)(int mode), ROM_rfu_STC_clearLinkStatus)
#define READ_PARENTS CALL(void (*)(void), ROM_rfu_STC_readParentCandidateList)
int rfu_divide(int value, int by);
int rfu_divide(int value, int by);
void rfu_STC_releaseFrame(uint8_t slot, uint8_t receiving, Transfer *transfer);
void rfu_STC_releaseFrame(uint8_t slot, uint8_t receiving, Transfer *transfer);
ALWAYS uint16_t pause_interrupts(void) {
    uint16_t before = REG_IME;
    REG_IME = 0;
    return before;
}

// 08043558
void rfu_clearAllSlot(void) {
    uint16_t enabled = pause_interrupts();
    for (int i = 0; i < SLOTS; i++) {
        clear_halfwords(RELIABLE[i], 0x34); // any other than the game reception area
        clear_halfwords(FAST[i], 10);
        LINK->child_room[i] = 16;
    }
    LINK->parent_room = 87;
    LINK->sending_ni = 0;
    LINK->receiving_ni = 0;
    LINK->sending_uni = 0;
    API->received = 0;
    REG_IME = enabled;
}

// 080435BE
void rfu_STC_clearAPIVariables(void) {
    uint16_t enabled = pause_interrupts();
    uint8_t flags = API->flags;
    CLEAR(*API);
    API->flags = flags & API_CALLBACK_ON;
    CLEAR(*LINK);
    LINK->watch_interval = 4;
    API->watch_left = 0;
    LINK->role = ROLE_NONE;
    rfu_clearAllSlot();
    API->searching = 0;
    for (int i = 0; i < SLOTS; i++)
        API->ids[i] = 0;
    REG_IME = enabled;
}

// 0804362E
int rfu_initializeAPI(uint8_t *memory, uint16_t size, void *interrupt_table, uint8_t code_in_ram) {
    ApiMemory *m = (ApiMemory *)memory;
    if (((uintptr_t)memory >> 24 & 15) == 2 && code_in_ram)
        return 2; // the code copied must be in quick memory
    if ((uintptr_t)memory & 3)
        return 2;
    if (size < (code_in_ram ? 0xE64 : 0x504))
        return 1;
    LINK = &m->link;
    API = &m->api;
    FIXED = &m->fixed;
    for (int i = 0; i < SLOTS; i++) {
        RELIABLE[i] = &m->reliable[i];
        FAST[i] = &m->fast[i];
    }
    m->fixed.reply = m->reply;
    INIT_WIRE(m->reply, interrupt_table, code_in_ram);
    rfu_STC_clearAPIVariables();
    for (int i = 0; i < SLOTS; i++) {
        RELIABLE[i]->receive_buffer = RELIABLE[i]->receive_size = 0;
        FAST[i]->receive_buffer = FAST[i]->receive_size = 0;
    }
    const uint16_t *code = (const uint16_t *)ROM_rfu_STC_fastCopy; // copy d
    for (int i = 0; i < 0x30; i++)
        FIXED->fast_copy_code[i] = code[i];
    FIXED->fast_copy = (uintptr_t)FIXED->fast_copy_code + 1;
    return 0;
}

// 08043706
void rfu_STC_removeLinkData(uint8_t slot, uint8_t forget) {
    LinkStatus *link = LINK;
    uint8_t bit = 1 << slot;
    if (link->connected & bit && link->connected_count)
        link->connected_count--;
    link->connected &= ~bit;
    link->lost |= bit;
    if (link->role == ROLE_CHILD && !link->connected)
        link->role = ROLE_NONE;
    if (forget) {
        CLEAR(link->partners[slot]);
        link->lost &= ~bit;
        link->named &= ~bit;
        link->strength[slot] = 0;
    }
}

// 08043774
void rfu_CB_defaultCallback(uint16_t command, uint16_t result) {
    if (command != REQUEST_ALL)
        return;
    if (API->flags & API_CALLBACK_ON)
        FIXED->callback(command, result);
    uint8_t slots = LINK->connected | LINK->lost;
    for (int i = 0; i < SLOTS; i++)
        if (slots & 1 << i)
            rfu_STC_removeLinkData(i, 1);
    LINK->role = ROLE_NONE;
}

// 080437C2
void rfu_STC_REQ_callback(uint16_t command, uint16_t result) {
    SET_REQUEST_CALLBACK(DEFAULT_DONE);
    API->result = result;
    if (API->flags & API_CALLBACK_ON)
        FIXED->callback(command, result);
}

// 080437EE
void rfu_REQ_PARENT_resumeRetransmitAndChange(void) {
    SET_REQUEST_CALLBACK(REQUEST_DONE);
    SEND_RESUME();
}

// 08043800
uint8_t *rfu_getSTWIRecvBuffer(void) { return FIXED->reply; }

// 0804380C
int rfu_UNI_PARENT_getDRAC_ACK(uint8_t *acknowledged) {
    *acknowledged = 0;
    if (LINK->role != ROLE_PARENT)
        return ERROR_NOT_PARENT;
    const uint8_t *reply = rfu_getSTWIRecvBuffer();
    if (reply[0] != REQUEST_SEND_AND_CHANGE && reply[0] != REQUEST_RESUME)
        return ERROR_NOT_REPLY;
    *acknowledged = reply[1] ? reply[4] : LINK->connected;
    return 0;
}

// 0804384E
void rfu_setTimerInterrupt(uint8_t timer, void *interrupt_table) {
    INIT_WIRE_TIMER(interrupt_table, timer);
}

// 08043860
void rfu_setMSCCallback(MasterCallback callback) { SET_MASTER_CALLBACK(callback); }

// 0804386C
void rfu_enableREQCallback(int enable) {
    if (enable)
        API->flags |= API_CALLBACK_ON;
    else
        API->flags &= ~API_CALLBACK_ON;
}

// 0804388A
void rfu_setREQCallback(RequestCallback callback) {
    FIXED->callback = callback;
    rfu_enableREQCallback(callback != 0);
}

// 0804389E
uint16_t rfu_waitREQComplete(void) {
    WAIT_REPLY();
    return API->result;
}

// 080438B2
void rfu_REQ_RFUStatus(void) {
    SET_REQUEST_CALLBACK(REQUEST_DONE);
    SEND_SYSTEM_STATUS();
}

// 080438C4
int rfu_getRFUStatus(uint8_t *status) {
    if (FIXED->reply[0] != 0x93)
        return ERROR_NOT_REPLY;
    *status = WAIT_REPLY() ? 0xFF : FIXED->reply[7];
    return 0;
}

// 0804391C
int rfu_MBOOT_CHILD_inheritanceLinkStatus(void) {
    const char *text = (const char *)DATA_in_rfu_MBOOT_CHILD_inheritanceLinkStatus; // "FRU-MBOOT"
    const char *copy = (const char *)0x030000F0;
    while (*text)
        if (*text++ != *copy++)
            return 1;
    const uint16_t *left = (const uint16_t *)RAM_code_swap_received;
    uint16_t sum = 0;
    for (unsigned i = 0; i < sizeof(LinkStatus) / 2; i++)
        sum += left[i];
    if (*(const uint16_t *)0x030000FA != sum)
        return 1;
    rfu_CpuSet(left, LINK, sizeof(LinkStatus) / 2);
    API->flags |= API_LINKED;
    return 0;
}

// 0804397A
void rfu_REQ_stopMode(void) {
    if (!REG_IME) {
        rfu_STC_REQ_callback(REQUEST_STOP, 6);
        WIRE->error = 6;
        return;
    }
    RESET_ADAPTER();
    rfu_STC_clearAPIVariables();
    if (CHECK_ADAPTER(8) == ADAPTER_ID) {
        volatile uint32_t *timer = &REG_TIMER(WIRE->timer);
        *timer = 0;
        *timer = 0x83 << 16; // in motion, one step for 1,024 cycles
        while (*timer << 16 < 262 << 16) {
        }
        *timer = 0;
        SET_REQUEST_CALLBACK(STOP_DONE);
        SEND_STOP();
    } else {
        REG_SERIAL = 0x2000;
        rfu_STC_REQ_callback(REQUEST_STOP, 0);
    }
}

// 080439EE
int rfu_REQBN_softReset_and_checkID(void) {
    if (!REG_IME)
        return -1;
    RESET_ADAPTER();
    rfu_STC_clearAPIVariables();
    int id = CHECK_ADAPTER(30);
    if (!id)
        REG_SERIAL = 0x2000;
    return id;
}

// 08043A1E
void rfu_REQ_reset(void) {
    SET_REQUEST_CALLBACK(RESET_DONE);
    SEND_RESET();
}

// 08043A30
void rfu_REQ_configSystem(uint16_t open_slots, uint8_t max_frames, uint8_t clock_timer) {
    SET_REQUEST_CALLBACK(REQUEST_DONE);
    SEND_SYSTEM_CONFIG((open_slots & 3) + 0x3C, max_frames, clock_timer);
    if (!clock_timer) {
        API->emergency_limit = 1;
        return;
    }
    uint16_t enabled = pause_interrupts();
    API->emergency_limit = rfu_divide(600, clock_timer);
    REG_IME = enabled;
}

// 08043A78
void rfu_CB_configGameData(uint16_t command, uint16_t result) {
    if (!result) {
        Partner *self = &LINK->self;
        const uint8_t *data = WIRE->request + 4;
        uint16_t serial = data[0] | data[1] << 8;
        self->serial = serial & 0x7FFF;
        self->multiboot = serial >> 15;
        for (int i = 0; i < 13; i++)
            self->game[i] = data[2 + i];
        for (int i = 0; i < 8; i++)
            self->user[i] = data[16 + i];
    }
    rfu_STC_REQ_callback(command, result);
}

// 08043AF2
void rfu_REQ_configGameData(uint8_t multiboot, uint16_t serial, const uint8_t *game,
                            const uint8_t *user) {
    uint8_t packet[16], sum = 0;
    packet[0] = serial;
    packet[1] = serial >> 8 | (multiboot ? 0x80 : 0);
    for (int i = 0; i < 13; i++)
        packet[2 + i] = game[i];
    for (int i = 0; i < 8; i++)
        sum += user[i] + game[i];
    packet[15] = ~sum;
    if (multiboot)
        packet[14] = 0;
    SET_REQUEST_CALLBACK(GAME_DONE);
    SEND_GAME(packet, user);
}

// 08043B66
void rfu_STC_clearLinkStatus(uint8_t role) {
    rfu_clearAllSlot();
    if (role != ROLE_CHILD) {
        CLEAR(LINK->partners);
        LINK->found_count = 0;
    }
    for (int i = 0; i < SLOTS; i++)
        LINK->strength[i] = 0;
    LINK->connected_count = 0;
    LINK->connected = 0;
    LINK->lost = 0;
    LINK->named = 0;
}

// 08043BAC
void rfu_REQ_startSearchChild(void) {
    SET_REQUEST_CALLBACK(DEFAULT_DONE);
    SEND_SYSTEM_STATUS();
    uint16_t error = WAIT_REPLY();
    if (error)
        rfu_STC_REQ_callback(REQUEST_CHILD_SEARCH, error);
    else if (!FIXED->reply[7])
        rfu_STC_clearLinkStatus(ROLE_PARENT);
    SET_REQUEST_CALLBACK(CHILD_SEARCH_DONE);
    SEND_CHILD_SEARCH();
}

// 08043BEE
void rfu_STC_readChildList(void) {
    uint8_t strength[SLOTS]; // original leaves it unfilled if the second request fails
    int count = FIXED->reply[1];
    if (count) {
        uint32_t first = *(uint32_t *)&FIXED->reply[4]; // the second answer crushes the first entry
        SET_REQUEST_CALLBACK(DEFAULT_DONE);
        SEND_SLOT_STATUS();
        if (!WAIT_REPLY())
            for (int i = 0; i < SLOTS; i++)
                strength[i] = FIXED->reply[4 + i];
        *(uint32_t *)&FIXED->reply[4] = first;
    }
    const ChildEntry *entry = (const ChildEntry *)&FIXED->reply[4];
    for (; count; count--, entry++) {
        LinkStatus *link = LINK;
        ApiState *api = API;
        unsigned slot = entry->slot;
        if (slot >= SLOTS || (link->connected | link->lost) & 1 << slot)
            continue;
        if (strength[slot])
            api->sightings[slot]++;
        if (api->sightings[slot] < 4)
            continue;
        api->sightings[slot] = 0;
        link->strength[slot] = 0xFF;
        link->connected |= 1 << slot;
        link->connected_count++;
        link->partners[slot].id = entry->id;
        link->partners[slot].slot = slot;
        link->role = ROLE_PARENT;
        api->flags &= ~API_LINKED;
        api->ids[slot] = link->partners[slot].id;
    }
}

// 08043CFC
void rfu_CB_pollAndEndSearchChild(uint16_t command, uint16_t result) {
    if (!result)
        rfu_STC_readChildList();
    if (command == REQUEST_CHILD_POLL) {
        if (!LINK->self.id) {
            SET_REQUEST_CALLBACK(DEFAULT_DONE);
            SEND_SYSTEM_STATUS();
            if (!WAIT_REPLY())
                LINK->self.id = *(const uint16_t *)&FIXED->reply[4];
        }
    } else if (command == REQUEST_CHILD_END) {
        if (LINK->role == ROLE_NONE)
            LINK->self.id = 0;
        API->searching = 0;
    }
    rfu_STC_REQ_callback(command, result);
}

// 08043D5E
void rfu_REQ_pollSearchChild(void) {
    SET_REQUEST_CALLBACK(CHILD_POLL_DONE);
    SEND_CHILD_POLL();
}

// 08043D70
void rfu_REQ_endSearchChild(void) {
    SET_REQUEST_CALLBACK(CHILD_POLL_DONE);
    SEND_CHILD_END();
}

// 08043D82
void rfu_REQ_startSearchParent(void) {
    SET_REQUEST_CALLBACK(PARENT_SEARCH_DONE);
    SEND_PARENT_SEARCH();
}

// 08043D94
void rfu_STC_readParentCandidateList(void) {
    CLEAR(LINK->partners);
    uint8_t words = FIXED->reply[1];
    const uint8_t *data = FIXED->reply + 4;
    LINK->found_count = 0;
    for (int i = 0; i < SLOTS && words; i++, data += 28) {
        const uint8_t *game = data + 6, *user = data + 20;
        uint8_t sum = 0, expected = ~data[19];
        words -= 7;
        for (int j = 0; j < 8; j++)
            sum += user[j] + game[j];
        if (sum != expected)
            continue;
        Partner *partner = &LINK->partners[LINK->found_count];
        uint16_t serial = *(const uint16_t *)&data[4];
        partner->id = *(const uint16_t *)data;
        partner->slot = data[2];
        partner->serial = serial & 0x7FFF;
        partner->multiboot = serial >> 15;
        for (int j = 0; j < 13; j++)
            partner->game[j] = game[j];
        for (int j = 0; j < 8; j++)
            partner->user[j] = user[j];
        LINK->found_count++;
    }
}

// 08043E66
void rfu_REQ_pollSearchParent(void) {
    SET_REQUEST_CALLBACK(PARENT_POLL_DONE);
    SEND_PARENT_POLL();
}

// 08043E78
void rfu_REQ_endSearchParent(void) {
    SET_REQUEST_CALLBACK(REQUEST_DONE);
    SEND_PARENT_END();
}

// 08043E8A
void rfu_REQ_startConnectParent(uint16_t id) {
    int i = 0;
    while (i < SLOTS && LINK->partners[i].id != id)
        i++;
    if (i == SLOTS) {
        rfu_STC_REQ_callback(REQUEST_CONNECT, ERROR_NO_PARENT);
        return;
    }
    API->tried_id = id;
    SET_REQUEST_CALLBACK(REQUEST_DONE);
    SEND_CONNECT(id);
}

// 08043ED4
void rfu_CB_pollConnectParent(uint16_t command, uint16_t result) {
    if (!result) {
        const ConnectReply *reply = (const ConnectReply *)&FIXED->reply[4];
        uint16_t id = reply->id;
        uint8_t slot = reply->slot, bit = 1 << slot;
        if (!reply->status && !(LINK->connected & bit)) {
            LINK->connected |= bit;
            LINK->lost &= ~bit;
            LINK->self.id = id;
            LINK->connected_count++;
            LINK->role = ROLE_CHILD;
            API->flags |= API_LINKED;
            for (int i = 0; i < SLOTS; i++) {
                if (LINK->partners[i].id != API->tried_id)
                    continue;
                Partner found;
                const Partner *parent = &LINK->partners[i];
                if (LINK->found_count) { // first reading: keep only this parent
                    rfu_CpuSet(parent, &found, sizeof found / 2);
                    CLEAR(LINK->partners);
                    LINK->found_count = 0;
                    parent = &found;
                }
                rfu_CpuSet(parent, &LINK->partners[slot], sizeof *parent / 2);
                LINK->partners[slot].slot = slot;
                break;
            }
        }
    }
    rfu_STC_REQ_callback(command, result);
}

// 08043FAA
void rfu_REQ_pollConnectParent(void) {
    SET_REQUEST_CALLBACK(CONNECT_POLL_DONE);
    SEND_CONNECT_POLL();
}

// 08043FBC
int rfu_getConnectParentStatus(uint8_t *status, uint8_t *slot) {
    *status = 0xFF;
    const uint8_t *reply = FIXED->reply;
    if (reply[0] != 0xA0 && reply[0] != 0xA1)
        return ERROR_NOT_REPLY;
    *slot = reply[6];
    *status = reply[7];
    return 0;
}

// 08043FE4
void rfu_REQ_endConnectParent(void) {
    SET_REQUEST_CALLBACK(CONNECT_POLL_DONE);
    SEND_CONNECT_END();
    uint8_t slot = FIXED->reply[6];
    if (slot < SLOTS)
        API->emergencies[slot] = 0;
}

// 0804554C
void rfu_CB_stopMode(uint8_t command, uint16_t result) {
    if (result == 0)
        SIO_CONTROL = SIO_MULTI;
    REQUEST_CALLBACK(command, result);
}

// 08045564
void rfu_CB_reset(uint8_t command, uint16_t result) {
    if (result == 0)
        CLEAR_VARIABLES();
    REQUEST_CALLBACK(command, result);
}

// 0804557E
void rfu_CB_startSearchChild(uint8_t command, uint16_t result) {
    if (result == 0)
        STATE->searching = 1;
    REQUEST_CALLBACK(command, result);
}

// 08045598
void rfu_CB_startSearchParent(uint8_t command, uint16_t result) {
    if (result == 0)
        CLEAR_LINK(MODE_CHILD);
    REQUEST_CALLBACK(command, result);
}

// 080455B4
void rfu_CB_pollSearchParent(uint8_t command, uint16_t result) {
    if (result == 0)
        READ_PARENTS();
    REQUEST_CALLBACK(command, result);
}

// 080455CE
void rfu_CB_sendData2(uint8_t command, uint16_t result) {
    (void)command;
    REQUEST_CALLBACK(CMD_SEND, result);
}

// 080455DC
void rfu_CB_sendData(uint8_t command, uint16_t result) {
    (void)command;
    if (result == 0) {
        for (int i = 0; i < SLOTS; i++) {
            if (FAST[i]->send.ready)
                FAST[i]->send.ready = 0;
            Transfer *send = &RELIABLE[i]->send;
            if (send->state != SEND_NULL)
                continue;
            rfu_STC_releaseFrame(i, 0, send);
            LINK->sending_ni &= ~send->slots;
            if (send->data_type == 1)
                LINK->named |= 1 << i;
            send->state = SEND_SUCCESS;
        }
    }
    LINK->frame_ready = 0;
    REQUEST_CALLBACK(CMD_SEND, result);
}

// 08045658
void rfu_CB_sendData3(uint8_t command, uint16_t result) {
    if (result)
        REQUEST_CALLBACK(CMD_SEND, result);
    else if (command == CMD_NONE)
        REQUEST_CALLBACK(CMD_NONE, 0);
}
