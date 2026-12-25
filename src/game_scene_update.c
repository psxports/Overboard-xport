#include "scene_matrices.h"
#include "actor_slots.h"
#include "psx.h"
#include "game_signatures.h"
#include "draft_signatures.h"
#include "native_runtime.h"

SCENE_POSITION boss_home;

uint32 set_boss_home(SCENE_POSITION position)
{
    FUNCTION_MARKER(0x800A2D4Cu, "GAME.BIN");
    boss_home = position;
    return position.x;
}

void restore_boss_position(uint32 time)
{
    FUNCTION_MARKER(0x800A2D74u, "GAME.BIN");
    uint32 object = r_u32(0x800C8358u);
    if (object == 0u) return;
    if ((boss_home.x | boss_home.z) == 0u) return;
    set_node_position(r_u32(object + 44u), boss_home, time);
    object = r_u32(0x800C8358u);
    uint32 type = r_u32(object + 292u);
    if (type == 32u)
    {
        w_u8(object + 339u, 5u);
        object = r_u32(0x800C8358u);
        w_u32(object + 332u, time);
    }
    else
    {
        uint32 properties = ob_game_800901FC(type, 0u);
        object = r_u32(0x800C8358u);
        uint32 state = r_u32(properties + 20u);
        w_u32(object + 288u, state);
    }
}
