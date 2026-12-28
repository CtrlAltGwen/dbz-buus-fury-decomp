// Script commands for maps, screens, party members and equipment.
#include "../addresses.h"
#include <stdint.h>

typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int16_t x, y;
} Point16;
typedef struct {
    int32_t left, top, right, bottom;
} Rect;

// Expression stacking machine (detail in src/gameplay/saves.c).
typedef struct {
    int32_t count, values[16];  // +0, +4
    int32_t loops, counters[4]; // +68, +72: remaining loop turns open
    int32_t *context;           // +88
    int32_t locals[4];          // +92
} Program;

typedef struct {
    uintptr_t methods;
    uint8_t unknown4[12];
    uint8_t direction; // +16
    uint8_t unknown17[71];
    const void *sheet; // +88
    uint8_t unknown92[304];
    uint8_t commands[20];     // +396: order sequence, given as it is at Give_command
    int32_t x256, y256, z256; // +416: 1/256 of pixel
} Actor;

// Fiche d'un charactere (detail in src/gameplay/characters.c).
typedef struct {
    uint8_t flags; // - I'm not...
    uint8_t unknown1[7];
    int32_t countdown; // +8: duration of a fusion in images; negative, endless
    uint8_t unknown12[7];
    uint8_t dirty;                  // +19: bit 0, characteristics to be recalculated
    uint8_t form, selected;         // +20: FORMS line
    int16_t hp, max_hp, ep, max_ep; // +22
    uint8_t unknown30[6];
    int32_t experience; // +36
    uint8_t base[4];    // +40: STR, POW, END, SPD
    uint16_t points;    // +44: to be distributed
    uint8_t unknown46[14];
    int32_t equipment[4]; // +60: ITEMS lines
    uint8_t unknown76[28];
} Member;

// Part data (detail in src/gameplay/saves.c).
typedef struct {
    uint8_t active, flags; // +0; +1: GAME_...
    uint8_t unknown2[0x4d2];
    int32_t countdown;             // +0x4D4: images
    int32_t elapsed;               // +0x4D8: images
    int32_t boost_time;            // +0x4DC: images
    int32_t boost[4];              // +0x4E0: STR, POW, END, SPD
    uint8_t boost_kind, pad4f1[3]; // +0x4F0: 0, feature bonus; 1, shield
    int32_t zenie;
    Member members[9]; // +0x4F8
} GameData;

typedef struct {
    uint8_t flags; // +0: FORM_...
    uint8_t unknown1[13];
    uint16_t sheet; // +14: graphic sheet number
    uint8_t unknown16[8];
} Form;

typedef struct {
    uint8_t unknown0[20], slot, unknown21[23];
} Item;

// Characteristics in the process of calculation, retouched by the program of an object (detail in
// src/gameplay/characters.c).
typedef struct {
    uint8_t critical, cost_rate, guard_cost, pad3;
    uint16_t experience_rate, unknown6, reflected, unknown10, guard_share, rest_rate,
        regeneration;                    // +4
    int32_t strength, power;             // +20
    int32_t endurance, energy_endurance; // +28: against blows, against energy
    int32_t speed;                       // +36
} Bonus;

typedef struct {
    int32_t count;
    void *items[];
} List;

typedef struct {
    List list;
    uint8_t unknown4[200];
    int32_t running; // +204: an area is running
} ZoneList;

typedef struct {
    uint32_t unknown0;
    int32_t count;
} Manager;
typedef struct {
    uint8_t unknown0[12];
    int32_t enabled;
} MapState; // +12: copy of byte 8 of the form, meaning unknown
typedef struct {
    uint8_t unknown0[144];
    const void *flight;
} Display;
typedef struct {
    uintptr_t methods;
    uint8_t index;
} Layer;
typedef struct {
    uint16_t unknown0, held, pressed;
} Input;

// Scenes and camera movements created here.
typedef struct {
    uintptr_t methods;
    int32_t value;
} SmallScene;

typedef struct {
    uintptr_t methods;
    int32_t time, duration;
} TimedScene;
typedef struct {
    uintptr_t methods;
    const Actor *actor;
} FollowMotion;
typedef struct {
    uintptr_t methods;
    const Actor *actor;
    int32_t height;
} FlightFollow; // +8: last height, -1 at the start

typedef struct {
    uintptr_t methods;
    void *next;
    int32_t time, item, frozen; // +12: line of objects, or the opposite of an ITEMS line
} ReceiveCommand;

typedef struct {
    uintptr_t methods;
    int32_t count;
    void *items[64];
    void *focus;           // +0x108
    int32_t choice, drawn; // +0x10C
} Screen;

typedef struct {
    Screen base;
    uint8_t unknown114[8];
} TitleMenu;

typedef struct {
    Screen base;
    uint8_t unknown114[0x1e4];
    int32_t save_point; // +0x2F8: last save_game argument
    Point position;     // +0x2FC
} SaveScreen;

typedef struct {
    uintptr_t methods;
    void *gauge;
} MashGame;
#define INLINE static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Protected value: written, rereaded, and rewritten as much as it differs.
#define STORE(field, value)                                                                        \
    do {                                                                                           \
        volatile __typeof__(field) *place_ = &(field);                                             \
        __typeof__(field) value_ = (value);                                                        \
        do                                                                                         \
            *place_ = value_;                                                                      \
        while (*place_ != value_);                                                                 \
    } while (0)

enum { MEMBER_PRESENT = 1, MEMBER_AVAILABLE = 2 };

enum {
    GAME_COUNTDOWN = 4,
    GAME_ELAPSED = 16,
    GAME_WAIT_CLEAR = 32, // waits for the player to be on free boxes
    GAME_MAP_KNOWN = 64,  // The screen of the map also shows the unvisited rooms (0802574C)
};

enum { FORM_USES_RESERVE = 1, FORM_USES_RESERVE2 = 2 };
#define BREAK_CHECK                                                                                \
    (*(int32_t *)RAM_break_check)           // 1: the header or the backup memory betrays a copy
#define MAP_KEPT (*(int32_t *)RAM_map_kept) // next scene puts the current map aside
#define EVENT_POINT                                                                                \
    ((const Point *)RAM_event_point) // place and momentum of the event (broken object, dead enemy)
#define EVENT_SPEED ((const Point *)RAM_event_speed)
#define CONTEXT (*(int32_t *volatile *)RAM_context)
#define GAME ((GameData *)RAM_game)
#define LAST_SLOT (*(int32_t *)RAM_last_slot)
#define MAP ((MapState *)RAM_map_state)
#define LAYERS ((Layer **)RAM_layers)
#define DISPLAY ((Display *)RAM_display)
#define PLAYER (*(Actor **)RAM_player)
#define ACTORS ((Manager *)RAM_actors)
#define EVENT_ACTOR_CHANGED (*(int32_t *)RAM_event_actor_changed)
#define ZONES ((ZoneList *)RAM_zones)
#define BONUS ((Bonus *)RAM_bonus)
#define DIALOGUES ((const int32_t *)RAM_dialogues)
#define CAMERA ((void *)RAM_camera)
#define INPUT ((const Input *)RAM_input)
#define EFFECTS ((void *)(RAM_sound + 0x5c4))
#define NO_SPEED ((const Point *)DATA_no_speed)
#define NO_SPEED2 ((const Point *)DATA_no_speed2)  // the same, double
#define SMALL_SPOT ((const void *)DATA_small_spot) // 8 × 8 and 24 × 24 pixels images
#define LARGE_SPOT ((const void *)DATA_large_spot)
#define TEXTS ((const uint16_t *const *)DATA_texts)
#define FORMS ((const Form *)DATA_forms)
#define ITEMS ((const Item *)DATA_equipment)
#define SCRIPTS ((const uintptr_t *const *)DATA_scripts)
#define ITEM_LIMIT 48 // places in the list of zones
#define ACTOR_LIMIT 128
#define MAX_LEVEL 200
#define FIND_SHEET CALL(const void *(*)(int), ROM_actor_sheet)
#define FIND_ACTOR CALL(Actor *(*)(int), ROM_find_script_actor)
#define EVALUATE_COMMAND                                                                           \
    CALL(Program *(*)(Program *, const uintptr_t *, int32_t *), ROM_evaluate_command)
#define PARTY_FLAG CALL(int (*)(const GameData *, int), ROM_party_flag)
#define PARTY_SET CALL(void (*)(GameData *, int), ROM_party_set)
#define PARTY_CLEAR CALL(void (*)(GameData *, int), ROM_party_clear)
#define AWARD_ACTIVE CALL(void (*)(GameData *, int), ROM_award_active)
#define COUNT_ITEMS CALL(int (*)(const GameData *, uint32_t), ROM_count_items)
#define ADD_ITEM CALL(void (*)(GameData *, uint32_t), ROM_add_item)
#define REMOVE_ITEM CALL(void (*)(GameData *, uint32_t), ROM_remove_item)
#define CREATE_SLOT_SCREEN CALL(void (*)(void *, int, int, int), ROM_create_slot_screen)
#define RESET_ZONES CALL(void (*)(MapState *, int), ROM_map_reset_zones)
#define MAP_REFRESH CALL(void (*)(MapState *), ROM_map_refresh)
#define ENTER_PLAY_MAP                                                                             \
    CALL(Actor *(*)(MapState *, int, int, const Point16 *, int, int), ROM_enter_play_map)
#define LOAD_SCENE_MAP                                                                             \
    CALL(void (*)(MapState *, int, int, int, const Point *, int, int), ROM_load_scene_map)
#define SPAWN_CHARACTER                                                                            \
    CALL(void (*)(MapState *, int, const Point *, const Point *), ROM_spawn_character)
#define SPAWN_ZONE CALL(void (*)(MapState *, int), ROM_spawn_zone)
#define MAP_SUSPEND CALL(void (*)(MapState *), ROM_map_suspend)
#define MAP_RESUME CALL(void (*)(MapState *), ROM_map_resume)
#define REPLACE_LAYER CALL(void (*)(Layer **, int, Layer *), ROM_replace_layer)
#define SHOW_LAYERS CALL(void (*)(Display *, int), ROM_show_map_layers)
#define FIND_FREE_PLACE                                                                            \
    CALL(void (*)(Rect *, const Display *, const Point *, const Point *), ROM_find_free_place)
#define CREATE_PICKUP CALL(void *(*)(void *, int, const Point *, const Point *), ROM_create_pickup)
#define CHANGE_SHEET CALL(void (*)(Actor *, const void *), ROM_change_sheet)
#define ACTOR_BOUNDS CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds)
#define ATTACH_FORM CALL(void (*)(Actor *), ROM_attach_form)
#define BECOME_CHARACTER CALL(void (*)(Actor *, const Member *), ROM_become_character)
#define REFRESH_FORM CALL(void (*)(void), ROM_refresh_form)
#define LARGEST_FREE_TILES CALL(int (*)(const Manager *), ROM_largest_free_tiles)
#define ADD_ACTOR(object) CALL(void (*)(Manager *, void *), ROM_append_actor)(ACTORS, object)
#define CLEAR_ACTORS CALL(void (*)(Manager *), ROM_clear_actors)
#define BROADCAST(kind, argument)                                                                  \
    CALL(int (*)(Manager *, int, const void *), ROM_broadcast_event)(ACTORS, kind, argument)
#define FIRST_RESPONSE(kind, argument)                                                             \
    CALL(int (*)(Manager *, int, const void *), ROM_first_response)(ACTORS, kind, argument)
#define SUSPEND_ACTORS CALL(void (*)(Manager *), ROM_suspend_actors)
#define RESTORE_ACTORS CALL(void (*)(Manager *), ROM_restore_actors)
#define RUN_DIALOGUE CALL(void (*)(const uintptr_t *, int32_t *), ROM_run_dialogue)
#define CLEAR_ZONES CALL(void (*)(ZoneList *), ROM_clear_zones)
#define SET_LEVEL CALL(void (*)(Member *, int), ROM_set_level)
#define MEMBER_LEVEL CALL(int (*)(const Member *), ROM_member_level)
#define LEVEL_UP CALL(void (*)(Member *, int, int), ROM_level_up)
#define FUSE_MEMBERS CALL(void (*)(Member *, const Member *, const Member *, int), ROM_fuse_members)
#define LEARN_ATTACK CALL(void (*)(Member *, int), ROM_learn_attack)
#define FORGET_ATTACK CALL(void (*)(Member *, int), ROM_forget_attack)
#define REPLACE_ATTACK CALL(void (*)(Member *, int, int), ROM_replace_attack)
#define SET_ATTACK_LEVEL CALL(void (*)(Member *, int, int), ROM_set_attack_level)
#define ATTACK_LEVEL CALL(int (*)(const Member *, int), ROM_attack_level)
#define REFRESH_MEMBER CALL(void (*)(Member *), ROM_refresh_member)
#define SET_FORM_BY_SHEET CALL(void (*)(Member *, int), ROM_set_form_by_sheet)
#define LOAD_FORM CALL(void (*)(const Form *), ROM_load_form)
#define UNLOAD_FORM CALL(void (*)(const Form *), ROM_unload_form)
#define FORM_SHEET CALL(const void *(*)(const Form *), ROM_form_sheet)
#define SPAWN_DROP CALL(void (*)(const Point *, int, const Point *), ROM_spawn_drop)
#define GIVE_COMMAND CALL(void (*)(const int32_t *, void *, void *), ROM_give_command)
#define CREATE_SIDE_BAR CALL(void *(*)(void *, Actor *, int, int), ROM_create_side_bar)
#define CAMERA_START CALL(void (*)(void *, void *), ROM_camera_start)
#define CAMERA_STOP CALL(void (*)(void *), ROM_camera_stop)
#define CREATE_WORLD_MARKER CALL(void *(*)(void *, const Point *, int), ROM_create_world_marker)
#define CREATE_SPOT CALL(void *(*)(void *, const Rect *), ROM_create_spot)
#define CREATE_FUSION_GAME CALL(void *(*)(void *, int), ROM_create_fusion_game)
#define CREATE_COMPASS CALL(void *(*)(void *), ROM_create_compass)
#define CREATE_NOTICE CALL(void *(*)(int, const Point *), ROM_show_notice)
#define CREATE_MEMBER_SCREEN CALL(void *(*)(void *, const Actor *), ROM_create_member_screen)
#define CREATE_TIME_DISPLAY CALL(void *(*)(void *, int), ROM_create_time_display)
#define CREATE_PUNCH_GAME CALL(void *(*)(void *, int), ROM_create_punch_game)
#define CREATE_BUY_SCREEN CALL(void *(*)(void *), ROM_create_buy_screen)
#define ADD_SHOP_ROW CALL(void (*)(int, int, int, int), ROM_add_shop_row)
#define CREATE_SELL_SCREEN CALL(void *(*)(void *, int), ROM_create_sell_screen)
#define CREATE_CREDITS CALL(void *(*)(void *, int), ROM_create_credits)
#define CREATE_ZONE_PICKER CALL(void *(*)(void *, int), ROM_create_zone_picker)
#define CREATE_DISC CALL(Layer *(*)(void *, int, const Point *, int, int, int), ROM_create_disc)
#define ALLOC CALL(void *(*)(unsigned), ROM_allocate_block)
#define CHANGE_SCENE CALL(void (*)(void *), ROM_change_scene)
#define RUN_SCENE CALL(int (*)(void *), ROM_run_modal_scene)
#define CLOSE_SCENES CALL(void (*)(void), ROM_close_scenes)
#define STOP_EFFECTS CALL(void (*)(void *), ROM_stop_effects)
#define SLEEP_CONSOLE CALL(void (*)(void), ROM_sleep_console)
#define CREATE_MENU_FADE_IN CALL(void *(*)(void *), ROM_create_menu_fade_in)
#define CREATE_MENU_FADE_OUT CALL(void *(*)(void *), ROM_create_menu_fade_out)
#define CREATE_STILL_SPRITE                                                                        \
    CALL(void *(*)(void *, const void *, const Point *, int), ROM_create_picture)
#define CREATE_PALETTE_FADE CALL(void *(*)(void *, int), ROM_new_palette_fade)
INLINE int32_t pop(Program *p) { return p->values[--p->count]; }
INLINE void push(Program *p, int32_t value) { p->values[p->count++] = value; }
INLINE int32_t *top(Program *p) { return &p->values[p->count - 1]; }

INLINE Point pop_point(Program *p) {
    Point at;
    at.y = pop(p);
    at.x = pop(p);
    return at;
}

INLINE uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const uintptr_t *)(table + offset);
}

// Method +40 d a actor: move to a state.
INLINE void enter_state(Actor *a, int state) { ((void (*)(Actor *, int))method(a, 40))(a, state); }

INLINE Member *active_member(void) { return &GAME->members[GAME->active]; }
INLINE const Form *active_form(void) { return &FORMS[active_member()->form]; }
INLINE void fade_out(int duration) { RUN_SCENE(CREATE_PALETTE_FADE(0, duration)); }

// Plays a scene of a given duration, the time of which starts from zero.
INLINE void run_timed(uintptr_t methods, int duration) {
    TimedScene *s = ALLOC(sizeof *s);
    if (s)
        *s = (TimedScene){methods, 0, duration};
    RUN_SCENE(s);
}

INLINE void run_wait(int frames) {
    SmallScene *s = ALLOC(sizeof *s);
    if (s)
        *s = (SmallScene){TABLE_WaitingScene, frames};
    RUN_SCENE(s);
}

// Before and after a screen: melt menus, actors set aside and then taken over.
INLINE void leave_world(void) {
    RUN_SCENE(CREATE_MENU_FADE_OUT(0));
    SUSPEND_ACTORS(ACTORS);
}

INLINE void show_world_again(void) {
    SHOW_LAYERS(DISPLAY, 1);
    RUN_SCENE(CREATE_MENU_FADE_IN(0));
}

INLINE void return_to_world(void) {
    RESTORE_ACTORS(ACTORS);
    show_world_again();
}

INLINE void keep_map(void) {
    if (MAP_KEPT) {
        MAP_SUSPEND(MAP);
        MAP_KEPT = 0;
    }
}

// The ROM itself checks the square: 4 Ko of tiles, four zones and four actors.
INLINE void throw_item(int kind) {
    if (LARGEST_FREE_TILES(ACTORS) < 4096)
        return;
    if (ITEM_LIMIT - ZONES->list.count < 4)
        return;
    if (ACTOR_LIMIT - ACTORS->count < 4)
        return;
    ADD_ACTOR(CREATE_PICKUP(0, kind, EVENT_POINT, EVENT_SPEED));
}

// Free space closest to the center of an actor, for an object of this size.
INLINE Rect free_place(Program *p) {
    Point size = pop_point(p);
    Rect bounds, place;
    ACTOR_BOUNDS(&bounds, FIND_ACTOR(pop(p)));
    Point corner = {
        ((bounds.left + bounds.right) >> 1) - size.x / 2,
        ((bounds.top + bounds.bottom) >> 1) - size.y / 2,
    };
    FIND_FREE_PLACE(&place, DISPLAY, &corner, &size);
    return place;
}

INLINE void pop_context(Program *p, int count) {
    while (count--)
        CONTEXT[count] = pop(p);
}

INLINE void run_script(Program *p, int arguments) {
    pop_context(p, arguments);
    const uintptr_t *script = SCRIPTS[pop(p)];
    RUN_DIALOGUE(script, CONTEXT);
}

INLINE void run_expression(Program *p, int arguments) {
    pop_context(p, arguments);
    const uintptr_t *script = SCRIPTS[pop(p)];
    Program local;
    EVALUATE_COMMAND(&local, script, CONTEXT);
}

// 08003096
void script_offset_layer(Program *p) {
    Point to = pop_point(p);
    Layer *layer = LAYERS[pop(p)];
    ((void (*)(Layer *, const Point *))method(layer, 12))(layer, &to);
}

// 0800207E
void script_follow(Program *p) {
    const Actor *actor = FIND_ACTOR(pop(p));
    if (DISPLAY->flight) {
        FlightFollow *f = ALLOC(sizeof *f);
        if (f)
            *f = (FlightFollow){TABLE_FlightFollow, actor, -1};
        CAMERA_START(CAMERA, f);
    } else {
        FollowMotion *f = ALLOC(sizeof *f);
        if (f)
            *f = (FollowMotion){TABLE_FollowMotion, actor};
        CAMERA_START(CAMERA, f);
    }
}

// 080020D8
void script_release_camera(void) { CAMERA_STOP(CAMERA); }

// 080020E4
void script_save_map(void) { MAP_KEPT = 1; }

// 080020EC
void script_map_cut(Program *p) {
    Point at = pop_point(p);
    int variant = pop(p);
    int room = pop(p);
    int area = pop(p);
    keep_map();
    LOAD_SCENE_MAP(MAP, area, room, variant, &at, 1, 0);
}

// 08002184
void script_map_mode1(Program *p) {
    Point at = pop_point(p);
    int variant = pop(p);
    int room = pop(p);
    int area = pop(p);
    keep_map();
    fade_out(64);
    LOAD_SCENE_MAP(MAP, area, room, variant, &at, 1, 1);
    run_timed(TABLE_FadeFromBlack, 16);
}

// 0800221C
void script_map_mode0(Program *p) {
    Point at = pop_point(p);
    int variant = pop(p);
    int room = pop(p);
    int area = pop(p);
    fade_out(64);
    keep_map();
    LOAD_SCENE_MAP(MAP, area, room, variant, &at, 0, 1);
    run_timed(TABLE_FadeFromBlack, 16);
}

// 080022B4
void script_restore_map(void) {
    fade_out(16);
    MAP_RESUME(MAP);
    run_timed(TABLE_FadeFromBlack, 16);
}

// 080022E6
void script_enter_fade(Program *p) {
    Point16 at;
    at.y = pop(p);
    at.x = pop(p);
    int variant = pop(p);
    int room = pop(p);
    int area = pop(p);
    EVENT_ACTOR_CHANGED = 1;
    if (PLAYER)
        enter_state(PLAYER, 0);
    fade_out(64);
    Actor *actor = ENTER_PLAY_MAP(MAP, area, room, &at, variant, 1);
    run_timed(TABLE_WorldFadeIn, 4);
    enter_state(actor, 0);
}

// 08002390
void script_enter_direct(Program *p) {
    Point16 at;
    at.y = pop(p);
    at.x = pop(p);
    int variant = pop(p);
    int room = pop(p);
    int area = pop(p);
    if (PLAYER)
        enter_state(PLAYER, 0);
    EVENT_ACTOR_CHANGED = 1;
    ENTER_PLAY_MAP(MAP, area, room, &at, variant, 0);
}

// 08002438
void script_fade_in(Program *p) { run_timed(TABLE_FadeFromBlack, pop(p)); }

// 08002496
void script_fade_plain_out(Program *p) { run_timed(TABLE_FadeFromWhite, pop(p)); }

// 080024BE
void script_flash_screen(Program *p) {
    int duration = pop(p);
    if (duration < 2)
        duration = 2;
    run_timed(TABLE_PlainFlash, duration);
}

// 080024EC
void script_mosaic_out(Program *p) { run_timed(TABLE_MosaicOut, pop(p)); }

// 08002514
void script_mosaic_in(Program *p) { run_timed(TABLE_MosaicIn, pop(p)); }

// 08002686
void script_wait_frames(Program *p) { run_wait(pop(p)); }

// 080026D4
void script_wait_button(void) {
    uintptr_t *s = ALLOC(sizeof *s);
    if (s)
        *s = TABLE_ButtonWait;
    RUN_SCENE(s);
}

// 08002702
void script_reset_zones(void) {
    if (ZONES->running)
        EVENT_ACTOR_CHANGED = 1;
    RESET_ZONES(MAP, 0);
}

// 08002FD8
void script_refresh_map(void) { MAP_REFRESH(MAP); }

// 08003754
void script_map_switch(Program *p) { MAP->enabled = pop(p) != 0; }

// 0800253C
void script_drop(Program *p) { SPAWN_DROP(EVENT_POINT, pop(p), EVENT_SPEED); }

// 08002556
void script_throw_item(Program *p) { throw_item(pop(p)); }

// 080025A4
void script_throw_equipment(Program *p) { throw_item(-pop(p)); }

// 080025F2
void script_drop_at(Program *p) {
    int kind = pop(p);
    Point at = pop_point(p);
    SPAWN_DROP(&at, kind, NO_SPEED);
}

// 0800262A
void script_spawn_character_at(Program *p) {
    Point at = pop_point(p);
    SPAWN_CHARACTER(MAP, pop(p), &at, NO_SPEED2);
}

// 08002668
void script_spawn_character(Program *p) { SPAWN_CHARACTER(MAP, pop(p), EVENT_POINT, EVENT_SPEED); }

// 080026EA
void script_spawn_zone(Program *p) { SPAWN_ZONE(MAP, pop(p)); }

// 080028B0
void script_indicator(Program *p) { ADD_ACTOR(CREATE_SIDE_BAR(0, FIND_ACTOR(pop(p)), 0, 100)); }

// 080028DA
void script_indicator_args(Program *p) {
    int to = pop(p);
    int from = pop(p);
    ADD_ACTOR(CREATE_SIDE_BAR(0, FIND_ACTOR(pop(p)), from, to));
}

// 08002918
void script_remove_indicator(void) { FIRST_RESPONSE(19, 0); }

// 08002DE0
void script_spawn_small(Program *p) {
    Point at = pop_point(p);
    ADD_ACTOR(CREATE_STILL_SPRITE(0, SMALL_SPOT, &at, 0));
}

// 08002E1C
void script_spawn_large(Program *p) {
    Point at = pop_point(p);
    ADD_ACTOR(CREATE_STILL_SPRITE(0, LARGE_SPOT, &at, 0));
}

// 08002E58
void script_spawn_rect(Program *p) {
    Rect area;
    area.bottom = pop(p);
    area.right = pop(p);
    area.top = pop(p);
    area.left = pop(p);
    ADD_ACTOR(CREATE_SPOT(0, &area));
}

// 08002F72
void script_compass(void) {
    const uint8_t *header = (const uint8_t *)ROM_header;
    __asm__("" : "+r"(header)); // prevents CCG from judging the address
    uint8_t sum = 0;
    for (int i = 0; i < 160; i++)
        sum += header[i];
    if (sum != 0x33)
        BREAK_CHECK = 1;
    ADD_ACTOR(CREATE_COMPASS(0));
}

// 08002FA8
void script_compass_goal(Program *p) {
    Point goal = pop_point(p);
    BROADCAST(27, &goal);
}

// 08003030
void script_notice(Program *p) {
    Point at = pop_point(p);
    ADD_ACTOR(CREATE_NOTICE(pop(p), &at));
}

// 08003070
void script_remove_notices(void) {
    BROADCAST(39, 0);
    run_wait(1);
}

// 0800347A
void script_remove_labels(void) { BROADCAST(31, 0); }

// 080038B4
void script_zone_picker(Program *p) { ADD_ACTOR(CREATE_ZONE_PICKER(0, pop(p))); }

// 080038D4
void script_zone_name(Program *p) {
    struct {
        int32_t zone, text;
    } name;
    name.text = pop(p);
    name.zone = pop(p);
    BROADCAST(35, &name);
}

// 08003986
void script_world_marker(Program *p) {
    int animated = pop(p) != 0;
    Point at;
    at.y = pop(p) - 4;
    at.x = pop(p) - 4;
    ADD_ACTOR(CREATE_WORLD_MARKER(0, &at, animated));
}

// 08003B94
void script_disc(Program *p) {
    int colour = pop(p);
    int radius = pop(p);
    Point centre = pop_point(p);
    Layer *disc = CREATE_DISC(0, 0, &centre, radius, colour, 1);
    REPLACE_LAYER(LAYERS, disc->index, disc);
}

// 08002D3E
void script_actor_x(Program *p) {
    int x = FIND_ACTOR(pop(p))->x256 >> 8;
    push(p, x);
}

// 08002D7E
void script_actor_y(Program *p) {
    int y = FIND_ACTOR(pop(p))->y256 >> 8;
    push(p, y);
}

// 08002DBC
void script_actor_direction(Program *p) {
    int direction = FIND_ACTOR(pop(p))->direction;
    push(p, direction);
}

// 08003A4E
void script_set_height(Program *p) {
    int height = pop(p);
    FIND_ACTOR(pop(p))->z256 = height << 10;
}

// 080034B8
void script_free_x(Program *p) {
    int x = free_place(p).left;
    push(p, x);
}

// 08003556
void script_free_y(Program *p) {
    int y = free_place(p).top;
    push(p, y);
}

// 08002720
void script_save(Program *p) {
    int save_point = pop(p) != 0;
    if (!PLAYER)
        return;
    Point at = {PLAYER->x256 >> 8, PLAYER->y256 >> 8};
    leave_world();
    SaveScreen *s = ALLOC(sizeof *s);
    if (s) {
        CREATE_SLOT_SCREEN(s, 7, 13, 0);
        s->base.methods = TABLE_SaveScreen;
        s->position = at;
        s->base.choice = LAST_SLOT;
        s->save_point = save_point;
    }
    int result = RUN_SCENE(s) - 1;
    push(p, result);
    return_to_world();
}

// 080027DE
void script_choose_member(void) {
    Actor *player = PLAYER;
    if (!player)
        return;
    leave_world();
    int result = RUN_SCENE(CREATE_MEMBER_SCREEN(0, player));
    RESTORE_ACTORS(ACTORS);
    if (result == 2) {
        CHANGE_SHEET(player, FORM_SHEET(active_form()));
        ATTACH_FORM(player);
        enter_state(player, 0);
    }
    show_world_again();
}

// 08002862
void script_quit(void) {
    EVENT_ACTOR_CHANGED = 1;
    CLEAR_ACTORS(ACTORS);
    CLEAR_ZONES(ZONES);
    STOP_EFFECTS(EFFECTS);
    CLOSE_SCENES();
    TitleMenu *menu = ALLOC(sizeof *menu);
    if (menu) {
        menu->base.count = 0;
        menu->base.focus = 0;
        menu->base.choice = 0;
        menu->base.drawn = 0;
        menu->base.methods = TABLE_TitleMenu;
    }
    CHANGE_SCENE(menu);
}

// 08002EB8
void script_fusion_game(Program *p) {
    int result = RUN_SCENE(CREATE_FUSION_GAME(0, pop(p))) - 1;
    push(p, result);
}

// 0800342A
void script_mash_game(void) {
    MashGame *game = ALLOC(sizeof *game);
    if (game)
        game->methods = TABLE_MashGame;
    RUN_SCENE(game);
}

// 08003450
void script_punch_game(Program *p) {
    int force = RUN_SCENE(CREATE_PUNCH_GAME(0, pop(p))) - 1;
    push(p, force);
}

// 080035F4
void script_shop_row(Program *p) {
    int stock = pop(p);
    int price = pop(p);
    int id = pop(p);
    int kind = pop(p);
    ADD_SHOP_ROW(kind, id, price, stock);
}

// 08003626
void script_buy(void) {
    leave_world();
    RUN_SCENE(CREATE_BUY_SCREEN(0));
    return_to_world();
}

// 0800365E
void script_sell(Program *p) {
    leave_world();
    RUN_SCENE(CREATE_SELL_SCREEN(0, pop(p)));
    return_to_world();
}

// 08003724
void script_credits(void) { RUN_SCENE(CREATE_CREDITS(0, 1)); }

// 08003734
void script_a_pressed(Program *p) { push(p, INPUT->pressed & 1); }

// 0800374C
void script_sleep(void) { SLEEP_CONSOLE(); }

// 08002928
void script_equipment_count(Program *p) {
    int count = COUNT_ITEMS(GAME, pop(p));
    push(p, count);
}

// 08002978
void script_give_equipment(Program *p) {
    int item = pop(p);
    ADD_ITEM(GAME, item);
    ReceiveCommand *command = ALLOC(sizeof *command);
    if (command) { // frozen is not initialized
        command->methods = TABLE_ReceiveCommand;
        command->next = 0;
        command->time = 0;
        command->item = -item;
    }
    GIVE_COMMAND(DIALOGUES, command, PLAYER ? PLAYER->commands : 0);
}

// 080029C0
void script_take_equipment(Program *p) { REMOVE_ITEM(GAME, pop(p)); }

// 080029D8
void script_equipment_worn(Program *p) {
    int item = pop(p);
    push(p, active_member()->equipment[ITEMS[item].slot] == item);
}

// 08002A44
void script_switch_player(Program *p) {
    int member = pop(p);
    UNLOAD_FORM(active_form());
    GAME->active = member;
    GAME->boost_time = 0;
    if (PLAYER)
        BECOME_CHARACTER(PLAYER, active_member());
    LOAD_FORM(active_form());
}

// 080036A4
void script_set_form(Program *p) {
    int form = pop(p);
    UNLOAD_FORM(active_form());
    active_member()->form = form;
    if (PLAYER)
        BECOME_CHARACTER(PLAYER, active_member());
    LOAD_FORM(active_form());
}

// 08002CA2
void script_change_form(Program *p) {
    int sheet = pop(p);
    int member = pop(p);
    Actor *player = 0;
    if (GAME->active == member) {
        UNLOAD_FORM(active_form());
        player = PLAYER;
    }
    SET_FORM_BY_SHEET(&GAME->members[member], sheet);
    if (player) {
        CHANGE_SHEET(player, FIND_SHEET(sheet));
        enter_state(player, 0);
        REFRESH_FORM();
        LOAD_FORM(active_form());
    }
}

// 08002C2A
void script_transformed(Program *p) {
    unsigned flags = active_form()->flags;
    push(p, (flags & (FORM_USES_RESERVE | FORM_USES_RESERVE2)) != 0);
}

// 08002C68
void script_member_sheet(Program *p) {
    int member = pop(p);
    push(p, FORMS[GAME->members[member].form].sheet);
}

// 08002B4A
void script_member_present(Program *p) {
    int member = pop(p);
    push(p, GAME->members[member].flags & MEMBER_PRESENT);
}

// 08002B7C
void script_add_member(Program *p) { GAME->members[pop(p)].flags |= MEMBER_PRESENT; }

// 08002BA2
void script_remove_member(Program *p) { GAME->members[pop(p)].flags &= ~MEMBER_PRESENT; }

// 08002BC8
void script_allow_member(Program *p) { GAME->members[pop(p)].flags |= MEMBER_AVAILABLE; }

// 08002C04
void script_forbid_member(Program *p) { GAME->members[pop(p)].flags &= ~MEMBER_AVAILABLE; }

// 08002AB6
void script_learn_attack(Program *p) {
    int attack = pop(p);
    LEARN_ATTACK(&GAME->members[pop(p)], attack);
}

// 08002AE4
void script_forget_attack(Program *p) {
    int attack = pop(p);
    FORGET_ATTACK(&GAME->members[pop(p)], attack);
}

// 08002B12
void script_replace_attack(Program *p) {
    int to = pop(p);
    int from = pop(p);
    REPLACE_ATTACK(&GAME->members[pop(p)], from, to);
}

// 08003904
void script_set_attack_level(Program *p) {
    int level = pop(p);
    int attack = pop(p);
    SET_ATTACK_LEVEL(&GAME->members[pop(p)], attack, level);
}

// 0800393C
void script_attack_level(Program *p) {
    int attack = pop(p);
    int level = ATTACK_LEVEL(&GAME->members[pop(p)], attack);
    push(p, level);
}

// 08002EE2
void script_fuse(Program *p) {
    int seconds = pop(p);
    int first = pop(p);
    int second = pop(p);
    int number = pop(p);
    Member *fused = &GAME->members[pop(p)];
    Member *a = &GAME->members[first], *b = &GAME->members[second];
    fused->countdown = seconds == -1 ? -1 : seconds * 60;
    FUSE_MEMBERS(fused, a, b, number);
    fused->flags |= MEMBER_PRESENT | MEMBER_AVAILABLE;
    a->flags &= ~MEMBER_PRESENT;
    b->flags &= ~MEMBER_PRESENT;
}

// 0800348A
void script_heal_all(void) {
    for (int i = 0; i < 9; i++) {
        Member *m = &GAME->members[i];
        m->hp = m->max_hp;
        m->ep = m->max_ep;
        if (m->dirty & 1)
            REFRESH_MEMBER(m);
    }
}

// 080033D2
void script_award(Program *p) { AWARD_ACTIVE(GAME, pop(p)); }

// 080033EA
void script_experience(Program *p) { push(p, active_member()->experience); }

// 08003774
void script_total_experience(Program *p) {
    int total = 0;
    for (int i = 0; i < 5; i++)
        total += GAME->members[i].experience;
    push(p, total);
}

// 08003B48
void script_raise_level(Program *p) {
    int level = pop(p);
    int member = pop(p);
    if (level > MAX_LEVEL)
        level = MAX_LEVEL;
    Member *m = &GAME->members[member];
    int current = MEMBER_LEVEL(m);
    if (current < level) {
        LEVEL_UP(m, current, level);
        SET_LEVEL(m, level);
    }
}

// 080039E4
void script_points(Program *p) {
    int member = pop(p);
    push(p, GAME->members[member].points);
}

// 08003A14
void script_add_points(Program *p) {
    int points = pop(p);
    Member *m = &GAME->members[pop(p)];
    STORE(m->points, m->points + points);
}

// 08003A74
void script_boost(Program *p) {
    int speed = pop(p);
    int endurance = pop(p);
    int power = pop(p);
    int strength = pop(p);
    int seconds = pop(p);
    GameData *game = GAME;
    if (seconds == 0) {
        Member *m = active_member();
        STORE(m->base[0], m->base[0] + strength);
        STORE(m->base[1], m->base[1] + power);
        STORE(m->base[2], m->base[2] + endurance);
        STORE(m->base[3], m->base[3] + speed);
    } else {
        game->boost[3] = speed;
        game->boost[2] = endurance;
        game->boost[1] = power;
        game->boost[0] = strength;
        game->boost_time = seconds * 60;
        STORE(game->boost_kind, 0);
    }
    if (PLAYER)
        ATTACH_FORM(PLAYER);
}

// 08003BFC
void script_shield(Program *p) {
    GameData *game = GAME;
    game->boost_time = pop(p) * 60;
    for (int i = 0; i < 4; i++)
        game->boost[i] = 0;
    STORE(game->boost_kind, 1);
    if (PLAYER)
        ATTACH_FORM(PLAYER);
}

// 08002FE4
void script_start_countdown(Program *p) {
    int seconds = pop(p);
    GAME->flags |= GAME_COUNTDOWN;
    GAME->countdown = seconds * 60;
}

// 0800300C
void script_stop_countdown(void) { GAME->flags &= ~GAME_COUNTDOWN; }

// 0800301A
void script_show_countdown(void) { ADD_ACTOR(CREATE_TIME_DISPLAY(0, 0)); }

// 08003366
void script_show_elapsed(void) { ADD_ACTOR(CREATE_TIME_DISPLAY(0, 1)); }

// 0800337C
void script_hide_time(void) { BROADCAST(28, 0); }

// 0800338C
void script_reset_elapsed(void) { GAME->elapsed = 0; }

// 0800339C
void script_start_elapsed(void) { GAME->flags |= GAME_ELAPSED; }

// 080033AA
void script_stop_elapsed(void) { GAME->flags &= ~GAME_ELAPSED; }

// 080033B8
void script_elapsed(Program *p) { push(p, GAME->elapsed); }

// 0800340E
void script_wait_clear(void) { GAME->flags |= GAME_WAIT_CLEAR; }

// 0800341C
void script_forget_clear(void) { GAME->flags &= ~GAME_WAIT_CLEAR; }

// 08003978
void script_reveal_map(void) { GAME->flags |= GAME_MAP_KNOWN; }

// 080032C2
void script_flag_number(Program *p) {
    int count = pop(p);
    int first = pop(p);
    int value = 0;
    for (int i = 0; i < count; i++) {
        if (PARTY_FLAG(GAME, first + i))
            value |= 1 << i;
    }
    push(p, value);
}

// 08003310
void script_set_flag_number(Program *p) {
    int value = pop(p);
    int count = pop(p);
    int first = pop(p);
    if (value < 0)
        value = 0;
    int limit = 1 << count;
    if (value >= limit)
        value = limit - 1;
    for (int i = 0; i < count; i++) {
        if (value & 1)
            PARTY_SET(GAME, first + i);
        else
            PARTY_CLEAR(GAME, first + i);
        value >>= 1;
    }
}

// 08003BEA
void script_copy_detected(Program *p) { push(p, BREAK_CHECK); }

// ---------------------------------------------------------------------------
// Calling another script from table 0879B704. The arguments replace the first variables of the
// current context, which the called shares.

// 080030DA
void script_run0(Program *p) { run_script(p, 0); }

void script_run1(Program *p) { run_script(p, 1); } // 080030F8

void script_run2(Program *p) { run_script(p, 2); } // 08003126

void script_run3(Program *p) { run_script(p, 3); } // 08003164

void script_run4(Program *p) { run_script(p, 4); } // 080031C8

// 08003226
void script_evaluate0(Program *p) { run_expression(p, 0); }

void script_evaluate1(Program *p) { run_expression(p, 1); } // 0800324A

void script_evaluate2(Program *p) { run_expression(p, 2); } // 0800327E

// 080037A6
void script_text(Program *p) { *top(p) = (int32_t)TEXTS[*top(p)]; }

// 080037C4
void script_bonus_regeneration(Program *p) { BONUS->regeneration += pop(p) * 1093 >> 8; }

// 080037E0
void script_bonus_reflected(Program *p) { BONUS->reflected += pop(p) * 164 >> 6; }

// 080037FC
void script_bonus_endurance(Program *p) {
    int n = pop(p);
    BONUS->energy_endurance += n;
    BONUS->endurance += n;
}

// 08003818
void script_bonus_power(Program *p) { BONUS->power += pop(p); }

// 0800382E
void script_bonus_speed(Program *p) { BONUS->speed += pop(p); }

// 08003844
void script_bonus_strength(Program *p) { BONUS->strength += pop(p); }

// 0800385A
void script_halve_guard_share(void) { BONUS->guard_share /= 2; }

// 0800386C
void script_halve_attack_cost(void) { BONUS->cost_rate /= 2; }

// 0800387E
void script_halve_guard_cost(void) { BONUS->guard_cost /= 2; }

// 08003890
void script_slow_rest(void) { BONUS->rest_rate = BONUS->rest_rate * 7 / 8; }

// 0800389E
void script_bonus_critical(Program *p) { BONUS->critical += pop(p); }
