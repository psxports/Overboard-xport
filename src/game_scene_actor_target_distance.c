#include "scene_matrices.h"
#include "fixed_angles.h"
#include "navigation.h"
#include "psx.h"
#include "draft_signatures.h"
#include "game_signatures.h"

#include "game_random.h"

ACTOR_TARGET player_target;
ACTOR_TARGET slot_target;
ACTOR_TARGET steering_target;

uint32 actor_measure_target(uint32 object, ACTOR_TARGET *target, uint32 time)
{
    FUNCTION_MARKER(0x80097578u, "GAME.BIN");
    if (target->fixed == 0)
    {
        uint32 player = r_u32(0x8006C138u);
        ob_set_object_time(r_u32(player + 44u), time);
        player = r_u32(0x8006C138u);
        uint32 motion = r_u32(player + 44u);
        update_node_position(motion, time);
        target->x = r_u32(motion + 108u);
        target->y = r_u32(motion + 112u);
        target->z = r_u32(motion + 116u);
    }
    uint32 attributes = r_u32(object + 116u);
    uint32 motion = r_u32(object + 44u);
    update_node_position(motion, time);
    uint32 x = r_u32(motion + 108u);
    uint32 y = r_u32(motion + 112u);
    uint32 z = r_u32(motion + 116u);
    w_u32(attributes + 20u, x);
    w_u32(attributes + 24u, y);
    w_u32(attributes + 28u, z);
    uint32 heading = (r_u16(attributes + 104u) & 1u) != 0u
        ? r_u16(object + 296u) : r_u16(r_u32(object + 124u) + 4u);
    POLAR_VECTOR polar = vector_polar((sint32)(target->z - z), (sint32)(target->x - x));
    target->angle = (uint16)(polar.angle - heading);
    target->distance = polar.distance;
    w_u16(attributes + 82u, r_u32(attributes + 56u) >= polar.distance ? 1u : 0u);
    uint32 result = (uint32)(sint32)target->fixed;
    if (result == 0u)
    {
        w_u16(attributes + 44u, player_target.angle);
        result = player_target.distance;
        w_u32(attributes + 48u, result);
    }
    return result;
}

uint32 actor_turn_to_target(uint32 object, const ACTOR_TARGET *target, uint32 mode, uint32 time)
{
    FUNCTION_MARKER(0x80097850, "GAME.BIN");
    sint32 sign = 1;
    uint32 angle = target->angle;
    uint32 state = r_u32(object + 112);
    uint32 elapsed = time - r_u32(object + 28);
    if ((uint16)mode == 1) angle -= 32768;
    if ((uint16)(angle + 32700) > 0xFF78)
        angle += 60 * ((scene_random15() & 6) - 3);
    if ((sint16)angle < 0)
    {
        sign = -1;
        angle = (uint32)-(sint16)angle;
    }
    sint32 step = (sint16)(r_u16(r_u32(state) + 4) * elapsed);
    sint32 magnitude = (sint16)angle;
    sint32 change;
    if (magnitude >= step) change = sign * step;
    else if (magnitude >= step / 2) change = sign * step / 2;
    else if (magnitude >= step / 4) change = sign * step / 4;
    else return magnitude != (sint16)target->angle;
    uint32 parameters = r_u32(object + 124);
    w_u16(parameters + 4, r_u16(parameters + 4) + change);
    return (sint16)angle != (sint16)target->angle;
}

uint32 actor_orbit_target(uint32 object, const ACTOR_TARGET *target, uint32 time)
{
    FUNCTION_MARKER(0x80097778, "GAME.BIN");
    uint32 event = r_u32(object + 116), previous = r_u32(object + 28);
    uint32 distance = target->distance, state = r_u32(object + 112), angle = target->angle;
    uint32 limit = r_u32(event + 60), elapsed = time - previous;
    if (distance < limit && r_u32(event + 64) < distance)
    {
        sint32 turn = (sint16)(angle + ((sint16)angle < 0 ? 16384 : -16384));
        sint32 sign = 1;
        if (turn < 0) { sign = -1; turn = -turn; }
        state = r_u32(state);
        uint32 step = r_u16(state + 4) * elapsed;
        sint32 update = (sint16)turn >= (sint32)step;
        if (!update)
        {
            step = r_u16(state + 6) * elapsed;
            update = (sint32)step < (sint16)turn;
        }
        if (update)
        {
            uint32 parameters = r_u32(object + 124);
            w_u16(parameters + 4, r_u16(parameters + 4) + (uint32)sign * step);
        }
    }
    return (sint16)angle != (sint16)target->angle;
}

uint32 actor_target_speed_mode(uint32 object, const ACTOR_TARGET *target, uint32 time)
{
    FUNCTION_MARKER(0x800997FC, "GAME.BIN");
    sint32 angle = (sint16)target->angle;
    if (angle < 0) angle = -angle;
    uint32 result, mode;
    if (angle < 12288 && target->distance >= 2501) { result = 1; mode = 0; }
    else if (angle < 20481) { result = 3; mode = 3; }
    else { result = 4; mode = 6; }
    if (time != UINT32_MAX) ob_game_80098088(object, mode, time);
    return result;
}

uint32 target_angle_in_range(uint32 angle, const ACTOR_TARGET *target, uint32 limit)
{
    FUNCTION_MARKER(0x800ABF74, "GAME.BIN");
    sint32 difference = (sint16)angle - (sint16)target->angle;
    if (difference < 0) difference = -difference;
    return difference < (sint16)limit;
}

uint32 approximate_distance_xz(uint32 first_x, uint32 first_z, uint32 second_x, uint32 second_z)
{
    FUNCTION_MARKER(0x80099798u, "GAME.BIN");
    uint32 x = first_x - second_x;
    if ((sint32)x < 0)
        x = second_x - first_x;
    uint32 z = first_z - second_z;
    if ((sint32)z < 0)
        z = second_z - first_z;
    return x < z ? z + (x >> 1) : x + (z >> 1);
}
