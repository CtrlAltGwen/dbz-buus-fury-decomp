// Choice of the character played.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;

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
    uint8_t flags; // +00: bit 0 present, bit 1 can be chosen
    uint8_t unknown1[19];
    uint8_t form; // +14: FORMS line
    uint8_t unknown15;
    int16_t hp, max_hp, ep, max_ep; // +16
    uint8_t unknown1e[74];
} Member;

typedef struct {
    uint8_t active; // +000: Character played
    uint8_t unknown1[0x4D3];
    uint32_t countdown, elapsed; // +4D4: in images
    int32_t boost_time;          // +4DC
    uint8_t unknown4e0[0x18];
    Member members[9]; // +4F8
} GameData;

typedef struct {
    uint8_t unknown0[24];
} Form;
typedef struct {
    int32_t count;
} Animation;

typedef struct {
    uint8_t unknown0[8];
    uint8_t width, height; // +08: ground grip
    uint8_t unknown10[74];
    const Animation *animations[]; // +54
} Sheet;

struct Actor {
    uintptr_t methods;         // +000
    int32_t depth;             // +004
    uint8_t flags, pad9[3];    // +008
    uint16_t tile, tile_bytes; // +00C
    uint8_t direction, frame;  // +010: 0 low, 1 high, 2 left, 3 right
    uint16_t timer;            // +012
    void *state;               // +014
    uint8_t unknown18[0x20];
    const uint8_t *remap; // +038: color conversion
    uint8_t unknown3c[0x14];
    const Animation *animation; // +050
    uint8_t unknown54[4];
    const Sheet *sheet; // +058: chart
    uint8_t unknown5c[0x10];
    int32_t screen_x, screen_y; // +06C
    uint8_t unknown74[0x100];
    int16_t offset_x, offset_y; // +174: image shift
    uint8_t unknown178[0x14];
    uint8_t commands[8]; // +18C
    uint8_t unknown194[12];
    Point place; // +1A0: in 1/256 of pixel
    uint8_t unknown1a8[0x24];
    int32_t vulnerable; // +1CC
    uint8_t unknown1d0[0x20];
    Actor *followers, *leader; // +1F0
    Actor *next, *previous;    // +1F8: followers of the same leader
    int32_t unknown200;
    int32_t follower_count; // +204
};

typedef struct {
    uint8_t align, line_height;  // +00: 1 centered
    uint8_t shadow, colour;      // +02
    int32_t x, y;                // +04
    uintptr_t font;              // +0C
    Rect clip;                   // +10
    uintptr_t plot;              // +20: draw a letter
    uint8_t *pixels;             // +24
    int32_t width, height, size; // +28
} Canvas;

typedef struct {
    uintptr_t methods;
    int32_t count;      // +004
    void *children[64]; // +008
    void *pushed;       // +108
    int32_t focus;      // +10C
    int32_t drawn;      // +110: 0 for re-designing
} Screen;

typedef struct {
    uintptr_t methods;
    Screen *screen;
    int32_t enabled;
} Image;
typedef struct {
    int32_t member;
    Actor *actor;
} MemberEntry;

typedef struct {
    Screen screen;
    int32_t count;          // +114
    MemberEntry entries[9]; // +118
    int32_t chosen;         // +160: rank in enterries
    Actor *actor;           // +164: the one who walks
    Image *left, *right;    // +168
    uint32_t unknown170;
    const void *argument; // +174: guarded, no reader here
} MemberScreen;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define DELETE(object) METHOD(SetNumber, object, 0)(object, 1)
enum { MEMBER_PRESENT = 1, MEMBER_AVAILABLE = 2 };
enum { DOWN, UP, LEFT, RIGHT };

// Animation rangs in the graphic sheet.
enum {
    ANIMATION_STAND,
    ANIMATION_WALK,
    ANIMATION_PUFF = 3,
    ANIMATION_STRIKE = 4,
    ANIMATION_ACT = 18,
    ANIMATION_FROZEN = 21,
};

// What the screen does.
enum { MEMBER_CANCELLED = 1, MEMBER_CHOSEN };

enum { IMAGE_A, IMAGE_B, IMAGE_LEFT = 4, IMAGE_RIGHT };
enum { ACTION_A, ACTION_B, ACTION_LEFT = 4, ACTION_RIGHT };
enum { TEXT_SWITCH = 12, TEXT_SELECT = 23, TEXT_CANCEL = 26 };
#define REG(offset) (*(volatile uint16_t *)(IO_DISPCNT + (offset)))
#define BACKGROUND_COLOURS MEM_PALETTE
#define SPRITE_COLOURS (MEM_PALETTE + 0x200)
#define GAME ((GameData *)RAM_game)
#define ACTORS ((void *)RAM_actors)
#define EFFECTS RAM_sound_effects // 03003898 + 0x5C4
#define TEXTS ((const Letter *const *)DATA_texts)
#define FONT DATA_font
#define FORMS ((const Form *)DATA_forms)
#define SOUND(n) (DATA_sound + 12 * (n))
enum {
    SOUND_DRAIN = 19,
    SOUND_MOVE = 39,
    SOUND_CHOOSE,
    SOUND_HIT = 48,
    SOUND_SWING = 62,
    SOUND_PUFF
};

// States and actions without own memory, built at startup.
#define IDLE ((void *)RAM_idle_001b0c)

#define WALK_IN_PLACE ((void *)RAM_portrait_second)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define FILL_WORDS(to, value, bytes)                                                               \
    CALL(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_words)(to, value, bytes)
#define COPY_COLOURS(to, from, bytes)                                                              \
    CALL(void (*)(uintptr_t, uintptr_t, unsigned), ROM_copy_halves)(to, from, bytes)
#define DIVIDE(by, value) CALL(int (*)(int, int), ROM_divide)(by, value)
#define PLAY(n)                                                                                    \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, SOUND(n), 64, 0)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define CLEAR_ACTORS() CALL(Void1, ROM_clear_actors)(ACTORS)
#define TICK_ACTORS() CALL(Void1, ROM_tick_actors)(ACTORS)
#define DRAW_ACTORS() CALL(Void1, ROM_draw_actors)(ACTORS)
#define SHOW_ACTORS() CALL(Void1, ROM_show_actors)(ACTORS)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_STATE(a, state) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, state)
#define REMAP(a, colours) CALL(void (*)(Actor *, const uint8_t *), ROM_remap_actor)(a, colours)
#define CREATE_ACTOR(sheet, state)                                                                 \
    CALL(Actor *(*)(void *, const Sheet *, void *), ROM_create_actor)(0, sheet, state)
#define FORM_SHEET(f) CALL(const Sheet *(*)(const Form *), ROM_form_sheet)(f)
#define COUNT_MEMBERS() CALL(int (*)(const GameData *), ROM_count_members)(GAME)
#define END_SCENE(result) CALL(void (*)(int), ROM_end_scene)(result)
#define ADD(s, child) CALL(void (*)(void *, void *), ROM_menu_add)(s, child)
#define SHOW_SCREEN(s) CALL(Void1, ROM_show_menu)(s)
#define TICK_SCREEN(s) CALL(int (*)(void *), ROM_tick_menu)(s)
#define CREATE_IMAGE                                                                               \
    CALL(Image *(*)(Image *, void *, int, int, int, int, int, int), ROM_create_key_button)
#define CREATE_LABEL                                                                               \
    CALL(void *(*)(void *, void *, int, int, const Letter *, int, int, uintptr_t), ROM_create_label)
#define TEXT_WIDTH(font, text) CALL(int (*)(uintptr_t, const Letter *), ROM_text_width)(font, text)
#define NUMBER_CELLS(cells, map, first)                                                            \
    CALL(void (*)(const Rect *, uintptr_t, int), ROM_number_map_cells)(cells, map, first)
#define CREATE_CANVAS(c, width, height)                                                            \
    CALL(void (*)(Canvas *, int, int), ROM_create_canvas)(c, width, height)
#define DESTROY_CANVAS(c) CALL(void (*)(Canvas *, int), ROM_destroy_canvas)(c, 0)
#define SHOW_CANVAS(c, to) CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles)(c, to)
#define DRAW_PAGE(s, c, title, children)                                                           \
    CALL(void (*)(void *, Canvas *, int, int), ROM_draw_menu_page)(s, c, title, children)
#define CHARACTER_COLOURS                                                                          \
    ((const uint8_t *)DATA_character_colours) // colors of those that we can't choose

ALWAYS void highlight(MemberScreen *s) {
    s->actor = s->entries[s->chosen].actor;
    SET_ANIMATION(s->actor, ANIMATION_WALK);
    SET_STATE(s->actor, WALK_IN_PLACE);
}

// ---------------------------------------------------------------------------
// Selection of the character played (table 0804A5E0), opened by a script.

// 0802E83C
MemberScreen *create_member_screen(MemberScreen *s, const void *argument) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    s->screen.methods = TABLE_Menu;
    s->screen.count = 0;
    s->screen.focus = 0;
    s->screen.pushed = 0;
    s->screen.drawn = 0;
    s->screen.methods = TABLE_MemberScreen;
    s->count = 0;
    CLEAR_ACTORS();
    DRAW_ACTORS();
    SHOW_ACTORS();
    s->argument = argument;
    int present = COUNT_MEMBERS(), spacing = DIVIDE(present, 144);
    if (spacing > 48)
        spacing = 48;
    int x = 112 - ((present - 1) * spacing >> 1);
    s->chosen = 0;
    for (int i = 0; i < 9; i++) {
        const Member *m = &GAME->members[i];
        if (!(m->flags & MEMBER_PRESENT))
            continue;
        if (GAME->active == i)
            s->chosen = s->count;
        MemberEntry *e = &s->entries[s->count++];
        e->member = i;
        e->actor = CREATE_ACTOR(FORM_SHEET(&FORMS[m->form]), IDLE);
        e->actor->screen_x = x;
        e->actor->screen_y = 88;
        x += spacing;
        if (GAME->members[e->member].flags & MEMBER_AVAILABLE)
            continue;
        e->actor->direction = UP;
        if (e->actor->remap != CHARACTER_COLOURS)
            REMAP(e->actor, CHARACTER_COLOURS);
    }
    highlight(s);
    return s;
}

// 0802E97A
void open_member_screen(MemberScreen *s) {
    enum { MAP_CONTROL = 0x1E83, TILE_BYTES = 240 * 160 };
    FILL_WORDS(SPRITE_COLOURS, 0, 512);
    FILL_WORDS(BACKGROUND_COLOURS, 0, 512);
    REG(0) = 0;
    for (int i = 0x10; i < 0x20; i += 2)
        REG(i) = 0;
    REG(10) = MAP_CONTROL;
    FILL_WORDS(MEM_VRAM, 0, TILE_BYTES + 64);
    Rect cells = {0, 0, 30, 20};
    NUMBER_CELLS(&cells, (MEM_VRAM + 0xf000), 1);
    REG(0) = 0x1240;
    for (int i = 0; i < s->count; i++)
        ADD_ACTOR(s->entries[i].actor);
    highlight(s);

    const Letter *select = TEXTS[TEXT_SELECT], *cancel = TEXTS[TEXT_CANCEL];
    ADD(s, CREATE_IMAGE(0, s, IMAGE_A, 12, 132, ACTION_A, 1, 0));
    ADD(s, CREATE_LABEL(0, s, 28, 144, select, 5, 0, FONT));
    int x = TEXT_WIDTH(FONT, select) + 30;
    ADD(s, CREATE_IMAGE(0, s, IMAGE_B, x, 132, ACTION_B, 1, 0));
    ADD(s, CREATE_LABEL(0, s, x + 16, 144, cancel, 5, 0, FONT));
    s->left = CREATE_IMAGE(0, s, IMAGE_LEFT, 24, 74, ACTION_LEFT, 1, 0);
    s->right = CREATE_IMAGE(0, s, IMAGE_RIGHT, 200, 74, ACTION_RIGHT, 1, 0);
    ADD(s, s->left);
    ADD(s, s->right);
    COPY_COLOURS(BACKGROUND_COLOURS, DATA_palette, 512);
    COPY_COLOURS(SPRITE_COLOURS, DATA_palette, 512);
}

// 0802EB64
void close_member_screen(MemberScreen *s) {
    FILL_WORDS(SPRITE_COLOURS, 0, 512);
    FILL_WORDS(BACKGROUND_COLOURS, 0, 512);
    if (s)
        DELETE(s);
}

// 0802EB94
void show_member_screen(MemberScreen *s) {
    SHOW_SCREEN(s);
    DRAW_ACTORS();
}

// 0802EBA4
int tick_member_screen(MemberScreen *s) {
    SHOW_ACTORS();
    TICK_ACTORS();
    return TICK_SCREEN(s);
}

// 0802EBBE
int next_member(const MemberScreen *s) {
    for (int i = s->chosen + 1; i < s->count; i++)
        if (GAME->members[s->entries[i].member].flags & MEMBER_AVAILABLE)
            return i;
    return -1;
}

// 0802EC00
int previous_member(const MemberScreen *s) {
    for (int i = s->chosen - 1; i >= 0; i--)
        if (GAME->members[s->entries[i].member].flags & MEMBER_AVAILABLE)
            return i;
    return -1;
}

// 0802EC3E
void draw_member_screen(MemberScreen *s) {
    Image *left = s->left;
    left->enabled = previous_member(s) != -1;
    Image *right = s->right;
    right->enabled = next_member(s) != -1;
    Canvas c;
    CREATE_CANVAS(&c, 240, 160);
    DRAW_PAGE(s, &c, TEXT_SWITCH, 1);
    SHOW_CANVAS(&c, (MEM_VRAM + 0x40));
    DESTROY_CANVAS(&c);
}

// 0802EC9C
void change_highlight(MemberScreen *s) {
    PLAY(SOUND_MOVE);
    Actor *previous = s->actor;
    SET_ANIMATION(previous, ANIMATION_STAND);
    SET_STATE(previous, IDLE);
    highlight(s);
}

// 0802ECEA
int press_member_screen(MemberScreen *s, void *child, int action) {
    (void)child;
    switch (action) {
    case ACTION_A:
        PLAY(SOUND_CHOOSE);
        GAME->active = s->entries[s->chosen].member;
        GAME->boost_time = 0;
        END_SCENE(MEMBER_CHOSEN);
        return 1;
    case ACTION_B:
        PLAY(SOUND_CHOOSE);
        END_SCENE(MEMBER_CANCELLED);
        return 1;
    case ACTION_LEFT:
        s->chosen = previous_member(s);
        change_highlight(s);
        s->screen.drawn = 0;
        break;
    case ACTION_RIGHT:
        s->chosen = next_member(s);
        change_highlight(s);
        s->screen.drawn = 0;
        break;
    }
    return 0;
}
