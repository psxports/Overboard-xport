#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "level_session.h"
#include "game_camera.h"
#include "scene_matrices.h"
#include "psx_gpu.h"
#include "native_heap.h"
#include "collision_slots.h"
#include "actor_slots.h"
#include "world_grid.h"
#include "native_runtime.h"
#include "psx_spu.h"
#include "game_clock.h"
#include "frame.h"
#include "hd.h"
#include "psx.h"
#include "heap_blocks.h"
#include "xport.h"
#include "sprite_packets.h"
#include "native_cd_toc.h"
#include "background.h"
#include "archive_files.h"
#include "sound.h"
#include "loading.h"
#include "native_timers.h"
#include "actors.h"
#include "results.h"
#include "session.h"
#include "controls.h"
#include "movies.h"
#include "fixed_angles.h"
#include "native_card.h"
#include "scene_events.h"
#include "xport_trace.h"
#include "texture.h"
#include "navigation.h"
#include "weapons.h"
#include "actor_setup.h"
#include "actor_lifecycle.h"
#include "scene_setup.h"
#include "hud.h"
#include "terrain_render.h"
#include "actor_damage.h"
#include "scene_graph.h"
#include "grid_effects.h"
#include "actor_animation.h"
#include "round_menus.h"
#include "player_ship.h"
#include "scene_effects.h"

static uint32 restore_round_camera(void)
{
    FUNCTION_MARKER(0x80024B40, "SLES_008.65");
    restore_boss_position(simulation_ms);
    native_pump();
    {
        uint32 call_result = snap_game_camera();
        native_pump();
        return call_result;
    }
}

static sint32 initialize_level_services(void)
{
    FUNCTION_MARKER(0x80024548, "SLES_008.65");
    show_debug_info = 0;
    player_roster.primary = 0;
    player_roster.objects[0] = 0;
    player_roster.objects[1] = 0;
    game_camera.index = 0;
    set_camera_target(0, 0);
    native_pump();
    apply_camera_preset(game_camera.index);
    native_pump();
    collected_map_flags = 0;
    cd_completion();
    cd_init();
    reset_scene_entries();
    native_pump();
    register_world_map();
    native_pump();
    native_pump();
    native_pump();
    return (sint32)initialize_collision_slots(LEVEL_COLLISION_SLOTS);
}

static uint32 prepare_game_scene(void)
{
    FUNCTION_MARKER(0x80023E30, "SLES_008.65");
    archive_cache_allocate(128);
    loading_begin();
    cd_init();
    reset_game_state();
    archive_cache_release();
    return initialize_level_services();
}

void load_startup_directory(void)
{
    FUNCTION_MARKER(0x80023aa8, "SLES_008.65");
    archive_cache_default();
    cd_completion();
    install_resource_directory(STARTUP_DIRECTORY);
    ensure_resource_loaded(resource_slot(4749));
    show_startup_image(resource_slot(4750), 0);
    discard_resource(resource_slot(4750));
    loading_begin();
    archive_cache_release();
}

static uint32 check_pause_request(void)
{
    FUNCTION_MARKER(0x80018454, "SLES_008.65");
    sint32 edge = consume_button_edge((uint8)active_controls->button[0]);
    native_pump();
    if (!edge)
    {
        uint32 ready = controller_slot_ready(0);
        native_pump();
        if (ready)
        {
            if (game_session.player_count < 2 || (sint32)game_session.multitap_port <= 0)
                return 0;
            uint32 connected = controller_multitap(0);
            native_pump();
            if (connected)
                return 0;
            connected = controller_multitap(4);
            native_pump();
            if (connected)
                return 0;
        }
    }
    uint32 result = run_pause_menu();
    native_pump();
    return result;
}

uint32 load_player_profile(void)
{
    FUNCTION_MARKER(0x8001CF58, "SLES_008.65");
    return native_load_profile() == 1;
}

static uint32 start_player_round(void)
{
    FUNCTION_MARKER(0x80019EE0, "SLES_008.65");
    round_state.phase = ROUND_PLAYING;
    if (((sint8)arena_options.timer) > 0)
        countdown_centiseconds = (sint32)((uint32)((sint32)((uint32)100 * (uint32)((sint32)((uint32)((sint32)(30 * (uint32)((sint8)arena_options.timer))) + (uint32)30)))) + (uint32)200);
    if (game_session.player_count >= 2)
        game_camera.index = 3;
    round_state.protected_players = 0;
    apply_camera_preset(game_camera.index);
    native_pump();
    init_player_inputs();
    initialize_map_actors();
    native_pump();
    return spawn_players();
}

static sint32 load_level_resources(void)
{
    FUNCTION_MARKER(0x80024640, "SLES_008.65");

    static const uint16 demo_directory[5] = {6217, 6221, 6222, 6223, 6224};
    static const uint16 level_directory[30] = {3, 2238, 2376, 2481, 2570, 2988, 3026, 3081, 3227, 3489, 3545, 3599, 3692, 4022, 4074, 4107, 4207, 4500, 4629, 4664, 6151, 6190, 6199, 6201, 6203, 6205, 6207, 6211, 6213, 6215};
    actor_sequence.object_serial = 0;
    actor_schedule.scan_phase = (uint16)0;
    round_state.frame_count = 0;
    round_state.level_complete = 0;
    round_state.round_start = 0;
    clear_player_slots();
    player_roster.primary = 0;
    set_camera_target(0, 0);
    native_pump();
    start_configured_sound();
    cd_completion();
    cd_init();
    while (cd_completion() != 2)
    {
    }

    archive_cache_allocate(64);
    loading_begin();
    if ((sint8)game_session.demo == 1)
    {
        XASSERT(game_session.demo_index < 5);
        if (game_session.demo_index >= 5)
            abort();
        install_resource_directory(demo_directory[game_session.demo_index]);
        ensure_resource_loaded(resource_slot(6218));
        replay_playing = 1;
    }
    loading_begin();
    XASSERT(game_session.level < 30);
    if (game_session.level >= 30)
        abort();
    loading_total_bytes = install_resource_directory(level_directory[game_session.level]);
    cd_init();
    ensure_resource_loaded(resource_slot(4));
    loading_finish();
    music_init();
    clear_scene_buffers();
    native_pump();
    archive_cache_release();
    allocate_packet_pages(71680);
    world_grid_init();
    actor_target_init();
    native_pump();
    native_pump();
    select_level_lighting();
    native_pump();
    scene_reset_lights(0, 0, 0);
    static const sint16 initial_light[3] = {0, 0, 0};
    scene_add_light(initial_light, 255, 2, 0, 255, 0);
    snap_game_camera();
    native_pump();
    if (game_session.player_count >= 2)
    {
        level_effects.extra_mesh = 0;
        level_effects.scrolling_grid = 0;
        level_effects.spawn_group = 0;
        return 0;
    }
    level_effects.extra_mesh = 1;
    uint8 type = map_metadata.environment;
    if (type > 4)
        native_missing(0x8004B7A0, 4, type);
    static const sint16 steps[5] = {50, 100, 150, 250, 50};
    level_effects.scrolling_grid = type != 4;
    level_effects.phase_step = steps[type];
    level_effects.spawn_group = type >= 1 && type <= 3;
    return level_effects.phase_step;
}

static sint32 prepare_level_round(void)
{
    FUNCTION_MARKER(0x80024938, "SLES_008.65");
    if (game_session.level >= CAMPAIGN_LEVELS)
    {
        music.level_track = 3 + (game_session.level - CAMPAIGN_LEVELS) % 3u;
    }
    else
    {
        music.level_track = 6 + (game_session.level >> 2) * 5 + (game_session.level & 1);
    }
    music.requested_track = music.level_track;
    music_play((sint32)music.level_track, 1);
    music_set_volume(game_options.music_volume);
    sound_set_effects_volume(game_options.effects_volume);
    native_pump();
    reset_node_rotations();
    clear_player_slots();
    player_roster.primary = 0;
    set_camera_target(0, 0);
    native_pump();
    actor_scan_init();
    native_pump();
    native_pump();
    restore_map_cells();
    native_pump();
    player_inputs[0].packet = 0;
    player_inputs[1].packet = 0;
    simulation_ms = 0;
    hd_water_reset();
    last_light_tick_ms = 0;
    round_state.frame_count = 0;
    round_state.game_over = 0;
    actor_schedule.boss = 0;
    game_camera.target_object = 0;
    collected_map_flags = 0;
    reset_terrain_window();
    native_pump();
    initialize_event_queue();
    native_pump();
    game_clock_reset();
    native_pump();
    stamp_texture_animations();
    reset_scene_effects();
    native_pump();
    reset_actor_animations();
    native_pump();
    start_player_round();
    start_light_cycle();
    native_pump();
    clear_button_edges();
    srandPSX(0);
    native_pump();
    scene_random_seed(0);
    clear_scene_buffers();
    return clear_scene_buffers();
}

static uint32 reset_level_triggers(void)
{
    FUNCTION_MARKER(0x80024B98, "SLES_008.65");
    restore_map_cells();
    reset_trigger_actions(simulation_ms);
    native_pump();
    reset_sound_processing();
    clear_player_slots();
    suppress_group_triggers = 1;
    destroy_scene_entries();
    suppress_group_triggers = 0;
    clear_grouped_actors();
    clear_event_queue();
    native_pump();
    return 0;
}

static sint32 run_gameplay_frame(int enhanced, int last)
{
    FUNCTION_MARKER(0x80023e70, "SLES_008.65");
    sint32 transition;
    sint32 result;
    sint32 game_over_result;
    tick_node_rotations(simulation_ms);
    native_pump();
    tick_scene_effects(simulation_ms);
    native_pump();
    tick_actor_animations(simulation_ms);
    native_pump();
    update_actor_sounds(simulation_ms);
    native_pump();
    snapshot_controller_flags();
    native_pump();
    transition = tick_player_inputs();
    update_scene_camera(simulation_ms);
    native_pump();
    music_update();
    if (music.requested_track != music.level_track)
    {
        music_pause_or_stop();
        native_pump();
        music_play(music.requested_track, 1);
        music_set_volume(game_options.music_volume);
        music.previous_track = music.level_track;
        music.level_track = music.requested_track;
    }
    ++round_state.frame_count;
    if (!(sint8)game_session.demo)
        check_pause_map(simulation_ms);
    begin_scene_view();
    draw_current_environment();
    native_pump();
    update_display_health_and_phase();
    native_pump();
    if (!transition)
        transition = round_transition();
    draw_frame_rate();
    draw_game_hud(simulation_ms);
    if ((sint8)game_session.demo == 1 && (sint32)simulation_ms % 1000 < 500)
    {
        append_colored_text("Demo Mode", 156, 206, 128, 128, 128, 0);
        native_pump();
    }
    update_level_lighting();
    native_pump();
    grid_heading = player_roster.objects[0] ? actor_heading(player_roster.objects[0]) : NULL;
    draw_world_grid(simulation_ms);
    prepend_clear_quad(frame_page);
    if (!(sint8)game_session.demo && scene_entry(player_roster.objects[0])->parts.state != 23 && !transition)
    {
        native_pump();
    }
    update_texture_animations();
    update_sound_voices();
    DrawSync(0);
    native_pump();
    pending_frame = drawing_frame;
    if (last)
        hd_stage_game(frame_page, enhanced, NULL);
    else
        hd_skip_page(frame_page);
    switch_frame_buffer();
    native_pump();
    if (!(sint8)game_session.demo && scene_entry(player_roster.objects[0])->parts.state != 23 && !transition)
        transition = check_pause_request();
    if ((sint32)round_state.level_complete == 1)
    {
        transition = 9;
        if ((sint8)game_session.level != 19)
        {
            transition = run_level_complete_menu();
            native_pump();
        }
    }
    result = transition;
    if (round_state.game_over)
    {
        game_over_result = 8;
        if ((uint8)((sint8)game_session.player_count) >= 2u)
        {
            uint32 call_result = run_multiplayer_end_menu();
            native_pump();
            return call_result;
        }
        return game_over_result;
    }
    return result;
}

static void shutdown_game_scene(void)
{
    FUNCTION_MARKER(0x80024CA4, "SLES_008.65");
    release_collision_slots();
    clear_player_slots();
    player_roster.primary = 0;
    set_camera_target(0, 0);
    native_pump();
    reset_scene_entries();
    reset_actor_animations();
    native_pump();
}

static uint32 stop_round_audio(void)
{
    FUNCTION_MARKER(0x80024B70, "SLES_008.65");
    reset_sound_processing();
    {
        uint32 call_result = reverb_mute();
        native_pump();
        return call_result;
    }
}

static uint32 release_world_map_reference(void)
{
    FUNCTION_MARKER(0x8004A2C4, "SLES_008.65");
    return memory_release_reference(resource_slot(WORLD_MAP_ID));
}

static uint32 unload_level_resources(void)
{
    FUNCTION_MARKER(0x80024C3C, "SLES_008.65");
    music_set_volume(0);
    music_pause_or_stop();
    native_pump();
    hd_release_level();
    release_packet_pages();
    release_world_map_reference();
    reset_texture_layout();
    release_texture_animations();
    native_pump();
    purge_unlocked_blocks();
    uint32 result = start_configured_sound();
    actor_schedule.event_offset = 0;
    return result;
}

static sint32 play_round(void)
{
    if (frame_pending)
        frame_present();
    game_clock_seed();
    hd_history(0);
    int enhanced = xport_hd;
    sint32 result = run_gameplay_frame(enhanced, 1);
    while (!result)
    {
        if (!hd_drawable())
        {
            native_pump();
            game_clock_seed();
            hd_history(0);
            continue;
        }
        hd_flip_game(1 - frame_page, enhanced);
        native_pump();
        if (enhanced != xport_hd)
        {
            enhanced = xport_hd;
            game_clock_seed();
            hd_history(0);
            hd_stage_game(1 - frame_page, enhanced, NULL);
            continue;
        }
        uint32 pending = game_clock_pending();
        for (uint32 i = 0; i < pending; ++i)
        {
            uint32 epoch = game_clock_step();
            hd_history(1);
            result = run_gameplay_frame(enhanced, i + 1 == pending);
            if (result || game_clock_changed(epoch))
            {
                hd_history(0);
                if (!result)
                    hd_stage_game(1 - frame_page, enhanced, NULL);
                break;
            }
        }
    }
    hd_resume_scanout();
    return result;
}

uint32 run_game_session(void)
{
    FUNCTION_MARKER(0x80024400, "SLES_008.65");
    sint32 frame_result;
    sint32 result;
    suppress_group_triggers = 0;
    prepare_game_scene();
    do
    {
        load_level_resources();
        do
        {
            prepare_level_round();
            do
            {
                restore_round_camera();
                frame_result = play_round();
                {
                    stop_round_audio();
                    native_pump();
                }
            } while (frame_result == 10);
            {
                reset_level_triggers();
                native_pump();
            }
        } while (frame_result != 2 && (uint32)((sint32)((uint32)frame_result - (uint32)5)) >= 2 && (uint32)((sint32)((uint32)frame_result - (uint32)8)) >= 2 && frame_result != 7 && frame_result != 3 && frame_result != 11);
        {
            unload_level_resources();
            native_pump();
        }
    } while (frame_result != 2 && (uint32)((sint32)((uint32)frame_result - (uint32)7)) >= 2 && frame_result != 9 && frame_result != 5 && frame_result != 11);
    shutdown_game_scene();
    native_pump();
    if (frame_result == 8)
    {
        clear_scene_buffers();
        movie_play_defeat();
        native_pump();
        return 8;
    }
    else
    {
        result = frame_result;
        if (frame_result == 9)
        {
            clear_scene_buffers();
            movie_play_victory();
            native_pump();
            return 9;
        }
    }
    return result;
}

sint32 round_transition(void)
{
    FUNCTION_MARKER(0x8001a6fc, "SLES_008.65");
    sint32 lead_object;
    sint32 lead_state;
    sint32 player_index;
    sint32 player_object;
    GRID_EFFECT *display;
    sint32 current_power;
    sint32 i;
    sint32 ammo_index;
    sint32 candidate_weapon;
    sint32 has_next_weapon;
    sint16 selector_angle;
    sint32 resume_index;
    sint32 transition = 0;
    lead_object = player_roster.objects[level_hud.player];
    if (lead_object)
    {
        lead_state = scene_entry(lead_object)->parts.state;
        if (lead_state == 22)
        {
            if (round_state.phase == ROUND_FINISHED)
            {
                append_draw_mode(2);
                native_pump();
                append_fade_quad(round_state.fade_intensity);
                native_pump();
                if ((sint32)(event_time_ms - round_state.fade_time_ms) >= 51)
                {
                    while (1)
                    {
                        round_state.fade_intensity += 15u;
                        round_state.fade_time_ms += 50;
                        if (round_state.fade_intensity == 255)
                            break;
                        if ((sint32)(event_time_ms - round_state.fade_time_ms) < 51)
                            return transition;
                    }

                    transition = 10;
                    round_state.round_start = event_time_ms;
                    countdown_centiseconds = (sint32)((uint32)((sint32)((uint32)100 * (uint32)((sint32)((uint32)((sint32)(30 * (uint32)((sint8)arena_options.timer))) + (uint32)30)))) + (uint32)200);
                    player_index = 0;
                    if (game_session.player_count)
                    {
                        do
                        {
                            if ((sint32)player_roster.objects[player_index])
                            {
                                uint32 shape = scene_entry(player_roster.objects[player_index])->collision;
                                if (collision_shape(shape)->suspended)
                                {
                                    resume_collision_shape(shape, event_time_ms);
                                    native_pump();
                                }
                                PLAYER_STATE *stats = &scene_entry(player_roster.objects[player_index])->parts.player;
                                set_object_time(scene_entry(player_roster.objects[player_index])->node, event_time_ms);
                                native_pump();
                                scene_entry(player_roster.objects[player_index])->parts.state = 23;
                                player_object = player_roster.objects[player_index];
                                round_state.phase = ROUND_PLAYING;
                                extinguish_actor(player_object);
                                native_pump();
                                if (!(sint8)arena_options.survival || !require_actor_slot(player_roster.objects[player_index])->health)
                                {
                                    uint16 health = (uint16)actor_base_health(255);
                                    native_pump();
                                    require_actor_slot(player_roster.objects[player_index])->health = health;
                                }
                                if (game_session.player_count >= 2)
                                {
                                    select_player_origin(player_index);
                                    native_pump();
                                }
                                native_pump();
                                stats->heading = player_spawn.heading;
                                scene_entry(player_roster.objects[player_index])->parts.body_heading = player_spawn.heading;
                                actor_heading(player_roster.objects[player_index])->angle = player_spawn.heading;
                                actor_heading(player_roster.objects[player_index])->speed = 0;
                                actor_heading(player_roster.objects[player_index])->resume_time = event_time_ms;
                                MATRIX basis = heading_basis(player_spawn.heading);
                                native_pump();
                                set_node_basis(scene_entry(player_roster.objects[player_index])->node, &basis);
                                set_node_position(scene_entry(player_roster.objects[player_index])->node, player_spawn.position, event_time_ms);
                                set_node_velocity(scene_entry(player_roster.objects[player_index])->node, (SCENE_VELOCITY){0});
                                stats->velocity[0] = 0;
                                stats->velocity[1] = 0;
                                stats->velocity[2] = 0;
                                stats->recoil[0] = 0;
                                stats->recoil[1] = 0;
                                stats->recoil[2] = 0;
                                stats->tilt_rate[0] = (uint16)0;
                                stats->tilt_rate[1] = (uint16)0;
                                stats->tilt[0] = (uint16)0;
                                stats->tilt[1] = (uint16)0;
                                stats->drift = (uint16)0;
                                stats->drift_rate = (uint16)0;
                                stats->transition = (uint8)1;
                                stats->power = (uint8)0;
                                stats->power_remaining = 0;
                                stats->passage_active = (uint16)0;
                                stats->passage_motion = (uint16)0;
                                release_collision_shape(scene_entry(player_roster.objects[player_index])->collision);
                                setup_actor_collision(player_roster.objects[player_index], event_time_ms, NULL);
                                native_pump();
                                round_state.protected_players = 0;
                                scene_entry(scene_entry(player_roster.objects[player_index])->parts.attachments[0])->grid_effect.hidden = 0;
                                scene_entry(scene_entry(player_roster.objects[player_index])->parts.attachments[1])->grid_effect.hidden = 0;
                                update_player_attachments((sint32)player_roster.objects[player_index], (sint32)event_time_ms);
                                native_pump();
                                display = &scene_entry(player_roster.objects[player_index])->grid_effect;
                                music.requested_track = music.previous_track;
                                display->hidden = 0;
                                scene_entry(scene_entry(player_roster.objects[player_index])->parts.attachments[0])->grid_effect.hidden = 0;
                                scene_entry(scene_entry(player_roster.objects[player_index])->parts.attachments[1])->grid_effect.hidden = 0;
                                scene_entry(player_roster.objects[player_index])->grid_effect.order_slot = 6;
                                stats = &scene_entry(player_roster.objects[player_index])->parts.player;
                                current_power = stats->power;
                                stats->display_health = (uint16)0;
                                if (current_power)
                                    stats->power_remaining = 1;
                                PLAYER_INVENTORY *inventory = &scene_entry(player_roster.objects[player_index])->parts.inventory;
                                if (game_session.player_count >= 2)
                                {
                                    for (i = 0; (i < 13); ++i)
                                    {
                                        if ((sint8)arena_options.weapon_level[i])
                                        {
                                            inventory->level[i] = (uint8)((sint32)((uint32)((sint8)arena_options.weapon_level[i]) - 1));
                                            inventory->owned[i] = (uint8)1;
                                        }
                                        else
                                        {
                                            inventory->owned[i] = (uint8)0;
                                        }
                                    }

                                    ammo_index = 0;
                                    do
                                    {
                                        inventory->ammo[ammo_index] = arena_options.ammo[ammo_index];
                                        ++ammo_index;
                                    } while (ammo_index < AMMO_TYPES);
                                    candidate_weapon = 0;
                                    do
                                    {
                                        has_next_weapon = candidate_weapon < 8;
                                        if (inventory->owned[candidate_weapon])
                                        {
                                            actor_weapon(player_roster.objects[player_index])->type = (uint8)candidate_weapon;
                                            ACTOR_WEAPON *weapon = actor_weapon(player_roster.objects[player_index]);
                                            sint32 weapon_index = (sint8)weapon->type;
                                            equip_weapon_level(weapon, weapon_index, (sint8)inventory->level[weapon_index]);
                                            native_pump();
                                            selector_angle = weapon_selector[(sint8)inventory->selection].angle;
                                            inventory->selection = (uint8)candidate_weapon;
                                            inventory->speed = selector_angle;
                                            inventory->target = selector_angle;
                                            inventory->angle = selector_angle;
                                            has_next_weapon = candidate_weapon < 8;
                                            if (inventory->owned[candidate_weapon])
                                                break;
                                        }
                                        ++candidate_weapon;
                                    } while (has_next_weapon);
                                }
                            }
                            ++player_index;
                        } while (player_index < game_session.player_count);
                    }
                    round_state.fade_time_ms = (sint32)event_time_ms;
                    music.requested_track = music.previous_track;
                }
            }
            else
            {
                results_update(event_time_ms);
                native_pump();
            }
        }
        else if (lead_state == 23)
        {
            append_draw_mode(2);
            native_pump();
            append_fade_quad(round_state.fade_intensity);
            native_pump();
            if ((sint32)(event_time_ms - round_state.fade_time_ms) >= 51)
            {
                while (1)
                {
                    round_state.fade_intensity -= 15u;
                    round_state.fade_time_ms += 50;
                    if (!round_state.fade_intensity)
                        break;
                    if ((sint32)(event_time_ms - round_state.fade_time_ms) < 51)
                        return transition;
                }

                resume_index = 0;
                if (game_session.player_count)
                {
                    do
                    {
                        if ((sint32)player_roster.objects[resume_index])
                            scene_entry(player_roster.objects[resume_index])->parts.state = 21;
                        ++resume_index;
                    } while (resume_index < game_session.player_count);
                }
            }
        }
    }
    return transition;
}
