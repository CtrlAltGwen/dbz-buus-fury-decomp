// Scenario commands given to actors.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct ActorA ActorA;
typedef struct Animation Animation;
typedef struct Command Command;
typedef struct Commands Commands;
typedef struct NumberCommand NumberCommand;
typedef struct PlaceCommand PlaceCommand;
typedef struct Scenery Scenery;
typedef struct Sheet Sheet;

typedef struct {
    uintptr_t methods;
    int32_t order;             // +4
    uint8_t flags, pad9[3];    // +8
    uint16_t tile, tile_bytes; // +12
} Drawn;

typedef struct {
    int32_t x, y;
} Point;

struct Command {
    uintptr_t methods; // +0: destroy, +4 start, +8 move, +12 finish?, +16 can stay the last?
    Command *next;     // +4
};
_Static_assert(sizeof(Command) == 8, "Command");

struct Commands {
    Command *first; // +0: sequence of commands and its actor
    Actor *owner;   // +4: sequence of orders and its actor
};
_Static_assert(sizeof(Commands) == 8, "Commands");

struct Animation {
    int32_t count; // +0: number of images
};
_Static_assert(sizeof(Animation) == 4, "Animation");

// Image of an actor: only the fields read here are named.
typedef struct {
    uint32_t pieces;
    int8_t dx, dy;         // +4: from the actor point to the corner of the picture
    uint8_t width, height; // +6
} ActorFrame;

struct Sheet {
    uint8_t animations; // +0
    uint8_t unknown1[7];
    uint8_t width;  // +8: ground right-of-way
    uint8_t height; // +9: ground right-of-way
    uint8_t unknown10[78];
    const Animation *second; // +88: second animation, none if missing
};
_Static_assert(sizeof(Sheet) == 92, "Sheet");

// Screen of the fighter's choice.
struct Actor {
    union {
        Drawn drawn; // +0
        struct {
            uintptr_t methods; // +0
            int32_t depth;     // +4
            uint8_t flags;     // +8: bits 4 and 5 = priority
            uint8_t skip9_6[3];
            uint16_t tile;       // +12
            uint16_t tile_bytes; // +14
        };
    };
    uint8_t direction; // +16: 0 low, 1 high, 2 left, 3 right
    uint8_t frame;     // +17: 0 low, 1 high, 2 left, 3 right
    uint16_t timer;    // +18: images passed in the state
    void *state;       // +20
    void *motion;      // +24
    uint8_t unknown28[28];
    const uint8_t *remap; // +56: color conversion table in place
    uint8_t unknown60[20];
    const Animation *animation; // +80
    const ActorFrame *current;  // +84
    const Sheet *sheet;         // +88
    uint8_t unknown92[16];
    Point screen; // +108
    uint8_t unknown116[256];
    int16_t offset_x; // +372: image shift
    int16_t offset_y; // +374: image shift
    Point shadow;     // +376: shadow offset, in pixels
    int32_t rotation; // +384
    uint8_t unknown388[8];
    union {
        uint8_t context[20]; // +396: context of its commands; +4: actor
        Commands commands;   // +396
    };
    union {
        Point place; // +416: in 1/256 of pixel
        struct {
            int32_t x256; // +416: position in 1/256 pixel
            int32_t y256; // +420: position in 1/256 of pixel
        };
    };
    int32_t z;         // +424: 1/256 of pixel
    int32_t heading;   // +428
    uint16_t strength; // +432
    uint16_t power;    // +434
    uint8_t unknown436[20];
    int32_t guarding;   // +456
    int32_t vulnerable; // +460
    uint8_t side;       // +464: camp, copied in the genre of the blows
    uint8_t unknown465[19];
    int32_t order;    // +484: here, not asked to a ring (0: none); elsewhere, stage of the fight
    int32_t mark1;    // +488: images of the clock; +1E8 is placed at the creation
    int32_t mark2;    // +492: images of the clock; +1E8 is placed at the creation
    Actor *followers; // +496
    Actor *leader;    // +500: leader, follower next
    Actor *next;      // +504: leader, next follower
    uint8_t unknown508[4];
    const Sheet *own_sheet; // +512: here, sheet to be taken back at the end of the treat
    int32_t safe_time; // +516: images before a piece of enemy with rings becomes vulnerable again
    uint8_t unknown520[136];
    uint8_t hit_direction; // +656: enemy only; direction of last shot received
    uint8_t unknown657[3];
};
_Static_assert(sizeof(Actor) == 660, "Actor");

struct NumberCommand {
    union {
        Command base;      // +0
        uintptr_t methods; // +0
    };
    int32_t value; // +8
    int32_t time;  // +12
};
_Static_assert(sizeof(NumberCommand) == 16, "NumberCommand");

struct PlaceCommand {
    union {
        Command base;      // +0
        uintptr_t methods; // +0
    };
    union {
        Point to; // +8
        struct {
            int32_t x; // +8
            int32_t y; // +12
        };
    };
};
_Static_assert(sizeof(PlaceCommand) == 16, "PlaceCommand");

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

// Object of the decor that the commands move; its class is in src/play/stagery.c.
struct Scenery {
    uintptr_t methods; // +0
    int32_t depth;     // +4
    uint8_t unknown8[16];
    int32_t depth_offset; // +24
    int32_t shown;        // +28: supposed sense, from Legacy of Goku II
    uint8_t unknown32[4];
    Rect box; // +36
};
_Static_assert(sizeof(Scenery) == 52, "Scenery");

typedef struct {
    int16_t x, y;
} Point16;
typedef void (*Void1)(void *);
typedef void (*Void2)(void *, void *);
typedef int (*Int1)(void *);
typedef int (*Int2)(void *, void *);
typedef void (*SetNumber)(void *, int);
typedef struct {
    uintptr_t methods;
} Object;

// A sequence of commands of an object: the first, then the object itself.
typedef struct {
    Command *first;
    void *owner; // +4
} CommandsA;

struct ActorA {
    uintptr_t methods;         // +000
    int32_t depth;             // +004
    uint8_t flags, pad9[3];    // +008
    uint16_t tile, tile_bytes; // +00C
    uint8_t direction, frame;  // +010: 0 low, 1 high, 2 left, 3 right
    uint16_t timer;            // +012
    void *state, *motion;      // +014
    uint8_t unknown1C[0x34];
    const Animation *animation; // +050
    uint8_t unknown54[0x138];
    CommandsA commands; // +18C
    uint8_t unknown194[12];
    int32_t x256, y256, z; // +1A0: 1/256 pixel
    uint8_t unknown1AC[28];
    int32_t guarding;        // +1C8
    int32_t vulnerable;      // +1CC
    uint8_t side, pad1D1[3]; // +1D0: copied in the genre of the shots sent
    uint8_t unknown1D4[28];
    ActorA *followers; // +1F0
    uint8_t unknown1F4[28];
    int32_t guard_start; // +210: clock at the beginning of the guard
    uint8_t unknown214[16];
};

typedef struct {
    Point place;
    int direction;
    CommandsA list;
    int current;
} Leaving;

typedef struct {
    Command base;
    Point to;              // +8
    int32_t speed;         // +16: 100ths of pixel per image
    Point size;            // +20
    Point velocity, place; // +28, +36: 1/256 of pixel
    int32_t left, done;    // +44, +48
} SceneryMove;

// Run a scenario: received by the orders.
typedef struct {
    uint32_t unknown0;
    Actor *actor;
} Context;

// Scenario commands. +4: beginning, +8: each image, +12: true when it is finished.
typedef struct {
    uintptr_t methods;
    uint32_t unknown4;
    uint8_t value;
} ByteCommand;

typedef struct {
    uintptr_t methods;
    uint32_t unknown4;
    const Actor *target;
} FaceCommand;

typedef struct {
    uintptr_t methods;
    uint32_t unknown4;
    int32_t red, green, blue; // +8
    int32_t length, left;     // +0x14
    int32_t fall, step;       // +0x1c: below fall, the colour is removed
} FlashCommand;

// Walk to a point; base is in 08020610.
typedef struct {
    uintptr_t methods;
    uint32_t next; // +4
    int32_t limit; // +8: 100 at the start
    uint32_t unknown12[2];
    Point target; // +0x14
    uint32_t unknown28;
    int32_t unknown32;           // +0x20
    uint8_t unknown36, pad37[3]; // +0x24
    const Actor *leader;         // +0x28
    Point offset;                // +0x2c
} FollowCommand;

typedef struct {
    uint8_t unknown0[0x54];
    const Animation *animations[]; // +54
} SheetB;

typedef struct {
    uint8_t unknown0[0x50];
    const Actor *owner;
} BeamHead; // +50: launcher; complete structure in src/link/trade.c
typedef struct {
    uint8_t bytes[16];
} BeamKind;

typedef struct {
    void *actors; // 03001C4C
    struct {
        Point offset;
        int32_t flags;
    } charge[4];     // +4: by direction, in pixels
    Point muzzle[4]; // +34: where the radius is from
} BeamPose;

typedef struct {
    uintptr_t methods;
    void *next;        // +4
    int32_t frames;    // +8: images remaining
    int32_t direction; // +C
    void *shot;        // +10: radius launched
} BeamCommand;

typedef struct {
    uintptr_t methods;
    void *next;   // +4
    Point to;     // +8: arrival, in pixels
    void *shot;   // +10
    int32_t aim;  // +14: for a lower goal, 0 left, 2 below, 4 right
    int32_t left; // +18: remaining flight images
} FreezeCommand;

typedef struct {
    int32_t count;
    const ActorFrame *frames[][4]; // +4: per image, then by direction
} AnimationA;

// Image piece of a shot or a flash.
typedef struct {
    int8_t x, y;
    uint8_t width, height;
    uint32_t attributes; // +4
    const void *pixels;  // +8
} Frame;

// Base of fire (08019B04).
typedef struct {
    uintptr_t methods;
    int32_t depth;                     // +04
    uint8_t flags, pad9[3];            // +08
    uint16_t tile, tile_bytes;         // +0C
    uint8_t direction, side, pad18[2]; // +10
    const Frame *uploaded, *frame;     // +14
    Actor *volatile owner; // +1C: zero when missing; original read it again after each test
    Point place;           // +20: in 1/256 of pixel
    Rect box;              // +28: on the map
    Point screen;          // +38
} Shot;

typedef struct Manager {
    uint32_t unknown0;
    struct {
        int32_t count;
        void *items[128];
    } active; // +004
    uint8_t unknown208[0x9F0];
    struct Manager *paused; // +BF8: Hanging scene manager
} Manager;

// Targeted ball, which does not touch anyone (table 0804D234).
typedef struct {
    Shot shot;
    Point velocity;      // +40
    const Frame *frames; // +48: four images of this direction
    int32_t ending;      // +4C: images to wait after arrival, 0 in flight
    int32_t clock;       // +50
} AimedShot;

typedef struct {
    uintptr_t methods; // 0804DCE0
    void *next;
    Point velocity;  // +08
    int32_t steps;   // +10: images before arrival
    int32_t speed;   // +14: in one hundredths of pixel
    AimedShot *shot; // +18
    union {
        const Actor *actor;
        Point point;
    } target; // +1C
} ShotCommand;

typedef struct {
    uintptr_t methods;
    void *next;
    Point point;
} BurstCommand;
typedef void (*Void2B)(void *, int);
typedef void (*Void3)(void *, int, int);

typedef struct {
    uintptr_t methods;
    uint32_t next;
    Point speed;        // +8: 1/256 of pixel per image; includes the climb
    Point place;        // +10: 1/256 of pixel
    Point target;       // +18: in pixels
    Point shadow;       // +20: shadow shift at the start
    Point shadow_moved; // +28: 1/256 of pixel; compensates for climb
    Point shadow_speed; // +30
    int32_t frames;     // +38: duration of flight
    int32_t time;       // +3C: 8 images d'elan, flight, 8 images of reception
} Hop;

// Command "play animation" (table 0804E268), and the state it gives to the actor (table
// 0804DE58).
typedef struct {
    Command base;
    uint8_t number, pad9[3]; // +8: status number, which gives animation
    int32_t period;          // +12: game images per image
    int32_t loops;           // +16: 0 without end
    int32_t done;            // +20: already true to creation if the scenario does not wait
    int32_t first, count;    // +24: image where to recap, number of images
} AnimationCommand;

typedef struct {
    uintptr_t methods;
    AnimationCommand *command;           // +4: to be notified at the end, or 0
    int32_t period, loops, first, count; // +8
} AnimationState;

typedef struct {
    Command base;
    Point size, offset;
} ShadowCommand;

typedef struct {
    Command base;
    int32_t speed;       // +8: 100ths of pixel per image
    Point velocity;      // +12: 1/256 of pixel per image
    Point target;        // +20: pixels
    int32_t steps, done; // +28
    uint8_t state;       // +36: condition during operation (table 0804D0A4)
} MoveCommand;

typedef struct {
    Command base;
    uint8_t state, pad9[3];
    int32_t frame;
} PoseCommand;
typedef uint32_t Word;

typedef struct {
    uint8_t animation_count;
    uint8_t unknown1[83];
    const Animation *animations[]; // +54
} SheetA;

typedef struct {
    uint8_t red, green, blue, strength;
} Tint; // supposed strength sense
typedef struct {
    Tint tint;
    const uint8_t *remap;
} TintMap;
typedef struct {
    uintptr_t methods;
    void *next;
    const uint8_t *remap;
} TintCommand;
typedef struct {
    uintptr_t methods;
    void *next;
    int32_t value;
} ValueCommand;
typedef struct {
    const uint16_t *glyphs;
    int32_t default_width;
} Font; // glyphs[letter]: place of its width in glyphs

typedef struct {
    uint8_t align, line_height;  // +00: 0 left, 1 centered, 2 right
    uint8_t shadow, colour;      // +02
    int32_t x, y;                // +04
    const Font *font;            // +0C
    Rect clip;                   // +10
    uintptr_t plot;              // +20: draw a letter
    uint8_t *pixels;             // +24
    int32_t width, height, size; // +28
} Canvas;

typedef struct {
    uint8_t unknown0[0x16];
    uint16_t tile; // +16
    uint8_t unknown18[4];
    int32_t shown; // +1C
} Piece;           // decor (00c000)

typedef struct {
    void *first;
    Piece *owner;
} PieceCommands;

typedef struct {
    uintptr_t methods;
    void *next;         // +04
    int32_t time, done; // +08
    int32_t
        vanishes; // +10: 0, a round-trip of five images; otherwise the eight, then the decor is hidden
} PieceAnimation;

#define CALL(type, address) ((type)((address) | 1))

// A table of methods contains movements related to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

#define LEAVE_CELLS(a) METHOD(Void1, a, 60)(a)
#define MAP_STATE RAM_map_state
#define ACTORS ((uint8_t *)RAM_actors)
#define EVENT_ACTOR (*(ActorA **)RAM_event_actor) // actor of the current event
#define EVENT_ACTOR_CHANGED (*(int32_t *)RAM_event_actor_changed)
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define ADD_ACTOR(o) CALL(void (*)(void *, void *), ROM_append_actor)(ACTORS, o)
#define REMOVE_ACTOR(o) CALL(void (*)(void *, void *), ROM_remove_actor)(ACTORS, o)
#define DIVIDE(by, value) CALL(int (*)(int, int), ROM_divide)(by, value)
#define APPEND_COMMAND(c, list) CALL(void (*)(Command *, CommandsA *), ROM_append_effect)(c, list)
#define RUN_SCENE(s) CALL(int (*)(void *), ROM_run_modal_scene)(s)
#define EFFECTS ((void *)(RAM_sound + 0x5c4))
#define CAMERA ((void *)RAM_camera)
#define PLAYER_REMOVED (*(int32_t *)RAM_event_actor_changed)
#define SOUNDS ((const uint8_t(*)[12])DATA_sound)
#define PLAY(sound)                                                                                \
    CALL(void (*)(void *, const void *, int, int), ROM_play_effect)(EFFECTS, SOUNDS[sound], 64, 0)
#define ALWAYS static inline __attribute__((always_inline))
#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define STATE_STAND 0
#define ACTOR_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds)(out, a)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define REST_ACTOR(a) CALL(void (*)(Actor *), ROM_rest_actor)(a)

#define CREATE_BEAM(place, flags, a, kind)                                                         \
    CALL(void *(*)(void *, const Point *, int, const Actor *, const BeamKind *), ROM_create_beam)  \
    (0, place, flags, a, kind)

#define FIRE_BEAM(beam, direction, place)                                                          \
    CALL(void (*)(void *, int, const Point *), ROM_fire_beam)(beam, direction, place)
#define END_BEAM(beam) CALL(Void1, ROM_end_beam)(beam)
#define FIRST_POSE ((const BeamPose *)DATA_first_pose) // the three tables have the same values
#define SECOND_POSE ((const BeamPose *)DATA_second_pose)
#define THIRD_POSE ((const BeamPose *)DATA_third_pose)
#define CANDY_MUZZLES ((const Point *)DATA_candy_muzzles) // by direction

#define CREATE_CANDY_BEAM(place, direction, a)                                                     \
    CALL(void *(*)(void *, const Point *, int, Actor *), ROM_create_candy_beam)                    \
    (0, place, direction, a)

#define FREEZE_MUZZLES ((const Point *)DATA_freeze_muzzles) // per target

#define CREATE_FREEZE_SHOT(from, direction, a, to)                                                 \
    CALL(void *(*)(void *, const Point *, int, Actor *, const Point *), ROM_create_freeze_shot)    \
    (0, from, direction, a, to)

#define ACTING ((void *)RAM_ghost_state)
#define SOUND(n) (DATA_sound + 12 * (n))
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define MAKE_ROOM(bytes) CALL(void (*)(void *, int), ROM_make_tile_room)(ACTORS, bytes)
#define SET_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define IMAGE_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_image_bounds)(out, a)
#define FRONT_POINT(out, a) CALL(void (*)(Point *, const Actor *), ROM_front_point)(out, a)

// (start, finish, count, not, speed in one hundredth of pixel)
#define PLAN_PATH                                                                                  \
    CALL(void (*)(const Point *, const Point *, int32_t *, Point *, int), ROM_plan_path)

#define INIT_SHOT(s, bytes, owner)                                                                 \
    CALL(void (*)(void *, unsigned, Actor *), ROM_init_shot)(s, bytes, owner)
#define SHOT_BOUNDS(s) CALL(void (*)(void *), ROM_shot_bounds)(s)
#define CREATE_BURST(p, flags)                                                                     \
    CALL(void *(*)(void *, const Point *, int), ROM_create_burst_flash)(0, p, flags)
enum { HOP_ANIMATION = 14, HOP_GRAVITY = 8, HOP_PAUSE = 8 };
#define SET_SHADOW(a, size) CALL(void (*)(Actor *, const Point *), ROM_set_shadow)(a, size)
#define SET_ACTOR_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define INLINE static inline __attribute__((always_inline))
#define SHOW_STATE_FRAME(a, n, i) METHOD(void (*)(void *, int, int), a, 48)(a, n, i)
#define TAKE_CELLS(a) METHOD(Void1, a, 64)(a)
#define REMAP_ACTOR(a, map) CALL(void (*)(Actor *, const uint8_t *), ROM_remap_actor)(a, map)
#define TINT_MAPS ((const TintMap *)DATA_tint_maps)
#define TINT_COUNT 20
#define TILES(tile) ((MEM_VRAM + 0x10000) + (tile) * 32)
#define EXPAND(to, from) CALL(void (*)(void *, const void *), ROM_unpack)(to, from)
#define CREATE_CANVAS(c, width, height)                                                            \
    CALL(void (*)(Canvas *, int, int), ROM_create_canvas)(c, width, height)
#define DESTROY_CANVAS(c) CALL(void (*)(Canvas *, int), ROM_destroy_canvas)(c, 0)
#define CANVAS_TILES(c, to) CALL(void (*)(Canvas *, uintptr_t), ROM_canvas_to_tiles_03f9b8)(c, to)
#define PIECE_ROUND_TRIP ((const uint8_t *)DATA_piece_round_trip) // images 0, 1, 2, 1, 0
#define PIECE_IMAGES ((const void *const *)DATA_piece_images)     // eight compressed images
AimedShot *create_scripted_shot(AimedShot *s, const Point *at, const Point *velocity,
                                int direction);
void end_small_aimed(AimedShot *s);

// Remove the actor, but keep the controls running.
static void take_out(CommandsA *list, Leaving *out) {
    ActorA *a = list->owner;
    out->current = a == EVENT_ACTOR;
    if (out->current)
        EVENT_ACTOR_CHANGED = 1;
    LEAVE_CELLS(a);
    out->place = (Point){a->x256 >> 8, a->y256 >> 8};
    out->direction = a->direction;
    out->list.first = list->first;
    list->first = 0;
    REMOVE_ACTOR(a);
}

// Wait until all the objects are finished.
static void run_commands(void) {
    Object *scene = ALLOCATE(sizeof *scene);
    if (scene)
        scene->methods = TABLE_WaitForAll;
    RUN_SCENE(scene);
}

ALWAYS int magnitude(int v) { return v < 0 ? -v : v; }
ALWAYS Point centre(const Rect *r) {
    return (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

// Pixel actor's square, offset.
ALWAYS Point pixels_from(const Actor *a, const Point *offset) {
    return (Point){(a->place.x >> 8) + offset->x, (a->place.y >> 8) + offset->y};
}

ALWAYS void begin_state(Actor *a) {
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
}

ALWAYS void begin_beam(BeamCommand *k, const Commands *list, const BeamPose *pose, uintptr_t kind,
                       int animation) {
    int direction = k->direction;
    Actor *a = list->owner;
    a->direction = direction;
    SET_ANIMATION(a, animation);
    REST_ACTOR(a);
    begin_state(a);
    int facing = a->direction;
    Point place = pixels_from(a, &pose->charge[facing].offset);
    k->shot = CREATE_BEAM(&place, pose->charge[facing].flags, a, (const BeamKind *)kind);
    ((BeamHead *)k->shot)->owner = 0; // the radius no longer depends on the actor
    ADD_ACTOR(k->shot);
}

// True from the twenty-fourth image; the ray leaves to it.
ALWAYS int advance_beam(const BeamCommand *k, Actor *a, const BeamPose *pose) {
    a->timer++;
    if (a->timer < 24)
        return 0;
    if (a->timer == 24) {
        Point place = pixels_from(a, &pose->muzzle[a->direction]);
        FIRE_BEAM(k->shot, a->direction, &place);
    }
    return 1;
}

ALWAYS int finish_beam(BeamCommand *k, const Commands *list) {
    if (--k->frames)
        return 0;
    CHANGE_STATE(list->owner, STATE_STAND);
    END_BEAM(k->shot);
    return 1;
}

ALWAYS int distance(int n) { return n < 0 ? -n : n; }
ALWAYS void add_burst(const Point *p) { ADD_ACTOR(CREATE_BURST(p, 55)); }
ALWAYS void show_hop(Actor *a, int frame) { METHOD(Void3, a, 48)(a, HOP_ANIMATION, frame); }

static void plan_move(MoveCommand *c, Actor *a) {
    Point from = {a->place.x >> 8, a->place.y >> 8};
    PLAN_PATH(&from, &c->target, &c->steps, &c->velocity, c->speed);
    LEAVE_CELLS(a);
}

ALWAYS unsigned tint_gap(const Tint *a, const Tint *b) {
    int red = b->red - a->red, green = b->green - a->green, blue = b->blue - a->blue,
        strength = b->strength - a->strength;
    return red * red + green * green + blue * blue + strength * strength;
}

// 08015944
void command_enter_state(const ByteCommand *k, const Context *x) {
    METHOD(void (*)(Actor *, int), x->actor, 40)(x->actor, k->value);
}

// 08015958
int command_state_left(const ByteCommand *k, const Context *x) {
    if (!k->value)
        return 1;
    return 1 - METHOD(int (*)(Actor *, int), x->actor, 52)(x->actor, k->value);
}

// 08015978
void command_motion_12(const void *k, const Context *x) {
    Actor *a = x->actor;
    struct {
        uintptr_t methods;
        uint8_t value;
    } *motion = ALLOCATE(8);
    if (motion) {
        motion->methods = TABLE_BlinkState;
        motion->value = 12;
    }
    CALL(void (*)(Actor *, void *), ROM_set_movement)(a, motion);
}

// 0801599C
void tick_face_actor(const FaceCommand *k, const Context *x) {
    if (!k->target)
        return;
    int dx = k->target->x256 - x->actor->x256, dy = k->target->y256 - x->actor->y256;
    int across = dx < 0 ? -dx : dx, along = dy < 0 ? -dy : dy;
    if (across >= along)
        x->actor->direction = dx > 0 ? 3 : 2;
    else
        x->actor->direction = dy > 0 ? 0 : 1;
}

// 080159F4
int countdown_effect(NumberCommand *k) { return --k->value == 0; }

// 08015A04
void play_effect_sound(const NumberCommand *k) { PLAY(k->value); }

// 08015A30
void tick_flash(FlashCommand *k) {
    int time = --k->left;
    if (time > k->fall)
        time = k->length - time;
    CALL(void (*)(int, int, int, int), ROM_tint_world_palette)
    (k->red, k->green, k->blue, time * k->step);
}

// 08015A50.
int flash_done(const FlashCommand *k) { return k->left == 0; }

// 08015A60
void command_remove_actor(const void *k, const Context *x) {
    Actor *a = x->actor;
    if ((void *)a == (void *)EVENT_ACTOR)
        PLAYER_REMOVED = 1;
    CALL(void (*)(void *, int, Actor *), ROM_broadcast_event)(ACTORS, 18, a);
    METHOD(void (*)(Actor *), a, 60)(a);
    CALL(void (*)(void *, Actor *), ROM_remove_actor)(ACTORS, a);
}

// 08015AA0
void command_direction(const ByteCommand *k, const Context *x) { x->actor->direction = k->value; }

// 08015AA8
void command_shake(const NumberCommand *k) {
    CALL(void (*)(int, int), ROM_start_camera_shake)(k->time, k->value);
}

// 08015AB4
void tick_shake(NumberCommand *k) { k->time--; }

// 08015ABC
void command_place(const PlaceCommand *k, const Context *x) {
    Actor *a = x->actor;
    METHOD(void (*)(Actor *), a, 60)(a);
    a->x256 = k->x * 256;
    a->y256 = k->y * 256;
    METHOD(void (*)(Actor *), a, 64)(a);
}

// 08015AF0
FollowCommand *create_follow(FollowCommand *k, const Actor *leader, const Point *offset) {
    if (!k) {
        k = ALLOCATE(sizeof *k);
        if (!k)
            return 0;
    }
    k->next = 0;
    k->unknown32 = 0;
    k->unknown36 = 1;
    k->methods = TABLE_ApproachCommand;
    k->leader = leader;
    k->offset = *offset;
    return k;
}

// 08015B1E
void start_follow(FollowCommand *k, const Context *x) {
    k->limit = 100;
    k->target.x = (k->leader->x256 >> 8) + k->offset.x;
    k->target.y = (k->leader->y256 >> 8) + k->offset.y;
    k->unknown32 = 0;
    CALL(void (*)(FollowCommand *, const Context *), ROM_start_walk)(k, x);
}

// 08015B68
uintptr_t *create_pan_wait(uintptr_t *k, const Point *to, int speed) {
    if (!k) {
        k = ALLOCATE(sizeof *k);
        if (!k)
            return 0;
    }
    *k = TABLE_GlideWait;
    void *pan = CALL(void *(*)(void *, const Point *, int), ROM_create_camera_pan)(0, to, speed);
    CALL(void (*)(void *, void *), ROM_camera_start)(CAMERA, pan);
    return k;
}

// 08015B9E
int pan_done(void) { return 1 - CALL(int (*)(void *), ROM_camera_moving)(CAMERA); }

// 08018394
void command_replace_by_walker(const NumberCommand *k, CommandsA *list) {
    Leaving old;
    int sheet = k->value;
    take_out(list, &old);
    Point16 place = {old.place.x, old.place.y};
    ActorA *made =
        CALL(ActorA * (*)(ActorA *, const void *, const Point16 *),
             ROM_create_idle_walker)(0, CALL(const void *(*)(int), ROM_actor_sheet)(sheet), &place);
    made->direction = old.direction;
    ADD_ACTOR(made);
    APPEND_COMMAND(old.list.first, &made->commands);
    if (old.current)
        EVENT_ACTOR = made;
}

// 08018432
void command_replace_by_object(const NumberCommand *k, CommandsA *list) {
    Leaving old;
    take_out(list, &old);
    ActorA *made = CALL(ActorA * (*)(uintptr_t, int, const Point *, int),
                        ROM_spawn_object_at)(MAP_STATE, k->value, &old.place, old.direction);
    APPEND_COMMAND(old.list.first, &made->commands);
    if (old.current)
        EVENT_ACTOR = made;
}

// 080192B0
void detach_command(Command *c, CommandsA *list) {
    list->first = c->next;
    c->next = 0;
}

// 080192CE
void plan_path(const Point *from, const Point *to, int32_t *steps, Point *velocity, int speed) {
    *steps = 1;
    velocity->x = 0;
    velocity->y = 0;
    int dx = to->x - from->x, dy = to->y - from->y;
    if (!(dx | dy))
        return;
    int distance = CALL(int (*)(uint64_t), ROM_square_root_64)((int64_t)(dx * dx + dy * dy) << 16);
    *steps = (DIVIDE(speed, distance * 100) >> 8) + 1;
    velocity->x = DIVIDE(*steps, dx << 8);
    velocity->y = DIVIDE(*steps, dy << 8);
}

// 08019348
void open_block(int32_t *open) { *open = 1; }

// 0801934E
void close_block(int32_t *open) {
    run_commands();
    *open = 0;
}

// 0801936A
void give_command(const int32_t *open, Command *c, CommandsA *list) {
    if (!list) {
        if (c)
            METHOD(SetNumber, c, 0)(c, 1);
        return;
    }
    Command **last = &list->first;
    while (*last)
        last = &(*last)->next;
    *last = c;
    if (!*open)
        run_commands();
}

// 080193AE
int commands_message(CommandsA *list, int kind) {
    Command *c;
    switch (kind) {
    case 12:
        c = list->first;
        if (!c)
            return 1;
        METHOD(Void2, c, 8)(c, list);
        c = list->first;
        if (METHOD(Int2, c, 12)(c, list)) {
            c = list->first;
            if (!c->next && METHOD(Int1, c, 16)(c))
                return 1;
            CALL(void (*)(uintptr_t, Command *, CommandsA *), ROM_next_command)
            (RAM_dialogues, list->first, list);
        }
        return 2;
    case 13:
        c = list->first;
        if (c)
            METHOD(Void2, c, 4)(c, list);
        return 1;
    case 14:
        c = list->first;
        if (c)
            METHOD(SetNumber, c, 0)(c, 1);
        list->first = 0;
        return 1;
    }
    return 0;
}

// 08019444
void next_command(void *unused, Command *c, CommandsA *list) {
    (void)unused;
    list->first = c->next;
    c->next = 0;
    if (c)
        METHOD(SetNumber, c, 0)(c, 1);
    commands_message(list, 13);
}

// 08019474
void command_show_scenery(const NumberCommand *k, const CommandsA *list) {
    ((Scenery *)list->owner)->shown = k->value;
}

// 0801947C
void start_scenery_move(SceneryMove *k, const CommandsA *list) {
    const Rect *box = &((const Scenery *)list->owner)->box;
    k->size = (Point){box->right - box->left, box->bottom - box->top};
    k->place = (Point){box->left * 256, box->top * 256};
    plan_path((const Point *)box, &k->to, &k->left, &k->velocity, k->speed);
}

// 080194C6
void tick_scenery_move(SceneryMove *k, const CommandsA *list) {
    k->place.x += k->velocity.x;
    k->place.y += k->velocity.y;
    if (--k->left == 0) {
        k->done = 1;
        k->place = (Point){k->to.x * 256, k->to.y * 256};
    }
    Scenery *o = list->owner;
    o->box.left = k->place.x >> 8;
    o->box.top = k->place.y >> 8;
    o->box.right = o->box.left + k->size.x;
    o->box.bottom = o->box.top + k->size.y;
    o->depth = o->box.bottom + o->depth_offset;
}

// 0802055C
void start_glide(MoveCommand *c, Commands *list) { plan_move(c, list->owner); }

// 080205A4
void tick_move(MoveCommand *c, Commands *list) {
    Actor *a = list->owner;
    a->place.x += c->velocity.x;
    a->place.y += c->velocity.y;
    if (--c->steps)
        return;
    a->place = (Point){c->target.x << 8, c->target.y << 8};
    c->done = 1;
    METHOD(void (*)(MoveCommand *, Commands *), c, 20)(c, list);
}

// 080205E0
void finish_glide(MoveCommand *c, Commands *list) {
    (void)c;
    TAKE_CELLS(list->owner);
}

// 080205F0
void finish_walk(MoveCommand *c, Commands *list) {
    (void)c;
    Actor *a = list->owner;
    TAKE_CELLS(a);
    CHANGE_STATE(a, 0);
}

// 08020610
void start_walk(MoveCommand *c, Commands *list) {
    Actor *a = list->owner;
    plan_move(c, a);
    int x = c->velocity.x, y = c->velocity.y;
    if (magnitude(x) > magnitude(y))
        a->direction = x >= 0 ? 3 : 2;
    else
        a->direction = y >= 0 ? 0 : 1;
    CHANGE_STATE(a, c->state);
}

// 080206A0
void command_show_frame(const PoseCommand *c, Commands *list) {
    SHOW_STATE_FRAME(list->owner, c->state, c->frame);
}

// ---------------------------------------------------------------------------
// Command "shod up to one point" (table 0804AE5C, created in 08001100).

// 08023CB8
void start_hop(Hop *h, const Context *x) {
    Actor *a = x->actor;
    int left = a->place.x >> 8, top = a->place.y >> 8;
    h->place.x = left << 8;
    h->place.y = top << 8;
    int dx = h->target.x - left, dy = h->target.y - top;
    h->speed.x = DIVIDE(h->frames << 8, dx << 16);
    h->speed.y = DIVIDE(h->frames << 8, dy << 16);
    int across = h->speed.x < 0 ? -h->speed.x : h->speed.x,
        along = h->speed.y < 0 ? -h->speed.y : h->speed.y;
    if (across > along)
        a->direction = h->speed.x >= 0 ? 3 : 2;
    else
        a->direction = h->speed.y < 0;
    h->shadow = a->shadow;
    h->shadow_moved.x = 0;
    h->shadow_moved.y = 0;
    h->shadow_speed.x = 0;
    h->shadow_speed.y = h->frames * (HOP_GRAVITY / 2);
    h->speed.y -= h->shadow_speed.y;
    show_hop(a, 0);
    METHOD(Void1, a, 60)(a);
    a->drawn.flags = 0x24;
}

// 08023DBA
void step_hop(Hop *h, Actor *a) {
    h->shadow_speed.y -= HOP_GRAVITY;
    h->shadow_moved.x += h->shadow_speed.x;
    h->shadow_moved.y += h->shadow_speed.y;
    h->speed.y += HOP_GRAVITY;
    h->place.x += h->speed.x;
    h->place.y += h->speed.y;
    a->place = h->place;
    a->shadow.x = h->shadow.x + (h->shadow_moved.x >> 8);
    a->shadow.y = h->shadow.y + (h->shadow_moved.y >> 8);
}

// 08023E28
void tick_hop(Hop *h, const Context *x) {
    Actor *a = x->actor;
    int time = ++h->time, frames = h->frames;
    if (time < HOP_PAUSE)
        return;
    if (time == HOP_PAUSE) {
        show_hop(a, 1);
        step_hop(h, a);
    } else if (time < frames / 2 + HOP_PAUSE) {
        step_hop(h, a);
    } else if (time < frames + HOP_PAUSE) { // down, on two images if animation has four
        int frame = 2;
        if (a->animation->count == 4)
            frame += (time - frames + HOP_PAUSE) >> 3 & 1;
        show_hop(a, frame);
        step_hop(h, a);
    } else if (time == frames + HOP_PAUSE) {
        show_hop(a, 0);
        a->shadow = h->shadow;
    } else if (time >= frames + 2 * HOP_PAUSE) {
        METHOD(Void1, a, 64)(a);
        METHOD(Void2B, a, 40)(a, 0);
    }
}

// 08023EE6.
int hop_finished(const Hop *h) { return h->time >= h->frames + 2 * HOP_PAUSE; }

// 08027B4C
void launch_command_shot(ShotCommand *c, const Commands *owner, const Point *to) {
    Actor *a = owner->owner;
    Point from;
    FRONT_POINT(&from, a);
    PLAN_PATH(&from, to, &c->steps, &c->velocity, c->speed);
    SET_ANIMATION(a, 3);
    SET_STATE(a, ACTING);
    int vx = c->velocity.x, vy = c->velocity.y, direction;
    if (distance(vx) > distance(vy))
        direction = vx > 0 ? 3 : 2;
    else
        direction = vy > 0 ? 0 : 1;
    c->shot = create_scripted_shot(0, &from, &c->velocity, direction);
    ADD_ACTOR(c->shot);
}

// 08027BCC
void tick_shot_command(void) {}

// 08027BCE
int point_shot_done(ShotCommand *c) {
    if (--c->steps)
        return 0;
    end_small_aimed(c->shot);
    return 1;
}

// 08027BE6
void shoot_at_actor(ShotCommand *c, const Commands *owner) {
    Rect image;
    IMAGE_BOUNDS(&image, c->target.actor);
    Point to = centre(&image);
    launch_command_shot(c, owner, &to);
}

// 08027C20
void shoot_at_point(ShotCommand *c, const Commands *owner) {
    launch_command_shot(c, owner, &c->target.point);
}

// 08027C30
void burst_on_actor(const BurstCommand *c, const Commands *owner) {
    Rect image;
    IMAGE_BOUNDS(&image, owner->owner);
    MAKE_ROOM(1024);
    Point p = centre(&image);
    p.x += c->point.x;
    p.y += c->point.y;
    add_burst(&p);
}

// 08027C90
void burst_at_point(const BurstCommand *c) {
    MAKE_ROOM(1024);
    add_burst(&c->point);
}

// 08027CBC
AimedShot *create_scripted_shot(AimedShot *s, const Point *at, const Point *velocity,
                                int direction) {
    if (!s && !(s = ALLOCATE(sizeof *s)))
        return 0;
    INIT_SHOT(s, 256, 0);
    s->shot.methods = TABLE_AimedShot;
    s->velocity = *velocity;
    s->shot.place = (Point){at->x << 8, at->y << 8};
    s->clock = 0;
    s->frames = (const Frame *)DATA_effet_tir_energie_0 + 4 * direction;
    s->ending = 0;
    s->shot.frame = s->frames;
    s->shot.flags = 56;
    SHOT_BOUNDS(s);
    PLAY(RANDOM_BELOW(2) + 20);
    return s;
}

// 08027D3E
void end_small_aimed(AimedShot *s) {
    s->ending = 16;
    s->shot.frame = (const Frame *)DATA_spark;
}

// 08027D48
void tick_small_aimed(AimedShot *s) {
    if (s->ending) {
        if (--s->ending == 0)
            REMOVE_ACTOR(s);
        return;
    }
    s->shot.place.x += s->velocity.x;
    s->shot.place.y += s->velocity.y;
    int image = ++s->clock >> 3;
    if (image > 3)
        image = (image & 1) + 2;
    s->shot.frame = s->frames + image;
    SHOT_BOUNDS(s);
}

// 0802B8BC
int tint_distance(const Tint *a, const Tint *b) { return tint_gap(a, b); }

// 0802B8F0
TintCommand *create_tint_command(TintCommand *k, const Tint *wanted) {
    if (!k && !(k = ALLOCATE(sizeof *k)))
        return 0;
    k->next = 0;
    k->methods = TABLE_TintCommand;
    k->remap = 0;
    unsigned best = 0xFFFFFFFF;
    for (unsigned i = 0; i < TINT_COUNT; i++) {
        unsigned gap = tint_gap(wanted, &TINT_MAPS[i].tint);
        if (gap < best) {
            best = gap;
            k->remap = TINT_MAPS[i].remap;
        }
    }
    return k;
}

// 0802B960
void start_tint(const TintCommand *k, const Commands *list) {
    if (list->owner->remap != k->remap)
        REMAP_ACTOR(list->owner, k->remap);
}

// 0802B97C
void start_set_flags(const ValueCommand *k, const Commands *list) { list->owner->flags = k->value; }

// 0802CAB8
void command_place_scenery(const PlaceCommand *k, const CommandsA *list) {
    Scenery *o = list->owner;
    int dx = k->to.x - o->box.left, dy = k->to.y - o->box.top;
    o->box.right += dx;
    o->box.bottom += dy;
    o->box.left = k->to.x;
    o->box.top = k->to.y;
    o->depth = o->box.bottom + o->depth_offset;
}

// 0802CAF8
void enter_animation_state(void *state, Actor *a) {
    (void)state;
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
}

// 0802CB04
void tick_animation_state(AnimationState *s, Actor *a) {
    a->timer++;
    int image = DIVIDE(s->period, a->timer);
    if (image < s->count) {
        a->frame = image;
        return;
    }
    if (s->loops && --s->loops == 0) {
        if (s->command)
            s->command->done = 1;
        REST_ACTOR(a);
        return;
    }
    a->timer = s->first * s->period;
    a->frame = s->first;
}

// 0802CB52
void command_play_animation(AnimationCommand *k, const CommandsA *list) {
    Actor *a = list->owner;
    AnimationState *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = TABLE_AnimationState;
        s->command = k->done ? 0 : k;
        s->period = k->period;
        s->loops = k->loops;
        s->first = k->first;
        s->count = k->count;
    }
    SET_ANIMATION(a, ((const uint8_t *)DATA_state_animations)[k->number]);
    SET_ACTOR_STATE(a, s);
}

// 0802CBB4
void command_set_shadow(const ShadowCommand *k, const CommandsA *list) {
    Actor *a = list->owner;
    SET_SHADOW(a, &k->size);
    a->shadow = k->offset;
}

// ---------------------------------------------------------------------------
// Scenario command (table 0804E0FC): changes eight images by eight images the drawing of 64 × 64
// ds a decor.

// 08030AB0
void advance_piece_animation(PieceAnimation *b, PieceCommands *list) {
    Piece *piece = list->owner;
    if (++b->time & 7)
        return;
    int image = b->time >> 3;
    if (b->vanishes) {
        if (image >= 8) {
            piece->shown = 0;
            b->done = 1;
            return;
        }
    } else {
        if (image >= 5) {
            b->done = 1;
            return;
        }
        image = PIECE_ROUND_TRIP[image];
    }
    Canvas c;
    CREATE_CANVAS(&c, 64, 64);
    EXPAND(c.pixels, PIECE_IMAGES[image]);
    CANVAS_TILES(&c, TILES(piece->tile));
    DESTROY_CANVAS(&c);
}

// 0803C0C4
void begin_first_beam(BeamCommand *k, const Commands *list) {
    begin_beam(k, list, FIRST_POSE, DATA_in_begin_first_beam, 18);
}

// 0803C144
void tick_first_beam(const BeamCommand *k, const Commands *list) {
    Actor *a = list->owner;
    if (advance_beam(k, a, FIRST_POSE))
        a->frame = (a->timer >> 3 & 1) + 1;
}

// 0803C1B0
int finish_first_beam(BeamCommand *k, const Commands *list) { return finish_beam(k, list); }

// 0803C1E0
void begin_second_beam(BeamCommand *k, const Commands *list) {
    begin_beam(k, list, SECOND_POSE, DATA_in_begin_second_beam, 3);
}

// 0803C260
void tick_second_beam(const BeamCommand *k, const Commands *list) {
    Actor *a = list->owner;
    if (advance_beam(k, a, SECOND_POSE))
        a->frame = 1;
}

// 0803C2C6
int finish_second_beam(BeamCommand *k, const Commands *list) { return finish_beam(k, list); }

// 0803C2F8
void begin_third_beam(BeamCommand *k, const Commands *list) {
    begin_beam(k, list, THIRD_POSE, DATA_in_begin_third_beam, 3);
}

// 0803C378
void tick_third_beam(const BeamCommand *k, const Commands *list) {
    Actor *a = list->owner;
    if (advance_beam(k, a, THIRD_POSE))
        a->frame = 1;
}

// 0803C3DE
int finish_third_beam(BeamCommand *k, const Commands *list) { return finish_beam(k, list); }

// ---------------------------------------------------------------------------
// Command: throw the radius that changes into a treat (table 0804C7D8).

// 0803C410
void begin_candy_command(BeamCommand *k, const Commands *list) {
    Actor *a = list->owner;
    SET_ANIMATION(a, 18);
    REST_ACTOR(a);
    a->direction = k->direction;
    begin_state(a);
    k->shot = 0;
}

// 0803C436
void tick_candy_command(BeamCommand *k, const Commands *list) {
    Actor *a = list->owner;
    a->timer++;
    if (a->timer >= 32)
        return;
    a->frame = a->timer >> 3;
    if (a->timer != 16)
        return;
    Point place = pixels_from(a, &CANDY_MUZZLES[a->direction]);
    k->shot = CREATE_CANDY_BEAM(&place, a->direction, a);
    ADD_ACTOR(k->shot);
}

// 0803C4AA
int finish_candy_command(BeamCommand *k, const Commands *list) {
    if (--k->frames)
        return 0;
    CHANGE_STATE(list->owner, STATE_STAND);
    if (k->shot)
        ((uint8_t *)k->shot)[16] = 1;
    return 1;
}

// ---------------------------------------------------------------------------
// Command: launch the shot that freezes to a point (table 0804C414).

// 0803C4DC
void begin_freeze_command(FreezeCommand *k, const Commands *list) {
    Actor *a = list->owner;
    SET_ANIMATION(a, 20);
    REST_ACTOR(a);
    Rect ground;
    ACTOR_BOUNDS(&ground, a);
    Point from = centre(&ground);
    int dx = k->to.x - from.x, dy = k->to.y - from.y;
    if (2 * dx < -5 * dy)
        k->aim = 0;
    else if (12 * dx < -5 * dy)
        k->aim = 1;
    else if (2 * dx > 5 * dy)
        k->aim = 4;
    else if (12 * dx > 5 * dy)
        k->aim = 3;
    else
        k->aim = 2;
    a->timer = 0;
    a->flags = 56;
    a->frame = 2 * k->aim + 1;
    k->shot = 0;
}

// 0803C576
void tick_freeze_command(FreezeCommand *k, const Commands *list) {
    Actor *a = list->owner;
    a->timer++;
    if (k->shot && --k->left == 0) {
        REMOVE_ACTOR(k->shot);
        k->shot = 0;
    }
    if (a->timer == 8) {
        a->frame = 2 * k->aim + 2;
        Point from = pixels_from(a, &FREEZE_MUZZLES[k->aim]);
        int x = magnitude(k->to.x - from.x), y = magnitude(k->to.y - from.y);
        k->left = ((x > y ? x : y) >> 1) + 1;
        k->shot = CREATE_FREEZE_SHOT(&from, a->direction, a, &k->to);
        ADD_ACTOR(k->shot);
    } else if (a->timer == 16) {
        a->frame = 2 * k->aim + 1;
    }
}

// 0803C65C
int finish_freeze_command(const FreezeCommand *k, const Commands *list) {
    return ((const Actor *)list->owner)->timer >= 24 && !k->shot;
}

// 08011C70
Word first_response(Word manager, Word event, Word argument) {
    typedef Word (*Handler)(Word, Word, Word);
    for (unsigned group = 0; group < 2; ++group) {
        volatile Word *list = (volatile Word *)(manager + (group ? 0x40c : 4));
        for (int i = list[0]; i > 0; --i) {
            Word object = list[i];
            Word table = *(Word *)object;
            Handler handle = (Handler)(table + *(Word *)(table + 36));
            Word result = handle(object, event, argument);
            if (result)
                return result;
        }
    }
    return 0;
}

// 0803FAAC
Word next_random(void) {
    volatile Word *state = (volatile Word *)0x03004a5c;
    Word a = state[0], b = state[1];
    a = (a + 0x02cbbc71u) ^ b;
    b = ((b << 3 | b >> 29) + 0x0632d80fu) ^ a;
    state[1] = b;
    state[0] = a;
    return a - b;
}

Word random_below(Word limit) { return ((next_random() & 65535) * limit) >> 16; }

Word random_test(Word threshold) { return (next_random() & 65535) < threshold; }
