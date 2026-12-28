// Two console fight.
#include "../addresses.h"
#include <stdint.h>

typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int16_t x, y;
} Point16;
typedef void (*Void1)(void *);
typedef int (*Int1)(void *);
typedef void (*SetNumber)(void *, int);
typedef struct {
    uintptr_t methods;
} Object;

// See docs/tranches/00e000.md.
typedef struct {
    uintptr_t methods;
    uint8_t unknown4[12];
    uint8_t direction; // +010: 0 low, 1 high, 2 left, 3 right
    uint8_t unknown11[0x18F];
    Point place; // +1A0: 1/256 pixel
    uint8_t unknown1A8[0x28];
    uint8_t side; // +1D0: camp, copied into the genre of the blows
} Actor;

typedef struct {
    uint8_t unknown0[0x14];
    uint8_t form; // +14
    uint8_t unknown15;
    int16_t hp; // +16
    uint8_t unknown18[0x50];
} Member;

typedef struct {
    uint8_t at, pad1;
    uint16_t held, pressed, released;
} Input;

typedef union {
    struct {
        uint32_t tag : 2;       // Always 1
        uint32_t number : 2;    // package number, modulo 4
        uint32_t previous : 10; // keys from the previous package, if it is lost
        uint32_t keys : 10;
        uint32_t ones : 5; // number of bits raised among the first 24
        uint32_t number_again : 2;
        uint32_t spare : 1;
    };
    uint32_t word;
} Packet;

typedef struct {
    Input input;          // +0
    uint16_t pressed[64]; // +8: the last 64 supports
    int32_t times[64];    // +88: their time
    uintptr_t methods;    // +188: only method, one image
    uint16_t keys;        // +18C: keys to the next image
} Pad;

typedef struct {
    Pad pad;
    Packet packet;
} LocalPad; // +190: package to send

typedef struct {
    Pad pad;
    uint16_t expected; // +190: number of the expected package
    int32_t started;   // +194: 1 until the first image: no package to wait for
    int32_t phase;     // +198: 0 to 4
    Packet packet;     // +19C: package received
} RemotePad;

// Combat status (03002BFC).
typedef struct {
    uint8_t wins, losses; // +0: sleeves
    int32_t time;         // +4: remaining seconds
    int32_t active;       // +8
    int32_t broken;       // +12: the other console no longer responds
    int32_t closing;      // +16: end of sleeve, no more keys are sent
    Actor *left, *right;  // +20
} Versus;

typedef struct {
    uintptr_t methods;
    Actor *own, *other;
} VersusMatch;

typedef struct {
    uint8_t balanced; // +0: 1 if the fighters are models (Template), 0 if they come from backups
    uint8_t pad1[3];
    int32_t rounds; // +4: at the best of this number
} VersusOptions;

typedef struct {
    uint8_t unknown0[0x14];
    int32_t sheet;
} Fighter; // model; a reduced plug (022000) is filed otherwise
typedef struct {
    uintptr_t methods;
    int32_t level, step;
} Fade;
typedef struct {
    uintptr_t methods;
    int32_t text;
    int32_t unknown8[2];
} RoundTitle;

typedef struct {
    uintptr_t methods;
    int32_t unknown4;
    Actor *own, *other; // +8
    int32_t round;      // +10: sleeves already played
    void *pause_label;  // +14
    int32_t paused;     // +18
    void *clock;        // +1C: time remaining on screen
    int32_t pausers;    // +20: 1 us, 2 the other console; only the one who stops can resume
    void *result_label; // +24
    int32_t delay;      // +28: images before the action zones are used again
    int32_t over;       // +2C: images from the end of the handle
    int32_t second;     // +30: images before the next second
} VersusRound;

typedef uint16_t Letter;

typedef struct {
    uint8_t align, line_height;  // +00: 1 centered
    uint8_t shadow, colour;      // +02
    int32_t x, y;                // +04
    uintptr_t font;              // +0C
    Rect clip;                   // +10
    uintptr_t plot;              // +20: draw a letter
    uint8_t *pixels;             // +24
    int32_t width, height, size; // +28
} Canvas;

// Text shown a second in the middle of the screen.
typedef struct {
    uintptr_t methods;
    int32_t text;
    uint16_t time;
    void *caption;
} CaptionScene;

// Base of tiled objects, table 08049680.
typedef struct {
    uintptr_t methods;
    int32_t depth;             // +04
    uint8_t flags, pad9[3];    // +08
    uint16_t tile, tile_bytes; // +0C
} Panel;

typedef struct {
    Panel panel;
    Canvas canvas;   // +10
    int32_t visible; // +44
} RoundClock;

typedef struct {
    uint32_t place, tile;
} Sprite; // attributes 0 and 1, then attribute 2
#define INLINE static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define MEMBER_OF(a) METHOD(const Member *(*)(Actor *), a, 128)(a)
enum { KEY_START = 8, KEY_RIGHT = 16, KEY_LEFT = 32, KEY_UP = 64, KEY_DOWN = 128 };
#define INPUT ((const Input *)RAM_input)
#define GAME ((void *)RAM_game)
#define MAP_STATE ((void *)RAM_map_state)
#define ACTORS ((void *)RAM_actors)
#define ZONES ((void *)RAM_zones)
#define SESSION (*(Object *const *)RAM_session) // connection between consoles
#define EFFECTS RAM_sound_effects               // 03003898 + 0x5C4
#define REG16(a) (*(volatile uint16_t *)(a))
#define PALETTE ((const void *)DATA_palette)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define FILL(to, value, bytes)                                                                     \
    CALL(void (*)(void *, unsigned, unsigned), ROM_fill_words)((void *)(to), value, bytes)
#define COPY_HALVES(to, from, bytes)                                                               \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_halves)(to, from, bytes)
#define FILL_WORDS(to, value, bytes)                                                               \
    CALL(void (*)(void *, unsigned, unsigned), ROM_fill_halves)(to, value, bytes)
#define RUN_SCENE(s) CALL(int (*)(void *), ROM_run_modal_scene)(s)
#define NUMBER_CELLS(area, map, first)                                                             \
    CALL(void (*)(const Rect *, uintptr_t, int), ROM_number_map_cells)(area, map, first)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define REMOVE_ACTOR(o) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, o)
#define BROADCAST(kind, m)                                                                         \
    CALL(int (*)(void *, int, const void *), ROM_broadcast_event)(ACTORS, kind, m)
#define FIRST_RESPONSE(kind, m)                                                                    \
    CALL(int (*)(void *, int, const void *), ROM_first_response)(ACTORS, kind, m)
#define LOCAL_PAD ((LocalPad *)RAM_local_pad_002c18)
#define REMOTE_PAD ((RemotePad *)RAM_remote_pad_002dac)
#define UPDATE_KEYS(pad, held) CALL(void (*)(void *, unsigned), ROM_update_keys)(pad, held)
#define LINK_TICKS (*(const volatile int32_t *)RAM_link_ticks)
#define SESSION_ASK(offset) METHOD(Int1, SESSION, offset)(SESSION)
#define LINK_LEADS() SESSION_ASK(32) // supposed role: this console triggers exchanges
#define LINK_EXCHANGE() SESSION_ASK(20)
#define PLAYS_LEFT() SESSION_ASK(36)
#define VERSUS ((Versus *)RAM_versus_scores)
#define VERSUS_OPTIONS ((const VersusOptions *)RAM_versus_options)
#define OWN_FIGHTER ((const Fighter *)RAM_own_fighter)
#define OTHER_FIGHTER ((const Fighter *)RAM_other_fighter)
enum { ROUND_LOST = 1, ROUND_WON = 2, ROUND_DRAWN = 3, ROUND_BROKEN = 255 };
#define SPRITE_SHEET(n) CALL(const void *(*)(int), ROM_actor_sheet)(n)
#define FORM_SHEET(n) CALL(const void *(*)(uintptr_t), ROM_form_sheet)(DATA_forms + 24 * (n))
#define INIT_MEMBER(m, model) CALL(void (*)(Member *, const Fighter *), ROM_init_member)(m, model)
#define UNPACK_MEMBER(from, m)                                                                     \
    CALL(void (*)(const Fighter *, Member *), ROM_unpack_fighter)(from, m)
#define CONSTRUCT_MEMBER(m) CALL(void (*)(Member *), ROM_construct_member)(m)
#define START_STYLE(a) CALL(void (*)(Actor *), ROM_start_style)(a)
#define STOP_STYLE(a) CALL(void (*)(Actor *), ROM_stop_style)(a)
#define SET_HIT_HANDLER(a, h) CALL(void (*)(Actor *, uintptr_t), ROM_set_hit_handler)(a, h)
#define VERSUS_HITS RAM_versus_hits // manager of two-man fighting
#define CREATE_NOTICE(text, at) CALL(void *(*)(int, const Point *), ROM_show_notice)(text, at)
#define RESULT_PLACE ((const Point *)DATA_result_place) // 120, 40
#define PAUSE_PLACE ((const Point *)DATA_pause_place)   // 120, 80

#define TICK_PAD(p) CALL(Void1, (p)->methods + *(const int32_t *)(p)->methods)(p)

#define ALWAYS static inline __attribute__((always_inline))
#define DELETE(object) METHOD(SetNumber, object, 0)(object, 1)
#define TILES(tile) ((MEM_VRAM + 0x10000) + (tile) * 32)
#define ROUND_SECONDS (*(const int32_t *)RAM_round_seconds)
#define FONT DATA_font
#define FORMAT_NUMBER ((const Letter *)DATA_format_number_02e82c) // « %d »
#define FILL_BYTES(to, value, bytes)                                                               \
    CALL(void (*)(uint8_t *, int, int), ROM_fill_bytes)(to, value, bytes)
#define TICK_ACTORS() CALL(Void1, ROM_tick_actors)(ACTORS)
#define DRAW_ACTORS() CALL(Void1, ROM_draw_actors)(ACTORS)
#define SHOW_ACTORS() CALL(Void1, ROM_show_actors)(ACTORS)
#define TAKE_TILES(bytes) CALL(int (*)(void *, int), ROM_take_tiles)(ACTORS, bytes)
#define MAKE_TILE_ROOM(bytes) CALL(void (*)(void *, int), ROM_make_tile_room)(ACTORS, bytes)
#define CREATE_CAPTION(text, at) CALL(void *(*)(int, const Point *), ROM_show_notice)(text, at)
#define CREATE_CANVAS(c, width, height)                                                            \
    CALL(void (*)(Canvas *, int, int), ROM_create_canvas)(c, width, height)
#define CANVAS_PART(c, to, area)                                                                   \
    CALL(void (*)(Canvas *, uintptr_t, const Rect *), ROM_area_to_tiles)(c, to, area)
#define PRINT(c, ...) CALL(void (*)(Canvas *, const Letter *, ...), ROM_draw_format)(c, __VA_ARGS__)
#define DRAW_SHADOW (ROM_draw_letter_shadow | 1)

INLINE void destroy(void *object) {
    if (object)
        METHOD(SetNumber, object, 0)(object, 1);
}

INLINE void clear_pad(Pad *p) {
    p->input.held = 0;
    p->input.pressed = 0;
    p->input.released = 0;
    p->keys = 0;
}

INLINE int ones_in(uint32_t bits) {
    int n = 0;
    for (; bits; bits >>= 1)
        n += bits & 1;
    return n;
}

// Prepare both cards and load the card, with a fighter on either side.
static void enter_versus_ring(VersusMatch *s, Member *own, Member *other) {
    Point16 centre;
    const void *own_sheet, *other_sheet;
    centre.x = 152;
    centre.y = 220;
    CONSTRUCT_MEMBER(own);
    CONSTRUCT_MEMBER(other);
    if (VERSUS_OPTIONS->balanced == 1) {
        FILL(own, 0, sizeof *own);
        FILL(other, 0, sizeof *other);
        INIT_MEMBER(own, OWN_FIGHTER);
        INIT_MEMBER(other, OTHER_FIGHTER);
        other_sheet = SPRITE_SHEET(OTHER_FIGHTER->sheet);
        own_sheet = SPRITE_SHEET(OWN_FIGHTER->sheet);
    } else {
        UNPACK_MEMBER(OWN_FIGHTER, own);
        UNPACK_MEMBER(OTHER_FIGHTER, other);
        other_sheet = FORM_SHEET(other->form);
        own_sheet = FORM_SHEET(own->form);
    }
    CALL(void (*)(void *, const Point16 *, const void *, const void *, Actor **, Actor **, Member *,
                  Member *),
         ROM_enter_versus_map)
    (MAP_STATE, &centre, own_sheet, other_sheet, &s->own, &s->other, own, other);
}

static void run_fade(uintptr_t methods, int level) {
    Fade *f = ALLOCATE(sizeof *f);
    if (f) {
        f->methods = methods;
        f->level = level;
        f->step = 4;
    }
    RUN_SCENE(f);
}

static int rounds_played(void) { return VERSUS->wins + VERSUS->losses; }

static int fight_round(VersusMatch *s) {
    int round = rounds_played();
    RoundTitle *title = ALLOCATE(sizeof *title);
    if (title) {
        title->text = 106 + round; // "Round 1"...
        title->methods = TABLE_CaptionScene;
    }
    RUN_SCENE(title);
    CALL(void (*)(void *, Actor *, Actor *), ROM_show_actor_marker)(GAME, s->own, s->other);
    ADD_ACTOR(CALL(void *(*)(void *, Actor *, int, int), ROM_create_side_bar)(0, s->other, 0, 100));
    round = rounds_played();
    Actor *own = s->own, *other = s->other;
    VersusRound *fight = ALLOCATE(sizeof *fight);
    if (fight) {
        fight->methods = TABLE_RoundScene;
        fight->round = round;
        fight->own = own;
        fight->other = other;
    }
    return RUN_SCENE(fight);
}

// End text: the last round of the fight has its own.
static int result_text(int result) {
    int half = VERSUS_OPTIONS->rounds >> 1;
    if (result == ROUND_LOST)
        return half < VERSUS->losses + 1 ? 115 : 112;
    if (result == ROUND_WON)
        return half < VERSUS->wins + 1 ? 114 : 111;
    return 113;
}

// Who has no more living points: 1 us, 2 the other.
static int fallen(const VersusRound *r) {
    int who = MEMBER_OF(r->own)->hp == 0;
    if (MEMBER_OF(r->other)->hp == 0)
        who |= 2;
    return who;
}

// A combat image; returns the result once the message has been shown 300 images.
static int fight_frame(VersusRound *r) {
    CALL(Void1, ROM_tick_actors)(ACTORS);
    int result = fallen(r);
    if (VERSUS->time && --r->second == 0) {
        r->second = 60;
        if (!(--VERSUS->time | result))
            VERSUS->closing = 1;
    }
    if (r->over >= 284)
        VERSUS->closing = 1;
    if (!(VERSUS->time | result))
        result = ROUND_DRAWN;
    if (result) {
        if (!r->result_label) {
            r->result_label = CREATE_NOTICE(result_text(result), RESULT_PLACE);
            ADD_ACTOR(r->result_label);
            r->delay = 60;
        }
        if (++r->over >= 300) {
            REMOVE_ACTOR(r->clock);
            if (r->result_label)
                REMOVE_ACTOR(r->result_label);
            return result;
        }
    } else {
        r->over = 0;
    }
    if (r->delay) {
        r->delay--;
    } else {
        CALL(void (*)(void *, Actor *), ROM_check_zones)(ZONES, VERSUS->left);
        CALL(void (*)(void *, Actor *), ROM_check_zones)(ZONES, VERSUS->right);
    }
    return 0;
}

// START stops the handle; only the one who stopped it takes it back.
static void check_pause(VersusRound *r) {
    int own = LOCAL_PAD->pad.input.pressed & KEY_START,
        other = REMOTE_PAD->pad.input.pressed & KEY_START;
    if (!own && !other)
        return;
    if (!r->paused)
        r->pausers = (own ? 1 : 0) | (other ? 2 : 0);
    else if (!(own && r->pausers & 1) && !(other && r->pausers & 2))
        return;
    r->paused = !r->paused;
    if (r->paused) {
        r->pause_label = CREATE_NOTICE(39, PAUSE_PLACE);
        ADD_ACTOR(r->pause_label);
    } else {
        REMOVE_ACTOR(r->pause_label);
    }
}

ALWAYS void take_panel_tiles(Panel *p, int bytes) {
    p->methods = TABLE_TiledSprite;
    p->tile_bytes = bytes;
    int tile = TAKE_TILES(bytes);
    if (tile == -1) {
        MAKE_TILE_ROOM(bytes);
        tile = TAKE_TILES(bytes);
    }
    p->tile = tile;
}

// 08021EEA
void tick_local_pad(Pad *p) { UPDATE_KEYS(p, p->keys); }

// 08021EF8
int count_ones(int unused, uint32_t bits) {
    (void)unused;
    return ones_in(bits);
}

// 08021F0A
int receive_keys(RemotePad *p) {
    int last = LINK_TICKS, sent = LINK_TICKS, waited = 0;
    for (;;) {
        if (LINK_LEADS()) {
            LINK_EXCHANGE();
        } else if (sent != LINK_TICKS) {
            sent = LINK_TICKS;
            LINK_EXCHANGE();
        }
        Packet k = {.word = *(volatile uint32_t *)&p->packet.word};
        if (last != LINK_TICKS) {
            last = LINK_TICKS;
            if (++waited == 60) {
                if (!VERSUS->closing)
                    return 0;
                p->pad.keys = 0;
                return 1;
            }
        }
        if (k.tag != 1 || k.number_again != k.number || ones_in(k.word & 0xFFFFFF) != (int)k.ones)
            continue;
        if (k.number == p->expected)
            p->pad.keys = k.keys;
        else if (k.number == ((p->expected + 1) & 3))
            p->pad.keys = k.previous;
        else
            continue;
        p->expected = (p->expected + 1) & 3;
        return 1;
    }
}

// 08021FDE
void tick_remote_pad(RemotePad *p) {
    if (p->phase == 0) {
        if (!p->started && !receive_keys(p)) {
            VERSUS->broken = 1;
            return;
        }
        LocalPad *own = LOCAL_PAD;
        Packet k = own->packet;
        own->pad.keys = k.keys;
        k.previous = k.keys;
        k.keys = VERSUS->closing ? 0 : INPUT->held;
        k.tag = 1;
        k.number++;
        k.number_again = k.number;
        k.ones = ones_in(k.word & 0xFFFFFF);
        own->packet = k;
        if (LINK_LEADS())
            LINK_EXCHANGE();
        p->started = 0;
    }
    p->phase += p->phase < 4 ? 1 : -4;
    UPDATE_KEYS(p, p->pad.keys);
}

// ---------------------------------------------------------------------------
// Two console fight: the sequence of the sleeves (table 08049450), then a handle (08049424).

// 08021874
void enter_versus(VersusMatch *s) {
    (void)s;
    VERSUS->wins = 0;
    VERSUS->losses = 0;
    clear_pad(&REMOTE_PAD->pad);
    clear_pad(&LOCAL_PAD->pad);
    VERSUS->active = 1;
}

// 080218AC
void leave_versus(VersusMatch *s) {
    VERSUS->active = 0;
    FILL((MEM_PALETTE + 0x200), 0, 512);
    FILL(MEM_PALETTE, 0, 512);
    REG16(IO_DISPCNT) = 0;
    for (uintptr_t r = IO_BG0HOFS; r < IO_BG2PA; r += 2)
        REG16(r) = 0;
    REG16(IO_BG1CNT) = 0x1E83;
    FILL(MEM_VRAM, 0, 0x9640);
    Rect cells = {0, 0, 30, 20};
    NUMBER_CELLS(&cells, (MEM_VRAM + 0xf000), 1);
    REG16(IO_DISPCNT) = 0x200;
    COPY_HALVES(MEM_PALETTE, PALETTE, 512);
    COPY_HALVES((MEM_PALETTE + 0x200), PALETTE, 512);
    REG16(IO_BLDCNT) = 0;
    destroy(s);
}

// 0802193A
int run_versus(VersusMatch *s) {
    *(int32_t *)0x03004A5C = 0;
    *(int32_t *)0x03004A60 = 0;
    for (;;) {
        int half = VERSUS_OPTIONS->rounds >> 1;
        if (half < VERSUS->wins || half < VERSUS->losses)
            return 1;
        Member own, other;
        enter_versus_ring(s, &own, &other);
        VERSUS->left = PLAYS_LEFT() ? s->own : s->other;
        VERSUS->right = PLAYS_LEFT() ? s->other : s->own;
        CALL(Void1, ROM_new_game)(GAME);
        SET_HIT_HANDLER(VERSUS->left, VERSUS_HITS);
        SET_HIT_HANDLER(VERSUS->right, VERSUS_HITS);
        START_STYLE(VERSUS->left);
        START_STYLE(VERSUS->right);
        run_fade(TABLE_WorldFadeIn, 0);
        int result = fight_round(s);
        CALL(Void1, ROM_hide_marker)(GAME);
        FIRST_RESPONSE(19, 0);
        BROADCAST(15, 0);
        switch (result) {
        case ROUND_LOST:
            VERSUS->losses++;
            break;
        case ROUND_WON:
            VERSUS->wins++;
            break;
        case ROUND_BROKEN:
            CALL(void (*)(uintptr_t), ROM_set_link_alarm)(RAM_link_lost_alert);
            CALL(void (*)(void), ROM_report_link_loss)();
            CALL(void (*)(uintptr_t), ROM_stop_effects)(EFFECTS);
            return 2;
        }
        run_fade(TABLE_WorldFadeOut, 256);
        STOP_STYLE(VERSUS->left);
        STOP_STYLE(VERSUS->right);
        CALL(Void1, ROM_clear_actors)(ACTORS);
        if (result == -1)
            return 1;
    }
}

// 08021BF8
Object *create_versus_channel(Object *o) {
    if (!o && !(o = ALLOCATE(sizeof *o)))
        return 0;
    o->methods = TABLE_VersusChannel;
    RemotePad *p = REMOTE_PAD;
    p->expected = 1;
    p->started = 1;
    p->phase = 0;
    FILL_WORDS(&LOCAL_PAD->packet, 0, 4);
    FILL_WORDS(&p->packet, 0, 4);
    return o;
}

// 08021C40
void enter_round(VersusRound *r) {
    r->over = 0;
    VERSUS->time = 180;
    r->second = 60;
    r->paused = 0;
    VERSUS->broken = 0;
    r->pausers = 0;
    VERSUS->closing = 0;
    r->delay = 0;
    r->clock = CALL(void *(*)(void *), ROM_create_round_clock)(0);
    ADD_ACTOR(r->clock);
    r->result_label = 0;
    CALL(Void1, ROM_set_link_channel)(create_versus_channel(0));
}

// 08021C7C
void leave_round(VersusRound *r) {
    destroy(r);
    CALL(void (*)(void), ROM_close_link_channel)();
    clear_pad(&REMOTE_PAD->pad);
    clear_pad(&LOCAL_PAD->pad);
}

// 08021CC0
int tick_round(VersusRound *r) {
    if (VERSUS->broken)
        return ROUND_BROKEN;
    if (!r->paused || r->over > 0) {
        int result = fight_frame(r);
        if (result)
            return result;
    }
    if (!r->over) {
        check_pause(r);
    } else if (r->paused) {
        r->paused = 0;
        REMOVE_ACTOR(r->pause_label);
    }
    return 0;
}

// 08021EBC
int finish_round_frame(VersusRound *r) {
    TICK_PAD(&REMOTE_PAD->pad);
    TICK_PAD(&LOCAL_PAD->pad);
    return CALL(Int1, ROM_finish_world_frame)(r);
}

// ---------------------------------------------------------------------------
// Announcement of one-run (table 0804A8AC) and remaining time of the two-run fight.

// 0802E6AC
void open_caption_scene(CaptionScene *s) {
    s->caption = CREATE_CAPTION(s->text, (const Point *)DATA_in_open_caption_scene);
    ADD_ACTOR(s->caption);
    s->time = 0;
}

// 0802E6CC
void close_caption_scene(CaptionScene *s) {
    REMOVE_ACTOR(s->caption);
    DRAW_ACTORS();
    SHOW_ACTORS();
    if (s)
        DELETE(s);
}

// 0802E6FA
void draw_caption_scene(void) { DRAW_ACTORS(); }

// 0802E708
int tick_caption_scene(CaptionScene *s) {
    SHOW_ACTORS();
    TICK_ACTORS();
    return ++s->time > 60;
}

// 0802E732
RoundClock *create_round_clock(RoundClock *s) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    take_panel_tiles(&s->panel, 512);
    s->panel.methods = TABLE_RoundClock;
    CREATE_CANVAS(&s->canvas, 32, 16);
    s->canvas.font = FONT;
    s->canvas.colour = 2;
    s->canvas.shadow = 1;
    s->canvas.plot = DRAW_SHADOW;
    s->canvas.align = 1;
    s->canvas.x = 120;
    s->canvas.y = 16;
    s->panel.flags = 0;
    s->panel.depth = 0x7FFFFFFF;
    s->visible = 0;
    return s;
}

// 0802E7AA
void tick_round_clock(RoundClock *s) { s->visible = 1; }

// 0802E7B0
int round_clock_visible(const RoundClock *s) { return s->visible; }

// 0802E7B4
int draw_round_clock(RoundClock *s, Sprite **cursor) {
    FILL_BYTES(s->canvas.pixels, 0, s->canvas.size);
    s->canvas.x = 8;
    s->canvas.y = 7;
    PRINT(&s->canvas, FORMAT_NUMBER, ROUND_SECONDS);
    CANVAS_PART(&s->canvas, TILES(s->panel.tile), (const Rect *)DATA_in_draw_round_clock);
    Sprite *sprite = (*cursor)++;
    sprite->place = 0x8078600C;
    sprite->tile = (sprite->tile & ~0x3FFu) | (s->panel.tile & 0x3FF);
    return 0;
}

// 0802E80E
int round_clock_answer(void) { return 2; }
