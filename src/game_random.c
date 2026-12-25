#include "game_random.h"

static uint32 scene_seed;
static uint32 continuous_seed;

void scene_random_seed(uint32 seed)
{
    FUNCTION_MARKER(0x8001B048u, "SLES_008.65");
    scene_seed = seed;
}

uint32 scene_random15(void)
{
    FUNCTION_MARKER(0x8001AFC8u, "SLES_008.65");
    scene_seed = scene_seed * 12345u + 1u;
    return scene_seed & 0x7FFFu;
}

uint32 continuous_random15(void)
{
    FUNCTION_MARKER(0x8001B008u, "SLES_008.65");
    continuous_seed = continuous_seed * 12345u + 1u;
    return continuous_seed & 0x7FFFu;
}
