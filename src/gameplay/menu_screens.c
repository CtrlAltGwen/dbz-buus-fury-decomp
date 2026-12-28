// Pause menu, journal, options and character profile.
#include "../addresses.h"
#include <stdint.h>

typedef struct Screen Screen;

typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;
typedef uint16_t Letter; // 16 bit text; 8 followed by a number changes the color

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

// Touches: masks of the material, 16 right, 32 left, 8 START.
typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;

struct Screen {
    uintptr_t methods;
    int32_t count;      // +4
    void *children[64]; // +8
    void *pushed;       // +0x108: part held in
    int32_t focus;      // +0x10c: selected element number
    int32_t drawn;      // +0x110: 0 for re-designing
};

// Element of a screen that can be chosen. The four neighbours are numbers, -1 if none.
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

// Simple text.
typedef struct {
    uintptr_t methods;
    Screen *screen;          // +4
    int32_t x, y;            // +8
    int32_t colour;          // +0x10
    const Letter *text;      // +0x14
    uint8_t align, pad25[3]; // +0x18
    uintptr_t font;          // +0x1c
} Label;

// Image that responds to a key (created by 08013E64).
typedef struct {
    uintptr_t methods;
    Screen *screen;           // +4
    int32_t enabled, repeats; // +8: repeats, the action repeats as long as the key is held
    int32_t visible;          // +0x10
} Image;

// Stroke of tabs between two arrows, which scrolls when it passes.
typedef struct {
    const Letter *text;
    int32_t value, width;
} TabItem;

typedef struct {
    Widget widget;
    Image *previous, *next; // +0x1c
    Rect area;              // +0x24
    int32_t first, last;    // +0x34: tabs shown, last excluded
    int32_t cursor, chosen; // +0x3c
    int32_t action;         // +0x44
    int32_t x;              // +0x48: left edge of first tab shown
    int32_t count;          // +0x4c
    TabItem items[16];      // +0x50
    int32_t arranged;       // +0x110: 0 to recalculate the layout
} Tabs;

// Objectives.
typedef struct {
    uint8_t icon, pad1;
    uint16_t text;                         // +2
    const uint8_t *finished, *done, *open; // +4: bytecode conditions
} Goal;

#define GOAL_COUNT 40

typedef struct {
    int32_t count;
    struct {
        uint8_t icon, pad1;
        uint16_t text;
    } entries[GOAL_COUNT];
} GoalList;

typedef struct {
    Screen screen;
    Tab *tabs[2];          // +0x114
    int32_t completed;     // +0x11c: 1 for the list of objectives achieved
    Image *up, *down;      // +0x120
    int32_t scroll;        // +0x128
    GoalList lists[2];     // +0x12c
    uint8_t icons[3][256]; // +0x274
} Journal;

// Options.
typedef struct {
    uint8_t text_speed, effects, music, unknown3;
} Options;

typedef struct {
    Screen screen;
    uintptr_t model; // +0x114: methods read by the controllers
    Options before;  // +0x118
    Image *button;   // +0x11c
} OptionsScreen;

// Character file. The features are in the order STR, POW, END, SPD.
typedef struct {
    uint8_t available, unknown1[19]; // +0: bit 0
    uint8_t form, unknown21;         // +0x14: FORMS line
    int16_t hp, max_hp, ep, max_ep;  // +0x16
    uint8_t unknown30[6];
    uint32_t experience; // +0x24
    uint8_t base[4];     // +0x28: without equipment
    uint16_t points;     // +0x2c: to be distributed
    uint8_t unknown46[14];
    int32_t equipment[4]; // +0x3c
    uint16_t strength, power, endurance, energy_defence,
        speed; // +0x4c: with equipment (END is for two defences)
    uint8_t unknown86[18];
} Character;

typedef struct {
    uint8_t member, unknown1[0x4cf];
    int32_t saved_frames; // +0x4d0: recorded game duration
    uint8_t unknown4d4[0x20];
    int32_t zenie;      // +0x4f4
    Character party[8]; // +0x4f8: Goku, Gohan, Goten, Trunks, Vegeta, Gotenks, Vegito, Gogeta
} GameData;

typedef struct {
    uint8_t unknown0[4];
    uint16_t name; // +4: name number
    uint8_t unknown6[10];
    uint8_t portrait, unknown17[7]; // +0x10
} Form;

// Screen of the sheet. Points are distributed over copies, carried over to confirmation.
typedef struct {
    Screen screen;
    Image *left_image, *right_image; // +0x114
    Image *skills;                   // +0x11c
    Label *left_label, *right_label; // +0x120
    void *highlight;                 // +0x128
    Tabs *tabs;                      // +0x12c: one tab per character
    uint8_t spending, pad131[3];     // +0x130
    int32_t points_before;           // +0x134
    int32_t before[3], now[3];       // +0x138, +0x144: STR, POW, END
    int32_t points;                  // +0x150
    int32_t blink;                   // +0x154
} Status;

typedef void (*Void1)(void *);

// Bytecode reader: the input +4 receives the calculated value.
typedef struct {
    int32_t state, result, unknown8[15], depth, unknown72[9];
} Reader;

// Result of cutting of a line (0803DE6A).
typedef struct {
    const Letter *start, *end;
    int32_t width, last;
} Line;

// Delayed action, executed by the party after the menus are closed (table 08049264).
typedef struct {
    uintptr_t methods;
    int32_t unknown4;
    const void *data;
    int32_t unknown12;
} Request;

// Divisions by a constant: the rest in r0, the quotient in r1.
typedef struct {
    int32_t rest, quotient;
} Division;

typedef struct {
    uintptr_t methods;
    int32_t level, step; // +4
    uint32_t actor;      // +12
} HoldScene;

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
#define OPTIONS ((Options *)RAM_options)
#define ACTORS ((uint8_t *)RAM_actors)
#define GAME ((GameData *)RAM_game)
#define FRAMES (*(int32_t *)RAM_clock) // images passed since loading
#define BIG_FONT DATA_title_font
#define FONT DATA_font
#define DRAW_SHADOW (ROM_draw_letter_shadow | 1)
#define TEXTS ((const Letter *const *)DATA_texts)
#define NUMBER ((const Letter *)DATA_number) // « %d »
#define MENU_PALETTE ((const void *)DATA_palette)
#define FORMS ((const Form *)DATA_forms)
#define GOALS ((const Goal *)DATA_goals)
#define GOAL_ICONS ((const void *const *)DATA_goal_icons)
#define PORTRAIT_AREA ((const Rect *)DATA_portrait_area_6b805c) // {16, 64, 80, 128}
#define SOUNDS ((const uint8_t(*)[12])DATA_sound)
#define SOUND_MOVE 39
#define SOUND_CHOOSE 40
#define SOUND_CONFIRM 41

// Numbers in TEXTS.
enum {
    TEXT_OPTIONS = 2,
    TEXT_EFFECTS = 16,
    TEXT_MUSIC,
    TEXT_SPEED,
    TEXT_SLEEP,
    TEXT_CREDITS,
    TEXT_SELECT = 23,
    TEXT_ACCEPT,
    TEXT_CANCEL = 26,
    TEXT_STATUS = 28,
    TEXT_SKILLS,
    TEXT_JOURNAL,
    TEXT_GOALS,
    TEXT_COMPLETED,
    TEXT_INVENTORY,
    TEXT_EQUIP = 36,
    TEXT_LEVEL = 40,
    TEXT_HP,
    TEXT_EP,
    TEXT_XP,
    TEXT_NEXT,
    TEXT_ZENIE,
    TEXT_TIME,
    TEXT_STR,
    TEXT_POW,
    TEXT_END,
    TEXT_SPD,
    TEXT_LEVEL_UP,
    TEXT_POINTS,
    TEXT_USE_POINTS = 54,
    TEXT_GOKU = 158, // Gohan, Goten, Trunks, Vegeta, Gotenks, Vegito, Gogeta
};

// Images of buttons created by create_image.
enum { IMAGE_A, IMAGE_B, IMAGE_UP, IMAGE_DOWN, IMAGE_LEFT, IMAGE_RIGHT, IMAGE_L, IMAGE_R };

// Actions received by screens. An image repeats the action given to its creation.
enum { ACTION_A, ACTION_B, ACTION_UP, ACTION_DOWN, ACTION_L = 6, ACTION_R, ACTION_TAB = 100 };

#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define PLAY(sound)                                                                                \
    CALL(void (*)(void *, const void *, int, int), ROM_play_effect)(EFFECTS, SOUNDS[sound], 64, 0)
#define ADD(s, child) CALL(void (*)(void *, void *), ROM_menu_add)(s, child)
#define REMOVE(s, child) CALL(void (*)(void *, void *), ROM_menu_remove)(s, child)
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
#define CREATE_CANVAS(c) CALL(Canvas *(*)(Canvas *, int, int), ROM_create_canvas)(c, 240, 160)
#define DESTROY_CANVAS(c) CALL(void (*)(Canvas *, int), ROM_destroy_canvas)(c, 0)
#define SHOW_CANVAS(c)                                                                             \
    CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles)(c, (MEM_VRAM + 0x40))
#define DRAW_FRAME(s, c, title, children)                                                          \
    CALL(void (*)(void *, Canvas *, int, int), ROM_draw_menu_page)(s, c, title, children)
#define DRAW_CHILDREN(s, c) CALL(void (*)(void *, Canvas *), ROM_draw_menu_items)(s, c)
#define FILL_WORDS(to, value, bytes)                                                               \
    CALL(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_words)(to, value, bytes)
#define COPY_PALETTE(to)                                                                           \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_halves)(to, MENU_PALETTE, 512)
#define LEVEL(c) CALL(int (*)(const Character *), ROM_member_level)(c)
#define REFRESH_CHARACTER(c) CALL(void (*)(Character *), ROM_refresh_member)(c)
#define CREATE_IMAGE                                                                               \
    CALL(Image *(*)(Image *, void *, int, int, int, int, int, int), ROM_create_key_button)
#define RUN_CONDITION(r, code)                                                                     \
    CALL(void (*)(Reader *, const uint8_t *, int), ROM_evaluate)(r, code, 0)
#define CUT_LINE(c, text, width, line)                                                             \
    CALL(void (*)(Canvas *, const Letter *, int, Line *), ROM_cut_line)(c, text, width, line)
#define DRAW_WRAPPED(c, width, text)                                                               \
    CALL(void (*)(Canvas *, int, const Letter *), ROM_draw_wrapped)(c, width, text)
#define DIVIDE_3600 ROM_divide_by_3600
#define DIVIDE_60 ROM_divide_by_60

// Writes until you read the right value, as everywhere the record changes.
#define STORE(type, field, value)                                                                  \
    do {                                                                                           \
        type v = (value);                                                                          \
        do                                                                                         \
            *(volatile type *)&(field) = v;                                                        \
        while (*(volatile type *)&(field) != v);                                                   \
    } while (0)

#define CREATE_INVENTORY CALL(void *(*)(void *), ROM_create_inventory)
#define FREE (ROM_free_block | 1)
#define ALLOC (ROM_allocate_block | 1)
#define RELEASE(p) CALL(Void1, FREE)(p)
#define HOLD_ACTOR CALL(void (*)(uint32_t), (ROM_protect_player | 1))
#define RESUME_ACTOR CALL(void (*)(uint32_t), (ROM_reset_state | 1))
Label *create_label(Label *l, void *screen, int x, int y, const Letter *text, int colour, int align,
                    uintptr_t font);
Label *create_label(Label *l, void *screen, int x, int y, const Letter *text, int colour, int align,
                    uintptr_t font);

Tab *create_tab(Tab *b, void *screen, int index, int up, int down, int left, int right, int text,
                int x, int y, int lit, int action);

Tab *create_tab(Tab *b, void *screen, int index, int up, int down, int left, int right, int text,
                int x, int y, int lit, int action);

Tabs *create_tabs(Tabs *t, void *screen, int index, int up, int down, const Rect *area, int action);
Tabs *create_tabs(Tabs *t, void *screen, int index, int up, int down, const Rect *area, int action);
void tabs_select(Tabs *t, int value);
void tabs_select(Tabs *t, int value);
void tabs_arrow(Tabs *t, const Image *arrow);
void tabs_arrow(Tabs *t, const Image *arrow);
void tabs_add(Tabs *t, const Letter *text, int value);
void tabs_add(Tabs *t, const Letter *text, int value);
void prepare_menu_display(void);

// Empty a screen that we just booked.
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

ALWAYS Label *add_label(void *s, int x, int y, const Letter *text, int colour, int align) {
    Label *l = create_label(0, s, x, y, text, colour, align, FONT);
    ADD(s, l);
    return l;
}

ALWAYS void list_goal(GoalList *list, const Goal *goal) {
    int n = list->count++;
    list->entries[n].icon = goal->icon;
    list->entries[n].text = goal->text;
}

ALWAYS void show_goals(Journal *s, int completed) {
    s->completed = completed;
    s->scroll = 0;
    s->tabs[0]->lit = !completed;
    s->tabs[1]->lit = completed;
    PLAY(SOUND_CHOOSE);
    s->screen.drawn = 0;
}

// Adjuster connected to the screen model (08006880).
ALWAYS void add_slider(OptionsScreen *s, int option, int top) {
    typedef void *(*Create)(void *, void *, int, uintptr_t *, int, int, int, int);
    ADD(s, CALL(Create, ROM_create_menu_gauge)(0, s, option, &s->model, option, 109, top, 221));
}

ALWAYS void add_option(OptionsScreen *s, int index, int up, int down, int left, int right, int text,
                       int x, int y, int action, int align) {
    typedef void *(*Create)(void *, void *, int, int, int, int, int, int, int, int, int, int);
    ADD(s, CALL(Create, ROM_create_menu_label)(0, s, index, up, down, left, right, text, x, y,
                                               action, align));
}

ALWAYS int status_member(const Status *s) { return s->tabs->items[s->tabs->chosen].value; }

ALWAYS Character *status_character(const Status *s) { return &GAME->party[status_member(s)]; }

ALWAYS void add_stat(Status *s, int index, int up, int down, int text, int y) {
    typedef void *(*Create)(void *, void *, int, int, int, int, int, const Letter *, int, int, int,
                            int);
    ADD(s, CALL(Create, ROM_create_menu_label_text)(0, s, index, up, down, -1, -1, TEXTS[text], 178,
                                                    y, -1, 0));
}

ALWAYS Division divide(uintptr_t routine, int32_t n) {
    union {
        uint64_t both;
        Division d;
    } r;
    r.both = CALL(uint64_t(*)(int32_t), routine)(n);
    return r.d;
}

ALWAYS void move_text(Canvas *c, int x, int y) {
    c->x = x;
    c->y = y;
}

// Green if the equipment increases the value, red if it decreases (colors 6 and 3).
ALWAYS void draw_stat(Canvas *c, int y, uint16_t value, uint8_t base) {
    move_text(c, 224, y);
    c->colour = value == base ? 0x75 : value > base ? 6 : 3;
    PRINT(c, NUMBER, value);
}

ALWAYS void draw_spent(Canvas *c, int y, int value, int before) {
    move_text(c, 224, y);
    c->colour = value == before ? 2 : 6;
    PRINT(c, NUMBER, value);
}

static HoldScene *create_hold(HoldScene *s, uint32_t actor, int level, uintptr_t methods) {
    if (!s) {
        s = ALLOCATE(16);
        if (!s)
            return 0;
    }
    s->level = level;
    s->step = 8;
    s->actor = actor;
    HOLD_ACTOR(actor);
    s->methods = methods;
    return s;
}

// 08014188
Journal *create_journal(Journal *s) {
    Reader reader;
    if (!s) {
        s = ALLOCATE(sizeof *s);
        if (!s)
            return 0;
    }
    clear_screen(&s->screen, TABLE_Journal);
    s->lists[0].count = 0;
    s->lists[1].count = 0;
    s->completed = 0;
    s->scroll = 0;
    reader.state = 0;
    reader.depth = 0;
    for (int i = 0; i < 3; i++)
        UNPACK(GOAL_ICONS[i], s->icons[i]);
    for (int i = 0; i < GOAL_COUNT; i++) {
        const Goal *goal = &GOALS[i];
        RUN_CONDITION(&reader, goal->finished);
        if (reader.result)
            continue;
        RUN_CONDITION(&reader, goal->done);
        if (reader.result) {
            list_goal(&s->lists[1], goal);
            continue;
        }
        RUN_CONDITION(&reader, goal->open);
        if (reader.result)
            list_goal(&s->lists[0], goal);
    }
    return s;
}

// 0801425C
void open_journal(Journal *s) {
    add_image(s, IMAGE_B, 12, 132, ACTION_B, 0);
    add_label(s, 28, 144, TEXTS[TEXT_CANCEL], 5, 0);
    add_image(s, IMAGE_L, 8, 8, ACTION_L, 0);
    add_image(s, IMAGE_R, 208, 8, ACTION_R, 0);
    add_label(s, 34, 20, TEXTS[TEXT_OPTIONS], 2, 0);
    add_label(s, 206, 20, TEXTS[TEXT_STATUS], 2, 2);
    s->up = CREATE_IMAGE(0, s, IMAGE_UP, 212, 40, ACTION_UP, 1, 0);
    s->down = CREATE_IMAGE(0, s, IMAGE_DOWN, 212, 112, ACTION_DOWN, 1, 0);
    ADD(s, s->up);
    ADD(s, s->down);
    s->tabs[0] = create_tab(0, s, -1, -1, -1, -1, -1, TEXT_GOALS, 24, 32, 1, 0);
    ADD(s, s->tabs[0]);
    int right = s->tabs[0]->area.right - s->tabs[0]->area.left + 28;
    s->tabs[1] = create_tab(0, s, -1, -1, -1, -1, -1, TEXT_COMPLETED, right, 32, 0, 1);
    ADD(s, s->tabs[1]);
}

// 08014424
void draw_goals(Journal *s, Canvas *c, const GoalList *list) {
    if (!list->count) {
        s->up->visible = 0;
        s->up->enabled = 0;
        s->down->visible = 0;
        s->down->enabled = 0;
        return;
    }
    s->up->visible = 1;
    s->up->enabled = s->scroll != 0;
    s->down->visible = 1;
    s->down->enabled = list->count > s->scroll + 3;
    DRAW_BAR(c, 219, 55, 112);
    c->colour = 2;
    c->shadow = 1;
    c->plot = DRAW_SHADOW;
    c->align = 0;
    c->line_height = 14;
    c->font = FONT;
    for (int i = 0; i < 3; i++) {
        int n = s->scroll + i, lines = 0;
        if (list->count <= n)
            return;
        const Letter *text = TEXTS[list->entries[n].text];
        Line line;
        line.end = text;
        do {
            CUT_LINE(c, line.end, 176, &line);
            lines++;
        } while (!line.last);
        c->y = i * 28 + 67 - lines * 7;
        c->x = 32;
        DRAW_WRAPPED(c, 176, text);
        Rect area = {14, i * 28 + 49, 30, i * 28 + 65};
        DRAW_ICON(c, s->icons[list->entries[n].icon], &area);
    }
}

// 08014526
void draw_journal(Journal *s) {
    Canvas c;
    CREATE_CANVAS(&c);
    DRAW_FRAME(s, &c, TEXT_JOURNAL, 0);
    draw_goals(s, &c, s->completed ? &s->lists[1] : &s->lists[0]);
    DRAW_CHILDREN(s, &c);
    SHOW_CANVAS(&c);
    DESTROY_CANVAS(&c);
}

// 08014588
int journal_action(Journal *s, void *sender, int action) {
    switch (action) {
    case ACTION_B:
        PLAY(SOUND_CHOOSE);
        END_SCENE(1);
        return 1;
    case ACTION_L: {
        PLAY(SOUND_CHOOSE);
        OptionsScreen *o = ALLOCATE(sizeof *o);
        if (o) {
            clear_screen(&o->screen, TABLE_Options);
            o->model = DATA_in_journal_action;
            o->before.text_speed = OPTIONS->text_speed;
            o->before.effects = OPTIONS->effects;
            o->before.music = OPTIONS->music;
            o->before.unknown3 = OPTIONS->unknown3;
        }
        CHANGE_SCENE(o);
        return 1;
    }
    case ACTION_R: {
        PLAY(SOUND_CHOOSE);
        Status *o = ALLOCATE(sizeof *o);
        if (o) {
            clear_screen(&o->screen, TABLE_Status);
            o->left_image = 0;
            o->right_image = 0;
            o->left_label = 0;
            o->right_label = 0;
            o->blink = 0;
        }
        CHANGE_SCENE(o);
        return 1;
    }
    case ACTION_UP:
        s->scroll--;
        PLAY(SOUND_MOVE);
        s->screen.drawn = 0;
        return 0;
    case ACTION_DOWN:
        s->scroll++;
        PLAY(SOUND_MOVE);
        s->screen.drawn = 0;
        return 0;
    }
    return 0;
}

// 080146B6
int journal_input(Journal *s) {
    if (KEYS->pressed & KEY_START) {
        PLAY(SOUND_CHOOSE);
        return 1;
    }
    if (KEYS->pressed & KEY_LEFT && s->completed)
        show_goals(s, 0);
    if (KEYS->pressed & KEY_RIGHT && s->completed != 1)
        show_goals(s, 1);
    return 0;
}

// 08014770
void draw_options(OptionsScreen *s) {
    Canvas c;
    s->button->enabled = s->screen.focus > 2;
    CREATE_CANVAS(&c);
    DRAW_FRAME(s, &c, TEXT_OPTIONS, 1);
    SHOW_CANVAS(&c);
    DESTROY_CANVAS(&c);
}

// 080147B8
void open_options(OptionsScreen *s) {
    const Letter *select = TEXTS[TEXT_SELECT], *cancel = TEXTS[TEXT_CANCEL];
    s->button = CREATE_IMAGE(0, s, IMAGE_A, 12, 132, ACTION_A, 1, 0);
    ADD(s, s->button);
    add_label(s, 28, 144, select, 5, 0);
    int x = TEXT_WIDTH(FONT, select) + 30;
    add_image(s, IMAGE_B, x, 132, ACTION_B, 0);
    add_label(s, x + 16, 144, cancel, 5, 0);
    add_slider(s, 0, 33);
    add_slider(s, 1, 51);
    add_slider(s, 2, 69);
    add_option(s, 0, 3, 1, -1, -1, TEXT_EFFECTS, 16, 40, -1, 0);
    add_option(s, 1, 0, 2, -1, -1, TEXT_MUSIC, 16, 58, -1, 0);
    add_option(s, 2, 1, 3, -1, -1, TEXT_SPEED, 16, 76, -1, 0);
    add_option(s, 3, 2, 0, 4, 4, TEXT_CREDITS, 70, 112, -1, 1);
    add_option(s, 4, 2, 0, 3, 3, TEXT_SLEEP, 170, 112, -1, 1);
    add_image(s, IMAGE_L, 8, 8, ACTION_L, 0);
    add_image(s, IMAGE_R, 208, 8, ACTION_R, 0);
    add_label(s, 34, 20, TEXTS[TEXT_EQUIP], 2, 0);
    add_label(s, 206, 20, TEXTS[TEXT_JOURNAL], 2, 2);
    ADD(s, CALL(void *(*)(void *, void *), ROM_create_hand)(0, s));
}

// 08014A9C
void close_options(OptionsScreen *s) {
    if (*(uint32_t *)&s->before != *(uint32_t *)OPTIONS)
        CALL(void (*)(Options *), ROM_save_options)(OPTIONS);
    if (s)
        METHOD(void (*)(void *, int), s, 0)(s, 1);
}

// 08014AC8
int options_action(OptionsScreen *s, void *sender, int action) {
    switch (action) {
    case ACTION_A:
        if (s->screen.focus == 3) {
            RUN_SCENE(CALL(void *(*)(void *, int), ROM_create_credits)(0, 0));
            prepare_menu_display();
            COPY_PALETTE(MEM_PALETTE);
            COPY_PALETTE((MEM_PALETTE + 0x200));
        } else if (s->screen.focus == 4) {
            END_SCENE(1);
            Request *r = ALLOCATE(sizeof *r);
            if (r) {
                r->unknown4 = 1;
                r->methods = TABLE_Request;
                r->unknown12 = 0;
                r->data = (const void *)DATA_scripts_7_tableau;
            }
            struct {
                int32_t count;
                Request *entries[];
            } *queue = (void *)(ACTORS + 0x610);
            queue->entries[queue->count++] = r;
        }
        return 1;
    case ACTION_B:
        PLAY(SOUND_CHOOSE);
        END_SCENE(1);
        return 1;
    case ACTION_L: {
        PLAY(SOUND_CHOOSE);
        struct {
            Screen screen;
            int32_t unknown114;
        } *o = ALLOCATE(sizeof *o); // table 08049588
        if (o) {
            clear_screen(&o->screen, TABLE_Equipment);
            o->unknown114 = 0;
        }
        CHANGE_SCENE(o);
        return 1;
    }
    case ACTION_R:
        PLAY(SOUND_CHOOSE);
        CHANGE_SCENE(create_journal(0));
        return 1;
    }
    return 0;
}

// 08014BBC
int options_input(void) {
    if (!(KEYS->pressed & KEY_START))
        return 0;
    PLAY(SOUND_CHOOSE);
    return 1;
}

// 08014BE2
int option_get(void *model, int option) {
    switch (option) {
    case 0:
        return OPTIONS->effects;
    case 1:
        return OPTIONS->music;
    case 2:
        return OPTIONS->text_speed;
    }
    return 0;
}

// 08014C06
void option_set(void *model, int option, int value) {
    switch (option) {
    case 0:
        CALL(void (*)(Options *, int), ROM_option_effects)(OPTIONS, value);
        break;
    case 1:
        CALL(void (*)(Options *, int), ROM_option_music)(OPTIONS, value);
        break;
    case 2:
        OPTIONS->text_speed = value;
        break;
    }
}

// 08014C30
int option_max(void) { return 8; }

// 08014C5C
void status_buttons(Status *s, int left, int right) {
    int x = 12;
    REMOVE(s, s->left_image);
    s->left_image = 0;
    REMOVE(s, s->right_image);
    s->right_image = 0;
    REMOVE(s, s->left_label);
    s->left_label = 0;
    REMOVE(s, s->right_label);
    s->right_label = 0;
    if (left) {
        s->left_image = CREATE_IMAGE(0, s, IMAGE_A, x, 132, ACTION_A, 1, 0);
        ADD(s, s->left_image);
        s->left_label = create_label(0, s, 28, 144, TEXTS[left], 5, 0, FONT);
        ADD(s, s->left_label);
        x = TEXT_WIDTH(FONT, TEXTS[left]) + 32;
    }
    if (right) {
        s->right_image = CREATE_IMAGE(0, s, IMAGE_B, x, 132, ACTION_B, 1, 0);
        ADD(s, s->right_image);
        s->right_label = create_label(0, s, x + 16, 144, TEXTS[right], 5, 0, FONT);
        ADD(s, s->right_label);
    }
}

// 08014D56
void refresh_status(Status *s) {
    Character *who = status_character(s);
    REFRESH_CHARACTER(who);
    if (s->spending == 0)
        status_buttons(s, who->points ? TEXT_USE_POINTS : 0, TEXT_CANCEL);
    else if (s->spending == 1)
        status_buttons(s, TEXT_ACCEPT, TEXT_CANCEL);
}

// 08014DC2
void open_status(Status *s) {
    s->spending = 0;
    add_label(s, 224, 144, TEXTS[TEXT_SKILLS], 5, 2);
    int width = TEXT_WIDTH(FONT, TEXTS[TEXT_SKILLS]);
    s->skills = CREATE_IMAGE(0, s, IMAGE_DOWN, 206 - width, 132, ACTION_DOWN, 1, 0);
    ADD(s, s->skills);
    add_image(s, IMAGE_L, 8, 8, ACTION_L, 0);
    add_image(s, IMAGE_R, 208, 8, ACTION_R, 0);
    add_label(s, 34, 20, TEXTS[TEXT_JOURNAL], 2, 0);
    add_label(s, 206, 20, TEXTS[TEXT_INVENTORY], 2, 2);
    add_stat(s, 1, 3, 2, TEXT_STR, 79);
    add_stat(s, 2, 1, 3, TEXT_POW, 91);
    add_stat(s, 3, 2, 1, TEXT_END, 103);
    add_stat(s, -1, -1, -1, TEXT_SPD, 115);
    Rect area = {16, 30, 224, 46};
    s->tabs = create_tabs(0, s, 0, -1, -1, &area, ACTION_TAB);
    for (int i = 0; i < 8; i++)
        if (GAME->party[i].available & 1)
            tabs_add(s->tabs, TEXTS[TEXT_GOKU + i], i);
    ADD(s, s->tabs);
    tabs_select(s->tabs, GAME->member);
    refresh_status(s);
}

// 080150F4
void tick_status(Status *s) {
    if (s->spending == 0 && (++s->blink & 7) == 0 && status_character(s)->points)
        s->screen.drawn = 0;
    CALL(void (*)(void *), ROM_show_menu)(s);
}

// 0801514A
void draw_character(Status *s, Canvas *c) {
    uint8_t portrait[4096];
    const Character *who = status_character(s);
    c->font = BIG_FONT;
    c->align = 0;
    c->shadow = 1;
    c->plot = DRAW_SHADOW;
    move_text(c, 16, 55);
    PRINT(c, TEXTS[TEXT_LEVEL], TEXTS[FORMS[who->form].name], LEVEL(who));
    c->font = FONT;
    move_text(c, 82, 67);
    PRINT(c, TEXTS[TEXT_HP], who->hp, who->max_hp);
    move_text(c, 82, 79);
    PRINT(c, TEXTS[TEXT_EP], who->ep, who->max_ep);
    move_text(c, 82, 91);
    PRINT(c, TEXTS[TEXT_XP], who->experience);
    move_text(c, 82, 103);
    PRINT(c, TEXTS[TEXT_NEXT], CALL(int (*)(const Character *), ROM_experience_left)(who));
    move_text(c, 82, 115);
    PRINT(c, TEXTS[TEXT_ZENIE], GAME->zenie);
    int minutes = divide(DIVIDE_3600, FRAMES + GAME->saved_frames).quotient;
    move_text(c, 82, 127);
    Division time = divide(DIVIDE_60, minutes);
    PRINT(c, TEXTS[TEXT_TIME], time.quotient, time.rest);
    DRAW_BAR(c, 168, 70, 122);
    if (s->spending == 0) {
        if (who->points) {
            if (s->blink & 8) {
                move_text(c, 178, 53);
                DRAW_TEXT(c, TEXTS[TEXT_LEVEL_UP]);
            }
            move_text(c, 178, 67);
            DRAW_TEXT(c, TEXTS[TEXT_POINTS]);
            c->align = 2;
            c->colour = 0x75;
            move_text(c, 224, 67);
            PRINT(c, NUMBER, who->points);
        }
        c->align = 2;
        draw_stat(c, 79, who->strength, who->base[0]);
        draw_stat(c, 91, who->power, who->base[1]);
        draw_stat(c, 103, who->endurance, who->base[2]);
    } else if (s->spending == 1) {
        move_text(c, 178, 67);
        DRAW_TEXT(c, TEXTS[TEXT_POINTS]);
        c->align = 2;
        c->colour = 6;
        move_text(c, 224, 67);
        PRINT(c, NUMBER, s->points);
        draw_spent(c, 79, s->now[0], s->before[0]);
        draw_spent(c, 91, s->now[1], s->before[1]);
        draw_spent(c, 103, s->now[2], s->before[2]);
    }
    draw_stat(c, 115, who->speed, who->base[3]);
    UNPACK(CALL(const void *(*)(int), ROM_portrait)(FORMS[who->form].portrait), portrait);
    DRAW_ICON(c, portrait, PORTRAIT_AREA);
}

// 080154D4
void draw_status(Status *s) {
    Canvas c;
    CREATE_CANVAS(&c);
    DRAW_FRAME(s, &c, TEXT_STATUS, 0);
    draw_character(s, &c);
    DRAW_CHILDREN(s, &c);
    SHOW_CANVAS(&c);
    DESTROY_CANVAS(&c);
}

// 08015516
int status_action(Status *s, void *sender, int action) {
    switch (action) {
    case ACTION_A:
        if (s->spending == 0) {
            s->screen.focus = 1;
            s->highlight = CALL(void *(*)(void *, void *), ROM_create_hand)(0, s);
            ADD(s, s->highlight);
            s->spending = 1;
            s->skills->enabled = 0;
            const Character *who = status_character(s);
            s->points = s->points_before = who->points;
            for (int i = 0; i < 3; i++)
                s->now[i] = s->before[i] = who->base[i];
            PLAY(SOUND_CHOOSE);
        } else if (s->spending == 1) {
            REMOVE(s, s->highlight);
            s->screen.focus = 0;
            s->spending = 0;
            s->skills->enabled = 1;
            Character *who = status_character(s);
            for (int i = 0; i < 3; i++)
                STORE(uint8_t, who->base[i], s->now[i]);
            STORE(uint16_t, who->points, s->points);
            REFRESH_CHARACTER(who);
            PLAY(SOUND_CONFIRM);
        }
        refresh_status(s);
        s->screen.drawn = 0;
        return 0;
    case ACTION_B:
        PLAY(SOUND_CHOOSE);
        if (s->spending == 0) {
            END_SCENE(1);
            return 1;
        }
        if (s->spending == 1) {
            s->spending = 0;
            s->skills->enabled = 1;
            REMOVE(s, s->highlight);
            s->screen.focus = 0;
            refresh_status(s);
            s->screen.drawn = 0;
        }
        return 0;
    case ACTION_DOWN:
        PLAY(SOUND_CHOOSE);
        switch (RUN_SCENE(CALL(void *(*)(void *, int), ROM_create_skills)(0, status_member(s)))) {
        case 2:
            CHANGE_SCENE(create_journal(0));
            return 1;
        case 3:
            CHANGE_SCENE(CREATE_INVENTORY(0));
            return 1;
        case 4:
            PLAY(SOUND_CHOOSE);
            END_SCENE(1);
            return 1;
        }
        s->screen.drawn = 0;
        return 0;
    case ACTION_L:
        PLAY(SOUND_CHOOSE);
        CHANGE_SCENE(create_journal(0));
        return 1;
    case ACTION_R:
        PLAY(SOUND_CHOOSE);
        CHANGE_SCENE(CREATE_INVENTORY(0));
        return 1;
    case ACTION_TAB:
        PLAY(SOUND_MOVE);
        tabs_arrow(s->tabs, sender);
        s->tabs->chosen = s->tabs->cursor;
        refresh_status(s);
        return 0;
    }
    return 0;
}

// 080157A4
int status_input(Status *s) {
    if (KEYS->pressed & KEY_START) {
        PLAY(SOUND_CHOOSE);
        return 1;
    }
    if (s->spending != 1)
        return 0;
    int stat = s->screen.focus - 1;
    if (KEYS->pressed & KEY_LEFT) {
        PLAY(SOUND_CHOOSE);
        if (s->now[stat] > s->before[stat]) {
            s->now[stat]--;
            s->points++;
            s->screen.drawn = 0;
        }
    }
    if (KEYS->pressed & KEY_RIGHT) {
        PLAY(SOUND_CHOOSE);
        if (LEVEL(status_character(s)) > s->now[stat] && s->points > 0) {
            s->now[stat]++;
            s->points--;
            s->screen.drawn = 0;
        }
    }
    return 0;
}

// 08015882
void prepare_menu_display(void) {
    volatile uint16_t *io = (volatile uint16_t *)IO_DISPCNT;
    FILL_WORDS((MEM_PALETTE + 0x200), 0, 512);
    FILL_WORDS(MEM_PALETTE, 0, 512);
    FILL_WORDS(MEM_VRAM, 0, 0x18000);
    for (int i = 8; i < 16; i++)
        io[i] = 0;         // scrolling of the four funds
    io[0x50 / 2] = 0;      // BLDCNT
    io[0x0c / 2] = 0x1e83; // BG2CNT
    io[0] = 0x0400;        // DISPCNT: bottom 2 only
    FILL_WORDS(MEM_VRAM, 0, 240 * 160);
    Rect cells = {0, 0, 30, 20};
    CALL(void (*)(const Rect *, uintptr_t, int), ROM_number_map_cells)
    (&cells, (MEM_VRAM + 0xf000), 1);
}

// 080158F4
void open_status_from_game(Status *s) {
    prepare_menu_display();
    open_status(s);
    COPY_PALETTE(MEM_PALETTE);
    COPY_PALETTE((MEM_PALETTE + 0x200));
}

// 08006D5C
uint32_t *create_actor_hold(uint32_t *h, uint32_t actor) {
    if (!h) {
        h = ALLOCATE(4);
        if (!h)
            return 0;
    }
    *h = actor;
    HOLD_ACTOR(actor);
    return h;
}

// 08006D80
void destroy_actor_hold(uint32_t *h, int release) {
    RESUME_ACTOR(*h);
    if (release)
        RELEASE(h);
}

// 08006D98.
HoldScene *create_hold_from_full(HoldScene *s, uint32_t actor) {
    return create_hold(s, actor, 256, TABLE_HoldFromFull);
}

// 08006DD6.
HoldScene *create_hold_from_zero(HoldScene *s, uint32_t actor) {
    return create_hold(s, actor, 0, TABLE_HoldFromZero);
}
