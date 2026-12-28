// Technical conditions: what it takes to launch them.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Command Command;

struct Command {
    uintptr_t methods; // +0 destroy, +4 start, +8 move, +12 finish?, +16 can stay the last?
    Command *next;     // +4
};

// A sequence of commands of an object: the first, then the object itself.
typedef struct {
    Command *first;
    void *owner; // +4
} Commands;

typedef struct {
    int32_t count;
} Animation;

struct Actor {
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
    Commands commands; // +18C
    uint8_t unknown194[12];
    int32_t x256, y256, z; // +1A0: 1/256 pixel
    uint8_t unknown1AC[28];
    int32_t guarding;        // +1C8
    int32_t vulnerable;      // +1CC
    uint8_t side, pad1D1[3]; // +1D0: copied in the genre of the shots sent
    uint8_t unknown1D4[28];
    Actor *followers; // +1F0
    uint8_t unknown1F4[28];
    int32_t guard_start; // +210: clock at the beginning of the guard
    uint8_t unknown214[16];
};

typedef struct {
    int16_t current, maximum;
} Gauge;
typedef struct {
    uint8_t level, unknown1;
} Rank;

// Sheet of a member of the group (completed in src/gameplay/actor.c).
typedef struct {
    uint8_t unknown0[21];
    uint8_t technique; // +15: place of the chosen technique
    Gauge health, ki;  // +16, +1A
    uint8_t unknown30[16];
    Rank ranks[]; // +2E: level of each technique
} Member;

// States during the technique; their methods are in other tranches.
typedef struct {
    uintptr_t methods;
    int32_t time, unknown8, level;
} ChargeState;

typedef struct {
    uintptr_t methods;
    int32_t unknown4, level, unknown12, unknown16;
} BeamState;
typedef struct {
    uintptr_t methods;
    int32_t time, unknown8, unknown12;
} PlainState;
typedef struct {
    uintptr_t methods;
    uint8_t done, pad5[3];
    int32_t level;
} StrikeState;
#define CALL(type, address) ((type)((address) | 1))
#define MAP_STATE RAM_map_state
#define ALLOCATE(bytes) CALL(void *(*)(unsigned), ROM_allocate_block)(bytes)
#define SET_ANIMATION(a, n) CALL(void (*)(Actor *, int), ROM_set_animation)(a, n)
#define SET_ACTOR_STATE(a, s) CALL(void (*)(Actor *, void *), ROM_set_actor_state)(a, s)
#define TECHNIQUES_ALLOWED                                                                         \
    (*(const int32_t                                                                               \
           *)(MAP_STATE +                                                                          \
              12)) // MapState.has_flag from src/gameplay/map_display.c; this meaning is derived from here
#define HAS_KI(m, cost) CALL(int (*)(const Member *, int), ROM_can_afford)(m, cost)
#define SPEND_KI(m, cost) CALL(void (*)(Member *, int), ROM_pay_energy)(m, cost)
#define LEVEL(m) ((m)->ranks[(m)->technique].level)
#define BIG_BANG_COSTS ((const uint8_t *)DATA_big_bang_costs) // 10, 33, 100
#define ELECTRIC_COSTS ((const uint8_t *)DATA_electric_costs) // 15, 50, 150
#define BURNING_COSTS ((const int32_t *)DATA_burning_costs)   // 35, 105, 420
#define BURNING_SPENT ((const int32_t *)DATA_burning_spent)   // same values
#define PUNCH_COSTS ((const int32_t *)DATA_punch_costs)       // 25, 70, 290
#define BIG_BANG_KAMEHAMEHA_COST 12
#define FIST_COST 300
#define BANSHEE_COST 200

static void start_technique(Actor *a, int animation, void *state) {
    SET_ANIMATION(a, animation);
    SET_ACTOR_STATE(a, state);
}

static ChargeState *new_charge(uintptr_t methods, int level) {
    ChargeState *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = methods;
        s->level = level;
        s->time = 0;
    }
    return s;
}

// One twentieth of the maximum ki, rounded upwards.
static int blast_cost(const Member *m) { return (m->ki.maximum * 0xCCD + 0xFFFF) >> 16; }

// 08019D24
int never_available(void) { return 0; }

void start_nothing(void) {}

// 08019D2A
int can_banshee_blast(const Member *m) { return TECHNIQUES_ALLOWED ? HAS_KI(m, BANSHEE_COST) : 0; }

void start_banshee_blast(const Member *m, Actor *a) {
    start_technique(a, 18, new_charge(TABLE_BansheeBlastState, LEVEL(m)));
}

// 08019D78
int can_big_bang(const Member *m) {
    if (*(const uint8_t *)RAM_balls_alive || !TECHNIQUES_ALLOWED)
        return 0;
    return HAS_KI(m, BIG_BANG_COSTS[LEVEL(m)]);
}

void start_big_bang(const Member *m, Actor *a) {
    int level = LEVEL(m);
    BeamState *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = TABLE_BigBangState;
        s->level = level;
        s->unknown12 = 0;
        s->unknown16 = 0;
    }
    start_technique(a, 18, s);
}

// 08019DE0
int can_big_bang_kamehameha(const Member *m) {
    return TECHNIQUES_ALLOWED ? HAS_KI(m, BIG_BANG_KAMEHAMEHA_COST) : 0;
}

void start_big_bang_kamehameha(Member *m, Actor *a) {
    SPEND_KI(m, 2);
    PlainState *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = TABLE_BigBangKamehamehaState;
        s->time = 0;
        s->unknown12 = 0;
    }
    start_technique(a, 18, s);
}

// 08019E2A
int can_burning_attack(const Member *m) {
    return TECHNIQUES_ALLOWED ? HAS_KI(m, BURNING_COSTS[LEVEL(m)]) : 0;
}

void start_burning_attack(Member *m, Actor *a) {
    SPEND_KI(m, BURNING_SPENT[LEVEL(m)]);
    int level = LEVEL(m);
    StrikeState *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = TABLE_BurningAttackState;
        s->level = level;
    }
    start_technique(a, 3, s);
}

// 08019E9E
int can_dragon_fist(const Member *m) { return TECHNIQUES_ALLOWED ? HAS_KI(m, FIST_COST) : 0; }

void start_dragon_fist(Member *m, Actor *a) {
    SPEND_KI(m, FIST_COST);
    PlainState *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = TABLE_DragonFistState;
        s->time = 0;
        s->unknown8 = 0;
        s->unknown12 = 0;
    }
    start_technique(a, 19, s);
}

// 08019EEE
int can_electric_kamehameha(const Member *m) {
    return TECHNIQUES_ALLOWED ? HAS_KI(m, ELECTRIC_COSTS[LEVEL(m)]) : 0;
}

void start_electric_kamehameha(const Member *m, Actor *a) {
    start_technique(a, 18, new_charge(TABLE_ElectricKamehamehaState, LEVEL(m)));
}

// 08019F4A
int can_energy_blast(const Member *m) { return TECHNIQUES_ALLOWED ? HAS_KI(m, blast_cost(m)) : 0; }

void start_energy_blast(Member *m, Actor *a) {
    SPEND_KI(m, blast_cost(m));
    int level = LEVEL(m);
    StrikeState *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = TABLE_EnergyBlastState;
        s->done = 0;
        s->level = level;
    }
    start_technique(a, 3, s);
}

// 08019FEC
int can_energy_punch(const Member *m) {
    return TECHNIQUES_ALLOWED ? HAS_KI(m, PUNCH_COSTS[LEVEL(m)]) : 0;
}
