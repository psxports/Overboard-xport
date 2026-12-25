#include "frame.h"
#include "psx.h"
#include "batch10_frontier.h"
#include "memory_frontier.h"
#include "audit_frontier.h"


uint32 ob_switch_frame_buffer(void)
{
    FUNCTION_MARKER(0x8002CFA8u, "SLES_008.65");
    uint32 state = 1u - frame_page;
    frame_page = state;
    drawing_frame = &frame_buffers[state != 0];
    return drawing_frame->order_table_dma - 112u;
}

uint32 ob_memory_coalesce_free(uint32 block)
{
    FUNCTION_MARKER(0x80027154u, "SLES_008.65");
    uint32 previous = r_u32(block);
    if (previous != 0u && (r_u8(previous + 32u) & 0x80u) != 0u)
    {
        block = previous;
        ob_memory_unlink_free(block);
        ob_memory_merge_next(block);
    }
    uint32 next = r_u32(block + 4u);
    if (next != 0u && (r_u8(next + 32u) & 0x80u) != 0u)
    {
        ob_memory_unlink_free(next);
        ob_memory_merge_next(block);
    }
    return ob_memory_insert_free(block);
}
