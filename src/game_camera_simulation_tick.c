#include "game_clock.h"
#include "session.h"
#include "fixed_angles.h"
#include "psx.h"
#include "draft_signatures.h"
#include "native_runtime.h"
#include "game_camera.h"

static const GAME_CAMERA initial_camera = {
    .presets = {
        {8192, 25000, 19000, 8},
        {14336, 23000, 23900, 8},
        {8192, 21000, 18560, 0},
        {14336, 23000, 23900, 8}
    },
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
    FUNCTION_MARKER(0x8009450Cu, "GAME.BIN");
    w_u32(0x800D5C8Cu, object);
    w_u32(0x800D5C84u, camera);
}

void set_camera_distance_pitch(uint32 distance, uint32 unused, uint32 pitch)
{
    FUNCTION_MARKER(0x8009470Cu, "GAME.BIN");
    (void)unused;
    game_camera.distance = distance;
    game_camera.pitch = (uint16)pitch;
}

uint32 apply_camera_preset(uint32 index)
{
    FUNCTION_MARKER(0x80093D00u, "GAME.BIN");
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
    if (player_count < 2u && r_u32(0x800D5C8Cu) == 0u)
        return 0u;
    uint32 temporary = ob_draft_scratch_acquire(48u);
    uint32 first_matrix = temporary;
    uint32 second_matrix = temporary + 24u;
    SCENE_POSITION position = {0};
    if (player_count < 2u)
    {
        position = node_world_position(r_u32(r_u32(0x800D5C8Cu) + 44u), time);
        game_camera.target_x = position.x;
        game_camera.target_z = position.z;
        game_camera.target_y = 0u;
    }
    else
    {
        uint32 index;
        for (index = 0u; index < 5u; ++index)
        {
            uint32 object = r_u32(0x8006C138u + index * 4u);
            if (object != 0u && r_u32(object + 288u) != 22u && r_u32(object + 288u) != 20u)
            {
                position = node_world_position(r_u32(object + 44u), time);
                break;
            }
        }
        if (index == 5u)
        {
            ob_draft_scratch_release(temporary);
            return 1u;
        }
        sint32 min_x = (sint32)position.x;
        sint32 max_x = min_x;
        sint32 min_z = (sint32)position.z;
        sint32 max_z = min_z;
        for (++index; index < 5u; ++index)
        {
            uint32 object = r_u32(0x8006C138u + index * 4u);
            if (object == 0u || r_u32(object + 288u) == 22u || r_u32(object + 288u) == 20u)
                continue;
            position = node_world_position(r_u32(object + 44u), time);
            sint32 x = (sint32)position.x;
            sint32 z = (sint32)position.z;
            if (x > max_x) max_x = x;
            /* internal block shares the camera state */
            FUNCTION_MARKER(0x80093EF4, "GAME.BIN");
            if (x < min_x) min_x = x;
            if (z > max_z) max_z = z;
            if (z < min_z) min_z = z;
        }
        sint32 middle_x = camera_add(max_x, min_x) / 2;
        sint32 middle_z = camera_add(max_z, min_z) / 2;
        if (game_camera.snap != 0u)
        {
            game_camera.target_x = (uint32)middle_x;
            game_camera.target_y = 0u;
            game_camera.target_z = (uint32)middle_z;
        }
        else
        {
            sint32 x = (sint32)game_camera.target_x;
            sint32 z = (sint32)game_camera.target_z;
            game_camera.target_x = (uint32)camera_sub(x, camera_smooth(camera_sub(x, middle_x), 3200));
            game_camera.target_y = 0u;
            game_camera.target_z = (uint32)camera_sub(z, camera_smooth(camera_sub(z, middle_z), 3200));
        }
        sint32 width = camera_sub(max_x, min_x);
        sint32 depth = camera_sub(max_z, min_z);
        sint32 distance = camera_sub((sint32)game_camera.presets[3].distance, 25000);
        if (width >= 10000 || depth >= 8000)
        {
            sint32 horizontal = camera_product(camera_sub(width, 10000), 12) / 16;
            sint32 vertical = camera_product(camera_sub(depth, 8000), 20) / 16;
            if (horizontal < vertical) horizontal = vertical;
            distance = camera_sub(distance, horizontal);
            if (horizontal > 0) extra_z = -(horizontal >> 3);
        }
        if (game_camera.snap == 0u)
            distance = camera_smooth(distance, 1200);
        game_camera.presets[3].distance = (uint32)camera_sub((sint32)game_camera.presets[3].distance, distance);
        game_camera.index = 3u;
        apply_camera_preset(3u);
    }
    uint32 angle_offset = 2u * ((game_camera.pitch + 8u) >> 4);
    sint32 distance = (sint32)game_camera.distance;
    sint32 offset_x;
    sint32 offset_y;
    sint32 offset_z;
    if ((game_camera.flags & 8u) != 0u)
    {
        sub_80029E54(first_matrix);
        offset_x = 0;
        offset_y = camera_product(distance, angle_sine_q14[angle_offset / 2]) / 16384;
        game_camera.height = (uint32)offset_y;
        sint32 cosine = camera_product(distance, angle_sine_q14[ANGLE_QUARTER_SAMPLES + angle_offset / 2]) / 16384;
        offset_z = (sint32)(0u - (uint32)cosine);
    }
    else
    {
        uint32 transform = r_u32(r_u32(0x800D5C84u) + 124u);
        sub_80029F58((uint32)r_s16(transform + 4u), first_matrix);
        offset_y = camera_product(distance, angle_sine_q14[angle_offset / 2]) / 16384;
        uint32 yaw_offset = 2u * ((r_u16(transform + 4u) + 8u) >> 4);
        sint32 sine = camera_product(offset_y, angle_sine_q14[yaw_offset / 2]);
        offset_x = (sint32)(0u - (uint32)sine) / 24576;
        sint32 cosine = camera_product(offset_y, angle_sine_q14[ANGLE_QUARTER_SAMPLES + yaw_offset / 2]);
        game_camera.height = (uint32)offset_y;
        offset_z = (sint32)(0u - (uint32)cosine) / 24576;
    }
    sub_8002ADFC(first_matrix, (uint32)game_camera.roll, second_matrix);
    sub_8002A870(second_matrix, (uint32)(sint16)game_camera.pitch, 0x800D64A0u);
    game_camera.position.x = game_camera.target_x + (uint32)offset_x;
    game_camera.position.y = game_camera.target_y + (uint32)offset_y;
    game_camera.position.z = game_camera.target_z + (uint32)offset_z + (uint32)extra_z;
    uint32 result = game_camera.flags & 16u;
    if (result != 0u)
    {
        ob_draft_unresolved_call(0x8002A110u, 2u, 0x800D6760u, first_matrix);
        result = sub_8002A870(first_matrix, 15616u, 0x800D64A0u);
    }
    ob_draft_scratch_release(temporary);
    return result;
}

uint32 snap_game_camera(void)
{
    FUNCTION_MARKER(0x80093C44u, "GAME.BIN");
    game_camera.snap = 1u;
    update_game_camera(event_time_ms);
    game_camera.snap = 0u;
    return sub_80044D50();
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
    if (!ob_consume_button_edge(0))
        return 1;
    if (game_session.player_count != 1)
        return 0x55550000;
    sint32 next = (sint32)(game_camera.index + 1);
    sint32 index = next % 3;
    game_camera.index = index;
    return apply_camera_preset(index);
}
