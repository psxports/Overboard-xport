#include <stdlib.h>
#include <string.h>

#include "actor_motion.h"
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
#include "psx_gpu.h"
#include "game_camera.h"
#include "archive_files.h"
#include "frame.h"
#include "results.h"
#include "native_timers.h"
#include "weapons.h"
#include "texture.h"
#include "native_cd_toc.h"
#include "background.h"
#include "actor_animation.h"
#include "actor_definitions.h"
#include "actor_lifecycle.h"
#include "contact_response.h"
#include "actor_setup.h"
#include "ship_ai.h"
#include "actor_contacts.h"
#include "actor_damage.h"
#include "particle_effects.h"
#include "actor_models.h"
#include "actor_events.h"
#include "scene_graph.h"
#include "collectibles.h"
#include "view_clipping.h"

static uint32 tick_actor_33_motion(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800A1A00, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    if (time == scene_entry(object)->last_update)
        return 3;
    if (scene_entry(object)->parts.state == 3)
    {
        if (actor_animation(object)->queue.current != 3 && (sint32)scene_node(scene_entry(object)->node)->local.y <= 0)
        {
            sound_play_at_node(1362, 128, 128, scene_entry(object)->node, time, 0);
            emit_scaled_effect_596(scene_entry(object)->node, 200, time);
            return destroy_actor_and_slot(object);
        }
    }
    else
    {
        update_actor_ai(object, time);
        apply_actor_heading_velocity(object);
        scene_entry(object)->last_update = time;
    }
    return schedule_actor_33(object, 0, time + 250);
}

uint32 schedule_actor_33(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800A19D8, "GAME.BIN");
    scene_entry(object)->event.handler = tick_actor_33_motion;
    return queue_scene_event(object, context, time);
}

uint32 apply_actor_heading_velocity(uint32 object)
{
    FUNCTION_MARKER(0x800A2BEC, "GAME.BIN");
    uint32 heading = actor_heading(object)->angle;
    MATRIX basis = heading_basis((uint16)heading);
    SCENE_VELOCITY velocity = rotate_velocity_y((SCENE_VELOCITY){.z = actor_heading(object)->speed}, heading);
    set_node_velocity(scene_entry(object)->node, velocity);
    set_node_basis(scene_entry(object)->node, &basis);
    return invalidate_object_matrix(scene_entry(object)->node);
}

static void advance_actor_model_frame(uint32 object, uint32 frames, uint32 time)
{
    FUNCTION_MARKER(0x8009231C, "GAME.BIN");
    sint32 divisor = (sint16)frames;
    if (!divisor)
        return;
    sint32 frame = (sint16)(scene_entry(object)->parts.frame + 1) % divisor;
    ACTOR_MODEL *state = actor_model(object);
    scene_entry(object)->parts.frame = (uint16)frame;
    if (frame == 0 || frame == 2)
        scene_shape(scene_entry(object)->shape)->model = state->resources[1];
    else if (frame == 1)
        scene_shape(scene_entry(object)->shape)->model = state->resources[2];
    else if (frame == 3)
        scene_shape(scene_entry(object)->shape)->model = state->resources[3];
    scene_entry(object)->parts.behavior_time = time;
}

uint32 tick_ground_attachment_motion(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800947B8, "GAME.BIN");
    if ((sint32)(time - scene_entry(object)->last_update) >= 201)
    {
        set_object_time(scene_entry(object)->node, time);
        update_actor_ai(object, time);
        update_actor_rocking(object, time);
        ACTOR_HEADING *parameters = actor_heading(object);
        apply_ship_heading(object, parameters, parameters->speed, scene_entry(object)->node);
        scene_entry(object)->last_update = time;
    }
    if ((sint32)time >= (sint32)(scene_entry(object)->parts.behavior_time + 250))
        advance_actor_model_frame(object, 4, time);
    position_ground_attachment(object, time);
    return schedule_default_actor_event(object, 0, time + scene_entry(object)->parts.update_period);
}

uint32 tick_rocking_ship(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x80094BBC, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    uint32 elapsed = time - scene_entry(object)->last_update;
    if (!elapsed)
        return 3;
    if (scene_entry(object)->parts.state == 3)
        start_actor_fall(object, time);
    else
    {
        SCENE_ENTRY *entry = scene_entry(object);
        ACTOR_HEADING *parameters = actor_heading(object);
        if (entry->parts.type == 158 && entry->shape)
        {
            // retain the wave parameters before impact damping for the render pose
            SCENE_SHAPE *shape = scene_shape(entry->shape);
            shape->beacon_time = time;
            shape->beacon_phase = entry->parts.rocking.phase;
            shape->beacon_gain = 1.0f + entry->parts.rocking.strength / 64.0f;
            shape->beacon_heading = parameters->angle;
        }
        update_actor_rocking(object, time);
        apply_ship_heading(object, parameters, parameters->speed, scene_entry(object)->node);
        schedule_default_actor_event(object, 0, time + scene_entry(object)->parts.update_period);
    }
    uint32 result = 157;
    if (scene_entry(object)->parts.type == 157)
    {
        result = scene_entry(object)->parts.timer - elapsed;
        scene_entry(object)->parts.timer = result;
        if ((sint32)result < 0)
        {
            sound_play_at_node(1081, 32, 256, scene_entry(object)->node, time, 0);
            result = scene_entry(object)->parts.timer + 2500;
            scene_entry(object)->parts.timer = result;
        }
    }
    scene_entry(object)->last_update = time;
    return result;
}

uint32 tick_trigger_rotation(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x80094EF8, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    SCENE_ENTRY *entry = scene_entry(object);
    if (time != entry->last_update)
    {
        NODE_ROTATION *rotation = entry->rotation;
        if (entry->parts.type >= 162 && entry->parts.type < 164 && rotation && entry->parts.rotation_deadline < time + 50)
        {
            MATRIX basis = identity_q14;
            append_x_rotation(&basis, entry->parts.trigger_angle);
            set_node_basis(rotation->node, &basis);
            stop_node_rotation(rotation);
        }
        entry->last_update = time;
    }
    return schedule_default_actor_event(object, 0, time + entry->parts.update_period);
}

static uint32 first_shape_child_node(uint32 object)
{
    return scene_shape(scene_shape(scene_entry(object)->shape)->child)->node;
}

static uint32 move_offset_pair(uint32 object, uint32 forward, uint32 backward, uint32 time)
{
    FUNCTION_MARKER(0x80096C14, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    set_object_time(first_shape_child_node(object), time);
    set_object_time(first_shape_child_node(scene_entry(object)->parts.attachments[0]), time);
    uint32 linked = scene_entry(object)->parts.offset_child;
    set_object_time(scene_entry(linked)->node, time);
    SCENE_POSITION snapshot = node_world_position(scene_entry(object)->node, time);
    SCENE_POSITION other = node_world_position(first_shape_child_node(object), time);
    sint32 heading = (sint16)scene_entry(object)->parts.body_heading;
    uint32 x = 0, z = 0;
    if (heading == -16384 || heading == 16384 || heading == 0 || heading == -32768)
    {
        uint32 first = heading == 0 || heading == -32768 ? snapshot.z : snapshot.x;
        uint32 second = heading == 0 || heading == -32768 ? other.z : other.x;
        sint32 distance = ((heading == -16384 || heading == -32768) ? first - second : second - first);
        uint32 speed = forward;
        if (scene_entry(object)->parts.action_mode)
        {
            if (distance >= 1001)
                speed = 0 - backward;
            else
            {
                uint32 voice = scene_entry(object)->parts.voice;
                scene_entry(object)->parts.action_mode = 0;
                sound_adjust_pitch(voice, 256);
            }
        }
        else if (distance >= 4501)
        {
            speed = 0 - backward;
            uint32 voice = scene_entry(object)->parts.voice;
            scene_entry(object)->parts.action_mode = 1;
            sound_adjust_pitch(voice, 128);
        }
        if (heading == -16384 || heading == 16384)
            x = speed;
        else
            z = speed;
    }
    scene_node(first_shape_child_node(object))->velocity.x = 0;
    sint32 speed = (sint16)x + (sint16)z;
    scene_node(first_shape_child_node(object))->velocity.z = speed;
    update_velocity_flags(first_shape_child_node(object));
    invalidate_object_matrix(first_shape_child_node(object));
    scene_node(first_shape_child_node(scene_entry(object)->parts.attachments[0]))->velocity.x = 0;
    scene_node(first_shape_child_node(scene_entry(object)->parts.attachments[0]))->velocity.z = speed;
    update_velocity_flags(first_shape_child_node(scene_entry(object)->parts.attachments[0]));
    invalidate_object_matrix(first_shape_child_node(scene_entry(object)->parts.attachments[0]));
    uint32 index = ((scene_entry(object)->parts.body_heading + 8) >> 4) * 2;
    scene_node(scene_entry(linked)->node)->velocity.x = (sint16)x * (angle_sine_q14[index / 2] >> 14);
    index = ((scene_entry(object)->parts.body_heading + 8) >> 4) * 2;
    scene_node(scene_entry(linked)->node)->velocity.z = (sint16)z * (angle_sine_q14[ANGLE_QUARTER_SAMPLES + index / 2] >> 14);
    update_velocity_flags(scene_entry(linked)->node);
    return invalidate_object_matrix(scene_entry(linked)->node);
}

uint32 tick_offset_pair(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x80096BB4, "GAME.BIN");
    if (time != scene_entry(object)->last_update)
        move_offset_pair(object, 1500, 500, time);
    uint32 result = schedule_default_actor_event(object, 0, time + scene_entry(object)->parts.update_period);
    scene_entry(object)->last_update = time;
    return result;
}

void update_actor_rocking(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800B9EB8, "GAME.BIN");
    ACTOR_ROCKING *rocking = &scene_entry(object)->parts.rocking;
    sint32 phase = (sint32)(rocking->phase + time & 0xFFF) - 2048;
    rocking->roll = phase;
    sint32 change = -1;
    if (phase >= 1025)
    {
        rocking->roll = 2048 - phase;
        if (!rocking->half_cycle && rocking->strength)
            change = 1;
    }
    else if (phase < -1024)
    {
        if (rocking->half_cycle == 1 && rocking->strength)
            change = 0;
    }
    if (change != -1)
    {
        if (scene_entry(object)->parts.type == 157)
        {
            sint32 divisor = 5 - (sint32)rocking->strength / 48;
            if (!divisor)
                native_guest_break(0x800B9EB8, 7);
            sound_play_at_node(312, 128 / divisor, 256, scene_entry(object)->node, time, 0);
        }
        rocking->half_cycle = change;
    }
    if (phase < -1024)
        rocking->roll = -2048 - rocking->roll;
    uint32 wave = rocking->phase + time & 1023;
    rocking->pitch = wave;
    uint32 result = wave < 513 ? 1 : 1024 - wave;
    if (wave >= 513)
        rocking->pitch = result;
    result = rocking->strength + 64;
    if (rocking->strength)
    {
        uint32 y = rocking->pitch * (rocking->strength + 64);
        rocking->roll = (sint32)(rocking->roll * result) / 64;
        rocking->pitch = (sint32)y / 64;
        rocking->strength -= 4;
    }
}

uint32 empty_actor_tick(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800A7D8C, "GAME.BIN");
    return 0;
}

uint32 tick_actor_159(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800A7354, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    ACTOR_PARTS *parts = &scene_entry(object)->parts;
    steer_child_to_node(object, parts->children[0].index, 65575, time);
    uint32 index = parts->children[0].index;
    parts->child_time = time;
    uint32 actor = *child_slot_at(index);
    sound_update_at_node(scene_entry(actor)->parts.voice, scene_entry(actor)->node, 255, time);
    scene_entry(object)->event.due = time + 150;
    return enqueue_event(&scene_entry(object)->event);
}

uint32 tick_rotating_actor_165(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800A7B2C, "GAME.BIN");
    NODE_ROTATION *rotation = scene_entry(object)->rotation;
    uint32 position = rotation->rate_z;
    uint32 state = scene_entry(object)->parts.state;
    if (state == 26 || state == 27)
    {
        uint32 moving = 1;
        if (state == 26)
        {
            position -= 200;
            sint32 limit = -60 * scene_entry(object)->parts.mode;
            if (limit >= (sint32)position)
            {
                position = limit;
                scene_entry(object)->parts.state = 25;
            }
        }
        else
        {
            position += 200;
            if ((sint32)position >= 0)
            {
                scene_entry(object)->parts.state = 24;
                position = 0;
                moving = 0;
            }
        }
        set_rotation_rates(rotation, 0, 0, position, moving);
    }
    uint32 result = time + 200;
    if (scene_entry(object)->parts.state - 26 < 2)
    {
        scene_entry(object)->event.due = result;
        return enqueue_event(&scene_entry(object)->event);
    }
    return result;
}

uint32 tick_vertical_model_change(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800AAA44, "GAME.BIN");
    if (scene_node(scene_entry(object)->node)->velocity.y)
        return destroy_actor_and_slot(object);
    suspend_collision_shape(scene_entry(object)->collision);
    set_object_time(scene_entry(object)->node, time);
    set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){.y = (uint32)-1000});
    set_shape_model(scene_entry(object)->shape, 3619);
    scene_entry(object)->grid_effect.order_slot = 1;
    sound_play_at_node(3620, 255, 256, scene_entry(object)->node, time, 0);
    SCENE_POSITION world_position = node_world_position(scene_entry(object)->node, time);
    actor_schedule.shared_spawn.position = world_position;
    const ACTOR_PLACEMENT *row = actor_placement(object);
    uint32 value = row->mode;
    actor_schedule.shared_spawn.position.y = -1000;
    actor_schedule.shared_spawn.group = (uint16)-11824;
    actor_schedule.shared_spawn.type = value;
    actor_spawn(&actor_schedule.shared_spawn);
    scene_entry(object)->event.due = time + 1000;
    return enqueue_event(&scene_entry(object)->event);
}

static uint32 follow_rotating_actor(uint32 object, uint32 linked, uint32 elapsed, uint32 time)
{
    FUNCTION_MARKER(0x80097228, "GAME.BIN");
    uint32 angle = scene_entry(object)->parts.body_heading + 16384;
    SCENE_POSITION origin = node_world_position(scene_entry(object)->node, time);
    uint32 index = ((angle & 65535) + 8) >> 4;
    uint32 x = origin.x + ((375 * angle_sine_q14[index]) >> 11);
    uint32 z = origin.z + ((375 * angle_sine_q14[ANGLE_QUARTER_SAMPLES + index]) >> 11);
    SCENE_POSITION current = node_world_position(scene_entry(linked)->node, time);
    uint32 delta[3] = {x - current.x, 0 - current.y, z - current.z};
    sint32 divisor = elapsed;
    uint32 speed[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 numerator = delta[axis] << 8;
        if (!divisor)
            native_guest_break(0x80097228, 7);
        if (divisor == -1 && numerator == INT32_MIN)
            native_guest_break(0x80097228, 6);
        speed[axis] = numerator / divisor;
    }
    return set_node_velocity(scene_entry(linked)->node, (SCENE_VELOCITY){speed[0], speed[1], speed[2]});
}

static uint32 increase_player_drift(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x80097400, "GAME.BIN");
    if (!scene_entry(object)->parts.mode)
        return 0;
    SCENE_POSITION snapshot = node_world_position(scene_entry(player_roster.objects[0])->node, time);
    if ((sint32)snapshot.y < 100)
        scene_entry(object)->parts.mode = 0;
    PLAYER_STATE *stats = &scene_entry(player_roster.objects[0])->parts.player;
    uint32 value = stats->drift_rate + 1400;
    stats->drift_rate = (uint16)value;
    if ((sint16)value >= 461)
        stats->drift_rate = (uint16)460;
    value = stats->drift + 3360;
    stats->drift = (uint16)value;
    if ((sint16)value >= 18433)
        stats->drift = (uint16)18432;
    return 18432;
}

static uint32 turn_cycle_phase(uint32 duration, uint32 time)
{
    FUNCTION_MARKER(0x800A59D8, "GAME.BIN");
    sint32 divisor = duration * 2 + 6000;
    if (!divisor)
        native_guest_break(0x800A59D8, 7);
    if (divisor == -1 && time == 0x80000000)
        native_guest_break(0x800A59D8, 6);
    sint32 phase = (sint32)time % divisor;
    if (phase < (sint32)duration)
        return 0;
    if (phase < (sint32)(duration + 1000))
        return 2;
    if (phase < (sint32)(duration + 3000))
        return 4;
    if (phase < (sint32)(duration * 2 + 3000))
        return 1;
    if (phase < (sint32)(duration * 2 + 4000))
        return 3;
    return phase < (sint32)(duration * 2 + 6000) ? 5 : 0;
}

uint32 tick_rotating_follower(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x80097064, "GAME.BIN");
    uint32 elapsed = time - scene_entry(object)->last_update;
    if (elapsed)
    {
        set_object_time(scene_entry(object)->node, time);
        uint32 linked = scene_entry(object)->parts.offset_child;
        set_object_time(scene_entry(linked)->node, time);
        sint32 state = (sint16)turn_cycle_phase(scene_entry(object)->parts.timer, time);
        scene_entry(object)->parts.state = state;
        if (state >= 0 && state <= 3)
            update_actor_speed_if_ready(object, state >= 2, time);
        follow_rotating_actor(object, linked, elapsed, time);
        MATRIX orientation = heading_basis(scene_entry(object)->parts.body_heading);
        store_node_basis(scene_entry(object)->node, &orientation);
        scene_entry(object)->parts.body_heading = (uint16)(scene_entry(object)->parts.body_heading + 14 * elapsed);
        invalidate_object_matrix(scene_entry(object)->node);
        invalidate_object_matrix(scene_entry(object)->node);
        invalidate_object_matrix(scene_entry(linked)->node);
        if (scene_shape(scene_entry(object)->shape)->child)
        {
            MATRIX basis = heading_basis((uint16)(sint16)scene_entry(object)->parts.body_heading);
            set_node_basis(scene_shape(scene_shape(scene_entry(object)->shape)->child)->node, &basis);
            invalidate_object_matrix(scene_shape(scene_shape(scene_entry(object)->shape)->child)->node);
        }
        increase_player_drift(object, time);
    }
    uint32 result = schedule_default_actor_event(object, 0, time + scene_entry(object)->parts.update_period);
    scene_entry(object)->last_update = time;
    return result;
}

static uint32 update_child_motion(uint32 object, SCENE_VELOCITY velocity, uint32 mode, uint32 time)
{
    FUNCTION_MARKER(0x800A58D8, "GAME.BIN");
    set_object_time(scene_entry(scene_entry(object)->parts.attachments[0])->node, time);
    set_node_velocity(scene_entry(scene_entry(object)->parts.attachments[0])->node, velocity);
    if (!(sint16)mode)
    {
        MATRIX basis = node_local_basis(scene_entry(object)->node);
        rotate_basis(&basis, ROTATE_Y, (uint16)(40 * time));
        set_node_basis(scene_entry(scene_entry(object)->parts.attachments[0])->node, &basis);
    }
    else if ((sint16)mode == 1)
    {
        MATRIX basis = node_local_basis(scene_entry(object)->node);
        set_node_basis(scene_entry(scene_entry(object)->parts.attachments[0])->node, &basis);
    }
    return invalidate_object_matrix(scene_entry(scene_entry(object)->parts.attachments[0])->node);
}

static uint32 step_actor_turn(uint32 object, uint32 angle, uint32 mode, uint32 time)
{
    FUNCTION_MARKER(0x800A5A7C, "GAME.BIN");
    ACTOR_HEADING *parameters = actor_heading(object);
    sint32 current = (sint16)parameters->angle;
    if (current != (sint16)angle)
    {
        const ACTOR_MOTION *state = actor_model(object)->motion;
        uint32 step = state->turn_rate * (time - scene_entry(object)->last_update);
        sint32 difference = (sint16)(current - angle);
        if (difference < 0)
            difference = -difference;
        if (!(sint16)mode)
            step = 0 - step;
        while ((sint16)step >= difference)
        {
            step = (sint16)step / 2;
            if (!step)
                return (uint32)(sint16)actor_heading(object)->angle;
        }
        parameters->angle = current + step;
    }
    return (uint32)(sint16)actor_heading(object)->angle;
}

uint32 tick_turn_cycle_attack(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800A56C8, "GAME.BIN");
    if (time != scene_entry(object)->last_update)
    {
        set_object_time(scene_entry(object)->node, time);
        PLAYER_STATE *stats = &scene_entry(player_roster.objects[0])->parts.player;
        if (stats->power != 3 && !(sint16)stats->passage_active)
        {
            actor_measure_target(object, &player_target, time);
            if (player_target.distance < 3500 && (sint32)player_target.y < 100)
                damage_actor(player_roster.objects[0], 8, UINT32_MAX);
        }
        sint32 state = (sint16)turn_cycle_phase(scene_entry(object)->parts.timer, time);
        scene_entry(object)->parts.state = state;
        if (state >= 0 && state <= 3)
            update_actor_speed_if_ready(object, state >= 2, time);
        else if (state == 4 || state == 5)
            step_actor_turn(object, (sint16)(scene_entry(object)->parts.body_heading + (state == 4 ? 32768 : 0)), 1, time);
        uint32 heading = actor_heading(object)->angle;
        MATRIX orientation = heading_basis((uint16)heading);
        store_node_basis(scene_entry(object)->node, &orientation);
        SCENE_VELOCITY velocity = rotate_velocity_y((SCENE_VELOCITY){.z = actor_heading(object)->speed}, heading);
        set_node_velocity(scene_entry(object)->node, velocity);
        invalidate_object_matrix(scene_entry(object)->node);
        update_child_motion(object, velocity, 0, time);
        invalidate_object_matrix(scene_entry(object)->node);
    }
    uint32 interval = scene_entry(object)->parts.update_period;
    scene_entry(object)->last_update = time;
    return schedule_default_actor_event(object, 0, time + interval);
}

uint32 tick_random_displacement(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800BC0A8, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    uint32 result = scene_entry(object)->last_update;
    if (result == time)
        return result;
    uint32 player = player_roster.primary;
    if (player)
    {
        SCENE_POSITION snapshot = node_world_position(scene_entry(player)->node, time);
        SCENE_POSITION other = node_world_position(scene_entry(object)->node, time);
        sint32 delta = other.x - snapshot.x;
        if (delta >= 20001)
        {
            other.x = snapshot.x - 20000;
            uint32 random = continuous_random15();
            other.z = snapshot.z + 16384 - random;
        }
        else if (delta < -20000)
        {
            other.x = snapshot.x + 20000;
            uint32 random = continuous_random15();
            other.z = snapshot.z - 16384 + random;
        }
        delta = other.z - snapshot.z;
        if (delta >= 20001)
        {
            other.z = snapshot.z - 20000;
            uint32 random = continuous_random15();
            other.x = snapshot.x + 16384 - random;
        }
        else if (delta < -20000)
        {
            other.z = snapshot.z + 20000;
            uint32 random = continuous_random15();
            other.x = snapshot.x - 16384 + random;
        }
        set_node_position(scene_entry(object)->node, other, time);
    }
    return schedule_default_actor_event(object, 0, time + scene_entry(object)->parts.update_period);
}

uint32 tick_scaling_actor(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800BC208, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    uint32 result = scene_entry(object)->last_update;
    if (result == time)
        return result;
    uint32 player = player_roster.primary;
    if (player)
    {
        ACTOR_PARTS *parts = &scene_entry(object)->parts;
        SCENE_POSITION snapshot = node_world_position(scene_entry(player)->node, time);
        SCENE_POSITION other = node_world_position(scene_entry(object)->node, time);
        POLAR_VECTOR polar = vector_polar(snapshot.z - other.z, snapshot.x - other.x);
        uint32 state = scene_entry(object)->parts.state;
        if (state == 35 && parts->scale_step == 1)
        {
            destroy_actor_and_slot(object);
            return 1;
        }
        if (state == 34 && parts->scale_step == 16)
        {
            scene_entry(object)->parts.state = 36;
            scene_entry(object)->parts.update_period = (sint16)500;
        }
        else if (state == 34 || state == 35)
        {
            sint32 step = (sint16)(parts->scale_step + (state == 34 ? 1 : -1));
            sint32 product = step * parts->full_scale;
            parts->scale_step = (sint16)step;
            if (product < 0)
                product += 15;
            set_shape_scale(scene_entry(object)->shape, (sint32)((uint32)product << 12) >> 16);
        }
        else if (state == 36 && polar.distance < 7500)
            fire_weapon(object, 0, 0, time);
    }
    return schedule_default_actor_event(object, 0, time + scene_entry(object)->parts.update_period);
}

uint32 tick_mobile_actor(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800AFA94, "GAME.BIN");
    uint32 elapsed = time - scene_entry(object)->last_update;
    sint32 destroy = 0;
    if (elapsed)
    {
        set_object_time(scene_entry(object)->node, time);
        uint32 rotation_node = scene_entry(object)->node;
        if (scene_entry(object)->parts.type == 12)
            seek_actor_pickup(object, time);
        else
            update_actor_ai(object, time);
        MATRIX basis = identity_q14;
        rotate_basis(&basis, ROTATE_X, scene_entry(object)->parts.roll);
        store_node_basis(rotation_node, &basis);
        append_y_rotation(&basis, actor_heading(object)->angle);
        uint32 speed = actor_heading(object)->speed;
        if ((sint16)scene_entry(object)->parts.roll)
        {
            uint32 index = ((scene_entry(object)->parts.roll + 8) >> 4) * 2;
            speed = (sint32)(speed * (3 * angle_sine_q14[ANGLE_QUARTER_SAMPLES + index / 2])) >> 14;
        }
        SCENE_VELOCITY velocity = rotate_translation_q14((SCENE_VECTOR){.z = speed}, &basis);
        set_node_velocity(scene_entry(object)->node, velocity);
        set_node_basis(scene_entry(object)->node, &basis);
        invalidate_object_matrix(scene_entry(object)->node);
        uint32 type = scene_entry(object)->parts.type;
        if (type == 12)
            advance_actor_model_frame(object, 4, time);
        else if (type == 7)
        {
            SCALE_PULSE *pulse = &scene_entry(object)->parts.pulse;
            if (pulse->active)
            {
                if ((sint32)pulse->deadline < (sint32)time)
                    destroy = 1;
                else
                {
                    uint32 value = 256;
                    if ((sint16)pulse->scale == 256)
                    {
                        value = pulse->peak + 2;
                        pulse->peak = (uint16)value;
                    }
                    pulse->scale = (uint16)value;
                    set_shape_scale(scene_entry(object)->shape, (sint16)pulse->scale);
                }
            }
        }
        else if (type == 8)
        {
            uint32 distance = scene_entry(object)->parts.ai.player_distance;
            if (distance)
            {
                const ACTOR_PLACEMENT *row = actor_placement(object);
                if ((uint32)row->group != 0xD1D0 && (distance < 10000 || scene_entry(object)->grid_effect.order_slot == 6))
                {
                    if (scene_entry(object)->grid_effect.order_slot == 1)
                    {
                        emit_scaled_effect_596(scene_entry(object)->node, 200, time);
                        scene_shape(scene_entry(object)->shape)->model = 3029;
                    }
                    scene_entry(object)->grid_effect.order_slot = 6;
                    scene_entry(object)->parts.update_period = (sint16)50;
                    uint32 rotation = scene_entry(object)->parts.roll + elapsed * 100;
                    uint32 phase = scene_entry(object)->parts.timer + elapsed;
                    scene_entry(object)->parts.roll = (uint16)rotation;
                    scene_entry(object)->parts.timer = phase;
                    if ((sint32)phase >= 2001)
                    {
                        scene_entry(object)->parts.timer = 0;
                        emit_scaled_effect_596(scene_entry(object)->node, 200, time);
                        scene_shape(scene_entry(object)->shape)->model = 3030;
                        GRID_EFFECT *effect = &scene_entry(object)->grid_effect;
                        scene_entry(object)->parts.roll = 0;
                        effect->order_slot = 1;
                        scene_entry(object)->parts.update_period = (sint16)150;
                    }
                    else if ((sint32)phase % 4 >= 500 - scene_entry(object)->parts.update_period)
                        emit_scaled_effect_596(scene_entry(object)->node, 200, time);
                }
                ACTOR_AI *ai = &scene_entry(object)->parts.ai;
                if (ai->player_distance < 1000 || (sint32)scene_entry(object)->parts.behavior_time < (sint32)time)
                    destroy = 1;
            }
        }
        if (destroy)
        {
            scene_entry(object)->parts.ai.near_range = 75000;
            attack_in_range(object, time);
            destroy_actor_and_slot(object);
        }
    }
    if (destroy)
        return 1;
    uint32 result = schedule_default_actor_event(object, 0, time + scene_entry(object)->parts.update_period);
    scene_entry(object)->last_update = time;
    return result;
}

uint32 adjust_motion_pitch(uint32 node, uint32 voice, uint32 pitch, uint32 time)
{
    FUNCTION_MARKER(0x80011F24, "SLES_008.65");
    SCENE_POSITION *position = world_position_ref(scene_node(node), time);
    uint32 listener = game_camera.target_object, velocity[3];
    if (game_camera.flags == 64)
    {
        velocity[0] = 0;
        velocity[1] = 0;
        velocity[2] = 0;
    }
    else
    {
        uint32 listener_node = scene_entry(listener)->node;
        for (uint32 i = 0; i < 3; ++i)
        {
            velocity[i] = scene_node(listener_node)->velocity.axis[i];
        }
    }
    uint32 relative[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        relative[i] = ((sint32)scene_node(node)->velocity.axis[i] >> 2) - ((sint32)velocity[i] >> 2);
    }
    SCENE_POSITION *listener_position = local_position_ref(scene_node(scene_entry(listener)->node), time);
    uint32 separation[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        separation[i] = listener_position->axis[i] - position->axis[i];
    }
    sint32 adjustment = 0;
    if (relative[0] | relative[1] | relative[2])
    {
        uint32 norm = relative[0] * relative[0] + relative[1] * relative[1] + relative[2] * relative[2];
        sint32 dot = relative[0] * separation[0] + relative[1] * separation[1] + relative[2] * separation[2];
        if ((sint32)norm > 0x800000)
            norm = 0x800000;
        else if ((sint32)norm < -0x800000)
            norm = 0xFF800000;
        uint32 product = norm * 36;
        if (dot > 0)
            adjustment = (sint32)product / 0x800000;
        else if (dot < 0)
            adjustment = (sint32)(0 - product) / 0x800000;
    }
    return sound_adjust_pitch(voice, pitch + adjustment);
}

uint32 shrink_scaling_actor(uint32 object)
{
    FUNCTION_MARKER(0x800BC3C4, "GAME.BIN");
    scene_entry(object)->parts.state = 35;
    scene_entry(object)->parts.update_period = (sint16)50;
    return 50;
}

uint32 clear_actor_flag_8(ACTOR_SLOT *actor)
{
    FUNCTION_MARKER(0x800C191C, "GAME.BIN");
    uint32 flags = actor->placement.flags & 0xF7;
    actor->placement.flags = (uint8)flags;
    return flags;
}

uint32 set_actor_flag_8(ACTOR_SLOT *actor)
{
    FUNCTION_MARKER(0x800C1930, "GAME.BIN");
    uint32 flags = actor->placement.flags | 8;
    actor->placement.flags = (uint8)flags;
    return flags;
}

uint32 actor_has_flag_8(ACTOR_SLOT *actor)
{
    FUNCTION_MARKER(0x800C1944, "GAME.BIN");
    return ((uint32)actor->placement.flags & 8) != 0;
}

void set_rotation_rates(NODE_ROTATION *rotation, uint32 x, uint32 y, uint32 z, uint32 enabled)
{
    FUNCTION_MARKER(0x800A9E30, "GAME.BIN");
    rotation->rate_x = x;
    rotation->rate_y = y;
    rotation->rate_z = z;
    rotation->enabled = enabled;
}

static uint32 finish_falling_actor(uint32 object, uint32 unused, uint32 time)
{
    FUNCTION_MARKER(0x80094D6C, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    return destroy_actor_and_slot(object);
}

static uint32 finish_sinking_actor(uint32 object, uint32 unused, uint32 time)
{
    FUNCTION_MARKER(0x800AFF34, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    return destroy_actor_and_slot(object);
}

uint32 set_actor_165_trigger(uint32 object, uint32 enabled, uint32 time)
{
    FUNCTION_MARKER(0x800A7AA8, "GAME.BIN");
    uint32 state = scene_entry(object)->parts.state;
    uint32 result;
    if (!enabled)
    {
        if (state == 24)
            return 25;
        if (state == 25)
        {
            scene_entry(object)->event.due = time + 200;
            enqueue_event(&scene_entry(object)->event);
            native_pump();
        }
        result = 27;
    }
    else
    {
        if (state == 25)
            return 24;
        if (state == 24)
        {
            scene_entry(object)->event.due = time + 200;
            enqueue_event(&scene_entry(object)->event);
            native_pump();
        }
        result = 26;
    }
    scene_entry(object)->parts.state = result;
    return result;
}

uint32 start_actor_sinking(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800AFE94, "GAME.BIN");
    uint32 result = scene_entry(object)->parts.state;
    if (result == 3)
        return result;
    uint32 node = scene_entry(object)->node;
    scene_entry(object)->parts.state = 3;
    set_object_time(node, time);
    set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){.y = (uint32)-1000});
    suspend_collision_shape(scene_entry(object)->collision);
    if ((scene_entry(object)->event.link != NULL))
        cancel_event(&scene_entry(object)->event);
    scene_entry(object)->event.handler = finish_sinking_actor;
    scene_entry(object)->event.context = 0;
    scene_entry(object)->event.due = time + 2000;
    uint32 queued = enqueue_event(&scene_entry(object)->event);
    native_pump();
    return queued;
}

uint32 start_actor_fall(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x80094CC0, "GAME.BIN");
    suspend_collision_shape(scene_entry(object)->collision);
    set_object_time(scene_entry(object)->node, time);
    set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){.y = (uint32)-500});
    scene_entry(object)->event.handler = finish_falling_actor;
    scene_entry(object)->event.context = 0;
    scene_entry(object)->event.due = time + 2000;
    enqueue_event(&scene_entry(object)->event);
    native_pump();
    SCENE_POSITION *position = world_position_ref(scene_node(scene_entry(object)->node), time);
    position->y = 0xFFFFFFFF;
    invalidate_object_matrix(scene_entry(object)->node);
    uint32 particles = spawn_falling_particles(scene_entry(object)->node, 10, 200, time);
    native_pump();
    return particles;
}

uint32 apply_ship_heading(uint32 object, const ACTOR_HEADING *angles, uint32 distance, uint32 node)
{
    FUNCTION_MARKER(0x800BA108, "GAME.BIN");
    const ACTOR_ROCKING *rocking = &scene_entry(object)->parts.rocking;
    MATRIX basis = roll_basis((uint16)rocking->roll);
    append_y_rotation(&basis, angles->angle);
    SCENE_VELOCITY velocity = rotate_translation_q14((SCENE_VECTOR){.z = distance}, &basis);
    append_x_rotation(&basis, (uint16)(0 - rocking->pitch));
    set_node_basis(node, &basis);
    invalidate_object_matrix(node);
    return set_node_velocity(node, velocity);
}

uint32 set_actor_travel_time(ACTOR_PLACEMENT *record, ACTOR_PARTS *parts)
{
    FUNCTION_MARKER(0x800C0CF4, "GAME.BIN");
    const ACTOR_DEFINITION *handle = actor_definition(parts->type, 0);
    uint32 distance = record->mode * 2500;
    sint32 divisor = (sint16)handle->model->motion->speed;
    if (!distance)
        distance = 7500;
    sint32 numerator = distance * 1000;
    if (!divisor)
        return native_missing_value(0x800C0CF4, "BREAK 7 signed division by zero");
    if (divisor == -1 && numerator == INT32_MIN)
        return native_missing_value(0x800C0CF4, "BREAK 6 signed division overflow");
    uint32 result = numerator / divisor / 4;
    parts->timer = result;
    return result;
}

uint32 launch_toward_player(uint32 object, uint32 spread, uint32 time)
{
    FUNCTION_MARKER(0x80091F3C, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    SCENE_POSITION player = node_world_position(scene_entry(player_roster.objects[0])->node, time);
    steering_target.x = player.x;
    steering_target.y = player.y;
    steering_target.z = player.z;
    actor_measure_target(object, &steering_target, time);
    if (spread)
    {
        uint32 random = scene_random15();
        native_pump();
        if (spread == 0xFFFFFFFF && random == 0x80000000)
            return native_missing_value(0x80091F3C, "BREAK 6 signed remainder overflow");
        steering_target.angle = (uint16)(steering_target.angle + (uint32)((sint32)random % (sint32)spread) - ((uint32)((sint32)(spread + (spread >> 31)) >> 1)));
    }
    MATRIX basis = heading_basis(steering_target.angle);
    ACTOR_HEADING *state = actor_heading(object);
    state->angle = steering_target.angle;
    SCENE_VELOCITY velocity = rotate_velocity_y((SCENE_VELOCITY){.z = 600}, steering_target.angle);
    set_node_velocity(scene_entry(object)->node, velocity);
    set_node_basis(scene_entry(object)->node, &basis);
    return invalidate_object_matrix(scene_entry(object)->node);
}

uint32 resize_actor_224(uint32 object, uint32 scale, uint32 time)
{
    FUNCTION_MARKER(0x8009E750, "GAME.BIN");
    uint32 narrow = (sint32)(sint16)scale;
    set_shape_scale(scene_entry(object)->shape, narrow);
    native_pump();
    uint32 child = scene_entry(object)->parts.attachments[0];
    if (child)
    {
        set_shape_scale(scene_entry(child)->shape, narrow);
        native_pump();
    }
    sint32 first_size = (sint32)(scale * 1300) / 256;
    sint32 second_size = (sint32)((((uint32)((sint32)(scale + (scale >> 31)) >> 1)) + 128) * 5200) / 256;
    COLLISION_SETUP geometry;
    set_collision_extents(&geometry, first_size, second_size);
    apply_collision_preset(object, &geometry, &preset_type_224);
    uint32 descriptor = scene_shape(scene_entry(object)->shape)->node_id;
    geometry.callback = contact_type_224;
    geometry.node_id = descriptor;
    release_collision_shape(scene_entry(object)->collision);
    geometry.identifier = 0;
    uint32 shape = create_collision_shape(object, &geometry, time);
    scene_entry(object)->collision = shape;
    TERRAIN_SETUP effect = {.node_id = 0x10000001, .callback = bounce_terrain_contact};
    apply_terrain_preset(object, &effect, &terrain_bounce);
    uint32 size = (sint32)(scale * 800) / 256;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        effect.bounds.radius[axis] = size;
    }
    release_terrain_collider(scene_entry(object)->terrain);
    uint32 result = create_terrain_collider(object, &effect, time);
    scene_entry(object)->terrain = result;
    return result;
}

void init_actor_rocking(ACTOR_ROCKING *rocking)
{
    FUNCTION_MARKER(0x800B9E84, "GAME.BIN");
    uint32 phase = randPSX();
    native_pump();
    rocking->phase = phase;
}

void init_heading_state(ACTOR_HEADING *slot, ACTOR_PLACEMENT *descriptor, uint32 context)
{
    FUNCTION_MARKER(0x80097524, "GAME.BIN");
    *slot = (ACTOR_HEADING){.resume_time = context, .angle = descriptor ? descriptor->heading : 0};
}

const ACTOR_HEADING *grid_heading;

uint32 tick_air_actor(uint32 object, uint32 command, uint32 time)
{
    FUNCTION_MARKER(0x80090CB4, "GAME.BIN");
    if (scene_entry(object)->parts.state == 1)
        goto position_attachment;
    set_object_time(scene_entry(object)->node, time);
    uint32 child = scene_entry(object)->parts.attachments[0];
    if (child != 0)
        set_object_time(scene_entry(child)->node, time);
    uint32 previous_time = scene_entry(object)->last_update;
    uint32 elapsed = time - previous_time;
    if (elapsed == 0)
        goto position_attachment;
    uint32 type = scene_entry(object)->parts.type;
    if (type == 150 || type == 151)
    {
        uint32 model = scene_entry(object)->node;
        uint32 height = scene_node(model)->velocity.y;
        if (height != 0)
        {
            scene_node(model)->velocity.y = height - 3 * elapsed;
            update_velocity_flags(scene_entry(object)->node);
            invalidate_object_matrix(scene_entry(object)->node);
            goto finish;
        }
        if (scene_node(model)->world.y != 0)
        {
            ACTOR_MODEL *descriptor = actor_model(object);
            uint8 saved = descriptor->point_count[0];
            descriptor->point_count[0] = 0;
            equip_weapon_preset(actor_weapon(object), 8);
            native_pump();
            advance_firing_point(0, actor_weapon(object), descriptor->point_count[0], time);
            native_pump();
            uint32 ready = firing_point_ready(0, actor_weapon(object), time);
            native_pump();
            if (ready)
            {
                fire_weapon(object, 0, 0, time);
                native_pump();
            }
            descriptor->point_count[0] = saved;
        }
        {
            uint32 call_result = destroy_actor_and_slot(object);
            native_pump();
            return call_result;
        }
    }
    if (type != 3 && type != 4 && type != 156)
        goto finish;

    SCENE_POSITION position;
    MATRIX basis;
    if (type == 3 || type == 4)
    {
        if (type == 3)
        {
            update_actor_ai(object, time);
            native_pump();
        }
        else
        {
            actor_measure_target(object, &player_target, time);
            native_pump();
            update_actor_speed_if_ready(object, 0, time);
            native_pump();
            actor_turn_to_target(object, &player_target, 0, time);
            native_pump();
        }
        uint32 heading = actor_heading(object)->angle;
        basis = heading_basis((uint16)heading);
        SCENE_VELOCITY velocity = rotate_velocity_y((SCENE_VELOCITY){.z = actor_heading(object)->speed}, heading);
        set_node_velocity(scene_entry(object)->node, velocity);
        set_node_basis(scene_entry(object)->node, &basis);
        invalidate_object_matrix(scene_entry(object)->node);
        if (type == 4)
        {
            attack_in_range(object, time);
            native_pump();
        }
    }
    else
    {
        uint32 state = scene_entry(object)->parts.state;
        PICKUP_TRACKER *tracker = &scene_entry(object)->parts.tracker;
        if (state == 0)
        {
            scene_entry(object)->parts.update_period = (sint16)50;
            set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
            child = scene_entry(object)->parts.attachments[0];
            if (child != 0)
                set_node_velocity(scene_entry(child)->node, (SCENE_VELOCITY){0});
            sample_player_position(object, time);
            native_pump();
            if ((sint16)tracker->stationary_samples == 0 || (sint16)tracker->pickup_count >= 3)
                tracker->flags = (uint16)(tracker->flags | 1);
            if ((tracker->flags & 1u) != 0 && tracker->pickup == 0)
            {
                uint32 material = scene_shape(scene_shape(scene_entry(object)->shape)->child)->child;
                scene_shape(material)->model = 163;
                sound_stop_voice(tracker->voice);
                tracker->voice = -1;
                uint32 angle = scene_random15();
                native_pump();
                uint32 offset = 2 * (((angle & 0xFFFF) + 8) >> 4);
                sint32 sine = angle_sine_q14[offset / 2];
                SCENE_VELOCITY velocity = {(uint32)((-5000 * sine) >> 14), 0, (uint32)((-5000 * angle_sine_q14[ANGLE_QUARTER_SAMPLES + offset / 2]) >> 14)};
                set_node_velocity(scene_entry(object)->node, velocity);
                child = scene_entry(object)->parts.attachments[0];
                if (child != 0)
                    set_node_velocity(scene_entry(child)->node, velocity);
                scene_entry(object)->parts.update_period = (sint16)1638;
                scene_entry(object)->parts.state = 31;
                tracker->stationary_samples = 0xFFFF;
                tracker->flags = 0xFFFE;
            }
            else
            {
                uint32 material = scene_shape(scene_shape(scene_entry(object)->shape)->child)->child;
                scene_shape(material)->model = 1479;
                if (tracker->voice == -1)
                    tracker->voice = (sint16)sound_play_resource(1476, 128, 15, 15, 256, 2, 1);
                if (tracker->pickup != 0)
                {
                    uint32 spawned = tracker->pickup;
                    set_object_time(scene_entry(spawned)->node, time);
                    if ((sint32)node_world_position(scene_entry(spawned)->node, time).y >= 6001)
                    {
                        destroy_actor_and_slot(spawned);
                        native_pump();
                        tracker->pickup = 0;
                    }
                }
                else if ((tracker->flags & 1u) == 0)
                {
                    uint32 player = player_roster.objects[0];
                    ACTOR_SLOT *player_slot = require_actor_slot(player);
                    player_slot->placement.action = 17;
                    uint32 spawned = spawn_actor_pickup(player_roster.objects[0], time);
                    native_pump();
                    if (spawned)
                    {
                        tracker->pickup = spawned;
                        scene_node(scene_entry(spawned)->node)->velocity.x = 0;
                        scene_node(scene_entry(spawned)->node)->velocity.y = 700;
                        scene_node(scene_entry(spawned)->node)->velocity.z = 0;
                        uint32 model = scene_entry(spawned)->node;
                        scene_entry(spawned)->parts.state = 9;
                        update_velocity_flags(model);
                        /* Incoming time is unused by the real one-argument helper */
                        suspend_collision_shape(scene_entry(spawned)->collision);
                        sound_play_at_node(31, 144, 256, scene_entry(object)->node, time, 0);
                        native_pump();
                        tracker->pickup_count = (uint16)(tracker->pickup_count + 1);
                    }
                }
            }
        }
        else if (state == 31)
        {
            scene_entry(object)->parts.update_period = (sint16)30000;
            SCENE_VELOCITY current_velocity = node_velocity(scene_entry(object)->node);
            native_pump();
            if ((current_velocity.x | current_velocity.z) != 0)
            {
                set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
                child = scene_entry(object)->parts.attachments[0];
                if (child != 0)
                    set_node_velocity(scene_entry(child)->node, (SCENE_VELOCITY){0});
                increment_effect_counter(&scene_entry(object)->grid_effect);
                child = scene_entry(object)->parts.attachments[0];
                if (child != 0)
                    increment_effect_counter(&scene_entry(child)->grid_effect);
                sound_stop_voice(scene_entry(object)->parts.voice);
                scene_entry(object)->parts.voice = -1;
            }
            sample_player_position(object, time);
            native_pump();
            if ((sint16)tracker->stationary_samples >= 20 || (sint32)(time - scene_entry(object)->parts.timer) > 600000)
            {
                GRID_EFFECT *effect = &scene_entry(object)->grid_effect;
                scene_entry(object)->parts.timer = time;
                decrement_effect_counter(effect);
                native_pump();
                child = scene_entry(object)->parts.attachments[0];
                if (child != 0)
                {
                    decrement_effect_counter(&scene_entry(child)->grid_effect);
                    native_pump();
                }
                uint32 material = scene_shape(scene_shape(scene_entry(object)->shape)->child)->child;
                scene_shape(material)->model = 163;
                sound_stop_voice(tracker->voice);
                tracker->voice = -1;
                uint32 angle = scene_random15();
                native_pump();
                uint32 py = player_target.y;
                uint32 pz = player_target.z;
                position.x = player_target.x;
                position.y = py;
                position.z = pz;
                uint32 offset = 2 * (((angle & 0xFFFF) + 8) >> 4);
                sint32 sine = angle_sine_q14[offset / 2];
                position.y = 6500;
                position.x += (uint32)((32000 * sine) >> 14);
                position.z += (32000 * angle_sine_q14[ANGLE_QUARTER_SAMPLES + offset / 2]) >> 14;
                set_node_position(scene_entry(object)->node, position, time);
                sine = angle_sine_q14[offset / 2];
                SCENE_VELOCITY velocity = {(uint32)((-5000 * sine) >> 14), 0, (uint32)((-5000 * angle_sine_q14[ANGLE_QUARTER_SAMPLES + offset / 2]) >> 14)};
                set_node_velocity(scene_entry(object)->node, velocity);
                child = scene_entry(object)->parts.attachments[0];
                if (child != 0)
                    set_node_velocity(scene_entry(child)->node, velocity);
                scene_entry(object)->parts.update_period = (sint16)1638;
                scene_entry(object)->parts.state = 0;
                tracker->stationary_samples = 0;
                tracker->pickup_count = 0;
                uint32 sound = sound_play_at_node(1475, 0, 256, scene_entry(object)->node, time, 1);
                native_pump();
                scene_entry(object)->parts.voice = (sint16)((uint16)sound);
                scene_entry(object)->parts.volume = 255;
            }
        }
        basis = heading_basis((uint16)(0 - 4 * time));
        set_node_basis(scene_entry(object)->node, &basis);
        invalidate_object_matrix(scene_entry(object)->node);
        if (scene_shape(scene_entry(object)->shape)->child != 0)
        {
            basis = heading_basis((uint16)(3 * time));
            set_node_basis(scene_shape(scene_shape(scene_entry(object)->shape)->child)->node, &basis);
            invalidate_object_matrix(scene_shape(scene_shape(scene_entry(object)->shape)->child)->node);
        }
        if (scene_shape(scene_shape(scene_entry(object)->shape)->child)->child != 0)
        {
            basis = heading_basis((uint16)(20 * time));
            set_node_basis(scene_shape(scene_shape(scene_shape(scene_entry(object)->shape)->child)->child)->node, &basis);
            invalidate_object_matrix(scene_shape(scene_shape(scene_shape(scene_entry(object)->shape)->child)->child)->node);
        }
    }
finish:
    schedule_default_actor_event(object, 0, time + scene_entry(object)->parts.update_period);
    scene_entry(object)->last_update = time;
position_attachment:
{
    uint32 result = position_ground_attachment(object, time);
    native_pump();
    return result;
}
}
