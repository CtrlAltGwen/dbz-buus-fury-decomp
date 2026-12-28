// Player's gauges, numbers, place title, countdown, flight marker.
#include "../addresses.h"
#include <stdint.h>

typedef struct Canvas Canvas;
typedef struct Display Display;
typedef struct Member Member;

typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    const uint16_t *glyphs;
    int32_t wide;
} Font; // +4: letter width beyond 254

struct Canvas {
    uint8_t align;       // +0: 1 centered
    uint8_t line_height; // +1: 1 centered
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

struct Member {
    uint8_t flags; // +0: bit 0 present, bit 1 can be selected
    uint8_t unknown1[3];
    int32_t charge;   // +4: / 32768 gives a number of steps; exact meaning unknown
    int32_t time;     // +8: images remaining in shape, negative if no limit
    uint8_t commands; // +12
    uint8_t list[7];  // +13
    uint8_t form;     // +20: FORMS line
    uint8_t command;  // +21
    int16_t hp;       // +22
    int16_t max_hp;   // +24
    int16_t ep;       // +26
    int16_t max_ep;   // +28
    uint16_t reserve; // +30: two parts of the energy bar, meaning to be confirmed
    uint16_t held;    // +32: two parts of the energy bar, meaning to be confirmed
    uint8_t unknown34[2];
    uint32_t experience; // +36
    uint8_t unknown40[4];
    uint16_t points; // +44: to be distributed
    uint8_t unknown46[58];
};
_Static_assert(sizeof(Member) == 104, "Member");

typedef struct {
    int32_t x, y;
} Point;

struct Display {
    int32_t x; // +0
    int32_t y; // +4
    uint8_t unknown8[16];
    Rect camera;        // +24
    Point camera_point; // +40
    uint8_t unknown48[20];
    int32_t matrix[4]; // +68: out of 1024
    uint8_t unknown84[60];
    int32_t flight; // +144
    uint8_t unknown148[20];
    union {
        uint32_t *grids[3]; // +168: free cells
        struct {
            uint8_t skip168_13[4];
            const uint32_t *shot_cells; // +172: free boxes for shooting
        };
    };
};
_Static_assert(sizeof(Display) == 180, "Display");

typedef uint16_t Letter;

typedef struct Actor {
    uintptr_t methods;
    uint8_t unknown4[12];
    uint8_t direction; // +16: 0 low, 1 high, 2 left, 3 right
    uint8_t unknown17[399];
    Point at; // +416: in 1/256 of pixel
} Actor;

typedef struct {
    uint32_t place, tile;
} Sprite; // attributes 0 and 1, attribute 2

typedef struct {
    Sprite *sprites;    // +0: next free sprite
    uint16_t *matrices; // +4: next free matrix, 16 half-words each
    int32_t count;      // +8: matrices used
} DrawList;

// Common start of the objects on the screen, stored with the actors. Methods: +0 destroy, +8 an
// image, +12 visible, +16 draw, +24 question, +32 resume its tiles, +36 message.
typedef struct {
    uintptr_t methods;
    int32_t depth;             // +4
    uint8_t flags, pad9[3];    // +8
    uint16_t tile, tile_bytes; // +12
} Panel;

// Number that rises above an actor.
typedef struct {
    Panel panel;
    int32_t timer;       // +16
    int32_t value;       // +20: in 1/1024, rounded up
    int32_t colour, big; // +24, +28
    Point at;            // +32: in the map, in 1/8 of pixel
} Number;

typedef struct {
    uint8_t active, unknown1[0x4f7];
    Member members[];
} Game;
typedef struct {
    uint8_t flags, unknown1[23];
} Form; // bit 3: time limit displayed

// Selected command: its image depends on the condition.
typedef struct {
    uint8_t unknown0[4];
    const void *picture, *disabled; // +4, +8
    uint32_t unknown12;
    int (*usable)(const Member *); // +16
    uint32_t unknown20;
} Command;

// What gauges show; they are only redrawn if a byte changes.
typedef struct {
    uint8_t hp, ep, reserve, held; // out of 41
    uint8_t experience;            // out of 72
    uint8_t charge;
    uint8_t pad6[2];
    const void *picture; // +8
} Gauges;

// Jauges of the character played.
typedef struct {
    Panel panel;
    int32_t alarm; // +16: time of last alert
    int32_t speed; // +20
    void *badge;   // +24: points to be allocated
    Gauges shown;  // +28
    int32_t y;     // +40
    void *timer;   // +44: duration of form
} Hud;

typedef struct {
    Hud status;
    Actor *own, *other;
} DuelHud; // +48: two console game

typedef struct {
    Panel panel;
    int32_t frame, timer; // +16
    const Hud *status;    // +24
} Badge;

typedef struct {
    Panel panel;
    int32_t seconds;   // +16: displayed
    const Hud *status; // +20
    Canvas canvas;     // +24
} FormTimer;

// Name of the place, at the top of the screen.
typedef struct {
    Panel panel;
    uint8_t timer, pad17[3]; // +16
    int32_t text;            // +20
} Title;

typedef struct {
    uint16_t unknown0, held, pressed;
} Keys;
typedef struct {
    uint32_t unknown0;
    int32_t count;
    void *items[128];
} Manager; // active actors

typedef struct {
    uintptr_t methods;           // 0804B400
    int32_t depth;               // +04
    uint8_t flags, pad9[3];      // +08
    uint16_t tile, tile_bytes;   // +0C
    uint8_t shown[5], wanted[5]; // +10: image of each piece, 0 near 2 away; 255 to upload
    uint8_t pad1a[2];
    int32_t count;   // +1C
    Point goals[16]; // +20: Number 16 comes from the size of the object
} Compass;

typedef struct {
    int32_t offset; // +00: place in the tiles of the object, in bytes
    const uint8_t *pixels;
    int32_t bytes; // +08: per image
    uint8_t x, y, pad14[2];
    uint32_t attributes; // +10
} CompassPart;

typedef struct {
    uint8_t active; // +000: Character played
    uint8_t unknown1[0x4D3];
    uint32_t countdown, elapsed; // +4D4: in images
    int32_t boost_time;          // +4DC
    uint8_t unknown4e0[0x18];
    Member members[9]; // +4F8
} GameData;

typedef struct {
    Panel panel;
    int32_t elapsed; // +10: time elapsed, otherwise countdown
    uint32_t shown;  // +14: drawn value
    Canvas canvas;   // +18
} TimeDisplay;

typedef void (*Void1)(void *);
typedef int (*AskNumber)(void *, int);

typedef struct {
    uintptr_t methods;
    int32_t depth; // +4
    uint8_t flags, pad9[3];
    uint16_t tile, tile_bytes; // +12
    void *actor;               // +16
    uint8_t shown;             // +20: design length, 255: to be repeated
    uint8_t start, span;       // +21: base and length, on 53 pixels
    int8_t speed, y;           // +23
} SideBar;

#define INLINE static inline __attribute__((always_inline))
#define TWIN __attribute__((noipa)) // same body as another function: CCG must not assemble them
enum { KEY_A = 1, KEY_B = 2, KEY_UP = 64, KEY_DOWN = 128, KEY_R = 256, KEY_L = 512 };
#define FN(type, address) ((type)((address) | 1))
#define DISPLAY ((Display *)RAM_display)
#define ACTORS ((void *)RAM_actors)
#define KEYS ((const Keys *)RAM_input)
#define GAME ((Game *)RAM_game)
#define CLOCK (*(const int32_t *)RAM_clock)
#define EFFECTS ((void *)(RAM_sound + 0x5c4))
#define OBJ_TILES (MEM_VRAM + 0x10000)
#define NO_TILE 0xffff
#define DIALOGUE_FONT ((const Font *)DATA_dialogue_font)
#define TIMER_FONT ((const Font *)DATA_font)
#define BIG_FONT ((const Font *)DATA_big_font)
#define SMALL_FONT ((const Font *)DATA_button_font)
#define DRAW_OUTLINE (ROM_draw_letter_outline | 1)
#define DRAW_SHADOW (ROM_draw_letter_shadow | 1)
#define TEXTS ((const Letter *const *)DATA_texts)
#define DECIMAL ((const Letter *)DATA_decimal) // « %d »
#define FORMS ((const Form *)DATA_forms)
#define SOUND_COMMAND ((const void *)DATA_sound_open)
#define SOUND_ALARM ((const void *)DATA_sound_alarm)

// Images and tables of gauges: Pixel offsets of each step.
#define GAUGES_PICTURE ((const uint8_t *)DATA_gauges_picture)

#define RESERVE_PICTURE ((const uint8_t *)DATA_reserve_picture)
#define HELD_PICTURE ((const uint8_t *)DATA_held_picture)
#define BADGE_PICTURES ((const uint8_t *)DATA_badge_pictures)
#define HP_PIXELS ((const int32_t(*)[4])DATA_hp_pixels)
#define EP_PIXELS ((const int32_t(*)[4])DATA_ep_pixels)
#define EXPERIENCE_PIXELS ((const int32_t(*)[2])DATA_experience_pixels)
#define CHARGE_COUNTS ((const int8_t *)DATA_charge_counts)
#define CHARGE_PIXELS ((const int32_t *)DATA_charge_pixels)
#define TITLE_PICTURE ((const void *)DATA_title_picture)
#define ALLOCATE FN(void *(*)(uint32_t), ROM_allocate_block)
#define FREE FN(void (*)(void *), ROM_free_block)
#define UNPACK FN(void (*)(const void *, void *), ROM_unpack_03d940)
#define FILL_BYTES FN(void (*)(void *, int, int), ROM_fill_bytes)
#define DIFFERENT FN(int (*)(const void *, const void *, int), ROM_compare_bytes)
#define COPY FN(void (*)(void *, const void *, uint32_t), ROM_copy_words)
#define PLAY(sound, volume)                                                                        \
    FN(void (*)(void *, const void *, int, int), ROM_play_effect)(EFFECTS, sound, volume, 0)
#define TAKE_TILES(bytes) FN(int (*)(void *, int), ROM_take_tiles)(ACTORS, bytes)
#define MAKE_TILE_ROOM(bytes) FN(void (*)(void *, int), ROM_make_tile_room)(ACTORS, bytes)
#define LARGEST_FREE_TILES() FN(int (*)(void *), ROM_largest_free_tiles)(ACTORS)
#define FREE_TILES(tile) FN(void (*)(void *, int), ROM_free_tiles)(ACTORS, tile)
#define RETAKE_TILES FN(void (*)(void *), ROM_retake_tiles)
#define APPEND_ACTOR(a) FN(void (*)(void *, void *), ROM_append_actor)(ACTORS, a)
#define REMOVE_ACTOR(a) FN(void (*)(void *, void *), ROM_remove_actor)(ACTORS, a)
#define CREATE_FLIGHT_PANEL FN(void *(*)(void *), ROM_create_caption)
#define CREATE_CANVAS FN(Canvas *(*)(Canvas *, int, int), ROM_create_canvas)
#define DESTROY_CANVAS FN(void (*)(Canvas *, int), ROM_destroy_canvas)
#define DRAW_TEXT FN(void (*)(Canvas *, const Letter *), ROM_draw_text)
#define PRINT FN(void (*)(Canvas *, const Letter *, ...), ROM_draw_format)
#define DRAW_GLYPH FN(void (*)(Canvas *, unsigned), ROM_draw_glyph)
#define COPY_CANVAS FN(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles_03f9b8)
#define COPY_AREA FN(void (*)(Canvas *, uintptr_t, const Rect *), ROM_area_to_tiles)
#define NEXT_ACTIVE_COMMAND FN(int (*)(Game *), ROM_next_active_command)
#define NEXT_COMMAND FN(int (*)(Member *), ROM_select_next_attack)
#define CURRENT_COMMAND FN(const Command *(*)(const Member *, int), ROM_known_attack)
#define EXPERIENCE_STEPS FN(int (*)(const Member *, int), ROM_experience_bar)
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))
#define OBJECT_TILES (MEM_VRAM + 0x10000)
#define SPRITE_TABLE TABLE_TiledSprite // Basic class of objects displayed
#define COPY_B(to, from, bytes)                                                                    \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define MAKE_ROOM(bytes) CALL(void (*)(void *, unsigned), ROM_make_tile_room)(ACTORS, bytes)
#define COMPASS_BYTES 1792
#define COMPASS_BACK ((const void *)DATA_compass_back) // 1024 bytes
#define COMPASS_PARTS ((const CompassPart *)DATA_compass_parts)
enum {
    MESSAGE_STRIKE = 0,
    MESSAGE_HAS_SHEET = 5,
    MESSAGE_FRAME = 12,
    MESSAGE_HIDE_TIME = 28,
    MESSAGE_SHOT_BACK,
    MESSAGE_SHOT_IGNORED
};
#define TILES(tile) ((MEM_VRAM + 0x10000) + (tile) * 32)
#define GAME_B ((GameData *)RAM_game)
#define TIME_FONT DATA_label_font
#define TIME_WIDTHS ((const Font *)DATA_dialogue_font) // font that measures the time figures

// Quotient in the high half, stay in the bass.
#define DIVIDE_10(n) CALL(uint64_t (*)(uint32_t), ROM_divide_by_10_unsigned)(n)

#define DIVIDE_6000(n) CALL(uint64_t (*)(uint32_t), ROM_divide_by_6000_unsigned)(n)
#define CANVAS_PART(c, to, area)                                                                   \
    CALL(void (*)(Canvas *, uintptr_t, const Rect *), ROM_area_to_tiles)(c, to, area)
#define LETTER_WIDTH(font, letter)                                                                 \
    CALL(int (*)(const Font *, unsigned), ROM_letter_width)(font, letter)
#define DRAW_TIME_LETTER (ROM_draw_letter_outline | 1)

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define BAR_LENGTH 53
FormTimer *create_form_timer(FormTimer *t, const Hud *status);

// The methods are arranged in offsets relative to the beginning of their table.
INLINE uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const int32_t *)(table + offset);
}

INLINE uintptr_t tile_address(int tile) { return OBJ_TILES + tile * 32; }

INLINE int overlap(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

// Reserves tiles of an object; if necessary, makes them free by others.
INLINE void take_panel_tiles(Panel *p, int bytes) {
    p->methods = TABLE_TiledSprite;
    p->tile_bytes = bytes;
    int tile = TAKE_TILES(bytes);
    if (tile == -1) {
        MAKE_TILE_ROOM(bytes);
        tile = TAKE_TILES(bytes);
    }
    p->tile = tile;
}

// Priority 1 sprite; makes the next place.
INLINE Sprite *write_sprite(Sprite *s, uint32_t place, int tile) {
    s->place = place;
    s->tile = (s->tile & ~0xfffu) | 0x400 | (tile & 0x3ff);
    return s + 1;
}

INLINE void put_sprite(DrawList *list, uint32_t place, int tile) {
    write_sprite(list->sprites++, place, tile);
}

INLINE int glyph_width(const Font *f, unsigned letter) {
    return (letter < 255 ? f->glyphs[f->glyphs[letter]] : f->wide) + 1;
}

INLINE Member *active_member(void) { return &GAME->members[GAME->active]; }
INLINE int timed_form(const Member *m) { return m->time >= 0 && FORMS[m->form].flags & 8; }

// The cartridge measures the seconds in the other cast iron than the drawing.
INLINE void draw_digit(Canvas *c, const Font *measure, unsigned letter, int right) {
    c->x = right - glyph_width(measure, letter);
    c->y = 15;
    DRAW_GLYPH(c, letter);
}

INLINE void need_form_timer(Hud *s, const Member *m) {
    if (s->timer || !timed_form(m))
        return;
    s->timer = create_form_timer(0, s);
    APPEND_ACTOR(s->timer);
}

// Division of BIOS, as in the cartridge.
INLINE int bios_divide(int value, int divisor) {
    register int r0 __asm__("r0") = value;
    register int r1 __asm__("r1") = divisor;
    __asm__ volatile("svc 6" : "+r"(r0), "+r"(r1) : : "r3", "cc");
    return r0;
}

INLINE void copy_step(uint8_t *pixels, const uint8_t *picture, const int32_t *step) {
    for (int k = 0; k < 3; k++)
        pixels[step[k]] = picture[step[k]];
}

INLINE void clear_step(uint8_t *pixels, const int32_t *step, int count) {
    for (int k = 0; k < count; k++)
        pixels[step[k]] = 1;
}

// The image contains full gauges; empty steps are erased.
INLINE void draw_gauges(uint8_t *pixels, const Gauges *g) {
    COPY(pixels, g->picture, 512);
    COPY(pixels + 512, GAUGES_PICTURE, 768);
    for (int i = g->hp; i < 41; i++)
        clear_step(pixels, HP_PIXELS[i], 3);
    int i = 0;
    for (; i < g->held; i++)
        copy_step(pixels, HELD_PICTURE, EP_PIXELS[i]);
    for (; i < g->reserve; i++)
        copy_step(pixels, RESERVE_PICTURE, EP_PIXELS[i]);
    if (i < g->ep)
        i = g->ep;
    for (; i < 41; i++)
        clear_step(pixels, EP_PIXELS[i], 3);
    for (i = g->experience; i < 72; i++)
        clear_step(pixels, EXPERIENCE_PIXELS[i], 2);
    for (int n = CHARGE_COUNTS[g->charge]; n; n--)
        pixels[CHARGE_PIXELS[n - 1]] = 1;
}

INLINE Badge *create_badge(const Hud *s) {
    Badge *b = ALLOCATE(sizeof *b);
    if (!b)
        return b;
    take_panel_tiles(&b->panel, 256);
    b->panel.methods = TABLE_Badge;
    b->frame = -1;
    b->timer = 0;
    b->status = s;
    return b;
}

INLINE Member *member_of(Actor *a) { return ((Member * (*)(Actor *)) method(a, 128))(a); }
INLINE const Keys *keys_of(Actor *a) { return ((const Keys *(*)(Actor *))method(a, 132))(a); }
ALWAYS int distance(int v) { return v < 0 ? -v : v; }

// Tiles of an object: if the space is missing, the manager releases it first.
ALWAYS int reserve_tiles(unsigned bytes) {
    int tile = TAKE_TILES(bytes);
    if (tile == -1) {
        MAKE_ROOM(bytes);
        tile = TAKE_TILES(bytes);
    }
    return tile;
}

// Adds a song to the list of display; the input rotation bits do not change.
ALWAYS void put_sprite_b(uint32_t **cursor, uint32_t attributes, int x, int y, int tile,
                         int priority) {
    uint32_t *o = *cursor;
    o[0] = (attributes & 0xFE00FF00) | (x & 0x1FF) << 16 | (y & 0xFF);
    o[1] = (o[1] & ~0xFFFu) | (tile & 0x3FF) | priority << 10;
    *cursor = o + 2;
}

ALWAYS void upload_compass(Compass *c) {
    for (int i = 0; i < 5; i++)
        c->shown[i] = 255;
    COPY_B(tile_address(c->tile), COMPASS_BACK, 1024);
}

ALWAYS void draw_time_letter(TimeDisplay *s, int right, int width, unsigned letter) {
    s->canvas.x = right - width;
    s->canvas.y = 12;
    DRAW_GLYPH(&s->canvas, letter);
}

ALWAYS void draw_digit_b(TimeDisplay *s, int right, const Letter *digit) {
    draw_time_letter(s, right, LETTER_WIDTH(TIME_WIDTHS, *digit), *digit);
}

ALWAYS void draw_colon(TimeDisplay *s, int right) {
    const uint16_t *glyphs = TIME_WIDTHS->glyphs;
    draw_time_letter(s, right, glyphs[glyphs[':']] + 1, ':');
}

static void reserve_tiles_b(uint16_t *tile, unsigned bytes) {
    int got = TAKE_TILES(bytes);
    if (got == -1) {
        MAKE_ROOM(bytes);
        got = TAKE_TILES(bytes);
    }
    *tile = got;
}

// 0800AB54
void draw_number(Number *n) {
    Canvas c;
    CREATE_CANVAS(&c, 32, 8);
    c.font = n->big ? BIG_FONT : SMALL_FONT;
    c.colour = n->colour;
    c.shadow = 1;
    c.plot = DRAW_OUTLINE;
    c.align = 1;
    c.x = 16;
    c.y = 7;
    n->panel.flags = 16;
    n->timer = 16;
    FILL_BYTES(c.pixels, 0, c.size);
    PRINT(&c, DECIMAL, (n->value + 1023) >> 10);
    COPY_AREA(&c, tile_address(n->panel.tile), (const Rect *)DATA_in_draw_number); // 32 × 8
    DESTROY_CANVAS(&c, 0);
}

// 0800ABC8
Number *create_number(Number *n, const Point *at, const int32_t *value, int colour, int big) {
    if (!n && !(n = ALLOCATE(sizeof *n)))
        return n;
    take_panel_tiles(&n->panel, 256);
    n->panel.methods = TABLE_MapNumber;
    n->value = *value;
    n->colour = colour;
    n->big = big;
    n->at.x = (at->x - 16) * 8;
    n->at.y = at->y * 8;
    draw_number(n);
    return n;
}

// 0800AC40
void tick_number(Number *n) {
    if (!--n->timer) {
        REMOVE_ACTOR(n);
        return;
    }
    n->at.y -= 4;
    n->panel.depth = (n->at.y >> 3) + 8;
}

// 0800AC64
int number_visible(const Number *n) {
    int x = n->at.x >> 3, y = n->at.y >> 3;
    Rect area = {x, y, x + 32, y + 8};
    return overlap(&DISPLAY->camera, &area);
}

// 0800ACB6
int show_number_sprite(const Number *n, DrawList *list) {
    uint32_t x = (n->at.x >> 3) - DISPLAY->camera_point.x,
             y = (n->at.y >> 3) - DISPLAY->camera_point.y;
    put_sprite(list, 0x40006000 | (x & 511) << 16 | (y & 255), n->panel.tile);
    return 0;
}

// 0800AD10
int number_answer(void) { return 1; }

// 0800AD14
int number_message(Number *n, int kind) {
    if (kind == 10)
        REMOVE_ACTOR(n);
    else if (kind == 12)
        ((void (*)(Number *))method(n, 8))(n);
    return 0;
}

// 0800AD3E
Number *show_number(const Point *at, const int32_t *value, int colour, int big) {
    if (LARGEST_FREE_TILES() < 256)
        return 0;
    Number *n = create_number(0, at, value, colour, big);
    APPEND_ACTOR(n);
    return n;
}

// 0800B530
int badge_visible(Badge *b) {
    if (active_member()->points)
        return 1;
    REMOVE_ACTOR(b);
    return 0;
}

// 0800B55C
int draw_badge(Badge *b, DrawList *list) {
    int frame = ++b->timer >> 3 & 3;
    if (b->frame != frame) {
        b->frame = frame;
        COPY((void *)tile_address(b->panel.tile), BADGE_PICTURES + frame * 256, 256);
    }
    put_sprite(list, 0x405c2000 | (b->status->y & 255), b->panel.tile);
    return 0;
}

// 0800B5C2
int badge_answer(const Badge *b, int question) {
    (void)b;
    return question >= 3 ? 2 : 0;
}

// 0800B5CE
void restore_badge(Badge *b) {
    RETAKE_TILES(b);
    b->frame = -1;
}

// 0800B5DE
int badge_message(Badge *b, int kind) {
    if (kind == 11)
        b->frame = -1;
    return 0;
}

// 0800B5F0
FormTimer *create_form_timer(FormTimer *t, const Hud *status) {
    if (!t && !(t = ALLOCATE(sizeof *t)))
        return t;
    take_panel_tiles(&t->panel, 512);
    t->panel.methods = TABLE_FormTimer;
    CREATE_CANVAS(&t->canvas, 32, 16);
    t->seconds = -1;
    t->status = status;
    t->canvas.font = TIMER_FONT;
    t->canvas.colour = 2;
    t->canvas.shadow = 1;
    t->canvas.plot = DRAW_OUTLINE;
    t->canvas.align = 0;
    return t;
}

// 0800B664
int form_timer_visible(FormTimer *t) {
    if (timed_form(active_member()))
        return 1;
    REMOVE_ACTOR(t);
    return 0;
}

// 0800B6A2
int draw_form_timer(FormTimer *t, DrawList *list) {
    int seconds = active_member()->time * 0x445 >> 16;
    if (t->seconds != seconds) {
        t->seconds = seconds;
        int rest = seconds % 60; // remains signed: negative duration is possible
        uint16_t minutes = seconds / 60 + '0';
        uint16_t tens = rest / 10 + '0', units = rest % 10 + '0';
        Canvas *c = &t->canvas;
        FILL_BYTES(c->pixels, 0, c->size);
        draw_digit(c, TIMER_FONT, minutes, 8);
        draw_digit(c, TIMER_FONT, ':', 10);
        draw_digit(c, DIALOGUE_FONT, tens, 18);
        draw_digit(c, DIALOGUE_FONT, units, 24);
        COPY_CANVAS(c, tile_address(t->panel.tile));
    }
    put_sprite(list, 0x80086000 | ((136 - t->status->y) & 255), t->panel.tile);
    return 0;
}

// 0800B820
TWIN int form_timer_answer(const FormTimer *t, int question) {
    (void)t;
    return question >= 3 ? 2 : 0;
}

// 0800B82C
TWIN void restore_form_timer(FormTimer *t) {
    RETAKE_TILES(t);
    t->seconds = -1;
}

// 0800B83C
TWIN int form_timer_message(FormTimer *t, int kind) {
    if (kind == 11)
        t->seconds = -1;
    return 0;
}

// 0800B84E
void forget_hud(Hud *s) { s->shown.hp = 255; }

// 0800B854
Hud *create_hud(Hud *s) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return s;
    take_panel_tiles(&s->panel, 1280);
    s->panel.methods = TABLE_Hud;
    s->panel.flags = 16;
    s->panel.depth = 0;
    s->y = 8;
    s->speed = 0;
    s->badge = 0;
    s->timer = 0;
    s->alarm = 0;
    s->shown.hp = 255;
    return s;
}

// 0800B8B2
void destroy_hud(Hud *s, int release) {
    s->panel.methods = TABLE_Hud;
    if (s->badge)
        REMOVE_ACTOR(s->badge);
    if (s->timer)
        REMOVE_ACTOR(s->timer);
    s->panel.methods = TABLE_TiledSprite;
    if (s->panel.tile != NO_TILE)
        FREE_TILES(s->panel.tile);
    s->panel.methods = TABLE_Sprite;
    if (release)
        FREE(s);
}

// 0800B8FC
void slide_hud(Hud *s) {
    s->y += s->speed;
    if (s->y < -16) {
        REMOVE_ACTOR(s);
    } else if (s->y > 8) {
        s->y = 8;
        s->speed = 0;
    }
}

// 0800B928
void tick_hud(Hud *s) {
    need_form_timer(s, active_member());
    if (KEYS->pressed & KEY_L && NEXT_ACTIVE_COMMAND(GAME))
        PLAY(SOUND_COMMAND, 64);
    slide_hud(s);
}

// 0800B99C
void draw_member_hud(Hud *s, DrawList *list, const Member *m) {
    int y = s->y & 255, tile = s->panel.tile;
    Sprite *next = write_sprite(list->sprites, 0x80086000 | y, tile);
    next = write_sprite(next, 0x40282000 | y, tile + 16);
    list->sprites = write_sprite(next, 0x80386000 | y, tile + 24);

    if (m->hp && m->hp * 5 <= m->max_hp && CLOCK - s->alarm > 60) {
        s->alarm = CLOCK;
        PLAY(SOUND_ALARM, 32);
    }

    Gauges now;
    now.pad6[0] = now.pad6[1] =
        0; // compared them too; the cartridge leaves it with what was dragging on the heap
    now.hp = bios_divide(m->hp * 41, m->max_hp);
    now.ep = bios_divide(m->ep * 41, m->max_ep);
    now.reserve = bios_divide(m->reserve * 41, m->max_ep);
    now.held = bios_divide(m->held * 41, m->max_ep);
    now.experience = EXPERIENCE_STEPS(m, 72);
    now.charge = m->charge >> 15;
    const Command *command = CURRENT_COMMAND(m, m->command);
    now.picture = command->usable(m) ? command->picture : command->disabled;
    if (now.reserve < now.held)
        now.reserve = now.held;
    if (now.ep < now.reserve)
        now.ep = now.reserve;
    if (!DIFFERENT(&now, &s->shown, sizeof now))
        return;
    s->shown = now;

    uint8_t pixels[1280] __attribute__((aligned(4)));
    draw_gauges(pixels, &now);
    COPY((void *)tile_address(s->panel.tile), pixels, sizeof pixels);
}

// 0800BCC8
int draw_hud(Hud *s, DrawList *list) {
    if (!s->badge && active_member()->points) {
        s->badge = create_badge(s);
        APPEND_ACTOR(s->badge);
    }
    draw_member_hud(s, list, active_member());
    return 0;
}

// 0800BD5A
int hud_message(Hud *s, int kind) {
    switch (kind) {
    case 11:
        s->shown.hp = 255;
        break;
    case 12:
        slide_hud(s);
        break;
    case 21:
        s->speed = -1;
        return 1;
    }
    return 0;
}

// 0800BD86
int hud_answer(const Hud *s, int question) {
    (void)s;
    return question >= 4 ? 2 : 0;
}

// 0800BD92
void restore_hud(Hud *s) {
    RETAKE_TILES(s);
    s->shown.hp = 255;
}

// 0800BDA0
void tick_duel_hud(DuelHud *s) {
    Member *m = member_of(s->own);
    need_form_timer(&s->status, m);
    if (keys_of(s->own)->pressed & KEY_L && NEXT_COMMAND(m))
        PLAY(SOUND_COMMAND, 64);
    m = member_of(s->other);
    if (keys_of(s->other)->pressed & KEY_L)
        NEXT_COMMAND(m);
    slide_hud(&s->status);
}

// 0800BE4E
int draw_duel_hud(DuelHud *s, DrawList *list) {
    draw_member_hud(&s->status, list, member_of(s->own));
    return 0;
}

// 0800BE90
void draw_title(const Title *t) {
    Canvas c;
    CREATE_CANVAS(&c, 240, 16);
    UNPACK(TITLE_PICTURE, c.pixels);
    c.font = SMALL_FONT;
    c.x = 120;
    c.y = 11;
    c.colour = 2;
    c.shadow = 1;
    c.plot = DRAW_SHADOW;
    c.align = 1;
    DRAW_TEXT(&c, TEXTS[t->text]);
    Rect part = {0, 0, 32, 16};
    for (int i = 0; i < 7; i++) {
        COPY_AREA(&c, tile_address(t->panel.tile) + i * 512, &part);
        part.left += 32;
        part.right += 32;
    }
    part.right = 240;
    COPY_AREA(&c, tile_address(t->panel.tile) + 7 * 512, &part);
    DESTROY_CANVAS(&c, 0);
}

// 0800BF34
Title *create_place_title(Title *t, int text) {
    if (!t && !(t = ALLOCATE(sizeof *t)))
        return t;
    take_panel_tiles(&t->panel, 3840);
    t->panel.methods = TABLE_PlaceTitle;
    t->text = text;
    t->panel.flags = 16;
    t->panel.depth = 0;
    t->timer = 240;
    draw_title(t);
    return t;
}

// 0800BF94
int title_visible(Title *t) {
    if (--t->timer)
        return 1;
    REMOVE_ACTOR(t);
    if (DISPLAY->flight)
        APPEND_ACTOR(CREATE_FLIGHT_PANEL(0));
    return 0;
}

// 080195A8
SideBar *create_side_bar(SideBar *b, void *actor, int from, int to) {
    if (!b && !(b = ALLOCATE(28)))
        return 0;
    b->methods = SPRITE_TABLE;
    b->tile_bytes = 512;
    reserve_tiles_b(&b->tile, 512);
    b->methods = TABLE_SideBar;
    b->actor = actor;
    b->shown = 255;
    b->flags = 16;
    b->depth = 0;
    b->y = -8;
    b->speed = 1;
    int start = from * BAR_LENGTH / 100;
    b->start = start;
    b->span = to * BAR_LENGTH / 100 - start;
    return b;
}

// 08019658
int draw_side_bar(SideBar *b, uint32_t **cursor) {
    uint32_t *o = *cursor;
    uint8_t y = b->y;
    o[0] = 0x40A06000 | y;
    o[1] = (o[1] & ~0xFFFu) | 0x400 | (b->tile & 1023);
    o[2] = 0x40C06000 | y;
    o[3] = (o[3] & ~0xFFFu) | 0x400 | ((b->tile + 8) & 1023);
    *cursor = o + 4;
    int length = b->start;
    if (b->actor)
        length += METHOD(AskNumber, b->actor, 100)(b->actor, b->span);
    if (b->shown == length)
        return 0;
    b->shown = length;
    uint8_t pixels[512] __attribute__((aligned(4)));
    COPY_B((uintptr_t)pixels, (const void *)DATA_barre_cote, sizeof pixels);
    const int32_t(*columns)[4] = (const int32_t(*)[4])DATA_barre_cote_points;
    for (; length < BAR_LENGTH; length++)
        for (int i = 0; i < 4; i++)
            pixels[columns[length][i]] = 1;
    COPY_B(TILES(b->tile), pixels, sizeof pixels);
    return 0;
}

// 0801971E
int side_bar_message(SideBar *b, int kind, void *actor) {
    switch (kind) {
    case 11:
        b->shown = 255;
        break;
    case 12:
        METHOD(Void1, b, 8)(b);
        break;
    case 17:
        if (b->actor == actor)
            b->actor = 0;
        break;
    case 18:
        if (b->actor == actor)
            REMOVE_ACTOR(b);
        break;
    case 19:
        b->speed = -1;
        b->start = b->shown;
        b->actor = 0;
        return 1;
    case 32:
        b->actor = actor;
        return 1;
    }
    return 0;
}

// 0801978C
int answer_from_4(const void *object, int question) {
    (void)object;
    return question >= 4 ? 2 : 0;
}

// 0802B984
void reload_compass(Compass *c) { upload_compass(c); }

// 0802B9A8
Compass *create_compass(Compass *c) {
    if (!c && !(c = ALLOCATE(sizeof *c)))
        return 0;
    c->methods = SPRITE_TABLE;
    c->tile_bytes = COMPASS_BYTES;
    c->tile = reserve_tiles(COMPASS_BYTES);
    c->methods = TABLE_Compass;
    c->count = 0;
    c->flags = 16;
    c->depth = 0;
    upload_compass(c);
    return c;
}

// 0802BA18
void tick_compass(Compass *c) {
    const Display *view = DISPLAY;
    Point here = {view->x >> 10, view->y >> 10};
    int gaps[4] = {0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF}, nearest = 0x7FFFFFFF;
    for (int i = 0; i < c->count; i++) {
        int dx = c->goals[i].x - here.x, dy = c->goals[i].y - here.y;
        int square = dx * dx + dy * dy;
        if (square < nearest)
            nearest = square;
        int across = (view->matrix[0] * dx + view->matrix[2] * dy) >> 10;
        int along = (view->matrix[1] * dx + view->matrix[3] * dy) >> 10;
        if (distance(across) > distance(along)) {
            if (across > 0)
                gaps[3] = across;
            else
                gaps[2] = -across;
        } else if (along > 0) {
            gaps[0] = along;
        } else if (along < 0) {
            gaps[1] = -along;
        } else {
            gaps[1] = gaps[0] = 0;
        }
    }
    for (int i = 0; i < 4; i++)
        c->wanted[i] = gaps[i] < 100 ? 0 : gaps[i] < 400 ? 1 : 2;
    c->wanted[4] = nearest < 25 * 25 ? 0 : nearest < 250 * 250 ? 1 : 2;
}

// 0802BB40
int draw_compass(Compass *c, uint32_t **cursor) {
    uint32_t *at = *cursor;
    for (int i = 0; i < 5; i++) {
        const CompassPart *p = &COMPASS_PARTS[i];
        int image = c->wanted[i];
        if (image != c->shown[i]) {
            c->shown[i] = image;
            COPY_B(tile_address(c->tile) + p->offset, p->pixels + p->bytes * image, p->bytes);
        }
        put_sprite_b(&at, p->attributes, p->x + 8, p->y + 8, c->tile + (p->offset >> 5), 1);
    }
    put_sprite_b(&at, 0x80002000, 8, 8, c->tile, 1);
    *cursor = at;
    return 0;
}

// 0802BC20
int compass_message(Compass *c, int kind, const Point *goal) {
    if (kind == 11)
        upload_compass(c);
    if (kind != 27)
        return 0;
    c->goals[c->count++] = *goal;
    return 1;
}

// 0802FCA0
TimeDisplay *create_time_display(TimeDisplay *s, int elapsed) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    take_panel_tiles(&s->panel, 1024);
    s->panel.methods = TABLE_TimeDisplay;
    CREATE_CANVAS(&s->canvas, 64, 16);
    s->elapsed = elapsed;
    s->canvas.font_uintptr_t = TIME_FONT;
    s->canvas.shadow = 1;
    s->canvas.plot = DRAW_TIME_LETTER;
    s->canvas.colour = 5;
    s->panel.flags = 0x10;
    s->panel.depth = 0;
    s->shown = -1;
    return s;
}

// 0802FD16
void draw_time(TimeDisplay *s, const Letter *digits) {
    FILL_BYTES(s->canvas.pixels, 0, s->canvas.size);
    if (digits[0] != '0') {
        draw_digit_b(s, 12, &digits[0]);
        draw_colon(s, 17);
    }
    draw_digit_b(s, 27, &digits[1]);
    draw_digit_b(s, 37, &digits[2]);
    draw_colon(s, 42);
    draw_digit_b(s, 52, &digits[3]);
    draw_digit_b(s, 62, &digits[4]);
    Rect part = {0, 0, 32, 16};
    CANVAS_PART(&s->canvas, TILES(s->panel.tile), &part);
    part = (Rect){32, 0, 64, 16};
    CANVAS_PART(&s->canvas, TILES(s->panel.tile) + 512, &part);
}

// 0802FE36
int draw_time_display(TimeDisplay *s, Sprite **cursor) {
    enum { TEN_MINUTES = 36000 };
    uint32_t time = s->elapsed ? GAME_B->elapsed : GAME_B->countdown;
    if (time >= TEN_MINUTES) {
        if (s->shown != TEN_MINUTES) {
            s->shown = TEN_MINUTES;
            draw_time(s, (const Letter *)DATA_in_draw_time_display);
        }
    } else if (s->shown != time) {
        s->shown = time;
        Letter digits[5];
        uint64_t parts = DIVIDE_6000(time * 53 >> 5);
        digits[0] = (parts >> 32) + '0';
        for (int i = 4; i > 0; i--) {
            parts = DIVIDE_10(i == 4 ? (uint32_t)parts : (uint32_t)(parts >> 32));
            digits[i] = (uint32_t)parts + '0';
        }
        draw_time(s, digits);
    }
    Sprite *next = write_sprite(*cursor, 0x80A86008, s->panel.tile);
    *cursor = write_sprite(next, 0x80C86008, s->panel.tile + 16);
    return 0;
}

// 0802FEEE
int time_display_message(TimeDisplay *s, int kind) {
    if (kind != MESSAGE_HIDE_TIME)
        return 0;
    REMOVE_ACTOR(s);
    return 1;
}
