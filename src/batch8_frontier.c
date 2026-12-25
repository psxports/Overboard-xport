#include "psx.h"
#include "batch8_frontier.h"
#include "batch5_frontier.h"
#include <stdint.h>


uint32 ob_memory_unlock_handle(uint32 handle, uint32 flags)
{
    FUNCTION_MARKER(0x800267C4u, "SLES_008.65");
    uint32 payload = r_u32(handle);
    return ob_memory_unlock_block(payload - 40u, flags & 0xFFu);
}
