// Save slots and game state.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;

typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef struct {
    int16_t x, y;
} Point16;

// Cellar expression machine (108 bytes).
typedef struct {
    int32_t count, values[16];  // +0, +4
    int32_t loops, counters[4]; // +68, +72
    int32_t *context;           // +88: four variables of the caller, or locals
    int32_t locals[4];          // +92
} Program;

// Character (104 bytes). Half words and equipment are written and read until concordance.
typedef struct {
    uint8_t flags; // +0: bit 0 present, bit 1 available at the backup point
    uint8_t unknown1[11];
    uint8_t commands, unknown13[7]; // +12: number of orders
    uint8_t form, command;          // +20: index in FORMS; selected command
    uint8_t unknown22[38];
    volatile int32_t equipment[4]; // +60: object carried at each location
    uint8_t unknown76[28];
} Member;

typedef struct {
    uint32_t id : 28, owner : 4;
} Item; // owner: 0 free, otherwise carrier rank + 1

// 03001068
typedef struct {
    uint8_t active; // +0: character played
    uint8_t flags;  // +1: GAME_...
    uint8_t unknown2[83];
    uint8_t events[56];            // +0x55: scenario indicators, one bit each
    uint8_t visited[87];           // +0x8D: places seen, one bit each
    int32_t item_count;            // +0xE4
    Item items[250];               // +0xE8
    int32_t frames;                // +0x4D0: play time; start time is removed during game
    int32_t countdown;             // +0x4D4
    uint32_t elapsed;              // +0x4D8
    int32_t boost_time;            // +0x4DC: remaining bonus images
    int32_t boost[4];              // +0x4E0
    uint8_t boost_kind, pad4f1[3]; // +0x4F0
    int32_t zenie;                 // +0x4F4: after src/gameplay/menu_parts.c
    Member members[9];             // +0x4F8
    uint8_t map[3], pad8a3;        // +0x8A0: map, taken by 08008D44
    Point16 position;              // +0x8A4
} GameData;

typedef struct {
    GameData data;
    uint32_t check;  // +0x8A8
    uint32_t unused; // writes as it is: the original does not initialise
} SavePage;

// Object sheet and sprite image: only the fields read here are named.
typedef struct {
    uint8_t unknown0[20], slot, unknown21[23];
} ItemRecord;

// Calculated characteristics of a character; the meaning of the fields is not established.
typedef struct {
    int32_t unknown0[5], values[5]; // +20
    uint8_t kind;                   // +40
} Totals;

typedef struct {
    uint8_t map[2];
    uint16_t bit;
} Place;
typedef struct {
    int32_t header[5], count;
    const Place *places[];
} Area;
typedef struct {
    int32_t count;
    const Area *const *areas;
} Atlas;

struct Actor {
    uintptr_t methods;
    uint8_t unknown4[12];
    uint8_t direction; // +16
    uint8_t unknown17[91];
    int32_t screen_x, screen_y; // +108
};

typedef uint8_t Byte;
typedef uint32_t Word;
#define INLINE static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

enum {
    GAME_USED = 1,   // a written sheet
    GAME_MARKER = 2, // an indicator is displayed
    GAME_COUNTDOWN = 4,
    GAME_SAVE_POINT = 8, // given by save_game caller; makes available other characters
    GAME_ELAPSED = 16,
    GAME_WAIT_CLEAR = 32, // waits for the player to be on free boxes
};

#define GAME ((GameData *)RAM_game)
#define MAP ((uint8_t *)RAM_map_state)
#define DISPLAY RAM_display
#define PLAYER (*(Actor **)RAM_player)
#define MANAGER ((void *)RAM_actors)
#define EEPROM RAM_eeprom
#define CLOCK (*(volatile int32_t *)RAM_clock)
#define NEW_MEMBERS DATA_new_members // nine 18 bytes cards
#define ITEMS ((const ItemRecord *)DATA_equipment)
#define BARE_ITEMS ((const int32_t *)DATA_bare_items) // neutral object of each location
#define ALLOC CALL(void *(*)(unsigned), ROM_allocate_block)
#define FAIL CALL(void (*)(uintptr_t, const char *, int, int), ROM_fail)
#define FILL CALL(void (*)(void *, int, unsigned), ROM_fill_words)
#define MOVE CALL(void (*)(void *, const void *, unsigned), ROM_copy_words)
#define CONSTRUCT CALL(void (*)(void *, void *, unsigned, uintptr_t), ROM_construct_array)
#define COPY_GAME CALL(void (*)(GameData *, const GameData *), ROM_copy_game)
#define INIT_MEMBER CALL(void (*)(Member *, uintptr_t), ROM_init_member)
#define READ_SAVE CALL(void (*)(uintptr_t, void *, unsigned, unsigned), ROM_read_storage)
#define WRITE_SAVE CALL(void (*)(uintptr_t, unsigned, const void *, unsigned), ROM_write_storage)
#define CHECKSUM CALL(uint32_t (*)(const void *, unsigned), ROM_save_checksum)
#define RUN_DIALOGUE CALL(void (*)(uintptr_t, int32_t *), ROM_run_dialogue)
#define ADD_ACTOR CALL(void (*)(void *, void *), ROM_append_actor)
#define CREATE_MARKER CALL(int32_t *(*)(void *), ROM_create_hud)
#define ATLAS (*(const Atlas *)DATA_atlas)
#define CHECK CALL(Word (*)(const void *, unsigned), (ROM_save_checksum | 1))
void evaluate(Program *p, const uint8_t *code, int32_t *context);

INLINE void evaluate_new(Program *p, const uint8_t *code, int32_t *context) {
    p->count = 0;
    p->loops = 0;
    evaluate(p, code, context);
}

INLINE int32_t *display_grid(void) { return *(int32_t **)(DISPLAY + 172); }

INLINE void reset_game(GameData *g) {
    FILL(g, 0, sizeof *g);
    for (int i = 0; i < 9; i++)
        INIT_MEMBER(&g->members[i], NEW_MEMBERS + i * 18);
}

INLINE Member *active_member(GameData *g) { return &g->members[g->active]; }

// Writes a protected value, then re-reads it until it is found.
INLINE void settle(volatile int32_t *p, int32_t value) {
    do
        *p = value;
    while (*p != value);
}

INLINE void take_off(GameData *g, Item item) {
    int slot = ITEMS[item.id].slot;
    settle(&g->members[item.owner - 1].equipment[slot], BARE_ITEMS[slot]);
}

INLINE void erase_item(GameData *g, int i) {
    int after = --g->item_count - i;
    if (after)
        MOVE(&g->items[i], &g->items[i + 1], after * sizeof(Item));
}

INLINE void show_marker(int32_t *marker) {
    marker[10] = -16;
    marker[5] = 1;
    ADD_ACTOR(MANAGER, marker);
}

INLINE unsigned page_offset(int slot) { return 16 + slot * sizeof(SavePage); }

INLINE void write_page(SavePage *page, int slot) {
    page->check = CHECKSUM(page, sizeof(GameData));
    WRITE_SAVE(EEPROM, page_offset(slot), page, sizeof *page);
}

INLINE const Area *find_place(unsigned a, unsigned b, const Place **found) {
    for (int i = 0; i < ATLAS.count; i++) {
        const Area *area = ATLAS.areas[i];
        for (int j = 0; j < area->count; j++) {
            const Place *place = area->places[j];
            if (place->map[0] == a && place->map[1] == b) {
                *found = place;
                return area;
            }
        }
    }
    return 0;
}

// 0800425C
void tick_game(GameData *g) {
    if (g->flags & GAME_COUNTDOWN && --g->countdown == 0) {
        g->flags &= ~GAME_COUNTDOWN;
        RUN_DIALOGUE(DATA_scripts_9_tableau, 0);
    }
    if (g->flags & GAME_ELAPSED && ++g->elapsed >= 36000) {
        g->flags &= ~GAME_ELAPSED;
        RUN_DIALOGUE(DATA_scripts_10_tableau, 0);
    }
    if (g->boost_time && --g->boost_time == 0 && PLAYER)
        CALL(void (*)(Actor *), ROM_attach_form)(PLAYER);
    if (g->flags & GAME_WAIT_CLEAR && PLAYER) {
        Rect area;
        CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds)(&area, PLAYER);
        if (!CALL(int (*)(const Rect *, const int32_t *), ROM_tiles_clear)(&area, display_grid())) {
            g->flags &= ~GAME_WAIT_CLEAR;
            RUN_DIALOGUE(DATA_scripts_8_tableau, 0);
        }
    }
}

// 080042FC.
void new_game(GameData *g) { reset_game(g); }

// 0800432C
void start_clock(GameData *g) { g->frames -= CLOCK; }

// 0800433E
int count_members(const GameData *g) {
    int count = 0;
    for (int i = 0; i < 8; i++)
        count += g->members[i].flags & 1;
    return count;
}

// 08004364.
int party_flag(const GameData *g, int i) { return (g->events[i >> 3] & 1 << (i & 7)) != 0; }

// 08004380.
void party_set(GameData *g, int i) { g->events[i >> 3] |= 1 << (i & 7); }

// 08004396.
void party_clear(GameData *g, int i) { g->events[i >> 3] &= ~(1 << (i & 7)); }

// 080043AC
void party_toggle(GameData *g, int i) { g->events[i >> 3] ^= 1 << (i & 7); }

// 080043C2
int next_active_command(GameData *g) {
    return CALL(int (*)(Member *), ROM_select_next_attack)(active_member(g));
}

// 080043D8
void award_active(GameData *g, int amount) {
    CALL(void (*)(Member *, int), ROM_gain_experience)(active_member(g), amount);
}

// 080043EE
int count_free_items(const GameData *g, uint32_t id) {
    int count = 0;
    for (int i = 0; i < g->item_count; i++)
        if (g->items[i].id == id && !g->items[i].owner)
            count++;
    return count;
}

// 0800441E
int count_items(const GameData *g, uint32_t id) {
    int count = 0;
    for (int i = 0; i < g->item_count; i++)
        if (g->items[i].id == id)
            count++;
    return count;
}

// 08004448
void add_item(GameData *g, uint32_t id) {
    if (g->item_count == 250)
        return;
    g->items[g->item_count++] = (Item){id, 0};
}

// 08004468
void remove_item(GameData *g, uint32_t id) {
    int count = g->item_count;
    for (int i = 0; i < count; i++) {
        if (g->items[i].id == id && !g->items[i].owner) {
            erase_item(g, i);
            return;
        }
    }
    for (int i = 0; i < count; i++) {
        if (g->items[i].id == id) {
            take_off(g, g->items[i]);
            erase_item(g, i);
            return;
        }
    }
}

// 08004544
void unequip(GameData *g, unsigned member, unsigned slot) {
    volatile int32_t *worn = &g->members[member].equipment[slot];
    if (*worn == BARE_ITEMS[slot])
        return;
    for (int i = 0; i < g->item_count; i++) {
        Item *item = &g->items[i];
        if (item->owner - 1u == member && ITEMS[item->id].slot == slot) {
            item->owner = 0;
            settle(worn, BARE_ITEMS[slot]);
            return;
        }
    }
    FAIL(TEXT_internal_equipment, (const char *)SOURCE_game_data, 263, 0);
}

// 080045C8
void equip(GameData *g, int member, int index, int id) {
    Member *m = &g->members[member];
    const ItemRecord *record = &ITEMS[id];
    Item *item = &g->items[index];
    if (index != -1 && item->owner)
        unequip(g, item->owner - 1, record->slot);
    if (m->equipment[record->slot] != BARE_ITEMS[record->slot])
        unequip(g, member, record->slot);
    settle(&m->equipment[record->slot], id);
    if (index != -1)
        item->owner = member + 1;
}

// 08004656.
void remove_item_at(GameData *g, int index) {
    if (g->items[index].owner)
        take_off(g, g->items[index]);
    erase_item(g, index);
}

// 080046AE
void apply_boost(const GameData *g, Totals *t) {
    if (!g->boost_time)
        return;
    t->values[0] += g->boost[0];
    t->values[1] += g->boost[1];
    t->values[2] += g->boost[2];
    t->values[3] += g->boost[2];
    t->values[4] += g->boost[3];
    t->kind = g->boost_kind;
}

// 080046F4
// 08000AF0.
void show_plain_marker(GameData *g) {
    if (g->flags & GAME_MARKER)
        return;
    g->flags |= GAME_MARKER;
    show_marker(CREATE_MARKER(0));
}

// 08004722
void show_actor_marker(GameData *g, Actor *actor, int32_t argument) {
    g->flags |= GAME_MARKER;
    int32_t *marker = ALLOC(56);
    if (marker) {
        CREATE_MARKER(marker);
        marker[0] = TABLE_DuelHud;
        marker[12] = (int32_t)actor;
        marker[13] = argument;
    }
    show_marker(marker);
}

// 08004764
void hide_marker(GameData *g) {
    if (!(g->flags & GAME_MARKER))
        return;
    g->flags &= ~GAME_MARKER;
    CALL(int (*)(void *, int, int), ROM_first_response)(MANAGER, 21, 0);
}

// 08004784
int script_condition(uint32_t code) {
    if (!code)
        return 1;
    unsigned kind = code >> 16, index = code & 0xffff;
    if (kind == 0)
        return 0;
    uint8_t *byte = &GAME->events[index >> 3];
    int bit = 1 << (index & 7);
    if (kind == 1)
        return (*byte & bit) != 0;
    if (kind == 2)
        return !(*byte & bit);
    if (kind == 3) { // true once only
        if (!(*byte & bit))
            return 0;
        *byte &= ~bit;
        return 1;
    }
    Program p;
    evaluate_new(&p, (const uint8_t *)code, 0);
    return p.values[0] != 0;
}

// 08004838.
GameData *create_game(GameData *g) {
    if (!g) {
        g = ALLOC(sizeof *g);
        if (!g)
            return g;
    }
    g->item_count = 0;
    CONSTRUCT(g->members, g->members + 9, sizeof(Member), (ROM_construct_member | 1));
    reset_game(g);
    return g;
}

// 08004896
uint32_t game_checksum(const GameData *g) { return CHECKSUM(g, sizeof *g); }

// 080048A0
void load_slot(GameData *g, int slot) {
    SavePage page;
    create_game(&page.data);
    READ_SAVE(EEPROM, &page, page_offset(slot), sizeof page);
    if (CHECKSUM(&page, sizeof(GameData)) == page.check)
        COPY_GAME(g, &page.data);
    else
        reset_game(g);
}

// 0800491A.
void write_slot(const GameData *g, int slot) {
    SavePage page;
    create_game(&page.data);
    COPY_GAME(&page.data, g);
    write_page(&page, slot);
}

// 08004962
// Called by 08039544, "Save..." screen method.
void save_game(GameData *g, int slot, const Point *position, int save_point) {
    for (int i = 0; i < 3; i++)
        g->map[i] = MAP[i];
    g->position.x = position->x;
    g->position.y = position->y;
    g->flags |= GAME_USED;
    if (save_point)
        g->flags |= GAME_SAVE_POINT;
    else
        g->flags &= ~GAME_SAVE_POINT;
    SavePage page;
    create_game(&page.data);
    COPY_GAME(&page.data, g);
    page.data.frames += CLOCK;
    write_page(&page, slot);
}

// 080049F2
__attribute__((no_icf)) void write_slot_again(const GameData *g, int slot) {
    SavePage page;
    create_game(&page.data);
    COPY_GAME(&page.data, g);
    write_page(&page, slot);
}

// 08004A3A
void erase_slot(int slot) {
    SavePage page;
    create_game(&page.data);
    write_page(&page, slot);
}

// 08004A76
const uint8_t *saved_map(const GameData *g) {
    return CALL(const uint8_t *(*)(int, int), ROM_map_lookup)(g->map[0], g->map[1]);
}

// 08004A88
void mark_place(GameData *g, unsigned a, unsigned b) {
    const Place *place;
    if (find_place(a, b, &place))
        g->visited[place->bit >> 3] |= 1 << (place->bit & 7);
}

// 08004B08
const Area *current_area(void) {
    const Place *place;
    return find_place(MAP[0], MAP[1], &place);
}

// 08004B52.
int place_visited(const GameData *g, unsigned a, unsigned b) {
    const Place *place;
    return find_place(a, b, &place) && g->visited[place->bit >> 3] & 1 << (place->bit & 7);
}

Word option_check(const Byte *o) { return CHECK(o, 4) + 0x12345678; }
