#include "psx.h"
#include "batch12_frontier.h"
#include "memory_frontier.h"

uint32 ob_draw_text_begin(uint32 incoming_result)
{
    FUNCTION_MARKER(0x800170C8u, "SLES_008.65");
    return incoming_result;
}

uint32 ob_draw_text_end(uint32 incoming_result)
{
    FUNCTION_MARKER(0x800170C0u, "SLES_008.65");
    return incoming_result;
}

uint32 ob_handle_slot_address(uint32 identifier)
{
    FUNCTION_MARKER(0x80025874u, "SLES_008.65");
    return ob_memory_slot_address(identifier & 0xFFFFu);
}

uint32 ob_fill_words(uint32 destination, uint32 bytes, uint32 value, uint32 incoming_result)
{
    FUNCTION_MARKER(0x80024D24u, "SLES_008.65");
    uint32 count = bytes >> 2;
    if (count == 0u)
        return incoming_result;
    for (uint32 index = 0u; index < count; ++index)
    {
        w_u32(destination, value);
        destination += 4u;
    }
    return 0u;
}
