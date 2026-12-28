// Equipment screens.
#include "../addresses.h"
#include <stdint.h>

typedef struct Equipment Equipment;
typedef struct GameData GameData;
typedef struct Image Image;

typedef struct {
    uintptr_t methods;
    int32_t count;      // +004
    void *children[64]; // +008
    void *pushed;       // +108: part held in the ground
    int32_t focus;      // +10C: selected element number
    int32_t drawn;      // +110: 0 for re-designing
} Screen;

// Image that answers a key.
struct Image {
    uintptr_t methods; // +0
    Screen *screen;    // +4
    int32_t enabled;   // +8
    int32_t repeats;   // +12
    int32_t visible;   // +16
};
_Static_assert(sizeof(Image) == 20, "Image");

typedef struct {
    int32_t width, height;
    uint32_t attributes;
    const void *pixels;
} Icon;

struct Equipment {
    uint16_t name;        // +0: numbers in TEXTS
    uint16_t description; // +2: numbers in TEXTS
    Icon icon;            // +4
    uint8_t slot;         // +20: location; level requested
    uint8_t level;        // +21: location; level requested
    uint8_t unknown22[22];
};
_Static_assert(sizeof(Equipment) == 44, "Equipment");

typedef struct {
    uint32_t id : 28, owner : 4;
} Item; // owner: 0 in the bag, otherwise carrier row + 1

// Sheet of a character (104 bytes). Volatile fields are written and then read back until
// concordance.
typedef struct {
    uint8_t unknown0[4];
    int32_t fatigue; // +04: not zero, not Super Saiyan
    uint8_t unknown8[12];
    uint8_t form;                   // +14: FORMS line
    uint8_t attack;                 // +15
    int16_t hp, max_hp, ep, max_ep; // +16
    volatile uint16_t reserve;      // +1E: replaces the EP in bit 0 forms
    volatile uint16_t reserve2;     // +20: the same thing, bit 1 forms
    uint8_t unknown22[26];
    volatile int32_t equipment[4];                              // +3C: EQUIPMENT lines
    uint16_t strength, power, endurance, energy_defence, speed; // +4C
    uint8_t unknown56[18];
} Member;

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
    uint8_t active; // +0: character played
    uint8_t unknown1[1];
    uint8_t items[83]; // +2: quantities
    uint8_t unknown85[143];
    int32_t item_count;      // +228
    Item items_item250[250]; // +232
    uint8_t unknown1232[36];
    int32_t zenie; // +1268
    union {
        Member members[9];  // +1272
        Character party[8]; // +1272
    };
};
_Static_assert(sizeof(GameData) == 2208, "GameData");

typedef void (*Void1)(void *);
typedef void (*SetNumber)(void *, int);
typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;
typedef uint16_t Letter;

typedef struct {
    uint8_t flags, unknown1; // +00: FORM_...
    uint16_t name;           // +02: number in TEXTS
    uint8_t unknown4[18];
    uint8_t next, previous; // +16: shape where transformation leads, form of return
} Form;

typedef struct {
    int32_t count;
} Animation;
typedef struct {
    uint32_t unknown0;
    void *actor;
} Commands; // command sequence and its actor

typedef struct Actor {
    uintptr_t methods;         // +000
    int32_t depth;             // +004
    uint8_t flags, pad9[3];    // +008
    uint16_t tile, tile_bytes; // +00C
    uint8_t direction, frame;  // +010: 0 low, 1 high, 2 left, 3 right
    uint16_t timer;            // +012
    uint8_t unknown14[0x3C];
    const Animation *animation; // +050
    uint8_t unknown54[4];
    const void *sheet; // +058: chart
    uint8_t unknown5c[0x130];
    Commands commands; // +18C
    uint8_t unknown194[8];
    uint8_t foot_width, foot_height; // +19C: ground right-of-way
    int8_t foot_x, foot_y;
    Point place;    // +1A0: in 1/256 of pixel
    int32_t height; // +1A8
    uint8_t unknown1ac[32];
    int32_t vulnerable; // +1CC
} Actor;

typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;

typedef struct {
    uint8_t unknown0[24];
    Rect camera; // +18
    uint8_t unknown28[0x68];
    int32_t flying; // +90
    uint8_t unknown94[0x18];
    const uint32_t *shot_cells; // +AC: free boxes for shooting
} Display;

// Actor Manager: Only fields read here are named.
typedef struct Manager {
    uint8_t unknown0[0x610];
    struct {
        int32_t count;
        void *items[32];
    } requests; // +610: objects to create after a d
    uint8_t unknown694[0x564];
    struct Manager *paused; // +BF8: Hanging scene manager
} Manager;

typedef struct {
    uint8_t align, line_height;  // +00: 0 left, 1 centered, 2 right
    uint8_t shadow, colour;      // +02
    int32_t x, y;                // +04
    uintptr_t font;              // +0C
    Rect clip;                   // +10
    uintptr_t plot;              // +20: draw a letter
    uint8_t *pixels;             // +24
    int32_t width, height, size; // +28
} Canvas;

// Small window open on equipment: equip it, remove it from the door, put it down.
typedef struct {
    Screen screen;     // the choice, from 0, is screen.focus
    int32_t index, id; // +114: Place in bag and line of EQUIPMENT
    Image *select;     // +11C
    int32_t allowed;   // +120: the character played can wear it
    int32_t can_equip; // +124: it does not already carry it; first line presents
    int32_t worn;      // +128: someone is the door; second line is the door
    int32_t last;      // +12C: last line number
    const Item *item;  // +130
} EquipMenu;

typedef struct {
    int32_t strength, power, endurance, speed;
} Stats;
typedef struct {
    Item item;
    int32_t index;
} Choice; // index: place in the bag

// Equipment of a location, with the effect of each on the characteristics.
typedef struct {
    Screen screen;
    int32_t slot;              // +114
    Stats before, after;       // +118: with the object carried, with the object chosen
    int32_t scroll, cursor;    // +138
    Image *select, *up, *down; // +140
    void *hand;                // +14C
    int32_t count;             // +150
    Choice choices[250];       // +154
} EquipmentChoice;

typedef struct {
    Screen screen;
    int32_t slot;
} EquipmentScreen;

typedef struct {
    Screen screen;
    uintptr_t model;   // +114
    uint8_t before[4]; // +118
    uint32_t unknown11c;
} OptionsScreen;

// Ask the manager to put this equipment on the map.
typedef struct {
    uintptr_t methods; // 08049ABC
    int32_t wait;      // +04
    Point place;       // +08
    int32_t id;        // +10
} DropRequest;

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

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

enum { FORM_RESERVE = 1, FORM_RESERVE2 = 2, FORM_FUSION = 4 };
#define KEY_UP 64
#define KEY_DOWN 128
enum { LINE_EQUIP, LINE_UNEQUIP, LINE_DROP };

// What makes the window on the screen that opened it.
enum { MENU_EQUIPPED = 1, MENU_DROPPED, MENU_CLOSED, MENU_CANNOT_DROP };

#define ROWS 4

// Keyframes, then actions received by screens.
enum { IMAGE_A, IMAGE_B, IMAGE_UP, IMAGE_DOWN, IMAGE_L = 6, IMAGE_R };

enum { ACTION_A, ACTION_B, ACTION_UP, ACTION_DOWN, ACTION_L = 6, ACTION_R };

// Numbers in TEXTS.
enum {
    TEXT_OPTIONS = 2,
    TEXT_SELECT = 23,
    TEXT_CANCEL = 26,
    TEXT_INVENTORY = 33,
    TEXT_EQUIP = 36,
    TEXT_STR = 55,
    TEXT_POW = 58,
    TEXT_END = 61,
    TEXT_SPD = 64,
    TEXT_LEVEL_MET = 67,
    TEXT_LEVEL_LOW,
    TEXT_WORN_MARK = 69,
    TEXT_EQUIP_TO,
    TEXT_UNEQUIP_FROM,
    TEXT_DROP,
    TEXT_NOTHING,
};

#define KEYS ((const volatile Keys *)RAM_input)
#define OPTIONS ((const uint8_t *)RAM_options)
#define GAME ((GameData *)RAM_game)
#define DISPLAY ((const Display *)RAM_display)
#define ACTORS ((Manager *)RAM_actors)
#define STILL_COUNT (*(const int32_t *)RAM_still_count) // "fixed image" objects present
#define EFFECTS RAM_sound_effects                       // 03003898 + 0x5C4
#define TEXTS ((const Letter *const *)DATA_texts)
#define FONT DATA_font
#define DRAW_SHADOW (ROM_draw_letter_shadow | 1)
#define FORMS ((const Form *)DATA_forms)
#define EQUIPMENT ((const Equipment *)DATA_equipment)
#define MEMBER_COLOURS ((const uint8_t *)DATA_member_colours)
#define SOUND(n) (DATA_sound + 12 * (n))
#define SOUND_MOVE 39
#define SOUND_CHOOSE 40
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define COPY_BYTES(to, from, bytes)                                                                \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define FILL_WORDS(to, value, bytes)                                                               \
    CALL(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_words)(to, value, bytes)
#define PLAY(n)                                                                                    \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, SOUND(n), 64, 0)
#define FIRST_RESPONSE(manager, kind, m)                                                           \
    CALL(void *(*)(void *, int, void *), ROM_first_response)(manager, kind, m)
#define LARGEST_FREE(manager) CALL(int (*)(const void *), ROM_largest_free_tiles)(manager)
#define ACTOR_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds)(out, a)
#define MEMBER_LEVEL(m) CALL(int (*)(const Member *), ROM_member_level)(m)
#define REFRESH_MEMBER(m) CALL(void (*)(Member *), ROM_refresh_member)(m)
#define EQUIP(member, index, id)                                                                   \
    CALL(void (*)(GameData *, int, int, int), ROM_equip)(GAME, member, index, id)
#define UNEQUIP(member, slot)                                                                      \
    CALL(void (*)(GameData *, unsigned, unsigned), ROM_unequip)(GAME, member, slot)
#define REMOVE_ITEM_AT(index) CALL(void (*)(GameData *, int), ROM_remove_item_at)(GAME, index)
#define CHANGE_SCENE(s) CALL(Void1, ROM_change_scene)(s)
#define END_SCENE(result) CALL(void (*)(int), ROM_end_scene)(result)
#define RUN_SCENE(s) CALL(int (*)(void *), ROM_run_modal_scene)(s)
#define ADD(s, child) CALL(void (*)(void *, void *), ROM_menu_add)(s, child)
#define REMOVE(s, child) CALL(void (*)(void *, void *), ROM_menu_remove)(s, child)
#define CREATE_IMAGE                                                                               \
    CALL(Image *(*)(Image *, void *, int, int, int, int, int, int), ROM_create_key_button)
#define CREATE_LABEL                                                                               \
    CALL(void *(*)(void *, void *, int, int, const Letter *, int, int, uintptr_t), ROM_create_label)
#define CREATE_HAND(s) CALL(void *(*)(void *, void *), ROM_create_hand)(0, s)
#define CREATE_INVENTORY() CALL(void *(*)(void *), ROM_create_inventory)(0)
#define TEXT_WIDTH(font, text) CALL(int (*)(uintptr_t, const Letter *), ROM_text_width)(font, text)
#define NUMBER_CELLS(cells, map, first)                                                            \
    CALL(void (*)(const Rect *, uintptr_t, int), ROM_number_map_cells)(cells, map, first)
#define CREATE_CANVAS(c, width, height)                                                            \
    CALL(void (*)(Canvas *, int, int), ROM_create_canvas)(c, width, height)
#define DESTROY_CANVAS(c) CALL(void (*)(Canvas *, int), ROM_destroy_canvas)(c, 0)
#define SHOW_CANVAS(c, to) CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles)(c, to)
#define DRAW_BACKDROP(c) CALL(void (*)(Canvas *), ROM_draw_backdrop)(c)
#define DRAW_PAGE(s, c, title, children)                                                           \
    CALL(void (*)(void *, Canvas *, int, int), ROM_draw_menu_page)(s, c, title, children)
#define DRAW_CHILDREN(s, c) CALL(void (*)(void *, Canvas *), ROM_draw_menu_items)(s, c)
#define DRAW_UPRIGHT(c, x, top, bottom)                                                            \
    CALL(void (*)(Canvas *, int, int, int), ROM_draw_upright)(c, x, top, bottom)
#define DRAW_RULE(c, left, y, right)                                                               \
    CALL(void (*)(Canvas *, int, int, int), ROM_draw_rule)(c, left, y, right)
#define UNPACK(from, to) CALL(void (*)(const void *, void *), ROM_unpack_03d940)(from, to)
#define DRAW_ICON(c, pixels, area)                                                                 \
    CALL(void (*)(Canvas *, const void *, const Rect *), ROM_copy_rect_packed)(c, pixels, area)
#define DRAW_TEXT(c, text) CALL(void (*)(Canvas *, const Letter *), ROM_draw_text)(c, text)
#define PRINT(c, ...) CALL(void (*)(Canvas *, const Letter *, ...), ROM_draw_format)(c, __VA_ARGS__)
#define DRAW_WRAPPED(c, width, text)                                                               \
    CALL(void (*)(Canvas *, int, const Letter *), ROM_draw_wrapped)(c, width, text)
#define DRAW_FITTED(c, width, text)                                                                \
    CALL(void (*)(Canvas *, int, const Letter *), ROM_draw_fitted)(c, width, text)

// Write a protected value: the original starts again until the rereading returns.
#define STORE(field, new)                                                                          \
    do {                                                                                           \
        __typeof__(field) v_ = (new);                                                              \
        do                                                                                         \
            field = v_;                                                                            \
        while (field != v_);                                                                       \
    } while (0)

#define DISPCNT (*(volatile uint16_t *)IO_DISPCNT)
#define WINDOW_CONTROL (*(volatile uint16_t *)IO_BG0CNT)
#define WINDOW_LAYER 0x100
#define COLOUR_NORMAL 2
#define COLOUR_CHOSEN 6
#define COLOUR_DISABLED 117
#define KEY_START 8
#define SOUNDS ((const uint8_t(*)[12])DATA_sound)

// Numbers in TEXTS.
enum {
    TEXT_STATUS = 28,
    TEXT_JOURNAL = 30,
    TEXT_SUPPLIES = 34,
    TEXT_STORY_ITEMS = 35,
    TEXT_NO_SUPPLIES = 75,
    TEXT_NO_STORY_ITEMS = 76,
    TEXT_SKILL_LEVEL = 151,
    TEXT_QUANTITY = 157
};

// Images of buttons created by create_image, then actions received by screens.
enum { IMAGE_LEFT = 4, IMAGE_RIGHT = 5 };

#define DRAW_BAR(c, x, top, bottom)                                                                \
    CALL(void (*)(Canvas *, int, int, int), ROM_draw_upright)(c, x, top, bottom)
#define SHOW_CANVAS_B(c)                                                                           \
    CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles)(c, (MEM_VRAM + 0x40))
#define DRAW_FRAME(s, c, title, children)                                                          \
    CALL(void (*)(void *, Canvas *, int, int), ROM_draw_menu_page)(s, c, title, children)
#define REFRESH_CHARACTER(c) CALL(void (*)(Character *), ROM_refresh_member)(c)
#define CREATE_EQUIPMENT_CHOICE(slot)                                                              \
    CALL(void *(*)(void *, int), ROM_create_equipment_choice)(0, slot)
void *create_hand(Hand *h, void *screen);
void *create_hand(Hand *h, void *screen);
Inventory *create_inventory(Inventory *s);
Inventory *create_inventory(Inventory *s);
void preview_equipment(EquipmentChoice *s);
void refill_equipment_choice(EquipmentChoice *s);
EquipMenu *create_equip_menu(EquipMenu *s, int index, int id);

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

// Middle of the right-of-way to the ground.
ALWAYS Point ground_centre(const Actor *a) {
    Rect r;
    ACTOR_BOUNDS(&r, a);
    return centre(&r);
}

ALWAYS Member *active_member(void) { return &GAME->members[GAME->active]; }

ALWAYS void clear_screen(Screen *s, uintptr_t methods) {
    s->methods = TABLE_Menu;
    s->count = 0;
    s->focus = 0;
    s->pushed = 0;
    s->drawn = 0;
    s->methods = methods;
}

ALWAYS Image *add_image(void *s, int image, int x, int y, int action, int repeats) {
    Image *i = CREATE_IMAGE(0, s, image, x, y, action, 1, repeats);
    ADD(s, i);
    return i;
}

ALWAYS void add_label(void *s, int x, int y, const Letter *text, int colour, int align) {
    ADD(s, CREATE_LABEL(0, s, x, y, text, colour, align, FONT));
}

// Reminders "A Select" and "B Cancel".
ALWAYS void add_select_cancel(void *s, Image **select, int y) {
    const Letter *cancel = TEXTS[TEXT_CANCEL], *choose = TEXTS[TEXT_SELECT];
    *select = CREATE_IMAGE(0, s, IMAGE_A, 12, y, ACTION_A, 1, 0);
    ADD(s, *select);
    add_label(s, 28, y + 12, choose, 5, 0);
    int x = TEXT_WIDTH(FONT, choose) + 30;
    add_image(s, IMAGE_B, x, y, ACTION_B, 0);
    add_label(s, x + 16, y + 12, cancel, 5, 0);
}

ALWAYS int can_wear(const Member *m, const Equipment *e) {
    return MEMBER_LEVEL(m) >= e->level && !(FORMS[m->form].flags & FORM_FUSION);
}

// Line chosen, counting those missing.
ALWAYS int chosen_line(const EquipMenu *s) {
    int line = s->screen.focus;
    if (!s->can_equip)
        line++;
    if (!s->worn && line >= LINE_UNEQUIP)
        line++;
    return line;
}

ALWAYS void start_text(Canvas *c, int align) {
    c->font = FONT;
    c->align = align;
    c->shadow = 1;
    c->plot = DRAW_SHADOW;
}

ALWAYS void move_to(Canvas *c, int x, int y) {
    c->x = x;
    c->y = y;
}

// Place the object at the player's feet, on the suspended card; refused in flight, or if there is
// a lack of space.
ALWAYS int drop_item(EquipMenu *s) {
    Manager *map = ACTORS->paused;
    const Actor *player = FIRST_RESPONSE(map, 9, 0);
    if (DISPLAY->flying || !player || map->requests.count + STILL_COUNT >= 8 ||
        LARGEST_FREE(map) < 256)
        return 0;
    map = ACTORS->paused;
    Point p = ground_centre(player);
    int id = s->id;
    DropRequest *r = ALLOCATE(sizeof *r);
    if (r) {
        r->wait = 1;
        r->methods = TABLE_DropRequest;
        r->place = p;
        r->id = id;
    }
    map->requests.items[map->requests.count++] = r;
    REMOVE_ITEM_AT(s->index);
    return 1;
}

ALWAYS void read_stats(Stats *out, const Member *m) {
    out->strength = m->strength;
    out->power = m->power;
    out->endurance = m->endurance;
    out->speed = m->speed;
}

ALWAYS void add_choice(EquipmentChoice *s, int index) {
    Choice *c = &s->choices[s->count++];
    c->item = GAME->items_item250[index];
    c->index = index;
}

// Three texts are as follows: unchanged value, better, less good.
ALWAYS void draw_stat(Canvas *c, int y, int text, int before, int after) {
    move_to(c, 175, y);
    PRINT(c, TEXTS[text + (after == before ? 0 : after > before ? 1 : 2)], after);
}

// A line from the list; the cursor line also shows its description at the bottom of the screen.
ALWAYS void draw_choice(EquipmentChoice *s, Canvas *c, const Member *m, int row) {
    uint8_t pixels[256];
    const Choice *choice = &s->choices[s->scroll + row];
    const Equipment *e = &EQUIPMENT[choice->item.id];
    if (s->cursor == s->scroll + row) {
        c->colour = COLOUR_NORMAL;
        move_to(c, 19, 106);
        c->line_height = 12;
        DRAW_WRAPPED(c, 204, TEXTS[e->description]);
        c->colour = MEMBER_LEVEL(m) >= e->level ? COLOUR_CHOSEN : COLOUR_DISABLED;
    } else {
        c->colour = MEMBER_LEVEL(m) >= e->level ? COLOUR_NORMAL : COLOUR_DISABLED;
    }
    int top = row * 16 + 28;
    Rect area = {16, top, 32, top + 16};
    UNPACK(e->icon.pixels, pixels);
    DRAW_ICON(c, pixels, &area);
    move_to(c, 34, row * 16 + 40);
    const Letter *name = TEXTS[e->name];
    if (!choice->item.owner) {
        DRAW_FITTED(c, 122, name);
        return;
    }
    DRAW_FITTED(c, 122 - TEXT_WIDTH(c->font, TEXTS[TEXT_WORN_MARK]), name);
    c->colour = MEMBER_COLOURS[choice->item.owner - 1]; // the "E" takes the colour of the bearer
    DRAW_TEXT(c, TEXTS[TEXT_WORN_MARK]);
}

ALWAYS EquipmentScreen *new_equipment_screen(int slot) {
    EquipmentScreen *e = ALLOCATE(sizeof *e);
    if (e) {
        clear_screen(&e->screen, TABLE_Equipment);
        e->slot = slot;
    }
    return e;
}

// After the abandonment of an object: the list is redone, the cursor remains in its bounds.
ALWAYS void forget_chosen(EquipmentChoice *s) {
    int after = --s->count - s->cursor;
    if (after)
        COPY_BYTES(&s->choices[s->cursor], &s->choices[s->cursor + 1], after * sizeof(Choice));
    refill_equipment_choice(s);
    int count = s->count;
    if (count <= s->cursor)
        s->cursor--;
    if (count) {
        preview_equipment(s);
        return;
    }
    REMOVE(s, s->up);
    REMOVE(s, s->down);
    REMOVE(s, s->hand);
    s->select->enabled = 0;
}

ALWAYS int choose_equipment(EquipmentChoice *s) {
    if (!s->count)
        return 0;
    PLAY(SOUND_CHOOSE);
    Choice *c = &s->choices[s->cursor];
    switch (RUN_SCENE(create_equip_menu(0, c->index, c->item.id))) {
    case MENU_EQUIPPED:
        CHANGE_SCENE(new_equipment_screen(s->slot));
        return 1;
    case MENU_DROPPED:
        forget_chosen(s);
        break;
    case MENU_CLOSED:
        // Also after "B Cancel": the holder is then forgotten in this list, not in the bag.
        if ((int)c->item.owner - 1 == GAME->active) {
            CHANGE_SCENE(new_equipment_screen(s->slot));
        } else {
            c->item.owner = 0;
            s->screen.drawn = 0;
        }
        break;
    case MENU_CANNOT_DROP: {
        Screen *warning = ALLOCATE(sizeof *warning);
        if (warning)
            clear_screen(warning, TABLE_CannotDrop);
        RUN_SCENE(warning);
        s->screen.drawn = 0;
        break;
    }
    }
    return 0;
}

ALWAYS void move_choice(EquipmentChoice *s, int by) {
    PLAY(SOUND_MOVE);
    s->cursor += by;
    preview_equipment(s);
    s->screen.drawn = 0;
}

ALWAYS void clear_screen_b(Screen *s, uintptr_t methods) {
    s->methods = methods;
    s->count = 0;
    s->focus = 0;
    s->pushed = 0;
    s->drawn = 0;
}

// Reminders "A Select" and "B Cancel" at the bottom left.
ALWAYS void add_select_cancel_b(void *s) {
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

ALWAYS void draw_value(Canvas *c, int y, int text, int value) {
    c->x = 175;
    c->y = y;
    PRINT(c, TEXTS[text], value);
}

// 08016CE8
void open_equipment(EquipmentScreen *s) {
    add_select_cancel_b(s);
    add_neighbours(s, TEXT_INVENTORY, TEXT_OPTIONS);
    ADD(s, create_hand(0, s));
}

// 08016E36
int equipment_cursor(const EquipmentScreen *s, Point *out) {
    out->y = s->slot * 16 + 36;
    out->x = 18;
    return 1;
}

// 08016E4A
void draw_equipment(EquipmentScreen *s) {
    Canvas c;
    uint8_t pixels[256];
    CREATE_CANVAS(&c, 240, 160);
    DRAW_FRAME(s, &c, TEXT_EQUIP, 1);
    DRAW_BAR(&c, 165, 33, 86);
    DRAW_RULE(&c, 16, 94, 224);
    Character *who = &GAME->party[GAME->active];
    REFRESH_CHARACTER(who);
    c.font = FONT;
    c.align = 0;
    c.shadow = 1;
    c.plot = DRAW_SHADOW;
    draw_value(&c, 45, TEXT_STR, who->strength);
    draw_value(&c, 57, TEXT_POW, who->power);
    draw_value(&c, 69, TEXT_END, who->endurance);
    draw_value(&c, 81, TEXT_SPD, who->speed);
    for (int i = 0; i < 4; i++) {
        const Equipment *e = &EQUIPMENT[who->equipment[i]];
        c.x = 34;
        c.y = i * 16 + 40;
        DRAW_FITTED(&c, 122, TEXTS[e->name]);
        Rect area = {16, i * 16 + 28, 32, i * 16 + 44};
        UNPACK(e->icon.pixels, pixels);
        DRAW_ICON(&c, pixels, &area);
        if (s->slot == i) {
            c.x = 19;
            c.y = 106;
            c.line_height = 12;
            DRAW_WRAPPED(&c, 204, TEXTS[e->description]);
        }
    }
    SHOW_CANVAS_B(&c);
    DESTROY_CANVAS(&c);
}

// 08016FC4
int equipment_action(EquipmentScreen *s, void *sender, int action) {
    switch (action) {
    case ACTION_A:
        PLAY(SOUND_CHOOSE);
        CHANGE_SCENE(CREATE_EQUIPMENT_CHOICE(s->slot));
        return 1;
    case ACTION_B:
        PLAY(SOUND_CHOOSE);
        END_SCENE(1);
        return 1;
    case ACTION_L:
        PLAY(SOUND_CHOOSE);
        CHANGE_SCENE(create_inventory(0));
        return 1;
    case ACTION_R: {
        PLAY(SOUND_CHOOSE);
        OptionsScreen *o = ALLOCATE(sizeof *o);
        if (o) {
            clear_screen_b(&o->screen, TABLE_Options);
            o->model = DATA_in_journal_action;
            for (int i = 0; i < 4; i++)
                o->before[i] = OPTIONS[i];
        }
        CHANGE_SCENE(o);
        return 1;
    }
    }
    return 0;
}

// 08017078
int equipment_input(EquipmentScreen *s) {
    if (KEYS->pressed & KEY_START) {
        PLAY(SOUND_CHOOSE);
        return 1;
    }
    if (KEYS->pressed & KEY_UP) {
        PLAY(SOUND_MOVE);
        s->slot = (s->slot + 3) & 3;
        s->screen.drawn = 0;
    }
    if (KEYS->pressed & KEY_DOWN) {
        PLAY(SOUND_MOVE);
        s->slot = (s->slot + 1) & 3;
        s->screen.drawn = 0;
    }
    return 0;
}

// 0801D0A8
EquipMenu *create_equip_menu(EquipMenu *s, int index, int id) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    clear_screen(&s->screen, TABLE_EquipMenu);
    s->item = &GAME->items_item250[index];
    s->index = index;
    s->id = id;
    s->allowed = can_wear(active_member(), &EQUIPMENT[id]);
    s->can_equip = (int)s->item->owner - 1 != GAME->active;
    s->worn = s->item->owner != 0;
    s->last = s->can_equip + s->worn;
    return s;
}

// 0801D15C
void open_equip_menu(EquipMenu *s) {
    add_select_cancel(s, &s->select, 68);
    ADD(s, CREATE_HAND(s));
    FILL_WORDS((MEM_VRAM + 0xf800), 0, 0x800);
    FILL_WORDS((MEM_VRAM + 0x9640), 0, 0x4800);
    Rect cells = {3, 5, 27, 17};
    NUMBER_CELLS(&cells, (MEM_VRAM + 0xf800), 0x259);
    WINDOW_CONTROL = 0x1F83;
    DISPCNT |= WINDOW_LAYER;
}

// 0801D25C
void close_equip_menu(EquipMenu *s) {
    DISPCNT &= ~WINDOW_LAYER;
    if (s)
        METHOD(SetNumber, s, 0)(s, 1);
}

// 0801D27C
int equip_menu_cursor(const EquipMenu *s, Point *out) {
    out->y = s->screen.focus * 12 + 31;
    out->x = 18;
    return 1;
}

// 0801D294
void draw_equip_menu(EquipMenu *s) {
    Canvas c;
    uint8_t pixels[256];
    CREATE_CANVAS(&c, 192, 96);
    DRAW_BACKDROP(&c);
    start_text(&c, 0);
    c.colour = 5;
    const Equipment *e = &EQUIPMENT[s->id];
    UNPACK(e->icon.pixels, pixels);
    DRAW_ICON(&c, pixels, (const Rect *)DATA_in_draw_equip_menu_71e9c8);
    move_to(&c, 34, 19);
    DRAW_TEXT(&c, TEXTS[e->name]);
    int line = chosen_line(s);
    const Point *corner = (const Point *)DATA_in_draw_equip_menu_71e9c0; // 18, 34
    int x = corner->x, y = corner->y;
    if (s->can_equip) {
        move_to(&c, x, y);
        c.colour = !s->allowed          ? COLOUR_DISABLED
                   : line == LINE_EQUIP ? COLOUR_CHOSEN
                                        : COLOUR_NORMAL;
        PRINT(&c, TEXTS[TEXT_EQUIP_TO], TEXTS[FORMS[active_member()->form].name]);
        y += 12;
    }
    if (s->worn) {
        move_to(&c, x, y);
        c.colour = line == LINE_UNEQUIP ? COLOUR_CHOSEN : COLOUR_NORMAL;
        PRINT(&c, TEXTS[TEXT_UNEQUIP_FROM],
              TEXTS[FORMS[GAME->members[(int)s->item->owner - 1].form].name]);
        y += 12;
    }
    move_to(&c, x, y);
    c.colour = line == LINE_DROP ? COLOUR_CHOSEN : COLOUR_NORMAL;
    DRAW_TEXT(&c, TEXTS[TEXT_DROP]);
    DRAW_CHILDREN(s, &c);
    SHOW_CANVAS(&c, (MEM_VRAM + 0x9640));
    DESTROY_CANVAS(&c);
}

// 0801D420
int equip_menu_action(EquipMenu *s, void *element, int action) {
    (void)element;
    if (action == ACTION_B) {
        PLAY(SOUND_CHOOSE);
        END_SCENE(MENU_CLOSED);
        return 1;
    }
    if (action != ACTION_A)
        return 0;
    PLAY(SOUND_CHOOSE);
    switch (chosen_line(s)) {
    case LINE_EQUIP:
        if (!s->allowed)
            return 0;
        EQUIP(GAME->active, s->index, s->id);
        END_SCENE(MENU_EQUIPPED);
        return 1;
    case LINE_UNEQUIP: {
        Item item = *s->item;
        UNEQUIP(item.owner - 1, EQUIPMENT[item.id].slot);
        END_SCENE(MENU_CLOSED);
        return 1;
    }
    case LINE_DROP:
        END_SCENE(drop_item(s) ? MENU_DROPPED : MENU_CANNOT_DROP);
        return 1;
    }
    return 0;
}

// 0801D576
int equip_menu_input(EquipMenu *s) {
    if (KEYS->pressed & KEY_UP) {
        PLAY(SOUND_MOVE);
        if (--s->screen.focus < 0)
            s->screen.focus = s->last;
        s->screen.drawn = 0;
    }
    if (KEYS->pressed & KEY_DOWN) {
        PLAY(SOUND_MOVE);
        if (++s->screen.focus > s->last)
            s->screen.focus = 0;
        s->screen.drawn = 0;
    }
    return 0;
}

// 0801D5F8
void preview_equipment(EquipmentChoice *s) {
    Member *m = active_member();
    int worn = m->equipment[s->slot];
    if (s->count)
        STORE(m->equipment[s->slot], s->choices[s->cursor].item.id);
    REFRESH_MEMBER(m);
    STORE(m->equipment[s->slot], worn);
    read_stats(&s->after, m);
}

// 0801D674
EquipmentChoice *create_equipment_choice(EquipmentChoice *s, int slot) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    clear_screen(&s->screen, TABLE_EquipmentChoice);
    s->count = 0;
    s->slot = slot;
    Member *m = active_member();
    REFRESH_MEMBER(m);
    read_stats(&s->before, m);
    read_stats(&s->after, m);
    s->cursor = 0;
    for (int i = 0; i < GAME->item_count; i++) {
        Item item = GAME->items_item250[i];
        if (EQUIPMENT[item.id].slot != s->slot)
            continue;
        if ((int)item.owner - 1 == GAME->active)
            s->cursor = s->count;
        add_choice(s, i);
    }
    s->scroll = s->cursor - 2;
    if (s->scroll < 0)
        s->scroll = 0;
    preview_equipment(s);
    return s;
}

// 0801D798
void open_equipment_choice(EquipmentChoice *s) {
    add_select_cancel(s, &s->select, 132);
    add_image(s, IMAGE_L, 8, 8, ACTION_L, 0);
    add_image(s, IMAGE_R, 208, 8, ACTION_R, 0);
    add_label(s, 34, 20, TEXTS[TEXT_INVENTORY], 2, 0);
    add_label(s, 206, 20, TEXTS[TEXT_OPTIONS], 2, 2);
    if (!s->count) {
        s->up = 0;
        s->down = 0;
        s->select->enabled = 0;
        return;
    }
    s->up = add_image(s, IMAGE_UP, 158, 30, ACTION_UP, 1);
    s->down = add_image(s, IMAGE_DOWN, 158, 75, ACTION_DOWN, 1);
    s->hand = CREATE_HAND(s);
    ADD(s, s->hand);
}

// 0801D970
int equipment_choice_cursor(const EquipmentChoice *s, Point *out) {
    out->y = (s->cursor - s->scroll) * 16 + 36;
    out->x = 18;
    return 1;
}

// 0801D988
void draw_equipment_choice(EquipmentChoice *s) {
    Canvas c;
    CREATE_CANVAS(&c, 240, 160);
    DRAW_PAGE(s, &c, TEXT_EQUIP, 0);
    if (!s->count) {
        start_text(&c, 1);
        move_to(&c, 120, 88);
        c.colour = COLOUR_NORMAL;
        DRAW_TEXT(&c, TEXTS[TEXT_NOTHING]);
    } else {
        s->up->enabled = s->cursor > 0;
        s->down->enabled = s->count - 1 > s->cursor;
        DRAW_UPRIGHT(&c, 165, 45, 75);
        DRAW_RULE(&c, 16, 94, 224);
        Member *m = active_member();
        REFRESH_MEMBER(m);
        start_text(&c, 0);
        draw_stat(&c, 40, TEXT_STR, s->before.strength, s->after.strength);
        draw_stat(&c, 52, TEXT_POW, s->before.power, s->after.power);
        draw_stat(&c, 64, TEXT_END, s->before.endurance, s->after.endurance);
        draw_stat(&c, 76, TEXT_SPD, s->before.speed, s->after.speed);
        const Equipment *chosen = &EQUIPMENT[s->choices[s->cursor].item.id];
        move_to(&c, 175, 88);
        int level = chosen->level;
        PRINT(&c, TEXTS[MEMBER_LEVEL(m) >= level ? TEXT_LEVEL_MET : TEXT_LEVEL_LOW], level);
        if (s->scroll < s->cursor - (ROWS - 1))
            s->scroll = s->cursor - (ROWS - 1);
        if (s->scroll > s->cursor)
            s->scroll = s->cursor;
        for (int row = 0; row < ROWS && s->scroll + row < s->count; row++)
            draw_choice(s, &c, m, row);
    }
    DRAW_CHILDREN(s, &c);
    SHOW_CANVAS(&c, (MEM_VRAM + 0x40));
    DESTROY_CANVAS(&c);
}

// 0801DC80
void refill_equipment_choice(EquipmentChoice *s) {
    s->count = 0;
    for (int i = 0; i < GAME->item_count; i++)
        if (EQUIPMENT[GAME->items_item250[i].id].slot == s->slot)
            add_choice(s, i);
}

// 0801DCD4
int equipment_choice_action(EquipmentChoice *s, void *element, unsigned action) {
    (void)element;
    switch (action) {
    case ACTION_A:
        return choose_equipment(s);
    case ACTION_B:
        PLAY(SOUND_CHOOSE);
        CHANGE_SCENE(new_equipment_screen(s->slot));
        return 1;
    case ACTION_UP:
        if (s->cursor)
            move_choice(s, -1);
        return 0;
    case ACTION_DOWN:
        if (s->count - 1 > s->cursor)
            move_choice(s, 1);
        return 0;
    case ACTION_L:
        PLAY(SOUND_CHOOSE);
        CHANGE_SCENE(CREATE_INVENTORY());
        return 1;
    case ACTION_R: {
        PLAY(SOUND_CHOOSE);
        OptionsScreen *o = ALLOCATE(sizeof *o);
        if (o) {
            clear_screen(&o->screen, TABLE_Options);
            o->model = DATA_in_journal_action;
            for (int i = 0; i < 4; i++)
                o->before[i] = OPTIONS[i];
        }
        CHANGE_SCENE(o);
        return 1;
    }
    }
    return 0;
}
