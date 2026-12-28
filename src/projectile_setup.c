#include <stdlib.h>
#include <string.h>

#include "projectile_setup.h"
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
#include "game_camera.h"
#include "weapons.h"
#include "texture.h"
#include "frame.h"
#include "results.h"
#include "native_cd_toc.h"
#include "scene_graph.h"
#include "scene_effects.h"
#include "particle_effects.h"
#include "destruction_effects.h"
#include "projectile_motion.h"
#include "actor_lifecycle.h"
#include "actor_events.h"
#include "contact_response.h"
#include "actor_setup.h"
#include "profiler.h"
#include "actor_contacts.h"
#include "actor_damage.h"

static uint32 release_projection_parts(uint32 object)
{
    FUNCTION_MARKER(0x800953B4, "GAME.BIN");
    release_object_effect(&scene_entry(object)->grid_effect);
    free_geometry_object(scene_entry(object)->shape);
    release_node_tree(scene_entry(object)->node);
    unregister_scene_entry(object);
    return unlink_scene_object(object);
}

static uint32 init_depth_charge(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x80095670, "GAME.BIN");
    PROJECTILE_SETUP setup;
    COLLISION_SETUP geometry;
    setup.shape_resource = 1204;
    setup.geometry_template = &geometry;
    setup.sound_resource = 0;
    if (motion->category != 0x8000000)
        motion->category = 0x100000;
    setup.behavior = 6;
    init_projectile(object, owner, motion, time, setup);
    PROJECTILE *shot = projectile_state(object);
    set_collision_extents(&geometry, 400, 300);
    geometry.masks[1] = 0x2097EFB6;
    geometry.masks[2] = 0x2097EFB6;
    geometry.masks[5] = 0x2097EFB6;
    geometry.masks[0] = 0;
    geometry.masks[3] = 0;
    geometry.masks[4] = 0;
    geometry.masks[7] = 0;
    geometry.masks[6] = 0;
    geometry.callback = contact_mine;
    geometry.identifier = 0;
    scene_entry(object)->collision = create_collision_shape(object, &geometry, time);
    scene_entry(object)->event.handler = tick_explosive_barrel;
    scene_entry(object)->event.due = time + 250;
    enqueue_event(&scene_entry(object)->event);
    shot->airborne = 1;
    return object;
}

static uint32 init_projectile_projection(uint32 object, uint32 owner, const PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x80095254, "GAME.BIN");
    init_scene_object(object, owner, 0);
    scene_object(object)->kind = SCENE_PROJECTILE;
    register_scene_entry(object, 14, destroy_projectile, time);
    scene_entry(object)->node = create_default_node(object, time);
    uint32 model = create_default_shape(object);
    scene_entry(object)->shape = model;
    scene_object(scene_entry(object)->node)->identifier = 0x10000001;
    scene_shape(scene_entry(object)->shape)->node_id = 0x10000001;
    scene_shape(scene_entry(object)->shape)->model = 1148;
    resolve_shape_links(scene_entry(object)->shape);
    SCENE_POSITION position = motion->position;
    position.y = 5;
    set_node_position(scene_entry(object)->node, position, time);
    set_shape_scale(scene_entry(object)->shape, 192);
    SCENE_VELOCITY launch_velocity = scale_direction_q14((SHORT_VECTOR){motion->basis.m[2][0], motion->basis.m[2][1], motion->basis.m[2][2]}, motion->speed);
    launch_velocity.y = 0;
    set_node_velocity(scene_entry(object)->node, launch_velocity);
    set_effect_flags(create_object_effect(object, 6), 2);
    return object;
}

uint32 create_projectile_projection(uint32 owner, const PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x800951F0, "GAME.BIN");
    uint32 allocated = allocate_pool_object(160);
    uint32 object = allocated;
    init_projectile_projection(object, owner, motion, time);
    return object;
}

typedef uint32 (*PROJECTILE_INITIALIZER)(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);

static uint32 allocate_projectile(uint32 size, PROJECTILE_INITIALIZER initialize, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    uint32 allocated = 0;
    if (((sint32)collision_slots.available) > 0)
    {
        allocated = allocate_pool_object(size);
        uint32 object = allocated;
        if (object)
        {
            initialize(object, owner, motion, time);
            native_pump();
        }
    }
    return allocated;
}

uint32 create_depth_charge(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x800955F8, "GAME.BIN");
    return allocate_projectile(160, init_depth_charge, owner, motion, time);
}

uint32 create_weapon_10_projectile(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x8009A0C4, "GAME.BIN");
    return allocate_projectile(160, init_weapon_10_projectile, owner, motion, time);
}

uint32 create_flame(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x8009A7E8, "GAME.BIN");
    return allocate_projectile(176, init_flame, owner, motion, time);
}

uint32 create_lightning(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x8009F784, "GAME.BIN");
    return allocate_projectile(160, init_lightning, owner, motion, time);
}

uint32 create_mine(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x800A1258, "GAME.BIN");
    return allocate_projectile(160, init_mine, owner, motion, time);
}

uint32 create_weapon_12_projectile(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x800A2E24, "GAME.BIN");
    return allocate_projectile(160, init_weapon_12_projectile, owner, motion, time);
}

uint32 create_oil_slick(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x800A5B44, "GAME.BIN");
    return allocate_projectile(160, init_oil_slick, owner, motion, time);
}

uint32 create_rocket(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x800A9720, "GAME.BIN");
    return allocate_projectile(160, init_rocket, owner, motion, time);
}

uint32 create_weapon_11_projectile(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x800AD720, "GAME.BIN");
    return allocate_projectile(160, init_weapon_11_projectile, owner, motion, time);
}

uint32 create_plasma(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x800AF798, "GAME.BIN");
    return allocate_projectile(160, init_plasma, owner, motion, time);
}

uint32 create_torpedo(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x800B5904, "GAME.BIN");
    return allocate_projectile(160, init_torpedo, owner, motion, time);
}

static uint32 release_projectile_parts(uint32 object)
{
    FUNCTION_MARKER(0x800B6B9C, "GAME.BIN");
    PROJECTILE *shot = projectile_state(object);
    sint32 voice = (sint16)shot->voice;
    if (voice != -1)
        sound_stop_voice(voice);
    release_object_effect(&scene_entry(object)->grid_effect);
    native_pump();
    uint32 geometry = scene_entry(object)->collision;
    if (geometry != 0)
    {
        release_collision_shape(geometry);
        native_pump();
    }
    uint32 shape = scene_entry(object)->shape;
    if (shape)
    {
        free_geometry_object(shape);
        native_pump();
    }
    release_node_tree(scene_entry(object)->node);
    native_pump();
    unregister_scene_entry(object);
    unlink_scene_object(object);
    native_pump();
    return 0xDEAD;
}

uint32 destroy_projectile(uint32 object)
{
    FUNCTION_MARKER(0x800B6C38, "GAME.BIN");
    PROJECTILE *shot = projectile_state(object);
    NODE_ROTATION *rotation = scene_entry(object)->rotation;
    if (rotation)
    {
        stop_node_rotation(rotation);
        native_pump();
    }
    uint32 payload = shot->projection;
    if (payload != 0)
    {
        release_projection_parts(payload);
        native_pump();
        release_pool_object(shot->projection);
        shot->projection = 0;
    }
    if (shot->effect != 0)
    {
        destroy_scene_effect(shot->effect);
        shot->effect = 0;
    }
    uint32 collision = scene_entry(object)->terrain;
    if (collision != 0)
    {
        release_terrain_collider(collision);
        native_pump();
    }
    release_projectile_parts(object);
    return release_pool_object(object);
}

static uint32 init_cannonball(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x80095074, "GAME.BIN");
    PROJECTILE_SETUP setup;
    COLLISION_SETUP geometry;
    setup.shape_resource = 1147;
    setup.geometry_template = &geometry;
    setup.sound_resource = 1149;
    setup.behavior = 6;
    init_projectile(object, owner, motion, time, setup);
    uint32 flags = motion->source_type == 255 ? 0x2407AB36 : 32;
    geometry.masks[0] = 0;
    geometry.masks[1] = flags;
    geometry.masks[3] = 0;
    geometry.masks[4] = 0;
    geometry.masks[2] = flags;
    geometry.masks[5] = flags;
    geometry.masks[7] = 0;
    geometry.masks[6] = 0;
    geometry.callback = contact_cannonball;
    geometry.identifier = 0;
    uint32 shape_handle = create_collision_shape(object, &geometry, time);
    native_pump();
    scene_entry(object)->collision = shape_handle;
    scene_entry(object)->event.handler = tick_projectile_gravity;
    scene_entry(object)->event.due = time + 50;
    enqueue_event(&scene_entry(object)->event);
    native_pump();
    emit_oriented_effect_1173(scene_entry(object)->node, 0, time);
    spawn_shot_particles(scene_entry(object)->node, time);
    if (motion->source_type == 255)
    {
        uint32 slot = motion->side;
        if (slot == 0 || slot == 1)
        {
            uint32 player = motion->shooter->object;
            PLAYER_STATE *stats = &scene_entry(player)->parts.player;
            uint32 recoil = stats->tilt_rate[0];
            recoil = slot == 0 ? recoil + 12288 : recoil - 12288;
            stats->tilt_rate[0] = (uint16)recoil;
        }
    }
    return object;
}

uint32 create_cannonball(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x80094FFC, "GAME.BIN");
    uint32 allocated = 0;
    /* The original entry falls through the shared allocation body at95004 */
    if ((sint32)collision_slots.available > 0)
    {
        allocated = allocate_pool_object(160);
        uint32 object = allocated;
        if (object != 0)
            init_cannonball(object, owner, motion, time);
    }
    return allocated;
}

uint32 init_projectile(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time, PROJECTILE_SETUP setup)
{
    FUNCTION_MARKER(0x800B66C4, "GAME.BIN");
    init_scene_object(object, owner, 0);
    scene_object(object)->kind = SCENE_PROJECTILE;
    SCENE_ENTRY *entry = register_scene_entry(object, 14, destroy_projectile, time);
    scene_entry(object)->node = create_default_node(object, time);
    uint32 shape = create_default_shape(object);
    uint32 node = scene_entry(object)->node;
    scene_entry(object)->shape = shape;
    scene_object(node)->identifier = 0x10000001;
    scene_shape(scene_entry(object)->shape)->node_id = 0x10000001;
    shape = scene_entry(object)->shape;
    scene_shape(shape)->model = setup.shape_resource;
    resolve_shape_links(scene_entry(object)->shape);
    set_node_basis(scene_entry(object)->node, &motion->basis);
    set_node_position(scene_entry(object)->node, motion->position, time);
    sint32 radius = (sint16)motion->scale;
    shape = scene_entry(object)->shape;
    if (radius < 0)
        radius = -radius;
    set_shape_scale(shape, (uint32)(sint32)(sint16)radius);
    store_node_velocity(scene_entry(object)->node, scale_direction_q14((SHORT_VECTOR){motion->basis.m[2][0], motion->basis.m[2][1], motion->basis.m[2][2]}, motion->speed));
    native_pump();
    sint32 kind = (sint16)motion->kind;
    if (kind == 0 || kind == 6 || kind == 2 || kind == 4 || kind == 5 || kind == 7)
    {
        const uint32 inherited[] = {motion->velocity.x, motion->velocity.y, motion->velocity.z};
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            node = scene_entry(object)->node;
            uint32 addition = inherited[axis];
            uint32 velocity = scene_node(node)->velocity.axis[axis];
            if (kind != 0 && kind != 6)
                addition = (sint32)addition / 3;
            scene_node(node)->velocity.axis[axis] = velocity + addition;
        }
    }
    update_velocity_flags(scene_entry(object)->node);
    uint32 extent = ((sint16)motion->kind) == 7 ? (uint32)(((sint16)motion->secondary) * 14 + 400) : 100;
    setup.geometry_template->node_id = 0x10000001;
    set_collision_extents(setup.geometry_template, 100, (uint32)(sint32)(sint16)extent);
    setup.geometry_template->parameter = 200;
    setup.geometry_template->category = motion->category;
    setup.geometry_template->owner = object;
    setup.geometry_template->part = 0;
    set_effect_flags(create_object_effect(object, (uint8)setup.behavior), 2);
    native_pump();
    kind = (sint16)motion->kind;
    if (kind == 0 || kind == 7 || (uint16)(kind - 3) < 2u || kind == 5 || kind == 2 || (uint16)(kind - 9) < 2u || kind == 1)
    {
        TERRAIN_SETUP collision = {
            .bounds = {{100, 100, 100}, {0}, 100},
              .node_id = 0x10000001, .callback = projectile_terrain_contact
        };
        scene_entry(object)->terrain = create_terrain_collider(object, &collision, time);
    }
    PROJECTILE *shot = &entry->projectile;
    shot->voice = 0xFFFF;
    shot->created = time;
    uint32 expires = time + motion->duration;
    shot->expires = motion->shooter->type == 255 ? expires & 0xFFFFFFFE : expires | 1;
    shot->size = motion->secondary;
    shot->kind = motion->kind;
    shot->phase = 0xFFFF;
    shot->damage = motion->magnitude;
    shot->shooter = motion->shooter;
    shot->pitch = motion->pitch;
    shot->speed = motion->speed;
    shot->heading = motion->heading;
    if (setup.sound_resource != 0)
    {
        if (motion->source_type == 255)
            sound_play_resource(setup.sound_resource, 64, 15, 15, 256, 0, 0);
        else if (motion->source_type != 0xFFFFFFFF)
        {
            sound_play_at_node(setup.sound_resource, 64, 256, scene_entry(object)->node, time, 0);
            native_pump();
        }
    }
    if ((sint16)motion->scale < 0)
    {
        increment_effect_counter(&scene_entry(object)->grid_effect);
        native_pump();
    }
    return object;
}

uint32 contact_lightning(uint32 object, CONTACT_EVENT *contact, uint32 time)
{
    FUNCTION_MARKER(0x8009FA5C, "GAME.BIN");
    disable_contact_pair(scene_entry(object)->collision, contact->other_shape);
    return forward_contact(contact);
}

uint32 contact_burst(uint32 object, CONTACT_EVENT *contact, uint32 time)
{
    FUNCTION_MARKER(0x800B75F0, "GAME.BIN");
    disable_contact_pair(contact->shape, contact->other_shape);
    return forward_contact(contact);
}

uint32 contact_torpedo(uint32 object, CONTACT_EVENT *contact, uint32 time)
{
    FUNCTION_MARKER(0x800B5B48, "GAME.BIN");
    sound_play_at_node(416, 128, 128, scene_entry(object)->node, time, 0);
    emit_expanding_effect_466(scene_entry(object)->node, 0, time);
    emit_combined_effect_507_525(scene_entry(object)->node, 250, 6, time);
    forward_contact(contact);
    return destroy_projectile(object);
}

uint32 contact_weapon_10(uint32 object, CONTACT_EVENT *contact, uint32 time)
{
    FUNCTION_MARKER(0x8009A3C4, "GAME.BIN");
    if (contact->flags & 0x8020)
    {
        uint32 target = contact->other_owner;
        sound_play_at_node(416, 128, 256, scene_entry(object)->node, time, 0);
        ignite_actor(target, time);
        disable_contact_pair(scene_entry(object)->collision, contact->other_shape);
        return forward_contact(contact);
    }
    sound_play_at_node(416, 128, 256, scene_entry(object)->node, time, 0);
    spawn_impact_burst(scene_entry(object)->node, time);
    forward_contact(contact);
    return destroy_projectile(object);
}

uint32 contact_oil_slick(uint32 object, CONTACT_EVENT *contact, uint32 time)
{
    FUNCTION_MARKER(0x800B7418, "GAME.BIN");
    PROJECTILE *shot = projectile_state(object);
    uint32 target = contact->other_owner;
    if (scene_entry(target)->parts.type != 224)
        disable_contact_pair(contact->shape, contact->other_shape);
    if (shot->airborne)
    {
        if (!(contact->flags & 0x10804400) || (sint16)projectile_state(target)->kind != 5)
        {
            uint32 flags = shot->phase;
            shot->expires = time - 1;
            shot->phase = (uint16)(flags & 0xFFF | 0x3000);
        }
        shot->airborne = 0;
    }
    else
    {
        if (contact->flags & 0x10804400)
        {
            sint32 damage = (sint16)projectile_state(target)->damage;
            if (damage < 0)
                damage = (sint16)attenuate_strength_by_distance(scene_entry(object)->node, scene_entry(object)->node, (sint16)shot->size, (sint16)-damage);
            sint32 health = (sint16)shot->oil_health;
            if (health - damage > 0)
                shot->oil_health = (uint16)(health - damage);
            else if (health)
            {
                uint32 flags = shot->phase;
                shot->expires = time + 100000;
                shot->oil_health = 0;
                shot->phase = (uint16)(flags & 0xFFF | 0x1000);
            }
        }
        if ((shot->phase & 0x3000) == 0x1000 && contact->flags & 0x8020 && (sint16)approximate_distance_xz(scene_node(scene_entry(object)->node)->world.x, scene_node(scene_entry(object)->node)->world.z, scene_node(scene_entry(target)->node)->world.x, scene_node(scene_entry(target)->node)->world.z) < (sint16)shot->size / 2)
            ignite_actor(contact->other_owner, time);
    }
    return forward_contact(contact);
}

uint32 contact_cannonball(uint32 object, CONTACT_EVENT *contact, uint32 time)
{
    FUNCTION_MARKER(0x800B6D10, "GAME.BIN");
    PROJECTILE *shot = projectile_state(object);
    uint32 other = contact->other_owner;
    if (scene_entry(other)->parts.type == 38 && (sint16)shot->kind == 9)
    {
        disable_contact_pair(scene_entry(object)->collision, scene_entry(other)->collision);
        return forward_contact(contact);
    }
    sint32 speed = (sint16)shot->damage;
    if (speed < 0)
        speed = -speed;
    speed = (sint16)speed >> 3;
    uint32 volume = speed < 64 ? 64 : speed < 256 ? (uint32)speed : 255;
    spawn_material_impact(scene_entry(object)->node, time);
    sint32 type = (sint16)shot->kind;
    uint32 sound = 0;
    switch (type)
    {
        case 0:
        case 1:
        case 11:
            sound = 1150;
            break;
        case 3:
        case 4:
        case 8:
        case 9:
        case 12:
            sound = 416;
            break;
    }
    if (sound)
        sound_play_at_node(sound, volume, 256, scene_entry(object)->node, time, 0);
    forward_contact(contact);
    return destroy_projectile(object);
}

uint32 contact_mine(uint32 object, CONTACT_EVENT *contact, uint32 time)
{
    FUNCTION_MARKER(0x800B73AC, "GAME.BIN");
    PROJECTILE *shot = projectile_state(object);
    disable_contact_pair(contact->shape, contact->other_shape);
    shot->expires = time - 3 & 0xFFFFFFFE;
    return forward_contact(contact);
}
