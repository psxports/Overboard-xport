#include "hd.h"
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>

#include "hud.h"
#include "heap_blocks.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "actor_slots.h"
#include "game_camera.h"
#include "collision_slots.h"
#include "frame.h"
#include "world_grid.h"
#include "results.h"
#include "session.h"
#include "native_runtime.h"
#include "game_clock.h"
#include "fixed_angles.h"
#include "psx.h"
#include "actors.h"
#include "background.h"
#include "texture.h"
#include "navigation.h"
#include "controls.h"
#include "archive_files.h"
#include "sound.h"
#include "native_cd_toc.h"
#include "loading.h"
#include "weapons.h"
#include "native_heap.h"
#include "profiler.h"
#include "boss_behavior.h"
#include "native_card.h"
#include "actor_setup.h"
#include "actor_lifecycle.h"
#include "player_ship.h"
#include "round_menus.h"
#include "scene_setup.h"
#include "terrain_render.h"
#include "psx_gpu.h"

static uint32 draw_lives_count(uint32 value, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80013DA4, "SLES_008.65");
    if ((sint32)value >= 10)
    {
        const uint32 scale = HUD_SCALE;
        x -= scale * 2;
        append_textured_rectangle(388, 0, 0, 5, 6, x, y, scale * 5, scale * 6, 0);
        value -= 10;
        x += scale * 5;
    }
    sint32 digit = (sint32)value % 10;
    uint32 v = 0;
    if (digit >= 6)
    {
        digit -= 6;
        v = 6;
    }
    const uint32 scale = HUD_SCALE;
    return append_textured_rectangle(388, (uint32)digit * 5, v, 5, 6, x, y, scale * 5, scale * 6, 0);
}

static sint32 draw_player_health(sint32 player_index, sint32 origin_x, sint32 origin_y, sint32 multiplayer)
{
    FUNCTION_MARKER(0x8001578C, "SLES_008.65");
    const uint32 scale = HUD_SCALE;
    uint32 offset_x = scale * 2;
    uint32 offset_y = scale * (multiplayer != 0 ? 20 : 3);
    PLAYER_STATE *stats = &scene_entry(player_roster.objects[player_index])->parts.player;
    uint32 divisor = actor_base_health(255) & 0xFFFF;
    native_pump();
    uint32 numerator = stats->display_health * 59;
    uint32 state = scene_entry(player_roster.objects[player_index])->parts.state;
    if (divisor == 0)
        xport_mips_break(7);
    sint32 amount = (sint32)numerator / (sint32)divisor;
    uint32 result;
    uint32 red;
    uint32 green;
    uint32 blue;
    if (state == 21 || state == 23)
    {
        red = 250;
        green = 250;
        blue = 250;
    }
    else if (amount < 19)
    {
        result = hud_blink_phase & 2;
        if (result == 0)
            goto border;
        red = 200;
        green = 0;
        blue = 50;
    }
    else if (amount < 38)
    {
        red = 200;
        green = 200;
        blue = 0;
    }
    else
    {
        red = 0;
        green = 200;
        blue = 50;
    }
    result = append_solid_quad(origin_x + offset_x, origin_y + offset_y, amount * scale, 10 * scale, red, green, blue, 0);
border:
    if (multiplayer == 0)
    {
        return (sint32)append_textured_rectangle(413, 0, 0, 63, 15, origin_x, 236 - scale * 16, scale * 63, scale * 15, 0);
    }
    return (sint32)result;
}

static uint32 append_three_digit_indicator(uint32 value, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80013C00, "SLES_008.65");
    uint32 colored = (sint32)value < 6;
    uint32 count = 0;
    do
    {
        uint32 quotient = (sint32)value / 10;
        uint32 digit = value - quotient * 10;
        uint32 row = 0;
        if ((sint32)digit >= 6)
        {
            digit -= 6;
            row = 6;
        }
        uint32 u = digit * 5;
        const uint32 scale = HUD_SCALE;
        uint32 geometry_width = scale * 5;
        uint32 geometry_height = scale * 6;
        if (colored != 0)
            append_colored_texture_scaled(388, u, row, 5, 6, x, y, geometry_width, geometry_height, 0, 224, 64, 64);
        else
            append_textured_rectangle(388, u, row, 5, 6, x, y, geometry_width, geometry_height, 0);
        ++count;
        x -= scale * 5;
        value = quotient;
    } while (count < 3);
    return count < 3;
}

static uint32 draw_arena_player_hud(uint32 player, uint32 position)
{
    FUNCTION_MARKER(0x80015374, "SLES_008.65");
    const uint32 scale = HUD_SCALE;
    sint32 numerator = 384 - scale * 106;
    sint32 divisor = (sint8)game_session.selected_count - 1;
    if (!divisor)
        return native_missing_value(0x80015374, "BREAK 7 division by zero");
    if (divisor == -1 && numerator == INT32_MIN)
        return native_missing_value(0x80015374, "BREAK 6 division overflow");
    uint32 index = (sint32)(sint16)player;
    uint32 x = (uint32)(sint32)(sint16)position * (uint32)(numerator / divisor) + scale * 21;
    uint32 y = 236 - scale * 30;
    uint32 object = player_roster.objects[index];
    if (!object)
        return 0;
    PLAYER_INVENTORY *inventory = &scene_entry(object)->parts.inventory;
    PLAYER_STATE *stats = &scene_entry(object)->parts.player;
    uint32 short_x = (sint32)(sint16)x;
    uint32 short_y = ((sint16)y);
    draw_player_health((sint32)index, (sint32)short_x, short_y, 1);
    static const uint32 panels[5] = {6000, 6001, 6002, 6004, 6003};
    append_textured_rectangle(panels[index], 0, 0, 63, 31, short_x, short_y, scale * 63, scale * 31, 0);
    ACTOR_WEAPON *attributes = actor_weapon(player_roster.objects[index]);
    uint32 weapon = (sint32)(sint8)attributes->type;
    if ((sint8)inventory->owned[weapon])
    {
        uint32 disabled = (sint32)((uint32)(sint32)((sint16)inventory->ammo[((uint32)(sint32)weapons[weapon].ammo)]) - (uint32)(sint32)weapons[weapon].levels[((uint32)(sint32)(sint8)inventory->level[weapon])].cost) < 0;
        uint32 color = disabled ? 0 : 128;
        if ((sint8)inventory->flash[weapon] > 0)
            inventory->flash[weapon] = (uint8)0;
        append_colored_texture_scaled(weapon_selector[weapon].icon, 0, 0, 15, 15, short_x + weapon_selector[weapon].arena_x * scale, short_y + weapon_selector[weapon].arena_y * scale, scale * 15, scale * 15, disabled, color, color, color);
    }
    append_three_digit_indicator((uint32)(sint32)(sint16)inventory->ammo[((uint32)(sint32)weapons[weapon].ammo)], short_x + scale * 54, short_y + scale * 7);
    if ((sint8)inventory->level[((uint32)(sint32)(sint8)inventory->selection)] >= 0)
    {
        uint32 row = 0;
        do
        {
            append_solid_quad(short_x + (weapon_level_dots[row][0] + 3) * scale, short_y + (weapon_level_dots[row][1] - 37) * scale, scale * 2, scale * 2, 255, 255, 32, 0);
            sint32 last = (sint8)inventory->level[((uint32)(sint32)(sint8)inventory->selection)];
            ++row;
            if (last < (sint32)row)
                break;
        } while (1);
    }
    return draw_lives_count(stats->lives_or_wins, short_x + scale * 29, short_y + scale * 10);
}

static uint32 hud_round_product(uint32 coefficient, uint32 factor, uint32 scale)
{
    uint32 product = coefficient * factor * scale;
    if ((sint32)product < 0)
        product += 0x7FFF;
    return (uint32)((sint32)product >> 15);
}

static uint32 append_player_hud(uint32 player_index)
{
    FUNCTION_MARKER(0x80014BF8, "SLES_008.65");
    uint32 player = player_roster.objects[(sint16)player_index];
    if (player == 0)
        return 0;
    PLAYER_INVENTORY *inventory = &scene_entry(player)->parts.inventory;
    const uint32 scale = HUD_SCALE;
    append_textured_rectangle(410, 0, 0, 63, 31, 12, 20, scale * 63, scale * 31, 0);
    append_textured_rectangle(411, 0, 0, 63, 31, 12, 20 + scale * 31, scale * 63, scale * 31, 0);
    player = player_roster.objects[(sint16)player_index];
    ACTOR_WEAPON *selection = actor_weapon(player);
    uint32 selected = (uint32)(sint8)selection->type;
    uint32 i = 0;
    do
    {
        if ((sint8)inventory->owned[i] != 0)
        {
            uint32 flags = 0;
            uint32 color = 128;
            if ((sint32)(((uint32)(sint16)inventory->ammo[weapons[i].ammo]) - ((uint32)weapons[i].levels[((uint32)(sint8)inventory->level[i])].cost)) < 0)
            {
                flags = 1;
                color = 0;
            }
            sint32 flash = (sint8)inventory->flash[i];
            if (flash > 0)
            {
                color += flash;
                inventory->flash[i] = (uint8)(flash - 10u);
            }
            append_colored_texture_scaled(weapon_selector[i].icon, 0, 0, 15, 15, 12 + (weapons[i].icon_x - 17) * scale, 20 + (weapons[i].icon_y - 16) * scale, scale * 15, scale * 15, flags, color, color, color);
            native_pump();
        }
        ++i;
    } while (i < 8);
    append_three_digit_indicator(((uint32)(sint16)inventory->ammo[weapons[selected].ammo]), 12 + scale * 33, 20 + scale * 27);
    native_pump();
    uint32 angle = (uint32)(sint16)inventory->angle;
    uint32 wide = (angle + 0x2200 & 0x3C00) == 0;
    uint32 primary_offset = ((((wide != 0 ? 0x2000 - angle : 0xFFFFFFF0 - angle) & 0xFFFF) + 8) >> 4) * 2;
    uint32 coefficient_x = angle_sine_q14[ANGLE_QUARTER_SAMPLES + primary_offset / 2];
    uint32 secondary_offset = (((angle - 0x3C00 & 0xFFFF) + 8) >> 4) * 2;
    uint32 secondary_x = (uint16)angle_sine_q14[ANGLE_QUARTER_SAMPLES + secondary_offset / 2];
    uint32 secondary_y = (uint16)angle_sine_q14[secondary_offset / 2];
    uint32 primary_x = hud_round_product(coefficient_x, wide != 0 ? 29 : 25, scale);
    uint32 coefficient_y = angle_sine_q14[primary_offset / 2];
    uint32 primary_y = hud_round_product(coefficient_y, wide != 0 ? 29 : 25, scale);
    uint32 factor = wide != 0 ? 48 : 39;
    uint32 extension_x = hud_round_product((uint32)(sint16)secondary_x, factor, scale);
    uint32 extension_y = hud_round_product((uint32)(sint16)secondary_y, factor, scale);
    uint32 x = 12 + scale * 31 - primary_x - primary_y + extension_x;
    uint32 y = 20 + scale * 30 + primary_y - primary_x + extension_y;
    uint32 dx = (sint32)(primary_x << 16) >> 15;
    uint32 dy = (sint32)(primary_y << 16) >> 15;
    XY corners[4];
    corners[0].x = (sint16)x;
    corners[0].y = (sint16)y;
    corners[1].x = (sint16)(x + dx);
    corners[1].y = (sint16)(y - dy);
    corners[2].x = (sint16)(x + dy);
    corners[2].y = (sint16)(y + dx);
    corners[3].x = (sint16)(x + dx + dy);
    corners[3].y = (sint16)(y - dy + dx);
    wide = (((uint32)(sint16)inventory->angle) + 0x2200 & 0x3C00) == 0;
    uint32 descriptor = wide != 0 ? 414 : 415;
    uint32 size = wide != 0 ? 28 : 24;
    append_textured_vertices(descriptor, 0, 0, size, size, corners, 0);
    uint32 target;
    uint32 difference = ((uint32)(sint16)inventory->angle) - ((uint32)(sint16)inventory->target);
    if (difference != 0 || (sint16)inventory->speed != 0)
    {
        if ((sint32)difference > 32767)
            difference += 0xFFFF0000;
        else if (difference + 0x8000 > 0x8000 && (sint32)difference < -32767)
            difference += 0x10000;
        uint32 half = (sint32)(difference + (difference >> 31)) >> 1;
        uint32 acceleration = (uint32)(sint16)inventory->speed;
        if ((sint32)difference >= 0)
            acceleration = (sint32)acceleration < (sint32)half ? acceleration + 1024 : half + 32;
        else
            acceleration = (sint32)half < (sint32)acceleration ? acceleration - 1024 : half - 32;
        inventory->speed = (uint16)acceleration;
        inventory->angle = (uint16)(inventory->angle - inventory->speed);
        if ((sint32)((sint32)difference < 0 ? 0 - difference : difference) < 128)
        {
            target = inventory->target;
            inventory->speed = (uint16)0;
            inventory->angle = (uint16)target;
        }
    }
    sint32 count = (sint8)inventory->level[((uint32)(sint8)inventory->selection)];
    if (count < 0)
        return count;
    i = 0;
    do
    {
        append_solid_quad(12 + (weapon_level_dots[i][0] - 17) * scale, 20 + (weapon_level_dots[i][1] - 16) * scale, scale * 2, scale * 2, 255, 255, 32, 0);
        count = (sint8)inventory->level[((uint32)(sint8)inventory->selection)];
        ++i;
    } while ((sint32)i <= count);
    return 1;
}

void draw_game_hud(uint32 time_ms)
{
    FUNCTION_MARKER(0x80013fa4, "SLES_008.65");
    char text[80];
    sint16 leader_count;
    sint16 best_health;
    sint32 candidate_health;
    uint32 roster_index;
    sint32 hud_object;
    sint16 leader_index;
    PLAYER_STATE *stats;
    sint32 eliminated_count;
    sint32 collision_text_length;
    static uint32 prev_hud_ms;
    sint32 frame_ms;
    sint32 fps_text_length;
    sint32 grid_cell_size;
    sint16 grid_column;
    sint32 grid_row;
    sint32 position_text_length;
    sint32 grid_text_length;
    sint16 hud_slot;
    sint32 arena_player;
    sint32 hud_player_state;
    sint32 timer_seconds;
    sint32 candidate_index;
    sint32 candidate_object;
    sint32 candidate_state;
    sint32 next_candidate;
    uint32 more_players;
    sint32 player_index;
    sint32 packed_index;
    sint32 next_player;
    sint32 player_state;
    leader_count = 0;
    best_health = 0;

    hud_object = player_roster.objects[level_hud.player];
    hud_blink_phase = hud_blink_phase + 1 & 3;
    leader_index = (sint32)(0u - 1);
    if (hud_object)
    {
        stats = &scene_entry(hud_object)->parts.player;
        if (game_session.player_count == 1 && (sint32)player_roster.objects[0])
        {
            uint8 *health = gpu_packets.cursor;
            draw_player_health(0, 12, 220, 0);
            snprintf(text, sizeof(text), "%-2d/%-2d", (sint16)stats->treasure, (sint16)level_hud.treasure_count);
            native_pump();
            append_text_glyphs(text, (sint32)((uint32)((sint32)(18 * (uint32)HUD_SCALE)) + 12), 236 - 31 * HUD_SCALE);
            append_textured_rectangle(397, 0, 0, 15, 15, 12, 236 - 35 * HUD_SCALE, 15 * HUD_SCALE, 15 * HUD_SCALE, 0);
            native_pump();
            snprintf(text, sizeof(text), "x%d", stats->lives_or_wins);
            native_pump();
            append_text_glyphs(text, ((sint32)(16 * (uint32)HUD_SCALE) | 0xC), 236 - 49 * HUD_SCALE);
            append_textured_rectangle(398, 0, 0, 15, 15, 12, 236 - 53 * HUD_SCALE, 16 * HUD_SCALE, 16 * HUD_SCALE, 0);
            native_pump();
            hd_anchor(health, -1);
        }
        const uint32 center_y = 20 + 18 * HUD_SCALE;

        const uint32 center_x = 369 - 21 * HUD_SCALE;
        if (game_session.player_count == 1)
        {
            uint8 *compass = gpu_packets.cursor;
            ROTATION_ANGLES camera_angles = view_angles();
            uint32 sample = ((uint16)(0u - camera_angles.yaw) + 8u) >> 4;
            sint32 side = 31 * (sint32)HUD_SCALE;
            sint32 dx = side * angle_sine_q14[ANGLE_QUARTER_SAMPLES + sample] / 16384;
            sint32 dy = side * angle_sine_q14[sample] / 16384;
            sint32 x = (sint32)center_x - dx / 2 - dy / 2;
            sint32 y = (sint32)center_y + dy / 2 - dx / 2;
            XY corners[4];
            corners[0].x = (sint16)x;
            corners[0].y = (sint16)y;
            corners[1].x = (sint16)(x + dx);
            corners[1].y = (sint16)(y - dy);
            corners[2].x = (sint16)(x + dy);
            corners[2].y = (sint16)(y + dx);
            corners[3].x = (sint16)(x + dx + dy);
            corners[3].y = (sint16)(y - dy + dx);
            append_textured_vertices(394, 0, 0, 31, 31, corners, 0);
            hd_anchor(compass, 1);
            native_pump();
        }

        eliminated_count = 0;
        if (game_session.player_count == 1)
        {
            if ((sint32)player_roster.objects[0] && scene_entry(player_roster.objects[0])->parts.state == 20)
                round_state.game_over = game_session.player_count;
        }
        else
        {
            roster_index = 0;
            if (game_session.player_count)
            {
                do
                {
                    if ((sint32)player_roster.objects[roster_index] && scene_entry(player_roster.objects[roster_index])->parts.state == 20)
                        ++eliminated_count;
                    roster_index += 1;
                } while ((sint32)roster_index < (uint8)game_session.player_count);
            }
            if (eliminated_count == (sint32)((uint32)((sint8)game_session.selected_count) - 1))
                round_state.game_over = 1;
        }
    }
    if ((sint32)actor_schedule.boss)
    {
        sint32 scaled = 59 * ((sint32)level_hud.health < 0 ? 0 : level_hud.health);
        sint32 maximum = level_hud.maximum_health;
        if (!maximum)
            xport_mips_break(7);
        if (maximum == -1 && scaled == INT32_MIN)
            xport_mips_break(6);
        uint32 width = scaled / maximum * HUD_SCALE;
        append_solid_quad(361 - 61 * HUD_SCALE, 236 - 12 * HUD_SCALE, width, 10 * HUD_SCALE, 250, 250, 250, 0);
        native_pump();
        append_textured_rectangle(401, 0, 0, 63, 16, 361 - 64 * HUD_SCALE, 236 - 16 * HUD_SCALE, 63 * HUD_SCALE, 16 * HUD_SCALE, 0);
        native_pump();
    }
    if ((show_debug_info & 1) != 0)
    {
        HEAP_STATISTICS statistics;
        memory_query_statistics(&statistics);
        native_pump();
        snprintf(text, sizeof(text), "Mem %6d", (sint32)statistics.available);
        native_pump();
        append_text_glyphs(text, 12, 5);
        snprintf(text, sizeof(text), "ObjCol %3d/%3d", (sint32)(LEVEL_COLLISION_SLOTS - collision_slots.available), LEVEL_COLLISION_SLOTS);
        native_pump();
        collision_text_length = (sint32)strlen(text);
        native_pump();
        append_text_glyphs(text, (sint32)((uint32)369 - (uint32)((sint32)((uint32)10 * (uint32)collision_text_length))), 5);
        frame_ms = (uint32)((sint32)simulation_ms) - (uint32)((sint32)prev_hud_ms);
        if (((sint32)((uint32)((sint32)simulation_ms) - (uint32)((sint32)prev_hud_ms))) <= 0)
            frame_ms = 1;
        snprintf(text, sizeof(text), "FPS %2d ", 1000 / frame_ms);
        native_pump();
        fps_text_length = (sint32)strlen(text);
        native_pump();
        append_text_glyphs(text, (sint32)((uint32)369 - (uint32)((sint32)((uint32)10 * (uint32)fps_text_length))), 238);
        if ((sint32)player_roster.primary)
        {
            SCENE_POSITION player_position = node_world_position(scene_entry(player_roster.primary)->node, simulation_ms);
            grid_cell_size = map_metadata.cell_size;
            if (!map_metadata.cell_size)
                xport_mips_break(7);
            if (grid_cell_size == (sint32)(0u - 1) && (sint32)((uint32)((sint32)player_position.x) + (uint32)((sint32)world_grid.origin_x)) == 0x80000000)
                xport_mips_break(6);
            grid_column = (sint32)((uint32)((sint32)player_position.x) + (uint32)((sint32)world_grid.origin_x)) / (sint32)map_metadata.cell_size;
            if (!grid_cell_size)
                xport_mips_break(7);
            if (grid_cell_size == (sint32)(0u - 1) && (sint32)((uint32)((sint32)world_grid.origin_z) - (uint32)((sint32)player_position.z)) == 0x80000000)
                xport_mips_break(6);
            grid_row = ((sint32)((uint32)((sint32)world_grid.origin_z) - (uint32)((sint32)player_position.z))) / grid_cell_size;
            snprintf(text, sizeof(text), "Pos %+6d, %+6d", (sint32)player_position.x, (sint32)player_position.z);
            native_pump();
            position_text_length = (sint32)strlen(text);
            native_pump();
            append_text_glyphs(text, (sint32)((uint32)192 - (uint32)((sint32)((uint32)5 * (uint32)position_text_length))), 16);
            snprintf(text, sizeof(text), "Cell %3d, %3d", grid_column, (sint16)grid_row);
            native_pump();
            grid_text_length = (sint32)strlen(text);
            native_pump();
            append_text_glyphs(text, (sint32)((uint32)192 - (uint32)((sint32)((uint32)5 * (uint32)grid_text_length))), 226);
        }
        prev_hud_ms = (sint32)simulation_ms;
    }
    hud_slot = 0;
    if (game_session.player_count < 2)
    {
        uint8 *inventory = gpu_packets.cursor;
        append_player_hud(0);
        hd_anchor(inventory, -1);
        native_pump();
    }
    else
    {
        arena_player = 0;
        if (game_session.player_count)
        {
            do
            {
                if ((sint32)player_roster.objects[arena_player])
                {
                    uint8 *panel = gpu_packets.cursor;
                    draw_arena_player_hud((sint16)arena_player, hud_slot++);
                    if (game_session.selected_count > 1)
                        hd_anchor(panel, 2.0f * (hud_slot - 1) / (game_session.selected_count - 1) - 1);
                    native_pump();
                }
                ++arena_player;
            } while (arena_player < game_session.player_count);
        }
        if (((sint8)arena_options.timer) > 0 && round_state.phase == ROUND_PLAYING)
        {
            if (((sint32)countdown_centiseconds) >= ((sint32)((uint32)100 * (uint32)((sint32)((uint32)((sint32)(30 * (uint32)((sint8)arena_options.timer))) + (uint32)30)))))
            {
                timer_seconds = (uint32)((sint32)(30 * (uint32)((sint8)arena_options.timer))) + (uint32)30;
            }
            else
            {
                hud_player_state = scene_entry(player_roster.objects[level_hud.player])->parts.state;
                timer_seconds = ((sint32)countdown_centiseconds) / 100;
                if (hud_player_state != 3 && hud_player_state != 22 && !timer_seconds)
                {
                    candidate_index = 0;
                    if (game_session.player_count)
                    {
                        while (1)
                        {
                            candidate_object = player_roster.objects[candidate_index];
                            if (!candidate_object)
                                goto LABEL_65;
                            candidate_state = scene_entry(candidate_object)->parts.state;
                            if (candidate_state == 3 || candidate_state == 22)
                                goto LABEL_65;
                            candidate_health = (sint16)require_actor_slot(candidate_object)->health;
                            if (best_health < candidate_health)
                                break;
                            next_candidate = (uint32)candidate_index + (uint32)1;
                            if (candidate_health == best_health)
                            {
                                ++leader_count;
                                goto LABEL_65;
                            }
                        LABEL_66:
                            candidate_index = next_candidate;

                            if (!(((sint16)next_candidate) < ((uint8)game_session.player_count)))
                                goto LABEL_67;
                        }

                        best_health = require_actor_slot(candidate_object)->health;
                        leader_count = 1;
                        leader_index = candidate_index;
                    LABEL_65:
                        next_candidate = (uint32)candidate_index + (uint32)1;

                        goto LABEL_66;
                    }
                LABEL_67:
                    player_index = 0;

                    if (game_session.player_count)
                    {
                        packed_index = 0;
                        do
                        {
                            sint32 player_object = player_roster.objects[player_index];
                            if ((sint32)player_roster.objects[player_index])
                            {
                                if (packed_index >> 16 == leader_index)
                                {
                                    next_player = (uint32)player_index + (uint32)1;
                                    if (leader_count == 1)
                                        goto LABEL_76;
                                }
                                player_state = scene_entry(player_object)->parts.state;
                                next_player = (uint32)player_index + (uint32)1;
                                if (player_state == 3)
                                    goto LABEL_76;
                                next_player = (uint32)player_index + (uint32)1;
                                if (player_state == 22)
                                    goto LABEL_76;
                                scene_entry(player_object)->parts.player.power = 0;
                                begin_player_sinking((sint32)player_roster.objects[player_index], time_ms);
                                native_pump();
                            }
                            next_player = (uint32)player_index + (uint32)1;
                        LABEL_76:
                            player_index = next_player;

                            more_players = ((sint16)next_player) < ((uint8)game_session.player_count);
                            packed_index = (uint32)next_player << (uint32)16;
                        } while (more_players);
                    }
                    round_state.phase = ROUND_TIME_UP;
                }
            }
            draw_round_countdown(timer_seconds);
            native_pump();
        }
        if (time_ms - round_state.round_start - 2001 < 2999 || arena_options.overlays)
        {
            static const uint8 colors[5][3] = {
                {94,  91, 75},
                {105, 47, 42},
                {31,  48, 84},
                {53,  44, 53},
                {123, 89, 14},
            };
            uint32 descriptor = 6012;
            for (uint32 player = 0; player < game_session.player_count; ++player)
            {
                uint32 object = player_roster.objects[player];
                if (!object)
                    continue;
                XY marker = project_world_point(scene_node(scene_entry(object)->node)->world);
                append_colored_texture_quad(descriptor, 0, 0, 15, 15, marker.x - 8, marker.y - 16, 0, colors[player][0], colors[player][1], colors[player][2]);
                native_pump();
                descriptor += 4;
            }
        }
    }
}

uint32 update_display_health_and_phase(void)
{
    FUNCTION_MARKER(0x800159C8, "SLES_008.65");
    uint32 index = 0;
    while (index < game_session.player_count)
    {
        uint32 player = player_roster.objects[index];
        if (player != 0)
        {
            ACTOR_SLOT *selector = require_actor_slot(player);
            PLAYER_STATE *stats = &scene_entry(player)->parts.player;
            uint32 target = selector->health;
            sint32 difference = stats->display_health - (sint32)target;
            if (difference > -512 && difference < 512)
            {
                stats->display_health = (uint16)target;
                player = player_roster.objects[index];
                if (scene_entry(player)->parts.state == 21)
                    scene_entry(player)->parts.state = 2;
            }
            if ((uint32)stats->display_health < target)
                stats->display_health = (uint16)(stats->display_health + 512);
            else if (target < (uint32)stats->display_health)
                stats->display_health = (uint16)(stats->display_health - 512);
        }
        ++index;
    }
    uint32 total = level_effects.phase + level_effects.phase_step;
    uint32 result = ((uint32)(((sint32)((uint64)((sint64)(sint32)total * 0x45E7B273) >> 32)) >> 12) - (uint32)((sint32)total >> 31)) * 125u;
    level_effects.phase = total - result * 120;
    return result;
}

uint32 draw_battle_panel(uint32 kind, const char *text, uint32 submenu, uint32 selection, uint32 height)
{
    FUNCTION_MARKER(0x80018190, "SLES_008.65");
    uint32 center = (sint32)(256 - height) / 2;
    append_draw_mode(0);
    append_solid_quad(0, 0, 384, 256, 80, 60, 44, 1);
    append_draw_mode(2);
    append_solid_quad(0, 0, 384, 256, 12, 20, 36, 1);
    draw_panel_frame(87, center, 210, height);
    native_pump();
    if (kind == 1)
    {
        draw_centered_panel_text("* Battle Complete *", center + 26, 1);
        if (!submenu)
        {
            draw_centered_panel_text("Replay", center + 61, selection == 0);
            draw_centered_panel_text("New Arena", center + 72, selection == 1);
            draw_centered_panel_text("Quit", center + 83, selection == 2);
        }
        else if (submenu == 2)
        {
            draw_centered_panel_text("Quit?", center + 61, 1);
            draw_centered_panel_text("Yes     ", center + 83, selection == 13);
            draw_centered_panel_text("      No", center + 83, selection == 14);
        }
    }
    else if (kind == 5)
    {
        draw_centered_panel_text("* Select New Arena *", center + 26, 1);
        char name[16];
        for (uint32 index = 0; index < 10; ++index)
        {
            snprintf(name, sizeof(name), "Arena %d", (sint32)index + 1);
            native_pump();
            draw_centered_panel_text(name, center + 52 + index * 10, (uint32)((sint8)arena_options.arena == (sint32)index ? 2 : index == selection - 3));
        }
    }
    if (kind == 7 && text)
        draw_centered_panel_text(text, 124, 1);
    return 0;
}

uint32 draw_frame_rate(void)
{
    FUNCTION_MARKER(0x800231E4, "SLES_008.65");
    if (show_fps)
    {
        sint32 elapsed = simulation_ms - fps_previous_ms;
        char text[24];
        if (elapsed <= 0)
            elapsed = 1;
        snprintf(text, sizeof(text), "fps:%d", 1000 / elapsed);
        native_pump();
        append_text_glyphs(text, 282, 13);
    }
    fps_previous_ms = simulation_ms;
    return fps_previous_ms;
}

uint32 append_sprite(uint32 descriptor, uint32 u, uint32 v, uint32 width, uint32 height, uint32 x, uint32 y, uint32 blend)
{
    FUNCTION_MARKER(0x80021460, "SLES_008.65");
    RESOURCE_SLOT *palette_slot = texture_resource_slot(resource_slot(descriptor)->tag >> 17);
    native_pump();
    RESOURCE_SLOT *image_slot = texture_resource_slot(resource_slot(descriptor)->tag >> 2 & 0x7FFF);
    native_pump();
    uint32 palette = palette_slot->tag;
    uint32 image = image_slot->tag;
    append_texture_page((uint16)(image >> 16));
    if (gpu_packets.limit - gpu_packets.cursor < (sint32)sizeof(SPRT))
        return 1;
    SPRT *sprite = (SPRT *)gpu_packets.cursor;
    uint32 old_tag = *gpu_packets.tail;
    gpu_packets.cursor += sizeof(*sprite);
    *gpu_packets.tail = old_tag & 0xFF000000 | gpu_packet_link((uintptr)sprite);
    gpu_packets.tail = &sprite->tag;
    setSprt(sprite);
    native_pump();
    if (blend == 1)
    {
        setSemiTrans(sprite, 1);
        native_pump();
    }
    setUV0(sprite, ((image >> 4) & 0xF0) + u, ((image >> 8) & 0xF0) + v);
    setXY0(sprite, x, y);
    setWH(sprite, width, height);
    setRGB0(sprite, 128, 128, 128);
    sprite->p[0].attr = (uint16)(palette >> 2);
    uint32 tag = *gpu_packets.tail & 0xFF000000 | old_tag & 0xFFFFFF;
    *gpu_packets.tail = tag;
    return tag;
}

uint32 append_tinted_sprite(uint32 descriptor, uint32 u, uint32 v, uint32 width, uint32 height, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 blend)
{
    FUNCTION_MARKER(0x800215fc, "SLES_008.65");
    RESOURCE_SLOT *palette_slot = texture_resource_slot(resource_slot(descriptor)->tag >> 17);
    native_pump();
    RESOURCE_SLOT *image_slot = texture_resource_slot(resource_slot(descriptor)->tag >> 2 & 0x7FFF);
    native_pump();
    uint32 palette = palette_slot->tag;
    uint32 image = image_slot->tag;
    append_texture_page((uint16)(image >> 16));
    if (gpu_packets.limit - gpu_packets.cursor < (sint32)sizeof(SPRT))
        return 1;
    SPRT *sprite = (SPRT *)gpu_packets.cursor;
    uint32 old_tag = *gpu_packets.tail;
    gpu_packets.cursor += sizeof(*sprite);
    *gpu_packets.tail = old_tag & 0xFF000000 | gpu_packet_link((uintptr)sprite);
    gpu_packets.tail = &sprite->tag;
    setSprt(sprite);
    native_pump();
    if (blend == 1)
    {
        setSemiTrans(sprite, 1);
        native_pump();
    }
    setUV0(sprite, ((image >> 4) & 0xF0) + u, ((image >> 8) & 0xF0) + v);
    setXY0(sprite, x, y);
    setWH(sprite, width, height);
    setRGB0(sprite, red, green, blue);
    sprite->p[0].attr = (uint16)(palette >> 2);
    uint32 tag = *gpu_packets.tail & 0xFF000000 | old_tag & 0xFFFFFF;
    *gpu_packets.tail = tag;
    return tag;
}
