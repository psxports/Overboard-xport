#include "scene_matrices.h"
#include "game_camera.h"
#include "draft_signatures.h"
#include "game_signatures.h"

uint32 ob_game_800944C4(uint32 time)
{
    FUNCTION_MARKER(0x800944C4u, "GAME.BIN");
    update_game_camera(time);
    return (uint32)set_scene_view(game_camera.position, 0x800D64A0u, time);
}
