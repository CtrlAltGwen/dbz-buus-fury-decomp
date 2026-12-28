// Notice to player during a connection.
#include "../addresses.h"
#include <stdint.h>

typedef void (*Void1)(void *);
typedef void (*Void2)(void *, int);
typedef int (*Int1)(void *);
typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef uint16_t Letter; // 16 bit text

typedef struct {
    uint8_t align, line_height;  // +0: alignment 0 left, 1 centered, 2 right
    uint8_t shadow, colour;      // +2
    int32_t x, y;                // +4
    uintptr_t font;              // +12
    Rect clip;                   // +16
    uintptr_t plot;              // +32
    uint8_t *pixels;             // +36
    int32_t width, height, size; // +40
} Canvas;

typedef struct {
    uintptr_t methods;
    int32_t count;        // +4
    void *children[64];   // +8
    void *pushed;         // +0x108
    int32_t focus, drawn; // +0x10c
} Screen;

typedef struct {
    Screen screen;
    uint8_t message, pad115[3]; // +114
    int32_t ready_frames;       // +118: images since the other console is ready
} NoticeScreen;

typedef struct {
    NoticeScreen notice;
    uint8_t protocol, pad11d[3]; // +11C: protocol of the messages on this screen
} MeetScreen;

typedef struct {
    Screen screen;
    uint8_t message, pad115[3];
    int32_t rank;         // +118: balanced mode, combatant chosen
    int32_t ready_frames; // +11C
    void *own, *other;    // +120: otherwise, sheet sent and place of sheet received
    int32_t balanced;     // +128
    int32_t unknown12c;   // set to 0
} ExchangeScreen;

typedef struct {
    uintptr_t methods;
    uint8_t out[128], in[128];      // +4, +84
    uint8_t seen[16];               // +104: one bit per byte received
    uint8_t protocol, pad115[3];    // +114
    uint32_t number;                // +118
    uint32_t sent, size;            // +11C
    uint32_t packets;               // +124: expected, FFFF as long as the number is unknown
    uint8_t in_protocol, pad129[3]; // +128
} Channel;

typedef struct {
    Channel channel;
    int32_t received;            // +12C: messages received under the same protocol
    uint8_t expected, pad131[3]; // +130
} MeetChannel;

typedef struct {
    Channel channel;
    int32_t rank;     // +12C
    const void *own;  // +130: 32 bytes
    void *other;      // +134
    int32_t balanced; // +138
    int32_t heard;    // +13C: a message from the other console has arrived
    int32_t step;     // +140
} ExchangeChannel;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, slot)                                                                 \
    ((type)(*(uintptr_t *)(object) + *(uintptr_t *)(*(uintptr_t *)(object) + (slot))))

#define IO16(offset) (*(volatile uint16_t *)(IO_DISPCNT + (offset)))

enum {
    DISPCNT = 0,
    BG0CNT = 8,
    BG2CNT = 12,
    BG3CNT = 14,
    BG0HOFS = 16,
    BG0VOFS = 18,
    BG2HOFS = 24,
    BG2VOFS = 26,
    BG3HOFS = 28,
    BG3VOFS = 30,
    BLDCNT = 0x50,
    BLEND_A = 0x52,
    BLEND_B = 0x53,
};

#define TEXTS ((const Letter *const *)DATA_texts)
#define FONT DATA_font
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define FILL_WORDS(to, value, bytes)                                                               \
    CALL(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_words)((uintptr_t)(to), value, bytes)
#define COPY_BYTES(to, from, bytes)                                                                \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)                              \
    ((uintptr_t)(to), (const void *)(from), bytes)
#define COPY_HALVES(to, from, bytes)                                                               \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_halves)((uintptr_t)(to), from, bytes)
#define END_SCENE(result) CALL(void (*)(int), ROM_end_scene)(result)
#define OPEN_CHANNEL(c) CALL(Void1, ROM_set_link_channel)(c)
#define CLOSE_CHANNEL() CALL(void (*)(void), ROM_close_link_channel)()
#define ADD(s, child) CALL(void (*)(void *, void *), ROM_menu_add)(s, child)
#define TICK_MENU(s) CALL(Int1, ROM_tick_menu)(s)
#define DRAW_CHILDREN(s, c) CALL(void (*)(void *, Canvas *), ROM_draw_menu_items)(s, c)
#define DRAW_BACKDROP(c) CALL(void (*)(Canvas *), ROM_draw_backdrop)(c)
#define CREATE_LABEL                                                                               \
    CALL(void *(*)(void *, void *, int, int, const Letter *, int, int, uintptr_t), ROM_create_label)
#define CREATE_KEY_BUTTON                                                                          \
    CALL(void *(*)(void *, void *, int, int, int, int, int, int), ROM_create_key_button)
#define NUMBER_CELLS(area, map, first)                                                             \
    CALL(void (*)(const Rect *, uintptr_t, unsigned), ROM_number_map_cells)(area, map, first)
#define CREATE_CANVAS(c, width, height)                                                            \
    CALL(Canvas *(*)(Canvas *, int, int), ROM_create_canvas)(c, width, height)
#define DESTROY_CANVAS(c, self) CALL(void (*)(Canvas *, int), ROM_destroy_canvas)(c, self)
#define SHOW_CANVAS(c, to) CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles)(c, to)

// Put to 1 by one channel: the other console has left the screen; it is ready.
#define PEER_LEFT (*(int32_t *)RAM_peer_left)

#define PEER_READY (*(int32_t *)RAM_offer_received)
#define PEER_CHOICE (*(int32_t *)RAM_peer_choice)       // rank chosen by the other player
#define PEER_CONFIRMED (*(int32_t *)RAM_peer_confirmed) // and received from both sides
#define DOJO_OPTIONS ((void *)RAM_versus_options)       // 16 bytes sent: fashion, sleeves...
#define SESSION (*(void **)RAM_session)                 // method +36: true on the left side

// Exchange of cards: each side repeats its message until it is known that the other side
// received.
enum { SENDING, SENDING_AGAIN, CONFIRMING, CONFIRMED };

#define CHANNEL_METHODS TABLE_Channel
#define MEET_CHANNEL_METHODS TABLE_MeetingChannel
#define EXCHANGE_CHANNEL_METHODS TABLE_ExchangeChannel
#define DOJO_WAIT_CHANNEL_METHODS TABLE_DojoWaitChannel
enum { PROTOCOL_SAVES = 3, PROTOCOL_DOJO, PROTOCOL_DOJO_WAIT, PROTOCOL_FIGHTER, PROTOCOL_EXCHANGE };
enum { TEXT_CANCEL = 26, TEXT_WAITING = 90, TEXT_NO_SAVE, TEXT_SELECT_SAVE, TEXT_DISCONNECTED };
enum { NOTICE_WAITING, NOTICE_SELECT_SAVE, NOTICE_NO_SAVE, NOTICE_DISCONNECTED };
enum { KEY_IMAGE_B = 1, ACTION_B = 1 };
#define NOTICE_TILES (MEM_VRAM + 0x9640) // tiles 0x259 and further

ALWAYS void destroy(void *object) {
    if (object)
        METHOD(Void2, object, 0)(object, 1);
}

ALWAYS void init_channel(Channel *c, int protocol) {
    c->methods = CHANNEL_METHODS;
    c->protocol = protocol;
    c->sent = 0;
    c->size = 0;
    c->number = 0;
    FILL_WORDS(c->in, 0xffffffff, sizeof c->in);
    FILL_WORDS(c->seen, 0, sizeof c->seen);
    c->packets = 0xffff;
    PEER_LEFT = 0;
    PEER_READY = 0;
}

ALWAYS int plays_left(void) { return METHOD(Int1, SESSION, 36)(SESSION); }

// Ten more images once again the other console is ready, so that it can still receive our
// messages; the screen then returns 2.
ALWAYS int tick_waiting(NoticeScreen *s) {
    if (PEER_READY && ++s->ready_frames > 10) {
        CLOSE_CHANNEL();
        return 2;
    }
    return TICK_MENU(s);
}

ALWAYS ExchangeChannel *create_exchange_channel(void) {
    ExchangeChannel *c = ALLOCATE(sizeof *c);
    if (c) {
        init_channel(&c->channel, PROTOCOL_EXCHANGE);
        c->channel.methods = EXCHANGE_CHANNEL_METHODS;
        PEER_CHOICE = -1;
        c->heard = 0;
        c->step = SENDING;
        PEER_CONFIRMED = 0;
    }
    return c;
}

// 08024120
void open_notice(NoticeScreen *s) {
    const Letter *cancel = TEXTS[TEXT_CANCEL];
    ADD(s, CREATE_KEY_BUTTON(0, s, KEY_IMAGE_B, 12, 28, ACTION_B, 1, 0));
    ADD(s, CREATE_LABEL(0, s, 28, 40, cancel, 5, 0, FONT));
    int text = 0;
    switch (s->message) {
    case NOTICE_WAITING:
        text = TEXT_WAITING;
        break;
    case NOTICE_SELECT_SAVE:
        text = TEXT_SELECT_SAVE;
        break;
    case NOTICE_NO_SAVE:
        text = TEXT_NO_SAVE;
        break;
    case NOTICE_DISCONNECTED:
        text = TEXT_DISCONNECTED;
        break;
    }
    if (text)
        ADD(s, CREATE_LABEL(0, s, 16, 16, TEXTS[text], 5, 0, FONT));
    FILL_WORDS((MEM_VRAM + 0xf800), 0, 0x800);
    FILL_WORDS(NOTICE_TILES, 0, 0x1dc0);
    Rect cells = {7, 8, 24, 15};
    NUMBER_CELLS(&cells, (MEM_VRAM + 0xf800), 0x259);
    IO16(BG0CNT) = 0x1f80;
    IO16(DISPCNT) |= 0x100;
}

// 0802426E
void close_notice(void *s) {
    IO16(DISPCNT) &= ~0x100;
    destroy(s);
}

// 0802428E.
void draw_notice(NoticeScreen *s) {
    Canvas c;
    CREATE_CANVAS(&c, 136, 56);
    DRAW_BACKDROP(&c);
    DRAW_CHILDREN(s, &c);
    SHOW_CANVAS(&c, NOTICE_TILES);
    DESTROY_CANVAS(&c, 0);
}

// 080242C2
int notice_action(NoticeScreen *s, void *sender, int action) {
    (void)s, (void)sender;
    if (action != ACTION_B)
        return 0;
    END_SCENE(1);
    return 1;
}

// 08024048
void open_meeting(MeetScreen *s) {
    open_notice(&s->notice);
    int protocol = s->protocol;
    MeetChannel *c = ALLOCATE(sizeof *c);
    if (c) {
        init_channel(&c->channel, protocol);
        c->channel.methods = MEET_CHANNEL_METHODS;
        c->received = 0;
        c->expected = protocol;
    }
    OPEN_CHANNEL(c);
}

// 080240B0.
void close_meeting(MeetScreen *s) { close_notice(s); }

// 080240B8
int tick_meeting(MeetScreen *s) { return tick_waiting(&s->notice); }

// 080240E0
int fill_meeting(const MeetChannel *c, uint8_t *message) {
    message[0] = c->received;
    return 1;
}

// 080240EC
void meeting_message(MeetChannel *c, const uint8_t *message, int protocol) {
    (void)message;
    if (c->expected == protocol && ++c->received > 4)
        PEER_READY = 1;
}

// 080242EC
void open_exchange(ExchangeScreen *s) {
    open_notice((NoticeScreen *)s);
    if (s->balanced == 0) {
        const void *own = s->own;
        void *other = s->other;
        ExchangeChannel *c = create_exchange_channel();
        if (c) {
            c->balanced = 0;
            c->own = own;
            c->other = other;
        }
        OPEN_CHANNEL(c);
    } else if (s->balanced == 1) {
        int rank = s->rank;
        ExchangeChannel *c = create_exchange_channel();
        if (c) {
            c->balanced = 1;
            c->rank = rank;
        }
        OPEN_CHANNEL(c);
    }
    s->unknown12c = 0;
}

// 080243EC.
void close_exchange(ExchangeScreen *s) { close_notice(s); }

// 080243F4
int tick_exchange(ExchangeScreen *s) {
    if (PEER_LEFT) {
        PEER_LEFT = 0;
        return 1;
    }
    if (PEER_CONFIRMED && ++s->ready_frames > 30) {
        CLOSE_CHANNEL();
        return 2;
    }
    return TICK_MENU(s);
}

// 0802442C
int fill_exchange(const ExchangeChannel *c, uint8_t *message) {
    if (!c->balanced) {
        switch (c->step) {
        case SENDING:
        case SENDING_AGAIN:
            COPY_BYTES(message + 4, c->own, 32);
            message[0] = 0;
            message[1] = 0;
            message[3] = c->heard;
            return 36;
        case CONFIRMING:
            message[0] = 1;
            message[1] = 0;
            message[3] = c->heard;
            return 4;
        case CONFIRMED:
            message[0] = 1;
            message[1] = 1;
            message[3] = c->heard;
            return 4;
        }
    }
    message[0] = c->rank;
    message[1] = c->heard;
    return 2;
}

// 08024490
void exchange_message(ExchangeChannel *c, const uint8_t *message, int protocol) {
    switch (protocol) {
    case PROTOCOL_SAVES:
    case PROTOCOL_DOJO:
    case PROTOCOL_DOJO_WAIT:
        if (!plays_left())
            PEER_LEFT = 1;
        return;
    case PROTOCOL_FIGHTER: // The other chooses again
        c->heard = 0;
        c->step = SENDING;
        PEER_CONFIRMED = 0;
        return;
    case PROTOCOL_EXCHANGE:
        break;
    default:
        return;
    }
    if (c->balanced == 0) {
        switch (c->step) {
        case SENDING:
            COPY_BYTES(c->other, message + 4, 32);
            // fallthrough
        case SENDING_AGAIN:
            c->step = message[3] ? CONFIRMING : SENDING_AGAIN;
            break;
        case CONFIRMING:
            c->step = message[0] ? CONFIRMED : CONFIRMING;
            break;
        }
    } else if (c->balanced != 1) {
        return;
    }
    PEER_CHOICE = message[0];
    c->heard = 1;
    PEER_CONFIRMED = message[1] != 0;
}

// 08024574
void open_dojo_wait(NoticeScreen *s) {
    open_notice(s);
    Channel *c = ALLOCATE(sizeof *c);
    if (c) {
        init_channel(c, PROTOCOL_DOJO_WAIT);
        c->methods = DOJO_WAIT_CHANNEL_METHODS;
        PEER_READY = 0;
    }
    OPEN_CHANNEL(c);
}

// 080245D0.
void close_dojo_wait(NoticeScreen *s) { close_notice(s); }

// 080245D8
int tick_dojo_wait(NoticeScreen *s) { return tick_waiting(s); }

// 08024600
int fill_dojo_wait(Channel *c, uint8_t *message) {
    (void)c;
    if (plays_left()) {
        COPY_HALVES(message, DOJO_OPTIONS, 16);
        return 16;
    }
    message[0] = PEER_READY;
    return 1;
}

// 08024630
void dojo_wait_message(Channel *c, const uint8_t *message, int protocol) {
    (void)c;
    switch (protocol) {
    case PROTOCOL_DOJO_WAIT:
        if (plays_left()) {
            PEER_READY = message[0] != 0;
        } else {
            COPY_HALVES(DOJO_OPTIONS, message, 16);
            PEER_READY = 1;
        }
        break;
    case PROTOCOL_FIGHTER:
    case PROTOCOL_EXCHANGE:
        if (!plays_left())
            PEER_READY = 1;
        break;
    }
}
