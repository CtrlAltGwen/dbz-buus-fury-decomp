// Dojo: choice of fighter and adjustments.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;

typedef void (*Void1)(void *);
typedef void (*Void2)(void *, int);
typedef int (*Int1)(void *);
typedef int (*Int2)(void *, int);
typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;
typedef uint16_t Letter; // 16 bit text

typedef struct {
    uint8_t align, line_height;  // +0: 1 centered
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
    int32_t count;      // +4
    void *children[64]; // +8
    void *pushed;       // +0x108
    int32_t focus;      // +0x10c: selected element number
    int32_t drawn;      // +0x110: 0 for re-designing
} Screen;

typedef struct {
    uintptr_t methods;
    Screen *screen;
    int32_t enabled; // +8
} KeyButton;

typedef struct {
    uint8_t unknown0[0x38];
    int32_t lit; // +0x38
} Tab;

typedef struct {
    Screen screen;
    Tab *tabs[10]; // +0x114
} DojoScreen;

// Open screens here, written in other slices.
typedef struct {
    Screen screen;
    uint8_t unknown114[0x1e4];
    int32_t unknown2f8;
} SlotScreen;

typedef struct {
    Screen screen;
    uint8_t unknown114, pad115[3];
    int32_t unknown118;
} WaitScreen;

// The reduced plug, as it passes from one console to the other.
typedef struct Fighter {
    uint8_t level, attack_count, selected;
    uint8_t attacks[6], levels[6]; // +3, +9
    uint8_t form;                  // +15
    int16_t max_hp, max_ep;        // +16
    uint8_t base[4];               // +20
    int16_t equipment[4];          // +24
} Fighter;

struct Fighter;

typedef struct {
    Screen screen;
    uint8_t unknown114, pad115[3];
    int32_t rank; // +0x118: balanced mode
    int32_t unknown11c;
    struct Fighter *own, *other; // +0x120: otherwise, sheet sent and place of sheet received
    int32_t balanced;            // +0x128
    uint32_t unknown12c;
} ExchangeScreen;

typedef struct {
    uintptr_t methods;
    uint32_t unknown4[2];
} FightScene;
typedef struct {
    uintptr_t methods;
    uint16_t colours[512];
    int32_t time, length;
} PaletteFade;
typedef struct {
    uint8_t level, copy;
} AttackLevel; // the level is written twice

typedef struct {
    uint8_t flags; // bit 0 present, bit 1 available at the backup point
    uint8_t unknown1[7];
    int32_t countdown;              // +8
    uint8_t attack_count;           // +0C
    uint8_t attacks[6];             // +0D
    uint8_t dirty, form, selected;  // +13
    int16_t hp, max_hp, ep, max_ep; // +16
    uint16_t reserve, reserve2;     // +1E
    uint8_t unknown22[2];
    uint32_t experience;   // +24
    uint8_t base[4];       // +28: STR, POW, END, SPD
    uint16_t points;       // +2C
    AttackLevel levels[6]; // +2E
    uint8_t unknown3A[2];
    int32_t equipment[4]; // +3C
    uint8_t unknown4C[0x1c];
} Member;

typedef struct {
    uint8_t active, unknown1;
    uint8_t items[83]; // +2: quantity of each object
    uint8_t unknown85[0x8f];
    int32_t equipment_count; // +0xe4
    uint32_t equipment[250]; // +0xe8: 28 bit number, 4 bit carrier + 1
    uint8_t unknown4d0[0x24];
    int32_t zenie;   // +0x4f4
    Member party[9]; // +0x4f8
    uint8_t unknown8a0[8];
} GameData;

typedef struct {
    uint8_t flags;
    uint8_t unknown1[13];
    uint16_t sheet;
    uint8_t unknown16[8];
} Form;

// Fighting balanced mode: 32 lines, close to each other.
typedef struct {
    uint16_t sheet, pad2;
    int32_t hp, ep, base[4];
} BalancedFighter;

// Start sheet of a character, read by init_member (0801339C).
typedef struct {
    uint8_t level, pad1;
    uint16_t hp, ep;            // +2
    uint8_t base[4];            // +6
    uint8_t form, attack_count; // +0A
    uint8_t attacks[8];         // +0C; only two are written here
    int32_t sheet;              // +14: added for the Dojo
} Template;

typedef struct {
    uint8_t balanced; // 1: Balanced fighters; 0: Backup characters
    int32_t rounds;   // +4: the fight stops when a player exceeds rounds / 2 wins
    int32_t unknown8;
} DojoOptions;

typedef struct {
    const void *sheet;
    uint32_t unknown4;
    int32_t rank;
} Choice;

typedef struct {
    uintptr_t methods;
    int32_t order;             // +4
    uint8_t flags, pad9[3];    // +8
    uint16_t tile, tile_bytes; // +12
} Drawn;

typedef struct {
    int32_t count;
} Animation; // number of images
typedef struct {
    uint8_t unknown0[8];
    uint8_t width, height;
} Sheet; // +8: ground right-of-way

struct Actor {
    Drawn drawn;
    uint8_t direction, frame; // +10: 0 low, 1 high, 2 left, 3 right
    uint16_t timer;           // +12
    void *state;              // +14
    uint8_t unknown18[0x38];
    const Animation *animation; // +50
    uint32_t unknown54;
    const Sheet *sheet; // +58
    uint8_t unknown5c[0x10];
    Point screen; // +6C
    uint8_t unknown74[0x104];
    Point shadow; // +178: shadow offset, in pixels
    uint8_t unknown180[0x0c];
    uint8_t context[0x14]; // +18C: context of its commands; +4: actor
    Point place;           // +1A0: 1/256 pixel
};

typedef struct {
    Screen screen;
    KeyButton *left, *right; // +0x114
    int32_t cursor;          // +0x11c
    int32_t other_choice;    // +0x120
    uint32_t unknown124;
    int32_t unknown128;      // +0x128: set to 0
    Actor *shown[5];         // +0x12c: the current choice is in the middle
    uint8_t change;          // +0x140
    uint8_t items[83];       // +0x141: won during the fight
    int32_t equipment_count; // +0x194
    uint32_t equipment[250]; // +0x198
    int32_t zenie;           // +0x580
    int32_t choice_count;    // +0x584
    Choice choices[9];       // +0x588
    GameData saved;          // +0x5f4: part set aside during the fight
    Member members[2];       // +0xe9c
} VersusMenu;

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

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, slot)                                                                 \
    ((type)(*(uintptr_t *)(object) + *(uintptr_t *)(*(uintptr_t *)(object) + (slot))))

// Writes a protected value until the rereading confirms it.
#define STORE(field, value)                                                                        \
    do {                                                                                           \
        volatile __typeof__(field) *place_ = &(field);                                             \
        __typeof__(field) value_ = (value);                                                        \
        do                                                                                         \
            *place_ = value_;                                                                      \
        while (*place_ != value_);                                                                 \
    } while (0)

#define DISPCNT (*(volatile uint16_t *)IO_DISPCNT)
#define BG0CNT (*(volatile uint16_t *)IO_BG0CNT)
#define BG1CNT (*(volatile uint16_t *)IO_BG1CNT)
#define ACTORS ((void *)RAM_actors)
#define IDLE ((void *)RAM_idle_001b0c)
#define EFFECTS ((void *)(RAM_sound + 0x5c4))
#define SOUNDS ((const uint8_t(*)[12])DATA_sound)
enum { SOUND_MOVE = 39, SOUND_CHOOSE = 40, SOUND_PUFF = 63 };

// Connection between consoles: method +28 bytes of a package, +36 true on the left side.
#define SESSION (*(void **)RAM_session)

// Put to 1 by one channel when the other console is no longer on the same screen.
#define PEER_LEFT (*(int32_t *)RAM_peer_left)

#define PEER_CHOICE                                                                                \
    (*(const int32_t *)RAM_peer_choice) // Rank chosen by the other player, balanced mode

// Fight settings screen. Tabs are stored at their number: 0 and 1 mode, 2, 4 and 6 sleeves, 9
// start.
enum { DOJO_BALANCED, DOJO_IN_GAME, DOJO_ONE, DOJO_THREE = 4, DOJO_FIVE = 6, DOJO_START = 9 };

#define DOJO_METHODS TABLE_Dojo
#define VERSUS_METHODS TABLE_VersusScreen
#define SLOT_METHODS TABLE_LinkSlotScreen
#define WAIT_METHODS TABLE_DojoWait
#define EXCHANGE_METHODS TABLE_Exchange
#define ROLE_METHODS                                                                               \
    TABLE_ActivityScreen // 0x114 bytes screen opened when the other player leaves settings
#define FADE_METHODS TABLE_FadeToBlack
#define FIGHT_METHODS TABLE_VersusScene

// Numbers in TEXTS.
#define TEXTS ((const Letter *const *)DATA_texts)

#define FONT DATA_font

enum {
    TEXT_NO_SAVE = 13,
    TEXT_SELECT = 23,
    TEXT_CANCEL = 26,
    TEXT_SAVED_GAME = 94,
    TEXT_DOJO,
    TEXT_START,
    TEXT_BALANCED,
    TEXT_IN_GAME,
    TEXT_CHARACTER_MODE,
    TEXT_ROUNDS,
    TEXT_ONE,
    TEXT_THREE,
    TEXT_FIVE,
    TEXT_BATTLE,
    TEXT_CHOOSE,
    TEXT_FIGHTERS = 116,
    TEXT_MEMBERS = 158,
};

enum { KEY_IMAGE_A, KEY_IMAGE_B, KEY_IMAGE_LEFT = 4, KEY_IMAGE_RIGHT };
enum { ACTION_A, ACTION_B, ACTION_LEFT = 4, ACTION_RIGHT };
#define GAME ((GameData *)RAM_game)
#define SAVE_SLOT (*(const int32_t *)RAM_last_slot)
#define FORMS ((const Form *)DATA_forms)
enum { FORM_USES_RESERVE = 1, FORM_USES_RESERVE2 = 2 };
#define BALANCED ((const BalancedFighter *)DATA_balanced)
#define BALANCED_COUNT 32
#define OWN_FIGHTER RAM_own_fighter // Fighter, or Template in Balanced Mode
#define OTHER_FIGHTER RAM_other_fighter
#define DOJO ((DojoOptions *)RAM_versus_options)
enum { STILL, REBUILD, NEXT, PREVIOUS };   // what to do in the next picture drawn
#define PORTRAIT_TILES (MEM_VRAM + 0x9640) // 0x259 and following tiles: frame of choice

// Protocols, according to the manufacturer of each channel (080503A4, 08050620...).
enum { PROTOCOL_SAVES = 3, PROTOCOL_DOJO };

#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define FILL_WORDS(to, value, bytes)                                                               \
    CALL(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_words)((uintptr_t)(to), value, bytes)
#define COPY_BYTES(to, from, bytes)                                                                \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)((uintptr_t)(to), from, bytes)
#define COPY_HALVES(to, from, bytes)                                                               \
    CALL(void (*)(uintptr_t, uintptr_t, unsigned), ROM_copy_halves)(to, from, bytes)
#define CLEAR_BYTES(to, bytes) CALL(void (*)(void *, unsigned), ROM_clear_bytes)(to, bytes)

#define CONSTRUCT_ARRAY(first, end, stride, init)                                                  \
    CALL(void (*)(void *, void *, unsigned, uintptr_t), ROM_construct_array)                       \
    (first, end, stride, (init) | 1)

#define PLAY(sound)                                                                                \
    CALL(void (*)(void *, const void *, int, int), ROM_play_effect)(EFFECTS, SOUNDS[sound], 64, 0)
#define CHANGE_SCENE(s) CALL(Void1, ROM_change_scene)(s)
#define RUN_SCENE(s) CALL(Int1, ROM_run_modal_scene)(s)
#define ADD(s, child) CALL(void (*)(void *, void *), ROM_menu_add)(s, child)
#define SHOW_MENU(s) CALL(Void1, ROM_show_menu)(s)
#define TICK_MENU(s) CALL(Int1, ROM_tick_menu)(s)
#define CREATE_LABEL                                                                               \
    CALL(void *(*)(void *, void *, int, int, const Letter *, int, int, uintptr_t), ROM_create_label)
#define CREATE_KEY_BUTTON                                                                          \
    CALL(KeyButton *(*)(void *, void *, int, int, int, int, int, int), ROM_create_key_button)
#define CREATE_TAB                                                                                 \
    CALL(Tab *(*)(void *, void *, int, int, int, int, int, int, int, int, int, int), ROM_create_tab)
#define CREATE_HAND(s) CALL(void *(*)(void *, void *), ROM_create_hand)(0, s)
#define CREATE_SLOT_SCREEN CALL(void (*)(SlotScreen *, int, int, int), ROM_create_slot_screen)
#define TEXT_WIDTH(text) CALL(int (*)(uintptr_t, const Letter *), ROM_text_width)(FONT, text)
#define CREATE_CANVAS(c, width, height)                                                            \
    CALL(void (*)(Canvas *, int, int), ROM_create_canvas)(c, width, height)
#define DESTROY_CANVAS(c) CALL(void (*)(Canvas *, int), ROM_destroy_canvas)(c, 0)
#define SHOW_CANVAS(c, to) CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles)(c, to)
#define DRAW_PAGE(s, c, title, children)                                                           \
    CALL(void (*)(void *, Canvas *, int, int), ROM_draw_menu_page)(s, c, title, children)
#define PRINT(c, format, text)                                                                     \
    CALL(void (*)(Canvas *, const Letter *, const Letter *), ROM_draw_format)(c, format, text)
#define FILL_RECT(c, area, colour)                                                                 \
    CALL(void (*)(Canvas *, const Rect *, int), ROM_fill_rect)(c, area, colour)
#define DRAW_FRAME(c, area) CALL(void (*)(Canvas *, const Rect *), ROM_draw_frame)(c, area)
#define NUMBER_CELLS(area, map, first)                                                             \
    CALL(void (*)(const Rect *, uintptr_t, unsigned), ROM_number_map_cells)(area, map, first)
#define INIT_FADE(f) CALL(Void1, ROM_init_palette_fade)(f)
#define APPEND_ACTOR(a) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, a)
#define REMOVE_ACTOR(a) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, a)
#define CLEAR_ACTORS() CALL(Void1, ROM_clear_actors)(ACTORS)
#define DRAW_ACTORS() CALL(Void1, ROM_draw_actors)(ACTORS)
#define SHOW_ACTORS() CALL(Void1, ROM_show_actors)(ACTORS)
#define TICK_ACTORS() CALL(Void1, ROM_tick_actors)(ACTORS)
#define CREATE_ACTOR(sheet)                                                                        \
    CALL(Actor *(*)(void *, const void *, void *), ROM_create_actor)(0, sheet, IDLE)
#define FIND_SHEET(n) CALL(const void *(*)(int), ROM_actor_sheet)(n)
#define FORM_SHEET(f) CALL(const void *(*)(const Form *), ROM_form_sheet)(f)
#define LOAD_FORM(f) CALL(void (*)(const Form *), ROM_load_form)(f)
#define MEMBER_LEVEL(m) CALL(int (*)(const Member *), ROM_member_level)(m)
#define LEVEL_EXPERIENCE(level) CALL(uint32_t (*)(int), ROM_level_experience)(level)
#define NEW_GAME() CALL(void (*)(GameData *), ROM_new_game)(GAME)
#define CREATE_GAME(g) CALL(void (*)(GameData *), ROM_create_game)(g)
#define START_CLOCK() CALL(void (*)(GameData *), ROM_start_clock)(GAME)
#define ADD_EQUIPMENT(id) CALL(void (*)(GameData *, uint32_t), ROM_add_item)(GAME, id)
#define WRITE_SLOT(slot) CALL(void (*)(GameData *, int), ROM_write_slot_again)(GAME, slot)

// 03000FF0: +0 channel in progress, +4 object charged with exchanges. Each is stopped by its
// method before being replaced.
#define OPEN_CHANNEL(c) CALL(Void1, ROM_set_link_channel)(c)

#define SET_EXCHANGE(x) CALL(Void1, ROM_set_link_alarm)(x)
#define RESET_EXCHANGE() CALL(void (*)(void), ROM_clear_link_alarm)()
#define MENU_EXCHANGE ((void *)RAM_link_lost_alert)
#define CREATE_DOJO_CHANNEL() CALL(Channel *(*)(void *), ROM_create_dojo_channel)(0)
#define CREATE_VERSUS_CHANNEL() CALL(Channel *(*)(void *), ROM_create_fighter_channel)(0)
static const Letter STRING_FORMAT[] = {'%', 's', 0}; // 08023490
void prepare_versus_menu(VersusMenu *s);
void collect_winnings(VersusMenu *s);

ALWAYS void clear_screen(Screen *s, uintptr_t methods) {
    s->methods = methods;
    s->count = 0;
    s->focus = 0;
    s->pushed = 0;
    s->drawn = 0;
}

ALWAYS KeyButton *add_button(void *s, int image, int x, int y, int action, int repeats) {
    KeyButton *b = CREATE_KEY_BUTTON(0, s, image, x, y, action, 1, repeats);
    ADD(s, b);
    return b;
}

ALWAYS void add_label(void *s, int x, int y, int text, int colour, int align) {
    ADD(s, CREATE_LABEL(0, s, x, y, TEXTS[text], colour, align, FONT));
}

// Reminders "A Select" and "B Cancel" at the bottom left.
ALWAYS void add_select_cancel(void *s) {
    int x = TEXT_WIDTH(TEXTS[TEXT_SELECT]) + 30;
    add_button(s, KEY_IMAGE_A, 12, 132, ACTION_A, 0);
    add_label(s, 28, 144, TEXT_SELECT, 5, 0);
    add_button(s, KEY_IMAGE_B, x, 132, ACTION_B, 0);
    add_label(s, x + 16, 144, TEXT_CANCEL, 5, 0);
}

ALWAYS void clear_actors_shown(void) {
    CLEAR_ACTORS();
    DRAW_ACTORS();
    SHOW_ACTORS();
}

ALWAYS int plays_left(void) { return METHOD(Int1, SESSION, 36)(SESSION); }

// Method 40: enter the state n (0 at rest, 1 on the move); Method 52: is it there?
ALWAYS void enter(Actor *a, int state) { METHOD(Void2, a, 40)(a, state); }

ALWAYS int is_in(Actor *a, int state) { return METHOD(Int2, a, 52)(a, state); }

// Sets a character in his place in the row, 42 pixels from the previous one.
ALWAYS void place_choice(Actor *a, int column) {
    a->screen.y = 106 - (a->sheet->height >> 1);
    a->screen.x = column * 42 + 35 - (a->sheet->width >> 1);
}

ALWAYS DojoScreen *create_dojo_screen(void) {
    DojoScreen *d = ALLOCATE(sizeof *d);
    if (d)
        clear_screen(&d->screen, DOJO_METHODS);
    return d;
}

// Select the backup to use.
ALWAYS SlotScreen *create_versus_slots(void) {
    SlotScreen *s = ALLOCATE(sizeof *s);
    if (s) {
        CREATE_SLOT_SCREEN(s, TEXT_SAVED_GAME, TEXT_NO_SAVE, 1);
        s->screen.methods = SLOT_METHODS;
        s->unknown2f8 = 1;
    }
    return s;
}

ALWAYS WaitScreen *create_wait_screen(void) {
    WaitScreen *w = ALLOCATE(sizeof *w);
    if (w) {
        clear_screen(&w->screen, WAIT_METHODS);
        w->unknown114 = 0;
        w->unknown118 = 0;
    }
    return w;
}

ALWAYS void construct_member(Member *m) {
    CONSTRUCT_ARRAY(&m->levels[0], &m->levels[6], sizeof *m->levels, ROM_construct_attack_level);
    CONSTRUCT_ARRAY(&m->equipment[0], &m->equipment[4], sizeof *m->equipment,
                    ROM_construct_equipment);
}

ALWAYS VersusMenu *create_versus_menu(void) {
    VersusMenu *v = ALLOCATE(sizeof *v);
    if (v) {
        clear_screen(&v->screen, VERSUS_METHODS);
        v->equipment_count = 0;
        v->choice_count = 0;
        CREATE_GAME(&v->saved);
        construct_member(&v->members[0]);
        construct_member(&v->members[1]);
    }
    return v;
}

ALWAYS ExchangeScreen *create_exchange_screen(int balanced) {
    ExchangeScreen *x = ALLOCATE(sizeof *x);
    if (x) {
        clear_screen(&x->screen, EXCHANGE_METHODS);
        x->unknown114 = 0;
        x->balanced = balanced;
        x->unknown11c = 0;
    }
    return x;
}

// Folded and then fought. True if the fight ended normally.
ALWAYS int fade_and_fight(void) {
    LOAD_FORM(&FORMS[GAME->party[GAME->active].form]);
    RESET_EXCHANGE();
    PaletteFade *f = ALLOCATE(sizeof *f);
    if (f) {
        INIT_FADE(f);
        f->methods = FADE_METHODS;
        f->length = 16;
        f->time = 0;
    }
    RUN_SCENE(f);
    FightScene *fight = ALLOCATE(sizeof *fight);
    if (fight)
        fight->methods = FIGHT_METHODS;
    return RUN_SCENE(fight) == 1;
}

ALWAYS void return_from_fight(VersusMenu *s) {
    OPEN_CHANNEL(CREATE_VERSUS_CHANNEL());
    prepare_versus_menu(s);
    collect_winnings(s);
    SET_EXCHANGE(MENU_EXCHANGE);
}

ALWAYS void hide_choices(void) {
    clear_actors_shown();
    DISPCNT &= ~0x100;
}

ALWAYS void add_tab(DojoScreen *s, int index, int up, int down, int left, int right, int text,
                    int x, int y, int lit, int action) {
    Tab *t = CREATE_TAB(0, s, index, up, down, left, right, text, x, y, lit, action);
    s->tabs[index] = t;
    ADD(s, t);
}

// 08022904
void set_balanced_fighter(const BalancedFighter *f, Template *t) {
    t->level = 0;
    t->hp = f->hp;
    t->ep = f->ep;
    t->base[0] = f->base[0];
    t->base[1] = f->base[1];
    t->base[2] = f->base[2];
    t->base[3] = f->base[3];
    t->form = 45;
    t->attack_count = 1;
    t->attacks[0] = 7;
    t->attacks[1] = 0;
    t->sheet = f->sheet;
}

// 08022934
void pack_fighter(Fighter *f, const Member *m) {
    f->level = MEMBER_LEVEL(m);
    f->attack_count = m->attack_count;
    f->selected = m->selected;
    for (int i = 0; i < 6; i++) {
        f->attacks[i] = m->attacks[i];
        f->levels[i] = m->levels[i].level;
    }
    f->form = m->form;
    f->max_hp = m->max_hp;
    f->max_ep = m->max_ep;
    for (int i = 0; i < 4; i++)
        f->base[i] = m->base[i];
    for (int i = 0; i < 4; i++)
        f->equipment[i] = m->equipment[i];
}

// 080229B0
void unpack_fighter(const Fighter *f, Member *m) {
    CLEAR_BYTES(m, sizeof *m);
    m->flags = 2;
    m->countdown = -1;
    STORE(m->experience, LEVEL_EXPERIENCE(f->level));
    m->attack_count = f->attack_count;
    m->selected = f->selected;
    for (int i = 0; i < 6; i++) {
        m->attacks[i] = f->attacks[i];
        STORE(m->levels[i].level, f->levels[i]);
        STORE(m->levels[i].copy, f->levels[i]);
    }
    STORE(m->hp, f->max_hp);
    STORE(m->max_hp, f->max_hp);
    STORE(m->ep, f->max_ep);
    STORE(m->max_ep, f->max_ep);
    for (int i = 0; i < 4; i++)
        STORE(m->base[i], f->base[i]);
    m->form = f->form;
    for (int i = 0; i < 4; i++)
        STORE(m->equipment[i], f->equipment[i]);
    if (FORMS[m->form].flags & FORM_USES_RESERVE2)
        STORE(m->reserve2, m->max_ep);
    if (FORMS[m->form].flags & FORM_USES_RESERVE)
        STORE(m->reserve, m->max_ep);
}

// 08022AF6
void prepare_versus_menu(VersusMenu *s) {
    clear_actors_shown();
    COPY_HALVES((MEM_PALETTE + 0x200), DATA_palette, 512);
    FILL_WORDS((MEM_VRAM + 0xf800), 0, 0x800);
    FILL_WORDS(PORTRAIT_TILES, 0, 0xa80);
    Rect cells = {12, 9, 18, 16};
    NUMBER_CELLS(&cells, (MEM_VRAM + 0xf800), 0x259);
    BG1CNT = 0x1e83;
    BG0CNT = 0x1f80;
    DISPCNT = 0x1340;
    s->change = REBUILD;
}

// 08022B6C
void open_versus_menu(VersusMenu *s) {
    COPY_BYTES(&s->saved, GAME, sizeof s->saved);
    NEW_GAME();
    add_label(s, 120, 38, TEXT_BATTLE, 117, 1);
    add_label(s, 120, 130, TEXT_CHOOSE, 117, 1);
    add_select_cancel(s);
    s->left = add_button(s, KEY_IMAGE_LEFT, 11, 86, ACTION_LEFT, 1);
    s->right = add_button(s, KEY_IMAGE_RIGHT, 214, 86, ACTION_RIGHT, 1);
    prepare_versus_menu(s);
    s->cursor = 0;
    s->unknown128 = 0;
    if (!DOJO->balanced) {
        for (int i = 0; i < 9; i++) {
            const Member *m = &s->saved.party[i];
            if (!(m->flags & 1) || !(m->flags & 2))
                continue;
            Choice *c = &s->choices[s->choice_count++];
            c->rank = i;
            c->sheet = FORM_SHEET(&FORMS[m->form]);
        }
    }
    OPEN_CHANNEL(CREATE_VERSUS_CHANNEL());
}

// 08022D68
void close_versus_menu(VersusMenu *s) {
    DISPCNT &= ~0x100;
    clear_actors_shown();
    COPY_BYTES(GAME, &s->saved, sizeof s->saved);
    if (s)
        METHOD(Void2, s, 0)(s, 1);
}

// 08022DAA
Actor *create_choice(const VersusMenu *s, int rank) {
    switch (DOJO->balanced) {
    case 0:
        return CREATE_ACTOR(s->choices[rank].sheet);
    case 1:
        return CREATE_ACTOR(FIND_SHEET(BALANCED[rank].sheet));
    }
    return 0;
}

// 08022DF4
void update_choices(VersusMenu *s) {
    int count = DOJO->balanced == 1 ? BALANCED_COUNT : s->choice_count;
    Actor **shown = s->shown;
    switch (s->change) {
    case STILL: // only one state corrected per image
        if (!is_in(shown[2], 1))
            enter(shown[2], 1);
        else if (!is_in(shown[1], 0))
            enter(shown[1], 0);
        else if (!is_in(shown[3], 0))
            enter(shown[3], 0);
        else if (!is_in(shown[0], 0))
            enter(shown[0], 0);
        else if (!is_in(shown[4], 0))
            enter(shown[4], 0);
        break;
    case REBUILD: {
        int rank = s->cursor - 2;
        CLEAR_ACTORS();
        for (int i = 0; i < 5; i++, rank++) {
            if (rank < 0 || rank >= count) {
                shown[i] = 0;
                continue;
            }
            shown[i] = create_choice(s, rank);
            if (s->cursor == rank)
                enter(shown[i], 1);
            place_choice(shown[i], i);
            APPEND_ACTOR(shown[i]);
        }
        break;
    }
    case NEXT:
        if (shown[0])
            REMOVE_ACTOR(shown[0]);
        shown[0] = shown[1];
        shown[1] = shown[2];
        shown[2] = shown[3];
        shown[3] = shown[4];
        shown[4] = 0;
        if (shown[1])
            enter(shown[1], 0);
        enter(shown[2], 1);
        if (s->cursor + 2 < count) {
            shown[4] = create_choice(s, s->cursor + 2);
            APPEND_ACTOR(shown[4]);
        }
        for (int i = 0; i < 5; i++)
            if (shown[i])
                place_choice(shown[i], i);
        break;
    case PREVIOUS:
        if (shown[4])
            REMOVE_ACTOR(shown[4]);
        shown[4] = shown[3];
        shown[3] = shown[2];
        shown[2] = shown[1];
        shown[1] = shown[0];
        shown[0] = 0;
        enter(shown[2], 1);
        if (shown[3])
            enter(shown[3], 0);
        if (s->cursor - 2 >= 0) {
            shown[0] = create_choice(s, s->cursor - 2);
            APPEND_ACTOR(shown[0]);
        }
        for (int i = 0; i < 5; i++)
            if (shown[i])
                place_choice(shown[i], i);
        break;
    }
    s->change = STILL;
}

// 0802309C
void draw_versus_menu(VersusMenu *s) {
    if (DOJO->balanced == 0)
        s->right->enabled = s->cursor < s->choice_count - 1;
    else if (DOJO->balanced == 1)
        s->right->enabled = s->cursor < BALANCED_COUNT - 1;
    s->left->enabled = s->cursor > 0;

    Canvas page, frame;
    CREATE_CANVAS(&page, 240, 160);
    DRAW_PAGE(s, &page, TEXT_DOJO, 1);
    page.align = 1;
    page.x = 120;
    page.y = 48;
    if (DOJO->balanced == 1)
        PRINT(&page, STRING_FORMAT, TEXTS[TEXT_FIGHTERS + s->cursor]);
    else
        PRINT(&page, STRING_FORMAT, TEXTS[TEXT_MEMBERS + s->choices[s->cursor].rank]);
    SHOW_CANVAS(&page, (MEM_VRAM + 0x40));

    CREATE_CANVAS(&frame, 48, 56);
    Rect all = {0, 0, 48, 56};
    FILL_RECT(&frame, &all, 0);
    Rect border = {10, 2, 37, 44};
    DRAW_FRAME(&frame, &border);
    SHOW_CANVAS(&frame, PORTRAIT_TILES);
    update_choices(s);
    DESTROY_CANVAS(&frame);
    DESTROY_CANVAS(&page);
}

// 080231AE
void collect_winnings(VersusMenu *s) {
    int won = 0;
    s->zenie = GAME->zenie;
    if (s->zenie)
        won = 1;
    for (int i = 0; i < 83; i++) {
        s->items[i] = GAME->items[i];
        if (s->items[i])
            won = 1;
    }
    if (GAME->equipment_count > 0) {
        for (int i = 0; i < GAME->equipment_count; i++)
            s->equipment[s->equipment_count++] = GAME->equipment[i] << 4 >> 4;
        won = 1;
    }
    if (won) {
        COPY_BYTES(GAME, &s->saved, sizeof s->saved);
        STORE(GAME->zenie, GAME->zenie + s->zenie);
        for (int i = 0; i < 83; i++) {
            int total = GAME->items[i] + s->items[i];
            GAME->items[i] = total < 256 ? total : 255;
        }
        for (int i = 0; i < s->equipment_count; i++)
            ADD_EQUIPMENT(s->equipment[i]);
        COPY_BYTES(&s->saved, GAME, sizeof s->saved);
        WRITE_SLOT(SAVE_SLOT);
    }
    NEW_GAME();
}

// 080232A6
int versus_action(VersusMenu *s, void *sender, int action) {
    (void)sender;
    switch (action) {
    case ACTION_RIGHT:
        PLAY(SOUND_MOVE);
        s->cursor++;
        s->change = NEXT;
        return 0;
    case ACTION_LEFT:
        PLAY(SOUND_MOVE);
        s->cursor--;
        s->change = PREVIOUS;
        return 0;
    case ACTION_B:
        PLAY(SOUND_CHOOSE);
        if (plays_left())
            CHANGE_SCENE(create_dojo_screen()); // only the left player rules the fight
        else
            CHANGE_SCENE(create_versus_slots());
        return 1;
    case ACTION_A:
        break;
    default:
        return 0;
    }
    PLAY(SOUND_CHOOSE);
    if (DOJO->balanced == 1) {
        hide_choices();
        int rank = s->cursor;
        ExchangeScreen *x = create_exchange_screen(1);
        if (x)
            x->rank = rank;
        if (RUN_SCENE(x) == 2) {
            s->other_choice = PEER_CHOICE;
            START_CLOCK();
            set_balanced_fighter(&BALANCED[s->cursor], (Template *)OWN_FIGHTER);
            set_balanced_fighter(&BALANCED[s->other_choice], (Template *)OTHER_FIGHTER);
            if (fade_and_fight())
                return_from_fight(s);
            return 0;
        }
    }
    if (DOJO->balanced == 0) {
        hide_choices();
        pack_fighter((Fighter *)OWN_FIGHTER, &s->saved.party[s->choices[s->cursor].rank]);
        ExchangeScreen *x = create_exchange_screen(0);
        if (x) {
            x->own = (Fighter *)OWN_FIGHTER;
            x->other = (Fighter *)OTHER_FIGHTER;
        }
        if (RUN_SCENE(x) == 2) {
            START_CLOCK();
            if (fade_and_fight())
                return_from_fight(s);
            return 0;
        }
    }
    OPEN_CHANNEL(CREATE_VERSUS_CHANNEL()); // abandoned exchange
    prepare_versus_menu(s);
    SET_EXCHANGE(MENU_EXCHANGE);
    return 0;
}

// 0802361A.
void show_versus_menu(VersusMenu *s) {
    DRAW_ACTORS();
    SHOW_MENU(s);
}

// 0802362E
int tick_versus_menu(VersusMenu *s) {
    SHOW_ACTORS();
    TICK_ACTORS();
    if (!PEER_LEFT)
        return TICK_MENU(s);
    PEER_LEFT = 0;
    hide_choices();
    if (RUN_SCENE(create_wait_screen()) == 2) {
        CHANGE_SCENE(create_versus_menu());
        return 0;
    }
    DISPCNT |= 0x1100;
    CHANGE_SCENE(create_versus_slots());
    return 0;
}

// 08023770
void versus_message(Channel *c, const uint8_t *message, int protocol) {
    (void)c, (void)message;
    if ((protocol == PROTOCOL_SAVES || protocol == PROTOCOL_DOJO) && !plays_left())
        PEER_LEFT = 1;
}

// 080237F0
void open_dojo(DojoScreen *s) {
    add_label(s, 28, 40, TEXT_CHARACTER_MODE, 5, 0);
    add_tab(s, DOJO_BALANCED, -1, DOJO_ONE, -1, DOJO_IN_GAME, TEXT_BALANCED, 28, 44, 1, 0);
    add_tab(s, DOJO_IN_GAME, -1, DOJO_ONE, DOJO_BALANCED, -1, TEXT_IN_GAME, 120, 44, 0, 1);
    add_label(s, 28, 82, TEXT_ROUNDS, 5, 0);
    add_tab(s, DOJO_ONE, 0, DOJO_START, -1, DOJO_THREE, TEXT_ONE, 28, 86, 0, 0);
    add_tab(s, DOJO_THREE, 0, DOJO_START, DOJO_ONE, DOJO_FIVE, TEXT_THREE, 68, 86, 1, 0);
    add_tab(s, DOJO_FIVE, 0, DOJO_START, DOJO_THREE, -1, TEXT_FIVE, 108, 86, 0, 0);
    add_tab(s, DOJO_START, DOJO_ONE, -1, -1, -1, TEXT_START, 156, 136, 1, 0);
    add_select_cancel(s);
    ADD(s, CREATE_HAND(s));
    s->screen.focus = DOJO_START;
    DOJO->unknown8 = 0;
    DOJO->rounds = 3;
    DOJO->balanced = 1;
    OPEN_CHANNEL(CREATE_DOJO_CHANNEL());
}

// 08023A78.
void draw_dojo(DojoScreen *s) {
    Canvas c;
    CREATE_CANVAS(&c, 240, 160);
    DRAW_PAGE(s, &c, TEXT_DOJO, 1);
    SHOW_CANVAS(&c, (MEM_VRAM + 0x40));
    DESTROY_CANVAS(&c);
}

// 08023AAA
int dojo_action(DojoScreen *s, void *sender, int action) {
    (void)sender;
    if (action == ACTION_B) {
        CHANGE_SCENE(create_versus_slots());
        return 1;
    }
    if (action != ACTION_A)
        return 0;
    switch (s->screen.focus) {
    case DOJO_BALANCED:
    case DOJO_IN_GAME:
        s->tabs[DOJO_BALANCED]->lit = 0;
        s->tabs[DOJO_IN_GAME]->lit = 0;
        s->tabs[s->screen.focus]->lit = 1;
        DOJO->balanced = s->screen.focus == DOJO_BALANCED;
        break;
    case DOJO_ONE:
    case DOJO_THREE:
    case DOJO_FIVE:
        s->tabs[DOJO_ONE]->lit = 0;
        s->tabs[DOJO_THREE]->lit = 0;
        s->tabs[DOJO_FIVE]->lit = 0;
        s->tabs[s->screen.focus]->lit = 1;
        DOJO->rounds = s->screen.focus - DOJO_ONE; // 0, 2 or 4: same half as 1, 3 or 5 sleeves
        break;
    case DOJO_START:
        if (RUN_SCENE(create_wait_screen()) == 2) {
            CHANGE_SCENE(create_versus_menu());
            return 1;
        }
        OPEN_CHANNEL(CREATE_DOJO_CHANNEL());
        break;
    }
    return 0;
}

// 08023C20
int tick_dojo(DojoScreen *s) {
    if (!PEER_LEFT)
        return TICK_MENU(s);
    PEER_LEFT = 0;
    Screen *role = ALLOCATE(sizeof *role);
    if (role)
        clear_screen(role, ROLE_METHODS);
    CHANGE_SCENE(role);
    return 0;
}

// 08023C5E
void dojo_message(Channel *c, const uint8_t *message, unsigned protocol) {
    (void)c, (void)message;
    if (protocol < PROTOCOL_SAVES)
        PEER_LEFT = 1;
}
