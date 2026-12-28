// Effects of techniques: shrapnel, Dragon of Dragon Fist Explosion, Ghosts of Gotenks, Energy
// Sword.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Dragon Dragon;
typedef struct Frame Frame;
typedef struct Rule Rule;
typedef struct Shot Shot;
typedef struct Sprite Sprite;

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
    uint32_t commands[2]; // +396: sequence of orders
    uint8_t unknown404[8];
    uint32_t footprint; // +412: right-of-way to the ground, read by 080097C2
    union {
        Point place; // +416: 1/256 of pixel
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
    uint8_t side;       // +464: camp copied in the blows
    uint8_t unknown465[31];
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

// Common start of displayed objects.
struct Sprite {
    union {
        uintptr_t methods; // +0
        uint32_t place;    // +0: attributes 0 and 1, then attribute 2
    };
    union {
        int32_t depth; // +4
        uint32_t tile; // +4: attributes 0 and 1, then attribute 2
    };
    uint8_t flags; // +8: bits 4 and 5 = priority
    uint8_t unknown9[3];
    uint16_t tile_uhalf; // +12
    uint16_t tile_bytes; // +14
};
_Static_assert(sizeof(Sprite) == 16, "Sprite");

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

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
    Actor *owner;          // +28
    Point place;           // +32: 1/256 of pixel
    Rect box;              // +40
    Point screen;          // +56
};
_Static_assert(sizeof(Shot) == 64, "Shot");

typedef struct {
    int16_t x, y;
} Point16;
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
    uint8_t kind, pad1[3]; // 0: an enemy hit, 1: a player hit
    Rect area;             // +4
    Hit hit;               // +20
    void *sender;          // +48
} Strike;

typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;
typedef struct {
    int32_t count;
    Actor *actors[];
} List;

struct Dragon {
    Shot shot;
    uint8_t bursting, pad41[3]; // +40: bursts, without hitting any more
    int32_t burst_time;         // +44
    Dragon *ahead, *behind;     // +48: next piece towards the head, towards the tail
    Point turned; // +50: deviation already taken by the head, not more than 56 and 32 in steps 3
    const Keys *keys;    // +58: keys that guide the head
    const Frame *frames; // +5C: body, then three head images
    int32_t drawn;       // +60: already drawn in this image
};

typedef struct {
    uintptr_t methods;
} Action;
typedef Action *(*CreateAction)(const Rule *, Actor *);

struct Rule {
    CreateAction create;
    int (*receive)(const Rule *, Actor *, const Hit *);
    void *finish;
    union {
        int32_t value;
        const Rule *only;
    };                 // +12
    const Rule *child; // +16
};

// Action that envelops another, advanced as long as its +20 method is true (080342A8).
typedef struct {
    uintptr_t methods;
    Action *child;   // +4
    int32_t entered; // +8
    int32_t value;   // +12
} Condition;

typedef struct {
    uintptr_t methods;
    int32_t speed;
} ChaseEnemy; // table 0804D2A8, speed in 1/256 of pixel

typedef struct {
    Actor *owner;
    int32_t depth;
    uintptr_t stack[10];
    int32_t pending; // +30
    void *retired[7];
} Controller;

typedef struct {
    Actor actor;
    uint8_t unknown224[4];
    Controller controller; // +228: behavior, like that of an enemy
    uint8_t unknown278[4];
} Ghost;

typedef struct {
    int32_t experience, health;
    int32_t behavior; // +8
    uint8_t unknown12[16];
} Definition;

typedef void (*Void1)(void *);

typedef struct {
    int32_t x, y; // +00
    uint8_t unknown8[16];
    Rect camera; // +18
    uint8_t unknown28[28];
    int32_t matrix[4]; // +44: out of 1024
    uint8_t unknown54[60];
    int32_t flying; // +90
    uint8_t unknown94[24];
    const uint32_t *shot_cells; // +AC: free boxes for shooting
} Display;

typedef struct {
    uint32_t unknown0;
    int32_t count;
    void *items[128];
} Manager; // active actors

typedef struct {
    uintptr_t methods;
    int32_t depth;                 // +04
    uint8_t flags, pad9[3];        // +08
    uint16_t tile, tile_bytes;     // +0C
    Point place, screen;           // +10
    Rect box;                      // +20: on the map
    const Frame *uploaded, *frame; // +30
    uint32_t fraction;             // +38: part of image, on 65536
    int32_t count;                 // +3C: images remaining; number of images in loop
    int32_t speed;                 // +40: on 65536
    const Frame *first;            // +44: only in the brilliance loop
} Flash;

typedef struct {
    Shot shot;
    int32_t age;         // +40: 80, it is loaded
    const Frame *frames; // +44: five load images, left or right
} EnergySword;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define CHANGE_STATE(a, n) METHOD(void (*)(Actor *, int), a, 40)(a, n)
#define IN_STATE(a, n) METHOD(int (*)(const Actor *, int), a, 52)(a, n)
#define STATE_WALK 1
#define DRAGON_ATTACK ((const Attack *)DATA_dragon_attack)
#define TOUCH_ATTACK ((const Attack *)DATA_energy_attack)
#define KEY_RIGHT 0x10
#define KEY_LEFT 0x20
#define KEY_UP 0x40
#define KEY_DOWN 0x80
#define ACTORS ((uint8_t *)RAM_actors)
#define EFFECTS RAM_sound_effects // 03003898 + 0x5C4
#define ENEMIES ((const List *)RAM_enemies)
#define DIRECTIONS ((const Point *)DATA_directions_07268c) // not d-one pixel per direction
#define SOUND(n) (DATA_sound + 12 * (n))
#define NO_TILE 0xFFFF
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define RELEASE(block) CALL(void (*)(void *), ROM_free_block)(block)
#define FREE_TILES(tile) CALL(void (*)(void *, unsigned), ROM_free_tiles)(ACTORS, tile)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define REMOVE_ACTOR(o) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, o)
#define BROADCAST(kind, m)                                                                         \
    CALL(int (*)(void *, int, const void *), ROM_broadcast_event)(ACTORS, kind, m)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define DIVIDE(by, value) CALL(int (*)(int, int), ROM_divide)(by, value)
#define PLAY(sound)                                                                                \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, sound, 64, 0)
#define IMAGE_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_image_bounds)(out, a)
#define SET_ACTOR_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define CREATE_BURST(p, flags)                                                                     \
    CALL(void *(*)(void *, const Point *, int), ROM_create_burst_flash)(0, p, flags)
#define TILE_ADDRESS(tile) ((MEM_VRAM + 0x10000) + (tile) * 32)
#define INIT_SHOT(s, bytes, owner)                                                                 \
    CALL(void *(*)(void *, unsigned, Actor *), ROM_init_shot)(s, bytes, owner)
#define SHOT_BOUNDS(s) CALL(void (*)(void *), ROM_shot_bounds)(s)
#define SHOT_PROJECT(s) CALL(int (*)(void *), ROM_shot_project)(s)
#define DRAW_SHOT(s, cursor) CALL(int (*)(const void *, Sprite **), ROM_draw_shot)(s, cursor)
#define DRAGON_FRAMES ((const Frame *)DATA_dragon_frames) // four per direction
#define DRAGON_TURN 768
#define GHOST_STATES ((void *const *)DATA_ghost_states) // 23 states per number
#define DISPLAY ((const Display *)RAM_display)
#define OBJECT_TILES (MEM_VRAM + 0x10000)
#define SPRITE_TABLE TABLE_TiledSprite // Basic class of objects displayed
#define TAKE_TILES(bytes) CALL(int (*)(void *, unsigned), ROM_take_tiles)(ACTORS, bytes)
#define MAKE_ROOM(bytes) CALL(void (*)(void *, unsigned), ROM_make_tile_room)(ACTORS, bytes)
#define FLASH_BYTES 68
enum { DOWN, UP, LEFT, RIGHT }; // directions; ^ 1 gives the opposite
#define FIRST_RESPONSE(kind, m)                                                                    \
    CALL(int (*)(void *, int, const void *), ROM_first_response)(ACTORS, kind, m)
#define INIT_SHOT_B(s, bytes, owner)                                                               \
    CALL(void (*)(Shot *, unsigned, Actor *), ROM_init_shot)(s, bytes, owner)
#define SWORD_FRAMES ((const Frame *)DATA_sword_frames)
#define SWORD_CHARGED 80

// The turn: the image of the actor (2 to 9) gives the sword (10 to 17), which gives the direction
// of the blow.
#define SPIN_FIRST 2

#define SPIN_IMAGES ((const uint8_t *)DATA_spin_images) // 10-17; eight more, for a right-wing actor
#define SPIN_DIRECTIONS ((const uint8_t *)DATA_spin_directions)
#define ALLOC (ROM_allocate_block | 1)
#define RANDOM_BELOW_B (ROM_random_below | 1)
#define CREATE_FLASH                                                                               \
    CALL(void *(*)(void *, const Point *, uintptr_t, int, int, int, int), (ROM_create_flash | 1))
#define RANDOM CALL(int (*)(int), RANDOM_BELOW_B)
ALWAYS int absolute(int v) { return v < 0 ? -v : v; }

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

ALWAYS Point along(int direction_x, int direction_y, int length) {
    return (Point){direction_x * length, direction_y * length};
}

// Common destructor of tiled objects: both tables are those of the basic classes.
ALWAYS void destroy_sprite(void *object, uint16_t tile, int release) {
    *(uintptr_t *)object = TABLE_TiledSprite;
    if (tile != NO_TILE)
        FREE_TILES(tile);
    *(uintptr_t *)object = TABLE_Sprite;
    if (release)
        RELEASE(object);
}

ALWAYS void strike_with_dragon(Dragon *s, int scale) {
    Strike m;
    m.hit.source = s->shot.owner;
    m.hit.direction = s->shot.direction;
    m.hit.attack = DRAGON_ATTACK;
    m.hit.scale = scale;
    m.kind = 1;
    m.sender = s;
    m.area = s->shot.box;
    BROADCAST(0, &m);
}

ALWAYS void replace_by_flash(Dragon *s) {
    Point p = centre(&s->shot.box);
    REMOVE_ACTOR(s);
    ADD_ACTOR(CREATE_BURST(&p, 56));
}

ALWAYS int on_view(const Rect *box, const Rect *view) {
    return box->left < view->right && view->left < box->right && box->top < view->bottom &&
           view->top < box->bottom;
}

ALWAYS uintptr_t tile_address(int tile) { return OBJECT_TILES + tile * 32; }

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
ALWAYS void put_sprite(uint32_t **cursor, uint32_t attributes, int x, int y, int tile,
                       int priority) {
    uint32_t *o = *cursor;
    o[0] = (attributes & 0xFE00FF00) | (x & 0x1FF) << 16 | (y & 0xFF);
    o[1] = (o[1] & ~0xFFFu) | (tile & 0x3FF) | priority << 10;
    *cursor = o + 2;
}

ALWAYS void set_flash_box(Flash *f) {
    const Frame *m = f->frame;
    f->box.left = f->place.x - m->x;
    f->box.top = f->place.y - m->y;
    f->box.right = f->box.left + m->width;
    f->box.bottom = f->box.top + m->height;
}

static void play_blow(void) { PLAY(SOUND(RANDOM_BELOW(2) + 48)); }

// ---------------------------------------------------------------------------
// Sclat: a series of images in a fixed place, played once (0804CF3C) or in a loop (0804B9E0).

// 0802A7F4
void frame_box(Flash *f) { set_flash_box(f); }

// 0802A7B4
void tick_looping_flash(Flash *f) {
    f->fraction += f->speed;
    if (f->fraction >> 16) {
        f->frame += (int32_t)f->fraction >> 16;
        if (f->frame >= f->first + f->count)
            f->frame = f->first;
        frame_box(f);
    }
    f->fraction &= 0xFFFF;
}

// 0802A81C
Flash *create_flash(Flash *f, const Point *at, const Frame *frames, int count, int speed, int bytes,
                    int flags) {
    if (!f && !(f = ALLOCATE(FLASH_BYTES)))
        return 0;
    f->methods = SPRITE_TABLE;
    f->tile_bytes = bytes;
    f->tile = reserve_tiles(bytes);
    f->methods = TABLE_Flash;
    f->place = *at;
    f->frame = frames;
    f->count = count;
    f->speed = speed;
    f->fraction = 0;
    f->uploaded = 0;
    f->flags = flags;
    f->depth = f->place.y;
    set_flash_box(f);
    return f;
}

// 0802A8AA
void advance_flash(Flash *f) {
    f->fraction += f->speed;
    int step = (int32_t)f->fraction >> 16;
    if (step) {
        f->frame += step;
        f->count -= step;
        if (f->count <= 0) {
            REMOVE_ACTOR(f);
            return;
        }
        set_flash_box(f);
    }
    f->fraction &= 0xFFFF;
}

// 0802A904
int visible_flash(Flash *f) {
    f->screen = (Point){f->box.left - DISPLAY->camera.left, f->box.top - DISPLAY->camera.top};
    return on_view(&f->box, &DISPLAY->camera);
}

// 0802A950
int draw_flash(const Flash *f, uint32_t **cursor) {
    put_sprite(cursor, f->frame->attributes, f->screen.x, f->screen.y, f->tile, 3);
    return f->frame != f->uploaded;
}

// 0802A9A8
void upload_flash(Flash *f) {
    const Frame *m = f->frame;
    f->uploaded = m;
    COPY(tile_address(f->tile), m->pixels, m->width * m->height);
}

// 0802A9C6
int flash_message(Flash *f, int kind) {
    if (kind == 11)
        f->uploaded = 0;
    if (kind == 12)
        METHOD(Void1, f, 8)(f);
    return 0;
}

// 0802A9EC
int flash_answer(const Flash *f, int kind) {
    (void)f;
    return kind >= 2;
}

// ---------------------------------------------------------------------------
// Energy Sword (table 0804B4AC). The actor rotates the place and turns it itself
// (src/attacks/techniques.c).

// 08037C1C.
EnergySword *create_energy_sword(EnergySword *s, Actor *owner, const Point *place) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    INIT_SHOT_B(&s->shot, 1024, owner);
    s->shot.sprite.methods = TABLE_EnergySword;
    s->age = 0;
    s->shot.place = (Point){place->x << 8, place->y << 8};
    s->frames = owner->direction == RIGHT ? SWORD_FRAMES + 5 : SWORD_FRAMES;
    s->shot.frame = s->frames;
    SHOT_BOUNDS(&s->shot);
    return s;
}

// 08037C72
void swing_energy_sword(EnergySword *s, const Actor *a) {
    int image = SPIN_IMAGES[(a->direction == RIGHT ? 8 : 0) + a->frame - SPIN_FIRST];
    s->shot.frame = SWORD_FRAMES + image;
    SHOT_BOUNDS(&s->shot);
    Strike m;
    m.hit.source = s->shot.owner;
    m.hit.direction = SPIN_DIRECTIONS[image - 10];
    m.hit.attack = (const Attack *)DATA_in_swing_energy_sword;
    m.hit.scale = 10 * 1024;
    m.area = s->shot.box;
    m.kind = s->shot.side;
    m.sender = s;
    if (FIRST_RESPONSE(0, &m))
        play_blow();
}

// 08037D1E
void tick_sword_charge(EnergySword *s) {
    if (s->age >= SWORD_CHARGED)
        return;
    s->shot.frame = &s->frames[s->age++ >> 4];
    SHOT_BOUNDS(&s->shot);
}

// 08038AD8
Dragon *create_dragon(Dragon *s, Actor *owner, const Point *at, int rank, Dragon *behind) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    INIT_SHOT(s, rank ? 1024 : 4096, owner);
    s->shot.methods = TABLE_Dragon;
    s->shot.place = (Point){at->x << 8, at->y << 8};
    s->shot.flags = 56;
    s->behind = behind;
    s->burst_time = 0;
    s->bursting = 0;
    s->turned = (Point){0, 0};
    s->frames = DRAGON_FRAMES + 4 * owner->direction;
    if (!rank) {
        s->frames++;
        s->ahead = 0;
        s->keys = METHOD(const Keys *(*)(Actor *), owner, 132)(owner);
    } else {
        Point p = along(DIRECTIONS[owner->direction].x, DIRECTIONS[owner->direction].y, 6 - rank);
        p.x += at->x;
        p.y += at->y;
        s->ahead = create_dragon(0, owner, &p, rank - 1, s);
        ADD_ACTOR(s->ahead);
        s->keys = 0;
    }
    s->shot.frame = s->frames;
    SHOT_BOUNDS(s);
    return s;
}

// 08038BB2
void destroy_dragon(Dragon *s, int release) { destroy_sprite(s, s->shot.tile, release); }

// 08038BDC
void burst_dragon_from_head(Dragon *s) {
    if (s->behind)
        burst_dragon_from_head(s->behind);
    replace_by_flash(s);
}

// 08038C32
void tick_dragon(Dragon *s, int hits) {
    if (s->ahead) {
        if (s->behind) {
            Point *p = &s->shot.place;
            int x = (s->behind->shot.place.x + s->ahead->shot.place.x) >> 1;
            int y = (s->behind->shot.place.y + s->ahead->shot.place.y) >> 1;
            p->x = ((p->x * 768 >> 8) + x) >> 2;
            p->y = ((p->y * 768 >> 8) + y) >> 2;
        }
    } else if (s->bursting == 1) {
        if (++s->burst_time >= 24) {
            burst_dragon_from_head(s);
            return;
        }
        s->shot.frame = s->frames + (s->burst_time >> 3);
    } else {
        if (s->keys->held & KEY_LEFT) {
            if (s->turned.x > -56) {
                s->turned.x -= 3;
                s->shot.place.x -= DRAGON_TURN;
            }
        } else if (s->keys->held & KEY_RIGHT) {
            if (s->turned.x < 56) {
                s->turned.x += 3;
                s->shot.place.x += DRAGON_TURN;
            }
        }
        if (s->keys->held & KEY_UP) {
            if (s->turned.y > -32) {
                s->turned.y -= 3;
                s->shot.place.y -= DRAGON_TURN;
            }
        } else if (s->keys->held & KEY_DOWN) {
            if (s->turned.y < 32) {
                s->turned.y += 3;
                s->shot.place.y += DRAGON_TURN;
            }
        }
    }
    SHOT_BOUNDS(s);
    if (s->shot.owner && hits && !s->bursting)
        strike_with_dragon(s, 328);
    const Frame *f = s->shot.frame;
    if (s->shot.uploaded == f)
        return;
    s->shot.uploaded = f;
    COPY(TILE_ADDRESS(s->shot.tile), f->pixels, f->width * f->height);
}

// 08038DEC
void burst_dragon(Dragon *s) {
    if (s->ahead)
        burst_dragon(s->ahead);
    replace_by_flash(s);
}

// 08038E42
void finish_dragon(Dragon *s) {
    s->bursting = 1;
    while (s->ahead) {
        s = s->ahead;
        s->bursting = 1;
    }
    strike_with_dragon(s, 2560);
}

// 08038E8A
void advance_dragon(Dragon *s, const int32_t *step) {
    if (s->ahead) {
        int32_t faster = *step + 32;
        advance_dragon(s->ahead, &faster);
    }
    s->shot.place.x += DIRECTIONS[s->shot.direction].x * *step;
    s->shot.place.y += DIRECTIONS[s->shot.direction].y * *step;
}

// 08038EC6
int project_dragon(Dragon *s) {
    s->drawn = 0;
    return SHOT_PROJECT(s);
}

// 08038ED2
int draw_dragon(Dragon *s, Sprite **cursor) {
    if (s->drawn)
        return 0;
    s->drawn = 1;
    Dragon *first = s->shot.direction == 1 ? s->behind : s->ahead;
    if (first)
        METHOD(int (*)(Dragon *, Sprite **), first, 16)(first, cursor);
    DRAW_SHOT(s, cursor);
    return 0;
}

// 08038F2C
int tick_chase_enemy(const ChaseEnemy *action, Actor *a) {
    if (!ENEMIES->count)
        return 0;
    Rect box;
    IMAGE_BOUNDS(&box, a);
    Point here = centre(&box), way = {0, 0};
    int nearest = 0x7FFFFFFF;
    for (int i = 0; i < ENEMIES->count; i++) {
        IMAGE_BOUNDS(&box, ENEMIES->actors[i]);
        Point there = centre(&box);
        int dx = there.x - here.x, dy = there.y - here.y;
        int distance = dx * dx + dy * dy;
        if (distance < nearest) {
            nearest = distance;
            way = (Point){dx, dy};
        }
    }
    int width = absolute(way.x), height = absolute(way.y), longest;
    if (width > height) {
        longest = width;
        a->direction = way.x > 0 ? 3 : 2;
    } else {
        longest = height;
        a->direction = way.y > 0 ? 0 : 1;
    }
    if (longest < 4)
        return 0;
    if (!IN_STATE(a, STATE_WALK))
        CHANGE_STATE(a, STATE_WALK);
    int x = way.x * 256 * action->speed >> 8, y = way.y * 256 * action->speed >> 8;
    x = DIVIDE(longest << 8, x << 8);
    y = DIVIDE(longest << 8, y << 8);
    a->x += x;
    a->y += y;
    return 1;
}

// 08039078
Action *create_chase_enemy(const Rule *rule) {
    int speed = rule->value;
    ChaseEnemy *action = ALLOCATE(sizeof *action);
    if (action)
        *action = (ChaseEnemy){TABLE_ChaseEnemyAction, speed};
    return (Action *)action;
}

// 0803909C
int body_touches(const Condition *condition, Actor *a) {
    (void)condition;
    Strike m;
    m.hit.source = a;
    m.hit.direction = a->direction;
    m.hit.attack = TOUCH_ATTACK;
    m.hit.scale = 4096;
    IMAGE_BOUNDS(&m.area, a);
    m.kind = a->side;
    m.sender = a;
    if (!BROADCAST(0, &m))
        return 0;
    PLAY(SOUND(48 + RANDOM_BELOW(2)));
    return 1;
}

// 08039102
Action *create_if_body_touches(const Rule *rule, Actor *a) {
    Action *child = rule->only->create(rule->only, a);
    Condition *c = ALLOCATE(12);
    if (c) {
        c->methods = TABLE_IfBodyTouchesCondition;
        c->child = child;
    }
    return (Action *)c;
}

// 08039134
Ghost *create_ghost(Ghost *s, const Sheet *sheet, const Definition *kind, const Point *at) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    Point16 place = {at->x, at->y};
    CALL(void *(*)(Ghost *, const Sheet *, void *, const Point16 *), ROM_create_companion)
    (s, sheet, (void *)RAM_idle_001b0c, &place);
    s->actor.methods = TABLE_Ghost;
    Controller *c = &s->controller;
    c->depth = 0;
    c->pending = 0;
    c->owner = &s->actor;
    CALL(void (*)(Controller *, int), ROM_push_behavior)(c, kind->behavior);
    return s;
}

// 08039182
void destroy_ghost(Ghost *s, int release) {
    s->actor.methods = TABLE_Ghost;
    CALL(void (*)(Controller *, int), ROM_destroy_control)(&s->controller, 0);
    CALL(void (*)(Ghost *, int), ROM_destroy_companion)(s, 0);
    if (release)
        RELEASE(s);
}

// 080391AC
void replace_ghost_behavior(Ghost *s, int behavior) {
    CALL(void (*)(Controller *, int), ROM_replace_behavior)(&s->controller, behavior);
}

// 080391BA
int hurt_ghost(Ghost *s) {
    (void)s;
    return 0;
}

// 080391BE
void heal_ghost(void) {}

// 080391C0
void set_ghost_state(Ghost *s, int n) { SET_ACTOR_STATE(&s->actor, GHOST_STATES[n]); }

// 080391CE
int ghost_in_state(const Ghost *s, int n) {
    return s->actor.state == GHOST_STATES[n] &&
           CALL(int (*)(const Actor *, int), ROM_shows_state)(&s->actor, n);
}

// 080391EC
void tick_ghost(Ghost *s) {
    CALL(void (*)(Actor *), ROM_tick_base_actor)(&s->actor);
    CALL(void (*)(Controller *), ROM_update_behavior)(&s->controller);
}

// 08039200
int ghost_message(Ghost *s, int kind, void *argument) {
    return CALL(int (*)(Actor *, int, void *), ROM_box_message)(&s->actor, kind, argument);
}

// 0801952C
void *create_burst_flash(void *s, const Point *p, int flags) {
    if (!s) {
        s = CALL(void *(*)(unsigned), ALLOC)(68);
        if (!s)
            return 0;
    }
    int rate = RANDOM(4096) + 4096;
    CREATE_FLASH(s, p, DATA_blast_frames, 4, rate, 1024, flags);
    *(uintptr_t *)s = TABLE_BurstFlash;
    return s;
}
