// Map loading.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Display Display;
typedef struct MapSpec MapSpec;
typedef struct ZoneList ZoneList;
typedef struct ZoneSpec ZoneSpec;

// Animated tiles. An image begins with its duration; the rest is compressed.
typedef struct {
    uint32_t delay;
    uint8_t data[];
} TileImage;

typedef struct {
    uint8_t count, tiles;
    uint16_t first;
    const TileImage *images[];
} TileImages;

// Layer: methods 0 destroy, 4 display, 8 follow the camera, 16 look for a tile under a point.
typedef struct {
    uintptr_t methods;
} Layer;

typedef struct LayerSpec {
    Layer *(*create)(int index, const struct LayerSpec *spec);
} LayerSpec;

// Set of decor on the map, 24 bytes.
typedef struct {
    uint8_t bytes[24];
} Part;

// Action zone. Method 0: Destroy.
struct ZoneSpec {
    void *(*create)(const struct ZoneSpec *spec);
};

// A map chart, described in full in src/gameplay/map_display.c.
struct MapSpec {
    uint16_t blend;                      // +0
    uint8_t alpha_a;                     // +2
    uint8_t alpha_b;                     // +3
    uint8_t layer_control[4];            // +4
    uint16_t max_x;                      // +8: camera terminals plus one
    uint16_t max_y;                      // +10: camera terminals plus one
    int32_t animation_count;             // +12
    const TileImages *const *animations; // +16
    const LayerSpec *layers[4];          // +20
    int32_t part_count;                  // +36
    const Part *parts;                   // +40
    uint8_t unknown44[8];
    const void *grids[2];           // +52: compressed collision grids
    int32_t flight;                 // +60: 1 for overflight maps
    int32_t zone_count;             // +64
    const ZoneSpec *const *zones;   // +68
    const uint32_t *tile_index;     // +72: compressed list of tiles; its size in bytes is in +4
    const void *const *tile_blocks; // +76: compressed blocks of 256 tiles
};
_Static_assert(sizeof(MapSpec) == 80, "MapSpec");

typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int16_t x, y;
} Point16;
typedef struct {
    uintptr_t condition;
    const ZoneSpec *spec;
} ConditionalZone;
struct ZoneList {
    int32_t count;
    void *items[48];
};

struct Actor {
    uintptr_t methods;
    uint8_t unknown4[12];
    uint8_t direction; // +16: 0 low, 1 high, 2 left, 3 right
    uint8_t unknown17[399];
    Point at; // +416: in 1/256 of pixel
};

typedef struct ObjectSpec {
    Actor *(*create)(const struct ObjectSpec *spec, int index);
    uintptr_t condition; // +4
} ObjectSpec;

// Card file, 56 bytes. The scripts are pointers to interpreted code; 0 = none.
typedef struct {
    uint8_t area, room, unknown2;
    uint8_t zone_count;                                                 // +3
    uint8_t object_count, breakable_count, character_count, item_count; // +4
    uint8_t has_flag, pad9[3];        // +8: copied to MapState, unknown sense
    uintptr_t title;                  // +12: number if < 65536, otherwise script that calculates it
    const ConditionalZone *zones;     // +16
    const ObjectSpec *const *objects; // +20
    const uintptr_t *const *breakables; // +24: each sheet starts with its condition
    const uintptr_t *const *characters; // +28: the same
    const uint8_t (*items)[8];          // +32
    uintptr_t music;                    // +36: as "title"; 255 = silence
    uintptr_t choose_variant;           // +40
    const MapSpec *const *specs;        // +44: variants, numbered from 1
    uintptr_t on_enter, on_leave;       // +48
} AreaEntry;

typedef struct {
    uint8_t area, room, variant;
    const AreaEntry *entry; // +4
    uint16_t title;         // +8: Last title displayed
    int32_t has_flag;       // +12
    int32_t loads;          // +16: increases at each load
} MapState;

// Map display and camera. 1/1024 pixel positions, 1/1024 pitch angles (256 steps per turn).
struct Display {
    int32_t x, y, height; // +0
    int32_t angle, pitch; // +12: heading, inclination
    int32_t unknown20;
    int32_t left, top, right, bottom; // +24: screen in pixels
    int32_t draw_x, draw_y;           // +40: offset screen
    int32_t dx, dy;                   // +48: shaking
    int32_t last_left, last_top;      // +56
    int32_t frames;                   // +64
    int32_t matrix[6];                // +68: plan
    int32_t matrix3[12];              // +92: space
    const MapSpec *map;               // +140
    int32_t flight;                   // +144
    int32_t width, map_height;        // +148
    uint16_t max_x, max_y;            // +156
    uint8_t alpha_b, alpha_a;         // +160
    uint16_t control;                 // +162: DISPCNT
    uint16_t blend, pad166;           // +164
    uint32_t *grids[3];               // +168: 256 × 256 bits, one per 8 pixels box, raised if free
    int32_t layer_control[4];         // +180
};

// - We're on the move.
typedef struct {
    uint8_t unknown0[20], form, unknown21[83];
} Member;

typedef struct {
    uint8_t active; // +0
    uint8_t flags;  // +1: bit 1 = indicator displayed
    uint8_t unknown2[1270];
    Member members[]; // +1272
} Party;

typedef struct {
    uint8_t bytes[24];
} Character;
typedef struct {
    uint8_t bytes[20];
} Track;
typedef struct {
    uint8_t unknown0[5], playing, unknown6[6];
    const Track *track;
} Music;

// Context of a script launched with a line.
typedef struct {
    int32_t unknown0, result, unknown8[15], unknown68, unknown72[8];
} Script;

// Objects placed on the camera: follow an actor on foot, or in flight.
typedef struct {
    uintptr_t methods;
    Actor *actor;
} Follow;

typedef struct {
    uintptr_t methods;
    Actor *actor;
    int32_t unknown8;
} FollowFlight;
typedef uint32_t Word;
typedef Word (*Fn1)(Word);
typedef Word (*Fn2)(Word, Word);
typedef Word (*Fn3)(Word, Word, Word);

typedef struct {
    Word current;
    int8_t index;
    const Word *list;
} Sequence;

#define PARTY ((Party *)RAM_game)
#define SAVED_MAP (*(MapState *)RAM_saved_map)
#define DISPLAY ((Display *)RAM_display)
#define ACTORS ((void *)RAM_actors)
#define ZONES ((ZoneList *)RAM_zones)
#define CAMERA ((void *)RAM_camera)
#define MUSIC ((Music *)RAM_music)
#define SESSION (*(void **)RAM_session) // connection between consoles
#define AREAS ((const AreaEntry *)DATA_areas)
#define TRACKS ((const Track *)DATA_song)
#define CHARACTERS ((const Character *)DATA_forms)

// Functions of other tranches.
#define FN(type, address) ((type)((address) | 1))

#define SCRIPT_RUN FN(void (*)(Script *, uintptr_t, int), ROM_evaluate)
#define CONDITION FN(int (*)(uintptr_t), ROM_script_condition)
#define MARK_PLACE FN(void (*)(Party *, int, int), ROM_mark_place)
#define CREATE_INDICATOR FN(Actor *(*)(void *), ROM_create_hud)
#define CREATE_TITLE FN(Actor *(*)(void *, int), ROM_create_place_title)
#define CREATE_FLIGHT_PANEL FN(Actor *(*)(void *), ROM_create_caption)
#define CREATE_ITEM FN(Actor *(*)(void *, const void *), ROM_create_map_label)
#define PLACE_BREAKABLE FN(void (*)(const void *), ROM_place_breakable)
#define CREATE_CHARACTER_AT                                                                        \
    FN(Actor *(*)(void *, const void *, const void *, const void *), ROM_create_placed_pickup)
#define CREATE_CHARACTER FN(Actor *(*)(void *, const void *), ROM_create_fixed_pickup)
#define CREATE_FLYER FN(Actor *(*)(void *, const void *, const Point16 *), ROM_create_flyer)
#define CREATE_PLAYER FN(Actor *(*)(void *, const void *, const Point16 *, int), ROM_create_player)
#define INIT_FIGHTER                                                                               \
    FN(void (*)(Actor *, const void *, const Point16 *, uintptr_t), ROM_create_companion_actor)
#define ADD_ACTOR(a) FN(void (*)(void *, Actor *), ROM_append_actor)(ACTORS, a)
#define SUSPEND_ACTORS FN(void (*)(void *), ROM_suspend_actors)
#define RESUME_ACTORS FN(void (*)(void *), ROM_restore_actors)
#define AREA_COUNT FN(int (*)(void), ROM_area_count)
#define CLEAR_ZONES FN(void (*)(ZoneList *), ROM_clear_zones)
#define PRUNE_ZONES FN(void (*)(ZoneList *), ROM_prune_zones)
#define CHARACTER_SHEET FN(const void *(*)(const Character *), ROM_form_sheet)
#define CAMERA_FOLLOW FN(void (*)(void *, void *), ROM_camera_start)
#define CAMERA_SUSPEND FN(void (*)(void *), ROM_camera_suspend)
#define CAMERA_RESUME FN(void (*)(void *), ROM_camera_resume)
#define ALLOCATE FN(void *(*)(uint32_t), ROM_allocate_block)
#define FAIL FN(void (*)(const void *, const void *, int, int), ROM_fail)
#define START_MUSIC FN(void (*)(Music *, const Track *), ROM_start_music)
#define MAP_SPEC                                                                                   \
    FN(const MapSpec *(*)(const AreaEntry *, int), ROM_map_layer_data) // specs[variant - 1]
#define DISPLAY_ADD_ZONES FN(void (*)(Display *, const MapSpec *), ROM_display_add_zones)
#define W(a) (*(Word *)(a))
#define B(a) (*(uint8_t *)(a))
#define CALL(type, address) ((type)(address))
#define ALLOC (ROM_allocate_block | 1)
void init_map_display(Display *d, const MapSpec *map, const Point *at, int clear);
void init_map_display(Display *d, const MapSpec *spec, const Point *at, int clear);
void display_save(Display *d);
void display_save(Display *d);
void display_restore(Display *d);
void display_restore(Display *d);

// The methods are arranged in offsets relative to the beginning of their table.
static inline __attribute__((always_inline)) uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const int32_t *)(table + offset);
}

// Runs a script with a line and returns its value.
static inline __attribute__((always_inline)) int run_script(uintptr_t code) {
    Script s;
    s.unknown0 = s.unknown68 = 0;
    SCRIPT_RUN(&s, code, 0);
    return s.result;
}

static void add_zone(const ZoneSpec *spec) {
    ZoneList *zones = ZONES;
    void *zone = spec->create(spec);
    int i = zones->count;
    zones->count = i + 1;
    zones->items[i] = zone;
}

static void spawn_objects(MapState *m) {
    for (int i = 0; i < m->entry->object_count; i++) {
        const ObjectSpec *o = m->entry->objects[i];
        if (CONDITION(o->condition))
            ADD_ACTOR(o->create(o, i));
    }
}

// Copy protection. A real cartridge has no memory at 0E000000, so these two patterns can only be read
// back on a copy that adds some. The first two bytes are restored in every case.
static void probe_memory(void) {
    volatile uint8_t *port = (volatile uint8_t *)0x0e000000;
    uint8_t saved0 = port[0], saved1 = port[1];
    int i;
    for (i = 0; i < 2; i++) {
        uint8_t first = 62 * i ^ 156, second = 227 * i + 37;
        port[0] = first;
        port[1] = second;
        if (port[0] != first || port[1] != second)
            break;
    }
    if (i == 2)
        *(volatile int32_t *)RAM_break_check = 1;
    port[0] = saved0;
    port[1] = saved1;
}

static void follow_actor(Actor *a) {
    Follow *f = ALLOCATE(sizeof(Follow));
    if (f) {
        f->methods = TABLE_FollowMotion;
        f->actor = a;
    }
    CAMERA_FOLLOW(CAMERA, f);
}

// Show the title if it has changed.
static void show_title(MapState *m, int title) {
    if (m->title == title)
        return;
    m->title = title;
    if (title)
        ADD_ACTOR(CREATE_TITLE(0, title));
}

// Method 36 of the link: True on the console that places its player on the left.
static int plays_left(void) { return ((int (*)(void *))method(SESSION, 36))(SESSION); }

static Actor *create_fighter(uintptr_t methods, const void *sheet, const Point16 *at,
                             uintptr_t link) {
    Actor *a = ALLOCATE(680);
    if (a) {
        INIT_FIGHTER(a, sheet, at, link);
        a->methods = methods;
    }
    return a;
}

static Word method_b(Word object, unsigned offset) {
    Word table = W(object);
    return table + W(table + offset);
}

// 080089A0
int map_variant(const AreaEntry *e, int forced) {
    if (forced)
        return forced;
    if (!e->choose_variant)
        return 1;
    return run_script(e->choose_variant);
}

// 080089D8
int map_music(const AreaEntry *e) { return e->music >> 16 ? run_script(e->music) : (int)e->music; }

// 080089FC
const AreaEntry *map_lookup(int area, int room) {
    int count = AREA_COUNT();
    for (int i = 0; i < count; i++)
        if (AREAS[i].area == area && AREAS[i].room == room)
            return &AREAS[i];
    FAIL((const void *)TEXT_unable_to_find_area, (const void *)SOURCE_area_entry, 58,
         0); // "Unable to find area"
    return 0;
}

// 08008A36
int map_title(const AreaEntry *e) { return e->title >> 16 ? run_script(e->title) : (int)e->title; }

// 08008AA0
void map_reset_zones(MapState *m, int all) {
    if (all)
        CLEAR_ZONES(ZONES);
    else
        PRUNE_ZONES(ZONES);
    DISPLAY_ADD_ZONES(DISPLAY, MAP_SPEC(m->entry, m->variant));
    for (int i = m->entry->zone_count - 1; i >= 0; i--) {
        const ConditionalZone *z = &m->entry->zones[i];
        if (CONDITION(z->condition))
            add_zone(z->spec);
    }
}

// 08008B30
void map_load(MapState *m, const AreaEntry *entry, const Point *at, int variant, int clear) {
    probe_memory();
    uintptr_t leave = m->entry ? m->entry->on_leave : 0;
    m->entry = entry;
    m->has_flag = entry->has_flag != 0;
    m->variant = map_variant(entry, variant);
    MARK_PLACE(PARTY, m->area, m->room);
    init_map_display(DISPLAY, MAP_SPEC(m->entry, m->variant), at, clear);
    for (int i = 0; i < m->entry->item_count; i++)
        ADD_ACTOR(CREATE_ITEM(0, m->entry->items[i]));
    for (int i = 0; i < m->entry->breakable_count; i++) {
        const uintptr_t *spec = m->entry->breakables[i];
        if (CONDITION(spec[0]))
            PLACE_BREAKABLE(spec);
    }
    for (int i = 0; i < m->entry->character_count; i++) {
        const uintptr_t *spec = m->entry->characters[i];
        if (CONDITION(spec[0]))
            ADD_ACTOR(CREATE_CHARACTER(0, spec));
    }
    map_reset_zones(m, 1);
    int song = map_music(m->entry);
    if (song == 255)
        MUSIC->playing = 0;
    else if (MUSIC->playing != 1 || MUSIC->track != &TRACKS[song])
        START_MUSIC(MUSIC, &TRACKS[song]);
    spawn_objects(m);
    if (leave)
        run_script(leave);
    if (m->entry->on_enter)
        run_script(m->entry->on_enter);
}

// 08008D14
void map_load_by_number(MapState *m, int area, int room, const Point *at, int variant, int clear) {
    m->area = area;
    m->room = room;
    map_load(m, map_lookup(m->area, m->room), at, variant, clear);
    m->loads++;
}

// 08008D44
Actor *enter_play_map(MapState *m, int area, int room, const Point16 *at, int variant, int clear) {
    Point corner = {at->x - 112, at->y - 76};
    m->area = area;
    m->room = room;
    map_load(m, map_lookup(m->area, m->room), &corner, variant, clear);
    m->loads++;
    const void *sheet = CHARACTER_SHEET(&CHARACTERS[PARTY->members[PARTY->active].form]);
    Actor *player;
    if (DISPLAY->flight) {
        player = CREATE_FLYER(0, sheet, at);
        FollowFlight *f = ALLOCATE(sizeof(FollowFlight));
        if (f) {
            f->methods = TABLE_FlightFollow;
            f->actor = player;
            f->unknown8 = -1;
        }
        CAMERA_FOLLOW(CAMERA, f);
        ADD_ACTOR(player);
    } else {
        player = CREATE_PLAYER(0, sheet, at, 1);
        follow_actor(player);
        ADD_ACTOR(player);
        if (PARTY->flags & 2)
            ADD_ACTOR(CREATE_INDICATOR(0));
    }
    int title = map_title(m->entry);
    if (DISPLAY->flight) {
        ADD_ACTOR(CREATE_FLIGHT_PANEL(0));
        m->title = title;
    } else
        show_title(m, title);
    return player;
}

// 08008E70
void enter_versus_map(MapState *m, const Point16 *at, const void *own_sheet,
                      const void *other_sheet, Actor **own, Actor **other, uintptr_t own_link,
                      uintptr_t other_link) {
    enum { LOCAL = TABLE_LocalFighter, REMOTE = TABLE_RemoteFighter };
    Point corner = {at->x - 112, at->y - 76};
    m->area = 0;
    m->room = 90;
    map_load(m, map_lookup(0, 90), &corner, 0, 1);
    m->loads++;
    Point16 place = {at->x - 50, at->y};
    Actor *left = plays_left() ? create_fighter(LOCAL, own_sheet, &place, own_link)
                               : create_fighter(REMOTE, other_sheet, &place, other_link);
    place.x = at->x + 50;
    place.y = at->y;
    Actor *right = plays_left() ? create_fighter(REMOTE, other_sheet, &place, other_link)
                                : create_fighter(LOCAL, own_sheet, &place, own_link);
    follow_actor(plays_left() ? left : right);
    ADD_ACTOR(left);
    ADD_ACTOR(right);
    if (PARTY->flags & 2)
        ADD_ACTOR(CREATE_INDICATOR(0));
    show_title(m, map_title(m->entry));
    if (plays_left()) {
        *own = left;
        *other = right;
    } else {
        *own = right;
        *other = left;
    }
}

// 08009030
void load_scene_map(MapState *m, int area, int room, int variant, const Point *at, int objects,
                    int clear) {
    uintptr_t leave = m->entry ? m->entry->on_leave : 0;
    m->loads++;
    m->area = area;
    m->room = room;
    m->entry = map_lookup(m->area, m->room);
    m->variant = map_variant(m->entry, variant);
    init_map_display(DISPLAY, MAP_SPEC(m->entry, m->variant), at, clear);
    if (leave)
        run_script(leave);
    if (m->entry->on_enter)
        run_script(m->entry->on_enter);
    if (objects)
        spawn_objects(m);
}

// 080090E6
// 0800D30E.
void spawn_character(MapState *m, int i, const void *first, const void *second) {
    if (m->entry->character_count > i)
        ADD_ACTOR(CREATE_CHARACTER_AT(0, m->entry->characters[i], first, second));
}

// 08009108
void spawn_object(MapState *m, int i) {
    const ObjectSpec *o = m->entry->objects[i];
    ADD_ACTOR(o->create(o, i));
}

// 08009124
Actor *spawn_object_at(MapState *m, int i, const Point *at, int direction) {
    const ObjectSpec *o = m->entry->objects[i];
    Actor *a = o->create(o, i);
    ((void (*)(Actor *))method(a, 60))(a);
    a->at.x = at->x << 8;
    a->at.y = at->y << 8;
    ((void (*)(Actor *))method(a, 64))(a);
    a->direction = direction;
    ADD_ACTOR(a);
    return a;
}

// 08009172
void spawn_zone(MapState *m, int i) { add_zone(m->entry->zones[i].spec); }

// 08009196
void map_suspend(const MapState *m) {
    SAVED_MAP = *m;
    CAMERA_SUSPEND(CAMERA);
    display_save(DISPLAY);
    SUSPEND_ACTORS(ACTORS);
}

// 080091B8
void map_resume(MapState *m) {
    uintptr_t leave = m->entry ? m->entry->on_leave : 0;
    *m = SAVED_MAP;
    if (leave)
        run_script(leave);
    display_restore(DISPLAY);
    RESUME_ACTORS(ACTORS);
    CAMERA_RESUME(CAMERA);
}

// 08009670
void display_add_zones(Display *d, const MapSpec *map) {
    (void)d;
    ((void (*)(ZoneList *, int, const ZoneSpec *const *))(ROM_add_zones | 1))(
        ZONES, map->zone_count, map->zones);
}

Sequence *map_sequence(Sequence *s, const Word *list) {
    if (!s)
        s = ((Sequence * (*)(Word))(ROM_allocate_block | 1))(sizeof(*s));
    if (s) {
        s->index = -1;
        s->current = 0;
        s->list = list;
    }
    return s;
}

void map_advance(Sequence *s, Word arg) {
    for (;;) {
        if (s->current) {
            if (!((Fn3)(ROM_call_via_r2 | 1))(s->current, arg, method_b(s->current, 8)))
                return;
            ((Fn2)(ROM_call_via_r1 | 1))(s->current, method_b(s->current, 4));
        }
        ++s->index;
        if (s->index >= (int)s->list[0])
            s->index = 0;
        Word item = s->list[1 + s->index];
        s->current = ((Fn3)(ROM_call_via_r2 | 1))(item, arg, W(item));
    }
}

Word map_layer_data(Word entry, int variant) { return W(W(entry + 44) + 4u * (variant - 1)); }

void map_refresh(Word map) {
    for (unsigned i = 0; i < B(W(map + 4) + 5); ++i) {
        Word item = W(W(W(map + 4) + 24) + 4 * i);
        if (((Fn1)(ROM_script_condition | 1))(W(item)))
            ((Fn1)(ROM_place_breakable | 1))(item);
    }
}

Word map_layer_call(Word layer, Word arg) {
    return ((Fn3)(ROM_call_via_r2 | 1))(layer, arg, method_b(layer, 4));
}

void map_create_layers(Word *layers, Word data) {
    for (unsigned i = 0; i < 4; ++i) {
        Word old = layers[i];
        if (old)
            ((Fn3)(ROM_call_via_r2 | 1))(old, 1, method_b(old, 0));
        Word spec = W(data + 20 + 4 * i);
        layers[i] = ((Fn3)(ROM_call_via_r2 | 1))(i, spec, W(spec));
    }
}

void map_update_layers(Word *layers, Word arg) {
    for (unsigned i = 0; i < 4; ++i)
        map_layer_call(layers[i], arg);
}

Word *init_layer_list(Word *layers) {
    if (!layers)
        layers = CALL(Word * (*)(int), ALLOC)(16);
    if (layers)
        for (int i = 0; i < 4; ++i)
            layers[i] = 0;
    return layers;
}
