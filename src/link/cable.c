// Cable connection.
#include "../addresses.h"
#include <stdint.h>

typedef int (*Ask)(void *);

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

typedef union {
    struct {
        uint8_t number,
            errors;        // +0: image number, consoles already seen but absent from this exchange
        uint16_t checksum; // +2: the sum of the four half-words is -7
        uint32_t data;     // +4
        uint16_t overrun[2]; // +8: half-words received over
    };
    uint16_t halves[6];
} CablePacket;

#define CONSOLES 2

typedef struct {
    uint8_t type, state;            // +00
    uint8_t connected, received;    // +02: one bit per console
    volatile uint8_t send_ready;    // +04
    volatile uint8_t receive_ready; // +05
    uint8_t start, hard_error;      // +06
    uint8_t sync_frames;            // +08: images since the first answer, 8 at most
    volatile uint8_t idle_frames;   // +09: images without interruption, slave side
    uint8_t padA, number;           // +0A
    uint8_t unknownC[8];
    volatile int32_t send_place;       // +14: next half-word to send
    volatile int32_t receive_place;    // +18: next half-word received, -1 during synchronization
    CablePacket *next_send, *sending;  // +1C
    CablePacket *receiving, *complete; // +24
    CablePacket *checked;              // +2C: packages returned to the program
    CablePacket send_buffers[2];       // +30
    CablePacket receive_buffers[3][CONSOLES]; // +48
} Cable;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

// Function of this given slice as a reminder: the original address, whether or not the C is
// placed.
#define HERE(address) ((address) | 1)

#define REG16(address) (*(volatile uint16_t *)(address))
#define REG32(address) (*(volatile uint32_t *)(address))
#define TIMER3 REG32(IO_TM3CNT_L)
#define TIMER3_CONTROL REG16(IO_TM3CNT_H)
#define SIO_DATA ((const volatile uint32_t *)IO_SIODATA32)
#define SIO_CONTROL REG16(IO_SIOCNT)
#define SIO_SEND REG16(IO_SIODATA8)
#define SIO_MODE REG16(IO_RCNT)
#define IE REG16(IO_IE)
#define IF REG16(IO_IF)
#define IME REG16(IO_IME)
#define INTERRUPT_TIMER3 0x40
#define INTERRUPT_SERIAL 0x80
#define INTERRUPT_SEEN REG16(RAM_interrupt_seen) // interruptions processed, expected by BIOS
#define INTERRUPT_HANDLERS (*(void (**volatile *)(void))DATA_interrupt_handlers)

// Copy or fill by BIOS: bits 0 to 20 number, bit 24 fixed source, bit 26 32 bit words.
#define COPY_WORDS 0x04000000u

#define FILL_WORDS 0x05000000u
#define BASE ((LinkBase *)RAM_base)
#define LINK ((Link *)RAM_exchange)
#define SYNC 0xFEFE
#define PACKET_HALVES 4
#define PACKET_DONE 6 // counter out of pack
#define TIMER3_RELOAD 0x63F7
enum { CABLE_SLAVE = 0, CABLE_MASTER = 8 };
enum { CABLE_LOOKING, CABLE_SYNCING, CABLE_RUNNING };
#define CABLE ((Cable *)RAM_cable)
#define SEEN(status) ((status) >> 8 & 15)
#define RECEIVED(status) ((status) & 15)
enum {
    STATUS_MASTER = 1 << 7,
    STATUS_FIRST_SEEN = 1 << 8,
    STATUS_ERROR = 1 << 12,
    STATUS_EXTRA = 1 << 13,
    STATUS_SYNCED = 1 << 15
};
void deliver_received_packet(void);
void fill_sent_packet(void);
void clear_cable_packets(void);

ALWAYS void cpu_set(const volatile void *from, volatile void *to, uint32_t control) {
    register const volatile void *r0 __asm__("r0") = from;
    register volatile void *r1 __asm__("r1") = to;
    register uint32_t r2 __asm__("r2") = control;
    __asm__ volatile("svc 11" : "+r"(r0), "+r"(r1), "+r"(r2) : : "r3", "cc", "memory");
}

ALWAYS void start_receiving(Cable *c) {
    c->receive_place = -1;
    CablePacket *swap = c->complete;
    c->complete = c->receiving;
    c->receiving = swap;
}

ALWAYS void swap_send_buffers(Cable *c) {
    CablePacket *swap = c->sending;
    c->sending = c->next_send;
    c->next_send = swap;
    c->send_ready = 0;
}

ALWAYS void signal_serial_interrupt(void) {
    IME = 0;
    INTERRUPT_SEEN |= INTERRUPT_SERIAL;
    IME = 1;
}

// 08040B9C
void cable_interrupt(void) {
    Cable *c = CABLE;
    union {
        uint32_t words[2];
        uint16_t halves[4];
    } in = {{SIO_DATA[0], SIO_DATA[1]}};
    c->hard_error = SIO_CONTROL >> 6 & 1;
    if (in.halves[0] == SYNC && c->receive_place > 3) {
        start_receiving(c);
        if (c->send_ready) {
            swap_send_buffers(c);
            c->send_place = 0;
        }
        signal_serial_interrupt();
    }

    if (c->send_place < PACKET_HALVES)
        SIO_SEND = c->sending->halves[c->send_place];
    if (c->send_place < 5)
        ++c->send_place;

    if (c->receive_place >= 0) {
        for (int i = 0; i < CONSOLES; ++i)
            c->receiving[i].halves[c->receive_place] = in.halves[i];
        if (c->receive_place == PACKET_HALVES - 1)
            c->receive_ready = 1;
    }
    if (c->receive_place < 5)
        ++c->receive_place;

    if (c->type) {
        TIMER3_CONTROL = 0;
        if (c->send_place < 5) {
            SIO_CONTROL |= 0x80;
            TIMER3_CONTROL = 0xC0;
        }
    }
    c->idle_frames = 0;
}

// 08040C78
void cable_initialize(void) {
    Cable *c = CABLE;
    IME = 0;
    IE &= ~(INTERRUPT_SERIAL | INTERRUPT_TIMER3);
    IME = 1;
    INTERRUPT_HANDLERS[6] = (void (*)(void))HERE(ROM_cable_interrupt); // cable_interrupt
    INTERRUPT_HANDLERS[7] = (void (*)(void))HERE(ROM_cable_interrupt);
    SIO_MODE = 0;
    SIO_CONTROL = 0x2000;
    SIO_CONTROL |= 0x4003;
    uint32_t zero = 0;
    cpu_set(&zero, c, FILL_WORDS | sizeof *c / 4);
    c->send_place = PACKET_DONE;
    c->receive_place = PACKET_DONE;
    c->next_send = &c->send_buffers[0];
    c->sending = &c->send_buffers[1];
    c->receiving = c->receive_buffers[0];
    c->complete = c->receive_buffers[1];
    c->checked = c->receive_buffers[2];
    IME = 0;
    IE |= INTERRUPT_SERIAL;
    IME = 1;
}

// 08040D10
void cable_start(void) {
    if (CABLE->type)
        CABLE->start = 1;
}

// 08040D1E
void cable_stop(void) {
    IME = 0;
    IE &= ~(INTERRUPT_SERIAL | INTERRUPT_TIMER3);
    IME = 1;
    SIO_CONTROL = 0x2003;
    TIMER3 = TIMER3_RELOAD;
    IF = INTERRUPT_SERIAL | INTERRUPT_TIMER3;
    CABLE->start = 0;
}

// 08040D4E
void cable_check_received(uint32_t *data) {
    Cable *c = CABLE;
    // 080491C0
    int ready = (uint8_t)CALL(unsigned (*)(void), ROM_swap_received)();
    c->received = 0;
    if (ready)
        for (int i = 0; i < CONSOLES; ++i) {
            CablePacket *p = &c->checked[i];
            int sum = 0;
            for (int j = 0; j < PACKET_HALVES; ++j)
                sum += p->halves[j];
            if ((int16_t)sum == -7) {
                cpu_set(&p->data, &data[i], COPY_WORDS | 1);
                c->received |= 1 << i;
            }
            uint32_t zero = 0;
            cpu_set(&zero, &p->data, FILL_WORDS | 1);
        }
    c->connected |= c->received;
}

// 08040DBC
uint32_t cable_main(uint32_t *data) {
    Cable *c = CABLE;
    uint16_t control = REG32(IO_SIOCNT);
    int seated = 1; // The other end of the cable replied
    if (c->state == CABLE_LOOKING) {
        if (!(control >> 4 & 3)) {
            if (!(control & 8) || control & 0x80) {
                seated = 0;
            } else if (!(control & 4) && c->send_place == PACKET_DONE) {
                IME = 0;
                IE = (IE & ~INTERRUPT_SERIAL) | INTERRUPT_TIMER3;
                IME = 1;
                SIO_CONTROL &= ~0x4000;
                TIMER3 = TIMER3_RELOAD;
                IF = INTERRUPT_SERIAL | INTERRUPT_TIMER3;
                c->type = CABLE_MASTER;
            }
        }
        if (seated)
            c->state = CABLE_SYNCING;
    }
    if (c->state == CABLE_SYNCING && c->connected) {
        if (c->sync_frames < 8)
            ++c->sync_frames;
        else
            c->state = CABLE_RUNNING;
    }
    if (seated && c->state <= CABLE_RUNNING)
        cable_check_received(data);

    ++c->number;
    return c->received | (c->type == CABLE_MASTER) << 7 | c->connected << 8 |
           (c->hard_error != 0) << 12 | ((control >> 4 & 3) >= CONSOLES) << 13 |
           c->sync_frames >> 3 << 15;
}

// 08040EC8
void cable_send(const uint32_t *data) {
    Cable *c = CABLE;
    CablePacket *p = c->next_send;
    p->number = c->number;
    p->errors = c->connected ^ c->received;
    p->checksum = 0;
    cpu_set(data, &p->data, COPY_WORDS | 1);
    p = c->next_send;
    unsigned sum = 0;
    for (int i = 0; i < PACKET_HALVES; ++i)
        sum += p->halves[i];
    p->checksum = ~sum - 6;
    c->send_ready = 1;
}

// 08040F02
void cable_vblank(void) {
    Cable *c = CABLE;
    if (c->type) {
        if (!c->send_ready || !c->state || !c->start)
            return;
        start_receiving(c);
        swap_send_buffers(c);
        c->send_place = 0;
        c->hard_error = SIO_CONTROL >> 6 & 1;
        SIO_SEND = SYNC;
        SIO_CONTROL |= 0x80;
        TIMER3_CONTROL = 0xC0;
    } else if (c->idle_frames < 4) {
        ++c->idle_frames;
    } else {
        signal_serial_interrupt();
    }
}

// ---------------------------------------------------------------------------
// Cable session (table 08049618).

// 08040F98
void open_cable(CableSession *s) {
    BASE->open = 1;
    BASE->ready = 0;
    BASE->id = 0xFF;
    s->wait = 10;
    clear_cable_packets();
    cable_initialize();
}

// 08040FBA
void close_cable(void) {
    BASE->open = 0;
    cable_stop();
    clear_cable_packets();
}

// 08040FCC
int cable_console_id(void) { return SIO_CONTROL >> 4 & 3; }

// 08040FD6
int cable_is_ready(CableSession *s) {
    int ready = 0;
    BASE->other = 0;
    uint32_t status = BASE->status;
    if (status & STATUS_MASTER)
        BASE->other = 1;
    if (status & STATUS_FIRST_SEEN) {
        unsigned id = (uint8_t)METHOD(Ask, s, 8)(s);
        if (id >= CONSOLES || id != BASE->id) {
            BASE->id = id;
            s->wait = 10;
        } else if (s->wait > 0) {
            --s->wait;
        } else {
            ready = 1;
            s->wait = 0;
        }
    }
    return ready;
}

// 0804102A
int cable_is_alive(void) {
    if (BASE->clock < LINK->heard)
        LINK->heard = BASE->clock;
    uint32_t status = BASE->status;
    if (!(status & STATUS_ERROR) && (!(status & STATUS_SYNCED) || SEEN(status) == RECEIVED(status)))
        LINK->heard = BASE->clock;
    uint32_t now = BASE->clock;
    return now - LINK->heard < 180;
}

// 08041068
int update_cable(CableSession *s) {
    if (!BASE->open)
        return 1;
    if (s->wait) {
        --s->wait;
        return 1;
    }
    BASE->status = cable_main(&BASE->received[0].word);
    cable_start();
    if (!BASE->ready) {
        uint32_t status = BASE->status;
        if (!(status & (STATUS_ERROR | STATUS_EXTRA)) &&
            (!(status & STATUS_SYNCED) || SEEN(status) == RECEIVED(status)))
            BASE->ready = METHOD(Ask, s, 4)(s);
    } else {
        if (1 << BASE->other & BASE->status)
            deliver_received_packet();
        uint32_t status = BASE->status;
        if (status & 0xE && 1 << BASE->id & status)
            fill_sent_packet();
    }
    cable_send(&BASE->sent.word);
    return !BASE->ready || cable_is_alive();
}
