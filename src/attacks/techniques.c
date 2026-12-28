// Player techniques: start, then act during each.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Form Form;
typedef struct Keys Keys;
typedef struct MasenkoState MasenkoState;
typedef struct Member Member;
typedef struct TransformState TransformState;

typedef struct {
    uint32_t unknown0;
    void *actor;
} Commands; // command sequence and its actor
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
    uint16_t timer;      // +18: images passed in the state
    uint8_t unknown20[60];
    const Animation *animation; // +80
    uint8_t unknown84[4];
    const void *sheet; // +88: chart
    uint8_t unknown92[304];
    Commands commands; // +396
    uint8_t unknown404[8];
    union {
        uint8_t box[4]; // +412: ground right-of-way
        struct {
            uint8_t foot_width;  // +412: ground right-of-way
            uint8_t foot_height; // +413: ground right-of-way
            int8_t foot_x;       // +414
            int8_t foot_y;       // +415
        };
    };
    Point place;    // +416: in 1/256 of pixel
    int32_t height; // +424
    uint8_t unknown428[32];
    int32_t vulnerable; // +460
    uint8_t unknown464[104];
    int32_t walk_speed; // +568
};
_Static_assert(sizeof(Actor) == 572, "Actor");

typedef struct {
    uint8_t level, unknown1;
} AttackLevel;

// Sheet of a character (104 bytes). Volatile fields are written and then read back until
// concordance.
struct Member {
    uint8_t unknown0[4];
    int32_t fatigue; // +4: not zero, not Super Saiyan
    uint8_t unknown8[12];
    uint8_t form;               // +20: FORMS line
    uint8_t selected;           // +21: chosen technique
    int16_t hp;                 // +22
    int16_t max_hp;             // +24
    int16_t ep;                 // +26
    int16_t max_ep;             // +28
    volatile uint16_t reserve;  // +30: replaces the EP in bit forms 0
    volatile uint16_t reserve2; // +32: the same thing, bit forms 1
    uint8_t unknown34[12];
    AttackLevel levels[6]; // +46
    uint8_t unknown58[2];
    volatile int32_t equipment[4]; // +60: EQUIPMENT lines
    uint16_t strength;             // +76
    uint16_t power;                // +78
    uint16_t endurance;            // +80
    uint16_t energy_defence;       // +82
    uint16_t speed;                // +84
    uint8_t cost_rate;             // +86: cost of techniques, /16
    uint8_t unknown87[17];
};
_Static_assert(sizeof(Member) == 104, "Member");

struct Form {
    uint8_t flags; // +0: FORM_...
    uint8_t unknown1[1];
    uint16_t name; // +2: number in TEXTS
    uint8_t unknown4[8];
    uint8_t member; // +12: character number
    uint8_t unknown13[9];
    uint8_t next;     // +22: shape where transformation leads, form of return
    uint8_t reverted; // +23: shape where transformation leads, form of return
};
_Static_assert(sizeof(Form) == 24, "Form");

struct Keys {
    uint8_t unknown0[2];
    uint16_t held;     // +2
    uint16_t pressed;  // +4
    uint16_t released; // +6
};
_Static_assert(sizeof(Keys) == 8, "Keys");

// Cursor who moves away from the player while B is held.
typedef struct {
    uint8_t unknown0[52];
    int32_t distance; // +34
} Aim;

// Masenkoha: the ball grows above the player, the cursor moves, B released throws the ball.
struct MasenkoState {
    uintptr_t methods; // +0: 0804D080
    uint8_t unknown4[4];
    void *ball;    // +8
    Aim *aim;      // +12
    int32_t level; // +16
};
_Static_assert(sizeof(MasenkoState) == 20, "MasenkoState");

typedef struct {
    uintptr_t methods;
    uint8_t shift, pad5[3];
} TimedState; // +4: images per pose, in power of 2

// Transformation into Super Saiyan: an allocated state (table 0804E2B0) or fixed (03002BBC, table
// 0804DCA4).
struct TransformState {
    union {
        TimedState timed; // +0
        struct {
            uintptr_t methods; // +0
            uint8_t shift;     // +4: game images per image, in power of 2 (read by tick_once)
        };
    };
    int32_t done; // +8
    void *flash;  // +12: looped or null
};
_Static_assert(sizeof(TransformState) == 16, "TransformState");

typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int16_t left, top, right, bottom;
} Rect16;
typedef struct {
    uint8_t unknown0[12];
    int32_t techniques_allowed;
} MapState; // +0C: "we fight here"
typedef struct {
    uintptr_t methods;
    Rect16 area;
    void *source;
} Zone;
typedef struct {
    int32_t count;
    Zone *zones[48];
    int32_t checks, changes, running, enabled;
} ZoneList;
typedef struct {
    uintptr_t unknown0;
    int32_t count;
    void *items[];
} ActorManager;

typedef struct {
    uint8_t energy, type, pad2[2];
    int32_t power; // +4
} Attack;

typedef struct {
    uint8_t direction, pad1[3];
    int32_t scale;        // +4: out of 1024
    const Attack *attack; // +8
    Actor *source;        // +12
    int32_t critical;
    uint32_t raw;
    int32_t damage;
} Hit;

// Message 0: A hit on a map area.
typedef struct {
    uint8_t kind, pad1[3];
    Rect area;    // +4
    Hit hit;      // +20
    void *sender; // +48
} Strike;

typedef struct {
    uint8_t unknown0[12];
} Image;
typedef struct {
    Point offset;
    int32_t priority;
} Anchor; // where the object is born, one entry by direction
typedef struct {
    uint8_t unknown0[16];
} BeamStyle; // image and power of a ray

typedef struct {
    uint8_t unknown0[0x20];
    Point place; // +20: in 1/256 of pixel
    uint8_t unknown28[0x18];
    int32_t age; // +40: sword load
} Shot;

typedef struct {
    uint8_t unknown0[0x28];
    int32_t ended; // +28
} Ball;

typedef struct {
    uint8_t unknown0[0x28];
    const Image *image; // +28
    Point place;        // +2C: in pixels
} StillImage;           // 0x34 bytes

// Suite of images of a flame level.
typedef struct {
    const Image *start;
    const void *flames;
    int32_t unknown8;
} FlameRow;

typedef struct {
    uintptr_t methods;
} State;
typedef struct {
    uintptr_t methods;
    int32_t rest;
    void *beam;
    union {
        int32_t level;
        Ball *ball;
    };
} BeamState;
typedef struct {
    uintptr_t methods;
    void *ball;
    int32_t level, spent, rest;
} BigBangState;
typedef struct {
    uintptr_t methods;
    Shot *wave;
    int32_t level;
} BurningState;
typedef struct {
    uintptr_t methods;
    void *dragon;
    int32_t ended, rest;
} DragonState;
typedef struct {
    uintptr_t methods;
    uint8_t again, pad5[3];
} BlastState;
typedef struct {
    uintptr_t methods;
    int32_t level;
    const Image *images;
    StillImage *blade;
} PunchState;
typedef struct {
    uintptr_t methods;
    uint8_t spinning, pad5[3];
    int32_t time;
    Shot *sword;
} SwordState;
typedef struct {
    uintptr_t methods;
    void *beam;
    int32_t rest, level;
} FinalFlashState;

typedef struct {
    uintptr_t methods;
    int32_t length;      // +04: number of flames
    const FlameRow *row; // +08
    StillImage *start;   // +0C
    void *flames;        // +10
    int32_t level, rest; // +14
} FlameState;

typedef struct {
    uintptr_t methods;
    int32_t released, count;
    Actor *ghosts[3];
} GhostState;

// Targets selected for teleportation.
typedef struct {
    uint8_t is_zone, pad1[3];
    void *target;
} Choice;

typedef struct {
    int32_t count;
    Choice entries[6];
} Choices;

typedef struct {
    uintptr_t methods;
    uint8_t direction, index, pad6[2]; // +04: direction of departure, target in progress
    Choices choices;                   // +08
    Point home;                        // +3C: starting point, in pixels
    int32_t time; // +44: -23 to -1 disappears, 0 to 23 reappears, 24 and more acts
} TeleportState;

typedef void (*Void1)(void *);
typedef void (*SetNumber)(void *, int);
typedef struct {
    uint32_t id : 28, owner : 4;
} Item; // owner: 0 in the bag, otherwise carrier row + 1

typedef struct {
    uint8_t active; // +000: Character played
    uint8_t unknown1[0xE3];
    int32_t item_count; // +0E4
    Item items[250];    // +0E8
    uint8_t unknown4d0[0x28];
    Member members[9]; // +4F8
} GameData;

// Image piece of a shot or a flash.
typedef struct {
    int8_t x, y;
    uint8_t width, height;
    uint32_t attributes; // +4
    const void *pixels;  // +8
} Frame;

// Animated sclat (0802A81C): table 0804CF3C; looped, table 0804B9E0.
typedef struct {
    uint8_t unknown0[68];
    const Frame *first; // +44: where to resume, only in the brilliance loop
} LoopingFlash;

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
    uint8_t bytes[12];
} BallModel;
typedef struct {
    Point offset;
    int32_t flags;
} Muzzle;
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define FORM_FIRST 1  // first transformation (expends the +1E reserve of the sheet)
#define FORM_SECOND 2 // second (reserve +20)
#define NO_FORM 0xFF
enum { KEY_RIGHT = 16, KEY_LEFT = 32, KEY_UP = 64, KEY_DOWN = 128, KEY_ARROWS = 240 };
enum { DOWN, UP, LEFT, RIGHT };
#define MAP_STATE ((const MapState *)RAM_map_state)
#define DISPLAY ((void *)RAM_display)
#define ACTORS ((ActorManager *)RAM_actors)
#define ZONES ((ZoneList *)RAM_zones)
#define FORCED                                                                                     \
    (*(const int32_t *)                                                                            \
         RAM_forced) // not null: neither fusion, ghosts, nor teleportation; exact meaning unknown
#define EFFECTS (RAM_sound + 0x5C4)
#define FORM_OF(m) (&((const Form *)DATA_forms)[(m)->form])
#define DIRECTIONS ((const Point *)DATA_directions_07268c) // unit vector of each direction
#define SOUND(n) (DATA_sound + 12 * (n))
enum {
    SOUND_CHARGE = 3,
    SOUND_DRAGON_END = 23,
    SOUND_DRAGON = 24,
    SOUND_TELEPORT = 31,
    SOUND_BEAM = 32,
    SOUND_PUNCH = 47,
    SOUND_HIT = 48
};
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define RELEASE(block) CALL(void (*)(void *), ROM_free_block)(block)
#define COPY_BLOCK(to, from, bytes)                                                                \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_block)(to, from, bytes)
#define PLAY(n)                                                                                    \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(EFFECTS, SOUND(n), 64, 0)
#define STOP(n) CALL(void (*)(uintptr_t, uintptr_t), ROM_stop_effect)(EFFECTS, SOUND(n))
#define ADD_ACTOR(o) CALL(void (*)(ActorManager *, void *), ROM_append_actor)(ACTORS, o)
#define REMOVE_ACTOR(o) CALL(void (*)(ActorManager *, void *), ROM_remove_actor)(ACTORS, o)
#define BROADCAST(kind, m)                                                                         \
    CALL(int (*)(ActorManager *, int, void *), ROM_broadcast_event)(ACTORS, kind, m)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define DIVIDE(by, value) CALL(int (*)(int, int), ROM_divide)(by, value)
#define CAN_AFFORD(m, cost) CALL(int (*)(const Member *, int), ROM_can_afford)(m, cost)
#define PAY(m, cost) CALL(void (*)(Member *, int), ROM_pay_energy)(m, cost)
#define SPEND(m, amount) CALL(void (*)(Member *, int), ROM_spend_energy)(m, amount)
#define ENERGY_OF(m) CALL(int (*)(const Member *), ROM_available_energy)(m)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_ACTOR_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define ENTER_PLAIN(s, a) CALL(void (*)(void *, Actor *), ROM_enter_plain_state)(s, a)
#define PIXEL_PLACE(out, a) CALL(void (*)(Point *, const Actor *), ROM_actor_pixel_place)(out, a)
#define ADD_POINTS(out, a, b)                                                                      \
    CALL(void (*)(Point *, const Point *, const Point *), ROM_add_points)(out, a, b)
#define FRONT_POINT(out, a) CALL(void (*)(Point *, const Actor *), ROM_front_point)(out, a)
#define ACTOR_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds)(out, a)
#define IMAGE_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_image_bounds)(out, a)
#define CAN_STAND(p, a)                                                                            \
    CALL(int (*)(void *, const Point *, const uint8_t *), ROM_can_stand)(DISPLAY, p, (a)->box)
#define TRY_MOVE(a, to, slides)                                                                    \
    CALL(void (*)(Actor *, const Point *, int), ROM_try_move)(a, to, slides)
#define CHANGE_STATE(a, n) METHOD(void (*)(Actor *, int), a, 40)(a, n)
#define SHOW_STATE_FRAME(a, n, frame) METHOD(void (*)(Actor *, int, int), a, 48)(a, n, frame)
#define MEMBER_OF(a) METHOD(Member *(*)(Actor *), a, 128)(a)
#define KEYS_OF(a) METHOD(const Keys *(*)(Actor *), a, 132)(a)
#define KEY_B 2
#define HOLDS_B(a) (KEYS_OF(a)->held & KEY_B)
enum { STATE_REVERT = 24 };

#define CREATE_BEAM(p, priority, a, style)                                                         \
    CALL(void *(*)(void *, const Point *, int, Actor *, const BeamStyle *), ROM_create_beam)       \
    (0, p, priority, a, style)

#define FIRE_BEAM(beam, direction, p)                                                              \
    CALL(void (*)(void *, int, const Point *), ROM_fire_beam)(beam, direction, p)
#define END_BEAM(beam) CALL(void (*)(void *), ROM_end_beam)(beam)

#define CREATE_STILL(image, p, bytes, priority)                                                    \
    CALL(StillImage *(*)(void *, const Image *, const Point *, unsigned, int),                     \
         ROM_create_map_picture)                                                                   \
    (0, image, p, bytes, priority)

#define SET_IMAGE(still, image)                                                                    \
    CALL(void (*)(StillImage *, const Image *), ROM_set_picture)(still, image)
#define LEVEL(m) ((m)->levels[(m)->selected].level)
#define TECHNIQUES_ALLOWED (MAP_STATE->techniques_allowed)

// Price depending on the level.
#define PUNCH_SPENT ((const int32_t *)DATA_punch_spent) // 25, 70, 290

#define FINAL_FLASH_COSTS ((const uint8_t *)DATA_final_flash_costs) // 15, 45, 140
#define FLAME_COSTS ((const uint8_t *)DATA_flame_costs)             // 15, 44, 145
#define KAMEHAMEHA_COSTS ((const uint8_t *)DATA_kamehameha_costs)   // 15, 45, 150
#define KAMEKAMEHA_COSTS ((const uint8_t *)DATA_kamekameha_costs)   // 15, 45, 150
#define MASENKO_COSTS ((const int32_t *)DATA_masenko_costs)         // 50, 200, 800
#define MASENKO_SPENT ((const int32_t *)DATA_masenko_spent)         // same values
#define SWORD_COST 350
#define GHOST_COST 160
#define TRANSFORM_COST 10
#define VOLLEYBALL_COST 350
#define PUNCH_SCALES ((const int32_t *)DATA_punch_scales) // 62, 144, 226
#define FULL_RATE 0x496                                   // 4.6 points per image
#define MOVE_DRAGON(dragon, step)                                                                  \
    CALL(void (*)(void *, const int32_t *), ROM_advance_dragon)(dragon, step)
#define PUNCH_OFFSETS ((const Point *)DATA_punch_offsets)
#define PUNCH_AREAS ((const Rect *)DATA_punch_areas_71def0)
#define LARGE_PUNCH_AREAS ((const Rect *)DATA_large_punch_areas) // with the halo of the third level
#define GHOST_SHEET 157
#define GHOST_KIND (DATA_definitions + 28 * 84)
#define GHOST_STATE ((void *)RAM_ghost_state)
#define TELEPORT_COSTS ((const int32_t *)DATA_teleport_costs) // 40, 80, 480
enum { FORM_RESERVE = 1, FORM_RESERVE2 = 2, FORM_FUSION = 4 };
#define FORM_GOHAN 10
#define FORM_SAIYAMAN 14
#define STATE_IDLE 0
#define GAME ((GameData *)RAM_game)
#define TRANSFORMATION_LOOK (*(const uint8_t *)RAM_transformation_look)
#define FORMS ((const Form *)DATA_forms)
#define SOUND_TRANSFORMING 54
#define STOP_SOUND(n) CALL(void (*)(uintptr_t, uintptr_t), ROM_stop_effect)(EFFECTS, SOUND(n))
#define ENTER_PLAIN_STATE(s, a) CALL(void (*)(void *, Actor *), ROM_enter_plain_state)(s, a)
#define CHANGE_SHEET(a, sheet) CALL(void (*)(Actor *, const void *), ROM_change_sheet)(a, sheet)
#define ATTACH_FORM(a) CALL(void (*)(Actor *), ROM_attach_form)(a)
#define LOAD_FORM(f) CALL(void (*)(const Form *), ROM_load_form)(f)
#define UNLOAD_FORM(f) CALL(void (*)(const Form *), ROM_unload_form)(f)
#define FORM_SHEET(f) CALL(const void *(*)(const Form *), ROM_form_sheet)(f)

// (bright or 0, point, images, number, images by 1/65536 d'image de jeu, bytes de tiles, flags)
#define CREATE_FLASH                                                                               \
    CALL(void *(*)(void *, const Point *, const Frame *, int, int, int, int), ROM_create_flash)

// (ball or 0, point, flags, launcher, model)
#define CREATE_BALL                                                                                \
    CALL(void *(*)(void *, const Point *, int, Actor *, const BallModel *), ROM_create_ball)

ALWAYS int distance(int d) { return d < 0 ? -d : d; }
#define THROW_BALL(ball, direction, distance)                                                      \
    CALL(void (*)(void *, int, int), ROM_throw_ball)(ball, direction, distance)

// (cursor or 0, point, direction, keys or zero)
#define CREATE_AIM CALL(Aim *(*)(void *, const Point *, int, const Keys *), ROM_create_aim)

#define CREATE_VOLLEY_BEAM(p, a)                                                                   \
    CALL(void *(*)(void *, const Point *, Actor *), ROM_create_volley_beam)(0, p, a)
#define ACTOR_PLACE(out, a) CALL(void (*)(Point *, const Actor *), ROM_actor_pixel_place)(out, a)

// Write a protected value: the original starts again until the rereading returns.
#define STORE(field, new)                                                                          \
    do {                                                                                           \
        __typeof__(field) v_ = (new);                                                              \
        do                                                                                         \
            field = v_;                                                                            \
        while (field != v_);                                                                       \
    } while (0)

#define BALL_MODELS ((const BallModel *)DATA_ball_models)      // one per level
#define MASENKO_MUZZLES ((const Muzzle *)DATA_masenko_muzzles) // one per direction
#define RISING_LOOP ((const Frame *)DATA_rising_loop)
#define RISING_ONCE ((const Frame *)DATA_rising_once)
#define NEW_FATIGUE 0x37FFF
#define VOLLEY_OFFSETS ((const Point *)DATA_volley_offsets)
ALWAYS void go_idle(Actor *a) { CHANGE_STATE(a, STATE_IDLE); }

ALWAYS void reset_pose(Actor *a) {
    a->timer = 0;
    a->flags = 0x38;
    a->frame = 0;
}

// Point of the map, in pixels, at an actor shift.
ALWAYS void place_beside(Point *out, const Actor *a, const Point *offset) {
    Point p;
    PIXEL_PLACE(&p, a);
    ADD_POINTS(out, &p, offset);
}

// Spends a rate of 1/256 of a point per image; the rest waits for the next image.
ALWAYS void drain(Member *m, int32_t *rest, int rate) {
    *rest += rate * m->cost_rate >> 4;
    SPEND(m, *rest >> 8);
    *rest &= 255;
}

// A position framework, depending on management.
ALWAYS void area_beside(Rect *out, const Actor *a, const Rect *areas) {
    const Rect *area = &areas[a->direction];
    Point p;
    Rect r;
    PIXEL_PLACE(&p, a);
    ADD_POINTS((Point *)&r.left, (const Point *)&area->left, &p);
    ADD_POINTS((Point *)&r.right, (const Point *)&area->right, &p);
    *out = r;
}

ALWAYS void start_technique(Actor *a, int animation, void *state) {
    SET_ANIMATION(a, animation);
    SET_ACTOR_STATE(a, state);
}

ALWAYS void begin_beam(const Member *m, Actor *a, uintptr_t methods) {
    int level = LEVEL(m);
    BeamState *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = methods;
        s->level = level;
        s->rest = 0;
    }
    start_technique(a, 18, s);
}

// Transformation in progress: ten images of animation 10, then the shape changes (table
// 0804E2B0).
ALWAYS void begin_transformation(Actor *a) {
    TransformState *s = ALLOCATE(sizeof *s);
    if (s) {
        s->timed.shift = 4;
        s->timed.methods = TABLE_SuperSaiyanState;
    }
    start_technique(a, 10, s);
}

ALWAYS void enter_beam(BeamState *s, Actor *a, const Anchor *anchors, const BeamStyle *style) {
    reset_pose(a);
    const Anchor *anchor = &anchors[a->direction];
    Point p;
    place_beside(&p, a, &anchor->offset);
    s->beam = CREATE_BEAM(&p, anchor->priority, a, style);
    ADD_ACTOR(s->beam);
}

ALWAYS void leave_beam(BeamState *s) {
    END_BEAM(s->beam);
    RELEASE(s);
}

ALWAYS void fire_beam(BeamState *s, Actor *a, const Point *offsets) {
    Point p;
    place_beside(&p, a, &offsets[a->direction]);
    FIRE_BEAM(s->beam, a->direction, &p);
}

// A ray image; frame: first of two alternate poses.
ALWAYS void hold_beam(BeamState *s, Actor *a, int rate, int frame) {
    Member *m = MEMBER_OF(a);
    drain(m, &s->rest, rate);
    if (!ENERGY_OF(m)) {
        go_idle(a);
        return;
    }
    a->frame = (a->timer >> 3 & 1) + frame;
    if (!HOLDS_B(a))
        go_idle(a);
}

// The rate of the radius depends on the level.
ALWAYS void tick_level_beam(BeamState *s, Actor *a, const Point *offsets, const int32_t *rates) {
    if (++a->timer < 24)
        return;
    if (a->timer == 24) {
        if (!HOLDS_B(a)) {
            go_idle(a);
            return;
        }
        fire_beam(s, a, offsets);
    }
    hold_beam(s, a, rates[s->level], 1);
}

// 96/256 pixel advance if the place is free; to receive the place where the actor wanted to go.
ALWAYS int advance(Actor *a) {
    Point next;
    next.x = a->place.x + DIRECTIONS[a->direction].x * 96;
    next.y = a->place.y + DIRECTIONS[a->direction].y * 96;
    Point p = {next.x >> 8, next.y >> 8};
    if (!CAN_STAND(&p, a))
        return 0;
    a->place = next;
    return 1;
}

ALWAYS void shoot(Actor *a) {
    Point p;
    FRONT_POINT(&p, a);
    CALL(void (*)(const Point *, Actor *, int), ROM_launch_energy_shot)(&p, a, 1);
}

// Try a half-speed walk.
ALWAYS void drift(Actor *a, int dx, int dy, int slides) {
    Point p = a->place;
    int step = DIVIDE(2, a->walk_speed);
    p.x += dx * step;
    p.y += dy * step;
    TRY_MOVE(a, &p, slides);
}

ALWAYS void spin(SwordState *s, Actor *a) {
    if (++s->time >= 180) {
        go_idle(a);
        return;
    }
    const Keys *keys = KEYS_OF(a);
    if (keys->held & KEY_ARROWS) {
        if (keys->held & KEY_LEFT)
            drift(a, -1, 0, 2);
        else if (keys->held & KEY_RIGHT)
            drift(a, 1, 0, 2);
        if (keys->held & KEY_UP)
            drift(a, 0, -1, 1);
        else if (keys->held & KEY_DOWN)
            drift(a, 0, 1, 1);
        Shot *sword = s->sword;
        Point p;
        PIXEL_PLACE(&p, a);
        sword->place = (Point){p.x << 8, p.y << 8};
    }
    // 080530A4
    int third = CALL(uint64_t(*)(int32_t), ROM_divide_by_3)(s->time++) >> 32;
    a->frame = (third & 7) + 2;
    CALL(void (*)(Shot *, Actor *), ROM_swing_energy_sword)(s->sword, a);
}

// Place in front of an area that still exists.
ALWAYS int beside_zone(const Zone *z, Point *to) {
    ZoneList *list = ZONES;
    for (int i = 0, count = list->count; i < count; i++) {
        if (list->zones[i] != z)
            continue;
        Rect r = {z->area.left, z->area.top, z->area.right + 15, z->area.bottom + 7};
        Point sum;
        ADD_POINTS(&sum, (const Point *)&r.left, (const Point *)&r.right);
        *to = (Point){(sum.x >> 1) - 8, (sum.y >> 1) + 4};
        return 1;
    }
    return 0;
}

// Place under an actor still present.
ALWAYS int below_actor(const Actor *target, Point *to) {
    ActorManager *list = ACTORS;
    for (int i = 0, count = list->count; i < count; i++) {
        if (list->items[i] != target)
            continue;
        Rect box;
        ACTOR_BOUNDS(&box, target);
        *to = (Point){(box.left + box.right) / 2 - 8, box.bottom + 8};
        return 1;
    }
    return 0;
}

// Reappears near the next target that still exists, if not at the starting point.
ALWAYS void appear(TeleportState *s, Actor *a) {
    for (; s->index < s->choices.count; s->index++) {
        const Choice *c = &s->choices.entries[s->index];
        Point p;
        if (c->is_zone == 1 ? beside_zone(c->target, &p) : below_actor(c->target, &p)) {
            a->place = (Point){p.x << 8, p.y << 8};
            a->direction = UP;
            return;
        }
    }
    a->place = (Point){s->home.x << 8, s->home.y << 8};
    a->direction = s->direction;
}

ALWAYS void next_choice(TeleportState *s) {
    s->index++;
    s->time = -24;
}

ALWAYS void teleport_strike(Actor *a) {
    Strike m;
    m.hit.source = a;
    m.hit.direction = a->direction;
    m.sender = a;
    m.hit.attack = (const Attack *)DATA_touch_attack;
    m.hit.scale = 1536;
    m.kind = 1;
    area_beside(&m.area, a, (const Rect *)DATA_in_teleport_strike);
    if (BROADCAST(0, &m))
        PLAY(RANDOM_BELOW(2) + SOUND_HIT);
}

ALWAYS Point ground_middle(const Actor *a) {
    Rect r;
    Point sum;
    ACTOR_BOUNDS(&r, a);
    ADD_POINTS(&sum, (const Point *)&r.left, (const Point *)&r.right);
    return (Point){sum.x >> 1, sum.y >> 1};
}

ALWAYS void place_below(Point *out, const Actor *a, int y) {
    Point middle = ground_middle(a), offset = {0, y};
    ADD_POINTS(out, &middle, &offset);
}

// BIOS Division.
ALWAYS int bios_divide(int value, int by) {
    register int r0 __asm__("r0") = value;
    register int r1 __asm__("r1") = by;
    __asm__ volatile("svc 6" : "+r"(r0), "+r"(r1) : : "r3", "cc", "memory");
    return r0;
}

ALWAYS Member *active_member(void) { return &GAME->members[GAME->active]; }

// Switch to another form: data, graph, behavior.
ALWAYS void change_form(Actor *a, Member *m, int form) {
    UNLOAD_FORM(&FORMS[m->form]);
    m->form = form;
    LOAD_FORM(&FORMS[form]);
    CHANGE_SHEET(a, FORM_SHEET(&FORMS[m->form]));
    CHANGE_STATE(a, STATE_IDLE);
    ATTACH_FORM(a);
}

// 0801A014
void begin_energy_punch(Member *m, Actor *a) {
    PAY(m, PUNCH_SPENT[LEVEL(m)]);
    int level = LEVEL(m);
    PunchState *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = TABLE_EnergyPunchState;
        s->level = level;
        s->blade = 0;
    }
    start_technique(a, 19, s);
}

// 0801A064
int energy_sword_ready(const Member *m) {
    return TECHNIQUES_ALLOWED ? CAN_AFFORD(m, SWORD_COST) : 0;
}

void begin_energy_sword(const Member *m, Actor *a) {
    (void)m;
    SwordState *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = TABLE_EnergySwordState;
        s->spinning = 0;
        s->time = 0;
    }
    start_technique(a, 19, s);
}

// 0801A0AA
int final_flash_ready(const Member *m) {
    return TECHNIQUES_ALLOWED ? CAN_AFFORD(m, FINAL_FLASH_COSTS[LEVEL(m)]) : 0;
}

void begin_final_flash(const Member *m, Actor *a) {
    int level = LEVEL(m);
    FinalFlashState *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = TABLE_FinalFlashState;
        s->beam = 0;
        s->rest = 0;
        s->level = level;
    }
    start_technique(a, 19, s);
}

// 0801A108
int flame_kamehameha_ready(const Member *m) {
    return TECHNIQUES_ALLOWED ? CAN_AFFORD(m, FLAME_COSTS[LEVEL(m)]) : 0;
}

void begin_flame_kamehameha(const Member *m, Actor *a) {
    int level = LEVEL(m);
    FlameState *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = TABLE_FlameKamehamehaState;
        s->level = level;
        s->start = 0;
        s->flames = 0;
        s->rest = 0;
    }
    start_technique(a, 18, s);
}

// 0801A168
int fusion_ready(const Member *m) {
    if (FORCED || !TECHNIQUES_ALLOWED)
        return 0;
    return FORM_OF(m)->flags & FORM_SECOND ? 0 : 1;
}

// 0801A19E
void begin_fusion(const Member *m) {
    uint8_t program[108];
    int32_t context[4];
    context[0] = FORM_OF(m)->member;
    CALL(void *(*)(void *, uintptr_t, int32_t *), ROM_evaluate_command)
    (program, DATA_scripts_13_tableau, context);
}

// 0801A1C0
int ghosts_ready(const Member *m) {
    if (FORCED || !TECHNIQUES_ALLOWED)
        return 0;
    return CAN_AFFORD(m, GHOST_COST);
}

void begin_ghosts(Member *m, Actor *a) {
    PAY(m, GHOST_COST);
    GhostState *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = TABLE_GhostsState;
        s->count = 0;
        s->released = 0;
    }
    start_technique(a, 19, s);
}

// 0801A216
int teleport_ready(const Member *m) {
    if (!TECHNIQUES_ALLOWED || FORCED)
        return 0;
    return CAN_AFFORD(m, 40);
}

// 0801BAB0
TeleportState *create_teleport(TeleportState *s, const Choices *choices) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return s;
    s->methods = TABLE_TeleportState;
    COPY_BLOCK(&s->choices, choices, sizeof *choices);
    s->time = -24;
    s->index = 0;
    return s;
}

// 0801A23A
void begin_teleport(const Member *m, Actor *a) {
    Choices choices;
    choices.count = 0;
    SHOW_STATE_FRAME(a, 18, 0);
    int wanted = LEVEL(m) + 1, affordable = 0;
    if (CAN_AFFORD(m, 600))
        affordable = 3;
    else if (CAN_AFFORD(m, 120))
        affordable = 2;
    else if (CAN_AFFORD(m, 40))
        affordable = 1;
    int most = wanted > affordable ? wanted : affordable;
    Rect box;
    IMAGE_BOUNDS(&box, a);
    Point centre = {(box.left + box.right) >> 1, (box.top + box.bottom) >> 1};
    void *scene = CALL(void *(*)(void *, const Point *, Choices *, int),
                       ROM_create_target_choice)(0, &centre, &choices, most);
    CALL(int (*)(void *), ROM_run_modal_scene)(scene);
    if (choices.count)
        SET_ACTOR_STATE(a, create_teleport(0, &choices));
    else
        go_idle(a);
}

// 0801A334
int kamehameha_ready(const Member *m) {
    return TECHNIQUES_ALLOWED ? CAN_AFFORD(m, KAMEHAMEHA_COSTS[LEVEL(m)]) : 0;
}

void begin_kamehameha(const Member *m, Actor *a) { begin_beam(m, a, TABLE_KamehamehaState); }

// 0801A390
int kamekameha_ready(const Member *m) {
    return TECHNIQUES_ALLOWED ? CAN_AFFORD(m, KAMEKAMEHA_COSTS[LEVEL(m)]) : 0;
}

void begin_kamekameha(const Member *m, Actor *a) { begin_beam(m, a, TABLE_KamekamehaState); }

// 0801A3EC
int masenko_ready(const Member *m) {
    return TECHNIQUES_ALLOWED ? CAN_AFFORD(m, MASENKO_COSTS[LEVEL(m)]) : 0;
}

void begin_masenko(Member *m, Actor *a) {
    PAY(m, MASENKO_SPENT[LEVEL(m)]);
    int level = LEVEL(m);
    MasenkoState *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = TABLE_MasenkoState;
        s->level = level;
    }
    start_technique(a, 12, s);
}

// 0801A460
int saiyaman_ready(void) { return 1; }

// 0801A464
void begin_saiyaman(const Member *m, Actor *a) {
    int dressed = FORM_OF(m)->next == NO_FORM;
    TimedState *s = ALLOCATE(sizeof *s);
    if (s) {
        s->shift = 2;
        s->methods = dressed ? TABLE_SaiyamanOffState : TABLE_SaiyamanOnState;
    }
    start_technique(a, dressed ? 11 : 19, s);
}

// 0801A4C4
int super_saiyan_ready(const Member *m) {
    const Form *f = FORM_OF(m);
    if (f->reverted == f->next)
        return 0;
    if (f->flags & FORM_SECOND)
        return 0;
    if (f->flags & FORM_FIRST)
        return 1;
    if (!TECHNIQUES_ALLOWED || m->fatigue)
        return 0;
    return CAN_AFFORD(m, TRANSFORM_COST);
}

// 0801A512
void begin_super_saiyan(const Member *m, Actor *a) {
    if (FORM_OF(m)->flags & FORM_FIRST)
        CHANGE_STATE(a, STATE_REVERT);
    else
        begin_transformation(a);
}

// 0801A55E
int super_saiyan_3_ready(const Member *m) {
    const Form *f = FORM_OF(m);
    if (f->flags & FORM_SECOND)
        return 1;
    if (!TECHNIQUES_ALLOWED)
        return 0;
    if (!(f->flags & FORM_FIRST) || f->next == NO_FORM)
        return 0;
    return CAN_AFFORD(m, TRANSFORM_COST);
}

// 0801A5BC
void begin_super_saiyan_3(const Member *m, Actor *a) {
    if (FORM_OF(m)->flags & FORM_SECOND)
        CHANGE_STATE(a, STATE_REVERT);
    else
        begin_transformation(a);
}

// 0801A60A
int volleyball_ready(const Member *m) {
    return TECHNIQUES_ALLOWED ? CAN_AFFORD(m, VOLLEYBALL_COST) : 0;
}

void begin_volleyball(Member *m, Actor *a) {
    PAY(m, VOLLEYBALL_COST);
    State *s = ALLOCATE(sizeof *s);
    if (s)
        s->methods = TABLE_VolleyballState;
    start_technique(a, 3, s);
}

// 0801A664
void enter_banshee_blast(BeamState *s, Actor *a) {
    enter_beam(s, a, (const Anchor *)DATA_in_enter_banshee_blast_71dd4c,
               (const BeamStyle *)DATA_in_enter_banshee_blast_76ba2c);
}

// 0801A6BA
void leave_banshee_blast(BeamState *s) { leave_beam(s); }

// 0801A6CC
void tick_banshee_blast(BeamState *s, Actor *a) {
    if (++a->timer < 24)
        return;
    if (a->timer == 24) {
        if (!HOLDS_B(a)) {
            go_idle(a);
            return;
        }
        fire_beam(s, a, (const Point *)DATA_in_tick_banshee_blast);
    }
    hold_beam(s, a, FULL_RATE, 0);
}

// 0801A7AE
void cut_banshee_blast(State *s, Actor *a) {
    (void)s;
    go_idle(a);
}

// ---------------------------------------------------------------------------
// Big Bang (table 0804D05C): the ball grows while B is held, up to 1,000 points.

// 0801A7C0
void enter_big_bang(BigBangState *s, Actor *a) {
    ENTER_PLAIN(s, a);
    Point p;
    place_beside(&p, a, (const Point *)DATA_in_enter_big_bang_71dd9c + a->direction);
    s->ball = CALL(void *(*)(void *, Actor *, const Point *, const BeamStyle *),
                   ROM_create_big_bang_ball)(
        0, a, &p, (const BeamStyle *)DATA_in_enter_big_bang_76acc0 + s->level);
    ADD_ACTOR(s->ball);
}

// 0801A80E
void pose_big_bang(BigBangState *s, Actor *a) {
    void *ball = s->ball;
    int timer = ++a->timer;
    if (ball)
        a->frame = timer >> 3 & 1;
    else if (timer > 16)
        go_idle(a);
}

// 0801A83E
void tick_big_bang(BigBangState *s, Actor *a) {
    if (!s->ball)
        return;
    if (!HOLDS_B(a)) {
        CALL(void (*)(void *, int), ROM_launch_big_bang_ball)(s->ball, s->spent);
        s->ball = 0;
        a->timer = 0;
        return;
    }
    if (s->spent >= 1000)
        return;
    Member *m = MEMBER_OF(a);
    s->rest += ((const int32_t *)DATA_in_tick_big_bang)[s->level]; // 43, 141, 427
    s->spent += s->rest >> 8;
    SPEND(m, s->rest >> 8);
    s->rest &= 255;
}

// 0801A8B0
void leave_big_bang(BigBangState *s) {
    if (s->ball)
        REMOVE_ACTOR(s->ball);
    RELEASE(s);
}

// 0801A8CE
void cut_big_bang(State *s, Actor *a) {
    (void)s;
    go_idle(a);
}

// ---------------------------------------------------------------------------
// Big Bang Kamehameha (table 0804E244): one ball, then the ray.

// 0801A8F0
void enter_big_bang_kamehameha(BeamState *s, Actor *a) {
    enter_beam(s, a, (const Anchor *)DATA_in_enter_big_bang_kamehameha_71ddc8,
               (const BeamStyle *)DATA_in_enter_big_bang_kamehameha_7710fc);
}

// 0801A946
void leave_big_bang_kamehameha(BeamState *s) {
    if (s->ball)
        s->ball->ended = 1;
    leave_beam(s);
}

// 0801A964
void tick_big_bang_kamehameha(BeamState *s, Actor *a) {
    if (++a->timer < 24)
        return;
    if (a->timer == 24) {
        if (!HOLDS_B(a)) {
            go_idle(a);
            return;
        }
        Point p;
        place_beside(&p, a, (const Point *)DATA_in_tick_big_bang_kamehameha_71ddf8 + a->direction);
        s->ball = CALL(Ball * (*)(void *, const Point *, Actor *), ROM_create_bang_ball)(0, &p, a);
        ADD_ACTOR(s->ball);
        fire_beam(s, a, (const Point *)DATA_in_tick_big_bang_kamehameha_71de18);
    }
    hold_beam(s, a, FULL_RATE, 1);
}

// 0801AA7E
void cut_big_bang_kamehameha(State *s, Actor *a) {
    (void)s;
    go_idle(a);
}

// ---------------------------------------------------------------------------
// Burning Attack (table 0804DF18): the ball waits in the hand, then leaves for the 16th image.

// 0801AA90
void enter_burning_attack(BurningState *s, Actor *a) {
    ENTER_PLAIN(s, a);
    const Anchor *anchor = (const Anchor *)DATA_in_enter_burning_attack_71de38 + a->direction;
    Point p;
    place_beside(&p, a, &anchor->offset);
    s->wave = CALL(Shot * (*)(void *, const Point *, Actor *, int, int), ROM_create_burning_ball)(
        0, &p, a, ((const int32_t *)DATA_in_enter_burning_attack_71de68)[s->level],
        anchor->priority);
    ADD_ACTOR(s->wave);
}

// 0801AAEA
void pose_burning_attack(void) {}

// 0801AAEC
void tick_burning_attack(BurningState *s, Actor *a) {
    int timer = ++a->timer;
    if (timer == 16) {
        Shot *wave = s->wave;
        Point p;
        FRONT_POINT(&p, a);
        wave->place = (Point){p.x << 8, p.y << 8};
        CALL(void (*)(Shot *), ROM_launch_burning_ball)(s->wave);
        s->wave = 0;
        a->frame = 1;
    } else if (timer == 32) {
        go_idle(a);
    }
}

// 0801AB3E
void leave_burning_attack(BurningState *s) {
    if (s->wave)
        REMOVE_ACTOR(s->wave);
    RELEASE(s);
}

// 0801AB5C
void cut_burning_attack(State *s, Actor *a) {
    (void)s;
    go_idle(a);
}

// ---------------------------------------------------------------------------
// Dragon Fist Explosion (table 0804D9B0): the actor advances with the dragon.

// 0801AB7C
void enter_dragon_fist(DragonState *s, Actor *a) {
    ENTER_PLAIN(s, a);
    PLAY(SOUND_DRAGON);
}

// 0801AB96
void leave_dragon_fist(DragonState *s) {
    if (s->dragon) {
        STOP(SOUND_BEAM);
        CALL(void (*)(void *), ROM_burst_dragon)(s->dragon);
    }
    RELEASE(s);
}

// 0801ABBE
void tick_dragon_fist(DragonState *s, Actor *a) {
    if (s->ended) {
        if (a->timer >= 24) {
            go_idle(a);
            return;
        }
        a->timer++;
        a->frame = (a->timer >> 3 & 1) + 2;
        return;
    }
    if (!s->dragon) {
        a->timer++;
        if (!HOLDS_B(a)) {
            go_idle(a);
            return;
        }
        if (a->timer == 16) {
            Point p;
            place_beside(&p, a, (const Point *)DATA_in_tick_dragon_fist + a->direction);
            s->dragon = CALL(void *(*)(void *, Actor *, const Point *, int, void *),
                             ROM_create_dragon)(0, a, &p, 5, 0);
            ADD_ACTOR(s->dragon);
            PLAY(SOUND_BEAM);
        }
        a->frame = a->timer >> 3;
        return;
    }
    if (a->timer < 90) {
        int32_t step = advance(a) ? 96 : 0;
        MOVE_DRAGON(s->dragon, &step);
    }
    Member *m = MEMBER_OF(a);
    drain(m, &s->rest, 1280);
    if (!HOLDS_B(a) || a->timer >= 300 || !ENERGY_OF(m)) {
        s->ended = 1;
        a->timer = 0;
        CALL(void (*)(void *), ROM_finish_dragon)(s->dragon);
        s->dragon = 0;
        STOP(SOUND_BEAM);
        PLAY(SOUND_DRAGON_END);
    }
    a->timer++;
    a->frame = (a->timer >> 3 & 1) + 2;
}

// 0801AD96
void cut_dragon_fist(State *s, Actor *a) {
    (void)s;
    go_idle(a);
}

// ---------------------------------------------------------------------------
// Electric Kamehameha (table 0804E2D8).

// 0801ADA8
void enter_electric_kamehameha(BeamState *s, Actor *a) {
    enter_beam(s, a, (const Anchor *)DATA_in_enter_electric_kamehameha_71de94,
               (const BeamStyle *)DATA_in_enter_electric_kamehameha_725018 + s->level);
}

// 0801AE20
void leave_electric_kamehameha(BeamState *s) { leave_beam(s); }

// 0801AE32
void tick_electric_kamehameha(BeamState *s, Actor *a) {
    tick_level_beam(s, a, (const Point *)DATA_in_tick_electric_kamehameha_71dec4,
                    (const int32_t *)DATA_in_tick_electric_kamehameha_71dee4);
}

// 0801AF1C
void cut_electric_kamehameha(State *s, Actor *a) {
    (void)s;
    go_idle(a);
}

// ---------------------------------------------------------------------------
// Energy Blast (table 0804DC14): a shot by support, as long as the energy is enough.

// 0801AF2E
void enter_energy_blast(BlastState *s, Actor *a) {
    ENTER_PLAIN(s, a);
    s->again = 0;
}

// 0801AF3C
void pose_energy_blast(BlastState *s, Actor *a) {
    int timer = ++a->timer;
    if (timer >= 40) {
        Member *m = MEMBER_OF(a);
        int cost = (m->max_ep * 0xCCD + 0xFFFF) >> 16;
        if (s->again && CAN_AFFORD(m, cost)) {
            s->again = 0;
            PAY(m, cost);
            a->frame = 3 - a->frame;
            a->timer = 16;
            shoot(a);
        } else {
            go_idle(a);
        }
    } else if (timer == 16) {
        a->frame = 1;
        shoot(a);
    }
}

// 0801AFE2
void tick_energy_blast(BlastState *s, Actor *a) {
    if (KEYS_OF(a)->pressed & KEY_B)
        s->again = 1;
}

// 0801B002
void leave_energy_blast(BlastState *s) { RELEASE(s); }

// ---------------------------------------------------------------------------
// Energy Sword (table 0804DC5C): loaded, it rotates the actor for three seconds.

// 0801B00A
void enter_energy_sword(SwordState *s, Actor *a) {
    ENTER_PLAIN(s, a);
    Point p;
    PIXEL_PLACE(&p, a);
    s->sword = CALL(Shot * (*)(void *, Actor *, const Point *), ROM_create_energy_sword)(0, a, &p);
    ADD_ACTOR(s->sword);
    PLAY(SOUND_CHARGE);
}

// 0801B04A
void leave_energy_sword(SwordState *s) {
    REMOVE_ACTOR(s->sword);
    if (s->spinning)
        STOP(SOUND_BEAM);
    else
        STOP(SOUND_CHARGE);
    RELEASE(s);
}

// 0801B086
void pose_energy_sword(void) {}

// 0801B088
void tick_energy_sword(SwordState *s, Actor *a) {
    if (s->spinning) {
        spin(s, a);
        return;
    }
    if (HOLDS_B(a)) {
        PAY(MEMBER_OF(a), 4);
        a->frame = ++a->timer >> 2 & 1;
    } else if (s->sword->age >= 80) {
        s->spinning = 1;
        STOP(SOUND_CHARGE);
        PLAY(SOUND_BEAM);
    } else {
        go_idle(a);
    }
}

// 0801B248
void cut_energy_sword(State *s, Actor *a) {
    (void)s;
    go_idle(a);
}

// ---------------------------------------------------------------------------
// Energy Punch (table 0804DC38): Hits each image and moves from the second level.

// 0801B25A
void enter_energy_punch(PunchState *s, Actor *a) {
    ENTER_PLAIN(s, a);
    PLAY(SOUND_PUNCH);
}

// 0801B27A
void leave_energy_punch(PunchState *s) {
    if (s->blade)
        REMOVE_ACTOR(s->blade);
    RELEASE(s);
}

// 0801B296
void tick_energy_punch(PunchState *s, Actor *a) {
    int timer = ++a->timer;
    if (timer < 8) {
        a->frame = timer >> 2;
        return;
    }
    if (timer >= 60 || !HOLDS_B(a)) {
        go_idle(a);
        return;
    }
    a->frame = (a->timer >> 2 & 1) + 2;
    if (a->timer == 8 && s->level > 1) {
        s->images = (const Image *)DATA_effet_effet_08762270_0 + 3 * a->direction;
        Point p;
        place_beside(&p, a, &PUNCH_OFFSETS[a->direction]);
        s->blade = CREATE_STILL(s->images, &p, 512, 55);
        ADD_ACTOR(s->blade);
    }
    if (s->blade && a->timer >= 52 && !(a->timer & 3))
        SET_IMAGE(s->blade, s->images + ((a->timer - 52) >> 2));
    Strike m;
    m.hit.source = a;
    m.hit.direction = a->direction;
    m.hit.attack = (const Attack *)DATA_in_tick_energy_punch;
    m.hit.scale = PUNCH_SCALES[s->level];
    m.sender = a;
    m.kind = 1;
    area_beside(&m.area, a, s->blade ? LARGE_PUNCH_AREAS : PUNCH_AREAS);
    BROADCAST(0, &m);
    if (s->level > 0 && advance(a) && s->blade) {
        StillImage *blade = s->blade;
        Point p;
        place_beside(&p, a, &PUNCH_OFFSETS[a->direction]);
        blade->place = p;
    }
}

// 0801B470
void cut_energy_punch(State *s, Actor *a) {
    (void)s;
    go_idle(a);
}

// ---------------------------------------------------------------------------
// Final Flash (table 0804D9D4).

// 0801B482
void enter_final_flash(FinalFlashState *s, Actor *a) {
    reset_pose(a);
    s->beam = 0;
    PLAY(SOUND_CHARGE);
}

// 0801B4A4
void leave_final_flash(FinalFlashState *s) {
    if (s->beam)
        REMOVE_ACTOR(s->beam);
    else
        STOP(SOUND_CHARGE);
    RELEASE(s);
}

// 0801B4EC
void tick_final_flash(FinalFlashState *s, Actor *a) {
    int timer = ++a->timer;
    if (timer < 24) {
        if (!HOLDS_B(a))
            go_idle(a);
        else
            a->frame = a->timer < 20 ? a->timer >> 2 & 1 : 2;
        return;
    }
    if (timer == 24) {
        if (!HOLDS_B(a)) {
            go_idle(a);
            return;
        }
        Point p;
        place_beside(&p, a, (const Point *)DATA_in_tick_final_flash_71df9c + a->direction);
        s->beam = CALL(void *(*)(void *, const Point *, Actor *, int),
                       ROM_create_final_flash)(0, &p, a, s->level);
        STOP(SOUND_CHARGE);
        ADD_ACTOR(s->beam);
    }
    Member *m = MEMBER_OF(a);
    drain(m, &s->rest,
          ((const int32_t *)DATA_in_tick_final_flash_71dfbc)[s->level]); // 0.4, 1.4 or 4.6 points
    if (ENERGY_OF(m) && HOLDS_B(a)) {
        a->frame = (a->timer >> 3 & 1) + 3;
        return;
    }
    CALL(void (*)(void *), ROM_end_final_flash)(s->beam);
    s->beam = 0;
    go_idle(a);
}

// 0801B626
void cut_final_flash(State *s, Actor *a) {
    (void)s;
    go_idle(a);
}

// ---------------------------------------------------------------------------
// Flame Kamehameha (table 0804E088): a chain of three to five flames, directed by arrows.

// 0801B638
void enter_flame_kamehameha(FlameState *s, Actor *a) {
    reset_pose(a);
    const Anchor *anchor = (const Anchor *)DATA_in_enter_flame_kamehameha_71dfc8 + a->direction;
    s->length = s->level + 3;
    s->row = (const FlameRow *)DATA_in_enter_flame_kamehameha_756a04 + s->level;
    Point p;
    place_beside(&p, a, &anchor->offset);
    s->start = CREATE_STILL(s->row->start, &p, 256, anchor->priority);
    ADD_ACTOR(s->start);
    PLAY(SOUND_CHARGE);
}

// 0801B6B0
void tick_flame_kamehameha(FlameState *s, Actor *a) {
    int timer = ++a->timer;
    if (timer < 24) {
        SET_IMAGE(s->start, s->row->start + (timer >> 3));
        return;
    }
    if (timer == 24) {
        const Keys *keys = KEYS_OF(a);
        if (!(keys->held & KEY_B)) {
            go_idle(a);
            return;
        }
        REMOVE_ACTOR(s->start);
        s->start = 0;
        STOP(SOUND_CHARGE);
        PLAY(SOUND_BEAM);
        Point p;
        place_beside(&p, a, (const Point *)DATA_in_tick_flame_kamehameha_71dff8 + a->direction);
        s->flames = CALL(void *(*)(void *, const Keys *, Actor *, const Point *, const Point *,
                                   const FlameRow *, void *, int),
                         ROM_create_flame)(0, keys, a, &p, &p, s->row, 0, s->length - 1);
        ADD_ACTOR(s->flames);
        return;
    }
    Member *m = MEMBER_OF(a);
    drain(m, &s->rest,
          ((const int32_t *)
               DATA_in_tick_flame_kamehameha_71e018)[s->level]); // 0.4, 1.5 or 4.8 points
    if (!ENERGY_OF(m) || !HOLDS_B(a)) {
        go_idle(a);
        return;
    }
    a->timer++;
    a->frame = (a->timer >> 3 & 1) + 1;
}

// 0801B818
void pose_flame_kamehameha(void) {}

// 0801B81A
void leave_flame_kamehameha(FlameState *s) {
    if (s->start) {
        REMOVE_ACTOR(s->start);
        STOP(SOUND_CHARGE);
    }
    if (s->flames) {
        REMOVE_ACTOR(s->flames);
        STOP(SOUND_BEAM);
    }
    RELEASE(s);
}

// 0801B862
void cut_flame_kamehameha(State *s, Actor *a) {
    (void)s;
    go_idle(a);
}

// ---------------------------------------------------------------------------
// Super Kamikaze Ghost Attack (table 0804DC80).

// 0801B874
void enter_ghosts(GhostState *s, Actor *a) {
    (void)s;
    reset_pose(a);
}

// 0801B880
void leave_ghosts(GhostState *s, Actor *a) {
    int i;
    for (i = 0; i < s->released; i++) {
        CALL(void (*)(Actor *, const Actor *), ROM_copy_stats)(s->ghosts[i], a);
        CALL(void (*)(Actor *, int), ROM_replace_ghost_behavior)
        (s->ghosts[i], 283); // behaviour 283
    }
    for (; i < s->count; i++) {
        Rect box;
        Point sum;
        IMAGE_BOUNDS(&box, s->ghosts[i]);
        ADD_POINTS(&sum, (const Point *)&box.left, (const Point *)&box.right);
        Point centre = {sum.x >> 1, sum.y >> 1};
        REMOVE_ACTOR(s->ghosts[i]);
        ADD_ACTOR(
            CALL(void *(*)(void *, const Point *, int), ROM_create_burst_flash)(0, &centre, 56));
    }
    RELEASE(s);
}

// 0801B914
void pose_ghosts(void) {}

// 0801B916
void tick_ghosts(GhostState *s, Actor *a) {
    for (int i = 0; i < s->released;
         i++) { // the trained ghosts slide towards their place around the actor
        Point *place = &s->ghosts[i]->place, p, goal;
        PIXEL_PLACE(&p, a);
        ADD_POINTS(&goal, &((const Point(*)[3])DATA_in_tick_ghosts_71e024)[a->direction][i], &p);
        goal.x = (place->x * 31 + (goal.x << 8)) >> 5;
        goal.y = (place->y * 31 + (goal.y << 8)) >> 5;
        s->ghosts[i]->place = goal;
    }
    int timer = ++a->timer;
    if (timer >= 40) {
        if (s->count > s->released)
            s->released = s->count;
        if (!HOLDS_B(a)) {
            go_idle(a);
            return;
        }
        a->frame = 0;
        if (s->count < 3 && CAN_AFFORD(MEMBER_OF(a), GHOST_COST)) {
            PAY(MEMBER_OF(a), GHOST_COST);
            a->timer = 0;
        }
        return;
    }
    a->frame = timer >> 3;
    if (timer != 16)
        return;
    const void *sheet = CALL(const void *(*)(int), ROM_actor_sheet)(GHOST_SHEET);
    Point p;
    place_beside(&p, a, (const Point *)DATA_in_tick_ghosts_71e084 + a->direction);
    Actor *ghost = CALL(Actor * (*)(void *, const void *, uintptr_t, const Point *),
                        ROM_create_ghost)(0, sheet, GHOST_KIND, &p);
    SET_ANIMATION(ghost, 18);
    SET_ACTOR_STATE(ghost, GHOST_STATE);
    ghost->direction = a->direction;
    s->ghosts[s->count++] = ghost;
    ADD_ACTOR(ghost);
}

// 0801BA98
void cut_ghosts(GhostState *s, Actor *a) {
    s->released = 0;
    go_idle(a);
}

// ---------------------------------------------------------------------------
// Instant Transmission (table 0804E334): Visit each target selected, then return.

// 0801BAE6
void enter_teleport(TeleportState *s, Actor *a) {
    PIXEL_PLACE(&s->home, a);
    s->direction = a->direction;
    a->vulnerable = 0;
    SET_ANIMATION(a, 19);
}

// 0801BB08
void leave_teleport(TeleportState *s) {
    ZONES->enabled = 1;
    RELEASE(s);
}

// 0801BB1A
void tick_teleport(TeleportState *s, Actor *a) {
    a->vulnerable = 0;
    int time = ++s->time;
    if (time < 0) {
        if (time == -23) {
            if (s->index < s->choices.count)
                PAY(MEMBER_OF(a), TELEPORT_COSTS[s->index]);
            PLAY(SOUND_TELEPORT);
        }
        ZONES->enabled = 0;
        SET_ANIMATION(a, 19);
        a->frame = -s->time >> 3;
        return;
    }
    if (time == 0) {
        appear(s, a);
        return;
    }
    if (time < 24) {
        a->frame = (24 - time) >> 3;
        return;
    }
    ZONES->enabled = 1;
    if (s->index >= s->choices.count) {
        go_idle(a);
        return;
    }
    const Choice *c = &s->choices.entries[s->index];
    if (c->is_zone == 1) {
        CALL(void (*)(Zone *), ROM_unbound_zone)(c->target);
        next_choice(s);
        return;
    }
    if (s->time == 24) {
        teleport_strike(a);
        a->vulnerable = 0;
    }
    a->frame = (s->time - 24) >> 2;
    if (a->animation->count <= a->frame) {
        a->frame = 0;
        SET_ANIMATION(a, 19);
        next_choice(s);
    }
}

// ---------------------------------------------------------------------------
// Kamehameha (table 0804D9F8) and Kamekameha (table 0804DA1C).

// 0801BDD4
void enter_kamehameha(BeamState *s, Actor *a) {
    enter_beam(s, a, (const Anchor *)DATA_in_enter_kamehameha,
               (const BeamStyle *)DATA_beam_kind + s->level);
}

// 0801BE2E
void leave_kamehameha(BeamState *s) { leave_beam(s); }

// 0801BE40
void tick_kamehameha(BeamState *s, Actor *a) {
    tick_level_beam(s, a, (const Point *)DATA_in_tick_kamehameha_71e128,
                    (const int32_t *)DATA_in_tick_kamehameha_71e148);
}

// 0801BF2C
void cut_kamehameha(State *s, Actor *a) {
    (void)s;
    go_idle(a);
}

// 0801BF3E
void enter_kamekameha(BeamState *s, Actor *a) {
    enter_beam(s, a, (const Anchor *)DATA_in_enter_kamekameha_71e154,
               (const BeamStyle *)DATA_in_enter_kamekameha_7315a8 + s->level);
}

// 0801BF9A
void leave_kamekameha(BeamState *s) { leave_beam(s); }

// 0801BFAC
void tick_kamekameha(BeamState *s, Actor *a) {
    tick_level_beam(s, a, (const Point *)DATA_in_tick_kamekameha_71e184,
                    (const int32_t *)DATA_in_tick_kamekameha_71e1a4);
}

// 0801C0A8
void interrupt_beam_state(void *state, Actor *a) {
    (void)state;
    CHANGE_STATE(a, STATE_IDLE);
}

// 0801C0BA
void enter_masenko(MasenkoState *s, Actor *a) {
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
    const Muzzle *m = &MASENKO_MUZZLES[a->direction];
    Point p;
    place_beside(&p, a, &m->offset);
    s->ball = CREATE_BALL(0, &p, m->flags, a, &BALL_MODELS[s->level]);
    const Keys *keys = s->level == 2 ? KEYS_OF(a) : 0;
    p = ground_middle(a);
    s->aim = CREATE_AIM(0, &p, a->direction, keys);
    ADD_ACTOR(s->ball);
    ADD_ACTOR(s->aim);
}

// 0801C168
void masenko_no_animation(void) {}

// 0801C16A
void tick_masenko(MasenkoState *s, Actor *a) {
    if (a->timer) {
        if (++a->timer >= 32)
            CHANGE_STATE(a, STATE_IDLE);
        return;
    }
    if (!(KEYS_OF(a)->released & KEY_B))
        return;
    a->timer = 1;
    a->frame = 1;
    THROW_BALL(s->ball, a->direction, s->aim->distance);
    s->ball = 0;
    REMOVE_ACTOR(s->aim);
    s->aim = 0;
}

// 0801C1CC
void leave_masenko(MasenkoState *s) {
    if (s->ball)
        REMOVE_ACTOR(s->ball);
    if (s->aim)
        REMOVE_ACTOR(s->aim);
    RELEASE(s);
}

// 0801C1F6
void enter_power_down(void *state, Actor *a) {
    a->vulnerable = 0;
    ENTER_PLAIN_STATE(state, a);
}

// 0801C206
void finish_power_down(void *state, Actor *a) {
    (void)state;
    Member *m = MEMBER_OF(a);
    const Form *old = &FORMS[m->form];
    if (old->reverted == NO_FORM) {
        CHANGE_STATE(a, STATE_IDLE);
        return;
    }
    if (old->flags & FORM_RESERVE || old->flags & FORM_RESERVE2) {
        STORE(m->reserve, 0);
        STORE(m->reserve2, 0);
    }
    change_form(a, m, old->reverted);
}

// 0801C2AC
void leave_power_down(void) {}

// 0801C2AE
void finish_saiyaman_off(void *state, Actor *a) {
    (void)state;
    change_form(a, MEMBER_OF(a), FORM_GOHAN);
}

// 0801C30A
void leave_saiyaman_off(void *state) { RELEASE(state); }

// 0801C312
void finish_transformation(TransformState *s, Actor *a) {
    s->done = 1;
    Member *m = MEMBER_OF(a);
    const Form *old = &FORMS[m->form];
    active_member()->fatigue = NEW_FATIGUE;
    change_form(a, m, old->next);
    int flags = FORMS[m->form].flags;
    if (flags & FORM_RESERVE2)
        STORE(m->reserve2, m->max_ep);
    else if (flags & FORM_RESERVE)
        STORE(m->reserve, m->max_ep);
}

// 0801C3EC
void enter_transformation(TransformState *s, Actor *a) {
    s->done = 0;
    ENTER_PLAIN_STATE(s, a);
    PLAY(SOUND_TRANSFORMING);
    s->flash = 0;
    switch (TRANSFORMATION_LOOK) {
    case 0: {
        Point p;
        place_below(&p, a, 1);
        LoopingFlash *f = ALLOCATE(sizeof *f);
        if (f) {
            CREATE_FLASH(f, &p, RISING_LOOP, 3, 0x4000, 1024, 56);
            *(uintptr_t *)f = TABLE_LoopingFlash;
            f->first = RISING_LOOP;
        }
        s->flash = f;
        ADD_ACTOR(f);
        break;
    }
    case 1: {
        Point p;
        place_below(&p, a, 2);
        ADD_ACTOR(CREATE_FLASH(0, &p, RISING_ONCE, 7, 0xC88, 1024, 56));
        break;
    }
    }
}

// 0801C4F4
void tick_transformation(TransformState *s, Actor *a) {
    (void)s;
    Member *m = MEMBER_OF(a);
    int filled = bios_divide(m->max_ep * a->timer, a->animation->count << 4);
    if (FORMS[m->form].flags & FORM_RESERVE)
        STORE(m->reserve2, filled);
    else
        STORE(m->reserve, filled);
}

// 0801C552
void leave_transformation(TransformState *s, Actor *a) {
    if (!s->done) {
        Member *m = MEMBER_OF(a);
        if (FORMS[m->form].flags & FORM_RESERVE)
            STORE(m->reserve2, 0);
        else
            STORE(m->reserve, 0);
    }
    if (s->flash)
        REMOVE_ACTOR(s->flash);
    STOP_SOUND(SOUND_TRANSFORMING);
}

// 0801C5BC
void interrupt_transformation(TransformState *s, Actor *a) {
    (void)s;
    CHANGE_STATE(a, STATE_IDLE);
}

// 0801C5CE
void finish_saiyaman_on(void *state, Actor *a) {
    (void)state;
    change_form(a, MEMBER_OF(a), FORM_SAIYAMAN);
}

// 0801C62C
void leave_saiyaman_on(void *state) { RELEASE(state); }

// 0801C634
void enter_volleyball(void *state, Actor *a) { ENTER_PLAIN_STATE(state, a); }

// 0801C63C
void volleyball_no_animation(void) {}

// 0801C63E
void tick_volleyball(void *state, Actor *a) {
    (void)state;
    a->timer++;
    if (a->timer > 32) {
        CHANGE_STATE(a, STATE_IDLE);
        return;
    }
    a->frame = a->timer >> 4;
    if (a->timer != 16)
        return;
    Point p;
    place_beside(&p, a, &VOLLEY_OFFSETS[a->direction]);
    ADD_ACTOR(CREATE_VOLLEY_BEAM(&p, a));
}

// 0801C6C8
void leave_volleyball(void *state) { RELEASE(state); }

// 0801C6D0
void interrupt_volleyball(void *state, Actor *a) {
    (void)state;
    CHANGE_STATE(a, STATE_IDLE);
}
