#include "native_heap.h"
#include "draft_signatures.h"
#include "native_extra_signatures.h"
#include "psx.h"
#include "batch5_frontier.h"
#include "audit_frontier.h"
#include "memory_frontier.h"

uint32 ob_memory_unlock_block(uint32 block, uint32 flags)
{
    FUNCTION_MARKER(0x80027810u, "SLES_008.65");
    if (flags & 1u)
    {
        uint32 count = r_u16(block + 34u);
        if (count != 0u)
            w_u16(block + 34u, count - 1u);
    }
    uint32 result = flags & 2u;
    if (result != 0u)
    {
        uint32 count = r_u16(block + 36u);
        result = count - 1u;
        if (count != 0u)
            w_u16(block + 36u, result);
    }
    return result;
}

uint32 ob_align_value(uint32 value, uint32 alignment)
{
    FUNCTION_MARKER(0x8002DB6Cu, "SLES_008.65");
    uint32 mask = alignment - 1u;
    return (value + mask) & ~mask;
}

uint32 ob_init_object_callbacks(void)
{
    FUNCTION_MARKER(0x80033F48u, "SLES_008.65");
    register_resource_load(RESOURCE_MODEL, load_model_resource);
    return register_resource_relocation(RESOURCE_MODEL, relocate_model_resource);
}

uint32 ob_reset_geometry_record(uint32 record)
{
    FUNCTION_MARKER(0x8002DC10u, "SLES_008.65");
    for (uint32 index = 0u; index < 80u; ++index)
        w_u8(record + index, 0u);
    w_u16(record + 76u, 256u);
    w_u16(record + 18u, 0u);
    w_u16(record + 20u, 500u);
    return 500u;
}

uint32 ob_init_geometry_record(void)
{
    FUNCTION_MARKER(0x80030924u, "SLES_008.65");
    ob_reset_geometry_record(0x800882C8u);
    uint32 result = r_u32(0x800882F8u) | 0x22u;
    w_u32(0x800882F8u, result);
    return result;
}
