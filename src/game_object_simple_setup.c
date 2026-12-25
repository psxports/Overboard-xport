#include "scene_matrices.h"
#include "psx.h"
#include "draft_signatures.h"
#include "game_signatures.h"

uint32 ob_game_800C0DD4(uint32 object)
{
    FUNCTION_MARKER(0x800C0DD4u, "GAME.BIN");
    set_node_velocity(r_u32(object + 44u), (SCENE_VELOCITY){0});
    update_velocity_flags(r_u32(object + 44u));
    for (uint32 offset = 136u; offset <= 140u; offset += 4u)
    {
        uint32 child = r_u32(object + offset);
        if (child != 0u)
        {
            set_node_velocity(r_u32(child + 44u), (SCENE_VELOCITY){0});
            child = r_u32(object + offset);
            update_velocity_flags(r_u32(child + 44u));
        }
    }
    uint32 child = r_u32(object + 144u);
    if (child == 0u)
        return child;
    set_node_velocity(r_u32(child + 44u), (SCENE_VELOCITY){0});
    child = r_u32(object + 144u);
    return update_velocity_flags(r_u32(child + 44u));
}
