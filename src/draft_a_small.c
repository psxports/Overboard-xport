#include "native_heap.h"
#include "scene_matrices.h"
#include "collision_slots.h"
#include "frame.h"
#include "session.h"
#include "sound.h"
#include "draft_signatures.h"
#include "native_timers.h"
#include "psx.h"

/* Unverified draft bodies */
uint32 sub_80026734(uint32 a1, uint32 requested_size)
{
    FUNCTION_MARKER(0x80026734u, "SLES_008.65");
    return ob_draft_unresolved_call(0x80027274u, 2u, r_u32(a1) - 40u, requested_size);
}

uint32 sub_80026898(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80026898u, "SLES_008.65");
    uint32 payload = r_u32(a1);
    w_u16(payload - 2u, a2);
    return notify_resource_load(payload - 40u);
}

uint32 sub_800268E8(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x800268E8u, "SLES_008.65");
    uint32 payload = r_u32(a1);
    /* TODO Bind the SDK memory fill adapter */
    return ob_draft_unresolved_call(0x80063FD8u, 3u, payload, a2 & 255u,
        r_u32(payload - 24u) - r_u32(payload - 20u));
}

uint32 sub_80026758(uint32 a1)
{
    FUNCTION_MARKER(0x80026758u, "SLES_008.65");
    uint32 block = r_u32(a1) - 40u;
    sub_800269D0(block);
    /* TODO Bind helpers outside the chosen translation set */
    ob_draft_unresolved_call(0x80027978u, 1u, block);
    return ob_draft_unresolved_call(0x80027154u, 1u, block);
}


void nullsub_18(void)
{
    FUNCTION_MARKER(0x8001B058u, "SLES_008.65");
}

void sub_8005F468(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x8005F468u, "SLES_008.65");
    xport_gte_write_control(24u, a1 << 16);
    xport_gte_write_control(25u, a2 << 16);
}

void sub_800558F4(void)
{
    FUNCTION_MARKER(0x800558F4u, "SLES_008.65");
    xport_bios_exit_critical();
    ob_native_timers_critical(1u);
}

uint32 sub_80045490(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x80045490u, "SLES_008.65");
    /* Ignored return needs no original incoming result carrier */
    ob_advance_object(object, time, 0u);
    return object + 80u;
}

uint32 sub_8004E614(uint32 a1)
{
    FUNCTION_MARKER(0x8004E614u, "SLES_008.65");
    sub_8004A410(a1);
    /* TODO Bind helper outside the chosen translation set */
    return ob_draft_unresolved_call(0x80043664u, 1u, a1);
}

uint32 sub_800257CC(uint32 a1)
{
    FUNCTION_MARKER(0x800257CCu, "SLES_008.65");
    if ((r_u32(a1) & 3u) == 1u)
    {
        load_resource_block(a1);
        if ((r_u32(a1) & 3u) == 0u)
        {
            uint32 refs = r_u32(a1) - 6u;
            w_u16(refs, r_u16(refs) + 1u);
        }
    }
    return r_u32(a1);
}

uint32 sub_80025700(uint32 a1)
{
    FUNCTION_MARKER(0x80025700u, "SLES_008.65");
    uint32 handle = sub_80027DF8(a1 & 65535u);
    if ((r_u32(handle) & 3u) != 0u) return sub_800257CC(handle);
    uint32 refs = r_u32(handle) - 6u;
    w_u16(refs, r_u16(refs) + 1u);
    return r_u32(handle);
}

uint32 sub_800480A8(uint32 a1)
{
    FUNCTION_MARKER(0x800480A8u, "SLES_008.65");
    sint32 maximum = r_s32(a1 + 76u);
    if (maximum < r_s32(a1 + 80u)) maximum = r_s32(a1 + 80u);
    if (r_s32(a1 + 72u) > maximum) maximum = r_s32(a1 + 72u);
    if (maximum >= 0) return sub_80048124(a1);
    uint32 result = r_u32(a1 + 20u);
    uint32 flags = r_u32(result);
    w_u32(result + 4u, r_u32(a1));
    w_u32(result, flags | 0x8000u);
    return result;
}

uint32 sub_80045204(uint32 a1)
{
    FUNCTION_MARKER(0x80045204u, "SLES_008.65");
    uint32 cursor = r_u32(a1 + 144u);
    uint32 result = r_u32(cursor);
    while (result != 0u)
    {
        uint32 object = r_u32(cursor + 20u);
        if (object != 0u)
        {
            /* TODO Resolve the guest callback target */
            ob_draft_unresolved_call(r_u32(cursor + 36u), 3u, object,
                r_u32(cursor + 32u), r_u32(a1 + 72u));
        }
        cursor = r_u32(cursor);
        result = r_u32(cursor);
    }
    return result;
}

uint32 sub_800486E4(uint32 a1)
{
    FUNCTION_MARKER(0x800486E4u, "SLES_008.65");
    uint32 contact = r_u32(a1 + 20u);
    w_u32(contact, r_u32(contact) | 0x8000u);
    uint32 result;
    if (r_s32(a1 + 72u) < 0 && r_s32(a1 + 76u) < 0 && r_s32(a1 + 80u) < 0)
    {
        if ((r_u32(a1 + 60u) | r_u32(a1 + 64u) | r_u32(a1 + 68u)) != 0u)
        {
            /* TODO Bind the existing collision normalization stack adapter */
            ob_draft_unresolved_call(0x80048B60u, 1u, a1);
            sub_80048BF4(a1);
            result = r_u32(a1 + 108u);
        }
        else result = 2147483393u;
    }
    else result = r_u32(a1);
    w_u32(contact + 4u, result);
    return result;
}

uint32 sub_80046BE8(uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    FUNCTION_MARKER(0x80046BE8u, "SLES_008.65");
    if (((r_u32(a1 + 136u) & r_u32(a2 + 172u)) != 0u ||
        (r_u32(a2 + 136u) & r_u32(a1 + 172u)) != 0u) &&
        (r_u32(a1 + 28u) | r_u32(a2 + 28u)) == 0u)
    {
        w_u32(a3, 8u);
        uint32 flags = 9u;
        if ((r_u32(a1 + 136u) & r_u32(a2 + 140u)) == 0u &&
            (r_u32(a2 + 136u) & r_u32(a1 + 140u)) == 0u) flags = 10u;
        w_u32(a3, flags);
        return sub_800477B8(a1, a2, a4, a3);
    }
    w_u32(a3, 128u);
    w_u32(a3 + 4u, 0x7FFFFFFFu);
    return 128u;
}

uint32 sub_8004F478(uint32 object, uint32 unused, uint32 mode)
{
    FUNCTION_MARKER(0x8004F478u, "SLES_008.65");
    uint32 collision;
    if (r_u32(object + 152u) == mode)
        return sub_8004F758(object, mode);
    collision = sub_8004F610(object, mode);
    w_u32(object + 156u, 0x7FFFFF01u);
    w_u32(object + 160u, 0x7FFFFF01u);
    w_u32(object + 152u, mode);
    ob_draft_unresolved_call(0x8004F354u, 1u, object);
    w_u32(object + 208u, r_u32(object + 208u) & 0x7FFFFFFFu);
    return sub_8004F51C(object, collision, mode);
}

uint32 sub_8004CE64(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x8004CE64u, "SLES_008.65");
    uint32 count = 0u, mask = (a2 | 0x90u) & 65535u;
    for (uint32 cursor = a1; cursor != 0u; cursor = r_u32(cursor + 32u))
    {
        if ((r_u16(cursor + 38u) & mask) == 0u)
        {
            uint32 flags = r_u16(cursor + 38u);
            gpu_packets.order_slot = r_u8(cursor + 54u);
            ++count;
            sub_800442F0(r_u32(cursor + 24u), r_u8(cursor + 55u) != 0u ? 0x4800u : 0u,
                (flags & 2u) == 0u);
            flags = r_u16(cursor + 38u);
            w_u8(cursor + 55u, 0u);
            w_u16(cursor + 38u, flags | 0x80u);
        }
    }
    return count;
}

uint32 sub_80047140(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80047140u, "SLES_008.65");
    if (r_u32(a1 + 180u) != 0u) sub_8004719C(a1, a2);
    uint32 result = r_u32(a1 + 184u);
    if (result != 0u) return sub_8004735C(a1, a2);
    return result;
}

uint32 sub_80046544(uint32 a1)
{
    FUNCTION_MARKER(0x80046544u, "SLES_008.65");
    uint32 count = r_u32(a1 + 28u);
    if (count == 0u)
    {
        sub_80046CAC(a1);
        sub_80045284(r_u32(a1 + 32u), a1 + 36u);
        count = r_u32(a1 + 28u);
    }
    w_u32(a1 + 28u, count + 1u);
    return count + 1u;
}

uint32 sub_800464BC(uint32 a1)
{
    FUNCTION_MARKER(0x800464BCu, "SLES_008.65");
    /* TODO Bind helpers outside the chosen translation set */
    ob_draft_unresolved_call(0x80043C18u, 1u, a1 + 36u);
    if (r_u32(a1 + 28u) == 0u) sub_80046CAC(a1);
    free_collision_slot(r_u32(a1 + 24u));
    ob_draft_unresolved_call(0x80043C18u, 1u, a1 + 204u);
    return ob_draft_unresolved_call(0x80043664u, 1u, a1);
}


uint32 sub_80027ED8(uint32 a1)
{
    FUNCTION_MARKER(0x80027ED8u, "SLES_008.65");
    uint32 slot = r_u32(0x800775F4u) + a1 * 4u;
    sub_80026694(slot, 40u, 4u);
    uint32 result = r_u32(slot);
    sub_800268E8(slot, 0u);
    w_u16(result + 4u, a1 != 0u ? 256u : 255u);
    if (a1 == 0u) w_u8(result + 6u, 128u);
    return result;
}

uint32 sub_80027CD0(uint32 a1)
{
    FUNCTION_MARKER(0x80027CD0u, "SLES_008.65");
    uint32 high = (a1 >> 8) & 255u, low = a1 & 255u;
    uint32 page = r_u32(r_u32(0x800775F4u) + high * 4u);
    if (page == 0u) page = sub_80027E90(high);
    uint32 mask = 128u >> (low & 7u), bit_address = page + (low >> 3) + 6u;
    if ((r_u8(bit_address) & mask) != 0u) return 0u;
    w_u16(page + 4u, r_u16(page + 4u) - 1u);
    w_u8(bit_address, r_u8(bit_address) | mask);
    w_u32(r_u32(page) + low * 4u, 0u);
    return 0xFFFFFFFFu;
}

uint32 sub_80026694(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x80026694u, "SLES_008.65");
    uint32 block;
    if ((a3 & 1u) != 0u) block = sub_80026D30(a2, r_u32(0x80077228u));
    else block = sub_80026F48(a2);
    if (block != 0u) return sub_80026984(block, a1, a3 & 255u);
    /* TODO Preserve the null helper's incoming result carrier */
    return ob_draft_unresolved_call(0x800279CCu, 0u);
}
