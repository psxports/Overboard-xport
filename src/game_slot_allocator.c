#include "actor_slots.h"
#include "psx.h"
#include "xport.h"
#include "game_signatures.h"

uint32 actor_slot_find_free(void)
{
    FUNCTION_MARKER(0x800A0CB0u, "GAME.BIN");
    sint16 slot = -1;
    for (uint32 index = 0u; index < ACTOR_SLOT_COUNT; ++index)
    {
        if (r_u32(0x800CBA60u + index * 104u) == 0u)
        {
            slot = (sint16)index;
            break;
        }
    }
    actor_sequence.last_slot = slot;
    return (uint32)(sint32)slot;
}
