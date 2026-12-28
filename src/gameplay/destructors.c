// Destructors emitted by the original C++ compiler.
#include "../addresses.h"
#include <stdint.h>

typedef void (*Destroy)(void *, int);
typedef void (*Void1)(void *);
typedef struct {
    uintptr_t methods;
} Object;

typedef struct {
    uintptr_t methods;
    int32_t depth;             // +4
    uint8_t flags, pad9[3];    // +8
    uint16_t tile, tile_bytes; // +C
} TiledSprite;

typedef struct {
    uint8_t users, pad1;
    int16_t tile;
} SharedTiles; // -1: no tiles
typedef struct {
    uintptr_t methods;
    uint8_t unknown4[8];
    SharedTiles *tiles;
} SharedSprite; // +C
typedef struct {
    uint8_t bytes[52];
} Canvas;
typedef struct {
    Object base;
    int32_t unknown4;
    Canvas canvas;
} TitleScene; // +8
typedef struct {
    TiledSprite sprite;
    Canvas canvas;
} RoundClock; // +10
typedef struct {
    TiledSprite sprite;
    int32_t unknown10[2];
    Canvas canvas;
} TimeDisplay; // +18
typedef struct {
    uint8_t unknown0[44];
    void *timer;
} TimerOwner; // +2C
typedef struct {
    TiledSprite sprite;
    int32_t unknown10;
    TimerOwner *owner;
    Canvas canvas;
} FormTimerSprite; // +14, +18
typedef struct Command {
    uintptr_t methods;
    struct Command *next;
} Command;
typedef struct {
    Command base;
    uintptr_t motion;
} PanCommand; // +8: second table, camera movement
typedef struct {
    uintptr_t methods;
    uint8_t unknown4[8];
    void *action;
} Zone; // +C
typedef struct {
    Object base;
    int32_t unknown4[2];
    void *actor;
} HoldScene; // +C
typedef struct {
    Object base;
    int32_t unknown4[2];
    void *next;
} FlatPiece; // +C
typedef struct {
    uint8_t unknown0[0x18C];
    void *commands;
} PlacedActor; // +18C
typedef void (*Void2)(void *, void *);
typedef struct {
    uint8_t unknown0[0x18];
    void *badge;
} Hud; // +18 (00a000)
typedef struct {
    TiledSprite sprite;
    int32_t unknown10[2];
    Hud *hud;
} Badge; // +18
typedef struct {
    TiledSprite sprite;
    uint8_t unknown10[0x24];
    Canvas canvas, blank;
} FusionDance; // +34, +68
typedef struct {
    TiledSprite sprite;
    uint8_t unknown10[12];
    Canvas canvas;
} Caption; // +1C
typedef struct {
    uintptr_t methods;
    void *action;
} OuterAction; // +4: internal action
typedef struct {
    Object base;
    int32_t unknown4[2];
    void *commands;
} Piece; // +C: "effect" of src/gameplay/scenery.c

typedef struct {
    uintptr_t methods;
    uint8_t unknown4[0x188];
    void *commands; // +18C: current scenario commands ("effect" of src/gameplay/actor.c)
    uint8_t unknown190[0x20];
    void *movement; // +1B0: moving one item
    uint8_t unknown1b4[0x78];
    void *form; // +22C: form of a player
} Actor;

typedef void (*Void2B)(void *, uintptr_t);
typedef uintptr_t Word;
#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))

// Table of methods: Each word is a move from the beginning of the table.
#define METHOD(type, object, offset)                                                               \
    ((type)(*(uintptr_t *)(object) + *(const int32_t *)(*(uintptr_t *)(object) + (offset))))

// Basic classes.
#define SCENE_TABLE TABLE_Scene

#define LINK_SESSION_TABLE TABLE_LinkSession
#define ELEMENT_TABLE TABLE_Element
#define CHANNEL_TABLE TABLE_BaseChannel
#define MOVEMENT_TABLE TABLE_Movement
#define TILED_SPRITE_TABLE TABLE_TiledSprite
#define TASK_TABLE TABLE_Task
#define CAMERA_MOTION_TABLE TABLE_CameraMotion
#define COMMAND_TABLE TABLE_Command
#define LINK_ALARM_TABLE TABLE_LinkAlarm
#define TIMED_EVENT_TABLE TABLE_TimedEvent
#define SHARED_SPRITE_TABLE TABLE_TileHolder
#define ZONE_TABLE TABLE_Zone
#define SPRITE_TABLE TABLE_Sprite
#define LAYER_TABLE TABLE_Layer
#define FORM_TIMER_TABLE TABLE_FormTimer
#define NO_TILE 0xffff
#define ACTORS ((void *)RAM_actors)
#define free_block(o) CALL(Void1, ROM_free_block)(o)
#define free_tiles(tile) CALL(void (*)(void *, int), ROM_free_tiles)(ACTORS, tile)
#define destroy_canvas(c, release) CALL(Destroy, ROM_destroy_canvas)(c, release)
#define reset_state(a) CALL(Void1, ROM_reset_state)(a)

// Basic destructors of other slices.
#define DESTROY_MENU ROM_destroy_menu

#define DESTROY_HUD ROM_destroy_hud
#define DESTROY_STILL ROM_destroy_still
#define DESTROY_ACTOR ROM_destroy_actor
#define DESTROY_SHADOWED ROM_destroy_shadowed
#define DESTROY_CONDITION ROM_destroy_condition

// Tables that their own destructor is putting back.
#define BADGE_TABLE TABLE_Badge

#define GO_AROUND_TABLE TABLE_GoAroundPlayerAction
#define GO_ACROSS_TABLE TABLE_GoAroundStartAction
#define COMPANION_TABLE TABLE_Player
#define PLAYER (*(Actor **)RAM_player)
#define DESTROY_PICKUP ROM_destroy_pickup
#define DESTROY_COMPANION ROM_destroy_companion
#define DESTROY_PLAYER ROM_destroy_player
#define DESTROY_MAP_SCREEN ROM_destroy_map_screen
#define DESTROY_COMMAND ROM_destroy_command

// Common end: there is only the basic class.
ALWAYS void finish(void *o, uintptr_t base_table, int release) {
    ((Object *)o)->methods = base_table;
    if (release)
        free_block(o);
}

// The base class has its own destructor.
ALWAYS void delete_as(void *o, int release, uintptr_t base) {
    CALL(Destroy, base)(o, 0);
    if (release)
        free_block(o);
}

ALWAYS void delete_object(void *o) {
    if (o)
        METHOD(Destroy, o, 0)(o, 1);
}

ALWAYS void drop_next(Command *c) {
    c->methods = COMMAND_TABLE;
    delete_object(c->next);
}

ALWAYS void delete_zone(Zone *z, int release) {
    z->methods = ZONE_TABLE;
    METHOD(Void1, z->action, 0)(z->action);
    if (release)
        free_block(z);
}

ALWAYS void drop_tiles(TiledSprite *s) {
    s->methods = TILED_SPRITE_TABLE;
    if (s->tile != NO_TILE)
        free_tiles(s->tile);
    s->methods = SPRITE_TABLE;
}

ALWAYS void delete_tiled(TiledSprite *s, int release) {
    drop_tiles(s);
    if (release)
        free_block(s);
}

// The last user returns the tiles.
ALWAYS void drop_shared_tiles(SharedSprite *s) {
    s->methods = SHARED_SPRITE_TABLE;
    SharedTiles *t = s->tiles;
    if (--t->users == 0 && t->tile != -1) {
        free_tiles(t->tile);
        t->tile = -1;
    }
    s->methods = SPRITE_TABLE;
}

// A scenario command destroys the next one first.
ALWAYS void delete_command(Command *c, int release) {
    c->methods = COMMAND_TABLE;
    delete_object(c->next);
    if (release)
        free_block(c);
}

// The internal action is made by its +C method.
ALWAYS void delete_outer(OuterAction *o, uintptr_t table, int release) {
    o->methods = table;
    METHOD(Void1, o->action, 12)(o->action);
    if (release)
        free_block(o);
}

ALWAYS void delete_piece(Piece *p, int release) {
    delete_object(p->commands);
    finish(p, SPRITE_TABLE, release);
}

// The methods are arranged in offsets relative to the beginning of their table.
static inline uintptr_t method(const void *object, unsigned offset) {
    uintptr_t table = *(const uintptr_t *)object;
    return table + *(const int32_t *)(table + offset);
}

// 080508C4
void destroy_scene(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 080508D8
void destroy_link_session(Object *o) { o->methods = LINK_SESSION_TABLE; }

// 080508E4
void destroy_request(Object *o, int release) { finish(o, TIMED_EVENT_TABLE, release); }

// 080508F8
void destroy_sprite_49274(Object *o, int release) { finish(o, SPRITE_TABLE, release); }

// 0805090C
void destroy_element(Object *o) { o->methods = ELEMENT_TABLE; }

// 08050918
void destroy_title(TitleScene *o, int release) {
    destroy_canvas(&o->canvas, 0);
    finish(&o->base, SCENE_TABLE, release);
}

// 0805093C
void destroy_versus_channel(Object *o, int release) { finish(o, CHANNEL_TABLE, release); }

// 08050950
void destroy_channel(Object *o, int release) { finish(o, CHANNEL_TABLE, release); }

// 08050964
void destroy_base_channel(Object *o, int release) { finish(o, CHANNEL_TABLE, release); }

// 08050978
void destroy_logo(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 0805098C
void destroy_button_scene(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 080509A0
void destroy_disc(Object *o, int release) { finish(o, LAYER_TABLE, release); }

// 080509B4
void destroy_neutral_scene(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 080509C8
void destroy_movement(Object *o) { o->methods = MOVEMENT_TABLE; }

// 080509D4
void destroy_tab(Object *o, int release) { finish(o, ELEMENT_TABLE, release); }

// 080509E8
void destroy_tile_layer(Object *o, int release) { finish(o, LAYER_TABLE, release); }

// 080509FC
void destroy_round_scene(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08050A10
void destroy_versus_scene(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08050A24
void destroy_load_screen(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08050A3C
void destroy_world_scene(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08050A50
void destroy_title_menu2(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08050A68
void destroy_save_screen(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08050A80
void destroy_blank_layer(Object *o, int release) { finish(o, LAYER_TABLE, release); }

// 08050A94
void destroy_enemy_death(Object *o, int release) { finish(o, TIMED_EVENT_TABLE, release); }

// 08050AA8
void destroy_neutral_scene2(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08050ABC
void destroy_equipment(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08050AD4
void destroy_world_fade_in(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08050AE8
void destroy_horizon_layer(Object *o, int release) { finish(o, LAYER_TABLE, release); }

// 08050AFC
void destroy_cable_session(Object *o, int release) { finish(o, LINK_SESSION_TABLE, release); }

// 08050B10
void destroy_idle_session(Object *o, int release) { finish(o, LINK_SESSION_TABLE, release); }

// 08050B24
void destroy_event_49670(Object *o, int release) { finish(o, TIMED_EVENT_TABLE, release); }

// 08050B38
void destroy_tiled_sprite(TiledSprite *s) { drop_tiles(s); }

// 08050B68
void destroy_task(Object *o, int release) { finish(o, TASK_TABLE, release); }

// 08050B7C
void destroy_member_revival(Object *o, int release) { finish(o, TIMED_EVENT_TABLE, release); }

// 08050B90
void destroy_world_fade_out(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08050BA4
void destroy_saving_screen(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08050BBC
void destroy_slot_screen(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08050BD4
void destroy_status(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08050BEC
void destroy_save_zone(Zone *z, int release) { delete_zone(z, release); }

// 08050C14
void destroy_dojo_channel(Object *o, int release) { finish(o, CHANNEL_TABLE, release); }

// 08050C28
void destroy_choosing_channel(Object *o, int release) { finish(o, CHANNEL_TABLE, release); }

// 08050C3C
void destroy_silent_channel(Object *o, int release) { finish(o, CHANNEL_TABLE, release); }

// 08050C50
void destroy_camera_motion(Object *o) { o->methods = CAMERA_MOTION_TABLE; }

// 08050C5C
void destroy_still_layer(Object *o, int release) { finish(o, LAYER_TABLE, release); }

// 08050C70
void destroy_journal(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08050C88
void destroy_options(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08050CA0
void destroy_frame_wait(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08050CB4
void destroy_inert_zone(Zone *z, int release) { delete_zone(z, release); }

// 08050CDC
void destroy_chance(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08050CF4
void destroy_peer_channel(Object *o, int release) { finish(o, CHANNEL_TABLE, release); }

// 08050D08
void destroy_meeting_channel(Object *o, int release) { finish(o, CHANNEL_TABLE, release); }

// 08050D1C
void destroy_drop_request(Object *o, int release) { finish(o, TIMED_EVENT_TABLE, release); }

// 08050D30
void destroy_command(Command *c, int release) {
    drop_next(c);
    if (release)
        free_block(c);
}

// 08050D5C
void destroy_link_alarm(Object *o, int release) { finish(o, LINK_ALARM_TABLE, release); }

// 08050D70
void destroy_timed_event(Object *o) { o->methods = TIMED_EVENT_TABLE; }

// 08050D7C
void destroy_players_screen(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08050D94
void destroy_link_slot_screen(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08050DAC
void destroy_trade_done(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08050DC4
void destroy_break_timer(Object *o, int release) { finish(o, TIMED_EVENT_TABLE, release); }

// 08050DD8
void destroy_passage(Zone *z, int release) { delete_zone(z, release); }

// 08050E00
void destroy_script_zone(Zone *z, int release) { delete_zone(z, release); }

// 08050E28
void destroy_if_near(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08050E40
void destroy_if_near2(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08050E58
void destroy_tabs(Object *o, int release) { finish(o, ELEMENT_TABLE, release); }

// 08050E6C
void destroy_drop(void *o, int release) { delete_as(o, release, DESTROY_SHADOWED); }

// 08050E84
void destroy_delete_question(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08050E9C
void destroy_dialogue_scene(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08050EB0
void destroy_inventory(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08050EC8
void destroy_pickup_zone(Zone *z, int release) { delete_zone(z, release); }

// 08050EF0
void destroy_after_mark(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08050F08
void destroy_if_melee(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08050F20
void destroy_if_in_view(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08050F38
void destroy_exchange_channel(Object *o, int release) { finish(o, CHANNEL_TABLE, release); }

// 08050F4C
void destroy_script_task(Object *o, int release) { finish(o, TASK_TABLE, release); }

// 08050F60
void destroy_speech(Object *o, int release) { finish(o, TASK_TABLE, release); }

// 08050F74
void destroy_dialogue_alarm(Object *o, int release) { finish(o, LINK_ALARM_TABLE, release); }

// 08050F88
void destroy_solid_path(Object *o) { o->methods = MOVEMENT_TABLE; }

// 08050F94
void destroy_bound_wander(Object *o) { o->methods = MOVEMENT_TABLE; }

// 08050FA0
void destroy_bullet(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08050FDC
void destroy_shard(SharedSprite *s, int release) {
    drop_shared_tiles(s);
    if (release)
        free_block(s);
}

// 08051030
void destroy_line_shot(TiledSprite *s, int release) { delete_tiled(s, release); }

// 0805106C
void destroy_plain_world_scene(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08051080
void destroy_palette_fade(Object *o) { o->methods = SCENE_TABLE; }

// 0805108C
void destroy_mosaic_in(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 080510A0
void destroy_exit_zone(Zone *z, int release) { delete_zone(z, release); }

// 080510C8
void destroy_drop_zone(Zone *z, int release) { delete_zone(z, release); }

// 080510F0
void destroy_when_aligned(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08051108
void destroy_dojo_wait_channel(Object *o, int release) { finish(o, CHANNEL_TABLE, release); }

// 0805111C
void destroy_active_element(Object *o) { o->methods = ELEMENT_TABLE; }

// 08051128
void destroy_label(Object *o, int release) { finish(o, ELEMENT_TABLE, release); }

// 0805113C
void destroy_burst_flash(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08051178
void destroy_bomb(TiledSprite *s, int release) { delete_tiled(s, release); }

// 080511B4
void destroy_fixed_pickup(void *o, int release) { delete_as(o, release, DESTROY_STILL); }

// 080511CC
void destroy_rocket(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08051208
void destroy_round_clock(RoundClock *c, int release) {
    destroy_canvas(&c->canvas, 0);
    delete_tiled(&c->sprite, release);
}

// 0805124C
void destroy_dojo(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08051264
void destroy_fusion_game(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08051278
void destroy_title_menu(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08051290
void destroy_settings(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 080512A8
void destroy_menu_fade_in(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 080512BC
void destroy_scanner(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 080512D0
void destroy_mosaic_out(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 080512E4
void destroy_member_screen(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 080512FC
void destroy_trade_screen(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08051314
void destroy_after_mark1(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 0805132C
void destroy_if_mashing(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08051344
void destroy_if_far(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 0805135C
void destroy_camera_shake(Object *o, int release) { finish(o, CAMERA_MOTION_TABLE, release); }

// 08051370
void destroy_window_task(Object *o, int release) { finish(o, TASK_TABLE, release); }

// 08051384
void destroy_silent_alarm(Object *o, int release) { finish(o, LINK_ALARM_TABLE, release); }

// 08051398
void destroy_pan_motion(Object *o) { o->methods = CAMERA_MOTION_TABLE; }

// 080513A4
void destroy_flight(Object *o, int release) { finish(o, MOVEMENT_TABLE, release); }

// 080513B8
void destroy_experience_event(Object *o, int release) { finish(o, TIMED_EVENT_TABLE, release); }

// 080513CC
void destroy_sticky_shot(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08051408
void destroy_wave(Object *o, int release) { finish(o, SPRITE_TABLE, release); }

// 0805141C
void destroy_caption_scene(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08051430
void destroy_cannot_drop(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08051448
void destroy_equipment_choice(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08051460
void destroy_menu_fade_out(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08051474
void destroy_database(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08051488
void destroy_world_page(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 0805149C
void destroy_plain_flash(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 080514B0
void destroy_after_mark2(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 080514C8
void destroy_if_follower_count(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 080514E0
void destroy_if_weak(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 080514F8
void destroy_camera_pan(Object *o, int release) { finish(o, CAMERA_MOTION_TABLE, release); }

// 0805150C
void destroy_countdown_command(void *o, int release) {
    destroy_command(o, 0);
    if (release)
        free_block(o);
}

// 08051524
void destroy_pan_base(Command *c, int release) {
    drop_next(c);
    if (release)
        free_block(c);
}

// 08051550
void destroy_tile_holder(SharedSprite *s) { drop_shared_tiles(s); }

// 08051598
void destroy_orbit(Object *o, int release) { finish(o, MOVEMENT_TABLE, release); }

// 080515AC
void destroy_freeze_shot(TiledSprite *s, int release) { delete_tiled(s, release); }

// 080515E8
void destroy_status_from_game(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08051600
void destroy_item_screen(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08051618
// 08051B9C.
void destroy_if_strike_lands_sideways(void *o, int release) {
    delete_as(o, release, DESTROY_CONDITION);
}

// 08051630
void destroy_hop_command(void *o, int release) {
    destroy_command(o, 0);
    if (release)
        free_block(o);
}

// 08051648
void destroy_face_actor_command(void *o, int release) {
    destroy_command(o, 0);
    if (release)
        free_block(o);
}

// 08051660
void destroy_glide_command(void *o, int release) {
    destroy_command(o, 0);
    if (release)
        free_block(o);
}

// 08051678
void destroy_remove_actor_command(void *o, int release) {
    destroy_command(o, 0);
    if (release)
        free_block(o);
}

// 08051690
void destroy_jump_task(Object *o, int release) { finish(o, TASK_TABLE, release); }

// 080516A4
void destroy_meeting(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 080516BC
void destroy_still_movement(Object *o, int release) { finish(o, MOVEMENT_TABLE, release); }

// 080516D0
void destroy_rock(TiledSprite *s, int release) { delete_tiled(s, release); }

// 0805170C
void destroy_text_strip(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08051748
void destroy_exchange(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08051760
void destroy_equip_menu(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08051778
void destroy_skill_screen(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08051790
void destroy_skills(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 080517A8
void destroy_deciding_channel(Object *o, int release) { finish(o, CHANNEL_TABLE, release); }

// 080517BC
void destroy_signal_zone(Zone *z, int release) { delete_zone(z, release); }

// 080517E4
void destroy_if_punch_reaches(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 080517FC
void destroy_if_touching(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08051814
void destroy_if_punching(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 0805182C
void destroy_if_candy(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08051844
void destroy_radio_child_session(Object *o, int release) { finish(o, LINK_SESSION_TABLE, release); }

// 08051858
void destroy_fighter_channel(Object *o, int release) { finish(o, CHANNEL_TABLE, release); }

// 0805186C
void destroy_stop_camera_command(void *o, int release) {
    destroy_command(o, 0);
    if (release)
        free_block(o);
}

// 08051884
void destroy_burst_command(void *o, int release) {
    destroy_command(o, 0);
    if (release)
        free_block(o);
}

// 0805189C
void destroy_replace_command(void *o, int release) {
    destroy_command(o, 0);
    if (release)
        free_block(o);
}

// 080518B4
void destroy_menu_label(Object *o, int release) { finish(o, ELEMENT_TABLE, release); }

// 080518C8
void destroy_own_path(Object *o, int release) { finish(o, MOVEMENT_TABLE, release); }

// 080518DC
void destroy_own_wander(Object *o, int release) { finish(o, MOVEMENT_TABLE, release); }

// 080518F0
void destroy_turn(Object *o, int release) { finish(o, MOVEMENT_TABLE, release); }

// 08051904
void destroy_shown_item(void *o, int release) { delete_as(o, release, DESTROY_STILL); }

// 0805191C
void destroy_notice_strip(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08051958
void destroy_compass(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08051994
void destroy_energy_shot(TiledSprite *s, int release) { delete_tiled(s, release); }

// 080519D0
void destroy_shield(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08051A0C
void destroy_energy_sword(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08051A48
void destroy_form_timer(FormTimerSprite *t, int release) {
    t->sprite.methods = FORM_TIMER_TABLE;
    t->owner->timer = 0;
    destroy_canvas(&t->canvas, 0);
    delete_tiled(&t->sprite, release);
}

// 08051A9C
void destroy_duel_hud(void *o, int release) { delete_as(o, release, DESTROY_HUD); }

// 08051AB4
void destroy_place_title(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08051AF0
void destroy_dojo_wait(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08051B08
void destroy_hold_from_zero(HoldScene *s, int release) {
    reset_state(s->actor);
    finish(&s->base, SCENE_TABLE, release);
}

// 08051B28
void destroy_activity_screen(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08051B40
void destroy_mash_game(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08051B54
void destroy_confirm_screen(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08051B6C
void destroy_if_area_claimed(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08051B84
void destroy_if_shooting(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08051B9C
void destroy_if_strike_lands(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08051BB4
void destroy_if_ground_clear(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08051BCC
void destroy_radio_parent_session(Object *o, int release) {
    finish(o, LINK_SESSION_TABLE, release);
}

// 08051BE0
void destroy_pan_command(PanCommand *c, int release) {
    c->motion = CAMERA_MOTION_TABLE;
    drop_next(&c->base);
    if (release)
        free_block(c);
}

// 08051C14
void destroy_motion_command(void *o, int release) {
    destroy_command(o, 0);
    if (release)
        free_block(o);
}

// 08051C2C
void destroy_scenery_command(void *o, int release) {
    destroy_command(o, 0);
    if (release)
        free_block(o);
}

// 08051C44
void destroy_place_command(void *o, int release) {
    destroy_command(o, 0);
    if (release)
        free_block(o);
}

// 08051C5C
void destroy_run_path(Object *o, int release) { finish(o, MOVEMENT_TABLE, release); }

// 08051C70
void destroy_careful_path(Object *o, int release) { finish(o, MOVEMENT_TABLE, release); }

// 08051C84
void destroy_shy_wander(Object *o, int release) { finish(o, MOVEMENT_TABLE, release); }

// 08051C98
void destroy_slash_wave(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08051CD4
void destroy_looping_flash(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08051D10
void destroy_placed(PlacedActor *a, int release) {
    delete_object(a->commands);
    delete_as(a, release, DESTROY_ACTOR);
}

// 08051D40
void destroy_picture(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08051D7C
void destroy_flat_piece(FlatPiece *p, int release) {
    delete_object(p->next);
    finish(&p->base, SPRITE_TABLE, release);
}

// 08051DA8
void destroy_small_shot(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08051DE4
void destroy_time_display(TimeDisplay *d, int release) {
    destroy_canvas(&d->canvas, 0);
    delete_tiled(&d->sprite, release);
}

// 08051E28
void destroy_zone_picker(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08051E64
void destroy_shot(TiledSprite *s) { drop_tiles(s); }

// 08051E94
void destroy_notice(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08051EAC
void destroy_hold_from_full(HoldScene *s, int release) {
    reset_state(s->actor);
    finish(&s->base, SCENE_TABLE, release);
}

// 08051ECC
void destroy_fade_to_black(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08051EE0
void destroy_fade_to_white(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08051EF4
void destroy_amount_screen(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08051F0C
void destroy_answer_channel(Object *o, int release) { finish(o, CHANNEL_TABLE, release); }

// 08051F20
void destroy_unless_aloft(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08051F38
void destroy_if_aiming(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08051F50
void destroy_if_in_line(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08051F68
void destroy_if_near_in_space(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08051F80
void destroy_still_camera(Object *o, int release) { finish(o, CAMERA_MOTION_TABLE, release); }

// 08051F94
void destroy_shadow_command(void *o, int release) {
    destroy_command(o, 0);
    if (release)
        free_block(o);
}

// 08051FAC
void destroy_menu_gauge(Object *o, int release) { finish(o, ELEMENT_TABLE, release); }

// 08051FC0
void destroy_text_button(Object *o, int release) { finish(o, ELEMENT_TABLE, release); }

// 08051FD4
void destroy_walk_path(Object *o, int release) { finish(o, MOVEMENT_TABLE, release); }

// 08051FE8
void destroy_wander(Object *o, int release) { finish(o, MOVEMENT_TABLE, release); }

// 08051FFC
void destroy_burning_ball(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08052038
void destroy_aim(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08052074
void destroy_gauge(TiledSprite *s, int release) { delete_tiled(s, release); }

// 080520B0
void destroy_arrow(TiledSprite *s, int release) { delete_tiled(s, release); }

// 080520EC
void destroy_badge(Badge *b, int release) {
    b->sprite.methods = BADGE_TABLE;
    b->hud->badge = 0;
    delete_tiled(&b->sprite, release);
}

// 08052134
void destroy_wait_for_all(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08052148
void destroy_answer_wait(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08052160
void destroy_scene_zone(Zone *z, int release) {
    z->methods = ZONE_TABLE;
    METHOD(Void1, z->action, 0)(z->action);
    if (release)
        free_block(z);
}

// 08052188
void destroy_go_around(OuterAction *o, int release) { delete_outer(o, GO_AROUND_TABLE, release); }

// 080521B0
void destroy_if_partner_waits(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 080521C8
void destroy_freeze_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 080521E0
void destroy_first_beam_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 080521F8
void destroy_burst_at_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052210
void destroy_sound_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052228
void destroy_placed_pickup(void *o, int release) { delete_as(o, release, DESTROY_PICKUP); }

// 08052240
void destroy_fade_from_black(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08052254
void destroy_fade_from_white(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08052268
void destroy_offer_channel(Object *o, int release) { finish(o, CHANNEL_TABLE, release); }

// 0805227C
void destroy_if_aloft(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08052294
void destroy_candy_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 080522AC
void destroy_eye_height_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 080522C4
void destroy_flash_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 080522DC
void destroy_heading_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 080522F4
void destroy_shake_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 0805230C
void destroy_receive_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052324
void destroy_emote_wait_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 0805233C
void destroy_third_beam_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052354
void destroy_map_number(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08052390
void destroy_blinking_hand(TiledSprite *s, int release) { delete_tiled(s, release); }

// 080523CC
void destroy_fusion_dance(FusionDance *d, int release) {
    destroy_canvas(&d->blank, 0);
    destroy_canvas(&d->canvas, 0);
    delete_tiled(&d->sprite, release);
}

// 08052418
void destroy_map_picture(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08052454
void destroy_versus_screen(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 0805246C
void destroy_offer_wait(void *o, int release) { delete_as(o, release, DESTROY_MENU); }

// 08052484
void destroy_if_player_shows_21(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 0805249C
void destroy_if_within_48(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 080524B4
void destroy_if_step(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 080524CC
void destroy_place_piece_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 080524E4
void destroy_packed_script_task(Object *o, int release) { finish(o, TASK_TABLE, release); }

// 080524F8
void destroy_packed_speech(Object *o, int release) { finish(o, TASK_TABLE, release); }

// 0805250C
void destroy_piece(Piece *p, int release) { delete_piece(p, release); }

// 08052538
void destroy_side_bar(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08052574
void destroy_lob(TiledSprite *s, int release) { delete_tiled(s, release); }

// 080525B0
void destroy_portrait(void *o, int release) { delete_as(o, release, DESTROY_ACTOR); }

// 080525C8
void destroy_portrait_icon(void *o, int release) { delete_as(o, release, DESTROY_ACTOR); }

// 080525E0
void destroy_walker(Actor *a, int release) {
    if (a->movement)
        METHOD(Void1, a->movement, 4)(a->movement);
    delete_object(a->commands);
    delete_as(a, release, DESTROY_ACTOR);
}

// 08052624
void destroy_flash(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08052660
void destroy_button_wait(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08052674
void destroy_go_across(OuterAction *o, int release) { delete_outer(o, GO_ACROSS_TABLE, release); }

// 0805269C
void destroy_walk_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 080526B4
void destroy_computed_speech(Object *o, int release) { finish(o, TASK_TABLE, release); }

// 080526C8
void destroy_own_bound_wander(Object *o, int release) { finish(o, MOVEMENT_TABLE, release); }

// 080526DC
void destroy_effect_actor(Actor *a, int release) {
    delete_object(a->commands);
    delete_as(a, release, DESTROY_ACTOR);
}

// 0805270C
void destroy_swing_gauge(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08052748
void destroy_aimed_shot(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08052784
void destroy_target_choice(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08052798
void destroy_glide_wait(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 080527AC
void destroy_if_alone(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 080527C4
void destroy_follow_motion(Object *o, int release) { finish(o, CAMERA_MOTION_TABLE, release); }

// 080527D8
void destroy_eye_place_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 080527F0
void destroy_eye_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052808
void destroy_tint_command(Command *c, int release) { delete_command(c, release); }

// 08052834
void destroy_approach_command(Command *c, int release) { delete_command(c, release); }

// 08052860
void destroy_pause(Object *o, int release) { finish(o, MOVEMENT_TABLE, release); }

// 08052874
void destroy_shy_bound_wander(Object *o, int release) { finish(o, MOVEMENT_TABLE, release); }

// 08052888
void destroy_map_marker(TiledSprite *s, int release) { delete_tiled(s, release); }

// 080528C4
void destroy_mash_gauge(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08052900
void destroy_map_cursor(TiledSprite *s, int release) { delete_tiled(s, release); }

// 0805293C
void destroy_blinker(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08052978
void destroy_marker(TiledSprite *s, int release) { delete_tiled(s, release); }

// 080529B4
void destroy_if_has_hit(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 080529CC
void destroy_unless_player_shows_21(void *o, int release) {
    delete_as(o, release, DESTROY_CONDITION);
}

// 080529E4
void destroy_state_wait_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 080529FC
void destroy_centred_label(Object *o, int release) { finish(o, ELEMENT_TABLE, release); }

// 08052A10
void destroy_restless_bound_wander(Object *o, int release) { finish(o, MOVEMENT_TABLE, release); }

// 08052A24
void destroy_floating_number(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08052A60
void destroy_spot(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08052A9C
void destroy_caption(Caption *c, int release) {
    destroy_canvas(&c->canvas, 0);
    delete_tiled(&c->sprite, release);
}

// 08052AE0
void destroy_punch_game(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08052AF4
void destroy_if_wave_beaten(void *o, int release) { delete_as(o, release, DESTROY_CONDITION); }

// 08052B0C
void destroy_patch(Object *o, int release) { finish(o, SPRITE_TABLE, release); }

// 08052B20
void destroy_companion_player(Actor *a, int release) {
    a->methods = COMPANION_TABLE;
    PLAYER = 0;
    METHOD(Void2, a->form, 4)(a->form, a);
    delete_as(a, release, DESTROY_COMPANION);
}

// 08052B60
void destroy_local_fighter(void *o, int release) { delete_as(o, release, DESTROY_PLAYER); }

// 08052B78
void destroy_follow_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052B90
void destroy_shot_at_actor_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052BA8
void destroy_shot_at_point_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052BC0
void destroy_scenery_jump(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052BD8
void destroy_frame_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052BF0
void destroy_flags_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052C08
void destroy_emote_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052C20
void destroy_second_beam_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052C38
void destroy_bang_ball(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08052C74
void destroy_remote_fighter(void *o, int release) { delete_as(o, release, DESTROY_PLAYER); }

// 08052C8C
void destroy_become_object_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052CA4
void destroy_show_scenery_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052CBC
void destroy_orient_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052CD4
void destroy_wait_for_some(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08052CE8
void destroy_scaled_piece(Piece *p, int release) { delete_piece(p, release); }

// 08052D14
void destroy_if_double_strike_lands(void *o, int release) {
    delete_as(o, release, DESTROY_CONDITION);
}

// 08052D2C
void destroy_eye_heading_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052D44
void destroy_state_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052D5C
void destroy_piece_animation(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052D74
void destroy_target_mark(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08052DB0
void destroy_flying_player(void *o, int release) { delete_as(o, release, DESTROY_PLAYER); }

// 08052DC8
void destroy_animation_command(void *o, int release) { delete_as(o, release, DESTROY_COMMAND); }

// 08052DE0
void destroy_packed_computed_speech(Object *o, int release) { finish(o, TASK_TABLE, release); }

// 08052DF4
void destroy_scaled_base(Piece *p, int release) { delete_piece(p, release); }

// 08052E20
void destroy_flight_follow(Object *o, int release) { finish(o, CAMERA_MOTION_TABLE, release); }

// 08052E34
void destroy_multiplayer_label(Object *o, int release) { finish(o, ELEMENT_TABLE, release); }

// 08052E48
void destroy_region_map(void *o, int release) { delete_as(o, release, DESTROY_MAP_SCREEN); }

// 08052E60
void destroy_scanner_choice(Object *o, int release) { finish(o, SCENE_TABLE, release); }

// 08052E74
void destroy_target_cursor(TiledSprite *s, int release) { delete_tiled(s, release); }

// 08052EC8
void destroy_sprite(Object *o) { o->methods = SPRITE_TABLE; }

// 08052ED4
void destroy_layer(Object *o) { o->methods = LAYER_TABLE; }

void reset_callback(Word *o) {
    o[0] = TABLE_Zone;
    Word *child = (Word *)o[3];
    CALL(Void2B, (ROM_call_via_r1 | 1))(child, method(child, 0));
}
