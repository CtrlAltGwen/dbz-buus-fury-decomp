// Small methods: do nothing, make a constant or a field.
#include "../addresses.h"
#include <stdint.h>

typedef void (*Void1)(void *);
typedef void (*Void2)(void *, void *);
typedef void (*SetNumber)(void *, int);
typedef struct {
    int32_t x, y;
} Point;
typedef struct {
    int32_t count;
} Animation;

typedef struct {
    uint8_t unknown0[4];
    const uint8_t *dictionary; // +4: colours
    uint8_t unknown8[76];
    const Animation *animations[]; // +54
} Sheet;

typedef struct {
    uintptr_t methods;          // +000
    int32_t depth;              // +004
    uint8_t flags, unknown9[7]; // +008: bits 4 and 5 = priority
    uint8_t direction, frame;   // +010
    uint16_t timer;             // +012: images passed in the state
    void *state, *motion;       // +014
    uint8_t unknown1C[28];
    const uint8_t *remap; // +038: color conversion requested
    uint8_t unknown3C[20];
    const Animation *animation; // +050
    uint8_t unknown54[4];
    const Sheet *sheet; // +058
    uint8_t unknown5C[280];
    int16_t offset_x, offset_y; // +174: image shift
    uint8_t unknown178[40];
    Point place; // +1A0: in 1/256 of pixel
    uint8_t unknown1A8[36];
    int32_t vulnerable; // +1CC
    uint8_t unknown1D0[20];
    int32_t step;         // +1E4: combat stage, laid and compared by rules
    int32_t mark1, mark2; // +1E8: hours recorded
    uint8_t unknown1F0[24];
    Point home;   // +208: place before disappearance
    int32_t mark; // +210: time noted
    uint8_t unknown214[16];
} Actor;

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
    Actor actor;
    uint8_t unknown224[4];
    Controller controller;
} Ghost; // +228
typedef struct {
    uint8_t unknown0[22];
    int16_t hp, max_hp;
    uint8_t unknown1A[78];
} Member; // +16
typedef struct {
    uint8_t active, unknown1[0x4F7];
    Member roster[9];
} Party; // +4F8
typedef struct {
    Actor actor;
    uint8_t unknown224[28];
    Member member;
} Companion; // +240
typedef struct {
    uint16_t unknown0, held, pressed, released;
} Keys;
typedef struct {
    uint8_t unknown0[0x190];
    uint32_t packet;
} LocalPad; // package to send
typedef struct {
    uint8_t unknown0[0x19C];
    uint32_t packet;
} RemotePad; // received package
typedef struct {
    uint8_t unknown0[0xB0];
    uint32_t *occupied;
} Display; // +B0: squares taken
typedef struct {
    uintptr_t methods;
    int32_t value;
} Action;
typedef struct {
    uint8_t unknown0[16], phase;
} Beam; // +10: 0 as long as the radius is held
typedef struct {
    uintptr_t methods;
    int32_t left;
    Beam *beam;
} BeamState; // +4: remaining energy
typedef struct {
    uintptr_t methods;
    void *ball;
} BallState;
typedef struct {
    uintptr_t methods;
    uint8_t again;
} BlastState;
typedef struct {
    int16_t left, top, right, bottom;
} __attribute__((aligned(4))) Rect16;
typedef struct {
    uintptr_t methods;
    Rect16 area;
    void *source;
} Zone;
typedef struct {
    uintptr_t methods;
    void *inner;
    Rect16 area;
} BoundedSource; // 0804CF94
typedef struct {
    uintptr_t methods;
    int32_t wait;
    Point place;
    int32_t id;
} DropEvent; // 08049ABC
typedef struct {
    uintptr_t methods;
    int32_t kind, amount;
} ExperienceEvent; // 0804A820
typedef struct {
    uintptr_t methods;
    uint8_t unknown4[28];
    int32_t done;
} MoveCommand; // +20
typedef struct {
    uintptr_t methods;
    uint8_t unknown4[44];
    int32_t done;
} SceneryMove; // +30
typedef struct {
    uintptr_t methods;
    uint8_t unknown4[8];
    int32_t done;
} EmoteWait; // +C
typedef struct {
    uintptr_t methods;
    uint8_t unknown4[40];
    int32_t done;
} SceneryJump; // +2C
typedef struct {
    uintptr_t methods;
    void *next;
    int32_t time, done;
} PieceAnimation; // +8, +C
typedef struct {
    uintptr_t methods;
    uint8_t unknown4[16];
    int32_t done;
} AnimationCommand; // +14
typedef struct {
    uintptr_t methods;
    uint8_t unknown4[40];
    int32_t done;
} PanCommand; // +2C
typedef struct {
    uint8_t unknown0[52];
    int32_t shown, unknown38, last;
} Window; // +34, +3C
typedef struct {
    int32_t left, top, right, bottom;
} Rect;
typedef uintptr_t Word;
typedef Word (*Dispatch)(void *, Word);
typedef Word (*DispatchArg)(void *, Word, Word);
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Method of an object: the table contains movements relative to its beginning.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(const uintptr_t *)(object) +                                                         \
            *(const uintptr_t *)(*(const uintptr_t *)(object) + (offset))))

#define PARTY ((Party *)RAM_game)
#define ACTORS ((void *)RAM_actors)
#define DISPLAY ((Display *)RAM_display)
#define KEYS ((const Keys *)RAM_input)
#define LOCAL_PAD ((LocalPad *)RAM_local_pad_002c18)
#define REMOTE_PAD ((RemotePad *)RAM_remote_pad_002dac)
#define RELEASE(o) CALL(Void1, ROM_free_block)(o)
#define ADD_ACTOR(o) CALL(Void2, ROM_append_actor)(ACTORS, o)
#define HAS_SHOT(s, a) METHOD(int (*)(void *, Actor *), s, 28)(s, a)

// Destruction by the +0 method; 1: also release memory.
#define DESTROY(o)                                                                                 \
    do {                                                                                           \
        if (o)                                                                                     \
            METHOD(SetNumber, o, 0)(o, 1);                                                         \
    } while (0)

#define FREE (ROM_free_block | 1)
#define ALLOC (ROM_allocate_block | 1)
void free_instance(void *o);

// Division signed by BIOS.
ALWAYS int bios_divide(int value, int by) {
    register int r0 __asm__("r0") = value;
    register int r1 __asm__("r1") = by;
    __asm__ volatile("svc 6" : "+r"(r0), "+r"(r1) : : "r3", "cc", "memory");
    return r0;
}

// Clears the display memory and turns off the color mixes before opening a screen from the game.
ALWAYS void clear_picture(void) {
    CALL(void (*)(uintptr_t, uint32_t, unsigned), ROM_fill_words)(MEM_VRAM, 0, 0x18000);
    *(volatile uint8_t *)IO_BLDALPHA = 0;
    *(volatile uint8_t *)0x04000053 = 0;
    *(volatile uint16_t *)IO_BLDCNT = 0x3F5F;
}

// The methods are arranged in offsets relative to the beginning of their table.
static inline uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const int32_t *)(table + offset);
}

static void release_child(Word address) {
    void *child = (void *)address;
    CALL(Dispatch, (ROM_call_via_r1 | 1))(child, method(child, 12));
}

// The signed meter precedes the pointers and can change during a reminder.
static void release_list(Word *o, Word table, int index) {
    if (!o)
        return;
    o[0] = table;
    for (int i = 0; i < (int)o[index]; ++i)
        release_child(o[index + 1 + i]);
    free_instance(o);
}

// 0804E500
void begin_nothing(void) {}

// 0804F570
void leave_nothing(void) {}

// 0804F130
void delete_route_action(void *o) { RELEASE(o); }

// 0804E524
void enter_state_nothing(void) {}

// 0804FEAC
void tick_state_nothing(void) {}

// 0804F5B0
void leave_state_nothing(void) {}

// 0804FCB8
void cut_state_nothing(void) {}

// 0804FC50
int state_is_not_calm(void) { return 0; }

// 0804ED44
int state_recovers(void) { return 1; }

// 0804ED48
int candy_state_recovers_not(void) { return 0; }

// 0804F9D4
int state_has_no_shot(void) { return 0; }

// 0804FA90
int state_style_plain(void) { return 2; }

// 0804FCA8
void finish_state_with_priority(void *s, Actor *a) {
    CALL(Void2, ROM_end_state_de94)(s, a);
    a->flags = 55;
}

// 0804E548
void start_command_nothing(void) {}

// 0804FEBC
void tick_command_nothing(void) {}

// 0804FFDC
void tick_camera_command_nothing(void) {}

// 0804FB94
int command_is_done(void) { return 1; }

// 0804FBA8
int move_command_is_done(const MoveCommand *k) { return k->done; }

// 0804ED14
int command_must_be_followed(void) { return 0; }

// 0804F53C
void delete_drawn(void *o) { DESTROY(o); }

// 0804FC40
int drawn_is_visible(void) { return 1; }

// 0804FE9C
void upload_nothing(void) {}

// 0804FE1C
void keep_own_tiles(void) {}

// 0804FC4C
int drawn_ignores_message(void) { return 0; }

// 0804FC3C
int target_mark_is_visible(void) { return 1; }

// 0804F55C
void delete_scene(void *o) { DESTROY(o); }

// 0804F588
void close_scene_nothing(void) {}

// 0804FDDC
void prepare_scene_nothing(void) {}

// 0804FDA0
void scene_vblank_nothing(void) {}

// 0804FDD8
void before_world_actors(void) {}

// 0804FDB8
void after_world_actors(void) {}

// 0804FDC4
int screen_goes_on(void) { return 0; }

// 0804FDBC
int idle_scene_goes_on(void) { return 0; }

// 0804FDC0
int result_scene_ends(const Action *s) { return s->value; }

// 0804FDA4
int start_is_pressed(void) { return KEYS->pressed >> 3 & 1; }

// 0804FDCC
void lighten_menu_actors_nothing(void) {}

// 0804FDD0
void darken_menu_actors_nothing(void) {}

// +34 screen opened by L, +38 screen opened by R, +3C clean drawing, +40 keys.

// 0804F8C4
int page_backdrop_x(void) { return 0; }

// 0804F9A0
int page_backdrop_y(void) { return 0; }

// 0804FE80
int page_has_no_left(void) { return 0; }

// 0804FE84
int map_has_left(void) { return 1; }

// 0804FE88
int world_page_has_left(void) { return 1; }

// 0804FE8C
int page_has_no_right(void) { return 0; }

// 0804FE90
int map_has_right(void) { return 1; }

// 0804FE94
int scanner_has_right(void) { return 1; }

// 0804EEA4
int page_left_scene_none(void) { return 0; }

// 0804EEA8
int page_right_scene_none(void) { return 0; }

// 0804FDD4
void draw_page_nothing(void) {}

// 0804FDC8
void page_keys_nothing(void) {}

// 0804EC2C
void open_map_from_game(void *s) {
    clear_picture();
    CALL(Void1, ROM_open_map_screen)(s);
}

// 0804EC5C
void open_scanner_from_game(void *s) {
    clear_picture();
    CALL(Void1, ROM_open_scanner)(s);
}

// 0804F8FC
int element_has_no_cursor(void) { return 0; }

// 0804FCC0
void element_changed_nothing(void) {}

// 0804FEA0
int element_ignores_keys(void) { return 0; }

// 0804FDB4
int element_accepts_nothing(void) { return 0; }

// 0804F8EC
void redraw_element(void *e, void *screen) { METHOD(Void2, e, 8)(e, screen); }

// 0804F92C
int plain_element_ignores_keys(void) { return 0; }

// 0804FC2C
int choices_left(const Window *w) { return w->shown < w->last; }

// ---------------------------------------------------------------------------
// Actors: methods beyond the displayed objects. Player 0804C9F0 and 0804E1B4, companion 0804DA88,
// two console fighters 0804DB18 (dhere) and
// 0804DD94

// 0804ED58
void actor_enters_nothing(void) {}

// 0804FB84
int actor_in_no_state(void) { return 0; }

// 0804F558
void actor_takes_no_cells(void) {}

// 0804FE7C
void fighter_mark_nothing(void) {}

// 0804FE78
void fighter_fill_nothing(void) {}

// 0804FC18
int fighter_rect_fits(void) { return 1; }

// 0804FC14
int fighter_place_fits(void) { return 1; }

// 0804F894
int full_health_length(void *a, int length) { return length; }

// 0804F898
int member_health_length(Actor *a, int length) {
    const Member *m = METHOD(const Member *(*)(Actor *), a, 128)(a);
    return bios_divide(m->hp * length, m->max_hp);
}

// 0804F874
int enemy_health_length(const Enemy *e, int length) {
    return CALL(int (*)(int, int), ROM_divide)(e->definition->health, (e->health >> 10) * length);
}

// 0804ECC0
void fighter_replace_behavior_nothing(void) {}

// 0804ECB0
void enemy_replace_behavior(Enemy *e, int n) {
    CALL(SetNumber, ROM_replace_behavior)(&e->controller, n);
}

// 0804ECC4
void ghost_replace_behavior(Ghost *g, int n) {
    CALL(SetNumber, ROM_replace_behavior)(&g->controller, n);
}

// 0804EC9C
void fighter_push_behavior_nothing(void) {}

// 0804EC8C
void enemy_push_behavior(Enemy *e, int n) { CALL(SetNumber, ROM_push_behavior)(&e->controller, n); }

// 0804ECA0
void ghost_push_behavior(Ghost *g, int n) { CALL(SetNumber, ROM_push_behavior)(&g->controller, n); }

// 0804ECE4
void fighter_pop_behavior_nothing(void) {}

// 0804ECD4
void enemy_pop_behavior(Enemy *e) { CALL(Void1, ROM_pop_behavior)(&e->controller); }

// 0804ECE8
void ghost_pop_behavior(Ghost *g) { CALL(Void1, ROM_pop_behavior)(&g->controller); }

// 0804FDE4
void fighter_dies_nothing(void) {}

// 0804F860
const uintptr_t *enemy_finish_program(const Enemy *e) { return e->finish; }

// 0804F86C
const uintptr_t *fighter_finish_program(void) {
    return (const uintptr_t *)DATA_in_fighter_finish_program;
}

// 0804FC1C
int enemy_answer_7c(void) { return 0; }

// 0804FC24
int ghost_answer_7c(void) { return 0; }

// 0804F840
Member *player_member(void) { return &PARTY->roster[PARTY->active]; }

// 0804F858
Member *companion_member(Companion *c) { return &c->member; }

// 0804F8B8
int enemy_full_health(const Enemy *e) { return e->definition->health; }

// 0804F8C8
const Keys *player_keys(void) { return KEYS; }

// 0804F8D4
const void *local_fighter_keys(void) { return LOCAL_PAD; }

// 0804F8E0
const void *remote_fighter_keys(void) { return REMOTE_PAD; }

// 0804FBF0
int player_is_local(void) { return 1; }

// 0804FBF4
int local_fighter_is_local(void) { return 1; }

// 0804FBF8
int remote_fighter_is_not_local(void) { return 0; }

// 0804FC20
int player_answer_8c(void) { return 1; }

// 0804F944
void actor_pixel_place(Point *out, const Actor *a) {
    *out = (Point){a->place.x >> 8, a->place.y >> 8};
}

// ---------------------------------------------------------------------------
// Techniques: +1C, a shot or a ray is held; +20, its genre as long as it is, 2 if not. Played by
// target_is_shooting (08029A60) and
// target_is_aming (08030084).

// 0804F9D8
int big_bang_has_ball(const BallState *s) { return s->ball != 0; }

// 0804FA94.
int big_bang_style(void *s, Actor *a) { return HAS_SHOT(s, a) ? 13 : 2; }

// 0804F9E8
int masenko_has_shot(const BeamState *s) { return s->beam != 0; }

// 0804FAAC.
int masenko_style(void *s, Actor *a) { return HAS_SHOT(s, a) ? 7 : 2; }

// 0804F9F8
int final_flash_is_charging(const BallState *s) { return s->ball == 0; }

// 0804FAC4.
int final_flash_style(void *s, Actor *a) { return HAS_SHOT(s, a) ? 11 : 2; }

// 0804FA08
int beam_is_held(const BeamState *s) { return s->beam && !s->beam->phase; }

// 0804FADC.
int beam_style(void *s, Actor *a) { return HAS_SHOT(s, a) ? 5 : 2; }

// 0804FA1C
int kamekameha_is_held(const BeamState *s) { return s->beam && !s->beam->phase; }

// 0804FAF4.
int kamekameha_style(void *s, Actor *a) { return HAS_SHOT(s, a) ? 8 : 2; }

// 0804FA30
int energy_blast_is_near(const BlastState *s, const Actor *a) { return s->again || a->timer < 16; }

// 0804FB0C.
int energy_blast_style(void *s, Actor *a) { return HAS_SHOT(s, a) ? 4 : 2; }

// 0804FA44
int banshee_blast_is_held(const BeamState *s) { return s->beam && !s->beam->phase; }

// 0804FB24.
int banshee_blast_style(void *s, Actor *a) { return HAS_SHOT(s, a) ? 14 : 2; }

// 0804FA58
int burning_attack_has_ball(const BallState *s) { return s->ball != 0; }

// 0804FB3C.
int burning_attack_style(void *s, Actor *a) { return HAS_SHOT(s, a) ? 10 : 2; }

// 0804FA68
int big_bang_kamehameha_is_held(const BeamState *s) { return s->beam && !s->beam->phase; }

// 0804FB54.
int big_bang_kamehameha_style(void *s, Actor *a) { return HAS_SHOT(s, a) ? 17 : 2; }

// 0804FA7C
int electric_kamehameha_is_held(const BeamState *s) { return s->beam && !s->beam->phase; }

// 0804FB6C.
int electric_kamehameha_style(void *s, Actor *a) { return HAS_SHOT(s, a) ? 6 : 2; }

// 0804F320
void end_handler_nothing(void) {}

// 0804F138
void delete_frozen_handler(void *o) { RELEASE(o); }

// 0804FCDC
void grabbed_no_knock_back(void) {}

// 0804FC48
int event_kind_plain(void) { return 0; }

// 0804FC44
int drop_event_kind(void) { return 0; }

// 0804F100
void delete_event(void *o) { DESTROY(o); }

// 0804F0A0
void keep_event_9670(void) {}

// 0804F7E0
void run_event_9670(void) {}

// 0804F0EC
void delete_drop_event(void *o) { DESTROY(o); }

// 0804F7E4
void run_drop_event(const DropEvent *e) {
    Point speed;
    speed.x = CALL(int (*)(int), ROM_random_below)(512) - 256;
    speed.y = CALL(int (*)(int), ROM_random_below)(512) - 256;
    ADD_ACTOR(CALL(void *(*)(void *, int, const Point *, const Point *),
                   ROM_create_pickup)(0, -e->id, &e->place, &speed));
}

// 0804F82C
void run_experience_event(const ExperienceEvent *e) {
    CALL(void (*)(Party *, int), ROM_award_active)(PARTY, e->amount);
}

// 0804FC58
void use_inert_zone(void) {}

// 0804FBE0
int zone_is_target(const Zone *z) { return METHOD(int (*)(void *), z->source, 16)(z->source); }

// 0804FB90
int zone_is_not_kept(void) { return 0; }

// 0804FB88
int pickup_zone_is_kept(void) { return 1; }

// 0804FB8C
int drop_zone_is_kept(void) { return 1; }

// 0804F090
void destroy_once_source(void) {}

// 0804F114
void destroy_a_source(void) {}

// 0804F140
void delete_height_source(void *o) { RELEASE(o); }

// 0804F160
void destroy_always_source(void) {}

// 0804F1E8
void destroy_pressed_source(void) {}

// 0804F258
void delete_entry_source(void *o) { RELEASE(o); }

// 0804F260
void destroy_key_source(void) {}

// 0804F410
void destroy_facing_source(void) {}

// 0804F4C8
void delete_bounded_source(BoundedSource *s) {
    if (s->inner)
        METHOD(Void1, s->inner, 0)(s->inner);
    RELEASE(s);
}

// 0804FD74
void trigger_bounded_source(BoundedSource *s, Zone *z, Actor *a) {
    z->source = s->inner;
    z->area = s->area;
    s->inner = 0;
    RELEASE(s);
    METHOD(void (*)(void *, Zone *, Actor *), z->source, 4)(z->source, z, a);
}

// 0804ED54
int bounded_source_ready(void) { return 1; }

// 0804F9C0
int source_leaves_a(void) { return 0; }

// 0804F9C4
int a_source_takes_a(void) { return 1; }

// 0804F9C8
int pressed_source_takes_a(void) { return 1; }

// 0804FBD0
int source_is_no_target(void) { return 0; }

// 0804FBD4
int a_source_is_target(void) { return 1; }

// 0804FBD8
int pressed_source_is_target(void) { return 1; }

// 0804FBDC
int facing_source_is_target(void) { return 1; }

// 0804ED28
int face_command_may_end(void) { return 1; }

// 0804ED2C
int place_command_may_end(void) { return 1; }

// 0804ED30
int eye_height_may_end(void) { return 1; }

// 0804ED34
int scenery_place_may_end(void) { return 1; }

// 0804ED38
int eye_place_may_end(void) { return 1; }

// 0804ED3C
int eye_may_end(void) { return 1; }

// 0804ED40
int eye_heading_may_end(void) { return 1; }

// 0804FBAC
int scenery_move_is_done(const SceneryMove *k) { return k->done; }

// 0804FBC0
int emote_wait_is_done(const EmoteWait *k) { return k->done; }

// 0804FBC4
int scenery_jump_is_done(const SceneryJump *k) { return k->done; }

// 0804EC24
void start_piece_animation(PieceAnimation *k) { k->time = 0; }

// 0804FBC8
int piece_animation_is_done(const PieceAnimation *k) { return k->done; }

// 0804FBCC
int animation_command_is_done(const AnimationCommand *k) { return k->done; }

// ---------------------------------------------------------------------------
// Camera. Movement: +4 beginning, +8 end, +C one image. A command that is also a movement
// (0804B894, with its second table in 0804B8C0) receives
// The call of the command suite and the camera; the relays of the mother classes 0804AB7C and
// 0804A7E4

// 0804E520
void start_motion_nothing(void) {}

// 0804F59C
void delete_motion(void *o) { DESTROY(o); }

// 0804F674
void keep_no_motion(void) {}

// 0804E674
void relay_motion_start(void *m) { METHOD(Void1, m, 16)(m); }

// 0804F5FC
void relay_motion_end(void *m) { METHOD(Void1, m, 20)(m); }

// 0804FF84
void relay_motion_tick(void *m) { METHOD(Void1, m, 24)(m); }

// 0804ECF8
void motion_starts_nothing(void) {}

// 0804ECFC
void motion_deletes_itself(void *o) { DESTROY(o); }

// 0804E6E8
void relay_command_start(void *k, void *list) { METHOD(Void2, k, 20)(k, list); }

// 0804FFE0
void relay_command_tick(void *k, void *list) { METHOD(Void2, k, 24)(k, list); }

// 0804ED18
int relay_command_may_end(void *k) { return METHOD(int (*)(void *), k, 32)(k); }

// 0804F064
void command_starts_nothing(void) {}

// 0804F074
void command_ticks_nothing(void) {}

// 0804F06C
int relayed_command_is_done(void) { return 1; }

// 0804F070
int pan_is_done(const PanCommand *k) { return k->done; }

// 0804F068
int relayed_command_must_be_followed(void) { return 0; }

// 0804ED10
void pan_method_28(void) {}

// 0804F07C
void delete_path(void *o) { DESTROY(o); }

// 0804FE98
void end_path_nothing(void) {}

// 0804FCC4
void wander_settles_nothing(void) {}

// 0804FE74
void layer_vblank_nothing(void) {}

// 0804F9BC
int layer_ignores_message(void) { return 0; }

// 0804F9CC
int task_waits(void) { return 1; }

// 0804F9D0
int task_is_instant(void) { return 0; }

// 0804FEA8
int task_is_done(void) { return 1; }

// 0804FC28
int always_true_96b4(void) { return 1; }

// 0804F1C4
void delete_wave_layer(void *w) {
    CALL(void (*)(void *, int), ROM_display_hide_layer)(DISPLAY, 0);
    DESTROY(w);
}

Word dispatch_04(void *o) { return CALL(Dispatch, (ROM_call_via_r1 | 1))(o, method(o, 4)); }

Word dispatch_1c(void *o, Word arg) {
    return CALL(DispatchArg, (ROM_call_via_r2 | 1))(o, arg, method(o, 28));
}

void free_instance(void *o) { CALL(Void1, FREE)(o); }

void release_4c8c(Word *o) { release_list(o, TABLE_Sequence, 2); }

void release_54d4(Word *o) { release_list(o, TABLE_AllOfGroup, 1); }

void rect_midpoint(Point *out, const Rect *r) {
    *out = (Point){(r->left + r->right) >> 1, (r->top + r->bottom) >> 1};
}

Word *new_palette_fade(Word *o, Word duration) {
    if (!o)
        o = CALL(Word * (*)(unsigned), ALLOC)(0x40c);
    if (o) {
        CALL(Void1, (ROM_init_palette_fade | 1))(o);
        o[0] = TABLE_FadeToBlack;
        o[0x101] = 0;
        o[0x102] = duration;
    }
    return o;
}
