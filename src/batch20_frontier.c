#include "native_heap.h"
#include "native_extra_signatures.h"
#include "psx.h"
#include "batch20_frontier.h"
#include "draft_signatures.h"
#include "batch19_frontier.h"
#include "audit_frontier.h"
#include "memory_frontier.h"
#include "batch5_frontier.h"

uint32 ob_free_object_record(uint32 object)
{
    FUNCTION_MARKER(0x800436ACu, "SLES_008.65");
    uint32 cell = ob_draft_scratch_acquire(4u);
    w_u32(cell, object);
    ob_unlink_object_record(object);
    uint32 result = ob_release_pool_cell(cell);
    ob_draft_scratch_release(cell);
    return result;
}

uint32 ob_swap_pool_heads(uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x80026444u, "SLES_008.65");
    uint32 second_head = r_u32(second);
    uint32 first_head = r_u32(first);
    w_u32(first, second_head);
    w_u32(second, first_head);
    w_u32(first_head - 0x10u, second);
    w_u32(second_head - 0x10u, first);
    return first_head;
}

uint32 ob_unbind_pool_head(uint32 cell)
{
    FUNCTION_MARKER(0x80026278u, "SLES_008.65");
    uint32 pool = r_u32(cell);
    uint32 directory = r_u32(pool + 4u);
    uint32 first = r_u32(directory + 4u);
    if (pool == first)
        w_u32(directory + 4u, 0u);
    uint32 head = r_u32(pool);
    if (head != 0u)
        return ob_swap_pool_heads(cell, pool);
    return head;
}

uint32 ob_init_effect_callbacks(void)
{
    FUNCTION_MARKER(0x8004B6ACu, "SLES_008.65");
    register_resource_load(RESOURCE_EFFECT, load_effect_resource);
    register_resource_release(RESOURCE_EFFECT, release_effect_resource);
    return register_resource_relocation(RESOURCE_EFFECT, relocate_effect_resource);
}

void ob_effect_stub_result(void)
{
    FUNCTION_MARKER(0x800170B8u, "SLES_008.65");
}

void ob_scene_stub_result(void)
{
    FUNCTION_MARKER(0x8004F064u, "SLES_008.65");
}
