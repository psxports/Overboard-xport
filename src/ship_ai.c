#include <stdlib.h>
#include <string.h>

#include "ship_ai.h"
#include "native_heap.h"
#include "collision_slots.h"
#include "actor_slots.h"
#include "world_grid.h"
#include "scene_matrices.h"
#include "navigation.h"
#include "controls.h"
#include "session.h"
#include "game_clock.h"
#include "sound.h"
#include "fixed_angles.h"
#include "xport.h"
#include "psx.h"
#include "actors.h"
#include "heap_blocks.h"
#include "sprite_packets.h"
#include "native_runtime.h"
#include "profiler.h"
#include "game_camera.h"
#include "weapons.h"
#include "texture.h"
#include "frame.h"
#include "results.h"
#include "native_cd_toc.h"
#include "background.h"
#include "actor_lifecycle.h"
#include "actor_motion.h"
#include "contact_response.h"
#include "scene_effects.h"
#include "terrain_render.h"
#include "actor_events.h"
#include "player_ship.h"
#include "archive_files.h"
#include "actor_setup.h"

static void save_ai_mode(uint32 object, uint32 time);
static void resume_ai_mode(uint32 object, uint32 time);
static void hold_near_position(uint32 object, uint32 time);
static void hold_far_position(uint32 object, uint32 time);
static void advance_ai_deadline(uint32 object, uint32 time);
static void aim_ai_weapons(uint32 object, uint32 time);
static void choose_ai_mode(uint32 object, uint32 time);
static void approach_ai_target(uint32 object, uint32 time);
static void maneuver_near_target(uint32 object, uint32 time);
static void steer_away_from_target(uint32 object, uint32 time);

static uint32 accelerate_actor_by_mode(uint32 object, uint32 mode, uint32 time)
{
    FUNCTION_MARKER(0x80097BD4, "GAME.BIN");
    ACTOR_MODEL *state = actor_model(object);
    uint32 elapsed = time - scene_entry(object)->last_update;
    uint32 upper = state->motion->speed;
    sint32 lower = 0;
    mode &= 255;
    if (mode == 6)
        lower = 50;
    else if (mode == 7)
        upper *= 2;
    if (mode == 2 || mode == 3)
    {
        upper = mode == 2 ? (uint16)actor_heading(player_roster.objects[0])->speed : upper / 2;
        sint32 target = (sint16)upper;
        sint32 speed = actor_heading(object)->speed;
        lower = target;
        if (target == speed)
            return target;
        mode = speed < target ? 0 : 1;
    }
    if (mode == 0 || mode == 1 || mode == 4 || mode == 5 || mode == 6 || mode == 7)
    {
        uint32 delta = state->motion->acceleration * elapsed;
        ACTOR_HEADING *parameters = actor_heading(object);
        parameters->speed = mode == 0 || mode == 7 ? parameters->speed + delta : parameters->speed - delta;
        parameters = actor_heading(object);
        sint32 limit = mode == 0 || mode == 7 ? (sint16)upper : mode == 4 ? -(sint16)upper : mode == 5 ? -((sint16)upper * 2) : lower;
        if ((mode == 0 || mode == 7) ? limit < (sint32)parameters->speed : (sint32)parameters->speed < limit)
            parameters->speed = limit;
    }
    return actor_heading(object)->speed;
}

uint32 update_actor_speed_if_ready(uint32 object, uint32 mode, uint32 time)
{
    FUNCTION_MARKER(0x80098088, "GAME.BIN");
    ACTOR_HEADING *parameters = actor_heading(object);
    if (!parameters)
        return 0;
    if ((sint32)time < (sint32)parameters->resume_time)
        return 1;
    return accelerate_actor_by_mode(object, mode & 255, time);
}

typedef void (*AI_PHASE)(uint32 object, uint32 time);

static const AI_PHASE ai_phases[][3] = {
    {NULL,                   NULL,                NULL          },
    {save_ai_mode,           choose_ai_mode,      NULL          },
    {resume_ai_mode,         choose_ai_mode,      NULL          },
    {approach_ai_target,     choose_ai_mode,      aim_ai_weapons},
    {maneuver_near_target,   advance_ai_deadline, aim_ai_weapons},
    {steer_away_from_target, advance_ai_deadline, aim_ai_weapons},
    {save_ai_mode,           choose_ai_mode,      aim_ai_weapons},
    {resume_ai_mode,         choose_ai_mode,      aim_ai_weapons},
    {hold_near_position,     choose_ai_mode,      aim_ai_weapons},
    {hold_far_position,      choose_ai_mode,      aim_ai_weapons},
};

void update_actor_ai(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x80097E28, "GAME.BIN");
    ACTOR_AI *record = &scene_entry(object)->parts.ai;
    uint32 mode = record->mode;
    XASSERT(mode < 10);
    if (mode >= 10)
        native_missing(0x80097E28, 10, mode);
    if (!player_roster.primary)
        player_roster.primary = player_inputs[0].object;
    actor_measure_target(object, &player_target, time);
    const ACTOR_SLOT *actor = require_actor_slot(object);
    slot_target.y = 0;
    slot_target.x = actor->saved_x;
    slot_target.z = actor->saved_z;
    actor_measure_target(object, &slot_target, time);
    scene_entry(object)->parts.behavior_flags = (uint16)(scene_entry(object)->parts.behavior_flags & 0xFFFB);
    for (uint32 phase = 0; phase < 3; ++phase)
    {
        AI_PHASE callback = ai_phases[mode][phase];
        if (!callback)
            continue;
        callback(object, time);
        native_pump();
    }
    record->terrain_hit = 0;
}

uint32 attack_in_range(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x80091C9C, "GAME.BIN");
    uint32 type = scene_entry(object)->parts.type;
    if (type - 3 < 2)
    {
        ACTOR_PARTS *parts = &scene_entry(object)->parts;
        if ((sint16)parts->air_attack_delay > 0 || scene_entry(object)->parts.ai.player_distance >= 0x57E4)
        {
            uint32 elapsed = time - scene_entry(object)->last_update;
            parts->air_attack_delay = (uint16)(parts->air_attack_delay - elapsed);
            return elapsed;
        }
        if (type == 4)
        {
            ACTOR_PLACEMENT local = {0};
            SCENE_POSITION spawn_position = node_world_position(scene_entry(object)->node, time);
            local.position.x = spawn_position.x;
            local.position.y = spawn_position.y;
            local.position.z = spawn_position.z;
            local.position.y -= 500;
            ACTOR_PLACEMENT *row = actor_placement(object);
            local.type = row->mode + 15;
            row->mode = (uint16)(row->mode + 1 & 1);
            uint32 heading = actor_heading(object)->angle;
            local.flags = (uint8)7;
            local.heading = (uint16)heading;
            actor_spawn(&local);
            actor_activate_last(time);
            type = scene_entry(object)->parts.type;
        }
        if (type == 3)
        {
            advance_firing_point(0, actor_weapon(object), actor_model(object)->point_count[0], time);
            if (scene_entry(object)->parts.ai.player_distance < scene_entry(object)->parts.ai.near_range && (sint32)player_target.y < 100 && firing_point_ready(0, actor_weapon(object), time))
                fire_weapon(object, 0, 0, time);
        }
        uint32 result = parts->air_attack_delay + 10000;
        parts->air_attack_delay = (uint16)result;
        return result;
    }
    advance_firing_point(0, actor_weapon(object), actor_model(object)->point_count[0], time);
    uint32 result = scene_entry(object)->parts.ai.player_distance < scene_entry(object)->parts.ai.near_range;
    if (result)
    {
        result = firing_point_ready(0, actor_weapon(object), time);
        if (result)
        {
            uint32 node = fire_weapon(object, 0, 0, time);
            return suspend_collision_shape(scene_entry(node)->collision);
        }
    }
    return result;
}

uint32 estimate_target_distance(SCENE_POSITION first, SCENE_POSITION second)
{
    FUNCTION_MARKER(0x8009FF7C, "GAME.BIN");
    uint32 x = first.x - second.x;
    if ((sint32)x < 0)
        x = 0 - x;
    uint32 y = first.y - second.y;
    if ((sint32)y < 0)
        y = 0 - y;
    uint32 z = first.z - second.z;
    if ((sint32)z < 0)
        z = 0 - z;
    uint32 length = x < z ? z + (x >> 1) : x + (z >> 1);
    return length < y ? y + (length >> 1) : length + (y >> 1);
}

static void push_ai_mode(uint32 object)
{
    FUNCTION_MARKER(0x80097FD8, "GAME.BIN");
    ACTOR_AI *ai = &scene_entry(object)->parts.ai;
    uint32 depth = ai->depth;
    XASSERT(depth <= 8);
    if (depth > 8)
        native_missing(0x80097FD8, 8, depth);
    if (depth && ai->history[depth - 1] == ai->previous_mode)
        return;
    if (depth == 8)
        native_missing(0x80097FD8, 8, depth);
    ai->history[ai->depth++] = ai->previous_mode;
}

static void save_ai_mode(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800980CC, "GAME.BIN");
    push_ai_mode(object);
    update_actor_speed_if_ready(object, 1, time);
    ACTOR_AI *record = &scene_entry(object)->parts.ai;
    record->shots = 0;
}

static void pop_ai_mode(uint32 object)
{
    FUNCTION_MARKER(0x80098030, "GAME.BIN");
    ACTOR_AI *ai = &scene_entry(object)->parts.ai;
    if (!ai->depth)
        return;
    XASSERT(ai->depth <= 8);
    if (ai->depth > 8)
        native_missing(0x80098030, 8, ai->depth);
    uint32 index = --ai->depth;
    ai->mode = ai->previous_mode = ai->history[index];
    ai->history[index] = 0;
}

static void resume_ai_mode(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009811C, "GAME.BIN");
    pop_ai_mode(object);
    update_actor_speed_if_ready(object, 1, time);
}

static void hold_near_position(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x80099020, "GAME.BIN");
}

static void hold_far_position(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x80099028, "GAME.BIN");
}

static void advance_ai_deadline(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x80099324, "GAME.BIN");
    ACTOR_AI *record = &scene_entry(object)->parts.ai;
    if (record->action_delay == -1 && record->mode == 4)
        return;
    if (scene_entry(object)->parts.type == 33 && record->mode == 4)
    {
        record->deadline = time + 1000;
        if (record->far_range < slot_target.distance)
        {
            record->deadline = time - 1000;
        }
    }
    if (record->deadline >= time)
        return;
    set_ai_mode(record, record->next_mode);
    if (record->mode != 5)
        return;
    record->next_mode = 2;
    record->deadline = time + record->repeat_delay;
}

static void aim_ai_weapons(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x80099438, "GAME.BIN");
    uint32 type = scene_entry(object)->parts.type;
    if (type - 2 >= 32)
        return;
    if (type == 2 || type >= 20 && type <= 31)
    {
        update_broadside_weapons(object, time);
        return;
    }
    if (type == 3 || type == 10)
    {
        attack_in_range(object, time);
        return;
    }
}

static void choose_ai_mode(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x80099030, "GAME.BIN");
    ACTOR_AI *record = &scene_entry(object)->parts.ai;
    uint32 mode = 0;
    if (record->body_aim == 1)
    {
        if (record->in_range != -1)
            mode = player_target.distance < record->near_range ? 2 : 1;
        if (mode == 1 || mode == 2)
        {
            set_ai_mode(record, mode == 1 ? 9 : 8);
            return;
        }
        return;
    }
    if ((sint8)record->shot_limit > 0 && (sint8)record->shot_limit < (sint8)record->shots)
        mode = 2;
    else
    {
        if (record->in_range != -1)
            mode = player_target.distance < record->near_range ? 2 : 1;
    }
    if (scene_entry(object)->parts.type == 33 && record->far_range < slot_target.distance)
        mode = 3;
    if (!mode)
        return;
    if (mode == 2)
    {
        if (record->mode == 3)
        {
            set_ai_mode(record, 4);
            record->next_mode = 5;
            record->deadline = time + record->action_delay;
            return;
        }
        record->cycles = (uint8)(record->cycles + 1);
        if (record->cycles < record->cycle_limit)
        {
            set_ai_mode(record, 5);
            record->next_mode = 2;
            record->deadline = time + 260;
        }
        else
        {
            record->cycles = 0;
            set_ai_mode(record, 1);
            record->next_mode = 5;
            record->deadline = time + record->action_delay;
        }
    }
    else if (mode == 1)
    {
        if (record->mode != 3 && scene_entry(object)->parts.type == 7)
        {
            SCALE_PULSE *pulse = &scene_entry(object)->parts.pulse;
            if (!pulse->active)
            {
                pulse->deadline = time + 7000;
                pulse->active = 1;
                pulse->scale = pulse->peak = 256;
            }
        }
        set_ai_mode(record, 3);
    }
    else
    {
        set_ai_mode(record, 5);
        record->next_mode = 2;
        record->deadline = time + 260;
        return;
    }
    record->shots = 0;
}

static uint32 terrain_probe_score(SCENE_POSITION position, uint32 angle, uint32 distance)
{
    FUNCTION_MARKER(0x800998A4, "GAME.BIN");
    uint32 index = (((angle & 65535) + 8) >> 4) * 2;
    uint32 dx = (sint32)(distance * (uint32)angle_sine_q14[index / 2]) >> 14;
    uint32 dz = (sint32)(distance * (uint32)angle_sine_q14[ANGLE_QUARTER_SAMPLES + index / 2]) >> 14;
    uint32 x = position.x + dx, z = position.z + dz;
    uint32 cell_x = (uint16)((sint32)(x + world_grid.origin_x) / 2500);
    uint32 cell_z = (uint16)((sint32)(world_grid.origin_z - z) / 2500);
    sint32 heights[9];
    terrain_sample_cell(heights, x, z);
    uint32 first_index = cell_z % 3 * 3 + cell_x % 3;
    x = position.x + dx * 2;
    z = position.z + dz * 2;
    cell_x = (uint16)((sint32)(x + world_grid.origin_x) / 2500);
    cell_z = (uint16)((sint32)(world_grid.origin_z - z) / 2500);
    uint32 result = heights[first_index] > 0;
    terrain_sample_cell(heights, x, z);
    if (heights[cell_z % 3 * 3 + cell_x % 3] > 0)
        result += 2;
    return result;
}

static uint32 terrain_turn_step(uint32 object, SCENE_POSITION position, uint32 time)
{
    FUNCTION_MARKER(0x80099F60, "GAME.BIN");
    uint32 elapsed = time - scene_entry(object)->last_update;
    uint32 heading = actor_heading(object)->angle;
    uint32 step = actor_model(object)->motion->turn_rate * elapsed;
    uint32 left = terrain_probe_score(position, (sint16)(heading - 8192), 2400);
    left += terrain_probe_score(position, (sint16)(actor_heading(object)->angle - 16384), 2400);
    left += terrain_probe_score(position, (sint16)(actor_heading(object)->angle - 24576), 2400);
    uint32 right = terrain_probe_score(position, (sint16)(actor_heading(object)->angle + 8192), 2400);
    right += terrain_probe_score(position, (sint16)(actor_heading(object)->angle + 16384), 2400);
    right += terrain_probe_score(position, (sint16)(actor_heading(object)->angle + 24576), 2400);
    if ((sint32)left < (sint32)right)
        step = 0 - step;
    return (uint32)(sint32)(sint16)step;
}

static uint32 ai_hit_terrain(uint32 object)
{
    FUNCTION_MARKER(0x80099890, "GAME.BIN");
    return scene_entry(object)->parts.ai.terrain_hit;
}

static uint32 update_navigation_window(uint32 owner, uint32 slot, uint32 time)
{
    FUNCTION_MARKER(0x800A46C4, "GAME.BIN");
    if (terrain_window.cell_x == 32767 || terrain_window.cell_z == 32767)
        refresh_terrain_window(player_roster.objects[0], time);
    uint32 layer = (uint32)(sint16)slot;
    if (layer >= TERRAIN_LAYERS)
        native_missing(0x800A46C4, TERRAIN_LAYERS, layer);
    uint32 *stamp = &terrain_window.layer_time[layer];
    if ((sint32)terrain_window.sample_time < (sint32)*stamp)
    {
        for (uint32 i = 0; i < TERRAIN_LAYERS; ++i)
        {
            if (terrain_window.threshold[i] == owner)
            {
                if ((sint32)*stamp < (sint32)terrain_window.update_time[i])
                    *stamp = time;
                break;
            }
        }
    }
    else
        *stamp = time;
    uint32 result = *stamp;
    if (result == time)
    {
        set_object_time(scene_entry(player_roster.objects[0])->node, time);
        SCENE_POSITION snapshot = node_world_position(scene_entry(player_roster.objects[0])->node, time);
        uint32 absolute_x = snapshot.x - 1250 + world_grid.origin_x;
        uint32 absolute_z = world_grid.origin_z - (snapshot.z + 1250);
        game_profiler.flags |= 32;
        terrain_window.offset_x[0] = (sint8)((sint32)absolute_x / 2500 - 3 * terrain_window.cell_x + 2);
        terrain_window.offset_z[0] = (sint8)((sint32)absolute_z / 2500 - 3 * terrain_window.cell_z + 2);
        navigation_build(owner, 0);
        result = game_profiler.flags & 0xFFFFFFDF;
        game_profiler.flags = result;
    }
    return result;
}

static uint32 update_terrain_avoidance_speed(uint32 object, uint32 path, uint32 time)
{
    FUNCTION_MARKER(0x80099DE4, "GAME.BIN");
    update_node_position(scene_node(scene_entry(object)->node), time);
    if (ai_hit_terrain(object))
    {
        return update_actor_speed_if_ready(object, 6, time);
    }
    /* Both original callers carry time in S2 on the undefined direction path */
    uint32 angle = (sint32)navigation_direction == 0 ? (uint32)-16384 : (sint32)navigation_direction == 1 ? 0 : (sint32)navigation_direction == 2 ? 16384 : (sint32)navigation_direction == 3 ? (uint32)-32768 : time;
    ACTOR_TARGET step = {.angle = (uint16)(angle - actor_heading(object)->angle), .distance = 2500};
    uint32 kind = actor_target_speed_mode(object, &step, UINT32_MAX);
    return update_actor_speed_if_ready(object, (uint32)(kind == 1 ? ((sint32)path >= 6 ? 0 : (sint32)path < 2 ? 6 : 3) : kind == 3 ? 3 : kind == 4 ? 1 : 6), time);
}

static void approach_ai_target(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x80098160, "GAME.BIN");
    uint32 type = scene_entry(object)->parts.type;
    sint32 navigation = type == 2 || type == 6 || type == 7 || type == 8 || type >= 20 && type <= 31 || type == 33;
    if (type == 33)
    {
        ACTOR_PARTS *parts = &scene_entry(object)->parts;
        if (parts->approach_start && (sint32)parts->approach_end >= (sint32)time)
        {
            actor_turn_to_target(object, &player_target, 0, time);
            update_actor_speed_if_ready(object, 0, time);
        }
        else
        {
            if ((sint32)parts->approach_start < (sint32)time)
            {
                if (parts->approach_start)
                {
                    parts->approach_end = time + 1000;
                    parts->approach_start = 0;
                    sound_stop_voice(scene_entry(object)->parts.voice);
                    uint32 voice = sound_play_at_node(1208, 128, 512, scene_entry(object)->node, time, 1);
                    ACTOR_HEADING *parameters = actor_heading(object);
                    scene_entry(object)->parts.voice = (sint16)voice;
                    parameters->speed = 0;
                }
                else
                {
                    uint32 volume = (uint32)((sint32)(1000 - (parts->approach_end - time)) >> 3) + 128;
                    sound_update_at_node(scene_entry(object)->parts.voice, scene_entry(object)->node, volume, time);
                }
            }
            if ((sint32)parts->approach_end < (sint32)time)
            {
                scene_entry(object)->parts.ai.aim_tolerance = 512;
                update_attack_firing_points(object, time);
                uint32 next = parts->approach_end;
                parts->approach_start = next + 5000;
                parts->approach_end = next + 6000;
                sound_stop_voice(scene_entry(object)->parts.voice);
                scene_entry(object)->parts.voice = -1;
            }
        }
    }
    sint32 state = navigation ? scene_entry(object)->parts.mode : -1;
    if (state == 0 || state == 128)
    {
        SCENE_POSITION snapshot = node_world_position(scene_entry(object)->node, time);
        if (ai_hit_terrain(object))
        {
            scene_entry(object)->parts.path_attempts = (uint8)(scene_entry(object)->parts.path_attempts + 1);
            update_navigation_window(0, 0, time);
            uint32 angle = terrain_turn_step(object, snapshot, time);
            ACTOR_HEADING *parameters = actor_heading(object);
            parameters->angle += angle;
            scene_entry(object)->parts.mode = 200;
            scene_entry(object)->parts.turn_delay = 500;
            update_actor_speed_if_ready(object, 6, time);
            return;
        }
    }
    else if (state == 200)
    {
        SCENE_POSITION snapshot = node_world_position(scene_entry(object)->node, time);
        update_navigation_window(0, 0, time);
        uint32 x = (uint16)((sint32)(snapshot.x + world_grid.origin_x) / 2500);
        uint32 z = (uint16)((sint32)(world_grid.origin_z - snapshot.z) / 2500);
        sint32 path = navigation_choose(x - 3 * terrain_window.cell_x - terrain_window.offset_x[0] + 12, z - 3 * terrain_window.cell_z - terrain_window.offset_z[0] + 12, &x, &z, -1);
        if (path == -3)
        {
            update_actor_speed_if_ready(object, 1, time);
            set_ai_mode(&scene_entry(object)->parts.ai, 3);
            scene_entry(object)->parts.mode = 0;
        }
        else if (path == -2)
        {
            update_navigation_window(0, 0, time);
            uint32 angle = terrain_turn_step(object, snapshot, time);
            ACTOR_HEADING *parameters = actor_heading(object);
            parameters->angle += angle;
            update_actor_speed_if_ready(object, 6, time);
        }
        else
        {
            steering_target.y = 0;
            steering_target.x = x * 2500 - world_grid.origin_x + 1250;
            steering_target.z = world_grid.origin_z - z * 2500 - 1250;
            actor_measure_target(object, &steering_target, time);
            actor_turn_to_target(object, &steering_target, 0, time);
            update_terrain_avoidance_speed(object, path, time);
        }
        if (path >= 2)
            scene_entry(object)->parts.mode = 0;
        return;
    }
    update_actor_speed_if_ready(object, 0, time);
    actor_turn_to_target(object, &player_target, 0, time);
}

static void maneuver_near_target(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x80098624, "GAME.BIN");
    uint32 type = scene_entry(object)->parts.type;
    if (type == 33)
    {
        set_ai_mode(&scene_entry(object)->parts.ai, 5);
        scene_entry(object)->parts.ai.next_mode = 3;
        return;
    }
    if (type == 234)
    {
        actor_turn_to_target(object, &player_target, 0, time);
        sint32 changed = 0;
        if (player_target.distance < scene_entry(object)->parts.ai.near_range - 1000)
        {
            update_actor_speed_if_ready(object, 4, time);
            changed = 1;
        }
        if (scene_entry(object)->parts.ai.near_range + 1000 < player_target.distance)
        {
            update_actor_speed_if_ready(object, 0, time);
            changed = 1;
        }
        if (!changed)
            update_actor_speed_if_ready(object, 1, time);
        advance_formation(object, time);
        return;
    }
    if (type == 3 || type == 10 || type == 11)
    {
        update_actor_speed_if_ready(object, 0, time);
        actor_turn_to_target(object, &player_target, 0, time);
        return;
    }
    sint32 clear = type >= 6 && type <= 8;
    if (clear || type == 2 || type >= 20 && type <= 31)
    {
        sint32 state = scene_entry(object)->parts.mode;
        if (state != 0 && state != 128 && state != 200)
        {
            if (clear)
                scene_entry(object)->parts.mode = 0;
            return;
        }
        SCENE_POSITION snapshot = node_world_position(scene_entry(object)->node, time);
        if (ai_hit_terrain(object))
        {
            scene_entry(object)->parts.path_attempts = (uint8)(scene_entry(object)->parts.path_attempts + 1);
            update_navigation_window(0, 0, time);
            uint32 angle = terrain_turn_step(object, snapshot, time);
            ACTOR_HEADING *parameters = actor_heading(object);
            parameters->angle += angle;
            update_actor_speed_if_ready(object, 6, time);
            if (clear)
                scene_entry(object)->parts.mode = 0;
            return;
        }
        type = scene_entry(object)->parts.type;
        if (clear)
        {
            if (type == 6 || type == 7 || type == 8)
            {
                update_actor_speed_if_ready(object, (type == 6 ? 7 : type == 7 ? player_target.distance < 3001 : 0), time);
                actor_turn_to_target(object, &player_target, 0, time);
            }
            scene_entry(object)->parts.mode = 0;
            return;
        }
        if (type == 21 || type == 24 || type == 29)
        {
            update_actor_speed_if_ready(object, 1, time);
            actor_turn_to_target(object, &player_target, 0, time);
            set_ai_mode(&scene_entry(object)->parts.ai, 5);
            scene_entry(object)->parts.ai.next_mode = 2;
            ACTOR_AI *record = &scene_entry(object)->parts.ai;
            record->deadline = time + record->repeat_delay;
            scene_entry(object)->parts.mode = 0;
            return;
        }
    }
    update_actor_speed_if_ready(object, 3, time);
    actor_orbit_target(object, &player_target, time);
}

static void steer_away_from_target(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x80098A8C, "GAME.BIN");
    uint32 type = scene_entry(object)->parts.type;
    if (type == 33)
    {
        scene_entry(object)->parts.behavior_flags = (uint16)(scene_entry(object)->parts.behavior_flags | 4);
        actor_turn_to_target(object, &slot_target, 1, time);
        update_actor_speed_if_ready(object, 4, time);
        SCENE_POSITION *position = world_position_ref(scene_node(scene_entry(player_roster.primary)->node), time);
        uint32 distance = approximate_distance_xz(position->x, position->z, slot_target.x, slot_target.z);
        if (slot_target.distance >= 4000)
        {
            ACTOR_AI *record = &scene_entry(object)->parts.ai;
            if (distance >= record->far_range)
            {
                record->deadline = time + 260;
                return;
            }
        }
        ACTOR_AI *record = &scene_entry(object)->parts.ai;
        record->deadline = 0;
        return;
    }
    if (type == 234)
    {
        scene_entry(object)->parts.behavior_flags = (uint16)(scene_entry(object)->parts.behavior_flags | 4);
        update_actor_speed_if_ready(object, 0, time);
        actor_turn_to_target(object, &player_target, 1, time);
        reset_formation_frames(object, time);
        return;
    }
    if (!(type == 2 || type == 6 || type >= 20 && type <= 31))
    {
        scene_entry(object)->parts.behavior_flags = (uint16)(scene_entry(object)->parts.behavior_flags | 4);
        update_actor_speed_if_ready(object, 0, time);
        actor_turn_to_target(object, &player_target, 1, time);
        ACTOR_AI *record = &scene_entry(object)->parts.ai;
        record->shots = 0;
        return;
    }
    if (type == 21 || type == 24 || type == 29)
    {
        actor_weapon(object)->advance_at[0] = 0;
        actor_weapon(object)->advance_at[1] = 0;
        actor_weapon(object)->point[0] = 0;
        actor_weapon(object)->point[1] = 0;
    }
    sint32 state = scene_entry(object)->parts.mode;
    if (state == 0 || state == 128)
    {
        SCENE_POSITION snapshot = node_world_position(scene_entry(object)->node, time);
        if (ai_hit_terrain(object))
        {
            scene_entry(object)->parts.path_attempts = (uint8)(scene_entry(object)->parts.path_attempts + 1);
            update_navigation_window(0, 0, time);
            uint32 angle = terrain_turn_step(object, snapshot, time);
            ACTOR_HEADING *parameters = actor_heading(object);
            parameters->angle += angle;
            scene_entry(object)->parts.mode = 200;
            scene_entry(object)->parts.turn_delay = 500;
            update_actor_speed_if_ready(object, 6, time);
            return;
        }
        scene_entry(object)->parts.behavior_flags = (uint16)(scene_entry(object)->parts.behavior_flags | 4);
        update_actor_speed_if_ready(object, 0, time);
        actor_turn_to_target(object, &player_target, 1, time);
        return;
    }
    if (state == 200)
    {
        SCENE_POSITION snapshot = node_world_position(scene_entry(object)->node, time);
        uint32 x = (uint16)((sint32)(snapshot.x + world_grid.origin_x) / 2500);
        uint32 z = (uint16)((sint32)(world_grid.origin_z - snapshot.z) / 2500);
        sint32 path = navigation_choose(x - 3 * terrain_window.cell_x - terrain_window.offset_x[0] + 12, z - 3 * terrain_window.cell_z - terrain_window.offset_z[0] + 12, &x, &z, 1);
        if (path == -3)
        {
            update_actor_speed_if_ready(object, 1, time);
            set_ai_mode(&scene_entry(object)->parts.ai, 3);
        }
        else if (path == -2)
        {
            update_navigation_window(0, 0, time);
            uint32 angle = terrain_turn_step(object, snapshot, time);
            ACTOR_HEADING *parameters = actor_heading(object);
            parameters->angle += angle;
            update_actor_speed_if_ready(object, 6, time);
        }
        else
        {
            steering_target.y = 0;
            steering_target.x = x * 2500 - world_grid.origin_x + 1250;
            steering_target.z = world_grid.origin_z - z * 2500 - 1250;
            actor_measure_target(object, &steering_target, time);
            actor_turn_to_target(object, &steering_target, 0, time);
            update_terrain_avoidance_speed(object, path, time);
        }
        if (path >= 2)
            scene_entry(object)->parts.mode = 0;
        return;
    }
    update_actor_speed_if_ready(object, 0, time);
    actor_turn_to_target(object, &player_target, 0, time);
}

static uint32 check_ai_path_attempts(uint32 object, uint32 threshold, uint32 time)
{
    FUNCTION_MARKER(0x800AC550, "GAME.BIN");
    uint32 result = scene_entry(object)->parts.path_attempts;
    if ((sint16)threshold >= (sint32)result)
        return result;
    ACTOR_AI *ai = &scene_entry(object)->parts.ai;
    uint32 type = ai->mode;
    if (type == 1 || type == 3)
    {
        set_ai_mode(ai, 5);
        scene_entry(object)->parts.mode = 0;
        scene_entry(object)->parts.ai.next_mode = 2;
        result = time + (sint16)(ai->repeat_delay / 5);
        ai->deadline = result;
    }
    else if (type == 5)
        result = set_ai_mode(ai, 3);
    else
    {
        scene_entry(object)->parts.path_attempts = 0;
        return type < 4 ? 1 : 5;
    }
    scene_entry(object)->parts.mode = 0;
    scene_entry(object)->parts.path_attempts = 0;
    return result;
}

static uint32 spawn_ship_wake(uint32 node, uint32 scale, uint32 angle, uint32 distance, uint32 time)
{
    FUNCTION_MARKER(0x800B8BD0, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    uint32 index = (((uint16)angle + 8) >> 4) * 2;
    sint32 dz = distance * angle_sine_q14[ANGLE_QUARTER_SAMPLES + index / 2];
    play.position.x -= ((sint32)(distance * angle_sine_q14[index / 2])) / 0x4000;
    play.position.z -= dz / 0x4000;
    play.basis = heading_basis((uint16)angle);
    play.textures = effect_frames_607;
    play.duration = 400;
    play.frame_count = 7;
    play.initial = scale;
    play.final = scale;
    play.angle = scale;
    return create_scene_effect(scene_object_root, time, 4, &play);
}

uint32 tick_ai_ship(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800AACB4, "GAME.BIN");
    check_ai_path_attempts(object, 20, time);
    ACTOR_SLOT *slot = require_actor_slot(object);
    uint32 result = actor_has_flag_8(slot);
    if (result == 1)
        return result;
    result = scene_entry(object)->last_update;
    SHIP_BEHAVIOR *ship = &scene_entry(object)->parts.ship;
    if (!(time - result))
        return result;
    set_object_time(scene_entry(object)->node, time);
    if (scene_entry(object)->parts.voice)
        sound_update_at_node(scene_entry(object)->parts.voice, scene_entry(object)->node, 128, time);
    if ((sint32)actor_heading(object)->resume_time < (sint32)time)
    {
        sint32 state = scene_entry(object)->parts.mode;
        if (state == 0 || state == 128 || state == 130 || state == 200)
            update_actor_ai(object, time);
        else if (state == 133)
            steer_formation_ship(object, time);
        update_actor_rocking(object, time);
        ACTOR_HEADING *parameters = actor_heading(object);
        apply_ship_heading(object, parameters, parameters->speed, scene_entry(object)->node);
    }
    uint32 type = scene_entry(object)->parts.type;
    if (type != 11 && type != 6)
        update_ship_attachment(object);
    update_actor_aim_angle(object, time);
    result = update_actor_fire(object, time);
    if (result)
    {
        scene_entry(object)->last_update = time;
        return result;
    }
    ACTOR_HEADING *parameters = actor_heading(object);
    scene_entry(object)->last_update = time;
    if ((sint32)parameters->speed >= 401 && (sint32)ship->next_wake < (sint32)time)
    {
        spawn_ship_wake(scene_entry(object)->node, (sint32)parameters->speed / 50 + 180, (sint16)parameters->angle, 600, time);
        ship->next_wake = time + (sint32)(4000 - actor_heading(object)->speed) / 60 + 70;
    }
    return schedule_default_actor_event(object, 0, time + scene_entry(object)->parts.update_period);
}

uint32 seek_actor_pickup(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800B0484, "GAME.BIN");
    const ACTOR_SLOT *closest = NULL;
    uint32 found = 0, mode = 1;
    sint32 nearest = 0x7FFFFFFF;
    SCENE_POSITION snapshot = node_world_position(scene_entry(object)->node, time);
    for (ACTOR_SLOT *member = actor_schedule.first_active; member; member = member->next_active)
    {
        if (member->placement.type - 229 < 2 && (uint32)member->placement.mode == 17 && !member->placement.position.y)
        {
            sint32 distance = approximate_distance_xz(member->placement.position.x, member->placement.position.z, snapshot.x, snapshot.z);
            found = 1;
            if (distance < nearest)
            {
                closest = member;
                nearest = distance;
            }
        }
    }
    if (found)
    {
        scene_entry(object)->parts.turn_delay = 0;
        steering_target.x = closest->placement.position.x;
        steering_target.y = closest->placement.position.y;
        steering_target.z = closest->placement.position.z;
        mode = 0;
    }
    else
    {
        const ACTOR_SLOT *actor = require_actor_slot(object);
        uint32 dx = steering_target.x - actor->saved_x;
        if ((sint32)dx < 0)
            dx = 0 - dx;
        uint32 dz = steering_target.z - actor->saved_z;
        if ((sint32)dz < 0)
            dz = 0 - dz;
        if ((sint32)(dx + dz) >= 2001)
        {
            steering_target.y = 0;
            steering_target.x = actor->saved_x;
            steering_target.z = actor->saved_z;
        }
    }
    actor_measure_target(object, &steering_target, time);
    actor_turn_to_target(object, &steering_target, 0, time);
    if (steering_target.distance < 400 && found == 1)
    {
        mode = 6;
        uint32 child = closest->object;
        sound_play_at_node(34, 128, 256, scene_entry(object)->node, time, 0);
        destroy_actor_and_slot(child);
        remember_actor_target(object, player_roster.primary, time);
    }
    else
        actor_turn_to_target(object, &steering_target, 0, time);
    return update_actor_speed_if_ready(object, mode, time);
}

uint32 set_ai_mode(ACTOR_AI *ai, uint32 state)
{
    FUNCTION_MARKER(0x80097FC4, "GAME.BIN");
    uint32 previous = ai->mode;
    ai->mode = (uint8)state;
    ai->deadline = 0;
    ai->previous_mode = (uint8)previous;
    return previous;
}

uint32 relative_target_angle(uint32 first, uint32 second, uint32 time)
{
    FUNCTION_MARKER(0x800A8A40, "GAME.BIN");
    SCENE_POSITION from = node_world_position(scene_entry(first)->node, time);
    native_pump();
    SCENE_POSITION to = node_world_position(scene_entry(second)->node, time);
    native_pump();
    POLAR_VECTOR polar = vector_polar(to.z - from.z, to.x - from.x);
    native_pump();
    uint32 heading = scene_entry(first)->parts.body_heading;
    return (uint32)(sint32)(sint16)(heading - (uint32)polar.angle);
}

uint32 steering_step_to_player(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A8ADC, "GAME.BIN");
    sint32 angle = (sint16)relative_target_angle(object, player_roster.primary, time);
    if (angle > 8192)
        return (uint32)-9;
    if (angle < -8192)
        return 9;
    if (angle > 512)
        return (uint32)-8;
    return angle < -512 ? 8 : 0;
}

void init_actor_ai(ACTOR_AI *ai, uint8 mode)
{
    FUNCTION_MARKER(0x8009949C, "GAME.BIN");
    ai->far_range = 27500;
    ai->near_range = 11000;
    ai->orbit_minimum = 500;
    ai->action_delay = 32000;
    ai->repeat_delay = 3000;
    ai->mode = mode;
    ai->previous_mode = mode;
    ai->cycle_limit = 100;
}

uint32 steer_formation_actor(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800AA8F0, "GAME.BIN");
    ACTOR_SLOT *head = require_actor_slot(object);
    ACTOR_SLOT *current = head;
    uint32 count = 0;
    while (current->group_next != head)
    {
        current = current->group_next;
        if (!current)
            native_missing(0x800AA8F0, 1, 0);
        if (current->type == 234)
            break;
    }
    const ACTOR_SLOT *leader = current;
    while (current->group_next != head)
    {
        current = current->group_next;
        if (!current)
            native_missing(0x800AA8F0, 1, 0);
        ++count;
    }
    if (count >= FORMATION_CAPACITY || leader->type != 234 || !leader->object)
        native_missing(0x800AA8F0, FORMATION_CAPACITY, count);
    SCENE_POSITION target = scene_entry(leader->object)->parts.formation.members[count].position;
    steering_target.x = target.x;
    steering_target.y = target.y;
    steering_target.z = target.z;
    actor_measure_target(object, &steering_target, time);
    actor_turn_to_target(object, &steering_target, 0, time);
    return actor_target_speed_mode(object, &steering_target, time);
}

void advance_formation(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009B69C, "GAME.BIN");
    ACTOR_FORMATION *formation = &scene_entry(object)->parts.formation;
    update_node_position(scene_node(scene_entry(object)->node), time);
    for (uint32 i = 0; i < formation->count; ++i)
    {
        FORMATION_MEMBER *member = &formation->members[i];
        if ((sint32)(member->frame_time + 125) < (sint32)time)
        {
            member->frame = member->frame < member->last_frame ? (uint16)(member->frame + 1) : 0;
            member->frame_time = time;
        }
    }
}

void reset_formation_frames(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009B748, "GAME.BIN");
    ACTOR_FORMATION *formation = &scene_entry(object)->parts.formation;
    update_node_position(scene_node(scene_entry(object)->node), time);
    for (uint32 i = 0; i < formation->count; ++i)
    {
        FORMATION_MEMBER *member = &formation->members[i];
        member->frame = 0;
    }
}

typedef struct
{
    uint16 resource, samples;
} FORMATION_PATH;

static const FORMATION_PATH *formation_path(uint32 asset)
{
    static const FORMATION_PATH paths[] = {
        {1452, 30 },
        {1453, 41 },
        {1454, 17 },
        {1455, 21 },
        {1456, 28 },
        {1457, 0  },
        {1458, 0  },
        {1459, 0  },
        {1460, 0  },
        {1461, 0  },
        {1462, 0  },
        {1463, 0  },
        {1464, 0  },
        {1465, 0  },
        {1466, 0  },
        {1467, 0  },
        {1468, 0  },
        {1469, 0  },
        {1470, 0  },
        {1471, 149},
    };
    if (!asset || asset > sizeof(paths) / sizeof(paths[0]))
        native_missing(0x8009ABFC, 20, asset);
    return &paths[asset - 1];
}

static void update_group_positions(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009B31C, "GAME.BIN");
    ACTOR_FORMATION *formation = &scene_entry(object)->parts.formation;
    SCENE_POSITION snapshot = node_world_position(scene_entry(object)->node, time);
    formation->active = 0;
    uint32 angle = actor_heading(object)->angle;
    for (uint32 i = 0; i < formation->count; ++i)
    {
        FORMATION_MEMBER *member = &formation->members[i];
        if (member->slot->placement.group == require_actor_slot(object)->placement.group)
        {
            ++formation->active;
            uint32 index = ((uint16)(member->angle + angle) + 8) >> 4;
            uint32 radius = member->radius;
            SCENE_POSITION point;
            point.x = snapshot.x + ((sint32)(radius * angle_sine_q14[index]) >> 14);
            point.y = snapshot.y;
            point.z = snapshot.z + ((sint32)(radius * angle_sine_q14[ANGLE_QUARTER_SAMPLES + index]) >> 14);
            if (member->frame)
            {
                uint32 asset = member->slot->placement.parameter & 0x1FFF, dx = 0, dz = 0;
                if (asset)
                {
                    const FORMATION_PATH *path = formation_path(asset);
                    const uint32 *payload = (const uint32 *)acquire_resource_by_id(path->resource)->block->data;
                    if (member->frame <= path->samples)
                    {
                        dx = payload[member->frame * 2];
                        dz = payload[member->frame * 2 + 1];
                    }
                    memory_release_reference(resource_slot(path->resource));
                }
                index = (angle + 8) >> 4;
                uint32 c = angle_sine_q14[ANGLE_QUARTER_SAMPLES + index], s = angle_sine_q14[index];
                point.x = point.x + ((sint32)(dx * c) >> 14) + ((sint32)(dz * s) >> 14);
                point.z = point.z + ((sint32)(dz * c) >> 14) - ((sint32)(dx * s) >> 14);
            }
            member->position = point;
            set_object_time(scene_entry(member->child)->node, time);
            set_node_position(scene_entry(member->child)->node, member->position, time);
            invalidate_object_matrix(scene_entry(member->child)->node);
        }
    }
}

uint32 tick_formation(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x8009ABFC, "GAME.BIN");
    ACTOR_FORMATION *formation = &scene_entry(object)->parts.formation;
    if (!formation->count)
    {
        uint32 count = 0;
        ACTOR_SLOT *first = require_actor_slot(object);
        ACTOR_SLOT *member = first;
        while (member->group_next != first)
        {
            if (count >= FORMATION_CAPACITY)
                native_missing(0x8009ABFC, FORMATION_CAPACITY, count);
            member = member->group_next;
            if (!member)
                native_missing(0x8009ABFC, 1, 0);
            ACTOR_PLACEMENT local = {.type = 254, .position = member->placement.position};
            uint32 child = create_actor(scene_object_root, &local, time);
            POLAR_VECTOR polar = vector_polar(member->placement.position.z - first->placement.position.z, member->placement.position.x - first->placement.position.x);
            FORMATION_MEMBER *entry = &formation->members[count];
            *entry = (FORMATION_MEMBER){.slot = member, .child = child, .position = member->placement.position, .angle = (uint16)(polar.angle - actor_heading(object)->angle), .radius = polar.distance};
            if (member->placement.type == 36)
            {
                scene_entry(object)->parts.ai.far_range = 175000;
                scene_entry(object)->parts.ai.near_range = 175000;
                scene_entry(object)->parts.ai.orbit_minimum = 75000;
            }
            const FORMATION_PATH *path = formation_path(member->placement.parameter & 0x1FFF);
            const uint32 *payload = (const uint32 *)acquire_resource_by_id(path->resource)->block->data;
            uint16 last = (uint16)payload[0];
            entry->last_frame = last < path->samples ? last : path->samples;
            ++count;
            memory_release_reference(resource_slot(path->resource));
        }
        scene_entry(object)->parts.ai.action_delay = (sint16)65535;
        formation->count = (uint8)count;
    }
    if (scene_entry(object)->parts.state != 3 && time != scene_entry(object)->last_update)
    {
        set_object_time(scene_entry(object)->node, time);
        if (formation->options & 2)
            advance_formation(object, time);
        else
            update_actor_ai(object, time);
        if (formation->options & 1)
        {
            actor_heading(object)->angle = 0;
            actor_heading(object)->speed = 0;
        }
        uint32 heading = actor_heading(object)->angle;
        MATRIX basis = heading_basis((uint16)heading);
        SCENE_VELOCITY velocity = rotate_velocity_y((SCENE_VELOCITY){.z = actor_heading(object)->speed}, heading);
        set_node_velocity(scene_entry(object)->node, velocity);
        set_node_basis(scene_entry(object)->node, &basis);
        invalidate_object_matrix(scene_entry(object)->node);
        scene_entry(object)->last_update = time;
        update_group_positions(object, time);
    }
    uint32 result = formation->active;
    if (result)
        result = schedule_default_actor_event(object, 0, time + scene_entry(object)->parts.update_period);
    return result;
}

uint32 steer_formation_ship(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009B1A4, "GAME.BIN");
    actor_measure_target(object, &player_target, time);
    fire_broadside(object, time);
    ACTOR_SLOT *head = require_actor_slot(object);
    ACTOR_SLOT *current = head;
    uint32 count = 0;
    while (current->group_next != head)
    {
        current = current->group_next;
        if (!current)
            native_missing(0x8009B1A4, 1, 0);
        if (current->type == 234)
            break;
    }
    const ACTOR_SLOT *leader = current;
    while (current->group_next != head)
    {
        current = current->group_next;
        if (!current)
            native_missing(0x8009B1A4, 1, 0);
        ++count;
    }
    if (count >= FORMATION_CAPACITY || leader->type != 234 || !leader->object)
        native_missing(0x8009B1A4, FORMATION_CAPACITY, count);
    SCENE_POSITION target = scene_entry(leader->object)->parts.formation.members[count].position;
    steering_target.x = target.x;
    steering_target.y = target.y;
    steering_target.z = target.z;
    actor_measure_target(object, &steering_target, time);
    actor_turn_to_target(object, &steering_target, 0, time);
    return actor_target_speed_mode(object, &steering_target, time);
}
