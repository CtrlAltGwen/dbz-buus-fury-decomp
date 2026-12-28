// Exchange of objects between two consoles.
#include "../addresses.h"
#include <stdint.h>

typedef struct Screen Screen;
typedef struct Slot Slot;

struct Screen {
    uintptr_t methods;  // +0
    int32_t count;      // +4
    void *children[64]; // +8
    void *pushed;       // +264: part held in the ground
    int32_t focus;      // +268: number of the selected element
    int32_t drawn;      // +272: 0 asks again for the drawing
};
_Static_assert(sizeof(Screen) == 276, "Screen");

typedef struct {
    const void *sheet;
    int32_t available, member;
} SlotMember;

struct Slot {
    int32_t used; // +0
    uint8_t unknown4[8];
    int32_t count;         // +12
    SlotMember members[9]; // +16
    int32_t active;        // +124
};
_Static_assert(sizeof(Slot) == 128, "Slot");

typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;
typedef uint16_t Letter; // 16 bit text

// 52 bytes drawing area, with its text.
typedef struct {
    uint8_t align, line_height;  // +0: 0 left, 1 centered, 2 right
    uint8_t shadow, colour;      // +2
    int32_t x, y;                // +4
    uintptr_t font;              // +12
    Rect clip;                   // +16
    uintptr_t plot;              // +32: Draws a letter
    uint8_t *pixels;             // +36
    int32_t width, height, size; // +40
} Canvas;

typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;

typedef struct {
    uintptr_t methods;
    Screen *screen;                // +4
    int32_t index;                 // +8
    int32_t up, down, left, right; // +12: -1, no neighbors
} Widget;

// Written choice.
typedef struct {
    Widget widget;
    const Letter *text;   // +0x1c
    int32_t x, y;         // +0x20
    int32_t value, align; // +0x28
} Choice;

typedef struct {
    Choice choice;
    int32_t enabled; // +0x30: 0, grey and impossible to choose
} OptionalChoice;

// Image that answers a key.
typedef struct {
    uintptr_t methods;
    Screen *screen;           // +4
    int32_t enabled, repeats; // +8
    int32_t visible;          // +0x10
} Image;

#define SLOT_COUNT 3

typedef struct {
    Screen screen;
    int32_t title, empty_text; // +0x114
    int32_t shown;             // +0x11c: -1 to remake sprites
    int32_t unknown120[3];
    Slot slots[SLOT_COUNT];     // +0x12c
    Image *up, *down, *confirm; // +0x2ac
    void *icons[2][8];          // +0x2b8
    int32_t mode;               // +0x2f8: depends on the derived screen
} SlotScreen;

typedef struct {
    int32_t width, height;
    uint32_t attributes;
    const void *pixels;
} Icon;

typedef struct {
    uint8_t flags, pad1;         // +0
    uint16_t short_name;         // +2: numbers in TEXTS
    uint16_t name, plural;       // +4
    uint16_t description, pad10; // +8
    Icon large, small;           // +12, +28
    int32_t price;               // +44
    const void *effect;          // +48: program, none if object does not use
} Item;

typedef struct {
    uint16_t name, description;
    uint8_t unknown4[40];
} Equipment;

typedef struct {
    uint8_t unknown0[12], skill_count, unknown13[33];
    uint8_t skills[6][2]; // +46
    uint8_t unknown58[2];
    int32_t equipment[4]; // +60
    uint8_t unknown76[28];
} Character;

#define ITEM_COUNT 83

typedef struct {
    uint8_t member, flags;
    uint8_t items[ITEM_COUNT]; // +2: quantities
    uint8_t unknown85[143];
    int32_t equipment_count; // +0xe4: not more than 250
    uint32_t equipment[250]; // +0xe8: number in low byte, carrier + 1 in high 4 bits
    uint8_t unknown4d0[0x24];
    volatile int32_t zenie; // +0x4f4
    uint8_t unknown4f8[0x3b0];
} GameData;

typedef struct {
    int32_t amount;
    uint8_t kind, id; // +4: KIND_..., then number
    uint8_t pad6[2];
} Entry;

typedef struct {
    int32_t count;
    Entry entries[];
} Entries;
#define STOCK_MAX 334 // 250 pieces of equipment, 83 objects, zenies
typedef struct {
    int32_t count;
    Entry entries[STOCK_MAX];
} Stock;
#define OFFER_MAX 5
typedef struct {
    int32_t count;
    Entry entries[OFFER_MAX];
} Offer;

typedef struct {
    Screen screen;
    uint8_t side, pad115[3]; // +0x114: column where the hand is; SIDE_NOTHING, nothing to exchange
    Image *up, *down;        // +0x118
    int32_t scroll, cursor;  // +0x120: left column, six lines visible
    int32_t offer_cursor;    // +0x128
    Stock stock;             // +0x12c: what the player can still offer
    Offer offer;             // +0xb0
    Offer friend;            // +0xbcc: proposal received
} TradeScreen;

// Window "How much?"
typedef struct {
    Screen screen;
    Entry entry;         // +0x114: what is moving, and how many are moving
    int32_t amount;      // +0x11c
    int32_t held;        // +0x120: images since last step change
    int32_t step;        // +0x124: 1, 10 or 100
    int32_t delay, wait; // +0x128: wait between two steps, shorter and shorter
    Image *less, *more;  // +0x130
} AmountScreen;

typedef struct {
    Screen screen;
    TradeScreen *trade;     // +0x114
    void *accept, *decline; // +0x118
} ConfirmScreen;

// Waiting windows: "text" chooses the sentence (08024120).
typedef struct {
    Screen screen;
    uint8_t text, pad115[3]; // +0x114
    TradeScreen *trade;      // +0x118
} SendOfferScreen;

typedef struct {
    Screen screen;
    uint8_t text, pad115[3];
    uint8_t answer, pad119[3]; // +0x118
} SendAnswerScreen;

typedef struct {
    Screen screen;
    uint8_t text, pad115[3];
    int32_t unknown118;
    uint8_t activity, pad11d[3]; // +0x11c: ACTIVITY_..., announced to the other console
} ConnectScreen;

typedef struct {
    Screen screen;
    uint8_t text, pad115[3];
    int32_t unknown118;
} DojoWaitScreen;
typedef struct {
    Screen screen;
    int32_t time;
} CompleteScreen; // +0x114 set to zero
typedef struct {
    Screen screen;
    OptionalChoice *multiplayer;
    int32_t unknown118[2];
} PlayersScreen;
typedef struct {
    Screen screen;
    int32_t unknown114[2];
} TitleScreen;
typedef struct {
    Screen screen;
    int32_t unknown114[10];
} DojoHostScreen;

typedef struct {
    Screen screen;
    uint8_t unknown114[0x80];
    int32_t unknown194; // +0x194
    uint8_t unknown198[0x3ec];
    int32_t unknown584; // +0x584
    uint8_t unknown588[0x6c];
    GameData game;         // +0x5f4
    Character fighters[2]; // +0xe9c
} DojoGuestScreen;

// Repeated message to the other console as long as you are in one step. Methods: +12 beginning,
// +16 end, +20 finished, +24 fill the message (record its size), +28 message from the other
// received in full.
typedef struct {
    uintptr_t methods;
    uint8_t out[128], in[128];     // +4, +0x84
    uint32_t arrived[4];           // +0x104: one bit per byte received
    uint8_t stage, pad115[3];      // +0x114: STAGE_..., sent with each package
    int32_t packet;                // +0x118: packages sent
    uint32_t sent, length;         // +0x11c
    int32_t expected;              // +0x124: expected packages, 0xffff if unknown
    uint8_t peer_stage, pad129[3]; // +0x128
} Exchange;

typedef struct {
    Exchange base;
    int32_t acknowledged; // +0x12c: the other received our proposal, or advanced
    TradeScreen *trade;   // +0x130
} OfferExchange;

typedef struct {
    Exchange base;
    int32_t state;
} StageExchange; // +0x12c: images in a row, or finished step

typedef struct {
    Exchange base;
    uint8_t mine, peer; // +0x12c: ANSWER_..., 0 as long as it is unknown
    uint8_t echo;       // +0x12e: what the other knows about our answer
    uint8_t result;     // +0x12f: ANSWER_YES if both accept
} AnswerExchange;

typedef void (*Void1)(void *);
typedef int (*Int1)(void *);
typedef void (*SetNumber)(void *, int);
typedef struct {
    uintptr_t methods;
} Object;
typedef struct {
    uint8_t at, pad1;
    uint16_t held, pressed, released;
} Input;

typedef struct {
    Screen base;
    uint8_t unknown114[8];
    int32_t shown; // +11C: first file with characters in place, -1: none
    uint8_t unknown120[8];
    int32_t first;       // +128: first visible plug
    Slot slots[3];       // +12C
    void *buttons[3];    // +2AC
    Object *icons[2][8]; // +2B8
    int32_t
        linked; // +2F8: the screen opens a channel to the other console and runs the chosen icon
} LinkSlotScreen;

typedef struct {
    Screen base;
    union {
        uint8_t number; // +114: message from screens 0804BB48
        int32_t frames; // +114: images passed, screen 08049B5C
    };
} NoticeScreen;

// Channel opened by this screen (table 08049A7C, base in src/attacks/target_choice.c).
typedef struct {
    uint8_t unknown0[0x12C];
    int32_t others; // +12C: consecutive packages of a 0, 1 or 2 protocol
} WatchChannel;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, slot)                                                                 \
    ((type)(*(uintptr_t *)(object) + *(uintptr_t *)(*(uintptr_t *)(object) + (slot))))

#define KEYS ((const volatile Keys *)RAM_input)
#define KEY_B 2
#define KEY_RIGHT 16
#define KEY_LEFT 32
#define EFFECTS ((void *)(RAM_sound + 0x5c4))
#define GAME ((GameData *)RAM_game)
#define DISPLAY ((void *)RAM_display)
#define LAST_SLOT (*(int32_t *)RAM_last_slot) // last selected sheet
#define FONT DATA_font
#define BUTTON_FONT DATA_button_font
#define DRAW_SHADOW (ROM_draw_letter_shadow | 1)
#define DRAW_LARGE (ROM_draw_letter_outline | 1) // for BUTTON_FONT; exact difference not searched
#define TEXTS ((const Letter *const *)DATA_texts)
#define ITEMS ((const Item *)DATA_items)
#define EQUIPMENT ((const Equipment *)DATA_equipment)
#define SOUNDS ((const uint8_t(*)[12])DATA_sound)
#define SOUND_MOVE 39
#define SOUND_CHOOSE 40
#define FORMAT_NUMBER ((const Letter *)DATA_format_number_01f07c) // ‘%d', preceded by a space
#define FORMAT_AMOUNT ((const Letter *)DATA_format_amount)        // « %s (%d) »
#define DISPCNT (*(volatile uint16_t *)IO_DISPCNT)
#define BG0CNT (*(volatile uint16_t *)IO_BG0CNT)
#define SHOW_WINDOW 0x100 // Plan 0
#define SHOW_SLOTS 0x1040 // sprites, tiles in the wake

// Numbers in TEXTS.
enum {
    TEXT_SINGLE_PLAYER = 3,
    TEXT_MULTIPLAYER,
    TEXT_SELECT_GAME = 9,
    TEXT_NEW_GAME,
    TEXT_EMPTY_GAME = 13,
    TEXT_SELECT = 23,
    TEXT_CANCEL = 26,
    TEXT_USE = 77,
    TEXT_TRADING_POST = 79,
    TEXT_YOUR_TRADE,
    TEXT_FRIEND_TRADE,
    TEXT_ZENIE,
    TEXT_HOW_MANY,
    TEXT_PROPOSE_TRADE,
    TEXT_ACCEPT,
    TEXT_DECLINE,
    TEXT_SELECT_SAVED = 94,
    TEXT_DOJO,
};

// Images of buttons, then actions received by screens.
enum { IMAGE_A, IMAGE_B, IMAGE_UP, IMAGE_DOWN, IMAGE_LEFT, IMAGE_RIGHT, IMAGE_L, IMAGE_R };

enum { ACTION_A, ACTION_B, ACTION_UP, ACTION_DOWN, ACTION_LEFT, ACTION_RIGHT, ACTION_L, ACTION_R };
enum { MODE_TRADE, MODE_DOJO }; // SlotScreen.mode, before a connection
#define ITEM_STORY 1            // does not trade
enum { KIND_EQUIPMENT, KIND_ITEM, KIND_ZENIE };
#define LIST(member) ((Entries *)&(member))
enum { SIDE_STOCK, SIDE_OFFER, SIDE_NOTHING };
#define ROWS 6
#define AMOUNT_MAX 50000
enum { ACTIVITY_TRADE = 1, ACTIVITY_DOJO };

// 0 to 2: before exchange; 7: exchange finished.
enum { STAGE_CHOOSING = 3, STAGE_OFFER, STAGE_DECIDING, STAGE_ANSWER, STAGE_DONE };

enum { ANSWER_YES = 1, ANSWER_NO };
#define EXCHANGE (*(Exchange **)RAM_exchange) // message in progress
#define PEER_LEFT (*(int32_t *)RAM_peer_left) // the other console left this part of the menus
#define OFFER_RECEIVED (*(int32_t *)RAM_offer_received)
#define LINK (*(void **)RAM_session)                  // connection between consoles
#define LINK_LOST_ALERT ((void *)RAM_link_lost_alert) // lost link alert (040000), given at 0804019A
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define PLAY(sound)                                                                                \
    CALL(void (*)(void *, const void *, int, int), ROM_play_effect)(EFFECTS, SOUNDS[sound], 64, 0)
#define ADD(s, child) CALL(void (*)(void *, void *), ROM_menu_add)(s, child)
#define CHANGE_SCENE(s) CALL(Void1, ROM_change_scene)(s)
#define RUN_SCENE(s) CALL(Int1, ROM_run_modal_scene)(s)
#define END_SCENE(result) CALL(void (*)(int), ROM_end_scene)(result)
#define REFRESH_SCREEN(s) CALL(Void1, ROM_show_menu)(s)
#define TICK_SCREEN(s) CALL(Int1, ROM_tick_menu)(s)
#define DRAW_TEXT(c, text) CALL(void (*)(Canvas *, const Letter *), ROM_draw_text)(c, text)
#define PRINT(c, ...) CALL(void (*)(Canvas *, const Letter *, ...), ROM_draw_format)(c, __VA_ARGS__)
#define DRAW_FITTED(c, width, text)                                                                \
    CALL(void (*)(Canvas *, int, const Letter *), ROM_draw_fitted)(c, width, text)
#define TEXT_WIDTH(font, text) CALL(int (*)(uintptr_t, const Letter *), ROM_text_width)(font, text)
#define UNPACK(from, to) CALL(void (*)(const void *, void *), ROM_unpack_03d940)(from, to)
#define DRAW_PANEL(c, area, look)                                                                  \
    CALL(void (*)(Canvas *, const Rect *, uintptr_t), ROM_recolour_rect)(c, area, look)
#define DRAW_BAR(c, x, top, bottom)                                                                \
    CALL(void (*)(Canvas *, int, int, int), ROM_draw_upright)(c, x, top, bottom)
#define DRAW_BACKDROP(c) CALL(void (*)(Canvas *), ROM_draw_backdrop)(c)
#define CREATE_CANVAS(c, width, height)                                                            \
    CALL(Canvas *(*)(Canvas *, int, int), ROM_create_canvas)(c, width, height)
#define DESTROY_CANVAS(c) CALL(void (*)(Canvas *, int), ROM_destroy_canvas)(c, 0)
#define SHOW_CANVAS(c, to) CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles)(c, to)
#define DRAW_FRAME(s, c, title, children)                                                          \
    CALL(void (*)(void *, Canvas *, int, int), ROM_draw_menu_page)(s, c, title, children)
#define DRAW_CHILDREN(s, c) CALL(void (*)(void *, Canvas *), ROM_draw_menu_items)(s, c)
#define FILL_WORDS(to, value, bytes)                                                               \
    CALL(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_words)((uintptr_t)(to), value, bytes)
#define COPY_BYTES(to, from, bytes)                                                                \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define NUMBER_CELLS(cells, map, first)                                                            \
    CALL(void (*)(const Rect *, uintptr_t, int), ROM_number_map_cells)(cells, map, first)
#define MODULO_100(n) CALL(int (*)(int), ROM_divide_by_100)(n)
#define MODULO_1000(n) CALL(int (*)(int), ROM_divide_by_1000)(n)
#define CREATE_IMAGE                                                                               \
    CALL(Image *(*)(Image *, void *, int, int, int, int, int, int), ROM_create_key_button)
#define CREATE_LABEL                                                                               \
    CALL(void *(*)(void *, void *, int, int, const Letter *, int, int, uintptr_t), ROM_create_label)
#define CREATE_TAB                                                                                 \
    CALL(void *(*)(void *, void *, int, int, int, int, int, int, int, int, int, int),              \
         ROM_create_tab)
#define CREATE_CHOICE                                                                              \
    CALL(Choice *(*)(void *, void *, int, int, int, int, int, int, int, int, int, int),            \
         ROM_create_centred_label)
#define INIT_CHOICE                                                                                \
    CALL(Choice *(*)(void *, void *, int, int, int, int, int, int, int, int, int, int),            \
         ROM_create_menu_label)
#define CREATE_HAND(s) CALL(void *(*)(void *, void *), ROM_create_hand)(0, s)
#define CREATE_SLOT_SCREEN(s, title, empty)                                                        \
    CALL(SlotScreen *(*)(SlotScreen *, int, int, int), ROM_create_slot_screen)(s, title, empty, 1)
#define ENTER_SLOT_SCREEN(s) CALL(Void1, ROM_enter_slot_screen)(s)
#define LEAVE_SLOT_SCREEN(s) CALL(Void1, ROM_leave_slot_screen)(s)
#define ENTER_WAIT_SCREEN(s) CALL(Void1, ROM_open_notice)(s)
#define LEAVE_WAIT_SCREEN(s) CALL(Void1, ROM_close_notice)(s)
#define RESET_DISPLAY() CALL(Void1, ROM_display_reset)(DISPLAY)
#define RUN_DIALOGUE(script) CALL(void (*)(const void *, void *), ROM_run_dialogue)(script, 0)
#define LOAD_GAME(slot) CALL(void (*)(GameData *, int), ROM_load_slot)(GAME, slot)
#define INIT_GAME(g) CALL(void *(*)(GameData *), ROM_create_game)(g)
#define ADD_EQUIPMENT(id) CALL(void (*)(GameData *, int), ROM_add_item)(GAME, id)
#define REMOVE_EQUIPMENT(id) CALL(void (*)(GameData *, int), ROM_remove_item)(GAME, id)
#define CONSTRUCT CALL(void (*)(void *, void *, unsigned, uintptr_t), ROM_construct_array)

// Link: 080400D8, none; 08040096, cable; the other two, wireless according to texts 5 and 6.
#define LINK_NONE() CALL(void (*)(void), ROM_open_idle_session)()

#define LINK_CABLE() CALL(void (*)(void), ROM_open_cable_session)()
#define LINK_WIRELESS_2() CALL(void (*)(void), ROM_open_radio_parent_session)()
#define LINK_WIRELESS_3() CALL(void (*)(void), ROM_open_radio_child_session)()
#define LINK_LISTEN(to) CALL(Void1, ROM_set_link_alarm)(to)
#define LINK_QUIET() CALL(void (*)(void), ROM_clear_link_alarm)()
#define START_EXCHANGE(e) CALL(Void1, ROM_set_link_channel)(e)
#define CREATE_STAGE(stage) CALL(void *(*)(void *, int), ROM_create_channel)(0, stage)
#define CREATE_CHOOSING()                                                                          \
    CALL(void *(*)(void *), ROM_create_choosing_channel)(0) // STAGE_CHOOSING, table 08049814
#define CREATE_DOJO_STAGE()                                                                        \
    CALL(void *(*)(void *), ROM_create_peer_channel)(0) // Step 3 too, table 08049A7C
#define CREATE_DECIDING()                                                                          \
    CALL(void *(*)(void *), ROM_create_deciding_channel)(0) // STAGE_DECIDING, table 0804B050
#define INLINE static inline __attribute__((always_inline))
#define CHANGE_STATE(o, n) METHOD(SetNumber, o, 40)(o, n)
enum { KEY_START = 8, KEY_UP = 64, KEY_DOWN = 128 };
#define INPUT ((const Input *)RAM_input)
#define OTHER_LEFT (*(int32_t *)RAM_peer_left) // The other console left the screen
#define EFFECTS_B RAM_sound_effects            // 03003898 + 0x5C4
#define REG16(a) (*(volatile uint16_t *)(a))
#define SOUND(n) (DATA_sound + 12 * (n))
#define FILL(to, value, bytes)                                                                     \
    CALL(void (*)(void *, unsigned, unsigned), ROM_fill_words)((void *)(to), value, bytes)
#define PLAY_B(sound)                                                                              \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS_B, sound, 64, 0)
#define SELECT_PREVIOUS(slot) CALL(int (*)(Slot *), ROM_select_previous_member)(slot)
#define SELECT_NEXT(slot) CALL(int (*)(Slot *), ROM_select_next_member)(slot)
#define ANY_SLOT_USED(slots) CALL(int (*)(const Slot *), ROM_any_slot_used)(slots)
#define FINISH_SLOT_SCREEN(s) CALL(int (*)(LinkSlotScreen *), ROM_finish_slot_screen)(s)
#define LINK_MENU_TABLE TABLE_ActivityScreen

#define CREATE_LABEL_B(s, x, y, text, colour, align, font)                                         \
    CALL(void *(*)(void *, void *, int, int, const uint16_t *, int, int, uintptr_t),               \
         ROM_create_label)                                                                         \
    (0, s, x, y, text, colour, align, font)

#define ADD_ITEM(s, item) CALL(void (*)(Screen *, void *), ROM_menu_add)(s, item)
void draw_entry(const Entry *e, Canvas *c);
TradeScreen *create_trade_screen(TradeScreen *s);

ALWAYS void init_screen(Screen *s, uintptr_t methods) {
    s->methods = TABLE_Menu;
    s->count = 0;
    s->focus = 0;
    s->pushed = 0;
    s->drawn = 0;
    s->methods = methods;
}

// Buttons A and B and their texts, at the bottom of almost all these screens; makes the place of
// the button B.
ALWAYS int add_buttons(void *s, int y, const Letter *accept, const Letter *cancel, Image **a) {
    *a = CREATE_IMAGE(0, s, IMAGE_A, 12, y, ACTION_A, 1, 0);
    ADD(s, *a);
    ADD(s, CREATE_LABEL(0, s, 28, y + 12, accept, 5, 0, FONT));
    int x = TEXT_WIDTH(FONT, accept) + 30;
    ADD(s, CREATE_IMAGE(0, s, IMAGE_B, x, y, ACTION_B, 1, 0));
    ADD(s, CREATE_LABEL(0, s, x + 16, y + 12, cancel, 5, 0, FONT));
    return x;
}

// Prepares plan 0 for a window drawn in 06009640.
ALWAYS void show_window(const Rect *cells, unsigned bytes) {
    FILL_WORDS((MEM_VRAM + 0xf800), 0, 0x800);
    FILL_WORDS((MEM_VRAM + 0x9640), 0, bytes);
    NUMBER_CELLS(cells, (MEM_VRAM + 0xf800), 0x259);
    BG0CNT = 0x1f83;
    DISPCNT |= SHOW_WINDOW;
}

ALWAYS void draw_menu_picture(Screen *s, const Rect *panel) {
    Canvas c;
    CREATE_CANVAS(&c, 240, 160);
    UNPACK((const void *)DATA_ecran_titre, c.pixels);
    DRAW_PANEL(&c, panel, DATA_teintes_03);
    DRAW_CHILDREN(s, &c);
    SHOW_CANVAS(&c, (MEM_VRAM + 0x40));
    DESTROY_CANVAS(&c);
}

ALWAYS void open_activities(void) {
    Screen *s = ALLOCATE(sizeof *s);
    if (s)
        init_screen(s, TABLE_ActivityScreen);
    CHANGE_SCENE(s);
}

ALWAYS int connect(int activity) {
    ConnectScreen *s = ALLOCATE(sizeof *s);
    if (s) {
        init_screen(&s->screen, TABLE_Meeting);
        s->text = 0;
        s->unknown118 = 0;
        s->activity = activity;
    }
    return RUN_SCENE(s) == 2;
}

ALWAYS void open_link_slots(int mode) {
    SlotScreen *s = ALLOCATE(sizeof *s);
    if (s) {
        CREATE_SLOT_SCREEN(s, TEXT_SELECT_SAVED, TEXT_EMPTY_GAME);
        s->screen.methods = TABLE_LinkSlotScreen;
        s->mode = mode;
    }
    CHANGE_SCENE(s);
}

ALWAYS void set_list_style(Canvas *c) {
    c->colour = 2;
    c->shadow = 1;
    c->plot = DRAW_SHADOW;
    c->align = 0;
    c->line_height = 14;
    c->font = FONT;
}

// No more than six lines from `first`.
ALWAYS void draw_entries(const Entries *list, int first, Canvas *c, int x, int y) {
    for (int row = 0; row < ROWS && list->count > first + row; row++) {
        c->y = y + row * 14;
        c->x = x;
        draw_entry(&list->entries[first + row], c);
    }
}

ALWAYS uint32_t amount_limit(const AmountScreen *s) {
    return (uint32_t)s->entry.amount < AMOUNT_MAX ? (uint32_t)s->entry.amount : AMOUNT_MAX;
}

ALWAYS void init_exchange(Exchange *e, int stage) {
    e->methods = TABLE_Channel;
    e->stage = stage;
    e->sent = 0;
    e->length = 0;
    e->packet = 0;
    FILL_WORDS(e->in, -1, sizeof e->in);
    FILL_WORDS(e->arrived, 0, sizeof e->arrived);
    e->expected = 0xffff;
    PEER_LEFT = 0;
    OFFER_RECEIVED = 0;
}

// A piece of equipment always has its own line.
ALWAYS int find_in(const Entries *list, const Entry *e) {
    if (e->kind == KIND_EQUIPMENT)
        return -1;
    for (int i = 0; i < list->count; i++)
        if (list->entries[i].kind == e->kind && list->entries[i].id == e->id)
            return i;
    return -1;
}

ALWAYS int add_to(Entries *list, int max, const Entry *e, int amount) {
    if (!amount)
        return 0;
    int at = find_in(list, e);
    if (at >= 0) {
        list->entries[at].amount += amount;
        return 1;
    }
    if (list->count == max)
        return 0;
    Entry *line = &list->entries[list->count++];
    *line = *e;
    line->amount = amount;
    return 1;
}

ALWAYS void remove_from(Entries *list, int at, int amount) {
    Entry *line = &list->entries[at];
    line->amount -= amount;
    if (line->amount)
        return;
    int after = --list->count - at;
    if (after)
        COPY_BYTES(line, line + 1, after * sizeof *line);
}

// The rereading protects the value, as everywhere the part changes the zenies.
ALWAYS void set_zenie(int32_t value) {
    do
        GAME->zenie = value;
    while (GAME->zenie != value);
}

// Ask how much to move, unless there is only one; -1 if the player gives up.
ALWAYS int ask_amount(const Entry *e) {
    if (e->amount == 1)
        return 1;
    AmountScreen *s = ALLOCATE(sizeof *s);
    if (s) {
        init_screen(&s->screen, TABLE_AmountScreen);
        s->entry.amount = e->amount;
        s->entry.kind = e->kind;
        s->entry.id = e->id;
    }
    return RUN_SCENE(s);
}

// Send the proposal and wait for the other one.
ALWAYS int send_offer(TradeScreen *s) {
    SendOfferScreen *wait = ALLOCATE(sizeof *wait);
    if (wait) {
        init_screen(&wait->screen, TABLE_OfferWait);
        wait->text = 0;
        wait->trade = s;
    }
    return RUN_SCENE(wait) == 2;
}

ALWAYS int confirm_trade(TradeScreen *s) {
    ConfirmScreen *confirm = ALLOCATE(sizeof *confirm);
    if (confirm) {
        init_screen(&confirm->screen, TABLE_ConfirmScreen);
        confirm->trade = s;
    }
    return RUN_SCENE(confirm) == 2;
}

ALWAYS void update_confirm(SlotScreen *s) { s->confirm->enabled = s->slots[s->screen.focus].used; }

ALWAYS void init_fighter(Character *c) {
    CONSTRUCT(c->skills, c->unknown58, sizeof c->skills[0], (ROM_construct_attack_level | 1));
    CONSTRUCT(c->equipment, c->unknown76, sizeof c->equipment[0], (ROM_construct_equipment | 1));
}

ALWAYS void open_dojo_guest(void) {
    DojoGuestScreen *s = ALLOCATE(sizeof *s);
    if (s) {
        init_screen(&s->screen, TABLE_VersusScreen);
        s->unknown194 = 0;
        s->unknown584 = 0;
        INIT_GAME(&s->game);
        init_fighter(&s->fighters[0]);
        init_fighter(&s->fighters[1]);
    }
    CHANGE_SCENE(s);
}

// Read the selected sheet, then open the counter or dojo. At the dojo, one console settles the
// fight and the other waits.
ALWAYS int start_link_slot(SlotScreen *s) {
    if (!s->slots[s->screen.focus].used)
        return 0;
    METHOD(Void1, s, 36)(s);
    RESET_DISPLAY();
    LAST_SLOT = s->screen.focus;
    LOAD_GAME(s->screen.focus);
    if (s->mode == MODE_TRADE) {
        CHANGE_SCENE(create_trade_screen(0));
        return 0;
    }
    if (METHOD(Int1, LINK, 36)(LINK)) {
        DojoHostScreen *host = ALLOCATE(sizeof *host);
        if (host)
            init_screen(&host->screen, TABLE_Dojo);
        CHANGE_SCENE(host);
        return 1;
    }
    DojoWaitScreen *wait = ALLOCATE(sizeof *wait);
    if (wait) {
        init_screen(&wait->screen, TABLE_DojoWait);
        wait->text = 0;
        wait->unknown118 = 0;
    }
    if (RUN_SCENE(wait) == 2) {
        open_dojo_guest();
        return 1;
    }
    START_EXCHANGE(CREATE_DOJO_STAGE());
    return 0;
}

INLINE void destroy(void *object) {
    if (object)
        METHOD(SetNumber, object, 0)(object, 1);
}

static void choose_neighbour(LinkSlotScreen *s, int next) {
    PLAY_B(SOUND(39));
    Slot *slot = &s->slots[s->base.focus];
    if (!slot->used)
        return;
    if (!(next ? SELECT_NEXT(slot) : SELECT_PREVIOUS(slot)))
        return;
    s->shown = -1;
    s->base.drawn = 0;
}

static Screen *new_screen(unsigned bytes, uintptr_t methods) {
    Screen *s = ALLOCATE(bytes);
    if (!s)
        return 0;
    s->count = 0;
    s->focus = 0;
    s->pushed = 0;
    s->drawn = 0;
    s->methods = methods;
    return s;
}

// ---------------------------------------------------------------------------
// Choice of number of players (08049B00), then of activity to two (0804B5AC).

// 0801E4A0
void draw_players_screen(PlayersScreen *s) {
    draw_menu_picture(&s->screen, (const Rect *)DATA_in_draw_players_screen); // {80, 104, 160, 144}
}

// 0801E4E0
void open_players_screen(PlayersScreen *s) {
    ADD(s, CREATE_CHOICE(0, s, 0, 1, 1, -1, -1, TEXT_SINGLE_PLAYER, 120, 120, 0, 1));
    OptionalChoice *two = ALLOCATE(sizeof *two);
    if (two) {
        INIT_CHOICE(two, s, 1, 0, 0, -1, -1, TEXT_MULTIPLAYER, 120, 134, 1, 1);
        two->choice.widget.methods = TABLE_MultiplayerLabel;
        two->enabled = 1;
    }
    s->multiplayer = two;
    ADD(s, two);
    ADD(s, CREATE_HAND(s));
}

// 0801E578
int press_players_screen(PlayersScreen *s, void *child, int action) {
    (void)s, (void)child;
    switch (action) {
    case 0: {
        LINK_NONE();
        PLAY(SOUND_CHOOSE);
        SlotScreen *load = ALLOCATE(sizeof *load);
        if (load) {
            CREATE_SLOT_SCREEN(load, TEXT_SELECT_GAME, TEXT_NEW_GAME);
            load->screen.methods = TABLE_LoadScreen;
            load->mode = 0;
        }
        CHANGE_SCENE(load);
        return 1;
    }
    case 1:
        LINK_CABLE();
        break;
    case 2:
        LINK_WIRELESS_2();
        break;
    case 3:
        LINK_WIRELESS_3();
        break;
    default:
        return 0;
    }
    PLAY(SOUND_CHOOSE);
    open_activities();
    return 1;
}

// 0801E68A
int tick_players_screen(PlayersScreen *s) {
    (void)s;
    if (KEYS->pressed & KEY_B) {
        LINK_NONE();
        PLAY(SOUND_CHOOSE);
        TitleScreen *title = ALLOCATE(sizeof *title);
        if (title)
            init_screen(&title->screen, TABLE_PlayerCountMenu);
        CHANGE_SCENE(title);
    }
    return 0;
}

// 0801E6DA
void refresh_players_screen(PlayersScreen *s) {
    if (!s->multiplayer->enabled && s->screen.focus == 1) {
        s->screen.focus = 0;
        s->screen.drawn = 0;
    }
    REFRESH_SCREEN(s);
}

// 0801E6FC
void draw_optional_choice(OptionalChoice *o, Canvas *c) {
    const Choice *choice = &o->choice;
    c->align = 1;
    c->shadow = 1;
    c->plot = DRAW_LARGE;
    c->colour = choice->widget.screen->focus == choice->widget.index ? 6 : o->enabled ? 2 : 0x75;
    c->font = BUTTON_FONT;
    c->x = choice->x;
    c->y = choice->y;
    DRAW_TEXT(c, choice->text);
}

// 0801E774
void draw_activity_screen(Screen *s) {
    draw_menu_picture(s, (const Rect *)DATA_in_draw_activity_screen); // the same framework
}

// 0801E7B4
void open_activity_screen(Screen *s) {
    ADD(s, CREATE_CHOICE(0, s, 0, 1, 1, -1, -1, TEXT_DOJO, 120, 120, 0, 1));
    ADD(s, CREATE_CHOICE(0, s, 1, 0, 0, -1, -1, TEXT_TRADING_POST, 120, 134, 1, 1));
    ADD(s, CREATE_HAND(s));
    LINK_QUIET();
    START_EXCHANGE(CREATE_STAGE(0));
}

// 0801E84A
int press_activity_screen(Screen *s, void *child, int action) {
    (void)s, (void)child;
    if (action != 0 && action != 1)
        return 0;
    PLAY(SOUND_CHOOSE);
    if (connect(action ? ACTIVITY_TRADE : ACTIVITY_DOJO)) {
        LINK_LISTEN(LINK_LOST_ALERT);
        open_link_slots(action ? MODE_TRADE : MODE_DOJO);
        return 1;
    }
    START_EXCHANGE(CREATE_STAGE(0));
    return 0;
}

// 0801E970
int tick_activity_screen(Screen *s) {
    (void)s;
    if (KEYS->pressed & KEY_B) {
        PLAY(SOUND_CHOOSE);
        LINK_QUIET();
        PlayersScreen *players = ALLOCATE(sizeof *players);
        if (players)
            init_screen(&players->screen, TABLE_PlayersScreen);
        CHANGE_SCENE(players);
    }
    return 0;
}

// 0801E9C0
// 0877C5FC.
void open_dialogue_scene(void *scene) {
    (void)scene;
    LINK_QUIET();
    LINK_NONE();
    RESET_DISPLAY();
    RUN_DIALOGUE((const void *)DATA_scripts_1_tableau);
}

// ---------------------------------------------------------------------------
// Accept or refuse both proposals (0804B604).

// 0801EA0C
void open_confirm_screen(ConfirmScreen *s) {
    Image *a;
    add_buttons(s, 132, TEXTS[TEXT_SELECT], TEXTS[TEXT_CANCEL], &a);
    s->accept = CREATE_TAB(0, s, 0, -1, -1, -1, 1, TEXT_ACCEPT, 64, 120, 1, 0);
    ADD(s, s->accept);
    s->decline = CREATE_TAB(0, s, 1, -1, -1, 0, -1, TEXT_DECLINE, 130, 120, 0, 1);
    ADD(s, s->decline);
    ADD(s, CREATE_HAND(s));
    START_EXCHANGE(CREATE_DECIDING());
}

// 0801F810
void draw_entry(const Entry *e, Canvas *c) {
    switch (e->kind) {
    case KIND_EQUIPMENT:
        DRAW_FITTED(c, 84, TEXTS[EQUIPMENT[e->id].name]);
        break;
    case KIND_ITEM:
        if (e->amount == 1)
            DRAW_TEXT(c, TEXTS[ITEMS[e->id].short_name]);
        else
            PRINT(c, FORMAT_AMOUNT, TEXTS[ITEMS[e->id].short_name], e->amount);
        break;
    case KIND_ZENIE:
        PRINT(c, FORMAT_AMOUNT, TEXTS[TEXT_ZENIE], e->amount);
        break;
    }
}

// 0801EB40
void draw_offers(ConfirmScreen *s, Canvas *c) {
    DRAW_BAR(c, 117, 30, 110);
    set_list_style(c);
    c->x = 22;
    c->y = 40;
    DRAW_TEXT(c, TEXTS[TEXT_YOUR_TRADE]);
    draw_entries(LIST(s->trade->offer), 0, c, 22, 54);
    c->y = 40;
    c->x = 140;
    DRAW_TEXT(c, TEXTS[TEXT_FRIEND_TRADE]);
    draw_entries(LIST(s->trade->friend), 0, c, 140, 54);
}

// 0801EBFE
void draw_confirm_screen(ConfirmScreen *s) {
    Canvas c;
    CREATE_CANVAS(&c, 240, 160);
    DRAW_FRAME(s, &c, TEXT_TRADING_POST, 1);
    draw_offers(s, &c);
    SHOW_CANVAS(&c, (MEM_VRAM + 0x40));
    DESTROY_CANVAS(&c);
}

// 0801EC38
int press_confirm_screen(ConfirmScreen *s, void *child, int action) {
    (void)child;
    if (action == ACTION_B) {
        PLAY(SOUND_CHOOSE);
        END_SCENE(1);
        return 1;
    }
    if (action != ACTION_A)
        return 0;
    PLAY(SOUND_CHOOSE);
    int answer = s->screen.focus ? ANSWER_NO : ANSWER_YES;
    SendAnswerScreen *wait = ALLOCATE(sizeof *wait);
    if (wait) {
        init_screen(&wait->screen, TABLE_AnswerWait);
        wait->text = 0;
        wait->answer = answer;
    }
    int result = RUN_SCENE(wait);
    if (result > 1) {
        END_SCENE(result);
        return 1;
    }
    START_EXCHANGE(CREATE_DECIDING());
    return 0;
}

// 0801ECE0
int confirm_screen_frame(ConfirmScreen *s) {
    if (METHOD(Int1, EXCHANGE, 20)(EXCHANGE))
        return 1;
    return TICK_SCREEN(s);
}

// 0801ED02
int tick_confirm_screen(ConfirmScreen *s) {
    (void)s;
    return 0;
}

// 0801ED06
void receive_while_deciding(StageExchange *e, const uint8_t *data, int stage) {
    (void)data;
    if (stage == STAGE_CHOOSING || stage == STAGE_DONE)
        e->state = 1;
}

// ---------------------------------------------------------------------------
// Window "How many to trade?" (0804BC04). Finishes with the selected number, or -1.

// 0801ED34
void open_amount_screen(AmountScreen *s) {
    const Letter *select = TEXTS[TEXT_SELECT], *cancel = TEXTS[TEXT_CANCEL],
                 *title = TEXTS[TEXT_HOW_MANY];
    Image *a;
    add_buttons(s, 54, select, cancel, &a);
    ADD(s, CREATE_LABEL(0, s, 16, 28, title, 5, 0, FONT));
    s->less = CREATE_IMAGE(0, s, IMAGE_LEFT, 36, 36, ACTION_LEFT, 1, 0);
    ADD(s, s->less);
    s->more = CREATE_IMAGE(0, s, IMAGE_RIGHT, 86, 36, ACTION_RIGHT, 1, 0);
    ADD(s, s->more);
    show_window(&(Rect){7, 6, 24, 16}, 136 * 80);
    s->delay = 0;
    s->amount = 1;
    s->wait = 0;
    s->held = 0;
    s->step = 1;
}

// 0801EEAA
void close_amount_screen(AmountScreen *s) {
    DISPCNT &= ~SHOW_WINDOW;
    if (s)
        METHOD(void (*)(void *, int), s, 0)(s, 1);
}

// 0801EECA
void draw_amount_screen(AmountScreen *s) {
    Canvas c;
    CREATE_CANVAS(&c, 136, 80);
    DRAW_BACKDROP(&c);
    s->less->enabled = s->amount > 0;
    s->more->enabled = (uint32_t)s->amount < amount_limit(s);
    DRAW_CHILDREN(s, &c);
    c.align = 0;
    c.x = 16;
    c.y = 16;
    draw_entry(&s->entry, &c);
    c.align = 1;
    c.x = 68;
    c.y = 47;
    PRINT(&c, FORMAT_NUMBER, s->amount);
    SHOW_CANVAS(&c, (MEM_VRAM + 0x9640));
    DESTROY_CANVAS(&c);
}

// 0801EF5C
int press_amount_screen(AmountScreen *s, void *child, int action) {
    (void)child;
    if (action == ACTION_A) {
        END_SCENE(s->amount > 0 ? s->amount : -1);
        return 1;
    }
    if (action == ACTION_B) {
        END_SCENE(-1);
        return 1;
    }
    return 0;
}

// 0801EF8E
int amount_screen_frame(AmountScreen *s) {
    if (!(KEYS->held & KEY_LEFT) && !(KEYS->held & KEY_RIGHT)) {
        s->delay = 10;
        s->wait = 0;
        s->step = 1;
        s->held = 0;
        return TICK_SCREEN(s);
    }
    if (s->wait) {
        s->wait--;
        return TICK_SCREEN(s);
    }
    if (++s->held > 50) {
        int step = s->step;
        if (step == 1 && !MODULO_100(s->amount)) {
            s->step = 10;
            s->held = 0;
        } else if (step == 10 && !MODULO_1000(s->amount)) {
            s->step = 100;
            s->held = 0;
        }
    }
    if (KEYS->held & KEY_LEFT)
        s->amount = s->amount > s->step ? s->amount - s->step : 0;
    if (KEYS->held & KEY_RIGHT) {
        uint32_t next = s->amount + s->step, limit = amount_limit(s);
        s->amount = next < limit ? next : limit;
    }
    if (s->delay)
        s->delay--;
    s->wait = s->delay;
    s->screen.drawn = 0;
    return TICK_SCREEN(s);
}

// ---------------------------------------------------------------------------
// Sending the proposal (0804CAD4) and its message (0804C5E8).

// 0801F084
void open_send_offer(SendOfferScreen *s) {
    ENTER_WAIT_SCREEN(s);
    TradeScreen *trade = s->trade;
    OfferExchange *e = ALLOCATE(sizeof *e);
    if (e) {
        init_exchange(&e->base, STAGE_OFFER);
        e->base.methods = TABLE_OfferChannel;
        e->acknowledged = 0;
        OFFER_RECEIVED = 0;
        e->trade = trade;
    }
    START_EXCHANGE(e);
}

// 0801F0F6
void close_send_offer(SendOfferScreen *s) { LEAVE_WAIT_SCREEN(s); }

// 0801F0FE
int send_offer_frame(SendOfferScreen *s) {
    if (METHOD(Int1, EXCHANGE, 20)(EXCHANGE))
        return 2;
    return TICK_SCREEN(s);
}

// 0801F120
int write_offer(OfferExchange *e, uint8_t *to) {
    const Offer *offer = &e->trade->offer;
    to[0] = offer->count;
    to[1] = OFFER_RECEIVED;
    int at = 2;
    for (int i = 0; i < to[0]; i++) {
        const Entry *entry = &offer->entries[i];
        to[at++] = entry->amount;
        to[at++] = entry->amount >> 8;
        to[at++] = entry->kind;
        to[at++] = entry->id;
    }
    return at;
}

// 0801F184
void read_offer(OfferExchange *e, const uint8_t *data, int stage) {
    switch (stage) {
    case STAGE_OFFER: {
        int count = data[0];
        e->acknowledged = data[1] != 0;
        if (OFFER_RECEIVED)
            return;
        const uint8_t *from = data + 2;
        for (int i = 0; i < count; i++, from += 4) {
            Entries *friend = LIST(e->trade->friend);
            Entry *entry = &friend->entries[friend->count++];
            entry->amount = from[0] | from[1] << 8;
            entry->kind = from[2];
            entry->id = from[3];
        }
        OFFER_RECEIVED = 1;
        break;
    }
    case STAGE_DECIDING:
    case STAGE_ANSWER:
    case STAGE_DONE:
        e->acknowledged = 1;
        break;
    }
}

// 0801F22A
void begin_offer(OfferExchange *e) {
    while (e->trade->friend.count)
        e->trade->friend.count--;
}

// ---------------------------------------------------------------------------
// Sending the answer (0804C0F0) and its message (0804BC30).

// 0801F270
void open_send_answer(SendAnswerScreen *s) {
    ENTER_WAIT_SCREEN(s);
    int answer = s->answer;
    AnswerExchange *e = ALLOCATE(sizeof *e);
    if (e) {
        init_exchange(&e->base, STAGE_ANSWER);
        e->base.methods = TABLE_AnswerChannel;
        e->echo = 0;
        e->result = 0;
        e->peer = 0;
        e->mine = answer;
    }
    START_EXCHANGE(e);
}

// 0801F2DE
void close_send_answer(SendAnswerScreen *s) { LEAVE_WAIT_SCREEN(s); }

// 0801F2E6
int send_answer_frame(SendAnswerScreen *s) {
    uint8_t result = METHOD(Int1, EXCHANGE, 20)(EXCHANGE);
    if (result)
        return result == ANSWER_YES ? 2 : 3;
    return TICK_SCREEN(s);
}

// 0801F310
int write_answer(AnswerExchange *e, uint8_t *to) {
    to[0] = e->mine;
    to[1] = e->peer;
    return 2;
}

// 0801F320
void read_answer(AnswerExchange *e, const uint8_t *data, int stage) {
    switch (stage) {
    case STAGE_CHOOSING:
    case STAGE_OFFER:
        e->peer = ANSWER_NO;
        e->echo = e->mine;
        break;
    case STAGE_ANSWER:
        e->peer = data[0];
        e->echo = data[1];
        break;
    case STAGE_DONE:
        e->peer = ANSWER_YES;
        e->echo = e->mine;
        break;
    }
    if (e->peer && e->mine && e->mine == e->echo)
        e->result = e->mine == ANSWER_YES && e->peer == ANSWER_YES ? ANSWER_YES : ANSWER_NO;
}

// 0801F3A4
int stock_find(TradeScreen *s, const Entries *list, const Entry *e) {
    (void)s;
    return find_in(list, e);
}

// 0801F3DC
int stock_add(TradeScreen *s, Entries *list, const Entry *e, int amount) {
    (void)s;
    return add_to(list, STOCK_MAX, e, amount);
}

// 0801F44E
void fill_stock(TradeScreen *s) {
    Entries *stock = LIST(s->stock);
    Entry e;
    s->side = SIDE_NOTHING;
    for (int i = 0; i < GAME->equipment_count; i++) {
        e.kind = KIND_EQUIPMENT;
        e.id = GAME->equipment[i];
        stock_add(s, stock, &e, 1);
        s->side = SIDE_STOCK;
    }
    for (int i = 0; i < ITEM_COUNT; i++) {
        if (ITEMS[i].flags & ITEM_STORY)
            continue;
        e.kind = KIND_ITEM;
        e.id = i;
        stock_add(s, stock, &e, GAME->items[i]);
        if (GAME->items[i])
            s->side = SIDE_STOCK;
    }
    if (GAME->zenie) {
        e.kind = KIND_ZENIE;
        e.id = 0;
        stock_add(s, stock, &e, GAME->zenie);
        s->side = SIDE_STOCK;
    }
}

// ---------------------------------------------------------------------------
// Exchange counter (0804A60C).

// 0801F506.
TradeScreen *create_trade_screen(TradeScreen *s) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return s;
    init_screen(&s->screen, TABLE_TradeScreen);
    s->stock.count = 0;
    s->offer.count = 0;
    s->friend.count = 0;
    s->scroll = 0;
    s->cursor = 0;
    s->offer_cursor = 0;
    fill_stock(s);
    return s;
}

// 0801F556
void complete_trade(TradeScreen *s) {
    for (int i = 0; i < s->offer.count; i++) {
        const Entry *e = &s->offer.entries[i];
        switch (e->kind) {
        case KIND_EQUIPMENT:
            REMOVE_EQUIPMENT(e->id);
            break;
        case KIND_ITEM:
            GAME->items[e->id] -= e->amount;
            break;
        case KIND_ZENIE:
            set_zenie(GAME->zenie - e->amount);
            break;
        }
    }
    for (int i = 0; i < s->friend.count; i++) {
        const Entry *e = &s->friend.entries[i];
        switch (e->kind) {
        case KIND_EQUIPMENT:
            ADD_EQUIPMENT(e->id);
            break;
        case KIND_ITEM: {
            int total = GAME->items[e->id] + e->amount;
            GAME->items[e->id] = total < 256 ? total : 255;
            break;
        }
        case KIND_ZENIE:
            set_zenie(GAME->zenie + e->amount);
            break;
        }
    }
}

// 0801F61E
void open_trade_screen(TradeScreen *s) {
    const Letter *select = TEXTS[TEXT_SELECT], *cancel = TEXTS[TEXT_CANCEL];
    Image *a;
    int x = add_buttons(s, 132, select, cancel, &a);
    const Letter *propose = TEXTS[TEXT_PROPOSE_TRADE];
    x += TEXT_WIDTH(FONT, cancel) + 20;
    ADD(s, CREATE_IMAGE(0, s, IMAGE_R, x, 132, ACTION_R, 1, 0));
    ADD(s, CREATE_LABEL(0, s, x + 26, 144, propose, 5, 0, FONT));
    s->up = CREATE_IMAGE(0, s, IMAGE_UP, 110, 40, ACTION_UP, 1, 0);
    s->down = CREATE_IMAGE(0, s, IMAGE_DOWN, 110, 112, ACTION_DOWN, 1, 0);
    ADD(s, s->up);
    ADD(s, s->down);
    if (s->side != SIDE_NOTHING) {
        ADD(s, CREATE_HAND(s));
    } else {
        a->enabled = 0;
        METHOD(Void1, s, 36)(s);
    }
    START_EXCHANGE(CREATE_CHOOSING());
}

// 0801F7D8
int trade_cursor(const TradeScreen *s, Point *at) {
    if (s->side == SIDE_STOCK) {
        at->y = s->cursor * 14 + 46;
        at->x = 18;
    } else if (s->side == SIDE_OFFER) {
        at->y = s->offer_cursor * 14 + 60;
        at->x = 136;
    }
    return 1;
}

// 0801F882
void draw_trade_lists(TradeScreen *s, Canvas *c) {
    s->up->visible = 1;
    s->down->visible = 1;
    if (s->side == SIDE_STOCK) {
        s->up->enabled = s->scroll + s->cursor != 0;
        s->down->enabled = s->stock.count - 1 > s->scroll + s->cursor;
    } else if (s->side == SIDE_OFFER) {
        s->up->enabled = s->offer_cursor != 0;
        s->down->enabled = s->offer.count - 1 > s->offer_cursor;
    } else {
        s->up->enabled = 0;
        s->down->enabled = 0;
    }
    DRAW_BAR(c, 117, 55, 112);
    set_list_style(c);
    draw_entries(LIST(s->stock), s->scroll, c, 22, 49);
    c->y = 49;
    c->x = 140;
    DRAW_TEXT(c, TEXTS[TEXT_YOUR_TRADE]);
    draw_entries(LIST(s->offer), 0, c, 140, 63);
}

// 0801F99E
void draw_trade_screen(TradeScreen *s) {
    Canvas c;
    CREATE_CANVAS(&c, 240, 160);
    DRAW_FRAME(s, &c, TEXT_TRADING_POST, 1);
    draw_trade_lists(s, &c);
    SHOW_CANVAS(&c, (MEM_VRAM + 0x40));
    DESTROY_CANVAS(&c);
}

// 0801F9D8
int offer_remove(TradeScreen *s, Entries *list, int at, int amount) {
    (void)s;
    remove_from(list, at, amount);
    return 1;
}

// 0801FA00
void move_to_stock(TradeScreen *s, Entries *stock, Entries *offer, int at, int amount) {
    if (stock_add(s, stock, &offer->entries[at], amount))
        remove_from(offer, at, amount);
}

// 0801FA3C
__attribute__((noipa)) int press_offer(TradeScreen *s, void *child, int action) {
    (void)child;
    switch (action) {
    case ACTION_A: {
        int amount = ask_amount(&s->offer.entries[s->offer_cursor]);
        if (amount <= 0)
            break;
        PLAY(SOUND_CHOOSE);
        move_to_stock(s, LIST(s->stock), LIST(s->offer), s->offer_cursor, amount);
        if (s->offer.count > s->offer_cursor)
            break;
        if (s->offer_cursor)
            s->offer_cursor--;
        else
            s->side = SIDE_STOCK;
        break;
    }
    case ACTION_UP:
        if (s->offer_cursor) {
            PLAY(SOUND_MOVE);
            s->offer_cursor--;
        }
        s->screen.drawn = 0;
        break;
    case ACTION_DOWN:
        if (s->offer.count - 1 > s->offer_cursor) {
            PLAY(SOUND_MOVE);
            s->offer_cursor++;
        }
        s->screen.drawn = 0;
        break;
    }
    return 0;
}

// 0801FB70
int stock_remove(TradeScreen *s, Entries *list, int at, int amount) {
    (void)s;
    remove_from(list, at, amount);
    return 1;
}

// 0801FB98
int offer_find(TradeScreen *s, const Entries *list, const Entry *e) {
    (void)s;
    return find_in(list, e);
}

// 0801FBD0
int offer_add(TradeScreen *s, Entries *list, const Entry *e, int amount) {
    (void)s;
    return add_to(list, OFFER_MAX, e, amount);
}

// 0801FC3E
void move_to_offer(TradeScreen *s, Entries *offer, Entries *stock, int at, int amount) {
    if (offer_add(s, offer, &stock->entries[at], amount))
        remove_from(stock, at, amount);
}

// 0801FC7A
__attribute__((noipa)) int press_stock(TradeScreen *s, void *child, int action) {
    (void)child;
    switch (action) {
    case ACTION_A: {
        int amount = ask_amount(&s->stock.entries[s->scroll + s->cursor]);
        if (amount > 0) {
            move_to_offer(s, LIST(s->offer), LIST(s->stock), s->scroll + s->cursor, amount);
            if (s->stock.count <= s->scroll + s->cursor) {
                if (s->cursor)
                    s->cursor--;
                else if (s->scroll)
                    s->scroll--;
                else
                    s->side = SIDE_OFFER;
            }
        }
        s->screen.drawn = 0;
        break;
    }
    case ACTION_UP:
        if (s->cursor)
            s->cursor--;
        else
            s->scroll--;
        s->screen.drawn = 0;
        break;
    case ACTION_DOWN:
        if (s->cursor < ROWS - 1)
            s->cursor++;
        else
            s->scroll++;
        s->screen.drawn = 0;
        break;
    }
    return 0;
}

// 0801FD60
int press_trade_screen(TradeScreen *s, void *child, int action) {
    (void)child;
    if (action == ACTION_R) {
        if (send_offer(s) && confirm_trade(s)) {
            complete_trade(s);
            START_EXCHANGE(CREATE_STAGE(STAGE_DONE));
            CompleteScreen *complete = ALLOCATE(sizeof *complete);
            if (complete) {
                init_screen(&complete->screen, TABLE_TradeDone);
                complete->time = 0;
            }
            RUN_SCENE(complete);
            open_activities();
            return 1;
        }
        START_EXCHANGE(CREATE_CHOOSING());
    } else if (action == ACTION_B) {
        open_link_slots(MODE_TRADE);
        return 1;
    }
    if (s->side == SIDE_STOCK)
        return press_stock(s, 0, action);
    if (s->side == SIDE_OFFER)
        return press_offer(s, 0, action);
    return 0;
}

// 0801FE92
int tick_trade_screen(TradeScreen *s) {
    if (s->side == SIDE_STOCK) {
        if (s->offer.count > 0 && KEYS->pressed & KEY_RIGHT) {
            PLAY(SOUND_MOVE);
            s->side = SIDE_OFFER;
            s->screen.drawn = 0;
        }
    } else if (s->side == SIDE_OFFER) {
        if (s->stock.count > 0 && KEYS->pressed & KEY_LEFT) {
            PLAY(SOUND_MOVE);
            s->side = SIDE_STOCK;
            s->screen.drawn = 0;
        }
    }
    return 0;
}

// 0801FF02
int trade_screen_frame(TradeScreen *s) {
    if (!PEER_LEFT)
        return TICK_SCREEN(s);
    PEER_LEFT = 0;
    open_activities();
    return 0;
}

// 0801FF6C
void receive_while_choosing(StageExchange *e, const uint8_t *data, int stage) {
    (void)data;
    if (stage == 0 || stage == 1 || stage == 2) {
        if (++e->state > 20)
            PEER_LEFT = 1;
    } else {
        e->state = 0;
    }
}

// ---------------------------------------------------------------------------
// Choice of part before the exchange or dojo (08049B2C).

// 0801FF98
void open_link_slot_screen(SlotScreen *s) {
    ENTER_SLOT_SCREEN(s);
    DISPCNT |= SHOW_SLOTS;
    if (s->mode != MODE_TRADE)
        START_EXCHANGE(CREATE_DOJO_STAGE());
    update_confirm(s);
}

// 0801FFE0
void close_link_slot_screen(SlotScreen *s) {
    LEAVE_SLOT_SCREEN(s);
    DISPCNT &= ~SHOW_SLOTS;
}

// 0801FFF6
int press_link_slot_screen(SlotScreen *s, void *child, int action) {
    (void)child;
    switch (action) {
    case ACTION_A:
        PLAY(SOUND_CHOOSE);
        return start_link_slot(s);
    case ACTION_B:
        PLAY(SOUND_CHOOSE);
        open_activities();
        return 1;
    case ACTION_UP:
        if (s->screen.focus) {
            PLAY(SOUND_MOVE);
            s->screen.focus--;
            update_confirm(s);
        }
        break;
    case ACTION_DOWN:
        if (s->screen.focus < SLOT_COUNT - 1) {
            PLAY(SOUND_MOVE);
            s->screen.focus++;
            update_confirm(s);
        }
        break;
    default:
        return 0;
    }
    s->shown = -1;
    s->screen.drawn = 0;
    return 0;
}

// 080201FE
int tick_link_slot_screen(LinkSlotScreen *s) {
    if (INPUT->pressed & KEY_LEFT)
        choose_neighbour(s, 0);
    if (INPUT->pressed & KEY_RIGHT)
        choose_neighbour(s, 1);
    return 0;
}

// 080202C8
void animate_link_slot_icon(LinkSlotScreen *s) {
    if (!s->linked)
        return;
    int choice = s->base.focus;
    const Slot *slot = &s->slots[choice];
    if (!slot->used)
        return;
    for (int i = 0; i < slot->count; i++) {
        if (slot->members[i].member != slot->active)
            continue;
        Object *icon = s->icons[choice - s->first][i];
        CHANGE_STATE(icon, 1);
        return;
    }
}

// 08020332
// menu 0804B5AC.
int finish_link_slot_frame(LinkSlotScreen *s) {
    if (OTHER_LEFT) {
        OTHER_LEFT = 0;
        CHANGE_SCENE(new_screen(sizeof(Screen), LINK_MENU_TABLE));
        return 0;
    }
    if (ANY_SLOT_USED(s->slots))
        return FINISH_SLOT_SCREEN(s);
    FINISH_SLOT_SCREEN(s);
    NoticeScreen *notice = (NoticeScreen *)new_screen(sizeof *notice, TABLE_Notice);
    if (notice)
        notice->number = 2;
    RUN_SCENE(notice);
    CHANGE_SCENE(new_screen(sizeof(Screen), LINK_MENU_TABLE));
    return 0;
}

// 080203DE
void watch_other_console(WatchChannel *c, const void *data, int protocol) {
    (void)data;
    if (protocol != 0 && protocol != 1 && protocol != 2) {
        c->others = 0;
        return;
    }
    if (++c->others > 20)
        OTHER_LEFT = 1;
}

// 08020406
void enter_trade_done(NoticeScreen *s) {
    const uint16_t *first = TEXTS[88], *second = TEXTS[89];
    ADD_ITEM(&s->base, CREATE_LABEL_B(s, 60, 20, first, 5, 1, FONT));
    ADD_ITEM(&s->base, CREATE_LABEL_B(s, 60, 34, second, 5, 1, FONT));
    FILL((MEM_VRAM + 0xf800), 0, 0x800);
    FILL((MEM_VRAM + 0x9640), 0, 0x1C00);
    Rect cells = {7, 8, 23, 15};
    NUMBER_CELLS(&cells, (MEM_VRAM + 0xf800), 0x259);
    REG16(IO_BG0CNT) = 0x1F83;
    REG16(IO_DISPCNT) |= 0x100;
    METHOD(Void1, s, 36)(s);
}

// 080204B0
void leave_trade_done(NoticeScreen *s) {
    REG16(IO_DISPCNT) &= ~0x100;
    destroy(s);
}

// 080204D0
void draw_trade_done(NoticeScreen *s) {
    uint32_t canvas[13];
    CALL(void (*)(void *, int, int), ROM_create_canvas)(canvas, 128, 56);
    CALL(Void1, ROM_draw_backdrop)(canvas);
    CALL(void (*)(void *, void *), ROM_draw_menu_items)(s, canvas);
    CALL(void (*)(void *, uintptr_t), ROM_canvas_to_tiles)(canvas, (MEM_VRAM + 0x9640));
    CALL(SetNumber, ROM_destroy_canvas)(canvas, 0);
}

// 08020504
int tick_trade_done(NoticeScreen *s) {
    if (!s->frames)
        CALL(void (*)(void *, int), ROM_write_slot)(GAME, LAST_SLOT);
    return ++s->frames > 60;
}
