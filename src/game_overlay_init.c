#include "navigation.h"
#include "game_signatures.h"
#include "psx.h"

uint32 actor_target_init(void)
{
    FUNCTION_MARKER(0x80097E04u, "GAME.BIN");
    player_target.fixed = 0u;
    steering_target.fixed = 1u;
    slot_target.fixed = 1u;
    return 1u;
}
