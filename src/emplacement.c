#include "emplacement.h"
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
#include "frame.h"
#include "native_cd_toc.h"
#include "results.h"
#include "archive_files.h"
#include "actor_lifecycle.h"
#include "actor_setup.h"
#include "actor_motion.h"
#include "scene_graph.h"
#include "scene_effects.h"
#include "particle_effects.h"
#include "weapons.h"
#include "actor_events.h"
#include "ship_ai.h"

static uint32 emit_emplacement_smoke(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800A8FD0, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    SCENE_POSITION *position = world_position_ref(scene_node(scene_entry(object)->node), time);
    play.textures = effect_frames_1161;
    play.frame_count = 12;
    play.mode = 4;
    play.attachment = 0;
    play.pause = 0;
    play.flags = 0;
    play.repeats = 2;
    return emit_rising_particle(object, position, time, &play);
}

static uint32 tick_emplacement_decay(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800A8F04, "GAME.BIN");
    EMPLACEMENT *gun = &scene_entry(object)->parts.emplacement;
    if (!gun->decay_time)
    {
        uint32 count = gun->decay - 1 & 255;
        gun->decay = (uint8)count;
        if (count)
            gun->decay_time = time + 64000 / count;
    }
    sint32 result = scene_entry(object)->parts.update_period;
    if (result > 0)
    {
        result = emit_emplacement_smoke(object, 0, time);
        uint32 next = gun->decay_time;
        gun->decay_time = 0;
        if ((sint32)next > 0)
            return schedule_emplacement_decay(object, 0, next);
    }
    return result;
}

uint32 schedule_emplacement_decay(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800A9160, "GAME.BIN");
    scene_entry(object)->event.handler = tick_emplacement_decay;
    return queue_scene_event(object, context, time);
}

static uint32 emplacement_height(uint32 object, uint32 time)
{
    return node_world_position(scene_entry(object)->node, time).y;
}

static void apply_emplacement_heading(uint32 object, uint32 allow_child)
{
    MATRIX basis = heading_basis((uint16)(sint16)scene_entry(object)->parts.body_heading);
    uint32 child = allow_child ? scene_shape(scene_entry(object)->shape)->child : 0;
    if (child)
    {
        set_node_basis(scene_shape(child)->node, &basis);
        invalidate_object_matrix(scene_shape(scene_shape(scene_entry(object)->shape)->child)->node);
    }
    else
    {
        set_node_basis(scene_entry(object)->node, &basis);
        invalidate_object_matrix(scene_entry(object)->node);
    }
}

static void advance_emplacement_heading(uint32 object, const EMPLACEMENT *gun, uint32 elapsed, uint32 fixed_rate)
{
    uint32 direction = gun->direction;
    if (direction == 0 || direction == 1)
    {
        uint32 change = (fixed_rate ? 8 : gun->interval) * elapsed;
        uint32 angle = scene_entry(object)->parts.body_heading;
        scene_entry(object)->parts.body_heading = (uint16)(direction == 0 ? angle + change : angle - change);
    }
    apply_emplacement_heading(object, 1);
}

static uint32 fire_emplacement(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A7F88, "GAME.BIN");
    ACTOR_SLOT *slot = require_actor_slot(object);
    if (actor_has_flag_8(slot) == 1)
        return 250;
    uint32 elapsed = time - scene_entry(object)->last_update;
    uint32 kind = scene_entry(object)->parts.type;
    ACTOR_MODEL *definition = actor_model(object);
    EMPLACEMENT *gun = &scene_entry(object)->parts.emplacement;
    switch (kind)
    {
        case 15:
        {
            apply_emplacement_heading(object, 0);
            if (emplacement_height(object, time))
                return 100;
            uint32 angle = relative_target_angle(object, player_roster.primary, time);
            uint32 weapon = (uint16)(angle + 0x5555) < 0x5556 ? 1 : ((angle & 0xFFFF) >= 0x5556 ? 2 : 0);
            actor_weapon(object)->point[0] = weapon;
            fire_weapon(object, 0, 0, time);
            return 100;
        }
        case 16:
            scene_entry(object)->parts.body_heading = (uint16)(scene_entry(object)->parts.body_heading + (elapsed << 3));
            apply_emplacement_heading(object, 0);
            if (emplacement_height(object, time) || (sint32)time % 5000 < 3001)
                return 200;
            if (firing_point_ready(0, actor_weapon(object), time))
                fire_weapon(object, 0, 0, time);
            return 200;
        case 48:
        {
            if (gun->direction == 0)
            {
                actor_weapon(object)->point[0] = gun->muzzle;
                gun->muzzle = (uint8)((sint32)(uint32)gun->muzzle < definition->point_count[0] - 1 ? (uint32)gun->muzzle + 1 : 0);
            }
            else if (gun->direction == 1)
            {
                actor_weapon(object)->point[0] = gun->muzzle;
                gun->muzzle = (uint8)((uint32)gun->muzzle ? (uint32)gun->muzzle - 1 : definition->point_count[0] - 1);
            }
            goto fire_interval;
        }
        case 50:
        {
            sint32 angle = (sint16)relative_target_angle(object, player_roster.primary, time);
            actor_weapon(object)->point[0] = (angle + 4096) / 8192 + 3 & 7;
            goto fire_interval;
        }
        case 52:
        {
            actor_weapon(object)->point[0] = gun->muzzle;
            if ((sint32)gun->phase_end < (sint32)time)
            {
                if (gun->active)
                {
                    uint32 result = gun->pause_time;
                    uint32 duration = gun->pause_time;
                    gun->active = 0;
                    gun->phase_end = time + duration;
                    return result;
                }
                uint32 duration = gun->active_time;
                gun->active = 1;
                gun->phase_end = time + duration;
            }
            if (gun->reverse)
            {
                if (gun->muzzle)
                    gun->muzzle = (uint8)(gun->muzzle - 1);
                else
                    gun->reverse = 0;
            }
            else
            {
                if (gun->muzzle == definition->point_count[0] - 1)
                    gun->reverse = 1;
                else
                    gun->muzzle = (uint8)(gun->muzzle + 1);
            }
            goto fire_interval;
        }
        case 54:
        case 74:
            if ((sint32)gun->phase_end < (sint32)time)
            {
                if (gun->active)
                    goto stop_sound;
                uint32 duration = gun->active_time;
                gun->active = 1;
                gun->phase_end = time + duration;
                uint32 voice = sound_play_at_node(1159, 255, 256, scene_entry(object)->node, time, 1);
                scene_entry(object)->parts.voice = (sint16)voice;
                scene_entry(object)->parts.volume = 255;
            }
            fire_weapon(object, 0, 0, time);
            return 100;
        case 56:
            if ((sint32)elapsed > 0)
                advance_emplacement_heading(object, gun, elapsed, 0);
            fire_weapon(object, 0, 0, time);
            return 100;
        case 58:
            if ((sint32)elapsed > 0)
                advance_emplacement_heading(object, gun, elapsed, 0);
            fire_weapon(object, 0, 0, time);
            fire_weapon(object, 1, 0, time);
            return 100;
        case 60:
        {
            if ((uint32)gun->active == 0)
            {
                uint32 excess = time - gun->phase_end;
                if ((sint32)excess > 0)
                    elapsed -= excess;
                if ((sint32)elapsed > 0)
                    advance_emplacement_heading(object, gun, elapsed, 1);
                if ((sint32)gun->phase_end >= (sint32)time)
                    return 100;
                uint32 duration = gun->active_time;
                gun->active = 1;
                gun->phase_end = time + duration;
            }
            else if ((uint32)gun->active != 1)
                return 250;
            for (uint32 index = 0; index < 4; ++index)
            {
                actor_weapon(object)->point[0] = index;
                fire_weapon(object, 0, 0, time);
            }
            if ((sint32)gun->phase_end >= (sint32)time)
                return gun->interval;
            gun->active = 0;
            gun->phase_end = time + 1024;
            return 100;
        }
        case 62:
        case 72:
        {
            if ((uint32)gun->active == 0)
            {
                if ((sint32)elapsed > 0)
                {
                    sint32 rate = (sint16)steering_step_to_player(object, time);
                    if (rate)
                    {
                        scene_entry(object)->parts.body_heading = (uint16)(scene_entry(object)->parts.body_heading + rate * elapsed);
                        apply_emplacement_heading(object, 1);
                        return 100;
                    }
                }
                uint32 duration = gun->active_time;
                gun->active = 1;
                gun->phase_end = time + duration;
            }
            else if ((uint32)gun->active != 1)
                return 250;
            if ((sint32)gun->phase_end < (sint32)time)
            {
                gun->active = 0;
                return 100;
            }
            goto fire_interval;
        }
        case 64:
            if (scene_shape(scene_entry(object)->shape)->child)
            {
                scene_entry(object)->parts.body_heading = (uint16)(scene_entry(object)->parts.body_heading + (elapsed << 3));
                apply_emplacement_heading(object, 1);
            }
            fire_weapon(object, 0, 0, time);
            return 200;
        case 66:
        case 75:
            if ((sint32)gun->phase_end < (sint32)time)
            {
                if (gun->active)
                    goto stop_sound;
                uint32 duration = gun->active_time;
                gun->active = 1;
                gun->phase_end = time + duration;
                uint32 voice = sound_play_at_node(1157, 255, 256, scene_entry(object)->node, time, 1);
                scene_entry(object)->parts.voice = (sint16)voice;
                scene_entry(object)->parts.volume = 255;
            }
            if (gun->active == 1)
                fire_weapon(object, 0, 0, time);
            return 200;
        case 70:
        case 77:
            goto fire_interval;
        default:
            return 250;
    }
fire_interval:
    fire_weapon(object, 0, 0, time);
    return gun->interval;
stop_sound:
    gun->active = 0;
    gun->phase_end = time + gun->pause_time;
    sound_stop_voice(scene_entry(object)->parts.voice);
    scene_entry(object)->parts.voice = -1;
    return gun->pause_time;
}

uint32 tick_emplacement(uint32 object, uint32 unused, uint32 time)
{
    FUNCTION_MARKER(0x800A7D94, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    uint32 previous = scene_entry(object)->last_update;
    uint32 elapsed = time - previous;
    if (!elapsed)
        return previous;
    uint32 kind = scene_entry(object)->parts.type;
    if (kind >= 49 && kind <= 73 && kind & 1)
    {
        ACTOR_SLOT *slot = require_actor_slot(object);
        actor_spawn(&slot->placement);
        actor_activate_last(time);
        return destroy_actor_and_slot(object);
    }
    if (kind == 15 || kind == 16)
    {
        uint32 state = scene_entry(object)->parts.state;
        if (state == 8)
        {
            uint32 node = scene_entry(object)->node;
            scene_node(node)->velocity.y = scene_node(node)->velocity.y - elapsed * 3;
            update_velocity_flags(scene_entry(object)->node);
            invalidate_object_matrix(scene_entry(object)->node);
        }
        else if (state == 3 || state == 37)
        {
            if (state == 37)
                fire_actor_weapon_preset(object, time);
            destroy_actor_and_slot(object);
            return 1;
        }
        else
        {
            update_node_position(scene_node(scene_entry(object)->node), time);
            uint32 age = scene_entry(object)->parts.timer + elapsed;
            scene_entry(object)->parts.timer = age;
            if ((sint32)age >= 5001)
            {
                fire_actor_weapon_preset(object, time);
                scene_entry(object)->parts.update_period = (sint16)500;
                scene_entry(object)->parts.state = 3;
                scene_entry(object)->parts.timer = 0xFFFFFFFF;
            }
        }
    }
    uint32 duration = fire_emplacement(object, time);
    native_pump();
    scene_entry(object)->parts.update_period = (sint16)duration;
    uint32 result = schedule_default_actor_event(object, 0, time + ((sint16)duration));
    scene_entry(object)->last_update = time;
    return result;
}

uint32 create_turret_model(uint32 object, const ACTOR_MODEL *descriptor, uint32 mode, uint32 time)
{
    FUNCTION_MARKER(0x800A9204, "GAME.BIN");
    uint32 flags = scene_entry(object)->parts.behavior_flags & 0xFFFC;
    scene_entry(object)->parts.behavior_flags = (uint16)flags;
    sint32 narrow = (sint8)mode;
    if (narrow && narrow != 1)
        return 1;
    if (narrow == 1)
    {
        scene_entry(object)->parts.behavior_flags = (uint16)(flags | 1);
        uint32 node = create_default_node(object, time);
        scene_entry(object)->node = node;
        uint32 shape = create_default_shape(object);
        node = scene_entry(object)->node;
        scene_entry(object)->shape = shape;
        scene_object(node)->identifier = 0x10000001;
        scene_shape(scene_entry(object)->shape)->node_id = 0x10000001;
        shape = scene_entry(object)->shape;
        uint32 result = descriptor->resources[3];
        scene_shape(shape)->model = result;
        return result;
    }
    if (descriptor->resources[0])
    {
        RESOURCE_SLOT *slot = acquire_resource_by_id(descriptor->resources[0]);
        scene_entry(object)->node = create_node_tree(object, slot, time);
        memory_release_reference(slot);
    }
    else
        scene_entry(object)->node = create_default_node(object, time);
    if (descriptor->resources[1])
    {
        RESOURCE_SLOT *slot = acquire_resource_by_id(descriptor->resources[1]);
        scene_entry(object)->shape = create_shape_tree(object, slot);
        return memory_release_reference(slot);
    }
    uint32 shape = create_default_shape(object);
    uint32 node = scene_entry(object)->node;
    scene_entry(object)->shape = shape;
    scene_object(node)->identifier = 0x10000001;
    scene_shape(scene_entry(object)->shape)->node_id = 0x10000001;
    shape = scene_entry(object)->shape;
    uint32 result = descriptor->resources[2];
    scene_shape(shape)->model = result;
    return result;
}

uint32 destroy_emplacement(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A8CE0, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    uint32 scaled = (actor_base_health(scene_entry(object)->parts.type) & 0xFFFF) >> 6;
    uint32 size = scaled * 5;
    SCENE_POSITION *position = world_position_ref(scene_node(scene_entry(object)->node), time);
    play.textures = effect_frames_450_short;
    play.duration = 1300;
    play.final = size * 2;
    play.frame_count = 14;
    play.mode = 4;
    play.attachment = 0;
    play.velocity = (SCENE_VELOCITY){0};
    play.initial = size;
    play.angle = size;
    play.repeats = 1;
    play.flags = 0;
    play.pause = 0;
    uint32 height = 750;
    for (uint32 index = 0; index < scaled >> 5; ++index)
    {
        uint32 random = scene_random15();
        native_pump();
        play.position.x = position->x + (random & 0x3FF) - 512;
        play.position.y = position->y + height;
        random = scene_random15();
        native_pump();
        height += 1500;
        play.position.z = position->z + (random & 0x3FF) - 512;
        create_scene_effect(scene_object_root, time, 6, &play);
        play.pause_mode = 1;
        play.pause += 250;
    }
    sound_play_at_node(417, 255, 256, scene_entry(object)->node, time, 0);
    uint32 kind = scene_entry(object)->parts.type;
    if (kind - 15 < 2)
    {
        scene_entry(object)->parts.state = 3;
        return 3;
    }
    ACTOR_SLOT *slot = require_actor_slot(object);
    scene_entry(object)->parts.type = kind + 1;
    slot->placement.type += 1;
    suspend_collision_shape(scene_entry(object)->collision);
    if ((scene_entry(object)->event.link != NULL))
        cancel_event(&scene_entry(object)->event);
    scene_entry(object)->event.handler = tick_emplacement;
    scene_entry(object)->event.context = 0;
    scene_entry(object)->event.due = time + 1100;
    return enqueue_event(&scene_entry(object)->event);
}
