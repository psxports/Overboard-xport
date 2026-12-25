#include "psx.h"
#include "audit_frontier.h"
#include "memory_frontier.h"
#include <stdint.h>

uint32 ob_memory_unlink_used(uint32 block)
{
    FUNCTION_MARKER(0x80027978u, "SLES_008.65");
    uint32 previous = r_u32(block + 8u);
    uint32 count = heap_accounting.used_count - 1u;
    uint32 next = r_u32(block + 12u);
    w_u32(previous + 12u, next);
    w_u32(next + 8u, previous);
    w_u32(block + 12u, 0u);
    w_u32(block + 8u, 0u);
    heap_accounting.used_count = count;
    return count;
}

uint32 ob_copy_string(uint32 destination, uint32 source)
{
    FUNCTION_MARKER(0x80025D50u, "SLES_008.65");
    uint32 value;
    do
    {
        value = r_u8(source);
        ++source;
        w_u8(destination, value);
        ++destination;
    } while (value != 0u);
    return value;
}

uint32 ob_bcd_to_frame(uint32 source)
{
    FUNCTION_MARKER(0x80056580u, "SLES_008.65");
    uint32 first = r_u8(source);
    uint32 second = r_u8(source + 1u);
    uint32 third = r_u8(source + 2u);
    uint32 minute = 10u * (first >> 4u) + (first & 15u);
    uint32 second_value = 10u * (second >> 4u) + (second & 15u);
    uint32 frame = 10u * (third >> 4u) + (third & 15u);
    return 75u * (60u * minute + second_value) + frame - 150u;
}

uint32 ob_memory_merge_next(uint32 block)
{
    FUNCTION_MARKER(0x80026950u, "SLES_008.65");
    uint32 count = heap_accounting.block_count;
    uint32 next = r_u32(block + 4u);
    heap_accounting.block_count = count - 1u;
    uint32 size = r_u32(block + 16u);
    uint32 next_size = r_u32(next + 16u);
    uint32 successor = r_u32(next + 4u);
    uint32 merged = size + 40u + next_size;
    w_u32(block + 16u, merged);
    w_u32(successor, block);
    w_u32(block + 4u, successor);
    return merged;
}

uint32 ob_memory_find_identifier(uint32 payload)
{
    FUNCTION_MARKER(0x80027D78u, "SLES_008.65");
    uint32 tables = r_u32(0x800775F4u);
    for (uint32 group = 0u; group < 256u; ++group)
    {
        uint32 table = r_u32(tables + group * 4u);
        if (table == 0u)
            continue;
        uint32 difference = payload - r_u32(table);
        uint32 index = (uint32)((int32_t)difference >> 2u);
        if (index >= 256u)
            continue;
        uint32 byte_offset = (uint32)((int32_t)difference >> 5u);
        uint32 mask = 0x80u >> (index & 7u);
        if ((r_u8(table + byte_offset + 6u) & mask) != 0u)
            return (group << 8u) | index;
    }
    return 0u;
}
