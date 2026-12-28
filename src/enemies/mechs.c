// Bio Mech and robots: punching, clamping at the end of a chain, transformation.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct ActorA ActorA;
typedef struct Display Display;
typedef struct Frame Frame;
typedef struct Rule Rule;
typedef struct Sheet Sheet;
typedef struct Sprite Sprite;

struct Sheet {
    uint8_t unknown0[8];
    uint8_t size[2]; // +8: width and height of the right-of-way to the ground
};

typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int32_t count;
} Animation;

struct Actor {
    uintptr_t methods; // +0
    int32_t depth;     // +4
    uint8_t flags;     // +8: bits 4 and 5 = priority
    uint8_t unknown9[3];
    uint16_t tile;       // +12
    uint16_t tile_bytes; // +14
    uint8_t direction;   // +16
    uint8_t frame;       // +17
    uint16_t timer;      // +18: images passed in the state
    void *state;         // +20
    void *motion;        // +24
    uint8_t unknown28[52];
    const Animation *animation; // +80
    uint8_t unknown84[4];
    const Sheet *sheet; // +88
    uint8_t unknown92[280];
    int16_t shift_x; // +372: image shift
    int16_t shift_y; // +374: image shift
    uint8_t unknown376[20];
    uint32_t commands[2]; // +396: sequence of orders
    uint8_t unknown404[8];
    uint32_t footprint; // +412: right-of-way to the ground, read by 080097C2
    Point place;        // +416: in 1/256 of pixel
    int32_t z;          // +424
    uint8_t unknown428[28];
    int32_t guarding;   // +456
    int32_t vulnerable; // +460
    uint8_t side;       // +464: camp copied in the blows
    uint8_t unknown465[51];
    int32_t push; // +516: during action 0804CB80, direction of last hit received: PUSHED; 0, none
    uint8_t unknown520[28];
};
_Static_assert(sizeof(Actor) == 548, "Actor");

struct Frame {
    int8_t x;              // +0
    int8_t y;              // +1
    uint8_t width;         // +2
    uint8_t height;        // +3
    uint32_t attributes;   // +4
    const uint8_t *pixels; // +8
};
_Static_assert(sizeof(Frame) == 12, "Frame");

// Common start of displayed objects.
struct Sprite {
    uintptr_t methods; // +0
    int32_t depth;     // +4
    uint8_t flags;     // +8: bits 4 and 5 = priority
    uint8_t unknown9[3];
    uint16_t tile;       // +12
    uint16_t tile_bytes; // +14
};
_Static_assert(sizeof(Sprite) == 16, "Sprite");

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

struct Display {
    int32_t x;       // +0: 1/1024 of pixel
    int32_t y;       // +4: 1/1024 of pixel
    int32_t height;  // +8: 1/1024 of pixel
    int32_t heading; // +12: 1/1024 of 256th tower
    int32_t pitch;   // +16: 1/1024 of 256th tower
    uint8_t unknown20[4];
    Rect camera;  // +24: visible part, in pixels
    Point corner; // +40: corner of the view, including shaking
    uint8_t unknown48[96];
    int32_t flying; // +144
    uint8_t unknown148[20];
    union {
        const uint32_t *cells[3]; // +168: free cells; second for shooting
        struct {
            uint8_t skip168_14[4];
            const uint32_t *shot_cells; // +172: free boxes for shooting
        };
    };
};
_Static_assert(sizeof(Display) == 180, "Display");

typedef void (*SetNumber)(void *, int);
typedef int (*AskNumber)(void *, int);

typedef struct {
    uint8_t unknown0[0x54];
    const Animation *animations[]; // +54
} SheetA;

typedef struct {
    void *first, *owner;
} Commands;

struct ActorA {
    uintptr_t methods;         // +000
    int32_t depth;             // +004
    uint8_t flags, pad9[3];    // +008: bits 4 and 5 = priority
    uint16_t tile, tile_bytes; // +00C
    uint8_t direction, frame;  // +010
    uint16_t timer;            // +012: images passed in the state
    void *state, *motion;      // +014
    uint8_t unknown1C[0x34];
    const Animation *animation; // +050
    uint8_t unknown54[4];
    const SheetA *sheet; // +058
    uint8_t unknown5C[0x130];
    Commands commands; // +18C
    uint8_t unknown194[12];
    Point place; // +1A0: 1/256 pixel
    uint8_t unknown1A8[0x24];
    int32_t vulnerable; // +1CC
    uint8_t unknown1D0[0x24];
    ActorA *leader, *next; // +1F4: leader, next follower
    uint8_t unknown1FC[4];
    const SheetA *own_sheet; // +200: here, sheet to be taken back at the end of the treat
    uint8_t unknown204[0x8C];
    uint8_t hit_direction; // +290: enemy only; direction of last shot received
};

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

// Message 0: hit an area.
typedef struct {
    uint8_t kind, pad1[3]; // 0: an enemy hit
    Rect area;             // +4
    Hit hit;               // +20
    void *sender;          // +48
} Strike;

struct Rule {
    void *(*create)(const Rule *, ActorA *);
    int (*receive)(const Rule *, ActorA *, const Hit *);
    uintptr_t finish;
    union {
        int32_t value;
        const Rule *child;
    }; // +12
};

typedef struct {
    uintptr_t methods;
    void *action;
    int32_t unknown8;
} Condition; // +8: not filled here
typedef struct {
    uintptr_t methods;
    int32_t speed;
} ApproachAction; // 1/256 of pixel per image

typedef struct {
    uint8_t unknown0;
    uint8_t can_restart;              // +1: combination of recovery allowed
    uint16_t held, pressed, released; // +2
} Pad;

typedef void (*Void1)(void *);
typedef struct {
    uint8_t unknown0[0x16];
    int16_t hp;
} Member;
typedef struct {
    int32_t count;
    void *items[];
} List;
typedef struct {
    uintptr_t methods;
    void *next;
    Actor *target;
} FaceCommand;

typedef struct {
    Sprite sprite;
    uint8_t phase, pad11[3];      // +10
    int32_t unknown14, unknown18; // +14: 0 then -1; read out of the slice
    Point place, screen;          // +1C: pixels; +24
    Point unit;                   // +2C: a pixel forward
    Point held;                   // +34: player's place taken, pixels
    int32_t length, direction;    // +3C
    int32_t tiles[4];             // +44: beginning of each image in tiles
    const Frame *frames;          // +54: four by direction: chain, then clamp
    Actor *owner;                 // +58
} Claw;

typedef struct {
    uintptr_t methods;
    Claw *claw;
} ClawState;
typedef struct {
    uint32_t place, tile;
} SpriteA; // attributes 0 and 1, then attribute 2

typedef struct {
    uintptr_t methods;
    int32_t depth; // +4
    uint8_t flags, pad9[3];
    uint16_t tile, tile_bytes; // +12
    uint8_t phase, pad11[3];   // +16: 0 sssex, 1 comes back, 2 hung
    uint32_t unknown14[2];
    Point place;                                            // +1C: start, in pixels
    Point screen;                                           // +24
    Point step;                                             // +2C: a pixel forward
    Point pulled;                                           // +34: player's place shot
    int32_t length;                                         // +3C
    int32_t direction;                                      // +40
    int32_t body_tile, head_tile, grip_tile, grip_end_tile; // +44
    const Frame *frames; // +54: body, head, head hung in two pieces
} Rope;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

enum { DOWN, UP, LEFT, RIGHT }; // Directions
#define PLAYER (*(ActorA **)RAM_player)
#define TARGET (*(ActorA **)RAM_target) // Character targeted by enemies
#define EFFECTS RAM_sound_effects       // 03003898 + 0x5C4
#define SOUND(n) (DATA_sound + 12 * (n))
#define TOUCH_ATTACK ((const Attack *)DATA_touch_attack)
#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define IN_STATE(a, n) METHOD(AskNumber, a, 52)(a, n)
#define PASS_CELLS(a, on) METHOD(SetNumber, a, 72)(a, on) // his own cells no longer bother him
#define FITS_AT(a, place) METHOD(int (*)(void *, const Point *), a, 84)(a, place)
#define STATE_STAND 0
#define STATE_WALK 1
#define FIND_SHEET(n) CALL(const SheetA *(*)(int), ROM_actor_sheet)(n)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define PLAY(sound)                                                                                \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, sound, 64, 0)
#define HIT_BOX(out, a) CALL(void (*)(Rect *, const ActorA *), ROM_hit_box)(out, a)
#define ACTOR_BOUNDS(out, a) CALL(void (*)(Rect *, const ActorA *), ROM_actor_bounds)(out, a)
#define SET_ANIMATION(a, n) CALL(void (*)(ActorA *, int), ROM_set_animation)(a, n)
#define SET_ACTOR_STATE(a, s) CALL(void (*)(ActorA *, void *), ROM_set_actor_state)(a, s)
#define REGISTER(offset) (*(volatile uint16_t *)(IO_DISPCNT + (offset)))
#define KEY_INPUT REGISTER(0x130)
#define KEYS_ABSS 15 // A, B, SELECT and START
#define MEMBER_OF(a) METHOD(const Member *(*)(void *), a, 128)(a)
enum { STATE_ATTACK = 4 };
#define DISPLAY ((Display *)RAM_display)
#define PLAYER_B (*(Actor **)RAM_player)
#define ACTORS ((void *)RAM_actors)
#define ACTIVE ((const List *)RAM_actor_count) // active objects of the manager
#define STILL ((void *)RAM_idle_001b00)        // waiting state on a fixed image
#define TILES(tile) ((MEM_VRAM + 0x10000) + (tile) * 32)
#define NO_TILE 0xFFFF
#define SPRITE_TABLE TABLE_TiledSprite
#define ROOT_TABLE TABLE_Sprite
#define RELEASE(block) CALL(Void1, ROM_free_block)(block)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define TAKE_TILES(bytes) CALL(int (*)(void *, unsigned), ROM_take_tiles)(ACTORS, bytes)
#define FREE_TILES(tile) CALL(void (*)(void *, unsigned), ROM_free_tiles)(ACTORS, tile)
#define MAKE_ROOM(bytes) CALL(void (*)(void *, unsigned), ROM_make_tile_room)(ACTORS, bytes)
#define LARGEST_FREE() CALL(int (*)(const void *), ROM_largest_free_tiles)(ACTORS)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define REMOVE_ACTOR(o) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, o)
#define BROADCAST(kind, m)                                                                         \
    CALL(int (*)(void *, int, const void *), ROM_broadcast_event)(ACTORS, kind, m)
#define TILES_CLEAR(area, cells)                                                                   \
    CALL(int (*)(const Rect *, const uint32_t *), ROM_tiles_clear)(area, cells)

#define CAN_STAND(at, footprint)                                                                   \
    CALL(int (*)(const Display *, const Point *, const uint32_t *), ROM_can_stand)                 \
    (DISPLAY, at, footprint)

#define SET_ANIMATION_B(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_ACTOR_STATE_B(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
enum { CLAW_GOES, CLAW_RETURNS, CLAW_BRINGS };
#define CLAW_STATE ((ClawState *)RAM_claw_state)
#define CLAW_BYTES 1792
#define CLAW_FRAMES ((const Frame *)DATA_claw_frames)
#define CLAW_ORIGINS ((const Point *)DATA_claw_origins) // departure from enemy's place
#define HELD_OFFSETS ((const Point *)DATA_held_offsets) // player's place, from the pliers
#define CLAW_SPEED 4
#define CLAW_RANGE 80
#define STATE_IDLE 0
#define FIND_SHEET_B(n) CALL(const Sheet *(*)(int), ROM_actor_sheet)(n)
#define CHANGE_SHEET(a, sheet) CALL(void (*)(Actor *, const Sheet *), ROM_change_sheet)(a, sheet)
#define TRANSFORM_STATE                                                                            \
    ((void *)RAM_act_then_rest) // from the start of the action (0804EB78), with animation 20
ALWAYS int magnitude(int v) { return v < 0 ? -v : v; }
ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

ALWAYS int overlap(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

ALWAYS void begin_state(ActorA *a) {
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
}

// Creates a state or action of `bytes` bytes; only its table is filled, as in the original.
ALWAYS void *new_object(unsigned bytes, uintptr_t methods) {
    uintptr_t *s = ALLOCATE(bytes);
    if (s)
        *s = methods;
    return s;
}

// The animation n of his card is still the one he shows?
ALWAYS int shows_animation(const ActorA *a, int n) {
    return a->sheet->animations[n] == a->animation;
}

// Half of the enemy turned towards his target, a little enlarged: what a punch hit. `box` is his
// area of blows.
ALWAYS void punch_area(Rect *area, const Rect *box, ActorA *a) {
    if (a->direction == LEFT || a->direction == RIGHT) {
        Point middle = centre(box);
        area->top = middle.y;
        area->bottom = box->bottom + 3;
        area->left = a->direction == RIGHT ? middle.x : box->left - 4;
        area->right = a->direction == RIGHT ? box->right + 3 : middle.x;
    } else {
        Rect ground;
        ACTOR_BOUNDS(&ground, a);
        area->left = ground.left;
        area->right = ground.right;
        area->top = box->top;
        area->bottom = a->direction == DOWN ? box->bottom - 6 : ground.top;
    }
}

// Turns along a gap; evenly, high or low.
ALWAYS void face(ActorA *a, int dx, int dy) {
    if (magnitude(dx) > magnitude(dy))
        a->direction = dx > 0 ? RIGHT : LEFT;
    else
        a->direction = dy > 0 ? DOWN : UP;
}

ALWAYS int strike(ActorA *a, ActorA *target, Strike *m, int scale) {
    m->hit.source = a;
    m->hit.direction = a->direction;
    m->hit.attack = TOUCH_ATTACK;
    m->hit.scale = scale;
    m->kind = 0;
    m->sender = a;
    return METHOD(int (*)(void *, int, const Strike *), target, 36)(target, 0, m);
}

ALWAYS void play_punch(void) { PLAY(SOUND(48 + RANDOM_BELOW(2))); }

ALWAYS void *new_condition(uintptr_t methods, const Rule *rule, ActorA *a) {
    void *action = rule->child->create(rule->child, a);
    Condition *c = ALLOCATE(sizeof *c);
    if (c) {
        c->methods = methods;
        c->action = action;
    }
    return c;
}

ALWAYS void stop_walking(ActorA *a) {
    if (IN_STATE(a, STATE_WALK))
        CHANGE_STATE(a, STATE_STAND);
}

// Tiles of an object: if the space is missing, the manager releases it first.
static void take_sprite_tiles(Sprite *s, unsigned bytes) {
    s->methods = SPRITE_TABLE;
    s->tile_bytes = bytes;
    int tile = TAKE_TILES(bytes);
    if (tile == -1) {
        MAKE_ROOM(bytes);
        tile = TAKE_TILES(bytes);
    }
    s->tile = tile;
}

ALWAYS void destroy_sprite(Sprite *s, int release) {
    s->methods = SPRITE_TABLE;
    if (s->tile != NO_TILE)
        FREE_TILES(s->tile);
    s->methods = ROOT_TABLE;
    if (release)
        RELEASE(s);
}

// The cartridge makes the scenario control "turn towards" on the stack, executes it once and
// destroys it.
ALWAYS void begin_facing(FaceCommand *look, Actor *a) {
    *look = (FaceCommand){TABLE_FaceActorCommand, 0, PLAYER_B};
    CALL(void (*)(FaceCommand *, void *), ROM_tick_face_actor)(look, a ? a->commands : 0);
}

ALWAYS void end_facing(FaceCommand *look) {
    look->methods = TABLE_Command;
    if (look->next)
        METHOD(SetNumber, look->next, 0)(look->next, 1);
}

ALWAYS int is_active(const void *object) {
    for (int i = 0; i < ACTIVE->count; i++)
        if (ACTIVE->items[i] == object)
            return 1;
    return 0;
}

// The pliers move forward and strike in front of it. A live player is taken, unless he is in
// watch over her or if he does not have the place to hold at her end.
static void throw_claw(Claw *c, Actor *player) {
    Point tip = {c->place.x + c->unit.x * c->length, c->place.y + c->unit.y * c->length};
    Strike m;
    m.hit.source = c->owner;
    m.hit.direction = c->direction;
    m.hit.attack = (const Attack *)DATA_attacks_6b8088;
    m.hit.scale = 1024;
    m.kind = 0;
    m.area = (Rect){tip.x, tip.y - 12, tip.x + 32, tip.y + 12}; // the same in the four directions
    m.sender = c;
    if (!TILES_CLEAR(&m.area, DISPLAY->cells[1])) {
        c->phase = CLAW_RETURNS;
        return;
    }
    if (!BROADCAST(0, &m)) {
        if (c->length < CLAW_RANGE)
            c->length += CLAW_SPEED;
        else
            c->phase = CLAW_RETURNS;
        return;
    }
    if (MEMBER_OF(player)->hp <= 0) {
        c->phase = CLAW_RETURNS;
        return;
    }
    c->phase = CLAW_BRINGS;
    const Point *o = &HELD_OFFSETS[c->direction];
    c->held = (Point){tip.x + o->x, tip.y + o->y};
    if ((player->guarding && player->direction == (c->direction ^ 1)) ||
        !CAN_STAND(&c->held, &player->footprint)) {
        c->phase = CLAW_RETURNS;
        return;
    }
    SET_ACTOR_STATE_B(player, STILL);
    player->place = (Point){c->held.x << 8, c->held.y << 8};
}

ALWAYS Rect around(Point p, int reach) {
    return (Rect){p.x - reach, p.y - reach, p.x + reach, p.y + reach};
}

ALWAYS Point along(int direction_x, int direction_y, int length) {
    return (Point){direction_x * length, direction_y * length};
}

ALWAYS void put_sprite(SpriteA **cursor, const Frame *f, int x, int y, unsigned tile,
                       unsigned flags) {
    SpriteA *o = (*cursor)++;
    o->place = (f->attributes & 0xFE00FF00) | (x & 511) << 16 | (y & 255);
    o->tile = (o->tile & 0xFFFFF000) | (flags >> 4 & 3) << 10 | (tile & 1023);
}

// Draw the image if it touches the screen.
ALWAYS void put_if_visible(SpriteA **cursor, const Frame *f, const Point *screen,
                           const Point *offset, unsigned tile, unsigned flags) {
    int x = screen->x + f->x + offset->x, y = screen->y + f->y + offset->y;
    if (x < 240 && x + f->width > 0 && y < 160 && y + f->height > 0)
        put_sprite(cursor, f, x, y, tile, flags);
}

// 080314DC
int tick_transform(void *action, Actor *a) {
    (void)action;
    if (a->state == TRANSFORM_STATE)
        return 0;
    if (a->sheet == FIND_SHEET_B(188))
        CHANGE_SHEET(a, FIND_SHEET_B(187)); // Mechanoid
    else if (a->sheet == FIND_SHEET_B(187))
        CHANGE_SHEET(a, FIND_SHEET_B(188));
    else if (a->sheet == FIND_SHEET_B(231))
        CHANGE_SHEET(a, FIND_SHEET_B(230)); // Power Mechandoid
    else if (a->sheet == FIND_SHEET_B(230))
        CHANGE_SHEET(a, FIND_SHEET_B(231));
    else if (a->sheet == FIND_SHEET_B(133))
        CHANGE_SHEET(a, FIND_SHEET_B(134)); // Great Mechanoid
    else if (a->sheet == FIND_SHEET_B(134))
        CHANGE_SHEET(a, FIND_SHEET_B(133));
    CHANGE_STATE(a, STATE_IDLE);
    return 1;
}

// 080315A4
void *shared_transform(void) { return (void *)RAM_transform_action; }

// ---------------------------------------------------------------------------
// 0804B380
// 0804CFF0

// 08037EA8.
Claw *create_claw(Claw *c, const Point *place, int direction, Actor *owner) {
    if (!c && !(c = ALLOCATE(sizeof *c)))
        return 0;
    take_sprite_tiles(&c->sprite, CLAW_BYTES);
    c->sprite.methods = TABLE_Claw;
    c->place = *place;
    c->sprite.flags = 0x38;
    c->sprite.depth = place->y;
    c->owner = owner;
    c->unknown14 = 0;
    c->phase = CLAW_GOES;
    c->length = 8;
    c->unknown18 = -1;
    c->direction = direction;
    c->frames = CLAW_FRAMES + direction * 4;
    c->unit = ((const Point *)DATA_in_create_claw)[direction]; // copy of DIRECTIONS
    uintptr_t to = TILES(c->sprite.tile);
    int used = 0;
    for (int i = 0; i < 4; i++) {
        const Frame *f = &c->frames[i];
        int bytes = f->width * f->height;
        c->tiles[i] = used;
        COPY(to, f->pixels, bytes);
        used += bytes / 32;
        to += bytes;
    }
    return c;
}

// 08037D58
void enter_claw_state(void *s, Actor *a) {
    (void)s;
    a->timer = 0;
    a->flags = 0x38;
    a->frame = 0;
}

// 08037D64
void tick_claw_state(void *s, Actor *a) {
    (void)s;
    int time = ++a->timer;
    if (time < 24) {
        a->frame = time >> 2 & 1;
    } else if (time < 28) {
        a->frame = 2;
    } else if (time < 32) {
        a->frame = 3;
        if (time != 28 || LARGEST_FREE() < CLAW_BYTES)
            return;
        const Point *o = &CLAW_ORIGINS[a->direction];
        Point p = {(a->place.x >> 8) + o->x, (a->place.y >> 8) + o->y};
        CLAW_STATE->claw = create_claw(0, &p, a->direction, a);
        ADD_ACTOR(CLAW_STATE->claw);
    } else if (!is_active(CLAW_STATE->claw)) {
        CHANGE_STATE(a, STATE_IDLE);
    }
}

// 08037E2C
void enter_claw_action(void *action, Actor *a) {
    (void)action;
    FaceCommand look;
    begin_facing(&look, a);
    SET_ANIMATION_B(a, 18);
    SET_ACTOR_STATE_B(a, CLAW_STATE);
    end_facing(&look);
}

// 08037E7A
int tick_claw_action(void *action, const Actor *a) {
    (void)action;
    return a->state != CLAW_STATE;
}

// 08037E8C.
void *shared_claw(void) { return (void *)RAM_claw_action; }

// 08037F8A
void destroy_claw(Claw *c, int release) { destroy_sprite(&c->sprite, release); }

// 08037FB4
void tick_claw(Claw *c, int hits) {
    Actor *player = PLAYER_B;
    switch (c->phase) {
    case CLAW_GOES:
        if (hits)
            throw_claw(c, player);
        return;
    case CLAW_RETURNS:
        break;
    case CLAW_BRINGS:
        c->held.x -= c->unit.x * CLAW_SPEED;
        c->held.y -= c->unit.y * CLAW_SPEED;
        if (CAN_STAND(&c->held, &player->footprint)) {
            player->place = (Point){c->held.x << 8, c->held.y << 8};
        } else { // an obstacle: the player is dropped
            CHANGE_STATE(PLAYER_B, STATE_IDLE);
            c->phase = CLAW_RETURNS;
        }
        break;
    default:
        return;
    }
    c->length -= CLAW_SPEED;
    if (c->length > 0)
        return;
    if (c->phase == CLAW_BRINGS)
        CHANGE_STATE(PLAYER_B, STATE_IDLE);
    REMOVE_ACTOR(c);
}

// ---------------------------------------------------------------------------
// A rope launched by an actor (table 0804B380): his head moves forward, then he returns, or pulls
// the player when she hangs.
// Its creation and advance (08037FB4) are in src/enemies/strikes.c.

// 080381A0
void tick_rope(Rope *s) { METHOD(void (*)(Rope *, int), s, 40)(s, 1); }

// 080381B0
int project_rope(Rope *s) {
    s->screen.x = s->place.x - DISPLAY->camera.left;
    s->screen.y = s->place.y - DISPLAY->camera.top;
    return 1;
}

// 080381DC
void draw_rope_piece(const Rope *s, int piece, SpriteA **cursor, int tile, const Point *offset) {
    put_if_visible(cursor, &s->frames[piece], &s->screen, offset, s->tile + tile, s->flags);
}

// 0803828A
int draw_rope(Rope *s, SpriteA **cursor) {
    SpriteA *next = *cursor;
    Point tip = along(s->step.x, s->step.y, s->length);
    if (s->phase != 2) {
        draw_rope_piece(s, 1, &next, s->head_tile, &tip);
    } else {
        draw_rope_piece(s, 2, &next, s->grip_tile, &tip);
        s->flags -= 10; // this piece passes ahead of a priority
        draw_rope_piece(s, 3, &next, s->grip_end_tile, &tip);
        s->flags += 10;
    }
    for (int i = 0; i < s->length - 1; i += 8) {
        Point p = along(s->step.x, s->step.y, i);
        draw_rope_piece(s, 0, &next, s->body_tile, &p);
    }
    *cursor = next;
    return 0;
}

// 0803832A
int rope_message(Rope *s, int kind, const Strike *m) {
    if (kind == 0) {
        if (m->sender == s || m->hit.direction != (s->direction ^ 1))
            return 0;
        Point tip = along(s->step.x, s->step.y, s->length);
        tip.x += s->place.x;
        tip.y += s->place.y;
        Rect head = around(tip, 12);
        return overlap(&m->area, &head);
    }
    if (kind == 12)
        METHOD(void (*)(Rope *, int), s, 40)(s, 0);
    return 0;
}

// 080383BE
int yield_rope_tiles(const Rope *s, int attempt) {
    (void)s;
    return attempt >= 3;
}

// ---------------------------------------------------------------------------
// Bio Mech: punch (status 0804C6B4, action 0804AD08).

// 0803C8F0
void enter_mech_punch(void *s, ActorA *a) {
    (void)s;
    begin_state(a);
}

// 0803C8FC
void strike_mech_punch(void *s, ActorA *a) {
    (void)s;
    ActorA *target = TARGET;
    if (!target || !target->vulnerable)
        return;
    Rect box;
    Strike m;
    HIT_BOX(&box, a);
    punch_area(&m.area, &box, a);
    if (strike(a, target, &m, 1024))
        play_punch();
}

// 0803C9F8
void tick_mech_punch(void *s, ActorA *a) {
    a->timer++;
    a->frame = a->timer < 16 ? 0 : ((a->timer - 16) >> 3) + 1;
    if (a->timer == 16)
        strike_mech_punch(s, a);
    if (a->frame >= 4)
        CHANGE_STATE(a, STATE_STAND);
}

// 0803CA3A
void begin_mech_punch(void *k, ActorA *a) {
    (void)k;
    const ActorA *target = TARGET;
    if (!target || !target->vulnerable)
        return;
    Rect other, box;
    HIT_BOX(&other, target);
    HIT_BOX(&box, a);
    Point from = centre(&box), to = centre(&other);
    face(a, to.x - from.x, to.y - from.y);
    void *s = new_object(4, TABLE_MechPunchState);
    SET_ANIMATION(a, 4);
    SET_ACTOR_STATE(a, s);
}

// 0803CAFE
int mech_punch_is_over(void *k, const ActorA *a) {
    (void)k;
    return !shows_animation(a, 4);
}

// 0803CB14
void *create_mech_punch(void) { return new_object(4, TABLE_MechPunchAction); }

// 0803D110
int tick_mech_approach(const ApproachAction *k, ActorA *a) {
    const ActorA *player = PLAYER;
    if (!player)
        return 0;
    Rect other, own;
    ACTOR_BOUNDS(&other, player);
    ACTOR_BOUNDS(&own, a);
    Point to = centre(&other), from = centre(&own);
    int dx = to.x - from.x, dy = to.y - from.y;
    Point way = {0, 0};
    if (magnitude(dx) > magnitude(dy)) {
        if (magnitude(dy) < 3) {
            stop_walking(a);
            a->direction = dx > 0 ? RIGHT : LEFT;
            return 1;
        }
        a->direction = dy > 0 ? DOWN : UP;
        way.y = dy > 0 ? k->speed : -k->speed;
    } else {
        dx += dy < 0 ? 12 : -8; // he does not aim at the exact axis, probably because of his fist
        if (magnitude(dx) < 3) {
            stop_walking(a);
            a->direction = dy > 0 ? DOWN : UP;
            return 1;
        }
        a->direction = dx > 0 ? RIGHT : LEFT;
        way.x = dx > 0 ? k->speed : -k->speed;
    }
    const SheetA *sheet = a->sheet;
    if ((FIND_SHEET(78) == sheet || FIND_SHEET(17) == sheet || FIND_SHEET(76) == sheet) &&
        (a->timer == 0 || a->timer == 16))
        PLAY(SOUND(52)); // his steps
    PASS_CELLS(a, 1);
    Point place = {a->place.x + way.x, a->place.y + way.y};
    if (FITS_AT(a, &place)) {
        if (!IN_STATE(a, STATE_WALK))
            CHANGE_STATE(a, STATE_WALK);
        a->place = place;
        PASS_CELLS(a, 0);
        return 0;
    }
    stop_walking(a);
    PASS_CELLS(a, 0);
    return 1;
}

// 0803D34A
void *create_mech_approach(const Rule *rule) {
    int speed = rule->value;
    ApproachAction *k = ALLOCATE(sizeof *k);
    if (k) {
        k->methods = TABLE_MechApproachAction;
        k->speed = speed;
    }
    return k;
}

// 0803D374
int punch_would_reach(void *k, ActorA *a) {
    (void)k;
    const ActorA *target = TARGET;
    if (!target)
        return 0;
    Rect other, box;
    HIT_BOX(&other, target);
    HIT_BOX(&box, a);
    Rect reach = {box.left - 4, box.top, box.right + 3, box.bottom - 6};
    if (!overlap(&reach, &other))
        return 0;
    Point from = centre(&box), to = centre(&other);
    face(a, to.x - from.x, to.y - from.y);
    punch_area(&reach, &box, a);
    return overlap(&reach, &other);
}

// 0803D478
void *create_if_punch_reaches(const Rule *rule, ActorA *a) {
    return new_condition(TABLE_IfPunchReachesCondition, rule, a);
}

// 0803D4A0
void poll_pad(Pad *pad) {
    CALL(void (*)(Pad *, unsigned), ROM_update_keys)(pad, ~(unsigned)KEY_INPUT);
    if (!(KEYS_ABSS & ~pad->held) && pad->can_restart && pad->pressed & KEYS_ABSS)
        CALL(void (*)(void), ROM_restart_console)();
}
