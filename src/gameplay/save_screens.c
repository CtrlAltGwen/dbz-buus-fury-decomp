// Save, load and delete screens.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Canvas Canvas;
typedef struct SaveScreen SaveScreen;
typedef struct Screen Screen;

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

// 52 bytes drawing area, with its text.
struct Canvas {
    uint8_t align;       // +0: 0 left, 1 centered, 2 right
    uint8_t line_height; // +1: 0 left, 1 centered, 2 right
    uint8_t shadow;      // +2
    uint8_t colour;      // +3
    int32_t x;           // +4
    int32_t y;           // +8
    uintptr_t font;      // +12
    Rect clip;           // +16
    uintptr_t plot;      // +32: Draws a letter
    uint8_t *pixels;     // +36
    int32_t width;       // +40
    int32_t height;      // +44
    int32_t size;        // +48
};
_Static_assert(sizeof(Canvas) == 52, "Canvas");

// Element screen (276 bytes).
struct Screen {
    uintptr_t methods; // +0
    int32_t count;     // +4
    void *items[64];   // +8
    void *focus;       // +264: element pressed, which receives the keys alone
    int32_t choice;    // +268: row of the selected element
    int32_t drawn;     // +272: 0 asks for a new drawing
};
_Static_assert(sizeof(Screen) == 276, "Screen");

// Summary of a sheet for the selected screens (128 bytes).
typedef struct {
    const uint8_t *sheet; // +0: sprite form
    int32_t available;    // +4
    int32_t member;       // +8
} SlotMember;

typedef struct {
    int32_t used;            // +0
    uint16_t chapter, place; // +4: texts of the chapter and the place
    int32_t minutes;         // +8
    int32_t count;           // +12
    SlotMember members[9];   // +16
    int32_t active;          // +124
} Slot;

typedef struct {
    uintptr_t methods;
    Screen *screen;  // +4
    int32_t enabled; // +8: displayed and active
} Button;

struct Actor {
    uintptr_t methods;
    uint8_t unknown4[12];
    uint8_t direction; // +16
    uint8_t unknown17[91];
    int32_t screen_x, screen_y; // +108
};

// Choice of part: two out of three cards visible.
typedef struct {
    Screen base;
    int32_t title, empty_text;   // +0x114: text numbers
    int32_t shown;               // +0x11C: first sheet with sprites in place, -1: none
    int32_t scrolls;             // +0x120: allows both arrows
    uint8_t colour, pad125[3];   // +0x124: color of the selected plug
    int32_t first;               // +0x128: first sighting
    Slot slots[3];               // +0x12C
    Button *up, *down, *confirm; // +0x2AC
    Actor *icons[2][8];          // +0x2B8
} SlotScreen;

typedef struct {
    int32_t x, y;
} Point;

struct SaveScreen {
    union {
        SlotScreen base; // +0
        struct {
            Screen screen;      // +0
            int32_t slot;       // +276
            Point place;        // +280: where the player will take over
            int32_t save_point; // +288
        };
    };
    int32_t save_point_word; // +760: last save_game argument
    Point position;          // +764
};
_Static_assert(sizeof(SaveScreen) == 772, "SaveScreen");

typedef struct {
    int16_t x, y;
} Point16;

// Cellar expression machine (108 bytes).
typedef struct {
    int32_t count, values[16];  // +0, +4
    int32_t loops, counters[4]; // +68, +72
    int32_t *context;           // +88: four variables of the caller, or locals
    int32_t locals[4];          // +92
} Program;

// Character (104 bytes). Half words and equipment are written and read until concordance.
typedef struct {
    uint8_t flags; // +0: bit 0 present, bit 1 available at the backup point
    uint8_t unknown1[11];
    uint8_t commands, unknown13[7]; // +12: number of orders
    uint8_t form, command;          // +20: index in FORMS; selected command
    uint8_t unknown22[38];
    volatile int32_t equipment[4]; // +60: object carried at each location
    uint8_t unknown76[28];
} Member;

typedef struct {
    uint32_t id : 28, owner : 4;
} Item; // owner: 0 free, otherwise carrier rank + 1

// 03001068
typedef struct {
    uint8_t active; // +0: character played
    uint8_t flags;  // +1: GAME_...
    uint8_t unknown2[83];
    uint8_t events[56];            // +0x55: scenario indicators, one bit each
    uint8_t visited[87];           // +0x8D: places seen, one bit each
    int32_t item_count;            // +0xE4
    Item items[250];               // +0xE8
    int32_t frames;                // +0x4D0: play time; start time is removed during game
    int32_t countdown;             // +0x4D4
    uint32_t elapsed;              // +0x4D8
    int32_t boost_time;            // +0x4DC: remaining bonus images
    int32_t boost[4];              // +0x4E0
    uint8_t boost_kind, pad4f1[3]; // +0x4F0
    int32_t zenie;                 // +0x4F4: after src/gameplay/menu_parts.c
    Member members[9];             // +0x4F8
    uint8_t map[3], pad8a3;        // +0x8A0: map, taken by 08008D44
    Point16 position;              // +0x8A4
} GameData;

typedef struct {
    SlotScreen base;
    int32_t deleting; // +0x2F8: the button erases instead of loading
} LoadScreen;

typedef struct {
    Screen base;
    int32_t slot;       // +0x114
    Point position;     // +0x118
    int32_t save_point; // +0x120
} SavingScreen;

typedef struct {
    int8_t dx, dy;
    uint8_t width, height;
    uint32_t attributes;
    const uint8_t *pixels;
} Frame;

// Screen 08049B00 (0801E4E0...), of the same size; probably "Single Player" and the game with
// several.
typedef struct {
    Screen base;
    int32_t unknown114[3];
} ModeScreen;

// Sprite of a fixed image (44 bytes).
typedef struct {
    uintptr_t methods;
    int32_t unknown4;
    uint8_t flags, pad9[3];    // +8
    uint16_t tile, tile_bytes; // +12
    int32_t unknown16[4];
    Point at;           // +32
    const Frame *frame; // +40
} Still;

typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;
typedef uint16_t Letter;
#define INLINE static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))
#define REG16(a) (*(volatile uint16_t *)(a))

enum {
    GAME_USED = 1,   // a written sheet
    GAME_MARKER = 2, // an indicator is displayed
    GAME_COUNTDOWN = 4,
    GAME_SAVE_POINT = 8, // given by save_game caller; makes available other characters
    GAME_ELAPSED = 16,
    GAME_WAIT_CLEAR = 32, // waits for the player to be on free boxes
};

#define GAME ((GameData *)RAM_game)
#define LAST_SLOT (*(int32_t *)RAM_last_slot)
#define MAP ((uint8_t *)RAM_map_state)
#define DISPLAY RAM_display
#define SPRITE_SHOWN RAM_idle_001b0c
#define MANAGER ((void *)RAM_actors)
#define KEYS RAM_input
#define TEXTS ((const uint16_t *const *)DATA_texts)
#define FONT DATA_font
#define BIG_FONT DATA_button_font
#define PALETTE DATA_palette
#define FORMS DATA_forms // 24 byte cards
#define ALLOC CALL(void *(*)(unsigned), ROM_allocate_block)
#define FILL CALL(void (*)(void *, int, unsigned), ROM_fill_words)
#define MOVE CALL(void (*)(void *, const void *, unsigned), ROM_copy_words)
#define COPY_HALVES CALL(void (*)(uintptr_t, uintptr_t, unsigned), ROM_copy_halves)
#define COPY CALL(void (*)(void *, const void *, unsigned), ROM_copy_block)
#define CONSTRUCT CALL(void (*)(void *, void *, unsigned, uintptr_t), ROM_construct_array)
#define COPY_CONSTRUCT                                                                             \
    CALL(void (*)(void *, const void *, const void *, unsigned, uintptr_t),                        \
         ROM_copy_construct_array)
#define RUN_SCENE CALL(int (*)(void *), ROM_run_modal_scene)
#define CHANGE_SCENE CALL(void (*)(void *), ROM_change_scene)
#define END_SCENES CALL(void (*)(int), ROM_end_scene)
#define RUN_DIALOGUE CALL(void (*)(uintptr_t, int32_t *), ROM_run_dialogue)
#define PLAY_EFFECT CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)
#define ADD_ACTOR CALL(void (*)(void *, void *), ROM_append_actor)
#define CLEAR_ACTORS CALL(void (*)(void *), ROM_clear_actors)
#define ADD_ITEM CALL(void (*)(Screen *, void *), ROM_menu_add)
#define TEXT_WIDTH CALL(int (*)(uintptr_t, const uint16_t *), ROM_text_width)
#define PRINT CALL(void (*)(Canvas *, const uint16_t *, ...), ROM_draw_format)
#define CREATE_CANVAS CALL(void (*)(Canvas *, int, int), ROM_create_canvas)
#define DESTROY_CANVAS CALL(void (*)(Canvas *, int), ROM_destroy_canvas)
#define SHOW_CANVAS CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles)
#define NUMBER_CELLS CALL(void (*)(const Rect *, uintptr_t, int), ROM_number_map_cells)

// (element or 0, screen, image, x, y, key, active, repeat)
#define CREATE_ICON                                                                                \
    CALL(Button *(*)(void *, void *, int, int, int, int, int, int), ROM_create_key_button)

// (element or 0, screen, x, y, text, color, alignment, cast)
#define CREATE_LABEL                                                                               \
    CALL(void *(*)(void *, void *, int, int, const uint16_t *, int, int, uintptr_t),               \
         ROM_create_label)

// (element or 0, screen): cursor, placed by the +28 method of the screen
#define CREATE_CURSOR CALL(void *(*)(void *, void *), ROM_create_hand)

#define DIVIDE_3600 CALL(uint64_t (*)(int32_t), ROM_divide_by_3600)
#define DIVIDE_60 CALL(uint64_t (*)(uint32_t), ROM_divide_by_60_unsigned)
#define BLACK_PALETTES()                                                                           \
    (FILL((void *)(MEM_PALETTE + 0x200), 0, 512), FILL((void *)MEM_PALETTE, 0, 512))

// Keys transmitted to the +32 method.
enum { KEY_A, KEY_B, KEY_UP, KEY_DOWN, KEY_L = 6, KEY_R };

#define PRESSED (*(const volatile uint16_t *)(KEYS + 4))
enum { PAD_RIGHT = 0x10, PAD_LEFT = 0x20, PAD_UP = 0x40, PAD_DOWN = 0x80 };
#define TAKE_TILES CALL(int (*)(void *, int), ROM_take_tiles)
#define ALWAYS static inline __attribute__((always_inline))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define EFFECTS RAM_sound_effects // 03003898 + 0x5C4
#define KEYS_B ((const Keys *)RAM_input)
#define SOUND(n) (DATA_sound + 12 * (n))
#define PLAY(sound)                                                                                \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, sound, 64, 0)
#define FILL_WORDS(to, value, bytes)                                                               \
    CALL(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_words)(to, value, bytes)
#define REG_DISPCNT (*(volatile uint16_t *)IO_DISPCNT)
#define REG_BG0CNT (*(volatile uint16_t *)IO_BG0CNT)
#define SHOW_BG0 0x100
#define TITLE_FONT DATA_title_font
#define TEXT(n) (((const Letter *const *)DATA_texts)[n])
#define SCREEN_MAP (MEM_VRAM + 0xf800)
#define SCREEN_TILES (MEM_VRAM + 0x9640) // tile 601
#define ADD(s, item) CALL(void (*)(void *, void *), ROM_menu_add)(s, item)
#define CREATE_KEY                                                                                 \
    CALL(void *(*)(void *, void *, int, int, int, int, int, int), ROM_create_key_button)
#define DRAW_TEXT(c, text) CALL(void (*)(Canvas *, const Letter *), ROM_draw_text)(c, text)
#define DRAW_WRAPPED(c, width, text)                                                               \
    CALL(void (*)(Canvas *, int, const Letter *), ROM_draw_wrapped)(c, width, text)
#define END_SCENE(result) CALL(void (*)(int), ROM_end_scene)(result)
void load_slot(GameData *g, int slot);
void new_game(GameData *g);
void erase_slot(int slot);
void draw_rule(const Canvas *c, int left, int y, int right);
void start_clock(GameData *g);
void draw_upright(const Canvas *c, int x, int top, int bottom);
const uint8_t *saved_map(const GameData *g);
Program *evaluate_command(Program *p, const uint8_t *const *command, int32_t *context);
void delete_slot(Slot *s, int i);

// Method of offsets relative to the beginning of their table.
INLINE uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const uintptr_t *)(table + offset);
}

INLINE void destroy(void *object) {
    if (object)
        ((void (*)(void *, int))method(object, 0))(object, 1);
}

INLINE void redraw(void *screen) { ((void (*)(void *))method(screen, 36))(screen); }

INLINE void init_screen(Screen *s, uintptr_t methods) {
    s->count = 0;
    s->focus = 0;
    s->choice = 0;
    s->drawn = 0;
    s->methods = methods;
}

// Divisions of the cartridge: stays in r0, quotient in r1.
INLINE int32_t quotient(uint64_t pair) { return pair >> 32; }

// Go to the nearest available character in a sense; renders 0 if there is none.
INLINE int select_neighbour(Slot *s, int step) {
    for (int i = 0; i < s->count; i++) {
        if (s->members[i].member != s->active)
            continue;
        for (i += step; i >= 0 && i < s->count; i += step) {
            if (s->members[i].available) {
                s->active = s->members[i].member;
                return 1;
            }
        }
        return 0;
    }
    return 0;
}

INLINE void number_screen(uintptr_t map) {
    Rect cells = {0, 0, 30, 20};
    NUMBER_CELLS(&cells, map, 1);
}

INLINE void play_menu_sound(uintptr_t effect) {
    PLAY_EFFECT(*(const uint32_t *)DATA_in_play_menu_sound + 0x5c4, effect, 64, 0);
}

INLINE void reset_scrolling(void) {
    for (int i = 0; i < 8; i++)
        REG16(IO_BG0HOFS + 2 * i) = 0;
}

INLINE void move_choice(Screen *s, int key) {
    if (key == KEY_UP) {
        if (s->choice)
            s->choice--;
        s->drawn = 0;
    } else if (key == KEY_DOWN) {
        if (s->choice < 2)
            s->choice++;
        s->drawn = 0;
    }
}

INLINE void black_out(void) {
    BLACK_PALETTES();
    REG16(IO_DISPCNT) = 0;
}

INLINE void renew_slot_screen(SlotScreen *s) {
    s->shown = -1;
    s->base.drawn = 0;
}

// Request confirmation (08049CEC) before deleting.
INLINE void delete_chosen_slot(LoadScreen *s) {
    Screen *screen = &s->base.base;
    if (!s->base.slots[screen->choice].used)
        return;
    Screen *question = ALLOC(sizeof *question);
    if (question)
        init_screen(question, TABLE_DeleteQuestion);
    if (RUN_SCENE(question) != 2)
        return;
    delete_slot(s->base.slots, screen->choice);
    s->base.confirm->enabled = 0;
    renew_slot_screen(&s->base);
}

INLINE void open_world_scene(void) {
    uintptr_t *world = ALLOC(4);
    if (world)
        *world = TABLE_WorldScene;
    CHANGE_SCENE(world);
}

// Fold, map and position of the plug, then melt in reverse.
INLINE void resume_game(const Slot *slot, int index) {
    load_slot(GAME, index);
    GAME->active = slot->active;
    GAME->boost_time = 0;
    start_clock(GAME);
    const uint8_t *map = saved_map(GAME);
    int32_t *fade = ALLOC(0x40c);
    if (fade) {
        CALL(void (*)(void *), ROM_init_palette_fade)(fade);
        fade[0] = TABLE_FadeToBlack;
        fade[0x408 / 4] = 16;
        fade[0x404 / 4] = 0;
    }
    RUN_SCENE(fade);
    open_world_scene();
    CALL(void (*)(uint8_t *, int, int, const Point16 *, int, int), ROM_enter_play_map)
    (MAP, map[0], map[1], &GAME->position, GAME->map[2], 1);
    CALL(void (*)(uintptr_t), ROM_load_form)(FORMS + GAME->members[GAME->active].form * 24);
    int32_t *arrival = ALLOC(12);
    if (arrival) {
        arrival[0] = TABLE_WorldFadeIn;
        arrival[1] = 0;
        arrival[2] = 4;
    }
    RUN_SCENE(arrival);
}

INLINE void start_chosen_slot(LoadScreen *s) {
    redraw(s);
    CALL(void (*)(uintptr_t), ROM_display_reset)(DISPLAY);
    int index = s->base.base.choice;
    LAST_SLOT = index;
    if (s->base.slots[index].used) {
        resume_game(&s->base.slots[index], index);
        return;
    }
    new_game(GAME);
    start_clock(GAME);
    open_world_scene();
    RUN_DIALOGUE(DATA_scripts_4_tableau, 0);
}

INLINE void set_load_mode(LoadScreen *s, int title, int colour, int deleting, int enabled) {
    s->base.title = title;
    s->base.colour = colour;
    s->deleting = deleting;
    s->base.confirm->enabled = enabled;
    play_menu_sound(DATA_sound_open);
    s->base.base.drawn = 0;
}

INLINE Still *create_still(const Frame *frame, const Point *at) {
    Still *still = ALLOC(sizeof *still);
    if (!still)
        return still;
    int bytes = frame->width * frame->height;
    still->tile_bytes = bytes;
    int tile = TAKE_TILES(MANAGER, bytes);
    if (tile == -1) { // cup the tiles, then start again
        CALL(void (*)(void *, int), ROM_make_tile_room)(MANAGER, bytes);
        tile = TAKE_TILES(MANAGER, bytes);
    }
    still->tile = tile;
    still->methods = TABLE_Picture;
    still->frame = frame;
    still->at = *at;
    still->flags = 0x3a;
    MOVE((void *)((MEM_VRAM + 0x10000) + still->tile * 32), frame->pixels,
         frame->width * frame->height);
    return still;
}

// Empty the bottom 0 and put a window on these boxes.
ALWAYS void open_window(int bytes, int left, int top, int right, int bottom) {
    FILL_WORDS(SCREEN_MAP, 0, 2048);
    FILL_WORDS(SCREEN_TILES, 0, bytes);
    Rect cells = {left, top, right, bottom};
    CALL(void (*)(const Rect *, uintptr_t, unsigned), ROM_number_map_cells)
    (&cells, SCREEN_MAP, 601);
    REG_BG0CNT = 0x1F80;
    REG_DISPCNT |= SHOW_BG0;
}

ALWAYS void close_window(Screen *s) {
    REG_DISPCNT &= ~SHOW_BG0;
    if (s)
        METHOD(void (*)(Screen *, int), s, 0)(s, 1);
}

// This size canvas, with its frame and a first centered text.
ALWAYS void begin_window(Canvas *c, int width, int height, uintptr_t font, int colour,
                         const Letter *title) {
    CALL(void (*)(Canvas *, int, int), ROM_create_canvas)(c, width, height);
    CALL(void (*)(Canvas *), ROM_draw_backdrop)(c);
    c->align = 1;
    c->shadow = 1;
    c->plot = (ROM_draw_letter_shadow | 1);
    c->font = font;
    c->x = width / 2;
    c->y = 20;
    c->colour = colour;
    DRAW_TEXT(c, title);
}

ALWAYS void finish_window(Screen *s, Canvas *c) {
    CALL(void (*)(Screen *, Canvas *), ROM_draw_menu_items)(s, c);
    CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles)(c, SCREEN_TILES);
    CALL(void (*)(Canvas *, int), ROM_destroy_canvas)(c, 0);
}

ALWAYS void add_choice(Screen *s, int key, int x, const Letter *text) {
    ADD(s, CREATE_KEY(0, s, key, x, 60, key, 1, 0));
    ADD(s, CREATE_LABEL(0, s, x + 16, 72, text, 5, 0, FONT));
}

// 08004BC0
void read_slot(Slot *s, int slot) {
    load_slot(GAME, slot);
    s->used = GAME->flags & GAME_USED;
    if (!s->used) {
        s->minutes = 0;
        s->chapter = 0;
        s->place = 0;
        return;
    }
    s->place = CALL(int (*)(const uint8_t *), ROM_map_title)(saved_map(GAME));
    s->minutes = quotient(DIVIDE_3600(GAME->frames));
    Program chapter;
    evaluate_command(&chapter, (const uint8_t *const *)DATA_scripts_6_tableau, 0);
    s->chapter = chapter.values[0];
    s->active = GAME->active;
    for (int i = 0; i < 9; i++) {
        const Member *m = &GAME->members[i];
        if (s->active != i && !(m->flags & 1))
            continue;
        SlotMember *entry = &s->members[s->count++];
        entry->member = i;
        entry->sheet = CALL(const uint8_t *(*)(uintptr_t), ROM_form_sheet)(FORMS + m->form * 24);
        entry->available = s->active == i;
        if (GAME->flags & GAME_SAVE_POINT)
            entry->available |= m->flags >> 1 & 1;
    }
}

// 08004C8C.
int select_previous_member(Slot *s) { return select_neighbour(s, -1); }

// 08004CE0.
int select_next_member(Slot *s) { return select_neighbour(s, 1); }

// 08004D38
Slot *read_slots(Slot *s) {
    if (!s) {
        s = ALLOC(3 * sizeof *s);
        if (!s)
            return s;
    }
    CONSTRUCT(s, s + 3, sizeof *s, (ROM_construct_slot | 1));
    GameData kept;
    COPY(&kept, GAME, sizeof kept);
    for (int i = 0; i < 3; i++)
        read_slot(&s[i], i);
    // Assignment of GameData, such as 080502BC does.
    COPY(GAME, &kept, __builtin_offsetof(GameData, members));
    COPY_CONSTRUCT(GAME->members, kept.members, kept.members + 9, sizeof(Member),
                   (ROM_copy_member | 1));
    *(uint32_t *)GAME->map = *(uint32_t *)kept.map;
    GAME->position = kept.position;
    return s;
}

// 08004DC0.
int any_slot_used(const Slot *s) {
    for (int i = 0; i < 3; i++)
        if (s[i].used)
            return 1;
    return 0;
}

// 08004DD8
void delete_slot(Slot *s, int i) {
    s[i].used = 0;
    s[i].count = 0;
    erase_slot(i);
}

// ---------------------------------------------------------------------------
// Choice of part: common body (08049728).

// 08005460.
SlotScreen *create_slot_screen(SlotScreen *s, int title, int empty_text, int scrolls) {
    if (!s) {
        s = ALLOC(sizeof *s);
        if (!s)
            return s;
    }
    init_screen(&s->base, TABLE_SlotScreen);
    read_slots(s->slots);
    s->title = title;
    s->empty_text = empty_text;
    s->first = 0;
    s->scrolls = scrolls;
    s->shown = -1;
    s->colour = 6;
    return s;
}

// 080054BA
void place_slot_icons(SlotScreen *s) {
    if (s->shown == s->first)
        return;
    s->shown = s->first;
    CLEAR_ACTORS(MANAGER);
    for (int row = 0; row < 2; row++) {
        const Slot *slot = &s->slots[s->shown + row];
        for (int i = 0; i < slot->count; i++) {
            const SlotMember *member = &slot->members[i];
            Actor *icon = CALL(Actor * (*)(Actor *, const uint8_t *, uintptr_t),
                               ROM_create_actor)(0, member->sheet, SPRITE_SHOWN);
            s->icons[row][i] = icon;
            if (!member->available) {
                CALL(void (*)(Actor *, uintptr_t), ROM_remap_actor)
                (icon, DATA_character_colours); // colors off
                icon->direction = 1;
            }
            icon->screen_x = i * 16 + 18;
            icon->screen_y = row * 52 + 68;
            ADD_ACTOR(MANAGER, icon);
        }
    }
    ((void (*)(SlotScreen *))method(s, 44))(s);
}

// 08005578
void draw_slot(SlotScreen *s, Canvas *c, int index, int y) {
#define DRAW_FITTED CALL(void (*)(Canvas *, int, const uint16_t *), ROM_draw_fitted)
    c->colour = s->base.choice == index ? s->colour : 2;
    c->font = BIG_FONT;
    c->align = 0;
    c->y = y + 8;
    c->x = 16;
    PRINT(c, TEXTS[14], index + 1);
    c->font = FONT;
    c->y = y + 14;
    c->x = 100;
    const Slot *slot = &s->slots[index];
    if (!slot->used) {
        CALL(void (*)(Canvas *, const uint16_t *), ROM_draw_text)(c, TEXTS[s->empty_text]);
        return;
    }
    DRAW_FITTED(c, 108, TEXTS[slot->chapter]);
    c->y = y + 27;
    c->x = 100;
    DRAW_FITTED(c, 108, TEXTS[slot->place]);
    c->y = y + 40;
    c->x = 100;
    uint64_t time = DIVIDE_60(slot->minutes);
    PRINT(c, (const uint16_t *)TEXT_format_time, quotient(time), (int32_t)time); // %d:%02d
}

// 08005632
void draw_slot_screen(SlotScreen *s) {
    if (s->base.choice < s->first)
        s->first = s->base.choice;
    if (s->base.choice > s->first + 1)
        s->first = s->base.choice - 1;
    s->up->enabled = s->scrolls && s->base.choice != 0;
    s->down->enabled = s->scrolls && s->base.choice != 2;
    Canvas canvas;
    CREATE_CANVAS(&canvas, 240, 160);
    CALL(void (*)(Screen *, Canvas *, int, int), ROM_draw_menu_page)
    (&s->base, &canvas, s->title, 1);
    draw_slot(s, &canvas, s->first, 32);
    draw_slot(s, &canvas, s->first + 1, 84);
    draw_rule(&canvas, 20, 80, 208);
    draw_upright(&canvas, 219, 46, 116);
    SHOW_CANVAS(&canvas, (MEM_VRAM + 0x40));
    place_slot_icons(s);
    DESTROY_CANVAS(&canvas, 0);
}

// 08005714
int press_slot_screen(SlotScreen *s, int unused, int key) {
    move_choice(&s->base, key);
    return 0;
}

// 08005740
void enter_slot_screen(SlotScreen *s) {
    CLEAR_ACTORS(MANAGER);
    CALL(void (*)(void *), ROM_draw_actors)(MANAGER);
    CALL(void (*)(void *), ROM_show_actors)(MANAGER);
    const uint16_t *select = TEXTS[23], *cancel = TEXTS[26];
    s->confirm = CREATE_ICON(0, s, 0, 12, 132, KEY_A, 1, 0);
    ADD_ITEM(&s->base, s->confirm);
    ADD_ITEM(&s->base, CREATE_LABEL(0, s, 28, 144, select, 5, 0, FONT));
    int x = TEXT_WIDTH(FONT, select) + 30;
    ADD_ITEM(&s->base, CREATE_ICON(0, s, 1, x, 132, KEY_B, 1, 0));
    ADD_ITEM(&s->base, CREATE_LABEL(0, s, x + 16, 144, cancel, 5, 0, FONT));
    s->up = CREATE_ICON(0, s, 2, 212, 30, KEY_UP, 1, 0);
    s->down = CREATE_ICON(0, s, 3, 212, 116, KEY_DOWN, 1, 0);
    ADD_ITEM(&s->base, s->up);
    ADD_ITEM(&s->base, s->down);
    ADD_ITEM(&s->base, CREATE_CURSOR(0, s));
}

// 08005864
void leave_slot_screen(SlotScreen *s) {
    CLEAR_ACTORS(MANAGER);
    destroy(s);
}

// 08005882
int slot_cursor(const SlotScreen *s, Point *at) {
    at->x = 16;
    at->y = (s->base.choice - s->first) * 52 + 38;
    return 1;
}

// 0800589C
void tick_slot_screen(SlotScreen *s) {
    CALL(void (*)(SlotScreen *), ROM_show_menu)(s);
    CALL(void (*)(void *), ROM_draw_actors)(MANAGER);
}

// 080058AC
int finish_slot_screen(SlotScreen *s) {
    CALL(void (*)(void *), ROM_show_actors)(MANAGER);
    CALL(void (*)(void *), ROM_tick_actors)(MANAGER);
    return CALL(int (*)(SlotScreen *), ROM_tick_menu)(s);
}

// ---------------------------------------------------------------------------
// Safeguard point (08049504).

// 080058C6
void save_chosen_slot(SaveScreen *s) {
    redraw(s);
    int slot = s->base.base.choice, save_point = s->save_point_word;
    SavingScreen *saving = ALLOC(sizeof *saving);
    if (saving) {
        init_screen(&saving->base, TABLE_SavingScreen);
        saving->slot = slot;
        saving->position = s->position;
        saving->save_point = save_point;
    }
    RUN_SCENE(saving);
    black_out();
    LAST_SLOT = s->base.base.choice;
    END_SCENES(2);
}

// 08005948
int press_save_screen(SaveScreen *s, int unused, int key) {
    if (key == KEY_A) {
        save_chosen_slot(s);
        return 1;
    }
    if (key == KEY_B) {
        black_out();
        END_SCENES(1);
        return 1;
    }
    move_choice(&s->base.base, key);
    return 0;
}

// 080059C8
void enter_save_screen(SaveScreen *s) {
    BLACK_PALETTES();
    REG16(IO_DISPCNT) = 0;
    reset_scrolling();
    REG16(IO_BLDCNT) = 0;
    enter_slot_screen(&s->base);
    REG16(IO_BG1CNT) = 0x1e83;
    REG16(IO_DISPCNT) = 0x1240; // Plan 1 and sprites
    FILL((void *)MEM_VRAM, 0, 0x9640);
    number_screen((MEM_VRAM + 0xf000));
    COPY_HALVES(MEM_PALETTE, PALETTE, 512);
    COPY_HALVES((MEM_PALETTE + 0x200), PALETTE, 512);
}

// 08005A50
int save_directly(SaveScreen *s) {
    save_chosen_slot(s);
    return 0;
}

// ---------------------------------------------------------------------------
// Load or erase part (0804947C).

// 08005A5A
void enter_load_screen(LoadScreen *s) {
    enter_slot_screen(&s->base);
    ADD_ITEM(&s->base.base, CREATE_ICON(0, s, 6, 8, 8, KEY_L, 1, 0));
    ADD_ITEM(&s->base.base, CREATE_ICON(0, s, 7, 208, 8, KEY_R, 1, 0));
    REG16(IO_DISPCNT) |= 0x1040;
}

// 08005ABE
int press_load_screen(LoadScreen *s, int unused, int key) {
    Screen *screen = &s->base.base;
    const Slot *slots = s->base.slots;
    switch (key) {
    case KEY_A:
        play_menu_sound(DATA_sound_alarm);
        if (s->deleting)
            delete_chosen_slot(s);
        else
            start_chosen_slot(s);
        return 1;
    case KEY_B: {
        REG16(IO_DISPCNT) &= ~0x1000;
        play_menu_sound(DATA_sound_open);
        Screen *next = ALLOC(sizeof(ModeScreen));
        if (next)
            init_screen(next, TABLE_PlayersScreen);
        CHANGE_SCENE(next);
        return 1;
    }
    case KEY_UP:
    case KEY_DOWN:
        if (key == KEY_UP ? screen->choice != 0 : screen->choice < 2) {
            play_menu_sound(DATA_sound_move);
            screen->choice += key == KEY_UP ? -1 : 1;
            if (s->deleting)
                s->base.confirm->enabled = slots[screen->choice].used;
        }
        renew_slot_screen(&s->base);
        return 0;
    case KEY_L:
    case KEY_R:
        if (s->deleting)
            set_load_mode(s, 9, 6, 0, 1);
        else
            set_load_mode(s, 11, 3, 1, slots[screen->choice].used);
        return 0;
    }
    return 0;
}

// 08005E3A
int tick_load_screen(LoadScreen *s) {
    SlotScreen *screen = &s->base;
    if (PRESSED & PAD_LEFT) {
        Slot *slot = &screen->slots[screen->base.choice];
        if (slot->used && select_previous_member(slot))
            renew_slot_screen(screen);
    }
    if (PRESSED & PAD_RIGHT) {
        Slot *slot = &screen->slots[screen->base.choice];
        if (slot->used && select_next_member(slot))
            renew_slot_screen(screen);
    }
    return 0;
}

// 08005E9A
void frame_active_member(LoadScreen *s) {
    SlotScreen *screen = &s->base;
    const Slot *slot = &screen->slots[screen->base.choice];
    if (!slot->used)
        return;
    for (int i = 0; i < slot->count; i++) {
        if (slot->members[i].member != slot->active)
            continue;
        int row = screen->base.choice - screen->first;
        Actor *icon = screen->icons[row][i];
        ((void (*)(Actor *, int))method(icon, 40))(icon, 1);
        Point at = {i * 16 + 18, row * 52 + 44};
        for (int k = 0; k < 4; k++)
            ADD_ACTOR(MANAGER, create_still((const Frame *)DATA_effet_effet_080561fc_0 + k, &at));
        return;
    }
}

// 0803947C
void enter_saving(void) { open_window(96 * 40, 9, 8, 21, 13); }

// 080394C8
void leave_saving(Screen *s) { close_window(s); }

// 080394E8
void draw_saving(Screen *s) {
    Canvas c;
    begin_window(&c, 96, 40, FONT, 2, TEXT(8));
    finish_window(s, &c);
}

// 08039544
int save_and_close(SaveScreen *s) {
    CALL(void (*)(void *, int, const Point *, int), ROM_save_game)
    ((void *)RAM_game, s->slot, &s->place, s->save_point);
    return 1;
}

// 0803957C
void enter_delete_question(Screen *s) {
    const Letter *erase = TEXT(25), *cancel = TEXT(26);
    add_choice(s, 0, 12, erase);
    add_choice(s, 1, TEXT_WIDTH(FONT, erase) + 30, cancel);
    open_window(160 * 88, 5, 5, 25, 16);
}

// 0803966C
void leave_delete_question(Screen *s) { close_window(s); }

// 0803968C
void draw_delete_question(Screen *s) {
    Canvas c;
    begin_window(&c, 160, 88, TITLE_FONT, 3, TEXT(11));
    c.font = FONT;
    c.x = 80;
    c.y = 44;
    c.line_height = 12;
    c.colour = 2;
    DRAW_WRAPPED(&c, 132, TEXT(27));
    finish_window(s, &c);
}

// 08039708
int press_delete_question(Screen *s, void *element, int action) {
    (void)s, (void)element;
    if (action == 0) {
        PLAY(SOUND(40));
        END_SCENE(2);
    } else if (action == 1) {
        PLAY(SOUND(40));
        END_SCENE(1);
        return 1;
    }
    return 0;
}

// 08039760
void enter_cannot_drop(void) { open_window(128 * 40, 7, 8, 23, 13); }

// 080397AC
void leave_cannot_drop(Screen *s) { close_window(s); }

// 080397CC
void draw_cannot_drop(Screen *s) {
    Canvas c;
    begin_window(&c, 128, 40, FONT, 2, TEXT(74));
    finish_window(s, &c);
}

// 0803982C
int tick_cannot_drop(void) { return (KEYS_B->pressed & 1023) != 0; }
