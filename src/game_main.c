#include <string.h>

#include "actors.h"
#include "heap_blocks.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "archive_files.h"
#include "frame.h"
#include "session.h"
#include "sound.h"
#include "game_clock.h"
#include "movies.h"
#include "psx.h"
#include "psx_gpu.h"
#include "native_runtime.h"
#include "native_cd_toc.h"
#include "level_session.h"
#include "actor_animation.h"
#include "actor_lifecycle.h"
#include "menu_flow.h"
#include "scene_setup.h"
#include "collision_slots.h"
#include "navigation.h"
#include "world_grid.h"
#include "actor_slots.h"
#include "boss_behavior.h"
#include "controls.h"
#include "game_camera.h"
#include "profiler.h"
#include "menu.h"
#include "menu_layout.h"
#include "actor_definitions.h"

const uint32 xport_gpu_graph_type_address = 0;

#define GAME_HEAP_LIMIT 0x127890u

static void run_game(void)
{
    FUNCTION_MARKER(0x80022CD4, "SLES_008.65");
    uint32 requested_size = 0x190000;
    uint32 state = 0;
    RESOURCE_SLOT startup_reservation = {0};
    ResetCallback();
    native_pump();
    cd_init();

    /* preserve the event pump for each heap probe and the final 1 KiB deduction */
    do
    {
        native_pump();
        if (xport_isquit())
        {
            return;
        }
        requested_size -= 0x400;
    } while (requested_size + 0x400 > GAME_HEAP_LIMIT);
    initialize_heap(requested_size);
    cd_init();
    attach_resource_pages();
    archive_reset();
    cd_init();
    while (cd_completion() != 2)
    {
        if (xport_isquit())
        {
            return;
        }
    }
    allocate_heap_resource(&startup_reservation, 0xEA60, 0);
    archive_cache_default();
    release_heap_resource(&startup_reservation);
    cd_init();
    while (cd_completion() != 2)
    {
        if (xport_isquit())
        {
            return;
        }
    }
    open_resource_directory();
    archive_cache_release();
    start_display_renderer();
    timers_start();
    countdown_start();
    start_scene_services();
    start_configured_sound();
    /* Native saves do not initialize or poll memory cards */
    clear_video_memory();
    /* Skip the startup warning resource load, display and countdown */
    clear_video_memory();
    movie_play_startup();
    load_startup_directory();
    load_player_profile();
    music_set_volume(game_options.music_volume);
    sound_set_effects_volume(game_options.effects_volume);
    while (!xport_isquit())
    {
        run_front_menu(state == 5 ? 2 : 0);
        start_configured_sound();
        state = run_game_session();
    }
    reset_scene_entries();
    reset_actor_animations();
    reset_scene_objects(0);
}

void xport_main(void)
{
    if (!native_cd_files_init())
    {
        xport_message_error("Overboard!", "Cannot initialize DATA file access");
        xport_set_exit_code(1);
        return;
    }
    if (native_cd_toc_init() != 31)
    {
        xport_message_error("Overboard!", "Cannot initialize music track metadata");
        xport_set_exit_code(1);
        return;
    }
    native_runtime_init();
    run_game();
    shutdown_heap();
}

GAME_PROFILER game_profiler;

void reset_game_state(void)
{
    memset(&level_hud, 0, sizeof(level_hud));
    reset_scene_entries();
    reset_muzzle_angles();
    reset_actor_animations();
    scene_lists = (SCENE_LISTS){.attack_particles = 1};
    actor_schedule = (ACTOR_SCHEDULE){.actor_41_spawn.type = 41, .shared_spawn.type = 241};
    child_collision_preset = NULL;
    child_contact_handler = NULL;
    memset(child_246_extents, 0, sizeof(child_246_extents));
    spawn_extents = (SPAWN_EXTENTS){0};
    boss_home = (SCENE_POSITION){0};
    memset(actor_slots, 0, sizeof(actor_slots));
    actor_sequence = (ACTOR_SEQUENCE){.next_slot_serial = 1};
    reset_beam_pattern();
    reset_level_lighting();
    reset_camera_presets();
    boss_turrets_reset();
    navigation_reset();
    player_target = (ACTOR_TARGET){0};
    slot_target = (ACTOR_TARGET){0};
    steering_target = (ACTOR_TARGET){0};
    memset(&terrain_window, 0, sizeof(terrain_window));
    memset(player_inputs, 0, sizeof(player_inputs));
    memset(&game_profiler, 0, sizeof(game_profiler));
}

void reset_menu_state(void)
{
    memset(arena_join, 0, sizeof(arena_join));
    menu_timeout = (MENU_TIMEOUT){0};
    front_models = (FRONT_MODELS){0};
    reset_front_hints();
    arena_weapon = 0;
}
