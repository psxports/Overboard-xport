#include "player_contacts.h"
#include "collision_slots.h"
#include "actor_slots.h"
#include "frame.h"
#include "world_grid.h"
#include "session.h"
#include "results.h"
#include "native_runtime.h"
#include "scene_matrices.h"
#include "sound.h"
#include "fixed_angles.h"
#include "xport.h"
#include "psx.h"
#include "actors.h"
#include "heap_blocks.h"
#include "sprite_packets.h"
#include "collectibles.h"
#include "player_ship.h"
#include "actor_contacts.h"
#include "actor_damage.h"
#include "particle_effects.h"
#include "contact_response.h"
#include "actor_lifecycle.h"
#include "actor_setup.h"

static void set_contact_motion(uint32 player, uint32 owner, uint32 time)
{
    ACTOR_SLOT *slot = require_actor_slot(owner);
    uint32 heading = slot->placement.heading;
    actor_heading(player)->angle = heading - 0x8000;
    actor_heading(player)->speed = 3500;
    actor_heading(player)->resume_time = time + 500;
}

static sint32 neighbor_height(const sint32 heights[9], uint32 direction)
{
    static const uint8 indices[4] = {7, 3, 1, 5};
    return heights[indices[direction]];
}

uint32 contact_type_161(uint32 owner, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x800B51B0, "GAME.BIN");
    uint32 player = record->other_owner;
    PLAYER_STATE *stats = &scene_entry(player)->parts.player;
    set_object_time(scene_entry(owner)->node, time);
    set_object_time(scene_entry(player)->node, time);
    if (record->kind == 32)
    {
        SCENE_POSITION contact_position = advance_node_position(scene_entry(player)->node, time);
        if (stats->requested_power == 1 || contact_position.y)
            goto finish;
        if (!(sint16)stats->passage_motion)
        {
            if (scene_entry(owner)->parts.type != 161)
                goto finish;
            set_contact_motion(player, owner, time);
            set_terrain_collision_enabled(scene_entry(player)->terrain, 0);
            increment_effect_counter(&scene_entry(player)->grid_effect);
            increment_effect_counter(&scene_entry(scene_entry(player)->parts.attachments[0])->grid_effect);
            increment_effect_counter(&scene_entry(scene_entry(player)->parts.attachments[1])->grid_effect);
            if (stats->requested_power)
                stats->power_remaining = 1;
            stats->passage_active = (uint16)0xFFFF;
            stats->passage_motion = (uint16)1;
            stats->passage_slot = (uint16)0xFFFF;
            release_collision_shape(scene_entry(player)->collision);
            setup_actor_collision(player, time, NULL);
            stats->passage_motion = (uint16)0;
            SCENE_POSITION origin = advance_node_position(scene_entry(owner)->node, time);
            set_node_position(scene_entry(player)->node, origin, time);
            stats->recoil[2] = 0;
            stats->recoil[1] = 0;
            stats->recoil[0] = 0;
            goto finish;
        }
        sint32 owner_slot = actor_slot_index(owner);
        if ((sint16)stats->passage_slot == owner_slot)
        {
            set_contact_motion(player, owner, time);
            SCENE_POSITION world_position = node_world_position(scene_entry(owner)->node, time);
            set_node_position(scene_entry(player)->node, world_position, time);
            goto finish;
        }
        if (actor_slot_at(owner_slot)->placement.group)
            goto finish;
        if (scene_entry(owner)->parts.type == 161)
        {
            stats->passage_slot = (uint16)owner_slot;
            goto finish;
        }
        SCENE_POSITION *position = world_position_ref(scene_node(scene_entry(owner)->node), time);
        sint32 heights[9];
        terrain_read_window(position, 1, 1, heights);
        ACTOR_HEADING *motion = actor_heading(player);
        uint32 heading = motion->angle;
        uint32 direction = heading >> 14;
        if (neighbor_height(heights, direction) < -1919)
        {
            motion->angle = heading - 0x8000;
            uint32 pitch = scene_random15() - 128 & 255;
            native_pump();
            sound_play_resource(177, 128, 15, 15, pitch, 0, 0);
            goto finish;
        }
        if (neighbor_height(heights, direction ^ 2) >= -1919)
            goto finish;
        SCENE_POSITION owner_position = node_world_position(scene_entry(owner)->node, time);
        set_node_position(scene_entry(player)->node, owner_position, time);
        sound_play_resource(177, 128, 15, 15, 256, 0, 0);
        uint32 turn;
        if (neighbor_height(heights, direction - 1 & 3) >= -1919)
            turn = 0x4000;
        else if (neighbor_height(heights, direction + 1 & 3) >= -1919)
            turn = -0x4000;
        else
            turn = -0x8000;
        motion = actor_heading(player);
        motion->angle += turn;
    }
    else if (record->kind == 16)
    {
        stats->recoil[2] = 0;
        stats->recoil[1] = 0;
        stats->recoil[0] = 0;
        SCENE_POSITION contact_position = advance_node_position(scene_entry(player)->node, time);
        if (stats->requested_power == 1 || contact_position.y || (sint16)stats->passage_active != -1)
            goto finish;
        if ((sint16)stats->passage_motion)
        {
            if ((sint16)stats->passage_slot != actor_slot_index(owner))
                goto finish;
            actor_heading(player)->speed = 1500;
            stats->passage_motion = (uint16)0;
            actor_heading(player)->resume_time = time + 500;
            scene_entry(player)->grid_effect.hidden = 0;
            scene_entry(scene_entry(player)->parts.attachments[0])->grid_effect.hidden = 0;
            scene_entry(scene_entry(player)->parts.attachments[1])->grid_effect.hidden = 0;
            stats->passage_slot = (uint16)0xFFFF;
            stats->passage_active = (uint16)0;
            release_collision_shape(scene_entry(player)->collision);
            setup_actor_collision(player, time, NULL);
            sound_play_resource(32, 128, 15, 15, 256, 0, 0);
            sound_adjust_volume(scene_entry(owner)->parts.voice, 128);
            reverb_mute();
        }
        else if (scene_entry(owner)->parts.type == 161)
        {
            ACTOR_SLOT *slot = require_actor_slot(owner);
            if (slot->placement.group)
            {
                ACTOR_SLOT *member = slot->group_next;
                XASSERT(member);
                if (!member)
                    native_missing(0x800CBA48, 1, 0);
                uint32 target_slot = (uint32)(member - actor_slots);
                SCENE_POSITION *position = world_position_ref(scene_node(scene_entry(player)->node), time);
                destroy_world_surface(member->placement.position.x, member->placement.position.z);
                native_pump();
                uint32 dz = member->placement.position.z - position->z;
                uint32 dx = member->placement.position.x - position->x;
                POLAR_VECTOR polar = vector_polar((sint32)dz, (sint32)dx);
                uint32 travel = (polar.distance << 10) / 10000;
                actor_heading(player)->angle = polar.angle;
                actor_heading(player)->resume_time = time + travel;
                stats->passage_slot = (uint16)target_slot;
            }
            else
            {
                stats->passage_slot = (uint16)0xFFFF;
                actor_heading(player)->resume_time = time + 100000;
            }
            actor_heading(player)->speed = 10000;
            sint32 motion = actor_heading(player)->speed;
            if (motion <= 0)
                motion = 1;
            stats->passage_motion = (uint16)motion;
            sound_play_resource(31, 128, 15, 15, 256, 0, 0);
            reverb_restore();
            set_reverb_depth_byte(127);
            native_pump();
            sound_adjust_volume(scene_entry(owner)->parts.voice, 32);
        }
    }
finish:
    uint32 result = forward_contact(record);
    return result;
}

static uint32 heading_contact_weight(uint32 first, uint32 second)
{
    sint32 difference = (sint16)(first - second);
    if (difference < 0)
        difference = -difference;
    uint32 value = difference;
    if (value < 0x4000)
        value = 0x8000 - value;
    value = value - 0x4000 & 0xFFFF;
    return value < 0x800 ? 0x800 : value;
}

static uint32 heading_gap(uint32 first, uint32 second)
{
    sint32 difference = (sint32)(first & 0x7FFF) - (sint32)(second & 0x7FFF);
    if (difference < 0)
        difference = -difference;
    return (uint32)difference > 0x4000 ? 0x8000 - (uint32)difference : (uint32)difference;
}

uint32 resolve_heading_contact(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800AC6F8, "GAME.BIN");
    ACTOR_CONTACT *contact_state = &scene_entry(object)->parts.contact;
    uint32 recorded_id = actor_schedule.contacts[1].serial;
    uint32 object_id = contact_state->serial;
    CONTACT_MOTION *other = &actor_schedule.contacts[recorded_id == object_id ? 0 : 1];
    CONTACT_MOTION *self = &actor_schedule.contacts[recorded_id == object_id ? 1 : 0];
    const ACTOR_MODEL *second_resource = self->model;
    const ACTOR_MODEL *first_resource = other->model;
    if ((sint32)(time - 4) < (sint32)contact_state->last_time)
    {
        if (contact_state->other_serial == other->serial)
        {
            actor_heading(object)->speed = 0;
            return set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
        }
        actor_heading(object)->speed = 0;
        return set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
    }
    if ((sint32)contact_state->last_time < (sint32)(time - 500))
        sound_play_at_node(1146, 128, 256, scene_entry(object)->node, time, 0);
    uint32 second_heading = self->heading;
    if ((sint32)self->speed < 0)
        second_heading = second_heading - 0x8000 & 0xFFFF;
    uint32 first_heading = other->heading;
    if ((sint32)other->speed < 0)
        first_heading = first_heading - 0x8000 & 0xFFFF;
    SCENE_POSITION *second_position = world_position_ref(&self->node, time);
    SCENE_POSITION *first_position = world_position_ref(&other->node, time);
    uint32 dz = first_position->z - second_position->z;
    uint32 dx = first_position->x - second_position->x;
    POLAR_VECTOR polar = vector_polar((sint32)dz, (sint32)dx);
    uint32 heading = polar.angle;
    uint32 opposite = heading + 0x8000 & 0xFFFF;
    uint32 gap = heading_gap(second_heading, first_heading);
    uint32 reverse_gap = heading_gap(first_heading, second_heading);
    uint32 side = self->heading - heading + 0x4000 & 0xFFFF;
    uint32 weight = heading_contact_weight(second_heading, heading);
    uint32 other_weight = heading_contact_weight(first_heading, opposite);
    if (gap > 0x3800 && weight > 0x3800)
    {
        gap = gap + ((0x4000 - gap) >> 1) & 0xFFFF;
        weight = weight + ((0x4000 - weight) >> 1) & 0xFFFF;
    }
    if (reverse_gap > 0x3800 && other_weight > 0x3800)
    {
        reverse_gap = reverse_gap + ((0x4000 - reverse_gap) >> 1) & 0xFFFF;
        other_weight = other_weight + ((0x4000 - other_weight) >> 1) & 0xFFFF;
    }
    SCENE_VELOCITY a = other->node.velocity;
    SCENE_VELOCITY b = self->node.velocity;
    SCENE_VELOCITY difference = {b.x - a.x, 0, b.z - a.z};
    SCENE_VELOCITY average = {(uint32)((sint32)(b.x + a.x) >> 1), 0, (uint32)((sint32)(b.z + a.z) >> 1)};
    sint32 heading_sum = (sint16)self->heading + (sint16)other->heading;
    MATRIX matrix = heading_basis((uint16)(heading_sum >> 1));
    /* preserve signed overflow checks on the discarded average */
    inverse_transform_vector_q14(average, &matrix);
    native_pump();
    MATRIX local_matrix = node_world_basis(&self->node);
    SCENE_VELOCITY transformed = inverse_transform_vector_q14(difference, &local_matrix);
    native_pump();
    sint32 product;
    uint32 impulse = transformed.z + ((sint32)((gap - 0x2000) * transformed.z)) / 65536;
    XASSERT(first_resource && second_resource);
    if (!first_resource || !second_resource)
        return native_missing_value(0x800AC648, "incomplete contact pair");
    uint32 scaled = impulse;
    if ((uint32)first_resource->mass < (uint32)second_resource->mass)
    {
        product = ((sint16)impulse) * (uint32)first_resource->mass;
        if (!second_resource->mass)
            return native_missing_value(0x800AC6F8, "BREAK 7 collision mass division by zero");
        scaled = product / (sint32)(uint32)second_resource->mass;
    }
    sint32 magnitude = ((sint32)(((sint16)scaled) * weight)) / 16384;
    if (magnitude < 0)
        magnitude = -magnitude;
    if ((sint16)magnitude <= 0)
        magnitude = 1;
    ACTOR_HEADING *motion = actor_heading(object);
    if (side & 0x8000)
    {
        motion->speed += (uint32)(sint32)(sint16)magnitude;
        motion = actor_heading(object);
        if ((sint32)motion->speed >= 3001)
            motion->speed = 3000;
    }
    else
    {
        motion->speed -= (uint32)(sint32)(sint16)magnitude;
        motion = actor_heading(object);
        if ((sint32)motion->speed < -2000)
            motion->speed = -2000;
    }
    sint32 duration = (sint16)magnitude >> 3;
    motion = actor_heading(object);
    if (duration < 25)
        duration = 25;
    duration = (sint16)duration;
    if (duration >= 401)
        duration = 400;
    motion->resume_time = time + duration;
    uint32 damping = (second_resource->damping + first_resource->damping) >> 1;
    if (damping > 128)
    {
        motion = actor_heading(object);
        motion->speed = ((sint32)(motion->speed * (256 - damping))) >> 7;
    }
    else if (damping < 128)
    {
        motion = actor_heading(object);
        uint32 delta = motion->speed - self->speed;
        if ((sint32)delta < 0)
            delta = self->speed - motion->speed;
        motion->speed = (uint32)(((sint32)(delta * (128 - damping))) >> 7) + ((sint32)self->speed < (sint32)motion->speed ? self->speed : motion->speed);
        actor_heading(object)->resume_time = 0;
    }
    motion = actor_heading(object);
    uint32 adjusted_heading = motion->angle;
    if ((sint32)motion->speed < 0)
        adjusted_heading = adjusted_heading - 0x8000 & 0xFFFF;
    uint32 turn = (sint32)weight < (sint32)((sint16)(gap < 0x2000 ? gap + 0x2000 : 0x6000 - gap)) ? weight : 0x4000 - weight;
    turn = (sint16)turn / 3;
    uint32 heading_delta = heading - adjusted_heading;
    damping = (first_resource->damping + second_resource->damping) >> 1;
    if (damping > 128)
    {
        product = ((sint16)turn) * (256 - damping);
        actor_heading(object)->resume_time = 0;
        turn = (uint32)product >> 7;
    }
    uint32 add_turn = gap >= 0x3000 ? (heading_delta & 0x4000) : (heading_delta & 0x8000);
    motion = actor_heading(object);
    motion->angle = add_turn ? (uint32)motion->angle + turn : (uint32)motion->angle - turn;
    uint32 response_speed = actor_heading(object)->speed;
    uint32 direction = actor_heading(object)->angle;
    SCENE_VELOCITY response = rotate_velocity_y((SCENE_VELOCITY){.z = response_speed}, direction);
    uint32 quadrant = polar.angle + 0x2000 & 0xC000;
    if (quadrant == 0 && (sint32)response.z > 0)
        response.z = 0;
    else if (quadrant == 0x4000 && (sint32)response.x > 0)
        response.x = 0;
    else if (quadrant == 0x8000 && (sint32)response.z < 0)
        response.z = 0;
    else if (quadrant == 0xC000 && (sint32)response.x < 0)
        response.x = 0;
    return set_node_velocity(scene_entry(object)->node, response);
}

static uint32 contact_component(sint16 normal)
{
    return (uint16)(-normal / 256);
}

static uint32 contact_impulse(uint32 object, CONTACT_EVENT *record, uint32 time, uint32 minimum)
{
    uint32 xy = contact_component(record->normal[0]) | contact_component(record->normal[1]) << 16;
    uint32 z = contact_component(record->normal[2]);
    /* Only the low half of the third argument is consumed */
    return rebound_player(object, xy, z, time, minimum);
}

uint32 contact_player(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x800B271C, "GAME.BIN");
    ACTOR_CONTACT *contact_state = &scene_entry(object)->parts.contact;
    set_object_time(scene_entry(object)->node, time);
    uint32 flags = record->flags;
    uint32 source = record->other_owner;
    PLAYER_STATE *stats = &scene_entry(object)->parts.player;
    if (flags & 0x18904400)
    {
        if (!round_state.protected_players)
        {
            uint32 state = scene_entry(object)->parts.state;
            if (state != 21 && state != 23 && stats->power != 3)
            {
                ACTOR_SLOT *slot = require_actor_slot(object);
                if (slot->health)
                {
                    sint32 damage = (sint16)projectile_damage(object, source);
                    if (damage_actor(object, damage, 0xFFFFFFFF))
                    {
                        state = scene_entry(object)->parts.state;
                        if (state != 3 && state != 20)
                        {
                            emit_rotated_effect_450(scene_entry(object)->node, 600, 6, time);
                            sound_play_at_node(416, 255, 256, scene_entry(object)->node, time, 0);
                            begin_player_sinking(object, time);
                        }
                    }
                }
            }
        }
        contact_state->action_time = time;
        goto release_record;
    }
    if (flags & 0x40)
    {
        apply_pickup(source, object, time);
        goto release_record;
    }
    if (flags & 0x18100)
    {
        if (flags & 0x10000)
        {
            if (!round_state.protected_players)
            {
                uint32 state = scene_entry(object)->parts.state;
                if (state != 21 && state != 23 && stats->power != 3)
                {
                    ACTOR_SLOT *slot = require_actor_slot(object);
                    if (slot->health && damage_actor(object, 20, 0xFFFFFFFF))
                    {
                        state = scene_entry(object)->parts.state;
                        if (state != 3 && state != 20)
                            begin_player_sinking(object, time);
                    }
                }
            }
            forward_contact(record);
            uint32 xy = contact_component(record->normal[0]) | contact_component(record->normal[1]) << 16;
            uint32 z = contact_component(record->normal[2]);
            start_player_collision_window(object, time);
            return rebound_player(object, xy, z, time, 4000);
        }
        capture_contact(object, 1);
        forward_contact(record);
        resolve_heading_contact(object, time);
        if (!(record->flags & 0x20040000) && scene_entry(object)->fire.pool_charge && !scene_entry(source)->fire.pool_charge)
            ignite_actor(source, time);
        contact_state->last_time = time;
        contact_state->other_serial = record->other_serial;
        start_player_collision_window(object, time);
        goto finish;
    }
    if (flags & 0x24)
    {
        forward_contact(record);
        uint32 xy = contact_component(record->normal[0]) | contact_component(record->normal[1]) << 16;
        uint32 z = contact_component(record->normal[2]);
        start_player_collision_window(object, time);
        rebound_player(object, xy, z, time, 0);
        if (!(record->flags & 4) && scene_entry(object)->fire.pool_charge && !scene_entry(source)->fire.pool_charge)
            ignite_actor(source, time);
        goto finish;
    }
    if (flags & 0x20040000)
    {
        contact_state->last_time = time;
        contact_state->other_serial = record->other_serial;
        forward_contact(record);
        uint32 xy = contact_component(record->normal[0]) | contact_component(record->normal[1]) << 16;
        uint32 z = contact_component(record->normal[2]);
        uint32 minimum = 4000;
        if (scene_entry(source)->parts.type == 13)
        {
            start_player_collision_window(object, time);
            minimum = 8000;
        }
        rebound_player(object, xy, z, time, minimum);
        goto finish;
    }
    if (flags & 2)
    {
        capture_contact(object, 1);
        forward_contact(record);
        resolve_heading_contact(object, time);
        contact_state->last_time = time;
        contact_state->other_serial = record->other_serial;
        goto finish;
    }
    if (flags & 0x400200)
    {
        forward_contact(record);
        ACTOR_HEADING *player = actor_heading(object);
        stats->velocity[0] = ((sint32)(player->speed * angle_sine_q14[(uint32)(((player->angle + 8) >> 4) * 2) / 2])) / 16384;
        player = actor_heading(object);
        stats->velocity[2] = ((sint32)(player->speed * angle_sine_q14[ANGLE_QUARTER_SAMPLES + (uint32)(((player->angle + 8) >> 4) * 2) / 2])) / 16384;
        stats->heading = actor_heading(object)->angle;
        if (record->flags & 0x200)
        {
            uint32 kind = scene_entry(source)->parts.type;
            uint32 rate = 8;
            uint32 minimum = 0;
            if (kind == 36 || kind == 32)
            {
                rate = 0;
                minimum = 3000;
            }
            else if (kind == 38)
            {
                uint32 parent_kind = scene_entry(scene_entry(source)->parts.child_parent)->parts.type;
                if (parent_kind == 36 || parent_kind == 33)
                    rate = 0;
                else if (parent_kind == 159)
                {
                    rate = 32;
                    minimum = 3000;
                }
            }
            else if (kind == 39)
                rate = 0;
            if (!round_state.protected_players || stats->power != 3)
            {
                if (damage_actor(object, rate, 0xFFFFFFFF))
                {
                    uint32 state = scene_entry(object)->parts.state;
                    if (state != 3 && state != 20)
                        begin_player_sinking(object, time);
                }
            }
            uint32 xy = contact_component(record->normal[0]) | contact_component(record->normal[1]) << 16;
            uint32 z = contact_component(record->normal[2]);
            if (scene_entry(source)->parts.type != 36)
                start_player_collision_window(object, time);
            rebound_player(object, xy, z, time, minimum);
        }
        else
        {
            SCENE_POSITION position = advance_node_position(scene_entry(object)->node, time);
            if ((stats->requested_power == 1 || position.y != 0) && record->kind == 32)
                contact_impulse(object, record, time, 30000);
        }
        apply_player_motion(object);
        goto finish;
    }
    if (flags & 0x2000000)
    {
        forward_contact(record);
        uint32 kind = scene_entry(source)->parts.type;
        if (kind == 11)
        {
            ACTOR_SLOT *slot = require_actor_slot(object);
            if (slot->health >= 31 && !round_state.protected_players)
            {
                scene_random15();
                native_pump();
                slot = require_actor_slot(object);
                slot->placement.action = 17;
                spawn_actor_pickup(object, time);
                uint32 state = scene_entry(object)->parts.state;
                if (state != 21 && state != 23)
                    damage_actor(object, 15, 0xFFFFFFFF);
            }
        }
        else if (kind == 239)
        {
            sound_play_resource(31, 128, 15, 15, 256, 0, 0);
            extinguish_actor(object);
        }
        goto finish;
    }
release_record:
    forward_contact(record);
finish:
    if (!require_actor_slot(object)->health && scene_entry(object)->parts.state != 3)
        return begin_player_sinking(object, time);
    return 3;
}
