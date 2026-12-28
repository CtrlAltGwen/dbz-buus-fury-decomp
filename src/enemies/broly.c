// Broly: actions, arena and rocks.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Frame Frame;
typedef struct Hit Hit;
typedef struct Rule Rule;
typedef struct RuleA RuleA;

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
    uint8_t unknown0[84];
    const Animation *animations[20]; // +54
} Sheet;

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
    int16_t offset_x; // +372: image shift
    int16_t offset_y; // +374: image shift
    uint8_t unknown376[20];
    union {
        Commands commands;           // +396
        uint32_t commands_uword2[2]; // +396: sequence of orders
    };
    uint8_t unknown404[8];
    uint32_t footprint; // +412: right-of-way to the ground, read by 080097C2
    Point place;        // +416: in 1/256 of pixel
    int32_t z;          // +424: flight view; heading: one turn = 256 × 1024
    int32_t heading;    // +428: flight view; heading: one turn = 256 × 1024
    uint8_t unknown432[24];
    int32_t guarding;   // +456
    int32_t vulnerable; // +460
    uint8_t side;       // +464: camp copied in the blows
    uint8_t unknown465[55];
    Point home; // +520: where the enemy was before disappearing
    uint8_t unknown528[4];
    int32_t variables[1]; // +532: context for its programmes
};
_Static_assert(sizeof(Actor) == 536, "Actor");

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
    uint8_t energy, type;
} Attack;

struct Hit {
    uint8_t direction; // +0
    uint8_t unknown1[3];
    int32_t scale;        // +4: out of 1024
    const Attack *attack; // +8
    const Actor *source;  // +12
    int32_t critical;     // +16
    uint32_t raw;         // +20
    int32_t damage;       // +24: 1/1024 point
};
_Static_assert(sizeof(Hit) == 28, "Hit");

typedef void *Create(const Rule *, Actor *);

// Enemy rules: +0 create action, +4 respond to a blow, +8 dead, then values.
struct Rule {
    Create *create;    // +0
    uintptr_t receive; // +4
    uintptr_t finish;  // +8
};
_Static_assert(sizeof(Rule) == 12, "Rule");

typedef void (*Void1)(void *);
typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    Rule rule;
    int32_t value;
} ValueRule; // +C

// Common start of displayed objects.
typedef struct {
    uintptr_t methods;
    int32_t depth;             // +4
    uint8_t flags, pad9[3];    // +8: bits 4 and 5 = priority
    uint16_t tile, tile_bytes; // +C
} Sprite;

typedef struct {
    int32_t x, y, height;   // +0: 1/1024 of pixel
    int32_t heading, pitch; // +C: 1/1024 of 256th tower
    int32_t unknown14;
    Rect camera;  // +18: visible part, in pixels
    Point corner; // +28: the same corner, with the shaking
    uint8_t unknown30[0x60];
    int32_t flying; // +90
    uint8_t unknown94[0x14];
    const uint32_t *cells[3]; // +A8: free cells; second for shooting
} Display;

typedef struct {
    uintptr_t methods;
    int32_t speed, range; // +4
    uint8_t unknownC[8];
    int32_t steps; // +14
    uint8_t unknown18[12];
} ChaseAction; // src/enemies/moves.c

typedef struct {
    uintptr_t methods;
    int32_t value;
} NumberAction;

typedef struct {
    Sprite sprite;
    Point place, screen;   // +10: pixels; +18
    Rect box;              // +20
    const Frame *uploaded; // +30
    int32_t time;          // +34: images before the next step
    const Frame *frame;    // +38
} Rock;

typedef void (*SetNumber)(void *, int);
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

struct RuleA {
    void *(*create)(const RuleA *, Actor *);
    int (*receive)(const RuleA *, Actor *, const Hit *);
    void (*finish)(const RuleA *, Actor *, const Hit *);
    union {
        int32_t value;
        const RuleA *child;
    }; // +0C: according to the rule
};

typedef struct {
    uintptr_t methods;
    void *action;   // +4
    int32_t active; // +8: action entered
} Condition;

typedef struct {
    uint8_t unknown0[8];
    const void *commands; // +8: dialogue
    Actor *actor;         // +C
} DialogueRequest;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define RECEIVE_HIT(a, hit) METHOD(void (*)(void *, const Hit *), a, 92)(a, hit)
#define DISPLAY ((Display *)RAM_display)
#define PLAYER (*(Actor **)RAM_player)
#define ACTORS ((void *)RAM_actors)
#define TILES(tile) ((MEM_VRAM + 0x10000) + (tile) * 32)
#define SPRITE_TABLE TABLE_TiledSprite
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(uintptr_t, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define TAKE_TILES(bytes) CALL(int (*)(void *, unsigned), ROM_take_tiles)(ACTORS, bytes)
#define MAKE_ROOM(bytes) CALL(void (*)(void *, unsigned), ROM_make_tile_room)(ACTORS, bytes)
#define FIRST_RESPONSE(kind, m)                                                                    \
    CALL(int (*)(void *, int, const void *), ROM_first_response)(ACTORS, kind, m)
#define FILL_CELLS(area, cells, free)                                                              \
    CALL(void (*)(const Rect *, const uint32_t *, int), ROM_fill_cells)(area, cells, free)
#define ACTOR_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds)(out, a)
#define BLOCK_HOLES() FIRST_RESPONSE(34, (const void *)1)
#define OPEN_HOLES() FIRST_RESPONSE(34, 0)
enum { ROCK_WHOLE, ROCK_CRACKED, ROCK_GONE, ROCK_PIECES, ROCK_MORE_PIECES, ROCK_GREY, ROCK_FRAMES };
#define ROCK_IMAGES ((const Frame *)DATA_rock_images) // 64 × 64, 8 bits per pixel
#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define PASS_CELLS(a, on) METHOD(SetNumber, a, 72)(a, on) // his own cells no longer bother him
#define STATE_IDLE 0
enum { MESSAGE_HIT = 0, MESSAGE_PAUSED_FRAME = 12, MESSAGE_AREA = 33, MESSAGE_CANCEL_BEAM = 38 };
#define ACTORS_B ((Manager *)RAM_actors)
#define FLASH_FRAMES ((const Frame *)DATA_flash_frames)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define LARGEST_FREE() CALL(int (*)(const void *), ROM_largest_free_tiles)(ACTORS_B)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS_B, o)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_ACTOR_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define REST_ACTOR(a) CALL(void (*)(Actor *), ROM_rest_actor)(a)
#define RUN_DIALOGUE(commands, context)                                                            \
    CALL(void (*)(const void *, int32_t *), ROM_run_dialogue)(commands, context)

// (object or 0, point, images, number, speed on 65536, bytes of tiles, flags)
#define CREATE_FLASH                                                                               \
    CALL(void *(*)(void *, const Point *, const Frame *, int, int, int, int), ROM_create_flash)

#define CREATE_OBJECT_36A44(at)                                                                    \
    CALL(void *(*)(void *, const Point *), ROM_create_rock)(0, at) // 60 bytes, 4096 tiles
#define SPARK_FLAGS 55
#define SPARK_BYTES 1024

ALWAYS int overlap(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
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

// A material sprite; the place in the palette already written in memory is kept.
ALWAYS void put_sprite(uint32_t *o, uint32_t attributes, int x, int y, unsigned flags,
                       unsigned tile) {
    o[0] = (attributes & 0xFE00FF00) | (uint32_t)x << 23 >> 7 | (uint8_t)y;
    o[1] = (o[1] & ~0xFFFu) | (flags >> 4 & 3) << 10 | (tile & 1023);
}

ALWAYS void place_rock(Rock *r) {
    const Frame *f = r->frame;
    r->box.left = r->place.x - f->x;
    r->box.top = r->place.y - f->y;
    r->box.right = r->box.left + f->width;
    r->box.bottom = r->box.top + f->height;
}

// Full part of the rock: 32 × 32 pixels in the middle of the image.
ALWAYS Rect rock_core(const Rock *r) {
    int left = r->place.x + 16, top = r->place.y + 16;
    return (Rect){left, top, left + 32, top + 32};
}

ALWAYS void upload_rock(const Rock *r) {
    COPY(TILES(r->sprite.tile), r->frame->pixels, r->frame->width * r->frame->height);
}

ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

ALWAYS Point ground_centre(const Actor *a) {
    Rect r;
    ACTOR_BOUNDS(&r, a);
    return centre(&r);
}

ALWAYS int is_active(const void *object) {
    for (int i = 0; i < ACTORS_B->count; i++)
        if (ACTORS_B->items[i] == object)
            return 1;
    return 0;
}

ALWAYS void start_state(Actor *a) {
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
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

ALWAYS void *new_condition(uintptr_t methods, const RuleA *rule, Actor *a) {
    void *action = rule->child->create(rule->child, a);
    Condition *c = ALLOCATE(sizeof *c);
    if (c) {
        c->methods = methods;
        c->action = action;
    }
    return c;
}

ALWAYS void spark(int x, int y, int slowest, int spread) {
    if (LARGEST_FREE() < SPARK_BYTES)
        return;
    int speed = RANDOM_BELOW(spread) + slowest;
    Point at = {x, y};
    ADD_ACTOR(CREATE_FLASH(0, &at, FLASH_FRAMES, 4, speed, SPARK_BYTES, SPARK_FLAGS));
}

ALWAYS void drift_towards(int32_t *place, int goal, int own) {
    if (goal > own)
        *place += 256;
    else if (goal < own)
        *place -= 256;
}

ALWAYS void place_object(int x, int y) {
    if (LARGEST_FREE() < 4096)
        return;
    Point at = {x, y};
    ADD_ACTOR(CREATE_OBJECT_36A44(&at));
}

// 08035B94
void run_actor_dialogue(const DialogueRequest *r) {
    Actor *a = r->actor;
    RUN_DIALOGUE(r->commands, a && is_active(a) ? a->variables : 0);
}

// 08035BD0
void *shared_action_3258(void) { return (void *)RAM_animation21_action; }

// 08035BD8
void enter_sky_dive(void *state, Actor *a) {
    (void)state;
    start_state(a);
}

// 08035BE4
void tick_sky_dive(void *state, Actor *a) {
    (void)state;
    int t = ++a->timer, frame = 0;
    if (t < 8) {
        frame = t >> 2;
    } else if (t < 56) {
        frame = ((t + 8) >> 2 & 3) + 2;
        a->offset_y -= 8;
    } else if (t < 200) {
        Point own = ground_centre(a), goal = ground_centre(PLAYER);
        drift_towards(&a->place.x, goal.x, own.x);
        drift_towards(&a->place.y, goal.y, own.y);
    } else if (t < 248) {
        frame = (t >> 2 & 3) + 2;
        a->offset_y += 8;
    } else {
        Point own = ground_centre(a);
        spark(own.x + 15, own.y + 5, 4096, 4096);
        spark(own.x - 12, own.y + 10, 4096, 4096);
        spark(own.x - 3, own.y - 15, 4096, 4096);
    }
    a->frame = frame;
}

// 08035DCA
void *shared_sky_dive(void) { return (void *)RAM_sky_dive_action; }

// 08035DE0
void enter_step_down(void *state, Actor *a) {
    (void)state;
    start_state(a);
}

// 08035DEC
void tick_step_down(void *state, Actor *a) {
    (void)state;
    int frame = ++a->timer >> 3, count = a->animation->count;
    if ((frame == count - 1 || frame == count - 2) && a->frame != frame)
        a->place.y += 8 << 8;
    if (frame >= count)
        REST_ACTOR(a);
    else
        a->frame = frame;
}

// 08035E34
void *shared_step_down(void) { return (void *)RAM_step_down_action; }

// 08035E3C
void enter_end_dive(void *state, Actor *a) {
    (void)state;
    if (a->sheet->animations[19] != a->animation)
        return;
    a->timer = 0;
    a->flags = 56;
    a->frame = 6;
}

// 08035E56
void tick_end_dive(void *state, Actor *a) {
    (void)state;
    int frame = (++a->timer >> 2) + 6;
    if (frame >= a->animation->count)
        CHANGE_STATE(a, STATE_IDLE);
    else
        a->frame = frame;
}

// 08035E82
void *shared_end_dive(void) { return (void *)RAM_end_dive_action; }

// 08035E8C
int area_is_claimed(const Condition *c, Actor *a) {
    (void)c;
    Rect r;
    ACTOR_BOUNDS(&r, a);
    if (!FIRST_RESPONSE(MESSAGE_AREA, &r))
        return 0;
    PASS_CELLS(a, 1);
    a->place = (Point){r.left << 8, (r.top + 16) << 8};
    PASS_CELLS(a, 0);
    return 1;
}

// 08035EE2.
void *create_if_area_claimed(const RuleA *rule, Actor *a) {
    return new_condition(TABLE_IfAreaClaimedCondition, rule, a);
}

// 08035F08
void place_arena_objects(void) {
    place_object(200, 136);
    place_object(112, 272);
    place_object(296, 240);
}

// 08035F80.
void *shared_arena_objects(void) { return (void *)RAM_arena_objects_action; }

// 08035F8C
void enter_open_guard(void *state, Actor *a) {
    (void)state;
    start_state(a);
    a->vulnerable = 0;
}

// 08035F9E
void tick_open_guard(void *state, Actor *a) {
    (void)state;
    int t = ++a->timer, frame = 1;
    if (t < 8)
        frame = t >> 2;
    else if (t >= 140)
        frame = (t - 132) >> 2;
    if (a->frame != frame) {
        if (frame == 1)
            a->vulnerable = 1;
        else if (frame == 2)
            a->vulnerable = 0;
    }
    if (frame >= a->animation->count)
        CHANGE_STATE(a, STATE_IDLE);
    else
        a->frame = frame;
}

// 08035FF6
void start_open_guard(void *action, Actor *a) {
    (void)action;
    FaceCommand look;
    begin_facing_player(&look, a);
    SET_ANIMATION(a, 18);
    SET_ACTOR_STATE(a, (void *)RAM_heavy_blow_state);
    end_facing(&look);
}

// 08036988
int tick_chase_among_rocks(ChaseAction *action, Actor *a) {
    BLOCK_HOLES();
    int done = CALL(int (*)(ChaseAction *, Actor *), ROM_tick_chase)(action, a);
    OPEN_HOLES();
    return done;
}

// 080369B2.
void *create_chase_among_rocks(const Rule *rule) {
    int speed = ((const ValueRule *)rule)->value;
    ChaseAction *action = ALLOCATE(sizeof *action);
    if (action) {
        action->range = 50;
        action->speed = speed;
        action->steps = 0;
        action->methods = TABLE_ChaseAmongRocksAction;
    }
    return action;
}

// 080369D0
int tick_back_among_rocks(NumberAction *action, Actor *a) {
    BLOCK_HOLES();
    int done = CALL(int (*)(NumberAction *, Actor *), ROM_back_away)(action, a);
    OPEN_HOLES();
    return done;
}

// 080369FA.
void *create_back_among_rocks(const Rule *rule) {
    int speed = ((const ValueRule *)rule)->value;
    NumberAction *action = ALLOCATE(sizeof *action);
    if (action) {
        action->methods = TABLE_BackAmongRocksAction;
        action->value = speed;
    }
    return action;
}

// ---------------------------------------------------------------------------
// Rock (table 0804AF50), three in Broly's arena (table 08035F08). He splits, then disappears four
// seconds and gets reformed; by reforming, he hurts the player.

// 08036A1C
void rock_bounds(Rock *r) { place_rock(r); }

// 08036A44.
Rock *create_rock(Rock *r, const Point *place) {
    if (!r && !(r = ALLOCATE(sizeof *r)))
        return 0;
    take_sprite_tiles(&r->sprite, 4096);
    r->sprite.methods = TABLE_Rock;
    r->frame = &ROCK_IMAGES[ROCK_WHOLE];
    r->place = *place;
    r->sprite.flags = 0x3C;
    r->uploaded = 0;
    r->sprite.depth = r->place.y;
    r->time = 0;
    place_rock(r);
    return r;
}

// 08036AC2
void tick_rock(Rock *r) {
    if (r->uploaded != r->frame) {
        r->uploaded = r->frame;
        upload_rock(r);
        if (r->frame == &ROCK_IMAGES[ROCK_GONE])
            r->time = 240;
    }
    if (r->frame >= &ROCK_IMAGES[ROCK_GONE] && r->time-- == 0) {
        r->frame++;
        if (r->frame - ROCK_IMAGES == ROCK_FRAMES)
            r->frame = &ROCK_IMAGES[ROCK_WHOLE];
        else
            r->time = 90;
    }
    Actor *player = PLAYER;
    if (!player || !player->vulnerable)
        return;
    if (r->frame < &ROCK_IMAGES[ROCK_GONE] || r->frame >= &ROCK_IMAGES[ROCK_GREY])
        return;
    Rect core = rock_core(r), ground;
    ACTOR_BOUNDS(&ground, player);
    if (!overlap(&ground, &core))
        return;
    Hit hit; // the original fills only these two fields
    hit.damage = 1024;
    hit.critical = 0;
    RECEIVE_HIT(player, &hit);
}

// 08036B9C
int project_rock(Rock *r) {
    if (r->frame == &ROCK_IMAGES[ROCK_GONE])
        return 0;
    const Rect *view = &DISPLAY->camera;
    r->screen = (Point){r->box.left - view->left, r->box.top - view->top};
    return overlap(&r->box, view);
}

// 08036BF6
int draw_rock(const Rock *r, uint32_t **cursor) {
    uint32_t *o = *cursor;
    *cursor = o + 2;
    put_sprite(o, r->frame->attributes, r->screen.x, r->screen.y, 0x30, r->sprite.tile);
    return r->frame != r->uploaded;
}

// 08036C4E
int rock_message(Rock *r, int kind, Rect *area) {
    if (kind == 11) {
        upload_rock(r);
        return 0;
    }
    if (kind == 12) {
        METHOD(Void1, r, 8)(r);
        return 0;
    }
    if (kind == 33) {
        Rect core = rock_core(r);
        if (!overlap(area, &core))
            return 0;
        r->frame = r->frame == ROCK_IMAGES ? &ROCK_IMAGES[ROCK_CRACKED] : &ROCK_IMAGES[ROCK_GONE];
        *area = core;
        return r->frame == &ROCK_IMAGES[ROCK_GONE];
    }
    if (kind == 34) {
        Rect core = rock_core(r);
        int step = r->frame - ROCK_IMAGES;
        int free = step < ROCK_GONE || step == ROCK_GREY || !area;
        FILL_CELLS(&core, DISPLAY->cells[0], free);
        FILL_CELLS(&core, DISPLAY->cells[2], free);
    }
    return 0;
}
