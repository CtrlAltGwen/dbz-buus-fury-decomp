// Functions offered to scripts: actors, variables, objects, camera.
#include "../addresses.h"
#include <stdint.h>

typedef struct Command Command;

typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int16_t x, y;
} Point16;
typedef struct {
    int32_t left, top, right, bottom;
} Rect;

// Expression stack machine (108 bytes, see src/gameplay/saves.c).
typedef struct {
    int32_t count, values[16];  // +0, +4
    int32_t loops, counters[4]; // +68, +72
    int32_t *context;           // +88
    int32_t locals[4];          // +92
} Program;

// Character file (104 bytes, see src/gameplay/characters.c).
typedef struct {
    uint8_t unknown0[0x13];
    uint8_t dirty; // +13: bit 0, the characteristics are to be recalculated when the PV changes
    uint8_t form, unknown15;        // +14: FORMS line
    int16_t hp, max_hp, ep, max_ep; // +16
    uint16_t reserve, reserve2;     // +1E, +20: replace EP during transformation
    uint8_t unknown22[0x46];
} Member;

// 03001068
typedef struct {
    uint8_t active, flags; // Character played
    uint8_t items[83];     // +2: number of objects of each genre
    uint8_t unknown55[0x49f];
    int32_t zenie;     // +4F4
    Member members[9]; // +4F8
} GameData;

// Form of a character (24 bytes).
typedef struct {
    uint8_t flags, unknown1;   // FORM_...
    uint16_t name, upper_name; // +2, +4: text numbers, "Goku" and "GOKU"
    uint8_t unknown6[18];
} Form;

typedef struct {
    uint8_t area, room, variant;
} MapState;

typedef struct {
    uint8_t unknown0[168];
    uint32_t *grids[3]; // +168: one bit per 8 pixels box, raised if free
} Display;

typedef struct {
    uint8_t unknown0[5], playing, unknown6[6];
    uintptr_t song;
} Music;

// Commands given to objects. Fields not filled here are not initialized by the original.
struct Command {
    uintptr_t methods;
    Command *next;
};

typedef struct {
    Command *first;
    void *owner;
} Commands; // sequence of commands of an object

typedef struct {
    uintptr_t methods;
    uint8_t unknown4[84];
    const void *sheet; // +58: chart
    uint8_t unknown5C[0x130];
    Commands commands; // +18C
} Actor;

// Object of the decor.
typedef struct {
    uintptr_t methods;
    int32_t depth; // +4: drawing order
    uint8_t unknown8[4];
    Commands commands; // +C
    uint8_t unknown20[4];
    int32_t depth_offset;     // +18
    int32_t shown, unknown32; // +1C
    Rect box;                 // +24
} Scenery;

typedef struct {
    Command base;
    int32_t value;
} NumberCommand;
typedef struct {
    Command base;
    uint8_t value;
} ByteCommand;
typedef struct {
    Command base;
    Actor *actor;
} ActorCommand;
typedef struct {
    Command base;
    Point point;
} PointCommand;
typedef struct {
    Command base;
    int32_t frames, direction;
    void *beam;
} BeamCommand;
typedef struct {
    Command base;
    Point to;
    void *shot;
    int32_t aim, left;
} FreezeCommand;

typedef struct {
    Command base;
    Point velocity;       // +8
    int32_t steps, speed; // +10; +14: 100ths of pixel per image
    void *shot;           // +18
} ShotCommand;

typedef struct {
    ShotCommand shot;
    Actor *target;
} ActorShot; // +1C
typedef struct {
    ShotCommand shot;
    Point target;
} PointShot;

typedef struct {
    Command base;
    int32_t speed;          // +8: 100ths of pixel per image
    Point velocity, target; // +C, +14
    int32_t steps, done;    // +1C
} GlideCommand;

typedef struct {
    Command base;
    Point speed, place, target;               // +8, +10, +18
    Point shadow, shadow_moved, shadow_speed; // +20
    int32_t frames, time;                     // +38: duration of flight
} HopCommand;

typedef struct {
    Command base;
    int32_t red, green, blue; // +8
    int32_t length, left;     // +14
    int32_t fall, step;       // +1C: the shade is removed below "fall"
} FlashCommand;

typedef struct {
    Command base;
    uint8_t state;
    int32_t frame;
} FrameCommand;
typedef struct {
    Command base;
    Point size, offset;
} ShadowCommand;
typedef struct {
    Command base;
    int32_t force, time;
} ShakeCommand;
typedef struct {
    Command base;
    int32_t time, item, frozen;
} ReceiveCommand;

typedef struct {
    Command base;
    uint8_t state;              // +8
    int32_t period, loops;      // +C: game images per image; +10: 0, never ending
    int32_t done, first, count; // +14
} AnimationCommand;

typedef struct {
    Command base;
    int32_t emote;
    void *shown;
} EmoteCommand;
typedef struct {
    Command base;
    int32_t frames;
    Actor *actor;
} CameraFollowCommand;
typedef struct {
    Command base;
    Point place;
    int32_t height;
} EyeCommand;
typedef struct {
    Command base;
    int32_t time, done, vanishes;
} PieceAnimation;
typedef struct {
    Command base;
    Point to;
    int32_t speed;
    Point size, velocity, place;
    int32_t left, done;
} SceneryMove;
typedef struct {
    Command base;
    Point to, size, velocity, place;
    int32_t left, done;
} SceneryJump;

// Scene waiting for the end of the commands of some actors (table 0804DEEC).
typedef struct {
    uintptr_t methods;
    int32_t count;
    Actor *items[8];
} WaitScene;

#define INLINE static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))
enum { FORM_RESERVE = 1, FORM_RESERVE2 = 2 };
#define WAIT_SCENE (*(WaitScene **)RAM_wait_scene)
#define SHARED ((int32_t *)RAM_shared_001020) // four variables; only s
#define CONTEXT (*(int32_t **)RAM_context)    // variables of the current programme
#define REGISTERS ((int32_t *)RAM_registers)  // four other variables; only s
#define GAME ((GameData *)RAM_game)
#define MAP ((MapState *)RAM_map_state)
#define DISPLAY ((Display *)RAM_display)
#define EVENT_ACTOR (*(Actor **)RAM_event_actor)
#define PLAYER (*(Actor **)RAM_player)
#define MANAGER ((void *)RAM_actors)
#define ANSWER (*(int32_t *)RAM_answer)
#define BLOCK ((int32_t *)RAM_dialogues) // true: the given commands are not expected
#define TRANSFORMATION_LOOK (*(uint8_t *)RAM_transformation_look)
#define CAMERA_COMMANDS ((Commands *)RAM_camera)
#define EFFECTS (RAM_sound + 0x5c4)
#define MUSIC ((Music *)RAM_music)
#define SOUND(n) (DATA_sound + 12 * (n))
#define SONG(n) (DATA_song + 20 * (n))
#define TEXTS ((const int32_t *)DATA_texts)
#define FORMS ((const Form *)DATA_forms)
#define SHEETS ((const void *const *)DATA_sheets_6b6bdc) // graphs, numbered from 10
#define SINE ((const int32_t *)DATA_sine)                // 256 angles, 65536 = 1
#define ALLOC CALL(void *(*)(unsigned), ROM_allocate_block)
#define RUN_SCENE CALL(int (*)(void *), ROM_run_modal_scene)
#define DIVIDE CALL(int (*)(int, int), ROM_divide) // (Divisor, dividend)
#define FORM_SHEET CALL(const void *(*)(const Form *), ROM_form_sheet)
#define MEMBER_LEVEL CALL(int (*)(const Member *), ROM_member_level)
#define REFRESH_MEMBER CALL(void (*)(Member *), ROM_refresh_member)
#define FLAG CALL(int (*)(const GameData *, int), ROM_party_flag)
#define SET_FLAG CALL(void (*)(GameData *, int), ROM_party_set)
#define CLEAR_FLAG CALL(void (*)(GameData *, int), ROM_party_clear)
#define PLAY_EFFECT CALL(void *(*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)
#define FILL_CELLS CALL(void (*)(const Rect *, uint32_t *, int), ROM_fill_cells)
#define ADD_ACTOR CALL(void (*)(void *, void *), ROM_append_actor)
#define FIRST_RESPONSE                                                                             \
    CALL(void *(*)(void *, int, intptr_t),                                                         \
         ROM_first_response) // first object that responds to a message
#define COUNT_RESPONSES CALL(int (*)(void *, int, intptr_t), ROM_count_event)
#define GIVE_COMMAND CALL(void (*)(const int32_t *, void *, Commands *), ROM_give_command)

// (command or 0, goal, status while running, one hundredths of pixel per image)
#define CREATE_WALK CALL(void *(*)(void *, const Point *, int, int), ROM_create_walk_command)

enum { MESSAGE_SHEET = 5, MESSAGE_LABEL = 7, MESSAGE_SCENERY = 8 };

// Method of offsets relative to the beginning of their table.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(uintptr_t *)(*(uintptr_t *)(object) + (offset))))

// A protected value is reread after writing, and rewritten as long as it is not good.
#define STORE(field, value)                                                                        \
    do {                                                                                           \
        volatile __typeof__(field) *place_ = &(field);                                             \
        __typeof__(field) value_ = (value);                                                        \
        do                                                                                         \
            *place_ = value_;                                                                      \
        while (*place_ != value_);                                                                 \
    } while (0)

// Command allocated, with its table; 0 if space is missing.
#define NEW(type, name, table)                                                                     \
    type *name = ALLOC(sizeof(type));                                                              \
    if (name)                                                                                      \
        *(Command *)name = (Command){table, 0};                                                    \
    if (name)

Actor *find_script_actor(int id);

// The stack is read as a word array from the beginning of the program: the account is stored
// before each reading, as in the original.
INLINE void push(Program *p, int32_t value) {
    int n = p->count;
    p->count = n + 1;
    ((int32_t *)p)[n + 1] = value;
}

INLINE int32_t pop(Program *p) {
    int n = p->count - 1;
    p->count = n;
    return ((int32_t *)p)[n + 1];
}

INLINE int32_t *top(Program *p) { return (int32_t *)p + p->count; }

INLINE Point pop_point(Program *p) {
    Point at;
    at.y = pop(p);
    at.x = pop(p);
    return at;
}

INLINE Member *active_member(void) { return &GAME->members[GAME->active]; }

// Gives an order to an actor, camera or object of the decor; without recipient, it is destroyed.
INLINE void give_actor(void *command, int id) {
    Actor *a = find_script_actor(id);
    GIVE_COMMAND(BLOCK, command, a ? &a->commands : 0);
}

INLINE void give_camera(void *command) { GIVE_COMMAND(BLOCK, command, CAMERA_COMMANDS); }
INLINE void give_scenery(void *command, Scenery *s) {
    GIVE_COMMAND(BLOCK, command, s ? &s->commands : 0);
}
INLINE Scenery *find_scenery(int id) { return FIRST_RESPONSE(MANAGER, MESSAGE_SCENERY, id); }

INLINE Rect pop_rect(Program *p) {
    Rect r;
    r.bottom = pop(p);
    r.right = pop(p);
    r.top = pop(p);
    r.left = pop(p);
    return r;
}

INLINE void order_number(Program *p, uintptr_t table) {
    int value = pop(p);
    int id = pop(p);
    NEW(NumberCommand, k, table) k->value = value;
    give_actor(k, id);
}

INLINE void order_byte(Program *p, uintptr_t table) {
    int value = pop(p);
    int id = pop(p);
    NEW(ByteCommand, k, table) k->value = value;
    give_actor(k, id);
}

INLINE void order_point(Program *p, uintptr_t table) {
    Point at = pop_point(p);
    int id = pop(p);
    NEW(PointCommand, k, table) k->point = at;
    give_actor(k, id);
}

INLINE void order_beam(Program *p, uintptr_t table) {
    int frames = pop(p);
    int direction = pop(p);
    int id = pop(p);
    NEW(BeamCommand, k, table) {
        k->frames = frames;
        k->direction = direction;
    }
    give_actor(k, id);
}

INLINE void order_empty(Program *p, uintptr_t table) {
    int id = pop(p);
    NEW(Command, k, table) {}
    give_actor(k, id);
}

INLINE void order_walk(Program *p, int state, int speed) {
    Point to = pop_point(p);
    int id = pop(p);
    void *k = CREATE_WALK(0, &to, state, speed);
    give_actor(k, id);
}

INLINE void order_shown(Program *p, int shown) {
    Scenery *s = find_scenery(pop(p));
    NEW(NumberCommand, k, TABLE_ShowSceneryCommand) k->value = shown;
    give_scenery(k, s);
}

INLINE void order_scenery_point(Program *p, uintptr_t table) {
    Point at = pop_point(p);
    Scenery *s = find_scenery(pop(p));
    NEW(PointCommand, k, table) k->point = at;
    give_scenery(k, s);
}

INLINE void order_camera(Program *p, uintptr_t table) {
    int value = pop(p);
    NEW(NumberCommand, k, table) k->value = value;
    give_camera(k);
}

// 08000158
const void *actor_sheet(int id) {
    if (id >= 10)
        return SHEETS[id - 10];
    if (id == 0) {
        if (PLAYER)
            return PLAYER->sheet;
        return FORM_SHEET(&FORMS[active_member()->form]);
    }
    if (id < 9)
        return FORM_SHEET(&FORMS[GAME->members[id - 1].form]);
    return EVENT_ACTOR->sheet;
}

// 080001C6
Actor *find_script_actor(int id) {
    if (id < 0)
        return FIRST_RESPONSE(MANAGER, MESSAGE_LABEL, -(id + 1));
    if (id == 0) {
        if (PLAYER)
            return PLAYER;
    } else if (id == 9) {
        return EVENT_ACTOR;
    }
    return FIRST_RESPONSE(MANAGER, MESSAGE_SHEET, (intptr_t)actor_sheet(id));
}

// 08000206.
void get_register0(Program *p) { push(p, REGISTERS[0]); }

// 08000218.
void set_register0(int32_t value) { REGISTERS[0] = value; }

// 0800021E.
void get_register1(Program *p) { push(p, REGISTERS[1]); }

// 08000230.
void set_register1(int32_t value) { REGISTERS[1] = value; }

// 08000236.
void get_register2(Program *p) { push(p, REGISTERS[2]); }

// 08000248.
void set_register2(int32_t value) { REGISTERS[2] = value; }

// 0800024E.
void get_register3(Program *p) { push(p, REGISTERS[3]); }

// 08000260.
void set_register3(int32_t value) { REGISTERS[3] = value; }

// 08000266
void set_context0(int32_t value) { CONTEXT[0] = value; }

// 08000282.
void set_context1(int32_t value) { CONTEXT[1] = value; }

// 0800029E.
void set_context2(int32_t value) { CONTEXT[2] = value; }

// 080002BA.
void set_context3(int32_t value) { CONTEXT[3] = value; }

// 080002D6.
void set_shared0(int32_t value) { SHARED[0] = value; }

// 080002DC.
void get_shared0(Program *p) { push(p, SHARED[0]); }

// 080002EE.
void set_shared1(int32_t value) { SHARED[1] = value; }

// 080002F4.
void get_shared1(Program *p) { push(p, SHARED[1]); }

// 08000306.
void set_shared2(int32_t value) { SHARED[2] = value; }

// 0800030C.
void get_shared2(Program *p) { push(p, SHARED[2]); }

// 0800031E.
void set_shared3(int32_t value) { SHARED[3] = value; }

// 08000324.
void get_shared3(Program *p) { push(p, SHARED[3]); }

// 08000336.
void get_active_hp(Program *p) { push(p, active_member()->hp); }

// 0800035C.
void get_active_max_hp(Program *p) { push(p, active_member()->max_hp); }

// 08000382.
void get_active_max_ep(Program *p) { push(p, active_member()->max_ep); }

// 080003A8.
void get_zenie(Program *p) { push(p, GAME->zenie); }

// 080003E4
void get_transformation_look(Program *p) { push(p, TRANSFORMATION_LOOK); }

// 080003F6.
void set_transformation_look(int32_t value) { TRANSFORMATION_LOOK = value; }

// 080003FC
void set_active_hp(int32_t value) {
    Actor *a = PLAYER;
    Member *m;
    if (a) {
        if (value <= 0)
            METHOD(void (*)(Actor *), a, 124)(a);
        m = METHOD(Member * (*)(Actor *), a, 128)(a);
    } else {
        m = active_member();
    }
    if (value < 0)
        STORE(m->hp, 0);
    else if (m->max_hp <= value)
        m->hp = m->max_hp;
    else
        STORE(m->hp, value);
    if (m->dirty & 1)
        REFRESH_MEMBER(m);
}

// 08000478
void set_active_max_hp(int32_t value) {
    Member *m = active_member();
    STORE(m->hp, value);
    STORE(m->max_hp, value);
    if (m->dirty & 1)
        REFRESH_MEMBER(m);
}

// 080004BA
void get_active_ep(Program *p) {
    const Member *m = active_member();
    unsigned flags = FORMS[m->form].flags;
    push(p, flags & FORM_RESERVE2 ? m->reserve2 : flags & FORM_RESERVE ? m->reserve : m->ep);
}

// 0800051A
void set_active_ep(int32_t value) {
    Member *m = active_member();
    if (value < 0)
        value = 0;
    if (value > m->max_ep)
        value = m->max_ep;
    unsigned flags = FORMS[m->form].flags;
    if (flags & FORM_RESERVE2)
        STORE(m->reserve2, value);
    else if (flags & FORM_RESERVE)
        STORE(m->reserve, value);
    else
        STORE(m->ep, value);
}

// 0800058E
void set_active_max_ep(int32_t value) {
    Member *m = active_member();
    STORE(m->ep, value);
    STORE(m->max_ep, value);
}

// 080005C4.
void set_zenie(int32_t value) {
    if (value < 0)
        value = 0;
    STORE(GAME->zenie, value);
}

// 080005DC.
void get_map_area(Program *p) { push(p, MAP->area); }

// 080005F0.
void get_map_room(Program *p) { push(p, MAP->room); }

// 08000604.
void get_map_variant(Program *p) { push(p, MAP->variant); }

// 08000618.
void get_active_member(Program *p) { push(p, GAME->active); }

// 0800062C
void get_active_name(Program *p) { push(p, TEXTS[FORMS[active_member()->form].name]); }

// 08000678
void get_active_upper_name(Program *p) { push(p, TEXTS[FORMS[active_member()->form].upper_name]); }

// 080006AC
void script_member_name(Program *p) {
    int member = pop(p);
    push(p, TEXTS[FORMS[GAME->members[member].form].name]);
}

// 080006EC
void get_answer(Program *p) { push(p, ANSWER); }

// 080006FE.
void get_active_level(Program *p) { push(p, MEMBER_LEVEL(active_member())); }

// 08000750
void script_sine(Program *p) {
    unsigned angle = pop(p);
    int length = pop(p);
    push(p, SINE[angle & 255] * length >> 16);
}

// 08000782
void script_cosine(Program *p) {
    unsigned angle = pop(p);
    int length = pop(p);
    push(p, SINE[(angle + 64) & 255] * length >> 16);
}

// 080007B6
void script_flag(Program *p) { *top(p) = FLAG(GAME, *top(p)); }

// 080007CC.
void script_not_flag(Program *p) { *top(p) = 1 - FLAG(GAME, *top(p)); }

// 080007E6.
void script_set_flag(Program *p) { SET_FLAG(GAME, pop(p)); }

// 080007FE.
void script_clear_flag(Program *p) { CLEAR_FLAG(GAME, pop(p)); }

// 08000816
void script_play_sound(Program *p) { PLAY_EFFECT(EFFECTS, SOUND(pop(p)), 64, 0); }

// 08000840
void script_play_volume(Program *p) {
    int volume = pop(p);
    PLAY_EFFECT(EFFECTS, SOUND(pop(p)), volume, 0);
}

// 08000872.
void script_stop_sound(Program *p) {
    CALL(void (*)(uintptr_t, uintptr_t), ROM_stop_effect)(EFFECTS, SOUND(pop(p)));
}

// 08000898.
void script_stop_sounds(void) { CALL(void (*)(uintptr_t), ROM_stop_effects)(EFFECTS); }

// 080008A8
void script_music(Program *p) {
    uintptr_t song = SONG(pop(p));
    if (MUSIC->playing == 1 && MUSIC->song == song)
        return;
    CALL(void (*)(Music *, uintptr_t), ROM_start_music)(MUSIC, song);
}

// 080008FC.
void script_stop_music(void) { MUSIC->playing = 0; }

// 08000906.
void script_show_layer(Program *p) {
    CALL(void (*)(Display *, int), ROM_display_show_layer)(DISPLAY, pop(p));
}

// 0800091E.
void script_hide_layer(Program *p) {
    CALL(void (*)(Display *, int), ROM_display_hide_layer)(DISPLAY, pop(p));
}

// 08000936
void script_set_layer(Program *p) {
    int value = pop(p);
    CALL(void (*)(Display *, int, int), ROM_display_set_layer)(DISPLAY, pop(p), value);
}

// 08000958
void script_set_alpha(Program *p) {
    int under = pop(p);
    CALL(void (*)(Display *, int, int), ROM_display_set_alpha)(DISPLAY, pop(p), under);
}

// 0800097A
void script_blend_layer(Program *p) {
    int roles = pop(p);
    CALL(void (*)(Display *, int, int), ROM_display_blend_layer)(DISPLAY, pop(p), roles);
}

// 0800099C
void script_free_cells(Program *p) {
    Rect r = pop_rect(p);
    FILL_CELLS(&r, DISPLAY->grids[0], 1);
    FILL_CELLS(&r, DISPLAY->grids[2], 1);
}

// 080009F6
void script_block_cells(Program *p) {
    Rect r = pop_rect(p);
    FILL_CELLS(&r, DISPLAY->grids[0], 0);
    FILL_CELLS(&r, DISPLAY->grids[2], 0);
}

// 08000A50
void script_free_middle(Program *p) {
    Rect r = pop_rect(p);
    FILL_CELLS(&r, DISPLAY->grids[1], 1);
}

// 08000AA0.
void script_block_middle(Program *p) {
    Rect r = pop_rect(p);
    FILL_CELLS(&r, DISPLAY->grids[1], 0);
}

// 08000AF0.
void script_show_marker(void) { CALL(void (*)(GameData *), ROM_show_plain_marker)(GAME); }

// 08000AFC.
void script_hide_marker(void) { CALL(void (*)(GameData *), ROM_hide_marker)(GAME); }

// 08000B08
void script_item_count(Program *p) { *top(p) = GAME->items[*top(p)]; }

// 08000B1C
void script_receive_item(Program *p) {
    int item = pop(p);
    int count = GAME->items[item] + 1;
    GAME->items[item] = count < 256 ? count : 255;
    NEW(ReceiveCommand, k, TABLE_ReceiveCommand) {
        k->time = 0;
        k->item = item;
    }
    Actor *a = PLAYER;
    GIVE_COMMAND(BLOCK, k, a ? &a->commands : 0);
}

// 08000B80
void script_add_items(Program *p) {
    int more = pop(p);
    uint8_t *place = &GAME->items[pop(p)];
    int count = *place + more;
    *place = count < 256 ? count : 255;
}

// 08000BB2
void script_take_item(Program *p) { GAME->items[pop(p)]--; }

// 08000BCC
void script_take_items(Program *p) {
    int less = pop(p);
    GAME->items[pop(p)] -= less;
}

// 08000BF0
void script_spawn(Program *p) {
    Point16 at;
    at.y = pop(p);
    at.x = pop(p);
    const void *sheet = actor_sheet(pop(p));
    ADD_ACTOR(MANAGER, CALL(Actor * (*)(Actor *, const void *, const Point16 *),
                            ROM_create_idle_walker)(0, sheet, &at));
}

// 08000C36
void script_spawn_object(Program *p) {
    CALL(void (*)(MapState *, int), ROM_spawn_object)(MAP, pop(p));
}

// 08000C4E
void script_count_actors(Program *p) {
    int id = pop(p);
    push(p, id >= 0 ? COUNT_RESPONSES(MANAGER, MESSAGE_SHEET, (intptr_t)actor_sheet(id))
                    : COUNT_RESPONSES(MANAGER, MESSAGE_LABEL, -(id + 1)));
}

// 08000C9A
void script_open_block(void) { CALL(void (*)(int32_t *), ROM_open_block)(BLOCK); }

// 08000CA6
void script_wait_for(Program *p) {
    Actor *a = find_script_actor(pop(p));
    if (!WAIT_SCENE) {
        WaitScene *s = ALLOC(sizeof *s);
        if (s) {
            s->methods = TABLE_WaitForSome;
            s->count = 0;
        }
        WAIT_SCENE = s;
    }
    WAIT_SCENE->items[WAIT_SCENE->count++] = a;
}

// 08000CE8
void script_close_block(void) {
    if (WAIT_SCENE) {
        RUN_SCENE(WAIT_SCENE);
        *BLOCK = 0;
        WAIT_SCENE = 0;
    } else {
        CALL(void (*)(int32_t *), ROM_close_block)(BLOCK);
    }
}

// 08000D0A
void script_candy_beam(Program *p) { order_beam(p, TABLE_CandyCommand); }

// 08000D62
void script_enter_state_wait(Program *p) { order_byte(p, TABLE_StateWaitCommand); }

// 08000DB2
void script_enter_state(Program *p) { order_byte(p, TABLE_StateCommand); }

// 08000E1C
void script_freeze_shot(Program *p) {
    Point to = pop_point(p);
    int id = pop(p);
    NEW(FreezeCommand, k, TABLE_FreezeCommand) k->to = to;
    give_actor(k, id);
}

// 08000E74
void script_burst(Program *p) {
    int id = pop(p);
    NEW(PointCommand, k, TABLE_BurstCommand) k->point = *(const Point *)DATA_in_script_burst;
    give_actor(k, id);
}

// 08000EC0
void script_burst_offset(Program *p) { order_point(p, TABLE_BurstCommand); }

// 08000F18
void script_shoot_at_actor(Program *p) {
    int speed = pop(p);
    int target_id = pop(p);
    int id = pop(p);
    Actor *target = find_script_actor(target_id);
    NEW(ActorShot, k, TABLE_ShotAtActorCommand) {
        k->shot.speed = speed;
        k->target = target;
    }
    give_actor(k, id);
}

// 08000F78
void script_shoot_at_point(Program *p) {
    int speed = pop(p);
    Point to = pop_point(p);
    int id = pop(p);
    NEW(PointShot, k, TABLE_ShotAtPointCommand) {
        k->shot.speed = speed;
        k->target = to;
    }
    give_actor(k, id);
}

// 08000FDE
void script_motion_12(Program *p) { order_empty(p, TABLE_MotionCommand); }

// 0800101E
void script_move_state_15(Program *p) {
    int speed = pop(p);
    order_walk(p, 15, speed);
}

// 08001080
void script_hop(Program *p) {
    int frames = pop(p);
    Point to = pop_point(p);
    int id = pop(p);
    NEW(HopCommand, k, TABLE_HopCommand) {
        k->target = to;
        k->time = 0;
        k->frames = frames;
    }
    give_actor(k, id);
}

// 08001104
void script_first_beam(Program *p) { order_beam(p, TABLE_FirstBeamCommand); }

// 0800115C
void script_face_actor(Program *p) {
    int other_id = pop(p);
    int id = pop(p);
    Actor *other = find_script_actor(other_id);
    NEW(ActorCommand, k, TABLE_FaceActorCommand) k->actor = other;
    give_actor(k, id);
}

// 080011B0
void script_burst_at(Program *p) { order_point(p, TABLE_BurstAtCommand); }

// 08001208
void script_glide(Program *p) {
    int speed = pop(p);
    Point to = pop_point(p);
    int id = pop(p);
    NEW(GlideCommand, k, TABLE_GlideCommand) {
        k->speed = speed;
        k->target = to;
        k->done = 0;
    }
    give_actor(k, id);
}

// 0800126C
void script_wait(Program *p) { order_number(p, TABLE_CountdownCommand); }

// 080012B8
void script_actor_sound(Program *p) { order_number(p, TABLE_SoundCommand); }

// 08001304
void script_flash(Program *p) {
    int length = pop(p);
    int blue = pop(p);
    int green = pop(p);
    int red = pop(p);
    int id = pop(p);
    if (length < 2)
        length = 2;
    NEW(FlashCommand, k, TABLE_FlashCommand) {
        k->red = red;
        k->green = green;
        k->blue = blue;
        k->length = length;
        k->left = length;
        k->fall = length >> 1;
        k->step = DIVIDE(length >> 1, 256);
    }
    give_actor(k, id);
}

// 080013B4
void script_remove_actor(Program *p) { order_empty(p, TABLE_RemoveActorCommand); }

// 080013F4
void script_replace_by_walker(Program *p) { order_number(p, TABLE_ReplaceCommand); }

// 08001440
void script_replace_by_object(Program *p) { order_number(p, TABLE_BecomeObjectCommand); }

// 0800148C
void script_run_to(Program *p) {
    int speed = pop(p);
    order_walk(p, 2, speed);
}

// 080014EE
void script_show_frame(Program *p) {
    int frame = pop(p);
    int state = pop(p);
    int id = pop(p);
    NEW(FrameCommand, k, TABLE_FrameCommand) {
        k->state = state;
        k->frame = frame;
    }
    give_actor(k, id);
}

// 0800154A
void script_tint(Program *p) {
    struct {
        uint8_t red, green, blue, strength;
    } tint;
    tint.strength = pop(p);
    tint.blue = pop(p);
    tint.green = pop(p);
    tint.red = pop(p);
    int id = pop(p);
    void *k = CALL(void *(*)(void *, const void *), ROM_create_tint_command)(0, &tint);
    give_actor(k, id);
}

// 080015BA
void script_set_direction(Program *p) { order_byte(p, TABLE_OrientCommand); }

// 08001606
void script_set_angle(Program *p) { order_number(p, TABLE_HeadingCommand); }

// 08001670
void script_set_shadow(Program *p) {
    Point offset = pop_point(p);
    Point size = pop_point(p);
    int id = pop(p);
    NEW(ShadowCommand, k, TABLE_ShadowCommand) {
        k->size = size;
        k->offset = offset;
    }
    give_actor(k, id);
}

// 080016E6
void script_set_display_flags(Program *p) { order_byte(p, TABLE_FlagsCommand); }

// 08001732
void script_shake(Program *p) {
    int time = pop(p);
    int force = pop(p);
    int id = pop(p);
    NEW(ShakeCommand, k, TABLE_ShakeCommand) {
        k->force = force;
        k->time = time;
    }
    give_actor(k, id);
}

// 0800178A
void script_show_item(Program *p) {
    int item = pop(p);
    int id = pop(p);
    NEW(ReceiveCommand, k, TABLE_ReceiveCommand) {
        k->time = 0;
        k->item = item;
    }
    give_actor(k, id);
}

// 080017D8
void script_play_animation(Program *p) {
    int count = pop(p);
    int first = pop(p);
    int waits = pop(p) != 0;
    int loops = pop(p);
    int period = pop(p);
    int state = pop(p);
    int id = pop(p);
    NEW(AnimationCommand, k, TABLE_AnimationCommand) {
        k->state = state;
        k->loops = loops;
        k->period = period;
        k->done = 1 - waits;
        k->first = first;
        k->count = count;
    }
    give_actor(k, id);
}

// 08001884
void script_emote_wait(Program *p) {
    int emote = pop(p);
    int id = pop(p);
    NEW(EmoteCommand, k, TABLE_EmoteWaitCommand) {
        k->emote = emote;
        k->shown = 0;
    }
    give_actor(k, id);
}

// 080018D2.
void script_emote(Program *p) { order_number(p, TABLE_EmoteCommand); }

// 08001940
void script_second_beam(Program *p) { order_beam(p, TABLE_SecondBeamCommand); }

// 08001998
void script_place_actor(Program *p) { order_point(p, TABLE_PlaceCommand); }

// 080019F0
void script_third_beam(Program *p) { order_beam(p, TABLE_ThirdBeamCommand); }

// 08001A48
void script_walk_to_actor(Program *p) {
    Point offset = pop_point(p);
    int leader = pop(p);
    int id = pop(p);
    void *k = CALL(void *(*)(void *, const Actor *, const Point *),
                   ROM_create_follow)(0, find_script_actor(leader), &offset);
    give_actor(k, id);
}

// 08001AB0
void script_walk_to(Program *p) { order_walk(p, 1, 100); }

// 08001B0A
void script_walk_speed(Program *p) {
    int speed = pop(p);
    order_walk(p, 1, speed);
}

// 08001B6C
void script_animate_scenery(Program *p) {
    int vanishes = pop(p) != 0;
    Scenery *s = find_scenery(pop(p));
    NEW(PieceAnimation, k, TABLE_PieceAnimationCommand) {
        k->vanishes = vanishes;
        k->done = 0;
    }
    give_scenery(k, s);
}

// 08001BC2.
void script_hide_scenery(Program *p) { order_shown(p, 0); }

// 08001C1C.
void script_show_scenery(Program *p) { order_shown(p, 1); }

// 08001C5E
void script_scenery_burst(Program *p) { order_scenery_point(p, TABLE_BurstAtCommand); }

// 08001CB0
void script_move_scenery(Program *p) {
    int speed = pop(p);
    Point to = pop_point(p);
    Scenery *s = find_scenery(pop(p));
    NEW(SceneryMove, k, TABLE_SceneryCommand) {
        k->to = to;
        k->speed = speed;
        k->done = 0;
    }
    give_scenery(k, s);
}

// 08001D12
void script_scenery_jump(Program *p) {
    Point to = pop_point(p);
    Scenery *s = find_scenery(pop(p));
    NEW(SceneryJump, k, TABLE_SceneryJumpCommand) {
        k->to = to;
        k->done = 0;
    }
    give_scenery(k, s);
}

// 08001D66
void script_scenery_wait(Program *p) {
    int frames = pop(p);
    Scenery *s = find_scenery(pop(p));
    NEW(NumberCommand, k, TABLE_CountdownCommand) k->value = frames;
    give_scenery(k, s);
}

// 08001DAE
void script_place_scenery(Program *p) { order_scenery_point(p, TABLE_PlacePieceCommand); }

// 08001E00
void script_scenery_depth(Program *p) {
    int offset = pop(p);
    Scenery *s = find_scenery(pop(p));
    s->depth_offset = offset;
    s->depth = s->box.bottom + offset;
}

// 08001E2C
void script_camera_follow(Program *p) {
    int frames = pop(p);
    Actor *a = find_script_actor(pop(p));
    NEW(CameraFollowCommand, k, TABLE_FollowCommand) {
        k->frames = frames;
        k->actor = a;
    }
    give_camera(k);
}

// 08001E6E
void script_camera_pan(Program *p) {
    int speed = pop(p);
    Point to = pop_point(p);
    give_camera(CALL(void *(*)(void *, const Point *, int), ROM_create_pan)(0, &to, speed));
}

// 08001ED0
void script_camera_stop(Program *p) { order_camera(p, TABLE_StopCameraCommand); }

// 08001F00
void script_eye_height(Program *p) { order_camera(p, TABLE_EyeHeightCommand); }

// 08001F30
void script_eye_heading(Program *p) { order_camera(p, TABLE_EyeHeadingCommand); }

// 08001F60
void script_eye_place(Program *p) {
    Point at = pop_point(p);
    NEW(PointCommand, k, TABLE_EyePlaceCommand) k->point = at;
    give_camera(k);
}

// 08001F9C
void script_eye(Program *p) {
    int height = pop(p);
    Point at = pop_point(p);
    NEW(EyeCommand, k, TABLE_EyeCommand) {
        k->place = at;
        k->height = height;
    }
    give_camera(k);
}
