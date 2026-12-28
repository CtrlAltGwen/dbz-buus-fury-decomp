// Frozen and transformed player states.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;

typedef struct {
    int32_t x, y;
} Point;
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
    uintptr_t methods; // +0
    int32_t depth;     // +4
    uint8_t flags;     // +8: bits 4 and 5 = priority
    uint8_t unknown9[3];
    uint16_t tile;       // +12
    uint16_t tile_bytes; // +14
    uint8_t direction;   // +16: 0 low, 1 high, 2 left, 3 right
    uint8_t frame;       // +17: 0 low, 1 high, 2 left, 3 right
    uint16_t timer;      // +18
    void *state;         // +20
    void *motion;        // +24
    uint8_t unknown28[28];
    const uint8_t *remap; // +56: color conversion
    uint8_t unknown60[20];
    const Animation *animation; // +80
    uint8_t unknown84[4];
    const Sheet *sheet; // +88: chart
    uint8_t unknown92[16];
    int32_t screen_x; // +108
    int32_t screen_y; // +112
    uint8_t unknown116[256];
    int16_t offset_x; // +372: image shift
    int16_t offset_y; // +374: image shift
    uint8_t unknown376[20];
    uint8_t commands[8]; // +396
    uint8_t unknown404[12];
    Point place; // +416: in 1/256 of pixel
    uint8_t unknown424[36];
    int32_t vulnerable; // +460
    uint8_t unknown464[20];
    int32_t step; // +484: number of rules set, increase and compare
    uint8_t unknown488[8];
    Actor *followers; // +496
    Actor *leader;    // +500
    Actor *next;      // +504: followers of the same leader
    Actor *previous;  // +508: followers of the same leader
    uint8_t unknown512[4];
    int32_t follower_count; // +516
    uint8_t unknown520[28];
};
_Static_assert(sizeof(Actor) == 548, "Actor");

typedef void (*Void1)(void *);
typedef void (*SetNumber)(void *, int);
typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y, z;
} Point3;
typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;
typedef struct {
    uint8_t bytes[12];
} Frame;

// Base of fire (08019B04).
typedef struct {
    uintptr_t methods;
    int32_t depth;                     // +04
    uint8_t flags, pad9[3];            // +08
    uint16_t tile, tile_bytes;         // +0C
    uint8_t direction, side, pad18[2]; // +10
    const Frame *uploaded, *frame;     // +14
    Actor *volatile owner;             // +1C: zero when missing; original read it again after test
    Point place;                       // +20: in 1/256 of pixel
    Rect box;                          // +28: on the map
    Point screen;                      // +38
} Shot;

// Shooting to a point; it freezes what it touches.
typedef struct {
    Shot shot;
    Point velocity; // +40
    int32_t age;    // +48
    int32_t second; // +4C: the second of its two images is shown
    uint32_t unknown50;
} FreezeShot;

typedef struct {
    uint8_t direction, pad1[3];
    int32_t scale;      // +04: out of 1024
    const void *attack; // +08
    void *source;       // +0C
    int32_t critical;   // +10
    uint32_t raw;
    int32_t damage; // +18: × 1024
} Hit;

// Message 0: A hit on a map area.
typedef struct {
    uint8_t kind, pad1[3];
    Rect area;    // +04
    Hit hit;      // +14
    void *sender; // +30
} Strike;

typedef struct {
    uintptr_t methods;
    int32_t left;
} FrozenHandler; // player's frozen kick manager
typedef struct {
    uintptr_t methods;
    FrozenHandler *handler;
    int32_t strength;
} FrozenState;

typedef struct {
    Point3 eye;           // +00
    int32_t angle, pitch; // +0C: heading, inclination
    int32_t farthest;     // +14: depth beyond which nothing is shown
    Rect view;            // +18: in pixels
    uint8_t unknown28[0x1C];
    int32_t matrix[6];   // +44: plane; 0 to 3 rotation, 4 and 5 translation
    int32_t matrix3[12]; // +5C: space
    uint8_t unknown8c[0x20];
    const uint32_t *shot_cells; // +AC: free boxes for shooting
} Display;

typedef struct {
    volatile uint8_t level;
    uint8_t max;
} SkillLevel; // level: written and then reread until match

typedef struct {
    uint8_t unknown0[20];
    uint8_t form; // +14: FORMS line
    uint8_t unknown15;
    int16_t hp, max_hp; // +16
    uint8_t unknown1a[20];
    SkillLevel skills[7]; // +2E
    uint8_t unknown3c[44];
} Member;

typedef struct {
    uint8_t active; // +000: Character played
    uint8_t unknown1[0x4F7];
    Member members[9]; // +4F8
} GameData;

typedef struct {
    uint8_t bytes[24];
} Form;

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
    uintptr_t methods;
    int32_t moves;
} HopState; // move: 1 left, 2 right; 3 higher, 6 lower
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)

// Animation rangs in the graphic sheet.
enum {
    ANIMATION_STAND,
    ANIMATION_WALK,
    ANIMATION_PUFF = 3,
    ANIMATION_STRIKE = 4,
    ANIMATION_ACT = 18,
    ANIMATION_FROZEN = 21,
};

#define STATE_IDLE 0
#define ANY_BUTTON 0xF3 // anything except Select and Start
enum {
    MESSAGE_STRIKE = 0,
    MESSAGE_HAS_SHEET = 5,
    MESSAGE_FRAME = 12,
    MESSAGE_HIDE_TIME = 28,
    MESSAGE_SHOT_BACK,
    MESSAGE_SHOT_IGNORED
};
#define KEYS ((const volatile Keys *)RAM_input)
#define DISPLAY ((const Display *)RAM_display)
#define ACTORS ((void *)RAM_actors)
#define PLAYER (*(Actor **)RAM_player)
#define USUAL_HITS ((void *)RAM_default_hit_handler) // player's ordinary kick manager
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define RELEASE(block) CALL(Void1, ROM_free_block)(block)
#define DIVIDE(by, value) CALL(int (*)(int, int), ROM_divide)(by, value)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define REMOVE_ACTOR(o) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, o)
#define FIRST_RESPONSE(kind, m)                                                                    \
    CALL(void *(*)(void *, int, const void *), ROM_first_response)(ACTORS, kind, m)
#define LARGEST_FREE() CALL(int (*)(const void *), ROM_largest_free_tiles)(ACTORS)
#define TILES_CLEAR(area, cells)                                                                   \
    CALL(int (*)(const Rect *, const uint32_t *), ROM_tiles_clear)(area, cells)
#define IMAGE_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_image_bounds)(out, a)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_STATE(a, state) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, state)
#define SET_HIT_HANDLER(a, h) CALL(void (*)(Actor *, void *), ROM_set_hit_handler)(a, h)
#define INIT_SHOT(s, bytes, owner)                                                                 \
    CALL(void (*)(void *, unsigned, Actor *), ROM_init_shot)(s, bytes, owner)
#define SHOT_BOUNDS(s) CALL(Void1, ROM_shot_bounds)(s)
#define SHOT_MESSAGE(s, kind, m)                                                                   \
    CALL(int (*)(void *, int, const void *), ROM_shot_message)(s, kind, m)

// (bright or 0, point, images, number, images by 1/65536 d'image de jeu, bytes de tiles, flags)
#define CREATE_FLASH                                                                               \
    CALL(void *(*)(void *, const Point *, const Frame *, int, int, int, int), ROM_create_flash)

enum { DOWN, UP, LEFT, RIGHT }; // directions; ^ 1 gives the opposite
#define KEY_RIGHT 16
#define KEY_LEFT 32
#define KEY_UP 64
#define KEY_DOWN 128
#define KEY_ARROWS 240
#define KEYS_OF(a) METHOD(const Keys *(*)(void *), a, 132)(a)
#define GAME ((GameData *)RAM_game)
#define CLOCK (*(const volatile int32_t *)RAM_clock)
#define CANDY_TIME                                                                                 \
    (*(volatile int32_t *)RAM_candy_time) // images that remain in the form of sweetness
#define FORMS ((const Form *)DATA_forms)
#define SINE ((const int32_t *)DATA_sine) // 256 values
#define SET_ACTOR_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define CHANGE_SHEET(a, sheet) CALL(void (*)(Actor *, const void *), ROM_change_sheet)(a, sheet)
#define FORM_SHEET(f) CALL(const void *(*)(const Form *), ROM_form_sheet)(f)
#define TRY_MOVE(a, to, slides)                                                                    \
    CALL(void (*)(Actor *, const Point *, int), ROM_try_move)(a, to, slides)
#define CANDY_IDLE TABLE_CandyIdleState
#define CANDY_HOP TABLE_CandyHopState
ALWAYS int magnitude(int v) { return v < 0 ? -v : v; }

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

ALWAYS int overlap(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

// Gives the player the image of his form.
ALWAYS void end_candy(Player *p) {
    const Form *form = &FORMS[GAME->members[GAME->active].form];
    CHANGE_SHEET(&p->actor, FORM_SHEET(form));
    CHANGE_STATE(p, STATE_IDLE);
}

ALWAYS void candy_stands(Actor *a) {
    State *s = ALLOCATE(sizeof *s);
    if (s)
        s->methods = CANDY_IDLE;
    SET_ANIMATION(a, 0);
    SET_ACTOR_STATE(a, s);
}

ALWAYS void walk_by(Player *p, int dx, int dy, int slides) {
    Point to = {p->actor.place.x + dx, p->actor.place.y + dy};
    TRY_MOVE(&p->actor, &to, slides);
}

// 08028390
void tick_candy_idle(State *s, Player *p) {
    (void)s;
    Actor *a = &p->actor;
    if (!CANDY_TIME) {
        end_candy(p);
        return;
    }
    unsigned arrow = KEYS_OF(a)->pressed & KEY_ARROWS;
    if (arrow) {
        p->last_arrow = arrow;
        p->last_arrow_time = CLOCK;
    }
    if (KEYS_OF(a)->held & KEY_ARROWS) {
        if (KEYS_OF(a)->pressed & KEY_LEFT)
            a->direction = LEFT;
        if (KEYS_OF(a)->pressed & KEY_RIGHT)
            a->direction = RIGHT;
        if (KEYS_OF(a)->pressed & KEY_UP)
            a->direction = UP;
        if (KEYS_OF(a)->pressed & KEY_DOWN)
            a->direction = DOWN;
        HopState *hop = ALLOCATE(sizeof *hop);
        if (hop)
            hop->methods = CANDY_HOP;
        SET_ANIMATION(a, 0);
        SET_ACTOR_STATE(a, hop);
    }
    if (CANDY_TIME > 0)
        CANDY_TIME--;
}

// 080284AA
void lift_candy(HopState *s, Actor *a) {
    (void)s;
    a->offset_y = -SINE[a->timer & 255] >> 13;
}

// 080284C0
void tick_candy_hop(HopState *s, Player *p) {
    Actor *a = &p->actor;
    if (!a->timer) {
        if (!CANDY_TIME) {
            end_candy(p);
            return;
        }
        const Keys *keys = KEYS_OF(a);
        if (keys->held & KEY_ARROWS) {
            s->moves = 0;
            if (keys->held & KEY_LEFT) {
                walk_by(p, -p->walk_speed, 0, 2);
                s->moves += 1;
            } else if (keys->held & KEY_RIGHT) {
                walk_by(p, p->walk_speed, 0, 2);
                s->moves += 2;
            }
            if (keys->held & KEY_UP) {
                walk_by(p, 0, -p->walk_speed, 1);
                s->moves += 3;
            } else if (keys->held & KEY_DOWN) {
                walk_by(p, 0, p->walk_speed, 1);
                s->moves += 6;
            }
        } else {
            candy_stands(a);
        }
    } else {
        if (s->moves == 1 || s->moves == 4 || s->moves == 7)
            walk_by(p, -p->walk_speed, 0, 2);
        if (s->moves == 2 || s->moves == 5 || s->moves == 8)
            walk_by(p, p->walk_speed, 0, 2);
        if (s->moves == 3 || s->moves == 4 || s->moves == 5)
            walk_by(p, 0, -p->walk_speed, 1);
        if (s->moves == 6 || s->moves == 7 || s->moves == 8)
            walk_by(p, 0, p->walk_speed, 1);
    }
    a->timer = (a->timer + 8) & 127;
    if (CANDY_TIME > 0)
        CANDY_TIME--;
}

// 0802E348
void weaken_freeze(FrozenHandler *h, const Actor *a, const Hit *hit) {
    (void)a;
    h->left -= hit->damage >> 10;
}

// 0802E354
void enter_frozen(FrozenState *s, Actor *a) {
    s->strength = 150;
    a->timer = 0;
    a->flags = 0x38;
    int strength = s->strength;
    FrozenHandler *h = ALLOCATE(sizeof *h);
    if (h)
        *h = (FrozenHandler){TABLE_FrozenHitHandler, strength};
    s->handler = h;
    SET_HIT_HANDLER(PLAYER, h);
}

// 0802E384
void tick_frozen(FrozenState *s, Actor *a) {
    if (KEYS->pressed & ANY_BUTTON)
        s->handler->left -= 5;
    a->frame = s->strength / 2 > s->handler->left;
    if (s->handler->left > 0)
        return;
    if (LARGEST_FREE() >= 1024) {
        int speed = RANDOM_BELOW(4096) + 4096;
        Rect box;
        IMAGE_BOUNDS(&box, a);
        Point at = centre(&box);
        ADD_ACTOR(CREATE_FLASH(0, &at, (const Frame *)DATA_flash_frames, 4, speed, 1024, 0x37));
    }
    CHANGE_STATE(a, STATE_IDLE);
}

// 0802E42E
void leave_frozen(FrozenState *s) {
    SET_HIT_HANDLER(PLAYER, USUAL_HITS);
    RELEASE(s);
}

// 0802E444
FreezeShot *create_freeze_shot(FreezeShot *s, const Point *from, int direction, Actor *owner,
                               const Point *to) {
    (void)direction;
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    INIT_SHOT(s, 256, owner);
    s->shot.methods = TABLE_FreezeShot;
    s->age = 0;
    s->shot.place = (Point){from->x << 8, from->y << 8};
    int dx = to->x - from->x, dy = to->y - from->y;
    int longest = magnitude(dx) > magnitude(dy) ? magnitude(dx) : magnitude(dy);
    if (!longest)
        longest = 1;
    int x = DIVIDE(longest << 8, ((dx << 8) * 512 >> 8) << 8);
    int y = DIVIDE(longest << 8, ((dy << 8) * 512 >> 8) << 8);
    s->velocity = (Point){x, y};
    const Frame *frames = (const Frame *)DATA_effet_effet_087579b8_0; // in pairs
    s->second = 0;
    if (2 * dx < -5 * dy)
        s->shot.frame = frames;
    else if (12 * dx < -5 * dy)
        s->shot.frame = frames + 2;
    else if (2 * dx > 5 * dy)
        s->shot.frame = frames + 8;
    else if (12 * dx > 5 * dy)
        s->shot.frame = frames + 6;
    else
        s->shot.frame = frames + 4;
    s->shot.flags = 0x37;
    SHOT_BOUNDS(s);
    return s;
}

// 0802E55A
void remove_freeze_shot(FreezeShot *s) { REMOVE_ACTOR(s); }

// 0802E568
void move_freeze_shot(FreezeShot *s, int active) {
    if (!(++s->age & 3)) {
        s->shot.frame += s->second ? -1 : 1;
        s->second ^= 1;
    }
    s->shot.place.x += s->velocity.x;
    s->shot.place.y += s->velocity.y;
    SHOT_BOUNDS(s);
    if (!active)
        return;
    if (!TILES_CLEAR(&s->shot.box, DISPLAY->shot_cells)) {
        REMOVE_ACTOR(s);
        return;
    }
    if (!s->shot.owner)
        return;
    Strike m;
    m.hit.source = s->shot.owner;
    m.hit.direction = s->shot.direction;
    m.hit.attack = (const void *)DATA_energy_attack;
    m.hit.scale = 1024;
    m.area = s->shot.box;
    m.kind = 0;
    m.sender = s;
    if (!FIRST_RESPONSE(MESSAGE_STRIKE, &m))
        return;
    Actor *player = PLAYER;
    FrozenState *state = ALLOCATE(sizeof *state);
    if (state)
        state->methods = TABLE_FrozenState;
    SET_ANIMATION(player, ANIMATION_FROZEN);
    SET_STATE(player, state);
    REMOVE_ACTOR(s);
}

// 0802E65C
int freeze_shot_message(FreezeShot *s, int kind, const void *argument) {
    if (kind != MESSAGE_STRIKE)
        return SHOT_MESSAGE(s, kind, argument);
    const Strike *m = argument;
    if (m->sender == s || !overlap(&m->area, &s->shot.box))
        return 0;
    REMOVE_ACTOR(s);
    return 1;
}
