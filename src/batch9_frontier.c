#include "psx.h"
#include "batch9_frontier.h"

uint32 ob_memory_payload_size(uint32 handle)
{
    FUNCTION_MARKER(0x800268D0u, "SLES_008.65");
    uint32 payload = r_u32(handle);
    uint32 allocated = r_u32(payload - 24u);
    uint32 overhead = r_u32(payload - 20u);
    return allocated - overhead;
}

uint32 ob_memory_release_reference(uint32 handle)
{
    FUNCTION_MARKER(0x800257A0u, "SLES_008.65");
    uint32 payload = r_u32(handle);
    uint32 flags = payload & 3u;
    if (flags != 0u)
        return flags;
    uint32 count = r_u16(payload - 6u) - 1u;
    w_u16(payload - 6u, count);
    return count;
}

uint32 ob_reset_overlay_state(void)
{
    FUNCTION_MARKER(0x800170D0u, "SLES_008.65");
    w_u32(0x80065FF8u, 0xFFFFFFFFu);
    w_u32(0x80065FFCu, 0u);
    w_u32(0x80065FF4u, 1u);
    return 1u;
}

uint32 ob_stream_stub_result(void)
{
    FUNCTION_MARKER(0x80058FC0u, "SLES_008.65");
    return 1u;
}
