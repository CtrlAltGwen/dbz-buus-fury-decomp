// Energy projectiles and targeting.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct BallKind BallKind;
typedef struct Display Display;
typedef struct Frame Frame;
typedef struct Hit Hit;
typedef struct Shot Shot;
typedef struct Sprite Sprite;
typedef struct Strike Strike;

struct Frame {
    int8_t x;              // +0
    int8_t y;              // +1
    uint8_t width;         // +2
    uint8_t height;        // +3
    uint32_t attributes;   // +4
    const uint8_t *pixels; // +8
};
_Static_assert(sizeof(Frame) == 12, "Frame");

typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int32_t count;
} Animation;

typedef struct {
    uint8_t unknown0[0x54];
    const Animation *animations[]; // +54
} Sheet;

// See docs/tranches/00e000.md.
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
    int16_t offset_x; // +372: image shift
    int16_t offset_y; // +374: image shift
    uint8_t unknown376[20];
    union {
        uint8_t commands[8];         // +396
        uint32_t commands_uword2[2]; // +396: sequence of orders
    };
    uint8_t unknown404[8];
    uint32_t footprint; // +412: right-of-way to the ground, read by 080097C2
    union {
        Point place; // +416: in 1/256 of pixel
        struct {
            int32_t x; // +416: 1/256 pixel; z in 1/1024 for flight routes
            int32_t y; // +420: 1/256 pixel; z in 1/1024 for flight routes
        };
    };
    int32_t z;       // +424: 1/256 pixel; z in 1/1024 for flight routes
    int32_t heading; // +428: heading, 1024 for a round
    uint8_t unknown432[24];
    int32_t guarding;   // +456
    int32_t vulnerable; // +460
    uint8_t side;       // +464: camp, copied in the genre of the blows
    uint8_t unknown465[19];
    int32_t step; // +484: number of rules set, increase and compare
    uint8_t unknown488[8];
    Actor *followers; // +496: first follower, leader
    Actor *leader;    // +500: first follower, leader
    Actor *next;      // +504: in the list of followers
    Actor *previous;  // +508: in the list of followers
    uint8_t unknown512[4];
    int32_t
        rank; // +516: here, place of a follower on the circle; elsewhere, number of living followers
    uint8_t unknown520[8];
    int32_t mark; // +528: time noted, read by rule 08039876
    uint8_t unknown532[16];
};
_Static_assert(sizeof(Actor) == 548, "Actor");

typedef struct {
    uint8_t energy, type;
} Attack;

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

// Message 0: A hit on a map area.
struct Strike {
    uint8_t kind; // +0: 0: an enemy hit, 1: a player hit
    uint8_t unknown1[3];
    Rect area;    // +4
    Hit hit;      // +20
    void *sender; // +48
};
_Static_assert(sizeof(Strike) == 52, "Strike");

struct Display {
    int32_t x;       // +0: 1/1024 of pixel
    int32_t y;       // +4: 1/1024 of pixel
    int32_t height;  // +8: 1/1024 of pixel
    int32_t heading; // +12: 1/1024 of 256th tower
    int32_t pitch;   // +16: 1/1024 of 256th tower
    uint8_t unknown20[4];
    Rect camera;  // +24: visible part, in pixels
    Point origin; // +40: corner of the view, including shaking
    uint8_t unknown48[96];
    int32_t flight; // +144: not zero on the map overflew
    uint8_t unknown148[20];
    union {
        const uint32_t *cells[3]; // +168: free cells; second for shooting
        struct {
            uint8_t skip168_14[4];
            const uint32_t *shot_cells; // +172: boxes that the shots pass through
        };
    };
};
_Static_assert(sizeof(Display) == 180, "Display");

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

// Common start of fire; see docs/tranches/018000.md.
struct Shot {
    union {
        Sprite sprite; // +0
        struct {
            uintptr_t methods; // +0
            int32_t depth;     // +4
            uint8_t flags;     // +8
            uint8_t skip9_6[3];
            uint16_t tile;       // +12
            uint16_t tile_bytes; // +14
        };
    };
    uint8_t direction; // +16
    uint8_t side;      // +17
    uint8_t unknown18[2];
    const Frame *uploaded; // +20
    const Frame *frame;    // +24
    union {
        Actor *owner;                        // +28
        Actor *volatile owner_actorvolatile; // +28: zero when it disappeared
    };
    Point place;  // +32: in 1/256 of pixel
    Rect box;     // +40: on the map
    Point screen; // +56
};
_Static_assert(sizeof(Shot) == 64, "Shot");

struct BallKind {
    int32_t first;       // +0: images of the whole ball, last excluded; equal: one
    int32_t last;        // +4: images of the whole ball, last excluded ; equal: one
    const Frame *frames; // +8: 10 per direction
    int32_t strength;    // +12: strength for one point spent, out of 65536
};
_Static_assert(sizeof(BallKind) == 16, "BallKind");

typedef void (*Void1)(void *);

typedef struct {
    uint8_t direction, pad1[3];
    int32_t scale;       // +4: out of 1024
    const void *attack;  // +8
    const Actor *source; // +12
    int32_t critical;
    uint32_t raw;
    int32_t damage; // +24
} HitA;

// Message 0: A hit on a map area.
typedef struct {
    uint8_t kind, pad1[3];
    Rect area;          // +4
    HitA hit;           // +20
    const void *sender; // +48
} StrikeA;

typedef struct {
    uint8_t at, pad1;
    uint16_t held, pressed, released;
} Input;

typedef struct {
    uint16_t power;      // +0: scale of the coup, on 1024
    uint8_t burst_count; // +2
    const Frame *flight; // +4: three images
    const Frame *burst;  // +8
} BallKindA;

typedef struct {
    Shot shot;
    int32_t age;            // +64
    int32_t thrown, landed; // +68
    Point velocity;         // +76
    int32_t height, rise;   // +84: 1/256 of pixel
    const BallKindA *kind;  // +92
} Ball;

typedef struct {
    uintptr_t methods;
    int32_t depth;             // +4
    uint8_t flags, pad9[3];    // +8
    uint16_t tile, tile_bytes; // +12
    Rect box;                  // +16
    Point screen;              // +32
    const Frame *frame;        // +40
} Picture;

typedef struct {
    Picture picture;
    Point place;                   // +44: pixels on the map
    int32_t distance, step, limit; // +52
    int32_t direction;             // +64
    const Input *input; // +68: zero without player, the viewfinder goes and comes then alone
    Point origin;       // +72
} Aim;

typedef struct {
    Picture picture;
    Point place;
} MapPicture; // Table 0804CA80

typedef struct {
    Shot shot;
    uint8_t phase, pad41[3]; // +40
    Point velocity;          // +44: half a pixel per image
    const BallKind *kind;    // +4C
    const Frame *frames;     // +50
    int32_t age, image;      // +54
    int32_t time;            // +5C: still explosion images
    int32_t energy;          // +60: points spent
    Point corner;            // +64: corner of explosion, pixels
    int32_t reach;           // +6C: half side
} BigBangBall;

typedef struct {
    Shot shot;
    Point speed;         // +40: none as long as the player holds it
    int32_t clock;       // +48
    int32_t fading;      // +4C: images that remain after bursting
    int32_t scale;       // +50: force of the blow, on 1024
    const Frame *frames; // +54: two images
} BurningBall;

typedef struct {
    uint32_t place, tile;
} SpriteA; // attributes 0 and 1, then attribute 2

typedef struct {
    uintptr_t methods;
    int32_t depth; // +4
    uint8_t flags, pad9[3];
    uint16_t tile, tile_bytes;   // +12
    Point place;                 // +10: center, in pixels
    Rect box;                    // +18: 32 pixels side
    int32_t finished;            // +28: raised by technique; kernel no longer drawn
    const Frame *frames, *shown; // +2C: four contour images, then a second piece
    Actor *owner;                // +34
    int32_t direction, age;      // +38
} BangBall;

#define INLINE static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))
enum { KEY_START = 8, KEY_RIGHT = 16, KEY_LEFT = 32, KEY_UP = 64, KEY_DOWN = 128 };
#define DISPLAY ((Display *)RAM_display)
#define ACTORS ((void *)RAM_actors)
#define EFFECTS RAM_sound_effects                          // 03003898 + 0x5C4
#define DIRECTIONS ((const Point *)DATA_directions_07268c) // a pixel down, up, left, right
#define ATTACKS ((const uint8_t(*)[8])DATA_attacks_6b8088)
#define SOUND(n) (DATA_sound + 12 * (n))
#define TILES(tile) ((MEM_VRAM + 0x10000) + (tile) * 32)
#define NO_TILE 0xFFFF
#define SPRITE_TABLE TABLE_TiledSprite
#define ROOT_TABLE TABLE_Sprite
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define RELEASE(block) CALL(Void1, ROM_free_block)(block)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define PLAY(sound)                                                                                \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, sound, 64, 0)
#define STOP_SOUND(sound) CALL(void (*)(uintptr_t, uintptr_t), ROM_stop_effect)(EFFECTS, sound)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define TAKE_TILES(bytes) CALL(int (*)(void *, unsigned), ROM_take_tiles)(ACTORS, bytes)
#define FREE_TILES(tile) CALL(void (*)(void *, unsigned), ROM_free_tiles)(ACTORS, tile)
#define MAKE_ROOM(bytes) CALL(void (*)(void *, unsigned), ROM_make_tile_room)(ACTORS, bytes)
#define REMOVE_ACTOR(o) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, o)
#define BROADCAST(kind, m)                                                                         \
    CALL(int (*)(void *, int, const void *), ROM_broadcast_event)(ACTORS, kind, m)
#define BALL_TABLE TABLE_Ball
#define BALL_FLAGS 0x37
#define BALL_FALL 32 // acceleration, 1/256 of pixel per image
#define BALL_RISE 0x200
#define BALL_ATTACK ATTACKS[7]
#define SHOT_BOUNDS(s) CALL(Void1, ROM_shot_bounds)(s)
#define AIM_FRAME ((const Frame *)DATA_aim_frame)
#define AIM_DIRECTIONS ((const Point *)DATA_aim_directions)
#define NEAREST_AIM 16
#define ALWAYS static inline __attribute__((always_inline))
#define LARGEST_FREE() CALL(int (*)(const void *), ROM_largest_free_tiles)(ACTORS)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define TILES_CLEAR(area, cells)                                                                   \
    CALL(int (*)(const Rect *, const uint32_t *), ROM_tiles_clear)(area, cells)
#define MIDDLE(out, r) CALL(void (*)(Point *, const Rect *), ROM_rect_midpoint)(out, r)
#define INIT_SHOT(s, bytes, owner)                                                                 \
    CALL(void (*)(Shot *, unsigned, Actor *), ROM_init_shot)(s, bytes, owner)
#define SHOT_IN_VIEW(s) CALL(int (*)(Shot *), ROM_shot_in_view)(s)
#define SHOT_PROJECT(s) CALL(int (*)(Shot *), ROM_shot_project)(s)
#define SHOT_MESSAGE(s, kind, m)                                                                   \
    CALL(int (*)(Shot *, int, const void *), ROM_shot_message)(s, kind, m)
#define CREATE_BURST_FLASH(p)                                                                      \
    CALL(void *(*)(void *, const Point *, int), ROM_create_burst_flash)(0, p, 56)
enum { BALL_HELD, BALL_FLIES, BALL_BURSTS };
#define BALL_TABLE_B TABLE_BigBangBall
#define BALLS_ALIVE (*(uint8_t *)RAM_balls_alive)         // not zero, the technique is refused
#define BALL_REACHES ((const int32_t *)DATA_ball_reaches) // half side of each of the ten images
#define BALL_ATTACK_B ((const Attack *)DATA_ball_attack_6b80f0)
#define ENERGY_SHOT_TYPE 4 // attack 086B80A8, player energy shot
#define HELD_SOUND SOUND(3)
#define FLIGHT_SOUND SOUND(32)
enum {
    MESSAGE_HIT = 0,
    MESSAGE_RETAKE_TILES = 11,
    MESSAGE_PAUSED_FRAME = 12,
    MESSAGE_CANCEL_BEAM = 38
};
#define FIRST_RESPONSE(kind, m)                                                                    \
    CALL(int (*)(void *, int, void *), ROM_first_response)(ACTORS, kind, m)
#define INIT_SHOT_B(s, bytes, owner)                                                               \
    CALL(void (*)(void *, unsigned, Actor *), ROM_init_shot)(s, bytes, owner)
#define SHOT_IN_VIEW_B(s) CALL(int (*)(void *), ROM_shot_in_view)(s)
#define SHOT_MESSAGE_B(s, kind, m) CALL(int (*)(void *, int, void *), ROM_shot_message)(s, kind, m)
#define BALL_FRAMES ((const Frame *)DATA_ball_frames)
#define BURST_FRAMES ((const Frame *)DATA_burst_frames)
#define BALL_SPEEDS ((const Point *)DATA_ball_speeds) // by direction
#define BALL_ATTACK_C ((const Attack *)DATA_ball_attack_6b8110)
#define TILE_ADDRESS(tile) ((MEM_VRAM + 0x10000) + (tile) * 32)
#define BANG_CORES ((const Frame *)DATA_bang_cores)   // two images
#define BANG_FRAMES ((const Frame *)DATA_bang_frames) // five per direction

static void reserve_tiles(uint16_t *tile, unsigned bytes) {
    int got = TAKE_TILES(bytes);
    if (got == -1) {
        MAKE_ROOM(bytes);
        got = TAKE_TILES(bytes);
    }
    *tile = got;
}

INLINE void upload(unsigned tile, const Frame *f) {
    COPY(TILES(tile), f->pixels, f->width * f->height);
}

// A material sprite; the place in the palette already written in memory is kept.
INLINE void put_sprite(uint32_t *o, uint32_t attributes, int x, int y, unsigned flags,
                       unsigned tile) {
    o[0] = (attributes & 0xFE00FF00) | ((uint32_t)x << 23 >> 7) | (uint8_t)y;
    o[1] = (o[1] & ~0xFFFu) | (flags >> 4 & 3) << 10 | (tile & 1023);
}

static void strike_with_ball(Ball *s) {
    StrikeA m;
    m.hit.source = s->shot.owner;
    m.hit.direction = s->shot.direction;
    m.hit.attack = BALL_ATTACK;
    m.hit.scale = s->kind->power;
    m.area = s->shot.box;
    m.kind = s->shot.owner->side;
    m.sender = s;
    if (BROADCAST(0, &m))
        PLAY(SOUND(RANDOM_BELOW(3) + 48));
}

static void release_ball(Ball *s, int direction) {
    s->thrown = 1;
    s->shot.frame = &s->kind->flight[2];
    upload(s->shot.tile, s->shot.frame);
    SHOT_BOUNDS(s);
    s->shot.flags = BALL_FLAGS;
    if (direction == 1)
        s->shot.place.y -= 0x800;
}

static void play_throw(void) {
    STOP_SOUND(SOUND(3));
    PLAY(SOUND(34));
}

ALWAYS int overlap(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

ALWAYS Rect around(Point p, int reach) {
    return (Rect){p.x - reach, p.y - reach, p.x + reach, p.y + reach};
}

ALWAYS void destroy_sprite(Sprite *s, int release) {
    s->methods = SPRITE_TABLE;
    if (s->tile != NO_TILE)
        FREE_TILES(s->tile);
    s->methods = ROOT_TABLE;
    if (release)
        RELEASE(s);
}

static void play_blow(void) { PLAY(SOUND(RANDOM_BELOW(2) + 48)); }

ALWAYS void silence_ball(const BigBangBall *b) {
    if (b->phase == BALL_HELD)
        STOP_SOUND(HELD_SOUND);
    else if (b->phase == BALL_FLIES)
        STOP_SOUND(FLIGHT_SOUND);
}

ALWAYS void aim_ball_strike(BigBangBall *b, Strike *m, Point at, int reach) {
    m->hit.source = b->shot.owner;
    m->hit.direction = b->shot.direction;
    m->hit.attack = BALL_ATTACK_B;
    m->area = around(at, reach);
    m->kind = b->shot.side;
    m->sender = b;
}

// Image of the whole ball, one all four game images.
ALWAYS int whole_image(const BigBangBall *b, int span) {
    return b->kind->first + (b->age >> 2) % span;
}

ALWAYS void burst(BurningBall *b) {
    b->fading = 16;
    b->frames = BURST_FRAMES;
    b->speed = (Point){0, 0};
}

ALWAYS void put_sprite_b(SpriteA **cursor, const Frame *f, int x, int y, unsigned tile,
                         unsigned flags) {
    SpriteA *o = (*cursor)++;
    o->place = (f->attributes & 0xFE00FF00) | (x & 511) << 16 | (y & 255);
    o->tile = (o->tile & 0xFFFFF000) | (flags >> 4 & 3) << 10 | (tile & 1023);
}

// Reserve tiles, making room if needed.
ALWAYS int claim_tiles(int bytes) {
    int tile = CALL(int (*)(void *, int), ROM_take_tiles)(ACTORS, bytes);
    if (tile != -1)
        return tile;
    CALL(void (*)(void *, int), ROM_make_tile_room)(ACTORS, bytes);
    return CALL(int (*)(void *, int), ROM_take_tiles)(ACTORS, bytes);
}

ALWAYS void upload_bang_ball(const BangBall *s, int core, const Frame *outline) {
    COPY(TILE_ADDRESS(s->tile), BANG_CORES[core].pixels, 1024);
    COPY(TILE_ADDRESS(s->tile) + 1024, outline->pixels, 512);
}

// ---------------------------------------------------------------------------
// Energy ball charged and then launched in bell (table 0804A33C, 96 bytes).

// 08021280.
Ball *create_ball(Ball *s, const Point *origin, int flags, const Actor *owner,
                  const BallKindA *kind) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    CALL(void (*)(Shot *, unsigned, const Actor *), ROM_init_shot)(&s->shot, 0x1000, owner);
    s->shot.methods = BALL_TABLE;
    s->shot.place = (Point){origin->x << 8, origin->y << 8};
    s->kind = kind;
    s->shot.flags = flags;
    s->shot.frame = kind->flight;
    s->age = 0;
    s->thrown = 0;
    s->landed = 0;
    s->height = 0x2000;
    s->rise = BALL_RISE;
    SHOT_BOUNDS(s);
    PLAY(SOUND(3));
    return s;
}

// 080212FA.
void destroy_ball(Ball *s, int release) {
    s->shot.methods = BALL_TABLE;
    if (!s->thrown)
        STOP_SOUND(SOUND(3));
    s->shot.methods = SPRITE_TABLE;
    if (s->shot.tile != NO_TILE)
        FREE_TILES(s->shot.tile);
    s->shot.methods = ROOT_TABLE;
    if (release)
        RELEASE(s);
}

// 0802133A
void tick_ball(Ball *s, int hits) {
    const BallKindA *k = s->kind;
    int age = ++s->age;
    if (!s->thrown) {
        int i = age >> 3 & 3;
        s->shot.frame = &k->flight[i == 3 ? 1 : i];
        SHOT_BOUNDS(s);
    } else if (s->landed) {
        if (age >> 2 >= k->burst_count) {
            REMOVE_ACTOR(s);
            return;
        }
        s->shot.frame = &k->burst[age >> 2];
        SHOT_BOUNDS(s);
    } else {
        s->shot.place.x += s->velocity.x;
        s->shot.place.y += s->velocity.y;
        s->velocity.y += BALL_FALL;
        s->shot.frame = &k->flight[1 + (age >> 3 & 1)];
        SHOT_BOUNDS(s);
        s->rise -= BALL_FALL;
        s->height += s->rise;
        if (s->height >= 0)
            return;
        if (hits)
            strike_with_ball(s);
        s->landed = 1;
        s->age = 0;
    }
}

// 08021452
void throw_ball(Ball *s, int direction, int distance) {
    release_ball(s, direction);
    const Point *d = &DIRECTIONS[direction];
    s->velocity.x = d->x * distance * 0x5F4 >> 8;
    s->velocity.y = (d->y * distance * 0x5F4 >> 8) - BALL_RISE;
    play_throw();
}

// 080214DA
void throw_ball_towards(Ball *s, int direction, Point way, int distance) {
    release_ball(s, direction);
    s->velocity.x = way.x * distance * 0x5F4 >> 16;
    s->velocity.y = (way.y * distance * 0x5F4 >> 16) - BALL_RISE;
    play_throw();
}

// ---------------------------------------------------------------------------
// Fixed image (table 0804BA50), and ball viewfinder (0804BFF8, 80 bytes).

// 08021594.
Aim *create_aim(Aim *a, const Point *origin, int direction, const Input *input) {
    if (!a && !(a = ALLOCATE(sizeof *a)))
        return 0;
    unsigned bytes = AIM_FRAME->width * AIM_FRAME->height;
    a->picture.methods = SPRITE_TABLE;
    a->picture.tile_bytes = bytes;
    reserve_tiles(&a->picture.tile, bytes);
    a->picture.frame = AIM_FRAME;
    a->picture.flags = 0x3A;
    upload(a->picture.tile, AIM_FRAME);
    a->picture.methods = TABLE_Aim;
    a->place = *origin;
    a->distance = 0;
    a->input = input;
    a->step = 2;
    a->direction = direction;
    a->limit = direction < 2 ? 70 : 100;
    a->origin = *origin;
    return a;
}

// 0802163A
void tick_aim(Aim *a) {
    static const uint8_t forward[4] = {KEY_DOWN, KEY_UP, KEY_LEFT, KEY_RIGHT};
    static const uint8_t backward[4] = {KEY_UP, KEY_DOWN, KEY_RIGHT, KEY_LEFT};
    int direction = a->direction, limit = a->limit;
    if (a->input) {
        if ((unsigned)direction < 4) {
            unsigned held = a->input->held;
            if (held & forward[direction])
                a->distance += 2;
            else if (held & backward[direction])
                a->distance -= 2;
        }
        if (a->distance < NEAREST_AIM)
            a->distance = NEAREST_AIM;
        if (a->distance > limit)
            a->distance = limit;
    } else {
        a->distance += a->step;
        if (a->distance >= limit)
            a->step = -2;
        else if (a->step < 0 && a->distance < NEAREST_AIM)
            a->step = 2;
    }
    const Point *d = &AIM_DIRECTIONS[direction];
    a->place = (Point){a->origin.x + d->x * a->distance, a->origin.y + d->y * a->distance};
}

// 08021740.
void set_picture(Picture *p, const Frame *f) {
    if (p->frame == f)
        return;
    p->frame = f;
    upload(p->tile, f);
}

// 08021762
__attribute__((noipa)) int picture_visible(Picture *p) {
    const Frame *f = p->frame;
    p->box.left = p->screen.x - f->x;
    p->box.top = p->screen.y - f->y;
    p->box.right = p->box.left + f->width;
    p->box.bottom = p->box.top + f->height;
    const Rect *view = (const Rect *)DATA_in_picture_visible; // 0, 0, 240, 160
    if (p->box.left >= view->right || view->left >= p->box.right)
        return 0;
    if (p->box.top >= view->bottom || view->top >= p->box.bottom)
        return 0;
    p->depth = p->box.bottom;
    return 1;
}

// 080217AC.
int draw_picture(Picture *p, uint32_t **cursor) {
    uint32_t *o = *cursor;
    *cursor = o + 2;
    put_sprite(o, p->frame->attributes, p->box.left, p->box.top, p->flags, p->tile);
    return 0;
}

// 08021802
int picture_message(Picture *p, int kind) {
    if (kind == 11)
        upload(p->tile, p->frame);
    return 0;
}

// 08021834
int map_picture_visible(MapPicture *p) {
    p->picture.screen = (Point){p->place.x - DISPLAY->origin.x, p->place.y - DISPLAY->origin.y};
    if (!picture_visible(&p->picture))
        return 0;
    p->picture.depth = p->place.y;
    return 1;
}

// 08029384.
BurningBall *create_burning_ball(BurningBall *b, const Point *place, Actor *owner, int scale,
                                 int flags) {
    if (!b && !(b = ALLOCATE(sizeof *b)))
        return 0;
    INIT_SHOT_B(b, 1024, owner);
    b->shot.methods = TABLE_BurningBall;
    b->scale = scale;
    b->shot.place.x = place->x << 8;
    b->shot.place.y = place->y << 8;
    b->clock = 0;
    b->frames = BALL_FRAMES;
    b->fading = 0;
    b->shot.frame = BALL_FRAMES;
    b->speed = (Point){0, 0};
    b->shot.flags = flags;
    SHOT_BOUNDS(b);
    return b;
}

// 080293E4.
void launch_burning_ball(BurningBall *b) {
    b->speed = BALL_SPEEDS[b->shot.direction];
    PLAY(SOUND(34));
}

// 0802940C.
void burst_burning_ball(BurningBall *b) { burst(b); }

// 0802941E
void tick_burning_ball(BurningBall *b, int hits) {
    Shot *s = &b->shot;
    s->place.x += b->speed.x;
    s->place.y += b->speed.y;
    b->clock++;
    s->frame = &b->frames[b->clock >> 3 & 1];
    SHOT_BOUNDS(b);
    if (b->fading) {
        if (--b->fading == 0)
            REMOVE_ACTOR(b);
        return;
    }
    if (!(b->speed.x | b->speed.y))
        return;
    if (!SHOT_IN_VIEW_B(b)) {
        REMOVE_ACTOR(b);
        return;
    }
    if (!TILES_CLEAR(&s->box, DISPLAY->shot_cells)) {
        burst(b);
        return;
    }
    if (!hits || !s->owner_actorvolatile)
        return;
    Strike m;
    m.hit.source = s->owner_actorvolatile;
    m.hit.direction = s->direction;
    m.hit.attack = (const Attack *)DATA_in_tick_burning_ball;
    m.hit.scale = b->scale;
    m.area = s->box;
    m.kind = s->side;
    m.sender = b;
    if (!FIRST_RESPONSE(MESSAGE_HIT, &m))
        return;
    PLAY(SOUND(48 + RANDOM_BELOW(2)));
    burst(b);
}

// 08029526
int burning_ball_message(BurningBall *b, int kind, Strike *m) {
    if (kind != MESSAGE_HIT)
        return SHOT_MESSAGE_B(b, kind, m);
    if (b->fading || m->sender == b || m->hit.attack->energy != 1)
        return 0;
    if (!overlap(&m->area, &b->shot.box))
        return 0;
    burst(b);
    return 1;
}

// 08029584
void spawn_burning_ball(const Point *place, Actor *owner, int scale, int flags) {
    if (LARGEST_FREE() < 1024)
        return;
    ADD_ACTOR(create_burning_ball(0, place, owner, scale, flags));
}

// 08037480.
BigBangBall *create_big_bang_ball(BigBangBall *b, Actor *owner, const Point *place,
                                  const BallKind *kind) {
    if (!b && !(b = ALLOCATE(sizeof *b)))
        return 0;
    Shot *s = &b->shot;
    INIT_SHOT(s, 4096, owner);
    s->sprite.methods = BALL_TABLE_B;
    s->place = (Point){place->x << 8, place->y << 8};
    b->kind = kind;
    b->velocity = (Point){DIRECTIONS[s->direction].x << 7, DIRECTIONS[s->direction].y << 7};
    s->sprite.flags = 0x37;
    s->frame = b->frames = kind->frames + s->direction * 10;
    b->image = 0;
    b->age = 0;
    b->phase = BALL_HELD;
    SHOT_BOUNDS(s);
    PLAY(HELD_SOUND);
    BALLS_ALIVE++;
    return b;
}

// 0803750E
void destroy_big_bang_ball(BigBangBall *b, int release) {
    b->shot.sprite.methods = BALL_TABLE_B;
    BALLS_ALIVE--;
    silence_ball(b);
    destroy_sprite(&b->shot.sprite, release);
}

// 0803756E
void burst_big_bang_ball(BigBangBall *b) {
    silence_ball(b);
    b->time = 60;
    b->phase = BALL_BURSTS;
    Point at;
    MIDDLE(&at, &b->shot.box);
    b->reach = BALL_REACHES[b->image] * 3 >> 1;
    Strike m;
    aim_ball_strike(b, &m, at, b->reach);
    m.hit.scale = b->energy * (b->kind->strength * 240 >> 16);
    BROADCAST(0, &m);
    PLAY(SOUND(23));
    b->corner = (Point){m.area.left, m.area.top};
}

// 08037650
void tick_big_bang_ball(BigBangBall *b, int hits) {
    Shot *s = &b->shot;
    const BallKind *kind = b->kind;
    Point at;
    if (b->phase == BALL_BURSTS) {
        if (!--b->time) {
            REMOVE_ACTOR(b);
            return;
        }
        if (b->time & 7 || LARGEST_FREE() < 1024)
            return;
        at.x = RANDOM_BELOW(b->reach * 2) + b->corner.x;
        at.y = RANDOM_BELOW(b->reach * 2) + b->corner.y;
        ADD_ACTOR(CREATE_BURST_FLASH(&at));
        return;
    }
    if (b->phase == BALL_HELD) { // It grows by fluctuating between two images
        b->age++;
        if (b->age < 16) {
            b->image = (b->age >> 3) + (b->age >> 1 & 1);
        } else {
            if (b->age == 16)
                b->age = 96;
            b->image = (b->age >> 5) + (b->age >> 3 & 1);
        }
        if (b->image >= kind->first) {
            int span = kind->last - kind->first;
            b->image = span ? whole_image(b, span) : kind->first;
        }
    } else if (b->phase == BALL_FLIES) {
        int span = kind->last - kind->first;
        if (span && b->image >= kind->first)
            b->image = whole_image(b, span);
        s->place.x += b->velocity.x;
        s->place.y += b->velocity.y;
        b->age++;
        MIDDLE(&at, &s->box);
        Rect heart = around(at, 4);
        if (!TILES_CLEAR(&heart, DISPLAY->cells[1])) {
            burst_big_bang_ball(b);
            return;
        }
    }
    s->frame = &b->frames[b->image];
    SHOT_BOUNDS(s);
    if (!SHOT_IN_VIEW(s)) {
        REMOVE_ACTOR(b);
        return;
    }
    if (b->phase != BALL_FLIES || !hits || !s->owner || b->age & 3)
        return;
    MIDDLE(&at, &s->box);
    Strike m;
    aim_ball_strike(b, &m, at, BALL_REACHES[b->image]);
    m.hit.scale = (b->energy * kind->strength + 0xFFFF) >> 16;
    if (BROADCAST(0, &m))
        play_blow();
}

// 080378A0
void launch_big_bang_ball(BigBangBall *b, int energy) {
    b->energy = energy;
    if (b->age < 60) {
        REMOVE_ACTOR(b);
        return;
    }
    b->phase = BALL_FLIES;
    STOP_SOUND(HELD_SOUND);
    PLAY(FLIGHT_SOUND);
}

// 080378E0
int project_big_bang_ball(BigBangBall *b) {
    return b->phase == BALL_BURSTS ? 0 : SHOT_PROJECT(&b->shot);
}

// 080378F4
int big_bang_ball_message(BigBangBall *b, int kind, const Strike *m) {
    if (kind != 0)
        return SHOT_MESSAGE(&b->shot, kind, m);
    if (b->phase != BALL_FLIES || m->sender == b || m->hit.attack->type != ENERGY_SHOT_TYPE)
        return 0;
    if (!overlap(&m->area, &b->shot.box))
        return 0;
    int reach = BALL_REACHES[b->image] * 3 >> 2;
    Point at;
    MIDDLE(&at, &b->shot.box);
    Rect heart = around(at, reach);
    if (!overlap(&m->area, &heart))
        return 0;
    burst_big_bang_ball(b);
    return 1;
}

// ---------------------------------------------------------------------------
// Big Bang Kamehameha ball (table 0804DD6C), created by `tick_big_bang_kamehameha` (0801A964).

// 080387DC
void advance_bang_ball(BangBall *s, int hits) {
    int turn = ++s->age >> 2;
    const Frame *frame = &s->frames[turn & 3];
    if (s->shown != frame) {
        if (s->finished && s->shown == s->frames) {
            REMOVE_ACTOR(s);
            return;
        }
        s->shown = frame;
        upload_bang_ball(s, turn & 1, frame);
    }
    if (!hits)
        return;
    Strike m;
    m.hit.source = s->owner;
    m.hit.direction = s->direction;
    m.hit.attack = BALL_ATTACK_C;
    m.hit.scale = 1024;
    m.kind = s->owner->side;
    m.sender = s;
    m.area = s->box;
    BROADCAST(0, &m);
}

// 08038886.
BangBall *create_bang_ball(BangBall *s, const Point *at, Actor *owner) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    s->methods = TABLE_TiledSprite;
    s->tile_bytes = 1536;
    s->tile = claim_tiles(1536);
    s->methods = TABLE_BangBall;
    s->place = *at;
    s->age = 0;
    s->owner = owner;
    s->direction = owner->direction;
    s->frames = s->shown = BANG_FRAMES + 5 * s->direction;
    s->finished = 0;
    s->box = around(s->place, 16);
    s->depth = s->place.y;
    s->flags = 55;
    upload_bang_ball(s, 0, s->frames);
    return s;
}

// 0803893E
int draw_bang_ball(const BangBall *s, SpriteA **cursor) {
    SpriteA *next = *cursor;
    int x = s->place.x - DISPLAY->origin.x, y = s->place.y - DISPLAY->origin.y;
    const Frame *first = s->shown, *second = &s->frames[4];
    put_sprite_b(&next, first, x + first->x, y + first->y, s->tile + 32, s->flags);
    put_sprite_b(&next, second, x + second->x, y + second->y, s->tile + 32, s->flags);
    if (!s->finished)
        put_sprite_b(&next, BANG_CORES, x + BANG_CORES->x, y + BANG_CORES->y, s->tile, s->flags);
    *cursor = next;
    return 0;
}

// 08038A84
int bang_ball_message(BangBall *s, int kind) {
    if (kind == 11) {
        s->shown = s->frames;
        upload_bang_ball(s, 0, s->frames);
    } else if (kind == 12) {
        advance_bang_ball(s, 0);
    }
    return 0;
}
