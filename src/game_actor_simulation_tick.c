#include "scene_matrices.h"
#include "actor_slots.h"
#include "navigation.h"
#include "session.h"
#include "psx.h"
#include "game_signatures.h"
#include "draft_signatures.h"
#include "native_runtime.h"
#include "decomp_208_signatures.h"

ACTOR_SCHEDULE actor_schedule;
SPAWN_EXTENTS spawn_extents;

static uint32 actor_scan_after_delay(uint32 time, uint32 flags, uint32 delay)
{
    FUNCTION_MARKER(0x800AE100, "GAME.BIN");
    if ((sint32)delay > 0)
    {
        --delay;
        actor_schedule.scan_delay = delay;
        return delay;
    }
    uint32 counter = actor_schedule.scan_phase + 1u;
    actor_schedule.scan_phase = (uint16)counter;
    sint32 signed_counter = (sint16)counter;
    uint32 result = flags & 1u;
    if (signed_counter % 15 != 0 && result == 0u)
        return result;
    result = r_u32(0x8006C138u);
    if (result == 0u)
        return result;
    uint32 threshold = game_session.player_count == 1u ? 53900u : 960000u;
    ob_set_object_time(r_u32(r_u32(0x8006C138u) + 44u), time);
    SCENE_POSITION player_position = node_world_position(r_u32(r_u32(0x8006C138u) + 44u), time);
    result = actor_schedule.scan_last_slot;
    if ((sint32)result >= 0)
    {
        uint32 slot = 0u;
        uint32 offset = 0u;
        uint32 descriptor = 0x800CBA00u;
        uint32 position = 0x800CBA20u;
        do
        {
            if (r_u32(0x800CBA60u + offset) != 0u &&
                (ob_game_800A0D10(position) & 1u) != 0u)
            {
                uint32 kind = r_u8(0x800CBA5Cu + offset) & 15u;
                if (kind == 1u)
                {
                    uint32 distance = approximate_distance_xz(player_position.x, player_position.z,
                        r_u32(position), r_u32(position + 8));
                    ob_game_800AEE18(
                        time, distance, descriptor, slot, threshold);
                }
                else if (kind == 2u && game_session.player_count == 1u)
                {
                    uint32 distance;
                    if ((flags & 2u) != 0u)
                        distance = threshold * 10u;
                    else
                    {
                        uint32 object = r_u32(0x800CBA50u + offset);
                        SCENE_POSITION actor_position = node_world_position(r_u32(object + 44u), time);
                        distance = approximate_distance_xz(player_position.x, player_position.z,
                            actor_position.x, actor_position.z);
                    }
                    ob_game_800AEEB8(
                        time, distance, descriptor, 55000u);
                }
            }
            descriptor += 104u;
            offset += 104u;
            uint32 maximum = actor_schedule.scan_last_slot;
            ++slot;
            result = (sint32)maximum < (sint32)slot;
            position += 104u;
        }
        while (result == 0u);
    }
    return result;
}

uint32 actor_scan_tick(uint32 time, uint32 flags)
{
    FUNCTION_MARKER(0x800AE0F8, "GAME.BIN");
    return actor_scan_after_delay(time, flags, actor_schedule.scan_delay);
}
