#include "results.h"
#include "actor_slots.h"
#include "native_cd_toc.h"
#include "session.h"
#include "sound.h"
#include "fixed_angles.h"
#include "psx.h"
#include "actors.h"
#include "heap_blocks.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "controls.h"
#include "actor_lifecycle.h"

ROUND_STATE round_state;

enum
{
    RESULT_GLYPH_LIMIT = 34
};

typedef struct
{
    uint32 sheet;
    uint16 u, v, width, height;
    uint16 x, y, anchor_x, anchor_y;
    uint32 start;
    uint16 angle, horizontal_angle;
    uint16 state, direction;
    uint8 red, green, blue;
} RESULT_GLYPH;

typedef struct
{
    uint16 player, wins, rank;
} STANDING;

static RESULT_GLYPH glyphs[RESULT_GLYPH_LIMIT];
static uint32 glyph_count;
static STANDING standings[CONTROL_PLAYERS];
static uint32 series_winner, round_winner, winner_slot;
static uint32 display_start, display_duration;

static void result_glyph(uint32 kind, uint32 x, uint32 y, uint32 time, uint32 direction)
{
    FUNCTION_MARKER(0x8001C148, "SLES_008.65");
    if (glyph_count >= RESULT_GLYPH_LIMIT)
        return;
    RESULT_GLYPH *glyph = &glyphs[glyph_count++];
    if (kind < 22)
    {
        glyph->sheet = kind / 4;
        glyph->u = (kind & 1) << 5;
        glyph->v = (kind & 2) << 4;
        glyph->height = 31;
    }
    else
    {
        uint32 index = kind - 22;
        glyph->sheet = 5;
        glyph->u = (index & 1) << 5;
        glyph->v = ((index & 2) << 3) + 32;
        glyph->height = 15;
    }
    glyph->width = 31;
    glyph->x = (uint16)x;
    glyph->y = (uint16)y;
    glyph->start = time;
    glyph->direction = (uint16)direction;
    glyph->red = glyph->green = glyph->blue = 128;
    glyph->angle = glyph->horizontal_angle = glyph->state = 0;
}

static void result_color(uint32 back, uint8 red, uint8 green, uint8 blue)
{
    FUNCTION_MARKER(0x8001C33C, "SLES_008.65");
    RESULT_GLYPH *glyph = &glyphs[glyph_count - back];
    glyph->red = red;
    glyph->green = green;
    glyph->blue = blue;
}

static uint32 rank_players(void)
{
    FUNCTION_MARKER(0x8001CBBC, "SLES_008.65");
    uint32 count = 0;
    for (uint32 i = 0; i < game_session.player_count; ++i)
    {
        uint32 object = player_roster.objects[i];
        if (object)
        {
            standings[count].player = (uint16)count;
            standings[count].wins = scene_entry(object)->parts.player.lives_or_wins;
            ++count;
        }
    }
    for (uint32 remaining = count; remaining > 1; --remaining)
    {
        for (uint32 i = 1; i < remaining; ++i)
        {
            if (standings[i - 1].wins < standings[i].wins)
            {
                STANDING previous = standings[i - 1];
                standings[i - 1] = standings[i];
                standings[i] = previous;
            }
        }
    }
    standings[0].rank = 0;
    for (uint32 i = 1; i < count; ++i)
    {
        standings[i].rank = standings[i - 1].rank + (standings[i].wins != standings[i - 1].wins);
    }
    return count;
}

static void animate_results(uint32 time)
{
    FUNCTION_MARKER(0x8001C3B0, "SLES_008.65");
    for (uint32 index = 0; index < glyph_count; ++index)
    {
        RESULT_GLYPH *glyph = &glyphs[index];
        if ((sint32)glyph->start < (sint32)time)
        {
            sint32 state = (sint16)glyph->state;
            sint32 direction = (sint16)glyph->direction;
            if (state == 0)
            {
                if (direction >= 0 && direction <= 3)
                {
                    sint32 delta = 0x4000 - angle_sine_q14[(uint32)(((glyph->angle + 8) >> 4) * 2) / 2];
                    const uint32 scale = HUD_SCALE;
                    if (direction == 0)
                        glyph->y = (uint16)(glyph->y + delta / 448 * scale);
                    else if (direction == 1)
                        glyph->y = (uint16)(glyph->y - delta / 320 * scale);
                    else if (direction == 2)
                        glyph->x = (uint16)(glyph->x + delta / 256 * scale);
                    else
                        glyph->x = (uint16)(glyph->x - delta / 256 * scale);
                }
                uint32 angle = glyph->angle + 1280;
                glyph->angle = (uint16)angle;
                if ((sint16)angle >= 12288)
                {
                    uint32 y = glyph->y;
                    uint32 x = glyph->x;
                    glyph->state = (uint16)1;
                    glyph->anchor_y = (uint16)y;
                    glyph->anchor_x = (uint16)x;
                }
            }
            else if (state == 1)
            {
                if (direction >= 0 && direction <= 3)
                {
                    sint32 delta = angle_sine_q14[ANGLE_QUARTER_SAMPLES + (uint32)(((glyph->angle + 8) >> 4) * 2) / 2] - 0x4000;
                    const uint32 scale = HUD_SCALE;
                    glyph->y = (uint16)(glyph->anchor_y + delta / (direction < 2 ? 2560 : 6656) * scale);
                    delta = angle_sine_q14[ANGLE_QUARTER_SAMPLES + (uint32)(((glyph->horizontal_angle + 8) >> 4) * 2) / 2] - 0x4000;
                    glyph->x = (uint16)(glyph->anchor_x + delta / (direction < 2 ? 4096 : 9216) * scale);
                }
                uint32 second_angle = glyph->horizontal_angle + 768;
                glyph->angle = (uint16)(glyph->angle + 1792);
                glyph->horizontal_angle = (uint16)second_angle;
            }
            else if (state == 2)
            {
                if (direction >= 0 && direction <= 3)
                {
                    uint32 delta = ((sint16)glyph->angle) * HUD_SCALE;
                    uint16 *coordinate = direction < 2 ? &glyph->y : &glyph->x;
                    uint32 value = *coordinate;
                    if (direction == 0 || direction == 2)
                        value -= delta;
                    else
                        value += delta;
                    *coordinate = (uint16)value;
                }
                glyph->angle = (uint16)(glyph->angle + 2);
            }
        }
        uint32 difference = (uint32)(sint32)(sint16)glyph->anchor_y - (uint32)(sint32)(sint16)glyph->y;
        uint32 highlight = 0;
        if (difference - 4 < 5)
        {
            if (difference == 8)
                highlight = 16;
            else if (difference == 4 || difference == 7)
                highlight = 32;
            else if (difference == 5 || difference == 6)
                highlight = 64;
        }
        append_colored_texture_quad(6005 + glyph->sheet, (uint32)(sint32)(sint16)glyph->u, (uint32)(sint32)(sint16)glyph->v, (uint32)(sint32)(sint16)glyph->width, (uint32)(sint32)(sint16)glyph->height, (uint32)(sint32)(sint16)glyph->x, (uint32)(sint32)(sint16)glyph->y, 0, glyph->red + highlight, glyph->green + highlight, glyph->blue + highlight);
    }
}

static void result_row(const sint32 *kinds, const sint32 *offsets, uint32 count, uint32 scale, uint32 vertical, uint32 time, uint32 first_delay, uint32 direction)
{
    for (uint32 index = 0; index < count; ++index)
    {
        result_glyph(kinds[index], 192 + offsets[index] * scale, 128 + vertical * HUD_SCALE, time + first_delay + index * 100, direction);
    }
}

void results_update(uint32 time)
{
    FUNCTION_MARKER(0x8001B060, "SLES_008.65");
    ROUND_PHASE state = round_state.phase;
    const uint32 scale = HUD_SCALE;
    switch (state)
    {
        case ROUND_PLAYING:
        case ROUND_TIME_UP:
        {
            if (game_session.level >= 20)
            {
                music.previous_track = music.level_track;
                music.requested_track = music.level_track;
            }
            uint32 players = game_session.player_count;
            series_winner = UINT32_MAX;
            round_winner = UINT32_MAX;
            winner_slot = UINT32_MAX;
            round_state.protected_players = 1;
            display_duration = 10000;
            display_start = time;
            glyph_count = 0;
            if (players == 1)
            {
                round_state.phase = ROUND_FINISHED;
                break;
            }
            uint32 ordinal = 0;
            if (players)
            {
                uint32 index = 0;
                do
                {
                    uint32 object = player_roster.objects[index];
                    if (object)
                    {
                        ACTOR_SLOT *slot = require_actor_slot(object);
                        if (slot->health)
                        {
                            PLAYER_STATE *stats = &scene_entry(object)->parts.player;
                            uint32 score = stats->lives_or_wins + 1 & 255;
                            stats->lives_or_wins = (uint8)score;
                            if ((sint32)score >= (sint8)arena_options.wins)
                                series_winner = ordinal;
                            round_winner = ordinal;
                            winner_slot = index;
                        }
                        ++ordinal;
                    }
                    ++index;
                    players = game_session.player_count;
                } while ((sint32)index < (sint32)players);
            }
            if (round_state.phase)
            {
                static const sint32 kinds[] = {12, 4, 6, 3, 8, 14, 3, 10, 21};
                static const sint32 offsets[] = {-140, -110, -89, -56, 0, 26, 56, 84, 112};
                result_row(kinds, offsets, 9, scale, (uint32)-256, time, 200, 0);
            }
            else
            {
                static const sint32 kinds[] = {10, 8, 13, 7, 2, 8, 14, 3, 10, 21};
                static const sint32 offsets[] = {-154, -126, -98, -67, -35, 14, 40, 70, 98, 126};
                result_row(kinds, offsets, 10, scale, (uint32)-256, time, 100, 0);
            }
            if (round_winner == UINT32_MAX)
            {
                static const sint32 kinds[] = {2, 10, 0, 15, 21};
                static const sint32 offsets[] = {-70, -42, -14, 14, 48};
                result_row(kinds, offsets, 5, scale, 224, time, 2000, 1);
            }
            else
            {
                result_glyph(9, 192 - 98 * scale, 128 + 224 * HUD_SCALE, time + 2000, 1);
                result_glyph(round_winner + 16, 192 - 70 * scale, 128 + 224 * HUD_SCALE, time + 2100, 1);
                static const sint32 kinds[] = {15, 4, 7, 11};
                static const sint32 offsets[] = {-10, 22, 39, 70};
                result_row(kinds, offsets, 4, scale, 224, time, 2200, 1);
            }
            if (series_winner != UINT32_MAX)
            {
                round_state.phase = ROUND_SHOW_WINNER;
                display_duration += 10000;
                music_pause_or_stop();
                music_play(10, 0);
                music_set_volume(game_options.music_volume);
            }
            else
                round_state.phase = ROUND_SHOW_RESULTS;
            break;
        }
        case ROUND_SHOW_RESULTS:
            animate_results(time);
            break;
        case ROUND_FINISHED:
            return;
        case ROUND_SHOW_WINNER:
            if ((sint32)(time - display_start) >= 6001)
            {
                sint32 count = glyph_count;
                for (sint32 index = 0; index < count; ++index)
                {
                    glyphs[index].state = 2;
                    glyphs[index].angle = 0;
                }
                round_state.phase = ROUND_CLEAR_WINNER;
            }
            animate_results(time);
            break;
        case ROUND_CLEAR_WINNER:
            if ((sint32)(time - display_start) >= 6801)
            {
                glyph_count = 0;
                round_state.phase = ROUND_SHOW_RANKS;
            }
            animate_results(time);
            break;
        case ROUND_SHOW_RANKS:
            if (series_winner != UINT32_MAX)
            {
                static const sint32 kinds[] = {10, 3, 11, 13, 5, 12, 11};
                static const sint32 offsets[] = {-98, -70, -42, -14, 16, 42, 70};
                result_row(kinds, offsets, 7, scale, (uint32)-288, time, 600, 0);
                sint32 count = rank_players();
                uint32 rank_glyph = 22;
                uint32 row = 0;
                sint32 left = count;
                for (sint32 index = 0; index < count; ++index)
                {
                    const STANDING *entry = &standings[index];
                    uint32 start = time + (uint32)left * 500 + 1200;
                    const uint32 live_scale = HUD_SCALE;
                    uint32 y = row * scale + 128;
                    result_glyph(entry->rank + 16, 192 - 56 * scale - 328 * live_scale, y - 62 * live_scale, start, 2);
                    if ((uint32)entry->rank < 5)
                        rank_glyph = entry->rank < 3 ? (uint32)(sint32)entry->rank + 22 : 25;
                    /* The ranking helper initializes the first row to rank zero */
                    result_glyph(rank_glyph, 192 - 28 * scale - 328 * live_scale, y - 62 * live_scale, start, 2);
                    result_glyph(9, 192 + 14 * scale + 328 * live_scale, y - 62 * live_scale, start, 3);
                    result_glyph(entry->player + 16, 192 + 42 * scale + 328 * live_scale, y - 62 * live_scale, start, 3);
                    if (!index)
                    {
                        for (uint32 back = 1; back <= 4; ++back)
                        {
                            result_color(back, 192, 160, 128);
                        }
                    }
                    --left;
                    row += 28;
                }
            }
            round_state.phase = ROUND_SHOW_RESULTS;
            break;
        default:
            break;
    }
    if ((sint32)display_duration < (sint32)(time - display_start))
    {
        uint32 winner = series_winner;
        round_state.phase = ROUND_FINISHED;
        round_state.fade_time_ms = time + 500;
        round_state.fade_intensity = 0;
        if (winner != UINT32_MAX)
        {
            uint32 index = winner_slot;
            round_state.game_over = 1;
            scene_entry(player_roster.objects[index])->parts.state = 20;
        }
    }
    uint32 pressed = 0;
    if (round_winner != UINT32_MAX && series_winner == UINT32_MAX)
        pressed = consume_button_edge((winner_slot << 4) + 14 & 254);
    else
    {
        uint32 players = game_session.player_count;
        if (players)
        {
            uint32 index = 0;
            do
            {
                if (player_roster.objects[index])
                    pressed |= consume_button_edge(14 + index * 16 & 255);
                ++index;
                players = game_session.player_count;
            } while ((sint32)index < (sint32)players);
        }
    }
    sint32 remainder = (sint32)(time - display_start) % 10000;
    if (remainder >= 3001 && pressed)
        display_start = display_start - 10000 + remainder;
}
