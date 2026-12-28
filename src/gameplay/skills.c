// Screens of techniques.
#include "../addresses.h"
#include <stdint.h>

typedef struct GameData GameData;
typedef struct Image Image;
typedef struct Skill Skill;
typedef struct SkillScreen SkillScreen;

typedef struct {
    uintptr_t methods;
    int32_t count;      // +4
    void *children[64]; // +8
    void *pushed;       // +0x108: part held in
    int32_t focus;      // +0x10c: selected element number
    int32_t drawn;      // +0x110: 0 for re-designing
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

struct Skill {
    uint8_t cost; // +0: 255, technique without level
    uint8_t unknown1[3];
    const uint8_t *icon; // +4: 32 × 16 pixels, arranged by 8 × 8 tiles
    uint8_t unknown8[4];
    uint16_t name;        // +12: numbers in TEXTS
    uint16_t description; // +14: numbers in TEXTS
    uint8_t unknown16[8];
};
_Static_assert(sizeof(Skill) == 24, "Skill");

typedef struct {
    volatile uint8_t level;
    uint8_t max;
} SkillLevel; // level: written and then reread until match

typedef struct {
    uint8_t unknown0[20];
    uint8_t form; // +14: FORMS line
    uint8_t unknown15;
    int16_t hp, max_hp; // +16
    uint8_t unknown1a[20];
    SkillLevel skills[7]; // +2E
    uint8_t unknown3c[44];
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
    uint8_t unknown85[1183];
    int32_t zenie; // +1268
    union {
        Member members[9];  // +1272
        Character party[8]; // +1272
    };
};
_Static_assert(sizeof(GameData) == 2208, "GameData");

struct SkillScreen {
    Screen screen;  // +0
    int32_t member; // +276: rank of character, rank of technique at home
    int32_t skill;  // +280: rank of character, rank of technique at home
    Image *lower;   // +284: L and R, only if the technique has levels
    Image *raise;   // +288: L and R, only if the technique has levels
};
_Static_assert(sizeof(SkillScreen) == 292, "SkillScreen");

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

// Hand that shows the chosen element of a screen.
typedef struct {
    uintptr_t methods;
    Screen *screen;  // +4
    int32_t blink;   // +8: count the images; bit 3, hidden hand
    uint8_t *pixels; // +12: 16 × 16
} Hand;

// Form of a character: his factory creates his actor and charges his data.
typedef struct {
    uint8_t unknown0[8];
    void *factory; // +8: methods +0 create, +4 load, +8 unload
    uint8_t unknown12[2];
    uint16_t sheet; // +14
    uint8_t unknown16[8];
} Form;

typedef struct {
    Screen screen;
    int32_t member;         // +0x114
    int32_t count;          // +0x118: known techniques
    int32_t scroll, cursor; // +0x11c
    Image *up, *down;       // +0x124
} Skills;

typedef void (*Void1)(void *);
typedef void (*SetNumber)(void *, int);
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
#define SHEETS ((const void *const *)DATA_sheets_6b6bb4) // graphs, numbered from 10 (086B6BDC)
#define ITEM_COUNT 83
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
#define RUN_SCENE(s) CALL(int (*)(void *), ROM_run_modal_scene)(s)
#define END_SCENE(result) CALL(void (*)(int), ROM_end_scene)(result)
#define PRINT(c, ...) CALL(void (*)(Canvas *, const Letter *, ...), ROM_draw_format)(c, __VA_ARGS__)
#define DRAW_WRAPPED(c, width, text)                                                               \
    CALL(void (*)(Canvas *, int, const Letter *), ROM_draw_wrapped)(c, width, text)
#define TEXT_WIDTH(font, text) CALL(int (*)(uintptr_t, const Letter *), ROM_text_width)(font, text)
#define DRAW_ICON(c, pixels, area)                                                                 \
    CALL(void (*)(Canvas *, const void *, const Rect *), ROM_copy_rect_packed)(c, pixels, area)
#define DRAW_BAR(c, x, top, bottom)                                                                \
    CALL(void (*)(Canvas *, int, int, int), ROM_draw_upright)(c, x, top, bottom)
#define DRAW_RULE(c, left, y, right)                                                               \
    CALL(void (*)(Canvas *, int, int, int), ROM_draw_rule)(c, left, y, right)
#define CREATE_CANVAS(c, width, height)                                                            \
    CALL(Canvas *(*)(Canvas *, int, int), ROM_create_canvas)(c, width, height)
#define DESTROY_CANVAS(c) CALL(void (*)(Canvas *, int), ROM_destroy_canvas)(c, 0)
#define SHOW_CANVAS(c)                                                                             \
    CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles)(c, (MEM_VRAM + 0x40))
#define DRAW_FRAME(s, c, title, children)                                                          \
    CALL(void (*)(void *, Canvas *, int, int), ROM_draw_menu_page)(s, c, title, children)
#define CHARACTER_SKILL(c, n) CALL(const Skill *(*)(const Character *, int), ROM_known_attack)(c, n)
#define SKILL_ICON(to, skill)                                                                      \
    CALL(void (*)(uint8_t *, const Skill *), ROM_draw_skill_icon)(to, skill)
#define CREATE_IMAGE                                                                               \
    CALL(Image *(*)(Image *, void *, int, int, int, int, int, int), ROM_create_key_button)
#define CREATE_LABEL                                                                               \
    CALL(void *(*)(void *, void *, int, int, const Letter *, int, int, uintptr_t), ROM_create_label)
#define NO_LEVEL 255
enum { ACTION_CANCEL = 1, ACTION_LOWER = 4, ACTION_RAISE };
#define EFFECTS_B RAM_sound_effects // 03003898 + 0x5C4
#define SMALL_FONT DATA_font
#define SOUND(n) (DATA_sound + 12 * (n))
#define FILL_WORDS(to, value, bytes)                                                               \
    CALL(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_words)(to, value, bytes)
#define UNPACK(from, to) CALL(void (*)(const void *, void *), ROM_unpack_03d940)(from, to)
#define PLAY_B(sound)                                                                              \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS_B, sound, 64, 0)
#define KNOWN_ATTACK(m, rank) CALL(const Skill *(*)(const Member *, int), ROM_known_attack)(m, rank)
#define NUMBER_CELLS(cells, map, first)                                                            \
    CALL(void (*)(const Rect *, uintptr_t, int), ROM_number_map_cells)(cells, map, first)
#define SHOW_CANVAS_B(c, to) CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles)(c, to)
#define DRAW_BACKDROP(c) CALL(void (*)(Canvas *), ROM_draw_backdrop)(c)
#define DRAW_CHILDREN(s, c) CALL(void (*)(void *, Canvas *), ROM_draw_menu_items)(s, c)
#define DRAW_TEXT(c, text) CALL(void (*)(Canvas *, const Letter *), ROM_draw_text)(c, text)
#define DISPLAY_CONTROL (*(volatile uint16_t *)IO_DISPCNT)
#define BG0_CONTROL (*(volatile uint16_t *)IO_BG0CNT)
#define SHOW_BG0 0x100
#define PANEL_MAP (MEM_VRAM + 0xf800)
#define PANEL_TILES (MEM_VRAM + 0x9640) // 0x259 tile of the layer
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

ALWAYS Member *screen_member(const SkillScreen *s) { return &GAME->members[s->member]; }

// 0801711C.
void load_form(const Form *f) { METHOD(Void1, f->factory, 4)(f->factory); }

// 0801712C.
void unload_form(const Form *f) { METHOD(Void1, f->factory, 8)(f->factory); }

// 0801713C
const void *form_sheet(const Form *f) { return SHEETS[f->sheet]; }

// 0801714A
void *create_form(const Form *f) { return METHOD(void *(*)(void *), f->factory, 0)(f->factory); }

// 08017160.
Skills *create_skills(Skills *s, int member) {
    if (!s) {
        s = ALLOCATE(sizeof *s);
        if (!s)
            return 0;
    }
    clear_screen(&s->screen, TABLE_Skills);
    s->cursor = 0;
    s->member = member;
    s->scroll = 0;
    s->count = GAME->party[member].skill_count;
    return s;
}

// 080171A8
void open_skills(Skills *s) {
    add_select_cancel(s);
    if (s->count > 2) {
        s->up = CREATE_IMAGE(0, s, IMAGE_UP, 212, 40, ACTION_UP, 0, 0);
        s->down = CREATE_IMAGE(0, s, IMAGE_DOWN, 212, 112, ACTION_DOWN, 1, 0);
        ADD(s, s->up);
        ADD(s, s->down);
    }
    add_neighbours(s, TEXT_JOURNAL, TEXT_INVENTORY);
    ADD(s, create_hand(0, s));
}

// 08017350
void draw_skills(Skills *s) {
    Canvas c;
    uint8_t icon[264]; // 24 × 11
    CREATE_CANVAS(&c, 240, 160);
    DRAW_FRAME(s, &c, TEXT_STATUS, 1);
    const Character *who = &GAME->party[s->member];
    int row = s->cursor & ~1;
    if (s->scroll < row - 4)
        s->scroll = row - 4;
    if (s->scroll > s->cursor)
        s->scroll = row;
    if (s->scroll < 0)
        s->scroll = 0;
    if (s->count > 2) {
        s->up->enabled = s->cursor >= 2;
        s->down->enabled =
            (int)((uint32_t)s->cursor >> 1 << 1) < (int)((uint32_t)(s->count - 1) >> 1 << 1);
        DRAW_BAR(&c, 219, 55, 112);
        DRAW_RULE(&c, 40, 80, 88);
        DRAW_RULE(&c, 136, 80, 184);
    }
    c.font = FONT;
    c.line_height = 12;
    c.shadow = 1;
    c.plot = DRAW_SHADOW;
    c.align = 1;
    for (int i = 0; i < 4; i++) {
        int n = s->scroll + i;
        if (s->count <= n)
            break;
        const Skill *skill = CHARACTER_SKILL(who, n);
        c.x = (i & 1) * 96 + 64;
        c.y = i / 2 * 52 + 40;
        c.colour = s->cursor == n ? 6 : 2;
        DRAW_WRAPPED(&c, 96, TEXTS[skill->name]);
        Rect area = {c.x - 12, c.y - 8, c.x + 12, c.y + 3};
        SKILL_ICON(icon, skill);
        DRAW_ICON(&c, icon, &area);
        if (skill->cost != 255) {
            c.y += 12;
            PRINT(&c, TEXTS[TEXT_SKILL_LEVEL], who->skills[n].level + 1);
        }
    }
    SHOW_CANVAS(&c);
    DESTROY_CANVAS(&c);
}

// 080174E8
int skills_action(Skills *s, void *sender, int action) {
    switch (action) {
    case ACTION_A: {
        PLAY(SOUND_CHOOSE);
        int member = s->member, skill = s->cursor;
        SkillScreen *o = ALLOCATE(sizeof *o);
        if (o) {
            clear_screen(&o->screen, TABLE_SkillScreen);
            o->member = member;
            o->skill = skill;
        }
        RUN_SCENE(o);
        return 0;
    }
    case ACTION_B:
        PLAY(SOUND_CHOOSE);
        END_SCENE(1);
        return 1;
    case ACTION_L:
        PLAY(SOUND_CHOOSE);
        END_SCENE(2);
        return 1;
    case ACTION_R:
        PLAY(SOUND_CHOOSE);
        END_SCENE(3);
        return 1;
    case ACTION_UP:
        PLAY(SOUND_MOVE);
        s->cursor -= 2;
        if (s->cursor < 0)
            s->cursor = 0;
        s->screen.drawn = 0;
        return 0;
    case ACTION_DOWN:
        PLAY(SOUND_MOVE);
        s->cursor += 2;
        if (s->cursor >= s->count)
            s->cursor = s->count - 1;
        s->screen.drawn = 0;
        return 0;
    }
    return 0;
}

// 080175FC
int skills_input(Skills *s) {
    uint16_t pressed = KEYS->pressed;
    if (pressed & KEY_START) {
        PLAY(SOUND_CHOOSE);
        return 4;
    }
    if (pressed & (KEY_LEFT | KEY_RIGHT)) {
        PLAY(SOUND_MOVE);
        s->cursor ^= 1;
        if (s->cursor >= s->count)
            s->cursor = s->count - 1;
        s->screen.drawn = 0;
    }
    return 0;
}

// 0801765E
int skills_cursor(const Skills *s, Point *out) {
    if (!s->count)
        return 0;
    int n = s->cursor - s->scroll;
    out->x = (n & 1) * 96 + 16;
    out->y = (n >> 1) * 52 + 37;
    return 1;
}

// 08029014
void open_skill_screen(SkillScreen *s) {
    const Letter *cancel = TEXTS[TEXT_CANCEL];
    ADD(s, CREATE_IMAGE(0, s, IMAGE_B, 12, 76, ACTION_CANCEL, 1, 0));
    ADD(s, CREATE_LABEL(0, s, 28, 88, cancel, 5, 0, SMALL_FONT));
    FILL_WORDS(PANEL_MAP, 0, 0x800);
    FILL_WORDS(PANEL_TILES, 0, 26 * 13 * 64);
    Rect cells = {2, 5, 28, 18};
    NUMBER_CELLS(&cells, PANEL_MAP, 0x259);
    if (KNOWN_ATTACK(screen_member(s), s->skill)->cost != NO_LEVEL) {
        s->lower = CREATE_IMAGE(0, s, IMAGE_LEFT, 140, 77, ACTION_LOWER, 1, 0);
        s->raise = CREATE_IMAGE(0, s, IMAGE_RIGHT, 180, 77, ACTION_RAISE, 1, 0);
        ADD(s, s->lower);
        ADD(s, s->raise);
    }
    BG0_CONTROL = 0x1F83;
    DISPLAY_CONTROL |= SHOW_BG0;
}

// 08029118
void close_skill_screen(SkillScreen *s) {
    DISPLAY_CONTROL &= ~SHOW_BG0;
    if (s)
        METHOD(SetNumber, s, 0)(s, 1);
}

// 08029138
void draw_skill_icon(uint8_t *to, const Skill *skill) {
    UNPACK((const void *)DATA_cadre_technique, to);
    for (int y = 0; y < 8; y++) {
        int row = y + 3;
        int start = (row & 7) * 8 + (row < 8 ? 0 : 4 * 64);
        for (int x = 0; x < 16; x++) {
            int column = x + 3;
            to[24 * (y + 2) + x + 4] = skill->icon[start + (column >> 3) * 64 + (column & 7)];
        }
    }
}

// 08029192
void draw_skill_screen(SkillScreen *s) {
    Canvas c;
    CREATE_CANVAS(&c, 208, 104);
    DRAW_BACKDROP(&c);
    const Member *m = screen_member(s);
    const Skill *skill = KNOWN_ATTACK(m, s->skill);
    c.font = SMALL_FONT;
    c.shadow = 1;
    c.plot = DRAW_SHADOW;
    c.line_height = 12;

    uint8_t icon[24 * 11];
    Rect at = {14, 6, 14 + 24, 6 + 11};
    draw_skill_icon(icon, skill);
    DRAW_ICON(&c, icon, &at);
    c.colour = 5;
    c.x = 40;
    c.y = 15;
    DRAW_TEXT(&c, TEXTS[skill->name]);
    c.colour = 117;
    c.x = 14;
    c.y = 27;
    DRAW_WRAPPED(&c, 180, TEXTS[skill->description]);

    if (skill->cost != NO_LEVEL) {
        s->lower->enabled = m->skills[s->skill].level != 0;
        s->raise->enabled = m->skills[s->skill].level != m->skills[s->skill].max;
        c.colour = 3;
        c.x = 169;
        c.y = 88;
        c.align = 1;
        PRINT(&c, (const Letter *)DATA_in_draw_skill_screen, m->skills[s->skill].level + 1); // "%d"
    }
    DRAW_CHILDREN(s, &c);
    SHOW_CANVAS_B(&c, PANEL_TILES);
    DESTROY_CANVAS(&c);
}

// 080292E0
int skill_screen_action(SkillScreen *s, void *item, int action) {
    (void)item;
    if (action == ACTION_CANCEL) {
        PLAY_B(SOUND(SOUND_CHOOSE));
        END_SCENE(1);
        return 1;
    }
    if (action == ACTION_LOWER || action == ACTION_RAISE) {
        volatile uint8_t *level = &screen_member(s)->skills[s->skill].level;
        uint8_t wanted = action == ACTION_LOWER ? *level - 1 : *level + 1;
        do
            *level = wanted;
        while (*level != wanted);
        s->screen.drawn = 0;
    }
    return 0;
}

// 08029372
int skill_screen_idle(void) { return 0; }
