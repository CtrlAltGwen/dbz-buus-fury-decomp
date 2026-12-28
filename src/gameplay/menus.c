// Text menus and settings.
#include "../addresses.h"
#include <stdint.h>

typedef struct Canvas Canvas;
typedef struct Menu Menu;
typedef struct Screen Screen;

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

// Drawing canvas (52 bytes).
struct Canvas {
    uint8_t align;       // +0: alignment: 0 left, 1 centre, 2 right
    uint8_t line_height; // +1: alignment: 0 left, 1 center, 2 right
    uint8_t shadow;      // +2: alignment: 0 left, 1 center, 2 right
    uint8_t colour;      // +3: alignment: 0 left, 1 centre, 2 right
    int32_t x;           // +4
    int32_t y;           // +8
    uintptr_t font;      // +12
    Rect clip;           // +16
    uintptr_t draw;      // +32: drawing of a letter
    uint8_t *pixels;     // +36
    int32_t width;       // +40
    int32_t height;      // +44
    int32_t size;        // +48
};
_Static_assert(sizeof(Canvas) == 52, "Canvas");

typedef void (*Void1)(void *);
typedef void (*Void2)(void *, uintptr_t);
typedef int (*Int1)(void *);
typedef int (*Int2)(void *, uintptr_t);
typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    uint16_t pad0, held, pressed;
} Input;
typedef struct {
    int32_t count;
    void *items[];
} List;

// Sets, saved with their sum of control.
typedef struct {
    uint8_t text_speed, effects, music, unknown3;
} Options;

typedef struct {
    Options options;
    uint32_t sum;
} SavedOptions;

typedef struct {
    uintptr_t methods;
    Menu *menu;
    int32_t active; // +08
} MenuButton;       // 3C bytes, 08013E64

struct Menu {
    uintptr_t methods;
    List list;        // +04
    void *items[64];  // +08
    void *grabbed;    // +108: element that receives keys alone
    int32_t selected; // +10C
    int32_t drawn;    // +110: 0 asks again for the drawing
    // Settings screen (0804A430).
    uintptr_t settings;  // +114: second object, the settings seen by the gauges
    Options before;      // +118: settings at opening
    MenuButton *confirm; // +11C
};

typedef struct {
    uintptr_t methods;
    Menu *menu;
    int32_t index;                 // +08: ranking among the choices
    int32_t up, down, left, right; // +0C: neighboring choices, negative if there is no
    const uint16_t *text;          // +1C
    int32_t x, y;                  // +20
    int32_t value;                 // +28: transmitted to the menu when valid
    uint8_t align;                 // +2C
} MenuLabel;

typedef struct {
    uintptr_t methods;
    Menu *menu;
    int32_t index; // +08
    void *
        settings; // +0C: +0 read(n), +4 write(n, value), +8 extended(n), +C maximum(n), +10 minimum(n)
    int32_t x, y, width; // +10
    int32_t setting;     // +1C: setting number
} MenuGauge;

// Element screen (276 bytes).
struct Screen {
    uintptr_t methods;
    int32_t count;   // +4
    void *items[64]; // +8
    void *focus;     // +0x108: pressed element, which receives keys alone
    int32_t choice;  // +0x10C: row of the selected element
    int32_t drawn;   // +0x110: 0 asks for a new drawing
};

// Element of a screen connected to its neighbours; -1: none.
typedef struct {
    uintptr_t methods;
    Screen *screen;                // +4
    int32_t index;                 // +8
    int32_t up, down, left, right; // +12
} Element;

#define FN(type, address) ((type)((address) | 1))

// The methods are arranged in offsets relative to the beginning of their table.
static inline uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const int32_t *)(table + offset);
}

#define CALL0(object, offset) ((Int1)method(object, offset))(object)
enum { KEY_A = 1, KEY_SELECT = 4, KEY_START = 8, KEY_RIGHT = 16, KEY_LEFT = 32 };
#define INPUT ((const Input *)RAM_input)
#define SOUND RAM_sound
#define EEPROM ((void *)RAM_eeprom)
#define OPTIONS ((Options *)RAM_options)
#define TEXTS ((const uint16_t *const *)DATA_texts)
#define TEXT_FONT DATA_font
#define HELP_FONT DATA_button_font
#define TITLE_FONT DATA_title_font
#define SOUND_MOVE DATA_sound_move
#define SOUND_OPEN DATA_sound_open
#define ALLOCATE FN(void *(*)(uint32_t), ROM_allocate_block)
#define RUN_SCENE FN(Int1, ROM_run_modal_scene)
#define CHANGE_SCENE FN(Void1, ROM_change_scene)
#define DIVIDE FN(int (*)(int, int), ROM_divide) // divider, dividend
#define FILL_BYTES FN(void (*)(uint8_t *, int, int), ROM_fill_bytes)
#define COPY FN(void (*)(void *, const void *, uint32_t), ROM_copy_words)
#define COPY_CELLS FN(void (*)(void *, const void *, uint32_t), ROM_copy_halves)
#define CHECKSUM FN(uint32_t (*)(const void *, int), ROM_save_checksum)
#define SUM_BASE 0x12345678
#define SET_EFFECTS_VOLUME FN(void (*)(uintptr_t, int), ROM_set_effects_volume)
#define SET_MUSIC_VOLUME FN(void (*)(uintptr_t, int), ROM_set_music_volume)
#define PRINT FN(void (*)(Canvas *, const uint16_t *), ROM_draw_text)
#define TEXT_WIDTH FN(int (*)(uintptr_t, const uint16_t *), ROM_text_width)
#define INIT_MENU_ITEM FN(void (*)(void *, Menu *, int, int, int, int, int), ROM_init_element)
#define LABEL_METHODS TABLE_MenuLabel
#define CREATE_BUTTON                                                                              \
    FN(MenuButton *(*)(void *, Menu *, int, int, int, int, int, int), ROM_create_key_button)
#define CREATE_CAPTION                                                                             \
    FN(void *(*)(void *, Menu *, int, int, const uint16_t *, int, int, uintptr_t), ROM_create_label)
#define INLINE static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))
#define KEYS RAM_input
#define FILL CALL(void (*)(void *, int, unsigned), ROM_fill_words)
#define PLAY_EFFECT CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)
#define PRESSED (*(const volatile uint16_t *)(KEYS + 4))
enum { PAD_RIGHT = 0x10, PAD_LEFT = 0x20, PAD_UP = 0x40, PAD_DOWN = 0x80 };

static void play(uintptr_t sample) {
    FN(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(SOUND + 0x5c4, sample, 64, 0);
}

static void destroy(void *object) {
    if (object)
        ((Void2)method(object, 0))(object, 1);
}

static MenuLabel *new_label(MenuLabel *l, Menu *menu, int index, int up, int down, int left,
                            int right, const uint16_t *text, int x, int y, int value, int align) {
    INIT_MENU_ITEM(l, menu, index, up, down, left, right);
    l->methods = LABEL_METHODS;
    l->value = value;
    l->text = text;
    l->x = x;
    l->y = y;
    l->align = align;
    return l;
}

static int change_setting(MenuGauge *g, int value) {
    play(SOUND_MOVE);
    ((void (*)(void *, int, int))method(g->settings, 4))(g->settings, g->setting, value);
    g->menu->drawn = 0;
    return 1;
}

// Method of offsets relative to the beginning of their table.
INLINE uintptr_t method_b(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const uintptr_t *)(table + offset);
}

// Damier colors 1 and 48.
INLINE void checker_rows(const Canvas *c, uint8_t *row, int width, int height) {
    uint32_t colours = 0x01010101;
    for (int y = 0; y != height; y++) {
        FILL(row, colours, width);
        row += c->width;
        colours ^= 0x31313131;
    }
}

// 08004F1C.
void fill_stripes(const Canvas *c, int x, int y, int width, int height) {
    checker_rows(c, c->pixels + c->width * y + x, width, height);
}

// 08004F50
void draw_frame(const Canvas *c, const Rect *r) {
    int width = r->right - r->left, height = r->bottom - r->top;
    uint8_t *top = c->pixels + r->top * c->width + r->left;
    uint8_t *left = top, *right = top + width - 5;
    for (int y = 0; y < 3 || y < height; y++) {
        *(uint32_t *)left = 0x013f6e1d;
        *(uint16_t *)(left + 4) = 0x3001;
        right[0] = 48;
        *(uint32_t *)(right + 1) = 0x3f6e1d01;
        if (y >= 3) { // shadow to the right
            *(uint16_t *)(right + 5) = 0x0101;
            right[7] = 1;
        }
        left += c->width;
        right += c->width;
    }
    uint8_t *p = top;
    FILL_BYTES(p, 29, width);
    p += c->width;
    FILL_BYTES(p + 1, 110, width - 2);
    p += c->width;
    FILL_BYTES(p + 2, 63, width - 4);
    p += c->width;
    FILL_BYTES(p + 3, 1, width - 6);
    p += c->width;
    FILL_BYTES(p + 3, 1, width - 6);
    p += c->width;
    FILL_BYTES(p + 5, 48, width - 10);
    p += c->width * (height - 10);
    FILL_BYTES(p + 5, 48, width - 10);
    p += c->width;
    FILL_BYTES(p + 3, 1, width - 6);
    p += c->width;
    FILL_BYTES(p + 2, 29, width - 4);
    p += c->width;
    FILL_BYTES(p + 1, 110, width - 2);
    p += c->width;
    FILL_BYTES(p, 63, width);
    for (int i = 0; i < 3; i++) { // shadow down
        p += c->width;
        FILL_BYTES(p + 3, 1, width);
    }
}

// 08005096
void draw_backdrop(Canvas *c) {
#define FILL_RECT CALL(void (*)(Canvas *, const Rect *, int), ROM_fill_rect)
    Rect r = {0, 0, 8, c->height - 8};
    FILL_RECT(c, &r, 0);
    r = (Rect){c->width - 8, 0, c->width, c->height - 8};
    FILL_RECT(c, &r, 0);
    r = (Rect){0, c->height - 8, c->width, c->height};
    FILL_RECT(c, &r, 0);
    checker_rows(c, c->pixels + c->width * 4 + 12, c->width - 24, c->height - 16);
    r = (Rect){8, 0, c->width - 8, c->height - 8};
    draw_frame(c, &r);
}

// 08005154
void draw_rule(const Canvas *c, int left, int y, int right) {
    int width = right - left;
    uint8_t *p = c->pixels + c->width * y + left;
    p[0] = 47;
    FILL_BYTES(p + 1, 48, width - 2);
    p[width - 1] = 49;
    FILL_BYTES(p - c->width + 1, 47, width - 2);
    FILL_BYTES(p + c->width + 1, 49, width - 2);
}

// 080051B0
void draw_upright(const Canvas *c, int x, int top, int bottom) {
    uint8_t *p = c->pixels + c->width * top + x;
    p[0] = 47;
    p += c->width - 1;
    for (int n = bottom - top - 2; n; n--) {
        p[0] = 47;
        p[1] = 48;
        p[2] = 49;
        p += c->width;
    }
    p[1] = 49;
}

// 08005FA8
void take_focus(Element *e) { e->screen->focus = e; }

// 08005FB2.
void release_focus(Element *e) { e->screen->focus = 0; }

// 08005FBE.
Element *init_element(Element *e, Screen *screen, int index, int up, int down, int left,
                      int right) {
    e->screen = screen;
    e->methods = TABLE_ActiveElement;
    e->index = index;
    e->up = up;
    e->down = down;
    e->left = left;
    e->right = right;
    return e;
}

// 08005FD4
int press_element(Element *e) {
    if (e->screen->choice == e->index) {
        unsigned keys = PRESSED;
        int next = keys & PAD_UP && e->up >= 0         ? e->up
                   : keys & PAD_DOWN && e->down >= 0   ? e->down
                   : keys & PAD_LEFT && e->left >= 0   ? e->left
                   : keys & PAD_RIGHT && e->right >= 0 ? e->right
                                                       : -1;
        if (next >= 0) {
            PLAY_EFFECT(SOUND + 0x5c4, DATA_sound_move, 64, 0);
            e->screen->choice = next;
            e->screen->drawn = 0;
            return 1;
        }
    }
    return ((int (*)(Element *))method_b(e, 24))(e);
}

// 080060A8
MenuLabel *create_menu_label(MenuLabel *l, Menu *menu, int index, int up, int down, int left,
                             int right, int text, int x, int y, int value, int align) {
    if (!l && !(l = ALLOCATE(sizeof *l)))
        return 0;
    return new_label(l, menu, index, up, down, left, right, TEXTS[text], x, y, value, align);
}

// 080060F8
MenuLabel *create_menu_label_text(MenuLabel *l, Menu *menu, int index, int up, int down, int left,
                                  int right, const uint16_t *text, int x, int y, int value,
                                  int align) {
    if (!l && !(l = ALLOCATE(sizeof *l)))
        return 0;
    return new_label(l, menu, index, up, down, left, right, text, x, y, value, align);
}

// 08006142
void draw_menu_label(const MenuLabel *l, Canvas *c) {
    c->align = l->align;
    c->shadow = 1;
    c->draw = (ROM_draw_letter_shadow | 1);
    c->colour = l->menu->selected == l->index ? 6 : 2;
    c->font = TEXT_FONT;
    c->x = l->x;
    c->y = l->y;
    PRINT(c, l->text);
}

// 08006182
int accept_menu_label(MenuLabel *l) {
    if (!(INPUT->pressed & (KEY_A | KEY_START)) || l->menu->selected != l->index)
        return 0;
    return ((int (*)(Menu *, MenuLabel *, int))method(l->menu, 0x20))(l->menu, l, l->value);
}

// 080061B2
int menu_label_cursor(const MenuLabel *l, Point *at) {
    if (l->menu->selected != l->index)
        return 0;
    switch (l->align) {
    case 0:
        at->x = l->x;
        break;
    case 1:
        at->x = l->x - (TEXT_WIDTH(TEXT_FONT, l->text) >> 1);
        break;
    case 2:
        at->x = l->x - TEXT_WIDTH(TEXT_FONT, l->text);
        break;
    }
    at->y = l->y - 4;
    return 1;
}

// 0800620C
void draw_centred_label(const MenuLabel *l, Canvas *c) {
    c->align = 1;
    c->shadow = 1;
    c->draw = (ROM_draw_letter_outline | 1);
    c->colour = l->menu->selected == l->index ? 6 : 2;
    c->font = HELP_FONT;
    c->x = l->x;
    c->y = l->y;
    PRINT(c, l->text);
}

// 08006248.
int centred_label_cursor(const MenuLabel *l, Point *at) {
    if (l->menu->selected != l->index)
        return 0;
    at->x = l->x - (TEXT_WIDTH(HELP_FONT, l->text) >> 1);
    at->y = l->y - 3;
    return 1;
}

// 0800664E
void menu_add(Menu *menu, void *item) {
    menu->list.items[menu->list.count++] = item;
    ((Void1)method(item, 12))(item);
}

// 0800666C
void menu_remove(Menu *menu, void *item) {
    if (!item)
        return;
    List *list = &menu->list;
    int count = list->count, at = -1;
    for (int i = 0; i < count; i++)
        if (list->items[i] == item) {
            at = i;
            break;
        }
    list->count = --count;
    if (count != at) {
        uintptr_t gap = (uintptr_t)list + 4 + 4 * at;
        COPY((void *)gap, (const void *)(gap + 4), (count - at) * 4);
    }
    destroy(item);
}

// 080066BA
void menu_clear(Menu *menu) {
    for (int i = 0; i < menu->list.count; i++)
        destroy(menu->list.items[i]);
    menu->list.count = 0;
}

// 08006618
void destroy_menu(Menu *menu) {
    menu->methods = TABLE_Menu;
    for (int i = 0; i < menu->list.count; i++)
        destroy(menu->list.items[i]);
    menu->methods = TABLE_Scene;
}

// 080066EC.
void draw_menu_items(Menu *menu, Canvas *c) {
    for (int i = 0; i < menu->list.count; i++) {
        void *item = menu->list.items[i];
        ((Void2)method(item, 8))(item, (uintptr_t)c);
    }
}

// 08006718
void draw_menu_page(Menu *menu, Canvas *c, int title, int items) {
    FN(void (*)(Canvas *, int, int, int, int), ROM_fill_stripes)(c, 0, 0, c->width, c->height);
    Rect frame = {8, 24, 232, 152};
    FN(void (*)(Canvas *, const Rect *), ROM_draw_frame)(c, &frame);
    c->align = 1;
    c->x = 120;
    c->y = 16;
    c->font = TITLE_FONT;
    c->colour = 5;
    c->shadow = 1;
    c->draw = (ROM_draw_letter_shadow | 1);
    PRINT(c, TEXTS[title]);
    if (!items)
        return;
    for (int i = 0; i < menu->list.count; i++) {
        void *item = menu->list.items[i];
        ((Void2)method(item, 8))(item, (uintptr_t)c);
    }
}

// 080067A0
int menu_cursor(Menu *menu, Point *at) {
    for (int i = 0; i < menu->list.count; i++) {
        void *item = menu->list.items[i];
        if (((Int2)method(item, 4))(item, (uintptr_t)at))
            return 1;
    }
    return 0;
}

// 080067D6
void show_menu(Menu *menu) {
    if (menu->drawn)
        return;
    menu->drawn = 1;
    CALL0(menu, 0x24);
}

// 080067F4
int tick_menu(Menu *menu) {
    for (int i = 0; i < menu->list.count; i++)
        CALL0(menu->list.items[i], 0x14);
    if (menu->grabbed) {
        if (CALL0(menu->grabbed, 0x10))
            return 0;
    } else {
        for (int i = 0; i < menu->list.count; i++)
            if (CALL0(menu->list.items[i], 0x10))
                return 0;
    }
    return CALL0(menu, 0x28);
}

// 08006880
MenuGauge *create_menu_gauge(MenuGauge *g, Menu *menu, int index, void *settings, int setting,
                             int x, int y, int right) {
    if (!g && !(g = ALLOCATE(sizeof *g)))
        return 0;
    g->menu = menu;
    g->methods = TABLE_MenuGauge;
    g->index = index;
    g->settings = settings;
    g->x = x;
    g->y = y;
    g->setting = setting;
    g->width = right - x - 2;
    return g;
}

// 080068B8
void draw_menu_gauge(const MenuGauge *g, Canvas *c) {
    int part = ((Int2)method(g->settings, 0))(g->settings, g->setting) * g->width;
    int full = DIVIDE(((Int2)method(g->settings, 8))(g->settings, g->setting), part);
    uint8_t *p = c->pixels + g->y * c->width + g->x;
    int empty = g->width - full;
    if (!full) {
        FILL_BYTES(p + 1, 1, empty);
        p += c->width;
        for (int i = 0; i < 3; i++, p += c->width) {
            p[0] = 0x73;
            FILL_BYTES(p + 1, 0x70, g->width);
            p[g->width + 1] = 1;
        }
        FILL_BYTES(p + 1, 0x73, g->width);
    } else if (!empty) {
        FILL_BYTES(p + 1, 10, g->width);
        p += c->width;
        for (int i = 0; i < 3; i++, p += c->width) {
            p[0] = 10;
            FILL_BYTES(p + 1, 3, g->width);
            p[g->width + 1] = 0x68;
        }
        FILL_BYTES(p + 1, 0x68, g->width);
    } else {
        FILL_BYTES(p + 1, 10, full);
        FILL_BYTES(p + full + 1, 1, empty);
        p += c->width;
        for (int i = 0; i < 3; i++, p += c->width) {
            p[0] = 10;
            FILL_BYTES(p + 1, 3, full);
            p[full + 1] = 0x68;
            FILL_BYTES(p + full + 2, 0x70, empty - 1);
            p[g->width + 1] = 1;
        }
        FILL_BYTES(p + 1, 0x68, full);
        FILL_BYTES(p + full + 1, 0x73, empty);
    }
}

// 080069E6
int tick_menu_gauge(MenuGauge *g) {
    if (g->menu->selected != g->index)
        return 0;
    int value = ((Int2)method(g->settings, 0))(g->settings, g->setting);
    if (INPUT->pressed & KEY_LEFT &&
        ((Int2)method(g->settings, 16))(g->settings, g->setting) < value)
        return change_setting(g, value - 1);
    if (INPUT->pressed & KEY_RIGHT &&
        ((Int2)method(g->settings, 12))(g->settings, g->setting) > value)
        return change_setting(g, value + 1);
    return 0;
}

// ---------------------------------------------------------------------------
// Settings screen (table 0804A430).

// 080062D8
void open_settings(Menu *menu) {
    const uint16_t *select = TEXTS[23], *cancel = TEXTS[26];
    menu->confirm = CREATE_BUTTON(0, menu, 0, 12, 132, 0, 1, 0);
    menu_add(menu, menu->confirm);
    menu_add(menu, CREATE_CAPTION(0, menu, 28, 144, select, 5, 0, TEXT_FONT));
    int x = TEXT_WIDTH(TEXT_FONT, select) + 30;
    menu_add(menu, CREATE_BUTTON(0, menu, 1, x, 132, 1, 1, 0));
    menu_add(menu, CREATE_CAPTION(0, menu, x + 16, 144, cancel, 5, 0, TEXT_FONT));
    void *settings = menu ? &menu->settings : 0;
    menu_add(menu, create_menu_gauge(0, menu, 0, settings, 0, 109, 33, 221));
    menu_add(menu, create_menu_gauge(0, menu, 1, settings, 1, 109, 51, 221));
    menu_add(menu, create_menu_gauge(0, menu, 2, settings, 2, 109, 69, 221));
    menu_add(menu, create_menu_label(0, menu, 0, 3, 1, -1, -1, 16, 16, 40, -1, 0));
    menu_add(menu, create_menu_label(0, menu, 1, 0, 2, -1, -1, 17, 16, 58, -1, 0));
    menu_add(menu, create_menu_label(0, menu, 2, 1, 3, -1, -1, 18, 16, 76, -1, 0));
    menu_add(menu, create_menu_label(0, menu, 3, 2, 0, -1, -1, 20, 120, 112, -1, 1));
    menu_add(menu, FN(void *(*)(void *, Menu *), ROM_create_hand)(0, menu));
}

// 08006B5E
void save_options(const Options *o) {
    SavedOptions saved;
    saved.options.text_speed = o->text_speed;
    saved.options.effects = o->effects;
    saved.options.music = o->music;
    saved.options.unknown3 = o->unknown3;
    saved.sum = CHECKSUM(o, 4) + SUM_BASE;
    FN(void (*)(void *, int, const void *, int), ROM_write_storage)(EEPROM, 0, &saved, 8);
}

// 080064E6
void close_settings(Menu *menu) {
    if (*(const uint32_t *)&menu->before != *(const uint32_t *)OPTIONS)
        save_options(OPTIONS);
    destroy(menu);
}

// 08006512
int accept_options(Menu *menu, void *item, int value) {
    (void)menu;
    (void)item;
    if (value == 0) {
        play(SOUND_OPEN);
        RUN_SCENE(FN(void *(*)(void *, int), ROM_create_credits)(0, 0));
        FN(void (*)(void), ROM_prepare_title_menu)();
        COPY_CELLS((void *)MEM_PALETTE, (const void *)DATA_palette, 512);
        COPY_CELLS((void *)(MEM_PALETTE + 0x200), (const void *)DATA_palette, 512);
        return 0;
    }
    if (value != 1)
        return 0;
    play(SOUND_OPEN);
    Menu *next = ALLOCATE(0x11c);
    if (next) {
        next->list.count = 0;
        next->selected = 0;
        next->grabbed = 0;
        next->drawn = 0;
        next->methods = TABLE_PlayerCountMenu;
    }
    CHANGE_SCENE(next);
    return 1;
}

// 08006290
void draw_settings(Menu *menu) {
    Canvas c;
    menu->confirm->active = menu->selected > 2;
    FN(void (*)(Canvas *, int, int), ROM_create_canvas)(&c, 240, 160);
    draw_menu_page(menu, &c, 2, 1);
    FN(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles)(&c, (MEM_VRAM + 0x40));
    FN(void (*)(Canvas *, int), ROM_destroy_canvas)(&c, 0);
}

// 080065C0
int get_option(const void *settings, int option) {
    (void)settings;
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

// 08006AB8.
void option_effects(Options *o, int volume) {
    o->effects = volume;
    SET_EFFECTS_VOLUME(SOUND + 0x5c4, volume);
}

// 08006ACA.
void option_music(Options *o, int volume) {
    o->music = volume;
    SET_MUSIC_VOLUME(SOUND + 12, volume);
}

// 080065E4.
void set_option(void *settings, int option, int value) {
    (void)settings;
    switch (option) {
    case 0:
        option_effects(OPTIONS, value);
        break;
    case 1:
        option_music(OPTIONS, value);
        break;
    case 2:
        OPTIONS->text_speed = value;
        break;
    }
}

// 0800660E
int option_range(void) { return 8; }

// 08006AE8
void load_options(Options *o) {
    SavedOptions saved;
    FN(void (*)(void *, void *, int, int), ROM_read_storage)(EEPROM, &saved, 0, 8);
    if (CHECKSUM(&saved, 4) + SUM_BASE == saved.sum && saved.options.text_speed <= 8 &&
        saved.options.music <= 8 && saved.options.effects <= 8) {
        o->text_speed = saved.options.text_speed;
        o->effects = saved.options.effects;
        o->music = saved.options.music;
        o->unknown3 = saved.options.unknown3;
    } else {
        o->text_speed = 4;
        o->music = 4;
        o->effects = 6;
        o->unknown3 = 0;
    }
    SET_MUSIC_VOLUME(SOUND + 12, o->music);
    SET_EFFECTS_VOLUME(SOUND + 0x5c4, o->effects);
}

// 080065BC
int idle_settings(Screen *s) {
    (void)s;
    return 0;
}
