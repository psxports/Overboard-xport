#include "collision_slots.h"
#include "draft_signatures.h"
#include "psx.h"

COLLISION_SLOTS collision_slots;

uint32 initialize_collision_slots(uint32 capacity)
{
    FUNCTION_MARKER(0x80045F4Cu, "SLES_008.65");
    collision_slots.capacity = capacity;
    collision_slots.available = capacity;
    uint32 count = (uint32)((sint32)(capacity * (capacity - 1)) / 2);
    sub_80026694(0x80077144u, count * 8, 0);
    sub_80026694(0x80077140u, capacity * 4, 0);
    sub_80026694(0x80077148u, capacity * 4, 0);
    uint32 pairs = r_u32(0x80077144u);
    for (uint32 i = 0; (sint32)i < (sint32)count; ++i)
    {
        w_u32(pairs + 8 * i, 128);
        w_u32(pairs + 8 * i + 4, 0x7FFFFFFFu);
    }
    uint32 objects = r_u32(0x80077140u);
    uint32 rows = r_u32(0x80077148u);
    w_u32(objects, 0);
    w_u32(rows, 0);
    for (uint32 i = 1; (sint32)i < (sint32)capacity; ++i)
    {
        w_u32(objects + i * 4, 0);
        w_u32(rows + i * 4, pairs);
        pairs += i * 8;
    }
    collision_slots.highest = -1;
    return UINT32_MAX;
}

uint32 release_collision_slots(void)
{
    FUNCTION_MARKER(0x80046064u, "SLES_008.65");
    collision_slots.available = 0;
    sub_80026758(0x80077140u);
    sub_80026758(0x80077148u);
    return sub_80026758(0x80077144u);
}

uint32 reserve_collision_slot(void)
{
    FUNCTION_MARKER(0x800460B0u, "SLES_008.65");
    uint32 index = 0;
    uint32 table = r_u32(0x80077140u);
    while ((sint32)index < (sint32)collision_slots.capacity && r_u32(table + index * 4))
    {
        ++index;
    }
    XASSERT(index < collision_slots.capacity);
    if (collision_slots.highest < (sint32)index)
        collision_slots.highest = (sint32)index;
    --collision_slots.available;
    return index;
}

uint32 free_collision_slot(uint32 index)
{
    FUNCTION_MARKER(0x80046124u, "SLES_008.65");
    XASSERT(index < collision_slots.capacity);
    uint32 table = r_u32(0x80077140u);
    w_u32(table + index * 4, 0);
    if (index == (uint32)collision_slots.highest)
    {
        --index;
        while ((sint32)index >= 0 && !r_u32(table + index * 4))
        {
            --index;
        }
        collision_slots.highest = (sint32)index;
    }
    return ++collision_slots.available;
}
