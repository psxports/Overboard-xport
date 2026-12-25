#include "psx.h"
#include "native_heap.h"
#include "native_runtime.h"
#include "draft_signatures.h"

static uint32 ob_heap_relocate_block(uint32 original, uint32 replacement)
{
    FUNCTION_MARKER(0x800275F8u, "SLES_008.65");
    uint32 slot = r_u32(original + 24u);
    uint8 flags;
    w_u32(replacement + 24u, slot);
    w_u32(slot, replacement + 40u);
    w_u32(replacement + 28u, r_u32(original + 28u));
    w_u32(replacement + 8u, r_u32(original + 8u));
    w_u32(replacement + 12u, r_u32(original + 12u));
    w_u32(r_u32(original + 8u) + 12u, replacement);
    w_u32(r_u32(original + 12u) + 8u, replacement);
    flags = r_u8(original + 32u);
    w_u32(original + 8u, 0u);
    w_u32(original + 12u, 0u);
    w_u8(replacement + 32u, flags);
    w_u16(replacement + 34u, r_u16(original + 34u));
    w_u16(replacement + 36u, r_u16(original + 36u));
    w_u16(replacement + 38u, r_u16(original + 38u));
    w_u8(replacement + 33u, r_u8(original + 33u));
    return ob_draft_unresolved_call(0x80064894u, 3u, replacement + 40u,
        original + 40u, r_u32(original + 16u) - r_u32(original + 20u));
}

typedef struct
{
    RESOURCE_HANDLER load, release;
    RESOURCE_RELOCATOR relocate;
} RESOURCE_CALLBACKS;

static RESOURCE_CALLBACKS *resource_callbacks(uint16 type)
{
    switch (type)
    {
    case RESOURCE_LIST:
    {
        static RESOURCE_CALLBACKS callbacks;
        return &callbacks;
    }
    case RESOURCE_SAMPLE:
    {
        static RESOURCE_CALLBACKS callbacks;
        return &callbacks;
    }
    case RESOURCE_MODEL:
    {
        static RESOURCE_CALLBACKS callbacks;
        return &callbacks;
    }
    case RESOURCE_TEXTURE_PAIR:
    {
        static RESOURCE_CALLBACKS callbacks;
        return &callbacks;
    }
    case RESOURCE_PALETTE:
    {
        static RESOURCE_CALLBACKS callbacks;
        return &callbacks;
    }
    case RESOURCE_TEXTURE:
    {
        static RESOURCE_CALLBACKS callbacks;
        return &callbacks;
    }
    case RESOURCE_TREE:
    {
        static RESOURCE_CALLBACKS callbacks;
        return &callbacks;
    }
    case RESOURCE_EFFECT:
    {
        static RESOURCE_CALLBACKS callbacks;
        return &callbacks;
    }
    case RESOURCE_POOL:
    {
        static RESOURCE_CALLBACKS callbacks;
        return &callbacks;
    }
    default:
        return NULL;
    }
}

sint32 create_resource_type(uint32 type)
{
    FUNCTION_MARKER(0x800279D4u, "SLES_008.65");
    uint16 id = (uint16)type;
    uint32 cell = ob_memory_slot_address(id);
    sub_80026694(cell, 16u, 4u);
    w_u16(r_u32(cell), id);
    RESOURCE_CALLBACKS *callbacks = resource_callbacks(id);
    if (callbacks)
        *callbacks = (RESOURCE_CALLBACKS){0};
    return (sint32)sub_80026898(cell, 0xFFFFu);
}

uint32 register_resource_load(uint16 type, RESOURCE_HANDLER handler)
{
    FUNCTION_MARKER(0x80027A3Cu, "SLES_008.65");
    uint32 slot = ob_memory_valid_slot_address(type);
    RESOURCE_CALLBACKS *callbacks = resource_callbacks(type);
    XASSERT(slot && callbacks);
    if (!slot || !callbacks) return 0;
    callbacks->load = handler;
    return r_u32(slot);
}

uint32 register_resource_release(uint16 type, RESOURCE_HANDLER handler)
{
    FUNCTION_MARKER(0x80027A74u, "SLES_008.65");
    uint32 slot = ob_memory_valid_slot_address(type);
    RESOURCE_CALLBACKS *callbacks = resource_callbacks(type);
    XASSERT(slot && callbacks);
    if (!slot || !callbacks) return 0;
    callbacks->release = handler;
    return r_u32(slot);
}

uint32 register_resource_relocation(uint16 type, RESOURCE_RELOCATOR handler)
{
    FUNCTION_MARKER(0x80027AACu, "SLES_008.65");
    uint32 slot = ob_memory_valid_slot_address(type);
    RESOURCE_CALLBACKS *callbacks = resource_callbacks(type);
    XASSERT(slot && callbacks);
    if (!slot || !callbacks) return 0;
    callbacks->relocate = handler;
    return r_u32(slot);
}

uint32 notify_resource_load(uint32 block)
{
    FUNCTION_MARKER(0x800276B4u, "SLES_008.65");
    uint16 type = r_u16(block + 38u);
    uint32 slot = ob_memory_valid_slot_address(type);
    ob_native_pump();
    RESOURCE_CALLBACKS *callbacks = resource_callbacks(type);
    if (!slot || !callbacks || !callbacks->load) return 0;
    uint32 result = callbacks->load(r_u32(block + 24u));
    ob_native_pump();
    return result;
}

uint32 notify_resource_release(uint32 block)
{
    FUNCTION_MARKER(0x80027710u, "SLES_008.65");
    uint16 type = r_u16(block + 38u);
    uint32 slot = ob_memory_valid_slot_address(type);
    RESOURCE_CALLBACKS *callbacks = resource_callbacks(type);
    if (!slot || !callbacks || !callbacks->release) return 0;
    uint32 result = callbacks->release(r_u32(block + 24u));
    ob_native_pump();
    return result;
}

static uint32 ob_heap_notify_relocation(uint32 block, uint32 old_payload)
{
    FUNCTION_MARKER(0x8002776Cu, "SLES_008.65");
    uint16 type = r_u16(block + 38u);
    uint32 slot = ob_memory_valid_slot_address(type);
    RESOURCE_CALLBACKS *callbacks = resource_callbacks(type);
    if (!slot || !callbacks || !callbacks->relocate) return 0;
    uint32 result = callbacks->relocate(r_u32(block + 24u), old_payload);
    ob_native_pump();
    return result;
}

uint32 ob_native_heap_call(uint32 target, uint32 count, const uint32 *args, uint32 *result)
{
    if (target != 0x800275F8u && target != 0x8002776Cu)
        return 0u;
    if (count != 2u)
        ob_native_missing(target, 2u, count);
    if (target == 0x800275F8u)
        *result = ob_heap_relocate_block(args[0], args[1]);
    else
        *result = ob_heap_notify_relocation(args[0], args[1]);
    return 1u;
}

sint32 evict_unlocked_block(sint32 stop)
{
    FUNCTION_MARKER(0x80026EB8u, "SLES_008.65");
    uint32 node = r_u32(0x8007722Cu);
    if (node == (uint32)stop)
        return 0;
    do
    {
        if ((r_u8(node + 32u) & 2u) != 0u && r_u16(node + 36u) == 0u && r_u16(node + 34u) == 0u)
            break;
        node = r_u32(node + 8u);
    } while (node != (uint32)stop);
    if (node == (uint32)stop)
        return 0;
    uint32 result = r_u32(node + 16u);
    sub_80026758(r_u32(node + 24u));
    return (sint32)result;
}

uint32 purge_unlocked_blocks(void)
{
    FUNCTION_MARKER(0x80026418u, "SLES_008.65");
    uint32 result;
    do
    {
        result = evict_unlocked_block(r_u32(0x80077228u));
    } while (result != 0u);
    return result;
}
