#include "game_camera.h"
#include "hd.h"
#include "actor_slots.h"
#include "game_clock.h"
#include "session.h"
#include "fixed_angles.h"
#include "psx.h"
#include "actors.h"
#include "heap_blocks.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "native_runtime.h"
#include "controls.h"
#include "scene_setup.h"
#include "actor_lifecycle.h"

static const GAME_CAMERA initial_camera = {
    .presets = {{8192, 25000, 19000, 8}, {14336, 23000, 23900, 8}, {8192, 21000, 18560, 0}, {14336, 23000, 23900, 8}},
    .distance = 131072,
    .pitch = 8192
};

GAME_CAMERA game_camera;

void reset_camera_presets(void)
{
    game_camera = initial_camera;
}

static sint32 camera_add(sint32 first, sint32 second)
{
    return (sint32)((uint32)first + (uint32)second);
}

static sint32 camera_sub(sint32 first, sint32 second)
{
    return (sint32)((uint32)first - (uint32)second);
}

static sint32 camera_product(sint32 first, sint32 second)
{
    return (sint32)((uint32)first * (uint32)second);
}

static sint32 camera_smooth(sint32 difference, sint32 limit)
{
    sint32 sixth = difference / 6;
    if (sixth >= 3 || sixth <= -3)
        difference = sixth;
    if (difference > limit)
        difference = limit;
    if (difference < -limit)
        difference = -limit;
    return difference;
}

void set_camera_target(uint32 object, uint32 camera)
{
    FUNCTION_MARKER(0x8009450C, "GAME.BIN");
    game_camera.target_object = object;
    game_camera.heading_object = camera;
}

void set_camera_distance_pitch(uint32 distance, uint32 unused, uint32 pitch)
{
    FUNCTION_MARKER(0x8009470C, "GAME.BIN");
    game_camera.distance = distance;
    game_camera.pitch = (uint16)pitch;
}

uint32 apply_camera_preset(uint32 index)
{
    FUNCTION_MARKER(0x80093D00, "GAME.BIN");
    XASSERT(index < 4);
    if (index >= 4)
        abort();
    const CAMERA_PRESET *preset = &game_camera.presets[index];
    set_camera_distance_pitch(preset->distance, preset->secondary_distance, (uint32)(sint32)(sint16)preset->pitch);
    game_camera.flags = preset->flags;
    return game_camera.flags;
}

uint32 configure_camera_preset(uint32 index, uint32 distance, uint32 angle, uint32 enabled)
{
    FUNCTION_MARKER(0x80094724, "GAME.BIN");
    XASSERT(index < 4);
    if (index >= 4)
        abort();
    CAMERA_PRESET *preset = &game_camera.presets[index];
    preset->distance = distance * 2000 + 7000;
    preset->pitch = (uint16)((angle << 9) + 4096);
    preset->flags = enabled ? 0 : 8;
    game_camera.index = index;
    return apply_camera_preset(index);
}

uint32 update_game_camera(uint32 time)
{
    FUNCTION_MARKER(0x80093E08, "GAME.BIN");
    return update_camera_for_players(time, game_session.player_count);
}

uint32 update_camera_for_players(uint32 time, uint32 player_count)
{
    FUNCTION_MARKER(0x80093E10, "GAME.BIN");
    sint32 extra_z = 0;
    game_camera.time = time;
    if (player_count < 2 && game_camera.target_object == 0)
        return 0;
    SCENE_POSITION position = {0};
    if (player_count < 2)
    {
        position = node_world_position(scene_entry(game_camera.target_object)->node, time);
        game_camera.target_x = position.x;
        game_camera.target_z = position.z;
        game_camera.target_y = 0;
    }
    else
    {
        uint32 index;
        for (index = 0; index < 5; ++index)
        {
            uint32 object = player_roster.objects[index];
            if (object != 0 && scene_entry(object)->parts.state != 22 && scene_entry(object)->parts.state != 20)
            {
                position = node_world_position(scene_entry(object)->node, time);
                break;
            }
        }
        if (index == 5)
        {
            return 1;
        }
        sint32 min_x = position.x;
        sint32 max_x = min_x;
        sint32 min_z = position.z;
        sint32 max_z = min_z;
        for (++index; index < 5; ++index)
        {
            uint32 object = player_roster.objects[index];
            if (object == 0 || scene_entry(object)->parts.state == 22 || scene_entry(object)->parts.state == 20)
                continue;
            position = node_world_position(scene_entry(object)->node, time);
            sint32 x = position.x;
            sint32 z = position.z;
            if (x > max_x)
                max_x = x;
            /* internal block shares the camera state */
            FUNCTION_MARKER(0x80093EF4, "GAME.BIN");
            if (x < min_x)
                min_x = x;
            if (z > max_z)
                max_z = z;
            if (z < min_z)
                min_z = z;
        }
        sint32 middle_x = camera_add(max_x, min_x) / 2;
        sint32 middle_z = camera_add(max_z, min_z) / 2;
        if (game_camera.snap != 0)
        {
            game_camera.target_x = middle_x;
            game_camera.target_y = 0;
            game_camera.target_z = middle_z;
        }
        else
        {
            sint32 x = game_camera.target_x;
            sint32 z = game_camera.target_z;
            game_camera.target_x = camera_sub(x, camera_smooth(camera_sub(x, middle_x), 3200));
            game_camera.target_y = 0;
            game_camera.target_z = camera_sub(z, camera_smooth(camera_sub(z, middle_z), 3200));
        }
        sint32 width = camera_sub(max_x, min_x);
        sint32 depth = camera_sub(max_z, min_z);
        sint32 distance = camera_sub((sint32)game_camera.presets[3].distance, 25000);
        if (width >= 10000 || depth >= 8000)
        {
            sint32 horizontal = camera_product(camera_sub(width, 10000), 12) / 16;
            sint32 vertical = camera_product(camera_sub(depth, 8000), 20) / 16;
            if (horizontal < vertical)
                horizontal = vertical;
            distance = camera_sub(distance, horizontal);
            if (horizontal > 0)
                extra_z = -(horizontal >> 3);
        }
        if (game_camera.snap == 0)
            distance = camera_smooth(distance, 1200);
        game_camera.presets[3].distance = camera_sub((sint32)game_camera.presets[3].distance, distance);
        game_camera.index = 3;
        apply_camera_preset(3);
    }
    uint32 angle_offset = 2 * ((game_camera.pitch + 8u) >> 4);
    sint32 distance = game_camera.distance;
    sint32 offset_x;
    sint32 offset_y;
    sint32 offset_z;
    uint16 heading = 0;
    MATRIX orientation = identity_q14;
    if ((game_camera.flags & 8) != 0)
    {
        offset_x = 0;
        offset_y = camera_product(distance, angle_sine_q14[angle_offset / 2]) / 16384;
        game_camera.height = offset_y;
        sint32 cosine = camera_product(distance, angle_sine_q14[ANGLE_QUARTER_SAMPLES + angle_offset / 2]) / 16384;
        offset_z = 0u - cosine;
    }
    else
    {
        const ACTOR_HEADING *transform = actor_heading(game_camera.heading_object);
        heading = transform->angle;
        rotate_basis(&orientation, ROTATE_Y, transform->angle);
        offset_y = camera_product(distance, angle_sine_q14[angle_offset / 2]) / 16384;
        uint32 yaw_offset = 2 * ((transform->angle + 8u) >> 4);
        offset_x = (sint32)(0u - camera_product(offset_y, angle_sine_q14[yaw_offset / 2])) / 24576;
        sint32 cosine = camera_product(offset_y, angle_sine_q14[ANGLE_QUARTER_SAMPLES + yaw_offset / 2]);
        game_camera.height = offset_y;
        offset_z = (sint32)(0u - cosine) / 24576;
    }
    rotate_basis(&orientation, ROTATE_Y, game_camera.roll);
    rotate_basis(&orientation, ROTATE_X, game_camera.pitch);
    game_camera.orientation = orientation;
    game_camera.position.x = game_camera.target_x + offset_x;
    game_camera.position.y = game_camera.target_y + offset_y;
    game_camera.position.z = game_camera.target_z + offset_z + extra_z;
    uint32 result = game_camera.flags & 16;
    if (result != 0)
    {
        orientation = basis_from_direction(game_camera.direction);
        native_pump();
        result = rotate_basis(&orientation, ROTATE_X, 15616);
        game_camera.orientation = orientation;
    }
    float x = (float)(sint32)game_camera.target_x;
    float z = (float)(sint32)game_camera.target_z;
    if (player_count < 2)
    {
        const SCENE_NODE *target = scene_node(scene_entry(game_camera.target_object)->node);
        x = (float)(sint32)target->world_precise.x / 256.0f;
        z = (float)(sint32)target->world_precise.z / 256.0f;
    }
    hd_camera(x, z + extra_z, heading);
    return result;
}

uint32 snap_game_camera(void)
{
    FUNCTION_MARKER(0x80093C44, "GAME.BIN");
    game_camera.snap = 1;
    update_game_camera(event_time_ms);
    game_camera.snap = 0;
    return init_scene_geometry();
}

uint32 cycle_camera_preset(void)
{
    FUNCTION_MARKER(0x80093D84, "GAME.BIN");
    return cycle_camera_for_mode(game_session.demo);
}

uint32 cycle_camera_for_mode(uint32 demo)
{
    FUNCTION_MARKER(0x80093D8C, "GAME.BIN");
    if (demo)
        return demo;
    if (!consume_button_edge(0))
        return 1;
    if (game_session.player_count != 1)
        return 0x55550000;
    sint32 index = ((sint32)(game_camera.index + 1)) % 3;
    game_camera.index = index;
    return apply_camera_preset(index);
}

uint32 update_scene_camera(uint32 time)
{
    FUNCTION_MARKER(0x800944C4, "GAME.BIN");
    update_game_camera(time);
    return set_scene_view(game_camera.position, &game_camera.orientation, time);
}
