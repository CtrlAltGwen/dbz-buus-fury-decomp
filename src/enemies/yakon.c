// Mini-Yakon: short radius and leaps.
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
typedef struct {
    int32_t count;
} Animation;

typedef struct {
    uint8_t unknown0[84];
    const Animation *animations[20]; // +54
} Sheet;

typedef struct {
    void *first;
    Actor *actor;
} Commands; // command sequence and its actor

struct Actor {
    uintptr_t methods;         // +000
    int32_t depth;             // +004
    uint8_t flags, pad9[3];    // +008
    uint16_t tile, tile_bytes; // +00C
    uint8_t direction, frame;  // +010
    uint16_t timer;            // +012: images passed in the state
    void *state, *motion;      // +014
    uint8_t unknown1c[0x34];
    const Animation *animation; // +050
    uint8_t unknown54[4];
    const Sheet *sheet; // +058
    uint8_t unknown5c[0x118];
    int16_t offset_x, offset_y; // +174: image shift
    uint8_t unknown178[0x14];
    Commands commands; // +18C
    uint8_t unknown194[12];
    Point place;             // +1A0: in 1/256 of pixel
    int32_t height, heading; // +1A8: flight view; heading: one turn = 256 × 1024
    uint8_t unknown1b0[0x1C];
    int32_t vulnerable; // +1CC
    uint8_t unknown1d0[0x38];
    Point home; // +208: where the enemy was before disappearing
    uint8_t unknown210[4];
    int32_t variables[1]; // +214: context for its programmes
};

typedef struct {
    uint8_t unknown0[22];
    int16_t hp;
} Member; // +16

typedef struct {
    int8_t x, y;
    uint8_t width, height;
    uint32_t attributes; // +4
    const void *pixels;  // +8
} Frame;

typedef struct {
    uint8_t energy, type;
} Attack; // +0: 0 physical stroke, 1 energy

typedef struct {
    uint8_t direction, pad1[3];
    int32_t scale;        // +04: out of 1024
    const Attack *attack; // +08
    const Actor *source;  // +0C
    int32_t critical;     // +10
    uint32_t raw;
    int32_t damage; // +18
} Hit;

// Message 0: A hit on a map area.
typedef struct {
    uint8_t kind, pad1[3];
    Rect area;          // +04
    Hit hit;            // +14
    const void *sender; // +30
} Strike;

// Map display; the first five fields are the flight view.
typedef struct {
    Point eye;             // +00: in 1/1024 of pixel
    int32_t eye_height;    // +08
    int32_t heading, tilt; // +0C: one round = 256 × 1024
    uint8_t unknown14[4];
    Rect camera; // +18: visible part of the map, in pixels
    uint8_t unknown28[0x84];
    const uint32_t *shot_cells; // +AC: free boxes for shooting
} Display;

typedef struct {
    uint32_t unknown0;
    int32_t count;
    void *items[128];
} Manager; // active actors
typedef struct {
    uintptr_t methods;
    void *next;
    Actor *target;
} FaceCommand; // 0804AE70
typedef struct {
    uintptr_t methods;
    Point step;
} HopAction; // 0804C184

// 08028000
typedef struct {
    uintptr_t methods;         // 0804C098
    int32_t depth;             // +04
    uint8_t flags, pad9[3];    // +08
    uint16_t tile, tile_bytes; // +0C
    uint8_t ending, pad11[3];  // +10: 1, it folds
    int32_t clock, shown;      // +14: writings at creation, never read here
    Point tail, screen;        // +1C: in pixels, on the map and on the screen
    Point unit;                // +2C: a pixel in its direction
    int32_t length, direction; // +34
    const Frame *frames;       // +3C: body, head
    Actor *owner;              // +40
} ShortBeam;

typedef struct {
    uintptr_t methods;
    ShortBeam *beam;
} BeamState; // 0804CD3C
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

enum { DOWN, UP, LEFT, RIGHT }; // directions; ^ 1 gives the opposite
#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define PASS_CELLS(a, on) METHOD(SetNumber, a, 72)(a, on) // his own cells no longer bother him
#define FITS_AT(a, p) METHOD(int (*)(void *, const Point *), a, 84)(a, p)
#define MEMBER_OF(a) METHOD(const Member *(*)(void *), a, 128)(a)
#define STATE_IDLE 0
enum { MESSAGE_HIT = 0, MESSAGE_PAUSED_FRAME = 12, MESSAGE_AREA = 33, MESSAGE_CANCEL_BEAM = 38 };
#define DISPLAY ((Display *)RAM_display)
#define PLAYER (*(Actor **)RAM_player)
#define ACTORS ((Manager *)RAM_actors)
#define SINE ((const int32_t *)DATA_sine)                   // 256 values out of 65536
#define SCREEN_AREA ((const Rect *)DATA_screen_area_759510) // {0, 0, 240, 160}
#define ATTACK_LIGHT ((const Attack *)DATA_attacks_6b8088)
#define NO_TILE 0xFFFF
#define TILES(tile) ((MEM_VRAM + 0x10000) + (tile) * 32)
#define SPRITE_TABLE TABLE_TiledSprite // Basic class of objects displayed
#define ROOT_TABLE TABLE_Sprite
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define RELEASE(block) CALL(Void1, ROM_free_block)(block)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define DIVIDE(by, value) CALL(int (*)(int, int), ROM_divide)(by, value)
#define TAKE_TILES(bytes) CALL(int (*)(void *, unsigned), ROM_take_tiles)(ACTORS, bytes)
#define FREE_TILES(tile) CALL(void (*)(void *, unsigned), ROM_free_tiles)(ACTORS, tile)
#define MAKE_ROOM(bytes) CALL(void (*)(void *, unsigned), ROM_make_tile_room)(ACTORS, bytes)
#define LARGEST_FREE() CALL(int (*)(const void *), ROM_largest_free_tiles)(ACTORS)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define REMOVE_ACTOR(o) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, o)
#define BROADCAST(kind, m) CALL(int (*)(void *, int, void *), ROM_broadcast_event)(ACTORS, kind, m)
#define FIRST_RESPONSE(kind, m)                                                                    \
    CALL(int (*)(void *, int, void *), ROM_first_response)(ACTORS, kind, m)
#define TILES_CLEAR(area, cells)                                                                   \
    CALL(int (*)(const Rect *, const uint32_t *), ROM_tiles_clear)(area, cells)
#define ACTOR_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds)(out, a)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_ACTOR_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define SHORT_BEAM_BYTES 128
#define SHORT_BEAM_LENGTH 52
#define SHORT_BEAM_POINTS ((const Point *)DATA_short_beam_points)
#define SHORT_BEAM_ACTION ((void *)RAM_short_beam_action) // 0804B220
#define HOP_SPEED 384                                     // one and a half pixel per image
#define SHORT_BEAM_FRAMES ((const Frame *)DATA_short_beam_frames)
#define SHORT_BEAM_UNITS ((const Point *)DATA_short_beam_units)
ShortBeam *create_short_beam(ShortBeam *b, const Point *place, int direction, Actor *owner);
ALWAYS int distance(int v) { return v < 0 ? -v : v; }

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

ALWAYS Point ground_centre(const Actor *a) {
    Rect r;
    ACTOR_BOUNDS(&r, a);
    return centre(&r);
}

// Difference between the ground-level environments, in pixels: from `a` to `to`.
ALWAYS Point gap_to(const Actor *to, const Actor *a) {
    Point goal = ground_centre(to), own = ground_centre(a);
    return (Point){goal.x - own.x, goal.y - own.y};
}

ALWAYS int overlap(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

ALWAYS Rect around(Point p, int reach) {
    return (Rect){p.x - reach, p.y - reach, p.x + reach, p.y + reach};
}

ALWAYS int is_active(const void *object) {
    for (int i = 0; i < ACTORS->count; i++)
        if (ACTORS->items[i] == object)
            return 1;
    return 0;
}

// Point next to the actor, in pixels, according to his direction.
ALWAYS Point beside(const Actor *a, const Point *offsets) {
    const Point *o = &offsets[a->direction];
    return (Point){(a->place.x >> 8) + o->x, (a->place.y >> 8) + o->y};
}

ALWAYS void start_state(Actor *a) {
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
}

ALWAYS int try_place(Actor *a, int x, int y) {
    Point p = {x, y};
    if (!FITS_AT(a, &p))
        return 0;
    a->place = p;
    return 1;
}

// One step, if the place is free.
ALWAYS void step_by(Actor *a, int dx, int dy) {
    PASS_CELLS(a, 1);
    try_place(a, a->place.x + dx, a->place.y + dy);
    PASS_CELLS(a, 0);
}

ALWAYS void begin_facing_player(FaceCommand *look, Actor *a) {
    *look = (FaceCommand){TABLE_FaceActorCommand, 0, PLAYER};
    CALL(void (*)(FaceCommand *, Commands *), ROM_tick_face_actor)(look, a ? &a->commands : 0);
}

ALWAYS void end_facing(FaceCommand *look) { // destruction of local control
    look->methods = TABLE_Command;
    if (look->next)
        METHOD(SetNumber, look->next, 0)(look->next, 1);
}

// Two or three words whose creation fills only the table.
ALWAYS void *new_action(unsigned bytes, uintptr_t methods) {
    uintptr_t *action = ALLOCATE(bytes);
    if (action)
        *action = methods;
    return action;
}

// Sixteen images on the ground, then sixteen in the air, up to eight pixels. The counter advances
// by eight per image, up to 256.
ALWAYS int bounce_image(Actor *a) {
    int t = a->timer;
    a->frame = 0;
    if (t >= 128) {
        t -= 128;
        a->offset_y = -SINE[t & 255] >> 13;
        a->frame = t < 64 ? 1 : 2;
    }
    return a->timer = a->timer + 8;
}

// Not to the player, `speed` 1/256 pixel on the longest axis; it will be cut off. The enemy turns
// his back on the player.
ALWAYS void aim_away(HopAction *k, Actor *a, int speed) {
    Point d = gap_to(PLAYER, a);
    int longest;
    if (distance(d.x) > distance(d.y)) {
        longest = distance(d.x);
        a->direction = d.x > 0 ? LEFT : RIGHT;
    } else {
        longest = distance(d.y);
        a->direction = d.y > 0 ? UP : DOWN;
    }
    if (!longest)
        longest = 1;
    int x = (d.x << 8) * speed >> 8, y = (d.y << 8) * speed >> 8;
    k->step.x = DIVIDE(longest << 8, x << 8);
    k->step.y = DIVIDE(longest << 8, y << 8);
}

// If the step is blocked, try at full speed on one axis and then on the other.
ALWAYS void move_away(const HopAction *k, Actor *a, int speed) {
    int x = a->place.x - k->step.x, y = a->place.y - k->step.y;
    PASS_CELLS(a, 1);
    if (!try_place(a, x, y) &&
        !try_place(a, a->place.x - (k->step.x < 0 ? -speed : speed), a->place.y))
        try_place(a, a->place.x, a->place.y - (k->step.y < 0 ? -speed : speed));
    PASS_CELLS(a, 0);
}

ALWAYS int reserve_tiles(unsigned bytes) {
    int tile = TAKE_TILES(bytes);
    if (tile == -1) {
        MAKE_ROOM(bytes);
        tile = TAKE_TILES(bytes);
    }
    return tile;
}

ALWAYS Point beam_tip(const ShortBeam *b) {
    return (Point){b->tail.x + b->unit.x * b->length, b->tail.y + b->unit.y * b->length};
}

// 08035070
void enter_beam_state(BeamState *s, Actor *a) {
    (void)s;
    start_state(a);
}

// 0803507C
void tick_beam_state(BeamState *s, Actor *a) {
    int t = ++a->timer;
    if (t < 16) {
        a->frame = t >> 3;
    } else if (t == 16) {
        a->frame = 2;
        if (LARGEST_FREE() < 192)
            return;
        Point at = beside(a, SHORT_BEAM_POINTS);
        s->beam = create_short_beam(0, &at, a->direction, a);
        ADD_ACTOR(s->beam);
    } else if (!is_active(s->beam)) {
        CHANGE_STATE(a, STATE_IDLE);
    }
}

// 08035138
void delete_beam_state(BeamState *s) {
    if (is_active(s->beam))
        FIRST_RESPONSE(MESSAGE_CANCEL_BEAM, s->beam);
    RELEASE(s);
}

// 0803516E
void start_short_beam(void *action, Actor *a) {
    (void)action;
    if (MEMBER_OF(PLAYER)->hp <= 0 || !PLAYER->vulnerable)
        return;
    FaceCommand look;
    begin_facing_player(&look, a);
    BeamState *s = ALLOCATE(sizeof *s);
    if (s)
        s->methods = TABLE_ShortBeamState;
    SET_ANIMATION(a, 4);
    SET_ACTOR_STATE(a, s);
    end_facing(&look);
}

// 080351EE
int short_beam_done(void *action, const Actor *a) {
    (void)action;
    return a->sheet->animations[4] != a->animation;
}

// 08035204.
void *shared_short_beam(void) { return SHORT_BEAM_ACTION; }

// 08035220
void enter_yakon_hop(void *state, Actor *a) {
    (void)state;
    start_state(a);
}

// 0803522C
void tick_yakon_hop(void *state, Actor *a) {
    (void)state;
    if (bounce_image(a) == 256)
        a->timer = 0;
}

// 08035274
int tick_align_hop(HopAction *k, Actor *a) {
    if (!PLAYER)
        return 0;
    if (a->timer == 0) {
        Point d = gap_to(PLAYER, a);
        int wide = distance(d.x), tall = distance(d.y);
        k->step = (Point){0, 0};
        if (wide > tall) {
            if (tall < 8) {
                CHANGE_STATE(a, STATE_IDLE);
                a->direction = d.x > 0 ? RIGHT : LEFT;
                return 1;
            }
            a->direction = d.y > 0 ? DOWN : UP;
            k->step.y = d.y > 0 ? HOP_SPEED : -HOP_SPEED;
        } else {
            if (wide < 8) {
                CHANGE_STATE(a, STATE_IDLE);
                a->direction = d.y > 0 ? DOWN : UP;
                return 1;
            }
            a->direction = d.x > 0 ? RIGHT : LEFT;
            k->step.x = d.x > 0 ? HOP_SPEED : -HOP_SPEED;
        }
    }
    if (a->timer > 128)
        step_by(a, k->step.x, k->step.y);
    return 0;
}

// 080353D0.
void *create_align_hop(void) { return new_action(sizeof(HopAction), TABLE_AlignHopAction); }

// 080353E2
int tick_fast_hop_away(HopAction *k, Actor *a) {
    if (!PLAYER)
        return 1;
    if (a->timer == 0)
        aim_away(k, a, HOP_SPEED);
    move_away(k, a, HOP_SPEED);
    return 0;
}

// 080355D4
void *create_fast_hop_away(void) { return new_action(sizeof(HopAction), TABLE_FastHopAwayAction); }

// 080355EC
ShortBeam *create_short_beam(ShortBeam *b, const Point *place, int direction, Actor *owner) {
    if (!b && !(b = ALLOCATE(sizeof *b)))
        return 0;
    b->methods = SPRITE_TABLE;
    b->tile_bytes = SHORT_BEAM_BYTES;
    b->tile = reserve_tiles(SHORT_BEAM_BYTES);
    b->methods = TABLE_ShortBeam;
    b->flags = 56;
    b->depth = direction == DOWN ? place->y + 44 : place->y;
    b->owner = owner;
    b->clock = 0;
    b->ending = 0;
    b->length = 8;
    b->shown = -1;
    b->direction = direction;
    b->tail = *place;
    b->frames = SHORT_BEAM_FRAMES + 2 * direction;
    b->unit = SHORT_BEAM_UNITS[direction];
    COPY(TILES(b->tile), b->frames[0].pixels, 64);
    COPY(TILES(b->tile) + 64, b->frames[1].pixels, 64);
    return b;
}

// 080356B2
void destroy_short_beam(ShortBeam *b, int release) {
    b->methods = SPRITE_TABLE;
    if (b->tile != NO_TILE)
        FREE_TILES(b->tile);
    b->methods = ROOT_TABLE;
    if (release)
        RELEASE(b);
}

// 080356DC
void tick_short_beam(ShortBeam *b, int hits) {
    if (b->ending == 1) {
        b->length -= 4;
        if (b->length <= 0)
            REMOVE_ACTOR(b);
        return;
    }
    if (b->ending || !hits)
        return;
    Strike m;
    m.hit.source = b->owner;
    m.hit.direction = b->direction;
    m.hit.attack = ATTACK_LIGHT;
    m.hit.scale = 1024;
    m.kind = 0;
    m.sender = b;
    m.area = around(beam_tip(b), 8);
    if (TILES_CLEAR(&m.area, DISPLAY->shot_cells) && !BROADCAST(MESSAGE_HIT, &m) &&
        b->length < SHORT_BEAM_LENGTH)
        b->length += 4;
    else
        b->ending = 1;
}

// 08035796
void update_short_beam(ShortBeam *b) { CHANGE_STATE(b, 1); }

// 080357A6
int project_short_beam(ShortBeam *b) {
    b->screen = (Point){b->tail.x - DISPLAY->camera.left, b->tail.y - DISPLAY->camera.top};
    return 1;
}

// 080357D2
void draw_short_beam_part(const ShortBeam *b, int part, uint32_t **cursor, int tile,
                          const Point *offset) {
    const Frame *f = &b->frames[part];
    int x = b->screen.x + f->x + offset->x, y = b->screen.y + f->y + offset->y;
    if (x >= SCREEN_AREA->right || SCREEN_AREA->left >= x + f->width || y >= SCREEN_AREA->bottom ||
        SCREEN_AREA->top >= y + f->height)
        return;
    uint32_t *o = *cursor;
    o[0] = (f->attributes & 0xFE00FF00) | (uint32_t)x << 23 >> 7 | (uint8_t)y;
    o[1] = (o[1] & ~0xFFFu) | (b->flags >> 4 & 3) << 10 | ((b->tile + tile) & 1023);
    *cursor = o + 2;
}

// 080358A4
int draw_short_beam(const ShortBeam *b, uint32_t **cursor) {
    uint32_t *sprites = *cursor;
    Point tip = {b->unit.x * b->length, b->unit.y * b->length};
    draw_short_beam_part(b, 1, &sprites, 2, &tip);
    for (int i = 0; i < b->length - 1; i += 8) {
        Point at = {b->unit.x * i, b->unit.y * i};
        draw_short_beam_part(b, 0, &sprites, 0, &at);
    }
    *cursor = sprites;
    return 0;
}

// 08035914
int short_beam_message(ShortBeam *b, int kind, const void *message) {
    switch (kind) {
    case MESSAGE_HIT: {
        const Strike *m = message;
        if (m->sender == b || m->hit.direction != (b->direction ^ 1))
            return 0;
        Rect head = around(beam_tip(b), 12);
        return overlap(&m->area, &head);
    }
    case MESSAGE_PAUSED_FRAME:
        CHANGE_STATE(b, 0);
        return 0;
    case MESSAGE_CANCEL_BEAM:
        if (message != b)
            return 0;
        REMOVE_ACTOR(b);
        return 1;
    }
    return 0;
}

// 080359C2
int ask_short_beam(const ShortBeam *b, int question) {
    (void)b;
    return question >= 3;
}
