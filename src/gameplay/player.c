// Movement, flight, guarding and damage handling.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Form Form;
typedef struct Hit Hit;
typedef struct Sheet Sheet;
typedef struct Strike Strike;

struct Sheet {
    uint32_t words[2]; // +0
    uint8_t width;     // +8: size displayed, to center view in perspective
    uint8_t height;    // +9: size displayed, to center the view in perspective
    uint8_t more[2];   // +10
    int8_t shadow_dx;  // +12
    int8_t shadow_dy;  // +13
    uint8_t unknown14[2];
};
_Static_assert(sizeof(Sheet) == 16, "Sheet");

typedef struct {
    uintptr_t methods;
} Object;

// Behavior of the form (+556 player): +0 input, +4 output, +8 image, +12 message 26.
struct Form {
    union {
        uintptr_t methods; // +0
        uint8_t flags;     // +0: FORM_...
    };
    Object *style; // +4: +4, +8 methods (stopping) and +12 (rest state)
    uint8_t unknown8[4];
    uint8_t member; // +12: character number
    uint8_t unknown13[1];
    uint16_t sheet;   // +14: number of his graphic sheet
    uint8_t faces[7]; // +16: portraits according to mood; +17: form of withdrawal
    uint8_t reverted; // +23: portraits according to mood ; +17: form of withdrawal
};
_Static_assert(sizeof(Form) == 24, "Form");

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
    uint8_t width, height;
} Shadow;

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

// Copy operation.
struct Hit {
    uint8_t direction; // +0
    uint8_t unknown1[3];
    int32_t strength;         // +4
    const uint8_t *technique; // +8
    Actor *attacker;          // +12
    int32_t critical;         // +16
    int32_t raw;              // +20
    int32_t damage;           // +24: in 1/1024
};
_Static_assert(sizeof(Hit) == 28, "Hit");

typedef struct {
    int32_t left, top, right, bottom;
} Rect;

struct Strike {
    uint8_t kind; // +0
    uint8_t unknown1[3];
    Rect area; // +4
    Hit hit;   // +20
};
_Static_assert(sizeof(Strike) == 48, "Strike");

typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int16_t x, y;
} Point16;

// Playable or enemy character: 104 bytes.
typedef struct {
    uint8_t unknown0[3];
    uint8_t base; // +3: number of the starting character when it is transformed
    uint8_t unknown4[15];
    uint8_t on_screen; // +19: bit 0, its bar is displayed
    uint8_t kind;      // +20: index in KINDS
    uint8_t unknown21;
    int16_t hp, hp_max; // +22, +24
    int16_t unknown26[2];
    int16_t unknown30, unknown32; // +30, +32: reset by revert_member
    uint8_t unknown34[70];
} Character;

// Form of a character: 24 bytes.
typedef struct {
    uint8_t flags; // bit 5: 0801070E makes the starting character; bit 6: form of folding in +23
    uint8_t unknown1[7];
    void *factory; // +8
    uint16_t unknown12;
    uint16_t sheet;              // +14
    uint8_t portraits[6];        // +16: according to mood
    uint8_t unknown22, reverted; // +22, +23
} Kind;

typedef struct {
    uint8_t active, unknown1[0x4db];
    int32_t unknown4dc; // +0x4DC
    uint8_t unknown4e0[24];
    Character roster[]; // +0x4F8
} Party;

typedef struct {
    Actor actor;
    Character character; // +576
} Companion;

typedef struct {
    int32_t x, y, radius;
    Hit hit; // +12
} Blast;

// Card displayed.
typedef struct {
    int32_t x, y, unknown8;
    int32_t angle; // +12: 1/1024 step, 256 step per turn
    uint32_t unknown16[2];
    Rect view;                  // +24
    int32_t camera_x, camera_y; // +40
    uint32_t unknown48[24];
    int32_t perspective; // +144: Flight view
} Map;

typedef void (*Void1)(void *);
typedef void (*Void2)(void *, void *);
typedef int (*Int1)(void *);
typedef int (*Int2)(void *, void *);

// Status without other data than its number.
typedef struct {
    uintptr_t methods;
    uint8_t number;
} SimpleState;

// Flight condition, 16 bytes.
typedef struct {
    uintptr_t methods;
    int32_t reversed;    // +4: reverse
    int32_t speed, turn; // +8, +12
} Flight;

typedef struct {
    int32_t count;
    void *items[128];
} List;

typedef struct {
    int32_t count;
    void *items[32];
} ShortList;

// Meter object: +4 ready, +8 destruction, +12 action.
typedef struct {
    uintptr_t methods;
    int32_t left;
} Timed;

// Tile range, in blocks of 64 bytes; 255 = none.
typedef struct {
    uint8_t used, pad;
    uint16_t start, size;   // +2, +4
    uint8_t after, before;  // +6, +7
    uint8_t next, previous; // +8, +9
} Range;

#define RANGES 138

typedef struct Manager {
    uint8_t free, unused, pad2[2];
    List actors;           // +4
    List drawn;            // +0x208
    List waiting;          // +0x40C: actors who have returned their tiles
    ShortList timed;       // +0x610
    Range ranges[RANGES];  // +0x694
    struct Manager *saved; // +0xBF8
    void *saved_sounds;    // +0xBFC
    uint8_t owner[512];    // +0xC00
} Manager;

typedef void (*SetNumber)(void *, int);
typedef struct {
    int16_t left, top, right, bottom;
} __attribute__((aligned(4))) Rect16;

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

// Energy attack.
typedef struct {
    uint32_t unknown0[4];
    int (*usable)(const Member *);        // +10
    void (*start)(Member *, void *actor); // +14
} EnergyAttack;

typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;

typedef struct {
    uint8_t count; // number of animations
    uint8_t unknown1[0x53];
    const void *animations[]; // +54
} SheetA;

typedef struct {
    uintptr_t methods;
    uint8_t unknown4[12];
    uint8_t direction, frame; // +010
    uint16_t timer;           // +012
    void *state;              // +014
    uint8_t unknown18[0x40];
    const SheetA *sheet; // +058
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
} ActorA;

typedef struct {
    uintptr_t methods;
    int32_t still;
} IdleState; // +4: images without doing anything
typedef struct {
    uintptr_t methods;
    uint8_t number;
} StunState;

// Shield of the guard, created by 0801DFE0.
typedef struct {
    uint8_t unknown0[0x40];
    int32_t size, held; // +40: 0 folded, deployed from 24 ; +44: keys still held
} Shield;

typedef struct {
    uintptr_t methods;
    int32_t cost;   // +4: remaining energy spent, out of 65536
    Shield *shield; // +8: or zero
} GuardState;

typedef struct {
    uint8_t direction, pad[3];
    int32_t scale;
    const void *attack;
    ActorA *source;
    int32_t critical, raw, damage;
} HitA;

typedef struct {
    uint8_t kind, pad[3]; // message 0; 1: Targets enemies
    Rect area;            // +4
    HitA hit;             // +20
    ActorA *owner;        // +48
} StrikeA;

typedef struct {
    Rect area;
    ActorA *actor;
} Greeting; // message 3: Speak, Actuate

// This triggers an area: +4 trigger(zone, actor), +8 condition(zone, actor), +12 actor occupies
// it.
typedef struct {
    uintptr_t methods;
} Source;

typedef struct {
    uintptr_t methods; // +0 destroy, +8 visible as target, +12 to keep
    Rect16 area;       // +4: in pixels
    Source *source;    // +0C
} Zone;

typedef struct {
    int32_t count;
    Zone *zones[48];
    int32_t checks, changes, running, enabled; // +C4: checks and exchange, counters
} ZoneList;

typedef struct {
    uint8_t unknown0[0x18];
    Rect view;
} Display;
typedef struct {
    uint8_t unknown0[12];
    int32_t fights;
} MapState; // +0C: 0, the blows are prohibited
#define CALL(type, address) ((type)(address))
#define MAP ((Map *)RAM_display)
#define KEYS (((const volatile uint16_t *)RAM_input)[1])
#define PARTY ((Party *)RAM_game)
#define KINDS ((const Kind *)DATA_forms)
#define ACTIVE (&PARTY->roster[PARTY->active])
#define FOCUS (*(Actor **)RAM_player)
#define INVINCIBLE (*(const int32_t *)RAM_invincible)
#define DEFAULT_HIT_HANDLER ((Object *)RAM_default_hit_handler)
#define IDLE ((void *)RAM_idle_001b0c)
#define STATES ((Object *const *)DATA_states_07273c)
#define STEPS ((const Point *)DATA_steps)
#define SINE ((const int32_t *)DATA_sine)
#define ALLOC(size) CALL(void *(*)(unsigned), ROM_allocate_block | 1)(size)
#define FREE(block) CALL(Void1, ROM_free_block | 1)(block)
#define COPY(to, from, bytes)                                                                      \
    CALL(void (*)(void *, const void *, unsigned), ROM_copy_block | 1)(to, from, bytes)
#define RANDOM_BELOW(n) CALL(int (*)(int), ROM_random_below | 1)(n)
#define ANIMATE(a, n) CALL(void (*)(Actor *, int), ROM_set_animation | 1)(a, n)
#define ANIMATED(a, n) CALL(int (*)(const Actor *, int), ROM_shows_state | 1)(a, n)
#define SET_STATE(a, state) CALL(Void2, ROM_set_actor_state | 1)(a, state)
#define SET_SHEET(a, sheet) CALL(void (*)(Actor *, const Sheet *), ROM_change_sheet | 1)(a, sheet)
#define TICK_ACTOR(a) CALL(Void1, ROM_tick_base_actor | 1)(a)
#define ACTOR_BOUNDS(out, a) CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds | 1)(out, a)
#define HIT_BOX(out, a) CALL(void (*)(Rect *, const Actor *), ROM_hit_box | 1)(out, a)
#define ROLL_DAMAGE(a, hit) CALL(void (*)(Actor *, Hit *), ROM_roll_damage | 1)(a, hit)
#define FORM_LOAD(kind) CALL(void (*)(const Kind *), ROM_load_form | 1)(kind)
#define FORM_UNLOAD(kind) CALL(void (*)(const Kind *), ROM_unload_form | 1)(kind)
#define FORM_SHEET(kind) CALL(const Sheet *(*)(const Kind *), ROM_form_sheet | 1)(kind)
#define FORM_CREATE(kind) CALL(Form *(*)(const Kind *), ROM_create_form | 1)(kind)
#define SHOW_HEALTH(c) CALL(void (*)(const Character *), ROM_refresh_member | 1)(c)
#define MANAGER ((Manager *)RAM_actors)
#define VERSUS_ROUNDS                                                                              \
    (*(const int32_t *)RAM_versus_rounds)                  // number of sleeves selected at the Dojo
#define VERSUS_SCORES ((const uint8_t *)RAM_versus_scores) // wins, then lost
#define DROP_POINT ((Point *)RAM_event_point)
#define DROP_SPEED ((Point *)RAM_event_speed)
#define ALWAYS static inline __attribute__((always_inline))
#define CALL_B(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, slot)                                                                 \
    ((type)(*(uintptr_t *)(object) + *(uintptr_t *)(*(uintptr_t *)(object) + (slot))))

#define FORM_REVERTS 64
#define KEY_A 1
#define KEY_B 2
#define KEY_RIGHT 16
#define KEY_LEFT 32
#define KEY_UP 64
#define KEY_DOWN 128
#define KEY_ARROWS 0xf0
#define KEY_R 256
enum { DOWN, UP, LEFT, RIGHT }; // direction of an actor
#define ACTORS ((void *)RAM_actors)
#define DISPLAY ((Display *)RAM_display)
#define MAP_STATE ((const MapState *)RAM_map_state)
#define ZONES ((ZoneList *)RAM_zones)
#define CLOCK (*(const uint32_t *)RAM_clock)
#define FORMS ((const Form *)DATA_forms)
#define FORM_OF(m) (&FORMS[(m)->form])
#define SOUNDS ((const uint8_t(*)[12])DATA_sound)
#define DIRECTIONS ((const Point *)DATA_directions_07268c) // one step in each direction
#define PUSHES ((const Point *)DATA_pushes)                // 128 in each direction
#define TALK_AREAS ((const Rect *)DATA_talk_areas)         // in front of the actor, by direction
#define PUNCH_AREAS ((const Rect *)DATA_punch_areas_3c344c)
#define TURNS ((const uint8_t(*)[4])DATA_turns) // [arrows][former direction]
#define PUNCH ((const void *)DATA_touch_attack)
#define ALLOCATE(bytes) CALL_B(void *(*)(unsigned), ROM_allocate_block)(bytes)

#define PLAY(sound, volume)                                                                        \
    CALL_B(void (*)(uintptr_t, const void *, int, int), ROM_play_effect)                           \
    (RAM_sound + 0x5c4, SOUNDS[sound], volume, 0)

#define APPEND_ACTOR(a) CALL_B(Void2, ROM_append_actor)(ACTORS, a)
#define REMOVE_ACTOR(a) CALL_B(Void2, ROM_remove_actor)(ACTORS, a)
#define BROADCAST(n, argument)                                                                     \
    CALL_B(int (*)(void *, int, void *), ROM_broadcast_event)(ACTORS, n, argument)
#define FIRST_RESPONSE(n, argument)                                                                \
    CALL_B(int (*)(void *, int, void *), ROM_first_response)(ACTORS, n, argument)
#define SHAKE_CAMERA(images, strength)                                                             \
    CALL_B(void (*)(int, int), ROM_start_camera_shake)(images, strength)
#define TRANSLATE_RECT(to, area, by)                                                               \
    CALL_B(void (*)(Rect *, const Rect *, const Point *), ROM_translate_rect)(to, area, by)
#define CAN_STAND(place, box)                                                                      \
    CALL_B(int (*)(Display *, const Point *, const uint8_t *), ROM_can_stand)(DISPLAY, place, box)
#define BOX_CLEAR(place, box)                                                                      \
    CALL_B(int (*)(Display *, const Point *, const uint8_t *), ROM_box_clear_first)                \
    (DISPLAY, place, box)
#define BEGIN_STATE(s, a) CALL_B(Void2, ROM_enter_plain_state)(s, a)
#define TICK_ANIMATION(s, a) CALL_B(Void2, ROM_tick_loop)(s, a)
#define BEGIN_REST(s, a) CALL_B(Void2, ROM_enter_waiting)(s, a)
#define SET_ANIMATION(a, n) CALL_B(SetNumber, ROM_set_animation)(a, n)
#define UNLOAD_FORM(form) CALL_B(void (*)(const Form *), ROM_unload_form)(form)
#define CREATE_SHIELD(self, a) CALL_B(Shield *(*)(void *, ActorA *), ROM_create_shield)(self, a)
#define MEMBER_OF(a) METHOD(Member *(*)(void *), a, 0x80)(a)
#define KEYS_OF(a) METHOD(const Keys *(*)(void *), a, 0x84)(a)
#define ENTER_STATE(a, n) METHOD(SetNumber, a, 0x28)(a, n)
uintptr_t box_message(Actor *a, int kind, void *argument);
const EnergyAttack *known_attack(const Member *m, int slot);
const EnergyAttack *known_attack(const Member *m, int slot);
void spend_energy(Member *m, int amount);
void spend_energy(Member *m, int amount);
int zone_wants_actor(const ZoneList *list, ActorA *a);
void use_attack(ActorA *a);
void act(ActorA *a);
void try_move(ActorA *a, const Point *to, int slides);

static inline uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const int32_t *)(table + offset);
}

static inline Character *character_of(Actor *a) {
    return CALL(Character * (*)(Actor *), method(a, 128))(a);
}

static inline int overlaps(const Rect *a, const Rect *b) {
    return a->left < b->right && b->left < a->right && a->top < b->bottom && b->top < a->bottom;
}

static inline void *simple_state(uintptr_t methods, int number) {
    SimpleState *s = ALLOC(8);
    if (s) {
        s->number = number;
        s->methods = methods;
    }
    return s;
}

static inline void fly(Actor *a) {
    Flight *f = ALLOC(sizeof(Flight));
    if (f) {
        f->methods = TABLE_FlightState;
        f->speed = 0;
        f->turn = 0;
        f->reversed = 0;
    }
    SET_STATE(a, f);
}

static inline void enter_form(Actor *a, const Character *c) {
    Form *form = FORM_CREATE(&KINDS[c->kind]);
    a->form = form;
    CALL(Void2, method(form, 0))(form, a);
}

static inline void leave_form(Actor *a) { CALL(Void2, method(a->form, 4))(a->form, a); }

// Deaths common to both strike managers.
static inline void fall(Actor *a) {
    a->vulnerable = 0;
    void *state = simple_state(TABLE_FallState, 5);
    ANIMATE(a, 17);
    SET_STATE(a, state);
}

static inline void hurt(Actor *a, Hit *hit) {
    ROLL_DAMAGE(a, hit);
    CALL(void (*)(Actor *, Hit *), method(a, 88))(a, hit);
}

// The explosion touches if the point of the box nearest the center is within the radius.
static inline int in_blast(Actor *a, const Blast *b) {
    Rect box;
    HIT_BOX(&box, a);
    int32_t x = b->x, y = b->y;
    if (x < box.left)
        x = box.left;
    if (box.right < x)
        x = box.right;
    if (y < box.top)
        y = box.top;
    if (box.bottom < y)
        y = box.bottom;
    int32_t dx = b->x - x, dy = b->y - y;
    return dx * dx + dy * dy < b->radius * b->radius;
}

ALWAYS int near_edge(int pixels) { // less than 2 pixels d-a tile edge
    return (pixels & 7) < 2 || (pixels & 7) > 5;
}

ALWAYS void area_ahead(Rect *to, const Rect *areas, const ActorA *a) {
    Point p = {a->place.x >> 8, a->place.y >> 8};
    TRANSLATE_RECT(to, &areas[a->direction], &p);
}

ALWAYS int talk_ahead(ActorA *a) {
    Greeting greeting;
    area_ahead(&greeting.area, TALK_AREAS, a);
    greeting.actor = a;
    return FIRST_RESPONSE(3, &greeting);
}

ALWAYS void act_or_attack(ActorA *a) {
    if (KEYS_OF(a)->pressed & KEY_A)
        act(a);
    else if (KEYS_OF(a)->pressed & KEY_B)
        use_attack(a);
}

ALWAYS int guards(ActorA *a) { // R held, and the character has the image of guard (7)
    return KEYS_OF(a)->held & KEY_R && a->sheet->count > 7 && a->sheet->animations[7];
}

ALWAYS void begin_guard(ActorA *a) {
    GuardState *s = ALLOCATE(sizeof *s);
    if (s) {
        s->methods = TABLE_GuardState;
        s->shield = 0;
        s->cost = 0;
    }
    SET_ANIMATION(a, 7);
    SET_STATE(a, s);
}

ALWAYS void walk_by(ActorA *a, int dx, int dy, int slides) {
    Point to = {a->place.x + dx, a->place.y + dy};
    try_move(a, &to, slides);
}

// 08010388
void begin_flight(Flight *f, Actor *a) {
    (void)f;
    a->timer = 0;
    a->flags = 56;
    a->frame = 0;
    a->direction = 1;
}

// 08010398
void animate_flight(Flight *f, Actor *a) {
    (void)f;
    a->timer++;
    a->frame = a->timer >> 3 & 3;
}

// 080103A6
void steer_flight(Flight *f, Actor *a) {
    unsigned keys = KEYS;
    if (keys & 1) {
        if (a->z > 5 << 10)
            a->z -= 1 << 10;
    } else if (keys & 2) {
        if (a->z < 15 << 13)
            a->z += 1 << 10;
    }

    keys = KEYS;
    int32_t turn = keys & 0x10 ? 128 : keys & 0x20 ? -128 : 0;
    if (keys & 0x40)
        f->speed += 192;
    else if (keys & 0x80)
        f->speed -= 192;
    f->speed = f->speed * 15 / 16;
    if (f->speed > 0)
        f->reversed = 0;
    else if (f->speed < 0)
        f->reversed = 1;

    if (f->reversed)
        turn = -turn;
    turn += f->turn;
    turn -= turn >> 3;
    if (turn > 0)
        turn--;
    f->turn = turn;

    a->heading += turn;
    int32_t angle = a->heading >> 10;
    a->x256 += SINE[angle & 255] * f->speed >> 18;
    a->y256 -= SINE[(angle + 64) & 255] * f->speed >> 18;
    CALL(Void1, ROM_wrap_position | 1)(a); // the card closes on itself

    if (f->turn > 128) {
        ANIMATE(a, 16);
        a->direction = f->reversed ? 2 : 1;
    } else if (f->turn < -128) {
        ANIMATE(a, 16);
        a->direction = f->reversed ? 0 : 3;
    } else {
        ANIMATE(a, 15);
        a->direction = f->reversed ? 0 : 1;
    }
}

// 08010548
void restart_flight(Actor *a) { fly(a); }

// 0801056C
void tick_flyer(Actor *a) { TICK_ACTOR(a); }

// 08010574
void keep_direction(Actor *a) { (void)a; }

// 08010588
// 0877C5A4.
void revert_member(void) {
    Character *c = ACTIVE;
    if (KINDS[c->kind].flags & 0x40) {
        c->unknown30 = 0;
        c->unknown32 = 0;
        c->kind = KINDS[c->kind].reverted;
    }
    SET_SHEET(FOCUS, FORM_SHEET(&KINDS[c->kind]));
    CALL(void (*)(const void *, int), ROM_run_dialogue | 1)
    ((const void *)DATA_scripts_0_tableau, 0);
}

// 080105FA
int take_hit(Object *self, Actor *a, Hit *hit) {
    if (CALL(Int2, method(a, 92))(a, hit))
        return 1;
    if (hit->damage)
        CALL(void (*)(Object *, Actor *, Hit *), method(self, 12))(self, a, hit);
    return 0;
}

// 08010634
void start_style(Actor *a) {
    Object *style = a->form->style;
    CALL(Void1, method(style, 4))(style);
}

// 0801064C
void attach_form(Actor *a) {
    const Character *c = character_of(a);
    leave_form(a);
    enter_form(a, c);
}

// 08010692
void become_character(Actor *a, const Character *c) {
    SET_SHEET(a, FORM_SHEET(&KINDS[c->kind]));
    leave_form(a);
    enter_form(a, c);
    attach_form(a);
    CALL(Void2, method(a, 40))(a, 0);
}

// 080106F6
void stop_style(Actor *a) {
    Object *style = a->form->style;
    CALL(Void1, method(style, 8))(style);
}

// 0801070E
void player_dies(Object *self, Actor *a) {
    (void)self;
    if (KINDS[character_of(a)->kind].flags & 0x20) {
        unsigned base = character_of(a)->base;
        stop_style(a);
        PARTY->active = base;
        PARTY->unknown4dc = 0;
        become_character(a, ACTIVE);
        start_style(a);
    }
    fall(a);
    Timed *end = ALLOC(sizeof(Timed));
    if (end) {
        end->left = 200;
        end->methods = TABLE_MemberRevival;
    }
    ShortList *timed = &MANAGER->timed;
    timed->items[timed->count++] = end;
}

// 080107FC
void knock_back(Object *self, Actor *a, const Hit *hit) {
    (void)self;
    unsigned facing = hit->direction ^ 1;
    if (a->guarding && a->direction == facing) {
        const Point *step = &STEPS[a->direction];
        Point target = {a->x256 + step->x, a->y256 + step->y};
        if (CALL(int (*)(Map *, const Point *, const uint8_t *),
                 ROM_box_clear_first | 1)(MAP, &target, &a->width)) {
            a->x256 = target.x;
            a->y256 = target.y;
        }
        return;
    }
    a->direction = facing;
    void *state = simple_state(TABLE_StunState, 3);
    ANIMATE(a, 9);
    SET_STATE(a, state);
}

// 0801088A
void versus_fighter_dies(Object *self, Actor *a) {
    (void)self;
    fall(a);
    // Nothing falls until the handle decides the fight; the +136 method chooses the score compared.
    int second = CALL(Int1, method(a, 136))(a) != 0;
    if (VERSUS_ROUNDS >> 1 >= VERSUS_SCORES[second] + 1)
        return;

    uint32_t interpreter[27];
    int32_t arguments[4];
    arguments[0] = CALL(int (*)(const Character *), ROM_member_level | 1)(character_of(a));
    arguments[1] = -1;
    Rect box;
    ACTOR_BOUNDS(&box, a);
    DROP_POINT->x = (box.left + box.right) >> 1;
    DROP_POINT->y = (box.top + box.bottom) >> 1;
    DROP_SPEED->x = (RANDOM_BELOW(64) - 32) / 32 << 8;
    DROP_SPEED->y = (RANDOM_BELOW(64) - 32) / 32 << 8;
    CALL(void (*)(void *, const void *, int32_t *), ROM_evaluate_command | 1)
    (interpreter, (const void *)DATA_scripts_498_tableau, arguments);
}

// 08010974
void enter_state(Actor *a, int n) {
    if (n == 0) {
        Object *style = a->form->style;
        SET_STATE(a, CALL(void *(*)(Object *), method(style, 12))(style));
    } else {
        SET_STATE(a, STATES[n]);
    }
}

// 080109AA
Actor *create_player(Actor *a, const Sheet *sheet, const Point16 *position, int attach) {
    if (!a) {
        a = ALLOC(sizeof(Actor));
        if (!a)
            return 0;
    }
    CALL(Actor * (*)(Actor *, const Sheet *, void *, const Point16 *), ROM_create_companion | 1)
    (a, sheet, IDLE, position);
    a->methods = TABLE_Player;
    FOCUS = a;
    a->hit_handler = DEFAULT_HIT_HANDLER;
    a->unknown560 = 0;
    a->unknown564 = 0;
    a->wound = 0;
    if (attach) {
        enter_form(a, ACTIVE);
        enter_state(a, 0);
    }
    return a;
}

// 080104F2
Actor *create_flyer(Actor *a, const Sheet *sheet, const Point16 *position) {
    if (!a) {
        a = ALLOC(sizeof(Actor));
        if (!a)
            return 0;
    }
    create_player(a, sheet, position, 1);
    a->methods = TABLE_FlyingPlayer;
    fly(a);
    ANIMATE(a, 15);
    return a;
}

// 08010A3A
Actor *create_companion_actor(Companion *c, const Sheet *sheet, const Point16 *position,
                              const Character *character) {
    if (!c) {
        c = ALLOC(sizeof(Companion));
        if (!c)
            return 0;
    }
    Actor *a = &c->actor;
    create_player(a, sheet, position, 0);
    a->methods = TABLE_CompanionPlayer;
    COPY(&c->character, character, sizeof(Character));
    enter_form(a, &c->character);
    enter_state(a, 0);
    return a;
}

// 08010B80
void destroy_player(Actor *a, int self) {
    a->methods = TABLE_Player;
    FOCUS = 0;
    leave_form(a);
    CALL(void (*)(Actor *, int), ROM_destroy_companion | 1)(a, 0);
    if (self)
        FREE(a);
}

// 08010BB8
void set_hit_handler(Actor *a, Object *handler) {
    CALL(Void1, method(a->hit_handler, 8))(a->hit_handler);
    a->hit_handler = handler;
}

// 08010BD2
void tick_player(Actor *a) {
    CALL(Void2, method(a->form, 8))(a->form, a);
    TICK_ACTOR(a);
}

// 08010BF2
int wound_player(Actor *a, Hit *hit) {
    CALL(int (*)(Actor *, Hit *), ROM_show_damage | 1)(a, hit);
    if (INVINCIBLE || !hit->damage)
        return 0;
    Character *c = character_of(a);
    if (!c->hp)
        return 1;
    a->wound += hit->damage;
    int32_t points = a->wound >> 10;
    if (!points)
        return 0;
    a->wound -= points << 10;
    c->hp = c->hp < points ? 0 : c->hp - points;
    if (c->on_screen & 1)
        SHOW_HEALTH(c);
    if (c->hp)
        return 0;
    CALL(Void1, method(a, 124))(a);
    return 1;
}

// 08010CB4
int receive_hit(Actor *a, Hit *hit) {
    return CALL(int (*)(Object *, Actor *, Hit *), method(a->hit_handler, 0))(a->hit_handler, a,
                                                                              hit);
}

// 08010CD0
void heal_player(Actor *a, const int32_t *amount) {
    CALL(void (*)(Actor *, const int32_t *), ROM_show_healing | 1)(a, amount);
    Character *c = character_of(a);
    int32_t points = (*amount + 1023) >> 10;
    if (c->hp + points > c->hp_max)
        c->hp = c->hp_max;
    else
        c->hp += points;
    if (c->on_screen & 1)
        SHOW_HEALTH(c);
}

// 08010D26
int in_state(Actor *a, int n) {
    Object *state;
    if (n == 0) {
        Object *style = a->form->style;
        state = CALL(Object * (*)(Object *), method(style, 12))(style);
    } else {
        state = STATES[n];
    }
    return a->state == state && ANIMATED(a, n);
}

// 08010D7C
void protect_player(Actor *a) {
    a->vulnerable = 0;
    ANIMATE(a, 1);
    SET_STATE(a, (void *)RAM_pushed_state);
}

// 08010D9A
void reset_state(Actor *a) { CALL(void (*)(Actor *, int), method(a, 40))(a, 0); }

// 08010DAA
void refresh_form(void) {
    Actor *a = FOCUS;
    if (!a) {
        Manager *saved = MANAGER->saved;
        if (!saved)
            return;
        a = CALL(Actor * (*)(Manager *, int, void *), ROM_first_response | 1)(saved, 9, 0);
        if (!a)
            return;
    }
    attach_form(a);
}

// 08010DDE
uintptr_t player_message(Actor *a, int kind, void *argument) {
    Strike *strike = argument;
    Rect box;
    switch (kind) {
    case 0:
    case 1:
        if (strike->kind != 0 && strike->kind != 2)
            return 0;
        if (kind == 0)
            HIT_BOX(&box, a);
        else
            ACTOR_BOUNDS(&box, a);
        if (!overlaps(&strike->area, &box))
            return 0;
        if (a->vulnerable)
            hurt(a, &strike->hit);
        return 1;
    case 2:
        if (strike->kind != 0 && strike->kind != 2)
            return 0;
        HIT_BOX(&box, a);
        return overlaps(&strike->area, &box);
    case 9:
        return (uintptr_t)a;
    case 26:
        CALL(Void2, method(a->form, 12))(a->form, a);
        return 0;
    case 40:
        if (!in_blast(a, argument) || !a->vulnerable)
            return 0;
        hurt(a, &((Blast *)argument)->hit);
        return 1;
    case 10:
        FORM_UNLOAD(&KINDS[ACTIVE->kind]);
        FOCUS = 0;
        break;
    case 11:
        FORM_LOAD(&KINDS[ACTIVE->kind]);
        FOCUS = a;
        break;
    }
    return box_message(a, kind, argument);
}

// 08011050
int ask_player(Actor *a, int question) {
    return CALL(int (*)(Actor *, int), ROM_default_answer | 1)(a, question);
}

// 08011058
uintptr_t companion_message(Actor *a, int kind, void *argument) {
    if (kind)
        return player_message(a, kind, argument);
    Strike *strike = argument;
    if (strike->hit.attacker == a)
        return 0;
    if (strike->kind != 1 && strike->kind != 2)
        return 0;
    Rect box;
    HIT_BOX(&box, a);
    if (!overlaps(&strike->area, &box) || !a->vulnerable)
        return 0;
    hurt(a, &strike->hit);
    return 1;
}

// 08012960
void try_move(ActorA *a, const Point *to, int slides) {
    Point p = {to->x >> 8, to->y >> 8};
    if (CAN_STAND(&p, a->box)) {
        a->place = *to;
        return;
    }
    int32_t x = to->x;
    if (slides & 1 && near_edge(p.x)) {
        Point aside = {(uint32_t)(p.x + 4) >> 3 << 3, p.y};
        if (CAN_STAND(&aside, a->box)) {
            x = aside.x << 8;
            a->place.x = x;
            a->place.y = to->y;
            p.x = aside.x;
        }
    }
    if (slides & 2 && near_edge(p.y)) {
        Point aside = {p.x, (uint32_t)(p.y + 4) >> 3 << 3};
        if (CAN_STAND(&aside, a->box)) {
            a->place.x = x;
            a->place.y = aside.y << 8;
        }
    }
}

// 08012A24
void act(ActorA *a) {
    if (!MAP_STATE->fights) {
        talk_ahead(a);
        return;
    }
    StrikeA strike;
    strike.owner = a;
    strike.hit.source = a;
    strike.hit.direction = a->direction;
    strike.hit.attack = PUNCH;
    strike.hit.scale = 1024;
    strike.kind = 1;
    area_ahead(&strike.area, PUNCH_AREAS, a);
    if (BROADCAST(0, &strike)) {
        PLAY(RANDOM_BELOW(2) + 48, 64);
        if (strike.hit.critical)
            SHAKE_CAMERA(15, 75);
    } else {
        if (talk_ahead(a))
            return;
        if (zone_wants_actor(ZONES, a))
            return;
    }
    if (!MEMBER_OF(a)->hp)
        return;
    ENTER_STATE(a, (uint8_t)(RANDOM_BELOW(3) + 4));
}

// 08012B5E
void use_attack(ActorA *a) {
    Member *m = MEMBER_OF(a);
    const EnergyAttack *attack = known_attack(m, m->selected);
    if (attack->usable(m))
        attack->start(m, a);
}

// 08012B90
void enter_guard(GuardState *s, ActorA *a) {
    BEGIN_STATE(s, a);
    a->guarding = 1;
}

// 08012BA2
void leave_guard(GuardState *s, ActorA *a) {
    a->guarding = 0;
    if (s->shield)
        REMOVE_ACTOR(s->shield);
    FREE(s);
}

// 08012BC6
void tick_guard(GuardState *s, ActorA *a) {
    if (s->shield) {
        Member *m = MEMBER_OF(a);
        s->cost += (uint32_t)(m->guard_cost * 0x3277) >> 4;
        spend_energy(m, s->cost >> 16);
        s->cost &= 0xffff;
        if (!m->ep)
            s->shield->held = 0;
        else {
            Shield *shield = s->shield;
            shield->held = KEYS_OF(a)->held & KEY_B && KEYS_OF(a)->held & KEY_R;
        }
        if (!s->shield->size && !s->shield->held) {
            if (KEYS_OF(a)->held & KEY_R) {
                REMOVE_ACTOR(s->shield);
                s->shield = 0;
            } else
                ENTER_STATE(a, 0);
        } else
            a->energy_share = a->blow_share = s->shield->size >= 24 ? 0 : 128;
    } else if (!(KEYS_OF(a)->held & KEY_R))
        ENTER_STATE(a, 0);
    else if (KEYS_OF(a)->pressed & KEY_B && MEMBER_OF(a)->ep) {
        s->shield = CREATE_SHIELD(0, a);
        APPEND_ACTOR(s->shield);
    }
}

// 08012D24
void enter_fall(void *s, ActorA *a) {
    BEGIN_STATE(s, a);
    Member *m = MEMBER_OF(a);
    if (!(FORM_OF(m)->flags & FORM_REVERTS))
        return;
    UNLOAD_FORM(FORM_OF(m));
    m->form = FORM_OF(m)->reverted;
}

// 08012D64
void enter_stun(StunState *s, ActorA *a) {
    BEGIN_STATE(s, a);
    a->energy_share = a->blow_share = 0;
}

// 08012D78
void leave_stun(StunState *s, ActorA *a) {
    a->energy_share = a->blow_share = 128;
    FREE(s);
}

// 08012D8A
void tick_long_idle(void *s, ActorA *a) {
    (void)s;
    if (KEYS_OF(a)->held & KEY_ARROWS)
        ENTER_STATE(a, 0);
    act_or_attack(a);
}

// 08012DEE
void tick_dash(void *s, ActorA *a) {
    (void)s;
    int arrow = a->last_arrow;
    if ((KEYS_OF(a)->held & arrow) != arrow)
        ENTER_STATE(a, 0);
    else {
        const Point *step = &DIRECTIONS[a->direction];
        Point p = {a->place.x + step->x * a->dash_speed, a->place.y + step->y * a->dash_speed};
        if (BOX_CLEAR(&p, a->box)) {
            a->place = p;
            if (KEYS_OF(a)->held & KEY_UP && a->direction != UP)
                p.y -= a->walk_speed;
            if (KEYS_OF(a)->held & KEY_DOWN && a->direction != DOWN)
                p.y += a->walk_speed;
            if (KEYS_OF(a)->held & KEY_LEFT && a->direction != LEFT)
                p.x -= a->walk_speed;
            if (KEYS_OF(a)->held & KEY_RIGHT && a->direction != RIGHT)
                p.x += a->walk_speed;
            if (BOX_CLEAR(&p, a->box))
                a->place = p;
        } else {
            SHAKE_CAMERA(8, 100);
            StunState *stun = ALLOCATE(sizeof *stun);
            if (stun) {
                stun->number = 3;
                stun->methods = TABLE_StunState;
            }
            SET_ANIMATION(a, 9);
            SET_STATE(a, stun);
            PLAY(59, 64);
        }
    }
    act_or_attack(a);
}

// 08012FC4
void animate_dash(void *s, ActorA *a) {
    TICK_ANIMATION(s, a);
    if (!(a->timer & 15))
        PLAY(25, 32);
}

// 08012FE6
void enter_idle(IdleState *s, ActorA *a) {
    BEGIN_REST(s, a);
    s->still = 0;
    a->vulnerable = !MEMBER_OF(a)->shielded;
    a->blow_share = a->energy_share = 128;
}

// 08013022
void tick_idle(IdleState *s, ActorA *a) {
    if (guards(a)) {
        begin_guard(a);
        return;
    }
    if (++s->still > 1024) {
        if (a->sheet->count > 8 && a->sheet->animations[8])
            ENTER_STATE(a, 8);
        else
            s->still = 0;
    }
    uint32_t arrows = KEYS_OF(a)->pressed & KEY_ARROWS;
    if (arrows) {
        uint32_t now = CLOCK;
        int single = !(arrows & (arrows - 1));
        if (now - a->arrow_time < 20 && single && a->last_arrow & arrows) {
            ENTER_STATE(a, 2);
            return;
        }
        a->last_arrow = arrows;
        a->arrow_time = now;
    }
    if (KEYS_OF(a)->held & KEY_ARROWS) {
        if (KEYS_OF(a)->pressed & KEY_LEFT)
            a->direction = LEFT;
        if (KEYS_OF(a)->pressed & KEY_RIGHT)
            a->direction = RIGHT;
        if (KEYS_OF(a)->pressed & KEY_UP)
            a->direction = UP;
        if (KEYS_OF(a)->pressed & KEY_DOWN)
            a->direction = DOWN;
        ENTER_STATE(a, 1);
    }
    act_or_attack(a);
}

// 080131BA
void tick_walk(void *s, ActorA *a) {
    (void)s;
    if (guards(a)) {
        begin_guard(a);
        return;
    }
    if (KEYS_OF(a)->held & KEY_ARROWS) {
        int arrows = 0; // 0 to 2 in x, plus 0, 3 or 6 in y
        const Keys *keys = KEYS_OF(a);
        if (keys->held & KEY_LEFT) {
            walk_by(a, -a->walk_speed, 0, 2);
            arrows = 1;
        } else if (keys->held & KEY_RIGHT) {
            walk_by(a, a->walk_speed, 0, 2);
            arrows = 2;
        }
        if (keys->held & KEY_UP) {
            walk_by(a, 0, -a->walk_speed, 1);
            arrows += 3;
        } else if (keys->held & KEY_DOWN) {
            walk_by(a, 0, a->walk_speed, 1);
            arrows += 6;
        }
        a->direction = TURNS[arrows][a->direction];
    } else
        ENTER_STATE(a, 0);
    act_or_attack(a);
}

// 08013340
void enter_pushed(void *s, ActorA *a) {
    BEGIN_STATE(s, a);
    a->vulnerable = 0;
}

// 08013352
void push_forward(void *s, ActorA *a) {
    (void)s;
    a->place.x += PUSHES[a->direction].x;
    a->place.y += PUSHES[a->direction].y;
}
