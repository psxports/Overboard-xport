#include <stdlib.h>

#include "projectile_motion.h"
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
#include "psx_gpu.h"
#include "game_camera.h"
#include "archive_files.h"
#include "frame.h"
#include "results.h"
#include "profiler.h"
#include "native_timers.h"
#include "actor_motion.h"
#include "projectile_setup.h"
#include "scene_effects.h"
#include "particle_effects.h"
#include "ship_ai.h"
#include "actor_lifecycle.h"
#include "actor_events.h"
#include "actor_contacts.h"
#include "actor_setup.h"
#include "scene_graph.h"
#include "contact_response.h"

static void set_projectile_masks(COLLISION_SETUP *setup, uint32 flags, CONTACT_HANDLER callback)
{
    setup->masks[1] = flags;
    setup->masks[2] = flags;
    setup->masks[5] = flags;
    setup->masks[0] = 0;
    setup->masks[3] = 0;
    setup->masks[4] = 0;
    setup->masks[7] = 0;
    setup->masks[6] = 0;
    setup->callback = callback;
}

static uint32 tick_weapon_10_projectile(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x8009A25C, "GAME.BIN");
    PROJECTILE *shot = projectile_state(object);
    set_object_time(scene_entry(object)->node, time);
    uint32 elapsed = time - scene_entry(object)->last_update;
    if (elapsed)
    {
        sound_update_at_node((uint32)(sint16)shot->voice, scene_entry(object)->node, 128, time);
        adjust_motion_pitch(scene_entry(object)->node, (uint32)(sint16)shot->voice, 256, time);
        native_pump();
        emit_stationary_effect_1161(scene_entry(object)->node, 256, time);
        sint32 type = (sint16)scene_shape(scene_entry(object)->shape)->scale;
        if (type != 224)
        {
            uint32 node = scene_entry(object)->node;
            uint32 delta = type == 288 ? (uint32)((sint32)(elapsed * 3) / 2) : elapsed * 6;
            scene_node(node)->velocity.y = scene_node(node)->velocity.y - delta;
            update_velocity_flags(scene_entry(object)->node);
            invalidate_object_matrix(scene_entry(object)->node);
        }
        scene_entry(object)->last_update = time;
    }
    if ((sint32)scene_node(scene_entry(object)->node)->world.y > 0)
    {
        scene_entry(object)->event.due = time + 150;
        return enqueue_event(&scene_entry(object)->event);
    }
    sound_play_at_node(1152, 128, 256, scene_entry(object)->node, time, 0);
    spawn_water_ring(scene_entry(object)->node, 208, time);
    return destroy_projectile(object);
}

uint32 init_weapon_10_projectile(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x8009A13C, "GAME.BIN");
    PROJECTILE_SETUP setup;
    COLLISION_SETUP geometry;
    setup.shape_resource = 1151;
    setup.sound_resource = 1154;
    setup.geometry_template = &geometry;
    setup.behavior = 6;
    init_projectile(object, owner, motion, time, setup);
    PROJECTILE *shot = projectile_state(object);

    set_projectile_masks(&geometry, 0x3AB36, contact_weapon_10);
    geometry.identifier = 0;
    uint32 shape = create_collision_shape(object, &geometry, time);
    scene_entry(object)->collision = shape;
    scene_entry(object)->event.handler = tick_weapon_10_projectile;
    scene_entry(object)->event.due = time + 75;
    enqueue_event(&scene_entry(object)->event);
    shot->voice = (uint16)sound_play_at_node(1155, 128, 256, scene_entry(object)->node, time, 1);
    shot->projection = create_projectile_projection(owner, motion, time);
    return object;
}

static uint32 aim_lightning(uint32 object, uint32 output[3], uint32 mode)
{
    FUNCTION_MARKER(0x8009FA98, "GAME.BIN");
    PROJECTILE *shot = projectile_state(object);
    const ACTOR_SLOT *best = NULL;
    const ACTOR_SLOT *own = projectile_shooter(object);
    sint32 distance = 0x3FFFFFFF;
    for (ACTOR_SLOT *member = actor_schedule.first_active; member; member = member->next_active)
    {
        sint32 eligible = 0;
        if ((sint32)mode >= 0 && (sint32)mode < 2)
        {
            switch ((member->type))
            {
                case 0:
                case 2:
                case 37:
                case 40:
                case 41:
                case 49:
                case 51:
                case 53:
                case 55:
                case 57:
                case 59:
                case 61:
                case 63:
                case 65:
                case 67:
                case 69:
                case 71:
                case 73:
                case 74:
                case 75:
                case 76:
                case 77:
                case 149:
                case 153:
                case 156:
                case 159:
                case 160:
                case 161:
                case 164:
                case 166:
                case 167:
                case 168:
                case 174:
                case 175:
                case 229:
                case 230:
                case 231:
                case 233:
                case 234:
                case 235:
                case 236:
                case 237:
                case 239:
                case 240:
                case 241:
                case 242:
                case 248:
                case 249:
                case 254:
                    break;
                default:
                    eligible = member != own;
                    break;
            }
        }
        else if (mode == 2 && (member->type == 76 || member->type == 68 || member->type == 255))
        {
            eligible = 1;
            if (own->type == 66 || own->type == 75)
            {
                sint32 angle = (sint16)relative_target_angle(own->object, member->object, event_time_ms);
                sint32 second = (sint16)relative_target_angle(own->object, member->object, event_time_ms);
                eligible = (angle < 0 ? -second : second) < 3640;
            }
        }
        if (eligible)
        {
            uint32 actor = member->object;
            if (scene_entry(actor)->grid_effect.order_slot != 1 && scene_entry(actor)->parts.state != 3 && scene_entry(actor)->parts.state != 1)
            {
                sint32 candidate = estimate_target_distance(scene_node(scene_entry(object)->node)->local, scene_node(scene_entry(actor)->node)->local);
                if (candidate < distance)
                {
                    distance = candidate;
                    best = member;
                }
            }
        }
    }
    MATRIX basis = identity_q14;
    rotate_basis(&basis, ROTATE_X, (uint16)scene_random15());
    if (best && (sint16)shot->size * 3 / 2 >= distance)
    {
        for (uint32 offset = 0; offset < 12; offset += 4)
        {
            output[offset / 4] = scene_node(scene_entry(best->object)->node)->local.axis[offset / 4] - scene_node(scene_entry(object)->node)->local.axis[offset / 4];
        }
        if ((sint16)shot->size < distance)
        {
            if (!distance)
                native_guest_break(0x8009FA98, 7);
            sint32 value = output[0] * (uint32)(sint16)shot->size;
            if (distance == -1 && value == INT32_MIN)
                native_guest_break(0x8009FA98, 6);
            output[0] = value / distance;
            value = output[2] * (uint32)(sint16)shot->size;
            if (distance == -1 && value == INT32_MIN)
                native_guest_break(0x8009FA98, 6);
            output[2] = value / distance;
            distance = (sint16)shot->size;
        }
    }
    else
    {
        distance = 6000;
        uint32 index = (((continuous_random15() * 2 & 65535) + 8) >> 4) * 2;
        output[0] = (angle_sine_q14[index / 2] * 375) >> 10;
        output[1] = 0 - scene_node(scene_entry(object)->node)->local.y;
        output[2] = (angle_sine_q14[ANGLE_QUARTER_SAMPLES + index / 2] * 375) >> 10;
    }
    set_shape_scale(scene_entry(object)->shape, (sint16)(distance / 19));
    sint32 angle = (sint16)angle_atan2(distance, output[1]);
    append_z_rotation(&basis, (uint16)angle);
    angle = (sint16)(0 - angle_atan2(output[0], output[2]));
    append_y_rotation(&basis, (uint16)angle);
    return set_node_basis(scene_entry(object)->node, &basis);
}

static uint32 tick_lightning(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x8009F944, "GAME.BIN");
    PROJECTILE *shot = projectile_state(object);
    set_object_time(scene_entry(object)->node, time);
    if (time != scene_entry(object)->last_update)
    {
        sound_update_at_node((uint32)(sint16)shot->voice, scene_entry(object)->node, 128, time);
        if (scene_entry(object)->shape)
        {
            uint32 actor = projectile_shooter(object)->object;
            EFFECT_FRAMES table = actor && scene_entry(actor)->parts.type == 255 ? effect_frames_530 : effect_frames_538;
            uint32 index = continuous_random15() & 7;
            scene_shape(scene_entry(object)->shape)->model = table.handles[index];
        }
        scene_entry(object)->last_update = time;
    }
    if ((sint32)shot->expires < (sint32)time)
        return destroy_projectile(object);
    scene_entry(object)->event.due = time + 50;
    return enqueue_event(&scene_entry(object)->event);
}

uint32 init_lightning(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x8009F7FC, "GAME.BIN");
    PROJECTILE_SETUP setup;
    COLLISION_SETUP geometry;
    uint32 actor = motion->shooter->object;
    setup.shape_resource = (scene_entry(actor)->parts.type == 255 ? effect_frames_530 : effect_frames_538).handles[0];
    sint32 type = (sint16)motion->pitch;
    setup.sound_resource = 0;
    motion->speed = 0;
    if (type != 2)
        motion->position.y = motion->position.y + (type == 1 ? -1600 : 3000);
    setup.geometry_template = &geometry;
    setup.behavior = 6;
    init_projectile(object, owner, motion, time, setup);

    set_projectile_masks(&geometry, 0x403AB36, contact_lightning);
    aim_lightning(object, geometry.offset, (uint32)(sint16)motion->pitch);
    geometry.identifier = 0;
    uint32 shape = create_collision_shape(object, &geometry, time);
    scene_entry(object)->collision = shape;
    scene_entry(object)->event.handler = tick_lightning;
    scene_entry(object)->event.due = time + 50;
    enqueue_event(&scene_entry(object)->event);

    return object;
}

static sint32 scaled_projectile_size(const PROJECTILE *shot, sint32 divisor)
{
    return (sint16)((sint16)shot->size * 256 / divisor);
}

static uint32 restore_shooter_contact(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800B9DA0, "GAME.BIN");
    PROJECTILE *shot = projectile_state(object);
    const ACTOR_SLOT *source = shot->excluded;
    if (!source)
        return UINT32_MAX;
    uint32 result = shot->excluded_serial;
    if (source->serial != result)
        return result;
    result = source->activity & 15;
    if (result != 2)
        return result;
    if (scene_entry(source->object)->collision)
    {
        sint32 type = (sint16)source->placement.type;
        if (type < 3 || type >= 5 && type != 10)
            enable_contact_pair(scene_entry(object)->collision, scene_entry(source->object)->collision, time);
    }
    shot->excluded = NULL;
    return UINT32_MAX;
}

static uint32 tick_explosive(uint32 object, uint32 time, sint32 barrel)
{
    PROJECTILE *shot = projectile_state(object);
    restore_shooter_contact(object, time);
    if (shot->airborne)
    {
        uint32 elapsed = time - scene_entry(object)->last_update;
        if (elapsed)
        {
            set_object_time(scene_entry(object)->node, time);
            uint32 node = scene_entry(object)->node;
            scene_node(node)->velocity.y = scene_node(node)->velocity.y - elapsed * 5;
            update_velocity_flags(scene_entry(object)->node);
        }
    }
    scene_entry(object)->event.due = time + 200;
    sint32 expired = (sint32)shot->expires < (sint32)time;
    scene_entry(object)->last_update = time;
    if (!expired)
        return enqueue_event(&scene_entry(object)->event);
    sint32 phase = (sint16)shot->phase;
    scene_entry(object)->event.due = time + 180;
    if (phase != -1)
    {
        if ((sint32)(shot->expires + 400) < (sint32)time)
        {
            sound_play_at_node(1362, 128, 256, scene_entry(object)->node, time, 0);
            if (barrel)
            {
                emit_combined_effect_507_525(scene_entry(object)->node, scaled_projectile_size(shot, 4000), 6, time);
                shot->airborne = 0;
            }
            return destroy_projectile(object);
        }
        return enqueue_event(&scene_entry(object)->event);
    }
    SCENE_POSITION *position = local_position_ref(scene_node(scene_entry(object)->node), time);
    sound_play_at_node(417, 128, 256, scene_entry(object)->node, time, 0);
    if ((sint32)position->y >= 201)
    {
        emit_layered_radial_effect_483(scene_entry(object)->node, scaled_projectile_size(shot, 1000), 6, time);
        emit_radial_effect_1183(scene_entry(object)->node, scaled_projectile_size(shot, 2000), 4, time);
        emit_rotated_effect_450(scene_entry(object)->node, scaled_projectile_size(shot, 1000), 6, time);
        emit_rotated_effect_450(scene_entry(object)->node, scaled_projectile_size(shot, 2000), 6, time);
    }
    else if (barrel && (sint32)position->y < -200)
    {
        sound_play_at_node(1362, 128, 128, scene_entry(object)->node, time, 0);
        emit_combined_effect_490_525(scene_entry(object)->node, scaled_projectile_size(shot, 1000), 1, time);
        emit_scaled_effect_491(scene_entry(object)->node, scaled_projectile_size(shot, 4000), 1, time);
    }
    else
    {
        sound_play_at_node(1362, 128, 128, scene_entry(object)->node, time, 0);
        emit_scaled_effect_593(scene_entry(object)->node, (sint16)shot->size / 14, time);
        emit_scaled_effect_579(scene_entry(object)->node, (sint16)shot->size / 14, time);
        SCENE_VECTOR offset = {0};
        spawn_blast_particle(scene_entry(object)->node, offset, 0, scaled_projectile_size(shot, 5000), 6, time);
        offset.y = 1000;
        spawn_blast_particle(scene_entry(object)->node, offset, 100, scaled_projectile_size(shot, 4000), 6, time);
        offset.y = 2000;
        spawn_blast_particle(scene_entry(object)->node, offset, 200, scaled_projectile_size(shot, 2000), 6, time);
    }
    set_shape_scale(scene_entry(object)->shape, 10);
    uint32 flags = shot->damage;
    shot->phase = 100;
    shot->damage = (uint16)(flags | 0x2000);
    COLLISION_SETUP geometry;
    geometry.node_id = 0x10000001;
    geometry.parameter = 200;
    geometry.owner = object;
    geometry.part = 0;
    geometry.category = collision_shape(scene_entry(object)->collision)->category;
    sint32 size = (sint16)shot->size;
    set_collision_extents(&geometry, size, barrel ? size / 2 : 2000);
    set_projectile_masks(&geometry, barrel ? 0x2097EFB6 : 0x2487EF36, contact_burst);
    release_collision_shape(scene_entry(object)->collision);
    geometry.identifier = 0;
    scene_entry(object)->collision = create_collision_shape(object, &geometry, time);
    if (barrel)
    {
        TERRAIN_COLLIDER *collider = terrain_collider(scene_entry(object)->terrain);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            collider->radius[axis] = (uint32)(sint16)shot->size;
        }
        set_object_time(scene_entry(object)->node, time);
        update_velocity_flags(scene_entry(object)->node);
    }
    return enqueue_event(&scene_entry(object)->event);
}

static uint32 tick_standard_explosive(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800A13D0, "GAME.BIN");
    return tick_explosive(object, time, 0);
}

uint32 init_mine(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x800A12D0, "GAME.BIN");
    PROJECTILE_SETUP setup;
    COLLISION_SETUP geometry;
    setup.shape_resource = motion->source_type == 10 ? 2293 : 1182;
    setup.sound_resource = 0;
    setup.geometry_template = &geometry;
    setup.behavior = 6;
    init_projectile(object, owner, motion, time, setup);
    PROJECTILE *shot = projectile_state(object);
    set_collision_extents(&geometry, 100, 1000);
    set_projectile_masks(&geometry, 0x2487EF36, contact_mine);
    geometry.identifier = 0;
    uint32 shape = create_collision_shape(object, &geometry, time);
    scene_entry(object)->collision = shape;
    scene_entry(object)->event.handler = tick_standard_explosive;
    scene_entry(object)->event.due = time + 200;
    enqueue_event(&scene_entry(object)->event);
    shot->airborne = 1;
    return object;
}

static uint32 tick_rocket_launcher_projectile(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800A2F7C, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    PROJECTILE_LAUNCH motion = {0};
    motion.source_type = UINT32_MAX;
    motion.secondary = (uint16)4000;
    motion.speed = 2500;
    motion.scale = (uint16)304;
    motion.magnitude = (uint16)-8332;
    motion.pitch = (uint16)0x4000;
    motion.category = 0x4000;
    motion.kind = (uint16)3;
    motion.side = (uint8)0;
    motion.heading = (uint16)0;
    motion.duration = 550;
    motion.shooter = projectile_shooter(object);
    motion.position = node_world_position(scene_entry(object)->node, time);
    motion.basis = identity_q14;
    rotate_basis(&motion.basis, ROTATE_X, motion.pitch);
    uint32 spawned = create_rocket(scene_parent(object), &motion, time);
    if (spawned)
    {
        uint32 actor = projectile_shooter(spawned)->object;
        disable_contact_pair(scene_entry(spawned)->collision, scene_entry(actor)->collision);
        uint32 linked = scene_entry(actor)->parts.peer;
        if (linked)
            disable_contact_pair(scene_entry(spawned)->collision, scene_entry(linked)->collision);
    }
    return destroy_projectile(object);
}

uint32 init_weapon_12_projectile(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x800A2E9C, "GAME.BIN");
    PROJECTILE_SETUP setup;
    COLLISION_SETUP geometry;
    setup.shape_resource = 1205;
    setup.sound_resource = 1149;
    motion->scale = (uint16)350;
    setup.geometry_template = &geometry;
    setup.behavior = 6;
    init_projectile(object, owner, motion, time, setup);
    set_collision_cube(&geometry, 100);
    set_projectile_masks(&geometry, 0x3AB36, contact_cannonball);
    geometry.identifier = 0;
    uint32 shape = create_collision_shape(object, &geometry, time);
    scene_entry(object)->collision = shape;
    scene_entry(object)->event.handler = tick_rocket_launcher_projectile;
    scene_entry(object)->event.due = time + 1500;
    enqueue_event(&scene_entry(object)->event);

    return object;
}

static uint32 tick_oil_slick(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800A5D30, "GAME.BIN");
    PROJECTILE *shot = projectile_state(object);
    EFFECT_REQUEST play = {.basis = identity_q14};
    if (shot->airborne)
    {
        uint32 elapsed = time - scene_entry(object)->last_update;
        if (elapsed)
        {
            set_object_time(scene_entry(object)->node, time);
            uint32 node = scene_entry(object)->node;
            scene_node(node)->velocity.y = scene_node(node)->velocity.y - elapsed * 3;
            update_velocity_flags(scene_entry(object)->node);
        }
        scene_entry(object)->event.due = time + 200;
    }
    else
    {
        uint32 phase = shot->phase;
        scene_entry(object)->event.due = time + 250;
        if (!(phase & 0x3000))
        {
            uint32 amount = phase & 0xFFF;
            sint32 limit = (sint16)shot->size / 240 + 30;
            set_shape_scale(scene_entry(object)->shape, amount * 2 | 1);
            if ((sint32)amount < limit)
            {
                phase = shot->phase + 4;
                scene_entry(object)->event.due = time + 100;
            }
            else
                phase = (uint32)((sint16)shot->size / 240 + 30) | 0x2000;
            shot->phase = (uint16)phase;
        }
    }
    sint32 before = (sint32)time < (sint32)shot->expires;
    scene_entry(object)->last_update = time;
    if (before && (shot->phase & 0x3000) == 0x1000)
    {
        sint32 amount = (shot->phase & 0xFFF) / 8 - 1;
        if (amount <= 0)
            amount = 1;
        shot->voice = (uint16)sound_play_at_node(1153, 1, 256, scene_entry(object)->node, time, 1);
        init_effect_record(scene_entry(object)->node, time, &play);
        play.pause = 400;
        play.pause_mode = 1;
        play.textures = effect_frames_546;
        play.duration = 800 * amount;
        play.repeats = amount;
        sint32 size = (sint16)shot->size / 14;
        play.initial = 10;
        play.frame_count = 8 * amount;
        play.mode = 64;
        play.angle = size;
        play.final = size;
        uint32 node = scene_entry(object)->node;
        uint32 x = scene_node(node)->velocity.x, y = scene_node(node)->velocity.y, z = scene_node(node)->velocity.z;
        play.velocity.x = x;
        play.velocity.y = y;
        play.velocity.z = z;
        shot->effect = create_scene_effect(scene_object_root, time, 6, &play);
        init_effect_record(scene_entry(object)->node, time, &play);
        play.duration = 800;
        play.pause = 0;
        play.textures = effect_frames_546;
        play.repeats = 2;
        size = (sint16)shot->size / 14;
        play.initial = 10;
        play.angle = 10;
        play.frame_count = 16;
        play.mode = 64;
        play.final = size;
        node = scene_entry(object)->node;
        x = scene_node(node)->velocity.x;
        y = scene_node(node)->velocity.y;
        z = scene_node(node)->velocity.z;
        play.velocity.x = x;
        play.velocity.y = y;
        play.velocity.z = z;
        create_scene_effect(scene_object_root, time, 6, &play);
        uint32 flags = shot->damage;
        shot->expires = time - 1;
        shot->damage = (uint16)(flags | 0x2000);
    }
    if ((sint32)shot->expires >= (sint32)time)
        return enqueue_event(&scene_entry(object)->event);
    if ((shot->phase & 0x3000) == 0x1000)
    {
        COLLISION_SETUP geometry;
        geometry.node_id = 0x10000001;
        geometry.parameter = 200;
        geometry.category = 0x4000;
        geometry.owner = object;
        geometry.part = 0;
        set_collision_extents(&geometry, 26 * (shot->phase & 0xFFF) + 1100, 1000);
        set_projectile_masks(&geometry, 0x403AB36, contact_oil_slick);
        release_collision_shape(scene_entry(object)->collision);
        geometry.identifier = 0;
        uint32 shape = create_collision_shape(object, &geometry, time);
        sint32 divisor = (sint16)shot->size / 80;
        sint32 volume = 80 * (shot->phase & 0xFFF);
        if (!divisor)
            native_guest_break(0x800A5D30, 7);
        scene_entry(object)->collision = shape;
        sound_update_at_node((uint32)(sint16)shot->voice, scene_entry(object)->node, volume / divisor & 255, time);
    }
    set_shape_scale(scene_entry(object)->shape, (shot->phase & 0xFFF) * 2 | 1);
    uint32 phase = shot->phase;
    uint32 next = phase - 1;
    if ((sint32)((phase & 0xFFF) - 1) >= 20)
    {
        shot->phase = (uint16)next;
        if ((next & 0x3000) != 0x1000)
            shot->phase = (uint16)(phase - 2);
        scene_entry(object)->event.due = time + 100;
        return enqueue_event(&scene_entry(object)->event);
    }
    if ((sint16)shot->voice != -1)
    {
        spawn_oil_particle(scene_entry(object)->node, (SCENE_VELOCITY){.y = 500}, 300, 800, time);
        sound_stop_voice((uint32)(sint16)shot->voice);
        shot->voice = 65535;
    }
    return destroy_projectile(object);
}

uint32 init_oil_slick(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x800A5BBC, "GAME.BIN");
    PROJECTILE_SETUP setup;
    COLLISION_SETUP geometry;
    setup.shape_resource = motion->source_type == 39 ? 3132 : 1206;
    setup.sound_resource = 0;
    setup.geometry_template = &geometry;
    setup.behavior = 6;
    init_projectile(object, owner, motion, time, setup);
    PROJECTILE *shot = projectile_state(object);
    geometry.category = 0x800000;
    set_collision_extents(&geometry, 500, 1000);
    set_projectile_masks(&geometry, 0x2486EF36, contact_oil_slick);
    geometry.identifier = 0;
    uint32 shape = create_collision_shape(object, &geometry, time);
    scene_entry(object)->collision = shape;
    suspend_collision_shape(shape);
    scene_entry(object)->event.handler = tick_oil_slick;
    scene_entry(object)->event.due = time + 200;
    enqueue_event(&scene_entry(object)->event);
    shot->voice = 65535;
    shot->airborne = 1;
    shot->phase = 40;
    shot->oil_health = (uint16)((sint16)motion->pitch == 1 ? 0 : -((sint16)((uint32)motion->magnitude | 0x2000) * 2));
    set_shape_scale(scene_entry(object)->shape, 80);
    return object;
}

static uint32 tick_rocket(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800A9950, "GAME.BIN");
    PROJECTILE *shot = projectile_state(object);
    uint32 deadline = shot->expires;
    shot->excluded = NULL;
    scene_entry(object)->event.due = time + 100;
    scene_entry(object)->last_update = time;
    if ((sint32)deadline >= (sint32)time)
    {
        if (projectile_shooter(object)->type == 255)
        {
            uint32 model = scene_entry(object)->shape;
            set_shape_scale(model, (sint16)(scene_shape(model)->scale + 32));
        }
        emit_stationary_effect_1161(scene_entry(object)->node, 300, time);
        return enqueue_event(&scene_entry(object)->event);
    }
    sint32 phase = (sint16)shot->phase;
    scene_entry(object)->event.due = time + 180;
    if (phase != -1)
    {
        if ((sint32)(shot->expires + 400) < (sint32)time)
            return destroy_projectile(object);
        return enqueue_event(&scene_entry(object)->event);
    }
    sound_play_at_node(416, ((sint16)shot->size >> 4) - 32, 256, scene_entry(object)->node, time, 0);
    if (terrain_collider(scene_entry(object)->terrain)->flags & 8 && !(shot->expires & 1))
    {
        emit_layered_radial_effect_483(scene_entry(object)->node, scaled_projectile_size(shot, 1000), 6, time);
        emit_radial_effect_1183(scene_entry(object)->node, scaled_projectile_size(shot, 2000), 4, time);
        emit_rotated_effect_450(scene_entry(object)->node, scaled_projectile_size(shot, 1000), 6, time);
    }
    emit_rotated_effect_450(scene_entry(object)->node, scaled_projectile_size(shot, 2000), 6, time);
    set_shape_scale(scene_entry(object)->shape, 10);
    uint32 flags = shot->damage;
    shot->phase = 100;
    shot->damage = (uint16)(flags | 0x2000);
    COLLISION_SETUP geometry;
    geometry.node_id = 0x10000001;
    geometry.parameter = 200;
    geometry.owner = object;
    geometry.part = 0;
    geometry.category = collision_shape(scene_entry(object)->collision)->category;
    set_collision_extents(&geometry, (sint16)shot->size, 2000);
    set_projectile_masks(&geometry, 0x2487EF36, contact_burst);
    release_collision_shape(scene_entry(object)->collision);
    geometry.identifier = 0;
    scene_entry(object)->collision = create_collision_shape(object, &geometry, time);
    return enqueue_event(&scene_entry(object)->event);
}

uint32 init_rocket(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x800A9798, "GAME.BIN");
    PROJECTILE_SETUP setup;
    COLLISION_SETUP geometry;
    setup.shape_resource = 1205;
    setup.sound_resource = 0;
    setup.geometry_template = &geometry;
    setup.behavior = 6;
    init_projectile(object, owner, motion, time, setup);
    set_collision_extents(&geometry, 100, 1000);
    set_projectile_masks(&geometry, 0x2487EF36, contact_mine);
    geometry.identifier = 0;
    uint32 shape = create_collision_shape(object, &geometry, time);
    scene_entry(object)->collision = shape;
    sound_play_at_node(1156, 128, 256, scene_entry(object)->node, time, 0);
    scene_entry(object)->event.handler = tick_rocket;
    scene_entry(object)->event.due = time + 100;
    enqueue_event(&scene_entry(object)->event);
    return object;
}

static uint32 tick_plasma_burst_projectile(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800AD8A4, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    uint32 elapsed = time - scene_entry(object)->last_update;
    if (elapsed)
    {
        uint32 node = scene_entry(object)->node;
        scene_node(node)->velocity.y = scene_node(node)->velocity.y - elapsed * 5;
        update_velocity_flags(scene_entry(object)->node);
        invalidate_object_matrix(scene_entry(object)->node);
        scene_entry(object)->last_update = time;
    }
    SCENE_POSITION *position = world_position_ref(scene_node(scene_entry(object)->node), time);
    SCENE_POSITION *player_position = world_position_ref(scene_node(scene_entry(player_roster.primary)->node), time);
    if ((sint32)player_position->y < (sint32)position->y)
    {
        scene_entry(object)->event.due = time + 200;
        return enqueue_event(&scene_entry(object)->event);
    }
    PROJECTILE_LAUNCH motion = {0};
    motion.source_type = UINT32_MAX;
    motion.speed = 1666;
    motion.scale = (uint16)320;
    motion.category = 0x4000;
    motion.magnitude = (uint16)50;
    motion.kind = (uint16)9;
    motion.side = (uint8)0;
    motion.pitch = (uint16)0;
    motion.heading = (uint16)0;
    motion.duration = 5000;
    motion.secondary = (uint16)0;
    motion.shooter = projectile_shooter(object);
    motion.position = node_world_position(scene_entry(object)->node, time);
    player_position = world_position_ref(scene_node(scene_entry(player_roster.primary)->node), time);
    motion.position.y = player_position->y + 500;
    for (uint32 i = 0; i < 9; ++i)
    {
        motion.basis = heading_basis((uint16)(i * 7281));
        uint32 spawned = create_plasma(scene_parent(object), &motion, time);
        if (spawned)
        {
            uint32 actor = projectile_shooter(spawned)->object;
            disable_contact_pair(scene_entry(spawned)->collision, scene_entry(actor)->collision);
            uint32 linked = scene_entry(actor)->parts.peer;
            if (linked)
                disable_contact_pair(scene_entry(spawned)->collision, scene_entry(linked)->collision);
        }
    }
    sound_play_at_node(416, 128, 256, scene_entry(object)->node, time, 0);
    return destroy_projectile(object);
}

uint32 init_weapon_11_projectile(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x800AD798, "GAME.BIN");
    PROJECTILE_SETUP setup;
    COLLISION_SETUP geometry;
    setup.shape_resource = 4687;
    setup.sound_resource = 1149;
    motion->scale = (uint16)256;
    setup.geometry_template = &geometry;
    setup.behavior = 6;
    init_projectile(object, owner, motion, time, setup);
    PROJECTILE *shot = projectile_state(object);
    set_collision_cube(&geometry, 100);
    set_projectile_masks(&geometry, 0x3AB36, contact_cannonball);
    geometry.identifier = 0;
    uint32 shape = create_collision_shape(object, &geometry, time);
    scene_entry(object)->collision = shape;
    scene_entry(object)->event.handler = tick_plasma_burst_projectile;
    scene_entry(object)->event.due = time + 50;
    enqueue_event(&scene_entry(object)->event);
    shot->projection = create_projectile_projection(owner, motion, time);
    return object;
}

static uint32 tick_plasma(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800AF9B4, "GAME.BIN");
    PROJECTILE *shot = projectile_state(object);
    set_object_time(scene_entry(object)->node, time);
    if (time != scene_entry(object)->last_update)
    {
        uint32 voice = (uint32)(sint16)shot->voice, node = scene_entry(object)->node;
        scene_entry(object)->last_update = time;
        sound_update_at_node(voice, node, 64, time);
    }
    if ((sint32)shot->expires < (sint32)time)
        return destroy_projectile(object);
    if ((sint32)scene_node(scene_entry(object)->node)->world.y <= 0)
    {
        sound_play_at_node(1152, 128, 256, scene_entry(object)->node, time, 0);
        scene_node(scene_entry(object)->node)->world.y = 0;
        spawn_shot_particles(scene_entry(object)->node, time);
        return destroy_projectile(object);
    }
    scene_entry(object)->event.due = time + 200;
    return enqueue_event(&scene_entry(object)->event);
}

uint32 init_plasma(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x800AF810, "GAME.BIN");
    PROJECTILE_SETUP setup;
    COLLISION_SETUP geometry;
    uint32 type = motion->shooter->type;
    setup.shape_resource = type == 41 ? 4687 : type == 40 ? 3133 : 1207;
    motion->duration = 5000;
    if (type == 33)
        motion->position.y += 2000;
    setup.sound_resource = 0;
    setup.geometry_template = &geometry;
    setup.behavior = 6;
    init_projectile(object, owner, motion, time, setup);
    PROJECTILE *shot = projectile_state(object);

    set_projectile_masks(&geometry, 0x3AB36, contact_cannonball);
    geometry.identifier = 0;
    uint32 shape = create_collision_shape(object, &geometry, time);
    scene_entry(object)->collision = shape;
    scene_entry(object)->event.handler = tick_plasma;
    scene_entry(object)->event.due = time + 200;
    enqueue_event(&scene_entry(object)->event);
    shot->projection = create_projectile_projection(owner, motion, time);
    shot->voice = (uint16)sound_play_at_node(1208, 42, 256, scene_entry(object)->node, time, 1);
    shot->subtype = (uint16)9;
    return object;
}

static uint32 tick_torpedo(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800B5A8C, "GAME.BIN");
    PROJECTILE *shot = projectile_state(object);
    sound_update_at_node((uint32)(sint16)shot->voice, scene_entry(object)->node, 160, time);
    adjust_motion_pitch(scene_entry(object)->node, (uint32)(sint16)shot->voice, 512, time);
    native_pump();
    set_object_time(scene_entry(object)->node, time);
    uint32 result = scene_entry(object)->last_update;
    if (time == result)
        return result;
    if ((sint32)shot->expires < (sint32)time)
        return destroy_projectile(object);
    spawn_falling_particles(scene_entry(object)->node, 1, 0, time);
    scene_entry(object)->last_update = time;
    scene_entry(object)->event.due = time + 300;
    return enqueue_event(&scene_entry(object)->event);
}

uint32 init_torpedo(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time)
{
    FUNCTION_MARKER(0x800B597C, "GAME.BIN");
    PROJECTILE_SETUP setup;
    COLLISION_SETUP geometry;
    setup.shape_resource = 3005;
    setup.sound_resource = 0;
    motion->category = 0x100000;
    setup.geometry_template = &geometry;
    setup.behavior = 1;
    init_projectile(object, owner, motion, time, setup);
    PROJECTILE *shot = projectile_state(object);
    set_collision_extents(&geometry, 1000, 2000);
    set_projectile_masks(&geometry, 0x200582B2, contact_torpedo);
    geometry.identifier = 0;
    uint32 shape = create_collision_shape(object, &geometry, time);
    scene_entry(object)->collision = shape;
    shot->subtype = (uint16)8;
    scene_entry(object)->event.handler = tick_torpedo;
    scene_entry(object)->event.due = time + 400;
    enqueue_event(&scene_entry(object)->event);
    shot->voice = (uint16)sound_play_at_node(3004, 160, 512, scene_entry(object)->node, time, 1);
    return object;
}

uint32 tick_explosive_barrel(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x80095768, "GAME.BIN");
    return tick_explosive(object, time, 1);
}

static uint32 tick_weapon_10_emitter(uint32 object, uint32 unused, uint32 time)
{
    FUNCTION_MARKER(0x800A7700, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    ACTOR_EMITTER *state = &scene_entry(object)->parts.emitter;
    if ((sint32)state->phase_time < (sint32)time)
    {
        if (state->active == 1)
        {
            state->active = 0;
            state->phase_time = time + (scene_random15() & 0xFFF);
            sound_stop_voice(scene_entry(object)->parts.voice);
            scene_entry(object)->parts.voice = -1;
        }
        else
        {
            state->active = 1;
            state->phase_time = time + (scene_random15() & 0x7FFF) + 10000;
            if (scene_entry(object)->parts.voice == -1)
            {
                uint32 sound = sound_play_at_node(1492, 255, 128, scene_entry(object)->node, time, 1);
                scene_entry(object)->parts.voice = (sint16)sound;
            }
        }
    }
    if ((sint32)state->smoke_time < (sint32)time)
    {
        init_effect_record(scene_entry(object)->node, time, &play);
        play.pause_mode = 1;
        uint32 difference = state->phase_time - time;
        do
        {
            uint32 vertical = 64;
            if (state->active != 1)
                vertical = ((sint32)(35768 - difference) >> 9) + (scene_random15() & 15);
            play.velocity.y = vertical;
            play.velocity.x = 0;
            play.velocity.z = 0;
            uint32 random = scene_random15();
            uint32 y = play.position.y + 1000;
            play.position.x = play.position.x - 1024 + (random & 0x7FF);
            play.position.y = y;
            random = scene_random15();
            play.textures = effect_frames_1161;
            play.duration = 4000;
            play.frame_count = 12;
            uint32 owner = scene_object_root;
            play.initial = 408;
            play.final = 560;
            play.angle = 408;
            play.position.z = play.position.z - 1024 + ((uint32)((sint32)random >> 5) & 0x7FF);
            create_scene_effect(owner, time, 6, &play);
            if (state->active == 1)
            {
                state->smoke_time = time + 750;
                break;
            }
            uint32 step = (uint32)((sint32)difference >> 4) + 1000;
            if ((sint32)step > 4000)
                step = 4000;
            state->smoke_time = time + step + play.pause;
            play.pause += step;
        } while ((sint32)state->smoke_time < (sint32)(time + 250));
    }
    if (state->active == 1 && (sint32)state->projectile_time < (sint32)time)
    {
        uint32 pitch = (scene_random15() & 0x1FFF) - 12288;
        uint32 random = scene_random15();
        PROJECTILE_LAUNCH motion = {0};
        motion.basis = heading_basis((uint16)(random * 2));
        rotate_basis(&motion.basis, ROTATE_X, (uint16)pitch);
        motion.position.x = scene_node(scene_entry(object)->node)->world.x;
        motion.position.y = scene_node(scene_entry(object)->node)->world.y + 1000;
        uint32 z = scene_node(scene_entry(object)->node)->world.z;
        motion.scale = (uint16)288;
        motion.position.z = z;
        ACTOR_SLOT *slot = require_actor_slot(object);
        motion.speed = 2000;
        motion.category = 0x4000;
        motion.kind = (uint16)10;
        motion.magnitude = (uint16)20;
        motion.shooter = slot;
        /* Define fields the original leaves dependent on prior stack contents */
        motion.pitch = (uint16)0;
        motion.heading = (uint16)0;
        motion.source_type = UINT32_MAX;
        motion.duration = 0;
        motion.secondary = (uint16)0;
        create_weapon_10_projectile(scene_entry(object)->parts.spawn_owner, &motion, time);
        state->projectile_time = time + 1000;
    }
    return schedule_weapon_10_emitter(object, 0, time + 250);
}

uint32 schedule_weapon_10_emitter(uint32 object, uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x800A7A60, "GAME.BIN");
    scene_entry(object)->event.handler = tick_weapon_10_emitter;
    return queue_scene_event(object, first, second);
}

static uint32 schedule_rocket(uint32 object, uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x800A991C, "GAME.BIN");
    scene_entry(object)->event.handler = tick_rocket;
    scene_entry(object)->event.context = first;
    scene_entry(object)->event.due = second;
    return enqueue_event(&scene_entry(object)->event);
}

static uint32 land_oil_slick(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A62B0, "GAME.BIN");
    PROJECTILE *shot = projectile_state(object);
    set_object_time(scene_entry(object)->node, time);
    sound_play_at_node(1362, 78, 256, scene_entry(object)->node, time, 0);
    uint32 node = scene_entry(object)->node;
    scene_node(node)->velocity.x = (sint32)scene_node(node)->velocity.x / 4;
    scene_node(scene_entry(object)->node)->velocity.y = 0;
    node = scene_entry(object)->node;
    scene_node(node)->velocity.z = (sint32)scene_node(node)->velocity.z / 4;
    uint32 result = update_velocity_flags(scene_entry(object)->node);
    shot->airborne = 0;
    return result;
}

uint32 projectile_terrain_contact(uint32 object, const TERRAIN_CONTACT *contact, uint32 time)
{
    FUNCTION_MARKER(0x800B6E64, "GAME.BIN");
    PROJECTILE *shot = projectile_state(object);
    uint32 result;
    sint32 type;
    if (contact->kind != 1)
    {
        sound_play_at_node(1362, 88, 256, scene_entry(object)->node, time, 0);
        type = (sint16)shot->kind;
        if (type != 5)
        {
            spawn_water_ring(scene_entry(object)->node, 208, time);
            native_pump();
            uint32 geometry = scene_entry(object)->collision;
            if (geometry != 0 && collision_shape(geometry)->suspended != 0)
            {
                resume_collision_shape(geometry, time);
                native_pump();
            }
            type = (sint16)shot->kind;
        }
        switch (type)
        {
            case 2:
                set_object_time(scene_entry(object)->node, time);
                set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){.y = (uint32)-300});
                {
                    SCENE_POSITION *angles = local_position_ref(scene_node(scene_entry(object)->node), time);
                    angles->y -= 20;
                    set_node_position(scene_entry(object)->node, (SCENE_POSITION){angles->x, angles->y, angles->z}, time);
                    GRID_EFFECT *effect = &scene_entry(object)->grid_effect;
                    shot->airborne = 0;
                    effect->order_slot = 1;
                }
                result = 1;
                goto finish;
            case 3:
                goto expire;
            case 4:
            case 5:
                if (type == 5)
                {
                    resume_collision_shape(scene_entry(object)->collision, time);
                    native_pump();
                    shot->phase = (uint16)((uint16)((sint16)shot->oil_health == 0 ? 4136 : 40));
                    scene_entry(object)->grid_effect.order_slot = 4;
                }
                set_object_time(scene_entry(object)->node, time);
                {
                    SCENE_VELOCITY velocity = node_velocity(scene_entry(object)->node);
                    velocity.x = (sint32)velocity.x / 4;
                    velocity.y = 0;
                    velocity.z = (sint32)velocity.z / 4;
                    set_node_velocity(scene_entry(object)->node, velocity);
                }
                if (type == 5)
                    update_velocity_flags(scene_entry(object)->node);
                {
                    SCENE_POSITION *angles = local_position_ref(scene_node(scene_entry(object)->node), time);
                    angles->y = (type == 5 ? 0 : 2);
                    result = set_node_position(scene_entry(object)->node, (SCENE_POSITION){angles->x, angles->y, angles->z}, time);
                }
                shot->airborne = 0;
                goto finish;
            case 6:
            case 7:
                spawn_impact_burst(scene_entry(object)->node, time);
                native_pump();
                break;
            default:
                break;
        }
        goto cleanup;
    }
    {
        const GRID_CURSOR *record = &contact->collider->cursor;
        MAP_CELL *material = record->cell;
        sint32 remaining = material->damage & 63;
        type = (sint16)shot->kind;
        if (remaining != 0 && type != 7 && type != 9 && type != 5)
        {
            sint32 damage = (sint16)shot->damage;
            uint32 stage = (uint32)material->damage >> 6;
            if (damage < 0)
            {
                if ((damage & 0x2000u) == 0)
                    goto expire;
                damage = -damage;
            }
            damage = damage / 20 + 1;
            do
            {
                sint32 difference = remaining - damage;
                if (difference > 0)
                {
                    remaining = difference;
                    damage = 0;
                }
                else
                {
                    damage -= remaining;
                    ++stage;
                    SCENE_POSITION spawn_origin = advance_node_position(scene_entry(object)->node, time);
                    uint32 index = material->surface;
                    emit_surface_change(spawn_origin.x, spawn_origin.z, index, index + 1, time);
                    native_pump();
                    index = material->surface + 1 & 255;
                    if (index >= map_metadata.surface_count)
                        native_missing(0x800B6E64, map_metadata.surface_count, index);
                    material->surface = (uint8)index;
                    remaining = (sint8)map_terrain.surfaces[index].durability;
                    refresh_world_cell(record);
                    native_pump();
                }
                material->damage = (uint8)(remaining + (stage << 6));
                if (damage <= 0 || remaining == 0)
                    break;
            } while (1);
            spawn_material_impact(scene_entry(object)->node, time);
            native_pump();
        }
        else if (type == 5)
        {
            uint16 flags = shot->phase;
            uint32 effect = shot->effect;
            shot->expires = time - 1;
            shot->airborne = 0;
            shot->phase = (uint16)(flags & 4095 | 0x3000);
            if (effect != 0)
            {
                destroy_scene_effect(shot->effect);
                shot->effect = 0;
                spawn_oil_particle(scene_entry(object)->node, (SCENE_VELOCITY){0}, 300, 800, time);
                native_pump();
                sound_stop_voice((uint32)(sint32)(sint16)shot->voice);
                shot->voice = 65535;
            }
            set_object_time(scene_entry(object)->node, time);
            set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
        }
        else
        {
            spawn_impact_burst(scene_entry(object)->node, time);
            native_pump();
        }
    }
    type = (sint16)shot->kind;
    if (type == 2 || type == 3 || (uint16)(type - 4) < 2u)
    {
        shot->expires = time - 1;
        set_terrain_collision_enabled(contact->collider->handle, 0);
        set_object_time(scene_entry(object)->node, time);
        result = set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
        goto finish;
    }
cleanup:
    result = destroy_projectile(object);
    native_pump();
    goto finish;
expire:
{
    uint32 collision = scene_entry(object)->terrain;
    shot->expires = time - 1;
    result = set_terrain_collision_enabled(collision, 0);
}
finish:
    return result;
}

uint32 tick_projectile_gravity(uint32 object, uint32 unused, uint32 time)
{
    FUNCTION_MARKER(0x8009540C, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    native_pump();
    uint32 elapsed = time - scene_entry(object)->last_update;
    if (elapsed != 0)
    {
        uint32 node = scene_entry(object)->node;
        scene_node(node)->velocity.y = scene_node(node)->velocity.y - elapsed * 6;
        update_velocity_flags(scene_entry(object)->node);
        scene_entry(object)->last_update = time;
    }
    scene_entry(object)->event.due = time + 200;
    uint32 queued = enqueue_event(&scene_entry(object)->event);
    native_pump();
    return queued;
}
