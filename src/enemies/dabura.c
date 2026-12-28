// Dabura: round wave, disc, elevation.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Command Command;
typedef struct Commands Commands;
typedef struct Rule Rule;

typedef struct {
    int32_t x, y;
} Point;

struct Command {
    uintptr_t methods; // +0 destroy, +4 start, +8 move, +12 finish?, +16 can stay the last?
    Command *next;     // +4
};

struct Commands {
    Command *first; // +0
    void *owner;    // +4
};
_Static_assert(sizeof(Commands) == 8, "Commands");

typedef struct {
    int32_t count;
} Animation;

typedef struct {
    uint8_t unknown0[0x54];
    const Animation *animations[]; // +54
} Sheet;

struct Actor {
    uintptr_t methods; // +0
    int32_t depth;     // +4
    uint8_t flags;     // +8: bits 4 and 5 = priority
    uint8_t unknown9[3];
    uint16_t tile;       // +12
    uint16_t tile_bytes; // +14
    uint8_t direction;   // +16: 0 low, 1 high, 2 left, 3 right
    uint8_t frame;       // +17: 0 low, 1 high, 2 left, 3 right
    uint16_t timer;      // +18: images passed in the state
    void *state;         // +20
    void *motion;        // +24
    uint8_t unknown28[52];
    const Animation *animation; // +80
    uint8_t unknown84[4];
    const Sheet *sheet; // +88
    uint8_t unknown92[280];
    int16_t offset_x;    // +372: image shift
    int16_t offset_y;    // +374: image shift
    Point shadow_offset; // +376
    uint8_t unknown384[12];
    Commands commands; // +396
    uint8_t unknown404[12];
    union {
        Point place; // +416: 1/256 of pixel
        struct {
            int32_t x; // +416: 1/256 of pixel
            int32_t y; // +420: 1/256 of pixel
        };
    };
    int32_t z; // +424: 1/256 of pixel
    uint8_t unknown428[28];
    int32_t guarding;   // +456
    int32_t vulnerable; // +460
    uint8_t unknown464[20];
    int32_t order; // +484: here, not asked to a ring (0: none); elsewhere, stage of the fight
    uint8_t unknown488[8];
    Actor *followers; // +496: first follower, leader
    Actor *leader;    // +500: first follower, leader
    Actor *next;      // +504: next follower
    uint8_t unknown508[8];
    int32_t safe_time; // +516: images before a piece of enemy with rings becomes vulnerable again
    uint8_t unknown520[12];
    int32_t spot; // +532: here, row of the designated place (0-4)
    uint8_t unknown536[12];
};
_Static_assert(sizeof(Actor) == 548, "Actor");

typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    uint8_t energy, type;
} Attack; // 0 physical stroke, 1 energy

typedef struct {
    uint8_t direction, pad1[3];
    int32_t scale;        // +4: out of 1024
    const Attack *attack; // +8
    void *source;         // +12
    int32_t critical;     // +16
    uint32_t raw;
    int32_t damage; // +24
} Hit;

// Messages 0 (flick a zone) and 1 (flick a given actor).
typedef struct {
    uint8_t kind, pad1[3]; // 0: an enemy hit, 1: a player hit
    Rect area;             // +4
    Hit hit;               // +20
    void *sender;          // +48
} Strike;

// Message 40: Hit a disc.
typedef struct {
    Point centre;
    int32_t radius; // +8: in pixels
    Hit hit;        // +12
} DiscStrike;

struct Rule {
    void *(*create)(const Rule *, Actor *);
    int (*receive)(const Rule *, Actor *, const Hit *);
    uintptr_t finish;
    union {
        int32_t value;
        const Rule *child;
    }; // +12
};

typedef struct {
    uint8_t unknown0[0x18];
    Rect camera; // +18: visible part, in pixels
} Display;

typedef struct Disc {
    uintptr_t methods;
    uint8_t layer, pad5[3]; // +04
    uint8_t shown;          // +08: 0 nothing, 1 in part, 2 in whole, 255 to be redone
    uint8_t rough;          // +09: thick and irregular edge
    uint8_t colour, radius; // +0A
    uint8_t drawn_colour, drawn_radius, padE[2]; // +0C
    Point centre;                                // +10: in pixels
    Rect box;                                    // +18
    Point corner;                                // +28: first box drawn
    uint16_t cells[32][32];                      // +30
} Disc;

typedef struct {
    uintptr_t methods;
    void *action;
    int32_t entered;
} Condition;

typedef struct {
    uint8_t unknown0[12];
    Disc *disc;     // +0C
    int32_t radius; // +10: in 1/256 of pixel
    Point centre;   // +14: in pixels
    Actor *owner;   // +1C
} Wave;

typedef struct {
    int8_t x, y;
    uint8_t width, height;
    uint32_t attributes; // +4
    const void *pixels;  // +8
} Frame;

typedef struct {
    uintptr_t methods;
} Object;

typedef struct {
    Actor actor;
    uint8_t unknown224[8];
    Object *
        form; // +22C: its +0 method (form, player) recalculates the characteristics, including speeds
    uint8_t unknown230[8];
    int32_t walk_speed, dash_speed; // +238
} Player;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define DISPLAY ((Display *)RAM_display)
#define ACTORS ((void *)RAM_actors)
#define LAYERS ((void *)RAM_layers)
#define PLAYER (*(Actor **)RAM_player)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define LARGEST_FREE() CALL(int (*)(const void *), ROM_largest_free_tiles)(ACTORS)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define REMOVE_ACTOR(o) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, o)
#define FIRST_RESPONSE(kind, m)                                                                    \
    CALL(int (*)(void *, int, const void *), ROM_first_response)(ACTORS, kind, m)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define HIT_BOX(out, a) CALL(void (*)(Rect *, const Actor *), ROM_hit_box)(out, a)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define FILL(to, value, bytes)                                                                     \
    CALL(void (*)(void *, unsigned, unsigned), ROM_fill_words)(to, value, bytes)
#define TOUCH_ATTACK ((const Attack *)DATA_touch_attack)
#define BLOCK(layer) ((uint8_t *)(MEM_VRAM + 0xe000) + (layer) * 0x800)
#define TILE_AT(n) ((void *)(MEM_VRAM + (n) * 64))
#define DISC_PAGE (*(uint8_t *)RAM_disc_page)
#define ANIMATED_TILES                                                                             \
    (**(uint16_t **)DATA_animated_tiles) // 03001A68: first free tile after the decoration
#define DISC_TILES 60
#define EDGE_COLOUR 2
#define HALVES 128
#define WAVE_STAGE (*(uint8_t *)RAM_wave_stage)
enum { WAVE_GROWING, WAVE_BEATEN, WAVE_BURSTING, WAVE_FADED };
#define SET_LAYER(layer, value)                                                                    \
    CALL(void (*)(Display *, int, int), ROM_display_set_layer)(DISPLAY, layer, value)
#define BLEND_LAYER(layer, roles)                                                                  \
    CALL(void (*)(Display *, int, int), ROM_display_blend_layer)(DISPLAY, layer, roles)
#define SET_ALPHA(top, under)                                                                      \
    CALL(void (*)(Display *, int, int), ROM_display_set_alpha)(DISPLAY, top, under)
#define SHOW_LAYER(layer) CALL(void (*)(Display *, int), ROM_display_show_layer)(DISPLAY, layer)
#define REPLACE_LAYER(i, layer)                                                                    \
    CALL(void (*)(void *, int, void *), ROM_replace_layer)(LAYERS, i, layer)
#define FLASH_FRAMES ((const Frame *)DATA_flash_frames)

// (brightness or 0, point, images, number, speed on 65536, bytes, flags)
#define CREATE_FLASH                                                                               \
    CALL(void *(*)(void *, const Point *, const Frame *, int, int, int, int), ROM_create_flash)

#define PLAYER_B (*(Player **)RAM_player)
#define FIND_SHEET(n) CALL(const Sheet *(*)(int), ROM_actor_sheet)(n)
#define ACTOR_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds)(out, a)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_ACTOR_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define CHANGE_SHEET(a, s) CALL(void (*)(Actor *, const Sheet *), ROM_change_sheet)(a, s)
#define IS_RESTING(a) CALL(int (*)(const Actor *), ROM_is_resting)(a)
#define HOVERING ((void *)RAM_hovering)
#define AIMED_MUZZLES ((const Point *)DATA_aimed_muzzles) // by pair of images
void circle_halves(int32_t *halves, int radius);
ALWAYS int magnitude(int v) { return v < 0 ? -v : v; }

// Direction of the look along a gap; at even, high or low.
ALWAYS int direction_of(int x, int y) {
    if (magnitude(x) > magnitude(y))
        return x > 0 ? 3 : 2;
    return y > 0 ? 0 : 1;
}

// Creates a state or action of `bytes` bytes; only its table is filled, as in the original.
ALWAYS void *new_object(unsigned bytes, uintptr_t methods) {
    uintptr_t *s = ALLOCATE(bytes);
    if (s)
        *s = methods;
    return s;
}

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

ALWAYS void place_box(Disc *d) {
    d->box.left = d->centre.x - d->radius;
    d->box.top = d->centre.y - d->radius;
    d->box.right = d->centre.x + d->radius;
    d->box.bottom = d->centre.y + d->radius;
}

// A line of eight pixels: inside, then edge, then empty.
ALWAYS void draw_edge(uint8_t *pixels, int inside, int end, int colour) {
    int x = 0;
    for (; x < inside; x++)
        pixels[x] = colour;
    for (; x < end; x++)
        pixels[x] = EDGE_COLOUR;
    for (; x < 8; x++)
        pixels[x] = 0;
}

// Rewrite the tiles and 32 × 32 boxes.
ALWAYS void draw_disc(Disc *d) {
    int32_t outer[HALVES], ring[HALVES], inner[HALVES];
    d->drawn_radius = d->radius;
    d->drawn_colour = d->colour;
    DISC_PAGE ^= 1;
    d->corner = (Point){INT32_MIN, INT32_MIN};
    circle_halves(outer, d->radius);
    if (d->rough && d->radius > 3) {
        circle_halves(inner, d->radius - 3);
        int y = 0;
        for (; y < d->radius - 3; y++)
            ring[y] = RANDOM_BELOW(4) + (outer[y] - inner[y]);
        for (; y < d->radius; y++)
            ring[y] = outer[y];
    } else {
        FILL(ring, 0, sizeof ring);
        COPY(inner, outer, sizeof inner);
    }
    int solid_tile = ANIMATED_TILES + DISC_PAGE * DISC_TILES, tile = solid_tile + 1;
    uint32_t solid = d->colour * 0x01010101u;
    FILL(TILE_AT(solid_tile), solid, 64);
    int rows = (d->radius + 7) >> 3, row = 0;
    for (; row < rows; row++) {
        int first = row * 8, column = 0;
        int full = (inner[first + 7] - 3) >> 3, width = (outer[first] + 7) >> 3;
        for (; column < full; column++)
            d->cells[row][column] = solid_tile;
        for (; column < width; column++) {
            uint32_t pixels[8][2];
            for (int y = 0; y < 8; y++) {
                int end = outer[first + y] - column * 8, inside = end - ring[first + y];
                if (end <= 0)
                    pixels[y][0] = pixels[y][1] = 0;
                else if (inside >= 8)
                    pixels[y][0] = pixels[y][1] = solid;
                else
                    draw_edge((uint8_t *)pixels[y], inside, end > 8 ? 8 : end, d->colour);
            }
            COPY(TILE_AT(tile), pixels, sizeof pixels);
            d->cells[row][column] = tile++;
        }
        for (; column < 16; column++)
            d->cells[row][column] = 0;
    }
    for (; row < 16; row++)
        FILL(d->cells[row], 0, 32);
    for (int y = 0; y < 16; y++)
        for (int x = 16; x < 32; x++)
            d->cells[y][x] = d->cells[y][31 - x] | 0x400;
    for (int y = 16; y < 32; y++)
        for (int x = 0; x < 32; x++)
            d->cells[y][x] = d->cells[31 - y][x] | 0x800;
}

// The action of the girl rule, wrapped in a condition (base 080342A8).
ALWAYS Condition *wrap_action(const Rule *rule, Actor *a, uintptr_t methods) {
    void *action = rule->child->create(rule->child, a);
    Condition *c = ALLOCATE(sizeof *c);
    if (c) {
        c->methods = methods;
        c->action = action;
    }
    return c;
}

ALWAYS void flash_beside(const Wave *w, int x, int y) {
    if (LARGEST_FREE() < 1024)
        return;
    int speed = RANDOM_BELOW(4096) + 4096;
    Point p = {w->centre.x + x, w->centre.y + y};
    ADD_ACTOR(CREATE_FLASH(0, &p, FLASH_FRAMES, 4, speed, 1024, 55));
}

ALWAYS Point pixel_place(const Actor *a) { return (Point){a->x >> 8, a->y >> 8}; }
ALWAYS Point add(Point p, const Point *offset) { return (Point){p.x + offset->x, p.y + offset->y}; }

// True if the actor had the 'from' card.
static int swap_sheet(Actor *a, int from, int to) {
    if (a->sheet != FIND_SHEET(from))
        return 0;
    CHANGE_SHEET(a, FIND_SHEET(to));
    return 1;
}

// 0802DE28
int tick_rise_hover(void *action, Actor *a) {
    (void)action;
    if (a->sheet->animations[18] != a->animation) {
        SET_ANIMATION(a, 18);
        SET_ACTOR_STATE(a, HOVERING);
    }
    if (a->offset_y <= -20)
        return 1;
    a->offset_y--;
    return 0;
}

// 0802DE66
void *shared_rise(void) { return (void *)RAM_rise_hover_action; }

// 0802DE74
void *shared_hover(void) { return (void *)RAM_hover_action; }

// 0802DE7C
// player's centre (0802E444).
void tick_aimed_shot(void *state, Actor *a) {
    (void)state;
    if (a->timer == 0) {
        a->frame++;
        if (LARGEST_FREE() >= 256) {
            Point p = add(pixel_place(a), &AIMED_MUZZLES[(a->frame - 1) >> 1]);
            Rect box;
            ACTOR_BOUNDS(&box, &PLAYER_B->actor);
            Point to = centre(&box);
            ADD_ACTOR(CALL(void *(*)(void *, const Point *, int, Actor *, const Point *),
                           ROM_create_freeze_shot)(0, &p, a->direction, a, &to));
        }
    } else if (a->timer == 8) {
        a->frame--;
    }
    a->timer++;
}

// 0802DF32
void *shared_aimed_shot(void) { return (void *)RAM_aimed_shot_action; }

// 0802DF44
void tick_aim_state(void *state, Actor *a) {
    (void)state;
    Point to = pixel_place(&PLAYER_B->actor), from = pixel_place(a);
    int dx = to.x - from.x, dy = to.y - from.y;
    if (dx < -dy)
        a->frame = 1;
    else if (dx * 15 < -dy * 4)
        a->frame = 3;
    else if (dx > dy)
        a->frame = 9;
    else if (dx * 15 > dy * 4)
        a->frame = 7;
    else
        a->frame = 5;
}

// 0802DFCA
void *shared_aim(void) { return (void *)RAM_aim_action; }

// 0802DFD8
int tick_leave_sheet(void *action, Actor *a) {
    (void)action;
    if (IS_RESTING(a) && !swap_sheet(a, 96, 94) && !swap_sheet(a, 220, 219))
        swap_sheet(a, 229, 228);
    return IS_RESTING(a);
}

// ---------------------------------------------------------------------------
// Full disc drawn in a decor layer (0x830 bytes, table 080493B4). Only the quarter at the bottom
// right is calculated; the other three are turned boxes. Two sets of tiles serve turn by turn.

// 0803A7FC
void set_disc_radius(Disc *d, int radius) {
    d->radius = radius;
    d->shown = 255;
    place_box(d);
}

// 0803A84A
Disc *create_disc(Disc *d, int layer, const Point *centre, int radius, int colour, int rough) {
    if (!d && !(d = ALLOCATE(sizeof *d)))
        return 0;
    d->layer = layer;
    d->methods = TABLE_Disc;
    d->colour = colour;
    d->rough = rough;
    d->drawn_colour = 0;
    d->drawn_radius = 0;
    d->centre = *centre;
    d->shown = 0;
    set_disc_radius(d, (uint8_t)radius);
    return d;
}

// 0803A898
void refresh_disc(Disc *d, const Display *view) {
    d->drawn_colour = 0;
    d->drawn_radius = 0;
    METHOD(void (*)(Disc *, const Display *), d, 8)(d, view);
}

// 0803A8AC
void show_disc_cells(Disc *d, const Display *view) {
    const Rect *camera = &view->camera;
    if (camera->left >= d->box.right || d->box.left >= camera->right ||
        camera->top >= d->box.bottom || d->box.top >= camera->bottom) {
        if (d->shown) {
            d->shown = 0;
            FILL(BLOCK(d->layer), 0, 0x800);
        }
        return;
    }
    if (camera->left <= d->box.left && camera->top <= d->box.top && camera->right >= d->box.right &&
        camera->bottom >= d->box.bottom) {
        if (d->shown != 2) {
            d->shown = 2;
            COPY(BLOCK(d->layer), d->cells, 0x800);
        }
        return;
    }
    d->shown = 1;
    Rect clip = d->box;
    if (clip.left < camera->left)
        clip.left = camera->left;
    if (clip.top < camera->top)
        clip.top = camera->top;
    if (clip.right > camera->right)
        clip.right = camera->right;
    if (clip.bottom > camera->bottom)
        clip.bottom = camera->bottom;
    uint16_t cells[32][32];
    FILL(cells, 0, sizeof cells);
    int left = (clip.left - d->centre.x) >> 3, right = (clip.right - d->centre.x + 7) >> 3;
    int bottom = (clip.bottom - d->centre.y + 7) >> 3;
    for (int y = (clip.top - d->centre.y) >> 3; y < bottom; y++)
        for (int x = left; x < right; x++)
            cells[y & 31][x & 31] = d->cells[y & 31][x & 31];
    COPY(BLOCK(d->layer), cells, sizeof cells);
}

// 0803AE10
void circle_halves(int32_t *halves, int radius) {
    int error = 3 - 2 * radius;
    for (int y = 0, x = radius; y < x; y++) {
        halves[y] = x;
        halves[x - 1] = y;
        if (error < 0) {
            error += 4 * y + 6;
        } else {
            error += 4 * (y - x) + 10;
            x--;
        }
    }
    if (HALVES != radius)
        FILL(halves + radius, 0, (HALVES - radius) * 4);
}

// 0803AA58
void show_disc(Disc *d, const Display *view) {
    if (d->drawn_radius != d->radius || d->drawn_colour != d->colour || d->rough)
        draw_disc(d);
    int x = view->camera.left - d->centre.x, y = view->camera.top - d->centre.y;
    if (d->corner.x != x >> 3 || d->corner.y != y >> 3) {
        d->corner.y = y >> 3;
        d->corner.x = x >> 3;
        show_disc_cells(d, view);
    }
    volatile uint16_t *scroll = (volatile uint16_t *)(IO_BG0HOFS + d->layer * 4);
    scroll[0] = x;
    scroll[1] = y;
}

// 0803ADC0
void move_disc(Disc *d, const Point *centre) {
    d->centre = *centre;
    place_box(d);
}

// 0803AE5C
void *shared_dabura_action(void) { return (void *)RAM_dabura_action; }

// 0803AE64
Condition *create_if_player_shows_21(const Rule *rule, Actor *a) {
    return wrap_action(rule, a, TABLE_IfPlayerShows21Condition);
}

// 0803AE82
Condition *create_unless_player_shows_21(const Rule *rule, Actor *a) {
    return wrap_action(rule, a, TABLE_UnlessPlayerShows21Condition);
}

// 0803AEA8
Wave *create_wave(Wave *w, const Point *centre, Actor *owner) {
    if (!w && !(w = ALLOCATE(sizeof *w)))
        return 0;
    *(uintptr_t *)w = TABLE_Wave;
    w->centre = *centre;
    w->owner = owner;
    w->disc = create_disc(0, 0, centre, 1, 2, 0);
    REPLACE_LAYER(w->disc->layer, w->disc);
    SET_LAYER(0, 1);
    BLEND_LAYER(0, 1);
    for (int layer = 1; layer <= 4; layer++)
        BLEND_LAYER(layer, 2);
    SET_ALPHA(50, 50);
    SHOW_LAYER(0);
    w->radius = 256;
    WAVE_STAGE = WAVE_GROWING;
    return w;
}

// 0803AF58
int wave_touches(const Wave *w, const Rect *area) {
    int x = w->centre.x, y = w->centre.y;
    if (x < area->left)
        x = area->left;
    if (x > area->right)
        x = area->right;
    if (y < area->top)
        y = area->top;
    if (y > area->bottom)
        y = area->bottom;
    x = w->centre.x - x;
    y = w->centre.y - y;
    return w->radius * w->radius >> 16 > x * x + y * y;
}

// 0803AFA6
void tick_wave(Wave *w) {
    if (w->radius < 256) {
        WAVE_STAGE = WAVE_BEATEN;
        flash_beside(w, 0, 50);
        flash_beside(w, 0, -50);
        flash_beside(w, 50, 0);
        flash_beside(w, -50, 0);
    } else if (w->radius < 64 << 8) {
        w->radius += 51; // 51.2 in the cartridge, truncated to execution
    } else {
        w->radius += 128;
        WAVE_STAGE = WAVE_BURSTING;
    }
    if (WAVE_STAGE != WAVE_BEATEN) {
        DiscStrike m;
        int x = (PLAYER->place.x >> 8) - w->centre.x, y = (PLAYER->place.y >> 8) - w->centre.y;
        m.centre = w->centre;
        m.radius = w->radius >> 8;
        m.hit.source = w->owner;
        m.hit.scale = 1024;
        m.hit.direction = direction_of(x, y);
        m.hit.attack = TOUCH_ATTACK;
        FIRST_RESPONSE(40, &m);
        if (WAVE_STAGE == WAVE_BURSTING) {
            int alpha = (128 - (w->radius >> 8)) * 50 >> 6;
            if (alpha <= 0) {
                alpha = 0;
                WAVE_STAGE = WAVE_FADED;
            }
            SET_ALPHA(alpha, 100);
        }
    }
    if (WAVE_STAGE == WAVE_FADED || WAVE_STAGE == WAVE_BEATEN)
        REMOVE_ACTOR(w);
}

// 0803B1DC
int show_wave(const Wave *w) {
    set_disc_radius(w->disc, (uint8_t)(w->radius >> 8));
    return 0;
}

// 0803B1F0
int wave_message(Wave *w, int kind, const Strike *m) {
    if (kind)
        return 0;
    if (m->sender == w)
        return 0;
    if (m->hit.attack->energy != 1 || !wave_touches(w, &m->area) || WAVE_STAGE != WAVE_GROWING)
        return 0;
    if (w->radius > 0) {
        w->radius -= 102; // 102.4 in the cartridge
        if (w->radius < 0)
            w->radius = 0;
    }
    return 1;
}

// 0803B240
void begin_dabura_wave(void *action, Actor *a) {
    (void)action;
    WAVE_STAGE = WAVE_GROWING;
    Rect box;
    HIT_BOX(&box, a);
    Point p = {((box.left + box.right) >> 1) + 2, ((box.top + box.bottom) >> 1) - 17};
    ADD_ACTOR(create_wave(0, &p, a));
}

int wave_is_over(void) { return WAVE_STAGE == WAVE_FADED || WAVE_STAGE == WAVE_BEATEN; }

void *create_wave_action(void) { return new_object(8, TABLE_DaburaWaveAction); }

// 0803B2BA
Condition *create_if_wave_beaten(const Rule *rule, Actor *a) {
    return wrap_action(rule, a, TABLE_IfWaveBeatenCondition);
}
