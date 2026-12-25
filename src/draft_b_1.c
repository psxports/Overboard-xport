#include "scene_matrices.h"
#include "archive_files.h"
#include "sound.h"
#include "game_clock.h"
#include "loading.h"
#include "frame.h"
#include "psx.h"
#include "draft_signatures.h"
#include "native_timers.h"
#include "native_runtime.h"

/* Unverified draft bodies */

uint32 sub_80016254(void)
{
    FUNCTION_MARKER(0x80016254u, "SLES_008.65");
    return sub_80026758(0x80077660u);
}


uint32 load_resource_block(uint32 handle)
{
    FUNCTION_MARKER(0x80025A9Cu, "SLES_008.65");
    return read_resource_block(handle);
}

void sub_800558E4(void)
{
    FUNCTION_MARKER(0x800558E4u, "SLES_008.65");
    ob_native_timers_critical(0u);
    xport_bios_enter_critical();
}

void sub_8005F488(uint32 a1)
{
    FUNCTION_MARKER(0x8005F488u, "SLES_008.65");
    xport_gte_write_control(26u, a1);
}


uint32 sub_80045464(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80045464u, "SLES_008.65");
    update_node_position(a1, a2);
    return a1 + 108u;
}

uint32 sub_80047B24(uint32 a1)
{
    FUNCTION_MARKER(0x80047B24u, "SLES_008.65");
    uint32 result = r_u32(a1 + 204u);
    if (result != 0u) return ob_draft_unresolved_call(0x80045F20u, 1u, a1 + 204u);
    return result;
}

uint32 sub_80046CAC(uint32 a1)
{
    FUNCTION_MARKER(0x80046CACu, "SLES_008.65");
    sub_80046CDC(a1);
    return sub_80046D98(a1);
}

uint32 sub_800259AC(uint32 a1)
{
    FUNCTION_MARKER(0x800259ACu, "SLES_008.65");
    uint32 word = r_u32(a1);
    uint32 result = word & 3u;
    if (word != 0u && result == 0u) return sub_80026758(a1);
    return result;
}

uint32 sub_80023E30(void)
{
    FUNCTION_MARKER(0x80023E30u, "SLES_008.65");
    archive_cache_allocate(128u);
    loading_begin();
    sub_800170F8(1u);
    archive_cache_release();
    return sub_80024548();
}

uint32 sub_80027E54(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80027E54u, "SLES_008.65");
    w_u32(sub_80027ED8(a1), a2);
    return ob_draft_unresolved_call(0x80063FD8u, 3u, a2, 0u, 1024u);
}

uint32 sub_80027F54(void)
{
    FUNCTION_MARKER(0x80027F54u, "SLES_008.65");
    sub_80026694(0x800775F4u, 1028u, 4u);
    sub_800268E8(0x800775F4u, 0u);
    w_u16(r_u32(0x800775F4u) + 1024u, 256u);
    return 256u;
}


uint32 load_resource_tree(uint32 a1)
{
    FUNCTION_MARKER(0x80044C90u, "SLES_008.65");
    ob_draft_unresolved_call(0x8002679Cu, 2u, a1, 1u);
    sub_80044CD4(r_u32(a1));
    return ob_draft_unresolved_call(0x800267C4u, 2u, a1, 1u);
}

uint32 sub_80043B68(uint32 a1)
{
    FUNCTION_MARKER(0x80043B68u, "SLES_008.65");
    uint32 local = ob_draft_scratch_acquire(4u);
    w_u32(local, 0u);
    sub_800262CC(local, 40u);
    ob_draft_unresolved_call(0x80043BACu, 2u, r_u32(local), a1);
    uint32 result = r_u32(local);
    ob_draft_scratch_release(local);
    return result;
}

uint32 sub_800435AC(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x800435ACu, "SLES_008.65");
    uint32 local = ob_draft_scratch_acquire(4u);
    w_u32(local, 0u);
    sub_800262CC(local, 24u);
    sub_80043600(r_u32(local), a1, a2);
    uint32 result = r_u32(local);
    ob_draft_scratch_release(local);
    return result;
}

uint32 upload_sound_resource(uint32 a1)
{
    FUNCTION_MARKER(0x800121CCu, "SLES_008.65");
    uint32 bytes = ob_memory_payload_size(a1);
    const uint8 *data = xport_guest_cptr(r_u32(a1), bytes);
    uint32 value = (uint32)sound_load_sample(data, bytes, NULL, 0);
    uint32 result = sub_80026758(a1);
    w_u32(a1, 4u * value + 2u);
    return result;
}

uint32 sub_80017178(void)
{
    FUNCTION_MARKER(0x80017178u, "SLES_008.65");
    uint32 index = r_u32(0x80065FF8u);
    ob_draft_unresolved_call(0x80063FD8u, 3u, r_u32(0x80065FFCu), 172u, r_u32(0x80065FFCu + 4u * (index + 1u)));
    index = r_u32(0x80065FF8u);
    w_u32(0x80065FF8u, UINT32_MAX);
    uint32 result = r_u32(0x800117C4u);
    w_u32(0x80065FFCu + 4u * (index + 1u), 0u);
    w_u32(0x80065FFCu, result);
    return result;
}
