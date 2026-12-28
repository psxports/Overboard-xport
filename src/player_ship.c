#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "player_ship.h"
#include "game_camera.h"
#include "psx.h"
#include "heap_blocks.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "actors.h"
#include "actor_slots.h"
#include "collision_slots.h"
#include "native_runtime.h"
#include "game_clock.h"
#include "sound.h"
#include "world_grid.h"
#include "contact_response.h"
#include "actor_models.h"
#include "actor_setup.h"
#include "actor_lifecycle.h"
#include "scene_graph.h"
#include "particle_effects.h"
#include "collectibles.h"
#include "session.h"
#include "fixed_angles.h"
#include "archive_files.h"
#include "loading.h"
#include "psx_gpu.h"
#include "background.h"
#include "texture.h"
#include "native_heap.h"
#include "native_cd_toc.h"
#include "profiler.h"
#include "controls.h"
#include "frame.h"
#include "navigation.h"
#include "results.h"
#include "native_timers.h"
#include "weapons.h"
#include "actor_damage.h"

static const uint32 angled_models[] = {615, 616, 617, 618, 619};

static uint32 orient_ship_attachment(uint32 object, uint32 flags)
{
    FUNCTION_MARKER(0x800B45FC, "GAME.BIN");
    ACTOR_HEADING *position = actor_heading(object);
    sint32 angle;
    uint32 magnitude;
    if (flags & 8 || !grid_heading)
    {
        angle = (sint16)position->angle;
        magnitude = angle < 0 ? (uint32)-angle : (uint32)angle;
    }
    else
    {
        sint32 difference = ((sint16)position->angle) - ((sint16)grid_heading->angle);
        magnitude = difference < 0 ? (uint32)-difference : (uint32)difference;
    }
    if ((sint16)magnitude >= 16385)
        magnitude = 0xFFFF8000 - magnitude;
    sint32 folded = (sint16)magnitude;
    uint32 scene;
    uint32 scale = 500;
    uint32 result;
    if (scene_entry(object)->parts.type == 255)
    {
        scene = scene_entry(scene_entry(object)->parts.attachments[1])->shape;
        result = folded < 8704;
        set_shape_model(scene, angled_models[folded < 4608 ? 2 : folded < 8704 ? 1 : 0]);
    }
    else
    {
        uint32 attachment = scene_entry(object)->parts.attachments[0];
        const SHIP_BEHAVIOR *ship = &scene_entry(object)->parts.ship;
        scene = scene_entry(attachment)->shape;
        uint32 selector = ship->front_model;
        if (selector == 4)
        {
            set_shape_model(scene, angled_models[4]);
            if (folded >= 4608)
                scale = folded < 8704 ? 550 : 600;
            result = folded < 8704;
        }
        else
        {
            if (folded >= 4608)
                selector = folded < 8704 ? ship->diagonal_model : ship->side_model;
            result = selector << 2;
            set_shape_model(scene, angled_models[selector]);
        }
    }
    set_shape_scale(scene, scale);
    return result;
}

void update_ship_attachment(uint32 object)
{
    FUNCTION_MARKER(0x800B45F4, "GAME.BIN");
    orient_ship_attachment(object, game_camera.flags);
}

static uint32 find_player_shape(uint32 object, uint32 identifier)
{
    FUNCTION_MARKER(0x800B3A90, "GAME.BIN");
    uint32 current = scene_shape(scene_entry(object)->shape)->child;
    while (scene_object(current)->identifier != identifier)
    {
        current = scene_shape(current)->next;
    }
    return current;
}

uint32 apply_player_motion(uint32 object)
{
    FUNCTION_MARKER(0x800B3AD0, "GAME.BIN");
    PLAYER_STATE *stats = &scene_entry(object)->parts.player;
    uint32 coordinates[3] = {stats->velocity[0], stats->velocity[1], stats->velocity[2]};
    uint32 scene = scene_entry(object)->node;
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        sint32 angle = (sint16)stats->tilt[axis];
        if ((angle < 0 ? -angle : angle) >= (axis == 0 ? 129 : 17))
        {
            stats->tilt_rate[axis] = (uint16)(stats->tilt_rate[axis] - 10 - angle / 8);
        }
    }
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        if ((sint16)stats->tilt[axis] >= 8193)
        {
            stats->tilt[axis] = (uint16)8192;
            stats->tilt_rate[axis] = (uint16)0;
        }
        if ((sint16)stats->tilt[axis] < -8192)
        {
            stats->tilt[axis] = (uint16)-8192;
            stats->tilt_rate[axis] = (uint16)0;
        }
    }
    if (scene_entry(object)->parts.state != 3)
    {
        if ((sint16)stats->tilt_rate[0] >= 433)
            stats->tilt_rate[0] = (uint16)432;
        if ((sint16)stats->tilt_rate[0] < -432)
            stats->tilt_rate[0] = (uint16)-432;
        if ((sint16)stats->tilt_rate[1] >= 833)
            stats->tilt_rate[1] = (uint16)832;
        if ((sint16)stats->tilt_rate[1] < -832)
            stats->tilt_rate[1] = (uint16)-832;
        sint32 speed = (sint16)stats->tilt_rate[0];
        if (speed >= 33)
            stats->tilt_rate[0] = (uint16)((uint32)(speed - 8));
        speed = (sint16)stats->tilt_rate[0];
        if (speed < -32)
            stats->tilt_rate[0] = (uint16)((uint32)(speed + 8));
        speed = (sint16)stats->tilt_rate[1];
        if (speed >= 65)
            stats->tilt_rate[1] = (uint16)((uint32)(speed - 16));
        speed = (sint16)stats->tilt_rate[1];
        if (speed < -64)
            stats->tilt_rate[1] = (uint16)((uint32)(speed + 16));
    }
    stats->tilt[0] = (uint16)((uint32)stats->tilt[0] + (sint16)stats->tilt_rate[0] / 4);
    stats->tilt[1] = (uint16)((uint32)stats->tilt[1] + (sint16)stats->tilt_rate[1] / 4);
    MATRIX basis = heading_basis(stats->heading);
    rotate_basis(&basis, ROTATE_Z, stats->tilt[0]);
    rotate_basis(&basis, ROTATE_X, stats->tilt[1]);
    set_node_basis(scene, &basis);
    invalidate_object_matrix(scene);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        coordinates[axis] += stats->recoil[axis];
    }
    set_object_time(scene, event_time_ms);
    set_node_velocity(scene, (SCENE_VELOCITY){coordinates[0], coordinates[1], coordinates[2]});
    uint32 result = 0x92490000;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 displacement = stats->recoil[axis];
        if ((displacement < 0 ? (sint32)(0u - displacement) : displacement) > 0)
        {
            sint32 damped = (sint32)(displacement * 6u) / 7;
            stats->recoil[axis] = damped;
            uint32 clear = (damped < 0 ? -damped : damped) < 101 ? 1 : 0;
            if (clear != 0)
                stats->recoil[axis] = 0;
            if (axis == 2)
                result = clear;
        }
    }
    return result;
}

static const uint32 power_models[5][5][8] = {
    {
     {1084, 1085, 1086, 163, 163, 163, 163, 1087},
     {163, 1069, 163, 163, 163, 1067, 1068, 163},
     {1084, 1076, 1086, 1074, 1075, 163, 163, 1087},
     {1084, 1085, 1086, 163, 163, 163, 163, 1087},
     {1084, 1085, 1086, 163, 163, 163, 163, 1087},
     },
    {
     {5985, 5986, 5987, 163, 163, 163, 163, 5984},
     {163, 1070, 163, 163, 163, 1067, 1068, 163},
     {5985, 1076, 5987, 1074, 1075, 163, 163, 5984},
     {5985, 5986, 5987, 163, 163, 163, 163, 5984},
     {5985, 5986, 5987, 163, 163, 163, 163, 5984},
     },
    {
     {5989, 5990, 5991, 163, 163, 163, 163, 5988},
     {163, 1071, 163, 163, 163, 1067, 1068, 163},
     {5989, 1076, 5991, 1074, 1075, 163, 163, 5988},
     {5989, 5990, 5991, 163, 163, 163, 163, 5988},
     {5989, 5990, 5991, 163, 163, 163, 163, 5988},
     },
    {
     {5997, 5998, 5999, 163, 163, 163, 163, 5996},
     {163, 1073, 163, 163, 163, 1067, 1068, 163},
     {5997, 1076, 5999, 1074, 1075, 163, 163, 5996},
     {5997, 5998, 5999, 163, 163, 163, 163, 5996},
     {5997, 5998, 5999, 163, 163, 163, 163, 5996},
     },
    {
     {5993, 5994, 5995, 163, 163, 163, 163, 5992},
     {163, 1072, 163, 163, 163, 1067, 1068, 163},
     {5993, 1076, 5995, 1074, 1075, 163, 163, 5992},
     {5993, 5994, 5995, 163, 163, 163, 163, 5992},
     {5993, 5994, 5995, 163, 163, 163, 163, 5992},
     },
};
static const uint32 power_shape_ids[] = {0x0001005C, 0x0001005D, 0x0001005E, 0x00010066, 0x00010067, 0x00010064, 0x00010065, 0x0001005F};
static const uint32 body_models[] = {1083, 1077, 1078, 1079, 1080};

uint32 update_player_attachments(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800B4874, "GAME.BIN");
    PLAYER_STATE *stats = &scene_entry(object)->parts.player;
    uint32 elapsed = time - scene_entry(object)->last_update;
    uint32 target, result, state, index, model, node, value;
    uint32 volume, sound;
    sint32 height, candidate = -1, remaining, delta;
    if (stats->surface_actor != 0)
    {
        SCENE_POSITION position = advance_node_position(scene_entry(object)->node, time);
        height = terrain_height(position.x, position.z);
        native_pump();
        position.y = height;
        if (height < 0)
            position.y = 0;
        set_node_position(scene_entry(stats->surface_actor)->node, position, time);
    }
    else
    {
        update_ship_attachment(object);
        native_pump();
        position_player_surface(object);
        native_pump();
    }
    if (stats->overhead_actor != 0)
    {
        update_scene_camera(time);
        native_pump();
        SCENE_POSITION offset_position = advance_node_position(scene_entry(object)->node, time);
        offset_position.x -= scene_camera.basis.m[0][2] >> 5;
        offset_position.y -= scene_camera.basis.m[1][2] >> 5;
        value = scene_camera.basis.m[2][2];
        offset_position.y += 1200;
        offset_position.z -= (uint32)((sint32)value >> 5);
        set_node_position(scene_entry(stats->overhead_actor)->node, offset_position, time);
        apply_directional_force(object);
        native_pump();
    }
    if ((uint32)stats->transition != 0)
    {
        if ((uint32)stats->transition < 129)
        {
            if (stats->power != (uint32)stats->requested_power)
            {
                if ((uint32)stats->requested_power == 1 || (uint32)stats->requested_power == 4)
                {
                    if (stats->surface_actor == 0)
                    {
                        attach_player_233(object, 0, time);
                        native_pump();
                    }
                    if (stats->requested_power == 4)
                    {
                        if (stats->overhead_actor == 0)
                        {
                            SCENE_POSITION spawn_origin = advance_node_position(scene_entry(object)->node, time);
                            ACTOR_PLACEMENT descriptor = {.position = spawn_origin, .type = 166};
                            stats->overhead_actor = create_actor(scene_object_root, &descriptor, time);
                        }
                        if (stats->requested_power != 4)
                            goto remove_attachment;
                    }
                    else
                        goto remove_attachment;
                }
                else
                {
                remove_attachment:
                    target = stats->overhead_actor;
                    if (target != 0)
                    {
                        destroy_actor_and_slot(target);
                        native_pump();
                        stats->overhead_actor = 0;
                    }
                }
                if (stats->power == 3 && !stats->requested_power)
                {
                    stats->transition = (uint8)1;
                    set_shape_model(scene_entry(object)->shape, body_models[0]);
                    native_pump();
                }
                state = stats->requested_power;
                stats->power = ((uint8)state);
                if (state != 3)
                {
                    for (index = 0; index != 8; ++index)
                    {
                        node = find_player_shape(object, power_shape_ids[index]);
                        native_pump();
                        model = power_models[stats->index][stats->power][index];
                        scene_shape(node)->model = model;
                    }
                }
                sound = scene_entry(object)->parts.voice;
                if (sound != 0xFFFFFFFF)
                {
                    sound_stop_voice(sound);
                    native_pump();
                    scene_entry(object)->parts.voice = -1;
                }
                if (stats->power >= 1 && stats->power <= 3)
                {
                    stats->engine_sound = 36;
                    result = sound_play_resource(stats->engine_sound, 128, 15, 15, 128, 0, 1);
                    scene_entry(object)->parts.voice = (sint16)((uint16)result);
                }
            }
            delta = 2 * (128u - stats->transition);
            volume = (uint16)(delta < 10 ? 10 : (uint32)delta);
        }
        else
        {
            delta = 2 * ((uint32)stats->transition - 127);
            volume = (uint16)(delta < 10 ? 10 : (uint32)delta);
        }
        state = stats->power;
        if (state == 1)
        {
            sound_adjust_pitch(scene_entry(object)->parts.voice, volume);
            native_pump();
            state = stats->power;
        }
        if (state == 3)
        {
            model = body_models[volume >= 125 ? 4 : volume >= 87 ? 3 : volume >= 43 ? 2 : 1];
            set_shape_model(scene_entry(object)->shape, model);
            native_pump();
        }
        else
        {
            for (index = 0; index != 8; ++index)
            {
                if (power_models[stats->index][stats->power][index] != 163)
                {
                    node = find_player_shape(object, power_shape_ids[index]);
                    native_pump();
                    scene_shape(node)->scale = ((uint16)volume);
                }
            }
        }
        value = stats->transition;
        delta = (sint32)elapsed >> 3;
        if (delta >= (sint32)value)
            stats->transition = (uint8)0;
        else
            stats->transition = ((uint8)(value - delta));
    }
    else
    {
        remaining = stats->power_remaining;
        if (remaining > 0)
        {
            remaining -= elapsed;
            stats->power_remaining = remaining;
            if (remaining <= 0)
            {
                if (stats->requested_power == 4)
                {
                    target = stats->overhead_actor;
                    stats->transition = (uint8)1;
                    spawn_pickup_flash(scene_entry(target)->node, time);
                    native_pump();
                }
                else
                {
                    stats->transition = (uint8)255;
                    sound_play_resource(376, 128, 15, 15, 256, 0, 0);
                }
                stats->requested_power = (uint8)0;
                stats->power_remaining = 0;
            }
        }
    }
    state = stats->power;
    if (state == 1)
    {
        if (stats->requested_power == 1)
            candidate = (sint32)scene_node(scene_entry(object)->node)->local.y < 6500 ? 450 : 0;
        else
        {
            if ((sint32)advance_node_position(scene_entry(object)->node, time).y > 0)
                candidate = stats->velocity[1] - 50;
        }
        if ((sint32)stats->power_deadline < (sint32)time)
        {
            if (stats->power_deadline & 1)
            {
                stats->power_deadline = stats->power_deadline + ((sint32)(5500 - stats->power_remaining) >> 2) & 0xFFFFFFFE;
                sound_adjust_pitch(scene_entry(object)->parts.voice, 128);
                native_pump();
            }
            else
            {
                stats->power_deadline = stats->power_deadline + ((sint32)stats->power_remaining >> 2) | 1u;
                sound_adjust_pitch(scene_entry(object)->parts.voice, 256);
                native_pump();
            }
        }
    }
    else if (state == 0)
        goto sample_height;
    else if (state == 2)
    {
        if ((sint32)stats->power_deadline >= (sint32)time || (sint16)stats->passage_active != 0)
            goto sample_height;
        spawn_fire_particle(scene_entry(object)->node, 150, 4000, time);
        native_pump();
        stats->power_deadline += 100;
        goto sample_height;
    }
    else if (state == 4)
    {
        if (stats->requested_power == 4)
            candidate = (sint32)scene_node(scene_entry(object)->node)->local.y < 4000 ? 300 : 0;
        else
            goto sample_height;
    }
    goto finish;
sample_height:
    if ((sint32)advance_node_position(scene_entry(object)->node, time).y > 0)
        candidate = stats->velocity[1] - 50;
finish:
    if ((sint32)time >= (sint32)actor_heading(object)->resume_time && candidate != -1)
        stats->velocity[1] = candidate;
    result = apply_player_motion(object);
    native_pump();
    return result;
}

void position_player_surface(uint32 object)
{
    FUNCTION_MARKER(0x800B47B0, "GAME.BIN");
    const uint32 *attachments = scene_entry(object)->parts.attachments;
    PLAYER_STATE *stats = &scene_entry(object)->parts.player;
    SCENE_POSITION position = advance_node_position(scene_entry(object)->node, event_time_ms);
    position.y = 0;
    uint32 child = attachments[0];
    set_node_position(scene_entry(child)->node, position, event_time_ms);
    MATRIX basis = heading_basis(stats->heading);
    child = attachments[0];
    set_node_basis(scene_entry(child)->node, &basis);
    sint32 value = actor_heading(object)->speed;
    child = attachments[0];
    uint32 scale = (sint32)(sint16)(300u - value / 40);
    set_shape_scale(scene_entry(child)->shape, scale);
}

ACTOR_PLACEMENT player_spawn;

void select_player_origin(uint32 identifier)
{
    FUNCTION_MARKER(0x8001A398, "SLES_008.65");
    if ((uint32)game_session.player_count == 1)
    {
        uint32 y = map_metadata.origin_y;
        uint32 z = map_metadata.origin_z;
        player_spawn.position.x = map_metadata.origin_x;
        player_spawn.position.y = y;
        player_spawn.position.z = z;
        player_spawn.heading = (uint16)0;
        return;
    }
    uint32 count;
    if ((uint32)map_metadata.placement_count == 0)
        return;
    uint32 index = 0;
    do
    {
        ACTOR_PLACEMENT *row = &map_placements[index];
        if (row->type == 250)
        {
            if (((uint32)row->mode) == identifier)
            {
                uint32 y = row->position.y;
                uint32 z = row->position.z;
                player_spawn.position.x = row->position.x;
                player_spawn.position.y = y;
                player_spawn.position.z = z;
                player_spawn.heading = row->heading;
            }
        }
        count = map_metadata.placement_count;
        ++index;
    } while (index < count);
}

uint32 choose_spawn_cell(uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x8001A4B0, "SLES_008.65");
    sint32 numerator_x = x + world_grid.origin_x;
    sint32 numerator_z = world_grid.origin_z - z;
    sint32 cell_x, cell_z;
    sint32 chosen_x, chosen_z;
    uint32 step, result;
    if ((sint32)map_metadata.cell_size == 0)
        return native_missing_value(0x8001A4B0, "BREAK 7 signed division by zero");
    if ((sint32)map_metadata.cell_size == -1 && ((uint32)numerator_x == 0x80000000 || (uint32)numerator_z == 0x80000000))
        return native_missing_value(0x8001A4B0, "BREAK 6 signed division overflow");
    cell_x = numerator_x / (sint32)map_metadata.cell_size;
    cell_z = numerator_z / (sint32)map_metadata.cell_size;
    chosen_x = cell_x;
    chosen_z = cell_z;
    if ((terrain_cell_flags((uint32)(sint32)(sint16)cell_x, (uint32)(sint32)(sint16)cell_z) & 3) != 1)
    {
        if ((terrain_cell_flags((uint32)(sint32)(sint16)cell_x, ((sint16)cell_z) - 1u) & 3) == 1)
            chosen_z = cell_z - 1u;
        else if ((terrain_cell_flags((uint32)(sint32)(sint16)cell_x, ((sint16)cell_z) + 1u) & 3) == 1)
            chosen_z = cell_z + 1u;
        else if ((terrain_cell_flags(((sint16)cell_x) - 1u, (uint32)(sint32)(sint16)cell_z) & 3) == 1)
            chosen_x = cell_x - 1u;
        else
        {
            uint32 adjacent = terrain_cell_flags(((sint16)cell_x) + 1u, (uint32)(sint32)(sint16)cell_z);
            chosen_x = cell_x + 1u;
            if ((adjacent & 3) != 1)
                return chosen_x;
        }
    }
    step = map_metadata.cell_size;
    player_spawn.position.y = 0;
    player_spawn.position.x = ((sint16)chosen_x) * step - world_grid.origin_x + ((sint32)step >> 1);
    result = world_grid.origin_z - ((sint16)chosen_z) * map_metadata.cell_size - ((sint32)map_metadata.cell_size >> 1);
    player_spawn.position.z = result;
    return result;
}

uint32 spawn_players(void)
{
    FUNCTION_MARKER(0x8001A1CC, "SLES_008.65");
    for (uint32 i = 0; i < game_session.player_count; ++i)
    {
        if (game_session.player_count != 1 && game_session.selected[i] != 1)
        {
            player_roster.objects[i] = 0;
            set_camera_target(0, 0);
            native_pump();
            continue;
        }
        player_spawn.heading = (uint16)0;
        player_spawn.type = 255;
        select_player_origin(i);
        native_pump();
        uint32 slot = actor_spawn(&player_spawn);
        native_pump();
        uint32 object = slot < ACTOR_SLOT_COUNT ? actor_slot_at(slot)->object : 0;
        player_roster.objects[i] = object;
        player_inputs[i].object = object;
        if (!object)
        {
            set_camera_target(0, 0);
            native_pump();
            continue;
        }
        PLAYER_STATE *stats = &scene_entry(object)->parts.player;
        stats->index = i;
        scene_entry(object)->parts.mode = 0;
        set_camera_target(object, object);
        native_pump();
        stats->transition = (uint8)1;
        stats->power = (uint8)4;
        update_player_attachments(player_roster.objects[i], event_time_ms);
        native_pump();
        player_inputs[i].flags = player_inputs[i].flags & ~3 | 1;
    }
    level_hud.player = 0;
    player_roster.primary = player_roster.objects[0];
    {
        uint32 call_result = snap_game_camera();
        native_pump();
        return call_result;
    }
}

uint32 spawn_single_player_actor(void)
{
    FUNCTION_MARKER(0x80092138, "GAME.BIN");
    if (game_session.player_count != 1)
        return 1;
    ACTOR_PLACEMENT descriptor = {.position.y = 6500, .type = 156};
    uint32 result = actor_spawn(&descriptor);
    native_pump();
    return result;
}

uint32 player_defeated(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8001A690, "SLES_008.65");
    uint32 players = game_session.player_count;
    if (players < 2)
    {
        PLAYER_STATE *stats = &scene_entry(object)->parts.player;
        if (!stats->lives_or_wins)
        {
            scene_entry(object)->parts.state = 20;
            return 20;
        }
        if (players == 1)
            stats->lives_or_wins = (uint8)(stats->lives_or_wins - 1);
    }
    scene_entry(object)->parts.state = 22;
    round_state.fade_intensity = 0;
    round_state.fade_time_ms = time;
    return 22;
}

static uint32 stop_defeated_player(uint32 object, uint32 unused, uint32 time)
{
    FUNCTION_MARKER(0x800B36D0, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
    uint32 state = player_defeated(object, time);
    native_pump();
    return state;
}

static uint32 tick_sinking_player(uint32 object, uint32 unused, uint32 time)
{
    FUNCTION_MARKER(0x800B349C, "GAME.BIN");
    PLAYER_STATE *stats = &scene_entry(object)->parts.player;
    set_object_time(scene_entry(object)->node, time);
    if ((sint32)time < (sint32)stats->sink_deadline)
    {
        sint32 velocity = (sint32)(0 - (stats->sink_deadline - time) * 500) / 1000;
        stats->velocity[0] = 0;
        stats->velocity[1] = velocity;
        stats->velocity[2] = 0;
        stats->tilt_rate[1] = (uint16)((sint16)stats->tilt_rate[1] > 0 ? 832 : (uint32)-832);
        stats->tilt_rate[0] = (uint16)((sint16)stats->tilt_rate[0] > 0 ? 1728 : (uint32)-1728);
        stats->sink_step = time;
        scene_entry(object)->event.handler = tick_sinking_player;
        scene_entry(object)->event.context = 0;
        scene_entry(object)->event.due = time + 50;
        enqueue_event(&scene_entry(object)->event);
    }
    else
    {
        extinguish_actor(object);
        sint32 sound = (sint16)stats->weapon_voice;
        if (sound != -1)
        {
            sound_stop_voice(sound);
            stats->weapon_voice = (uint16)0xFFFF;
        }
        scene_entry(object)->grid_effect.order_slot = 1;
        increment_effect_counter(&scene_entry(scene_entry(object)->parts.attachments[0])->grid_effect);
        increment_effect_counter(&scene_entry(scene_entry(object)->parts.attachments[1])->grid_effect);
        stats->velocity[0] = 0;
        stats->velocity[1] = -1000;
        stats->velocity[2] = 0;
        scene_entry(object)->event.handler = stop_defeated_player;
        scene_entry(object)->event.context = 0;
        scene_entry(object)->event.due = time + 3000;
        enqueue_event(&scene_entry(object)->event);
        spawn_falling_particles(scene_entry(object)->node, 10, 300, time);
        native_pump();
    }
    if (stats->collision_time)
    {
        stats->collision_time = 0;
        release_collision_shape(scene_entry(object)->collision);
        setup_actor_collision(object, time, NULL);
    }
    uint32 shape = scene_entry(object)->collision;
    if (!collision_shape(shape)->suspended)
        suspend_collision_shape(shape);
    update_ship_attachment(object);
    position_player_surface(object);
    return apply_player_motion(object);
}

uint32 begin_player_sinking(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800B3210, "GAME.BIN");
    PLAYER_STATE *stats = &scene_entry(object)->parts.player;
    stats->collision_time = 0;
    uint32 count = game_session.player_count;
    sint32 available = (sint8)game_session.selected_count;
    if (count)
    {
        count = game_session.player_count;
        for (uint32 index = 0; index < count; ++index)
        {
            uint32 player = player_roster.objects[index];
            if (player)
            {
                uint32 state = scene_entry(player)->parts.state;
                if (state == 3 || state == 22)
                    --available;
            }
        }
    }
    if (available < 3)
    {
        count = game_session.player_count;
        for (uint32 index = 0; index < count; ++index)
        {
            if (player_roster.objects[index] == object)
                level_hud.player = (sint16)index;
        }
    }
    else
    {
        sint32 selected = level_hud.player;
        if (player_roster.objects[selected] == object)
        {
            count = game_session.player_count;
            for (uint32 index = 0; index < count; ++index)
            {
                uint32 player = player_roster.objects[index];
                if (player)
                {
                    uint32 state = scene_entry(player)->parts.state;
                    if (state != 3 && state != 22 && (uint32)selected != index)
                    {
                        level_hud.player = (sint16)index;
                        break;
                    }
                }
            }
        }
    }
    uint32 shape = scene_entry(object)->collision;
    if (!collision_shape(shape)->suspended)
        suspend_collision_shape(shape);
    if (stats->power)
    {
        stats->power_remaining = 1;
        return 1;
    }
    ACTOR_SLOT *slot = require_actor_slot(object);
    scene_entry(object)->parts.state = 3;
    slot->health = 0;
    stats->sink_deadline = time + 1000;
    stats->sink_step = time;
    uint32 random = continuous_random15();
    native_pump();
    stats->sink_angle = (uint16)random;
    random = continuous_random15();
    native_pump();
    stats->sink_rate = (uint16)((random & 0x1FFF) + 4096);
    uint32 active = (scene_entry(object)->event.link != NULL);
    scene_entry(object)->event.handler = tick_sinking_player;
    scene_entry(object)->event.context = 0;
    scene_entry(object)->event.due = time + 50;
    if (active)
        cancel_event(&scene_entry(object)->event);
    enqueue_event(&scene_entry(object)->event);
    if ((uint32)game_session.level >= 20)
        return 0;
    uint32 result = ((uint32)game_session.level >> 2) * 5 + 9;
    music.requested_track = result;
    return result;
}
