#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>

#include "contact_response.h"
#include "actor_slots.h"
#include "collision_slots.h"
#include "world_grid.h"
#include "session.h"
#include "fixed_angles.h"
#include "psx.h"
#include "xport.h"
#include "scene_matrices.h"
#include "psx_gpu.h"
#include "heap_blocks.h"
#include "native_heap.h"
#include "navigation.h"
#include "game_camera.h"
#include "archive_files.h"
#include "frame.h"
#include "results.h"
#include "sound.h"
#include "profiler.h"
#include "game_clock.h"
#include "sprite_packets.h"
#include "native_runtime.h"
#include "actors.h"
#include "native_timers.h"
#include "psx_spu.h"
#include "native_cd_toc.h"
#include "background.h"
#include "controls.h"
#include "loading.h"
#include "movies.h"
#include "native_card.h"
#include "texture.h"
#include "actor_lifecycle.h"
#include "terrain_collision.h"
#include "player_ship.h"
#include "actor_damage.h"
#include "particle_effects.h"
#include "actor_events.h"
#include "weapons.h"
#include "actor_motion.h"
#include "destruction_effects.h"

static sint32 detach_terrain_collider(uint32 collider);

uint32 update_ground_collision_time(uint32 object)
{
    FUNCTION_MARKER(0x8004F354, "SLES_008.65");
    TERRAIN_COLLIDER *entry = terrain_collider(object);
    uint32 pair_minimum = entry->hit_time;
    if ((sint32)entry->plane_time < (sint32)pair_minimum)
        pair_minimum = entry->plane_time;
    uint32 minimum = entry->refresh_time;
    if ((sint32)pair_minimum < (sint32)minimum)
        minimum = pair_minimum;
    SCENE_EVENT *event = &entry->event;
    if (minimum == event->due && event->link)
        return 1;
    if (event->link)
        cancel_event(event);
    event->due = minimum;
    if (!event->handler)
        return 0;
    if ((sint32)minimum > 0x7FFFFF00)
        return 1;
    return enqueue_event(event);
}

uint32 update_terrain_plane_time(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8004F9A0, "SLES_008.65");
    TERRAIN_COLLIDER *entry = terrain_collider(object);
    uint32 result = entry->flags;
    uint32 selected = time;
    if ((sint32)result >= 0)
    {
        uint32 node = entry->observer.node;
        result = scene_node(node)->world_precise.y + entry->offset[1] - entry->plane[1];
        if (result == entry->radius[1])
        {
            result = scene_node(node)->velocity.y;
            selected = result ? time + 1 : 0x7FFFFF01;
        }
    }
    entry->plane_time = selected;
    return result;
}

static uint32 reflect_terrain_velocity(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x80094964, "GAME.BIN");
    uint32 attributes = scene_entry(object)->terrain;
    set_object_time(scene_entry(object)->node, time);
    if (terrain_collider(attributes)->normal[0])
    {
        uint32 node = scene_entry(object)->node;
        scene_node(node)->velocity.x = 0 - scene_node(node)->velocity.x;
    }
    if (terrain_collider(attributes)->normal[2])
    {
        uint32 node = scene_entry(object)->node;
        scene_node(node)->velocity.z = 0 - scene_node(node)->velocity.z;
    }
    return update_velocity_flags(scene_entry(object)->node);
}

uint32 release_terrain_collider(uint32 collider)
{
    FUNCTION_MARKER(0x8004F31C, "SLES_008.65");
    uint32 state = terrain_collider(collider)->interval;
    if (state != 0)
        detach_terrain_collider(collider);
    remove_terrain_collider(collider);
    uint32 result = release_pool_object(collider);
    native_pump();
    return result;
}

static uint32 classify_terrain_contact(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8004F610, "SLES_008.65");
    TERRAIN_COLLIDER *entry = terrain_collider(object);
    if (entry->plane_time == time)
    {
        entry->flags &= ~2;
        return 8;
    }
    if ((sint32)entry->kind == 1)
        return 16;
    if ((sint32)entry->kind == 2)
        return 32;
    if ((sint32)entry->kind == 3)
        return 64;
    if ((sint32)entry->kind != 0)
    {
        /* The real 4F478 caller carries time into this original fallback */
        return time;
    }
    if ((entry->flags & 1) == 0 || entry->normal[1] <= 0)
        return 1;
    uint32 node = entry->observer.node;
    update_node_position(scene_node(node), entry->hit_time);
    uint32 ground = scene_node(node)->world_precise.y + entry->offset[1] - entry->hit[1];
    if (ground != entry->radius[1])
        return 1;
    entry->plane_offset = 2;
    entry->flags |= 2;
    entry->plane[0] = entry->hit[0];
    entry->plane[1] = entry->hit[1];
    entry->plane[2] = entry->hit[2];
    return 7;
}

static uint32 notify_terrain_contact(uint32 object, uint32 collision, uint32 time)
{
    FUNCTION_MARKER(0x8004F51C, "SLES_008.65");
    TERRAIN_COLLIDER *entry = terrain_collider(object);
    if (!entry->callback)
        return 0;
    TERRAIN_CONTACT contact = {
        .collider = entry, .kind = collision, .normal = {entry->normal[0], entry->normal[1], entry->normal[2]}
    };
    uint32 result = entry->callback(entry->owner, &contact, time);
    native_pump();
    return result;
}

static uint32 process_terrain_event(uint32 object, uint32 unused, uint32 mode)
{
    FUNCTION_MARKER(0x8004F478, "SLES_008.65");
    TERRAIN_COLLIDER *entry = terrain_collider(object);
    uint32 collision;
    if (entry->refresh_time == mode)
        return sweep_object_terrain(object, mode);
    collision = classify_terrain_contact(object, mode);
    entry->hit_time = 0x7FFFFF01;
    entry->plane_time = 0x7FFFFF01;
    entry->refresh_time = mode;
    update_ground_collision_time(object);
    native_pump();
    entry->flags &= 0x7FFFFFFF;
    return notify_terrain_contact(object, collision, mode);
}

uint32 on_terrain_node_change(uint32 handle, uint32 time)
{
    FUNCTION_MARKER(0x8004F418, "SLES_008.65");
    TERRAIN_COLLIDER *entry = terrain_collider(handle);
    uint32 flags = scene_node(entry->observer.node)->flags;
    if (!(flags & 0x60))
        return 0;
    if (!(entry->flags & 8))
        return flags & 0x40;
    if (flags & 0x40)
        entry->flags |= 0x80000000;
    return sweep_object_terrain(handle, time);
}

static TERRAIN_COLLIDER *terrain_colliders;

TERRAIN_COLLIDER *terrain_collider(uint32 handle)
{
    for (TERRAIN_COLLIDER *entry = terrain_colliders; entry; entry = entry->next)
    {
        if (entry->handle == handle)
            return entry;
    }
    native_missing(0x8004F0D8, 1, handle);
}

void reset_terrain_colliders(void)
{
    while (terrain_colliders)
    {
        TERRAIN_COLLIDER *entry = terrain_colliders;
        terrain_colliders = entry->next;
        reset_scene_event(&entry->event);
        detach_node_observer(&entry->observer);
        free(entry);
    }
}

void remove_terrain_collider(uint32 handle)
{
    TERRAIN_COLLIDER **link = &terrain_colliders;
    while (*link && (*link)->handle != handle)
    {
        link = &(*link)->next;
    }
    TERRAIN_COLLIDER *entry = *link;
    if (!entry)
        native_missing(0x8004F31C, 1, handle);
    *link = entry->next;
    detach_node_observer(&entry->observer);
    free(entry);
}

void init_terrain_collider(uint32 collider, uint32 owner, const TERRAIN_SETUP *setup, uint32 time)
{
    FUNCTION_MARKER(0x8004F0D8, "SLES_008.65");
    init_scene_object(collider, (sint32)owner, 0);
    uint32 parent = scene_parent(collider);
    scene_object(collider)->kind = SCENE_TERRAIN;
    uint32 node = find_typed_part(parent, SCENE_TRANSFORM, setup->node_id);
    native_pump();
    TERRAIN_COLLIDER *entry = malloc(sizeof(*entry));
    if (!entry)
        native_missing(0x8004F0D8, sizeof(*entry), 0);
    *entry = (TERRAIN_COLLIDER){
        .next = terrain_colliders, .callback = setup->callback, .observer = {.node = node, .handle = &entry->handle, .notify = on_terrain_node_change},
                .handle = collider, .owner = owner, .last_contact = 0x7FFFFF01u
    };
    entry->flags = 12;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        entry->radius[axis] = setup->bounds.radius[axis] << 8;
        entry->offset[axis] = setup->bounds.offset[axis] << 8;
    }
    entry->interval = (sint32)setup->bounds.interval < 10 ? 10 : (sint32)setup->bounds.interval;
    terrain_colliders = entry;
    init_scene_event(&entry->event, collider);
    native_pump();
    entry->event.priority = 2;
    entry->event.handler = process_terrain_event;
    sweep_object_terrain(collider, time);
    native_pump();
    attach_node_observer(&entry->observer);
    native_pump();
}

static sint32 detach_terrain_collider(uint32 collider)
{
    FUNCTION_MARKER(0x8004F288, "SLES_008.65");
    detach_node_observer(&terrain_collider(collider)->observer);
    reset_scene_event(&terrain_collider(collider)->event);
    return (sint32)unlink_scene_object(collider);
}

uint32 create_terrain_collider(uint32 owner, const TERRAIN_SETUP *setup, uint32 time)
{
    FUNCTION_MARKER(0x8004F074, "SLES_008.65");
    uint32 collider = allocate_pool_object(236);
    init_terrain_collider(collider, owner, setup, time);
    return collider;
}

void decode_terrain_normal(uint32 mask, sint16 normal[3])
{
    FUNCTION_MARKER(0x8004F004, "SLES_008.65");
    sint16 sign = (mask & 8) ? -1 : 1;
    normal[0] = (mask & 1) ? sign : 0;
    normal[1] = (mask & 2) ? sign : 0;
    normal[2] = (mask & 4) ? -sign : 0;
}

sint32 set_terrain_collision_enabled(uint32 collider, sint32 enabled)
{
    FUNCTION_MARKER(0x8004F2C4, "SLES_008.65");
    TERRAIN_COLLIDER *entry = terrain_collider(collider);
    if (enabled != 0)
    {
        uint32 result = entry->flags | 8;
        entry->flags = result;
        return (sint32)result;
    }
    entry->flags &= ~8;
    if ((uint32)(entry->event.link != NULL) != 0u)
    {
        uint32 removed = cancel_event(&entry->event);
        native_pump();
        return (sint32)removed;
    }
    return -9;
}

const TERRAIN_PRESET terrain_bounce = {
    {800, 800, 800},
    {0},
    250
};
const TERRAIN_PRESET terrain_player = {
    {600, 300, 600},
    {0},
    150
};
const TERRAIN_PRESET terrain_ship = {
    {1000, 300, 1000},
    {0},
    150
};
const TERRAIN_PRESET terrain_landing = {
    {250, 100, 250},
    {0},
    150
};

void apply_terrain_preset(uint32 object, TERRAIN_SETUP *setup, const TERRAIN_PRESET *preset)
{
    FUNCTION_MARKER(0x80090070, "GAME.BIN");
    setup->bounds = *preset;
    scene_entry(object)->parts.flags = scene_entry(object)->parts.flags | 0x80000000;
}

static uint32 landing_terrain_contact(uint32 object, const TERRAIN_CONTACT *contact, uint32 time)
{
    FUNCTION_MARKER(0x800A940C, "GAME.BIN");
    if (contact->kind == 1)
    {
        set_object_time(scene_entry(object)->node, time);
        set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
        uint32 type = scene_entry(object)->parts.type;
        scene_entry(object)->parts.state = 37;
        if (type == 229)
        {
            sound_play_at_node(35, 255, 256, scene_entry(object)->node, time, 0);
            native_pump();
        }
    }
    else
    {
        scene_entry(object)->grid_effect.order_slot = 6;
        set_object_time(scene_entry(object)->node, time);
        set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
        SCENE_POSITION *position = local_position_ref(scene_node(scene_entry(object)->node), time);
        position->y = 0;
        set_node_position(scene_entry(object)->node, (SCENE_POSITION){position->x, position->y, position->z}, time);
        uint32 type = scene_entry(object)->parts.type;
        scene_entry(object)->parts.state = 6;
        if (type == 181)
        {
            if (scene_entry(object)->event.link != NULL)
                cancel_event(&scene_entry(object)->event);
            schedule_default_actor_event(object, 0, time);
        }
        else
        {
            sint32 size = (sint16)scene_shape(scene_entry(object)->shape)->scale / 2;
            if (size < 50)
                size = 50;
            emit_scaled_effect_596(scene_entry(object)->node, size, time);
        }
        set_terrain_collision_enabled(scene_entry(object)->terrain, 0);
        type = scene_entry(object)->parts.type;
        if (type == 229)
        {
            uint32 state = scene_entry(object)->parts.pickup_mode;
            if (state == 23)
                schedule_default_actor_event(object, 0, time);
            else if (state == 17)
            {
                resume_collision_shape(scene_entry(object)->collision, time);
                native_pump();
            }
            ACTOR_PLACEMENT *target = actor_placement(object);
            uint32 x = position->x;
            uint32 y = position->y;
            uint32 z = position->z;
            target->position = (SCENE_POSITION){x, y, z};
            type = scene_entry(object)->parts.type;
        }
        if (type == 150)
        {
            if (scene_entry(object)->event.link != NULL)
                cancel_event(&scene_entry(object)->event);
            schedule_default_actor_event(object, 0, time);
        }
    }
    contact->collider->last_contact = time;
    return contact->collider->handle;
}

uint32 create_landing_collider(uint32 object, TERRAIN_SETUP *setup, uint32 time)
{
    FUNCTION_MARKER(0x800C0C88, "GAME.BIN");
    apply_terrain_preset(object, setup, &terrain_landing);
    setup->callback = landing_terrain_contact;
    uint32 result = create_terrain_collider(object, setup, time);
    scene_entry(object)->terrain = result;
    return result;
}

static void rebound_player_axis(PLAYER_STATE *stats, uint32 axis, sint32 contact, sint32 minimum)
{
    uint32 recoil = 0u - (sint32)((stats->velocity[axis] + stats->recoil[axis]) << 3) / 5;
    uint32 magnitude = (sint32)recoil < 0 ? 0 - recoil : recoil;
    stats->recoil[axis] = recoil;
    if ((sint32)magnitude >= 6001)
        stats->recoil[axis] = (sint32)recoil > 0 ? 6000 : 0 - 6000u;
    recoil = stats->recoil[axis];
    if ((sint32)((sint32)recoil < 0 ? 0 - recoil : recoil) < minimum)
        stats->recoil[axis] = contact < 0 ? (uint32)minimum : 0u - minimum;
    recoil = stats->recoil[axis];
    if (contact < 0 && (sint32)recoil < 0 || contact >= 0 && (sint32)recoil > 0)
        stats->recoil[axis] = 0 - recoil;
}

uint32 rebound_player(uint32 object, uint32 contact_xy, uint32 contact_z, uint32 time, uint32 minimum)
{
    FUNCTION_MARKER(0x800B2150, "GAME.BIN");
    PLAYER_STATE *stats = &scene_entry(object)->parts.player;
    if (minimum == 0)
        minimum = 2000;
    if (terrain_collider(scene_entry(object)->terrain)->last_contact == time)
    {
        set_object_time(scene_entry(object)->node, time);
        return set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
    }
    sint32 x = (sint16)contact_xy;
    sint32 y = (sint16)(contact_xy >> 16);
    sint32 z = (sint16)contact_z;
    if (x != 0)
    {
        rebound_player_axis(stats, 0, x, (sint32)minimum);
        ACTOR_HEADING *player = actor_heading(object);
        if (x < 0)
        {
            if ((sint16)player->angle < -16384)
                player->angle -= (uint32)((sint32)player->speed / 2);
            player = actor_heading(object);
            if ((uint16)(player->angle + 0x3FFF) < 0x3FFF)
                player->angle += (uint32)((sint32)player->speed / 2);
        }
        else
        {
            if (player->angle - 1u < 0x3FFF)
                player->angle -= (uint32)((sint32)player->speed / 2);
            player = actor_heading(object);
            if ((sint16)player->angle > 16384)
                player->angle += (uint32)((sint32)player->speed / 2);
        }
        stats->heading = (uint16)(actor_heading(object)->angle + stats->drift);
    }
    if (y != 0)
    {
        sint32 vertical = (sint32)advance_node_position(scene_entry(object)->node, time).y;
        if (vertical > 0)
        {
            uint32 speed = stats->velocity[1];
            if ((sint32)speed < 0)
                speed = 0 - speed;
            sint32 rebound = (sint32)(speed * 6) >> 3;
            stats->velocity[1] = rebound;
            if (rebound < 1000)
                stats->velocity[1] = 1000;
            if ((sint32)stats->velocity[1] > 0 && round_state.protected_players == 0)
            {
                uint32 state = scene_entry(object)->parts.state;
                uint32 hit = 0;
                if (state != 20 && state != 22)
                {
                    hit = damage_actor(object, 100, UINT32_MAX);
                    native_pump();
                }
                if (hit)
                {
                    stats->velocity[1] = 0;
                    emit_rotated_effect_450(scene_entry(object)->node, 1000, 6, time);
                    native_pump();
                    uint32 geometry = scene_entry(object)->collision;
                    if (collision_shape(geometry)->suspended == 0)
                    {
                        suspend_collision_shape(geometry);
                        native_pump();
                    }
                    uint32 target = stats->surface_actor;
                    if (target != 0)
                    {
                        destroy_actor_and_slot(target);
                        native_pump();
                        stats->surface_actor = 0;
                    }
                }
            }
        }
    }
    if (z != 0)
    {
        rebound_player_axis(stats, 2, z, (sint32)minimum);
        ACTOR_HEADING *player = actor_heading(object);
        if (z < 0)
        {
            if ((sint16)player->angle > 16384)
                player->angle = (uint32)(sint32)(sint16)player->angle - (uint32)((sint32)player->speed / 2);
            player = actor_heading(object);
            if ((sint16)player->angle < -16384)
                player->angle = (uint32)(sint32)(sint16)player->angle + (uint32)((sint32)player->speed / 2);
        }
        else
        {
            if (player->angle - 1u < 0x3FFF)
                player->angle += (uint32)((sint32)player->speed / 2);
            player = actor_heading(object);
            if ((uint16)(player->angle + 0x3FFF) < 0x3FFF)
                player->angle -= (uint32)((sint32)player->speed / 2);
        }
        stats->heading = (uint16)(actor_heading(object)->angle + stats->drift);
    }
    set_object_time(scene_entry(object)->node, time);
    apply_player_motion(object);
    sound_play_at_node(1146, (uint32)((sint32)actor_heading(object)->speed / 60), 256, scene_entry(object)->node, time, 0);
    native_pump();
    ACTOR_HEADING *player = actor_heading(object);
    uint32 result = (sint32)player->speed / 2;
    player->speed = result;
    return result;
}

uint32 player_terrain_contact(uint32 object, const TERRAIN_CONTACT *contact, uint32 time)
{
    FUNCTION_MARKER(0x800B1F9C, "GAME.BIN");
    if (contact->kind == 1)
    {
        rebound_player(object, ((uint16)contact->normal[0]) | (uint32)(uint16)contact->normal[1] << 16, time & 0xFFFF0000 | ((uint16)contact->normal[2]), time, 0);
    }
    else
    {
        PLAYER_STATE *stats = &scene_entry(object)->parts.player;
        SCENE_POSITION position = advance_node_position(scene_entry(object)->node, time);
        position.y = 0;
        stats->velocity[1] = 0;
        set_node_position(scene_entry(object)->node, position, time);
        uint32 target = stats->surface_actor;
        if (target != 0)
        {
            destroy_actor_and_slot(target);
            native_pump();
            stats->surface_actor = 0;
        }
        if (scene_entry(object)->parts.state == 3)
        {
            scene_entry(scene_entry(object)->parts.attachments[0])->grid_effect.hidden = 1;
            scene_entry(scene_entry(object)->parts.attachments[1])->grid_effect.hidden = 1;
        }
        else
        {
            set_object_time(scene_entry(object)->node, time);
            SCENE_VELOCITY velocity = node_velocity(scene_entry(object)->node);
            velocity.y = 0;
            set_node_velocity(scene_entry(object)->node, velocity);
            emit_scaled_effect_596(scene_entry(object)->node, 200, time);
            sound_play_resource(1362, 128, 15, 15, 256, 0, 0);
            GRID_EFFECT *model = &scene_entry(scene_entry(object)->parts.attachments[0])->grid_effect;
            if ((sint8)model->hidden != 0)
            {
                decrement_effect_counter(model);
                native_pump();
                decrement_effect_counter(&scene_entry(scene_entry(object)->parts.attachments[1])->grid_effect);
                native_pump();
            }
        }
    }
    contact->collider->last_contact = time;
    return contact->collider->handle;
}

ACTOR_PLACEMENT *actor_placement(uint32 object)
{
    FUNCTION_MARKER(0x800A0D38, "GAME.BIN");
    ACTOR_SLOT *slot = scene_entry(object)->slot;
    return slot ? &slot->placement : NULL;
}

uint32 contact_type_160(uint32 object, CONTACT_EVENT *contact, uint32 time)
{
    FUNCTION_MARKER(0x800BB7DC, "GAME.BIN");
    ACTOR_PLACEMENT *record = actor_placement(object);
    if ((contact->flags & 0x20) != 0 && contact->kind == 32)
    {
        activate_trigger(record->trigger, 1, time);
        native_pump();
    }
    return forward_contact(contact);
}

uint32 apply_directional_force(uint32 object)
{
    FUNCTION_MARKER(0x800B41FC, "GAME.BIN");
    uint32 *recoil = scene_entry(object)->parts.player.recoil;
    uint32 x_force = 0;
    uint32 z_force = 0;
    for (ACTOR_SLOT *member = actor_schedule.first_active; member; member = member->next_active)
    {
        if (member->type == 165)
        {
            uint32 source = member->object;
            if (scene_entry(source)->parts.state == 25)
            {
                uint32 distance = approximate_distance_xz(scene_node(scene_entry(object)->node)->local.x, scene_node(scene_entry(object)->node)->local.z, scene_node(scene_entry(source)->node)->local.x, scene_node(scene_entry(source)->node)->local.z);
                uint32 range = member->placement.mode * 750;
                if ((sint32)distance < (sint32)range)
                {
                    source = scene_entry(member->object)->node;
                    uint32 target = scene_entry(object)->node;
                    uint32 dz = scene_node(source)->local.z - scene_node(target)->local.z;
                    uint32 dx = scene_node(source)->local.x - scene_node(target)->local.x;
                    uint32 heading = angle_atan2(dz, dx);
                    range = member->placement.mode * 750;
                    sint32 numerator = distance << 11;
                    sint32 divisor = range;
                    if (!divisor)
                        return native_missing_value(0x800B41FC, "BREAK 7 division by zero");
                    if (divisor == -1 && numerator == INT32_MIN)
                        return native_missing_value(0x800B41FC, "BREAK 6 division overflow");
                    sint32 limit = (sint16)(4096 - (uint32)(numerator / divisor));
                    sint32 angle = (sint16)heading;
                    sint32 direction = (sint16)member->placement.heading;
                    sint32 difference = angle - direction;
                    if (difference < 0)
                        difference = direction - angle;
                    if (difference < limit)
                    {
                        uint32 strength;
                        if ((sint32)distance < (sint32)((uint32)member->placement.mode * 375))
                            strength = member->placement.mode * 100;
                        else
                            strength = (sint32)(((uint32)member->placement.mode * 750 - distance) * 200) / 750;
                        x_force += (uint32)(((sint32)(strength * angle_sine_q14[(((uint32)member->placement.heading + 8) >> 4) * 2 / 2])) / 16384);
                        z_force += (uint32)(((sint32)(strength * angle_sine_q14[ANGLE_QUARTER_SAMPLES + (((uint32)member->placement.heading + 8) >> 4) * 2 / 2])) / 16384);
                    }
                }
            }
        }
    }
    uint32 current = recoil[0];
    uint32 magnitude = (sint32)x_force < 0 ? 0 - x_force : x_force;
    uint32 decrement = (sint32)x_force / 20;
    uint32 delta = current - decrement;
    if ((sint32)delta < 0)
        delta = decrement - current;
    if ((sint32)delta < (sint32)magnitude)
        recoil[0] -= (uint32)((sint32)x_force / 20);
    current = recoil[2];
    magnitude = (sint32)z_force < 0 ? 0 - z_force : z_force;
    decrement = (sint32)z_force / 20;
    delta = current - decrement;
    if ((sint32)delta < 0)
        delta = decrement - current;
    if ((sint32)delta < (sint32)magnitude)
        recoil[2] -= (uint32)((sint32)z_force / 20);
    if ((sint32)((sint32)recoil[0] < 0 ? 0 - recoil[0] : recoil[0]) < 100)
        recoil[0] = 0;
    uint32 result = (sint32)((sint32)recoil[2] < 0 ? 0 - recoil[2] : recoil[2]) < 100;
    if (result)
        recoil[2] = 0;
    return result;
}

static uint32 velocity_contact_weight(uint32 first, uint32 second)
{
    sint32 difference = (sint16)(first - second);
    if (difference < 0)
        difference = -difference;
    uint32 weight = difference;
    if (weight < 0x4000)
        weight = 0x8000 - weight;
    weight = weight - 0x4000 & 0xFFFF;
    if (weight < 0x800)
        weight = 0x800;
    return weight;
}

uint32 resolve_velocity_contact(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800AD01C, "GAME.BIN");
    ACTOR_CONTACT *contact_state = &scene_entry(object)->parts.contact;
    uint32 recorded_id = actor_schedule.contacts[1].serial;
    uint32 object_id = contact_state->serial;
    CONTACT_MOTION *other = &actor_schedule.contacts[recorded_id == object_id ? 0 : 1];
    CONTACT_MOTION *self = &actor_schedule.contacts[recorded_id == object_id ? 1 : 0];
    const ACTOR_MODEL *second_resource = self->model;
    const ACTOR_MODEL *first_resource = other->model;
    if ((sint32)contact_state->last_time < (sint32)(time - 500))
        sound_play_at_node(1146, 128, 256, scene_entry(object)->node, time, 0);
    uint32 second_heading = self->heading;
    if ((sint32)self->speed < 0)
        second_heading = second_heading + 0x8000 & 0xFFFF;
    uint32 first_heading = other->heading;
    if ((sint32)other->speed < 0)
        first_heading = first_heading + 0x8000 & 0xFFFF;
    SCENE_POSITION *second_position = world_position_ref(&self->node, time);
    SCENE_POSITION *first_position = world_position_ref(&other->node, time);
    uint32 dz = first_position->z - second_position->z;
    uint32 dx = first_position->x - second_position->x;
    POLAR_VECTOR polar = vector_polar((sint32)dz, (sint32)dx);
    uint32 heading = polar.angle;
    uint32 opposite = heading + 0x8000;
    /* The first computed weight has no consumer in the original */
    velocity_contact_weight(second_heading, heading);
    uint32 weight = velocity_contact_weight(first_heading, opposite);
    SCENE_VELOCITY a = other->node.velocity;
    SCENE_VELOCITY b = self->node.velocity;
    uint32 change_x = ((sint32)(b.x + ((sint32)(a.x * weight)) / 16384) >> 1) - b.x;
    uint32 change_z = ((sint32)(b.z + ((sint32)(a.z * weight)) / 16384) >> 1) - b.z;
    if (other->kind == 1)
    {
        sint32 difference = (sint32)(second_heading & 0x7FFF) - (sint32)(first_heading & 0x7FFF);
        if (difference < 0)
            difference = -difference;
        uint32 distance = difference;
        if (distance > 0x4000)
            distance = 0x8000 - distance;
        uint32 scale = distance - 0x2000;
        change_x += (uint32)(((sint32)(scale * change_x)) / 65536);
        change_z += (uint32)(((sint32)(scale * change_z)) / 65536);
    }
    XASSERT(first_resource && second_resource);
    if (!first_resource || !second_resource)
        return native_missing_value(0x800AC648, "incomplete contact pair");
    if (!second_resource->mass)
        return native_missing_value(0x800AD01C, "BREAK 7 collision mass division by zero");
    change_x = ((sint32)(change_x * (uint32)first_resource->mass)) / (sint32)(uint32)second_resource->mass;
    change_z = ((sint32)(change_z * (uint32)first_resource->mass)) / (sint32)(uint32)second_resource->mass;
    uint32 result_x = b.x + change_x;
    uint32 result_z = b.z + change_z;
    uint32 quadrant = polar.angle + 0x2000 & 0xC000;
    if (quadrant == 0 && (sint32)result_z > 0)
        result_z = 0;
    else if (quadrant == 0x4000 && (sint32)result_x > 0)
        result_x = 0;
    else if (quadrant == 0x8000 && (sint32)result_z < 0)
        result_z = 0;
    else if (quadrant == 0xC000 && (sint32)result_x < 0)
        result_x = 0;
    return set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){result_x, 0, result_z});
}

static void bounce_velocity(uint32 *speed, sint32 normal)
{
    if (!normal)
        return;
    if (normal > 0 && (sint32)*speed < 0 || normal < 0 && (sint32)*speed > 0)
        *speed = 0 - *speed;
    else
        *speed = normal > 0 ? 64 : (uint32)-64;
}

static void damp_velocity(uint32 *speed, sint32 normal)
{
    if (!normal)
        return;
    sint32 half = (sint32)*speed / 2;
    *speed = half > -16 && half < 16 ? 0 : (uint32)half;
}

uint32 contact_type_224(uint32 object, CONTACT_EVENT *record, uint32 time)
{
    FUNCTION_MARKER(0x8009DEDC, "GAME.BIN");
    ACTOR_CONTACT *contact_state = &scene_entry(object)->parts.contact;
    uint32 source = record->other_owner;
    uint32 killed = 0;
    if (record->flags & 0x10904400)
    {
        sint32 kind = (sint16)projectile_state(source)->kind;
        uint32 impact_shape = record->other_shape;
        uint32 strength = projectile_damage(object, source);
        if ((uint16)strength < 64)
            strength = 64;
        if ((sint16)strength > 128)
            strength = 128;
        forward_contact(record);
        if (kind == 7 || kind == 5)
        {
            sint32 size = (sint16)scene_shape(scene_entry(object)->shape)->scale - (sint16)strength / 16;
            if (size < 80)
                size = 79;
            resize_actor_224(object, size, time);
        }
        else
            killed = damage_actor(object, (uint32)(sint32)(sint16)strength, 0xFFFFFFFF);
        if (kind == 5)
            disable_contact_pair(scene_entry(object)->collision, record->other_shape);
        sint32 size = (sint16)scene_shape(scene_entry(object)->shape)->scale;
        if (size < 80)
        {
            emit_scaled_effect_491(scene_entry(object)->node, size, 6, time);
            sound_play_at_node(417, 128, 320, scene_entry(object)->node, time, 0);
            return destroy_actor_and_slot(object);
        }
        if (!killed)
            return 2;
        uint32 reference = 0;
        if (kind == 2 || (uint16)(kind - 4) < 2 || kind == 3 || kind == 6)
            reference = impact_shape;
        spawn_randomized_actor_pair(object, reference, time);
        return destroy_actor_and_slot(object);
    }
    if (record->flags & 0x20040200)
    {
        uint32 source_node = scene_entry(source)->node;
        if (scene_node(source_node)->velocity.x || scene_node(source_node)->velocity.z)
        {
            forward_contact(record);
            sint32 size = (sint16)scene_shape(scene_entry(object)->shape)->scale;
            if (size < 80)
            {
                emit_scaled_effect_491(scene_entry(object)->node, size, 6, time);
                sound_play_at_node(417, 128, 320, scene_entry(object)->node, time, 0);
            }
            else
                spawn_randomized_actor_pair(object, 0, time);
            return destroy_actor_and_slot(object);
        }
    }
    forward_contact(record);
    set_object_time(scene_entry(object)->node, time);
    SCENE_VELOCITY *velocity = &scene_node(scene_entry(object)->node)->velocity;
    bounce_velocity(&velocity->x, record->normal[0]);
    bounce_velocity(&velocity->z, record->normal[2]);
    if (!(record->flags & 0x10000) && contact_state->last_time == time && contact_state->other_serial == record->other_serial)
    {
        damp_velocity(&velocity->x, record->normal[0]);
        damp_velocity(&velocity->z, record->normal[2]);
    }
    contact_state->last_time = time;
    uint32 contact = record->other_serial;
    uint32 node = scene_entry(object)->node;
    contact_state->other_serial = contact;
    return update_velocity_flags(node);
}
