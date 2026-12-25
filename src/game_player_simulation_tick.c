#include "actor_slots.h"
#include "decomp_208_signatures.h"
#include "psx.h"
#include "game_signatures.h"
#include "draft_signatures.h"
#include "native_runtime.h"

static uint32 trigger_update_deadlines(uint32 time, uint32 incoming_counter_v0)
{
    FUNCTION_MARKER(0x800BAA1C, "GAME.BIN");
    if ((sint32)incoming_counter_v0 <= 0)
    {
        uint32 result = incoming_counter_v0 - 1;
        actor_schedule.trigger_counter = result;
        return result;
    }
    uint32 descriptor = r_u32(0x80077190);
    actor_schedule.trigger_counter = 20;
    uint32 count = r_u8(descriptor + 2);
    uint32 index = 0;
    while (index < count)
    {
        uint32 record = r_u32(0x80077198) + index * 16;
        if (r_u8(record) == 3 && r_u8(record + 3))
        {
            uint32 deadline = r_u32(record + 8);
            if (deadline && (sint32)time >= (sint32)deadline)
                ob_game_800BA234((index + 1) & 255, 255, time);
        }
        count = r_u8(r_u32(0x80077190) + 2);
        ++index;
    }
    return 0;
}

uint32 trigger_tick(uint32 time)
{
    FUNCTION_MARKER(0x800BAA14u, "GAME.BIN");
    return trigger_update_deadlines(time, actor_schedule.trigger_counter);
}
