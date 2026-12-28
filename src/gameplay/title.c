// Logo and title screen.
#include "../addresses.h"
#include <stdint.h>

typedef struct Canvas Canvas;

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
typedef struct Screen {
    uintptr_t methods;
    int32_t count;   // +4
    void *items[64]; // +8
    void *focus;     // +0x108: pressed element, which receives keys alone
    int32_t choice;  // +0x10C: row of the selected element
    int32_t drawn;   // +0x110: 0 asks for a new drawing
} Screen;

typedef struct {
    Screen base;
    uintptr_t options_methods; // +0x114
    uint8_t options[4];        // +0x118: working copy of settings
    int32_t unknown11c;
} OptionsScreen;

// Screen 08049B00 (0801E4E0...), of the same size; probably "Single Player" and the game with
// several.
typedef struct {
    Screen base;
    int32_t unknown114[3];
} ModeScreen;

typedef struct {
    uintptr_t methods;
    int32_t time;
    Canvas canvas;
} Title;
#define INLINE static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))
#define REG16(a) (*(volatile uint16_t *)(a))
#define REG8(a) (*(volatile uint8_t *)(a))
#define OPTIONS ((const uint8_t *)RAM_options)
#define KEYS RAM_input
#define SOUND RAM_sound
#define MUSIC RAM_music
#define PALETTE DATA_palette
#define TITLE_MUSIC DATA_title_music
#define ALLOC CALL(void *(*)(unsigned), ROM_allocate_block)
#define FILL CALL(void (*)(void *, int, unsigned), ROM_fill_words)
#define COPY_HALVES CALL(void (*)(uintptr_t, uintptr_t, unsigned), ROM_copy_halves)
#define UNPACK CALL(void (*)(uintptr_t, void *), ROM_unpack_03d940)
#define CHANGE_SCENE CALL(void (*)(void *), ROM_change_scene)
#define PLAY_EFFECT CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)
#define ADD_ITEM CALL(void (*)(Screen *, void *), ROM_menu_add)
#define CREATE_CANVAS CALL(void (*)(Canvas *, int, int), ROM_create_canvas)
#define DESTROY_CANVAS CALL(void (*)(Canvas *, int), ROM_destroy_canvas)
#define SHOW_CANVAS CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles)
#define NUMBER_CELLS CALL(void (*)(const Rect *, uintptr_t, int), ROM_number_map_cells)

// (element or 0, screen): cursor, placed by the +28 method of the screen
#define CREATE_CURSOR CALL(void *(*)(void *, void *), ROM_create_hand)

#define DRAW_ITEMS CALL(void (*)(void *, Canvas *), ROM_draw_menu_items)
#define BLACK_PALETTES()                                                                           \
    (FILL((void *)(MEM_PALETTE + 0x200), 0, 512), FILL((void *)MEM_PALETTE, 0, 512))
#define ALWAYS static inline __attribute__((always_inline))
#define TITLE_PALETTE ((const void *)DATA_palette)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define UNPACK_B(from, to) CALL(void (*)(const void *, void *), ROM_unpack_03d940)(from, to)
#define CANVAS_PART(c, to, area)                                                                   \
    CALL(void (*)(Canvas *, uintptr_t, const Rect *), ROM_area_to_tiles)(c, to, area)
#define FILL_WORDS(to, value, bytes)                                                               \
    CALL(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_words)(to, value, bytes)
#define FILL_HALFWORDS(to, value, bytes)                                                           \
    CALL(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_halves)(to, value, bytes)
#define COPY_WORDS(to, from, bytes)                                                                \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_halves)(to, from, bytes)
#define BACKGROUND_COLOURS ((void *)MEM_PALETTE)
#define FRONT_MAP (MEM_VRAM + 0x7800)         // background 3, tiles from 06000000
#define BACK_MAP (MEM_VRAM + 0xf800)          // background 2, tiles from 06008000
#define BLEND ((volatile uint8_t *)IO_BLDCNT) // +2: force of the first image, +3: of the second

// Method of offsets relative to the beginning of their table.
INLINE uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const uintptr_t *)(table + offset);
}

INLINE void destroy(void *object) {
    if (object)
        ((void (*)(void *, int))method(object, 0))(object, 1);
}

INLINE void init_screen(Screen *s, uintptr_t methods) {
    s->count = 0;
    s->focus = 0;
    s->choice = 0;
    s->drawn = 0;
    s->methods = methods;
}

INLINE void play_title_music(void) {
    if (*(const uint8_t *)(MUSIC + 5) != 1 || *(const uint32_t *)(MUSIC + 12) != TITLE_MUSIC)
        CALL(void (*)(uintptr_t, uintptr_t), ROM_start_music)(MUSIC, TITLE_MUSIC);
}

INLINE void number_screen(uintptr_t map) {
    Rect cells = {0, 0, 30, 20};
    NUMBER_CELLS(&cells, map, 1);
}

// (element, screen, row, top, bottom, left, right, text, x, y, unknown, alignment) ; adds a
// written choice.
INLINE void add_title_choice(Screen *s, int index, int other, int text, int y) {
    uintptr_t *item = ALLOC(48);
    if (item) {
        CALL(void (*)(void *, Screen *, int, int, int, int, int, int, int, int, int, int),
             ROM_create_menu_label)
        (item, s, index, other, other, -1, -1, text, 120, y, index, 1);
        *item = TABLE_CentredLabel;
    }
    ADD_ITEM(s, item);
}

INLINE void reset_scrolling(void) {
    for (int i = 0; i < 8; i++)
        REG16(IO_BG0HOFS + 2 * i) = 0;
}

ALWAYS void show_part(Title *s, const void *image, uintptr_t tiles, uintptr_t map, int blank,
                      int first) {
    Rect cells = {0, 5, 30, 16}, area = {0, 40, 240, 128};
    FILL_HALFWORDS(map, blank, 2048);
    NUMBER_CELLS(&cells, map, first);
    UNPACK_B(image, s->canvas.pixels);
    CANVAS_PART(&s->canvas, tiles, &area);
}

// 08004E26.
void enter_logo(void) {
    FILL((void *)MEM_VRAM, 0, 0x18000);
    Canvas canvas;
    CREATE_CANVAS(&canvas, 240, 160);
    UNPACK(DATA_ecran_mentions_legales, canvas.pixels);
    CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles_03f9b8)(&canvas, (MEM_VRAM + 0x40));
    number_screen((MEM_VRAM + 0xf800));
    REG16(IO_BG3CNT) = 0x1f83;
    REG16(IO_BG3HOFS) = 0;
    REG16(IO_BG3VOFS) = 0;
    REG16(IO_DISPCNT) = 0x800;
    REG16(IO_BLDCNT) = 0x2048;
    REG8(0x04000053) = 0;
    REG8(IO_BLDALPHA) = 0;
    COPY_HALVES(MEM_PALETTE, PALETTE, 512);
    REG8(KEYS + 1) = 0; // A, B, Select, Start combination no longer restarts the console
    DESTROY_CANVAS(&canvas, 0);
}

// 08004EDA
void leave_logo(void *s) {
    REG8(KEYS + 1) = 1;
    destroy(s);
}

// ---------------------------------------------------------------------------
// Title menu (0804A404 and 080494D8).

// 080051E8
void draw_title_menu(Screen *s) {
    Canvas canvas;
    CREATE_CANVAS(&canvas, 240, 160);
    UNPACK(DATA_ecran_titre, canvas.pixels);
    CALL(void (*)(Canvas *, const Rect *, uintptr_t), ROM_recolour_rect)
    (&canvas, (const Rect *)DATA_in_draw_title_menu, DATA_teintes_03);
    DRAW_ITEMS(s, &canvas);
    SHOW_CANVAS(&canvas, (MEM_VRAM + 0x40));
    DESTROY_CANVAS(&canvas, 0);
}

// 08005228
void add_title_choices(Screen *s) {
    add_title_choice(s, 0, 1, 1, 120);
    add_title_choice(s, 1, 0, 2, 134);
    ADD_ITEM(s, CREATE_CURSOR(0, s));
}

// 080052C4
int choose_title(Screen *s, int unused, int index) {
    if (index == 0) {
        Screen *next = ALLOC(sizeof(ModeScreen));
        if (next)
            init_screen(next, TABLE_PlayersScreen);
        CHANGE_SCENE(next);
    } else if (index == 1) {
        OptionsScreen *next = ALLOC(sizeof *next);
        if (next) {
            init_screen(&next->base, TABLE_Settings);
            next->options_methods = DATA_in_choose_title;
            for (int i = 0; i < 4; i++)
                next->options[i] = OPTIONS[i];
        }
        CHANGE_SCENE(next);
    } else {
        return 0;
    }
    PLAY_EFFECT(SOUND + 0x5c4, DATA_sound_open, 64, 0);
    return 1;
}

// 08005366
int title_goes_on(void) { return 0; }

// 0800536A
void prepare_title_menu(void) {
    BLACK_PALETTES();
    REG16(IO_DISPCNT) = 0;
    reset_scrolling();
    REG16(IO_BLDCNT) = 0;
    REG16(IO_BG1CNT) = 0x1e83;
    FILL((void *)MEM_VRAM, 0, 0x9640);
    number_screen((MEM_VRAM + 0xf000));
    REG16(IO_DISPCNT) = 0x200;
}

// 080053CC
void enter_title_menu(Screen *s) {
    prepare_title_menu();
    add_title_choices(s);
    COPY_HALVES(MEM_PALETTE, PALETTE, 512);
    COPY_HALVES((MEM_PALETTE + 0x200), PALETTE, 512);
    play_title_music();
}

// 080179E8.
Title *create_title(Title *s) {
    if (!s) {
        s = ALLOCATE(sizeof *s);
        if (!s)
            return 0;
    }
    s->methods = TABLE_Title;
    CREATE_CANVAS(&s->canvas, 240, 160);
    s->time = 0;
    return s;
}

// 08017A14
void open_title(Title *s) {
    volatile uint16_t *io = (volatile uint16_t *)IO_DISPCNT;
    FILL_WORDS(MEM_VRAM, 0, 0x18000);
    show_part(s, (const void *)DATA_ecran_atari, (MEM_VRAM + 0x80), FRONT_MAP, 2, 2);
    show_part(s, (const void *)DATA_ecran_funimation, (MEM_VRAM + 0x8080), BACK_MAP, 0x202, 0x202);
    io[0x0e / 2] = 0x0f83; // BG3CNT
    io[0x0c / 2] = 0x1f83; // BG2CNT
    for (int i = 0x18 / 2; i < 0x20 / 2; i++)
        io[i] = 0;         // scrolling of funds 2 and 3
    io[0] = 0x0c00;        // DISCENTRAL: funds 2 and 3
    io[0x50 / 2] = 0x0844; // BLDCNT
    BLEND[3] = 16;
    BLEND[2] = 0;
    COPY_WORDS(BACKGROUND_COLOURS, TITLE_PALETTE, 512);
}

// 08017AE6
int tick_title(Title *s) {
    int t = ++s->time;
    if (t <= 160)
        return 0;
    if (t <= 176) {
        BLEND[3] = 176 - t;
        BLEND[2] = t - 160;
        return 0;
    }
    if (t < 320)
        return 0;
    if (t == 320) { // third image, in two pieces, instead of the first
        UNPACK_B((const void *)DATA_ecran_webfoot, s->canvas.pixels);
        FILL_HALFWORDS(FRONT_MAP, 2, 2048);
        Rect area = {0, 3, 30, 13};
        NUMBER_CELLS(&area, FRONT_MAP, 2);
        area = (Rect){0, 17, 30, 20};
        NUMBER_CELLS(&area, FRONT_MAP, 302);
        area = (Rect){0, 24, 240, 104};
        CANVAS_PART(&s->canvas, (MEM_VRAM + 0x80), &area);
        area = (Rect){0, 136, 240, 160};
        CANVAS_PART(&s->canvas, (MEM_VRAM + 0x4b80), &area);
        return 0;
    }
    if (t <= 336) {
        BLEND[3] = t - 320;
        BLEND[2] = 336 - t;
        return 0;
    }
    if (t <= 500)
        return 0;
    if (t <= 516) {
        BLEND[3] = (516 - t) >> 1;
        return 0;
    }
    return 1;
}
