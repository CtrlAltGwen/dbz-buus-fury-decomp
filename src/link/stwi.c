// Wireless adapter: Low Level Controls (STWI).
#include "../addresses.h"
#include <stdint.h>

typedef struct Adapter Adapter;

typedef void (*CommandCallback)(int command, int result);

// Fields used here; the entire structure is in src/link/rfu_packets.c.
struct Adapter {
    union {
        volatile uint32_t state; // +0: 0 command part, 4 abandonment, 5 slave, 10 recognition
        uint32_t state_uword;    // +0
    };
    uint8_t request_length; // +4: words
    uint8_t request_next;   // +5
    uint8_t command;        // +6
    uint8_t answer_length;  // +7
    uint8_t answer_next;    // +8
    uint8_t answer_command; // +9
    uint8_t timer;          // +10: timer used
    uint8_t unknown11[1];
    uint32_t wait;     // +12: waiting, 0 to 4
    uint8_t timed_out; // +16
    uint8_t unknown17[1];
    volatile uint16_t error;    // +18
    volatile uint8_t is_master; // +20
    uint8_t retries;            // +21
    uint8_t unknown22[2];
    CommandCallback callback;    // +24
    void (*slave_callback)(int); // +28
    void (*id_interrupt)(void);  // +32
    uint32_t *request;           // +36: the word 0 is the header, set by STWI_start_command
    void *answer;                // +40
    volatile uint8_t busy;       // +44
    uint8_t unknown45[3];
};
_Static_assert(sizeof(Adapter) == 48, "Adapter");

typedef volatile struct {
    uint16_t count, control;
} Timer;

// Memory entrusted by the game to the library.
typedef struct {
    uint32_t answer[29], request[29]; // +000, +074
    uint32_t interrupt_code[600];     // +0E8
    Adapter adapter;                  // +A48
} AdapterMemory;

typedef struct {
    uint8_t is_master;      // +0
    uint8_t step;           // +1: 0 to launch, 1 exchange, 2 finished
    uint16_t matched;       // +2: words recognized immediately
    uint16_t sent, inverse; // +4: word sent, inverse of word received
    uint16_t unknown8;
    volatile uint16_t id; // +A: adapter number, 0 until recognized
} Identify;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))
#define REG16(address) (*(volatile uint16_t *)(address))
#define REG32(address) (*(volatile uint32_t *)(address))
#define DMA3_SOURCE REG32(IO_DMA3SAD)
#define DMA3_TARGET REG32(IO_DMA3DAD)
#define DMA3_CONTROL REG32(IO_DMA3CNT_L)
#define SIO_DATA REG32(IO_SIODATA32)
#define SIO_CONTROL REG16(IO_SIOCNT)
#define RCNT REG16(IO_RCNT) // role of serial port pins
#define IE REG16(IO_IE)
#define IF REG16(IO_IF)
#define IME REG16(IO_IME)
#define TIMERS ((Timer *)IO_TM0CNT_L)

enum {
    IRQ_TIMER0 = 8,
    IRQ_SERIAL = 0x80,
    SIO_32BIT = 0x1000,
    SIO_MULTI = 0x2000,
    SIO_IRQ = 0x4000,
    SIO_START = 0x80,
    SIO_READY = 0x5003, // 32 bits, interruption, internal clock at 2 MHz, free
};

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
#define IDENTIFY ((Identify *)RAM_identify)
#define NINTENDO ((const uint16_t *)DATA_nintendo)
#define CPU_SET CALL(void (*)(const void *, void *, uint32_t), ROM_rfu_CpuSet)
enum {
    CMD_SEARCH_PARENT_END = 30,
    CMD_CONNECT_START = 31,
    CMD_CONNECT_POLL = 32,
    CMD_CONNECT_END = 33,
    CMD_RECEIVE = 38,
    CMD_DATA_READY = 40,
    CMD_TEST_MODE = 49,
    CMD_RECOVERY_START = 50,
    CMD_RECOVERY_POLL = 51,
    CMD_RECOVERY_END = 52,
    CMD_STOP_MODE = 61
};
#define ADAPTER_B (*(Adapter *volatile *)RAM_adapter)
#define STWI_INIT CALL(int (*)(int command), ROM_STWI_init)
#define STWI_START_COMMAND CALL(int (*)(void), ROM_STWI_start_Command)
int STWI_init(uint8_t command);
int STWI_start_Command(void);
void STWI_set_Callback_ID(void (*callback)(void));

// Command without argument.
ALWAYS void send_simple(uint8_t command) {
    if (STWI_init(command) == 0) {
        ADAPTER->request_length = 0;
        STWI_start_Command();
    }
}

// Command without argument.
ALWAYS void send_simple_b(int command) {
    if (STWI_INIT(command) == 0) {
        ADAPTER_B->request_length = 0;
        STWI_START_COMMAND();
    }
}

// Command of one word.
ALWAYS void send_word(int command, uint32_t word) {
    if (STWI_INIT(command) == 0) {
        ADAPTER_B->request_length = 1;
        ADAPTER_B->request[1] = word;
        STWI_START_COMMAND();
    }
}

// Command followed by data, completed at the top word.
ALWAYS void send_data(int command, const void *data, uint32_t bytes) {
    if (STWI_INIT(command) == 0) {
        uint8_t words = (bytes >> 2) + ((bytes & 3) != 0);
        ADAPTER_B->request_length = words;
        CPU_SET(data, &ADAPTER_B->request[1], IO_DISPCNT | words);
        STWI_START_COMMAND();
    }
}

// One word, written byte by byte.
ALWAYS void set_bytes(uint8_t *to, int first, int second) {
    to[0] = first;
    to[1] = second;
    to[2] = 0;
    to[3] = 0;
}

// 080457F4
int Sio32IDMain(void) {
    Identify *identify = IDENTIFY;
    switch (identify->step) {
    case 0:
        identify->is_master = 1;
        SIO_CONTROL |= 1;
        IME = 0;
        IE |= IRQ_SERIAL;
        IME = 1;
        identify->step = 1;
        SIO_CONTROL |= SIO_START;
        return 0;
    case 1:
        if (identify->id) {
            uint16_t id = identify->id;
            identify->step = 2;
            return id;
        }
        if (identify->is_master == 1) {
            if (identify->matched == 0) {
                IME = 0;
                SIO_CONTROL |= SIO_START;
                IME = 1;
            }
        } else if (identify->sent != 0x8001 && identify->matched == 0) {
            IME = 0;
            IE &= ~IRQ_SERIAL;
            IME = 1;
            SIO_CONTROL = 0;
            SIO_CONTROL = SIO_32BIT;
            IF = IRQ_SERIAL;
            SIO_CONTROL |= SIO_IRQ | SIO_START;
            IME = 0;
            IE |= IRQ_SERIAL;
            IME = 1;
        }
        return 0;
    default:
        return identify->id;
    }
}

// 08045894
void Sio32IDInit(void) {
    IME = 0;
    IE &= ~(IRQ_TIMER0 << ADAPTER->timer | IRQ_SERIAL);
    IME = 1;
    RCNT = 0;
    SIO_CONTROL = SIO_32BIT;
    SIO_CONTROL |= SIO_IRQ | SIO_START;
    uint32_t zero = 0;
    CPU_SET(&zero, IDENTIFY, (MEM_PALETTE + 0x3));
    IF = IRQ_SERIAL;
}

// 080458E0
void Sio32IDIntr(void) {
    Identify *identify = IDENTIFY;
    int master = identify->is_master;
    uint32_t received = SIO_DATA;
    if (master != 1)
        SIO_CONTROL |= SIO_START;
    int echo_shift = 16 * master, word_shift = 16 * (1 - master);
    uint16_t echo = received << echo_shift >> 16;
    uint16_t word = received << word_shift >> 16;

    if (identify->id == 0) {
        if (identify->inverse != echo)
            identify->matched = 0;
        else if (identify->matched > 3)
            identify->id = word;
        else if ((uint16_t)~identify->sent == echo && (uint16_t)~identify->inverse == word)
            identify->matched++;
    }
    identify->sent = identify->matched > 3 ? 0x8001 : NINTENDO[identify->matched];
    identify->inverse = ~word;
    SIO_DATA = (identify->sent << word_shift) + (identify->inverse << echo_shift);

    if (master == 1 && (identify->matched || word == NINTENDO[0])) {
        for (int i = 0; i < 600; i++)
            __asm__ volatile(""); // The original leaves the adapter time to prepare
        if (identify->id == 0)
            SIO_CONTROL |= SIO_START;
    }
}

// 080459A4
int AgbRFU_checkID(uint8_t tries) {
    if (IME == 0)
        return -1;
    uint16_t enabled = IE;
    ADAPTER->state = 10;
    STWI_set_Callback_ID(CALL(void (*)(void), ROM_Sio32IDIntr));
    Sio32IDInit();
    Timer *timer = &TIMERS[ADAPTER->timer];
    int id = 0;
    for (uint8_t left = tries * 8; left; left--) {
        id = Sio32IDMain();
        if (id)
            break;
        timer->control = 0;
        timer->count = 0;
        timer->control = 0x83; // 1024 cycles per step: about 2 ms
        while (timer->count < 32)
            ;
        timer->control = 0;
        timer->count = 0;
    }
    IME = 0;
    IE = enabled;
    IME = 1;
    ADAPTER->state = 0;
    STWI_set_Callback_ID(0);
    return id;
}

// 08045A4C
void STWI_set_Callback_S(void (*callback)(int)) { ADAPTER->slave_callback = callback; }

// 08045A54.
void STWI_init_Callback_S(void) { ADAPTER->slave_callback = 0; }

// 08045A5E
void STWI_set_Callback_M(CommandCallback callback) { ADAPTER->callback = callback; }

// 08045A66.
void STWI_init_Callback_M(void) { ADAPTER->callback = 0; }

// 08045A70
// 08046A28
void STWI_init_all(AdapterMemory *memory, uintptr_t *interrupt, uint8_t to_ram) {
    if (to_ram == 1) {
        *interrupt = (uintptr_t)memory->interrupt_code;
        DMA3_SOURCE = ROM_serial_interrupt_copy;
        DMA3_TARGET = *interrupt;
        DMA3_CONTROL = 0x80000000 | sizeof memory->interrupt_code / 2;
        (void)DMA3_CONTROL;
        *interrupt += ROM_serial_interrupt - ROM_serial_interrupt_copy;
        ADAPTER = &memory->adapter;
    } else {
        *interrupt = ROM_serial_interrupt;
        ADAPTER = (Adapter *)memory->interrupt_code;
    }
    Adapter *adapter = ADAPTER;
    adapter->answer = memory->answer;
    adapter->request = memory->request;
    adapter->is_master = 1;
    adapter->state = 0;
    adapter->request_length = 0;
    adapter->request_next = 0;
    adapter->answer_length = 0;
    adapter->answer_next = 0;
    adapter->answer_command = 0;
    adapter->wait = 0;
    adapter->timed_out = 0;
    adapter->error = 0;
    adapter->retries = 0;
    adapter->busy = 0;
    RCNT = 0x100;
    SIO_CONTROL = SIO_READY;
    STWI_init_Callback_M();
    STWI_init_Callback_S();
    uint16_t saved = IME;
    IME = 0;
    IE |= IRQ_SERIAL;
    IME = saved;
}

// 08045AF6
int STWI_init_slave(void) {
    ADAPTER->state = 5;
    ADAPTER->request_length = 0;
    ADAPTER->request_next = 0;
    SIO_DATA = 0x80000000;
    SIO_CONTROL = 0;
    SIO_CONTROL = SIO_READY;
    SIO_CONTROL = SIO_32BIT | SIO_IRQ | SIO_START | 2;
    return 0;
}

// 08045B22.
void STWI_stop_timer(void) {
    ADAPTER->wait = 0;
    TIMERS[ADAPTER->timer].count = 0;
    TIMERS[ADAPTER->timer].control = 0;
}

// 08045B40
int STWI_start_Command(void) {
    uint32_t word = 0x99660000 | ADAPTER->request_length << 8 | ADAPTER->command;
    ADAPTER->request[0] = word;
    SIO_DATA = word;
    ADAPTER->state = 0;
    ADAPTER->request_next = 1;
    uint16_t saved = IME;
    IME = 0;
    IE |= IRQ_TIMER0 << ADAPTER->timer;
    IE |= IRQ_SERIAL;
    IME = saved;
    SIO_CONTROL = SIO_READY | SIO_START;
    return 0;
}

// 08045B92
int STWI_restart_Command(void) {
    Adapter *adapter = ADAPTER;
    if (adapter->retries < 2) {
        adapter->retries++;
        STWI_start_Command();
        return 0;
    }
    uint8_t command = adapter->command;
    adapter->error = 1;
    adapter->busy = 0;
    if (adapter->callback)
        adapter->callback(command, adapter->error);
    if (command != CMD_CHANGE_CLOCK && command != CMD_SEND_AND_CHANGE && command != CMD_35 &&
        command != CMD_RESEND_AND_CHANGE)
        ADAPTER->state = 4;
    return 0;
}

// 08045BF4
void STWI_set_timer(uint8_t milliseconds) {
    Timer *timer = &TIMERS[ADAPTER->timer];
    IME = 0;
    switch (milliseconds) {
    case 50:
        timer->count = 0xFCCB;
        ADAPTER->wait = 1;
        break;
    case 80:
        timer->count = 0xFAE0;
        ADAPTER->wait = 2;
        break;
    case 100:
        timer->count = 0xF996;
        ADAPTER->wait = 3;
        break;
    case 130:
        timer->count = 0xF7AD;
        ADAPTER->wait = 4;
        break;
    }
    timer->control = 0xC3;
    IF = IRQ_TIMER0 << ADAPTER->timer;
    IME = 1;
}

// 08045C5A
void STWI_intr_timer(void) {
    switch (ADAPTER->wait) {
    case 1:
    case 4:
        STWI_stop_timer();
        STWI_restart_Command();
        break;
    case 2:
        ADAPTER->timed_out = 1;
        STWI_set_timer(50);
        break;
    case 3:
        ADAPTER->timed_out = 1;
        STWI_stop_timer();
        STWI_init_slave();
        if (ADAPTER->callback)
            ADAPTER->callback(CMD_NONE, 0);
        break;
    }
}

// 08045CA8
void STWI_init_timer(uintptr_t *interrupt, uint8_t timer) {
    *interrupt = ROM_STWI_intr_timer | 1;
    ADAPTER->timer = timer;
    uint16_t saved = IME;
    IME = 0;
    IE |= IRQ_TIMER0 << ADAPTER->timer;
    IME = saved;
}

// 08045CCE
void AgbRFU_SoftReset(void) {
    RCNT = 0x8000;
    RCNT = 0x80A0;
    Timer *timer = &TIMERS[ADAPTER->timer];
    timer->control = 0;
    timer->count = 0;
    timer->control = 0x83;
    while (timer->count < 18)
        RCNT = 0x80A2;
    timer->control = 3;
    RCNT = 0x80A0;
    SIO_CONTROL = SIO_READY;
    Adapter *adapter = ADAPTER;
    adapter->state = 0;
    adapter->request_length = 0;
    adapter->request_next = 0;
    adapter->command = 0;
    adapter->answer_length = 0;
    adapter->answer_next = 0;
    adapter->answer_command = 0;
    adapter->wait = 0;
    adapter->timed_out = 0;
    adapter->error = 0;
    adapter->is_master = 1;
    adapter->retries = 0;
    adapter->busy = 0;
}

// 08045D3E
void STWI_set_MS_mode(uint8_t is_master) { ADAPTER->is_master = is_master; }

// 08045D46
uint16_t STWI_read_status(uint8_t which) {
    switch (which) {
    case 0:
        return ADAPTER->error;
    case 1:
        return ADAPTER->is_master;
    case 2:
        return ADAPTER->state;
    case 3:
        return ADAPTER->command;
    default:
        return 0xFFFF;
    }
}

// 08045D72
void STWI_set_Callback_ID(void (*callback)(void)) { ADAPTER->id_interrupt = callback; }

// 08045D7A
uint16_t STWI_poll_CommandEnd(void) {
    Adapter *adapter = ADAPTER;
    while (adapter->busy == 1)
        ;
    return adapter->error;
}

// 08045D8C
int STWI_init(uint8_t command) {
    Adapter *adapter = ADAPTER;
    if (IME == 0) {
        adapter->error = 6;
    } else if (adapter->busy == 1) {
        adapter->error = 2;
        adapter->busy = 0;
    } else if (!adapter->is_master) {
        adapter->error = 4;
    } else {
        adapter->busy = 1;
        adapter->command = command;
        adapter->state = 0;
        adapter->request_length = 0;
        adapter->request_next = 0;
        adapter->answer_length = 0;
        adapter->answer_next = 0;
        adapter->answer_command = 0;
        adapter->wait = 0;
        adapter->timed_out = 0;
        adapter->error = 0;
        adapter->retries = 0;
        RCNT = 0x100;
        SIO_CONTROL = SIO_READY;
        return 0;
    }
    if (adapter->callback)
        adapter->callback(command, adapter->error);
    return 1;
}

// 08045E54
void STWI_send_ResetREQ(void) { send_simple(CMD_RESET); }

// 08045E70
void STWI_send_LinkStatusREQ(void) { send_simple(CMD_LINK_STATUS); }

// 08045E8C
void STWI_send_VersionStatusREQ(void) { send_simple(CMD_VERSION); }

// 08045EA8
void STWI_send_SystemStatusREQ(void) { send_simple(CMD_SYSTEM_STATUS); }

// 08045EC4
void STWI_send_SlotStatusREQ(void) { send_simple(CMD_SLOT_STATUS); }

// 08045EE0
void STWI_send_ConfigStatusREQ(void) { send_simple(CMD_CONFIG_STATUS); }

// 08045EFC
void STWI_send_GameConfigREQ(const uint8_t *game, const uint8_t *user) {
    if (STWI_init(CMD_GAME_CONFIG))
        return;
    ADAPTER->request_length = 6;
    uint8_t *target = (uint8_t *)&ADAPTER->request[1];
    *(uint16_t *)target = *(const uint16_t *)game;
    for (int i = 2; i < 16; i++)
        target[i] = game[i];
    for (int i = 0; i < 8; i++)
        target[16 + i] = user[i];
    STWI_start_Command();
}

// 08045F4A
void STWI_send_SystemConfigREQ(uint16_t slots, uint8_t repeats, uint8_t clock_delay) {
    if (STWI_init(CMD_SYSTEM_CONFIG))
        return;
    ADAPTER->request_length = 1;
    uint8_t *target = (uint8_t *)&ADAPTER->request[1];
    target[0] = clock_delay;
    target[1] = repeats;
    *(uint16_t *)(target + 2) = slots;
    STWI_start_Command();
}

// 08045F7C
void STWI_send_SC_StartREQ(void) { send_simple(CMD_SEARCH_CHILD_START); }

// 08045F98
void STWI_send_SC_PollingREQ(void) { send_simple(CMD_SEARCH_CHILD_POLL); }

// 08045FB4
void STWI_send_SC_EndREQ(void) { send_simple(CMD_SEARCH_CHILD_END); }

// 08045FD0
void STWI_send_SP_StartREQ(void) { send_simple(CMD_SEARCH_PARENT_START); }

// 08045FEC
void STWI_send_SP_PollingREQ(void) { send_simple(CMD_SEARCH_PARENT_POLL); }

// 08046008
void STWI_send_SP_EndREQ(void) { send_simple_b(CMD_SEARCH_PARENT_END); }

// 08046024
void STWI_send_CP_StartREQ(uint32_t parent) { send_word(CMD_CONNECT_START, parent); }

// 08046048
void STWI_send_CP_PollingREQ(void) { send_simple_b(CMD_CONNECT_POLL); }

// 08046064
void STWI_send_CP_EndREQ(void) { send_simple_b(CMD_CONNECT_END); }

// 08046080
void STWI_send_DataTxREQ(const void *data, uint32_t bytes) { send_data(CMD_SEND, data, bytes); }

// 080460C4
void STWI_send_DataTxAndChangeREQ(const void *data, uint32_t bytes) {
    send_data(CMD_SEND_AND_CHANGE, data, bytes);
}

// 08046108
void STWI_send_DataRxREQ(void) { send_simple_b(CMD_RECEIVE); }

// 08046124
void STWI_send_MS_ChangeREQ(void) { send_simple_b(CMD_CHANGE_CLOCK); }

// 08046140
void STWI_send_DataReadyAndChangeREQ(uint8_t slots) {
    if (STWI_INIT(CMD_DATA_READY))
        return;
    if (slots) {
        ADAPTER_B->request_length = 1;
        set_bytes((uint8_t *)&ADAPTER_B->request[1], slots, 0);
    } else {
        ADAPTER_B->request_length = 0;
    }
    STWI_START_COMMAND();
}

// 0804617E
void STWI_send_DisconnectedAndChangeREQ(int slots, int reason) {
    if (STWI_INIT(CMD_LINK_LOST))
        return;
    ADAPTER_B->request_length = 1;
    set_bytes((uint8_t *)&ADAPTER_B->request[1], slots, reason);
    STWI_START_COMMAND();
}

// 080461B2
void STWI_send_ResumeRetransmitAndChangeREQ(void) { send_simple_b(CMD_RESEND_AND_CHANGE); }

// 080461CE
void STWI_send_DisconnectREQ(uint32_t slots) { send_word(CMD_DISCONNECT, slots); }

// 080461F8
void STWI_send_TestModeREQ(uint32_t mode, uint32_t value) {
    send_word(CMD_TEST_MODE, value << 8 | mode);
}

// 08046222
void STWI_send_CPR_StartREQ(uint32_t parent, uint32_t mine, uint32_t slots) {
    if (STWI_INIT(CMD_RECOVERY_START))
        return;
    ADAPTER_B->request_length = 2;
    ADAPTER_B->request[1] = parent << 16 | mine;
    ADAPTER_B->request[2] = slots;
    STWI_START_COMMAND();
}

// 08046252
void STWI_send_CPR_PollingREQ(void) { send_simple_b(CMD_RECOVERY_POLL); }

// 0804626E
void STWI_send_CPR_EndREQ(void) { send_simple_b(CMD_RECOVERY_END); }

// 0804628A
void STWI_send_StopModeREQ(void) { send_simple_b(CMD_STOP_MODE); }
