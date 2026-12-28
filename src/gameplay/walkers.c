// Non-player characters and dialogue triggers.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;

typedef struct {
    uintptr_t methods;
} Object;

// Piece of an image: a material sprite.
typedef struct {
    int8_t dx;
    uint8_t dy, width, height;
    uint32_t attributes;    // +4: attributes 0 and 1 of the OAM
    const uint32_t *pixels; // +8
} Piece;

typedef struct {
    int32_t count;
    int8_t dx, dy;         // +4: whole box, relative to position
    uint8_t width, height; // +6
    Piece pieces[];        // +8
} Frame;

typedef struct {
    uint32_t header;
    const Frame *frames[][4]; // +4: per image, then by direction
} Animation;

typedef struct {
    uint32_t words[2];
    uint8_t width, height; // +8: size displayed, to center view in perspective
    uint8_t more[2];
    int8_t shadow_dx, shadow_dy; // +12
} Sheet;

typedef struct {
    uint8_t width, height;
} Shadow;

// Behavior of the form (+556 player): +0 input, +4 output, +8 image, +12 message 26.
typedef struct {
    uintptr_t methods;
    Object *style; // +4: +4, +8 methods (stopping) and +12 (rest state)
} Form;

// Card player. 444 bytes for one item, 576 for the player, 680 with his own card.
struct Actor {
    uintptr_t methods; // +0
    int32_t depth;     // +4: sorting key
    uint8_t flags;     // +8: bits 4 and 5 = OAM priority
    uint8_t unknown9[3];
    uint16_t tile;       // +12
    uint16_t tile_bytes; // +14
    uint8_t direction;   // +16
    uint8_t frame;       // +17
    uint16_t timer;      // +18
    Object *state;       // +20
    Object *motion;      // +24
    uint8_t unknown28[52];
    const Animation *animation; // +80
    const Frame *current;       // +84
    const Sheet *sheet;         // +88
    const Shadow *shadow;       // +92
    int32_t visible;            // +96
    int32_t shadow_visible;     // +100
    int32_t scale;              // +104: 1/256
    int32_t screen_x;           // +108
    int32_t screen_y;           // +112
    uint8_t mapped[256];        // +116
    int16_t shift_x;            // +372
    int16_t shift_y;            // +374
    int32_t shadow_base_x;      // +376
    int32_t shadow_base_y;      // +380
    uint8_t unknown384[4];
    int32_t shadow_x; // +388
    int32_t shadow_y; // +392
    uint8_t unknown396[8];
    int32_t distance;      // +404: in the perspective view
    uintptr_t tag;         // +408: compared to message 7
    uint8_t width;         // +412: ground right-of-way
    uint8_t height;        // +413: ground right-of-way
    int8_t foot_x;         // +414: centre of right-of-way, relative to the position
    int8_t foot_y;         // +415: centre of right-of-way, relative to the position
    int32_t x256;          // +416
    int32_t y256;          // +420
    int32_t z;             // +424
    int32_t heading;       // +428: angle, 1/1024
    uint32_t commands[4];  // +432: sequence of commands (figurants) or forces (combatants)
    int32_t guard_ratio;   // +448: /16 and /8
    int32_t reflect_ratio; // +452: /16 and /8
    int32_t guarding;      // +456
    int32_t vulnerable;    // +460
    uint8_t unknown464[84];
    Object *hit_handler; // +548: +0 stroke, +4 death, +8 end, +12 retreat
    int32_t wound;       // +552: damage not yet removed, in 1/1024
    Form *form;          // +556
    uint16_t unknown560; // +560
    uint8_t unknown562[2];
    int32_t unknown564; // +564
    uint8_t unknown568[8];
};
_Static_assert(sizeof(Actor) == 576, "Actor");

typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int16_t x, y;
} Point16;

// Mother class of all that has tiles (table 08049680).
typedef struct {
    uintptr_t methods;
    int32_t order;             // +4: display order
    uint8_t flags, pad9[3];    // +8: bits 4 and 5, priority
    uint16_t tile, tile_bytes; // +12: 0xffff without tiles
} Drawn;

typedef struct ActorA {
    Drawn drawn;
    uint8_t direction; // +0x10
    uint8_t unknown17[0x17b];
    void *effect; // +0x18c
    uint8_t unknown190[0x10];
    int32_t x, y; // +0x1a0: position in 1/256 of pixel
    uint8_t unknown1a8[8];
} ActorA;

// Figurant to talk to: Launches a program when the player addresses him.
typedef struct {
    ActorA actor;
    void *commands; // +0x1b0: sequence of commands of the item
    uint8_t unknown1b4[8];
    uint16_t result;     // +0x1bc: where the program starts, then its result
    int32_t context[4];  // +0x1c0: program-specific variables
    const void *program; // +0x1d0: null, mute
} Talker;

typedef struct {
    uint8_t unknown0[8];
    Point16 position;    // +8
    const void *program; // +12
    int32_t sheet;       // +16
    uint8_t commands[];  // +20
} TalkerEntry;

typedef struct {
    Rect area;
    const ActorA *from;
} Greeting; // message 3
typedef void (*Void1)(void *);

// Program in progress (44 bytes, 0801246E and 080124D2) and scene that displays it.
typedef struct {
    uint32_t words[11];
} Dialogue;

typedef struct {
    uintptr_t methods;
    Dialogue *dialogue;
} DialogueScene;

typedef struct {
    uintptr_t create, unknown4;
    Point16 position;    // +8
    int32_t sheet;       // +12
    uint32_t commands[]; // +16
} WalkerEntry;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, slot)                                                                 \
    ((type)(*(uintptr_t *)(object) + *(uintptr_t *)(*(uintptr_t *)(object) + (slot))))

#define DISPLAY ((const uint8_t *)RAM_display) // free-box grids: +168 and +176
#define PLAYER (*(ActorA **)RAM_player)        // actor played
#define TALKING (*(ActorA **)RAM_event_actor)  // actor whose programme is under way
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define RELEASE(block) CALL(Void1, ROM_free_block)(block)
#define RUN_SCENE(s) CALL(int (*)(void *), ROM_run_modal_scene)(s)
#define FIND_SHEET(n) CALL(const void *(*)(int), ROM_actor_sheet)(n)
#define CREATE_WALKER                                                                              \
    CALL(void *(*)(void *, const void *, const void *, const Point16 *, int), ROM_create_walker)
#define DESTROY_ACTOR(a) CALL(void (*)(void *, int), ROM_destroy_actor)(a, 0)
#define ACTOR_BOUNDS(area, a) CALL(void (*)(Rect *, const void *), ROM_actor_bounds)(area, a)
#define FILL_CELLS(area, grid, free)                                                               \
    CALL(void (*)(const Rect *, uint32_t *, int), ROM_fill_cells)(area, grid, free)
#define BOX_MESSAGE(a, message, data)                                                              \
    CALL(int (*)(void *, int, void *), ROM_box_message)(a, message, data)
#define DETACH_CONTEXT(context) CALL(void (*)(int32_t *), ROM_detach_context)(context)
#define TALKER_TABLE TABLE_Talker
#define BEGIN_DIALOGUE                                                                             \
    CALL(void (*)(Dialogue *, const void *, uint16_t *, const Point *, int32_t *),                 \
         ROM_create_script)
#define END_DIALOGUE(d) CALL(void (*)(Dialogue *, int), ROM_destroy_script)(d, 0)
#define WALKER_SIZE 444
#define IDLE ((void *)RAM_idle_001b0c)
#define WALKER_STATES ((Object *const *)DATA_walker_states)
#define ALLOC(size) CALL(void *(*)(unsigned), ROM_allocate_block | 1)(size)
#define ANIMATED(a, n) CALL(int (*)(const Actor *, int), ROM_shows_state | 1)(a, n)
#define TICK_ACTOR(a) CALL(Void1, ROM_tick_base_actor | 1)(a)
#define START_COMMANDS(list, commands)                                                             \
    CALL(void (*)(void *, const void *), ROM_map_sequence | 1)(list, commands)
#define RUN_COMMANDS(list, a) CALL(void (*)(void *, Actor *), ROM_map_advance | 1)(list, a)

// Mark the boxes under the actor, whether free or not, in the first and third grid.
ALWAYS void mark_cells(const Rect *area, int free) {
    FILL_CELLS(area, *(uint32_t **)(DISPLAY + 168), free);
    FILL_CELLS(area, *(uint32_t **)(DISPLAY + 176), free);
}

ALWAYS int overlaps(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

// Common part of the three extras manufacturers. tag is label compared to message 7.
static inline Actor *init_walker(Actor *a, const Sheet *sheet, const void *commands,
                                 const Point16 *position, int tag) {
    if (!a) {
        a = ALLOC(WALKER_SIZE);
        if (!a)
            return 0;
    }
    CALL(Actor * (*)(Actor *, const Sheet *, void *, const Point16 *, int), ROM_create_placed | 1)
    (a, sheet, IDLE, position, tag);
    a->methods = TABLE_Walker;
    START_COMMANDS(a->commands, commands);
    return a;
}

// 080110D8
Actor *create_walker(Actor *a, const Sheet *sheet, const void *commands, const Point16 *position,
                     int tag) {
    return init_walker(a, sheet, commands, position, tag);
}

// 0801111C
Actor *create_idle_walker(Actor *a, const Sheet *sheet, const Point16 *position) {
    return init_walker(a, sheet, (const void *)DATA_in_create_idle_walker, position, -1);
}

// 08011172
int walker_in_state(const Actor *a, int n) {
    return a->state == WALKER_STATES[n] && ANIMATED(a, n);
}

// 08011192
void tick_walker(Actor *a) {
    RUN_COMMANDS(a->commands, a);
    TICK_ACTOR(a);
}

// 080111A8
Actor *spawn_walker(const WalkerEntry *e, int tag) {
    return init_walker(0, FIND_SHEET(e->sheet), e->commands, &e->position, tag);
}

// 08017C1C.
Talker *create_talker(Talker *t, const void *sheet, const void *program, const void *commands,
                      const Point16 *position, int tag) {
    if (!t) {
        t = ALLOCATE(sizeof *t);
        if (!t)
            return 0;
    }
    CREATE_WALKER(t, sheet, commands, position, tag);
    t->actor.drawn.methods = TALKER_TABLE;
    t->result = 0;
    t->program = program;
    for (int i = 0; i < 4; i++)
        t->context[i] = 0;
    Rect area;
    ACTOR_BOUNDS(&area, t);
    mark_cells(&area, 0);
    return t;
}

// 08017C90
void destroy_talker(Talker *t, int self) {
    t->actor.drawn.methods = TALKER_TABLE;
    DETACH_CONTEXT(t->context);
    if (t->commands)
        METHOD(Void1, t->commands, 4)(t->commands);
    if (t->actor.effect)
        METHOD(void (*)(void *, int), t->actor.effect, 0)(t->actor.effect, 1);
    DESTROY_ACTOR(t);
    if (self)
        RELEASE(t);
}

// 08017CE2
int talker_message(Talker *t, int message, void *data) {
    if (message != 3)
        return BOX_MESSAGE(t, message, data);
    const Greeting *g = data;
    if (!t->program)
        return 0;
    Rect area;
    ACTOR_BOUNDS(&area, t);
    if (!overlaps(&area, &g->area))
        return 0;
    t->actor.direction = g->from->direction ^ 1; // face to face
    Point offset = {g->from->x - t->actor.x, g->from->y - t->actor.y};
    METHOD(void (*)(Talker *, int), t, 40)(t, 0);
    Dialogue dialogue;
    BEGIN_DIALOGUE(&dialogue, t->program, &t->result, &offset, t->context);
    TALKING = &t->actor;
    DialogueScene *scene = ALLOCATE(sizeof *scene);
    if (scene) {
        scene->methods = TABLE_DialogueScene;
        scene->dialogue = &dialogue;
    }
    RUN_SCENE(scene);
    TALKING = 0;
    END_DIALOGUE(&dialogue);
    return 1;
}

// 08017DA2
Talker *spawn_talker(const TalkerEntry *e, int tag) {
    return create_talker(0, FIND_SHEET(e->sheet), e->program, e->commands, &e->position, tag);
}

// 08017DCA
void talker_leave_cells(const Talker *t) {
    Rect area;
    ACTOR_BOUNDS(&area, t);
    mark_cells(&area, 1);
}

// 08017DF4
void talker_take_cells(const Talker *t) {
    Rect area, player;
    ACTOR_BOUNDS(&area, t);
    if (PLAYER) {
        ACTOR_BOUNDS(&player, PLAYER);
        if (overlaps(&area, &player))
            return;
    }
    mark_cells(&area, 0);
}
