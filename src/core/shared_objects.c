// Initialization and cleanup of shared objects.
#include "../addresses.h"
#include <stdint.h>

typedef struct {
    uint32_t methods;
    uint8_t shift; // +4: an animation image lasts 2 power shift images
} TimedState;

typedef struct {
    int32_t count;
    void *items[128];
} List;

typedef struct {
    uint8_t unknown0[4];
    List actors, drawn, waiting; // +004, +208, +40C
    List timed;                  // +610
    uint8_t unknown814[0x3E4];   // of which 138 tile beaches in +694
    void *saved;                 // +BF8: Hanging scene manager
} Manager;

typedef struct {
    void *owned; // +0: object destroyed with camera; role to be confirmed
    int32_t unknown4;
    void *motion;  // +8
    int32_t saved; // +C: movements set aside
} Camera;

#define ALWAYS static inline __attribute__((always_inline))
#define CALL(type, address) ((type)((address) | 1))
#define COUNT(address) (*(int32_t *)(address))
#define ACTORS ((Manager *)RAM_actors)
#define CAMERA ((Camera *)RAM_camera)
#define NO_MOTION RAM_no_motion
#define NO_MOVEMENT RAM_no_movement
#define EMPTY_TIMED RAM_empty_timed
#define EMPTY_ACTOR RAM_empty_actor
#define GAME RAM_game
#define DISPLAY RAM_display
#define CREATE_GAME CALL(void *(*)(void *), ROM_create_game)
#define CONSTRUCT_ARRAY                                                                            \
    CALL(void (*)(uintptr_t first, uintptr_t end, uint32_t stride, uint32_t constructor),          \
         ROM_construct_array)
ALWAYS void place(uint32_t object, uint32_t methods) { *(uint32_t *)object = methods; }

ALWAYS void place_timed(uint32_t object, uint32_t methods, int shift) {
    ((TimedState *)object)->methods = methods;
    ((TimedState *)object)->shift = shift;
}

// 08048188
void init_nothing(void) {}

// 0804818C
void init_programs(void) { COUNT(RAM_running_programs) = 0; }

// 08048198
void init_game(void) { CREATE_GAME((void *)GAME); }

// 080481A8
void init_key_sources(void) {
    static const uint8_t keys[4] = {0x40, 0x80, 0x20, 0x10};
    for (int i = 0; i < 4; i++) {
        place(RAM_source_key_up + 8 * i, TABLE_KeySource);
        *(uint8_t *)(RAM_source_key_up_kind + 8 * i) = keys[i];
    }
}

// 080481DC
void init_source_a(void) { place(RAM_asource, TABLE_ASource); }

// 080481EC
void init_facing_sources(void) {
    static const uint8_t directions[4] = {1, 0, 2, 3};
    for (int i = 0; i < 4; i++) {
        place(RAM_source_facing_1 + 8 * i, TABLE_FacingSource);
        *(uint8_t *)(0x03001940 + 8 * i) = directions[i];
    }
}

// 08048220
void init_source_always(void) { place(RAM_always_source, TABLE_AlwaysSource); }

// 08048230
void init_source_once(void) { place(RAM_once_source, TABLE_OnceSource); }

// 08048240
void init_no_motion(void) { place(RAM_no_motion, TABLE_StillCamera); }

// 08048250
void init_layers(void) {
    for (int i = 0; i < 4; i++)
        ((void **)RAM_layers)[i] = 0;
}

// 08048264
void init_display(void) {
    CONSTRUCT_ARRAY(DISPLAY + 0x44, DISPLAY + 0x5C, 8, ROM_construct_pair | 1);
    CONSTRUCT_ARRAY(DISPLAY + 0x5C, DISPLAY + 0x8C, 12, ROM_construct_triple | 1);
}

// 08048298
void init_tile_animations(void) { COUNT(0x03001A6C) = 0; }

// 080482A4
void init_no_movement(void) { place(RAM_no_movement, TABLE_StillMovement); }

// 080482B4
void init_default_behavior(void) { place(RAM_default_behavior, TABLE_DefaultBehaviorAction); }

// 080482C4
void init_common_states(void) {
    place(RAM_idle_001b00, TABLE_InertState);
    place(RAM_still_state_001b04, TABLE_StillState);
    place(RAM_slow_loop_state, TABLE_SlowLoopState);
    place(RAM_idle_001b0c, TABLE_WaitingState);
    place_timed(RAM_ghost_state, TABLE_OnceToFirstState, 3);
    place_timed(RAM_once_to_first_state, TABLE_OnceToFirstState, 4);
    place_timed(RAM_hovering, TABLE_LoopingState, 3);
    place_timed(RAM_looping_state, TABLE_LoopingState, 4);
    place_timed(RAM_act_then_rest, TABLE_OnceToRestState, 3);
    place_timed(RAM_acting, TABLE_OnceToRestState, 2);
    place_timed(RAM_once_to_wait_state, TABLE_OnceToWaitState, 5);
    place_timed(RAM_front_loop_state, TABLE_FrontLoopState, 3);
    place_timed(RAM_punch_state_001b50, TABLE_OnceWithSoundState, 2);
    place_timed(RAM_portrait_second, TABLE_LoopToFirstState, 3);
}

// 08048378
void init_forms(void) {
    place(RAM_counted_form_factory, TABLE_CountedFormFactory);
    place(RAM_timed_form_factory, TABLE_TimedFormFactory);
    place(RAM_counted_drain_form_factory, TABLE_CountedDrainFormFactory);
    place(RAM_counted_fast_drain_form_factory, TABLE_CountedFastDrainFormFactory);
    place(RAM_plain_form_factory, TABLE_PlainFormFactory);
    place(RAM_first_boost_form_factory, TABLE_FirstBoostFormFactory);
    place(RAM_drain_form_factory, TABLE_DrainFormFactory);
    place(RAM_second_boost_form_factory, TABLE_SecondBoostFormFactory);
    place(RAM_fast_drain_form_factory, TABLE_FastDrainFormFactory);
    place(RAM_third_boost_form_factory, TABLE_ThirdBoostFormFactory);
    place(RAM_slow_form_factory, TABLE_SlowFormFactory);
    place(RAM_quick_form_factory, TABLE_QuickFormFactory);
}

// 080483F8
void init_companions(void) { COUNT(RAM_companions) = 0; }

// 08048404
void init_resting(void) { place(RAM_resting, TABLE_RestingState); }

// 08048414
void init_enemies(void) { COUNT(RAM_enemies) = 0; }

// 08048420
void init_hit_handlers(void) {
    place(RAM_default_hit_handler, TABLE_PlayerHitHandler);
    place(RAM_versus_hits, TABLE_VersusHitHandler);
}

// 0804843C
void init_actor_manager(void) {
    ACTORS->actors.count = 0;
    ACTORS->drawn.count = 0;
    ACTORS->waiting.count = 0;
    ACTORS->timed.count = 0;
    ACTORS->saved = 0;
    place(EMPTY_ACTOR, TABLE_Sprite49274);
    place(EMPTY_TIMED, TABLE_Event49670);
    COUNT(EMPTY_TIMED + 4) = 0;
}

// 08048488
void init_zones(void) { COUNT(RAM_zones) = 0; }

// 08048494
void init_player_states(void) {
    place(RAM_long_idle_state, TABLE_LongIdleState);
    place_timed(RAM_dash_state, TABLE_DashState, 3);
    place(RAM_idle_state, TABLE_IdleState);
    place_timed(RAM_walk_state, TABLE_WalkState, 3);
    place_timed(RAM_pushed_state, TABLE_PushedState, 3);
}

// 080484D8
void init_nothing_84d8(void) {}

// 080484DC
void init_enemy_guard(void) { place(RAM_enemy_guard_action, TABLE_EnemyGuardAction); }

// 080484EC
void init_backing_state(void) { place_timed(RAM_backing, TABLE_BackingState, 3); }

// 08048500
void init_pop_behavior(void) { place(RAM_pop_behavior_action, TABLE_PopBehaviorAction); }

// 08048510
void init_enemy_idle(void) { place(RAM_enemy_idle_action, TABLE_EnemyIdleAction); }

// 08048520
void init_transformation_states(void) {
    place_timed(RAM_power_down_state, TABLE_PowerDownState, 4);
    place_timed(RAM_transformation_state, TABLE_TransformationState, 4);
}

// 08048544
void init_face_player(void) { place(RAM_face_player_action, TABLE_FacePlayerAction); }

// 08048554
void init_shared_nothing(void) { place(RAM_nothing_action, TABLE_NothingAction); }

// 08048564
void init_link_dialogue(void) { place(RAM_link_lost_alert, TABLE_DialogueAlarm); }

// 08048574
void init_camera(void) {
    CAMERA->owned = 0;
    CAMERA->saved = 0;
    CAMERA->motion = (void *)NO_MOTION;
}

// 0804858C
void init_versus_pads(void) {
    place(RAM_local_pad_002da0, TABLE_LocalPad);
    place(RAM_remote_pad_002f34, TABLE_RemotePad);
}

// 080485A8
void init_a_trigger(void) { place(RAM_pressed_source, TABLE_PressedSource); }

// 080485B8
void init_puffing(void) {
    place(RAM_puffing_002fa8, TABLE_PuffingState);
    place(RAM_puff_action_002fac, TABLE_PuffingAction);
}

// 080485D4
void init_animation_17(void) { place(RAM_shared_action_80499_fc, TABLE_Animation17Action); }

// 080485E4
void init_bullet(void) {
    place(RAM_bullet_state, TABLE_BulletState);
    place(RAM_bullet_action, TABLE_BulletAction);
}

// 08048600
void init_wave(void) {
    place(RAM_wave_state, TABLE_WaveState);
    place(RAM_wave_action, TABLE_WaveShotAction);
}

// 0804861C
void init_rocket(void) {
    place(RAM_rocket_state, TABLE_RocketState);
    place(RAM_rocket_action_002fdc, TABLE_RocketAction);
}

// 08048638
void init_bomb(void) { place(RAM_bomb_action, TABLE_BombAction); }

// 08048648
void init_cling(void) { place(RAM_cling_action, TABLE_ClingAction); }

// 08048658
void init_motions(void) { place(RAM_motions_action, TABLE_MotionsAction); }

// 08048668
void init_pause(void) {
    place(RAM_still_state_002ff0, TABLE_InertState);
    place(RAM_pause_action, TABLE_PauseAction);
}

// 08048684
void init_next_step(void) { place(RAM_next_step_action, TABLE_NextStepAction); }

// 08048694
void init_marks(void) {
    place(RAM_first_mark_action, TABLE_FirstMarkAction);
    place(RAM_second_mark_action, TABLE_SecondMarkAction);
}

// 080486B0
void init_heavy_shot(void) {
    place(RAM_heavy_shot_state, TABLE_HeavyShotState);
    place(RAM_heavy_shot_action, TABLE_HeavyShotAction);
}

// 080486CC
void init_rise(void) {
    place(RAM_rise_action, TABLE_RiseAction);
    place_timed(RAM_rise_state, TABLE_RiseState, 3);
}

// 080486EC
void init_spin(void) {
    place(RAM_spin_state, TABLE_SpinState);
    place(RAM_spin_action, TABLE_SpinAction);
}

// 08048708
void init_land(void) {
    place(RAM_land_state, TABLE_LandState);
    place(RAM_land_action, TABLE_LandAction);
}

// 08048724
void init_loop_state(void) {
    place(RAM_loop_state, TABLE_LoopState);
    place(RAM_loop_action, TABLE_LoopAction);
}

// 08048740
void init_swallow(void) {
    place(RAM_swallow_state, TABLE_SwallowState);
    place(RAM_swallow_action, TABLE_SwallowAction);
}

// 0804875C
void init_long_shot(void) {
    place(RAM_long_shot_state, TABLE_LongShotState);
    place(RAM_long_shot_action, TABLE_LongShotAction);
}

// 08048778
void init_ray(void) {
    place(RAM_ray_action, TABLE_RayAction);
    place(RAM_ray_state, TABLE_RayState);
}

// 08048794
void init_animation_19(void) { place(RAM_animation19_action, TABLE_Animation19Action); }

// 080487A4
void init_energy(void) {
    place(RAM_energy_state, TABLE_EnergyState);
    place(RAM_energy_action, TABLE_EnergyAction);
}

// 080487C0
void init_animation_18_to_3(void) { place(RAM_animation18_to3_action, TABLE_Animation18To3Action); }

// 080487D0
void init_small_shot(void) {
    place(RAM_shooting, TABLE_SmallShotState);
    place(RAM_small_shot_action, TABLE_SmallShotAction);
}

// 080487EC
void init_freeze(void) { place(RAM_freeze_action, TABLE_FreezeAction); }

// 080487FC
void init_teleport(void) { place(RAM_teleport_action_003080, TABLE_TeleportAction); }

// 0804880C
void init_pose(void) {
    place(RAM_pose_action, TABLE_PoseAction);
    place_timed(RAM_posing, TABLE_PoseState, 3);
}

// 0804882C
void init_first_sheet(void) { place(RAM_first_sheet_action, TABLE_FirstSheetAction); }

// 0804883C
void init_second_sheet(void) { place(RAM_second_sheet_action, TABLE_SecondSheetAction); }

// 0804884C
void init_sticky_throw(void) {
    place(RAM_throwing, TABLE_StickyThrowState);
    place(RAM_sticky_throw_action, TABLE_StickyThrowAction);
}

// 08048868
void init_sticky_ring(void) {
    place(RAM_throwing_around, TABLE_StickyRingState);
    place(RAM_sticky_ring_action, TABLE_StickyRingAction);
}

// 08048884
void init_third_sheet(void) { place(RAM_third_sheet_action, TABLE_ThirdSheetAction); }

// 08048894
void init_rise_hover(void) { place(RAM_rise_hover_action, TABLE_RiseHoverAction); }

// 080488A4
void init_hover(void) { place(RAM_hover_action, TABLE_HoverAction); }

// 080488B4
void init_aimed_shot(void) {
    place(RAM_aimed_shot_state, TABLE_AimedShotState);
    place(RAM_aimed_shot_action, TABLE_AimedShotAction);
}

// 080488D0
void init_aim(void) {
    place(RAM_aim_state, TABLE_AimState);
    place(RAM_aim_action, TABLE_AimAction);
}

// 080488EC
void init_vanish(void) { place(RAM_vanish_action, TABLE_VanishAction); }

// 080488FC
void init_appear(void) { place(RAM_appear_action, TABLE_AppearAction); }

// 0804890C
void init_short_puff(void) {
    place(RAM_puffing_0030e0, TABLE_ShortPuffState);
    place(RAM_puff_action_0030e4, TABLE_ShortPuffAction);
}

// 08048928
void init_missile(void) {
    place(RAM_rocket_action_0030e8, TABLE_MissileAction);
    place_timed(RAM_missile_state, TABLE_MissileState, 3);
}

// 08048948
void init_drop_in(void) { place(RAM_drop_in_action, TABLE_DropInAction); }

// 08048958
void init_remove_from_map(void) { place(RAM_remove_from_map_action, TABLE_RemoveFromMapAction); }

// 08048968
void init_walk_back(void) { place_timed(RAM_walking_back, TABLE_WalkBackState, 3); }

// 0804897C
void init_held_shot(void) {
    place(RAM_holding, TABLE_HeldShotState);
    place(RAM_hold_action, TABLE_HeldShotAction);
}

// 08048998
void init_leave_group(void) { place(RAM_leave_group_action, TABLE_LeaveGroupAction); }

// 080489A8
void init_draining(void) { place_timed(RAM_draining, TABLE_DrainingState, 2); }

// 080489BC
void init_shrug(void) {
    place(RAM_shrug_state, TABLE_ShrugState);
    place(RAM_shrug_action, TABLE_ShrugAction);
}

// 080489D8
void init_two_frames(void) {
    place(RAM_two_frames_state, TABLE_TwoFramesState);
    place(RAM_two_frames_action, TABLE_TwoFramesAction);
}

// 080489F4
void init_send_back(void) {
    place(RAM_send_back_state, TABLE_SendBackState);
    place(RAM_send_back_action, TABLE_SendBackAction);
}

// 08048A10
void init_animation_14(void) { place(RAM_animation14_action, TABLE_Animation14Action); }

// 08048A20
void init_recolour(void) { place(RAM_recolour_action, TABLE_RecolourAction); }

// 08048A30
void init_recolour_pose(void) { place(RAM_recolour_pose_action, TABLE_RecolourPoseAction); }

// 08048A40
void init_grab(void) {
    place(RAM_grabbed_handler, TABLE_GrabHitHandler);
    place(RAM_grab_action, TABLE_GrabAction);
    place(RAM_grab_state, TABLE_GrabState);
}

// 08048A64
void init_swoop(void) {
    place(RAM_swoop_action, TABLE_SwoopAction);
    place(RAM_swoop_state, TABLE_SwoopState);
}

// 08048A80
void init_transform(void) { place(RAM_transform_action, TABLE_TransformAction); }

// 08048A90
void init_shop(void) { COUNT(RAM_shop) = 0; }

// 08048A9C
void init_split(void) { place(RAM_split_action, TABLE_SplitAction); }

// 08048AAC
void init_merge(void) { place(RAM_merge_action, TABLE_MergeAction); }

// 08048ABC
void init_animation_12(void) { place(RAM_animation12_action, TABLE_Animation12Action); }

// 08048ACC
void init_vampire_return(void) { place(RAM_vampire_return_action, TABLE_VampireReturnAction); }

// 08048ADC
void init_vampire_vanish(void) { place(RAM_vampire_vanish_action, TABLE_VampireVanishAction); }

// 08048AEC
void init_guarded_animation(void) {
    place(RAM_guarded_animation_action, TABLE_GuardedAnimationAction);
}

// 08048AFC
void init_punch(void) {
    place(RAM_punch_action, TABLE_PunchAction);
    place_timed(RAM_punch_state_003214, TABLE_PunchState, 3);
}

// 08048B1C
void init_vulnerable_again(void) {
    place(RAM_vulnerable_again_action, TABLE_VulnerableAgainAction);
}

// 08048B2C
void init_lob(void) { place(RAM_lob_action, TABLE_LobAction); }

// 08048B3C
void init_teleports(void) { place(RAM_teleport_action_003224, TABLE_TeleportsAction); }

// 08048B4C
void init_bounce(void) {
    place(RAM_bounce_state, TABLE_BounceState);
    place(RAM_bounce_action, TABLE_BounceAction);
}

// 08048B68
void init_return(void) {
    place(RAM_return_state, TABLE_ReturnState);
    place(RAM_return_action, TABLE_ReturnAction);
}

// 08048B84
void init_slash(void) {
    place(RAM_slash_state, TABLE_SlashState);
    place(RAM_slash_action, TABLE_SlashAction);
}

// 08048BA0
void init_random_teleport(void) { place(RAM_random_teleport_action, TABLE_RandomTeleportAction); }

// 08048BB0
void init_pounce(void) {
    place(RAM_pounce_state, TABLE_PounceState);
    place(RAM_pounce_action, TABLE_PounceAction);
}

// 08048BCC
void init_short_beam(void) { place(RAM_short_beam_action, TABLE_ShortBeamAction); }

// 08048BDC
void init_yakon_hop(void) { place(RAM_yakon_hop_state, TABLE_YakonHopState); }

// 08048BEC
void init_animation_21(void) { place(RAM_animation21_action, TABLE_Animation21Action); }

// 08048BFC
void init_sky_dive(void) {
    place(RAM_sky_dive_state, TABLE_SkyDiveState);
    place(RAM_sky_dive_action, TABLE_SkyDiveAction);
}

// 08048C18
void init_step_down(void) {
    place(RAM_step_down_state, TABLE_StepDownState);
    place(RAM_step_down_action, TABLE_StepDownAction);
}

// 08048C34
void init_end_dive(void) {
    place(RAM_end_dive_state, TABLE_EndDiveState);
    place(RAM_end_dive_action, TABLE_EndDiveAction);
}

// 08048C50
void init_arena_objects(void) { place(RAM_arena_objects_action, TABLE_ArenaObjectsAction); }

// 08048C60
void init_heavy_blow(void) {
    place(RAM_heavy_blow_state, TABLE_OpenGuardState);
    place(RAM_heavy_blow_action, TABLE_HeavyBlowAction);
}

// 08048C7C
void init_die(void) { place(RAM_die_action, TABLE_DieAction); }

// 08048C8C
void init_lunge(void) {
    place(RAM_lunge_action, TABLE_LungeAction);
    place_timed(RAM_lunge_state, TABLE_LungeState, 3);
}

// 08048CAC
void init_claw(void) {
    place(RAM_claw_state, TABLE_ClawState);
    place(RAM_claw_action, TABLE_ClawAction);
}

// 08048CC8
void init_call_follower(void) {
    place(RAM_call_follower_state, TABLE_CallFollowerState);
    place(RAM_call_follower_action, TABLE_CallFollowerAction);
}

// 08048CE4
void init_animation_18(void) { place(RAM_animation18_action, TABLE_Animation18Action); }

// 08048CF4
void init_wait_rank(void) { place(RAM_wait_rank_action, TABLE_WaitRankAction); }

// 08048D04
void init_number_followers(void) {
    place(RAM_number_followers_action, TABLE_NumberFollowersAction);
}

// 08048D14
void init_wait_mini_janemba(void) {
    place(RAM_wait_mini_janemba_action, TABLE_WaitMiniJanembaAction);
}

// 08048D24
void init_leap(void) { place(RAM_leap_state, TABLE_LeapState); }

// 08048D34
void init_janemba_part(void) { place_timed(RAM_janemba_part_state, TABLE_JanembaPartState, 3); }

// 08048D48
void init_create_parts(void) { place(RAM_create_parts_action, TABLE_CreatePartsAction); }

// 08048D58
void init_reversed(void) { place(RAM_reversed_state, TABLE_ReversedState); }

// 08048D68
void init_four_frames(void) { place(RAM_four_frames, TABLE_FourFramesState); }

// 08048D78
void init_reveal(void) { place(RAM_reveal_state, TABLE_RevealState); }

// 08048D88
void init_spawn_helpers(void) { place(RAM_spawn_helpers_action, TABLE_SpawnHelpersAction); }

// 08048D98
void init_wait_helpers(void) { place(RAM_wait_helpers_action, TABLE_WaitHelpersAction); }

// 08048DA8
void init_dabura_action(void) { place(RAM_dabura_action, TABLE_DaburaAction); }

// 08048DB8
void init_throw(void) { place(RAM_throw_action, TABLE_ThrowAction); }

// 08048DC8
void init_buu_pose(void) { place(RAM_buu_pose_action, TABLE_BuuPoseAction); }

// 08048DD8
void init_thug_punch(void) {
    place(RAM_thug_punch, TABLE_ThugPunchState);
    place(RAM_thug_punch_action, TABLE_ThugPunchAction);
}

// 08048DF4
void init_parts(void) { place(RAM_parts_action, TABLE_PartsAction); }

// 08048E04
void init_neutral_scenes(void) {
    place(RAM_no_scene, TABLE_NeutralScene);
    place(RAM_last_scene, TABLE_NeutralScene2);
}

// 08048E20
void init_silent_links(void) {
    place(RAM_base_channel, TABLE_SilentChannel);
    place(RAM_link_alarm, TABLE_SilentAlarm);
}

// The sixth, 08048E5C, is already written in src/gba/init_tables.c under the name init_08023a08.

// 08048E3C
void destroy_no_motion(void) { place(NO_MOTION, TABLE_CameraMotion); }

// 08048E4C
void destroy_no_movement(void) { place(NO_MOVEMENT, TABLE_Movement); }

// 08048E7C
void destroy_link_dialogue(void) { place(RAM_link_lost_alert, TABLE_LinkAlarm); }

// 08048E8C
void destroy_camera(void) {
    int32_t *object = CAMERA->owned;
    if (object) {
        int32_t *methods = (int32_t *)object[0];
        ((void (*)(void *, int))((uintptr_t)methods + methods[0]))(object, 1);
    }
}

// 08048EA8
void destroy_neutral_scenes(void) {
    place(RAM_last_scene, TABLE_Scene);
    place(RAM_no_scene, TABLE_Scene);
}

// 08048EBC
void destroy_silent_links(void) {
    place(RAM_link_alarm, TABLE_LinkAlarm);
    place(RAM_base_channel, TABLE_BaseChannel);
}
