// Projectiles and shared attack logic.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Command Command;
typedef struct Commands Commands;
typedef struct Display Display;
typedef struct Frame Frame;
typedef struct Hit Hit;
typedef struct Shot Shot;

struct Command {
    uintptr_t methods; // +0 destroy, +4 start, +8 move, +12 finish?, +16 can stay the last?
    Command *next;     // +4
};

// A sequence of commands of an object: the first, then the object itself.
struct Commands {
    Command *first; // +0
    void *owner;    // +4: sequence of orders and its actor
};
_Static_assert(sizeof(Commands) == 8, "Commands");

typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int32_t count;
} Animation;

struct Actor {
    uintptr_t methods; // +0
    int32_t depth;     // +4
    uint8_t flags;     // +8
    uint8_t unknown9[3];
    uint16_t tile;       // +12
    uint16_t tile_bytes; // +14
    uint8_t direction;   // +16: 0 low, 1 high, 2 left, 3 right
    uint8_t frame;       // +17: 0 low, 1 high, 2 left, 3 right
    uint16_t timer;      // +18
    void *state;         // +20
    void *motion;        // +24
    uint8_t unknown28[52];
    const Animation *animation; // +80
    uint8_t unknown84[4];
    const void *sheet; // +88: chart
    uint8_t unknown92[304];
    union {
        Commands commands;          // +396
        uint8_t commands_bytes4[4]; // +396: sequence of orders
    };
    uint8_t unknown404[8];
    uint8_t foot_width;  // +412: ground right-of-way
    uint8_t foot_height; // +413: height of the right-of-way to the ground
    int8_t foot_x;       // +414
    int8_t foot_y;       // +415
    union {
        Point place; // +416: in 1/256 of pixel
        struct {
            int32_t x256; // +416: 1/256 of pixel
            int32_t y256; // +420: 1/256 of pixel
        };
    };
    int32_t z; // +424: 1/256 of pixel
    uint8_t unknown428[28];
    int32_t guarding;   // +456
    int32_t vulnerable; // +460
    uint8_t side;       // +464: copied in the genre of the shots sent
    uint8_t unknown465[31];
    Actor *followers; // +496
    uint8_t unknown500[28];
    int32_t guard_start; // +528: clock at the beginning of the guard
    uint8_t unknown532[16];
};
_Static_assert(sizeof(Actor) == 548, "Actor");

struct Hit {
    uint8_t direction; // +0
    uint8_t unknown1[3];
    int32_t strength;         // +4
    const uint8_t *technique; // +8
    Actor *attacker;          // +12
    int32_t critical;         // +16
    int32_t raw;              // +20
    int32_t damage;           // +24
    void *source;             // +28
};
_Static_assert(sizeof(Hit) == 32, "Hit");

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

// Display: visible part and grids of free cells.
struct Display {
    uint8_t unknown0[24];
    Rect camera;  // +24
    Point origin; // +40
    uint8_t unknown48[96];
    int32_t flying; // +144
    uint8_t unknown148[20];
    const uint32_t *drop_cells; // +168: used by the objects released
    const uint32_t *shot_cells; // +172: free boxes for shooting
};
_Static_assert(sizeof(Display) == 176, "Display");

// Image piece of a shot or a flash.
struct Frame {
    int8_t x;            // +0
    int8_t y;            // +1
    uint8_t width;       // +2
    uint8_t height;      // +3
    uint32_t attributes; // +4: attributes 0 and 1
    union {
        const void *pixels;         // +8
        uintptr_t pixels_uintptr_t; // +8
    };
};
_Static_assert(sizeof(Frame) == 12, "Frame");

// Base of fire (08019B04).
struct Shot {
    uintptr_t methods; // +0
    int32_t depth;     // +4
    uint8_t flags;     // +8
    uint8_t unknown9[3];
    uint16_t tile;       // +12
    uint16_t tile_bytes; // +14
    uint8_t direction;   // +16
    uint8_t side;        // +17
    uint8_t unknown18[2];
    const Frame *uploaded; // +20
    const Frame *frame;    // +24
    union {
        Actor *owner; // +28: 0 once gone
        Actor
            *volatile owner_actorvolatile; // +28: zero when missing; original read it again after each test
    };
    Point place;  // +32: in 1/256 of pixel
    Rect box;     // +40: on the map
    Point screen; // +56
};
_Static_assert(sizeof(Shot) == 64, "Shot");

typedef void (*SetNumber)(void *, int);

typedef struct {
    uint8_t energy, type; // +0: 0 physical stroke, 1 energy
} Attack;

typedef struct {
    uint8_t direction, pad1[3];
    int32_t scale;        // +4: out of 1024
    const Attack *attack; // +8
    void *source;         // +12
    int32_t critical;     // +16
    uint32_t raw;
    int32_t damage; // +24
} HitA;

// Message 0: A hit on a map area.
typedef struct {
    uint8_t kind, pad1[3];
    Rect area;    // +4
    HitA hit;     // +20
    void *sender; // +48
} Strike;

typedef struct {
    Shot shot;
    Point velocity;      // +64
    int32_t age;         // +72
    int32_t fading;      // +76: images of brightness before removal
    const Frame *images; // +80
    int32_t touched;     // +84
    int32_t returned;    // +88: message 29, actor returns shooting
    int32_t ignored;     // +92: message 30, an actor lets himself through
    Actor *other;        // +96: this actor
} EnergyShot;

typedef struct {
    uint8_t direction, pad1[3];
    int32_t scale;      // +04: out of 1024
    const void *attack; // +08
    void *source;       // +0C
    int32_t critical;   // +10
    uint32_t raw;
    int32_t damage; // +18
} HitB;

// Message 0: A hit on a map area.
typedef struct {
    uint8_t kind, pad1[3]; // 0, 1 or 2: which can be affected
    Rect area;             // +04
    HitB hit;              // +14
    void *sender;          // +30
} StrikeB;

// Actor Manager: Only fields read here are named.
typedef struct Manager {
    uint8_t unknown0[0x610];
    struct {
        int32_t count;
        void *items[32];
    } requests; // +610: objects to create after a d
    uint8_t unknown694[0x564];
    struct Manager *paused; // +BF8: Hanging scene manager
} Manager;

typedef struct {
    Shot shot;
    Point velocity;           // +40: in 1/256 of pixel per image
    int32_t age;              // +48
    int32_t height, rise;     // +4C: decide only when to land
    uint8_t landed, pad85[3]; // +54
    int32_t fuse;             // +58: images remaining on the ground
    int32_t cycle; // +5C: account of 11 to 0 on the ground; read nowhere else in this slice
} Bomb;

typedef struct {
    Shot shot;
    Point velocity; // +40
    int32_t age;    // +48
} Rocket;

typedef struct {
    Shot shot;
    int32_t size; // +40: 0 folded, deployed from 24
    int32_t held; // +44: keys still held
} Shield;

typedef void (*Void1)(void *);
typedef void (*Void2)(void *, int);
typedef int (*Int2)(void *, int);

typedef struct {
    Shot shot;
    int32_t hit;            // +40: the player was hit
    uint8_t step, pad45[3]; // +44
    Point velocity;         // +48: 1/256 pixel per frame
    int32_t age;            // +50
    const Frame *frames;    // +54: five images of the direction
} Puff;

// The images of all the puffs are loaded once.
typedef struct {
    uint8_t users;
    int16_t tile;     // +2: -1 rendered
    int32_t last_hit; // +4: written, never read elsewhere in this slice
} SharedPuffs;

typedef struct {
    uint8_t side, pad[3];
    Rect area;
    Hit hit;
} HitMessage;

typedef struct {
    uintptr_t methods;
    int32_t order; // +4: display order
    uint8_t unknown8[16];
    const Frame *frame; // +24
    Actor *owner;       // +28
    Point place;        // +32: 1/256 of pixel
    Rect box;           // +40
    Point at;           // +56: on screen
    int32_t age;        // +64
    int32_t growing;    // +68: 0, the light is extinguished
} Glow;

typedef int (*Int1)(void *);
#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define DISPLAY ((const Display *)RAM_display)
#define ACTORS ((uint8_t *)RAM_actors)
#define EFFECTS RAM_sound_effects // 03003898 + 0x5C4
#define PLAYER (*(Actor **)RAM_player)
#define SOUND(n) (DATA_sound + 12 * (n))
#define TILES(tile) ((MEM_VRAM + 0x10000) + (tile) * 32)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define TAKE_TILES(bytes) CALL(int (*)(void *, unsigned), ROM_take_tiles)(ACTORS, bytes)
#define MAKE_ROOM(bytes) CALL(void (*)(void *, unsigned), ROM_make_tile_room)(ACTORS, bytes)
#define LARGEST_FREE() CALL(int (*)(const void *), ROM_largest_free_tiles)(ACTORS)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define REMOVE_ACTOR(o) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, o)
#define FIRST_RESPONSE(kind, m)                                                                    \
    CALL(int (*)(void *, int, void *), ROM_first_response)(ACTORS, kind, m)
#define TILES_CLEAR(area, cells)                                                                   \
    CALL(int (*)(const Rect *, const uint32_t *), ROM_tiles_clear)(area, cells)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define PLAY(sound)                                                                                \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, sound, 64, 0)
#define SPRITE_TABLE TABLE_TiledSprite
#define SPARK ((const Frame *)DATA_spark)
#define SPARK_TIME 16
#define ALWAYS static inline __attribute__((always_inline))
#define ENERGY_ATTACK ((const void *)DATA_energy_attack)
#define PLAY_B(n)                                                                                  \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, SOUND(n), 64, 0)
#define BROADCAST(kind, m) CALL(int (*)(void *, int, void *), ROM_broadcast_event)(ACTORS, kind, m)
#define FIRST_RESPONSE_B(manager, kind, m)                                                         \
    CALL(void *(*)(void *, int, void *), ROM_first_response)(manager, kind, m)
#define LARGEST_FREE_B(manager) CALL(int (*)(const void *), ROM_largest_free_tiles)(manager)
#define IMAGE_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_image_bounds)(out, a)
#define INIT_SHOT(s, bytes, owner)                                                                 \
    CALL(void (*)(void *, unsigned, Actor *), ROM_init_shot)(s, bytes, owner)
#define SHOT_BOUNDS(s) CALL(void (*)(void *), ROM_shot_bounds)(s)
#define SHOT_MESSAGE(s, kind, m) CALL(int (*)(void *, int, void *), ROM_shot_message)(s, kind, m)
#define CREATE_SHARD(p, speed)                                                                     \
    CALL(void *(*)(void *, const Point *, const Point *), ROM_create_shard)(0, p, speed)
#define CREATE_BURST(p, flags)                                                                     \
    CALL(void *(*)(void *, const Point *, int), ROM_create_burst_flash)(0, p, flags)

// (bright or 0, point, images, number, images by 1/65536 d'image de jeu, bytes de tiles, flags)
#define CREATE_FLASH                                                                               \
    CALL(void *(*)(void *, const Point *, const Frame *, int, int, int, int), ROM_create_flash)

#define BOMB_FRAMES ((const Frame *)DATA_bomb_frames)          // three images
#define SHARD_SPEEDS ((const Point *)DATA_shard_speeds_71e208) // four directions
#define ROCKET_FRAMES ((const Frame *)DATA_rocket_frames)      // one by direction, then drag her
#define ROCKET_SPEEDS ((const Point *)DATA_rocket_speeds)
#define TRAIL_FRAMES (ROCKET_FRAMES + 4)
#define BLAST_FRAMES ((const Frame *)DATA_blast_frames)
#define SHIELD_FRAMES ((const Frame *)DATA_shield_frames)
#define SPRITE_TILES (MEM_VRAM + 0x10000) // sprite tiles, 32 bytes each
#define ACTOR_COUNT (*(const int32_t *)RAM_actor_count)
#define NOW (*(const int32_t *)RAM_clock) // clock in images
#define FREE(p) CALL(Void1, ROM_free_block)(p)
#define COPY_BYTES(to, from, bytes)                                                                \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)                              \
    ((uintptr_t)(to), (const void *)(from), bytes)
#define RANDOM(n) CALL(int (*)(int), ROM_random_below)(n)
#define APPEND_ACTOR(a) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, a)
#define FREE_TILES(tile) CALL(void (*)(void *, int), ROM_free_tiles)(ACTORS, tile)
#define LARGEST_FREE_TILES() CALL(int (*)(void *), ROM_largest_free_tiles)(ACTORS)
#define SHARED ((SharedPuffs *)RAM_shared_002fb8)
#define PUFF_METHODS TABLE_Puff
#define SPRITE_METHODS TABLE_TiledSprite // Mother class: sprite with its tiles
#define OBJECT_METHODS TABLE_Sprite
#define PUFF_PIXELS DATA_puff_pixels
#define PUFF_BYTES 0x1300
#define PUFF_FRAMES ((const Frame *)DATA_puff_frames)
#define PUFF_STEPS ((const Point *)DATA_puff_steps) // average speed per direction
#define PUFF_TECHNIQUE ((const uint8_t *)DATA_puff_technique)
enum { PUFF_LENGTH = 5, NO_TILE = 0xffff, STATE_IDLE = 0, STATE_23 = 23 };
enum { MESSAGE_SUSPEND = 10, MESSAGE_RESUME };
#define DROP_TILES(p) CALL(Void1, ROM_free_sprite_tiles)(p)
#define HIT_BOX(out, a) CALL(void (*)(Rect *, const Actor *), ROM_hit_box)(out, a)
#define ROLL_DAMAGE(a, hit) CALL(void (*)(Actor *, Hit *), ROM_roll_damage)(a, hit)
#define GLOW_FRAMES ((const Frame *)DATA_shield_frames) // seven images
#define SHOT_PROJECT(s) CALL(Int1, ROM_shot_project)(s)
EnergyShot *create_energy_shot(EnergyShot *s, const Point *origin, Actor *owner, int speed);

static inline __attribute__((always_inline)) int overlap(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

// A material sprite; the place in the palette and the reversal already written in memory are
// kept.
static inline __attribute__((always_inline)) void
put_sprite(uint32_t **cursor, uint32_t attributes, int x, int y, unsigned flags, unsigned tile) {
    uint32_t *o = *cursor;
    *cursor = o + 2;
    o[0] = (attributes & 0xFE00FF00) | ((uint32_t)x << 23 >> 7) | (uint8_t)y;
    o[1] = (o[1] & ~0xFFFu) | (flags >> 4 & 3) << 10 | (tile & 1023);
}

static void reserve_tiles(uint16_t *tile, unsigned bytes) {
    int got = TAKE_TILES(bytes);
    if (got == -1) {
        MAKE_ROOM(bytes);
        got = TAKE_TILES(bytes);
    }
    *tile = got;
}

static void play_one_of_two(int first) { PLAY(SOUND(RANDOM_BELOW(2) + first)); }

static void fade_energy_shot(EnergyShot *s) {
    s->fading = SPARK_TIME;
    s->shot.frame = SPARK;
}

static inline __attribute__((always_inline)) void launch(const Point *origin, Actor *owner,
                                                         int speed) {
    if (LARGEST_FREE() >= 256)
        ADD_ACTOR(create_energy_shot(0, origin, owner, speed));
}

// Replaces the shot with another, twice as fast, on behalf of its new owner.
static void send_back(EnergyShot *s, Actor *owner) {
    Point p = {s->shot.place.x >> 8, s->shot.place.y >> 8};
    launch(&p, owner, 2);
}

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

ALWAYS Point to_pixels(Point p) { return (Point){p.x >> 8, p.y >> 8}; }

ALWAYS void strike_with(StrikeB *m, int kind, Shot *s) {
    m->hit.source = s->owner_actorvolatile;
    m->hit.direction = s->direction;
    m->hit.attack = ENERGY_ATTACK;
    m->hit.scale = 1024;
    m->area = s->box;
    m->kind = kind;
    m->sender = s;
}

ALWAYS void share_puff_tiles(void) {
    if (SHARED->users++)
        return;
    SHARED->tile = TAKE_TILES(PUFF_BYTES);
    COPY_BYTES(SPRITE_TILES + SHARED->tile * 32, PUFF_PIXELS, PUFF_BYTES);
}

ALWAYS void release_puff_tiles(void) {
    if (--SHARED->users || SHARED->tile == -1)
        return;
    FREE_TILES(SHARED->tile);
    SHARED->tile = -1;
}

// 08019B04
Shot *init_shot(Shot *s, unsigned bytes, Actor *owner) {
    s->methods = SPRITE_TABLE;
    s->tile_bytes = bytes;
    reserve_tiles(&s->tile, bytes);
    s->methods = TABLE_Shot;
    s->uploaded = 0;
    s->owner = owner;
    if (owner) {
        s->direction = owner->direction;
        s->side = owner->side;
    }
    return s;
}

// 08019B4E
void shot_bounds(Shot *s) {
    const Frame *f = s->frame;
    int y = s->place.y >> 8;
    s->box.left = (s->place.x >> 8) - f->x;
    s->box.top = y - f->y;
    s->box.right = s->box.left + f->width;
    s->box.bottom = s->box.top + f->height;
    s->depth = y;
}

// 08019B7C
int shot_in_view(const Shot *s) {
    if (*(const int32_t *)RAM_forced)
        return 1;
    const Rect *view = &DISPLAY->camera;
    switch (s->direction) {
    case 0:
        return s->box.top < view->bottom;
    case 1:
        return s->box.bottom > view->top;
    case 2:
        return s->box.right > view->left;
    case 3:
        return s->box.left < view->right;
    }
    return 0;
}

// 08019BE4
void tick_shot(Shot *s) { METHOD(SetNumber, s, 40)(s, 1); }

// 08019BF4
int shot_project(Shot *s) {
    const Rect *view = &DISPLAY->camera;
    if (!overlap(&s->box, view))
        return 0;
    s->screen = (Point){s->box.left - view->left, s->box.top - view->top};
    return 1;
}

// 08019C44
int draw_shot(const Shot *s, uint32_t **cursor) {
    put_sprite(cursor, s->frame->attributes, s->screen.x, s->screen.y, s->flags, s->tile);
    return s->uploaded != s->frame;
}

// 08019CA6
void upload_shot(Shot *s) {
    const Frame *f = s->uploaded = s->frame;
    COPY(TILES(s->tile), f->pixels, f->width * f->height);
}

// 08019CC4
__attribute__((noipa)) int shot_message(Shot *s, int kind, const void *actor) {
    switch (kind) {
    case 11:
        s->uploaded = 0;
        break;
    case 12:
        METHOD(SetNumber, s, 40)(s, 0);
        break;
    case 17:
    case 18:
        if (s->owner == actor)
            s->owner = 0;
        break;
    }
    return 0;
}

// 08019D00
int answer_from_3(const void *object, int question) {
    (void)object;
    return question >= 3;
}

// 080197B4
EnergyShot *create_energy_shot(EnergyShot *s, const Point *origin, Actor *owner, int speed) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    init_shot(&s->shot, 256, owner);
    s->shot.methods = TABLE_EnergyShot;
    s->shot.place = (Point){origin->x * 256, origin->y * 256};
    s->age = 0;
    s->fading = 0;
    s->shot.frame = s->images = (const Frame *)DATA_effet_tir_energie_0 + 4 * s->shot.direction;
    const Point *unit = (const Point *)DATA_in_create_energy_shot + s->shot.direction;
    s->velocity = (Point){unit->x * speed, unit->y * speed};
    s->shot.flags = 56;
    s->touched = 0;
    s->returned = 0;
    s->ignored = 0;
    s->other = 0;
    shot_bounds(&s->shot);
    play_one_of_two(20);
    return s;
}

// 0801984E
void end_energy_shot(EnergyShot *s) {
    s->fading = SPARK_TIME;
    s->shot.frame = SPARK;
}

// 08019858
void launch_energy_shot(const Point *origin, Actor *owner, int speed) {
    launch(origin, owner, speed);
}

// 08019888
void tick_energy_shot(EnergyShot *s, int hits) {
    if (s->touched) {
        if (s->returned) {
            if (s->other)
                send_back(s, s->other);
            REMOVE_ACTOR(s);
            return;
        }
        s->touched = 0;
        fade_energy_shot(s);
    }
    if (s->fading) {
        if (--s->fading == 0)
            REMOVE_ACTOR(s);
        return;
    }
    s->shot.place.x += s->velocity.x;
    s->shot.place.y += s->velocity.y;
    int image = ++s->age >> 3;
    if (image > 3)
        image = 2 + (image & 1);
    s->shot.frame = s->images + image;
    shot_bounds(&s->shot);
    if (!shot_in_view(&s->shot)) {
        REMOVE_ACTOR(s);
        return;
    }
    if (!TILES_CLEAR(&s->shot.box, DISPLAY->shot_cells)) {
        fade_energy_shot(s);
        return;
    }
    if (!hits || !s->shot.owner)
        return;
    Strike m;
    m.hit.source = s->shot.owner;
    m.hit.direction = s->shot.direction;
    m.hit.attack = (const Attack *)DATA_puff_technique;
    m.hit.scale = 1024;
    m.area = s->shot.box;
    m.kind = s->shot.side;
    m.sender = s;
    if (s->ignored && s->other)
        s->other->vulnerable = 0;
    if (FIRST_RESPONSE(0, &m)) {
        play_one_of_two(48);
        s->touched = 1;
    }
    if (s->ignored && s->other)
        s->other->vulnerable = 1;
}

// 080199F6
int energy_shot_message(EnergyShot *s, int kind, void *argument) {
    switch (kind) {
    case 0: {
        const Strike *m = argument;
        if (s->fading || m->sender == s)
            return 0;
        const Attack *attack = m->hit.attack;
        if (attack->energy > 1 || !overlap(&m->area, &s->shot.box))
            return 0;
        if (attack->energy == 1) {
            if (attack->type == 13)
                return 0;
            fade_energy_shot(s);
        } else {
            send_back(s, PLAYER);
            REMOVE_ACTOR(s);
        }
        return 1;
    }
    case 29:
        s->returned = 1;
        s->other = argument;
        return 1;
    case 30:
        s->ignored = 1;
        s->other = argument;
        return 1;
    }
    return shot_message(&s->shot, kind, argument);
}

// ---------------------------------------------------------------------------
// A wicked bomb launched in a bell (table 0804A2E8), named after his image: she waits on the
// ground and then bursts.

// 0801C6E4.
Bomb *create_bomb(Bomb *s, const Point *at, const Point *velocity, Actor *owner) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    INIT_SHOT(s, 256, owner);
    s->shot.methods = TABLE_Bomb;
    s->velocity = *velocity;
    s->shot.place = (Point){at->x << 8, at->y << 8};
    s->age = 0;
    s->height = 2048;
    s->rise = 512;
    s->shot.frame = BOMB_FRAMES;
    s->shot.flags = 55;
    s->velocity.y -= 512;
    SHOT_BOUNDS(s);
    s->landed = 0;
    return s;
}

// 0801C750
void burst_bomb(Bomb *s) {
    Point p = centre(&s->shot.box);
    REMOVE_ACTOR(s);
    for (int i = 0; i < 4; i++)
        ADD_ACTOR(CREATE_SHARD(&p, &SHARD_SPEEDS[i]));
    if (LARGEST_FREE_B(ACTORS) >= 1024)
        ADD_ACTOR(CREATE_BURST(&p, 56));
    PLAY_B(24);
}

// 0801C80A
void tick_bomb(Bomb *s, int hits) {
    if (s->landed == 0) {
        s->shot.place.x += s->velocity.x;
        s->shot.place.y += s->velocity.y;
        s->velocity.y += 32;
    } else if (s->landed == 1) {
        if (--s->cycle < 0)
            s->cycle = 11;
    }
    int image = ++s->age >> 2 & 3;
    if (image == 3)
        image = 1;
    s->shot.frame = &BOMB_FRAMES[image];
    SHOT_BOUNDS(s);
    if (s->landed == 0) {
        s->rise -= 32;
        s->height += s->rise;
        if (s->height < -3072) {
            s->landed = 1;
            s->fuse = 30;
            s->cycle = 11;
        }
    } else if (s->landed == 1) {
        if (--s->fuse >= 0)
            return;
        if (hits && s->shot.owner_actorvolatile) {
            StrikeB m;
            strike_with(&m, 2, &s->shot);
            BROADCAST(0, &m);
        }
        burst_bomb(s);
    }
}

// 0801C8DC
int bomb_message(Bomb *s, int kind, void *m) { return SHOT_MESSAGE(s, kind, m); }

// ---------------------------------------------------------------------------
// Right missile that leaves a trail (table 0804A368), named after his image; a blow destroys him.

// 0801C900.
Rocket *create_rocket(Rocket *s, const Point *at, int direction, Actor *owner) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    INIT_SHOT(s, 256, owner);
    s->shot.methods = TABLE_Rocket;
    s->shot.place = (Point){at->x << 8, at->y << 8};
    s->shot.frame = &ROCKET_FRAMES[direction];
    s->age = 0;
    s->velocity = ROCKET_SPEEDS[direction];
    s->shot.flags = 56;
    PLAY_B(28);
    SHOT_BOUNDS(s);
    return s;
}

// 0801C978.
void blast_rocket(Rocket *s) {
    Point p = to_pixels(s->shot.place);
    REMOVE_ACTOR(s);
    if (LARGEST_FREE_B(ACTORS) >= 1024)
        ADD_ACTOR(CREATE_FLASH(0, &p, BLAST_FRAMES, 4, 0x2000, 1024, 56));
}

// 0801C9C4
void tick_rocket(Rocket *s, int hits) {
    if ((++s->age & 3) == 0 && LARGEST_FREE_B(ACTORS) >= 64) {
        Point p = {(s->shot.place.x - (s->velocity.x * 2048 >> 8)) >> 8,
                   (s->shot.place.y - (s->velocity.y * 2048 >> 8)) >> 8};
        ADD_ACTOR(CREATE_FLASH(0, &p, TRAIL_FRAMES, 3, 0x2AAA, 64, 56));
    }
    s->shot.place.x += s->velocity.x;
    s->shot.place.y += s->velocity.y;
    SHOT_BOUNDS(s);
    if (!overlap(&DISPLAY->camera, &s->shot.box)) {
        REMOVE_ACTOR(s);
        return;
    }
    if (!TILES_CLEAR(&s->shot.box, DISPLAY->shot_cells)) {
        blast_rocket(s);
        return;
    }
    if (!hits || !s->shot.owner_actorvolatile)
        return;
    StrikeB m;
    strike_with(&m, 0, &s->shot);
    if (!FIRST_RESPONSE_B(ACTORS, 0, &m))
        return;
    PLAY_B(RANDOM_BELOW(2) + 48);
    blast_rocket(s);
}

// 0801CB38
int rocket_message(Rocket *s, int kind, void *data) {
    if (kind != 0)
        return SHOT_MESSAGE(s, kind, data);
    const StrikeB *m = data;
    if (m->sender == s || !overlap(&m->area, &s->shot.box))
        return 0;
    blast_rocket(s);
    return 1;
}

// ---------------------------------------------------------------------------
// Shield of the guard (table 0804B480), created by the player's guard status (08012CF8).

// 0801DFE0
Shield *create_shield(Shield *s, Actor *owner) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    INIT_SHOT(s, 1024, owner);
    s->shot.methods = TABLE_Shield;
    s->size = 0;
    s->held = 1;
    s->shot.flags = 56;
    Rect image;
    IMAGE_BOUNDS(&image, s->shot.owner_actorvolatile);
    Point p = centre(&image);
    s->shot.frame = SHIELD_FRAMES;
    s->shot.place = (Point){p.x << 8, p.y << 8};
    SHOT_BOUNDS(s);
    const Actor *a = s->shot.owner_actorvolatile;
    s->shot.depth = (a->place.y >> 8) + (a->foot_height >> 1) + 1;
    return s;
}

// ---------------------------------------------------------------------------
// Lure following an actor (table 0804B480; common src/enemies/rules.c).

// 0801E080
void tick_glow(Glow *g) {
    if (g->growing) {
        if (++g->age >= 56)
            g->age = 24;
    } else if (g->age >= 24) {
        g->age = 23;
    } else if (g->age > 0) {
        g->age--;
    }
    Rect image;
    IMAGE_BOUNDS(&image, g->owner);
    g->place.x = (image.left + image.right) >> 1 << 8;
    g->place.y = (image.top + image.bottom) >> 1 << 8;
    g->frame = &GLOW_FRAMES[g->age >> 3];
    SHOT_BOUNDS(g);
    g->order = (g->owner->y256 >> 8) + (g->owner->foot_height >> 1) + 1;
}

// 0801E122
int glow_visible(Glow *g) {
    if (g->age & 1)
        return 0;
    if (!g->age && !g->growing)
        return 0;
    return SHOT_PROJECT(g);
}

// 080246B4
Puff *create_puff(Puff *p, const Point *from, Actor *owner) {
    if (!p && !(p = ALLOCATE(sizeof *p)))
        return p;
    INIT_SHOT(p, 64, owner);
    p->shot.methods = PUFF_METHODS;
    DROP_TILES(p);
    share_puff_tiles();
    int direction = owner->direction;
    p->age = 0;
    p->shot.place.x = from->x << 8;
    p->shot.place.y = from->y << 8;
    p->step = 0;
    p->hit = 0;
    p->frames = PUFF_FRAMES + direction * PUFF_LENGTH;
    p->shot.frame = p->frames;
    p->velocity.x = RANDOM(192) + PUFF_STEPS[direction].x - 96;
    p->velocity.y = RANDOM(192) + PUFF_STEPS[direction].y - 96;
    p->shot.flags = 0x38;
    SHOT_BOUNDS(p);
    return p;
}

// 08024768
void destroy_puff(Puff *p, int self) {
    p->shot.methods = PUFF_METHODS;
    release_puff_tiles();
    p->shot.methods = SPRITE_METHODS;
    if (p->shot.tile != NO_TILE)
        FREE_TILES(p->shot.tile);
    p->shot.methods = OBJECT_METHODS;
    if (self)
        FREE(p);
}

// 080247BE
void tick_puff(Puff *p, int strikes) {
    p->shot.place.x += p->velocity.x;
    p->shot.place.y += p->velocity.y;
    p->step = ++p->age >> 2;
    if (p->step >= PUFF_LENGTH) {
        REMOVE_ACTOR(p);
        return;
    }
    p->shot.frame = p->frames + p->step;
    SHOT_BOUNDS(p);
    if (!strikes || !p->shot.owner || p->hit)
        return;
    Actor *target = PLAYER;
    if (!target || !target->vulnerable)
        return;

    HitMessage message;
    Rect *area = &message.area, body;
    area->left = (p->shot.place.x >> 8) - 8;
    area->top = (p->shot.place.y >> 8) - 8;
    area->right = area->left + 16;
    area->bottom = area->top + 16;
    HIT_BOX(&body, target);
    if (body.left >= area->right || area->left >= body.right || body.top >= area->bottom ||
        area->top >= body.bottom)
        return;

    message.side = p->shot.side;
    message.hit.direction = p->shot.direction;
    message.hit.strength = 51.2f;
    message.hit.technique = PUFF_TECHNIQUE;
    message.hit.attacker = p->shot.owner;
    message.hit.source = p;
    p->hit = 1;
    if (NOW - SHARED->last_hit > 128)
        SHARED->last_hit = NOW;
    ROLL_DAMAGE(target, &message.hit);
    METHOD(void (*)(Actor *, Hit *), target, 92)(target, &message.hit);
    if (METHOD(Int2, target, 52)(target, STATE_23))
        METHOD(Void2, target, 40)(target, STATE_IDLE);
}

// 080248DC
int draw_puff(const Puff *p, uint32_t **list) {
    uint32_t *sprite = *list;
    const Frame *f = p->shot.frame;
    *list = sprite + 2;
    sprite[0] =
        (f->attributes & 0xfe00ff00) | (p->shot.screen.x & 0x1ff) << 16 | (p->shot.screen.y & 0xff);
    unsigned tile = SHARED->tile + ((int32_t)(f->pixels_uintptr_t - PUFF_PIXELS) >> 5);
    sprite[1] = (sprite[1] & ~0xfffu) | (tile & 0x3ff) | (p->shot.flags >> 4 & 3) << 10;
    return 0;
}

// 08024978
int puff_message(Puff *p, int message, void *data) {
    switch (message) {
    case MESSAGE_SUSPEND:
        release_puff_tiles();
        return 0;
    case MESSAGE_RESUME:
        share_puff_tiles();
        return 0;
    }
    return SHOT_MESSAGE(p, message, data);
}

// 080249E0
void spawn_puff(const Point *from, Actor *owner) {
    if (LARGEST_FREE_TILES() < 5120 || 128 - ACTOR_COUNT < 4)
        return;
    APPEND_ACTOR(create_puff(0, from, owner));
}
