// Shops: buy and sell.
#include "../addresses.h"
#include <stdint.h>

typedef struct Canvas Canvas;
typedef struct Equipment Equipment;
typedef struct GameData GameData;
typedef struct Item Item;
typedef struct Member Member;
typedef struct SellScreen SellScreen;

typedef struct {
    int32_t width, height;
    uint32_t attributes;
    const void *pixels;
} Icon;

struct Item {
    uint8_t flags; // +0
    uint8_t unknown1[3];
    uint16_t name;        // +4: numbers in TEXTS
    uint16_t plural;      // +6: numbers in TEXTS
    uint16_t description; // +8
    uint8_t unknown10[2];
    Icon large;         // +12
    Icon small;         // +28
    int32_t price;      // +44: 0, does not sell ; negative, fixed price
    const void *effect; // +48
};
_Static_assert(sizeof(Item) == 52, "Item");

struct Equipment {
    uint16_t name;        // +0: numbers in TEXTS
    uint16_t description; // +2: numbers in TEXTS
    Icon icon;            // +4
    uint8_t slot;         // +20: where it is, level requested
    uint8_t level;        // +21: place where it is worn, level requested
    uint8_t unknown22[10];
    int32_t price; // +32: like Item.price
    uint8_t unknown36[8];
};
_Static_assert(sizeof(Equipment) == 44, "Equipment");

struct Member {
    uint8_t unknown0[22];
    int16_t hp;     // +22
    int16_t max_hp; // +24
    uint8_t unknown26[34];
    volatile int32_t equipment[4]; // +60: numbers in EQUIPMENT
    uint16_t strength;             // +76: with equipment
    uint16_t power;                // +78: with equipment
    uint16_t endurance;            // +80: with equipment
    uint16_t energy_defence;       // +82: with equipment
    uint16_t speed;                // +84: with equipment
    uint8_t unknown86[18];
};
_Static_assert(sizeof(Member) == 104, "Member");

struct GameData {
    uint8_t active; // +0: character played
    uint8_t unknown1[1];
    uint8_t items[83]; // +2: quantities
    uint8_t unknown85[1183];
    volatile int32_t zenie; // +1268: written and then reread until concordance
    Member members[9];      // +1272
};
_Static_assert(sizeof(GameData) == 2208, "GameData");

typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    const uint16_t *glyphs;
    int32_t default_width;
} Font; // glyphs[letter]: place of its width in glyphs

struct Canvas {
    uint8_t align;       // +0: 0 left, 1 centered, 2 right
    uint8_t line_height; // +1: 0 left, 1 centered, 2 right
    uint8_t shadow;      // +2
    uint8_t colour;      // +3
    int32_t x;           // +4
    int32_t y;           // +8
    union {
        const Font *font;         // +12
        uintptr_t font_uintptr_t; // +12
    };
    Rect clip;       // +16
    uintptr_t plot;  // +32: Draws a letter
    uint8_t *pixels; // +36
    int32_t width;   // +40
    int32_t height;  // +44
    int32_t size;    // +48
};
_Static_assert(sizeof(Canvas) == 52, "Canvas");

typedef struct {
    uintptr_t methods;
    int32_t count;      // +004
    void *children[64]; // +008
    void *pushed;       // +108
    int32_t focus;      // +10C
    int32_t drawn;      // +110: 0 for re-designing
} Screen;

typedef struct {
    uint8_t kind, count;
    uint16_t id;
    int32_t price;
} Offer; // Kind: 0 object, 1 equipment

typedef struct {
    uint8_t kind, stock; // +0: stock 0, without limit on purchase
    uint16_t id;         // +2: number in ITEMS or EQUIPMENT
    int32_t price;       // +4
} ShopRow;

typedef struct {
    int32_t strength, power, endurance, speed;
} Stats;

typedef struct {
    uintptr_t methods;
    void *screen;                      // +4
    int32_t enabled, repeats, visible; // +8
} KeyButton;

struct SellScreen {
    union {
        Screen screen; // +0: table 08049B88
        struct {
            uintptr_t methods; // +0
            uint8_t skip4_4[268];
            int32_t drawn; // +272: 0 for re-designing
        };
    };
    int32_t count; // +276
    union {
        Offer offers[245]; // +280
        ShopRow rows[245]; // +280
    };
    int32_t cursor;   // +2240: line selected, first shown
    int32_t scroll;   // +2244: line selected, first shown
    int32_t quantity; // +2248
    union {
        int32_t stats[4]; // +2252: of the character played
        Stats now;        // +2252
    };
    union {
        int32_t preview[4];  // +2268: if he was wearing the chosen equipment (08031FCE)
        Stats preview_stats; // +2268
    };
    KeyButton *cancel; // +2284
    uint8_t unknown2288[4];
    KeyButton *up;   // +2292
    KeyButton *down; // +2296
};
_Static_assert(sizeof(SellScreen) == 2300, "SellScreen");

typedef void (*Void1)(void *);
typedef void (*SetNumber)(void *, int);
typedef struct {
    int32_t x, y;
} Point;
typedef uint16_t Letter;
typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;

typedef struct {
    uintptr_t methods;
    Screen *screen;                    // +4
    int32_t enabled, repeats, visible; // +8
} Image;

typedef struct {
    int32_t count;
    ShopRow rows[];
} ShopList;

typedef struct {
    Screen screen;          // table 080499A8
    int32_t cursor, scroll; // +114
    int32_t quantity;       // +11C
    Stats now, preview;     // +120: Character characteristics played, then with the equipment shown
    Image *cancel;          // +140: B key, placed after "Buy x n"
    int32_t unknown144;     // Never written here
    Image *up, *down;       // +148
} BuyScreen;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Protected value: written and then reread until match.
#define STORE(type, field, value)                                                                  \
    do {                                                                                           \
        type wanted_ = (value);                                                                    \
        do                                                                                         \
            (field) = wanted_;                                                                     \
        while ((field) != wanted_);                                                                \
    } while (0)

#define ITEM_COUNT 83
#define EQUIPMENT_COUNT 162
#define KEY_RIGHT 16
#define KEY_LEFT 32
enum { IMAGE_A, IMAGE_B, IMAGE_UP, IMAGE_DOWN };
enum { ACTION_BUY, ACTION_CANCEL, ACTION_UP, ACTION_DOWN };
#define GAME ((GameData *)RAM_game)
#define KEYS ((const volatile Keys *)RAM_input)
#define EFFECTS RAM_sound_effects // 03003898 + 0x5C4
#define TEXTS ((const Letter *const *)DATA_texts)
#define ITEMS ((const Item *)DATA_items)
#define EQUIPMENT ((const Equipment *)DATA_equipment)
#define SMALL_FONT ((const Font *)DATA_font)
#define DRAW_SHADOW (ROM_draw_letter_shadow | 1)
#define SOUND(n) (DATA_sound + 12 * (n))
enum { SOUND_REFUSED = 38, SOUND_MOVE = 39, SOUND_BUY = 41 };
#define HARDWARE(address) (*(volatile uint16_t *)(address))
#define DISPLAY_CONTROL HARDWARE(IO_DISPCNT)
#define BG_CONTROL(n) HARDWARE(IO_BG0CNT + 2 * (n))
#define BG_SCROLL ((volatile uint16_t *)IO_BG0HOFS)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define RELEASE(block) CALL(Void1, ROM_free_block)(block)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_words)((void *)(to), from, bytes)
#define COPY_HALVES(to, from, bytes)                                                               \
    CALL(void (*)(uintptr_t, uintptr_t, unsigned), ROM_copy_halves)(to, from, bytes)
#define FILL_WORDS(to, value, bytes)                                                               \
    CALL(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_words)(to, value, bytes)
#define UNPACK(from, to) CALL(void (*)(const void *, void *), ROM_unpack_03d940)(from, to)
#define PLAY(n)                                                                                    \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, SOUND(n), 64, 0)
#define END_SCENE(result) CALL(void (*)(int), ROM_end_scene)(result)
#define REFRESH_MEMBER(m) CALL(void (*)(Member *), ROM_refresh_member)(m)
#define MEMBER_LEVEL(m) CALL(int (*)(const Member *), ROM_member_level)(m)
#define ADD_ITEM(id) CALL(void (*)(GameData *, unsigned), ROM_add_item)(GAME, id)
#define COUNT_FREE(id) CALL(int (*)(const GameData *, unsigned), ROM_count_free_items)(GAME, id)
#define DESTROY_MENU(s) CALL(SetNumber, ROM_destroy_menu)(s, 0)
#define ADD(s, child) CALL(void (*)(void *, void *), ROM_menu_add)(s, child)
#define DRAW_CHILDREN(s, c) CALL(void (*)(void *, Canvas *), ROM_draw_menu_items)(s, c)
#define CREATE_HAND(s) CALL(void *(*)(void *, void *), ROM_create_hand)(0, s)

// (image or 0, screen, keyframe, x, y, action, active, repeat)
#define CREATE_IMAGE                                                                               \
    CALL(Image *(*)(Image *, void *, int, int, int, int, int, int), ROM_create_key_button)

#define MOVE_IMAGE(i, x, y) CALL(void (*)(Image *, int, int), ROM_move_key_button)(i, x, y)
#define NUMBER_CELLS(cells, map, first)                                                            \
    CALL(void (*)(const Rect *, uintptr_t, int), ROM_number_map_cells)(cells, map, first)
#define CREATE_CANVAS(c, width, height)                                                            \
    CALL(void (*)(Canvas *, int, int), ROM_create_canvas)(c, width, height)
#define DESTROY_CANVAS(c) CALL(void (*)(Canvas *, int), ROM_destroy_canvas)(c, 0)
#define SHOW_CANVAS(c, to) CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles)(c, to)
#define FILL_STRIPES(c, x, y, width, height)                                                       \
    CALL(void (*)(Canvas *, int, int, int, int), ROM_fill_stripes)(c, x, y, width, height)
#define DRAW_FRAME(c, area) CALL(void (*)(Canvas *, const Rect *), ROM_draw_frame)(c, area)
#define DRAW_RULE(c, left, y, right)                                                               \
    CALL(void (*)(Canvas *, int, int, int), ROM_draw_rule)(c, left, y, right)
#define DRAW_BAR(c, x, top, bottom)                                                                \
    CALL(void (*)(Canvas *, int, int, int), ROM_draw_upright)(c, x, top, bottom)
ALWAYS Point pixels(const Point *place) { return (Point){place->x >> 8, place->y >> 8}; }
#define DRAW_ICON(c, pixels, area)                                                                 \
    CALL(void (*)(Canvas *, const void *, const Rect *), ROM_copy_rect_packed)(c, pixels, area)
#define DRAW_TEXT(c, text) CALL(void (*)(Canvas *, const Letter *), ROM_draw_text)(c, text)
#define DRAW_WRAPPED(c, width, text)                                                               \
    CALL(void (*)(Canvas *, int, const Letter *), ROM_draw_wrapped)(c, width, text)
#define DRAW_FITTED(c, width, text)                                                                \
    CALL(void (*)(Canvas *, int, const Letter *), ROM_draw_fitted)(c, width, text)
#define PRINT(c, format, value)                                                                    \
    CALL(void (*)(Canvas *, const Letter *, int), ROM_draw_format)(c, format, value)
#define FORMAT(out, format, value)                                                                 \
    CALL(void (*)(Letter *, const Letter *, int), ROM_format_letters)(out, format, value)
#define TEXT_WIDTH(font, text)                                                                     \
    CALL(int (*)(const Font *, const Letter *), ROM_text_width)(font, text)

enum {
    TEXT_CANCEL = 26,
    TEXT_STATS = 55, // STR, POW, END, SPD: three colors each (equal, better, less good)
    TEXT_LEVEL_OK = 67,
    TEXT_LEVEL_TOO_LOW, // level requested
    TEXT_PUNCH = 152,   // « Press A Button To Punch »
    TEXT_ZENIE,
    TEXT_PRICE,
    TEXT_BUY,
};

enum { ROW_ITEM, ROW_EQUIPMENT };
#define SHOP ((ShopList *)RAM_shop) // lines posed by the scenario before opening the shop
enum { OFFER_ITEM, OFFER_EQUIPMENT };
enum { STRENGTH, POWER, ENDURANCE, SPEED, STAT_COUNT };
#define SELL_ROWS 3
enum { ACTION_CHOOSE = 0 };

// Numbers in TEXTS.
enum {
    TEXT_LEVEL_LOW = 67,
    TEXT_LEVEL_OK_C = 68,
    TEXT_SELL = 156,
    TEXT_QUANTITY = 157,
    TEXT_CREDITS = 1355,
    TEXT_CREDITS_END = 1449
};

#define SMALL_FONT_B DATA_font
#define SCREEN_PALETTE ((const void *)DATA_palette)
enum { SOUND_SOLD = 41, SOUND_PUNCH = 62 };
#define COPY_WORDS(to, from, bytes)                                                                \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_halves)(to, from, bytes)
#define PLAY_B(sound)                                                                              \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, sound, 64, 0)
#define REMOVE_ITEM(id) CALL(void (*)(GameData *, unsigned), ROM_remove_item)(GAME, id)
#define REFRESH_PREVIEW(s) CALL(void (*)(SellScreen *), ROM_preview_sale)(s)

// (image or 0, screen, keyframe, x, y, action, active, repeat)
#define CREATE_IMAGE_B                                                                             \
    CALL(KeyButton *(*)(KeyButton *, void *, int, int, int, int, int, int), ROM_create_key_button)

#define MOVE_IMAGE_B(b, x, y) CALL(void (*)(KeyButton *, int, int), ROM_move_key_button)(b, x, y)
#define DRAW_UPRIGHT(c, x, top, bottom)                                                            \
    CALL(void (*)(Canvas *, int, int, int), ROM_draw_upright)(c, x, top, bottom)
#define TEXT_WIDTH_B(font, text)                                                                   \
    CALL(int (*)(uintptr_t, const Letter *), ROM_text_width)(font, text)
#define PALETTE_BG MEM_PALETTE
#define PALETTE_SPRITES (MEM_PALETTE + 0x200)
#define VIDEO MEM_VRAM
#define REG16(offset) (*(volatile uint16_t *)(IO_DISPCNT + (offset)))
void preview_purchase(BuyScreen *s);
ALWAYS Member *active_member(void) { return &GAME->members[GAME->active]; }

ALWAYS void read_stats(Stats *s, const Member *m) {
    s->strength = m->strength;
    s->power = m->power;
    s->endurance = m->endurance;
    s->speed = m->speed;
}

ALWAYS void clear_screen(Screen *s, uintptr_t methods) {
    s->methods = methods;
    s->count = 0;
    s->focus = 0;
    s->pushed = 0;
    s->drawn = 0;
}

// Test the line equipment and make the old. The characteristics of the sheet remain those of the
// test.
ALWAYS void preview_row(Stats *preview, const Stats *now, const ShopRow *row, Screen *screen) {
    *preview = *now;
    if (row->kind == ROW_EQUIPMENT) {
        int id = row->id;
        const Equipment *e = &EQUIPMENT[id];
        Member *m = active_member();
        int worn = m->equipment[e->slot];
        STORE(int, m->equipment[e->slot], id);
        REFRESH_MEMBER(m);
        STORE(int, m->equipment[e->slot], worn);
        read_stats(preview, m);
    }
    screen->drawn = 0;
}

ALWAYS Image *add_image(void *s, int image, int x, int y, int action, int repeats) {
    return CREATE_IMAGE(0, s, image, x, y, action, 1, repeats);
}

ALWAYS void put_text_at(Canvas *c, int x, int y) {
    c->x = x;
    c->y = y;
}

ALWAYS void print_stat(Canvas *c, int y, int text, int now, int preview) {
    put_text_at(c, 175, y);
    PRINT(c, TEXTS[text + (preview == now ? 0 : preview > now ? 1 : 2)], preview);
}

// Purchase. Only the price of a copy is verified here; the quantity is limited by
// buy_screen_keys.
ALWAYS void buy_row(BuyScreen *s) {
    if (!SHOP->count)
        return;
    ShopRow *row = &SHOP->rows[s->cursor];
    if (GAME->zenie < row->price) {
        PLAY(SOUND_REFUSED);
        return;
    }
    STORE(int, GAME->zenie, GAME->zenie - row->price * s->quantity);
    if (row->kind == ROW_ITEM) {
        uint8_t *owned = &GAME->items[row->id];
        int total = *owned + s->quantity;
        *owned = total < 256 ? total : 255;
    } else if (row->kind == ROW_EQUIPMENT) {
        for (int i = 0; i < s->quantity; i++)
            ADD_ITEM(row->id);
    }
    if (row->stock) {
        row->stock -= s->quantity;
        if (!row->stock) { // exhausted: line disappears
            int after = --SHOP->count - s->cursor;
            if (after)
                COPY(row, row + 1, after * sizeof *row);
            if (SHOP->count <= s->cursor && --s->cursor < 0)
                s->cursor = 0;
        }
    }
    s->quantity = 1;
    s->screen.drawn = 0;
    PLAY(SOUND_BUY);
}

ALWAYS void move_buy_cursor(BuyScreen *s, int by) {
    s->quantity = 1;
    s->cursor += by;
    PLAY(SOUND_MOVE);
    preview_purchase(s);
}

ALWAYS void add_sale(SellScreen *s, int kind, int id, int stock, int price, int rate) {
    s->rows[s->count++] = (ShopRow){kind, stock, id, price < 0 ? -price : price * rate / 100};
}

ALWAYS KeyButton *add_image_b(SellScreen *s, int image, int x, int y, int action, int repeats) {
    KeyButton *b = CREATE_IMAGE_B(0, s, image, x, y, action, 1, repeats);
    ADD(s, b);
    return b;
}

// A feature, in the color that says if the chosen equipment improves.
ALWAYS void print_stat_b(Canvas *c, const SellScreen *s, int stat) {
    int now = s->stats[stat], then = s->preview[stat];
    c->x = 175;
    c->y = 78 + 12 * stat;
    PRINT(c, TEXTS[TEXT_STATS + 3 * stat + (then == now ? 0 : then > now ? 1 : 2)], then);
}

ALWAYS void set_zenie(int amount) {
    do
        GAME->zenie = amount;
    while (GAME->zenie != amount);
}

// Sell the quantity chosen; a line exhausted leaves the list.
ALWAYS void sell_chosen(SellScreen *s) {
    if (!s->count)
        return;
    Offer *o = &s->offers[s->cursor];
    set_zenie(GAME->zenie + o->price * s->quantity);
    if (o->kind == OFFER_ITEM) {
        GAME->items[o->id] -= s->quantity;
    } else if (o->kind == OFFER_EQUIPMENT) {
        for (int i = 0; i < s->quantity; i++)
            REMOVE_ITEM(o->id);
    }
    o->count -= s->quantity;
    s->quantity = 1;
    if (!o->count) {
        s->count--;
        int after = s->count - s->cursor;
        if (after)
            COPY(o, o + 1, after * sizeof *o);
        if (s->count <= s->cursor && --s->cursor < 0)
            s->cursor = 0;
    }
    s->drawn = 0;
    PLAY_B(SOUND(SOUND_SOLD));
}

ALWAYS void move_sell_cursor(SellScreen *s, int step) {
    s->quantity = 1;
    s->cursor += step;
    PLAY_B(SOUND(SOUND_MOVE));
    REFRESH_PREVIEW(s);
}

// 080315B0.
BuyScreen *create_buy_screen(BuyScreen *s) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    clear_screen(&s->screen, TABLE_BuyScreen);
    s->cursor = 0;
    s->quantity = 1;
    Member *m = active_member();
    REFRESH_MEMBER(m);
    read_stats(&s->now, m);
    return s;
}

// 08031620
void destroy_buy_screen(BuyScreen *s, int release) {
    s->screen.methods = TABLE_BuyScreen;
    SHOP->count = 0;
    DESTROY_MENU(s);
    if (release)
        RELEASE(s);
}

// 08031644.
void preview_purchase(BuyScreen *s) {
    preview_row(&s->preview, &s->now, &SHOP->rows[s->cursor], &s->screen);
}

// 080316D6
void open_buy_screen(BuyScreen *s) {
    FILL_WORDS((MEM_PALETTE + 0x200), 0, 512);
    FILL_WORDS(MEM_PALETTE, 0, 512);
    DISPLAY_CONTROL = 0;
    for (int i = 0; i < 8; i++)
        BG_SCROLL[i] = 0;
    BG_CONTROL(1) = 0x1E83;
    FILL_WORDS(MEM_VRAM, 0, 0x9640);
    Rect cells = {0, 0, 30, 20};
    NUMBER_CELLS(&cells, (MEM_VRAM + 0xf000), 1);
    DISPLAY_CONTROL = 0x240; // Layer 1
    s->up = add_image(s, IMAGE_UP, 213, 12, ACTION_UP, 1);
    ADD(s, s->up);
    s->down = add_image(s, IMAGE_DOWN, 213, 49, ACTION_DOWN, 1);
    ADD(s, s->down);
    ADD(s, add_image(s, IMAGE_A, 12, 134, ACTION_BUY, 0));
    s->cancel = add_image(s, IMAGE_B, 12, 134, ACTION_CANCEL, 0);
    ADD(s, s->cancel);
    COPY_HALVES(MEM_PALETTE, DATA_palette, 512);
    COPY_HALVES((MEM_PALETTE + 0x200), DATA_palette, 512);
    ADD(s, CREATE_HAND(s));
    preview_purchase(s);
}

// 08031808
void add_shop_row(int kind, int id, int price, int stock) {
    SHOP->rows[SHOP->count++] = (ShopRow){kind, stock, id, price};
}

// 0803185C
void draw_buy_screen(BuyScreen *s) {
    Canvas c;
    CREATE_CANVAS(&c, 240, 160);
    FILL_STRIPES(&c, 0, 0, c.width, c.height);
    DRAW_FRAME(&c, (const Rect *)DATA_in_draw_buy_screen);
    c.font = SMALL_FONT;
    c.line_height = 14;
    c.colour = 2;
    c.shadow = 1;
    c.plot = DRAW_SHADOW;
    DRAW_RULE(&c, 16, 66, 224);
    DRAW_RULE(&c, 16, 132, 224);
    DRAW_BAR(&c, 168, 70, 128);
    DRAW_BAR(&c, 220, 27, 49);

    s->scroll = s->cursor - 1;
    if (s->scroll > SHOP->count - 3)
        s->scroll = SHOP->count - 3;
    if (s->scroll < 0)
        s->scroll = 0;
    s->up->enabled = s->cursor > 0;
    s->down->enabled = s->cursor < SHOP->count - 1;

    uint8_t pixels[972];
    const Letter *name = 0, *description = 0;
    const Icon *icon = 0; // original keeps those of the line before if Kind exceeds 1
    for (int i = 0; i < 3; i++) {
        int rank = s->scroll + i;
        if (rank >= SHOP->count)
            break;
        const ShopRow *row = &SHOP->rows[rank];
        if (row->kind == ROW_ITEM) {
            const Item *item = &ITEMS[row->id];
            name = TEXTS[item->name];
            description = TEXTS[item->description];
            icon = &item->small;
        } else if (row->kind == ROW_EQUIPMENT) {
            const Equipment *e = &EQUIPMENT[row->id];
            name = TEXTS[e->name];
            description = TEXTS[e->description];
            icon = &e->icon;
        }
        c.colour = GAME->zenie < row->price ? 117 : s->cursor == rank ? 6 : 2;
        UNPACK(icon->pixels, pixels);
        Rect at;
        at.left = 37 - icon->width / 2;
        at.top = 16 * i + 23 - icon->height / 2;
        at.right = at.left + icon->width;
        at.bottom = at.top + icon->height;
        DRAW_ICON(&c, pixels, &at);
        put_text_at(&c, 212, 16 * i + 25);
        c.align = 2;
        PRINT(&c, TEXTS[TEXT_PRICE], row->price);
        put_text_at(&c, 54, 16 * i + 25);
        c.align = 0;
        DRAW_FITTED(&c, 110, name);
        if (s->cursor == rank) {
            put_text_at(&c, 16, 79);
            c.colour = 2;
            DRAW_WRAPPED(&c, 148, description);
        }
    }

    c.shadow = 1;
    c.plot = DRAW_SHADOW;
    print_stat(&c, 78, TEXT_STATS, s->now.strength, s->preview.strength);
    print_stat(&c, 90, TEXT_STATS + 3, s->now.power, s->preview.power);
    print_stat(&c, 102, TEXT_STATS + 6, s->now.endurance, s->preview.endurance);
    print_stat(&c, 114, TEXT_STATS + 9, s->now.speed, s->preview.speed);
    const ShopRow *chosen = &SHOP->rows[s->cursor];
    if (chosen->kind == ROW_EQUIPMENT) {
        const Equipment *e = &EQUIPMENT[chosen->id];
        put_text_at(&c, 175, 126);
        PRINT(&c,
              TEXTS[MEMBER_LEVEL(active_member()) < e->level ? TEXT_LEVEL_TOO_LOW : TEXT_LEVEL_OK],
              e->level);
    }

    Letter buy[16];
    c.colour = 5;
    FORMAT(buy, TEXTS[TEXT_BUY], s->quantity);
    put_text_at(&c, 28, 145);
    DRAW_TEXT(&c, buy);
    int width = TEXT_WIDTH(c.font, buy);
    MOVE_IMAGE(s->cancel, width + 30, 134);
    put_text_at(&c, width + 46, 145);
    DRAW_TEXT(&c, TEXTS[TEXT_CANCEL]);
    c.colour = 2;
    c.align = 2;
    put_text_at(&c, 224, 145);
    PRINT(&c, TEXTS[TEXT_ZENIE], GAME->zenie);
    DRAW_CHILDREN(s, &c);
    SHOW_CANVAS(&c, (MEM_VRAM + 0x40));
    DESTROY_CANVAS(&c);
}

// 08031C4C
int buy_screen_action(BuyScreen *s, void *item, int action) {
    (void)item;
    switch (action) {
    case ACTION_BUY:
        buy_row(s);
        break;
    case ACTION_CANCEL:
        END_SCENE(1);
        return 1;
    case ACTION_UP:
        move_buy_cursor(s, -1);
        break;
    case ACTION_DOWN:
        move_buy_cursor(s, 1);
        break;
    }
    return 0;
}

// 08031D94
int buy_screen_keys(BuyScreen *s) {
    if (KEYS->pressed & KEY_LEFT) {
        if (s->quantity > 1) {
            s->quantity--;
            PLAY(SOUND_MOVE);
            s->screen.drawn = 0;
        } else {
            PLAY(SOUND_REFUSED);
        }
    }
    if (KEYS->pressed & KEY_RIGHT) {
        const ShopRow *row = &SHOP->rows[s->cursor];
        int more = s->quantity + 1;
        if (GAME->zenie >= more * row->price && (!row->stock || s->quantity < row->stock)) {
            s->quantity = more;
            PLAY(SOUND_MOVE);
            s->screen.drawn = 0;
        } else {
            PLAY(SOUND_REFUSED);
        }
    }
    return 0;
}

// 08031E46
int buy_cursor_place(const BuyScreen *s, Point *out) {
    if (!SHOP->count)
        return 0;
    out->x = 20;
    out->y = 16 * (s->cursor - s->scroll) + 23;
    return 1;
}

// 08031E84
SellScreen *create_sell_screen(SellScreen *s, int rate) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    clear_screen(&s->screen, TABLE_SellScreen);
    s->count = 0;
    s->cursor = 0;
    s->quantity = 1;
    Member *m = active_member();
    REFRESH_MEMBER(m);
    read_stats(&s->now, m);
    for (int i = 0; i < ITEM_COUNT; i++) {
        int price = ITEMS[i].price;
        if (price && GAME->items[i])
            add_sale(s, ROW_ITEM, i, GAME->items[i], price, rate);
    }
    for (int i = 0; i < EQUIPMENT_COUNT; i++) {
        if (!EQUIPMENT[i].price)
            continue;
        uint8_t stock = COUNT_FREE(i); // without those that someone wears
        if (stock)
            add_sale(s, ROW_EQUIPMENT, i, stock, EQUIPMENT[i].price, rate);
    }
    return s;
}

// 08031FB0
void destroy_sell_screen(SellScreen *s, int release) {
    s->screen.methods = TABLE_SellScreen;
    DESTROY_MENU(s);
    if (release)
        RELEASE(s);
}

// 08031FCE.
void preview_sale(SellScreen *s) {
    preview_row(&s->preview_stats, &s->now, &s->rows[s->cursor], &s->screen);
}

// ---------------------------------------------------------------------------
// Sales screen (table 08049B88), created by src/gameplay/shops.c: items and equipment of the bag
// with their price.

// 08032070
void open_sell_screen(SellScreen *s) {
    FILL_WORDS(PALETTE_SPRITES, 0, 512);
    FILL_WORDS(PALETTE_BG, 0, 512);
    REG16(0x00) = 0;
    for (int i = 0x10; i < 0x20; i += 2)
        REG16(i) = 0; // scrolling of the four planes
    REG16(0x0A) = 0x1E83;
    FILL_WORDS(VIDEO, 0, 0x9640);
    Rect cells = {0, 0, 30, 20};
    NUMBER_CELLS(&cells, VIDEO + 0xF000, 1);
    REG16(0x00) = 0x240;

    s->up = CREATE_IMAGE_B(0, s, IMAGE_UP, 213, 12, ACTION_UP, 1, 1);
    ADD(s, s->up);
    s->down = CREATE_IMAGE_B(0, s, IMAGE_DOWN, 213, 49, ACTION_DOWN, 1, 1);
    ADD(s, s->down);
    add_image_b(s, IMAGE_A, 12, 134, ACTION_CHOOSE, 0);
    s->cancel = add_image_b(s, IMAGE_B, 12, 134, ACTION_CANCEL, 0);
    COPY_WORDS(PALETTE_BG, SCREEN_PALETTE, 512);
    COPY_WORDS(PALETTE_SPRITES, SCREEN_PALETTE, 512);
    ADD(s, CREATE_HAND(s));
    REFRESH_PREVIEW(s);
}

// 080321D0
void draw_sell_screen(SellScreen *s) {
    uint8_t icon_pixels[972];
    Letter sale[14]; // "Sell x 99"
    Canvas c;
    CREATE_CANVAS(&c, 240, 160);
    FILL_STRIPES(&c, 0, 0, c.width, c.height);
    DRAW_FRAME(&c, (const Rect *)DATA_in_draw_sell_screen); // {8, 8, 232, 152}
    c.font_uintptr_t = SMALL_FONT_B;
    c.line_height = 14;
    c.colour = 2;
    c.shadow = 1;
    c.plot = DRAW_SHADOW;
    DRAW_RULE(&c, 16, 66, 224);
    DRAW_RULE(&c, 16, 132, 224);
    DRAW_UPRIGHT(&c, 168, 70, 128);
    DRAW_UPRIGHT(&c, 220, 27, 49);

    s->scroll = s->cursor - 1;
    if (s->scroll > s->count - SELL_ROWS)
        s->scroll = s->count - SELL_ROWS;
    if (s->scroll < 0)
        s->scroll = 0;
    s->up->enabled = s->cursor > 0;
    s->down->enabled = s->count - 1 > s->cursor;

    const Icon *icon = 0;
    const Letter *name = 0, *description = 0;
    for (int row = 0; row < SELL_ROWS; row++) {
        int n = s->scroll + row;
        if (n >= s->count)
            break;
        const Offer *o = &s->offers[n];
        if (o->kind == OFFER_ITEM) {
            const Item *item = &ITEMS[o->id];
            name = TEXTS[item->name];
            description = TEXTS[item->description];
            icon = &item->small;
        } else if (o->kind == OFFER_EQUIPMENT) {
            const Equipment *e = &EQUIPMENT[o->id];
            name = TEXTS[e->name];
            description = TEXTS[e->description];
            icon = &e->icon;
        }
        c.colour = s->cursor == n ? 6 : 2;
        UNPACK(icon->pixels, icon_pixels);
        Rect at;
        at.left = 37 - icon->width / 2;
        at.top = 16 * row + 23 - icon->height / 2;
        at.right = at.left + icon->width;
        at.bottom = at.top + icon->height;
        DRAW_ICON(&c, icon_pixels, &at);
        c.x = 212;
        c.y = 16 * row + 25;
        c.align = 2;
        PRINT(&c, TEXTS[TEXT_PRICE], o->price);
        c.x = 54;
        c.y = 16 * row + 25;
        c.align = 0;
        DRAW_FITTED(&c, 88, name);
        PRINT(&c, TEXTS[TEXT_QUANTITY], o->count);
        if (s->cursor == n) {
            c.x = 16;
            c.y = 79;
            c.colour = 2;
            DRAW_WRAPPED(&c, 148, description);
        }
    }

    c.shadow = 1;
    c.plot = DRAW_SHADOW;
    print_stat_b(&c, s, STRENGTH);
    print_stat_b(&c, s, POWER);
    print_stat_b(&c, s, ENDURANCE);
    print_stat_b(&c, s, SPEED);
    const Offer *chosen = &s->offers[s->cursor];
    if (chosen->kind == OFFER_EQUIPMENT) {
        const Equipment *e = &EQUIPMENT[chosen->id];
        c.x = 175;
        c.y = 126;
        int text = MEMBER_LEVEL(&GAME->members[GAME->active]) >= e->level ? TEXT_LEVEL_LOW
                                                                          : TEXT_LEVEL_OK_C;
        PRINT(&c, TEXTS[text], e->level);
    }

    c.colour = 5;
    FORMAT(sale, TEXTS[TEXT_SELL], s->quantity);
    c.x = 28;
    c.y = 145;
    DRAW_TEXT(&c, sale);
    int width = TEXT_WIDTH_B(c.font_uintptr_t, sale);
    MOVE_IMAGE_B(s->cancel, width + 30, 134);
    c.x = width + 46;
    c.y = 145;
    DRAW_TEXT(&c, TEXTS[TEXT_CANCEL]);
    c.colour = 2;
    c.align = 2;
    c.x = 224;
    c.y = 145;
    PRINT(&c, TEXTS[TEXT_ZENIE], GAME->zenie);
    DRAW_CHILDREN(s, &c);
    SHOW_CANVAS(&c, VIDEO + 0x40);
    DESTROY_CANVAS(&c);
}

// 080325C0
int sell_screen_action(SellScreen *s, int unused, int action) {
    (void)unused;
    switch (action) {
    case ACTION_CHOOSE:
        sell_chosen(s);
        break;
    case ACTION_CANCEL:
        END_SCENE(1);
        return 1;
    case ACTION_UP:
        move_sell_cursor(s, -1);
        break;
    case ACTION_DOWN:
        move_sell_cursor(s, 1);
        break;
    }
    return 0;
}

// 080326F4
int sell_screen_idle(SellScreen *s) {
    if (KEYS->pressed & KEY_LEFT) {
        if (s->quantity > 1) {
            s->quantity--;
            PLAY_B(SOUND(SOUND_MOVE));
            s->drawn = 0;
        } else {
            PLAY_B(SOUND(SOUND_REFUSED));
        }
    }
    if (KEYS->pressed & KEY_RIGHT) {
        if (s->quantity < s->offers[s->cursor].count) {
            s->quantity++;
            PLAY_B(SOUND(SOUND_MOVE));
            s->drawn = 0;
        } else {
            PLAY_B(SOUND(SOUND_REFUSED));
        }
    }
    return 0;
}

// 080327A2
int sell_hand_place(const SellScreen *s, Point *out) {
    if (!s->count)
        return 0;
    out->x = 20;
    out->y = (s->cursor - s->scroll) * 16 + 23;
    return 1;
}
