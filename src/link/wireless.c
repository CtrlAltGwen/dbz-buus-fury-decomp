// Wireless part of the game.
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

typedef void (*MasterCallback)(uint16_t command);
typedef void (*ManagerCallback)(uint8_t message, uint8_t parameter_count);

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
    uint8_t waiting; // +0: data sent, expected response
    uint8_t players; // +1: connected consoles, one bit per box
    uint8_t unknown2[4];
    uint8_t phase; // +6
} Session;

typedef struct {
    uintptr_t methods;
    LinkSettings settings;
} WirelessScreen;
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))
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

#define MANAGER ((Manager *)RAM_lman)
#define LINK (*(LinkStatus **)RAM_link)
#define REG_TIMER2_START (*(volatile uint16_t *)IO_TM2CNT_L)
#define CLEAR_BYTES(to, value, bytes)                                                              \
    CALL(void (*)(void *, int, unsigned), ROM_fill_halves)(to, value, bytes)
#define RECEIVE_DATA() CALL(void (*)(void), ROM_rfu_REQ_recvData)()

// Reminder, to the address of the cartridge.
#define ON_LINK_MESSAGE (ROM_on_link_message | 1)

#define ON_LINK_CLOCK (ROM_receive_link_data | 1)
#define SESSION ((Session *)RAM_parent)
#define SESSION_STAGE (*(uint8_t *)RAM_state)
#define SESSION_AFTER_ERROR (*(uint8_t *)RAM_next_state) // stage that 08041F98 takes after stage 63
#define SESSION_BUFFER ((void *)RAM_players)
#define GAME_NAME ((const uint8_t *)DATA_game_name) // "Testing"
int rfu_LMAN_initializeManager(ManagerCallback callback, MasterCallback master_callback);
int rfu_LMAN_initializeManager(ManagerCallback callback, MasterCallback master_callback);
ALWAYS void set_stages(uint8_t stage, uint8_t next) {
    MANAGER->next_stage = next;
    MANAGER->stage = stage;
}

ALWAYS void recovery_started(void) {
    Manager *lman = MANAGER;
    lman->parameters[0] = LINK->lost;
    set_stages(STAGE_RECOVERY, STAGE_RECOVERY);
    for (lman->child_slot = 0; lman->child_slot < SLOTS; lman->child_slot++)
        if (LINK->lost & 1 << lman->child_slot)
            break;
}

// 080420B0
void receive_link_data(void) { RECEIVE_DATA(); }

// 080420B8
void on_link_message(uint8_t message) {
    Session *session = SESSION;
    uint8_t slots = MANAGER->parameters[0];
    switch (message) {
    case MESSAGE_READY:
        SESSION_STAGE = 3;
        break;
    case MESSAGE_CHILD_ACCEPTED:
        session->players |= slots;
        break;
    case MESSAGE_NAMES_ENDED:
        SESSION_STAGE = LINK->connected_count ? 34 : 3;
        break;
    case MESSAGE_LINK_LOST:
    case MESSAGE_RECOVERY_FAILED:
        session->players &= ~slots;
        if (SESSION_STAGE != 4 && LINK->role == ROLE_NONE)
            SESSION_STAGE = 3;
        break;
    case MESSAGE_DISCONNECTED:
        session->players &= ~slots;
        break;
    case MESSAGE_POWERED_DOWN:
        SESSION_STAGE = 52;
        break;
    case MESSAGE_STOPPED:
        SESSION_STAGE = 3;
        break;
    case MESSAGE_RESET:
        SESSION_STAGE = 11;
        break;
    case MESSAGE_DATA_RECEIVED:
        session->waiting = 0;
        break;
    case MESSAGE_REQUEST_ERROR:
    case MESSAGE_WATCHDOG:
    case MESSAGE_CLOCK_ERROR:
        SESSION_STAGE = 63;
        SESSION_AFTER_ERROR = 0;
        session->waiting = 0;
        break;
    case MESSAGE_FATAL:
        SESSION_STAGE = 63;
        SESSION_AFTER_ERROR = 52;
        session->waiting = 0;
        break;
    }
}

// 080421AE
void prepare_wireless(WirelessScreen *screen) {
    Session *session = SESSION;
    LinkSettings *settings = &screen->settings;
    session->players = 0;
    for (int i = 0; i < 4; i++)
        session->unknown2[i] = 0;
    session->waiting = 0;
    CLEAR_BYTES(SESSION_BUFFER, 0, 64);
    settings->max_frames = 4;
    settings->clock_timer = 32;
    settings->open_slots = 1;
    settings->multiboot = 0;
    settings->serial = 0x7FF9;
    settings->game = GAME_NAME;
    settings->user = (const uint8_t *)DATA_in_prepare_wireless; // " SPAGHETTI", in code
    settings->recovery_enabled = 1;
    settings->recovery_period = 240;
    settings->failure_limit = 240;
    rfu_LMAN_initializeManager((ManagerCallback)ON_LINK_MESSAGE, (MasterCallback)ON_LINK_CLOCK);
    REG_TIMER2_START = 0x8300; // no doubt wanted for the control register, half a word further
    SESSION_STAGE = 1;
}

// 08042204
int tick_wireless(WirelessScreen *screen) {
    Session *session = SESSION;
    switch (session->phase) {
    case 0:
        prepare_wireless(screen);
        session->phase = 1;
        return 1;
    case 1:
        return CALL(int (*)(WirelessScreen *), ROM_update_parent_connection)(screen);
    case 2:
        CALL(void (*)(WirelessScreen *), ROM_start_parent_play)(screen);
        session->phase = 3;
        return 1;
    case 3:
        return CALL(int (*)(WirelessScreen *), ROM_update_parent_play)(screen);
    }
    return 1;
}
