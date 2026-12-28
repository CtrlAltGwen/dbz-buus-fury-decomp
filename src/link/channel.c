// Channel: messages cut into packages.
#include "../addresses.h"
#include <stdint.h>

typedef int (*Int1)(void *);
#define MESSAGE_SIZE 128

typedef struct {
    uintptr_t methods;
    uint8_t out[MESSAGE_SIZE];   // +4
    uint8_t in[MESSAGE_SIZE];    // +84
    uint8_t seen[16];            // +104: one bit per byte received
    uint8_t protocol, pad115[3]; // +114: talking screen
    uint32_t number;             // +118: next package
    uint32_t sent, size;         // +11C
    uint32_t packets;            // +124: expected, UNKNOWN_COUNT before the last
    uint8_t in_protocol;         // +128
} Channel;

typedef union {
    uint32_t word;
    uint16_t header;
    uint8_t bytes[4];
} Packet;
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, slot)                                                                 \
    ((type)(*(uintptr_t *)(object) + *(uintptr_t *)(*(uintptr_t *)(object) + (slot))))

// Connection between consoles: method +28 bytes of a package, +36 true on the left side.
#define SESSION (*(void **)RAM_session)

#define UNKNOWN_COUNT 0xffff
#define FILL_WORDS(to, value, bytes)                                                               \
    CALL(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_words)((uintptr_t)(to), value, bytes)
ALWAYS int packet_size(void) { return METHOD(Int1, SESSION, 28)(SESSION); }

ALWAYS void forget_message(Channel *c) {
    FILL_WORDS(c->in, -1, sizeof c->in);
    FILL_WORDS(c->seen, 0, sizeof c->seen);
    c->packets = UNKNOWN_COUNT;
}

// Mark the "at" byte. The offset starts from 2: the eighth byte of each group is never marked. No
// effect with two useful bytes per package, since only one is enough.
ALWAYS void mark_seen(Channel *c, int at) { c->seen[at >> 3] |= 2 << (at & 7); }

ALWAYS int all_packets_seen(const Channel *c) {
    int at = 0;
    for (uint32_t n = 0; n < c->packets; n++) {
        int seen = 0;
        for (int i = 2; i < packet_size(); i++, at++)
            if (c->seen[at >> 3] & 2 << (at & 7))
                seen = 1;
        if (!seen)
            return 0;
    }
    return 1;
}

// 0802267C
int packet_header(const Channel *c, int last) {
    return (c->protocol & 7) | (c->number & 0xff) << 3 | (last & 1) << 11;
}

// 080226C0
void send_packet(Channel *c, uint32_t *to) {
    Packet p;
    if (!c->sent)
        c->size = METHOD(uint32_t(*)(Channel *, uint8_t *), c, 24)(c, c->out);
    for (int i = 2; i < packet_size(); i++)
        p.bytes[i] = c->sent < c->size ? c->out[c->sent++] : 0;
    p.header = (c->protocol & 7) | (c->number & 0xff) << 3 | (c->sent == c->size) << 11;
    *to = p.word;
    c->number++;
    if (c->sent == c->size) {
        c->sent = 0;
        c->number = 0;
    }
}

// 0802277A
void receive_packet(Channel *c, const uint32_t *from) {
    Packet p = {*from};
    unsigned header = p.header, number = header >> 3 & 0xff;
    if ((header & 7) != c->in_protocol) {
        forget_message(c);
        c->in_protocol = header & 7;
    }
    int at = (packet_size() - 2) * number;
    if (packet_size() + at >= MESSAGE_SIZE) {
        forget_message(c);
        return;
    }
    for (int i = 2; i < packet_size(); i++, at++) {
        mark_seen(c, at);
        c->in[at] = p.bytes[i];
    }
    if (header >> 11 & 1)
        c->packets = number + 1;
    if (c->packets == UNKNOWN_COUNT || !all_packets_seen(c))
        return;
    METHOD(void (*)(Channel *, uint8_t *, int), c, 28)(c, c->in, c->in_protocol);
    forget_message(c);
}
