#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "actor_damage.h"
#include "game_camera.h"
#include "heap_blocks.h"
#include "weapons.h"
#include "native_heap.h"
#include "scene_matrices.h"
#include "fixed_angles.h"
#include "actor_slots.h"
#include "collision_slots.h"
#include "texture.h"
#include "frame.h"
#include "world_grid.h"
#include "results.h"
#include "session.h"
#include "sound.h"
#include "native_cd_toc.h"
#include "native_runtime.h"
#include "game_clock.h"
#include "xport.h"
#include "psx.h"
#include "actors.h"
#include "sprite_packets.h"
#include "background.h"
#include "navigation.h"
#include "profiler.h"
#include "controls.h"
#include "boss_behavior.h"
#include "actor_setup.h"
#include "actor_lifecycle.h"
#include "scene_effects.h"
#include "scene_graph.h"
#include "collectibles.h"
#include "particle_effects.h"

static uint32 apply_actor_damage_with_protection(uint32 object, uint32 rate, uint32 time, sint32 protection_mode)
{
    FUNCTION_MARKER(0x800A52CC, "GAME.BIN");
    if (protection_mode)
        for (uint32 index = 0; index < 5; ++index)
        {
            if (object == player_roster.objects[index])
                return 0;
        }
    sint32 damage;
    if (time == UINT32_MAX)
        damage = ((sint16)rate) * 64;
    else
    {
        sint32 product = (time - scene_entry(object)->last_update) * ((sint16)rate);
        damage = product / 1000;
    }
    if (damage > 0 && time == UINT32_MAX)
    {
        ACTOR_SLOT *slot = require_actor_slot(object);
        if (slot->health)
            scene_entry(object)->grid_effect.flash = 1;
    }
    ACTOR_SLOT *slot = require_actor_slot(object);
    if (damage >= slot->health)
    {
        slot->health = 0;
        slot = require_actor_slot(object);
        if (slot->health)
        {
            if (scene_entry(object)->parts.type == 255)
                return UINT32_MAX;
            suspend_collision_shape(scene_entry(object)->collision);
        }
        return UINT32_MAX;
    }
    uint32 remaining = slot->health - (uint32)damage;
    uint32 maximum = actor_base_health(scene_entry(object)->parts.type) & 0xFFFF;
    uint32 value;
    if ((sint32)maximum < (sint32)remaining)
    {
        value = actor_base_health(scene_entry(object)->parts.type);
        slot = require_actor_slot(object);
    }
    else
    {
        slot = require_actor_slot(object);
        value = slot->health - (uint32)damage;
    }
    slot->health = (uint16)value;
    return 0;
}

uint32 damage_actor(uint32 object, uint32 rate, uint32 time)
{
    FUNCTION_MARKER(0x800A52C4, "GAME.BIN");
    return apply_actor_damage_with_protection(object, rate, time, round_state.protected_players);
}

uint32 clear_actor_health_and_collision(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x80092098, "GAME.BIN");
    ACTOR_SLOT *slot = require_actor_slot(object);
    slot->health = 0;
    uint32 result = scene_entry(object)->parts.state;
    if (result != 1)
    {
        release_collision_shape(scene_entry(object)->collision);
        scene_entry(object)->collision = 0;
        scene_entry(object)->parts.state = 1;
        result = sound_play_at_node(416, 128, 256, scene_entry(object)->node, time, 0);
    }
    return result;
}

uint32 set_sunken_ship_model(uint32 object)
{
    FUNCTION_MARKER(0x800AC338, "GAME.BIN");
    if (map_metadata.theme != 2)
        return 2;
    uint32 kind = scene_entry(object)->parts.type;
    if (kind - 21 >= 10)
        return 0;
    uint32 result;
    switch (kind)
    {
        case 21:
            result = 3442;
            break;
        case 22:
            result = 3443;
            break;
        case 23:
            result = 3299;
            break;
        case 25:
            result = 3317;
            break;
        case 27:
            result = 3444;
            break;
        case 28:
            result = 3445;
            break;
        case 30:
            result = 3446;
            break;
        default:
            return 0x800AC40C;
    }
    scene_shape(scene_entry(object)->shape)->model = result;
    return result;
}

void extinguish_actor(uint32 object)
{
    FUNCTION_MARKER(0x8009A704, "GAME.BIN");
    SCENE_ENTRY *entry = scene_entry(object);
    ACTOR_FIRE *fire = &entry->fire;
    if (!fire->pool_charge)
        return;
    for (uint32 i = 0; i < 2; ++i)
    {
        if (!fire->effects[i])
            continue;
        destroy_scene_effect(fire->effects[i]);
        set_shape_model(fire->shapes[i], 163);
    }
    release_pool_object(fire->pool_charge);
    *fire = (ACTOR_FIRE){0};
    native_pump();
    sound_stop_voice(entry->parts.voice);
    entry->parts.voice = 0;
}

static uint32 finish_ship_sinking(uint32 object, uint32 unused, uint32 time)
{
    FUNCTION_MARKER(0x800AB8BC, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    ACTOR_SLOT *slot = require_actor_slot(object);
    uint32 selector = slot->placement.action;
    if (selector != 17 && scene_entry(object)->parts.type != 6)
        spawn_actor_pickup(object, time);
    slot = require_actor_slot(object);
    if (!slot->respawn_flags || scene_entry(object)->parts.type == 6)
        return destroy_actor_and_slot(object);
    return set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
}

uint32 projectile_damage(uint32 object, uint32 source)
{
    FUNCTION_MARKER(0x800B8FBC, "GAME.BIN");
    const PROJECTILE *shot = projectile_state(source);
    uint32 value = shot->damage;
    uint32 negative = 0 - value;
    sint32 strength = (sint16)negative;
    if (strength < 0)
        return (uint32)(sint32)(sint16)value;
    if (negative & 0x2000)
        return 0;
    uint32 first = scene_entry(object)->node;
    uint32 second = scene_entry(source)->node;
    uint32 distance = approximate_distance_xz(scene_node(first)->world.x, scene_node(first)->world.z, scene_node(second)->world.x, scene_node(second)->world.z);
    uint32 shape = scene_entry(object)->collision;
    uint32 radius = (sint32)collision_shape(shape)->radius[0] >> 8;
    sint32 delta = distance - radius;
    if (delta < 0)
        return strength;
    sint32 limit = (sint16)shot->size;
    if (delta >= limit)
        return 0;
    sint32 product = ((uint32)limit - (uint32)delta) * (uint32)strength;
    if (!limit)
        return native_missing_value(0x800B8FBC, "BREAK 7 signed division by zero");
    if (limit == -1 && product == INT32_MIN)
        return native_missing_value(0x800B8FBC, "BREAK 6 signed division overflow");
    return (uint32)(sint32)(sint16)(product / limit);
}

static uint32 tick_sinking_ship(uint32 object, uint32 unused, uint32 time)
{
    FUNCTION_MARKER(0x800AB640, "GAME.BIN");
    SHIP_BEHAVIOR *ship = &scene_entry(object)->parts.ship;
    set_object_time(scene_entry(object)->node, time);
    uint32 result;
    if ((sint32)time < (sint32)ship->sink_deadline)
    {
        sint32 rotation = (sint32)((0 - (uint32)(sint32)ship->pitch_rate) * (ship->last_sink_step - time)) / 1000;
        ACTOR_HEADING *state = actor_heading(object);
        uint32 heading = ship->sink_heading - state->angle;
        uint32 rotation_node = scene_entry(object)->node;
        native_pump();
        MATRIX basis = node_local_basis(rotation_node);
        rotate_basis(&basis, ROTATE_Y, (uint16)heading);
        rotate_basis(&basis, ROTATE_X, (uint16)rotation);
        rotate_basis(&basis, ROTATE_Y, (uint16)(0 - heading));
        set_node_basis(scene_entry(object)->node, &basis);
        invalidate_object_matrix(scene_entry(object)->node);
        sint32 velocity = (sint32)(0 - (1000 - (ship->sink_deadline - time)) * 500) / 1000;
        set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){.y = (uint32)velocity});
        ship->last_sink_step = time;
        scene_entry(object)->event.handler = tick_sinking_ship;
        scene_entry(object)->event.due = time + 50;
        result = enqueue_event(&scene_entry(object)->event);
    }
    else
    {
        extinguish_actor(object);
        scene_entry(object)->grid_effect.order_slot = 1;
        uint32 child = scene_entry(object)->parts.attachments[0];
        if (child)
            increment_effect_counter(&scene_entry(child)->grid_effect);
        set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){.y = (uint32)-1000});
        SCENE_POSITION position = advance_node_position(scene_entry(object)->node, time);
        sint32 classification = (sint16)terrain_above_depth_limit(position.x, position.z);
        ACTOR_SLOT *slot = require_actor_slot(object);
        slot->respawn_flags = (uint8)classification;
        scene_entry(object)->parts.update_period = (sint16)(classification ? 1500 : 3000);
        set_sunken_ship_model(object);
        uint32 duration = scene_entry(object)->parts.update_period;
        scene_entry(object)->event.handler = finish_ship_sinking;
        scene_entry(object)->event.due = time + duration;
        enqueue_event(&scene_entry(object)->event);
        result = spawn_falling_particles(scene_entry(object)->node, 10, 300, time);
        native_pump();
    }
    return result;
}

uint32 begin_ship_sinking(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800AB4E4, "GAME.BIN");
    uint32 result = scene_entry(object)->parts.state;
    if (result == 3)
        return result;
    ACTOR_SLOT *slot = require_actor_slot(object);
    scene_entry(object)->parts.state = 3;
    unlink_group_actor(slot);
    slot = require_actor_slot(object);
    slot->placement.group = 0;
    set_object_time(scene_entry(object)->node, time);
    slot = require_actor_slot(object);
    slot->health = 0;
    suspend_collision_shape(scene_entry(object)->collision);
    SHIP_BEHAVIOR *ship = &scene_entry(object)->parts.ship;
    ship->sink_heading = scene_entry(object)->parts.body_heading;
    uint32 random = scene_random15();
    native_pump();
    ship->pitch_rate = (sint16)((random & 0x1FFF) + 4096);
    ship->sink_deadline = time + 1000;
    ship->last_sink_step = time;
    if ((scene_entry(object)->event.link != NULL))
        cancel_event(&scene_entry(object)->event);
    uint32 shape = scene_entry(object)->collision;
    scene_entry(object)->event.handler = tick_sinking_ship;
    scene_entry(object)->event.context = 0;
    scene_entry(object)->event.due = time + 50;
    suspend_collision_shape(shape);
    uint32 queued = enqueue_event(&scene_entry(object)->event);
    native_pump();
    return queued;
}

void ignite_actor(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009A4A8, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    SCENE_ENTRY *entry = scene_entry(object);
    if (entry->parts.state == 21 || entry->parts.state == 23)
        return;
    if (entry->parts.type == 255)
    {
        if (scene_entry(object)->parts.player.power == 3)
            return;
    }
    else if (entry->parts.type - 20 >= 3 && entry->parts.type - 29 >= 3 || map_metadata.theme == 3)
        return;

    ACTOR_FIRE *fire = &entry->fire;
    if (fire->pool_charge)
        return;
    ACTOR_MODEL *resource = actor_model(object);
    fire->pool_charge = allocate_pool_object(28);
    play.textures = effect_frames_546;
    play.duration = 500;
    play.initial = 240;
    play.final = 240;
    play.angle = 240;
    play.frame_count = 8;
    play.mode = 4;
    play.repeats = UINT32_MAX;
    play.attachment = object;
    for (uint32 i = 0; i < 2; ++i)
    {
        uint32 selector = resource->resources[2 + i];
        if (!selector)
            continue;
        fire->shapes[i] = find_scene_part(object, (sint32)selector);
        if (i)
        {
            play.pause = 100;
            play.pause_mode = 1;
        }
        play.shape = fire->shapes[i];
        fire->effects[i] = create_scene_effect(scene_object_root, time, 6, &play);
    }
    entry->parts.voice = (sint16)sound_play_at_node(1153, 128, 256, scene_entry(object)->node, time, 1);
    fire->next_particle = time;
    fire->next_pickup = time + 3000;
    fire->expires = time + 20000;
}
