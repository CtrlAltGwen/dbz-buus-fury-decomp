// Small methods of liaison.
#include "../addresses.h"
#include <stdint.h>

typedef void (*SetNumber)(void *, int);
typedef struct {
    uint8_t unknown0[0x190];
    uint32_t packet;
} LocalPad; // package to send
typedef struct {
    uint8_t unknown0[0x19C];
    uint32_t packet;
} RemotePad; // received package
typedef struct {
    uint8_t unknown0[0x12C];
    union {
        int32_t stage;
        struct {
            uint8_t unknown12C[3], settled;
        };
    };
} Channel;
typedef struct {
    uint8_t unknown0[16];
    int32_t other;
} LinkBase;
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Method of an object: the table contains movements relative to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(const uintptr_t *)(object) +                                                         \
            *(const uintptr_t *)(*(const uintptr_t *)(object) + (offset))))

#define LOCAL_PAD ((LocalPad *)RAM_local_pad_002c18)
#define REMOTE_PAD ((RemotePad *)RAM_remote_pad_002dac)
#define OFFER_RECEIVED (*(volatile int32_t *)RAM_offer_received)

// Destruction by the +0 method; 1: also release memory.
#define DESTROY(o)                                                                                 \
    do {                                                                                           \
        if (o)                                                                                     \
            METHOD(SetNumber, o, 0)(o, 1);                                                         \
    } while (0)

#define LINK_BASE ((const volatile LinkBase *)RAM_base)
#define SESSION (*(void **)RAM_session) // The original is via 087B76F0, which contains this address

ALWAYS void blank_packet(void *packet) {
    int size = METHOD(int (*)(void *), SESSION, 28)(SESSION);
    CALL(void (*)(void *, unsigned, unsigned), ROM_fill_halves)(packet, 0, size);
}

// +1C message received.

// 0804E504
void open_channel_nothing(void) {}

// 0804F574
void delete_channel(void *o) { DESTROY(o); }

// 0804F598
void close_idle_channel(void) {}

// 0804FCF8
void receive_nothing(void) {}

// 0804FD24
void send_nothing(void) {}

// 0804FD28
void send_blank_packet(void *c, void *packet) { blank_packet(packet); }

// 0804F964
int message_is_not_awaited(void) { return 0; }

// 0804F97C
int answer_is_settled(const Channel *c) { return c->settled; }

// 0804F968
int decision_is_received(const Channel *c) { return c->stage != 0; }

// 0804F984
int offer_is_received(const Channel *c) { return OFFER_RECEIVED == 1 && c->stage == 1; }

// 0804FD0C
int channel_has_no_message(void) { return 0; }

// 0804FCE0
void ignore_message(void) {}

// 0804FCE4
void receive_remote_pad(void *c, const uint32_t *packet) { REMOTE_PAD->packet = *packet; }

// 0804FD10
void send_local_pad(void *c, uint32_t *packet) { *packet = LOCAL_PAD->packet; }

// 0804FCC8
void link_loss_ignored(void) {}

// 0804E54C
void set_alarm_nothing(void) {}

// 0804F5B4
void delete_alarm(void *o) { DESTROY(o); }

// 0804F5C8
void keep_link_dialogue(void) {}

// 0804F5F8
void keep_idle_alarm(void) {}

// 0804FD4C
void send_blank_packet_a7d0(void *c, void *packet) { blank_packet(packet); }

// +24 plays left.

// 0804F940
int console_id_unknown(void) { return 255; }

// 0804E508
void open_session_nothing(void) {}

// 0804F594
void close_session_nothing(void) {}

// 0804FDE0
void tick_session_nothing(void) {}

// 0804F934
int no_packet_size(void) { return 0; }

// 0804FC08
int plays_left_alone(void) { return 1; }

// 0804ED60
int session_kind_none(void) { return 2; }

// 0804F930
int cable_packet_size(void) { return 4; }

// 0804ED5C
int session_kind_cable(void) { return 1; }

// 0804FBFC
int cable_plays_left(void) { return LINK_BASE->other; }

// 0804F938
int child_packet_size(void) { return 4; }

// 0804ED64
int session_kind_child(void) { return 0; }

// 0804FC0C
int child_plays_right(void) { return 0; }

// 0804F93C
int parent_packet_size(void) { return 4; }

// 0804ED68
int session_kind_parent(void) { return 0; }

// 0804FC10
int parent_plays_left(void) { return 1; }
