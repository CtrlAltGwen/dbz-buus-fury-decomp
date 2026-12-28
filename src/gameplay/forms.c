// Forms and transformations of the player.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Animation Animation;
typedef struct Effect Effect;

struct Animation {
    int32_t count; // +0
};
_Static_assert(sizeof(Animation) == 4, "Animation");

typedef struct {
    int8_t x, y;
} Anchor;
typedef Anchor AnchorRow[4];
typedef struct {
    int32_t x, y;
} Point;

// Status or movement: +0 enter, +4 move, +8 follow, +12 exit, +16 message 15, +24 question, +36
// end.
typedef struct {
    uintptr_t methods;
} State;

// Image fragment: a sprite.
typedef struct {
    int8_t dx;
    uint8_t dy;
    uint8_t width, height;
    uint32_t attributes;    // +4: attributes 0 and 1
    const uint32_t *pixels; // +8: null word then raw pixels, otherwise compressed
} Piece;

typedef struct {
    int32_t count;
    int8_t x, y;           // +4: image place in relation to the actor
    uint8_t width, height; // +6
    Piece pieces[];        // +8
} Image;

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

typedef struct {
    int32_t count;
    const Image *images[][4]; // +4: one image per direction
} AnimationA;

// A character's file.
typedef struct {
    uint8_t unknown0[2];
    uint16_t bytes;                      // +2: bytes of tiles
    const uint8_t *dictionary;           // +4
    uint8_t width, height;               // +8: ground right-of-way
    uint8_t shadow_width, shadow_height; // +10
    int8_t shadow_x, shadow_y;           // +12
    uint8_t pad14[2];
    Rect boxes[4];                   // +16: directional collision box
    const AnchorRow *const *anchors; // +80: one table per animation, or zero
    const AnimationA *animations[];  // +84
} Sheet;

// Tiles shared between several actors, counted per user.
typedef struct {
    uint8_t users, pad;
    uint16_t tile;
} SharedTile;

typedef struct {
    uint8_t width, height;
    uint16_t bytes;      // +2
    const void *pixels;  // +4
    SharedTile *tiles;   // +8
    uint32_t attributes; // +12
} Shadow;

// Number that floats over an actor; its fields are in src/gameplay/actor_paths.c.
typedef struct {
    uint8_t unknown0[20];
    int32_t value;
} Number;

struct Actor {
    uintptr_t methods; // +0
    int32_t bottom;    // +4: display order
    uint8_t flags;     // +8: bits 4 and 5 = priority
    uint8_t unknown9[3];
    uint16_t tile;                   // +12
    uint16_t tile_bytes;             // +14
    uint8_t direction;               // +16
    uint8_t frame;                   // +17
    uint16_t timer;                  // +18: images passed in the state
    State *state;                    // +20
    State *motion;                   // +24
    uint32_t kept_frame;             // +28: status set aside by freeze_actor
    uint32_t kept_timer;             // +32: status set aside by freeze_actor
    State *kept_state;               // +36
    const Animation *kept_animation; // +40
    const AnchorRow *kept_anchors;   // +44
    const Image *shown;              // +48: last image uploaded
    const uint8_t *dictionary;       // +52: dictionary used
    const uint8_t *remap;            // +56: color conversion requested
    const uint8_t *base_dictionary;  // +60
    uint8_t *buffer;                 // +64: uncompressed pixels
    const void *source;              // +68
    uint32_t bytes;                  // +72
    const AnchorRow *anchors;        // +76: attachment point by image and direction; x = 80: none
    const Animation *animation;      // +80
    const Image *current;            // +84
    const Sheet *sheet;              // +88
    const Shadow *shadow;            // +92
    int32_t visible;                 // +96
    int32_t shadow_visible;          // +100
    int32_t scale;                   // +104
    int32_t screen_x;                // +108
    int32_t screen_y;                // +112
    uint8_t mapped[256];             // +116
    union {
        uint16_t offset_x;     // +372
        int16_t offset_x_half; // +372: image shift
    };
    union {
        uint16_t offset_y;     // +374
        int16_t offset_y_half; // +374: image shift
    };
    int32_t shadow_dx;       // +376
    int32_t shadow_dy;       // +380
    int32_t rotation;        // +384
    int32_t shadow_screen_x; // +388
    int32_t shadow_screen_y; // +392
    Effect *effect;          // +396
    Actor *effect_owner;     // +400
    uint8_t unknown404[4];
    int32_t index;    // +408: number in the map, -1 without number
    uint8_t width;    // +412: ground right-of-way
    uint8_t height;   // +413: ground right-of-way
    uint8_t center_x; // +414
    uint8_t center_y; // +415
    union {
        Point place; // +416: in 1/256 of pixel
        struct {
            int32_t x; // +416: position in 1/256 pixel
            int32_t y; // +420: position in 1/256 of pixel
        };
    };
    int32_t z;               // +424: position in 1/256 of pixel
    uint32_t angle;          // +428
    uint16_t strength;       // +432
    uint16_t power;          // +434
    uint16_t defense;        // +436
    uint16_t energy_defense; // +438
    uint8_t blow_share;      // +440: share of damage sustained, 80 = whole
    uint8_t energy_share;    // +441: share of damage sustained, 80 = total
    uint8_t unknown442[2];
    int32_t critical;    // +444: chance of criticism added
    int32_t guard_share; // +448: part of 65536 in custody
    int32_t reflected;   // +452: part returned, out of 256
    int32_t guarding;    // +456
    int32_t vulnerable;  // +460
    int32_t neutral;     // +464
    int32_t hit_time;    // +468
    Number *hit_number;  // +472
    int32_t heal_time;   // +476
    Number *heal_number; // +480
    int32_t step;        // +484: combat stage, laid and compared by rules
    int32_t mark1;       // +488: clock at creation
    int32_t mark2;       // +492: clock at creation
    Actor *followers;    // +496
    Actor *leader;       // +500
    Actor *next;         // +504: followers of the same leader
    Actor *previous;     // +508: followers of the same leader
    uint8_t unknown512[4];
    int32_t unknown204; // +516
    Point home;         // +520: place before a disappearance
    int32_t mark;       // +528: time noted
    int32_t context[4]; // +532: variables specific to the game's programs
};
_Static_assert(sizeof(Actor) == 548, "Actor");

typedef struct {
    int16_t current, maximum;
} Gauge;

// Player: Only the speeds serve here.
typedef struct {
    Actor actor;
    uint8_t unknown224[20];
    int32_t walk_speed, dash_speed; // +238
} Player;

typedef struct {
    uint8_t unknown0[3];
    uint8_t number;    // +3: character number
    int32_t unknown4;  // +4: decrease as long as the form is not a transformation
    int32_t countdown; // +8: images before ON_COUNTDOWN, -1: never
    uint8_t unknown12[7];
    uint8_t dirty; // +13: bit 0, characteristics to be recalculated
    uint8_t form;  // +14
    uint8_t unknown15;
    Gauge health, ki;           // +16, +1A
    uint16_t reserve, reserve2; // +1E, +20: empty during transformation
    uint8_t unknown22[42];
    uint16_t strength, power, defense, energy_defense, speed; // +4C
    uint8_t unknown56[2];
    int16_t experience_rate; // +58: out of 256
    uint16_t unknown5A;
    int16_t reflected;                // +5C
    uint16_t unknown5E, guard_share;  // +60
    uint16_t unknown62, regeneration; // +64: life rendered by image, out of 256
    int8_t critical;                  // +66: also changes speed
    uint8_t protected;                // +67
} Member;

typedef struct {
    uint8_t active;
    uint8_t unknown1[0x4F7];
    Member roster[9]; // +4F8
} Party;

typedef struct {
    uint8_t flags, unknown1[23];
} Form; // bits 0 and 1: transformed shape

// Player form: object with +0 setting the features and +8 passing an image.
typedef struct {
    uintptr_t methods;
    uint32_t unknown4;
    uint32_t regeneration; // +8: stay on 256
    union {
        uint32_t recovery;
        int32_t remaining;
    };                 // +12: remains on 65536, or remaining images
    int32_t countdown; // +16: images before ON_COUNTDOWN
    uint32_t drain;    // +20: stays on 65536
} FormTimer;

// The game program assessor (range 004,000), placed on the caller's stack.
typedef struct {
    int32_t count, stack[16], loops; // +44
    int32_t unknown48[9];
} Program;

typedef int (*Int1)(void *);
typedef void (*SetNumber)(Actor *, int);
typedef int (*AskNumber)(Actor *, int);
typedef void (*Void1)(void *);
typedef void (*Void2)(void *, void *);

typedef struct {
    uint8_t unknown0[4];
    const uint8_t *dictionary; // +4: colours
    uint8_t unknown8[76];
    const Animation *animations[]; // +54
} SheetB;

// Forms: same beginning, then meters according to class.
typedef struct {
    uintptr_t methods;
    void *factory;
    int32_t regeneration, remaining;
} Form4;

typedef struct {
    uintptr_t methods;
    void *factory;
    int32_t regeneration, recovery, countdown;
} Form5;
typedef struct {
    uintptr_t methods;
    void *factory;
    int32_t regeneration, recovery, countdown, drain;
} Form6;
typedef struct {
    uintptr_t methods;
    void *factory;
    int32_t regeneration, recovery, countdown, drain, unknown18;
} Form7;
#define METHOD(object, offset)                                                                     \
    (*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset)))
#define ASK(object, offset) ((Int1)METHOD(object, offset))(object)
#define CHANGE_STATE(a, n) ((SetNumber)METHOD(a, 40))(a, n)
#define IN_STATE(a, n) ((AskNumber)METHOD(a, 52))(a, n)
#define MEMBER(a) ((Member * (*)(Actor *)) METHOD(a, 128))(a)
#define PARTY ((Party *)RAM_game)
#define SOUND RAM_sound
#define STANDING ((State *)RAM_idle_001b0c)
#define FORM_SOUND DATA_form_sound
#define FORMS ((const Form *)DATA_forms)
#define ON_COUNTDOWN ((const void *)DATA_on_countdown) // receives character number
#define refresh_member ((void (*)(Member *))(ROM_refresh_member | 1))
#define rest_member ((void (*)(Member *))(ROM_rest_member | 1))
#define evaluate_command                                                                           \
    ((Program * (*)(Program *, const void *, int32_t *))(ROM_evaluate_command | 1))
#define play_effect ((void (*)(uintptr_t, uintptr_t, int, int))(ROM_play_effect | 1))
#define stop_effect ((void (*)(uintptr_t, uintptr_t))(ROM_stop_effect | 1))
#define divide ((int (*)(int, int))(ROM_divide | 1))
#define SEPARATE __attribute__((no_icf)) // keeps his own address despite an identical body
#define INLINE static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Method of an object: the table contains movements relative to its beginning.
#define METHOD_B(type, object, offset)                                                             \
    ((type)(*(const uintptr_t *)(object) +                                                         \
            *(const uintptr_t *)(*(const uintptr_t *)(object) + (offset))))

#define ALLOCATE(size) CALL(void *(*)(unsigned), ROM_allocate_block)(size)
#define RELEASE(o) CALL(Void1, ROM_free_block)(o)
void apply_member(Player *p, const Member *m);

INLINE void refill(Gauge *g, int amount) {
    if (g->current + amount > g->maximum)
        g->current = g->maximum;
    else
        g->current += amount;
}

INLINE Member *start_form(Player *p) {
    Member *m = MEMBER(&p->actor);
    refresh_member(m);
    apply_member(p, m);
    return m;
}

INLINE void strengthen(Player *p, int stats, int speed) {
    start_form(p);
    p->actor.strength += stats;
    p->actor.power += stats;
    p->actor.defense += stats;
    p->actor.energy_defense += stats;
    p->walk_speed += speed;
    p->dash_speed += speed;
}

INLINE void expire(FormTimer *s, Actor *a, int state) {
    if (--s->remaining < 0 && !IN_STATE(a, state))
        CHANGE_STATE(a, state);
}

// 0800E074
void apply_member(Player *p, const Member *m) {
    Actor *a = &p->actor;
    a->strength = m->strength;
    a->power = m->power;
    a->defense = m->defense;
    a->energy_defense = m->energy_defense;
    a->blow_share = 128;
    a->energy_share = 128;
    a->guard_share = m->guard_share;
    a->reflected = m->reflected;
    a->vulnerable = !m->protected;
    p->walk_speed = m->speed * 5 + 102;
    p->dash_speed = p->walk_speed + 320;
    a->critical = m->critical * 656;
}

// 0800E0F0
void *form_object(void) { return (void *)RAM_idle_state; }

// 0800E0F4
void regenerate(FormTimer *s, Actor *a) {
    Member *m = MEMBER(a);
    if (!m->health.current)
        return;
    s->regeneration += m->regeneration;
    if (!(s->regeneration >> 8))
        return;
    refill(&m->health, (int32_t)s->regeneration >> 8);
    s->regeneration &= 255;
    if (m->dirty & 1)
        refresh_member(m);
}

// 0800E15C
void count_down(FormTimer *s, Actor *a) {
    (void)s;
    Program program;
    int32_t values[4];
    Member *m = MEMBER(a);
    if (m->countdown > 0)
        --m->countdown;
    if (!m->health.current || m->countdown)
        return;
    values[0] = MEMBER(a)->number;
    evaluate_command(&program, ON_COUNTDOWN, values);
}

// 0800E1AE
void begin_plain_form(FormTimer *s, Player *p) {
    (void)s;
    start_form(p);
}

// 0800E1D0
void tick_form(FormTimer *s, Actor *a) {
    regenerate(s, a);
    Member *m = MEMBER(a);
    if (!(FORMS[m->form].flags & 3))
        rest_member(&PARTY->roster[PARTY->active]);
    s->recovery += 110;
    if (!(s->recovery >> 16))
        return;
    refill(&m->ki, m->ki.maximum * 1966 >> 16);
    for (int i = 0; i < 9; ++i) {
        if (PARTY->active == i)
            continue;
        Member *other = &PARTY->roster[i];
        refill(&other->ki, other->ki.maximum * 3277 >> 16);
        refill(&other->health, other->health.maximum * 3277 >> 16);
    }
    s->recovery &= 0xFFFF;
}

// 0800E2F2
SEPARATE void begin_boost_e2f2(FormTimer *s, Player *p) {
    (void)s;
    strengthen(p, 5, 128);
}

// 0800E344
SEPARATE void begin_boost_e344(FormTimer *s, Player *p) {
    (void)s;
    strengthen(p, 5, 128);
}

// 0800E3B0
SEPARATE void tick_form_e3b0(FormTimer *s, Actor *a) { tick_form(s, a); }

// 0800E3B2
void play_form_sound(void) { play_effect(SOUND + 0x5C4, FORM_SOUND, 64, 0); }

// 0800E3CE
void stop_form_sound(void) { stop_effect(SOUND + 0x5C4, FORM_SOUND); }

// 0800E3E6
void tick_drain_form(FormTimer *s, Actor *a) {
    tick_form(s, a);
    if (!ASK(a->state, 24) || IN_STATE(a, 10))
        return;
    s->drain += 3277;
    if (!(s->drain >> 16))
        return;
    Member *m = MEMBER(a);
    if (m->reserve)
        --m->reserve;
    else if (m->health.current)
        CHANGE_STATE(a, 24);
    s->drain &= 0xFFFF;
}

// 0800E470
void begin_boost_e470(FormTimer *s, Player *p) {
    (void)s;
    strengthen(p, 15, 192);
}

// 0800E4C2
SEPARATE void tick_form_e4c2(FormTimer *s, Actor *a) { tick_form(s, a); }

// 0800E4C4
void tick_fast_drain_form(FormTimer *s, Actor *a) {
    tick_form(s, a);
    if (!ASK(a->state, 24))
        return;
    Member *m = MEMBER(a);
    s->drain += m->ki.maximum * 22 + 13107;
    if (!(s->drain >> 16))
        return;
    int spent = (int32_t)s->drain >> 16;
    if (m->reserve2 > spent) {
        m->reserve2 -= spent;
    } else if (m->health.current) {
        m->reserve2 = 0;
        CHANGE_STATE(a, 24);
    }
    s->drain &= 0xFFFF;
}

// 0800E550
void begin_slow_form(FormTimer *s, Player *p) {
    (void)s;
    start_form(p);
    p->walk_speed = divide(4, p->walk_speed);
    p->dash_speed = divide(4, p->dash_speed);
}

// 0800E592
void tick_slow_form(FormTimer *s, Actor *a) { expire(s, a, 23); }

// 0800E5C0
void begin_quick_form(FormTimer *s, Player *p) {
    (void)s;
    start_form(p);
    p->walk_speed += 64;
    p->dash_speed += 64;
}

// 0800E5F4
void tick_quick_form(FormTimer *s, Actor *a) { expire(s, a, 24); }

// 0800E638
void tick_timed_form(FormTimer *s, Actor *a) {
    Program program;
    int32_t values[4];
    tick_form(s, a);
    if (--s->countdown >= 0)
        return;
    values[0] = MEMBER(a)->number;
    evaluate_command(&program, ON_COUNTDOWN, values);
}

// 0800E66E
State *standing_state(void) { return STANDING; }

// 0800E672
void tick_counted_form(FormTimer *s, Actor *a) {
    tick_form(s, a);
    count_down(s, a);
}

// 0800E686.
void tick_counted_drain_form(FormTimer *s, Actor *a) {
    tick_drain_form(s, a);
    count_down(s, a);
}

// 0800E69A.
void tick_counted_fast_drain_form(FormTimer *s, Actor *a) {
    tick_fast_drain_form(s, a);
    count_down(s, a);
}

// 0804EEAC
void *create_counted_form(void *factory) {
    Form5 *f = ALLOCATE(sizeof *f);
    if (f)
        *f = (Form5){TABLE_CountedForm, factory, 0, 0, 0};
    return f;
}

// 0804EED0
void *create_form_c474(void *factory) {
    return CALL(void *(*)(void *, void *), ROM_create_plain_form)(0, factory);
}

// 0804EEDC
void *create_form_cd8c(void *factory) {
    Form4 *f = ALLOCATE(sizeof *f);
    if (f)
        *f = (Form4){TABLE_FirstBoostForm, factory, 0, 0};
    return f;
}

// 0804EEFC
void *create_drain_form(void *factory) {
    Form6 *f = ALLOCATE(sizeof *f);
    if (f)
        *f = (Form6){TABLE_DrainForm, factory, 0, 0, 0, 0};
    return f;
}

// 0804EF20
void *create_timed_form(void *factory) {
    Form5 *f = ALLOCATE(sizeof *f);
    if (f)
        *f = (Form5){TABLE_TimedForm, factory, 0, 0, 300};
    return f;
}

// 0804EF48
void *create_fast_drain_form(void *factory) {
    Form6 *f = ALLOCATE(sizeof *f);
    if (f)
        *f = (Form6){TABLE_FastDrainForm, factory, 0, 0, 0, 0};
    return f;
}

// 0804EF6C
void *create_form_df3c(void *factory) {
    Form5 *f = ALLOCATE(sizeof *f);
    if (f)
        *f = (Form5){TABLE_SecondBoostForm, factory, 0, 0, 0};
    return f;
}

// 0804EF90
void *create_form_e054(void *factory) {
    Form5 *f = ALLOCATE(sizeof *f);
    if (f)
        *f = (Form5){TABLE_ThirdBoostForm, factory, 0, 0, 0};
    return f;
}

// 0804EFB4
void *create_counted_drain_form(void *factory) {
    Form7 *f = ALLOCATE(sizeof *f);
    if (f)
        *f = (Form7){TABLE_CountedDrainForm, factory, 0, 0, 0, 0, 0};
    return f;
}

// 0804EFDC
void *create_counted_fast_drain_form(void *factory) {
    Form7 *f = ALLOCATE(sizeof *f);
    if (f)
        *f = (Form7){TABLE_CountedFastDrainForm, factory, 0, 0, 0, 0, 0};
    return f;
}

// 0804F004
void *create_quick_form(void *factory) {
    Form4 *f = ALLOCATE(sizeof *f);
    if (f) {
        f->regeneration = 0;
        f->factory = factory;
        f->methods = TABLE_QuickForm;
        f->remaining = CALL(int (*)(int), ROM_random_below)(120) + 240;
    }
    return f;
}

// 0804F034
void *create_slow_form(void *factory) {
    Form4 *f = ALLOCATE(sizeof *f);
    if (f) {
        f->regeneration = 0;
        f->factory = factory;
        f->methods = TABLE_SlowForm;
        f->remaining = CALL(int (*)(int), ROM_random_below)(180) + 120;
    }
    return f;
}

// 0804F554
void stop_form_sound_nothing(void) {}

// 0804F58C
void delete_form(void *o) { RELEASE(o); }

// 0804FCFC
void restart_form(void *f, Actor *a) { METHOD_B(Void2, f, 0)(f, a); }
