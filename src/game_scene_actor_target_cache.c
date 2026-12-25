#include "navigation.h"
#include "session.h"
#include "psx.h"
#include "game_signatures.h"
#include "draft_signatures.h"
#include "native_runtime.h"

uint32 ob_game_80092190(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x80092190u, "GAME.BIN");
    if (game_session.player_count != 1u)
        return 1u;
    uint32 attributes = r_u32(object + 108u);
    actor_measure_target(object, &player_target, time);
    uint32 offset = (uint32)(sint32)r_s16(object + 326u) * 104u;
    uint32 x = player_target.x;
    uint32 cached = r_u32(0x800CBA20u + offset);
    uint32 equal = x == cached;
    if (equal != 0u)
    {
        uint32 y = player_target.y;
        cached = r_u32(0x800CBA24u + offset);
        equal = y == cached;
        if (equal != 0u)
        {
            uint32 z = player_target.z;
            cached = r_u32(0x800CBA28u + offset);
            equal = z == cached;
        }
    }
    if (equal != 0u)
    {
        uint32 result = (uint32)(sint32)r_s16(attributes + 4u);
        if (result != 0u)
            return result;
        result = (uint32)r_u16(attributes) + 1u;
        w_u16(attributes, result);
        return result;
    }
    w_u16(attributes, 0u);
    /* Reload the slot and source before each ordered cache write */
    offset = (uint32)(sint32)r_s16(object + 326u) * 104u;
    x = player_target.x;
    w_u32(0x800CBA20u + offset, x);
    offset = (uint32)(sint32)r_s16(object + 326u) * 104u;
    uint32 y = player_target.y;
    w_u32(0x800CBA24u + offset, y);
    offset = (uint32)(sint32)r_s16(object + 326u) * 104u;
    uint32 z = player_target.z;
    w_u32(0x800CBA28u + offset, z);
    return offset;
}
