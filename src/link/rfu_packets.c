// Wireless adapter: package manufacturing and readout (librfu).
#include "../addresses.h"
#include <stdint.h>

typedef struct {
    uint16_t id;             // +00: number given by the adapter
    uint8_t slot, multiboot; // +02
    uint16_t serial;         // +04: game number, first of 26 bytes exchanged
    uint8_t game_name[15];   // +06
    uint8_t user_name[11];   // +15
} Partner;                   // 32

enum { SLOTS = 4 };

typedef struct {
    uint8_t mode;            // +00: MODE_...
    uint8_t connected_count; // +01
    uint8_t connected;       // +02: one bit per connected space
    uint8_t lost;            // +03: one bit per location with a disconnected connection
    uint8_t ni_sending, ni_receiving, uni_sending; // +04
    uint8_t names_received;                        // +07
    uint8_t parents_found;                         // +08
    uint8_t watch_interval;                        // +09: images between two link controls
    uint8_t strength[SLOTS];                       // +0A: signal force, 0 = lost
    uint8_t frame_ready;                           // +0E: a song waits to be sent
    uint8_t parent_room;                           // +0F: bytes still free in sending the parent
    uint8_t child_room[SLOTS];                     // +10: and in that of each child
    Partner partners[SLOTS];                       // +14
    Partner mine;                                  // +94
} LinkStatus;                                      // B4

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

typedef void (*CopyBytes)(const uint8_t **source, uint8_t **target, uint32_t size);
typedef void (*CommandCallback)(int command, int result);

typedef struct {
    CommandCallback callback; // +00
    CopyBytes copy;           // +04: rfu_STC_fastCopy, copied in working memory
    uint32_t code[24];        // +08: its copy
    uint32_t packet[29];      // +68: header, then the pieces
    uint8_t *reply;           // +DC: last response from the adapter
} LinkFixed;

// An NI transfer: a 7-byte record (genus, size of a piece, total size) and then the data, in four
// phases that overlap. Each piece is repeated until all recipients have acknowledged receipt of
// it.
typedef struct {
    volatile uint16_t state; // +00
    uint16_t failures;       // +02: images in a row without moving
    const uint8_t *next[4];  // +04: place of each phase
    uint32_t left;           // +14
    uint16_t error;          // +18
    uint8_t slots;           // +1A
    uint8_t acknowledged[4]; // +1B: per phase, one bit per recipient
    uint8_t is_ack;          // +1F
    uint8_t phase;           // +20
    uint8_t number[4];       // +21: number of the piece of each phase, on 2 bits
    uint8_t unknown25[3];
    const void *source;  // +28
    uint8_t first_slots; // +2C: recipients at the start
    uint8_t is_name;     // +2D: start of the file; 1 = game name, 0 = data
    uint16_t piece_size; // +2E
    uint32_t size;       // +30
} Transfer;              // 34

typedef struct {
    Transfer send, receive; // +00, +34
    void *buffer;           // +68
    uint32_t buffer_size;   // +6C
} ReliableSlot;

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

typedef struct {
    FastSend send;        // +00
    FastReceive receive;  // +0C
    void *buffer;         // +14
    uint32_t buffer_size; // +18
} FastSlot;

// Place the fields in the header of a piece, a line for the child (2 bytes) and one for the
// parent (3 bytes).
typedef struct {
    uint8_t bytes;                                                                       // +0
    uint8_t first_shift, slots_shift, state_shift, ack_shift, phase_shift, number_shift; // +1
    uint8_t first_mask, slots_mask, state_mask, ack_mask, phase_mask, number_mask;       // +7
    uint16_t size_mask;                                                                  // +E
} HeaderLayout;

typedef struct {
    uint8_t first, slots, state, is_ack, phase, number;
    uint16_t size;
} Header;

typedef struct {
    volatile uint32_t state; // +00: 0 command party, 4 abandonment, 5 slave, 10 recognition
    uint8_t request_length;  // +04: words
    uint8_t request_next;    // +05
    uint8_t command;         // +06
    uint8_t answer_length, answer_next, answer_command; // +07
    uint8_t timer;                                      // +0A: timer used
    uint32_t wait;                                      // +0C: waiting in progress, 0 to 4
    uint8_t timed_out;                                  // +10
    volatile uint16_t error;                            // +12
    volatile uint8_t is_master;                         // +14
    uint8_t retries;                                    // +15
    CommandCallback callback;                           // +18
    void (*slave_callback)(int command);                // +1C
    void (*id_interrupt)(void);                         // +20
    uint32_t *request;                                  // +24
    void *answer;                                       // +28
    volatile uint8_t busy;                              // +2C
} Adapter;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))
#define REG16(address) (*(volatile uint16_t *)(address))
#define IME REG16(IO_IME)
enum { MODE_CHILD = 0, MODE_PARENT = 1, MODE_NEUTRAL = 255 };

// Sending genres, first argument of several functions.
enum { TYPE_UNI = 0x10, TYPE_NI = 0x20, TYPE_NAME = 0x40 };

// Mistakes made in the game.
enum {
    ERR_MODE = 0x301,
    ERR_SLOT = 0x400,
    ERR_NOT_CONNECTED = 0x401,
    ERR_SENDING = 0x402,
    ERR_NOT_SENDING = 0x403,
    ERR_NEW_TARGET = 0x404,
    ERR_FRAME_SIZE = 0x500,
    ERR_TYPE = 0x600,
    ERR_UNI_BUFFER = 0x701,
    ERR_NI_BUFFER = 0x701,
    ERR_NI_FRAME = 0x702,
    ERR_UNI_OVERWRITTEN = 0x708,
    ERR_UNI_BLOCKED = 0x709,
};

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

#define LINK (*(LinkStatus **)RAM_link)
#define STATE (*(LinkState **)RAM_api)
#define FIXED (*(LinkFixed **)RAM_fixed)
#define RELIABLE ((ReliableSlot **)RAM_reliable)
#define FAST ((FastSlot **)RAM_fast)
#define LAYOUTS ((const HeaderLayout *)DATA_layouts)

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

#define ADAPTER (*(Adapter **)RAM_adapter)
#define CPU_SET CALL(void (*)(const void *, void *, uint32_t), ROM_rfu_CpuSet)
#define REMOVE_LINK CALL(void (*)(int slot, int forget), ROM_rfu_STC_removeLinkData)
#define DEFAULT_CALLBACK CALL(CommandCallback, ROM_rfu_CB_defaultCallback)
#define REQUEST_CALLBACK CALL(CommandCallback, ROM_rfu_STC_REQ_callback)
#define SEND_PACKET CALL(void (*)(const void *, int bytes), ROM_STWI_send_DataTxREQ)
#define SEND_PACKET_AND_CHANGE                                                                     \
    CALL(void (*)(const void *, int bytes), ROM_STWI_send_DataTxAndChangeREQ)
#define RECEIVE_PACKET CALL(void (*)(void), ROM_STWI_send_DataRxREQ)
#define CHANGE_CLOCK CALL(void (*)(void), ROM_STWI_send_MS_ChangeREQ)
#define DISCONNECT CALL(void (*)(int slots), ROM_STWI_send_DisconnectREQ)
#define TEST_MODE CALL(void (*)(int, int), ROM_STWI_send_TestModeREQ)
#define RECOVERY_START CALL(void (*)(int parent, int mine, int slots), ROM_STWI_send_CPR_StartREQ)
#define RECOVERY_POLL CALL(void (*)(void), ROM_STWI_send_CPR_PollingREQ)
#define RECOVERY_END CALL(void (*)(void), ROM_STWI_send_CPR_EndREQ)

// Address of a function of this file such as the cartridge range: reminders are compared by
// address.
#define CB_POLL_RECOVERY CALL(CommandCallback, ROM_rfu_CB_CHILD_pollConnectRecovery)

#define CB_DISCONNECT CALL(CommandCallback, ROM_rfu_CB_disconnect)
#define CB_RECEIVE CALL(CommandCallback, ROM_rfu_CB_recvData)
#define CB_SEND CALL(CommandCallback, ROM_rfu_CB_sendData)
#define CB_SEND2 CALL(CommandCallback, ROM_rfu_CB_sendData2)
#define CB_SEND3 CALL(CommandCallback, ROM_rfu_CB_sendData3)
void STWI_set_Callback_M(CommandCallback callback);
void STWI_set_Callback_M(CommandCallback callback);
uint16_t STWI_read_status(uint8_t which);
uint16_t STWI_read_status(uint8_t which);
uint16_t STWI_poll_CommandEnd(void);
uint16_t STWI_poll_CommandEnd(void);
void STWI_send_LinkStatusREQ(void);
void STWI_send_LinkStatusREQ(void);
void STWI_send_SystemStatusREQ(void);
void STWI_send_SystemStatusREQ(void);
void STWI_send_SlotStatusREQ(void);
void STWI_send_SlotStatusREQ(void);
void STWI_send_SC_StartREQ(void);
void STWI_send_SC_StartREQ(void);
void STWI_send_SC_EndREQ(void);
void STWI_send_SC_EndREQ(void);
void rfu_STC_NI_receive_Receiver(uint8_t slot, const Header *header, const uint8_t *data);
void rfu_STC_UNI_receive(uint8_t slot, const Header *header, const uint8_t *data);
void rfu_STC_NI_initSlot_asRecvDataEntity(uint8_t slot, Transfer *transfer);
void rfu_STC_NI_initSlot_asRecvControllData(uint8_t slot, Transfer *transfer);
void rfu_STC_PARENT_analyzeRecvPacket(void);

ALWAYS void clear_halfwords(void *target, int count) {
    uint16_t zero = 0;
    CPU_SET(&zero, target, 0x01000000 | count);
}

ALWAYS int is_active(int state) { return state >> 15 & 1; }

ALWAYS void write_header(uint8_t **target, uint32_t header, const HeaderLayout *layout) {
    for (int i = 0; i < layout->bytes; i++) {
        uint8_t *place = *target;
        *place = header;
        *target = place + 1;
        header >>= 8;
    }
}

ALWAYS void receive_piece(uint8_t slot, const Header *header, const uint8_t *data) {
    if (header->state == 4)
        rfu_STC_UNI_receive(slot, header, data);
    else
        rfu_STC_NI_receive_Receiver(slot, header, data);
}

// 0804400C
uint8_t rfu_getMasterSlave(void) {
    uint8_t master = STWI_read_status(1);
    if (master == 1) {
        Adapter *adapter = ADAPTER;
        if (adapter->busy) {
            uint8_t command = adapter->command;
            if (command == CMD_CHANGE_CLOCK || command == CMD_SEND_AND_CHANGE ||
                command == CMD_RESEND_AND_CHANGE)
                master = 0;
        }
    }
    return master;
}

// 08044040
void rfu_NI_checkCommFailCounter(void) {
    if ((LINK->ni_sending | LINK->ni_receiving) == 0)
        return;
    uint16_t saved = IME;
    IME = 0;
    uint8_t received = STATE->renewed >> 4;
    for (int i = 0; i < SLOTS; i++) {
        uint8_t bit = 1 << i;
        if (LINK->ni_sending & bit && !(STATE->renewed & bit))
            RELIABLE[i]->send.failures++;
        if (LINK->ni_receiving & bit && !(received & bit))
            RELIABLE[i]->receive.failures++;
    }
    STATE->renewed = 0;
    IME = saved;
}

// 080440E0
int rfu_syncVBlank(void) {
    rfu_NI_checkCommFailCounter();
    if (LINK->mode == MODE_NEUTRAL)
        return 0;
    if (STATE->watch_left)
        STATE->watch_left--;

    uint8_t master = rfu_getMasterSlave();
    LinkState *state = STATE;
    if (!(state->flags & 2)) {
        if (!master) {
            state->flags |= 4;
            state->watchdog = 360;
        }
    } else if (master) {
        state->flags &= ~4;
    }
    if (master)
        state->flags &= ~2;
    else
        state->flags |= 2;

    if (!(state->flags & 4))
        return 0;
    if (state->watchdog) {
        state->watchdog--;
        return 0;
    }
    state->flags &= ~4;
    uint8_t slots = LINK->connected | LINK->lost;
    for (int i = 0; i < SLOTS; i++)
        if (slots >> i & 1)
            REMOVE_LINK(i, 1);
    LINK->mode = MODE_NEUTRAL;
    return 1;
}

// 0804418E
uint16_t rfu_REQBN_watchLink(uint16_t command, uint8_t *lost, uint8_t *reason, uint8_t *recovered) {
    enum { NOTHING, PERIODIC, ANNOUNCED } check = NOTHING;
    uint8_t to_disconnect = 0;

    *lost = 0;
    *reason = 0;
    *recovered = 0;
    if (LINK->mode == MODE_NEUTRAL || !ADAPTER->is_master)
        return 0;
    if (STATE->flags & 4)
        STATE->watchdog = 360;
    if (STATE->watch_left == 0) {
        STATE->watch_left = LINK->watch_interval;
        check = PERIODIC;
    }
    if ((uint8_t)command == CMD_LINK_LOST) {
        const uint8_t *answer = FIXED->reply + 4;
        *lost = answer[0];
        *reason = answer[1];
        if (*reason == 1)
            *lost = LINK->connected;
        check = ANNOUNCED;
    } else {
        if (command == CMD_LINK_LOST_ANSWER) {
            uint8_t connected = LINK->connected;
            *lost = (FIXED->reply[5] ^ connected) & connected;
            *reason = 1;
            for (int i = 0; i < SLOTS; i++)
                if (*lost >> i & 1) {
                    LINK->strength[i] = 0;
                    REMOVE_LINK(i, 0);
                }
        }
        if (check == NOTHING)
            return 0;
    }

    // The following commands overwrite the answer that the game has not yet read: it is put back to
    // the end.
    uint32_t kept0 = ((uint32_t *)FIXED->reply)[0], kept1 = ((uint32_t *)FIXED->reply)[1];
    STWI_set_Callback_M(DEFAULT_CALLBACK);
    STWI_send_LinkStatusREQ();
    uint8_t result = STWI_poll_CommandEnd();
    if (result) {
        REQUEST_CALLBACK(CMD_LINK_STATUS, result);
        return result;
    }
    for (int i = 0; i < SLOTS; i++)
        LINK->strength[i] = FIXED->reply[4 + i];

    for (int i = 0; i < SLOTS; i++) {
        uint8_t bit = 1 << i;
        if (check == PERIODIC && LINK->connected & bit) {
            int is_lost = 0;
            if (LINK->strength[i]) {
                STATE->weak_count[i] = 0;
            } else if (LINK->mode == MODE_PARENT) {
                is_lost = ++STATE->weak_count[i] > 3;
            } else {
                STWI_send_SystemStatusREQ();
                if (STWI_poll_CommandEnd() == 0) {
                    if (FIXED->reply[7] == 0) {
                        is_lost = 1;
                    } else if (++STATE->weak_count[i] > STATE->weak_limit) {
                        STATE->weak_count[i] = 0;
                        DISCONNECT(LINK->connected);
                        STWI_poll_CommandEnd();
                        is_lost = 1;
                    }
                }
            }
            if (is_lost) {
                *lost |= bit;
                *reason = 1;
            }
        }
        if (LINK->mode == MODE_PARENT && LINK->strength[i]) {
            if (LINK->lost & bit) {
                if (LINK->strength[i] > 10) {
                    *recovered |= bit;
                    LINK->connected |= bit;
                    LINK->lost &= ~bit;
                    LINK->connected_count++;
                    STATE->weak_count[i] = 0;
                } else {
                    LINK->strength[i] = 0;
                }
            } else if (!((LINK->connected | LINK->lost) & bit)) {
                // From the signal to a place the library thinks empty: if it is the old child, cut it off.
                STWI_send_SlotStatusREQ();
                STWI_poll_CommandEnd();
                const uint8_t *entry = FIXED->reply + 8;
                for (uint8_t left = FIXED->reply[1] - 1; left; left--, entry += 4)
                    if (entry[2] == i && STATE->partner_ids[i] == *(const uint16_t *)entry) {
                        to_disconnect |= bit;
                        break;
                    }
            }
        }
        if (LINK->connected & *lost & bit)
            REMOVE_LINK(i, 0);
    }
    if (to_disconnect) {
        DISCONNECT(to_disconnect);
        STWI_poll_CommandEnd();
    }
    ((uint32_t *)FIXED->reply)[0] = kept0;
    ((uint32_t *)FIXED->reply)[1] = kept1;
    return 0;
}

// 0804442C
void rfu_CB_disconnect(uint8_t command, uint16_t result) {
    if (result == 3 && LINK->mode == MODE_CHILD) {
        STWI_set_Callback_M(DEFAULT_CALLBACK);
        STWI_send_SystemStatusREQ();
        if (STWI_poll_CommandEnd() == 0 && FIXED->reply[7] == 0)
            result = 0;
    }
    uint8_t slots = (LINK->connected | LINK->lost) & STATE->recovery_slots;
    STATE->recovery_slots = slots;
    FIXED->reply[8] = slots;
    if (result == 0)
        for (int i = 0; i < SLOTS; i++)
            if (STATE->recovery_slots >> i & 1)
                REMOVE_LINK(i, 1);
    if ((LINK->connected | LINK->lost) == 0)
        LINK->mode = MODE_NEUTRAL;
    REQUEST_CALLBACK(command, result);
    if (STATE->searching) {
        STWI_set_Callback_M(DEFAULT_CALLBACK);
        STWI_send_SC_StartREQ();
        uint16_t error = STWI_poll_CommandEnd();
        if (error)
            REQUEST_CALLBACK(CMD_SEARCH_CHILD_START, error);
    }
}

// 080444EE
void rfu_REQ_disconnect(uint8_t slots) {
    if (!((LINK->connected | LINK->lost) & slots))
        return;
    STATE->recovery_slots = slots;
    if (LINK->mode == MODE_NEUTRAL && STATE->flags & 0x80) {
        if (LINK->lost & slots)
            rfu_CB_disconnect(CMD_DISCONNECT, 0);
        return;
    }
    if (STATE->searching) {
        STWI_set_Callback_M(DEFAULT_CALLBACK);
        STWI_send_SC_EndREQ();
        uint16_t error = STWI_poll_CommandEnd();
        if (error) {
            REQUEST_CALLBACK(CMD_SEARCH_CHILD_END, error);
            return;
        }
    }
    STWI_set_Callback_M(CB_DISCONNECT);
    DISCONNECT(slots);
}

// 08044554
void rfu_REQ_CHILD_startConnectRecovery(uint8_t slots) {
    int i = 0;
    STATE->recovery_slots = slots;
    while (i < SLOTS && !(slots >> i & 1))
        i++;
    STWI_set_Callback_M(REQUEST_CALLBACK);
    RECOVERY_START(LINK->partners[i].id, LINK->mine.id, slots);
}

// 08044592
void rfu_CB_CHILD_pollConnectRecovery(uint8_t command, uint16_t result) {
    if (result == 0 && FIXED->reply[4] == 0 && STATE->recovery_slots) {
        LINK->mode = MODE_CHILD;
        for (int i = 0; i < SLOTS; i++) {
            uint8_t bit = 1 << i;
            if (STATE->recovery_slots & bit & LINK->lost) {
                LINK->connected |= bit;
                LINK->lost &= ~bit;
                LINK->connected_count++;
                STATE->weak_count[i] = 0;
            }
        }
        STATE->recovery_slots = 0;
    }
    REQUEST_CALLBACK(command, result);
}

// 080445FC
void rfu_REQ_CHILD_pollConnectRecovery(void) {
    STWI_set_Callback_M(CB_POLL_RECOVERY);
    RECOVERY_POLL();
}

// 0804460E
int rfu_CHILD_getConnectRecoveryStatus(uint8_t *status) {
    *status = 255;
    const uint8_t *answer = FIXED->reply;
    if (answer[0] == 0xB3 || answer[0] == 0xB4) {
        *status = answer[4];
        return 0;
    }
    return 16;
}

// 08044630
void rfu_REQ_CHILD_endConnectRecovery(void) {
    STWI_set_Callback_M(CB_POLL_RECOVERY);
    RECOVERY_END();
}

// 08044642
void rfu_REQ_changeMasterSlave(void) {
    if (STWI_read_status(1) == 1) {
        STWI_set_Callback_M(REQUEST_CALLBACK);
        CHANGE_CLOCK();
    } else {
        REQUEST_CALLBACK(CMD_CHANGE_CLOCK, 0);
    }
}

// 08044668
void rfu_STC_releaseFrame(uint8_t slot, uint8_t receiving, Transfer *transfer) {
    if (!(STATE->flags & 0x80)) {
        if (!receiving)
            LINK->parent_room += transfer->piece_size;
        LINK->parent_room += 3;
    } else {
        if (!receiving)
            LINK->child_room[slot] += transfer->piece_size;
        LINK->child_room[slot] += 2;
    }
}

// 080446A8
uint16_t rfu_clearSlot(uint8_t parts, uint8_t slot) {
    if (slot >= SLOTS)
        return ERR_SLOT;
    if (!(parts & 15))
        return ERR_TYPE;
    uint16_t saved = IME;
    IME = 0;
    for (int receiving = 0; receiving < 2; receiving++) {
        if (!(parts >> (2 + receiving) & 1))
            continue;
        Transfer *transfer;
        if (receiving) {
            transfer = &RELIABLE[slot]->receive;
            LINK->ni_receiving &= ~(1 << slot);
        } else {
            transfer = &RELIABLE[slot]->send;
            LINK->ni_sending &= ~transfer->first_slots;
        }
        if (!transfer) // locations never allocated
            continue;
        if (is_active(transfer->state)) {
            rfu_STC_releaseFrame(slot, receiving, transfer);
            for (int i = 0; i < SLOTS; i++)
                if (transfer->first_slots >> i & 1)
                    transfer->failures = 0; // always the same transfer, the original also
        }
        clear_halfwords(transfer, 26);
    }
    if (parts & 1) {
        FastSend *send = &FAST[slot]->send;
        if (is_active(send->state)) {
            if (!(STATE->flags & 0x80))
                LINK->parent_room += send->size + 3;
            else
                LINK->child_room[slot] += send->size + 2;
            LINK->uni_sending &= ~send->slots;
        }
        clear_halfwords(send, 6);
    }
    if (parts & 2)
        clear_halfwords(&FAST[slot]->receive, 4);
    IME = saved;
    return 0;
}

// 080447E0
uint16_t rfu_setRecvBuffer(uint8_t type, uint8_t slot, void *buffer, uint32_t size) {
    if (slot >= SLOTS)
        return ERR_SLOT;
    if (type & TYPE_NI) {
        RELIABLE[slot]->buffer = buffer;
        RELIABLE[slot]->buffer_size = size;
    } else if (type & TYPE_UNI) {
        FAST[slot]->buffer = buffer;
        FAST[slot]->buffer_size = size;
    } else {
        return ERR_TYPE;
    }
    return 0;
}

// 0804481E
uint16_t rfu_STC_setSendData_org(uint8_t type, uint8_t slots, uint8_t frame_size,
                                 const void *source, uint32_t size) {
    LinkStatus *link = LINK;
    uint8_t mode = link->mode;
    if (mode == MODE_NEUTRAL)
        return ERR_MODE;
    if (!(slots & 15))
        return ERR_SLOT;
    if (slots & ~(link->connected | link->lost))
        return ERR_NOT_CONNECTED;
    if ((type & TYPE_UNI ? link->uni_sending : link->ni_sending) & slots)
        return ERR_SENDING;

    int first = 0;
    while (first < SLOTS && !(slots >> first & 1))
        first++;
    uint8_t *room = mode == MODE_PARENT ? &link->parent_room : &link->child_room[first];
    uint8_t header = LAYOUTS[mode].bytes;
    if (*room < frame_size || frame_size <= header)
        return ERR_FRAME_SIZE;

    uint16_t saved = IME;
    IME = 0;
    if (type & TYPE_NI || type == TYPE_NAME) {
        Transfer *send = &RELIABLE[first]->send;
        send->error = 0;
        send->next[0] = &send->is_name;
        send->left = 7;
        send->first_slots = slots;
        send->slots = slots;
        send->piece_size = frame_size - header;
        send->is_name = type & TYPE_NI ? 0 : 1;
        send->size = size;
        send->source = source;
        send->is_ack = 0;
        send->phase = 0;
        for (int i = 0; i < 4; i++) {
            send->acknowledged[i] = 0;
            send->number[i] = 1;
        }
        for (int i = 0; i < SLOTS; i++)
            if (slots >> i & 1)
                RELIABLE[i]->send.failures = 0;
        LINK->ni_sending |= slots;
        *room -= frame_size;
        send->state = SEND_START;
    } else if (type & TYPE_UNI) {
        FastSend *send = &FAST[first]->send;
        send->slots = slots;
        send->source = source;
        send->size = frame_size - header;
        *room -= frame_size;
        send->state = SEND_UNI;
        LINK->uni_sending |= slots;
    }
    IME = saved;
    return 0;
}

// 080449A2
uint16_t rfu_NI_setSendData(uint8_t slots, uint8_t frame_size, const void *source, uint32_t size) {
    return rfu_STC_setSendData_org(TYPE_NI, slots, frame_size, source, size);
}

// 080449B8
uint16_t rfu_UNI_setSendData(uint8_t slots, const void *source, uint8_t size) {
    uint8_t frame_size = LINK->mode == MODE_PARENT ? size + 3 : size + 2;
    return rfu_STC_setSendData_org(TYPE_UNI, slots, frame_size, source, 0);
}

// 080449E6
uint16_t rfu_NI_CHILD_setSendGameName(uint8_t slot, uint8_t frame_size) {
    return rfu_STC_setSendData_org(TYPE_NAME, 1 << slot, frame_size, &LINK->mine.serial, 26);
}

// 08044A0C
uint16_t rfu_changeSendTarget(uint8_t type, uint8_t slot, uint8_t slots) {
    if (slot >= SLOTS)
        return ERR_SLOT;
    if (type == TYPE_NI) {
        Transfer *send = &RELIABLE[slot]->send;
        if ((send->state & SEND_NULL) != SEND_NULL)
            return ERR_NOT_SENDING;
        uint8_t removed = send->slots ^ slots;
        if (removed & slots)
            return ERR_NEW_TARGET;
        if (removed) {
            uint16_t saved = IME;
            IME = 0;
            for (int i = 0; i < SLOTS; i++)
                if (removed >> i & 1)
                    RELIABLE[i]->send.failures = 0;
            LINK->ni_sending &= ~removed;
            send->slots = slots;
            if (slots == 0) {
                rfu_STC_releaseFrame(slot, 0, send);
                send->state = SEND_FAILED;
            }
            IME = saved;
        }
    } else if (type == TYPE_UNI) {
        if (FAST[slot]->send.state != SEND_UNI)
            return ERR_NOT_SENDING;
        uint8_t others = 0;
        for (int i = 0; i < SLOTS; i++)
            if (i != slot)
                others |= FAST[i]->send.slots;
        if (others & slots)
            return ERR_NEW_TARGET;
        uint16_t saved = IME;
        IME = 0;
        LINK->uni_sending = (LINK->uni_sending & ~FAST[slot]->send.slots) | slots;
        FAST[slot]->send.slots = slots;
        IME = saved;
    } else {
        return ERR_TYPE;
    }
    return 0;
}

// 08044AF4
uint16_t rfu_NI_stopReceivingData(uint8_t slot) {
    if (slot >= SLOTS)
        return ERR_SLOT;
    Transfer *receive = &RELIABLE[slot]->receive;
    uint16_t saved = IME;
    IME = 0;
    uint16_t state = receive->state;
    if (is_active(state)) {
        receive->state = state == RECV_LAST ? RECV_SUCCESS_UNCONFIRMED : RECV_FAILED;
        LINK->ni_receiving &= ~(1 << slot);
        rfu_STC_releaseFrame(slot, 1, receive);
    }
    IME = saved;
    return 0;
}

// 08044B46
uint16_t rfu_UNI_changeAndReadySendData(uint8_t slot, const void *source, uint8_t size) {
    if (slot >= SLOTS)
        return ERR_SLOT;
    FastSend *send = &FAST[slot]->send;
    if (send->state != SEND_UNI)
        return ERR_NOT_SENDING;
    uint8_t *room = LINK->mode == MODE_PARENT ? &LINK->parent_room : &LINK->child_room[slot];
    uint8_t available = *room + send->size;
    if (available < size)
        return ERR_FRAME_SIZE;
    uint16_t saved = IME;
    IME = 0;
    send->source = source;
    *room = available - size;
    send->size = size;
    send->ready = 1;
    IME = saved;
    return 0;
}

// 08044BB2
void rfu_UNI_readySendData(uint8_t slot) {
    if (slot < SLOTS && FAST[slot]->send.state == SEND_UNI)
        FAST[slot]->send.ready = 1;
}

// 08044BCE
void rfu_UNI_clearRecvNewDataFlag(uint8_t slot) {
    if (slot < SLOTS)
        FAST[slot]->receive.fresh = 0;
}

// 08044BE0
uint16_t rfu_STC_UNI_constructLLSF(uint8_t slot, uint8_t **target) {
    FastSend *send = &FAST[slot]->send;
    if (!send->ready || !send->slots)
        return 0;
    const HeaderLayout *layout = &LAYOUTS[LINK->mode];
    uint32_t header = (send->state & 15) << layout->state_shift | send->size;
    if (LINK->mode == MODE_PARENT)
        header |= send->slots << 18;
    write_header(target, header, layout);
    const uint8_t *source = send->source;
    FIXED->copy(&source, target, send->size);
    if (LINK->mode == MODE_PARENT)
        LINK->frame_ready = 16;
    else
        LINK->frame_ready |= 16 << slot;
    return layout->bytes + send->size;
}

// 08044C9C
uint16_t rfu_STC_NI_constructLLSF(uint8_t slot, uint8_t **target, Transfer *transfer) {
    const HeaderLayout *layout = &LAYOUTS[LINK->mode];
    uint16_t state = transfer->state;
    uint16_t size;

    if (state == SENDING)
        while (transfer->next[transfer->phase] >=
               (const uint8_t *)transfer->source + transfer->size)
            if (++transfer->phase == 4)
                transfer->phase = 0;

    if (state & 0x40) {
        size = 0; // reception: only the header
    } else if (state == SENDING) {
        const uint8_t *next = transfer->next[transfer->phase];
        const uint8_t *end = (const uint8_t *)transfer->source + transfer->size;
        size = next + transfer->piece_size > end ? end - next : transfer->piece_size;
    } else {
        size = transfer->left >= transfer->piece_size ? transfer->piece_size : transfer->left;
    }

    uint32_t header = (state & 15) << layout->state_shift | transfer->is_ack << layout->ack_shift |
                      transfer->phase << layout->phase_shift |
                      transfer->number[transfer->phase] << layout->number_shift | size;
    if (LINK->mode == MODE_PARENT)
        header |= transfer->slots << 18;
    write_header(target, header, layout);
    if (size) {
        const uint8_t *source = transfer->next[transfer->phase];
        FIXED->copy(&source, target, size);
    }
    if (transfer->state == SENDING && ++transfer->phase == 4)
        transfer->phase = 0;
    if (LINK->mode == MODE_PARENT)
        LINK->frame_ready = 1;
    else
        LINK->frame_ready |= 1 << slot;
    return layout->bytes + size;
}

// 08044DE2
void rfu_constructSendLLFrame(void) {
    if (LINK->mode == MODE_NEUTRAL || !(LINK->ni_sending | LINK->ni_receiving | LINK->uni_sending))
        return;
    LINK->frame_ready = 0;
    uint8_t *target = (uint8_t *)&FIXED->packet[1];
    uint32_t header = 0;
    for (int i = 0; i < SLOTS; i++) {
        uint32_t size = 0;
        if (is_active(RELIABLE[i]->send.state))
            size = rfu_STC_NI_constructLLSF(i, &target, &RELIABLE[i]->send);
        if (is_active(RELIABLE[i]->receive.state))
            size += rfu_STC_NI_constructLLSF(i, &target, &RELIABLE[i]->receive);
        if (FAST[i]->send.state == SEND_UNI)
            size += rfu_STC_UNI_constructLLSF(i, &target);
        if (size) {
            if (LINK->mode == MODE_PARENT)
                header += size;
            else
                header |= size << (5 * i + 8);
        }
    }
    if (header) {
        while ((uintptr_t)target & 3)
            *target++ = 0;
        FIXED->packet[0] = header;
        if (LINK->mode == MODE_CHILD)
            header = target - (uint8_t *)&FIXED->packet[1];
    }
    STATE->packet_size = header;
}

// 08044EB0
void rfu_REQ_sendData(uint8_t change_clock) {
    if (LINK->mode == MODE_NEUTRAL)
        return;
    if (LINK->mode == MODE_PARENT && !(LINK->ni_sending | LINK->ni_receiving | LINK->uni_sending)) {
        LinkState *state = STATE;
        if (state->was_active) {
            state->extra_frames = 16;
            state->idle_frames = 0;
        }
        if (state->extra_frames)
            state->extra_frames--;
        else
            state->idle_frames++;
        if (state->extra_frames || !(state->idle_frames & 15)) {
            FIXED->packet[0] = 1;
            FIXED->packet[4] = 255;
            STWI_set_Callback_M(CB_SEND3);
            if (!change_clock)
                SEND_PACKET(FIXED->packet, 1);
            else
                SEND_PACKET_AND_CHANGE(FIXED->packet, 1);
            return;
        }
    } else {
        if (!LINK->frame_ready)
            rfu_constructSendLLFrame();
        if (LINK->frame_ready) {
            STWI_set_Callback_M(CB_SEND);
            uint8_t bytes = STATE->packet_size + 4;
            if (!change_clock)
                SEND_PACKET(FIXED->packet, bytes);
            else
                SEND_PACKET_AND_CHANGE(FIXED->packet, bytes);
            return;
        }
    }
    // Nothing has gone away: the clock has to be given in.
    if (change_clock) {
        if (LINK->mode == MODE_PARENT) {
            if (ADAPTER->slave_callback)
                ADAPTER->slave_callback(CMD_CHANGE_CLOCK);
        } else {
            STWI_set_Callback_M(CB_SEND2);
            CHANGE_CLOCK();
        }
    }
}

// 08044F86
void rfu_STC_NI_receive_Sender(uint8_t slot, uint8_t from, const Header *header,
                               const uint8_t *data) {
    (void)data;
    Transfer *send = &RELIABLE[slot]->send;
    uint16_t state = send->state;
    uint8_t number = send->number[header->phase];
    uint8_t bit = 1 << from;

    if (((header->state == 2 && state == SENDING) || (header->state == 1 && state == SEND_START) ||
         (header->state == 3 && state == SEND_LAST)) &&
        header->number == number)
        send->acknowledged[header->phase] |= bit;

    if (!(send->slots & ~send->acknowledged[header->phase])) {
        uint8_t phase = header->phase;
        send->number[phase] = (send->number[phase] + 1) & 3;
        send->acknowledged[phase] = 0;
        if (send->state == SEND_START || send->state == SENDING) {
            send->next[phase] +=
                send->state == SEND_START ? send->piece_size : send->piece_size * 4;
            send->left -= send->piece_size;
            if (send->left == 0 || (int32_t)send->left < 0) {
                send->phase = 0;
                if (send->state == SEND_START) {
                    for (int i = 0; i < 4; i++) {
                        send->number[i] = 1;
                        send->next[i] = (const uint8_t *)send->source + send->piece_size * i;
                    }
                    send->left = send->size;
                    send->state = SENDING;
                } else {
                    send->number[0] = 0;
                    send->left = 0;
                    send->state = SEND_LAST;
                }
            }
        } else if (send->state == SEND_LAST) {
            send->state = SEND_NULL;
        }
    }
    if (send->state != state || send->number[header->phase] != number ||
        send->acknowledged[header->phase] & bit) {
        uint16_t saved = IME;
        IME = 0;
        STATE->renewed |= 16 << from;
        RELIABLE[from]->send.failures = 0;
        IME = saved;
    }
}

// 080450E8
void rfu_STC_NI_receive_Receiver(uint8_t slot, const Header *header, const uint8_t *data) {
    Transfer *receive = &RELIABLE[slot]->receive;
    uint16_t state = receive->state;
    uint8_t bit = 1 << slot;
    uint8_t number = receive->number[header->phase];
    int expected = 0;

    if (header->state == 3) {
        STATE->last_received |= bit;
        if (receive->state == RECEIVING) {
            receive->phase = 0;
            receive->number[0] = 0;
            receive->state = RECV_LAST;
        }
    } else if (header->state == 2) {
        if (state == RECV_START && receive->left == 0)
            rfu_STC_NI_initSlot_asRecvDataEntity(slot, receive);
        expected = receive->state == RECEIVING;
    } else if (header->state == 1) {
        if (state != RECV_START) {
            rfu_STC_NI_initSlot_asRecvControllData(slot, receive);
            if (receive->state != RECV_START)
                return;
        }
        expected = 1;
    }

    if (expected && ((receive->number[header->phase] + 1) & 3) == header->number) {
        FIXED->copy(&data, (uint8_t **)&receive->next[header->phase], header->size);
        if (receive->state == RECEIVING)
            receive->next[header->phase] += receive->piece_size * 3;
        receive->left -= header->size;
        receive->number[header->phase] = header->number;
    }

    if (receive->error)
        return;
    receive->phase = header->phase;
    uint8_t now = receive->number[header->phase];
    if (receive->state != state || now != number || now == header->number) {
        uint16_t saved = IME;
        IME = 0;
        STATE->renewed |= bit;
        receive->failures = 0;
        IME = saved;
    }
}

// 08045210
void rfu_STC_UNI_receive(uint8_t slot, const Header *header, const uint8_t *data) {
    FastSlot *fast = FAST[slot];
    FastReceive *receive = &fast->receive;
    receive->error = 0;
    if (fast->buffer_size < header->size) {
        receive->state = RECV_IGNORED;
        receive->error = ERR_UNI_BUFFER;
    } else if (receive->keep && receive->fresh) {
        receive->error = ERR_UNI_BLOCKED;
    } else {
        if (receive->fresh)
            receive->error = ERR_UNI_OVERWRITTEN;
        receive->state = RECEIVING;
        receive->size = header->size;
        uint8_t *target = FAST[slot]->buffer;
        FIXED->copy(&data, &target, header->size);
        receive->fresh = 1;
        receive->state = 0;
    }
    if (receive->error)
        STATE->receive_errors |= 16 << slot;
}

// 08045298
uint16_t rfu_STC_analyzeLLSF(uint8_t slot, const uint8_t *data, uint16_t size) {
    const HeaderLayout *layout = &LAYOUTS[~LINK->mode & 1]; // The head is the head of the other
    if (layout->bytes > size)
        return size;
    uint32_t bits = 0;
    for (int i = 0; i < layout->bytes; i++)
        bits |= *data++ << 8 * i;

    Header header;
    header.first = bits >> layout->first_shift & layout->first_mask;
    header.slots = bits >> layout->slots_shift & layout->slots_mask;
    header.state = bits >> layout->state_shift & layout->state_mask;
    header.is_ack = bits >> layout->ack_shift & layout->ack_mask;
    header.phase = bits >> layout->phase_shift & layout->phase_mask;
    header.number = bits >> layout->number_shift & layout->number_mask;
    header.size = bits & layout->size_mask;
    uint16_t total = layout->bytes + header.size;
    if (header.first)
        return total;

    if (LINK->mode == MODE_PARENT) {
        int bit = 1 << slot;
        if (LINK->connected & bit) {
            if (header.state == 4 || !header.is_ack) {
                receive_piece(slot, &header, data);
            } else {
                for (int i = 0; i < SLOTS; i++)
                    if (RELIABLE[i]->send.slots & bit && LINK->ni_sending & bit) {
                        rfu_STC_NI_receive_Sender(i, slot, &header, data);
                        break;
                    }
            }
        }
    } else {
        uint8_t slots = LINK->connected & header.slots;
        for (int i = 0; slots && i < SLOTS; i++) {
            if (!(slots >> i & 1))
                continue;
            if (header.state == 4 || !header.is_ack)
                receive_piece(i, &header, data);
            else if (LINK->ni_sending >> i & 1)
                rfu_STC_NI_receive_Sender(i, i, &header, data);
        }
    }
    return total;
}

// 0804540A
void rfu_CB_recvData(uint8_t command, uint16_t result) {
    if (result == 0 && FIXED->reply[1]) {
        STATE->last_received = 0;
        if (LINK->mode == MODE_PARENT) {
            rfu_STC_PARENT_analyzeRecvPacket();
        } else {
            const uint8_t *data = FIXED->reply + 8;
            uint16_t left = *(uint16_t *)(FIXED->reply + 4) & 0x7F;
            if (left == 0)
                STATE->last_received = 15;
            while (left) {
                uint16_t used = rfu_STC_analyzeLLSF(0, data, left);
                data += used;
                left -= used;
                if ((int16_t)left < 0)
                    break;
            }
        }
        for (int i = 0; i < SLOTS; i++) {
            Transfer *receive = &RELIABLE[i]->receive;
            if (receive->state != RECV_LAST || STATE->last_received >> i & 1)
                continue;
            if (receive->is_name == 1)
                LINK->names_received |= 1 << i;
            rfu_STC_releaseFrame(i, 1, receive);
            LINK->ni_receiving &= ~receive->slots;
            receive->state = RECV_SUCCESS;
        }
        if (STATE->receive_errors)
            result = 0x700 | STATE->receive_errors;
    }
    REQUEST_CALLBACK(command, result);
}

// 080454EA
void rfu_REQ_recvData(void) {
    if (LINK->mode == MODE_NEUTRAL)
        return;
    STATE->was_active = LINK->ni_sending | LINK->ni_receiving | LINK->uni_sending;
    STATE->receive_errors = 0;
    STWI_set_Callback_M(CB_RECEIVE);
    RECEIVE_PACKET();
}

// 0804551A
void rfu_REQ_noise(void) {
    STWI_set_Callback_M(REQUEST_CALLBACK);
    TEST_MODE(1, 0);
}

// 08045530
void rfu_STC_fastCopy(const uint8_t **source, uint8_t **target, uint32_t size) {
    const uint8_t *from = *source;
    uint8_t *to = *target;
    while (size--)
        *to++ = *from++;
    *source = from;
    *target = to;
}

// 08045670
void rfu_STC_NI_initSlot_asRecvControllData(uint8_t slot, Transfer *transfer) {
    int header;
    uint8_t *room;
    uint8_t bit = 1 << slot;
    if (LINK->mode == MODE_PARENT) {
        header = 3;
        room = &LINK->parent_room;
    } else {
        header = 2;
        room = &LINK->child_room[slot];
    }
    if (transfer->state)
        return;
    if (*room < header) {
        transfer->state = RECV_IGNORED;
        transfer->error = ERR_NI_FRAME;
        STATE->receive_errors |= bit;
        return;
    }
    transfer->error = 0;
    *room -= header;
    transfer->next[0] = &transfer->is_name;
    transfer->left = 7;
    transfer->is_ack = 1;
    transfer->piece_size = 0;
    transfer->slots = bit;
    transfer->state = RECV_START;
    LINK->ni_receiving |= bit;
}

// 080456E0
void rfu_STC_NI_initSlot_asRecvDataEntity(uint8_t slot, Transfer *transfer) {
    if (transfer->is_name == 1) {
        transfer->next[0] = (const uint8_t *)&LINK->partners[slot].serial;
    } else if (transfer->size > RELIABLE[slot]->buffer_size) {
        STATE->receive_errors |= 1 << slot;
        LINK->ni_receiving &= ~(1 << slot);
        transfer->error = ERR_NI_BUFFER;
        transfer->state = RECV_FAILED;
        rfu_STC_releaseFrame(slot, 1, transfer);
        return;
    } else {
        transfer->next[0] = RELIABLE[slot]->buffer;
    }
    for (int i = 0; i < 4; i++) {
        transfer->number[i] = 0;
        transfer->next[i] = transfer->next[0] + transfer->piece_size * i;
    }
    transfer->left = transfer->size;
    transfer->state = RECEIVING;
}

// 08045762
void rfu_STC_PARENT_analyzeRecvPacket(void) {
    uint8_t left[SLOTS];
    uint32_t sizes = *(uint32_t *)(FIXED->reply + 4) >> 8;
    for (int i = 0; i < SLOTS; i++) {
        left[i] = sizes & 31;
        sizes >>= 5;
        if (left[i] == 0)
            STATE->last_received |= 1 << i;
    }
    const uint8_t *data = FIXED->reply + 8;
    for (int i = 0; i < SLOTS; i++) {
        while (left[i]) {
            uint8_t used = rfu_STC_analyzeLLSF(i, data, left[i]);
            data += used;
            left[i] -= used;
            if ((int8_t)left[i] < 0)
                break;
        }
    }
}
