#include "actor_slots.h"
#include "psx.h"
#include "xport.h"

uint32 actor_scan_init(void)
{
    FUNCTION_MARKER(0x800AE0C4u, "GAME.BIN");
    actor_schedule.scan_delay = 0u;
    actor_schedule.scan_phase = (uint16)0u;
    w_u32(0x800C84ECu, 0u);
    actor_schedule.linked_count = (uint16)0u;
    actor_schedule.scan_last_slot = ACTOR_SLOT_COUNT - 1u;
    return ACTOR_SLOT_COUNT - 1u;
}
