#include "native_heap.h"
#include "draft_signatures.h"
#include "sound.h"
#include "psx.h"
#include "batch7_frontier.h"
#include "audit_frontier.h"

uint32 ob_init_base_record(uint32 record, uint32 value)
{
    FUNCTION_MARKER(0x80043CDCu, "SLES_008.65");
    w_u32(record, 0u);
    w_u32(record + 8u, value);
    w_u32(record + 4u, 0u);
    return record;
}

uint32 register_resource_tree(void)
{
    FUNCTION_MARKER(0x80044C58u, "SLES_008.65");
    return register_resource_load(RESOURCE_TREE, load_resource_tree);
}

uint32 ob_enable_audio_processing(void)
{
    FUNCTION_MARKER(0x8001E050u, "SLES_008.65");
    uint32 enabled = sound_settings.enabled;
    if (enabled != 0u)
        sound_settings.effects_enabled = (uint8)(1u);
    return 1u;
}
