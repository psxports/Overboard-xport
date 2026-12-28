#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "collectibles.h"
#include "session.h"
#include "collision_slots.h"
#include "sound.h"
#include "scene_matrices.h"
#include "actor_slots.h"
#include "navigation.h"
#include "world_grid.h"
#include "profiler.h"
#include "fixed_angles.h"
#include "psx.h"
#include "actors.h"
#include "heap_blocks.h"
#include "xport.h"
#include "sprite_packets.h"
#include "native_runtime.h"
#include "psx_gpu.h"
#include "native_heap.h"
#include "game_camera.h"
#include "archive_files.h"
#include "frame.h"
#include "results.h"
#include "game_clock.h"
#include "native_timers.h"
#include "weapons.h"
#include "texture.h"
#include "native_cd_toc.h"
#include "background.h"
#include "controls.h"
#include "boss_behavior.h"
#include "actor_lifecycle.h"
#include "contact_response.h"
#include "actor_motion.h"
#include "scene_effects.h"
#include "actor_damage.h"
#include "actor_events.h"
#include "scene_graph.h"
#include "particle_effects.h"

uint32 tick_map_collectible(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800BB968, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    uint32 result = scene_entry(object)->last_update;
    if (time == result)
        return result;
    update_actor_rocking(object, time);
    ACTOR_HEADING *parameters = actor_heading(object);
    apply_ship_heading(object, parameters, parameters->speed, scene_entry(object)->node);
    return schedule_default_actor_event(object, 0, time + scene_entry(object)->parts.update_period);
}

static uint32 tick_pickup_emitter(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800A7C20, "GAME.BIN");
    spawn_actor_pickup(object, time);
    uint32 interval = scene_random15() / 4;
    scene_entry(object)->parts.timer = time + interval + 4000;
    sound_play_at_node(1145, 128, 256, scene_entry(object)->node, time, 0);
    interval = scene_random15() / 4;
    return schedule_pickup_emitter(object, 0, time + interval + 8000);
}

uint32 schedule_pickup_emitter(uint32 object, uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x800A7CC4, "GAME.BIN");
    scene_entry(object)->event.handler = tick_pickup_emitter;
    return queue_scene_event(object, first, second);
}

static uint32 count_level_treasure(uint32 count)
{
    FUNCTION_MARKER(0x800A55EC, "GAME.BIN");
    level_hud.treasure_count = (uint16)0;
    if (count)
    {
        uint32 mode = game_options.difficulty;
        const ACTOR_PLACEMENT *record = map_placements;
        for (uint32 index = 0; index < count; ++index, ++record)
        {
            if (mode == 0 && !(record->flags & 1))
                continue;
            if (mode == 1 && !(record->flags & 2))
                continue;
            if (mode == 2 && !(record->flags & 4))
                continue;
            if (record->type - 229 >= 2)
                continue;
            if ((uint32)record->mode != 18)
                continue;
            level_hud.treasure_count = (uint16)(level_hud.treasure_count + 1);
        }
    }
    return 0;
}

static uint32 tick_treasure(uint32 object, uint32 unused, uint32 time)
{
    FUNCTION_MARKER(0x800BB658, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    set_object_time(scene_shape(scene_shape(scene_entry(object)->shape)->child)->node, time);
    if (time == scene_entry(object)->last_update)
        return 2;
    ACTOR_PARTS *parts = &scene_entry(object)->parts;
    uint32 state = parts->treasure_phase;
    if (state == 1 || state == 2)
    {
        if (state == 1)
            sound_play_resource(271, 128, 15, 15, 256, 0, 0);
        else
        {
            uint32 geometry = scene_entry(object)->shape;
            ACTOR_MODEL *resource = actor_model(object);
            uint32 node = scene_shape(geometry)->child;
            scene_shape(node)->model = resource->resources[3];
        }
        uint32 node = scene_shape(scene_shape(scene_entry(object)->shape)->child)->node;
        set_node_velocity(node, (SCENE_VELOCITY){.y = state == 1 ? (uint32)-300 : 300});
        schedule_treasure(object, 0, time + 3000);
        uint32 result = parts->treasure_phase + 1;
        parts->treasure_phase = result;
        return result;
    }
    if ((sint32)state < 3)
        return 1;
    if (state != 3)
        return 3;
    uint32 result = set_node_velocity(scene_shape(scene_shape(scene_entry(object)->shape)->child)->node, (SCENE_VELOCITY){0});
    parts->treasure_phase = 0;
    return result;
}

uint32 schedule_treasure(uint32 object, uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x800BB630, "GAME.BIN");
    scene_entry(object)->event.handler = tick_treasure;
    return queue_scene_event(object, first, second);
}

static uint32 add_ammo(PLAYER_INVENTORY *inventory, uint32 index, uint32 amount)
{
    FUNCTION_MARKER(0x800B41B8, "GAME.BIN");
    uint16 *slot = &inventory->ammo[index];
    uint32 value = *slot + amount;
    *slot = (uint16)value;
    sint32 limit = ammo_types[index].limit;
    uint32 clamped = limit < (sint16)value;
    if (clamped)
        *slot = (uint16)limit;
    return clamped;
}

static uint32 collect_ammo(PLAYER_INVENTORY *inventory, uint32 index)
{
    FUNCTION_MARKER(0x800B4164, "GAME.BIN");
    uint16 *slot = &inventory->ammo[index];
    uint32 amount = ammo_types[index].pickup;
    uint32 value = *slot + amount;
    *slot = (uint16)value;
    sint32 limit = ammo_types[index].limit;
    uint32 clamped = limit < (sint16)value;
    if (clamped)
        *slot = (uint16)limit;
    return clamped;
}

static uint32 drop_pickup_and_destroy_actor(uint32 object, uint32 unused, uint32 time)
{
    FUNCTION_MARKER(0x800A1B60, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    spawn_actor_pickup(object, time);
    native_pump();
    return destroy_actor_and_slot(object);
}

uint32 sink_actor_before_pickup(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A1AF8, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){.y = (uint32)-1000});
    scene_entry(object)->event.handler = drop_pickup_and_destroy_actor;
    scene_entry(object)->event.context = 0;
    scene_entry(object)->event.due = time + 2000;
    return enqueue_event(&scene_entry(object)->event);
}

uint32 contact_map_collectible(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x800BB8A4, "GAME.BIN");
    forward_contact(record);
    uint32 result = record->flags & 0x8020;
    if (result)
    {
        ACTOR_SLOT *slot = require_actor_slot(object);
        uint32 selector = slot->placement.parameter;
        collected_map_flags |= (uint16)(1u << (selector & 31));
        sound_play_resource(271, 128, 15, 15, 256, 0, 0);
        spawn_map_selection(selector);
        result = destroy_actor_and_slot(object);
    }
    return result;
}

uint32 spawn_pickup_flash(uint32 node, uint32 time)
{
    FUNCTION_MARKER(0x800A6D2C, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    SCENE_POSITION *position = world_position_ref(scene_node(node), time);
    uint32 owner = scene_object_root;
    play.attachment = 0;
    play.position.x = position->x;
    play.position.y = position->y;
    uint32 z = position->z;
    play.repeats = 1;
    play.textures = effect_frames_42;
    play.duration = 150;
    play.velocity = (SCENE_VELOCITY){0};
    play.pause = 0;
    play.mode = 1;
    play.flags = 0;
    play.frame_count = 1;
    play.initial = 200;
    play.final = 200;
    play.angle = 200;
    play.position.z = z;
    return create_scene_effect(owner, time, 6, &play);
}

uint32 spawn_actor_pickup(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A6C34, "GAME.BIN");
    ACTOR_SLOT *slot = require_actor_slot(object);
    uint32 node = scene_entry(object)->node;
    uint32 selector = slot->placement.action;
    uint32 x = scene_node(node)->local.x;
    uint32 y = scene_node(node)->local.y;
    uint32 z = scene_node(node)->local.z;
    ACTOR_PLACEMENT attributes = {0};
    attributes.position.x = x;
    attributes.position.y = y;
    attributes.position.z = z;
    attributes.type = 229;
    uint32 index = (sint32)(sint8)selector;
    if (index >= PICKUP_MODE_COUNT)
        return native_missing_value(0x800A6C34, "pickup action");
    attributes.parameter = index == 17 ? 7 : 0;
    if (index == 17)
    {
        SCENE_POSITION *position = world_position_ref(scene_node(scene_entry(object)->node), time);
        uint32 random = scene_random15();
        native_pump();
        attributes.heading = (uint16)(random << 1);
        attributes.position.y = position->y + 10;
    }
    attributes.mode = (uint16)index;
    actor_spawn(&attributes);
    return actor_activate_last(time);
}

static uint32 consume_pickup(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A6B28, "GAME.BIN");
    const ACTOR_PARTS *parts = &scene_entry(object)->parts;
    if (parts->type == 171 || parts->pickup_mode == 17 || parts->pickup_mode == 23)
        return destroy_actor_and_slot(object);
    set_object_time(scene_entry(object)->node, time);
    set_rotation_rates(scene_entry(object)->rotation, 0, 0xFFFFD8F0, 0, 1);
    set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){.y = 1000});
    set_terrain_collision_enabled(scene_entry(object)->terrain, 0);
    uint32 geometry = scene_entry(object)->shape;
    uint32 shape = scene_entry(object)->collision;
    uint32 identifier = scene_shape(geometry)->scale;
    SCENE_SHAPE *model = scene_shape(geometry);
    const NODE_ROTATION *spin = scene_entry(object)->rotation;
    model->pickup_start = time;
    model->pickup_scale = identifier;
    model->pickup_heading = (float)spin->y;
    model->pickup_rate = spin->x || spin->z ? 0 : (float)(sint32)spin->rate_y / 100.0f;
    scene_entry(object)->parts.state = 11;
    scene_entry(object)->parts.voice = (sint16)identifier;
    suspend_collision_shape(shape);
    if ((scene_entry(object)->event.link != NULL))
        cancel_event(&scene_entry(object)->event);
    return schedule_default_actor_event(object, 0, time + 100);
}

uint32 contact_pickup(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x800A6A30, "GAME.BIN");
    forward_contact(record);
    ACTOR_SLOT *slot = require_actor_slot(object);
    if ((uint32)slot->placement.mode != 25)
    {
        uint32 result = consume_pickup(object, time);
        native_pump();
        return result;
    }
    if (!(record->flags & 0x20) || record->kind != 32)
        return 32;
    PLAYER_STATE *stats = &scene_entry(player_roster.objects[0])->parts.player;
    uint32 was_set = stats->marked_group != 0;
    ACTOR_PLACEMENT *descriptor = actor_placement(object);
    activate_trigger(descriptor->trigger, 1, time);
    native_pump();
    if (!was_set)
        return 1;
    uint32 result = stats->marked_group;
    if (!result)
    {
        result = consume_pickup(object, time);
        native_pump();
    }
    return result;
}

static uint32 collect_weapon(uint32 object, uint32 kind)
{
    FUNCTION_MARKER(0x800B4068, "GAME.BIN");
    uint32 index = (sint32)(sint16)kind;
    uint32 variant = weapons[index].ammo;
    PLAYER_INVENTORY *inventory = &scene_entry(object)->parts.inventory;
    add_ammo(inventory, variant, weapons[index].pickup);
    if (!(sint8)inventory->owned[index])
    {
        inventory->owned[index] = (uint8)1;
        return 1;
    }
    uint32 level = inventory->level[index] + 1;
    inventory->level[index] = (uint8)level;
    if ((sint8)level >= 5)
        inventory->level[index] = (uint8)4;
    else
        inventory->flash[index] = (uint8)120;
    ACTOR_WEAPON *weapon = actor_weapon(object);
    uint32 selected = (sint32)(sint8)weapon->type;
    if (selected != index)
        return index;
    return equip_weapon_level(weapon, selected, (uint32)(sint32)(sint8)inventory->level[selected]);
}

static uint32 start_player_power(uint32 object, uint32 mode, uint32 time)
{
    FUNCTION_MARKER(0x800B3EF0, "GAME.BIN");
    PLAYER_STATE *stats = &scene_entry(object)->parts.player;
    uint32 deadline = time + 100;
    static const sint16 durations[] = {0, 12000, 20000, 20000, 20000};
    uint32 selection = mode & 0xFF;
    if (selection == 1)
        deadline = time + stats->power_remaining - 5000 | 1;
    if ((uint32)stats->transition > 128)
    {
        stats->requested_power = (uint8)mode;
        stats->power_deadline = deadline;
        stats->power_remaining = durations[selection];
        return sound_play_resource(376, 128, 15, 15, 256, 0, 0);
    }
    if (stats->transition)
        stats->transition = (uint8)(2 - stats->transition);
    uint32 sound = 376;
    if (selection == 4)
    {
        sound = 1145;
        stats->transition = (uint8)1;
    }
    else if (selection == 3)
    {
        extinguish_actor(object);
        stats->transition = (uint8)128;
    }
    else
        stats->transition = (uint8)~stats->transition;
    sound_play_resource(sound, 128, 15, 15, 256, 0, 0);
    stats->requested_power = (uint8)mode;
    uint32 result = durations[selection];
    stats->power_deadline = deadline;
    stats->power_remaining = result;
    return result;
}

uint32 spawn_random_actor_237(void)
{
    FUNCTION_MARKER(0x800BBEE0, "GAME.BIN");
    ACTOR_PLACEMENT attributes = {0};
    attributes.type = 237;
    attributes.flags = (uint8)7;
    uint32 random = continuous_random15();
    native_pump();
    uint32 origin = map_metadata.origin_x;
    attributes.position.y = 10000;
    attributes.position.x = origin - 0x4000 + random;
    random = continuous_random15();
    native_pump();
    attributes.position.z = map_metadata.origin_z - 0x4000 + random;
    random = continuous_random15();
    native_pump();
    attributes.mode = (uint16)((uint32)(((sint32)random >> 8) % 3));
    uint32 index = actor_spawn(&attributes);
    if (index >= ACTOR_SLOT_COUNT)
    {
        return UINT32_MAX;
    }
    append_group_actor(attributes.group, actor_slot_at(index));
    uint32 result = index * 104;
    actor_slots[index].placement_index = 0xFFFF;
    return result;
}

uint32 apply_pickup(uint32 object, uint32 target, uint32 time)
{
    FUNCTION_MARKER(0x800B372C, "GAME.BIN");
    if (scene_entry(object)->parts.type == 171)
    {
        set_object_time(scene_entry(object)->node, time);
        set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
        set_object_time(scene_entry(object)->node, time);
        ACTOR_MODEL *resource = actor_model(object);
        ACTOR_WEAPON *attributes = actor_weapon(object);
        advance_firing_point(0, attributes, resource->point_count[0], time);
        uint32 result = firing_point_ready(0, actor_weapon(object), time);
        if (result)
            result = fire_weapon(object, 0, 0, time);
        return result;
    }
    uint32 kind = scene_entry(object)->parts.pickup_mode;
    PLAYER_STATE *stats = &scene_entry(target)->parts.player;
    if (kind >= 26)
        return 20;
    if (kind != 20 && kind != 22)
    {
        sound_play_resource(27, 128, 15, 15, 256, 2, 0);
        kind = scene_entry(object)->parts.pickup_mode;
    }
    if (kind >= 26)
        return 0;
    if (kind < 8)
        return collect_weapon(target, kind);
    if (kind < 13)
        return collect_ammo(&scene_entry(target)->parts.inventory, kind - 8);
    switch (kind)
    {
        case 13:
            return start_player_power(target, 2, time);
        case 14:
            return start_player_power(target, 1, time);
        case 15:
            return start_player_power(target, 3, time);
        case 16:
            return damage_actor(target, (uint32)-63, 0xFFFFFFFF);
        case 17:
            damage_actor(target, (uint32)-15, 0xFFFFFFFF);
            return sound_play_resource(32, 128, 15, 15, 256, 0, 0);
        case 18:
        {
            uint32 result = stats->treasure + 1;
            stats->treasure = (uint16)result;
            return result;
        }
        case 21:
            stats->lives_or_wins = (uint8)(stats->lives_or_wins + 1);
            return sound_play_resource(28, 128, 15, 15, 256, 2, 0);
        case 22:
        {
            ACTOR_SLOT *slot = require_actor_slot(object);
            stats->marked_group = (uint8)slot->placement.group;
            return sound_play_resource(29, 128, 15, 15, 256, 0, 0);
        }
        case 23:
            return start_player_power(target, 4, time);
        default:
            return 0x800B3A6C;
    }
}

static uint32 sink_pickup(uint32 object)
{
    FUNCTION_MARKER(0x800A6DF0, "GAME.BIN");
    uint32 node = scene_entry(object)->node;
    scene_entry(object)->parts.state = 3;
    set_node_velocity(node, (SCENE_VELOCITY){.y = (uint32)-300});
    scene_entry(object)->grid_effect.order_slot = 1;
    return 1;
}

uint32 tick_pickup(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800A6624, "GAME.BIN");
    const ACTOR_PARTS *parts = &scene_entry(object)->parts;
    set_object_time(scene_entry(object)->node, time);
    uint32 elapsed = time - scene_entry(object)->last_update;
    switch (scene_entry(object)->parts.state)
    {
        case 3:
            spawn_falling_particles(scene_entry(object)->node, 1, 1, time);
            return destroy_actor_and_slot(object);
        case 10:
            scene_entry(object)->parts.state = 7;
            break;
        case 7:
            scene_entry(object)->initial_placement.position.y = -2000;
            set_node_position(scene_entry(object)->node, initial_actor_placement(object)->position, time);
            resume_collision_shape(scene_entry(object)->collision, time);
            set_terrain_collision_enabled(scene_entry(object)->terrain, 1);
            scene_shape(scene_entry(object)->shape)->pickup_scale = 0;
            set_shape_scale(scene_entry(object)->shape, scene_entry(object)->parts.voice);
            set_rotation_rates(scene_entry(object)->rotation, 0, 500, 0, 1);
            decrement_effect_counter(&scene_entry(object)->grid_effect);
            native_pump();
            scene_entry(object)->grid_effect.order_slot = 1;
            {
                uint32 node = scene_entry(object)->node;
                scene_entry(object)->parts.state = 4;
                set_node_velocity(node, (SCENE_VELOCITY){.y = 500});
            }
            break;
        case 8:
            if (elapsed)
            {
                uint32 node = scene_entry(object)->node;
                scene_node(node)->velocity.y = scene_node(node)->velocity.y - elapsed * 3;
                update_velocity_flags(scene_entry(object)->node);
                invalidate_object_matrix(scene_entry(object)->node);
            }
            break;
        case 6:
            scene_entry(object)->grid_effect.order_slot = 6;
            if (parts->pickup_mode == 23)
            {
                set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){.y = 200});
                scene_entry(object)->parts.state = 5;
            }
            if (parts->pickup_mode == 17)
            {
                if (parts->pickup_expiry < time)
                    sink_pickup(object);
                else
                    sound_play_at_node(33, 128, 256, scene_entry(object)->node, time, 0);
            }
            break;
        case 5:
        {
            sint32 height = scene_node(scene_entry(object)->node)->world.y;
            uint32 value = height < 500 ? (uint32)(sint32)(sint16)(height / 4 + 100) : 225;
            set_shape_scale(scene_entry(object)->shape, value);
        }
        break;
    }
    uint32 state = scene_entry(object)->parts.state;
    scene_entry(object)->last_update = time;
    uint32 next_time;
    switch (state)
    {
        case 3:
            next_time = time + 2000;
            break;
        case 5:
            if ((sint32)scene_node(scene_entry(object)->node)->world.y >= 5001)
            {
                spawn_pickup_flash(scene_entry(object)->node, time);
                sound_play_at_node(2727, 128, 256, scene_entry(object)->node, time, 0);
                return destroy_actor_and_slot(object);
            }
            next_time = time + 200;
            break;
        case 6:
            next_time = time + 5000;
            break;
        case 7:
            scene_entry(object)->initial_placement.position.y = -2000;
            set_node_position(scene_entry(object)->node, initial_actor_placement(object)->position, time);
            next_time = time + initial_actor_placement(object)->parameter * 1000;
            break;
        case 8:
            next_time = time + scene_entry(object)->parts.update_period;
            break;
        case 11:
        {
            uint32 effect = scene_entry(object)->shape;
            scene_shape(effect)->scale = (uint16)(scene_shape(effect)->scale - 50);
            if ((sint16)scene_shape(scene_entry(object)->shape)->scale >= 51)
                next_time = time + 100;
            else
            {
                if (!initial_actor_placement(object)->parameter)
                    return destroy_actor_and_slot(object);
                increment_effect_counter(&scene_entry(object)->grid_effect);
                uint32 child = (scene_entry(object)->event.link != NULL);
                scene_entry(object)->parts.state = 10;
                if (child)
                    cancel_event(&scene_entry(object)->event);
                next_time = time;
            }
        }
        break;
        case 37:
            return destroy_actor_and_slot(object);
        default:
            /* The original leaves the second jump table target in V0 */
            return state - 3 < 35 ? 0x800A6A14 : 0;
    }
    return schedule_default_actor_event(object, 0, next_time);
}

uint32 refresh_level_treasure(void)
{
    FUNCTION_MARKER(0x800A55E4, "GAME.BIN");
    return count_level_treasure(map_metadata.placement_count);
}
