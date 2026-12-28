// Characters: experience, levels, fusions, attacks, equipment carried.
#include "../addresses.h"
#include <stdint.h>

typedef void (*Void1)(void *);
typedef int (*Int1)(void *);
typedef struct {
    int32_t x, y;
} Point;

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
    uint8_t active, unknown1[0x4f7];
    Member roster[9]; // +4F8
} Party;

// Form of a character.
typedef struct {
    uint8_t flags; // FORM_...
    uint8_t unknown1[11];
    uint8_t member, unknown13;  // +0C: character number
    uint16_t sheet;             // +0E: number of his graphic sheet
    uint8_t faces[7], reverted; // +10: portraits according to mood; +17: form of withdrawal
} Form;

// Starter card of a character.
typedef struct {
    uint8_t level, pad1;
    int16_t hp, ep;             // +2
    uint8_t base[4];            // +6
    uint8_t form, attack_count; // +0A
    uint8_t attacks[];          // +0C
} Template;

// Gains per level. Each couple gives variation (× 0 to 255) and minimum; fixed and then
// proportional earnings.
typedef struct {
    uint32_t spread, least;
} Gain;

typedef struct {
    Gain hp, hp_ratio, ep, ep_ratio;
} Growth;

// Energy attack.
typedef struct {
    uint32_t unknown0[4];
    int (*usable)(const Member *);        // +10
    void (*start)(Member *, void *actor); // +14
} EnergyAttack;

typedef struct {
    uint8_t unknown0[0x16];
    int8_t stats[5];             // +16
    int32_t experience_rate;     // +1C
    uint8_t unknown20[4], dirty; // +24: bits added to the plug
    const void *program;         // +28: or zero
} Item;

// Characteristics in the process of calculation: base, then equipment and temporary bonuses.
typedef struct {
    uint8_t critical, cost_rate, guard_cost;
    uint16_t experience_rate, unknown6, reflected, unknownA, guard_share, rest_rate,
        regeneration; // +4
    int32_t stats[5]; // +14
    uint8_t shielded; // +28
} Bonus;

// Reviewer of the game programs.
typedef struct {
    int32_t count, stack[16], loops, unknown48[9];
} Program;

typedef struct {
    uint8_t width, height;
    uint16_t bytes;
    const void *pixels;
    void *tiles;
    uint32_t attributes;
} Shadow;

typedef struct {
    uint8_t count; // number of animations
    uint8_t unknown1[0x53];
    const void *animations[]; // +54
} Sheet;

typedef struct {
    uintptr_t methods;
    uint8_t unknown4[12];
    uint8_t direction, frame; // +010
    uint16_t timer;           // +012
    void *state;              // +014
    uint8_t unknown18[0x40];
    const Sheet *sheet; // +058
    uint8_t unknown5C[0x140];
    uint8_t box[4]; // +19C: ground right-of-way
    Point place;    // +1A0: in 1/256 of pixel
    uint8_t unknown1A8[16];
    uint8_t blow_share, energy_share; // +1B8: share of damage sustained, 128 = whole
    uint8_t unknown1BA[14];
    int32_t guarding, vulnerable; // +1C8
    uint8_t unknown1D0[0x60];
    uint16_t last_arrow; // +230: last arrow pressed at rest, then arrow held running
    uint8_t pad232[2];
    uint32_t arrow_time;            // +234: image of this support
    int32_t walk_speed, dash_speed; // +238
} Actor;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, slot)                                                                 \
    ((type)(*(uintptr_t *)(object) + *(uintptr_t *)(*(uintptr_t *)(object) + (slot))))

// A protected value is reread after writing, and rewritten as long as it is not good.
#define STORE(field, value)                                                                        \
    do {                                                                                           \
        volatile __typeof__(field) *place_ = &(field);                                             \
        __typeof__(field) value_ = (value);                                                        \
        do                                                                                         \
            *place_ = value_;                                                                      \
        while (*place_ != value_);                                                                 \
    } while (0)

#define FORM_USES_RESERVE 1
#define FORM_USES_RESERVE2 2
#define FORM_FUSED 4
#define FORM_LEARNS 16 // gain experience
#define FORM_COUNT 54
#define PARTY ((Party *)RAM_game)
#define BONUS ((Bonus *)RAM_bonus)
#define FOCUS (*(Actor **)RAM_player)
#define FORMS ((const Form *)DATA_forms)
#define FORM_OF(m) (&FORMS[(m)->form])
#define LEVELS ((const uint32_t *)DATA_levels) // experience from level 50 to level 200
#define FIRST_LEVEL 50
#define LAST_LEVEL 200
#define GROWTH ((const Growth *)DATA_growth)
#define ATTACKS ((const EnergyAttack *)DATA_attacks_71daf8)
#define ITEMS ((const Item *)DATA_equipment)
#define SHADOWS ((const Shadow *)DATA_shadows)
#define LEVEL_UP_SCRIPT ((const uintptr_t *)DATA_level_up_script)
#define SOURCE_FILE DATA_source_file // "T:/Source/CharacterData.cpp"
#define MESSAGE_SET_LEVEL DATA_message_set_level
#define MESSAGE_GET_LEVEL DATA_message_get_level
#define MESSAGE_SHEET DATA_message_sheet
#define DIVIDE(by, value) CALL(uint32_t (*)(uint32_t, uint32_t), ROM_divide_unsigned)(by, value)
#define ASSERT_FAILED(message, line)                                                               \
    CALL(void (*)(uintptr_t, uintptr_t, int, int), ROM_fail)(message, SOURCE_FILE, line, 0)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below)(n)
#define EVALUATE(p, code, context)                                                                 \
    CALL(void (*)(Program *, const void *, int32_t *), ROM_evaluate)(p, code, context)
#define APPLY_BOOST(party, bonus) CALL(void (*)(Party *, Bonus *), ROM_apply_boost)(party, bonus)
#define FREEZE_ACTOR(a) CALL(Void1, ROM_freeze_actor)(a)
#define UNFREEZE_ACTOR(a) CALL(Void1, ROM_unfreeze_actor)(a)
#define ATTACH_FORM(a) CALL(Void1, ROM_attach_form)(a)
#define FUSED(field) STORE(m->field, (a->field + b->field) * 154 >> 8)
void run_dialogue(const uintptr_t *commands, int32_t *context);

ALWAYS uint32_t experience_at(int level) {
    if (level < FIRST_LEVEL)
        return 0;
    if (level > LAST_LEVEL)
        return LEVELS[LAST_LEVEL - FIRST_LEVEL];
    return LEVELS[level - FIRST_LEVEL];
}

ALWAYS int real_cost(const Member *m, int cost) { return m->cost_rate * cost >> 4; }

// The actor played receives his new form. The +20 method of his state says if he has to be set
// aside during this time.
ALWAYS int freeze_focus(void) {
    if (!FOCUS || !METHOD(Int1, FOCUS->state, 20)(FOCUS->state))
        return 0;
    FREEZE_ACTOR(FOCUS);
    return 1;
}

ALWAYS void renew_focus(int frozen) {
    if (!FOCUS)
        return;
    ATTACH_FORM(FOCUS);
    if (frozen)
        UNFREEZE_ACTOR(FOCUS);
}

// 08013378
uint32_t level_experience(int level) { return experience_at(level); }

// 0801339C
void init_member(Member *m, const Template *t) {
    STORE(m->hp, t->hp);
    STORE(m->max_hp, t->hp);
    STORE(m->ep, t->ep);
    STORE(m->max_ep, t->ep);
    for (int i = 0; i < 4; i++)
        STORE(m->base[i], t->base[i]);
    STORE(m->experience, experience_at(t->level));
    m->flags = 2;
    m->form = t->form;
    m->countdown = -1;
    STORE(m->equipment[0], 0); // l-neutral object of each location
    STORE(m->equipment[1], 44);
    STORE(m->equipment[2], 77);
    STORE(m->equipment[3], 112);
    m->attack_count = t->attack_count;
    for (int i = 0; i < m->attack_count; i++)
        m->attacks[i] = t->attacks[i];
}

// 08013492
int available_energy(const Member *m) {
    if (FORM_OF(m)->flags & FORM_USES_RESERVE2)
        return m->reserve2;
    if (FORM_OF(m)->flags & FORM_USES_RESERVE)
        return m->reserve;
    return m->ep;
}

// 080134B8
int can_afford(const Member *m, int cost) {
    cost = real_cost(m, cost);
    if (FORM_OF(m)->flags & FORM_USES_RESERVE2)
        return m->reserve2 >= cost;
    if (FORM_OF(m)->flags & FORM_USES_RESERVE)
        return m->reserve >= cost;
    return m->ep >= cost;
}

// 08013504
void spend_energy(Member *m, int amount) {
    if (FORM_OF(m)->flags & FORM_USES_RESERVE2)
        STORE(m->reserve2, m->reserve2 < amount ? 0 : m->reserve2 - amount);
    else if (FORM_OF(m)->flags & FORM_USES_RESERVE)
        STORE(m->reserve, m->reserve < amount ? 0 : m->reserve - amount);
    else
        STORE(m->ep, m->ep < amount ? 0 : m->ep - amount);
}

// 08013598
void pay_energy(Member *m, int cost) { spend_energy(m, real_cost(m, cost)); }

// 080135A2
const EnergyAttack *known_attack(const Member *m, int slot) {
    return m->attack_count ? &ATTACKS[m->attacks[slot]] : ATTACKS;
}

// 080135BC
void set_level(Member *m, int level) { STORE(m->experience, LEVELS[level - FIRST_LEVEL]); }

// 080135D2
int member_level(const Member *m) {
    uint32_t experience = m->experience;
    int low = 0, high = LAST_LEVEL - FIRST_LEVEL;
    while (low < high) {
        int middle = (low + high) >> 1;
        if (experience < LEVELS[middle])
            high = middle - 1;
        else if (experience > LEVELS[middle])
            low = middle + 1;
        else
            return middle + FIRST_LEVEL;
    }
    return low + (LEVELS[low] <= experience) + FIRST_LEVEL - 1;
}

// 0801361C
int32_t experience_left(const Member *m) {
    int level = member_level(m);
    return level >= LAST_LEVEL ? 0 : LEVELS[level + 1 - FIRST_LEVEL] - m->experience;
}

// 0801363E
int experience_bar(const Member *m, int scale) {
    if (m->experience >= LEVELS[LAST_LEVEL - FIRST_LEVEL])
        return scale;
    const uint32_t *level = &LEVELS[member_level(m) - FIRST_LEVEL];
    return DIVIDE(level[1] - level[0], (m->experience - level[0]) * scale);
}

// 08013678
void level_up(Member *m, int from, int to) {
    const Growth *g = &GROWTH[FORM_OF(m)->member];
    for (int i = from; i < to; i++) {
        uint32_t hp_roll = RANDOM_BELOW(256), hp_ratio_roll = RANDOM_BELOW(256);
        uint32_t ep_roll = RANDOM_BELOW(256), ep_ratio_roll = RANDOM_BELOW(256);
        uint32_t hp = m->max_hp + (((g->hp.spread * hp_roll >> 8) + g->hp.least) >> 16);
        hp += hp * ((g->hp_ratio.spread * hp_ratio_roll >> 8) + g->hp_ratio.least) >> 16;
        STORE(m->hp, hp);
        STORE(m->max_hp, hp);
        uint32_t ep = m->max_ep + ((g->ep.spread * ep_roll + g->ep.least) >> 16);
        ep += ep * ((g->ep_ratio.spread * ep_ratio_roll >> 8) + g->ep_ratio.least) >> 16;
        STORE(m->ep, ep);
        STORE(m->max_ep, ep);
    }
    STORE(m->points, m->points + 3 * (to - from));
}

// 0801375E
void fuse_members(Member *m, const Member *a, const Member *b, int number) {
    m->fusion = FORM_OF(a)->member + (FORM_OF(b)->member << 4) + (number << 8);
    PARTY->roster[FORM_OF(m)->member].flags |= 1;
    FUSED(max_hp);
    FUSED(hp);
    FUSED(max_ep);
    FUSED(ep);
    STORE(m->experience, (a->experience + b->experience) >> 1);
    for (int i = 0; i < 4; i++)
        STORE(m->base[i], ((a->base[i] + b->base[i]) >> 1) + (i == 3 ? 16 : 10));
    for (int i = 0; i < 4; i++)
        m->equipment[i] = a->equipment[i] > b->equipment[i] ? a->equipment[i] : b->equipment[i];
}

// 08013914
int gain_experience(Member *m, int amount) {
    if (!m->hp)
        return 0;
    if (!(FORM_OF(m)->flags & FORM_LEARNS))
        return 0;
    if (FORM_OF(m)->flags & FORM_FUSED) {
        int raised = gain_experience(&PARTY->roster[m->fusion & 15], amount);
        raised |= gain_experience(&PARTY->roster[m->fusion >> 4 & 15], amount);
        if (raised) {
            fuse_members(m, &PARTY->roster[m->fusion & 15], &PARTY->roster[m->fusion >> 4 & 15],
                         m->fusion >> 8);
            m->hp = m->max_hp;
            m->ep = m->max_ep;
            renew_focus(freeze_focus());
        }
        return raised;
    }
    int level = member_level(m);
    STORE(m->experience, m->experience + amount);
    if (level >= LAST_LEVEL || m->experience < LEVELS[level + 1 - FIRST_LEVEL])
        return 0;
    level_up(m, level, member_level(m));
    int frozen = freeze_focus();
    int active = PARTY->active;
    PARTY->active = FORM_OF(m)->member;
    run_dialogue(LEVEL_UP_SCRIPT, 0);
    PARTY->active = active;
    renew_focus(frozen);
    return 1;
}

// 08013A90
void learn_attack(Member *m, int attack) {
    m->attacks[m->attack_count] = attack;
    AttackLevel *l = &m->levels[m->attack_count];
    STORE(l->first, 0);
    STORE(l->level, 0);
    m->attack_count++;
}

// 08013ABA
void forget_attack(Member *m, int attack) {
    for (int i = 0; i < m->attack_count; i++) {
        if (m->attacks[i] != attack)
            continue;
        m->attack_count--;
        for (int j = i; j < m->attack_count; j++) {
            m->attacks[j] = m->attacks[j + 1];
            m->levels[j].first = m->levels[j + 1].first;
            m->levels[j].level = m->levels[j + 1].level;
        }
        if (m->selected >= m->attack_count)
            m->selected = 0;
    }
}

// 08013B12
void replace_attack(Member *m, int from, int to) {
    int count = m->attack_count;
    for (int i = 0; i < count; i++)
        if (m->attacks[i] == from) {
            m->attacks[i] = to;
            break;
        }
}

// 08013B34
int select_next_attack(Member *m) {
    if (!m->attack_count)
        return 0;
    m->selected++;
    if (m->selected >= m->attack_count)
        m->selected = 0;
    return 1;
}

// 08013B54
void set_attack_level(Member *m, int attack, int level) {
    int count = m->attack_count;
    for (int i = 0; i < count; i++)
        if (m->attacks[i] == attack) {
            STORE(m->levels[i].first, level);
            STORE(m->levels[i].level, level);
            return;
        }
    ASSERT_FAILED(MESSAGE_SET_LEVEL, 384);
}

// 08013BCC
int attack_level(const Member *m, int attack) {
    int count = m->attack_count;
    for (int i = 0; i < count; i++)
        if (m->attacks[i] == attack)
            return m->levels[i].level;
    ASSERT_FAILED(MESSAGE_GET_LEVEL, 397);
    return 0;
}

// 08013C02
void apply_item(Member *m, const Item *item) {
    for (int i = 0; i < 5; i++)
        BONUS->stats[i] += item->stats[i];
    BONUS->experience_rate += item->experience_rate;
    if (!item->program)
        return;
    m->dirty |= item->dirty;
    Program p;
    p.count = 0;
    p.loops = 0;
    EVALUATE(&p, item->program, 0);
}

// 08013C66
void refresh_member(Member *m) {
    Bonus *b = BONUS;
    b->stats[0] = m->base[0];
    b->stats[1] = m->base[1];
    b->stats[2] = m->base[2];
    b->stats[3] = m->base[2];
    b->stats[4] = m->base[3];
    b->experience_rate = 256;
    b->unknown6 = 256;
    b->reflected = 0;
    b->unknownA = 256;
    b->guard_share = 0x1000;
    b->cost_rate = 16;
    b->guard_cost = 16;
    b->rest_rate = 0x4000;
    b->regeneration = 0;
    b->critical = 0;
    STORE(b->shielded, 0);
    m->dirty = 0;
    for (int i = 0; i < 4; i++)
        apply_item(m, &ITEMS[m->equipment[i]]);
    APPLY_BOOST(PARTY, b);
    for (int i = 0; i < 5; i++)
        STORE(m->stats[i], b->stats[i] < 0 ? 0 : b->stats[i]);
    m->experience_rate = b->experience_rate;
    m->unknown5A = b->unknown6;
    m->reflected = b->reflected;
    m->unknown5E = b->unknownA;
    m->guard_share = b->guard_share;
    m->cost_rate = b->cost_rate;
    m->guard_cost = b->guard_cost;
    m->rest_rate = b->rest_rate;
    m->regeneration = b->regeneration;
    m->critical = b->critical;
    m->shielded = b->shielded;
}

// 08013DD6
void set_form_by_sheet(Member *m, int sheet) {
    for (int i = 0; i < FORM_COUNT; i++)
        if (FORMS[i].sheet == sheet) {
            m->form = i;
            return;
        }
    ASSERT_FAILED(MESSAGE_SHEET, 454);
}

// 08013E06
void rest_member(Member *m) {
    if (!m->fatigue)
        return;
    m->fatigue -= m->rest_rate >> 6;
    if (m->fatigue < 0)
        m->fatigue = 0;
}

// 08013E38
const Shadow *find_shadow(int width, int height) {
    for (int i = 0; i < 4; i++)
        if (SHADOWS[i].width == width && SHADOWS[i].height == height)
            return &SHADOWS[i];
    return 0;
}
