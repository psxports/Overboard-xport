#include "world_grid.h"
#include "psx.h"
#include "game_signatures.h"
#include "native_runtime.h"

uint32 ob_game_800A309C(void)
{
    FUNCTION_MARKER(0x800A309Cu, "GAME.BIN");
    terrain_window.cell_x = 0x7FFF;
    terrain_window.cell_z = 0x7FFF;
    terrain_window.sample_time = 0;
    for (uint32 i = 0; i < TERRAIN_LAYERS; ++i)
    {
        terrain_window.update_time[i] = 0;
        terrain_window.layer_time[i] = 0;
    }
    terrain_window.threshold[0] = 0;
    terrain_window.threshold[1] = 10000;
    terrain_window.threshold[2] = 0u - 5000u;
    return 0u - 5000u;
}
