// Small methods of actions, conditions and states of enemies, one class per table.
#include "../addresses.h"
#include <stdint.h>

typedef struct Actor Actor;
typedef struct Sheet Sheet;
typedef struct StepAction StepAction;

struct Sheet {
    uint8_t unknown0[84];
    const void *animations[20]; // +84
};
_Static_assert(sizeof(Sheet) == 164, "Sheet");

typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int32_t count;
} Animation;

struct Actor {
    uintptr_t methods; // +0
    int32_t depth;     // +4
    uint8_t flags;     // +8: bits 4 and 5 = priority
    uint8_t unknown9[7];
    uint8_t direction; // +16
    uint8_t frame;     // +17
    uint16_t timer;    // +18: images passed in the state
    union {
        void *state;               // +20
        uintptr_t state_uintptr_t; // +20
    };
    void *motion; // +24
    uint8_t unknown28[28];
    const uint8_t *remap; // +56: color conversion requested
    uint8_t unknown60[20];
    const Animation *animation; // +80
    uint8_t unknown84[4];
    const Sheet *sheet; // +88
    uint8_t unknown92[280];
    int16_t offset_x; // +372: image shift
    int16_t offset_y; // +374: image shift
    uint8_t unknown376[40];
    Point place; // +416: in 1/256 of pixel
    uint8_t unknown424[36];
    int32_t vulnerable; // +460
    uint8_t unknown464[20];
    int32_t step;  // +484: combat stage, laid and compared by rules
    int32_t mark1; // +488: hours recorded
    int32_t mark2; // +492: hours recorded
    uint8_t unknown496[20];
    int32_t unknown204; // +516: in Worm, images before becoming vulnerable again (02c000)
    Point home;         // +520: place before a disappearance
    int32_t mark;       // +528: time noted
    uint8_t unknown532[16];
};
_Static_assert(sizeof(Actor) == 548, "Actor");

struct StepAction {
    uintptr_t methods; // +0: not or speed
    union {
        Point step;        // +4: not or speed
        int32_t step_word; // +4
    };
};
_Static_assert(sizeof(StepAction) == 12, "StepAction");

typedef void (*Void1)(void *);
typedef void (*Void2)(void *, void *);
typedef void (*SetNumber)(void *, int);
typedef int (*AskNumber)(void *, int);
typedef struct {
    int32_t left, top, right, bottom;
} Rect;

typedef struct {
    uint8_t unknown0[4];
    const uint8_t *dictionary; // +4: colours
    uint8_t unknown8[76];
    const Animation *animations[]; // +54
} SheetA;

typedef struct {
    uint8_t unknown0[84];
} Controller; // stacked behaviours (0800AA4A, 0800AA9C, 0800AAD8)
typedef struct {
    uint8_t unknown0[4];
    int32_t health;
} EnemyKind;

typedef struct {
    Actor actor;
    const EnemyKind *definition; // +224
    const uintptr_t *finish;     // +228: word that contains the function called after his death
    uint8_t unknown22C[12];
    Controller controller; // +238
    int32_t health;        // +28C: life points × 1024
} Enemy;

typedef struct {
    uint8_t unknown0[0xB0];
    uint32_t *occupied;
} Display; // +B0: squares taken
typedef struct {
    uintptr_t methods;
    int32_t value;
} Action;
typedef struct {
    uintptr_t methods;
    Point place;
} PlaceAction; // +4: square, in 1/256 of pixel
typedef struct {
    uintptr_t methods;
    void *child;
} ParentAction;
typedef struct {
    uintptr_t methods;
    uint8_t unknown4[12];
    int32_t unknown10, unknown14;
} RingAction;
typedef struct {
    uintptr_t methods;
    int32_t side;
} TeleportState; // 0804D3EC
typedef struct {
    uintptr_t methods;
    int32_t unknown4, unknown8;
} ShakeState; // 0804BECC
typedef struct {
    uintptr_t methods;
    ShakeState *state;
} ShakeAction;
typedef struct {
    uintptr_t methods;
    int32_t unknown4, unknown8;
} MissileState; // 0804B7D0
typedef struct {
    uintptr_t methods;
    void *flash;
} FlashState; // 0804D438

typedef struct {
    uintptr_t methods;
    void *action;   // +4: action wrapped
    int32_t active; // +8
    int32_t value;  // +C: luck, time, step or fraction
    int32_t limit;  // +10: living points
} Condition;

typedef void (*Destroy)(void *, int);
typedef struct {
    uintptr_t methods;
    void *action;
} OuterAction; // +4: internal action

typedef struct {
    uint8_t id, pad1[3]; // +00: cable console number, FF unknown
    uint8_t unknown4[0x10];
    volatile int32_t clock; // +14: VBlank of the session
} LinkBase;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Method of an object: the table contains movements relative to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(const uintptr_t *)(object) +                                                         \
            *(const uintptr_t *)(*(const uintptr_t *)(object) + (offset))))

#define ACTORS ((void *)RAM_actors)
#define DISPLAY ((Display *)RAM_display)
#define PLAYER (*(const Actor **)RAM_player)
#define CLOCK (*(volatile int32_t *)RAM_clock)
#define CANDY_TIME                                                                                 \
    (*(volatile int32_t *)RAM_candy_time)      // images that the player still goes through in candy
#define ALOFT (*(volatile int32_t *)RAM_aloft) // The enemy is in the air
#define PLAYER_DIED                                                                                \
    (*(volatile int32_t *)RAM_player_died) // the swallowed player had no more life points
#define WAVE_STAGE (*(volatile uint8_t *)RAM_wave_stage) // Dabura wave ; 1: pushed back

// The first three are used by many enemies.
#define SHARED(address) ((void *)(address))

#define LOOPING SHARED(RAM_hovering) // The animation shoots, eight images per pose (0804C720)
#define ACTING_SLOW                                                                                \
    SHARED(RAM_act_then_rest)     // it is played once, eight images per pose, then rest (0804E0AC)
#define ACTING SHARED(RAM_acting) // four images per pose
#define ALLOCATE(size) CALL(void *(*)(unsigned), ROM_allocate_block)(size)
#define RELEASE(o) CALL(Void1, ROM_free_block)(o)
#define ADD_ACTOR(o) CALL(Void2, ROM_append_actor)(ACTORS, o)
#define FIND_SHEET(n) CALL(const SheetA *(*)(int), ROM_actor_sheet)(n)
#define SET_ANIMATION(a, n) CALL(SetNumber, ROM_set_animation)(a, n)
#define SET_STATE(a, s) CALL(Void2, ROM_set_actor_state)(a, s)
#define ENTER_PLAIN(s, a) CALL(Void2, ROM_enter_plain_state)(s, a) // image and zero counter
#define REMOVE_FROM_MAP(a) CALL(Void1, ROM_remove_from_map)(a)
#define RETURN_TO_MAP(a) CALL(Void1, ROM_return_to_map)(a)
#define CHANGE_STATE(a, n) METHOD(SetNumber, a, 40)(a, n)
#define IN_STATE(a, n) METHOD(AskNumber, a, 52)(a, n)
#define PASS_CELLS(a, on) METHOD(SetNumber, a, 72)(a, on) // his own cells no longer bother him

// Fixed states, based on their tables.
#define ANIMATE_STATE RAM_act_then_rest

#define ANIMATE_GUARDED_STATE RAM_acting
#define SHRUG_STATE RAM_shrug_state
#define TWO_FRAMES_STATE RAM_two_frames_state
#define SEND_BACK_STATE RAM_send_back_state
#define PUNCH_STATE RAM_punch_state_003214
#define CALL_FOLLOWER_STATE RAM_call_follower_state
#define LINK ((LinkBase *)RAM_base)
#define is_resting(a) CALL(int (*)(const Actor *), ROM_is_resting)(a)
#define shows_state(a, n) CALL(int (*)(const Actor *, int), ROM_shows_state)(a, n)
#define advance_bang_ball(b, n) CALL(Destroy, ROM_advance_bang_ball)(b, n)
#define cable_vblank() CALL(void (*)(void), ROM_cable_vblank)()
#define rfu_LMAN_syncVBlank() CALL(void (*)(void), ROM_rfu_LMAN_syncVBlank)()

ALWAYS void act(Actor *a, int animation, void *state) {
    SET_ANIMATION(a, animation);
    SET_STATE(a, state);
}

// Take the colors of another graphic sheet.
ALWAYS void wear_colours(Actor *a, int sheet) {
    const uint8_t *colours = FIND_SHEET(sheet)->dictionary;
    if (a->remap != colours)
        CALL(void (*)(Actor *, const uint8_t *), ROM_remap_actor)(a, colours);
}

// Sclat in the middle of the image of a vampire, if there are 1024 bytes of tiles left.
ALWAYS void spawn_vampire_flash(const Actor *a) {
    if (CALL(int (*)(void *), ROM_largest_free_tiles)(ACTORS) < 1024)
        return;
    int speed = 4096 + CALL(int (*)(int), ROM_random_below)(4096);
    Rect box;
    CALL(void (*)(Rect *, const Actor *), ROM_image_bounds)(&box, a);
    Point at = {(box.left + box.right) >> 1, (box.top + box.bottom) >> 1};
    ADD_ACTOR(CALL(void *(*)(void *, const Point *, const void *, int, int, int, int),
                   ROM_create_flash)(0, &at, (const void *)DATA_flash_frames, 4, speed, 1024, 55));
}

ALWAYS void leave_flash_state(FlashState *s, Actor *a) {
    if (s->flash)
        CALL(Void1, ROM_end_final_flash)(s->flash);
    a->timer = a->animation->count * 8;
    RELEASE(s);
}

// 080495E4

// 0804F094
void delete_flee(void *o) { RELEASE(o); }

// 080495F4

// 0804FEA4
int skip_is_over(void) { return 1; }

// 0804F09C
void keep_skip(void) {}

// 080497A4

// 0804F0A4
void keep_enemy_guard(void) {}

// 080497B4

// 0804F0A8
void delete_dodge_action(void *o) { RELEASE(o); }

// 080497C4

// 0804F0B0
void delete_melee(void *o) { RELEASE(o); }

// 080497D4

// 0804F0B8
void delete_wait(void *o) { RELEASE(o); }

// 080497E4

// 0804E50C
void begin_enemy_idle(void *k, Actor *a) { CHANGE_STATE(a, 0); }

// 0804F0C0
void keep_enemy_idle(void) {}

// 080499FC

// 0804E528
void begin_enter_state_17(void *k, Actor *a) { CHANGE_STATE(a, 17); }

// 0804FEB0
int enter_state_17_is_over(void) { return 1; }

// 0804F0C4
void keep_enter_state_17(void) {}

// 08049A0C

// 0804F0C8
void delete_script_action(void *o) { RELEASE(o); }

// 08049A1C

// 0804FEB4
int stay_is_over(void) { return 0; }

// 0804F0D0
void keep_stay(void) {}

// 08049A2C

// 0804F0D4
void delete_line_up(void *o) { RELEASE(o); }

// 08049A4C

// 0804F0DC
void keep_pop_behavior(void) {}

// 08049A5C

// 0804E53C
void begin_vanish(void *k, Actor *a) { REMOVE_FROM_MAP(a); }

// 0804FEB8
int vanish_is_over(void) { return 1; }

// 0804F0E0
void keep_vanish(void) {}

// 08049A6C

// 0804F0E4
void delete_random_walk(void *o) { RELEASE(o); }

// 08049BF8

// 0804E550
void begin_remap_49(void *k, Actor *a) { wear_colours(a, 49); }

// 0804FEC0
int remap_49_is_over(void) { return 1; }

// 0804F118
void keep_remap_49(void) {}

// 08049C08

// 0804F11C
void delete_defeat(void *o) { RELEASE(o); }

// 08049C18

// 0804F124
void keep_bullet(void) {}

// 08049C58

// 0804F128
void delete_back_away(void *o) { RELEASE(o); }

// 08049DB8

// 0804E56C
void begin_remap_50(void *k, Actor *a) {
    wear_colours(a, 50);
    act(a, 12, ACTING_SLOW);
}

// 0804FEC4
int remap_50_is_over(void *k, const Actor *a) { return a->state != ACTING_SLOW; }

// 0804F148
void keep_remap_50(void) {}

// 08049DC8

// 0804F14C
void delete_evaluate(void *o) { RELEASE(o); }

// 08049E20

// 0804F154
void delete_stalk(void *o) { RELEASE(o); }

// 08049E30

// 0804F15C
void keep_bomb(void) {}

// 0804A0D0

// 0804F164
void keep_rise(void) {}

// 0804A0E0

// 0804F168
void delete_mech_approach(void *o) { RELEASE(o); }

// 0804A0F0

// 0804E59C
void begin_end_sky_attack(void *k, Actor *a) {
    if (a->sheet->animations[19] == a->animation)
        SET_STATE(a, SHARED(RAM_end_dive_state));
}

// 0804FEDC
int end_sky_attack_is_over(void *k, const Actor *a) {
    return a->sheet->animations[19] != a->animation;
}

// 0804F5CC
void leave_end_sky_attack(void *k, Actor *a) { RETURN_TO_MAP(a); }

// 0804F170
void keep_end_sky_attack(void) {}

// 0804A100

// 0804E5B8
void begin_remap_53(void *k, Actor *a) {
    wear_colours(a, 53);
    act(a, 12, ACTING_SLOW);
}

// 0804FEF4
int remap_53_is_over(void *k, const Actor *a) { return a->state != ACTING_SLOW; }

// 0804F174
void keep_remap_53(void) {}

// 0804A110

// 0804E5E8
void begin_swoop(void *k, Actor *a) {
    a->frame = 0;
    a->timer = 0;
    act(a, 0, SHARED(RAM_swoop_state));
}

// 0804FF0C
int swoop_is_over(void *k, const Actor *a) { return a->state != SHARED(RAM_swoop_state); }

// 0804F178
void keep_swoop(void) {}

// 0804A138

// 0804F17C
void delete_recoil(void *o) { RELEASE(o); }

// 0804A148

// 0804E608
void begin_missile(void *k, Actor *a) { act(a, 18, SHARED(RAM_missile_state)); }

// 0804FF24
int missile_is_over(void *k, const Actor *a) { return a->state != SHARED(RAM_missile_state); }

// 0804F184
void keep_missile(void) {}

// 0804A158

// 0804F188
void keep_thug_punch(void) {}

// 0804A168

// 0804E624
void begin_slide_up(Action *k, Actor *a) {
    k->value = 0;
    PASS_CELLS(a, 1);
}

// 0804F18C
void delete_slide_up(void *o) { RELEASE(o); }

// 0804A178

// 0804F194
void delete_drain(void *o) { RELEASE(o); }

// 0804A638

// 0804F5D8
void leave_land(void *k, Actor *a) { a->vulnerable = 1; }

// 0804F19C
void keep_land(void) {}

// 0804A648

// 0804FF3C
int loop_is_over(void) { return 0; }

// 0804F5E4
void leave_loop(void) {}

// 0804F1A0
void keep_loop(void) {}

// 0804A658

// 0804E63C
void begin_replay_14(void *k, Actor *a) { act(a, 14, LOOPING); }

// 0804FF40
int replay_14_is_over(void *k, Actor *a) {
    if (IN_STATE(a, 0))
        METHOD(Void2, k, 0)(k, a);
    return 0;
}

// 0804F1A4
void keep_replay_14(void) {}

// 0804A680

// 0804F1A8
void keep_held_shot(void) {}

// 0804A690

// 0804E658
void begin_hover(void *k, Actor *a) { act(a, 19, LOOPING); }

// 0804FF6C
int hover_is_over(void) { return 1; }

// 0804F1AC
void keep_hover(void) {}

// 0804A6A0

// 0804F1B0
void keep_rocket(void) {}

// 0804A6B0

// 0804F1B4
void keep_motions(void) {}

// 0804A6C0

// 0804F1B8
void delete_kind_beam(void *o) { RELEASE(o); }

// 0804A700

// 0804FF70
int set_first_mark_is_over(void *k, Actor *a) {
    a->mark1 = CLOCK;
    return 1;
}

// 0804F1C0
void keep_set_first_mark(void) {}

// 0804AA1C

// 0804F1EC
void keep_spin(void) {}

// 0804AA2C

// 0804F1F0
void keep_swallow(void) {}

// 0804AA3C

// 0804FF94
int grab_is_over(void *k, const Actor *a) { return a->state != SHARED(RAM_grab_state); }

// 0804F1F4
void keep_grab(void) {}

// 0804AA4C

// 0804F1F8
void keep_long_shot(void) {}

// 0804AA74

// 0804E684
void begin_aim(void *k, Actor *a) { act(a, 20, SHARED(RAM_aim_state)); }

// 0804FFAC
int aim_is_over(void) { return 1; }

// 0804F1FC
void keep_aim(void) {}

// 0804AA84

// 0804F200
void keep_leave_group(void) {}

// 0804AA94

// 0804F204
void keep_cling(void) {}

// 0804AAD4

// 0804E6C4
void begin_animation_12(void *k, Actor *a) { act(a, 12, ACTING_SLOW); }

// 0804FFB0
int animation_12_is_over(void *k, const Actor *a) { return a->state != ACTING_SLOW; }

// 0804F208
void keep_animation_12(void) {}

// 0804AAE4

// 0804FFC8
int set_second_mark_is_over(void *k, Actor *a) {
    a->mark2 = CLOCK;
    return 1;
}

// 0804F20C
void keep_set_second_mark(void) {}

// 0804AB04

// 0804F248
void delete_bite(void *o) { RELEASE(o); }

// 0804AB14

// 0804E6E0
void begin_slide_down(Action *k) { k->value = 0; }

// 0804F60C
void leave_slide_down(void *k, Actor *a) { PASS_CELLS(a, 0); }

// 0804F250
void delete_slide_down(void *o) { RELEASE(o); }

// 0804AD08

// 0804F264
void delete_mech_punch(void *o) { RELEASE(o); }

// 0804AD18

// 0804F26C
void delete_summon(void *o) { RELEASE(o); }

// 0804AD28

// 0804F274
void keep_heavy_blow(void) {}

// 0804AD38

// 0804F278
void delete_back_among_rocks(void *o) { RELEASE(o); }

// 0804AD48

// 0804E6F8
void begin_animation_21(void *k, Actor *a) { act(a, 21, LOOPING); }

// 0804FFF0
int animation_21_is_over(void) { return 1; }

// 0804F280
void keep_animation_21(void) {}

// 0804AD58

// 0804F284
void keep_puffing(void) {}

// 0804AD68

// 0804F288
void delete_counter(void *o) { RELEASE(o); }

// 0804AD78

// 0804F290
void keep_face_player(void) {}

// 0804AD88

// 0804F294
void keep_lunge(void) {}

// 0804ADB0

// 0804E714
void begin_vampire_vanish(void *k, const Actor *a) { spawn_vampire_flash(a); }

// 0804FFF4
int vampire_vanish_is_over(void) { return 1; }

// 0804F298
void keep_vampire_vanish(void) {}

// 0804ADC0

// 0804F29C
void keep_vegeta_walk(void) {}

// 0804ADD0

// 0804E784
void begin_ring(RingAction *k) {
    CALL(void (*)(void *, unsigned, unsigned), ROM_fill_halves)(&k->unknown4, 0, 12);
    k->unknown10 = 0;
    k->unknown14 = 0;
}

// 0804F2A0
void delete_ring(void *o) { RELEASE(o); }

// 0804ADE0

// 0804E79C
void begin_ring_head(Action *k) { k->value = 0; }

// 0804F2A8
void delete_ring_head(void *o) { RELEASE(o); }

// 0804B080

// 0804F2B0
void delete_chase_among_rocks(void *o) { RELEASE(o); }

// 0804B090

// 0804E7A4
void begin_step_down(void *k, Actor *a) { act(a, 20, SHARED(RAM_step_down_state)); }

// 0804FFF8
int step_down_is_over(void *k, const Actor *a) { return a->state != SHARED(RAM_step_down_state); }

// 0804F620
void leave_step_down(void *k, Actor *a) { RETURN_TO_MAP(a); }

// 0804F2B8
void keep_step_down(void) {}

// 0804B0A0

// 0804E7C0
void begin_two_frames(void *k, Actor *a) { act(a, 21, SHARED(RAM_two_frames_state)); }

// 0804F2BC
void keep_two_frames(void) {}

// 0804B0B0

// 0804F2C0
void delete_push_behavior(void *o) { RELEASE(o); }

// 0804B0D8

// 0804F62C
void leave_rise_hover(void *k, Actor *a) { a->vulnerable = 0; }

// 0804F2C8
void keep_rise_hover(void) {}

// 0804B0E8

// 0804E7DC
void begin_ground_21(void *k, Actor *a) {
    a->offset_y = 0;
    act(a, 21, LOOPING);
}

// 0804F2CC
void keep_ground_21(void) {}

// 0804B110

// 0804F2D0
void keep_wave(void) {}

// 0804B138

// 0804E800
void begin_leap_action(Action *k) { k->value = 0; }

// 0804F2D4
void delete_leap_action(void *o) { RELEASE(o); }

// 0804B148

// 0804F2DC
void keep_merge_kid_buu(void) {}

// 0804B158

// 0804F2E0
void keep_second_sheet(void) {}

// 0804B168

// 0804F2E4
void keep_random_frame(void) {}

// 0804B178

// 0804F2E8
void keep_random_teleport(void) {}

// 0804B1A0

// 0804F2EC
void delete_back_away_facing(void *o) { RELEASE(o); }

// 0804B1B0

// 0804E808
void begin_punch(void *k, Actor *a) { act(a, 4, SHARED(RAM_punch_state_003214)); }

// 0804F2F4
void keep_punch(void) {}

// 0804B1C0

// 0804E824
void begin_tremble_action(PlaceAction *k, const Actor *a) { k->place = a->place; }

// 0804F638
void leave_tremble_action(const PlaceAction *k, Actor *a) { a->place = k->place; }

// 0804F2F8
void delete_tremble_action(void *o) { RELEASE(o); }

// 0804B1D0

// 0804F300
void keep_pose(void) {}

// 0804B1E0

// 0804F304
void delete_hold(void *o) { RELEASE(o); }

// 0804B1F0

// 0804F30C
void keep_sticky_throw(void) {}

// 0804B200

// 0804F310
void keep_small_shot(void) {}

// 0804B210

// 0804E834
void begin_align_hop(void *k, Actor *a) { act(a, 14, SHARED(RAM_yakon_hop_state)); }

// 0804F314
void delete_align_hop(void *o) { RELEASE(o); }

// 0804B220

// 0804F31C
void keep_short_beam(void) {}

// 0804B630

// 0804F324
void keep_claw_action(void) {}

// 0804B640

// 0804E850
void begin_drift(void *k, Actor *a) { REMOVE_FROM_MAP(a); }

// 0804F328
void delete_drift(void *o) { RELEASE(o); }

// 0804B668

// 0804E85C
void begin_call_follower(void *k, Actor *a) { act(a, 18, SHARED(RAM_call_follower_state)); }

// 0804F330
void keep_call_follower(void) {}

// 0804B678

// 0804F334
void delete_spot_walk(void *o) { RELEASE(o); }

// 0804B688

// 0804E878
void begin_animation_18(void *k, Actor *a) { act(a, 18, ACTING); }

// 0804F33C
void keep_animation_18(void) {}

// 0804B698

// 0804F650
void leave_dabura_wave(void *k, Actor *a) { a->vulnerable = 1; }

// 0804F340
void delete_dabura_wave(void *o) { RELEASE(o); }

// 0804B6A8

// 0804F348
void delete_approach(void *o) { RELEASE(o); }

// 0804B710

// 0804E894
void begin_vampire_return(void *k, const Actor *a) { spawn_vampire_flash(a); }

// 0804F350
void keep_vampire_return(void) {}

// 0804B720

// 0804F354
void delete_candy_slide(void *o) { RELEASE(o); }

// 0804B730

// 0804E904
void begin_fast_hop_away(void *k, Actor *a) { act(a, 14, SHARED(RAM_yakon_hop_state)); }

// 0804F35C
void delete_fast_hop_away(void *o) { RELEASE(o); }

// 0804BC68

// 0804F364
void delete_follow_partner(void *o) { RELEASE(o); }

// 0804BC78

// 0804E938
void begin_sky_dive(void *k, Actor *a) {
    REMOVE_FROM_MAP(a);
    act(a, 19, SHARED(RAM_sky_dive_state));
}

// 0804F65C
void leave_sky_dive(void *k, Actor *a) { a->offset_y = 0; }

// 0804F36C
void keep_sky_dive(void) {}

// 0804BC88

// 0804F370
void keep_number_followers(void) {}

// 0804BC98

// 0804F374
void delete_replace_behavior(void *o) { RELEASE(o); }

// 0804BCC0

// 0804F668
void leave_drop_in(void *k, Actor *a) { a->offset_y = 0; }

// 0804F37C
void keep_drop_in(void) {}

// 0804BCD0

// 0804E958
void begin_aimed_shot(void *k, Actor *a) { act(a, 20, SHARED(RAM_aimed_shot_state)); }

// 0804F380
void keep_aimed_shot(void) {}

// 0804BCE0

// 0804F384
void keep_energy(void) {}

// 0804BCF0

// 0804F388
void keep_ray(void) {}

// 0804BD00

// 0804F38C
void keep_pause(void) {}

// 0804BD10

// 0804E974
void begin_hurt(void *k, Actor *a) { CHANGE_STATE(a, 9); }

// 0804F390
void delete_hurt(void *o) { RELEASE(o); }

// 0804BD38

// 0804E988
void begin_pounce_action(void *k, Actor *a) { act(a, 18, SHARED(RAM_pounce_state)); }

// 0804F398
void keep_pounce_action(void) {}

// 0804BD48

// 0804F39C
void keep_bounce_action(void) {}

// 0804BD58

// 0804E9A4
void begin_crash_action(Action *k) { k->value = 0; }

// 0804F3A0
void delete_crash_action(void *o) { RELEASE(o); }

// 0804BD68

// 0804E9AC
void begin_janemba_random_teleport(void *k, Actor *a) {
    a->home = a->place;
    int32_t side = CALL(int (*)(int), ROM_random_below)(4);
    TeleportState *s = ALLOCATE(sizeof *s);
    if (s)
        *s = (TeleportState){TABLE_JanembaRandomTeleportState, side};
    SET_STATE(a, s);
}

// 0804F3A8
void keep_janemba_random_teleport(void) {}

// 0804BD78

// 0804F3AC
void keep_split(void) {}

// 0804BD88

// 0804F3B0
void keep_first_sheet(void) {}

// 0804BD98

// 0804E9E8
void begin_shake_action(ShakeAction *k, Actor *a) {
    ShakeState *s = ALLOCATE(sizeof *s);
    if (s)
        s->methods = TABLE_ShakeState;
    k->state = s;
    SET_STATE(a, s);
}

// 0804F3B4
void delete_shake_action(void *o) { RELEASE(o); }

// 0804BDD0

// 0804EA0C
void begin_set_step(const Action *k, Actor *a) { a->step = k->value; }

// 0804F3F4
void delete_set_step(Action *k) {
    if (!k)
        return;
    k->methods = TABLE_SetStepAction;
    RELEASE(k);
}

// 0804BDF8

// 0804EA18
void begin_flash_shot_action(StepAction *k) { k->step = (Point){0, 0}; }

// 0804F408
void delete_flash_shot_action(void *o) { RELEASE(o); }

// 0804C140

// 0804F414
void keep_throw_action(void) {}

// 0804C150

// 0804EA2C
void begin_go_around_player(const ParentAction *k, Actor *a) {
    METHOD(Void2, k->child, 0)(k->child, a);
}

// 0804F680
void leave_go_around_player(const ParentAction *k, Actor *a) {
    METHOD(Void2, k->child, 8)(k->child, a);
}

// 0804F418
void delete_go_around_player(void *k) {
    if (k)
        METHOD(SetNumber, k, 16)(k, 1);
}

// 0804C164

// 0804F42C
void keep_heavy_shot(void) {}

// 0804C174

// 0804F430
void delete_hand_punch_action(void *o) { RELEASE(o); }

// 0804C184

// 0804EA3C
void begin_hop_away(void *k, Actor *a) { act(a, 18, SHARED(RAM_bounce_state)); }

// 0804F438
void delete_hop_away(void *o) { RELEASE(o); }

// 0804C194

// 0804EA58
void begin_punch_right(Action *k) { k->value = 0; }

// 0804F440
void delete_punch_right(void *o) { RELEASE(o); }

// 0804C1A4

// 0804EA60
void begin_animation_19(void *k, Actor *a) {
    a->vulnerable = 0;
    act(a, 19, ACTING_SLOW);
}

// 0804F448
void keep_animation_19(void) {}

// 0804C1B4

// 0804F44C
void keep_die(void) {}

// 0804C1C4

// 0804EA84
void begin_exposed_18(void *k, Actor *a) { act(a, 18, ACTING_SLOW); }

// 0804F690
void leave_exposed_18(void *k, Actor *a) { a->vulnerable = 1; }

// 0804F450
void keep_exposed_18(void) {}

// 0804C1D4

// 0804EAA0
void begin_animation_17(void *k, Actor *a) {
    a->vulnerable = 0;
    act(a, 17, ACTING);
}

// 0804F454
void keep_animation_17(void) {}

// 0804C1FC

// 0804F458
void keep_sticky_ring(void) {}

// 0804C20C

// 0804EAC4
void begin_vegeta_flash(Action *k) { k->value = 0; }

// 0804F45C
void delete_vegeta_flash(void *o) { RELEASE(o); }

// 0804C21C

// 0804F464
void delete_rings(void *o) { RELEASE(o); }

// 0804C22C

// 0804EACC
void begin_four_frames_action(Action *k) { k->value = 0; }

// 0804F46C
void delete_four_frames_action(void *o) { RELEASE(o); }

// 0804C620

// 0804EAF4
void begin_shrug(void *k, Actor *a) { act(a, 21, SHARED(RAM_shrug_state)); }

// 0804F474
void keep_shrug(void) {}

// 0804C630

// 0804EB10
void begin_punch_left(Action *k) { k->value = 0; }

// 0804F478
void delete_punch_left(void *o) { RELEASE(o); }

// 0804C640

// 0804F480
void delete_knock(void *o) { RELEASE(o); }

// 0804C650

// 0804F488
void keep_third_sheet(void) {}

// 0804C660

// 0804EB18
void begin_open_18(void *k, Actor *a) { act(a, 18, ACTING); }

// 0804F6CC
void leave_open_18(void *k, Actor *a) {
    CHANGE_STATE(a, 0);
    a->vulnerable = 1;
}

// 0804F48C
void keep_open_18(void) {}

// 0804C670

// 0804F490
void delete_chase_around(void *o) { RELEASE(o); }

// 0804C680

// 0804EB34
void begin_spawn_helpers(void) {}

// 0804F498
void keep_spawn_helpers(void) {}

// 0804CB00

// 0804F49C
void keep_action_cb00(void) {}

// 0804CB10

// 0804F4A0
void delete_candy_start(void *o) { RELEASE(o); }

// 0804CB38

// 0804EB38
void begin_appear(void *k, Actor *a) { act(a, 18, ACTING_SLOW); }

// 0804F4A8
void keep_appear(void) {}

// 0804CB48

// 0804EB54
void begin_hand_leaving_action(StepAction *k) { k->step = (Point){0, 0}; }

// 0804F4AC
void delete_hand_leaving_action(void *o) { RELEASE(o); }

// 0804CB70

// 0804F4B4
void keep_slash(void) {}

// 0804CB80

// 0804EB5C
void begin_glide(StepAction *k, Actor *a) {
    k->step = (Point){0, 0};
    CHANGE_STATE(a, 1);
}

// 0804F4B8
void delete_glide(void *o) { RELEASE(o); }

// 0804CB90

// 0804EB78
void begin_transform(void *k, Actor *a) { act(a, 20, ACTING_SLOW); }

// 0804F4C0
void keep_transform(void) {}

// 0804CBA0

// 0804F4C4
void keep_short_puff(void) {}

// 0804CFA8

// 0804F4E4
void keep_arena_objects(void) {}

// 0804CFB8

// 0804EB9C
void begin_go_around_start(const ParentAction *k, Actor *a) {
    METHOD(Void2, k->child, 0)(k->child, a);
}

// 0804F6F8
void leave_go_around_start(const ParentAction *k, Actor *a) {
    METHOD(Void2, k->child, 8)(k->child, a);
}

// 0804F4E8
void delete_go_around_start(void *k) {
    if (k)
        METHOD(SetNumber, k, 16)(k, 1);
}

// 0804CFCC

// 0804EBAC
void begin_send_back(void *k, Actor *a) { act(a, 21, SHARED(RAM_send_back_state)); }

// 0804F4FC
void keep_send_back(void) {}

// 0804CFDC

// 0804F500
void delete_bounce_off(void *o) { RELEASE(o); }

// 0804D2A8

// 0804F508
void delete_chase_enemy(void *o) { RELEASE(o); }

// 0804D2B8

// 0804F510
void delete_candy_end(void *o) { RELEASE(o); }

// 0804D2C8

// 0804EBC8
void begin_leave_sheet(void *k, Actor *a) { act(a, 18, ACTING_SLOW); }

// 0804F518
void keep_leave_sheet(void) {}

// 0804D2D8

// 0804F51C
void keep_parts(void) {}

// 0804D68C

// 0804EC04
void begin_janemba_parts(void) {}

// 0804F520
void keep_janemba_parts(void) {}

// 0804D69C

// 0804F524
void keep_teleports(void) {}

// 0804D6AC

// 0804F528
void keep_lob_action(void) {}

// 0804D6BC

// 0804EC08
void begin_next_step(void) {}

// 0804F52C
void keep_next_step(void) {}

// 0804D934

// 0804EC0C
void begin_return(void *k, Actor *a) { SET_STATE(a, SHARED(RAM_return_state)); }

// 0804F530
void keep_return(void) {}

// 0804DE24

// 0804EC1C
void begin_wait_for_helpers(void) {}

// 0804F534
void keep_wait_for_helpers(void) {}

// 0804DF74

// 0804EC20
void begin_wait_for_mini_janemba(void) {}

// 0804F538
void keep_wait_for_mini_janemba(void) {}

// 080499E4

// 0804ED6C
int random_allows(const Condition *c) { return CALL(int (*)(unsigned), ROM_random_test)(c->value); }

// 08049DD8

// 0804ED78
int is_long_after_mark(const Condition *c, const Actor *a) { return CLOCK - a->mark > c->value; }

// 0804A668

// 0804ED98
int is_long_after_first_mark(const Condition *c, const Actor *a) {
    return CLOCK - a->mark1 > c->value;
}

// 0804AA5C

// 0804EDB8
int is_long_after_second_mark(const Condition *c, const Actor *a) {
    return CLOCK - a->mark2 > c->value;
}

// 0804AABC

// 0804E6A0
void enter_weak_condition(Condition *c, Actor *a) {
    CALL(Void1, ROM_enter_condition)(c);
    c->limit = c->value * METHOD(int (*)(Actor *), a, 128)(a) >> 16;
}

// 0804EDD8
int is_weak(const Condition *c, const Enemy *e) { return e->health < c->limit << 10; }

// 0804B188

// 0804EDF0
int player_is_candy(void) { return CANDY_TIME > 0; }

// 0804B6F8

// 0804EE04
int ground_is_clear(void *c, const Actor *a) {
    Rect area;
    CALL(void (*)(Rect *, const Actor *), ROM_actor_bounds)(&area, a);
    return CALL(int (*)(const Rect *, uint32_t *), ROM_tiles_clear)(&area, DISPLAY->occupied);
}

// 0804BC50

// 0804EE24
int is_not_aloft(void) { return 1 - ALOFT; }

// 0804C608

// 0804EE34
int is_aloft(void) { return ALOFT; }

// 0804CB20

// 0804EE40
int player_shows_21(void) { return PLAYER->sheet->animations[21] == PLAYER->animation; }

// 0804CBB0

// 0804EE5C
int step_is(const Condition *c, const Actor *a) { return a->step == c->value; }

// 0804D674

// 0804EE70
int player_shows_not_21(void) { return PLAYER->sheet->animations[21] != PLAYER->animation; }

// 0804D91C

// 0804EE90
int wave_was_returned(void) { return WAVE_STAGE == 1; }

// 0804B7AC

// 0804E920
void enter_candy_hop(Action *s, Actor *a) {
    a->timer = 0;
    a->flags = 56;
    s->value = 0;
}

// 0804F5E8
void leave_candy_hop(void *o) { RELEASE(o); }

// 0804BE60

// 0804EA20
void enter_candy_idle(void *s, Actor *a) {
    a->timer = 0;
    a->flags = 56;
}

// 0804B7D0

// 0804E92C
void enter_missile_state(MissileState *s, Actor *a) {
    s->unknown8 = 0;
    ENTER_PLAIN(s, a);
}

// 0804FC5C
void finish_missile_state(void *s, Actor *a) { CHANGE_STATE(a, 0); }

// 0804C2CC

// 0804EAD4
void enter_placed(const PlaceAction *s, Actor *a) {
    a->timer = 0;
    a->flags = 56;
    a->place = s->place;
    PLAYER_DIED = 0;
}

// 0804F69C
void leave_placed(void *s) {
    CANDY_TIME = 0;
    RELEASE(s);
}

// 0804CCA4

// 0804EB94
void enter_punch_state(void *s, Actor *a) { ENTER_PLAIN(s, a); }

// 0804FC78
void finish_punch_state(void *s, Actor *a) { CHANGE_STATE(a, 0); }

// 0804D334

// 0804EBE4
void enter_aimed_shot_state(void *s, Actor *a) { a->timer = 0; }

// 0804D3A0

// 0804EBEC
void enter_priority_state(void *s, Actor *a) {
    ENTER_PLAIN(s, a);
    a->flags = 55;
}

// 0804D438

// 0804EBFC
void enter_flash_shot(Action *k) { k->value = 0; }

// 0804F730
void leave_flash_shot(FlashState *s, Actor *a) { leave_flash_state(s, a); }

// 0804D7D0

// 0804F764
void leave_vegeta_flash_state(FlashState *s, Actor *a) { leave_flash_state(s, a); }

// 0804B840

// 0804FC70
void finish_paired_state(void *s, Actor *a) { a->timer -= 8; }

// 0804CCCC

// 0804FC8C
void finish_posing(void *s, Actor *a) { act(a, 19, ACTING_SLOW); }

// 0804B230

// 0804F648
void leave_launch_state(void *o) { RELEASE(o); }

// 0804BECC

// 0804F678
void leave_shake(void *o) { RELEASE(o); }

// 0804A758

// 0804F5F0
void leave_dodge(void *o) { RELEASE(o); }

// 0804C338

// 0804F6BC
void leave_portal_punch(void *o) { RELEASE(o); }

// 0804C3CC

// 0804F6C4
void leave_bite_state(void *o) { RELEASE(o); }

// 0804C6B4

// 0804F6E8
void leave_mech_punch_state(void *o) { RELEASE(o); }

// 0804C768

// 0804F6F0
void leave_fall(void *o) { RELEASE(o); }

// 0804D038

// 0804F708
void leave_flight(void *o) { RELEASE(o); }

// 0804C314

// 0804F6B0
void leave_clinging(void *s, Actor *a) {
    a->flags = 56;
    RELEASE(s);
}

// 0804D3C8

// 0804F710
void leave_crash(void *s, Actor *a) {
    a->offset_y = 0;
    RELEASE(s);
}

// 0804D3EC

// 0804F720
void leave_random_teleport_state(void *s, Actor *a) {
    a->vulnerable = 1;
    RELEASE(s);
}

// 0804DF9C

// 0804F7A0
void leave_teleport_state(void *s, Actor *a) {
    a->vulnerable = 1;
    RELEASE(s);
}

// 0804D45C

// 0804F750
void leave_yakon_hop(void *k, Actor *a) { a->offset_y = 0; }

// 0804D714

// 0804F75C
void leave_hand_punch(void *o) { RELEASE(o); }

// 0804D968

// 0804F784
void leave_bounce(void *k, Actor *a) { a->offset_y = 0; }

// 0804DBA8

// 0804F790
void leave_hand_leaving(void *o) { RELEASE(o); }

// 0804DE58

// 0804F798
void leave_animation_state(void *o) { RELEASE(o); }

// 0804E030

// 0804F7B0
void leave_lob_state(void *o) { RELEASE(o); }

// 0804E064

// 0804F7B8
void leave_return_state(void *k, Actor *a) { a->vulnerable = 1; }

// 0804E170

// 0804F7C4
void leave_pounce(void *k, Actor *a) { a->offset_y = 0; }

// 0804E2B0

// 0804F7D0
void leave_super_transformation(void *s, Actor *a) {
    CALL(Void2, ROM_leave_transformation)(s, a);
    RELEASE(s);
}

// 0804C690

// 0804FCBC
void cut_kind_beam_nothing(void) {}

// 0804CC58

// 0804ED4C
int power_down_recovers_not(void) { return 0; }

// 0804E334

// 0804FC54
int teleport_is_calm(void) { return 1; }

// 0804ED50
int teleport_recovers_not(void) { return 0; }

// 08050010
int two_frames_is_over(const void *self, const Actor *a) {
    (void)self;
    return a->state_uintptr_t != TWO_FRAMES_STATE;
}

// 08050028
int dabura_action_is_over(void) { return 1; }

// 0805002C
int second_sheet_is_over(void) { return 1; }

// 08050030
int freeze_is_over(void) { return 1; }

// 08050034
int punch_is_over(const void *self, const Actor *a) {
    (void)self;
    return a->state_uintptr_t != PUNCH_STATE;
}

// 0805004C
int pose_is_over(const void *self, const Actor *a) {
    (void)self;
    return a->state_uintptr_t == ANIMATE_STATE;
}

// 08050060
int call_follower_is_over(const void *self, const Actor *a) {
    (void)self;
    return a->state_uintptr_t != CALL_FOLLOWER_STATE;
}

// 08050078
int animation_18_is_over(const void *self, const Actor *a) {
    (void)self;
    return is_resting(a);
}

// 08050084
int vampire_return_is_over(void) { return 1; }

// 08050088
int sky_dive_is_over(const void *self, const Actor *a) {
    (void)self;
    return a->sheet->animations[19] != a->animation || a->timer >= 248;
}

// 080500A4
int aimed_shot_is_over(const void *self, const Actor *a) {
    (void)self;
    return a->timer > 8;
}

// 080500B0
int random_teleport_is_over(const void *self, const Actor *a) {
    (void)self;
    return !shows_state(a, 17) && !shows_state(a, 19);
}

// 080500D4
int first_sheet_is_over(void) { return 1; }

// 080500D8
int apply_step(const StepAction *self, Actor *a) {
    a->step = self->step_word;
    return 1;
}

// 080500E4
void tick_still_camera(void) {}

// 080500E8
int tick_go_around_player(const OuterAction *self, Actor *a) {
    return METHOD(int (*)(void *, Actor *), self->action, 4)(self->action, a);
}

// 080500F8
int animation_19_is_over(const void *self, const Actor *a) {
    (void)self;
    return a->frame == 3;
}

// 08050104
int exposed_18_is_over(const void *self, const Actor *a) {
    (void)self;
    return a->frame == 3;
}

// 08050110
int animation_17_is_over(const void *self, const Actor *a) {
    (void)self;
    return a->state_uintptr_t != ANIMATE_GUARDED_STATE;
}

// 08050128
int rings_action_is_over(void) { return 1; }

// 0805012C
void tick_swallow_nothing(void) {}

// 08050130
int shrug_is_over(const void *self, const Actor *a) {
    (void)self;
    return a->state_uintptr_t != SHRUG_STATE;
}

// 08050148
int third_sheet_is_over(void) { return 1; }

// 0805014C
int vulnerable_again_is_over(const void *self, const Actor *a) {
    (void)self;
    return a->state_uintptr_t != ANIMATE_GUARDED_STATE;
}

// 08050164
int action_32ac_is_over(const void *self, const Actor *a) {
    (void)self;
    return a->unknown204 != 0;
}

// 08050174
int arena_objects_is_over(void) { return 1; }

// 08050178
int tick_go_across(const OuterAction *self, Actor *a) {
    return METHOD(int (*)(void *, Actor *), self->action, 4)(self->action, a);
}

// 08050188
int send_back_is_over(const void *self, const Actor *a) {
    (void)self;
    return a->state_uintptr_t != SEND_BACK_STATE;
}

// 080501A0
int advance_step(const void *self, Actor *a) {
    (void)self;
    a->step++;
    return 1;
}

// 080501B0
int return_is_over(const void *self, const Actor *a) {
    (void)self;
    return !shows_state(a, 17) && !shows_state(a, 19);
}

// 080501D4
void tick_bang_ball(void *ball) { advance_bang_ball(ball, 1); }

// 080501E0
void tick_no_sprite(void) {}

// 080501E4
void tick_cable_vblank(void) {
    cable_vblank();
    LINK->clock++;
}

// 080501F8
void tick_idle_vblank(void) {}

// 080501FC
void tick_radio_vblank(void) {
    rfu_LMAN_syncVBlank();
    LINK->clock++;
}

// 08050210
int cable_id_is_valid(void) { return LINK->id < 2; }

// 08050224
int idle_id_is_valid(void) { return 0; }

// 08050228
int radio_id_is_valid(void) { return 1; }

// 0805022C
int session_is_ready(void) { return 0; }

// 08050230
int radio_child_is_ready(void) { return 1; }

// 08050234
int radio_parent_is_ready(void) { return 1; }

// 08050238
int refuse_menu_action(void) { return 0; }
