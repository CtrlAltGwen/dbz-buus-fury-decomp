// Areas of action of the map and what triggers them.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Display Display;
typedef struct Sheet Sheet;
typedef struct Source Source;
typedef struct Zone Zone;
typedef struct ZoneList ZoneList;

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

// Display card (030019A4); positions in 1/1024 pixel.
struct Display {
    int32_t x; // +0
    int32_t y; // +4
    uint8_t unknown8[4];
    int32_t angle; // +12: 256 × 1024 per tower
    uint8_t unknown16[8];
    union {
        Rect view; // +24
        struct {
            int32_t left; // +24: corner of screen, in pixels
            int32_t top;  // +28: corner of the screen, in pixels
        };
    };
    uint8_t unknown40[8];
    int32_t dx; // +48: tremor shift
    int32_t dy; // +52: tremor shift
    uint8_t unknown56[88];
    int32_t perspective; // +144: not zero on the world map overflew
};
_Static_assert(sizeof(Display) == 148, "Display");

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

struct Sheet {
    uint8_t unknown0[84];
    const Animation *animations[20]; // +84
};
_Static_assert(sizeof(Sheet) == 164, "Sheet");

// Start of an actor; see docs/tranches/00e000.md.
struct Actor {
    uintptr_t methods; // +0
    int32_t depth;     // +4
    uint8_t flags;     // +8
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
    Commands commands; // +396
    uint8_t unknown404[8];
    uint8_t box[4]; // +412: ground right-of-way
    union {
        Point place; // +416: in 1/256 of pixel
        struct {
            int32_t x256; // +416
            int32_t y256; // +420
        };
    };
    int32_t height;  // +424: flight view; heading: one turn = 256 × 1024
    int32_t heading; // +428: flight view; heading: one turn = 256 × 1024
    uint8_t unknown432[8];
    uint8_t blow_share;   // +440: share of damage sustained, 128 = whole
    uint8_t energy_share; // +441: share of damage sustained, 128 = whole
    uint8_t unknown442[14];
    int32_t guarding;   // +456
    int32_t vulnerable; // +460
    uint8_t unknown464[56];
    Point home; // +520: where the enemy was before disappearing
    uint8_t unknown528[4];
    union {
        int32_t script_context[4]; // +532: variables lent to dialogues
        int32_t variables[1];      // +532: context for its programmes
    };
    uint8_t unknown548[12];
    uint16_t kept; // +560: last arrow pressed at rest, then arrow held running
    uint8_t unknown562[2];
    uint32_t arrow_time; // +564: image of this support
    int32_t walk_speed;  // +568
    int32_t dash_speed;  // +572
};
_Static_assert(sizeof(Actor) == 576, "Actor");

typedef struct {
    int32_t count;
    void *items[];
} List;
typedef struct {
    int16_t left, top, right, bottom;
} __attribute__((aligned(4))) Rect16;

// This triggers an area: +4 trigger(zone, actor), +8 condition(zone, actor), +12 actor occupies
// it.
struct Source {
    uintptr_t methods; // +0
    uint8_t value;     // +4: key or direction
    uint8_t unknown5[3];
};
_Static_assert(sizeof(Source) == 8, "Source");

struct Zone {
    uintptr_t methods; // +0: destroy, +8 visible as target, +12 to keep
    union {
        Rect16 area;         // +4: in pixels
        uint32_t corners[2]; // +4
        struct {
            int16_t left;   // +4
            int16_t top;    // +6
            int16_t right;  // +8
            int16_t bottom; // +10
        };
    };
    Source *source; // +12
};
_Static_assert(sizeof(Zone) == 16, "Zone");

// List of map areas (03002A64).
struct ZoneList {
    union {
        int32_t count; // +0
        List zones;    // +0
    };
    union {
        Zone *zones_zone48[48]; // +4
        void *zones_void48[48]; // +4
    };
    int32_t checks;  // +196: checks made, +C8: lists loaded
    int32_t changes; // +200: checks made, +C8: lists loaded
    int32_t running; // +204: checks and exchanges, counters
    int32_t enabled; // +208: checks and exchange, counters
};
_Static_assert(sizeof(ZoneList) == 212, "ZoneList");

typedef void (*Void1)(void *);
typedef void (*Void2)(void *, uintptr_t);
typedef int (*Int1)(void *);
typedef int (*Int2)(void *, uintptr_t);
typedef struct {
    int16_t x, y;
} Point16;
typedef struct {
    uint16_t pad0, held, pressed;
} Input;

// Fonsu: intensity then not at each image.
typedef struct {
    uintptr_t methods;
    int32_t level, step;
} Fade;

typedef struct {
    uintptr_t methods;
    int32_t last; // +04: last check seen (source_on_entry)
} EntrySource;

typedef struct {
    uintptr_t create, source;
    int16_t left, top, right, bottom;
} ZoneEntry;

// Switch to another card.
typedef struct {
    ZoneEntry zone;
    uint8_t direction;      // +10: bits 4 to 7, direction of arrival + 1 (outputs)
    uint8_t map[2], option; // +11
    Point16 place;          // +14: arrival
} PassageEntry;

typedef struct {
    Zone zone;
    uint8_t direction, key;    // +10: direction, touch to hold
    const PassageEntry *entry; // +14
} Passage;

// Zone that evaluates a script expression, with four variables to it.
typedef struct {
    Zone zone;
    const uint8_t *code;  // +10
    int32_t variables[4]; // +14
} ExpressionZone;

// Machine of 08004038: pile of values, pile of loops, variables.
typedef struct {
    int32_t depth, values[16];
    int32_t loops, counters[4]; // +44
    int32_t *variables;         // +58: those of the caller, if not "own"
    int32_t own[4];             // +5C
} Machine;

// Area that initiates dialogue.
typedef struct {
    Zone zone;
    uint16_t next, pad12; // +10: where to resume the script the next time
    const void *script;   // +14
} ScriptZone;

typedef struct {
    Zone zone;
    uintptr_t text; // +10
} SignalZone;

typedef void (*SetNumber)(void *, int);

// Known energy attack: two bytes written together, only the second is reread here.
typedef struct {
    uint8_t first, level;
} AttackLevel;

typedef struct {
    uint8_t flags; // bit 0 present, bit 1 available at the backup point
    uint8_t unknown1;
    uint16_t fusion;      // +2: 4 bits per merged character, then 8 bits: character number
    int32_t fatigue;      // +4: drop at each image (rest_member)
    int32_t countdown;    // +8: -1, none
    uint8_t attack_count; // +0C
    uint8_t attacks[6];   // +0D: numbers in ATTACKS
    uint8_t dirty;        // +13: also receives bits of equipment
    uint8_t form;         // +14: FORMS line
    uint8_t selected;     // +15: selected attack
    int16_t hp, max_hp, ep, max_ep; // +16
    uint16_t reserve, reserve2;     // +1E, +20: replace EP during transformation
    uint8_t unknown22[2];
    uint32_t experience;   // +24
    uint8_t base[4];       // +28: STR, POW, END, SPD without equipment
    uint16_t points;       // +2C: to be distributed
    AttackLevel levels[6]; // +2E
    uint8_t unknown3A[2];
    int32_t equipment[4];     // +3C: ITEMS lines
    uint16_t stats[5];        // +4C: STR, POW, END, Energy NDE, SPD with equipment
    uint8_t cost_rate;        // +56: cost of attacks, /16
    uint8_t guard_cost;       // +57: cost of custody, /16
    uint16_t experience_rate; // +58: out of 256
    uint16_t unknown5A, reflected, unknown5E, guard_share; // +5A
    uint16_t rest_rate;                                    // +62: decreased fatigue per image, /64
    uint16_t regeneration;                                 // +64
    uint8_t critical, shielded; // +66; +67: not zero, not vulnerable to rest
} Member;

typedef struct {
    uint8_t count; // number of animations
    uint8_t unknown1[0x53];
    const void *animations[]; // +54
} SheetA;

// Targets on screen, 16 at most.
typedef struct {
    Rect box;
    int32_t distance;
    uint8_t chosen, pad[3];
    void *target;
} Target;

typedef struct {
    int32_t count;
    Target entries[16];
} TargetList;

// Source which limits the old source to the original setting of the area.
typedef struct {
    uintptr_t methods;
    Source *inner;
    Rect16 area;
} BoundedSource;

typedef struct {
    Zone *(*create)(const void *);
} ZoneSpec;

// Touches: masks of the material.
typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;

typedef struct {
    uintptr_t methods;
    int32_t low, high;
} HeightSource; // 08049D84

typedef struct {
    uintptr_t methods;    // 0804ABC8
    int32_t x, y, radius; // +4
    int32_t reach;        // +16: square of (ray + 384)
} RoundZone;

typedef struct {
    uintptr_t create;
    int16_t x, y, radius;
} RoundZoneRule;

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
#define STAGE ((void *)RAM_map_state) // current map and variant
#define ACTORS ((void *)RAM_actors)
#define ZONES ((ZoneList *)RAM_zones)
#define ALLOCATE FN(void *(*)(uint32_t), ROM_allocate_block)
#define FREE FN(Void1, ROM_free_block)
#define RUN_SCENE FN(Int1, ROM_run_modal_scene)
#define BROADCAST FN(int (*)(void *, int, uintptr_t), ROM_broadcast_event)
#define SUSPEND_ACTORS FN(Void1, ROM_suspend_actors)
#define RESTORE_ACTORS FN(Void1, ROM_restore_actors)
#define RELOAD_MAP FN(void (*)(Display *, int), ROM_show_map_layers)
#define REMOVE_ZONE FN(void (*)(ZoneList *, void *), ROM_remove_zone)
enum {
    MENU_FADE_OUT = TABLE_MenuFadeOut,
    MENU_FADE_IN = TABLE_MenuFadeIn,
    WORLD_FADE_OUT = TABLE_WorldFadeOut,
    WORLD_FADE_IN = TABLE_WorldFadeIn
};
#define INIT_ZONE FN(void (*)(void *, const void *), ROM_create_zone)
#define IS_STATE(a, n) ((Int2)method(a, 0x34))(a, n)
#define SET_STATE(a, n) ((Void2)method(a, 0x28))(a, n)
#define HOLD_FROM_FULL FN(void *(*)(void *, Actor *), ROM_create_hold_from_full)
#define HOLD_FROM_ZERO FN(void *(*)(void *, Actor *), ROM_create_hold_from_zero)
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, slot)                                                                 \
    ((type)(*(uintptr_t *)(object) + *(uintptr_t *)(*(uintptr_t *)(object) + (slot))))

#define COPY_WORDS(to, from, bytes)                                                                \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_words)(to, from, bytes)
#define MEMBER_OF(a) METHOD(Member *(*)(void *), a, 0x80)(a)
#define DESTROY(object) METHOD(SetNumber, object, 0)(object, 1)
enum { KEY_B = 2, KEY_UP = 64, KEY_DOWN = 128 };
#define REMOVE_ZONE_B(z) CALL(void (*)(ZoneList *, void *), ROM_remove_zone)(ZONES, z)
#define INERT_ZONE_METHODS TABLE_InertZone

static void run_fade(uintptr_t methods, int level, int step) {
    Fade *f = ALLOCATE(sizeof *f);
    if (f) {
        f->level = level;
        f->step = step;
        f->methods = methods;
    }
    RUN_SCENE(f);
}

// Trigger the area, then remove it, unless its action has loaded another map.
static void trigger_once_b(void *zone, void *actor) {
    int changes = ZONES->changes;
    ((Void2)method(zone, 4))(zone, (uintptr_t)actor);
    if (ZONES->changes == changes)
        REMOVE_ZONE(ZONES, zone);
}

// The actor's desired touches: +2 outfits, +4 pressed. The actor responds by his method +84.
static const Input *actor_input(Actor *actor) {
    return ((const Input *(*)(Actor *))method(actor, 0x84))(actor);
}

static Zone *new_zone(Zone *z, const ZoneEntry *entry, uintptr_t methods) {
    if (!z && !(z = ALLOCATE(sizeof *z)))
        return 0;
    INIT_ZONE(z, entry);
    z->methods = methods;
    return z;
}

// Turns the actor, closes the screen and loads the finish; makes the new actor.
static Actor *enter_map(const Passage *p, Actor *actor, const Point16 *place) {
    const PassageEntry *e = p->entry;
    actor->direction = p->direction;
    RUN_SCENE(HOLD_FROM_FULL(0, actor));
    return FN(Actor * (*)(void *, int, int, const Point16 *, int, int),
              ROM_enter_play_map)(STAGE, e->map[0], e->map[1], place, e->option, 1);
}

ALWAYS int zone_contains(const Zone *z, const Actor *a) {
    int x = (int16_t)(a->place.x >> 8), y = (int16_t)(a->place.y >> 8);
    return x >= z->area.left && x < z->area.right && y >= z->area.top && y < z->area.bottom;
}

ALWAYS HeightSource *new_height_source(int low, int high) {
    HeightSource *s = ALLOCATE(sizeof *s);
    if (s)
        *s = (HeightSource){TABLE_HeightSource, low, high};
    return s;
}

ALWAYS Zone *new_inert_zone(Zone *z, const void *entry) {
    if (!z && !(z = ALLOCATE(sizeof *z)))
        return z;
    INIT_ZONE(z, entry);
    z->methods = INERT_ZONE_METHODS;
    return z;
}

// 08007168
int source_key_held(const Source *s) { return (INPUT->held & s->value) != 0; }

// 0800717C.
void source_key_trigger(const Source *s, void *zone, void *actor) {
    (void)s;
    trigger_once_b(zone, actor);
}

// 080076F4
int source_on_a(const Source *s, void *zone, Actor *actor) {
    (void)s;
    (void)zone;
    return actor_input(actor)->pressed & KEY_A;
}

// 08007714
int source_on_a_facing(const Source *s, void *zone, Actor *actor) {
    (void)zone;
    return actor_input(actor)->pressed & KEY_A && s->value == actor->direction;
}

// 08007768.
int source_true(void) { return 1; }

// 08007774
int source_on_entry(EntrySource *s) {
    int now = ZONES->checks, previous = s->last;
    s->last = now;
    return now != previous + 1;
}

// 08007790.
EntrySource *create_source_on_entry(void) {
    EntrySource *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = TABLE_EntrySource;
        s->last = 0;
    }
    return s;
}

// 080077B0.
TWIN int source_once_true(void) { return 1; }

// 080077B4.
TWIN void source_once_trigger(const Source *s, void *zone, void *actor) {
    (void)s;
    trigger_once_b(zone, actor);
}

// Common sources, named by zone descriptors; values read in the memory of a part.
void *get_source_key_up(void) { return (void *)RAM_source_key_up; } // 080071A6

void *get_source_key_down(void) { return (void *)RAM_source_key_down; } // 080071AA

void *get_source_key_left(void) { return (void *)0x03001928; } // 080071B0

void *get_source_key_right(void) { return (void *)0x03001930; } // 080071B6

void *get_source_a(void) { return (void *)RAM_asource; } // 0800770C

void *get_source_facing_1(void) { return (void *)RAM_source_facing_1; } // 0800774E

void *get_source_facing_0(void) { return (void *)RAM_source_facing_0; } // 08007752

void *get_source_facing_3(void) { return (void *)0x03001954; } // 08007758

void *get_source_facing_2(void) { return (void *)0x0300194c; } // 0800775E

void *get_source_always(void) { return (void *)RAM_always_source; } // 0800776C

void *get_source_once(void) { return (void *)RAM_once_source; } // 080077DE

// 080071F8
void use_passage(const Passage *p, Actor *actor) {
    if (!(actor_input(actor)->held & p->key))
        return;
    const PassageEntry *e = p->entry;
    Point16 place;
    place.x = e->place.x - e->zone.left + (actor->x256 >> 8);
    place.y = e->place.y - e->zone.top + (actor->y256 >> 8);
    int again = IS_STATE(actor, 2);
    unsigned kept = actor->kept;
    Actor *arrived = enter_map(p, actor, &place);
    arrived->direction = e->direction;
    RUN_SCENE(HOLD_FROM_ZERO(0, arrived));
    if (again) {
        arrived->kept = kept;
        SET_STATE(arrived, 2);
    }
}

// 080075AC
void use_exit(const Passage *p, Actor *actor) {
    if (!(actor_input(actor)->held & p->key))
        return;
    const PassageEntry *e = p->entry;
    int again = IS_STATE(actor, 2);
    unsigned kept = actor->kept;
    Actor *arrived = enter_map(p, actor, &e->place);
    if (DISPLAY->perspective) {
        run_fade(WORLD_FADE_IN, 0, 4);
        return;
    }
    unsigned after = e->direction >> 4;
    arrived->direction = after ? after - 1 : e->direction;
    RUN_SCENE(HOLD_FROM_ZERO(0, arrived));
    if (again) {
        arrived->kept = kept;
        SET_STATE(arrived, 2);
    }
}

// 08007674
Passage *create_exit_zone(const PassageEntry *entry) {
    Passage *p = ALLOCATE(sizeof *p);
    if (!p)
        return 0;
    INIT_ZONE(p, entry);
    p->zone.methods = TABLE_ExitZone;
    p->entry = entry;
    p->direction = entry->direction & 15;
    p->key = ((const uint8_t *)DATA_facing_keys_2)[p->direction];
    return p;
}

// 0800733A
void destroy_expression_zone(ExpressionZone *z, int release) {
    z->zone.methods = TABLE_ExpressionZone;
    FN(void (*)(int32_t *), ROM_detach_context)(z->variables);
    z->zone.methods = TABLE_Zone;
    CALL0(z->zone.source, 0);
    if (release)
        FREE(z);
}

// 08007368.
void use_expression_zone(ExpressionZone *z) {
    if (!z->code)
        return;
    Machine m;
    m.depth = 0;
    m.loops = 0;
    FN(void (*)(Machine *, const uint8_t *, int32_t *), ROM_evaluate)(&m, z->code, z->variables);
}

// 080073F0
void use_script_zone(ScriptZone *z, Actor *actor) {
    uint32_t script[11];
    FN(void (*)(void *, const void *, uint16_t *, const void *, int32_t *), ROM_create_script)
    (script, z->script, &z->next, (const void *)DATA_in_use_script_zone, actor->script_context);
    uintptr_t *scene = ALLOCATE(8);
    if (scene) {
        scene[0] = TABLE_DialogueScene;
        scene[1] = (uintptr_t)script;
    }
    RUN_SCENE(scene);
    FN(void (*)(void *, int), ROM_destroy_script)(script, 0);
}

// 08007464
Zone *init_save_zone(Zone *z, const ZoneEntry *entry) { return new_zone(z, entry, TABLE_SaveZone); }

Zone *create_save_zone(const ZoneEntry *entry) { return new_zone(0, entry, TABLE_SaveZone); }

// 0800748C
void use_save_zone(void) {
    FN(void (*)(const void *, void *), ROM_run_dialogue)((const void *)DATA_scripts_11_tableau, 0);
}

// 080074C4
Zone *init_scene_zone(Zone *z, const ZoneEntry *entry) {
    return new_zone(z, entry, TABLE_SceneZone);
}

Zone *create_scene_zone(const ZoneEntry *entry) { return new_zone(0, entry, TABLE_SceneZone); }

// 080074EC
void use_scene_zone(void) {
    run_fade(WORLD_FADE_OUT, 256, 16);
    SUSPEND_ACTORS(ACTORS);
    RUN_SCENE(FN(void *(*)(void *), ROM_create_database)(0));
    RELOAD_MAP(DISPLAY, 1);
    RESTORE_ACTORS(ACTORS);
    run_fade(WORLD_FADE_IN, 0, 16);
}

// 080076B4
void use_signal_zone(const SignalZone *z) { BROADCAST(ACTORS, 23, z->text); }

// 080125E0
int area_count(void) { return 452; }

// 080125FA
void unbound_zone(Zone *z) {
    BoundedSource *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = TABLE_BoundedSource;
        s->inner = z->source;
        s->area = z->area;
    }
    z->source = (Source *)s;
    z->area = (Rect16){-0x8000, -0x8000, 0x7fff, 0x7fff};
}

// 08012628
void clear_zones(ZoneList *list) {
    for (int i = list->count - 1; i >= 0; i--)
        if (list->zones_zone48[i])
            DESTROY(list->zones_zone48[i]);
    list->count = 0;
    list->enabled = 1;
    list->checks = 1;
    list->running = 0;
    list->changes++;
}

// 08012664
void add_zones(ZoneList *list, int count, const ZoneSpec *const *specs) {
    for (int i = count - 1; i >= 0; i--) {
        Zone *z = specs[i]->create(specs[i]);
        list->zones_zone48[list->count++] = z;
    }
}

// 0801268A
void remove_zone(ZoneList *list, Zone *z) {
    int at = -1;
    for (int i = 0; i < list->count; i++)
        if (list->zones_zone48[i] == z) {
            at = i;
            break;
        }
    int after = --list->count - at;
    if (after)
        COPY_WORDS((int32_t *)list + 1 + at, (int32_t *)list + 2 + at, after * 4);
    if (z)
        DESTROY(z);
}

// 080126D4
void check_zones(ZoneList *list, Actor *a) {
    if (!list->enabled || !a)
        return;
    if (!MEMBER_OF(a)->hp)
        return;
    int x = (int16_t)(a->place.x >> 8), y = (int16_t)(a->place.y >> 8);
    list->checks++;
    list->running = 1;
    for (int i = list->count - 1; i >= 0; i--) {
        Zone *z = list->zones_zone48[i];
        if (x < z->area.left || x >= z->area.right || y < z->area.top || y >= z->area.bottom)
            continue;
        if (!METHOD(int (*)(Source *, Zone *, Actor *), z->source, 8)(z->source, z, a))
            continue;
        z = list->zones_zone48[i];
        METHOD(void (*)(Source *, Zone *, Actor *), z->source, 4)(z->source, z, a);
        break;
    }
    list->running = 0;
}

// 080127AE
int zone_wants_actor(const ZoneList *list, Actor *a) {
    if (!a)
        return 0;
    for (int i = list->count - 1; i >= 0; i--) {
        const Zone *z = list->zones_zone48[i];
        if (zone_contains(z, a) && METHOD(int (*)(Source *, Actor *), z->source, 12)(z->source, a))
            return 1;
    }
    return 0;
}

// 08012846
void list_zone_targets(const ZoneList *list, TargetList *targets) {
    const Rect *view = &DISPLAY->view;
    for (int i = 0; i < list->count; i++) {
        Zone *z = list->zones_zone48[i];
        Rect box = {z->area.left + 15, z->area.top + 7, z->area.right, z->area.bottom};
        if (box.left >= view->right || view->left >= box.right || box.top >= view->bottom ||
            view->top >= box.bottom)
            continue;
        if (!METHOD(Int1, z, 8)(z))
            continue;
        Target *t = &targets->entries[targets->count++];
        t->distance = 0;
        t->box = box;
        t->chosen = 1;
        t->target = z;
        if (targets->count == 16)
            break;
    }
}

// 08012900
void prune_zones(ZoneList *list) {
    for (int i = list->count - 1; i >= 0; i--) {
        Zone *z = list->zones_zone48[i];
        if (METHOD(Int1, z, 12)(z))
            continue;
        int after = --list->count - i;
        if (after)
            COPY_WORDS(&list->zones_zone48[i], &list->zones_zone48[i + 1], after * 4);
        if (z)
            DESTROY(z);
    }
    list->checks = 1;
    list->running = 0;
    list->changes++;
}

// ---------------------------------------------------------------------------
// Zone triggered by A key (source 03002F4C, table 0804AA08).

// 0802262C
int a_was_pressed(const void *source, void *zone, void *actor) {
    (void)source, (void)zone;
    return METHOD(const Keys *(*)(void *), actor, 132)(actor)->pressed & KEY_A;
}

// 08022644
void trigger_once(const void *source, void *zone, void *actor) {
    (void)source;
    int changes = ZONES->changes;
    METHOD(void (*)(void *, void *), zone, 4)(zone, actor);
    if (ZONES->changes == changes)
        REMOVE_ZONE_B(zone);
}

// 0802266E
void *a_button_source(void) { return (void *)RAM_pressed_source; }

// ---------------------------------------------------------------------------
// Zone of action whose method of use (+12: 0804FB90) makes 0 without doing anything.

// 08024A2C
Zone *init_inert_zone(Zone *z, const void *entry) { return new_inert_zone(z, entry); }

Zone *create_inert_zone(const void *entry) { return new_inert_zone(0, entry); }

// 08034334
int source_at_height(const HeightSource *s, const void *zone, const Actor *a) {
    (void)zone;
    return a->height > s->low << 10 && a->height < s->high << 10;
}

// 08034354
HeightSource *create_low_source(void) { return new_height_source(0, 16); }

// 0803436E.
HeightSource *create_middle_source(void) { return new_height_source(44, 76); }

// 08034388
HeightSource *create_high_source(void) { return new_height_source(100, 200); }

// ---------------------------------------------------------------------------
// Round zone which places the actor (zone sheet 080730A0; the class suite is in 038000).

// 0803A052
RoundZone *create_round_zone(const RoundZoneRule *rule) {
    RoundZone *z = ALLOCATE(sizeof *z);
    if (z) {
        z->methods = TABLE_Orbit;
        z->x = rule->x;
        z->y = rule->y;
        z->radius = rule->radius;
        z->reach = (z->radius + 384) * (z->radius + 384);
    }
    return z;
}
