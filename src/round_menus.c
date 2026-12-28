#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "round_menus.h"
#include "hd.h"
#include "collision_slots.h"
#include "weapons.h"
#include "actor_slots.h"
#include "navigation.h"
#include "session.h"
#include "native_cd_toc.h"
#include "results.h"
#include "scene_matrices.h"
#include "sound.h"
#include "game_clock.h"
#include "controls.h"
#include "frame.h"
#include "fixed_angles.h"
#include "native_card.h"
#include "xport.h"
#include "psx.h"
#include "native_runtime.h"
#include "actors.h"
#include "heap_blocks.h"
#include "sprite_packets.h"
#include "hud.h"
#include "game_camera.h"
#include "native_heap.h"
#include "texture.h"
#include "world_grid.h"
#include "background.h"
#include "profiler.h"
#include "scene_setup.h"
#include "terrain_render.h"
#include "actor_lifecycle.h"
#include "psx_gpu.h"
#include "psx_spu.h"
#include "archive_files.h"
#include "loading.h"
#include "movies.h"
#include "native_timers.h"
#include "scene_events.h"
#include "xport_trace.h"

uint32 run_pause_menu(void)
{
    FUNCTION_MARKER(0x800184EC, "SLES_008.65");
    uint32 submenu = 0;
    uint32 selected = 0;
    uint32 size = 30;
    const char *message = NULL;
    uint32 phase = 0;
    uint32 fixed_timer = (uint32)(((sint32)countdown_centiseconds) / 100) * 100 + 90;
    clear_button_edges();
    game_clock_pause();
    sound_mute_voices();
    music_pause();
    uint64 menu_field = xport_frame();
    int first_panel = 1;
    do
    {
        uint64 now = xport_frame();
        if (!first_panel && menu_field == now)
        {
            hd_paused_panel();
            native_pump();
            continue;
        }
        first_panel = 0;
        menu_field = now;
        countdown_centiseconds = fixed_timer;
        snapshot_controller_flags();
        begin_scene_view();
        if (phase != 1)
        {
            if (phase == 0)
            {
                size += 10;
                if (size == 110)
                {
                    phase = 1;
                    clear_button_edges();
                }
            }
            else if (phase == 2)
            {
                size -= 10;
                if (message && size == 40)
                    phase = 7;
                else if (size == 30)
                    phase = 3;
            }
            else if (phase == 7)
                phase = 3;
        }
        if (phase == 1)
        {
            if (consume_button_edge(3))
            {
                selected = 0;
                phase = 2;
            }
            if (submenu == 0)
            {
                if (consume_button_edge(4))
                    selected = selected ? selected - 1 : 2;
                else if (consume_button_edge(6))
                    selected = selected == 2 ? 0 : selected + 1;
                else if (consume_button_edge(14))
                {
                    if (selected == 0)
                        phase = 2;
                    else if (selected == 1)
                    {
                        submenu = 1;
                        clear_button_edges();
                        selected = 4;
                    }
                    else if (selected == 2)
                    {
                        submenu = 2;
                        clear_button_edges();
                        selected = 6;
                    }
                }
            }
            else if (submenu == 1)
            {
                if (consume_button_edge(12))
                {
                    submenu = 0;
                    clear_button_edges();
                    selected = 1;
                }
                else if (consume_button_edge(7) || consume_button_edge(5))
                    selected = selected == 3 ? 4 : 3;
                else if (consume_button_edge(14))
                {
                    if (selected == 3)
                    {
                        message = "Restarting";
                        phase = 2;
                    }
                    else
                    {
                        submenu = 0;
                        clear_button_edges();
                        selected = 1;
                    }
                }
            }
            else if (submenu == 2)
            {
                if (consume_button_edge(12))
                {
                    submenu = 0;
                    clear_button_edges();
                    selected = 2;
                }
                else if (consume_button_edge(7) || consume_button_edge(5))
                    selected = selected == 5 ? 6 : 5;
                else if (consume_button_edge(14))
                {
                    if (selected == 5)
                    {
                        message = "Loading";
                        phase = 2;
                    }
                    else
                    {
                        submenu = 0;
                        clear_button_edges();
                        selected = 2;
                    }
                }
            }
        }
        draw_pause_panel(phase, message, submenu, selected, size);
        hd_paused_panel();
        native_pump();
    } while (phase != 3);
    clear_button_edges();
    game_clock_resume();
    if (selected == 0)
    {
        sound_restore_voices();
        music_resume();
        return 0;
    }
    if (selected == 3)
    {
        replay_playing = 0;
        return 1;
    }
    return selected == 5 ? 2 : 0;
}

uint32 run_multiplayer_end_menu(void)
{
    FUNCTION_MARKER(0x80017C10, "SLES_008.65");
    uint32 submenu = 0;
    uint32 selected = 0;
    uint32 height = 30;
    const char *message = NULL;
    uint32 phase = 0;
    clear_button_edges();
    game_clock_pause();
    reset_sound_processing();
    uint64 menu_field = xport_frame();
    int first_panel = 1;
    do
    {
        uint64 now = xport_frame();
        if (!first_panel && menu_field == now)
        {
            hd_paused_panel();
            native_pump();
            continue;
        }
        first_panel = 0;
        menu_field = now;
        snapshot_controller_flags();
        begin_scene_view();
        switch (phase)
        {
            case 0:
                height += 10;
                if (height == 110)
                {
                    phase = 1;
                    clear_button_edges();
                }
                break;
            case 2:
                height -= 10;
                if (message && height == 40)
                    phase = 7;
                else if (height == 30)
                    phase = 3;
                break;
            case 4:
                height += 10;
                if (height == 170)
                {
                    phase = 5;
                    clear_button_edges();
                }
                break;
            case 6:
                height -= 10;
                if (height == 110)
                {
                    phase = 1;
                    clear_button_edges();
                }
                break;
            case 7:
                phase = 3;
                break;
        }
        if (phase == 1 || phase == 5)
        {
            if (submenu == 0)
            {
                if (consume_button_edge(4))
                    selected = selected ? selected - 1 : 2;
                else if (consume_button_edge(6))
                    selected = selected == 2 ? 0 : selected + 1;
                else if (consume_button_edge(14))
                {
                    if (selected == 0)
                    {
                        message = "Replaying";
                        phase = 2;
                    }
                    else if (selected == 1)
                    {
                        phase = 4;
                        clear_button_edges();
                        submenu = 1;
                        selected = (sint8)arena_options.arena ? 3 : 4;
                    }
                    else if (selected == 2)
                    {
                        submenu = 2;
                        clear_button_edges();
                        selected = 14;
                    }
                }
            }
            else if (submenu == 1)
            {
                if (consume_button_edge(3) || consume_button_edge(12))
                {
                    submenu = 0;
                    clear_button_edges();
                    selected = 1;
                    phase = 6;
                }
                else if (consume_button_edge(4))
                {
                    --selected;
                    if (selected < 3)
                        selected = 12;
                    if ((uint32)(sint32)(sint8)arena_options.arena == selected - 3)
                    {
                        --selected;
                        if (selected < 3)
                            selected = 12;
                    }
                }
                else if (consume_button_edge(6))
                {
                    ++selected;
                    if (selected >= 13)
                        selected = 3;
                    if ((uint32)(sint32)(sint8)arena_options.arena == selected - 3)
                    {
                        ++selected;
                        if (selected >= 13)
                            selected = 3;
                    }
                }
                else if (consume_button_edge(14))
                {
                    clear_button_edges();
                    message = "Loading";
                    phase = 2;
                }
            }
            else if (submenu == 2)
            {
                if (consume_button_edge(3) || consume_button_edge(12))
                {
                    submenu = 0;
                    clear_button_edges();
                    selected = 2;
                }
                else if (consume_button_edge(7) || consume_button_edge(5))
                    selected = selected == 14 ? 13 : 14;
                else if (consume_button_edge(14))
                {
                    if (selected == 13)
                    {
                        message = "Loading";
                        phase = 2;
                    }
                    else
                    {
                        submenu = 0;
                        clear_button_edges();
                        selected = 2;
                    }
                }
            }
        }
        draw_battle_panel(phase, message, submenu, selected, height);
        hd_paused_panel();
        native_pump();
        music_update();
    } while (phase != 3);
    game_clock_resume();
    clear_button_edges();
    round_state.game_over = 0;
    if (selected == 0)
        return 1;
    if (selected >= 3 && selected <= 12)
    {
        arena_options.arena = (uint8)(selected - 3);
        game_session.level = (uint8)(selected + 17);
        return 6;
    }
    return selected == 13 ? 2 : 0;
}

uint32 run_level_complete_menu(void)
{
    FUNCTION_MARKER(0x80018DB0, "SLES_008.65");
    uint32 submenu = 0;
    uint32 selected = 0;
    uint32 height = 30;
    const char *message = NULL;
    uint32 phase = 0;
    fade_music_volume(4095);
    music_pause_or_stop();
    VSync(0);
    native_pump();
    VSync(0);
    native_pump();
    uint32 track = (game_session.level >> 2) * 5 + 10;
    music.requested_track = track;
    music_play(track, 0);
    music_set_volume(game_options.music_volume);
    clear_button_edges();
    game_clock_pause();
    reset_sound_processing();
    uint32 level = game_session.level + 1;
    game_session.level = (uint8)level;
    checkpoint_advance(level & 255);
    uint64 menu_field = xport_frame();
    int first_panel = 1;
    do
    {
        uint64 now = xport_frame();
        if (!first_panel && menu_field == now)
        {
            hd_paused_panel();
            native_pump();
            continue;
        }
        first_panel = 0;
        menu_field = now;
        snapshot_controller_flags();
        begin_scene_view();
        if (phase == 0)
        {
            height += 10;
            if (height == 160)
            {
                phase = 1;
                clear_button_edges();
            }
        }
        else if (phase == 2)
        {
            height -= 10;
            if (message && height == 40)
                phase = 7;
            else if (height == 30)
                phase = 3;
        }
        else if (phase == 7)
            phase = 3;
        if (submenu == 0)
        {
            if (consume_button_edge(4))
            {
                selected = selected ? selected - 1 : 3;
            }
            else if (consume_button_edge(6))
            {
                selected = selected == 3 ? 0 : selected + 1;
            }
            else if (consume_button_edge(14))
            {
                if (selected == 0 || selected == 2)
                {
                    message = "Loading";
                    phase = 2;
                }
                else if (selected == 1)
                {
                    if (native_save_game() == 1)
                    {
                        message = "Loading";
                        phase = 2;
                    }
                }
                else if (selected == 3)
                {
                    submenu = 1;
                    clear_button_edges();
                    selected = 5;
                }
            }
        }
        else if (submenu == 1)
        {
            if (consume_button_edge(3) || consume_button_edge(12))
            {
                submenu = 0;
                clear_button_edges();
                selected = 3;
            }
            else if (consume_button_edge(7) || consume_button_edge(5))
                selected = selected == 5 ? 4 : 5;
            else if (consume_button_edge(14))
            {
                if (selected == 4)
                {
                    message = "Loading";
                    phase = 2;
                }
                else
                {
                    submenu = 0;
                    clear_button_edges();
                    selected = 3;
                }
            }
        }
        draw_level_panel(phase, message, submenu, selected, height);
        hd_paused_panel();
        native_pump();
        music_update();
    } while (phase != 3);
    game_clock_resume();
    clear_button_edges();
    if (selected == 0 || selected == 1)
        return 3;
    if (selected == 2)
        return 5;
    return selected == 4 ? 2 : 0;
}

static uint32 draw_panel_text(const char *text, uint32 x, uint32 y, uint32 style)
{
    FUNCTION_MARKER(0x80017618, "SLES_008.65");
    uint32 red, green, blue, flags = 0;
    switch (style)
    {
        case 0:
            red = 52;
            green = 44;
            blue = 30;
            break;
        case 1:
            red = 128;
            green = 128;
            blue = 128;
            break;
        case 2:
            red = 52;
            green = 44;
            blue = 30;
            flags = 1;
            break;
        case 3:
            red = 96;
            green = 32;
            blue = 32;
            break;
        case 4:
            red = 108;
            green = 96;
            blue = 32;
            break;
        default:
            return 0;
    }
    append_colored_text(text, x, y, red, green, blue, flags);
    native_pump();
    return 0;
}

uint32 draw_centered_panel_text(const char *text, uint32 y, uint32 style)
{
    FUNCTION_MARKER(0x800175A8, "SLES_008.65");
    uint32 length = (uint32)strlen(text);
    native_pump();
    uint32 width = length * 9 - 1;
    uint32 result = draw_panel_text(text, 192 - (uint32)((sint32)(width + (width >> 31)) >> 1), y, style);
    native_pump();
    return result;
}

static uint32 draw_countdown_tile(uint32 x, uint32 y, uint32 tile)
{
    FUNCTION_MARKER(0x80015CAC, "SLES_008.65");
    sint32 index = (sint16)tile;
    sint32 row = index / 4;
    uint32 u = (index - row * 4) * 16;
    uint32 v = (uint32)row << 4;
    x = (sint32)(sint16)x;
    y = (sint32)(sint16)y;
    uint32 size = HUD_SCALE * 15;
    return append_textured_rectangle(6011, u, v, 15, 15, x, y, size, size, 0);
}

uint32 draw_round_countdown(uint32 seconds)
{
    FUNCTION_MARKER(0x80015B1C, "SLES_008.65");
    if ((sint32)seconds >= 60)
    {
        const uint32 scale = HUD_SCALE;
        draw_countdown_tile(((sint16)(192 - 30 * scale)), 20, (uint32)(sint32)(sint16)((sint32)seconds / 60));
    }
    const uint32 scale = HUD_SCALE;
    draw_countdown_tile(((sint16)(192 - 14 * scale)), 20, 10);
    draw_countdown_tile(((sint16)(192 - 5 * scale)), 20, (uint32)(sint32)(sint16)((sint32)seconds % 60 / 10));
    return draw_countdown_tile(((sint16)(192 + 12 * scale)), 20, (uint32)(sint32)(sint16)((sint32)seconds % 10));
}

uint32 draw_pause_panel(uint32 phase, const char *message, uint32 submenu, uint32 selected, uint32 height)
{
    FUNCTION_MARKER(0x800188E8, "SLES_008.65");
    sint32 top = (sint32)(256 - height) / 2;
    append_draw_mode(0);
    append_solid_quad(0, 0, 384, 256, 80, 60, 44, 1);
    append_draw_mode(2);
    append_solid_quad(0, 0, 384, 256, 12, 20, 36, 1);
    draw_panel_frame(117, top, 150, height);
    native_pump();
    if (phase == 1)
    {
        draw_centered_panel_text("* Paused *", (uint32)top + 26, 1);
        if (submenu == 0)
        {
            draw_centered_panel_text("Continue", (uint32)top + 61, selected == 0);
            draw_centered_panel_text("Restart", (uint32)top + 72, selected == 1);
            draw_centered_panel_text("Quit", (uint32)top + 83, selected == 2);
        }
        else if (submenu == 1)
        {
            draw_centered_panel_text("Restart?", (uint32)top + 61, 1);
            draw_centered_panel_text("Yes     ", (uint32)top + 83, selected == 3);
            draw_centered_panel_text("      No", (uint32)top + 83, selected == 4);
        }
        else if (submenu == 2)
        {
            draw_centered_panel_text("Quit?", (uint32)top + 61, 1);
            draw_centered_panel_text("Yes     ", (uint32)top + 83, selected == 5);
            draw_centered_panel_text("      No", (uint32)top + 83, selected == 6);
        }
        if (game_session.player_count == 1)
        {
            uint32 x = 140;
            for (uint32 index = 0; game_session.level < CAMPAIGN_LEVELS && index < LEVEL_CODE_LENGTH; ++index)
            {
                sint32 kind = level_codes[game_session.level][index];
                if (kind >= 0 && kind <= 3)
                    append_sprite(377 + kind, 0, 0, 16, 16, x, (uint32)top + 39, 0);
                x += 18;
            }
        }
    }
    if (game_session.player_count == 1)
    {
        uint32 multitap = controller_multitap(0);
        if (!controller_slot_ready(0))
        {
            draw_centered_panel_text(multitap ? "Controller in port 1-A" : "Controller in port 1", 31, 1);
            draw_centered_panel_text("has been removed", 41, 1);
        }
    }
    else
    {
        uint32 multitap = controller_multitap(0);
        uint32 configuration = game_session.multitap_port;
        if (configuration == 1 && !multitap)
        {
            draw_centered_panel_text("Multi tap in port 1", 214, 1);
            draw_centered_panel_text("has been removed", 224, 1);
        }
        else if (configuration == 2 && !controller_multitap(4))
        {
            draw_centered_panel_text("Multi tap in port 2", 214, 1);
            draw_centered_panel_text("has been removed", 224, 1);
        }
        else if (!controller_slot_ready(0))
        {
            draw_centered_panel_text(multitap ? "Controller in port 1-A" : "Controller in port 1", 31, 1);
            draw_centered_panel_text("has been removed", 41, 1);
        }
    }
    if ((phase == 7 || phase == 3) && message)
        draw_centered_panel_text(message, 124, 1);
    return music_update();
}

static uint32 panel_row(uint32 corner, uint32 middle, uint32 x, uint32 y, uint32 width, uint32 height)
{
    append_textured_glyph(corner, 0, 0, 15, height, x, y, 0);
    uint32 current_x = x + 15;
    uint32 remaining = width - 28;
    do
    {
        append_textured_glyph(middle, 0, 0, ((sint32)remaining < 16 ? remaining : 15), height, current_x, y, 0);
        remaining -= 15;
        current_x += 15;
    } while ((sint32)remaining > 0);
    return append_textured_glyph(corner, 0, 0, 15, height, x + width - 15, y, 2);
}

uint32 draw_panel_frame(uint32 x, uint32 y, uint32 width, uint32 height)
{
    FUNCTION_MARKER(0x800176C8, "SLES_008.65");
    if ((sint32)height < 30)
        height = 30;
    panel_row(381, 384, x, y, width, 15);
    uint32 remaining = height - 30;
    if ((sint32)remaining >= 16)
        panel_row(382, 385, x, y + 15, width, 15);
    else if ((sint32)remaining >= 0)
        panel_row(382, 385, x, y + 15, width, remaining + 1);
    uint32 current_y = y + 29;
    remaining = height - 42;
    do
    {
        panel_row(383, 386, x, current_y, width, ((sint32)remaining < 16 ? remaining : 15));
        remaining -= 15;
        current_y += 15;
    } while ((sint32)remaining > 0);
    return panel_row(381, 384, x, y + height - 15, width, 15);
}

uint32 draw_level_panel(uint32 phase, const char *message, uint32 submenu, uint32 selected, uint32 height)
{
    FUNCTION_MARKER(0x80019360, "SLES_008.65");
    uint32 player = level_hud.player;
    PLAYER_STATE *stats = &scene_entry(player_roster.objects[player])->parts.player;
    uint32 top = (sint32)(256 - height) / 2;
    append_draw_mode(0);
    append_solid_quad(0, 0, 384, 256, 80, 60, 44, 1);
    append_draw_mode(2);
    append_solid_quad(0, 0, 384, 256, 12, 20, 36, 1);
    draw_panel_frame(92, top, 200, height);
    if (phase == 1)
    {
        if ((sint16)level_hud.treasure_count > 0)
        {
            draw_centered_panel_text("* Level Complete *", top + 26, 1);
            sint32 counter = treasure_tally_frame;
            sint32 amount = (sint16)stats->treasure;
            char text[32];
            if (amount < counter / 4)
            {
                snprintf(text, sizeof(text), "Treasure %2d/%2d", amount, (sint16)level_hud.treasure_count);
                native_pump();
                amount = (sint16)stats->treasure;
                if (amount == (sint16)level_hud.treasure_count)
                {
                    if (treasure_tally_frame == (uint32)amount * 4 + 5)
                        sound_play_resource(27, 128, 15, 15, 256, 0, 0);
                    if (treasure_tally_frame & 8)
                        draw_centered_panel_text("P E R F E C T", top + 81, 4);
                }
            }
            else
            {
                if (!(counter & 3))
                    sound_play_resource(27, 255, 15, 15, 256, 0, 0);
                counter = treasure_tally_frame;
                snprintf(text, sizeof(text), "Treasure %2d/%2d", counter / 4, (sint16)level_hud.treasure_count);
                native_pump();
            }
            treasure_tally_frame += 1;
            draw_centered_panel_text(text, top + 61, 3);
        }
        else
            draw_centered_panel_text("* Region Complete *", top + 26, 1);
        if (submenu == 0)
        {
            draw_centered_panel_text("Continue", top + 101, selected == 0);
            uint32 style = selected == 1;
            draw_centered_panel_text("Quick Save", top + 112, style);
            draw_centered_panel_text("Save Game", top + 123, selected == 2);
            draw_centered_panel_text("Quit", top + 134, selected == 3);
        }
        else if (submenu == 1)
        {
            draw_centered_panel_text("Quit?", top + 101, 1);
            draw_centered_panel_text("Yes     ", top + 123, selected == 4);
            draw_centered_panel_text("      No", top + 123, selected == 5);
        }
        else if (submenu == 2)
        {
            switch (selected)
            {
                case 6:
                case 7:
                    draw_centered_panel_text("Overwrite?", top + 101, 1);
                    draw_centered_panel_text("Yes     ", top + 123, selected == 6);
                    draw_centered_panel_text("      No", top + 123, selected == 7);
                    break;
                case 9:
                case 10:
                    draw_centered_panel_text(selected == 9 ? "Quick Save Okay" : "Quick Save Failed", top + 101, 1);
                    draw_centered_panel_text("Press X", top + 123, 1);
                    break;
                case 11:
                    draw_centered_panel_text("Checking Card", top + 101, 1);
                    break;
                case 12:
                    draw_centered_panel_text("Quick Saving", top + 101, 1);
                    break;
            }
        }
        uint32 x = 140;
        for (uint32 index = 0; game_session.level < CAMPAIGN_LEVELS && index < LEVEL_CODE_LENGTH; ++index)
        {
            sint32 kind = level_codes[game_session.level][index];
            if (kind >= 0 && kind <= 3)
                append_sprite(377 + kind, 0, 0, 16, 16, x, top + 39, 0);
            x += 18;
        }
    }
    else
        treasure_tally_frame = 0;
    if ((phase == 7 || phase == 3) && message)
        draw_centered_panel_text(message, 124, 1);
    return 0;
}

uint32 decode_pause_map(uint16 *output, uint32 pixels, const PAUSE_MAP_HEADER *image, uint32 bytes, uint16 flags)
{
    FUNCTION_MARKER(0x800164EC, "SLES_008.65");
    PAUSE_MAP_DECODER decoder;
    init_pause_map(&decoder, image, bytes, flags);
    for (uint32 row = 0; decoder.remaining; ++row)
    {
        if (!output || row >= PAUSE_MAP_HEIGHT || pixels < PAUSE_MAP_WIDTH)
            return native_missing_value(0x800164EC, "pause map output");
        decode_map_row(&decoder, output);
        output += PAUSE_MAP_WIDTH;
        pixels -= PAUSE_MAP_WIDTH;
    }
    return image->length - decoder.remaining;
}

void decode_map_row(PAUSE_MAP_DECODER *decoder, uint16 *output)
{
    FUNCTION_MARKER(0x80016a50, "SLES_008.65");
    uint32 written = 0;
    while (written < PAUSE_MAP_WIDTH)
    {
        if (decoder->remaining < 2)
            native_missing_value(0x80016A50, "pause map group");
        uint32 group = decoder->cursor[0] | (uint32)decoder->cursor[1] << 8;
        decoder->cursor += 2;
        decoder->remaining -= 2;
        uint32 runs = group >> 4;
        if (runs > decoder->remaining)
            native_missing_value(0x80016A50, "pause map runs");
        uint32 visible = decoder->flags & 1u << (group & 15);
        for (uint32 i = 0; i < runs; ++i)
        {
            uint32 run = *decoder->cursor++;
            --decoder->remaining;
            uint32 count = run >> decoder->shift;
            uint32 index = visible ? run & (1u << decoder->shift) - 1 : 0;
            if (index >= decoder->colors || count > PAUSE_MAP_WIDTH - written)
                native_missing_value(0x80016A50, "pause map row");
            for (uint32 j = 0; j < count; ++j)
            {
                output[written++] = decoder->palette[index];
            }
        }
    }
}

uint32 show_pause_map(uint32 time, const PAUSE_MAP_HEADER *image, uint32 bytes)
{
    FUNCTION_MARKER(0x80015fa8, "SLES_008.65");
    uint32 paused = 0;
    switch (music.level_track)
    {
        case 9:
        case 14:
        case 19:
        case 24:
        case 29:
            paused = 1;
            music_pause();
            native_pump();
            break;
    }
    PAUSE_MAP_DECODER decoder;
    init_pause_map(&decoder, image, bytes, 0);
    begin_scene_view();
    draw_map_border();
    draw_map_markers(time);
    PSX_RECT rect = {(384 - PAUSE_MAP_WIDTH) / 2, (256 - PAUSE_MAP_HEIGHT) / 2, PAUSE_MAP_WIDTH, 1};
    if (!frame_page)
        rect.y += 256;
    decoder.flags = collected_map_flags | 1;
    DrawSync(0);
    native_pump();
    static uint16 pixels[PAUSE_MAP_HEIGHT][PAUSE_MAP_WIDTH];
    uint32 rows = 0;
    while (decoder.remaining)
    {
        if (rows >= PAUSE_MAP_HEIGHT)
            return native_missing_value(0x80015FA8, "pause map height");
        decode_map_row(&decoder, pixels[rows++]);
        native_pump();
    }
    rect.h = (sint16)rows;
    hd_page_image(rect);
    // the map is uploaded into the display page opposite the current draw page
    int previous = -1;
    uint64 last = xport_frame();
    for (;;)
    {
        int enhanced = xport_hd;
        if (previous != enhanced)
        {
            gpu_load_image_span(&rect, pixels, rows * sizeof(pixels[0]));
            PutDrawEnv(&frame_buffers[1 - frame_page].draw);
            PutDispEnv(&drawing_frame->display);
            hd_stage_map(frame_page, enhanced);
            previous = enhanced;
        }
        hd_flip_game(frame_page, enhanced);
        native_pump();
        uint64 now = xport_frame();
        if (last == now)
            continue;
        last = now;
        snapshot_controller_flags();
        if (consume_button_edge(active_controls->button[9]))
            break;
        music_update();
    }
    if (!paused)
        return 1;
    uint32 resumed = music_resume();
    native_pump();
    return resumed;
}

static RESOURCE_SLOT map_row_reservation;

void reserve_map_row(uint32 width)
{
    FUNCTION_MARKER(0x80016220, "SLES_008.65");
    allocate_heap_resource(&map_row_reservation, width * 2, 0);
}

void release_map_row(void)
{
    FUNCTION_MARKER(0x80016254, "SLES_008.65");
    release_heap_resource(&map_row_reservation);
}

void init_pause_map(PAUSE_MAP_DECODER *decoder, const PAUSE_MAP_HEADER *image, uint32 bytes, uint16 flags)
{
    FUNCTION_MARKER(0x800169D0, "SLES_008.65");
    if (!image || bytes < sizeof(*image) || image->width != PAUSE_MAP_WIDTH || image->height != PAUSE_MAP_HEIGHT || !image->colors || image->colors > 256 || image->shift > 8 || image->palette_offset > bytes || image->colors * 3u > bytes - image->palette_offset || image->stream_offset > bytes || image->length > bytes - image->stream_offset)
        native_missing_value(0x800169D0, "pause map header");
    const uint8 *data = (const uint8 *)image;
    const uint8 *palette = data + image->palette_offset;
    decoder->cursor = data + image->stream_offset;
    decoder->remaining = image->length;
    decoder->colors = image->colors;
    decoder->shift = image->shift;
    decoder->flags = flags;
    for (uint32 i = 0; i < image->colors; ++i)
    {
        uint32 red = (*palette++ + 4u) >> 3;
        uint32 green = (*palette++ + 4u) >> 3;
        uint32 blue = (*palette++ + 4u) >> 3;
        decoder->palette[i] = (uint16)(red | green << 5 | blue << 10);
    }
}

sint32 check_pause_map(uint32 time)
{
    FUNCTION_MARKER(0x8001627c, "SLES_008.65");
    uint32 pressed = consume_button_edge((uint8)active_controls->button[9]);
    native_pump();
    if (!pressed || !player_roster.primary || game_session.level >= 20)
        return 0;
    game_clock_pause();
    sound_mute_voices();
    RESOURCE_SLOT *handle = acquire_resource_by_id(2221);
    uint32 bytes = memory_payload_size(handle);
    const PAUSE_MAP_HEADER *image = (const PAUSE_MAP_HEADER *)handle->block->data;
    if (!image || bytes < sizeof(*image) || image->width != PAUSE_MAP_WIDTH)
        return native_missing_value(0x8001627C, "pause map resource");
    reserve_map_row(image->width);
    show_pause_map(time, image, bytes);
    release_map_row();
    memory_release_reference(handle);
    native_pump();
    sound_restore_voices();
    game_clock_resume();
    {
        uint32 call_result = clear_button_edges();
        native_pump();
        return call_result;
    }
}
