#include "scene_matrices.h"
#include "world_grid.h"
#include "native_runtime.h"
#include "psx.h"
#include "draft_signatures.h"
#include "game_signatures.h"

uint32 ob_game_800916A0(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800916A0u, "GAME.BIN");
    uint32 child = r_u32(object + 136u);
    if (child == 0u)
        return child;
    SCENE_POSITION position = advance_node_position(r_u32(object + 44u), time);
    if (r_u32(object + 292u) == 156u)
        position.y = 0u;
    else
    {
        sint32 height = terrain_height(position.x, position.z);
        ob_native_pump();
        position.y = height < 0 ? 0u : (uint32)height;
    }
    child = r_u32(object + 136u);
    uint32 result = set_node_position(r_u32(child + 44u), position, time);
    return result;
}
