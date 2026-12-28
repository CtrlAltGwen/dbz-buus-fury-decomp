// World scenes and transitions.
#include "../addresses.h"
#include <stdint.h>

typedef void (*Void1)(void *);
typedef void (*Void2)(void *, uintptr_t);
typedef int (*Int1)(void *);
typedef int (*Message)(void *, int, uintptr_t);
typedef struct {
    uint16_t pad0, held, pressed;
} Input;

// Display card (030019A4); positions in 1/1024 pixel.
typedef struct {
    int32_t x, y, pad8;
    int32_t angle; // +0C: 256 × 1024 per tower
    int32_t pad10[2];
    int32_t left, top; // +18: corner of screen, in pixels
    int32_t pad20[4];
    int32_t dx, dy; // +30: tremor shift
    int32_t pad38[22];
    int32_t perspective; // +90: not zero on the world map overflew
} Display;

// Start of an actor; see docs/tranches/00e000.md.
typedef struct {
    uintptr_t methods;
    uint8_t pad4[12];
    uint8_t direction; // +10
    uint8_t pad11[0x18f];
    int32_t x256, y256; // +1A0
    uint8_t pad1a8[0x6c];
    int32_t script_context[4]; // +214: variables lent to dialogues
    uint8_t pad224[12];
    uint16_t kept; // +230: saved with state 2; meaning unknown
} Actor;

typedef struct {
    int32_t count;
    void *items[];
} List;

// List of map areas (03002A64).
typedef struct {
    List zones;
    uint8_t pad4[0xbc];
    int32_t padc0, checks, changes; // +C4: checks made, +C8: lists loaded
} ZoneList;

// The same expectation for a few actors (table 0804DEEC).
typedef struct {
    uintptr_t methods;
    List actors; // +04
} WaitScene;

// Fonsu: intensity then not at each image.
typedef struct {
    uintptr_t methods;
    int32_t level, step;
} Fade;

typedef struct {
    uint8_t member, flags;
} Party;

// Active member file (table 0804AC88): fields reset to zero at creation, still without name.
typedef struct {
    uintptr_t methods;
    List list;
    void *items[64];
    void *grabbed;
    int32_t selected, drawn;
    int32_t unknown114, unknown118, unknown11c, unknown120, unknown124, unknown128[11], unknown154;
} StatusMenu;

// Second copy of a function that the cartridge contains twice: CCG must not collect it at the
// first.
#define TWIN __attribute__((noipa))

#define FN(type, address) ((type)((address) | 1))

// The methods are arranged in offsets relative to the beginning of their table.
static inline uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const int32_t *)(table + offset);
}

#define CALL0(object, offset) ((Int1)method(object, offset))(object)
enum { KEY_A = 1, KEY_SELECT = 4, KEY_START = 8, KEY_RIGHT = 16, KEY_LEFT = 32 };
#define INPUT ((const Input *)RAM_input)
#define DISPLAY ((Display *)RAM_display)
#define ACTORS ((void *)RAM_actors)
#define ZONES ((ZoneList *)RAM_zones)
#define CAMERA ((void *)RAM_camera)
#define SOUND RAM_sound
#define PARTY RAM_game
#define DIALOGUES (*(volatile int32_t *)RAM_dialogues)
#define SOUND_OPEN DATA_sound_open
#define ALLOCATE FN(void *(*)(uint32_t), ROM_allocate_block)
#define RUN_SCENE FN(Int1, ROM_run_modal_scene)
#define BROADCAST FN(int (*)(void *, int, uintptr_t), ROM_broadcast_event)
#define CAMERA_MESSAGE FN(int (*)(void *, int), ROM_commands_message)
#define TICK_ACTORS FN(Void1, ROM_tick_actors)
#define TICK_TIMED FN(Void1, ROM_tick_timed)
#define SHOW_ACTORS FN(Void1, ROM_show_actors)
#define DRAW_ACTORS FN(Void1, ROM_draw_actors)
#define ADD_ACTOR FN(void (*)(void *, void *), ROM_append_actor)
#define REMOVE_ACTOR FN(void (*)(void *, void *), ROM_remove_actor)
#define SUSPEND_ACTORS FN(Void1, ROM_suspend_actors)
#define RESTORE_ACTORS FN(Void1, ROM_restore_actors)
#define RESUME_ACTORS FN(Void1, ROM_resume_actors)
#define RELOAD_MAP FN(void (*)(Display *, int), ROM_show_map_layers)
#define END_FRAME FN(Void1, ROM_display_end_frame)
enum {
    MENU_FADE_OUT = TABLE_MenuFadeOut,
    MENU_FADE_IN = TABLE_MenuFadeIn,
    WORLD_FADE_OUT = TABLE_WorldFadeOut,
    WORLD_FADE_IN = TABLE_WorldFadeIn
};
#define CALL(type, address) ((type)(address))

static void play(uintptr_t sample) {
    FN(void (*)(uintptr_t, uintptr_t, int, int), ROM_play_effect)(SOUND + 0x5c4, sample, 64, 0);
}

static void destroy(void *object) {
    if (object)
        ((Void2)method(object, 0))(object, 1);
}

static int still_there(const void *actor) {
    const List *all = (const List *)((uintptr_t)ACTORS + 4);
    for (int i = 0; i < all->count; i++)
        if (all->items[i] == actor)
            return 1;
    return 0;
}

static void run_fade(uintptr_t methods, int level, int step) {
    Fade *f = ALLOCATE(sizeof *f);
    if (f) {
        f->level = level;
        f->step = step;
        f->methods = methods;
    }
    RUN_SCENE(f);
}

static const int16_t *member_hp(void) {
    return (const int16_t *)(PARTY + 0x4f8 + 0x68 * ((const Party *)PARTY)->member + 0x16);
}

// 08006BA0
int tick_waiting_scene(void *scene) {
    TICK_TIMED(ACTORS);
    if (!DIALOGUES)
        BROADCAST(ACTORS, 12, 0);
    return CALL0(scene, 0x2c);
}

// Wait for all to be finished (table 0804C0C4): message 13 at the beginning, 12 at each image, 14
// at the end.
// 08006BD0.
void open_wait_all(void *scene) {
    (void)scene;
    BROADCAST(ACTORS, 13, 0);
    CAMERA_MESSAGE(CAMERA, 13);
}

// 08006BE8.
void close_wait_all(void *scene) {
    RESUME_ACTORS(ACTORS);
    BROADCAST(ACTORS, 14, 0);
    CAMERA_MESSAGE(CAMERA, 14);
    destroy(scene);
}

// 08006C18
int tick_wait_all(void) {
    int busy = BROADCAST(ACTORS, 12, 0);
    busy |= CAMERA_MESSAGE(CAMERA, 12) - 1;
    return busy == 0;
}

// 08006C3E.
void open_wait_some(WaitScene *s) {
    for (int i = 0; i < s->actors.count; i++) {
        void *actor = s->actors.items[i];
        ((Message)method(actor, 0x24))(actor, 13, 0);
    }
    CAMERA_MESSAGE(CAMERA, 13);
}

// 08006C74
void close_wait_some(WaitScene *s) {
    for (int i = 0; i < s->actors.count; i++) {
        void *actor = s->actors.items[i];
        if (still_there(actor))
            ((Message)method(actor, 0x24))(actor, 14, 0);
    }
    CAMERA_MESSAGE(CAMERA, 14);
    destroy(s);
}

// 08006CE0.
int tick_wait_some(WaitScene *s) {
    int busy = 0;
    for (int i = 0; i < s->actors.count; i++) {
        void *actor = s->actors.items[i];
        if (still_there(actor))
            busy |= ((Message)method(actor, 0x24))(actor, 12, 0);
    }
    return ((CAMERA_MESSAGE(CAMERA, 12) - 1) | busy) == 0;
}

// 08007064.
void draw_world_actors(void) { SHOW_ACTORS(ACTORS); }

// 08006DCE
void draw_hold_from_full(void) { draw_world_actors(); }

TWIN void draw_hold_from_zero(void) { draw_world_actors(); }

// 08006E3C
int tick_world(void) {
    TICK_ACTORS(ACTORS);
    FN(void (*)(ZoneList *, Actor *), ROM_check_zones)(ZONES, *(Actor **)RAM_player);
    FN(Void1, ROM_tick_game)((void *)PARTY);
    if (!DISPLAY->perspective && INPUT->pressed & KEY_SELECT) {
        play(SOUND_OPEN);
        run_fade(MENU_FADE_OUT, 256, 16);
        SUSPEND_ACTORS(ACTORS);
        uintptr_t *screen = ALLOCATE(0x8044);
        if (screen) {
            FN(Void1, ROM_create_map_screen)(screen);
            *screen = TABLE_RegionMap;
        }
        RUN_SCENE(screen);
        RESTORE_ACTORS(ACTORS);
        RELOAD_MAP(DISPLAY, 1);
        run_fade(MENU_FADE_IN, 0, 16);
    } else if (INPUT->pressed & KEY_START && *member_hp()) {
        play(SOUND_OPEN);
        if (((const Party *)PARTY)->member == 8) {
            void *message = FN(void *(*)(int, const void *),
                               ROM_show_notice)(39, (const void *)DATA_in_tick_world);
            ADD_ACTOR(ACTORS, message);
            uintptr_t *scene = ALLOCATE(4);
            if (scene)
                *scene = TABLE_PlainWorldScene;
            RUN_SCENE(scene);
            RESUME_ACTORS(ACTORS);
            REMOVE_ACTOR(ACTORS, message);
        } else {
            run_fade(MENU_FADE_OUT, 256, 16);
            SUSPEND_ACTORS(ACTORS);
            StatusMenu *menu = ALLOCATE(sizeof *menu);
            if (menu) {
                menu->list.count = 0;
                menu->selected = 0;
                menu->grabbed = 0;
                menu->drawn = 0;
                menu->unknown114 = 0;
                menu->unknown118 = 0;
                menu->unknown120 = 0;
                menu->unknown124 = 0;
                menu->unknown154 = 0;
                menu->methods = TABLE_StatusFromGame;
            }
            RUN_SCENE(menu);
            RESTORE_ACTORS(ACTORS);
            RELOAD_MAP(DISPLAY, 1);
            BROADCAST(ACTORS, 26, 0);
            run_fade(MENU_FADE_IN, 0, 16);
        }
    }
    return 0;
}

// 0800700C
void show_world(void *scene) {
    void *motion = *(void **)((uintptr_t)CAMERA + 8);
    CALL0(motion, 12);
    CALL0(scene, 0x1c);
    DRAW_ACTORS(ACTORS);
    CALL0(scene, 0x20);
}

// 08007040
int finish_world_frame(void *scene) {
    CALL0(scene, 0x24);
    END_FRAME(DISPLAY);
    return CALL0(scene, 0x28);
}

// 08007074
void tint_world_palette(int red, int green, int blue, int level) {
    if (level > 256)
        level = 256;
    else if (level < 0)
        level = 0;
    const uint8_t *from = (const uint8_t *)DATA_palette_monde;
    volatile uint16_t *palette = (volatile uint16_t *)MEM_PALETTE;
    int rest = 256 - level;
    red *= level;
    green *= level;
    blue *= level;
    for (int i = 0; i < 512; i++, from += 3) {
        int r = (rest * from[0] + red) >> 11;
        int g = (rest * from[1] + green) >> 11;
        int b = (rest * from[2] + blue) >> 11;
        *palette++ = r | g << 5 | b << 10;
    }
}

// 080070CC
void world_from_black(int level) { tint_world_palette(0, 0, 0, 256 - level); }

// 080070DA
void world_to_white(int level) { tint_world_palette(255, 255, 255, level); }

// 080070E4
int world_lighten(Fade *f) {
    CALL0(f, 0x2c);
    f->level += f->step;
    tint_world_palette(0, 0, 0, 256 - f->level);
    return f->level >= 256;
}

// 08007132
int world_darken(Fade *f) {
    CALL0(f, 0x2c);
    f->level -= f->step;
    tint_world_palette(0, 0, 0, 256 - f->level);
    return f->level <= 0;
}

// 08007116
void tick_lighten_actors(void) { TICK_ACTORS(ACTORS); }

TWIN void tick_darken_actors(void) { TICK_ACTORS(ACTORS); }

int tick_dialogue_script(void **s) {
    CALL(Void1, (ROM_tick_timed | 1))(*(void *const *)DATA_in_tick_dialogue_script);
    return CALL(Int1, (ROM_run_script | 1))(s[1]);
}
