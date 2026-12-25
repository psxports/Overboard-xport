#include "draft_signatures.h"
#include "actor_slots.h"
#include "decomp_208_signatures.h"
#include "psx.h"
#include "game_signatures.h"
#include "native_runtime.h"

static uint32 trigger_reset_table(uint32 descriptor_v0)
{
    FUNCTION_MARKER(0x800BB3D4, "GAME.BIN");
    uint32 count = r_u8(descriptor_v0 + 2);
    uint32 index = 0;
    uint32 offset = 0;
    while (index < count)
    {
        uint32 record = r_u32(0x80077198) + offset;
        if (r_u8(record) == 1)
            w_u8(record + 3, r_u8(record + 4) ? 0 : 1);
        record = r_u32(0x80077198) + offset;
        w_u32(record + 8, r_u8(record) == 4);
        count = r_u8(r_u32(0x80077190) + 2);
        ++index;
        offset += 16;
    }
    actor_schedule.trigger_counter = 20;
    return 20;
}

uint32 trigger_init(void)
{
    FUNCTION_MARKER(0x800BB3CCu, "GAME.BIN");
    return trigger_reset_table(r_u32(0x80077190u));
}

uint32 refresh_level_treasure(void)
{
    FUNCTION_MARKER(0x800A55E4u, "GAME.BIN");
    return count_level_treasure(r_u32(0x80077190u));
}
