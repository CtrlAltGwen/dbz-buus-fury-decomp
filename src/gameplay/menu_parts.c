// Menu elements: buttons, labels, tabs, hand.
#include "../addresses.h"
#include <stdint.h>

typedef struct Screen Screen;

struct Screen {
    uintptr_t methods;  // +0
    int32_t count;      // +4
    void *children[64]; // +8
    void *pushed;       // +264: part held in the ground
    int32_t focus;      // +268: number of the selected element
    int32_t drawn;      // +272: 0 for re-designing
};
_Static_assert(sizeof(Screen) == 276, "Screen");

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

// Element of a screen that can be chosen. The four neighbours are numbers, -1 if none.
typedef struct {
    uintptr_t methods;
    Screen *screen;                // +4
    int32_t index;                 // +8
    int32_t up, down, left, right; // +12
} Widget;

// Text button centered in its frame.
typedef struct {
    Widget widget;
    int32_t action;     // +0x1c
    const Letter *text; // +0x20
    Rect area;          // +0x24
    Point place;        // +0x34
} TextButton;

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

typedef struct {
    uint8_t top, inside, body, edge;
} ButtonColours;

// Hand that shows the chosen element of a screen.
typedef struct {
    uintptr_t methods;
    Screen *screen;  // +4
    int32_t blink;   // +8: count the images; bit 3, hidden hand
    uint8_t *pixels; // +12: 16 × 16
} Hand;

typedef void (*Void1)(void *);
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))
#define KEYS ((const volatile Keys *)RAM_input)
#define BUTTON_FONT DATA_button_font
#define DRAW_SHADOW (ROM_draw_letter_shadow | 1)
#define DRAW_PLAIN (ROM_draw_letter | 1)
#define TEXTS ((const Letter *const *)DATA_texts)

// Images of buttons created by create_image.
enum { IMAGE_A, IMAGE_B, IMAGE_UP, IMAGE_DOWN, IMAGE_LEFT, IMAGE_RIGHT, IMAGE_L, IMAGE_R };

#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define ADD(s, child) CALL(void (*)(void *, void *), ROM_menu_add)(s, child)
#define DRAW_TEXT(c, text) CALL(void (*)(Canvas *, const Letter *), ROM_draw_text)(c, text)
#define TEXT_WIDTH(font, text) CALL(int (*)(uintptr_t, const Letter *), ROM_text_width)(font, text)
#define FILL_BYTES(to, value, bytes)                                                               \
    CALL(void (*)(uint8_t *, int, int), ROM_fill_bytes)(to, value, bytes)
#define INIT_WIDGET CALL(void *(*)(void *, Screen *, int, int, int, int, int), ROM_init_element)
#define CREATE_IMAGE                                                                               \
    CALL(Image *(*)(Image *, void *, int, int, int, int, int, int), ROM_create_key_button)
#define BUTTON_COLOURS ((const ButtonColours *)DATA_button_colours) // Off, on
#define TAB_GAP 10 // frame and space around the text of a tab
#define ARROWS 40  // place taken by both arrows

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, slot)                                                                 \
    ((type)(*(uintptr_t *)(object) + *(uintptr_t *)(*(uintptr_t *)(object) + (slot))))

#define KEY_RIGHT 16
#define KEY_LEFT 32
#define HAND_IMAGE ((const void *)DATA_hand_image) // hand of 16 × 16
#define RELEASE(block) CALL(Void1, ROM_free_block)(block)
#define UNPACK(from, to) CALL(void (*)(const void *, void *), ROM_unpack_03d940)(from, to)
#define DRAW_ICON(c, pixels, area)                                                                 \
    CALL(void (*)(Canvas *, const void *, const Rect *), ROM_copy_rect_packed)(c, pixels, area)
#define DRAW_BUTTON                                                                                \
    CALL(void (*)(Canvas *, const Rect *, const Point *, const Letter *, int), ROM_draw_button)
#define COPY_BYTES(to, from, bytes)                                                                \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define ARRANGE_TABS(t) CALL(void (*)(Tabs *), ROM_arrange_tabs)(t)
#define TABS_PREVIOUS(t) CALL(void (*)(Tabs *), ROM_tabs_previous)(t)
#define TABS_NEXT(t) CALL(void (*)(Tabs *), ROM_tabs_next)(t)
void draw_button(Canvas *c, const Rect *area, const Point *place, const Letter *text, int lit);

ALWAYS void center_tabs(Tabs *t, int width) {
    t->x = ((t->area.left + t->area.right) >> 1) - width / 2;
}

// Shows as many tabs as possible from first.
ALWAYS void fill_from_first(Tabs *t) {
    int room = t->area.right - t->area.left - ARROWS, width = -4;
    t->last = t->first;
    while (t->last < t->count) {
        int wider = width + t->items[t->last].width + TAB_GAP;
        if (wider > room)
            break;
        width = wider;
        t->last++;
    }
    center_tabs(t, width);
}

ALWAYS void tabs_changed(Tabs *t) {
    t->widget.screen->drawn = 0;
    METHOD(void (*)(Screen *, Tabs *, int), t->widget.screen, 32)(t->widget.screen, t, t->action);
}

// 08014028
TextButton *create_text_button(TextButton *b, Screen *screen, int index, int up, int down, int left,
                               int right, const Rect *area, const Letter *text, int action) {
    if (!b) {
        b = ALLOCATE(sizeof *b);
        if (!b)
            return 0;
    }
    INIT_WIDGET(b, screen, index, up, down, left, right);
    b->widget.methods = TABLE_TextButton;
    b->area = *area;
    b->text = text;
    b->action = action;
    b->place.x = (b->area.left + b->area.right) >> 1;
    b->place.y = ((b->area.top + b->area.bottom) >> 1) + 3;
    b->place.x -= TEXT_WIDTH(BUTTON_FONT, b->text) / 2;
    return b;
}

// 080140B2
int text_button_cursor(const TextButton *b, Point *out) {
    if (b->widget.screen->focus != b->widget.index)
        return 0;
    out->x = b->place.x;
    out->y = b->place.y - 3;
    return 1;
}

// 080140D2
void draw_text_button(const TextButton *b, Canvas *c) {
    int lit = b->widget.screen->focus == b->widget.index && KEYS->held & 1;
    draw_button(c, &b->area, &b->place, b->text, lit);
}

// 08014120
int text_button_input(void) { return 0; }

// 08014124
Label *create_label(Label *l, void *screen, int x, int y, const Letter *text, int colour, int align,
                    uintptr_t font) {
    if (!l) {
        l = ALLOCATE(sizeof *l);
        if (!l)
            return 0;
    }
    l->screen = screen;
    l->methods = TABLE_Label;
    l->x = x;
    l->y = y;
    l->text = text;
    l->align = align;
    l->colour = colour;
    l->font = font;
    return l;
}

// 08014156
void draw_label(const Label *l, Canvas *c) {
    c->colour = l->colour;
    c->shadow = 1;
    c->plot = DRAW_SHADOW;
    c->x = l->x;
    c->y = l->y;
    c->align = l->align;
    c->font = l->font;
    DRAW_TEXT(c, l->text);
}

// 08015BB8
void draw_button(Canvas *c, const Rect *area, const Point *place, const Letter *text, int lit) {
    const ButtonColours *k = &BUTTON_COLOURS[lit];
    int width = area->right - area->left, height = area->bottom - area->top;
    uint8_t *p = c->pixels + c->width * area->top + area->left;
    p[1] = k->top;
    FILL_BYTES(p + 2, k->inside, width - 3);
    p += c->width;
    uint8_t left = k->top;
    for (int i = 0; i < height - 2; i++) {
        p[0] = left;
        FILL_BYTES(p + 1, k->body, width - 2);
        p[width - 1] = k->edge;
        p += c->width;
        left = k->inside;
    }
    FILL_BYTES(p + 1, k->edge, width - 2);
    c->font = BUTTON_FONT;
    c->plot = DRAW_PLAIN;
    c->colour = 2;
    c->align = 0;
    c->x = place->x;
    c->y = place->y;
    DRAW_TEXT(c, text);
}

// 08015C62
Tab *create_tab(Tab *b, void *screen, int index, int up, int down, int left, int right, int text,
                int x, int y, int lit, int action) {
    if (!b) {
        b = ALLOCATE(sizeof *b);
        if (!b)
            return 0;
    }
    INIT_WIDGET(b, screen, index, up, down, left, right);
    b->widget.methods = TABLE_Tab;
    b->area.left = x;
    b->area.top = y;
    b->place.x = x + 3;
    b->place.y = y + 8;
    b->text = TEXTS[text];
    b->lit = lit;
    b->action = action;
    b->area.right = b->area.left + TEXT_WIDTH(BUTTON_FONT, b->text) + 6;
    b->area.bottom = b->area.top + 10;
    return b;
}

// 08015CD2
int tab_cursor(const Tab *b, Point *out) {
    if (b->widget.screen->focus != b->widget.index)
        return 0;
    out->x = b->place.x;
    out->y = b->place.y - 3;
    return 1;
}

// 08015CF2.
void draw_tab(const Tab *b, Canvas *c) { draw_button(c, &b->area, &b->place, b->text, b->lit); }

// 08015D10
Tabs *create_tabs(Tabs *t, void *screen, int index, int up, int down, const Rect *area,
                  int action) {
    if (!t) {
        t = ALLOCATE(sizeof *t);
        if (!t)
            return 0;
    }
    INIT_WIDGET(t, screen, index, up, down, -1, -1);
    t->widget.methods = TABLE_Tabs;
    t->area = *area;
    t->count = 0;
    t->action = action;
    t->previous = 0;
    t->next = 0;
    t->first = 0;
    t->last = 0;
    t->cursor = 0;
    t->chosen = 0;
    t->arranged = 0;
    t->previous =
        CREATE_IMAGE(0, t->widget.screen, IMAGE_LEFT, t->area.left, t->area.top, t->action, 1, 0);
    t->next = CREATE_IMAGE(0, t->widget.screen, IMAGE_RIGHT, t->area.right - 16, t->area.top,
                           t->action, 1, 0);
    return t;
}

// 08015DA8
void tabs_added(Tabs *t) {
    ADD(t->widget.screen, t->previous);
    ADD(t->widget.screen, t->next);
}

// 08015DBE
void arrange_tabs(Tabs *t) {
    int width = -4;
    t->arranged = 1;
    for (int i = 0; i < t->count; i++)
        width += t->items[i].width + TAB_GAP;
    int overflows = t->area.right - t->area.left < width;
    t->previous->visible = overflows;
    t->previous->enabled = overflows;
    t->next->visible = overflows;
    t->next->enabled = overflows;
    if (overflows) {
        fill_from_first(t);
    } else {
        t->first = 0;
        t->last = t->count;
        t->x = t->area.left;
    }
}

// 08015E94
void tabs_previous(Tabs *t) {
    if (!t->cursor)
        return;
    t->cursor--;
    if (t->cursor >= t->first)
        return;
    t->first = t->cursor;
    if (t->previous->visible)
        fill_from_first(t);
}

// 08015F1C
void tabs_next(Tabs *t) {
    if (t->cursor >= t->count - 1)
        return;
    t->cursor++;
    if (t->cursor < t->last)
        return;
    t->last = t->cursor + 1;
    if (!t->previous->visible)
        return;
    int room = t->area.right - t->area.left - ARROWS, width = -4;
    t->first = t->last;
    while (t->first > 0) {
        int wider = width + t->items[t->first - 1].width + TAB_GAP;
        if (wider > room)
            break;
        width = wider;
        t->first--;
    }
    center_tabs(t, width);
}

// 08015FA8
void tabs_select(Tabs *t, int value) {
    int count = t->count;
    for (int i = 0; i < count; i++) {
        if (t->items[i].value != value)
            continue;
        t->cursor = i;
        t->chosen = i;
        if (t->previous->visible) {
            t->first = i > 0 ? i - 1 : 0;
            t->arranged = 0;
        }
    }
}

// 08015FEA
void tabs_arrow(Tabs *t, const Image *arrow) {
    if (t->previous == arrow)
        tabs_previous(t);
    else if (t->next == arrow)
        tabs_next(t);
}

// 08015FFC
void tabs_add(Tabs *t, const Letter *text, int value) {
    TabItem *item = &t->items[t->count++];
    item->text = text;
    item->value = value;
    item->width = TEXT_WIDTH(BUTTON_FONT, text);
    t->arranged = 0;
}

// 0801602C
void tabs_remove(Tabs *t, const Letter *text) {
    for (int i = 0; i < t->count; i++) {
        if (t->items[i].text != text)
            continue;
        int after = --t->count - i;
        if (after)
            COPY_BYTES(&t->items[i], &t->items[i + 1], after * sizeof(TabItem));
        t->arranged = 0;
        return;
    }
}

// 08016080
int tabs_cursor(const Tabs *t, Point *out) {
    if (t->widget.screen->focus != t->widget.index)
        return 0;
    out->x = t->x;
    out->y = t->area.bottom - 8;
    for (int i = t->first; i < t->cursor; i++)
        out->x += t->items[i].width + TAB_GAP;
    return 1;
}

// 080160CA
void draw_tabs(Tabs *t, Canvas *c) {
    if (!t->arranged)
        ARRANGE_TABS(t);
    if (t->previous->visible) {
        if (t->widget.screen->focus == t->widget.index) {
            t->previous->enabled = t->cursor != 0;
            t->next->enabled = t->count - 1 != t->cursor;
        } else {
            t->previous->enabled = 0;
            t->next->enabled = 0;
        }
    }
    Point place;
    Rect area;
    area.left = t->x;
    area.top = t->area.top + 3;
    area.bottom = t->area.bottom - 3;
    place.y = t->area.bottom - 5;
    for (int i = t->first; i < t->last; i++) {
        const TabItem *item = &t->items[i];
        area.right = area.left + item->width + 6;
        place.x = area.left + 3;
        DRAW_BUTTON(c, &area, &place, item->text, t->chosen == i);
        area.left = area.right + 4;
    }
}

// 08016188
int tabs_input(Tabs *t) {
    if (t->previous->visible)
        return 0;
    if (t->widget.screen->focus != t->widget.index)
        return 0;
    uint16_t pressed = KEYS->pressed;
    if (pressed & KEY_LEFT) {
        TABS_PREVIOUS(t);
        tabs_changed(t);
    } else if (pressed & KEY_RIGHT) {
        TABS_NEXT(t);
        tabs_changed(t);
    }
    return 0;
}

// 08016208.
void *create_hand(Hand *h, void *screen) {
    if (!h) {
        h = ALLOCATE(sizeof *h);
        if (!h)
            return 0;
    }
    h->methods = TABLE_Hand;
    h->screen = screen;
    h->blink = 0;
    h->pixels = ALLOCATE(256);
    UNPACK(HAND_IMAGE, h->pixels);
    return h;
}

// 08016240
void destroy_hand(Hand *h, int self) {
    h->methods = TABLE_Hand;
    RELEASE(h->pixels);
    h->methods = TABLE_Element;
    if (self)
        RELEASE(h);
}

// 08016260
void draw_hand(const Hand *h, Canvas *c) {
    Rect area;
    if (h->blink & 8)
        return;
    if (!METHOD(int (*)(Screen *, Point *), h->screen, 28)(h->screen, (Point *)&area))
        return;
    area.left -= 16;
    area.top -= 8;
    area.right = area.left + 16;
    area.bottom = area.top + 16;
    DRAW_ICON(c, h->pixels, &area);
}

// 080162A8
void tick_hand(Hand *h) {
    h->blink++;
    if ((h->blink & 7) == 0)
        h->screen->drawn = 0;
}
