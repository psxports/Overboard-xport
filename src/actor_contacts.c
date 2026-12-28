#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "actor_contacts.h"
#include "actor_slots.h"
#include "psx_gpu.h"
#include "heap_blocks.h"
#include "native_heap.h"
#include "collision_slots.h"
#include "scene_matrices.h"
#include "navigation.h"
#include "game_camera.h"
#include "archive_files.h"
#include "frame.h"
#include "world_grid.h"
#include "session.h"
#include "results.h"
#include "sound.h"
#include "profiler.h"
#include "game_clock.h"
#include "fixed_angles.h"
#include "psx.h"
#include "xport.h"
#include "sprite_packets.h"
#include "native_runtime.h"
#include "actors.h"
#include "native_timers.h"
#include "weapons.h"
#include "texture.h"
#include "native_cd_toc.h"
#include "background.h"
#include "controls.h"
#include "boss_behavior.h"
#include "actor_animation.h"
#include "actor_setup.h"
#include "actor_motion.h"
#include "actor_lifecycle.h"
#include "contact_response.h"
#include "actor_models.h"
#include "player_ship.h"
#include "actor_damage.h"
#include "emplacement.h"
#include "particle_effects.h"
#include "actor_events.h"
#include "player_contacts.h"
#include "ship_ai.h"
#include "scene_graph.h"
#include "destruction_effects.h"

static uint32 contact_forward_only(uint32 object, CONTACT_EVENT *contact, uint32 time)
{
    FUNCTION_MARKER(0x800A7A88, "GAME.BIN");
    return forward_contact(contact);
}

static uint32 write_contact_snapshot(uint32 object, uint32 context, uint32 sequence)
{
    FUNCTION_MARKER(0x800AC648, "GAME.BIN");
    actor_schedule.contact_sequence = sequence + 1;
    actor_schedule.contacts[sequence & 1].node = *scene_node(scene_entry(object)->node);
    ACTOR_HEADING *rotation = actor_heading(object);
    CONTACT_MOTION *snapshot = &actor_schedule.contacts[sequence & 1];
    snapshot->speed = rotation ? rotation->speed : 0;
    snapshot->heading = rotation ? rotation->angle : 0;
    snapshot->model = actor_model(object);
    snapshot->serial = scene_entry(object)->parts.contact.serial;
    snapshot->kind = (uint8)context;
    return snapshot->serial;
}

void set_collision_cube(COLLISION_SETUP *setup, uint32 value)
{
    FUNCTION_MARKER(0x800C0F54, "GAME.BIN");
    setup->radius[0] = value;
    setup->radius[1] = value;
    setup->radius[2] = value;
    setup->offset[0] = 0;
    setup->offset[1] = 0;
    setup->offset[2] = 0;
}

uint32 contact_type_159(uint32 object, CONTACT_EVENT *reference, uint32 time)
{
    FUNCTION_MARKER(0x800A73F0, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    capture_contact(object, 2);
    native_pump();
    return forward_contact(reference);
}

uint32 ship_terrain_contact(uint32 object, const TERRAIN_CONTACT *contact, uint32 time)
{
    FUNCTION_MARKER(0x800AB0C4, "GAME.BIN");
    scene_entry(object)->parts.ai.terrain_hit = 1;
    actor_heading(object)->speed = 0;
    set_object_time(scene_entry(object)->node, time);
    return set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
}

uint32 contact_type_242(uint32 object, CONTACT_EVENT *reference, uint32 time)
{
    FUNCTION_MARKER(0x800BB848, "GAME.BIN");
    actor_placement(object);
    if (reference->flags & 0x20 && reference->kind == 32)
        round_state.level_complete = 1;
    return forward_contact(reference);
}

uint32 start_player_collision_window(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800B31B4, "GAME.BIN");
    PLAYER_STATE *stats = &scene_entry(object)->parts.player;
    uint32 result = stats->collision_time;
    if (!result)
    {
        stats->collision_time = time;
        release_collision_shape(scene_entry(object)->collision);
        result = setup_actor_collision(object, time, NULL);
    }
    return result;
}

uint32 capture_contact(uint32 object, uint32 kind)
{
    FUNCTION_MARKER(0x800AC640, "GAME.BIN");
    return write_contact_snapshot(object, kind, actor_schedule.contact_sequence);
}

uint32 contact_type_175(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x800A7CEC, "GAME.BIN");
    uint32 volume = record->kind == 32 ? 256 : 206;
    sound_adjust_pitch(scene_entry(object)->parts.voice, volume);
    native_pump();
    uint32 child = record->other_owner;
    if (scene_entry(child)->fire.pool_charge)
    {
        sound_play_resource(254, 255, 15, 30, 256, 0, 0);
        extinguish_actor(child);
        native_pump();
    }
    return forward_contact(record);
}

uint32 contact_type_241(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x800AAB84, "GAME.BIN");
    suspend_collision_shape(scene_entry(object)->collision);
    set_object_time(scene_entry(object)->node, time);
    set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){.y = (uint32)-1000});
    set_shape_model(scene_entry(object)->shape, 3619);
    scene_entry(object)->grid_effect.order_slot = 1;
    sound_play_at_node(3620, 255, 256, scene_entry(object)->node, time, 0);
    return forward_contact(record);
}

uint32 attenuate_strength_by_distance(uint32 first, uint32 second, uint32 radius, uint32 strength)
{
    FUNCTION_MARKER(0x800B8F08, "GAME.BIN");
    if (strength & 0x2000)
        return 0;
    sint32 distance = approximate_distance_xz(scene_node(first)->world.x, scene_node(first)->world.z, scene_node(second)->world.x, scene_node(second)->world.z);
    sint32 limit = (sint16)radius;
    if (distance >= limit)
        return 0;
    sint32 product = ((uint32)limit - (uint32)distance) * (uint32)(sint32)(sint16)strength;
    if (!limit)
        return native_missing_value(0x800B8F08, "BREAK 7 signed division by zero");
    if (limit == -1 && product == INT32_MIN)
        return native_missing_value(0x800B8F08, "BREAK 6 signed division overflow");
    return (uint32)(sint32)(sint16)(product / limit);
}

uint32 bounce_terrain_contact(uint32 object, const TERRAIN_CONTACT *contact, uint32 time)
{
    FUNCTION_MARKER(0x8009DE18, "GAME.BIN");
    uint32 node = scene_entry(object)->node;
    uint32 data = scene_entry(object)->terrain;
    set_object_time(node, time);
    if (terrain_collider(data)->normal[0])
    {
        node = scene_entry(object)->node;
        scene_node(node)->velocity.x = 0 - scene_node(node)->velocity.x;
    }
    if (terrain_collider(data)->normal[2])
    {
        node = scene_entry(object)->node;
        scene_node(node)->velocity.z = 0 - scene_node(node)->velocity.z;
    }
    update_velocity_flags(scene_entry(object)->node);
    return sound_play_at_node(1146, 64, 192, scene_entry(object)->node, time, 0);
}

uint32 contact_type_2(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x800AFF6C, "GAME.BIN");
    ACTOR_CONTACT *contact_state = &scene_entry(object)->parts.contact;
    uint32 source = record->other_owner;
    if (record->flags & 0x100000)
    {
        ACTOR_SLOT *slot = require_actor_slot(object);
        if (slot->health)
        {
            uint32 rate = projectile_damage(object, source);
            if (damage_actor(object, (uint32)(sint32)(sint16)rate, 0xFFFFFFFF))
            {
                start_actor_sinking(object, time);
                sound_play_at_node(416, 128, 256, scene_entry(object)->node, time, 0);
            }
        }
    }
    else
    {
        if (!(record->flags & 0x20040000))
            return 0;
        contact_state->last_time = time;
        contact_state->other_serial = record->other_serial;
    }
    return forward_contact(record);
}

static void deflect_ship(uint32 first, uint32 second, uint32 speed, uint32 time)
{
    FUNCTION_MARKER(0x800A2AEC, "GAME.BIN");
    SCENE_POSITION *second_position = world_position_ref(scene_node(scene_entry(second)->node), time);
    SCENE_POSITION *first_position = world_position_ref(scene_node(scene_entry(first)->node), time);
    uint32 first_z = first_position->z;
    uint32 second_z = second_position->z;
    uint32 first_x = first_position->x;
    uint32 second_x = second_position->x;
    POLAR_VECTOR polar = vector_polar(first_z - second_z, first_x - second_x);
    native_pump();
    ACTOR_HEADING *state = actor_heading(second);
    sint32 heading = (sint16)polar.angle;
    sint32 previous = (sint16)state->angle;
    if ((sint16)(heading < previous ? (uint32)(previous - heading) : (uint32)(heading - previous)) < 0x4000)
    {
        state = actor_heading(second);
        state->angle = polar.angle;
        state = actor_heading(second);
        state->speed = 0 - speed;
    }
    else
    {
        uint32 angle = polar.angle;
        state = actor_heading(second);
        state->angle = angle - 0x8000;
        state->speed = speed;
    }
}

uint32 contact_type_40(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x8009EF5C, "GAME.BIN");
    uint32 source = record->other_owner;
    if (record->flags & 0x10804400)
    {
        ACTOR_SLOT *slot = require_actor_slot(object);
        if (slot->health)
        {
            sint32 strength = (sint16)projectile_state(source)->damage;
            if (strength < 0)
            {
                uint32 first = scene_entry(object)->node;
                uint32 second = scene_entry(source)->node;
                uint32 radius = (sint32)(sint16)projectile_state(source)->size;
                strength = (sint16)attenuate_strength_by_distance(first, second, radius, (uint32)(sint32)(sint16)(0 - (uint32)strength));
            }
            if (strength >= 21)
            {
                slot = require_actor_slot(object);
                uint32 previous = slot->placement.heading;
                uint32 angle = scene_entry(object)->rotation->y;
                uint32 result = fire_weapon(object, 0, (uint32)(sint32)(sint16)(angle - previous), time);
                if (result)
                {
                    uint32 geometry = scene_entry(result)->shape;
                    projectile_state(result)->damage = (uint16)70;
                    set_shape_scale(geometry, 600);
                    native_pump();
                }
            }
        }
    }
    return forward_contact(record);
}

uint32 contact_type_239(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x800AC414, "GAME.BIN");
    uint32 source = record->other_owner;
    if (record->flags & 0x20)
    {
        PLAYER_STATE *stats = &scene_entry(source)->parts.player;
        uint32 multiplier = stats->power == 3 ? 1 : 2;
        if (scene_entry(object)->parts.type == 239)
        {
            if (record->kind == 32)
            {
                uint32 level = scene_entry(object)->parts.mode + 2;
                attach_player_233(source, multiplier * 375 * level, time);
            }
        }
        else
        {
            attach_player_233(source, multiplier * 750, time);
            damage_actor(object, 10, 0xFFFFFFFF);
        }
        uint32 child = scene_entry(object)->parts.peer;
        if (child && scene_entry(child)->parts.type == 238 && record->kind == 32)
        {
            scene_entry(child)->parts.mode = 1;
            scene_entry(scene_entry(object)->parts.peer)->parts.timer = time;
        }
    }
    return forward_contact(record);
}

uint32 contact_type_162(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x80094DA4, "GAME.BIN");
    if (record->flags & 0x10804400)
    {
        ACTOR_PLACEMENT *descriptor = actor_placement(object);
        uint32 source = record->other_owner;
        uint32 rate = projectile_damage(object, source);
        if (!descriptor->trigger && damage_actor(object, (uint32)(sint32)(sint16)rate, 0xFFFFFFFF))
            scene_entry(object)->parts.state = 3;
        sound_play_at_node(37, 128, 256, scene_entry(object)->node, time, 0);
        scene_entry(object)->parts.rocking.strength = 256;
        if (collision_shape(scene_entry(source)->collision)->category == 1024 && (sint32)time >= (sint32)actor_heading(object)->resume_time)
        {
            activate_trigger(descriptor->trigger, 0, time);
            native_pump();
            actor_heading(object)->resume_time = time + 250;
        }
        forward_contact(record);
    }
    else if (record->flags & 0x8020)
    {
        set_object_time(scene_entry(object)->node, time);
        capture_contact(object, 2);
        forward_contact(record);
    }
    scene_entry(object)->parts.rocking.strength = 192;
    return 192;
}

uint32 contact_type_15(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x800A8B44, "GAME.BIN");
    ACTOR_SLOT *slot;
    clear_actor_flag_8(require_actor_slot(object));
    if (record->flags & 0x10904400)
    {
        uint32 kind = scene_entry(object)->parts.type;
        uint32 source = record->other_owner;
        if (kind - 74 < 2 || kind - 76 < 2 || kind == 68 && (sint16)projectile_state(source)->kind == 6)
            return forward_contact(record);
        uint32 rate = projectile_damage(object, source);
        forward_contact(record);
        slot = require_actor_slot(object);
        uint32 result = slot->health;
        if (result)
        {
            result = damage_actor(object, (uint32)(sint32)(sint16)rate, 0xFFFFFFFF);
            if (result)
            {
                result = destroy_emplacement(object, time);
                native_pump();
            }
        }
        return result;
    }
    if (scene_entry(object)->parts.type - 15 >= 2)
        return forward_contact(record);
    uint32 shape = scene_entry(object)->collision;
    scene_entry(object)->parts.state = 3;
    suspend_collision_shape(shape);
    set_object_time(scene_entry(object)->node, time);
    set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
    forward_contact(record);
    fire_actor_weapon_preset(object, time);
    return destroy_actor_and_slot(object);
}

uint32 contact_type_157(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x800949FC, "GAME.BIN");
    if (record->flags & 0x10804400)
    {
        ACTOR_PLACEMENT *descriptor = actor_placement(object);
        uint32 source = record->other_owner;
        uint32 rate = projectile_damage(object, source);
        if (!descriptor->trigger && scene_entry(object)->parts.type - 172 >= 2 && damage_actor(object, (uint32)(sint32)(sint16)rate, 0xFFFFFFFF))
            scene_entry(object)->parts.state = 3;
        if (scene_entry(object)->parts.type == 157)
            sound_play_at_node(312, 128, 256, scene_entry(object)->node, time, 0);
        scene_entry(object)->parts.rocking.strength = 256;
        if (projectile_shooter(source)->type == 255 && (sint32)time >= (sint32)actor_heading(object)->resume_time)
        {
            activate_trigger(descriptor->trigger, 0, time);
            native_pump();
            actor_heading(object)->resume_time = time + 250;
        }
        forward_contact(record);
    }
    else if (record->flags & 0x18020)
    {
        set_object_time(scene_entry(object)->node, time);
        capture_contact(object, 2);
        forward_contact(record);
        if (scene_entry(object)->parts.type == 157)
            sound_play_at_node(312, 128, 256, scene_entry(object)->node, time, 0);
    }
    scene_entry(object)->parts.rocking.strength = 192;
    return 192;
}

uint32 contact_type_3(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x80091AC8, "GAME.BIN");
    if (record->flags & 0x10804400)
    {
        uint32 rate = projectile_damage(object, record->other_owner);
        forward_contact(record);
        sint32 narrow = (sint16)rate;
        if (damage_actor(object, narrow, 0xFFFFFFFF))
        {
            uint32 kind = scene_entry(object)->parts.type;
            if (kind < 3)
                return kind < 5;
            if (kind < 5)
            {
                clear_actor_health_and_collision(object, time);
                return spawn_destruction_actor(object, time);
            }
            if (kind != 10)
                return 10;
            clear_actor_health_and_collision(object, time);
            sound_play_at_node(2294, 128, 256, scene_entry(object)->node, time, 0);
            return spawn_actor_180_and_fragments(object, time);
        }
        if (narrow > 0 && scene_entry(object)->parts.type == 10)
            return sound_play_at_node(2294, 255, rate * 4 + 256 & 0xFFFC, scene_entry(object)->node, time, 0);
        return 10;
    }
    if (record->flags & 0x120)
    {
        set_object_time(scene_entry(object)->node, time);
        if (scene_entry(object)->parts.type == 3)
        {
            capture_contact(object, 1);
            forward_contact(record);
            uint32 contact_result = resolve_heading_contact(object, time);
            native_pump();
            return contact_result;
        }
        capture_contact(object, 2);
        forward_contact(record);
        uint32 contact_result = resolve_velocity_contact(object, time);
        native_pump();
        return contact_result;
    }
    return forward_contact(record);
}

uint32 contact_type_36(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x800AA198, "GAME.BIN");
    uint32 source = record->other_owner;
    set_object_time(scene_entry(object)->node, time);
    if (record->flags & 0x10804400)
    {
        ACTOR_SLOT *slot = require_actor_slot(object);
        if (slot->health)
        {
            source = record->other_owner;
            if ((sint16)projectile_state(source)->kind != 5)
            {
                sint32 rate = (sint16)projectile_damage(object, source);
                rate >>= 6;
                if (rate <= 0)
                    rate = 1;
                else
                    rate = (sint16)projectile_damage(object, source) >> 6;
                level_hud.health -= (uint32)rate << 6;
                if (damage_actor(object, rate, 0xFFFFFFFF))
                    start_clip_6_defeat(object, time);
            }
        }
        return forward_contact(record);
    }
    if (!(record->flags & 0x8020))
        return forward_contact(record);
    if (scene_entry(source)->parts.type != 255)
    {
        deflect_ship(object, source, 1500, time);
        actor_heading(source)->resume_time = time + 100;
    }
    ACTOR_SLOT *slot = require_actor_slot(object);
    if (slot->health)
    {
        slot = require_actor_slot(source);
        if (slot->health)
            damage_actor(source, 8, 0xFFFFFFFF);
    }
    forward_contact(record);
    return set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
}

uint32 contact_type_41(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x8009CC64, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    if (record->flags & 0x10804400)
    {
        ACTOR_SLOT *slot = require_actor_slot(object);
        if (slot->health && has_animation_table(object))
        {
            uint32 source = record->other_owner;
            if ((sint16)projectile_state(source)->kind != 5)
            {
                sint32 rate = (sint16)projectile_damage(object, source);
                rate /= 4;
                if (rate <= 0)
                    rate = 1;
                else
                    rate = (sint16)projectile_damage(object, source) / 4;
                level_hud.health -= (uint32)rate << 6;
                if (damage_actor(object, rate, 0xFFFFFFFF))
                {
                    uint32 duration;
                    if (scene_entry(scene_entry(object)->parts.peer)->parts.state == 29)
                    {
                        switch_actor_clip(object, 13, time);
                        queue_actor_clip(object, 11);
                        duration = 11000;
                    }
                    else
                    {
                        switch_actor_clip(object, 5, time);
                        queue_actor_clip(object, 11);
                        duration = 2500;
                    }
                    scene_entry(object)->parts.timer = time + duration;
                    uint32 node = scene_entry(object)->node;
                    scene_entry(object)->parts.state = 3;
                    set_node_velocity(node, (SCENE_VELOCITY){0});
                }
                else
                {
                    sint32 state = actor_animation(object)->queue.current;
                    if (state != 6 && state != 8)
                    {
                        sound_play_at_node(4689, 128, 256, scene_entry(object)->node, time, 0);
                        uint32 random = scene_random15();
                        native_pump();
                        switch_actor_clip(object, random & 1 ? 8 : 6, time);
                        queue_actor_clip(object, 3);
                        scene_entry(object)->parts.state = 30;
                    }
                }
            }
        }
    }
    return forward_contact(record);
}

uint32 contact_type_33(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x800A0010, "GAME.BIN");
    ACTOR_CONTACT *contact_state = &scene_entry(object)->parts.contact;
    set_object_time(scene_entry(object)->node, time);
    if (record->flags & 0x10804400)
    {
        ACTOR_PARTS *parts = &scene_entry(object)->parts;
        uint32 source = record->other_owner;
        if (!(parts->children[0].health | parts->children[1].health))
        {
            ACTOR_SLOT *slot = require_actor_slot(object);
            if (slot->health)
            {
                ACTOR_HEADING *state = actor_heading(object);
                uint32 source_node = scene_entry(source)->node;
                uint32 heading = state->angle;
                set_object_time(source_node, time);
                sint32 angle = (sint16)(projectile_state(source)->heading - (heading - 0x8000));
                if (angle < 0)
                    angle = -angle;
                if (angle < 4096)
                {
                    uint32 rate = projectile_damage(object, source) << 16;
                    level_hud.health -= (uint32)((sint32)rate >> 12);
                    if (damage_actor(object, (uint32)((sint32)rate >> 18), 0xFFFFFFFF))
                    {
                        set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
                        switch_actor_clip(object, 4, time);
                        queue_actor_clip(object, 0);
                        uint32 node = scene_entry(object)->node;
                        scene_entry(object)->parts.state = 3;
                        set_node_velocity(node, (SCENE_VELOCITY){.y = (uint32)-1000});
                        spawn_blast_column(scene_entry(object)->node, time, 15, 100, 4096, 450);
                        sound_play_at_node(2530, 255, 128, scene_entry(object)->node, time, 0);
                        release_actor_group_and_health_bar(object);
                    }
                }
            }
        }
        return forward_contact(record);
    }
    if (!(record->flags & 0x8020))
        return forward_contact(record);
    uint32 source = record->other_owner;
    contact_state->last_time = time;
    contact_state->other_serial = record->other_serial;
    ACTOR_SLOT *slot = require_actor_slot(source);
    if (slot->health)
        damage_actor(source, 16, 0xFFFFFFFF);
    capture_contact(object, 2);
    forward_contact(record);
    uint32 contact_result = resolve_velocity_contact(object, time);
    native_pump();
    return contact_result;
}

uint32 contact_type_37(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x8009C9E0, "GAME.BIN");
    uint32 source = record->other_owner;
    set_object_time(scene_entry(object)->node, time);
    if (record->flags & 0x10804400)
    {
        sound_play_at_node(177, 128, 256, scene_entry(object)->node, time, 0);
        if (scene_entry(object)->parts.state == 6)
            scene_entry(object)->parts.state = 4;
        if (scene_entry(object)->parts.peer)
        {
            ACTOR_SLOT *slot = require_actor_slot(object);
            if (slot->health)
            {
                uint32 rate = projectile_damage(object, record->other_owner);
                if (damage_actor(object, (uint32)(sint32)(sint16)rate, 0xFFFFFFFF))
                {
                    uint32 parent = scene_entry(object)->parts.peer;
                    scene_entry(object)->parts.state = 3;
                    scene_entry(object)->parts.timer = time + 1500;
                    uint32 health = actor_base_health(scene_entry(parent)->parts.type);
                    parent = scene_entry(object)->parts.peer;
                    health &= 0xFFFF;
                    level_hud.maximum_health = health;
                    level_hud.health = health;
                    slot = require_actor_slot(parent);
                    slot->health = (uint16)(health * 2);
                }
            }
        }
        return forward_contact(record);
    }
    if (!(record->flags & 0x8020))
        return forward_contact(record);
    ACTOR_SLOT *slot = require_actor_slot(object);
    if (slot->health)
    {
        deflect_ship(object, source, 1500, time);
        actor_heading(source)->resume_time = time + 500;
    }
    else
    {
        deflect_ship(object, source, 500, time);
        actor_heading(source)->resume_time = time + 100;
    }
    slot = require_actor_slot(object);
    if (slot->health)
    {
        slot = require_actor_slot(source);
        if (slot->health)
            damage_actor(source, 64, 0xFFFFFFFF);
    }
    forward_contact(record);
    return set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
}

uint32 contact_child_159(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x800A7440, "GAME.BIN");
    ACTOR_CONTACT *contact_state = &scene_entry(object)->parts.contact;
    uint32 source = record->other_owner;
    if (record->flags & 0x8000)
    {
        forward_contact(record);
        ACTOR_SLOT *slot = require_actor_slot(source);
        if (slot->health)
            damage_actor(source, 64, 0xFFFFFFFF);
        sound_play_at_node(231, 128, 256, scene_entry(object)->node, time, 0);
        slot = require_actor_slot(source);
        if (slot->health)
        {
            set_object_time(scene_entry(object)->node, time);
            SCENE_POSITION *first = world_position_ref(scene_node(scene_entry(source)->node), time);
            SCENE_POSITION *second = world_position_ref(scene_node(scene_entry(object)->node), time);
            uint32 first_z = first->z;
            uint32 second_z = second->z;
            uint32 first_x = first->x;
            uint32 second_x = second->x;
            POLAR_VECTOR polar = vector_polar((sint32)(first_z - second_z), (sint32)(first_x - second_x));
            if ((sint32)time < (sint32)(scene_entry(source)->parts.contact.last_time + 250) && scene_entry(source)->parts.contact.other_serial == contact_state->serial)
            {
                ACTOR_HEADING *data = actor_heading(source);
                data->speed += 1000;
                set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
            }
            else
            {
                ACTOR_HEADING *data = actor_heading(source);
                sint32 angle = (sint16)polar.angle;
                sint32 previous = (sint16)data->angle;
                if (((uint32)(angle - previous < 0 ? previous - angle : angle - previous) & 0xFFFF) < 0x4000)
                {
                    data = actor_heading(source);
                    data->angle = polar.angle;
                    actor_heading(source)->speed = 5000;
                }
                else
                {
                    uint32 heading = polar.angle;
                    data = actor_heading(source);
                    data->angle = heading - 0x8000;
                    actor_heading(source)->speed = -5000;
                }
            }
        }
        uint32 result = time + 250;
        actor_heading(source)->resume_time = result;
        return result;
    }
    if (record->flags & 0x20)
    {
        forward_contact(record);
        sound_play_at_node(231, 128, 256, scene_entry(object)->node, time, 0);
        contact_state->last_time = time;
        uint32 result = record->other_serial;
        contact_state->other_serial = result;
        return result;
    }
    return forward_contact(record);
}

uint32 contact_type_32(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x8009C018, "GAME.BIN");
    uint32 source = record->other_owner;
    set_object_time(scene_entry(object)->node, time);
    if (record->flags & 0x10904400)
    {
        ACTOR_SLOT *slot = require_actor_slot(object);
        if (!slot->health)
            return forward_contact(record);
        if (boss_turrets_alive())
            return forward_contact(record);
        source = record->other_owner;
        sint32 rate = (sint16)projectile_damage(object, source);
        sint32 kind = (sint16)projectile_state(source)->kind;
        if (kind == 5)
            rate /= 8;
        else if (kind == 4)
            rate /= 4;
        damage_actor(object, (uint32)(sint32)(sint16)rate, 0xFFFFFFFF);
        slot = require_actor_slot(object);
        uint32 health = slot->health;
        level_hud.health -= (uint32)rate << 6;
        if (!health)
        {
            set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
            uint32 node = find_scene_part(scene_parent(scene_entry(object)->node), 66002);
            set_object_time(node, time);
            set_node_velocity(node, (SCENE_VELOCITY){.y = 3000});
            sound_play_at_node(417, 255, 256, scene_entry(object)->node, time, 0);
            scene_entry(object)->parts.state = 3;
            scene_entry(object)->parts.timer = time + 2666;
        }
        return forward_contact(record);
    }
    if (record->flags & 0x8020)
    {
        ACTOR_SLOT *slot = require_actor_slot(object);
        if (slot->health)
        {
            slot = require_actor_slot(source);
            if (slot->health)
                damage_actor(source, 10, 0xFFFFFFFF);
        }
    }
    return forward_contact(record);
}

uint32 contact_child_36(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x800AA390, "GAME.BIN");
    ACTOR_CONTACT *contact_state = &scene_entry(object)->parts.contact;
    uint32 flags = record->flags;
    ACTOR_PARTS *parts = &scene_entry(object)->parts;
    uint32 source = record->other_owner;
    uint32 parent = parts->child_parent;
    if (flags & 0x8020)
    {
        set_object_time(scene_entry(source)->node, time);
        set_object_time(scene_entry(object)->node, time);
        contact_state->last_time = time;
        contact_state->other_serial = record->other_serial;
        if ((sint32)time < (sint32)(scene_entry(source)->parts.contact.last_time + 50))
        {
            actor_heading(source)->speed = 0;
            ACTOR_SLOT *slot = require_actor_slot(parent);
            if (!slot->health)
                suspend_collision_shape(scene_entry(object)->collision);
        }
        else
        {
            ACTOR_SLOT *slot = require_actor_slot(parent);
            if (slot->health)
            {
                slot = require_actor_slot(source);
                if (slot->health)
                    damage_actor(source, 8, 0xFFFFFFFF);
            }
            else
            {
                deflect_ship(object, source, 500, time);
                actor_heading(source)->resume_time = time + 100;
            }
        }
        scene_entry(source)->parts.contact.last_time = time;
        scene_entry(source)->parts.contact.other_serial = contact_state->serial;
        forward_contact(record);
        return set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
    }
    if (!(flags & 0x10804400))
        return forward_contact(record);
    sint32 rate = (sint16)projectile_damage(object, source);
    forward_contact(record);
    ACTOR_SLOT *slot = require_actor_slot(parent);
    uint32 health = slot->health;
    if (!health)
        return health;
    level_hud.health -= (uint32)rate << 6;
    if (damage_actor(parent, rate, 0xFFFFFFFF))
        return start_clip_6_defeat(parent, time);
    if (rate < 36)
        return 1;
    return sound_play_at_node(3616, 255, 256, scene_entry(object)->node, time, 0);
}

uint32 contact_type_39(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x8009F090, "GAME.BIN");
    ACTOR_CONTACT *contact_state = &scene_entry(object)->parts.contact;
    set_object_time(scene_entry(object)->node, time);
    if (record->flags & 0x10804400)
    {
        uint32 source = record->other_owner;
        if ((sint16)projectile_state(source)->subtype == 9)
        {
            ACTOR_SLOT *slot = require_actor_slot(object);
            if (slot->health)
            {
                NODE_ROTATION *rotation = scene_entry(object)->rotation;
                uint32 heading = rotation->y;
                set_object_time(scene_entry(source)->node, time);
                sint32 half = (sint16)projectile_state(source)->damage / 2;
                sint32 angle = (sint16)(projectile_state(source)->heading - (heading - 0x8000));
                if (angle < 0)
                    angle = -angle;
                uint32 rate = half;
                if (angle > 4096)
                    rate = (uint32)(half < 0 ? half + 3 : half) >> 2;
                sound_play_at_node(3135, 255, 256, scene_entry(object)->node, time, 0);
                sint32 narrow = (sint16)rate;
                if (narrow >= 0)
                {
                    level_hud.health -= (uint32)narrow << 6;
                    if (damage_actor(object, narrow, 0xFFFFFFFF))
                    {
                        sound_stop_voice(scene_entry(object)->parts.voice);
                        slot = require_actor_slot(object);
                        scene_entry(object)->parts.state = 3;
                        slot->placement.mode = 1;
                        set_rotation_rates(rotation, 0, 0, 0, 1);
                        uint32 node = find_scene_part(scene_parent(scene_entry(object)->node), 65846);
                        set_object_time(node, time);
                        set_node_position(node, (SCENE_POSITION){.y = (uint32)-1000}, time);
                        set_node_velocity(node, (SCENE_VELOCITY){.y = 200});
                        cancel_event(&scene_entry(object)->event);
                        queue_scene_event(object, 0, time + 50);
                    }
                }
            }
        }
    }
    else if (record->flags & 0x8020)
    {
        contact_state->last_time = time;
        contact_state->other_serial = record->other_serial;
        capture_contact(object, 2);
    }
    return forward_contact(record);
}

uint32 contact_type_13(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x800963B4, "GAME.BIN");
    ACTOR_CONTACT *contact_state = &scene_entry(object)->parts.contact;
    uint32 flags = record->flags;
    uint32 source = record->other_owner;
    if (!(flags & 0x400180A0))
        return forward_contact(record);
    uint32 kind = scene_entry(object)->parts.type;
    uint32 special = kind == 13;
    if (!special)
    {
        uint32 parent = scene_entry(object)->parts.peer;
        if (parent)
            special = scene_entry(parent)->parts.type == 174;
    }
    if (special)
    {
        if (flags & 0x20)
        {
            uint32 damage = scene_entry(source)->parts.player.power == 3 ? 3 : 24;
            if (damage_actor(source, damage, 0xFFFFFFFF))
                begin_player_sinking(source, time);
        }
        else if (flags & 0x80)
        {
            if (damage_actor(source, 24, 0xFFFFFFFF))
                start_actor_sinking(source, time);
        }
        else if (flags & 0x8000)
        {
            if (damage_actor(source, 24, 0xFFFFFFFF))
                begin_ship_sinking(source, time);
        }
        if (scene_entry(object)->parts.type == 13)
            sound_play_at_node(2419, 128, 256, scene_entry(object)->node, time, 0);
    }
    forward_contact(record);
    if (scene_entry(object)->parts.type == 255)
        return 255;
    set_object_time(scene_entry(object)->node, time);
    SCENE_VELOCITY impact = node_velocity(scene_entry(object)->node);
    set_object_time(scene_entry(source)->node, time);
    SCENE_VELOCITY response = node_velocity(scene_entry(source)->node);
    /* original reads normals after releasing the collision record */
    if (!impact.x && record->normal[0])
        response.x = 0 - response.x;
    else if (!impact.z && record->normal[2])
        response.z = 0 - response.z;
    else
    {
        response.z = impact.z << 2;
        response.x = impact.x << 2;
    }
    SCENE_POSITION *first = world_position_ref(scene_node(scene_entry(object)->node), time);
    SCENE_POSITION *second = world_position_ref(scene_node(scene_entry(source)->node), time);
    sint32 first_x = first->x;
    sint32 second_x = second->x;
    if (second_x < first_x && (sint32)response.x > 0)
        response.x = 0;
    if (first_x < second_x && (sint32)response.x < 0)
        response.x = 0;
    sint32 first_z = first->z;
    sint32 second_z = second->z;
    if (second_z < first_z && (sint32)response.z > 0)
        response.z = 0;
    if (first_z < second_z && (sint32)response.z < 0)
        response.z = 0;
    set_node_velocity(scene_entry(source)->node, response);
    ACTOR_HEADING *data = actor_heading(source);
    data->speed = (sint32)data->speed / 2;
    actor_heading(source)->resume_time = time + 50;
    contact_state->last_time = time;
    uint32 result = record->other_serial;
    contact_state->other_serial = result;
    return result;
}

uint32 contact_type_6(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x800AB120, "GAME.BIN");
    ACTOR_CONTACT *contact_state = &scene_entry(object)->parts.contact;
    ACTOR_SLOT *slot = require_actor_slot(object);
    if (actor_has_flag_8(slot) == 1)
    {
        clear_actor_flag_8(require_actor_slot(object));
        if (!(scene_entry(object)->event.link != NULL))
            schedule_default_actor_event(object, 0, time + scene_entry(object)->parts.update_period);
    }
    uint32 flags = record->flags;
    uint32 source = record->other_owner;
    if (flags & 0x10904400)
    {
        ACTOR_AI *state = &scene_entry(object)->parts.ai;
        uint32 kind = state->mode;
        if (kind == 4)
        {
            state->deadline = time + 5000;
            kind = state->mode;
        }
        if (kind == 5)
            state->deadline -= 500;
        if (scene_entry(object)->parts.type == 6)
            goto release_record;
        slot = require_actor_slot(object);
        if (!slot->health)
            goto release_record;
        uint32 damage = projectile_damage(object, source);
        if (!damage_actor(object, (uint32)(sint32)(sint16)damage, 0xFFFFFFFF))
            goto release_record;
        emit_rotated_effect_450(scene_entry(object)->node, 600, 6, time);
        sound_play_at_node(416, 255, 256, scene_entry(object)->node, time, 0);
        goto release_record;
    }
    if (flags & 0x20040000)
    {
        contact_state->last_time = time;
        contact_state->other_serial = record->other_serial;
        goto release_record;
    }
    if (flags & 0x18024)
    {
        if (scene_entry(object)->parts.type == 11)
        {
            sound_play_at_node(31, 128, 256, scene_entry(object)->node, time, 0);
            goto release_record;
        }
        if (flags & 0x10000)
        {
            set_object_time(scene_entry(object)->node, time);
            actor_heading(object)->speed = 0;
            set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
            goto release_record;
        }
        set_object_time(scene_entry(object)->node, time);
        capture_contact(object, 1);
        forward_contact(record);
        resolve_heading_contact(object, time);
        native_pump();
        if (scene_entry(object)->fire.pool_charge && !scene_entry(source)->fire.pool_charge)
            ignite_actor(source, time);
        goto record_contact;
    }
    if (flags & 2)
    {
        set_object_time(scene_entry(object)->node, time);
        capture_contact(object, 1);
        forward_contact(record);
        resolve_heading_contact(object, time);
        native_pump();
        goto record_contact;
    }
    if (!(flags & 0x200))
        goto release_record;
    set_object_time(scene_entry(object)->node, time);
    forward_contact(record);
    slot = require_actor_slot(object);
    if (slot->health)
    {
        ACTOR_HEADING *angles = actor_heading(object);
        uint32 node = scene_entry(object)->node;
        apply_ship_heading(object, angles, angles->speed, node);
    }
    else
        suspend_collision_shape(scene_entry(object)->collision);
record_contact:
    contact_state->last_time = time;
    contact_state->other_serial = record->other_serial;
    goto finish;
release_record:
    forward_contact(record);
finish:
    slot = require_actor_slot(object);
    uint32 result = slot->health;
    if (!result)
        return begin_ship_sinking(object, time);
    return result;
}

uint32 contact_child_33(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x800A0278, "GAME.BIN");
    ACTOR_CONTACT *contact_state = &scene_entry(object)->parts.contact;
    uint32 flags = record->flags;
    uint32 source = record->other_owner;
    uint32 owner = scene_entry(object)->parts.child_parent;
    if (flags & 0x8020)
    {
        set_object_time(scene_entry(source)->node, time);
        set_object_time(scene_entry(object)->node, time);
        contact_state->last_time = time;
        contact_state->other_serial = record->other_serial;
        if ((sint32)time < (sint32)(scene_entry(source)->parts.contact.last_time + 50))
            actor_heading(source)->speed = 0;
        else
        {
            ACTOR_SLOT *slot = require_actor_slot(source);
            if (slot->health)
                damage_actor(source, 16, 0xFFFFFFFF);
        }
        scene_entry(source)->parts.contact.last_time = time;
        uint32 contact = contact_state->serial;
        ACTOR_HEADING *data = actor_heading(source);
        scene_entry(source)->parts.contact.other_serial = contact;
        data->resume_time = time + 300;
        set_ai_mode(&scene_entry(owner)->parts.ai, 5);
        scene_entry(owner)->parts.ai.deadline = time + 1000;
        scene_entry(owner)->parts.ai.next_mode = 3;
        forward_contact(record);
        set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
        switch_actor_clip(owner, 2, time);
        queue_actor_clip(owner, 3);
        queue_actor_clip(owner, 0);
        return 0;
    }
    if (!(flags & 0x10804400))
        return forward_contact(record);
    if ((sint16)projectile_state(source)->subtype == 9)
    {
        disable_contact_pair(scene_entry(source)->collision, scene_entry(object)->collision);
        return forward_contact(record);
    }
    uint32 damage = projectile_damage(object, source) << 5;
    forward_contact(record);
    uint32 current_owner = scene_entry(object)->parts.child_parent;
    ACTOR_CHILD *children = scene_entry(current_owner)->parts.children;
    uint32 field;
    uint32 shape;
    uint32 effect;
    uint32 flag;
    if (contact_state->serial == children[0].serial)
    {
        field = 0;
        shape = find_scene_part(current_owner, 0x100D2);
        flag = 1;
    }
    else
    {
        field = 1;
        shape = find_scene_part(current_owner, 0x100D7);
        flag = 2;
    }
    sint32 amount = (sint16)damage;
    if (amount < children[field].health)
    {
        children[field].health = (uint16)(children[field].health - damage);
        uint32 result = level_hud.health - amount;
        scene_shape(shape)->flags = (uint16)(scene_shape(shape)->flags | 0x4000);
        level_hud.health = result;
        return result;
    }
    children[field].serial = 0xFFFF;
    children[field].health = 0;
    uint32 index = children[field].index;
    children[field].index = 0xFF;
    effect = find_scene_part(current_owner, field ? 0x100C3 : 0x100BF);
    ACTOR_SLOT *slot = require_actor_slot(owner);
    slot->respawn_flags |= (uint8)flag;
    if (index != 255)
    {
        uint32 *child = child_slot_at(index);
        if (*child == object)
            *child = 0;
    }
    sound_play_at_node(2530, 191, 256, scene_entry(object)->node, time, 0);
    uint32 result = destroy_actor_and_slot(object);
    if (shape)
    {
        set_shape_model(shape, 163);
        return spawn_blast_column(effect, time, 10, 100, 1024, 225);
    }
    return result;
}
