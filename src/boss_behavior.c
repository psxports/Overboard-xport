#include <string.h>

#include "boss_behavior.h"
#include "session.h"
#include "native_heap.h"
#include "collision_slots.h"
#include "sound.h"
#include "scene_matrices.h"
#include "actor_slots.h"
#include "fixed_angles.h"
#include "navigation.h"
#include "profiler.h"
#include "psx.h"
#include "actors.h"
#include "heap_blocks.h"
#include "xport.h"
#include "sprite_packets.h"
#include "native_runtime.h"
#include "world_grid.h"
#include "psx_gpu.h"
#include "background.h"
#include "native_cd_toc.h"
#include "frame.h"
#include "texture.h"
#include "psx_spu.h"
#include "actor_animation.h"
#include "actor_definitions.h"
#include "contact_response.h"
#include "actor_lifecycle.h"
#include "actor_motion.h"
#include "destruction_effects.h"
#include "scene_effects.h"
#include "weapons.h"
#include "actor_events.h"
#include "scene_graph.h"
#include "particle_effects.h"
#include "ship_ai.h"
#include "actor_damage.h"
#include "actor_setup.h"

void remember_actor_target(uint32 object, uint32 target, uint32 time)
{
    FUNCTION_MARKER(0x800B03D4, "GAME.BIN");
    set_object_time(scene_entry(target)->node, time);
    SCENE_POSITION snapshot = node_world_position(scene_entry(target)->node, time);
    ACTOR_SLOT *actor = require_actor_slot(object);
    actor->saved_x = snapshot.x;
    actor->saved_z = snapshot.z;
}

static uint32 reposition_actor_41_peer(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009D81C, "GAME.BIN");
    uint32 node = find_scene_part(scene_parent(scene_entry(object)->node), 66074);
    SCENE_POSITION *position = world_position_ref(scene_node(node), time);
    ACTOR_PLACEMENT *row = actor_placement(scene_entry(object)->parts.peer);
    uint32 random = scene_random15();
    row->position.x = position->x - 0x3FFF + (random & 0x7FFF);
    row->position.y = position->y;
    random = scene_random15();
    row->position.z = position->z - 0x3FFF + (random & 0x7FFF);
    set_node_position(scene_entry(scene_entry(object)->parts.peer)->node, row->position, time);
    set_node_position(scene_entry(scene_entry(scene_entry(object)->parts.peer)->parts.attachments[0])->node, row->position, time);
    init_effect_record(node, time, &scene_lists.actor_41_effect);
    scene_lists.actor_41_effect.frame_count = 8;
    scene_lists.actor_41_effect.textures = effect_frames_1161;
    scene_lists.actor_41_effect.mode = 4;
    POLAR_VECTOR polar = vector_polar(row->position.z - position->z, row->position.x - position->x);
    SCENE_VELOCITY velocity = rotate_velocity_y((SCENE_VELOCITY){.z = 4500}, polar.angle);
    scene_lists.actor_41_effect.velocity = velocity;
    uint32 result = (polar.distance << 8) / 4500;
    scene_lists.actor_41_effect.duration = result;
    return result;
}

static uint32 stop_actor_41_clips(uint32 object)
{
    FUNCTION_MARKER(0x8009DAE0, "GAME.BIN");
    disable_actor_clips(object);
    return 0;
}

uint32 tick_actor_37(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x8009C65C, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    uint32 interval = 300;
    switch (scene_entry(object)->parts.state)
    {
        case 3:
            if ((sint32)scene_entry(object)->parts.timer < (sint32)time)
            {
                if (!scene_entry(object)->parts.peer)
                    release_actor_group_and_health_bar(object);
                increment_effect_counter(&scene_entry(object)->grid_effect);
                suspend_collision_shape(scene_entry(object)->collision);
                scene_entry(object)->parts.state = 29;
                return 29;
            }
            else
            {
                sint32 progress = 1500 - (scene_entry(object)->parts.timer - time);
                sint32 size = (sint32)(((sint64)progress * 0x2AAAAAAB) >> 32) - (progress >> 31);
                if (size < 30)
                    size = 30;
                spawn_blast_column(scene_entry(object)->node, time, 1, 50, (uint16)(progress / 3), (sint16)size);
                sound_play_at_node(416, 128, 256, scene_entry(object)->node, time, 0);
            }
            break;
        case 4:
            if ((sint32)scene_node(scene_entry(object)->node)->local.y >= 0)
            {
                scene_entry(object)->grid_effect.order_slot = 6;
                scene_entry(object)->parts.state = 7;
                scene_entry(object)->parts.timer = time + 500;
                set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
            }
            break;
        case 21:
            create_scene_effect(scene_object_root, time, 6, &scene_lists.actor_41_effect);
            if ((sint32)scene_entry(object)->parts.timer < (sint32)time)
            {
                scene_entry(scene_entry(object)->parts.peer)->parts.state = 7;
                scene_entry(scene_entry(object)->parts.peer)->parts.timer = time + 500;
            }
            break;
        case 7:
            if (!scene_entry(object)->parts.peer)
            {
                uint32 node = find_scene_part(scene_parent(scene_entry(object)->node), 66074);
                SCENE_POSITION world_position = node_world_position(node, time);
                actor_schedule.actor_41_spawn.position = world_position;
                uint32 slot = actor_spawn(&actor_schedule.actor_41_spawn);
                if (slot >= ACTOR_SLOT_COUNT)
                    break;
                uint32 child = actor_slot_at(slot)->object;
                if (!child)
                    break;
                scene_entry(object)->parts.peer = child;
                scene_entry(child)->parts.peer = object;
                scene_entry(scene_entry(object)->parts.peer)->parts.timer = time + 500;
                scene_entry(scene_entry(object)->parts.peer)->parts.state = 7;
                scene_lists.actor_41_effect.frame_count = 0;
                stop_actor_41_clips(scene_entry(object)->parts.peer);
                set_shape_scale(scene_entry(scene_entry(scene_entry(object)->parts.peer)->parts.attachments[0])->shape, 8);
                increment_effect_counter(&scene_entry(scene_entry(object)->parts.peer)->grid_effect);
                increment_effect_counter(&scene_entry(scene_entry(scene_entry(object)->parts.peer)->parts.attachments[0])->grid_effect);
                reposition_actor_41_peer(object, time);
            }
            /* Fall through */
        case 23:
            if (scene_lists.actor_41_effect.frame_count)
            {
                scene_lists.actor_41_effect.angle = 100;
                scene_lists.actor_41_effect.initial = 100;
                scene_lists.actor_41_effect.final = 300;
                create_scene_effect(scene_object_root, time, 6, &scene_lists.actor_41_effect);
            }
            interval = 50;
            break;
        case 22:
            if (scene_lists.actor_41_effect.frame_count)
                create_scene_effect(scene_object_root, time, 6, &scene_lists.actor_41_effect);
            interval = 50;
            break;
    }
    scene_entry(object)->last_update = time;
    return queue_scene_event(object, 0, time + interval);
}

static sint32 boss_remainder(sint32 value, sint32 divisor)
{
    if (!divisor)
        native_guest_break(0x8009CEB4, 7);
    if (divisor == -1 && value == -2147483647 - 1)
        native_guest_break(0x8009CEB4, 6);
    return value % divisor;
}

static uint32 fire_paired_weapon_6(uint32 object, uint32 distance, uint32 time)
{
    FUNCTION_MARKER(0x8009DB74, "GAME.BIN");
    ACTOR_WEAPON *weapon = actor_weapon(object);
    if ((sint8)weapon->type != 6)
        equip_weapon_level(weapon, 6, 0);
    uint32 child = fire_weapon(object, 0, 0, time);
    if (child)
        disable_contact_pair(scene_entry(child)->collision, scene_entry(object)->collision);
    uint32 result = fire_weapon(object, 1, 0, time);
    if (result)
        return disable_contact_pair(scene_entry(result)->collision, scene_entry(object)->collision);
    return result;
}

static uint32 maintain_peer_distance_to_player(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009D9D4, "GAME.BIN");
    if (scene_entry(scene_entry(object)->parts.peer)->parts.state != 29)
        return 29;
    SCENE_POSITION *position = world_position_ref(scene_node(scene_entry(object)->node), time);
    SCENE_POSITION *player = world_position_ref(scene_node(scene_entry(player_roster.primary)->node), time);
    POLAR_VECTOR polar = vector_polar(player->z - position->z, player->x - position->x);
    uint32 distance = polar.distance;
    SCENE_VELOCITY velocity = {0};
    if (distance - 5001 >= 999)
    {
        sint32 angle = (sint16)polar.angle;
        if (distance < 5000)
            angle = (sint16)(polar.angle ^ 0x8000);
        velocity = rotate_velocity_y((SCENE_VELOCITY){.z = 800}, angle);
    }
    return set_node_velocity(scene_entry(object)->node, velocity);
}

static void enable_actor_41_clips(uint32 object)
{
    FUNCTION_MARKER(0x8009DB60, "GAME.BIN");
    actor_animation(object)->clips = actor_41_clips;
}

static uint32 start_actor_41_clips(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009DB04, "GAME.BIN");
    enable_actor_41_clips(object);
    switch_actor_clip(object, 0, time);
    queue_actor_clip(object, 3);
    return advance_actor_animation(object, time);
}

uint32 tick_actor_41(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x8009CEB4, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    uint32 interval = 300;
    POLAR_VECTOR polar = {0};
    sint32 particles = 0;
    set_object_time(scene_entry(object)->node, time);
    if (scene_entry(object)->parts.state != 7)
    {
        SCENE_POSITION *position = world_position_ref(scene_node(scene_entry(object)->node), time);
        SCENE_POSITION *player = world_position_ref(scene_node(scene_entry(player_roster.primary)->node), time);
        polar = vector_polar(position->z - player->z, position->x - player->x);
        require_actor_slot(object)->placement.heading = polar.angle;
        MATRIX matrix = heading_basis(polar.angle);
        set_node_basis(scene_entry(object)->node, &matrix);
        invalidate_object_matrix(scene_entry(object)->node);
        matrix = heading_basis(polar.angle);
        set_node_basis(scene_entry(scene_entry(object)->parts.attachments[0])->node, &matrix);
        invalidate_object_matrix(scene_entry(scene_entry(object)->parts.attachments[0])->node);
    }
    switch (scene_entry(object)->parts.state)
    {
        case 7:
            if ((sint32)scene_entry(object)->parts.timer < (sint32)time)
            {
                scene_entry(object)->parts.timer = time + 1000;
                scene_entry(object)->parts.state = 23;
                decrement_effect_counter(&scene_entry(scene_entry(object)->parts.attachments[0])->grid_effect);
                uint32 other = scene_entry(object)->parts.peer, state = scene_entry(other)->parts.state;
                if (state != 29 && state != 3)
                    scene_entry(other)->parts.state = 23;
                scene_entry(object)->parts.voice = (sint16)sound_play_at_node(4690, 128, 128, scene_entry(object)->node, time, 1);
            }
            interval = 50;
            break;
        case 23:
            if ((sint32)time < (sint32)scene_entry(object)->parts.timer)
            {
                uint32 remaining = scene_entry(object)->parts.timer - time;
                particles = 1000 - remaining;
                interval = 50;
                set_shape_scale(scene_entry(scene_entry(object)->parts.attachments[0])->shape, (sint16)(256 - (sint32)(remaining * 248) / 1000));
                sound_adjust_pitch(scene_entry(object)->parts.voice, (sint32)scene_entry(object)->parts.timer < (sint32)time ? 1512 : 1128);
            }
            else
            {
                uint32 other = scene_entry(object)->parts.peer;
                scene_entry(object)->parts.state = 0;
                scene_entry(object)->parts.timer = time + 3000;
                uint32 state = scene_entry(other)->parts.state;
                if (state != 29 && state != 3)
                    scene_entry(other)->parts.state = 0;
                start_actor_41_clips(object, time);
                increment_effect_counter(&scene_entry(scene_entry(object)->parts.attachments[0])->grid_effect);
                decrement_effect_counter(&scene_entry(object)->grid_effect);
                sound_stop_voice(scene_entry(object)->parts.voice);
            }
            break;
        case 0:
            if ((sint32)time < (sint32)scene_entry(object)->parts.timer)
                maintain_peer_distance_to_player(object, time);
            else if (has_animation_table(object))
            {
                if (polar.distance < 8000)
                {
                    equip_weapon_preset(actor_weapon(object), 18);
                    scene_entry(object)->parts.state = 30;
                    scene_entry(object)->parts.timer = time + 3000;
                    switch_actor_clip(object, 1, time);
                    queue_actor_clip(object, 2);
                    queue_actor_clip(object, 10);
                    queue_actor_clip(object, 4);
                    queue_actor_clip(object, 9);
                    queue_actor_clip(object, 11);
                }
                else
                {
                    scene_entry(object)->parts.state = 31;
                    scene_entry(object)->parts.timer = time + 999999;
                    switch_actor_clip(object, 12, time);
                    queue_actor_clip(object, 4);
                    queue_actor_clip(object, 11);
                    queue_actor_clip(object, 9);
                    queue_actor_clip(object, 3);
                }
            }
            else
            {
                scene_entry(object)->parts.state = 31;
                scene_entry(object)->parts.timer = time;
            }
            break;
        case 30:
            if (actor_animation(object)->queue.current == 2 || (uint16)(actor_animation(object)->queue.current - 6) < 3)
            {
                interval = 150;
                fire_paired_weapon_6(object, polar.distance, time);
            }
            break;
        case 31:
            if ((sint32)time < (sint32)scene_entry(object)->parts.timer)
                maintain_peer_distance_to_player(object, time);
            else
            {
                uint32 other = scene_entry(object)->parts.peer, state = scene_entry(other)->parts.state;
                if (state == 29 || state == 3)
                {
                    scene_entry(object)->parts.state = 0;
                    scene_entry(object)->parts.timer = time + 3000;
                }
                else
                {
                    scene_entry(other)->parts.state = 22;
                    scene_entry(scene_entry(object)->parts.peer)->parts.timer = time + 1000;
                    scene_entry(object)->parts.timer = time + 1000;
                    scene_entry(object)->parts.state = 22;
                    uint32 x = 0 - scene_lists.actor_41_effect.velocity.x, z = 0 - scene_lists.actor_41_effect.velocity.z;
                    scene_lists.actor_41_effect.velocity.x = x;
                    scene_lists.actor_41_effect.velocity.z = z;
                    SCENE_POSITION first_position = node_world_position(scene_entry(object)->node, time);
                    scene_lists.actor_41_effect.position = first_position;
                    SCENE_POSITION world_position = node_world_position(scene_entry(scene_entry(object)->parts.attachments[0])->node, time);
                    scene_lists.actor_41_effect.position = world_position;
                    stop_actor_41_clips(object);
                    increment_effect_counter(&scene_entry(object)->grid_effect);
                    decrement_effect_counter(&scene_entry(scene_entry(object)->parts.attachments[0])->grid_effect);
                    set_shape_scale(scene_entry(scene_entry(object)->parts.attachments[0])->shape, 256);
                    scene_lists.actor_41_effect.angle = 300;
                    scene_lists.actor_41_effect.final = 300;
                    scene_lists.actor_41_effect.initial = 100;
                    scene_entry(object)->parts.voice = (sint16)sound_play_at_node(4690, 128, 512, scene_entry(object)->node, time, 1);
                }
            }
            break;
        case 22:
            if ((sint32)time < (sint32)scene_entry(object)->parts.timer)
            {
                interval = 50;
                sint32 scale = (sint32)((scene_entry(object)->parts.timer - time) * 248) / 1000;
                set_shape_scale(scene_entry(scene_entry(object)->parts.attachments[0])->shape, (sint16)(scale + 8));
                sound_update_at_node(scene_entry(object)->parts.voice, scene_entry(object)->node, 128, time);
                sound_adjust_pitch(scene_entry(object)->parts.voice, (sint32)scene_entry(object)->parts.timer < (sint32)time ? 1512 : 1128);
            }
            else
            {
                increment_effect_counter(&scene_entry(scene_entry(object)->parts.attachments[0])->grid_effect);
                uint32 other = scene_entry(object)->parts.peer, state = scene_entry(other)->parts.state;
                if (state == 29 || state == 3)
                {
                    scene_entry(object)->parts.state = 23;
                    scene_entry(object)->parts.timer = time + 1000;
                }
                else
                {
                    reposition_actor_41_peer(other, time);
                    scene_entry(scene_entry(object)->parts.peer)->parts.state = 23;
                    scene_entry(scene_entry(object)->parts.peer)->parts.timer = time + scene_lists.actor_41_effect.duration;
                    scene_entry(object)->parts.state = 7;
                    scene_entry(object)->parts.timer = time + scene_lists.actor_41_effect.duration;
                }
                stop_actor_41_clips(object);
                set_shape_scale(scene_entry(scene_entry(object)->parts.attachments[0])->shape, 8);
                sound_stop_voice(scene_entry(object)->parts.voice);
            }
            break;
        case 3:
            if ((sint32)scene_entry(object)->parts.timer < (sint32)time)
            {
                uint32 other = scene_entry(object)->parts.peer;
                if (scene_entry(other)->parts.state == 29)
                    release_actor_group_and_health_bar(other);
                else
                {
                    scene_entry(other)->parts.peer = 0;
                    scene_entry(scene_entry(object)->parts.peer)->parts.state = 7;
                    scene_entry(scene_entry(object)->parts.peer)->parts.timer = time + 500;
                }
                return destroy_actor_and_slot(object);
            }
            else
            {
                sint32 remaining = scene_entry(object)->parts.timer - time;
                uint32 dying = scene_entry(scene_entry(object)->parts.peer)->parts.state == 29;
                sint32 progress = (dying ? 11000 : 2500) - (uint32)remaining, volume = progress / 2;
                sint32 size = progress / (dying ? 10 : 4), minimum = dying ? 60 : 20;
                if (size < minimum)
                    size = minimum;
                spawn_blast_column(scene_entry(object)->node, time, 1, 50, (uint16)volume, (sint16)size);
                sound_play_at_node(416, volume >= 251 ? 250 : volume, 256, scene_entry(object)->node, time, 0);
            }
            break;
    }
    if (particles)
    {
        init_effect_record(scene_entry(object)->node, time, &play);
        play.frame_count = 12;
        play.textures = effect_frames_1161;
        play.duration = 1500;
        play.initial = 100;
        play.angle = 100;
        play.final = boss_remainder(scene_random15(), particles) + particles;
        sint32 half = particles / 2, quarter = particles / 4;
        play.velocity.x = boss_remainder(scene_random15(), half) - quarter;
        play.velocity.y = boss_remainder(scene_random15(), particles) + 100;
        play.velocity.z = boss_remainder(scene_random15(), half) - quarter;
        play.mode = 4;
        create_scene_effect(scene_object_root, time, 6, &play);
    }
    scene_entry(object)->last_update = time;
    return queue_scene_event(object, 0, time + interval);
}

uint32 tick_paired_actor_rotation(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x8009E8FC, "GAME.BIN");
    if (time == scene_entry(object)->last_update)
        return time;
    NODE_ROTATION *rotation = scene_entry(object)->rotation;
    uint32 state = scene_entry(object)->parts.state;
    XASSERT(rotation || state == 3 || state == 20);
    if (!rotation && state != 3 && state != 20)
        native_missing(0x8009E8FC, 1, object);
    scene_entry(object)->last_update = time;
    if (state != 3 && rotation)
    {
        sint32 speed = ((sint32)(time - scene_entry(object)->parts.behavior_time) >> 8) + 200;
        if (speed >= 1801)
            speed = 1800;
        set_rotation_rates(rotation, 0, speed, 0, 1);
    }
    if ((sint32)time >= (sint32)scene_entry(object)->parts.timer)
    {
        uint32 node = find_scene_part(scene_parent(scene_entry(object)->node), 65846);
        set_object_time(node, time);
        state = scene_entry(object)->parts.state;
        switch (state)
        {
            case 3:
            {
                sint32 height = (sint32)node_world_position(node, time).y;
                if (height >= 10001 || !rotation)
                {
                    sound_play_resource(417, 255, 15, 15, 256, 0, 0);
                    set_shape_model(find_scene_part(object, 65842), 163);
                    scene_entry(object)->parts.state = 20;
                    return release_actor_group_and_health_bar(object);
                }
                sint32 count = height >> 11;
                if (count <= 0)
                    count = 1;
                spawn_blast_column(node, time, count, 100, (uint16)height, 450);
                uint32 pitch = (scene_random15() & 127) + 64;
                sound_play_at_node(416, 128, pitch, scene_entry(object)->node, time, 0);
                PROJECTILE_LAUNCH motion = {0};
                motion.position = node_world_position(scene_entry(object)->node, time);
                motion.basis = node_world_basis(scene_node(scene_entry(object)->node));
                motion.velocity = node_velocity(scene_entry(object)->node);
                motion.position.y = 7000;
                create_debris(scene_entry(object)->parts.spawn_owner, &motion, object, time);
                scene_entry(object)->parts.timer = time + 200;
                break;
            }
            case 13:
                scene_entry(object)->parts.timer = time + 2000;
                scene_entry(object)->parts.state = 14;
                set_node_velocity(node, (SCENE_VELOCITY){.y = (uint32)-150});
                if (scene_entry(object)->parts.voice == -1)
                    scene_entry(object)->parts.voice = (sint16)sound_play_at_node(3134, 255, 128, scene_entry(object)->node, time, 1);
                break;
            case 14:
            case 15:
                scene_entry(object)->parts.timer = time + (state == 14 ? 3000 : 3750);
                scene_entry(object)->parts.state = state == 14 ? 18 : 13;
                set_node_velocity(node, (SCENE_VELOCITY){0});
                sound_stop_voice(scene_entry(object)->parts.voice);
                scene_entry(object)->parts.voice = -1;
                break;
            case 18:
                if ((sint32)(time - scene_entry(object)->parts.behavior_time) <= 57600)
                {
                    SCENE_POSITION *position = world_position_ref(scene_node(scene_entry(object)->node), time);
                    SCENE_POSITION *player = world_position_ref(scene_node(scene_entry(player_roster.primary)->node), time);
                    (void)vector_polar(player->z - position->z, player->x - position->x);
                    scene_entry(object)->parts.state = 12;
                    scene_entry(object)->parts.timer = time + 3000;
                }
                else
                {
                    scene_entry(object)->parts.timer = time + 2000;
                    scene_entry(object)->parts.state = 15;
                    if (scene_entry(object)->parts.voice == -1)
                        scene_entry(object)->parts.voice = (sint16)sound_play_at_node(3134, 255, 128, scene_entry(object)->node, time, 1);
                    set_node_velocity(node, (SCENE_VELOCITY){.y = 150});
                }
                break;
            case 20:
                break;
            default:
                scene_entry(object)->parts.timer = time + 2000;
                scene_entry(object)->parts.state = 15;
                if (scene_entry(object)->parts.voice == -1)
                    scene_entry(object)->parts.voice = (sint16)sound_play_at_node(3134, 255, 128, scene_entry(object)->node, time, 1);
                ACTOR_WEAPON *weapon = actor_weapon(object);
                weapon->level.magnitude = (uint16)weapon->level.magnitude | 0x4000;
                if (rotation)
                    fire_weapon(object, 0, (sint16)rotation->y, time);
                set_node_velocity(node, (SCENE_VELOCITY){.y = 150});
                break;
        }
    }
    state = scene_entry(object)->parts.state;
    if (state != 3 && rotation)
    {
        uint32 threshold = scene_entry(object)->parts.angle_parameter, angle = rotation->y;
        if ((sint16)(angle - threshold) >= 0 && (sint16)(threshold - scene_entry(object)->parts.aim_angle) >= 0)
        {
            equip_weapon_level(actor_weapon(object), 9, 1);
            for (uint32 i = 0; i < 4; ++i)
            {
                if (i)
                    actor_weapon(object)->point[1] = i;
                fire_weapon(object, 1, (sint16)(rotation->y - 1536), time);
                fire_weapon(object, 1, (sint16)(rotation->y + 1536), time);
            }
            equip_weapon_preset(actor_weapon(object), 6);
            scene_entry(object)->parts.angle_parameter = (uint16)(scene_entry(object)->parts.angle_parameter + 0x2000);
        }
        scene_entry(object)->parts.aim_angle = rotation->y;
        state = scene_entry(object)->parts.state;
    }
    uint32 result = 20;
    if (state == 12 && rotation)
        fire_weapon(object, 0, (sint16)rotation->y, time);
    if (state != 20)
        result = queue_scene_event(object, 0, time + 300);
    return result;
}

static void queue_actor_33_attack(uint32 object)
{
    FUNCTION_MARKER(0x800A074C, "GAME.BIN");
    if (actor_animation(object)->queue.current)
        return;
    if (!(scene_lists.attack_sequence++ & 1u))
        return;
    ACTOR_PARTS *parts = &scene_entry(object)->parts;
    if (parts->children[0].health)
        queue_actor_clip(object, 2);
    else if (parts->children[1].health)
        queue_actor_clip(object, 3);
}

uint32 queue_actor_33_motion(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A07D0, "GAME.BIN");
    SCENE_POSITION player_position = node_world_position(scene_entry(player_roster.primary)->node, time);
    SCENE_POSITION other = node_world_position(scene_entry(object)->node, time);
    if (approximate_distance_xz(player_position.x, player_position.z, other.x, other.z) < 10000)
        queue_actor_33_attack(object);
    set_object_time(scene_entry(object)->node, time);
    SCENE_VELOCITY velocity = node_velocity(scene_entry(object)->node);
    queue_actor_clip(object, (velocity.x | velocity.z) != 0);
    return 0;
}

uint32 tick_actor_36(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800A9ED0, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    steer_formation_actor(object, time);
    if (scene_entry(object)->parts.state == 33)
    {
        ACTOR_HEADING *parameters = actor_heading(object);
        parameters->speed *= 2;
    }
    apply_actor_heading_velocity(object);
    uint32 next = time + 200;
    if (scene_entry(object)->parts.state == 30)
    {
        equip_weapon_level(actor_weapon(object), 7, 4);
        uint32 spawned = fire_weapon(object, 0, 0, time);
        if (spawned)
        {
            uint32 actor = *child_slot_at(scene_entry(object)->parts.children[0].index);
            disable_contact_pair(scene_entry(spawned)->collision, scene_entry(actor)->collision);
        }
        next = time + 50;
    }
    uint32 result = queue_scene_event(object, 0, next);
    scene_entry(object)->last_update = time;
    return result;
}

uint32 spawn_actor_36_effect(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800AA74C, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    uint32 node = find_scene_part(scene_parent(scene_entry(object)->node), 65931);
    init_effect_record(node, time, &play);
    play.textures = effect_frames_1161;
    play.frame_count = 12;
    play.duration = 500;
    play.initial = 93;
    play.final = 140;
    play.angle = 93;
    play.position.y += 1000;
    MATRIX basis = node_local_basis(node);
    append_y_rotation(&basis, (uint16)-8192);
    SCENE_VELOCITY launch = rotate_translation_q14((SCENE_VECTOR){.z = 500}, &basis);
    play.velocity = launch;
    create_scene_effect(scene_object_root, time, 6, &play);
    basis = node_local_basis(node);
    append_y_rotation(&basis, 8192);
    launch = rotate_translation_q14((SCENE_VECTOR){.z = 500}, &basis);
    play.velocity = launch;
    return create_scene_effect(scene_object_root, time, 6, &play);
}

static uint32 spawn_actor_241_at_node(uint32 node, uint32 time)
{
    FUNCTION_MARKER(0x800AA898, "GAME.BIN");
    SCENE_POSITION world_position = node_world_position(node, time);
    actor_schedule.shared_spawn.position = world_position;
    actor_schedule.shared_spawn.type = 241;
    actor_schedule.shared_spawn.mode = (uint16)8;
    actor_schedule.shared_spawn.position.y = 0;
    return actor_spawn(&actor_schedule.shared_spawn);
}

uint32 fire_actor_41_pair(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009DC58, "GAME.BIN");
    const ACTOR_PLACEMENT *row = actor_placement(object);
    uint32 angle = row->heading + (time & 255) - 32768;
    ACTOR_WEAPON *weapon = actor_weapon(object);
    if ((sint8)weapon->type != 11)
        equip_weapon_level(weapon, 11, 0);
    actor_weapon(object)->level.projectile[2] = -4096;
    uint32 first = fire_weapon(object, 0, (sint16)(angle - 3072), time);
    if (first)
    {
        disable_contact_pair(scene_entry(first)->collision, scene_entry(object)->collision);
        uint32 linked = scene_entry(object)->parts.peer;
        if (linked)
            disable_contact_pair(scene_entry(first)->collision, scene_entry(linked)->collision);
    }
    uint32 result = fire_weapon(object, 1, (sint16)(angle + 3072), time);
    if (result)
    {
        uint32 second = result;
        disable_contact_pair(scene_entry(second)->collision, scene_entry(object)->collision);
        result = scene_entry(object)->parts.peer;
        if (result)
            return disable_contact_pair(scene_entry(second)->collision, scene_entry(result)->collision);
    }
    return result;
}

uint32 aim_actor_36_at_target(uint32 object, uint32 time, uint32 target_v0)
{
    FUNCTION_MARKER(0x800A9FE4, "GAME.BIN");
    SCENE_POSITION *target = world_position_ref(scene_node(scene_entry(target_v0)->node), time);
    SCENE_POSITION *position = world_position_ref(scene_node(scene_entry(object)->node), time);
    uint32 z = position->z;
    uint32 target_z = target->z;
    uint32 x = position->x;
    uint32 target_x = target->x;
    POLAR_VECTOR polar = vector_polar(z - target_z, x - target_x);
    ACTOR_HEADING *rotation = actor_heading(object);
    sint32 angle = (sint16)polar.angle;
    sint32 heading = (sint16)rotation->angle;
    uint32 difference = angle >= heading ? angle - heading : heading - angle;
    uint32 distance = polar.distance;
    if (distance >= 25000)
        queue_actor_clip(object, 0);
    else
    {
        if ((sint32)scene_entry(object)->parts.timer < (sint32)time)
        {
            spawn_actor_241_at_node(scene_entry(object)->node, time);
            scene_entry(object)->parts.timer = time + 2500;
            queue_actor_clip(object, 0);
        }
        if ((difference - 0x4001 & 65535) < 0x7FFF)
        {
            distance = polar.distance;
            if (distance < 15000)
            {
                if ((difference - 0x7001 & 65535) >= 0x1FFF || distance < 9001)
                    queue_actor_clip(object, 5);
                else if ((sint32)scene_entry(object)->parts.timer < (sint32)time)
                {
                    queue_actor_clip(object, 3);
                    scene_entry(object)->parts.timer = time + 10000;
                }
            }
            else if ((difference - 0x7E01 & 65535) < 0x3FF)
                queue_actor_clip(object, 1);
            else if ((difference - 0x6801 & 65535) < 0x2FFF)
                queue_actor_clip(object, 2);
            else
                queue_actor_clip(object, (time >> 5 & 3) ? 0 : 7);
        }
    }
    scene_entry(object)->parts.state = 18;
    return 18;
}

SCENE_POSITION boss_home;

uint32 set_boss_home(SCENE_POSITION position)
{
    FUNCTION_MARKER(0x800A2D4C, "GAME.BIN");
    boss_home = position;
    return position.x;
}

void restore_boss_position(uint32 time)
{
    FUNCTION_MARKER(0x800A2D74, "GAME.BIN");
    uint32 object = actor_schedule.boss;
    if (object == 0)
        return;
    if ((boss_home.x | boss_home.z) == 0)
        return;
    set_node_position(scene_entry(object)->node, boss_home, time);
    object = actor_schedule.boss;
    uint32 type = scene_entry(object)->parts.type;
    if (type == 32)
    {
        scene_entry(object)->parts.parameter = 5;
        object = actor_schedule.boss;
        scene_entry(object)->parts.behavior_time = time;
    }
    else
    {
        const ACTOR_DEFINITION *properties = actor_definition(type, 0);
        object = actor_schedule.boss;
        uint32 state = properties->initial_state;
        scene_entry(object)->parts.state = state;
    }
}

typedef struct
{
    uint32 shape, node;
    uint16 initial_angle, minimum, maximum;
} TURRET_CONFIG;

typedef struct
{
    uint32 collision;
    uint16 angle, health;
    sint16 speed;
} TURRET;

typedef struct
{
    uint8 count;
    uint8 directions[4];
    uint8 destinations[4];
} BOSS_ROUTE;

static TURRET turrets[4];
static const TURRET_CONFIG mounts[4] = {
    {66008, 65994, 0,     0,     16383},
    {66011, 66000, 20480, 16384, 32767},
    {66010, 65998, 40960, 32768, 49151},
    {66009, 65996, 61440, 49152, 65535},
};
static const uint32 debris_nodes[12] = {65986, 65988, 65989, 65983, 65984, 65985, 65980, 65981, 65982, 65977, 65978, 65979};
static const sint32 movement_x[4] = {0, 1800, 0, -1800};
static const sint32 movement_z[4] = {-1800, 0, 1800, 0};
static const BOSS_ROUTE routes[9] = {
    {2, {1, 2},       {2, 4}      },
    {2, {1, 2},       {3, 5}      },
    {2, {2, 3},       {6, 2}      },
    {2, {1, 2},       {5, 7}      },
    {4, {0, 1, 2, 3}, {2, 6, 8, 4}},
    {3, {0, 2, 3},    {3, 9, 5}   },
    {2, {0, 1},       {4, 8}      },
    {3, {0, 1, 3},    {5, 9, 7}   },
    {2, {0, 3},       {6, 8}      },
};

void boss_turrets_reset(void)
{
    memset(turrets, 0, sizeof(turrets));
}

uint32 boss_turrets_alive(void)
{
    return turrets[0].health | turrets[1].health | turrets[2].health | turrets[3].health;
}

uint32 boss_turrets_tick(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x8009B7A8, "GAME.BIN");
    ACTOR_CONTACT *contact_state = &scene_entry(object)->parts.contact;
    set_object_time(scene_entry(object)->node, time);
    uint32 state = scene_entry(object)->parts.state;
    if (state == 2)
        goto finish;
    if (state == 3)
    {
        uint32 node = find_scene_part(scene_parent(scene_entry(object)->node), 66002);
        set_object_time(node, time);
        if ((sint32)time >= (sint32)scene_entry(object)->parts.timer)
        {
            set_shape_model(find_scene_part(object, 66012), 163);
            set_node_velocity(node, (SCENE_VELOCITY){0});
            set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
            scene_entry(object)->parts.state = 29;
            release_actor_group_and_health_bar(object);
        }
        else
        {
            spawn_blast_column(node, time, 1, 75, 700, 800);
            spawn_blast_column(scene_entry(object)->node, time, 1, 75, 700, 800);
            SCENE_VELOCITY velocity = node_velocity(node);
            velocity.y += 500;
            set_node_velocity(node, velocity);
            for (uint32 i = 0; i < 12; ++i)
            {
                node = find_scene_part(scene_parent(scene_entry(object)->node), debris_nodes[i]);
                spawn_blast_column(node, time, 2, 75, 100, 100);
                spawn_fire_particle(node, 100, 0, time);
            }
        }
        goto finish;
    }
    if (state == 29)
    {
        for (uint32 i = 0; i < 12; ++i)
        {
            spawn_fire_particle(find_scene_part(scene_parent(scene_entry(object)->node), debris_nodes[i]), 100, 0, time);
        }
        goto finish;
    }
    SCENE_POSITION *position = world_position_ref(scene_node(scene_entry(object)->node), time);
    const ACTOR_PLACEMENT *row = actor_placement(object);
    (void)vector_polar(row->position.z - position->z, row->position.x - position->x);
    SCENE_POSITION *player = world_position_ref(scene_node(scene_entry(player_roster.primary)->node), time);
    for (uint32 i = 0; i < 4; ++i)
    {
        uint32 node = find_scene_part(scene_parent(scene_entry(object)->node), mounts[i].node);
        position = world_position_ref(scene_node(node), time);
        POLAR_VECTOR polar = vector_polar(player->z - position->z, player->x - position->x);
        if (scene_entry(object)->parts.state == 31)
        {
            TURRET *turret = &turrets[i];
            if ((sint32)scene_entry(object)->parts.timer < (sint32)time)
            {
                sint32 delta = (sint16)(polar.angle - (uint32)turret->angle);
                if (delta < 0)
                    delta = -delta;
                if (delta < 500)
                {
                    scene_entry(object)->parts.state = 30;
                    scene_entry(object)->parts.timer = time + 750;
                }
            }
            uint32 movement = (time - scene_entry(object)->last_update) * turret->speed;
            if ((sint32)movement < 0)
            {
                uint32 limit = turret->angle - mounts[i].minimum;
                if (0 - movement >= limit)
                {
                    turret->speed = 6;
                    movement = limit;
                }
            }
            else
            {
                uint32 limit = mounts[i].maximum - turret->angle;
                if (movement >= limit)
                {
                    turret->speed = -6;
                    movement = limit;
                }
            }
            uint32 angle = turret->angle + movement;
            turret->angle = (uint16)angle;
            MATRIX matrix = heading_basis((uint16)angle);
            set_node_basis(node, &matrix);
        }
    }
    position = world_position_ref(scene_node(scene_entry(object)->node), time);
    POLAR_VECTOR polar = vector_polar(player->z - position->z, player->x - position->x);
    if (!scene_entry(object)->parts.state)
    {
        set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
        sint32 angle = (sint16)scene_entry(object)->rotation->y;
        equip_weapon_level(actor_weapon(object), 12, 4);
        actor_weapon(object)->point[1] = 4;
        for (uint32 i = 0; i < 4; ++i)
        {
            if (i)
                ++actor_weapon(object)->point[1];
            boss_turrets_fire(object, 1, angle, time);
        }
        scene_entry(object)->parts.state = 31;
        scene_entry(object)->parts.update_period = (sint16)150;
        sint32 elapsed = time - scene_entry(object)->parts.behavior_time;
        scene_entry(object)->parts.timer = time + 750;
        contact_state->action_time = elapsed > 50000 ? time + 400 : time + ((sint32)(50000 - (uint32)elapsed) >> 3) + 400;
    }
    equip_weapon_level(actor_weapon(object), 7, 4);
    uint32 side = (((sint16)polar.angle + 0x2000) >> 14 & 3) * 3, phase = time & 0x1C00;
    if (phase == 3072 || phase == 2048 || phase == 1024)
    {
        actor_weapon(object)->point[0] = side + (phase / 1024 - 1);
        boss_turrets_fire(object, 0, 0, time);
    }
    if ((sint32)contact_state->action_time < (sint32)time)
    {
        scene_entry(object)->parts.timer = time + 250;
        uint32 state_index = scene_entry(object)->parts.parameter;
        if (state_index < 1 || state_index > 9)
            native_missing(0x8009B7A8, 9, state_index);
        const BOSS_ROUTE *route = &routes[state_index - 1];
        uint32 choice = (scene_random15() >> 3) % route->count;
        uint32 index = route->directions[choice];
        uint32 next = route->destinations[choice];
        set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){(uint32)movement_x[index], 0, (uint32)movement_z[index]});
        scene_entry(object)->parts.state = 0;
        scene_entry(object)->parts.update_period = (sint16)2702;
        scene_entry(object)->parts.parameter = (uint8)next;
    }
    if (scene_entry(object)->parts.state == 30)
    {
        if ((sint32)scene_entry(object)->parts.timer < (sint32)time)
        {
            scene_entry(object)->parts.timer = time + 250;
            scene_entry(object)->parts.state = 31;
        }
        else
        {
            uint32 direction = polar.angle >> 14;
            if ((sint16)turrets[direction].health > 0)
            {
                equip_weapon_level(actor_weapon(object), 0, 0);
                actor_weapon(object)->point[1] = direction;
                boss_turrets_fire(object, 1, (sint16)turrets[direction].angle, time);
            }
        }
    }
finish:;
    sint32 interval = scene_entry(object)->parts.update_period;
    scene_entry(object)->last_update = time;
    return queue_scene_event(object, 0, time + interval);
}

uint32 boss_turrets_fire(uint32 object, uint32 side, uint32 angle, uint32 time)
{
    FUNCTION_MARKER(0x8009BF8C, "GAME.BIN");
    uint32 child = fire_weapon(object, (uint8)side, (sint16)angle, time), result = child;
    if (child)
    {
        for (uint32 i = 0; i < 4; ++i)
        {
            result = disable_contact_pair(scene_entry(child)->collision, turrets[i].collision);
        }
    }
    return result;
}

uint32 boss_turrets_init(uint32 unused, uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009C428, "GAME.BIN");
    COLLISION_SETUP attributes;
    attributes.identifier = 0;
    set_collision_extents(&attributes, 1000, 5000);
    attributes.parameter = 1000;
    attributes.category = 0x4000000;
    attributes.masks[0] = 0;
    attributes.masks[1] = 0x1090C420;
    attributes.masks[2] = 0x1090C420;
    attributes.masks[3] = 0;
    attributes.masks[4] = 0;
    attributes.masks[5] = 0x1090C420;
    attributes.masks[6] = 0;
    attributes.masks[7] = 0;
    attributes.owner = object;
    attributes.callback = contact_turret;
    for (uint32 index = 0; index < 4; ++index)
    {
        uint32 identifier = mounts[index].node;
        attributes.part = index;
        attributes.node_id = identifier;
        uint32 result = create_collision_shape(object, &attributes, time);
        turrets[index].collision = result;
        turrets[index].health = 16000;
        turrets[index].speed = 6;
        turrets[index].angle = mounts[index].initial_angle;
    }
    scene_entry(object)->parts.state = 31;
    uint32 result = time + 2500;
    scene_entry(object)->parts.contact.action_time = result;
    return result;
}

uint32 contact_turret(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x8009C2C8, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    if (record->flags & 0x10904400)
    {
        uint32 index = record->part;
        sint32 rate = (sint16)projectile_damage(object, record->other_owner);
        if (rate)
        {
            if (index >= 4)
                native_missing(0x8009C2C8, 4, index);
            uint32 part = find_scene_part(object, mounts[index].shape);
            TURRET *turret = &turrets[index];
            uint32 damage = (uint32)rate << 6;
            turret->health = (uint16)(turret->health - damage);
            scene_shape(part)->flags = (uint16)(scene_shape(part)->flags | 0x4000);
            sint32 remaining = (sint16)turret->health;
            level_hud.health -= damage;
            if (remaining < 0)
            {
                turret->health = 0;
                set_shape_model(part, 163);
                uint32 node = scene_entry(object)->node;
                uint32 identifier = mounts[index].node;
                spawn_blast_column(find_scene_part(scene_parent(node), identifier), time, 5, 50, 400, 400);
                native_pump();
                suspend_collision_shape(record->shape);
            }
        }
    }
    return forward_contact(record);
}

uint32 release_turret_shapes(void)
{
    FUNCTION_MARKER(0x8009C57C, "GAME.BIN");
    uint32 result = 0;
    for (uint32 i = 0; i < 4; ++i)
    {
        result = release_collision_shape(turrets[i].collision);
    }
    return result;
}
