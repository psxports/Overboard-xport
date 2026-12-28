#include <stdio.h>
#include <stdlib.h>

#include "destruction_effects.h"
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
#include "frame.h"
#include "world_grid.h"
#include "native_cd_toc.h"
#include "controls.h"
#include "boss_behavior.h"
#include "game_clock.h"
#include "actor_lifecycle.h"
#include "particle_effects.h"
#include "projectile_setup.h"
#include "actor_motion.h"
#include "collectibles.h"
#include "actor_setup.h"
#include "scene_effects.h"
#include "actor_damage.h"
#include "scene_graph.h"

static uint32 tick_slow_fall(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x8009F544, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    uint32 node = scene_entry(object)->node, elapsed = time - scene_entry(object)->last_update;
    scene_node(node)->velocity.y = scene_node(node)->velocity.y - elapsed;
    update_velocity_flags(scene_entry(object)->node);
    invalidate_object_matrix(scene_entry(object)->node);
    scene_entry(object)->last_update = time;
    scene_entry(object)->event.due = time + 100;
    return enqueue_event(&scene_entry(object)->event);
}

static uint32 init_debris(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 parent, uint32 time)
{
    FUNCTION_MARKER(0x8009F3DC, "GAME.BIN");
    PROJECTILE_SETUP setup;
    COLLISION_SETUP geometry;
    setup.shape_resource = 3131;
    setup.geometry_template = &geometry;
    setup.sound_resource = 0;
    motion->scale = (uint16)((scene_random15() & 511) + 200);
    setup.behavior = 6;
    motion->velocity.x = (scene_random15() & 2047) - 1024;
    motion->velocity.y = 988 - (scene_random15() & 1023);
    motion->velocity.z = (scene_random15() & 2047) - 1024;
    motion->speed = 0;
    motion->kind = (uint16)0;
    motion->shooter = require_actor_slot(parent);
    init_projectile(object, owner, motion, time, setup);
    scene_entry(object)->collision = 0;
    scene_entry(object)->event.handler = tick_slow_fall;
    scene_entry(object)->event.due = time + 100;
    enqueue_event(&scene_entry(object)->event);
    invalidate_object_matrix(scene_entry(object)->node);
    uint32 x = (scene_random15() & 0x3FFF) - 0x2000, y = (scene_random15() & 0x3FFF) - 0x2000;
    uint32 z = (scene_random15() & 0x3FFF) - 0x2000;
    start_node_rotation(&scene_entry(object)->rotation, scene_entry(object)->node, x, y, z);
    return object;
}

uint32 create_debris(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 parent, uint32 time)
{
    FUNCTION_MARKER(0x8009F360, "GAME.BIN");
    uint32 allocated = allocate_pool_object(160);
    uint32 object = allocated;
    if (object)
        init_debris(object, owner, motion, parent, time);
    return allocated;
}

uint32 spawn_actor_180_and_fragments(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x80091918, "GAME.BIN");
    ACTOR_PLACEMENT locals = {0};
    set_object_time(scene_entry(object)->node, time);
    if ((scene_entry(object)->event.link != NULL))
        cancel_event(&scene_entry(object)->event);
    SCENE_POSITION spawn_origin = advance_node_position(scene_entry(object)->node, time);
    locals.position.x = spawn_origin.x;
    locals.position.y = spawn_origin.y;
    locals.position.z = spawn_origin.z;
    locals.type = 180;
    uint32 angle = actor_heading(object)->angle;
    locals.flags = (uint8)7;
    locals.heading = (uint16)angle;
    actor_spawn(&locals);
    uint32 child = actor_activate_last(time);
    if (child)
    {
        SCENE_VELOCITY launch = {0, (uint32)-100, actor_heading(object)->speed};
        uint32 rotation_node = scene_entry(child)->node;
        native_pump();
        MATRIX basis = node_local_basis(rotation_node);
        set_node_velocity(scene_entry(child)->node, rotate_translation_q14(launch, &basis));
        invalidate_object_matrix(scene_entry(child)->node);
    }
    for (uint32 index = 0; index < 3; ++index)
    {
        locals.type = 181;
        uint32 random = scene_random15();
        native_pump();
        locals.heading = (uint16)random;
        actor_spawn(&locals);
        child = actor_activate_last(time);
        if (child)
            set_node_velocity(scene_entry(child)->node, (SCENE_VELOCITY){.y = (uint32)-120});
    }
    return destroy_actor_and_slot(object);
}

uint32 spawn_destruction_actor(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009172C, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    spawn_actor_pickup(object, time);
    sound_stop_voice(scene_entry(object)->parts.voice);
    uint32 geometry = scene_entry(object)->shape;
    scene_entry(object)->parts.voice = -1;
    scene_shape(scene_shape(geometry)->child)->model = 163;
    uint32 node = scene_shape(scene_shape(scene_entry(object)->shape)->child)->node;
    uint32 x = scene_node(node)->world.x;
    uint32 y = scene_node(node)->world.y;
    uint32 z = scene_node(node)->world.z;
    ACTOR_PLACEMENT locals = {0};
    locals.position.x = x;
    locals.position.y = y;
    locals.position.z = z;
    uint32 kind = scene_entry(object)->parts.type;
    XASSERT(kind == 3 || kind == 4);
    if (kind == 3)
        locals.type = 150;
    else if (kind == 4)
        locals.type = 151;
    locals.heading = actor_heading(object)->angle;
    actor_spawn(&locals);
    uint32 slot = actor_sequence.last_slot;
    uint32 child = slot < ACTOR_SLOT_COUNT ? actor_slot_at(slot)->object : 0;
    if (child)
    {
        scene_node(scene_entry(child)->node)->velocity.x = 0;
        scene_node(scene_entry(child)->node)->velocity.y = 0xFFFFFFFF;
        scene_node(scene_entry(child)->node)->velocity.z = 0;
        update_velocity_flags(scene_entry(child)->node);
    }
    SCENE_VELOCITY launch = {.z = actor_heading(object)->speed * 3};
    uint32 rotation_node = scene_entry(object)->node;
    native_pump();
    MATRIX basis = node_local_basis(rotation_node);
    set_node_velocity(scene_entry(object)->node, rotate_translation_q14(launch, &basis));
    invalidate_object_matrix(scene_entry(object)->node);
    uint32 active = (scene_entry(object)->event.link != NULL);
    scene_entry(object)->last_update = time;
    if (active)
        cancel_event(&scene_entry(object)->event);
    scene_entry(object)->event.handler = tick_moving_trail;
    scene_entry(object)->event.context = 0;
    scene_entry(object)->event.due = time + 200;
    return enqueue_event(&scene_entry(object)->event);
}

uint32 spawn_randomized_actor_pair(uint32 object, uint32 reference, uint32 time)
{
    FUNCTION_MARKER(0x8009E3B0, "GAME.BIN");
    ACTOR_PLACEMENT attributes = {0};
    emit_scaled_effect_491(scene_entry(object)->node, (uint32)(sint32)(sint16)scene_shape(scene_entry(object)->shape)->scale, 6, time);
    sound_play_at_node(417, 128, 320, scene_entry(object)->node, time, 0);
    ACTOR_SLOT *slot = require_actor_slot(object);
    attributes = slot->placement;
    for (uint32 index = 0; index < 2; ++index)
    {
        SCENE_POSITION world_position = node_world_position(scene_entry(object)->node, time);
        attributes.position.x = world_position.x;
        attributes.position.y = world_position.y;
        attributes.position.z = world_position.z;
        SCENE_VELOCITY velocity = node_velocity(scene_entry(object)->node);
        SCENE_VELOCITY launch;
        uint32 size = (sint32)(sint16)scene_shape(scene_entry(object)->shape)->scale;
        if (!index)
        {
            attributes.position.x -= size;
            size = (sint32)(sint16)scene_shape(scene_entry(object)->shape)->scale;
            attributes.position.z += size;
            uint32 random = scene_random15();
            native_pump();
            launch.x = velocity.x * 2 - ((uint32)((sint32)random >> 8) + 20);
            launch.y = velocity.y;
            random = scene_random15();
            native_pump();
            launch.z = velocity.z * 2 + ((sint32)random >> 8) + 60;
        }
        else
        {
            attributes.position.x += size;
            size = (sint32)(sint16)scene_shape(scene_entry(object)->shape)->scale;
            attributes.position.z -= size;
            uint32 random = scene_random15();
            native_pump();
            launch.x = velocity.x * 2 + ((sint32)random >> 8) + 80;
            launch.y = velocity.y;
            random = scene_random15();
            native_pump();
            launch.z = velocity.z * 2 - ((sint32)random >> 8);
        }
        attributes.heading = (uint16)angle_atan2(launch.z, launch.x);
        sint32 allocated_slot = (sint16)actor_spawn(&attributes);
        uint32 child = actor_activate_last(time);
        if (child)
            actor_heading(child)->angle = attributes.heading;
        uint32 random = scene_random15();
        native_pump();
        if (!child || (uint32)allocated_slot >= ACTOR_SLOT_COUNT)
            continue;
        MATRIX basis = heading_basis((uint16)random);
        set_node_velocity(scene_entry(child)->node, rotate_velocity_y(launch, random));
        set_node_basis(scene_entry(child)->node, &basis);
        sint32 half_size = (sint16)scene_shape(scene_entry(object)->shape)->scale / 2;
        resize_actor_224(child, half_size, time);
        if (reference)
            disable_contact_pair(scene_entry(child)->collision, reference);
        append_group_actor(attributes.group, actor_slot_at(allocated_slot));
    }
    return 0;
}

static uint32 contact_flame(uint32 object, CONTACT_EVENT *contact, uint32 time)
{
    FUNCTION_MARKER(0x8009AB64, "GAME.BIN");
    if (contact->flags & 0x8020)
    {
        ignite_actor(contact->other_owner, time);
        forward_contact(contact);
        return disable_contact_pair(scene_entry(object)->collision, contact->other_shape);
    }
    forward_contact(contact);
    spawn_impact_burst(scene_entry(object)->node, time);
    return destroy_projectile(object);
}

static uint32 emit_flame_particle(uint32 object, uint32 time, uint32 secondary)
{
    EFFECT_REQUEST play = {.basis = identity_q14};
    PROJECTILE *shot = projectile_state(object);
    init_effect_record(shot->muzzle, time, &play);
    uint32 owner = shot->heading_owner;
    uint16 heading;
    switch (shot->heading_source)
    {
        case HEADING_PLAYER:
            heading = scene_entry(owner)->parts.player.heading;
            break;
        case HEADING_DRIVE:
            heading = actor_heading(owner)->angle;
            break;
        case HEADING_BODY:
            heading = scene_entry(owner)->parts.body_heading;
            break;
        default:
            return native_missing_value(0x8009A9A8, "missing flame heading");
    }
    uint16 angle = (uint16)(heading + shot->heading_offset);
    MATRIX basis = heading_basis(angle);
    rotate_basis(&basis, ROTATE_X, shot->pitch);
    play.velocity = scale_direction_q14((SHORT_VECTOR){basis.m[2][0], basis.m[2][1], basis.m[2][2]}, shot->speed);
    play.textures = secondary ? effect_frames_451 : effect_frames_450;
    play.duration = secondary ? 250 : 900;
    play.pause_mode = 1;
    play.pause = 0;
    play.frame_count = secondary ? 5 : 16;
    if (secondary)
    {
        play.position.x += (uint32)((sint32)play.velocity.x / 4);
        play.position.y += (uint32)((sint32)play.velocity.y / 4);
        play.position.z += (uint32)((sint32)play.velocity.z / 4);
    }
    uint32 low = ((sint16)shot->size) / 8 + 300;
    play.initial = low;
    play.angle = low;
    play.final = ((sint16)shot->size) * (secondary ? 3 : 14) / 8 + 300;
    play.mode = 4;
    uint32 result = create_scene_effect(scene_object_root, time, 6, &play);
    if (!secondary)
        shot->effect = result;
    return result;
}

static uint32 emit_flame(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800B9AF4, "GAME.BIN");
    return emit_flame_particle(object, time, 0);
}

static uint32 emit_flame_tip(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800B9C24, "GAME.BIN");
    return emit_flame_particle(object, time, 1);
}

static uint32 tick_flame(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x8009A9A8, "GAME.BIN");
    PROJECTILE *shot = projectile_state(object);
    uint32 elapsed = time - scene_entry(object)->last_update;
    if (!shot->effect && (sint32)(time - shot->created) >= 51)
    {
        if (shot->muzzle)
        {
            if (shot->shooter->activity == 2 && shot->shooter->serial == shot->serial)
            {
                set_object_time(shot->muzzle, time);
                emit_flame(object, time);
                emit_flame_tip(object, time);
            }
            else
                shot->muzzle = 0;
        }
    }
    if (elapsed)
    {
        if (scene_entry(object)->shape)
        {
            sint32 frame = (sint16)(shot->phase + 2);
            shot->phase = (uint16)frame;
            if (frame >= 14)
                shot->phase = 13;
            frame = (sint16)shot->phase;
            uint32 model = scene_entry(object)->shape;
            scene_shape(model)->model = effect_frames_450.handles[frame];
            sint32 product = (sint16)shot->phase * (sint16)shot->size;
            set_shape_scale(scene_entry(object)->shape, (uint32)(sint32)(sint16)(product / 8 + 300));
        }
        scene_entry(object)->last_update = time;
    }
    if ((sint16)shot->phase == 13)
        return destroy_projectile(object);
    scene_entry(object)->event.due = time + 100;
    return enqueue_event(&scene_entry(object)->event);
}

uint32 init_flame(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x8009A860, "GAME.BIN");
    PROJECTILE_SETUP setup;
    COLLISION_SETUP geometry;
    uint32 texture = effect_frames_450.handles[0];
    setup.geometry_template = &geometry;
    setup.sound_resource = 0;
    setup.behavior = 6;
    setup.shape_resource = texture;
    init_projectile(object, owner, motion, time, setup);
    XASSERT(motion->muzzle && motion->heading_source != HEADING_NONE);
    PROJECTILE *shot = projectile_state(object);
    shot->muzzle = motion->muzzle;
    shot->heading_owner = motion->heading_owner;
    shot->heading_source = motion->heading_source;
    shot->heading_offset = motion->heading_offset;
    shot->serial = motion->serial;
    geometry.masks[0] = 0;
    geometry.masks[1] = 0x2407AB36;
    geometry.masks[3] = 0;
    geometry.masks[4] = 0;
    geometry.masks[2] = 0x2407AB36;
    geometry.masks[5] = 0x2407AB36;
    geometry.masks[7] = 0;
    geometry.masks[6] = 0;
    geometry.callback = contact_flame;
    geometry.identifier = 0;
    scene_entry(object)->collision = create_collision_shape(object, &geometry, time);
    scene_entry(object)->event.handler = tick_flame;
    scene_entry(object)->event.due = time + 140;
    uint32 frame = (sint32)continuous_random15() >> 4 & 1;
    sint32 size = (uint32)(sint32)(sint16)shot->size << frame;
    shot->phase = (uint16)frame;
    set_shape_scale(scene_entry(object)->shape, (uint32)(sint32)(sint16)(size / 8 + 300));
    enqueue_event(&scene_entry(object)->event);
    return object;
}
