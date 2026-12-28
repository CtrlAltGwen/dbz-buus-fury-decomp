// Inventory and use of objects.
#include "../addresses.h"
#include <stdint.h>

typedef struct GameData GameData;
typedef struct Item Item;

typedef struct {
    int32_t width, height;
    uint32_t attributes;
    const void *pixels;
} Icon;

struct Item {
    uint8_t flags; // +0: bit 0, object of history
    uint8_t unknown1[1];
    uint16_t short_name;  // +2: numbers in TEXTS
    uint16_t name;        // +4: numbers in TEXTS
    uint16_t plural;      // +6: numbers in TEXTS
    uint16_t description; // +8
    uint8_t unknown10[2];
    Icon large;         // +12
    Icon small;         // +28
    int32_t price;      // +44: 0 for an object of history
    const void *effect; // +48: program, none if object does not use
};
_Static_assert(sizeof(Item) == 52, "Item");

typedef struct {
    uint8_t unknown0[12];
    uint8_t skill_count; // +12
    uint8_t unknown13[9];
    int16_t hp, max_hp, ep, max_ep; // +22
    uint8_t unknown30[16];
    struct {
        uint8_t level, unknown1;
    } skills[7];          // +46: seven after the square, without proof
    int32_t equipment[4]; // +60: numbers in EQUIPMENT
    uint16_t strength, power, endurance, energy_defence, speed; // +76
    uint8_t unknown86[18];
} Character;

struct GameData {
    uint8_t member;    // +0
    uint8_t flags;     // +1
    uint8_t items[83]; // +2: quantities
    uint8_t unknown85[143];
    int32_t equipment_count; // +228: not more than 250
    uint32_t equipment[250]; // +232: number in low byte, carrier + 1 in high 4 bits
    uint8_t unknown1232[36];
    union {
        volatile int32_t zenie; // +1268
        int32_t zenie_word;     // +1268
    };
    Character party[8]; // +1272
    uint8_t unknown2104[112];
};
_Static_assert(sizeof(GameData) == 2216, "GameData");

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

// Touches: masks of the material.
typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;

typedef struct {
    uintptr_t methods;
    int32_t count;      // +4
    void *children[64]; // +8
    void *pushed;       // +0x108: part held in
    int32_t focus;      // +0x10c: selected element number
    int32_t drawn;      // +0x110: 0 for re-designing
} Screen;

// The four neighbors are numbers, -1 if none.
typedef struct {
    uintptr_t methods;
    Screen *screen;                // +4
    int32_t index;                 // +8
    int32_t up, down, left, right; // +12
} Widget;

// Button adjusted to its text, which remains lit.
typedef struct {
    Widget widget;
    const Letter *text;  // +0x1c
    Rect area;           // +0x20
    Point place;         // +0x30
    int32_t lit, action; // +0x38
} Tab;

// Image that answers a key.
typedef struct {
    uintptr_t methods;
    Screen *screen;           // +4
    int32_t enabled, repeats; // +8
    int32_t visible;          // +0x10
} Image;

// Hand that shows the chosen element of a screen.
typedef struct {
    uintptr_t methods;
    Screen *screen;  // +4
    int32_t blink;   // +8: count the images; bit 3, hidden hand
    uint8_t *pixels; // +12: 16 × 16
} Hand;

#define ITEM_COUNT 83
typedef struct {
    int32_t count, items[ITEM_COUNT];
} ItemList;

typedef struct {
    Screen screen;
    Tab *tabs[2];           // +0x114
    int32_t story;          // +0x11c: 1 for historical objects
    int32_t scroll, cursor; // +0x120
    Image *up, *down;       // +0x128
    Hand *hand;             // +0x130
    ItemList lists[2];      // +0x134
} Inventory;

typedef struct {
    Screen screen;
    int32_t slot; // +0x114
} EquipmentScreen;

// Open screens here, written in other slices.
typedef struct {
    Screen screen;
    int32_t unknown114[2], unknown11c, unknown120[2], unknown128[11], unknown154;
} Status;

typedef struct {
    Screen screen;
    int32_t item;
} ItemScreen;
typedef void (*Void1)(void *);

typedef struct {
    uintptr_t methods;
    uint8_t unknown4[0x188];
    uint8_t commands[4]; // +0x18c: sequence of commands
    uint8_t unknown190[13];
    uint8_t depth; // +0x19d: height of the ground right-of-way
    uint8_t unknown19e[2];
    int32_t x, y; // +0x1a0: 1/256 pixel
} Actor;

typedef struct {
    uintptr_t methods;
    void *next;
    int32_t started, item; // +8
    int32_t unknown16;     // Never written here
} ItemCommand;

typedef struct {
    int32_t count, stack[16], loops, unknown72[4], context, own[4];
} Program;
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, slot)                                                                 \
    ((type)(*(uintptr_t *)(object) + *(uintptr_t *)(*(uintptr_t *)(object) + (slot))))

#define KEYS ((const volatile Keys *)RAM_input)
#define KEY_START 8
#define KEY_RIGHT 16
#define KEY_LEFT 32
#define EFFECTS ((void *)(RAM_sound + 0x5c4))
#define GAME ((GameData *)RAM_game)
#define FONT DATA_font
#define DRAW_SHADOW (ROM_draw_letter_shadow | 1)
#define TEXTS ((const Letter *const *)DATA_texts)
#define ITEMS ((const Item *)DATA_items)
#define BARS_IMAGE ((const void *)DATA_bars_image) // PV and d-PE bars, 53 × 9
#define SOUNDS ((const uint8_t(*)[12])DATA_sound)
#define SOUND_MOVE 39
#define SOUND_CHOOSE 40

// Numbers in TEXTS.
enum {
    TEXT_OPTIONS = 2,
    TEXT_SELECT = 23,
    TEXT_CANCEL = 26,
    TEXT_STATUS = 28,
    TEXT_JOURNAL = 30,
    TEXT_INVENTORY = 33,
    TEXT_SUPPLIES,
    TEXT_STORY_ITEMS,
    TEXT_EQUIP,
    TEXT_STR = 55,
    TEXT_POW = 58,
    TEXT_END = 61,
    TEXT_SPD = 64,
    TEXT_NO_SUPPLIES = 75,
    TEXT_NO_STORY_ITEMS,
    TEXT_SKILL_LEVEL = 151,
    TEXT_QUANTITY = 157,
};

// Images of buttons created by create_image, then actions received by screens.
enum { IMAGE_A, IMAGE_B, IMAGE_UP, IMAGE_DOWN, IMAGE_LEFT, IMAGE_RIGHT, IMAGE_L, IMAGE_R };

enum { ACTION_A, ACTION_B, ACTION_UP, ACTION_DOWN, ACTION_L = 6, ACTION_R };
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define PLAY(sound)                                                                                \
    CALL(void (*)(void *, const void *, int, int), ROM_play_effect)(EFFECTS, SOUNDS[sound], 64, 0)
#define ADD(s, child) CALL(void (*)(void *, void *), ROM_menu_add)(s, child)
#define CHANGE_SCENE(s) CALL(Void1, ROM_change_scene)(s)
#define RUN_SCENE(s) CALL(int (*)(void *), ROM_run_modal_scene)(s)
#define END_SCENE(result) CALL(void (*)(int), ROM_end_scene)(result)
#define DRAW_TEXT(c, text) CALL(void (*)(Canvas *, const Letter *), ROM_draw_text)(c, text)
#define PRINT(c, ...) CALL(void (*)(Canvas *, const Letter *, ...), ROM_draw_format)(c, __VA_ARGS__)
#define TEXT_WIDTH(font, text) CALL(int (*)(uintptr_t, const Letter *), ROM_text_width)(font, text)
#define UNPACK(from, to) CALL(void (*)(const void *, void *), ROM_unpack_03d940)(from, to)
#define DRAW_ICON(c, pixels, area)                                                                 \
    CALL(void (*)(Canvas *, const void *, const Rect *), ROM_copy_rect_packed)(c, pixels, area)
#define DRAW_BAR(c, x, top, bottom)                                                                \
    CALL(void (*)(Canvas *, int, int, int), ROM_draw_upright)(c, x, top, bottom)
#define CREATE_CANVAS(c, width, height)                                                            \
    CALL(Canvas *(*)(Canvas *, int, int), ROM_create_canvas)(c, width, height)
#define DESTROY_CANVAS(c) CALL(void (*)(Canvas *, int), ROM_destroy_canvas)(c, 0)
#define SHOW_CANVAS(c)                                                                             \
    CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles)(c, (MEM_VRAM + 0x40))
#define DRAW_FRAME(s, c, title, children)                                                          \
    CALL(void (*)(void *, Canvas *, int, int), ROM_draw_menu_page)(s, c, title, children)
#define DRAW_CHILDREN(s, c) CALL(void (*)(void *, Canvas *), ROM_draw_menu_items)(s, c)
#define FILL_BYTES(to, value, bytes)                                                               \
    CALL(void (*)(uint8_t *, int, int), ROM_fill_bytes)(to, value, bytes)
#define CREATE_IMAGE                                                                               \
    CALL(Image *(*)(Image *, void *, int, int, int, int, int, int), ROM_create_key_button)
#define CREATE_LABEL                                                                               \
    CALL(void *(*)(void *, void *, int, int, const Letter *, int, int, uintptr_t), ROM_create_label)
#define CREATE_TAB                                                                                 \
    CALL(Tab *(*)(Tab *, void *, int, int, int, int, int, int, int, int, int, int), ROM_create_tab)
#define BAR_LENGTH 41
#define BARS_WIDTH 53
#define KEY_UP 64
#define KEY_DOWN 128
#define BLOCKS ((void *)RAM_dialogues) // dialogues and commands in progress
#define SOUND_USE 41
#define DISPCNT (*(volatile uint16_t *)IO_DISPCNT)
#define BG0CNT (*(volatile uint16_t *)IO_BG0CNT)
#define SHOW_WINDOW 0x100 // Plan 0

// Numbers in TEXTS.
enum {
    TEXT_SINGLE_PLAYER = 3,
    TEXT_MULTIPLAYER = 4,
    TEXT_SELECT_GAME = 9,
    TEXT_NEW_GAME = 10,
    TEXT_EMPTY_GAME = 13,
    TEXT_USE = 77,
    TEXT_TRADING_POST = 79,
    TEXT_YOUR_TRADE = 80,
    TEXT_FRIEND_TRADE = 81,
    TEXT_ZENIE = 82,
    TEXT_HOW_MANY = 83,
    TEXT_PROPOSE_TRADE = 84,
    TEXT_ACCEPT = 85,
    TEXT_DECLINE = 86,
    TEXT_SELECT_SAVED = 94,
    TEXT_DOJO = 95
};

enum { ACTION_LEFT = 4, ACTION_RIGHT = 5 };
#define ITEM_AT_ONCE 2 // acts as soon as received, without going through the inventory
#define EVALUATE(p, code)                                                                          \
    CALL(void (*)(Program *, const void *, int32_t *), ROM_evaluate)(p, code, 0)
#define GIVE_COMMAND(command, list)                                                                \
    CALL(void (*)(void *, void *, void *), ROM_give_command)(BLOCKS, command, list)
#define DRAW_WRAPPED(c, width, text)                                                               \
    CALL(void (*)(Canvas *, int, const Letter *), ROM_draw_wrapped)(c, width, text)
#define DRAW_BACKDROP(c) CALL(void (*)(Canvas *), ROM_draw_backdrop)(c)
#define SHOW_CANVAS_B(c, to) CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles)(c, to)
#define FILL_WORDS(to, value, bytes)                                                               \
    CALL(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_words)((uintptr_t)(to), value, bytes)
#define NUMBER_CELLS(cells, map, first)                                                            \
    CALL(void (*)(const Rect *, uintptr_t, int), ROM_number_map_cells)(cells, map, first)
#define SCREEN_CURSOR(s, at) CALL(int (*)(void *, Point *), ROM_menu_cursor)(s, at)
void *create_hand(Hand *h, void *screen);
void *create_hand(Hand *h, void *screen);

ALWAYS void clear_screen(Screen *s, uintptr_t methods) {
    s->methods = methods;
    s->count = 0;
    s->focus = 0;
    s->pushed = 0;
    s->drawn = 0;
}

ALWAYS Image *add_image(void *s, int image, int x, int y, int action, int repeats) {
    Image *i = CREATE_IMAGE(0, s, image, x, y, action, 1, repeats);
    ADD(s, i);
    return i;
}

ALWAYS void add_label(void *s, int x, int y, const Letter *text, int colour, int align) {
    ADD(s, CREATE_LABEL(0, s, x, y, text, colour, align, FONT));
}

// Reminders "A Select" and "B Cancel" at the bottom left.
ALWAYS void add_select_cancel(void *s) {
    const Letter *select = TEXTS[TEXT_SELECT], *cancel = TEXTS[TEXT_CANCEL];
    add_image(s, IMAGE_A, 12, 132, ACTION_A, 0);
    add_label(s, 28, 144, select, 5, 0);
    int x = TEXT_WIDTH(FONT, select) + 30;
    add_image(s, IMAGE_B, x, 132, ACTION_B, 0);
    add_label(s, x + 16, 144, cancel, 5, 0);
}

// L and R at the top, with the name of the screen where each leads.
ALWAYS void add_neighbours(void *s, int left, int right) {
    add_image(s, IMAGE_L, 8, 8, ACTION_L, 0);
    add_image(s, IMAGE_R, 208, 8, ACTION_R, 0);
    add_label(s, 34, 20, TEXTS[left], 2, 0);
    add_label(s, 206, 20, TEXTS[right], 2, 2);
}

// BIOS Division (Div): entire quotient.
ALWAYS int bios_divide(int n, int by) {
    register int r0 __asm__("r0") = n;
    register int r1 __asm__("r1") = by;
    __asm__ volatile("svc 6" : "+r"(r0), "+r"(r1) : : "r3", "cc");
    return r0;
}

ALWAYS Status *new_status(void) {
    Status *o = ALLOCATE(sizeof *o);
    if (o) {
        clear_screen(&o->screen, TABLE_Status);
        o->unknown114[0] = 0;
        o->unknown114[1] = 0;
        o->unknown120[0] = 0;
        o->unknown120[1] = 0;
        o->unknown154 = 0;
    }
    return o;
}

ALWAYS void show_items(Inventory *s, int story) {
    s->story = story;
    s->scroll = 0;
    s->cursor = 0;
    s->tabs[0]->lit = !story;
    s->tabs[1]->lit = story;
    s->screen.drawn = 0;
}

// Prepares plan 0 for a window drawn in 06009640.
ALWAYS void show_window(const Rect *cells, unsigned bytes) {
    FILL_WORDS((MEM_VRAM + 0xf800), 0, 0x800);
    FILL_WORDS((MEM_VRAM + 0x9640), 0, bytes);
    NUMBER_CELLS(cells, (MEM_VRAM + 0xf800), 0x259);
    BG0CNT = 0x1f83;
    DISPCNT |= SHOW_WINDOW;
}

// 080164D0
void sort_items(Inventory *s) {
    s->lists[0].count = 0;
    s->lists[1].count = 0;
    for (int i = 0; i < ITEM_COUNT; i++) {
        if (!GAME->items[i])
            continue;
        ItemList *list = &s->lists[ITEMS[i].flags & 1];
        list->items[list->count++] = i;
    }
}

// 08016524.
Inventory *create_inventory(Inventory *s) {
    if (!s) {
        s = ALLOCATE(sizeof *s);
        if (!s)
            return 0;
    }
    clear_screen(&s->screen, TABLE_Inventory);
    s->lists[0].count = 0;
    s->lists[1].count = 0;
    s->story = 0;
    s->cursor = 0;
    s->scroll = 0;
    s->screen.focus = 2; // no tab
    sort_items(s);
    return s;
}

// 08016574
void open_inventory(Inventory *s) {
    add_select_cancel(s);
    add_neighbours(s, TEXT_STATUS, TEXT_EQUIP);
    s->up = add_image(s, IMAGE_UP, 212, 40, ACTION_UP, 1);
    s->down = add_image(s, IMAGE_DOWN, 212, 112, ACTION_DOWN, 1);
    s->tabs[0] = CREATE_TAB(0, s, 0, -1, -1, -1, 1, TEXT_SUPPLIES, 24, 32, 1, 0);
    ADD(s, s->tabs[0]);
    int x = s->tabs[0]->area.right - s->tabs[0]->area.left + 28;
    s->tabs[1] = CREATE_TAB(0, s, 1, -1, -1, 0, -1, TEXT_STORY_ITEMS, x, 32, 0, 1);
    ADD(s, s->tabs[1]);
    s->hand = create_hand(0, s);
    ADD(s, s->hand);
}

// 080167A0
void draw_items(Inventory *s, Canvas *c, const ItemList *list) {
    uint8_t pixels[1024];
    c->shadow = 1;
    c->plot = DRAW_SHADOW;
    c->font = FONT;
    if (!list->count) {
        c->align = 1;
        c->x = 120;
        c->y = 88;
        DRAW_TEXT(c, TEXTS[s->story ? TEXT_NO_STORY_ITEMS : TEXT_NO_SUPPLIES]);
        s->up->visible = 0;
        s->up->enabled = 0;
        s->down->visible = 0;
        s->down->enabled = 0;
        return;
    }
    s->up->visible = 1;
    s->up->enabled = s->cursor != 0;
    s->down->visible = 1;
    s->down->enabled = list->count - 1 != s->cursor;
    if (s->scroll > s->cursor)
        s->scroll = s->cursor;
    if (s->scroll < s->cursor - 4)
        s->scroll = s->cursor - 4;
    DRAW_BAR(c, 219, 55, 112);
    c->align = 0;
    for (int row = 0; row < 5; row++) {
        int n = s->scroll + row;
        if (list->count <= n)
            return;
        int id = list->items[n];
        const Item *item = &ITEMS[id];
        UNPACK(item->small.pixels, pixels);
        Rect area;
        area.left = 37 - item->small.width / 2;
        area.top = row * 18 + 52 - item->small.height / 2;
        area.right = area.left + item->small.width;
        area.bottom = area.top + item->small.height;
        DRAW_ICON(c, pixels, &area);
        const uint8_t *quantity = &GAME->items[id];
        c->colour = s->screen.focus == 2 && s->cursor == n ? 6 : 2;
        c->x = 56;
        c->y = row * 18 + 56;
        DRAW_TEXT(c, TEXTS[*quantity > 1 ? item->plural : item->name]);
        if (*quantity > 1)
            PRINT(c, TEXTS[TEXT_QUANTITY], *quantity);
    }
}

// 08016928
int inventory_cursor(const Inventory *s, Point *out) {
    if (!s->lists[s->story != 0].count)
        return 0;
    out->x = 20;
    out->y = (s->cursor - s->scroll) * 18 + 54;
    return 1;
}

// 08016962
void draw_inventory(Inventory *s) {
    Canvas c;
    uint8_t bars[480];
    CREATE_CANVAS(&c, 240, 160);
    DRAW_FRAME(s, &c, TEXT_INVENTORY, 0);
    draw_items(s, &c, s->story ? &s->lists[1] : &s->lists[0]);
    DRAW_CHILDREN(s, &c);
    UNPACK(BARS_IMAGE, bars);
    const Character *who = &GAME->party[GAME->member];
    int hp = bios_divide(who->hp * BAR_LENGTH, who->max_hp);
    who = &GAME->party[GAME->member];
    int ep = bios_divide(who->ep * BAR_LENGTH, who->max_ep);
    if (BAR_LENGTH - hp)
        for (int i = 0; i < 3; i++)
            FILL_BYTES(bars + (1 + i) * BARS_WIDTH + 9 - i + hp, 1, BAR_LENGTH - hp);
    if (BAR_LENGTH - ep)
        for (int i = 0; i < 3; i++)
            FILL_BYTES(bars + (5 + i) * BARS_WIDTH + 5 - i + ep, 1, BAR_LENGTH - ep);
    Rect area = {172, 136, 225, 145};
    DRAW_ICON(&c, bars, &area);
    SHOW_CANVAS(&c);
    DESTROY_CANVAS(&c);
}

// 08016AA8
int inventory_action(Inventory *s, void *sender, int action) {
    switch (action) {
    case ACTION_A: {
        PLAY(SOUND_CHOOSE);
        ItemList *list = &s->lists[s->story != 0];
        if (!list->count)
            return 0;
        s->hand->blink = 8; // hand hidden under the window
        METHOD(void (*)(Inventory *), s, 36)(s);
        int item = list->items[s->cursor];
        ItemScreen *o = ALLOCATE(sizeof *o);
        if (o) {
            clear_screen(&o->screen, TABLE_ItemScreen);
            o->item = item;
        }
        if (RUN_SCENE(o) == 1) { // object used: the list could have shortened
            sort_items(s);
            if (list->count <= s->cursor)
                s->cursor = list->count - 1;
            if (s->cursor < 0)
                s->cursor = 0;
        }
        return 0;
    }
    case ACTION_B:
        PLAY(SOUND_CHOOSE);
        END_SCENE(1);
        return 1;
    case ACTION_L:
        PLAY(SOUND_CHOOSE);
        CHANGE_SCENE(new_status());
        return 1;
    case ACTION_R: {
        PLAY(SOUND_CHOOSE);
        EquipmentScreen *o = ALLOCATE(sizeof *o);
        if (o) {
            clear_screen(&o->screen, TABLE_Equipment);
            o->slot = 0;
        }
        CHANGE_SCENE(o);
        return 1;
    }
    case ACTION_UP:
        PLAY(SOUND_MOVE);
        s->cursor--;
        s->screen.drawn = 0;
        return 0;
    case ACTION_DOWN:
        PLAY(SOUND_MOVE);
        s->cursor++;
        s->screen.drawn = 0;
        return 0;
    }
    return 0;
}

// 08016C5C
int inventory_input(Inventory *s) {
    if (KEYS->pressed & KEY_START) {
        PLAY(SOUND_CHOOSE);
        return 1;
    }
    if (KEYS->pressed & KEY_LEFT && s->story)
        show_items(s, 0);
    if (KEYS->pressed & KEY_RIGHT && s->story != 1)
        show_items(s, 1);
    return 0;
}

// 0801E14C
void use_item(const Item *item) {
    Program p;
    p.count = 0;
    p.loops = 0;
    EVALUATE(&p, item->effect);
}

// 0801E164
void give_item(const Item *item, int number, Actor *actor) {
    if (item->flags & ITEM_AT_ONCE) {
        Program p;
        p.count = 0;
        p.loops = 0;
        EVALUATE(&p, item->effect);
        return;
    }
    ItemCommand *command = ALLOCATE(sizeof *command);
    if (command) {
        command->methods = TABLE_ReceiveCommand;
        command->next = 0;
        command->item = number;
        command->started = 0;
    }
    GIVE_COMMAND(command, actor ? actor->commands : 0);
    if (!METHOD(int (*)(Actor *), actor, 136)(actor))
        return;
    uint8_t *held = &GAME->items[number];
    *held = *held + 1 < 256 ? *held + 1 : 255;
}

// 0801E1E8
void open_item_screen(ItemScreen *s) {
    const Letter *use = TEXTS[TEXT_USE], *cancel = TEXTS[TEXT_CANCEL];
    int usable = ITEMS[s->item].effect != 0;
    Image *a = CREATE_IMAGE(0, s, IMAGE_A, 12, 76, ACTION_A, 1, 0);
    a->enabled = usable;
    ADD(s, a);
    ADD(s, CREATE_LABEL(0, s, 28, 88, use, 5, 0, FONT));
    int x = TEXT_WIDTH(FONT, use) + 30;
    ADD(s, CREATE_IMAGE(0, s, IMAGE_B, x, 76, ACTION_B, 1, 0));
    ADD(s, CREATE_LABEL(0, s, x + 16, 88, cancel, 5, 0, FONT));
    show_window(&(Rect){2, 5, 28, 18}, 208 * 104);
}

// 0801E2F0
void close_item_screen(ItemScreen *s) {
    DISPCNT &= ~SHOW_WINDOW;
    if (s)
        METHOD(void (*)(void *, int), s, 0)(s, 1);
}

// 0801E310
int item_screen_cursor(ItemScreen *s, Point *at) { return SCREEN_CURSOR(s, at); }

// 0801E318
void draw_item_screen(ItemScreen *s) {
    Canvas c;
    uint8_t pixels[1024];
    CREATE_CANVAS(&c, 208, 104);
    DRAW_BACKDROP(&c);
    const Item *item = &ITEMS[s->item];
    UNPACK(item->large.pixels, pixels);
    Rect area = {16, 6, item->large.width + 16, item->large.height + 6};
    DRAW_ICON(&c, pixels, &area);
    c.shadow = 1;
    c.plot = DRAW_SHADOW;
    c.align = 0;
    c.line_height = 12;
    c.font = FONT;
    c.colour = 5;
    c.y = item->large.height / 2 + 12;
    c.x = item->large.width + 18;
    DRAW_TEXT(&c, TEXTS[item->name]);
    c.colour = 0x75;
    c.y = item->large.height + 18;
    c.x = 18;
    DRAW_WRAPPED(&c, 176, TEXTS[item->description]);
    DRAW_CHILDREN(s, &c);
    SHOW_CANVAS_B(&c, (MEM_VRAM + 0x9640));
    DESTROY_CANVAS(&c);
}

// 0801E3EA
int press_item_screen(ItemScreen *s, void *child, int action) {
    (void)child;
    if (action == ACTION_A) {
        PLAY(SOUND_USE);
        use_item(&ITEMS[s->item]);
        END_SCENE(1);
    } else if (action == ACTION_B) {
        PLAY(SOUND_CHOOSE);
        END_SCENE(2);
        return 1;
    }
    return 0;
}

// 0801E43C
int tick_item_screen(ItemScreen *s) {
    if (KEYS->pressed & (KEY_UP | KEY_DOWN)) {
        PLAY(SOUND_MOVE);
        s->screen.focus ^= 1;
        s->screen.drawn = 0;
    }
    return 0;
}
