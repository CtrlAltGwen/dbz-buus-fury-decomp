// Enemy beam attacks.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Beam Beam;
typedef struct Display Display;
typedef struct Hit Hit;
typedef struct Manager Manager;
typedef struct Rule Rule;

typedef struct {
    void *first;
    Actor *actor;
} Commands; // command sequence and its actor
typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int32_t count;
} Animation;

typedef struct {
    uint8_t animation_count;
    uint8_t unknown1[83];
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
    uint8_t unknown28[28];
    const uint8_t *remap; // +56: color conversion
    uint8_t unknown60[20];
    const Animation *animation; // +80
    uint8_t unknown84[4];
    const Sheet *sheet; // +88: chart
    uint8_t unknown92[280];
    int16_t offset_x; // +372: image shift
    int16_t offset_y; // +374: image shift
    uint8_t unknown376[8];
    int32_t rotation; // +384
    uint8_t unknown388[8];
    union {
        Commands commands;          // +396
        uint8_t commands_bytes8[8]; // +396
    };
    uint8_t unknown404[12];
    Point place;             // +416: in 1/256 of pixel
    int32_t height;          // +424
    int32_t heading;         // +428
    uint16_t strength;       // +432
    uint16_t power;          // +434
    uint16_t defense;        // +436
    uint16_t energy_defense; // +438
    uint8_t unknown440[20];
    int32_t vulnerable; // +460
    uint8_t unknown464[20];
    int32_t step;  // +484: number of rules set, increase and compare
    int32_t mark1; // +488: images of the clock; +1E8 is placed at the creation
    int32_t mark2; // +492: images of the clock; +1E8 is placed at the creation
    uint8_t unknown496[36];
    int32_t context[4]; // +532: variables specific to the game's programs
};
_Static_assert(sizeof(Actor) == 548, "Actor");

typedef struct {
    uint8_t energy, type;
} Attack; // +0: 0 physical stroke, 1 energy

struct Hit {
    uint8_t direction; // +0
    uint8_t unknown1[3];
    int32_t scale;        // +4: out of 1024
    const Attack *attack; // +8
    void *source;         // +12
    int32_t critical;     // +16
    uint32_t raw;         // +20
    int32_t damage;       // +24: in 1/1024 of life point
};
_Static_assert(sizeof(Hit) == 28, "Hit");

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

struct Display {
    int32_t x; // +0
    int32_t y; // +4
    uint8_t unknown8[16];
    Rect camera; // +24
    uint8_t unknown40[28];
    int32_t matrix[4]; // +68: out of 1024
    uint8_t unknown84[60];
    int32_t flying; // +144
    uint8_t unknown148[24];
    const uint32_t *shot_cells; // +172: free boxes for shooting
};
_Static_assert(sizeof(Display) == 176, "Display");

struct Manager {
    uint8_t unknown0[4];
    int32_t count;    // +4: active actors
    void *items[128]; // +8: active actors
};
_Static_assert(sizeof(Manager) == 520, "Manager");

typedef void (*Void1)(void *);
typedef void (*SetNumber)(void *, int);

typedef struct {
    Actor actor;
    uint8_t unknown224[12];
    uint16_t last_arrow, pad232; // +230: last arrow pressed
    int32_t last_arrow_time;     // +234
    int32_t walk_speed;          // +238: in 1/256 of pixel per image
} Player;

typedef struct {
    uintptr_t methods;
} State;

typedef struct {
    int8_t x, y;
    uint8_t width, height;
    uint32_t attributes; // +4
    const void *pixels;  // +8
} Frame;

// Message 0: A hit on a map area.
typedef struct {
    uint8_t kind, pad1[3]; // 0, 1 or 2: which can be affected
    Rect area;             // +04
    Hit hit;               // +14
    void *sender;          // +30
} Strike;

// Ray who turns the player into a sweet.
typedef struct {
    uintptr_t methods;         // +00
    int32_t depth;             // +04
    uint8_t flags, pad9[3];    // +08
    uint16_t tile, tile_bytes; // +0C
    uint8_t ending, pad11[3];  // +10
    int32_t clock, shown;      // +14: images played; image uploaded, -1: none
    int32_t age;               // +1C: motion images, not more than 240
    Point tail;                // +20
    Point start;               // +28: writes once, never read again here
    Point screen;              // +30: the tail, on screen
    Point unit;                // +38
    int32_t length;            // +40
    int32_t direction;         // +44
    const Frame *frames;       // +48: tail (2 images), body, head (2 images)
    Actor *owner;              // +4C
} CandyBeam;

// Energy Ray: the same thing, shorter and without animation.
typedef struct {
    uintptr_t methods;         // +00
    int32_t depth;             // +04
    uint8_t flags, pad9[3];    // +08
    uint16_t tile, tile_bytes; // +0C
    uint8_t ending, pad11[3];  // +10
    int32_t clock, shown;      // +14: writings at creation, never read here
    Point tail;                // +1C
    Point screen;              // +24
    Point unit;                // +2C
    int32_t length;            // +34
    int32_t direction;         // +38
    const Frame *frames;       // +3C: body, head
    Actor *owner;              // +40
} EnergyBeam;

typedef struct {
    uintptr_t methods;           // 08049C98
    int32_t depth;               // +04
    uint8_t flags, pad9[3];      // +08
    uint16_t tile, tile_bytes;   // +0C
    uint8_t ending, pad11[3];    // +10
    int32_t clock, shown;        // +14: image clock, image uploaded
    int32_t age;                 // +1C
    Point place, origin, screen; // +20: in pixels; origin no longer serves after creation
    Point step;                  // +38
    int32_t length, direction;   // +40
    const Frame *frames;         // +48: two images of the tip, then the body
    Actor *owner;                // +4C
} Ray;

typedef int (*AskNumber)(void *, int);

typedef struct {
    uint8_t unknown0[0x610];
    struct {
        int32_t count;
        void *items[32];
    } requests; // +610
} ManagerA;

typedef struct {
    uintptr_t methods;
    void *next;
    Actor *target;
} FaceCommand; // 0804AE70

struct Rule {
    void *(*create)(const Rule *, Actor *);
    int (*receive)(const Rule *, Actor *, const Hit *);
    void (*finish)(const Rule *, Actor *, const Hit *);
    union { // +0C
        int32_t value;
        const Rule *child;
        const void *script;
        uint8_t code[4]; // program of the stack machine, which continues after
    };
    int32_t event; // +10
};

typedef struct {
    uintptr_t methods;
    void *action;   // +4
    int32_t active; // +8: action entered; set to 0 when entering (080342A8)
} Condition;

typedef struct {
    uintptr_t methods;                    // 0804C690
    int32_t unknown4, unknown8, unknownC; // +8 is not written here
    Beam *beam;                           // +10
    const Rule *rule;                     // +14: never read here
} KindBeamState;

typedef struct {
    uintptr_t methods;
    const Rule *rule;
    KindBeamState *state;
} KindBeamAction; // 0804A6C0
typedef struct {
    Point offset;
    int32_t flags;
} BeamCharge;
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

enum { DOWN, UP, LEFT, RIGHT }; // directions; ^ 1 gives the opposite
#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
enum {
    MESSAGE_HIT = 0,
    MESSAGE_RETAKE_TILES = 11,
    MESSAGE_PAUSED_FRAME = 12,
    MESSAGE_CANCEL_BEAM = 38
};
#define DISPLAY ((const Display *)RAM_display)
#define ACTORS ((void *)RAM_actors)
#define PLAYER (*(Player **)RAM_player)
#define CANDY_TIME                                                                                 \
    (*(volatile int32_t *)RAM_candy_time) // images that remain in the form of sweetness
#define TILES(tile) ((MEM_VRAM + 0x10000) + (tile) * 32)
#define NO_TILE 0xFFFF
#define SPRITE_TABLE TABLE_TiledSprite
#define ROOT_TABLE TABLE_Sprite
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define RELEASE(block) CALL(Void1, ROM_free_block)(block)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)((uintptr_t)(to), from, bytes)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define TAKE_TILES(bytes) CALL(int (*)(void *, unsigned), ROM_take_tiles)(ACTORS, bytes)
#define FREE_TILES(tile) CALL(void (*)(void *, unsigned), ROM_free_tiles)(ACTORS, tile)
#define MAKE_ROOM(bytes) CALL(void (*)(void *, unsigned), ROM_make_tile_room)(ACTORS, bytes)
#define REMOVE_ACTOR(o) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, o)
#define BROADCAST(kind, m) CALL(int (*)(void *, int, void *), ROM_broadcast_event)(ACTORS, kind, m)
#define TILES_CLEAR(area, cells)                                                                   \
    CALL(int (*)(const Rect *, const uint32_t *), ROM_tiles_clear)(area, cells)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_ACTOR_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define CHANGE_SHEET(a, sheet) CALL(void (*)(Actor *, const void *), ROM_change_sheet)(a, sheet)
#define FIND_SHEET(n) CALL(const void *(*)(int), ROM_actor_sheet)(n)
#define CANDY_SHEET 54
#define CANDY_FRAMES 300
#define CANDY_IDLE TABLE_CandyIdleState
#define CANDY_UNITS ((const Point *)DATA_candy_units)   // one pixel in each direction
#define ENERGY_UNITS ((const Point *)DATA_energy_units) // the same values
#define SCREEN_AREA                                                                                \
    ((const Rect *)DATA_screen_area_74eab4) // {0, 0, 240, 160} (repeated in 0874EAEC)
#define CANDY_LENGTH 64
#define ENERGY_LENGTH 80
#define BEAM_BYTES 192
#define EFFECTS RAM_sound_effects // 03003898 + 0x5C4
#define OBJECT_TILES (MEM_VRAM + 0x10000)
#define SOUND(n) (DATA_sound + 12 * (n))
#define UNIT_STEPS ((const Point *)DATA_directions_07268c) // one step of 1 in each direction
#define DEAD_TABLE TABLE_Sprite
#define PLAY(n)                                                                                    \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, SOUND(n), 64, 0)
#define LARGEST_FREE() CALL(int (*)(const void *), ROM_largest_free_tiles)(ACTORS)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define RAY_BYTES 128
#define RAY_FRAMES ((const Frame *)DATA_ray_frames) // three per direction
#define RAY_ATTACK ((const void *)DATA_energy_attack)
#define RAY_BURST ((const Frame *)DATA_flash_frames)
#define SCREEN_AREA_B ((const Rect *)DATA_screen_area_7502ac) // 0, 0, 240, 160
#define NO_OFFSET ((const Point *)DATA_no_offset)             // 0, 0
#define CREATE_FLASH                                                                               \
    CALL(void *(*)(void *, const Point *, const Frame *, int, int, int, int), ROM_create_flash)
#define IN_STATE(a, n) METHOD(AskNumber, a, 52)(a, n)
#define STATE_IDLE 0
enum {
    ANIMATION_BEAM = 3,
    ANIMATION_LOB = 4,
    ANIMATION_BITTEN = 9,
    ANIMATION_BITE = 18,
    ANIMATION_LOBBING = 19
};
#define PLAYER_B (*(Actor **)RAM_player)
#define ACTOR_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds)(out, a)
#define FACE_ACTOR(command, list) CALL(int (*)(void *, void *), ROM_tick_face_actor)(command, list)
#define CREATE_BEAM                                                                                \
    CALL(Beam *(*)(Beam *, const Point *, int, const Actor *, const void *), ROM_create_beam)
#define FIRE_BEAM(b, direction, from)                                                              \
    CALL(void (*)(Beam *, int, const Point *), ROM_fire_beam)(b, direction, from)
#define END_BEAM(b) CALL(void (*)(Beam *), ROM_end_beam)(b)
#define BEAM_CHARGES ((const BeamCharge *)DATA_beam_charges) // by direction, from enemy's place
#define BEAM_MUZZLES ((const Point *)DATA_beam_muzzles)
#define BEAM_KIND ((const void *)DATA_beam_kind) // a Kamehameha, after the place in the table

ALWAYS int overlap(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

ALWAYS Rect around(Point p, int reach) {
    return (Rect){p.x - reach, p.y - reach, p.x + reach, p.y + reach};
}

static void reserve_tiles(uint16_t *tile, unsigned bytes) {
    int got = TAKE_TILES(bytes);
    if (got == -1) {
        MAKE_ROOM(bytes);
        got = TAKE_TILES(bytes);
    }
    *tile = got;
}

ALWAYS void candy_stands(Actor *a) {
    State *s = ALLOCATE(sizeof *s);
    if (s)
        s->methods = CANDY_IDLE;
    SET_ANIMATION(a, 0);
    SET_ACTOR_STATE(a, s);
}

ALWAYS Point beam_tip(const Point *tail, const Point *unit, int length) {
    return (Point){tail->x + unit->x * length, tail->y + unit->y * length};
}

ALWAYS void strike_with(Strike *m, void *beam, Point tip, int direction, int scale,
                        const Attack *attack, Actor *owner) {
    m->sender = beam;
    m->kind = 0;
    m->area = around(tip, 8);
    m->hit.source = owner;
    m->hit.direction = direction;
    m->hit.attack = attack;
    m->hit.scale = scale;
}

// Another ray comes in front and covers the head of the latter.
ALWAYS int beams_meet(const Strike *m, const void *beam, int direction, Point tip) {
    if (m->sender == beam || m->hit.direction != (direction ^ 1))
        return 0;
    Rect head = around(tip, 12);
    return overlap(&m->area, &head);
}

ALWAYS void draw_beam_piece(const Frame *f, const Point *at, const Point *offset, unsigned flags,
                            unsigned tile, uint32_t **cursor) {
    int x = at->x + f->x + offset->x, y = at->y + f->y + offset->y;
    if (x >= SCREEN_AREA->right || SCREEN_AREA->left >= x + f->width || y >= SCREEN_AREA->bottom ||
        SCREEN_AREA->top >= y + f->height)
        return;
    uint32_t *o = *cursor;
    o[0] = (f->attributes & 0xFE00FF00) | (uint32_t)x << 23 >> 7 | (uint8_t)y;
    o[1] = (o[1] & ~0xFFFu) | (flags >> 4 & 3) << 10 | (tile & 1023);
    *cursor = o + 2;
}

ALWAYS void become_candy(void) {
    CHANGE_SHEET(&PLAYER->actor, FIND_SHEET(CANDY_SHEET));
    candy_stands(&PLAYER->actor);
    int look = RANDOM_BELOW(3);
    PLAYER->actor.frame = look;
    CANDY_TIME = CANDY_FRAMES;
}

// S'elongation, then move; a wall, a shot or 240 images stop.
ALWAYS void extend_candy_beam(CandyBeam *b, int hits) {
    Point tip = beam_tip(&b->tail, &b->unit, b->length);
    if (hits && b->owner) {
        Strike m;
        strike_with(&m, b, tip, b->direction, 0, (const Attack *)DATA_energy_attack, b->owner);
        if (!TILES_CLEAR(&m.area, DISPLAY->shot_cells)) {
            b->ending = 1;
            return;
        }
        if (BROADCAST(MESSAGE_HIT, &m)) {
            become_candy();
            b->ending = 1;
            return;
        }
    } else {
        Rect area = around(tip, 8);
        if (!TILES_CLEAR(&area, DISPLAY->shot_cells)) {
            b->ending = 1;
            return;
        }
    }
    if (b->length < CANDY_LENGTH) {
        b->length += 4;
    } else {
        b->tail.x += b->unit.x * 4;
        b->tail.y += b->unit.y * 4;
    }
    if (++b->age > 240)
        b->ending = 1;
}

ALWAYS Point pixels(const Point *place) { return (Point){place->x >> 8, place->y >> 8}; }

ALWAYS void upload_energy_beam(const EnergyBeam *b) {
    COPY(TILES(b->tile), b->frames[0].pixels, 64);
    COPY(TILES(b->tile) + 64, b->frames[1].pixels, 128);
}

ALWAYS int smaller(int a, int b) { return a < b ? a : b; }
ALWAYS int larger(int a, int b) { return a > b ? a : b; }

ALWAYS int on_view(const Rect *box, const Rect *view) {
    return box->left < view->right && view->left < box->right && box->top < view->bottom &&
           view->top < box->bottom;
}

ALWAYS uintptr_t tile_address(int tile) { return OBJECT_TILES + tile * 32; }

// Tiles of an object: if the space is missing, the manager releases it first.
ALWAYS int reserve_tiles_b(unsigned bytes) {
    int tile = TAKE_TILES(bytes);
    if (tile == -1) {
        MAKE_ROOM(bytes);
        tile = TAKE_TILES(bytes);
    }
    return tile;
}

// Adds a song to the list of display; the input rotation bits do not change.
ALWAYS void put_sprite(uint32_t **cursor, uint32_t attributes, int x, int y, int tile,
                       int priority) {
    uint32_t *o = *cursor;
    o[0] = (attributes & 0xFE00FF00) | (x & 0x1FF) << 16 | (y & 0xFF);
    o[1] = (o[1] & ~0xFFFu) | (tile & 0x3FF) | priority << 10;
    *cursor = o + 2;
}

ALWAYS Point ray_tip(const Ray *r) {
    return (Point){r->place.x + r->step.x * r->length, r->place.y + r->step.y * r->length};
}

ALWAYS void move_ray(Ray *r) {
    r->place.x += r->step.x * 4;
    r->place.y += r->step.y * 4;
}

ALWAYS int magnitude(int v) { return v < 0 ? -v : v; }

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

// From the middle of an actor's grip to that of the player, in pixels.
ALWAYS Point way_to_player(const Actor *a) {
    Rect r;
    ACTOR_BOUNDS(&r, PLAYER_B);
    Point player = centre(&r);
    ACTOR_BOUNDS(&r, a);
    Point own = centre(&r);
    return (Point){player.x - own.x, player.y - own.y};
}

ALWAYS void face_player(FaceCommand *face, Actor *a) {
    *face = (FaceCommand){TABLE_FaceActorCommand, 0, PLAYER_B};
    FACE_ACTOR(face, a ? a->commands_bytes8 : 0);
}

ALWAYS void drop_face_command(FaceCommand *face) {
    face->methods = TABLE_Command;
    if (face->next)
        METHOD(SetNumber, face->next, 0)(face->next, 1);
}

ALWAYS void *new_condition(uintptr_t methods, const Rule *rule, Actor *a) {
    void *action = rule->child->create(rule->child, a);
    Condition *c = ALLOCATE(sizeof *c);
    if (c) {
        c->methods = methods;
        c->action = action;
    }
    return c;
}

ALWAYS KindBeamState *init_kind_beam(KindBeamState *s, const Rule *rule) {
    s->unknownC = 0;
    s->unknown4 = 0;
    s->methods = TABLE_KindBeamState;
    s->rule = rule;
    s->beam = 0;
    return s;
}

// 080286D4
CandyBeam *create_candy_beam(CandyBeam *b, const Point *place, int direction, Actor *owner) {
    if (!b && !(b = ALLOCATE(sizeof *b)))
        return 0;
    b->methods = SPRITE_TABLE;
    b->tile_bytes = BEAM_BYTES;
    reserve_tiles(&b->tile, BEAM_BYTES);
    b->methods = TABLE_CandyBeam;
    b->start = *place;
    b->age = 0;
    b->flags = 56;
    b->depth = direction == DOWN ? place->y + 44 : place->y;
    b->owner = owner;
    b->clock = 0;
    b->ending = 0;
    b->length = 8;
    b->shown = -1;
    b->direction = direction;
    b->start = *place;
    b->tail = *place;
    b->frames = (const Frame *)DATA_effet_effet_0874ed7c_0 + 5 * direction;
    b->unit = CANDY_UNITS[direction];
    return b;
}

// 08028782
void destroy_candy_beam(CandyBeam *b, int release) {
    b->methods = SPRITE_TABLE;
    if (b->tile != NO_TILE)
        FREE_TILES(b->tile);
    b->methods = ROOT_TABLE;
    if (release)
        RELEASE(b);
}

// 080287AC
void tick_candy_beam(CandyBeam *b, int hits) {
    if (b->ending == 0) {
        extend_candy_beam(b, hits);
    } else if (b->ending == 1) {
        b->tail.x += b->unit.x * 4;
        b->tail.y += b->unit.y * 4;
        b->length -= 4;
        if (b->length <= 0) {
            REMOVE_ACTOR(b);
            return;
        }
    }
    int frame = ++b->clock >> 2;
    if (b->shown == frame)
        return;
    b->shown = frame;
    frame &= 1;
    COPY(TILES(b->tile), b->frames[frame].pixels, 64);
    COPY(TILES(b->tile) + 64, b->frames[2].pixels, 64);
    COPY(TILES(b->tile) + 128, b->frames[3 + frame].pixels, 64);
}

// 080289E8
void update_candy_beam(CandyBeam *b) { CHANGE_STATE(b, 1); }

// 080289F8
int project_candy_beam(CandyBeam *b) {
    b->screen = (Point){b->tail.x - DISPLAY->camera.left, b->tail.y - DISPLAY->camera.top};
    return 1;
}

// 08028A24
void draw_candy_beam_part(const CandyBeam *b, int part, uint32_t **cursor, int tile,
                          const Point *offset) {
    draw_beam_piece(&b->frames[part], &b->screen, offset, b->flags, b->tile + tile, cursor);
}

// 08028AD2
int draw_candy_beam(CandyBeam *b, uint32_t **cursor) {
    uint32_t *sprites = *cursor;
    if (b->length < CANDY_LENGTH)
        draw_candy_beam_part(b, 0, &sprites, 0, (const Point *)DATA_in_draw_candy_beam); // {0, 0}
    Point tip = {b->unit.x * b->length, b->unit.y * b->length};
    draw_candy_beam_part(b, 3, &sprites, 4, &tip);
    for (int i = 0; i < b->length - 1; i += 8) {
        Point at = {b->unit.x * i, b->unit.y * i};
        draw_candy_beam_part(b, 2, &sprites, 2, &at);
    }
    *cursor = sprites;
    return 0;
}

// 08028B5A
int candy_beam_message(CandyBeam *b, int kind, const Strike *m) {
    if (kind == MESSAGE_HIT)
        return beams_meet(m, b, b->direction, beam_tip(&b->tail, &b->unit, b->length));
    if (kind == MESSAGE_PAUSED_FRAME)
        CHANGE_STATE(b, 0);
    return 0;
}

// 08028BEE
int ask_candy_beam(const CandyBeam *b, int question) {
    (void)b;
    return question >= 3;
}

// 08028C04.
EnergyBeam *create_energy_beam(EnergyBeam *b, const Point *place, int direction, Actor *owner) {
    if (!b && !(b = ALLOCATE(sizeof *b)))
        return 0;
    b->methods = SPRITE_TABLE;
    b->tile_bytes = BEAM_BYTES;
    reserve_tiles(&b->tile, BEAM_BYTES);
    b->methods = TABLE_EnergyBeam;
    b->flags = 56;
    b->depth = direction == DOWN ? place->y + 44 : place->y;
    b->owner = owner;
    b->clock = 0;
    b->ending = 0;
    b->length = 8;
    b->shown = -1;
    b->direction = direction;
    b->tail = *place;
    b->frames = (const Frame *)DATA_effet_effet_0874efec_0 + 2 * direction;
    b->unit = ENERGY_UNITS[direction];
    upload_energy_beam(b);
    return b;
}

// 08028CCA
__attribute__((noipa)) void destroy_energy_beam(EnergyBeam *b, int release) {
    b->methods = SPRITE_TABLE;
    if (b->tile != NO_TILE)
        FREE_TILES(b->tile);
    b->methods = ROOT_TABLE;
    if (release)
        RELEASE(b);
}

// 08028CF4
void tick_energy_beam(EnergyBeam *b, int hits) {
    if (b->ending == 1) {
        b->length -= 4;
        if (b->length <= 0)
            REMOVE_ACTOR(b);
        return;
    }
    if (b->ending || !hits)
        return;
    Strike m;
    strike_with(&m, b, beam_tip(&b->tail, &b->unit, b->length), b->direction, 1024,
                (const Attack *)DATA_attacks_6b8088, b->owner);
    if (TILES_CLEAR(&m.area, DISPLAY->shot_cells) && !BROADCAST(MESSAGE_HIT, &m) &&
        b->length < ENERGY_LENGTH)
        b->length += 4;
    else
        b->ending = 1;
}

// 08028DAE
__attribute__((noipa)) void update_energy_beam(EnergyBeam *b) { CHANGE_STATE(b, 1); }

// 08028DBE
int project_energy_beam(EnergyBeam *b) {
    b->screen = (Point){b->tail.x - DISPLAY->camera.left, b->tail.y - DISPLAY->camera.top};
    return 1;
}

// 08028DEA.
void draw_energy_beam_part(const EnergyBeam *b, int part, uint32_t **cursor, int tile,
                           const Point *offset) {
    draw_beam_piece(&b->frames[part], &b->screen, offset, b->flags, b->tile + tile, cursor);
}

// 08028EBC
int draw_energy_beam(EnergyBeam *b, uint32_t **cursor) {
    uint32_t *sprites = *cursor;
    Point tip = {b->unit.x * b->length, b->unit.y * b->length};
    draw_energy_beam_part(b, 1, &sprites, 2, &tip);
    for (int i = 0; i < b->length - 1; i += 8) {
        Point at = {b->unit.x * i, b->unit.y * i};
        draw_energy_beam_part(b, 0, &sprites, 0, &at);
    }
    *cursor = sprites;
    return 0;
}

// 08028F2C
int energy_beam_message(EnergyBeam *b, int kind, const Strike *m) {
    switch (kind) {
    case MESSAGE_HIT:
        return beams_meet(m, b, b->direction, beam_tip(&b->tail, &b->unit, b->length));
    case MESSAGE_RETAKE_TILES:
        upload_energy_beam(b);
        return 0;
    case MESSAGE_PAUSED_FRAME:
        CHANGE_STATE(b, 0);
        return 0;
    case MESSAGE_CANCEL_BEAM:
        if ((const void *)m != b)
            return 0;
        REMOVE_ACTOR(b);
        return 1;
    }
    return 0;
}

// 08028FFE
__attribute__((noipa)) int ask_energy_beam(const EnergyBeam *b, int question) {
    (void)b;
    return question >= 3;
}

// 0802A2EC
Ray *create_ray(Ray *r, const Point *at, int direction, Actor *owner) {
    if (!r && !(r = ALLOCATE(sizeof *r)))
        return 0;
    r->methods = SPRITE_TABLE;
    r->tile_bytes = RAY_BYTES;
    r->tile = reserve_tiles_b(RAY_BYTES);
    r->methods = TABLE_Ray;
    r->origin = *at;
    r->age = 0;
    r->flags = 56;
    r->depth = direction ? at->y : at->y + 44; // down, the radius passes in front
    r->owner = owner;
    r->clock = 0;
    r->ending = 0;
    r->length = 8;
    r->shown = -1;
    r->direction = direction;
    r->place = *at;
    r->frames = &RAY_FRAMES[3 * direction];
    r->step = UNIT_STEPS[direction];
    PLAY(35);
    return r;
}

// 0802A3A8
void destroy_ray(Ray *r, int release) {
    r->methods = SPRITE_TABLE;
    if (r->tile != 0xFFFF)
        FREE_TILES(r->tile);
    r->methods = DEAD_TABLE;
    if (release)
        RELEASE(r);
}

// 0802A3D2
void tick_ray(Ray *r, int moving) {
    if (r->ending == 1) {
        move_ray(r);
        r->length -= 4;
        if (r->length <= 0) {
            REMOVE_ACTOR(r);
            return;
        }
    } else if (r->ending == 0 && moving) {
        Point tip = ray_tip(r);
        Strike strike;
        strike.hit.source = r->owner;
        strike.hit.direction = r->direction;
        strike.hit.attack = RAY_ATTACK;
        strike.hit.scale = 1024;
        strike.kind = 0;
        strike.sender = r;
        strike.area.left = smaller(tip.x, r->place.x) - 4;
        strike.area.top = smaller(tip.y, r->place.y) - 4;
        strike.area.right = larger(tip.x, r->place.x) + 4;
        strike.area.bottom = larger(tip.y, r->place.y) + 4;
        if (!TILES_CLEAR(&strike.area, DISPLAY->shot_cells)) {
            r->ending = 1;
        } else if (BROADCAST(0, &strike)) {
            if (LARGEST_FREE() >= 1024) {
                int speed = 4096 + RANDOM_BELOW(4096);
                ADD_ACTOR(CREATE_FLASH(0, &tip, RAY_BURST, 4, speed, 1024, 55));
            }
            r->ending = 1;
        } else {
            if (r->length < 48)
                r->length += 4;
            else
                move_ray(r);
            if (++r->age > 240)
                r->ending = 1;
        }
    }
    int image = ++r->clock >> 2;
    if (r->shown == image)
        return;
    r->shown = image;
    COPY(tile_address(r->tile), r->frames[image & 1].pixels, 64);
    COPY(tile_address(r->tile) + 64, r->frames[2].pixels, 64);
}

// 0802A5B0
void tick_ray_moving(Ray *r) { METHOD(SetNumber, r, 40)(r, 1); }

// 0802A5C0
int ray_visible(Ray *r) {
    r->screen = (Point){r->place.x - DISPLAY->camera.left, r->place.y - DISPLAY->camera.top};
    return 1;
}

// 0802A5EC
void draw_ray_piece(const Ray *r, int piece, uint32_t **cursor, int tile, const Point *offset) {
    const Frame *f = &r->frames[piece];
    int x = r->screen.x + f->x + offset->x, y = r->screen.y + f->y + offset->y;
    Rect box = {x, y, x + f->width, y + f->height};
    if (on_view(&box, SCREEN_AREA_B))
        put_sprite(cursor, f->attributes, x, y, r->tile + tile, r->flags >> 4 & 3);
}

// 0802A69A
int draw_ray(const Ray *r, uint32_t **cursor) {
    uint32_t *at = *cursor;
    if (r->length < 48 && !r->ending)
        draw_ray_piece(r, 0, &at, 0, NO_OFFSET);
    for (int i = 0; i < r->length - 1; i += 8) {
        Point offset = {r->step.x * i, r->step.y * i};
        draw_ray_piece(r, 2, &at, 2, &offset);
    }
    *cursor = at;
    return 0;
}

// 0802A704
int ray_message(Ray *r, int kind, const Strike *m) {
    if (kind == 0) {
        if (m->sender == r || m->hit.direction != (r->direction ^ 1))
            return 0;
        Point tip = ray_tip(r);
        Rect end = {tip.x - 12, tip.y - 12, tip.x + 12, tip.y + 12};
        if (!on_view(&m->area, &end))
            return 0;
        r->ending = 1;
        return 1;
    }
    if (kind == 11)
        r->shown = -1; // His tiles have just been taken over
    if (kind == 12)
        METHOD(SetNumber, r, 40)(r, 0);
    return 0;
}

// 0802A7A0
int ray_answer(const Ray *r, int kind) {
    (void)r;
    return kind >= 3;
}

// 08032FE0.
KindBeamState *create_kind_beam_state(KindBeamState *s, const Rule *rule) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    return init_kind_beam(s, rule);
}

// 08033002
void enter_kind_beam(KindBeamState *s, Actor *a) {
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
    const BeamCharge *charge = &BEAM_CHARGES[a->direction];
    if (LARGEST_FREE() >= 768) {
        Point from = pixels(&a->place);
        from.x += charge->offset.x;
        from.y += charge->offset.y;
        s->beam = CREATE_BEAM(0, &from, charge->flags, a, BEAM_KIND);
        if (s->beam)
            ADD_ACTOR(s->beam);
    }
    if (!s->beam)
        CHANGE_STATE(a, STATE_IDLE);
}

// 08033092
void update_kind_beam(KindBeamState *s, Actor *a) {
    (void)s;
    if (a->timer > 90)
        CHANGE_STATE(a, STATE_IDLE);
}

// 080330AA
void tick_kind_beam(KindBeamState *s, Actor *a) {
    a->frame = a->timer < 8 ? 0 : ((a->timer + 8) >> 3 & 1) + 1;
    if (a->timer == 8) {
        Point from = pixels(&a->place);
        from.x += BEAM_MUZZLES[a->direction].x;
        from.y += BEAM_MUZZLES[a->direction].y;
        FIRE_BEAM(s->beam, a->direction, &from);
    }
    a->timer++;
}

// 0803311C
void leave_kind_beam(KindBeamState *s) {
    if (s->beam)
        END_BEAM(s->beam);
    RELEASE(s);
}

// 08033132
void enter_kind_beam_action(KindBeamAction *k, Actor *a) {
    FaceCommand face;
    face_player(&face, a);
    const Rule *rule = k->rule;
    KindBeamState *s = ALLOCATE(sizeof *s);
    if (s)
        init_kind_beam(s, rule);
    k->state = s;
    SET_ANIMATION(a, ANIMATION_BEAM);
    SET_ACTOR_STATE(a, s);
    drop_face_command(&face);
}

// 080331A0
int tick_kind_beam_action(const KindBeamAction *k, const Actor *a) {
    return !k->state || a->state != k->state;
}

// 080331B4.
void *create_kind_beam_action(const Rule *rule) {
    KindBeamAction *k = ALLOCATE(sizeof *k);
    if (k) {
        k->methods = TABLE_KindBeamAction;
        k->state = 0;
        k->rule = rule;
    }
    return k;
}

// 080331EC
int player_is_in_line(const Condition *c, Actor *a) {
    (void)c;
    if (!IN_STATE(a, STATE_IDLE))
        return 0;
    Point way = way_to_player(a);
    int beside_x = magnitude(way.x) < 16, beside_y = magnitude(way.y) < 16;
    switch (a->direction) {
    case DOWN:
        return beside_x && way.y > 16;
    case UP:
        return beside_x && way.y < -16;
    case LEFT:
        return beside_y && way.x < -16;
    case RIGHT:
        return beside_y && way.x > 16;
    }
    return 0;
}

// 080332E0.
void *create_if_in_line(const Rule *rule, Actor *a) {
    return new_condition(TABLE_IfInLineCondition, rule, a);
}
