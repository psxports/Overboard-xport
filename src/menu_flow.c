#include "menu_flow.h"
#include "texture.h"
#include "menu.h"
#include "heap_blocks.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "native_heap.h"
#include "archive_files.h"
#include "world_grid.h"
#include "session.h"
#include "native_cd_toc.h"
#include "sound.h"
#include "profiler.h"
#include "game_clock.h"
#include "loading.h"
#include "frame.h"
#include "background.h"
#include "psx.h"
#include "native_runtime.h"
#include "menu_controls.h"
#include "arena_rules.h"
#include "menu_actions.h"
#include "scene_setup.h"
#include "menu_layout.h"
#include "controls.h"

uint32 run_front_menu(uint32 load_only)
{
    FUNCTION_MARKER(0x80023308, "SLES_008.65");
    sint32 selection;
    sint32 card_result;
    sint32 arena_result;
    sint8 demo_level;
    archive_cache_allocate(128);
    loading_begin();
    cd_init();
    reset_menu_state();
    cd_completion();
    loading_total_bytes = install_resource_directory(MENU_DIRECTORY);
    ensure_resource_loaded(resource_slot(4754));
    loading_finish();
    archive_cache_release();
    allocate_packet_pages(61440);
    background_init();
    music_init();
    cd_completion();
    music_play(2, 1);
    music_set_volume(game_options.music_volume);
    clear_button_edges();
    menu_light[0] = 12288;
    menu_light[1] = -5888;
    menu_fill_light[1] = -13568;
    menu_light[2] = 12288;
    menu_fill_light[0] = 0;
    menu_fill_light[2] = -4096;
    scene_random_seed(0);
    scene_reset_lights(0, 0, 0);
    scene_add_light(menu_light, 255, 2, 255, 255, 255);
    init_scene_geometry();
    native_pump();
    const SCENE_POSITION menu_position = {0, 0, (uint32)-5000};
    set_scene_view(menu_position, &identity_q14, event_time_ms);
    clear_scene_buffers();
    if (load_only)
    {
        load_front_checkpoint();
        native_pump();
    }
    else
    {
        game_session.level = (uint8)0;
        checkpoint_start_level();
        native_pump();
        FRONT_MENU root, start, options, password;
        MENU_ITEM entries[11 + LEVEL_CODE_LENGTH];
        init_menu(&root, &main_menu_template);
        native_pump();
        init_menu_item(&entries[0], &campaign_entry);
        native_pump();
        init_menu(&start, &start_menu_template);
        native_pump();
        attach_owned_menu(&root, &entries[0], &start);
        native_pump();
        init_menu_item(&entries[1], &arena_entry);
        native_pump();
        append_menu_item(&root, &entries[1]);
        native_pump();
        init_menu_item(&entries[2], &options_entry);
        native_pump();
        init_menu(&options, &options_menu_template);
        native_pump();
        attach_owned_menu(&root, &entries[2], &options);
        native_pump();
        init_menu_item(&entries[3], &difficulty_entry);
        native_pump();
        append_menu_item(&options, &entries[3]);
        native_pump();
        init_menu_item(&entries[4], &controls_entry);
        native_pump();
        append_menu_item(&options, &entries[4]);
        native_pump();
        init_menu_item(&entries[5], &effects_entry);
        native_pump();
        append_menu_item(&options, &entries[5]);
        native_pump();
        init_menu_item(&entries[6], &music_entry);
        native_pump();
        append_menu_item(&options, &entries[6]);
        native_pump();
        init_menu_item(&entries[7], &mode_entry);
        native_pump();
        append_menu_item(&options, &entries[7]);
        native_pump();
        init_menu_item(&entries[8], &new_game_entry);
        native_pump();
        append_menu_item(&start, &entries[8]);
        native_pump();
        init_menu_item(&entries[9], &password_entry);
        native_pump();
        init_menu(&password, &password_menu_template);
        native_pump();
        attach_owned_menu(&start, &entries[9], &password);
        native_pump();
        init_menu_item(&entries[10], &card_entry);
        native_pump();
        append_menu_item(&start, &entries[10]);
        native_pump();
        for (uint32 i = 0; i < LEVEL_CODE_LENGTH; ++i)
        {
            MENU_ITEM *wheel = &entries[11 + i];
            init_menu_item(wheel, &wheel_entry);
            native_pump();
            append_menu_item(&password, wheel);
            native_pump();
            wheel->id = i;
        }
        enter_menu(&root);
        native_pump();
        FRONT_MENU *current = &root;
        set_menu_timeout(3000);
        native_pump();
        while (1)
        {
            snapshot_controller_flags();
            native_pump();
            begin_scene_view();
            update_sound_voices();
            music_update();
            selection = update_menu(&current);
            native_pump();
            if (active_hints)
            {
                draw_front_hints(active_hints);
                native_pump();
            }
            while (frame_pending)
            {
                native_pump();
            }

            DrawSync(0);
            native_pump();
            pending_frame = drawing_frame;
            switch_frame_buffer();
            native_pump();
            frame_pending = 1;
            if (selection == 100)
            {
                card_result = load_front_checkpoint();
                native_pump();
                if (card_result)
                {
                    if (card_result > 0 && card_result == 1)
                    {
                        restart_menu_timeout();
                        native_pump();
                        game_session.demo = (uint8)0;
                        music_set_volume(game_options.music_volume);
                        sound_set_effects_volume(game_options.effects_volume);
                        native_pump();
                    }
                }
                else
                {
                    current = &start;
                    enter_menu(current);
                    native_pump();
                    selection = 0u - 1;
                    music_set_volume(game_options.music_volume);
                    sound_set_effects_volume(game_options.effects_volume);
                    native_pump();
                }
            }
            else if (selection == 200)
            {
                arena_result = arena_join_menu(5);
                native_pump();
                if (arena_result)
                {
                    if (arena_result == 1)
                    {
                        game_session.demo = (uint8)0;
                        game_session.arena_mode = 1;
                        game_session.level = (uint8)(arena_options.arena + 20);
                        restart_menu_timeout();
                        native_pump();
                    }
                }
                else
                {
                    selection = 0u - 1;
                    current = &root;
                    enter_menu(current);
                    native_pump();
                }
            }
            else
            {
                game_session.arena_mode = 0;
            }
            if (current == &root && ((sint32)countdown_centiseconds) <= 0)
                break;
            if (selection != (sint32)(0u - 1))
                goto LABEL_33;
        }

        game_session.player_count = (uint8)1;
        game_session.demo = (uint8)1;
        uint32 demo_roll = continuous_random15();
        native_pump();
        game_session.demo_index = (uint8)(((sint32)demo_roll >> 4) % 5);
        switch ((uint32)game_session.demo_index)
        {
            case 0:
                demo_level = 2;
                goto LABEL_30;

            case 1:
                demo_level = 5;
                goto LABEL_30;

            case 2:
                demo_level = 9;
                goto LABEL_30;

            case 3:
                demo_level = 13;
                goto LABEL_30;

            case 4:
                demo_level = 16;
            LABEL_30:
                game_session.level = demo_level;

                break;

            default:
                break;
        }

        checkpoint_start_level();
        native_pump();
        leave_menu(current);
        native_pump();
    LABEL_33:
        music_update();

        update_sound_voices();
        release_menu(&root);
        native_pump();
    }
    /* The original callback setter return is unused */
    frame_set_callback(NULL);
    background_release();
    release_packet_pages();
    discard_resource(resource_slot(4753));
    purge_unlocked_blocks();
    reset_texture_layout();
    native_pump();
    native_pump();
    return fade_music_volume(0x3FFFF);
}
