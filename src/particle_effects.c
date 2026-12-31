#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "particle_effects.h"
#include "hd.h"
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
#include "controls.h"
#include "game_clock.h"
#include "game_camera.h"
#include "weapons.h"
#include "texture.h"
#include "frame.h"
#include "results.h"
#include "native_cd_toc.h"
#include "background.h"
#include "native_card.h"
#include "archive_files.h"
#include "scene_effects.h"
#include "actor_lifecycle.h"
#include "actor_models.h"

uint32 emit_expanding_effect_466(uint32 node, uint32 unused, uint32 time)
{
    FUNCTION_MARKER(0x800B8D40, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    play.textures = effect_frames_466;
    play.duration = 900;
    play.final = 250;
    play.frame_count = 8;
    play.initial = 125;
    play.angle = 125;
    play.mode = 4;
    return create_scene_effect(scene_object_root, time, 1, &play);
}

uint32 spawn_material_impact(uint32 node, uint32 time)
{
    FUNCTION_MARKER(0x800B7F60, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    play.textures = effect_frames_442;
    play.duration = 300;
    play.final = 105;
    play.frame_count = 8;
    play.initial = 75;
    play.angle = 75;
    play.mode = 4;
    return create_scene_effect(scene_object_root, time, 6, &play);
}

uint32 spawn_oil_particle(uint32 node, SCENE_VELOCITY velocity, uint32 scale, uint32 duration, uint32 time)
{
    FUNCTION_MARKER(0x800B9A28, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    play.textures = effect_frames_1161;
    play.duration = (sint32)(sint16)duration;
    play.frame_count = 12;
    play.velocity = velocity;
    sint32 half = (sint16)scale / 2;
    play.initial = half;
    play.angle = half;
    play.final = scale;
    play.mode = 4;
    return create_scene_effect(scene_object_root, time, 6, &play);
}

static uint32 emit_terrain_particle(SCENE_POSITION position, uint32 time)
{
    FUNCTION_MARKER(0x800BBDF8, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    play.textures = effect_frames_450_short;
    play.duration = 1300;
    play.angle = 250;
    play.initial = 250;
    play.final = 1000;
    play.frame_count = 14;
    play.mode = 4;
    play.repeats = 1;
    play.attachment = 0;
    play.velocity = (SCENE_VELOCITY){0};
    play.flags = 0;
    play.pause = 0;
    play.pause_mode = 1;
    uint32 random = continuous_random15() & 255;
    play.position.x = position.x + random - 128;
    play.position.y = position.y + 750;
    random = continuous_random15() & 255;
    play.position.z = position.z + random - 128;
    return create_scene_effect(scene_object_root, time, 6, &play);
}

uint32 emit_stationary_effect_1161(uint32 node, uint32 scale, uint32 time)
{
    FUNCTION_MARKER(0x800B9988, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    play.textures = effect_frames_1161;
    play.duration = 400;
    play.frame_count = 12;
    play.velocity = (SCENE_VELOCITY){0};
    play.initial = (sint16)scale / 2;
    play.angle = (sint16)scale / 2;
    play.final = scale;
    play.mode = 4;
    return create_scene_effect(scene_object_root, time, 6, &play);
}

uint32 spawn_blast_particle(uint32 node, SCENE_VECTOR offset, uint32 delay, uint32 scale, uint32 flags, uint32 time)
{
    FUNCTION_MARKER(0x800B961C, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    play.position.x += offset.x;
    play.position.y += offset.y;
    play.textures = effect_frames_450_short;
    play.duration = 800;
    play.frame_count = 14;
    play.mode = 4;
    play.angle = (sint16)scale >> 2;
    play.initial = (sint16)scale >> 2;
    play.final = scale;
    play.pause = delay;
    play.pause_mode = 1;
    play.position.z += offset.z;
    return create_scene_effect(scene_object_root, time, flags, &play);
}

uint32 emit_scaled_effect_593(uint32 node, uint32 scale, uint32 time)
{
    FUNCTION_MARKER(0x800A1864, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    play.textures = effect_frames_593;
    play.duration = 1000;
    play.frame_count = 14;
    play.angle = scale;
    play.initial = scale;
    play.final = scale;
    play.mode = 1;
    return create_scene_effect(scene_object_root, time, 6, &play);
}

uint32 emit_scaled_effect_579(uint32 node, uint32 scale, uint32 time)
{
    FUNCTION_MARKER(0x800A18E4, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    play.textures = effect_frames_579;
    play.duration = 1000;
    play.frame_count = 14;
    play.angle = scale;
    play.initial = scale;
    play.final = scale;
    play.mode = 1;
    return create_scene_effect(scene_object_root, time, 6, &play);
}

static void set_effect_sequence(EFFECT_REQUEST *play, EFFECT_FRAMES texture, uint32 duration, uint32 first, uint32 second, uint32 third, uint32 type, uint32 mode)
{
    play->textures = texture;
    play->duration = duration;
    play->initial = first;
    play->final = second;
    play->angle = third;
    play->frame_count = type;
    play->mode = mode;
}

static void emit_quarter_turn_effects(uint32 flags, uint32 time, EFFECT_REQUEST *play)
{
    for (uint32 i = 0; i < 4; ++i)
    {
        play->basis = heading_basis((uint16)(i << 14));
        create_scene_effect(scene_object_root, time, flags, play);
    }
}

uint32 emit_layered_radial_effect_483(uint32 node, uint32 scale, uint32 flags, uint32 time)
{
    FUNCTION_MARKER(0x800B90B8, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    sint32 quarter = (sint16)scale >> 2;
    set_effect_sequence(&play, effect_frames_489, 200, 10, quarter, quarter, 1, 4);
    create_scene_effect(scene_object_root, time, flags, &play);
    set_effect_sequence(&play, effect_frames_490, 500, 10, quarter, quarter, 1, 4);
    create_scene_effect(scene_object_root, time, flags, &play);
    init_effect_record(node, time, &play);
    set_effect_sequence(&play, effect_frames_483, 600, 1, (sint16)scale / 4, 1, 5, 4);
    emit_quarter_turn_effects(flags, time, &play);
    play.textures = effect_frames_1183;
    play.position.y = 100;
    return 100;
}

uint32 emit_radial_effect_1183(uint32 node, uint32 scale, uint32 flags, uint32 time)
{
    FUNCTION_MARKER(0x800B9348, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    play.position.y = 100;
    set_effect_sequence(&play, effect_frames_1183, 1000, 1, (sint16)scale / 5, 1, 5, 4);
    emit_quarter_turn_effects(flags, time, &play);
    return 0;
}

uint32 emit_combined_effect_490_525(uint32 node, uint32 scale, uint32 flags, uint32 time)
{
    FUNCTION_MARKER(0x800B9434, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    sint32 quarter = (sint16)scale >> 2;
    set_effect_sequence(&play, effect_frames_490, 1000, 10, quarter, quarter, 1, 4);
    create_scene_effect(scene_object_root, time, flags, &play);
    init_effect_record(node, time, &play);
    set_effect_sequence(&play, effect_frames_525, 1200, 1, (sint16)scale / 6, 1, 6, 4);
    emit_quarter_turn_effects(flags, time, &play);
    return 0;
}

uint32 emit_combined_effect_507_525(uint32 node, uint32 scale, uint32 flags, uint32 time)
{
    FUNCTION_MARKER(0x800B982C, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    play.position.y = 400;
    set_effect_sequence(&play, effect_frames_507, 1000, scale, scale, scale, 18, 1);
    create_scene_effect(scene_object_root, time, flags, &play);
    init_effect_record(node, time, &play);
    play.position.y = 60;
    set_effect_sequence(&play, effect_frames_525, 1400, 1, (sint16)scale / 5, 1, 6, 4);
    emit_quarter_turn_effects(flags, time, &play);
    return 0;
}

uint32 emit_rising_particle(uint32 object, SCENE_POSITION *position, uint32 time, EFFECT_REQUEST *play)
{
    FUNCTION_MARKER(0x800A9058, "GAME.BIN");
    play->duration = 750 * ((scene_random15() & 7) + 8);
    uint32 random = scene_random15() & 511;
    play->position.x = position->x + random - 256;
    play->position.y = position->y + 1100;
    random = scene_random15() & 511;
    play->position.z = position->z + random - 256;
    play->velocity.x = (scene_random15() & 127) - 64;
    play->velocity.y = (scene_random15() & 255) + 128;
    play->velocity.z = (scene_random15() & 127) - 64;
    play->initial = 280;
    play->final = 560;
    play->angle = 280;
    return create_scene_effect(scene_object_root, time, 6, play);
}

static sint32 particle_cell_divide(sint32 value, sint32 divisor)
{
    if (!divisor)
        return (sint32)native_missing_value(0x800BBA70, "BREAK 7 signed division by zero");
    if (divisor == -1 && value == INT32_MIN)
        return (sint32)native_missing_value(0x800BBA70, "BREAK 6 signed division overflow");
    return value / divisor;
}

uint32 emit_surface_change(uint32 x, uint32 z, uint32 first, uint32 second, uint32 time)
{
    FUNCTION_MARKER(0x800BBA70, "GAME.BIN");
    if (first >= map_metadata.surface_count || second >= map_metadata.surface_count)
        native_missing(0x800BBA70, map_metadata.surface_count, first > second ? first : second);
    acquire_resource_by_id(WORLD_MAP_ID);
    sint32 scale = map_metadata.cell_size;
    uint32 origin_x = world_grid.origin_x;
    sint32 cell_x = particle_cell_divide((sint32)(x + origin_x), scale);
    uint32 origin_z = world_grid.origin_z;
    sint32 cell_z = particle_cell_divide((sint32)(origin_z - z), scale);
    x = cell_x * (uint32)scale - origin_x;
    z = origin_z - cell_z * map_metadata.cell_size;
    GRID_CURSOR locals;
    uint32 before[9], after[9];
    locate_world_cell(x, z, &locals);
    const uint8 *order = height_order[locals.cell->elevation & 3];
    for (uint32 index = 0; index < 9; ++index)
    {
        sint32 entry = order[index];
        const MAP_CELL *surface = locals.cell;
        uint32 base = (sint32)((uint32)(surface->elevation & 0xFFFC) << 16) >> 14;
        uint32 height = (uint32)map_terrain.surfaces[first].height[entry] << 6;
        before[entry] = base + height;
        surface = locals.cell;
        base = (sint32)((uint32)(surface->elevation & 0xFFFC) << 16) >> 14;
        height = (uint32)map_terrain.surfaces[second].height[entry] << 6;
        after[entry] = base + height;
    }
    uint32 changed = 0;
    for (uint32 index = 0; index < 9; ++index)
    {
        if (before[index] != after[index])
        {
            sint32 entry = order[index];
            sint32 column = (sint8)(entry - 3 * (entry / 3));
            SCENE_POSITION point = {0};
            point.x = x + column * 2500 + 1250;
            point.z = z - ((sint8)(entry / 3)) * 2500 - 1250;
            changed = 1;
            emit_terrain_particle(point, time);
            native_pump();
        }
    }
    if (changed)
        sound_play_resource(417, 128, 15, 15, 256, 0, 0);
    memory_release_reference(resource_slot(WORLD_MAP_ID));
    return 1;
}

uint32 emit_scaled_effect_491(uint32 node, uint32 scale, uint32 flags, uint32 time)
{
    FUNCTION_MARKER(0x800B979C, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    play.textures = effect_frames_491;
    play.duration = 1000;
    play.frame_count = 16;
    uint32 owner = scene_object_root;
    play.angle = scale;
    play.initial = scale;
    play.final = scale;
    play.mode = 1;
    return create_scene_effect(owner, time, flags, &play);
}

uint32 emit_rotated_effect_450(uint32 node, uint32 scale, uint32 flags, uint32 time)
{
    FUNCTION_MARKER(0x800B9584, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    uint32 quarter = ((sint16)scale) >> 2;
    play.textures = effect_frames_450_short;
    play.duration = 900;
    play.frame_count = 14;
    uint32 owner = scene_object_root;
    play.angle = quarter;
    play.initial = quarter;
    play.final = scale;
    play.mode = 4;
    return create_scene_effect(owner, time, flags, &play);
}

uint32 emit_height_effect_489(uint32 node, uint32 scale, uint32 time)
{
    FUNCTION_MARKER(0x800B9260, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    uint32 quarter = ((sint16)scale) >> 2;
    play.textures = effect_frames_489;
    uint32 owner = scene_object_root;
    play.duration = 200;
    play.final = quarter;
    play.angle = quarter;
    play.initial = 10;
    play.frame_count = 1;
    play.mode = 4;
    create_scene_effect(owner, time, 6, &play);
    uint32 sixteenth = ((sint16)scale) >> 4;
    owner = scene_object_root;
    play.textures = effect_frames_490;
    play.duration = 500;
    play.final = sixteenth;
    play.angle = sixteenth;
    play.initial = 10;
    play.frame_count = 1;
    play.mode = 4;
    return create_scene_effect(owner, time, 6, &play);
}

static uint32 spawn_moving_trail(uint32 node, uint32 count, uint32 step, uint32 time)
{
    FUNCTION_MARKER(0x800B820C, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    if (scene_lists.attack_particles != 1)
        return 1;
    SCENE_POSITION *position = world_position_ref(scene_node(node), time);
    play.textures = effect_frames_1161;
    play.duration = 500;
    play.frame_count = 12;
    play.mode = 4;
    play.pause_mode = 1;
    play.initial = 204;
    play.angle = 204;
    play.attachment = 0;
    play.flags = 0;
    play.repeats = 1;
    play.final = 280;
    uint32 random = continuous_random15();
    native_pump();
    play.position.x = position->x - 256 + (random & 0x1FF);
    random = continuous_random15();
    native_pump();
    play.position.y = position->y - 256 + (random & 0x1FF);
    random = continuous_random15();
    native_pump();
    uint32 z = position->z;
    play.pause = 1;
    play.position.z = z - 256 + (random & 0x1FF);
    uint32 result = 0;
    uint32 delta[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        result = (sint32)(scene_node(node)->velocity.axis[axis] * step) >> 8;
        delta[axis] = result;
    }
    for (uint32 index = 0; index != count; ++index)
    {
        random = continuous_random15();
        native_pump();
        play.velocity.x = (random & 0x1FF) - 256;
        random = continuous_random15();
        native_pump();
        play.velocity.y = random & 0x1FF;
        random = continuous_random15();
        native_pump();
        play.velocity.z = (random & 0x1FF) - 256;
        create_scene_effect(scene_object_root, time, 6, &play);
        uint32 y = play.position.y;
        uint32 dy = delta[1];
        play.position.x += delta[0];
        z = play.position.z;
        uint32 dz = delta[2];
        play.position.y = y + dy;
        result = z + dz;
        play.position.z = result;
        play.pause += step;
    }
    return result;
}

uint32 tick_moving_trail(uint32 object, uint32 unused, uint32 time)
{
    FUNCTION_MARKER(0x80094884, "GAME.BIN");
    set_object_time(scene_entry(object)->node, time);
    uint32 delta = time - scene_entry(object)->last_update;
    if (delta)
    {
        uint32 state = scene_entry(object)->parts.state;
        if (state == 6 || state == 37)
            return destroy_actor_and_slot(object);
        if (scene_entry(object)->parts.type != 181)
        {
            uint32 node = scene_entry(object)->node;
            scene_node(node)->velocity.y = scene_node(node)->velocity.y - delta * 2;
            update_velocity_flags(scene_entry(object)->node);
            spawn_moving_trail(scene_entry(object)->node, 1, 150, time);
            native_pump();
            scene_entry(object)->event.due = time + 100;
            enqueue_event(&scene_entry(object)->event);
            native_pump();
        }
        scene_entry(object)->last_update = time;
    }
    return position_ground_attachment(object, time);
}

uint32 spawn_fire_particle(uint32 node, uint32 size, uint32 height, uint32 time)
{
    FUNCTION_MARKER(0x800B8818, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    SCENE_POSITION *position = world_position_ref(scene_node(node), time);
    play.textures = effect_frames_1161;
    play.frame_count = 12;
    play.mode = 4;
    play.attachment = 0;
    play.pause = 0;
    play.flags = 0;
    play.repeats = 1;
    uint32 random = continuous_random15();
    native_pump();
    play.duration = 1500 * (random & 7) / 4;
    random = continuous_random15();
    native_pump();
    play.position.x = position->x + (random & 0x1FF) - 256;
    play.position.y = position->y + height;
    random = continuous_random15();
    native_pump();
    play.position.z = position->z + (random & 0x1FF) - 256;
    random = continuous_random15();
    native_pump();
    play.velocity.x = (random & 0xFF) - 128;
    random = continuous_random15();
    native_pump();
    play.velocity.y = (random & 0xFF) + 128;
    random = continuous_random15();
    native_pump();
    play.velocity.z = (random & 0xFF) - 128;
    random = continuous_random15();
    native_pump();
    uint32 varied = size + ((sint16)((uint32)((sint32)(((sint32)size >> 1) * ((random & 7) + 1)) >> 3) - (uint32)((sint32)size >> 2)));
    if ((sint32)varied < 32)
        varied = 32;
    play.final = varied;
    play.angle = (varied & 0xFFFF) * 2;
    play.initial = (varied & 0xFFFF) * 2;
    create_scene_effect(scene_object_root, time, 6, &play);
    return 1;
}

uint32 spawn_blast_column(uint32 node, uint32 time, uint32 count, uint32 step, uint32 spread, uint32 size)
{
    FUNCTION_MARKER(0x800A2558, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    spread &= 0xFFFF;
    if (spread < 2)
        spread = 2;
    init_effect_record(node, time, &play);
    SCENE_POSITION *position = world_position_ref(scene_node(node), time);
    play.textures = effect_frames_450_short;
    play.duration = 1300;
    play.final = size * 2;
    play.frame_count = 14;
    play.mode = 4;
    play.initial = size;
    play.angle = size;
    play.pause = 0;
    play.pause_mode = 1;
    uint32 result = 0;
    for (uint32 index = 0; index != count; ++index)
    {
        uint32 point[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            sint32 random = scene_random15();
            native_pump();
            uint32 remainder = random % (sint32)(spread - 1);
            point[axis] = position->axis[axis] + remainder - (spread >> 1);
        }
        play.position = (SCENE_POSITION){point[0], point[1], point[2]};
        create_scene_effect(scene_object_root, time, 6, &play);
        play.pause += step;
        uint32 velocity = scene_node(node)->velocity.y;
        result = position->y + ((sint32)(velocity * step) >> 8);
        position->y = result;
    }
    return result;
}

uint32 spawn_falling_particles(uint32 node, uint32 count, uint32 step, uint32 time)
{
    FUNCTION_MARKER(0x800B83FC, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    EFFECT_REQUEST follow = {.basis = identity_q14};
    if (scene_lists.attack_particles != 1)
        return 1;
    SCENE_POSITION *position = world_position_ref(scene_node(node), time);
    play.frame_count = 60;
    play.textures = effect_frames_554;
    play.mode = 4;
    play.angle = 40;
    play.initial = 40;
    play.final = 160;
    play.attachment = 0;
    play.flags = 0;
    play.repeats = 1;
    play.pause = 1;
    play.pause_mode = 1;
    play.velocity.y = 250;
    uint32 random = continuous_random15();
    uint32 x = position->x - 128 + (random & 255);
    uint32 y = position->y;
    random = continuous_random15();
    uint32 z = position->z - 128 + (random & 255);
    follow.frame_count = 3;
    follow.duration = 300;
    follow.textures = effect_frames_560;
    follow.attachment = 0;
    follow.mode = 1;
    follow.flags = 0;
    follow.repeats = 1;
    follow.pause_mode = 1;
    follow.final = 190;
    follow.angle = 190;
    follow.initial = 190;
    follow.velocity = (SCENE_VELOCITY){0};
    uint32 result = 190;
    if (count == 1)
    {
        play.velocity.x = (continuous_random15() & 127) - 64;
        play.velocity.z = (continuous_random15() & 127) - 64;
        play.position.x = x;
        play.position.y = y;
        play.position.z = z;
        play.duration = (sint32)(0 - (y << 8)) / 250;
        create_scene_effect(scene_object_root, time, 1, &play);
        uint32 duration = play.duration;
        uint32 x_product = play.velocity.x * duration;
        uint32 z_product = play.velocity.z * duration;
        follow.position.y = count;
        follow.pause = duration + play.pause;
        follow.position.x = x + ((sint32)x_product >> 8);
        follow.position.z = z + ((sint32)z_product >> 8);
        result = create_scene_effect(scene_object_root, time, 4, &follow);
    }
    else if (count)
    {
        uint32 y_step = (sint32)(0 - step * 1000) >> 8;
        uint32 index = 0;
        do
        {
            play.velocity.x = (continuous_random15() & 127) - 64;
            play.velocity.z = (continuous_random15() & 127) - 64;
            uint32 age = play.pause;
            uint32 x_product = age * scene_node(node)->velocity.x;
            play.position.y = y - ((sint32)(age * 250) >> 8);
            play.position.x = x - ((sint32)x_product >> 8);
            uint32 duration = (sint32)(0 - (y << 8)) / 250;
            play.duration = duration;
            uint32 z_product = age * scene_node(node)->velocity.z;
            play.position.z = z - ((sint32)z_product >> 8);
            if ((sint32)duration > 0)
            {
                create_scene_effect(scene_object_root, time, 1, &play);
                duration = play.duration;
                x_product = play.velocity.x * duration;
                z_product = play.velocity.z * duration;
                follow.position.y = 1;
                follow.pause = duration + play.pause;
                follow.position.x = play.position.x + ((sint32)x_product >> 8);
                follow.position.z = play.position.z + ((sint32)z_product >> 8);
                create_scene_effect(scene_object_root, time, 4, &follow);
            }
            play.pause += step;
            x_product = step * scene_node(node)->velocity.x;
            y += y_step;
            x += (uint32)((sint32)x_product >> 8);
            z_product = step * scene_node(node)->velocity.z;
            ++index;
            z += (uint32)((sint32)z_product >> 8);
            result = z;
        } while (index != count);
    }
    return result;
}

uint32 spawn_impact_burst(uint32 node, uint32 time)
{
    FUNCTION_MARKER(0x800B7EEC, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    play.textures = effect_frames_418;
    play.duration = 500;
    play.initial = 360;
    play.final = 360;
    play.frame_count = 8;
    play.mode = 1;
    return create_scene_effect(scene_object_root, time, 6, &play);
}

uint32 spawn_water_ring(uint32 node, uint32 size, uint32 time)
{
    FUNCTION_MARKER(0x800B7FDC, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    hd_water_impact((sint32)play.position.x, (sint32)play.position.z);
    play.textures = effect_frames_1363;
    play.duration = 1000;
    play.frame_count = 16;
    uint32 owner = scene_object_root;
    play.position.y = 0;
    play.final = (uint16)size;
    play.initial = (uint16)size;
    play.mode = 1;
    return create_scene_effect(owner, time, 4, &play);
}

uint32 emit_directional_effect_607(uint32 node, uint32 size, uint32 angle, uint32 heading, uint32 distance, uint32 time)
{
    FUNCTION_MARKER(0x800B8A58, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    uint32 lookup = ((heading & 65535) + 8) >> 4;
    play.position.x -= (uint32)((sint32)(distance * angle_sine_q14[lookup]) / 16384);
    play.position.z -= (uint32)((sint32)(distance * angle_sine_q14[ANGLE_QUARTER_SAMPLES + lookup]) / 16384);
    play.basis = heading_basis((uint16)angle);
    play.textures = effect_frames_607;
    play.duration = 500;
    play.frame_count = 6;
    play.initial = size;
    play.final = size;
    play.angle = size;
    return create_scene_effect(scene_object_root, time, 4, &play);
}

uint32 emit_oriented_effect_1173(uint32 node, uint32 unused, uint32 time)
{
    FUNCTION_MARKER(0x800B8060, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    play.basis = node_world_basis(scene_node(node));
    play.textures = effect_frames_1173;
    play.duration = 250;
    play.initial = 256;
    play.final = 256;
    play.frame_count = 9;
    play.mode = 1;
    return create_scene_effect(scene_object_root, time, 6, &play);
}

uint32 spawn_shot_particles(uint32 node, uint32 time)
{
    FUNCTION_MARKER(0x800B8138, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    if (scene_lists.attack_particles != 1)
        return 1;
    init_effect_record(node, time, &play);
    play.textures = effect_frames_1161;
    play.duration = 750;
    play.frame_count = 12;
    for (uint32 particle = 0; particle < 2; ++particle)
    {
        play.velocity.x = (continuous_random15() & 127) - 64;
        play.velocity.y = continuous_random15() & 255;
        play.velocity.z = (continuous_random15() & 127) - 64;
        play.initial = 128;
        play.final = 280;
        play.angle = 128;
        create_scene_effect(scene_object_root, time, 6, &play);
    }
    return 2;
}

uint32 emit_scaled_effect_596(uint32 node, uint32 size, uint32 time)
{
    FUNCTION_MARKER(0x800B89D8, "GAME.BIN");
    EFFECT_REQUEST play = {.basis = identity_q14};
    init_effect_record(node, time, &play);
    play.textures = effect_frames_596;
    play.duration = 600;
    play.frame_count = 11;
    play.final = size;
    play.angle = size;
    play.initial = size;
    play.mode = 1;
    return create_scene_effect(scene_object_root, time, 4, &play);
}
