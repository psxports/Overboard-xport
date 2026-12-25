#include "native_heap.h"
#include "fixed_angles.h"
#include "game_camera.h"
#include "collision_slots.h"
#include "sprite_packets.h"
#include "archive_files.h"
#include "frame.h"
#include "scene_matrices.h"
#include "world_grid.h"
#include "session.h"
#include "sound.h"
#include "native_cd_toc.h"
#include "game_clock.h"
#include "psx.h"
#include "draft_signatures.h"
#include "native_runtime.h"
#include "native_timers.h"
#include <stdint.h>

/* Unverified draft bodies with unresolved adapters declared separately */



sint32 sub_80045848(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80045848u, "SLES_008.65");
    uint32 first = r_u32(a2);
    uint32 second = r_u32(a2 + 4u);
    uint32 third = r_u32(a2 + 8u);
    uint32 fourth = r_u32(a2 + 12u);
    w_u32(a1 + 36u, first);
    w_u32(a1 + 40u, second);
    w_u32(a1 + 44u, third);
    w_u32(a1 + 48u, fourth);
    w_u16(a1 + 52u, r_u16(a2 + 16u));
    return (sint32)ob_invalidate_object_matrix(a1);
}

uint32 sub_80027E90(uint32 page_index)
{
    FUNCTION_MARKER(0x80027E90u, "SLES_008.65");
    uint32 allocation = ob_draft_unresolved_call(0x80027ED8u, 1u, page_index);
    sub_80026694(allocation, 1024u, 4u);
    sub_800268E8(allocation, 0u);
    return allocation;
}

sint32 sub_80046914(sint32 a1, sint32 a2)
{
    FUNCTION_MARKER(0x80046914u, "SLES_008.65");
    /* TODO: Callee consumes original incoming a0/a1 */
    sub_80046954((uint32)a1, (uint32)a2);
    return (sint32)sub_80046AF8((uint32)a1, (uint32)a2);
}

sint32 sub_8004F288(uint32 a1)
{
    FUNCTION_MARKER(0x8004F288u, "SLES_008.65");
    sub_80043C18(a1 + 28u);
    sub_80043C18(a1 + 100u);
    return (sint32)sub_80043664(a1);
}

sint32 sub_800269D0(uint32 a1)
{
    FUNCTION_MARKER(0x800269D0u, "SLES_008.65");
    notify_resource_release(a1);
    uint32 destination = r_u32(a1 + 24u);
    uint32 result = r_u32(a1 + 28u);
    w_u32(destination, result);
    w_u16(a1 + 38u, 0u);
    return (sint32)result;
}



sint32 sub_800256CC(uint32 a1)
{
    FUNCTION_MARKER(0x800256CCu, "SLES_008.65");
    uint32 result = r_u32(a1) & 3u;
    if (result == 1u)
        return (sint32)load_resource_block(a1);
    return (sint32)result;
}

sint32 sub_80039808(sint32 a1, sint32 a2)
{
    FUNCTION_MARKER(0x80039808u, "SLES_008.65");
    ob_build_geometry_order((uint32)a1);
    return sub_8003AA8C((uint32)a2);
}

sint32 sub_80047FF0(uint32 a1)
{
    FUNCTION_MARKER(0x80047FF0u, "SLES_008.65");
    uint32 object = r_u32(a1);
    w_u32(a1 + 4u, 0xFFFFFFFFu);
    if (object != 0u)
        return (sint32)sub_80047F60(object);
    return -1;
}

sint32 sub_80045430(sint32 a1)
{
    FUNCTION_MARKER(0x80045430u, "SLES_008.65");
    sub_800454BC((uint32)a1);
    return (sint32)((uint32)a1 + 54u);
}

sint32 sub_80016220(sint32 a1)
{
    FUNCTION_MARKER(0x80016220u, "SLES_008.65");
    sub_80026694(0x80077660u, (uint32)a1 << 1, 0u);
    return (sint32)r_u32(0x80077660u);
}

sint32 sub_80045124(uint32 a1)
{
    FUNCTION_MARKER(0x80045124u, "SLES_008.65");
    uint32 cell = ob_draft_scratch_acquire(4u);
    w_u32(cell, a1);
    sub_80045094(a1);
    uint32 result = sub_800263B4(cell);
    ob_draft_scratch_release(cell);
    return (sint32)result;
}

sint32 sub_8004651C(uint32 a1)
{
    FUNCTION_MARKER(0x8004651Cu, "SLES_008.65");
    uint32 cell = ob_draft_scratch_acquire(4u);
    w_u32(cell, a1);
    sub_800464BC(a1);
    uint32 result = sub_800263B4(cell);
    ob_draft_scratch_release(cell);
    return (sint32)result;
}

void sub_80033F90(void)
{
    FUNCTION_MARKER(0x80033F90u, "SLES_008.65");
    w_u32(0x80077594u, 0u);
    w_u32(0x80077564u, 0u);
    w_u32(0x8007742Cu, 0u);
    w_u32(0x80077464u, 0u);
    w_u32(0x80077578u, 0u);
    w_u32(0x800773A8u, 0u);
}

sint32 sub_80045284(sint32 a1, sint32 a2)
{
    FUNCTION_MARKER(0x80045284u, "SLES_008.65");
    return (sint32)sub_80043AB0((uint32)a1 + 144u, (uint32)a2);
}

void sub_80059128(sint32 a1, sint32 a2, sint32 a3)
{
    FUNCTION_MARKER(0x80059128u, "SLES_008.65");
    w_u32(0x8008CEC0u, (uint32)a1);
    w_u32(0x80086B6Cu, (uint32)a2);
    w_u32(0x8008CEB8u, (uint32)a3);
}

void nullsub_25(void)
{
    FUNCTION_MARKER(0x80043CD4u, "SLES_008.65");
    return;
}

sint32 sub_800169D0(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x800169D0u, "SLES_008.65");
    uint32 cursor = a2 + r_u32(a2 + 20u);
    sint32 result = (sint32)r_u32(a2 + 20u);
    uint32 count = 0u;
    if (r_u16(a2 + 4u) != 0u)
    {
        do
        {
            uint32 red = r_u8(cursor++);
            ++count;
            uint32 packed = (red + 4u) >> 3;
            w_u16(a1, packed);
            uint32 green = r_u8(cursor++);
            packed |= 32u * ((green + 4u) >> 3);
            w_u16(a1, packed);
            uint32 blue = r_u8(cursor++);
            w_u16(a1, packed | (((blue + 4u) >> 3) << 10));
            result = r_u16(a2 + 4u);
            a1 += 2u;
        } while (count != (uint32)result);
    }
    return result;
}

sint32 sub_80023A10(void)
{
    FUNCTION_MARKER(0x80023A10u, "SLES_008.65");
    archive_cache_default();
    ob_draft_unresolved_call(0x80055FD8u, 2u, 0u, 0x80089B90u);
    install_resource_directory(COUNTDOWN_DIRECTORY);
    sub_800256CC(0x800769C0u);
    archive_cache_release();
    sub_80016FC4(0x800769C4u);
    countdown_centiseconds = 500u;
    /* Deliver the hardware timer callback while the original countdown waits */
    while ((sint32)countdown_centiseconds > 0 && !xport_isquit())
    {
        ob_native_pump();
    }
    return (sint32)sub_800259AC(0x800769C4u);
}


sint32 sub_800465E8(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x800465E8u, "SLES_008.65");
    uint32 larger = a1;
    uint32 smaller = a2;
    if (r_s32(a2 + 24u) >= r_s32(a1 + 24u))
    {
        larger = a2;
        smaller = a1;
    }
    uint32 record = r_u32(r_u32(0x80077148u) + 4u * r_u32(larger + 24u));
    record += 8u * r_u32(smaller + 24u);
    uint32 previous_flags = r_u32(record);
    w_u32(record + 4u, 0x7FFFFFFFu);
    w_u32(record, 128u);
    return (sint32)sub_80047450(larger, smaller, record, previous_flags);
}


sint32 sub_8004F074(sint32 a1, sint32 a2, sint32 a3)
{
    FUNCTION_MARKER(0x8004F074u, "SLES_008.65");
    uint32 cell = ob_draft_scratch_acquire(4u);
    w_u32(cell, 0u);
    sub_800262CC(cell, 236);
    sub_8004F0D8(r_u32(cell), (uint32)a1, (uint32)a2, (uint32)a3);
    uint32 result = r_u32(cell);
    ob_draft_scratch_release(cell);
    return (sint32)result;
}

uint32 sub_80043600(uint32 a1, sint32 a2, sint32 a3)
{
    FUNCTION_MARKER(0x80043600u, "SLES_008.65");
    sub_80043CDC(a1, (uint32)a3);
    w_u32(a1, 0x800770F8u);
    w_u32(a1 + 12u, 0u);
    w_u32(a1 + 16u, 0u);
    w_u32(a1 + 20u, 0u);
    if (a2 != 0)
        sub_800436D4((uint32)a2, a1);
    return a1;
}

sint32 sub_800260F8(void)
{
    FUNCTION_MARKER(0x800260F8u, "SLES_008.65");
    sub_80026694(0x800770B8u, 0x2000u, 4u);
    sub_800268E8(0x800770B8u, 0u);
    sub_80027CD0(RESOURCE_POOL);
    create_resource_type(RESOURCE_POOL);
    return (sint32)register_resource_release(RESOURCE_POOL, ob_unbind_pool_head);
}

sint32 sub_800437C4(uint32 a1, sint32 a2)
{
    FUNCTION_MARKER(0x800437C4u, "SLES_008.65");
    uint32 node = r_u32(a1 + 20u);
    while (node != 0u)
    {
        uint32 result = sub_8004389C(node, (uint32)a2);
        if (result != 0u)
            return (sint32)result;
        node = r_u32(node + 16u);
    }
    return 0;
}

sint32 sub_8004F004(sint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x8004F004u, "SLES_008.65");
    sint32 sign = ((uint32)a1 & 8u) != 0u ? -1 : 1;
    w_u16(a2, ((uint32)a1 & 1u) != 0u ? (uint32)sign : 0u);
    w_u16(a2 + 2u, ((uint32)a1 & 2u) != 0u ? (uint32)sign : 0u);
    w_u16(a2 + 4u, ((uint32)a1 & 4u) != 0u ? (uint32)-sign : 0u);
    return -sign;
}

uint32 sub_8002F9C4(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x8002F9C4u, "SLES_008.65");
    uint32 first = r_u32(a2);
    uint32 second = r_u32(a2 + 4u);
    uint32 third = r_u32(a2 + 8u);
    uint32 fourth = r_u32(a2 + 12u);
    w_u32(a1, first);
    w_u32(a1 + 4u, second);
    w_u32(a1 + 8u, third);
    w_u32(a1 + 12u, fourth);
    w_u16(a1 + 16u, r_u16(a2 + 16u));
    uint32 result = (r_u32(a1 + 48u) & 0xFFFFFFE0u) | 2u;
    w_u32(a1 + 48u, result);
    return result;
}

sint32 sub_8004F2C4(uint32 a1, sint32 a2)
{
    FUNCTION_MARKER(0x8004F2C4u, "SLES_008.65");
    if (a2 != 0)
    {
        uint32 result = r_u32(a1 + 208u) | 8u;
        w_u32(a1 + 208u, result);
        return (sint32)result;
    }
    uint32 effect = r_u32(a1 + 100u);
    w_u32(a1 + 208u, r_u32(a1 + 208u) & ~8u);
    if (effect != 0u)
        /* TODO Existing binding requires unavailable guest stack carrier */
        return (sint32)ob_draft_unresolved_call(0x80045F20u, 1u, a1 + 100u);
    return -9;
}

sint32 sub_80024548(void)
{
    FUNCTION_MARKER(0x80024548u, "SLES_008.65");
    w_u8(0x8008AE6Cu, 12u);
    w_u8(0x8008AE6Du, 6u);
    w_u8(0x8008AE6Eu, 1u);
    show_debug_info = 0;
    w_u32(0x8006C134u, 0u);
    w_u32(0x8006C138u, 0u);
    w_u32(0x8006C13Cu, 0u);
    game_camera.index = 0u;
    ob_draft_unresolved_call(0x8009450Cu, 2u, 0u, 0u);
    ob_draft_unresolved_call(0x80093D00u, 1u, game_camera.index);
    w_u32(0x800C8390u, 1u);
    w_u32(0x800C8488u, 0u);
    w_u16(0x80089B24u, 0u);
    w_u32(0x80084444u, 0u);
    ob_draft_unresolved_call(0x80055FD8u, 2u, 0u, r_u32(0x80089900u));
    cd_init();
    ob_draft_unresolved_call(0x80095494u, 0u);
    sub_8004B6AC();
    nullsub_25();
    ob_draft_unresolved_call(0x800A5520u, 0u);
    ob_draft_unresolved_call(0x800170B8u, 0u);
    ob_draft_unresolved_call(0x8004F064u, 0u);
    return (sint32)initialize_collision_slots(LEVEL_COLLISION_SLOTS);
}

void sub_80034234(void)
{
    FUNCTION_MARKER(0x80034234u, "SLES_008.65");
    uint32 node = r_u32(0x80077594u);
    while (node != 0u)
    {
        sint32 type = r_s16(node + 4u);
        if (type == 0)
            sub_800342F0(r_u32(node + 8u));
        else if (type == 1 || type == 2)
            sub_80034430(r_u32(node + 8u));
        else if (type == 3)
            ob_draft_unresolved_call(0x80034500u, 1u, r_u32(node + 8u));
        node = r_u32(node);
    }
}


sint32 sub_8002CEB0(uint32 a1)
{
    FUNCTION_MARKER(0x8002CEB0u, "SLES_008.65");
    uint32 packet = r_u32(0x8007741Cu);
    w_u32(packet + 8u, a1);
    w_u32(packet + 12u, a1 + 40u);
    SetDefDrawEnv(&frame_buffers[0].draw, (sint32)r_u32(a1 + 48u),
        (sint32)((uint32)frame_buffers[1].display.disp.y + r_u32(a1 + 52u)),
        (sint32)r_u32(a1 + 64u), (sint32)r_u32(a1 + 68u));
    ob_native_pump();
    SetDefDrawEnv(&frame_buffers[1].draw, (sint32)r_u32(a1 + 48u),
        (sint32)((uint32)frame_buffers[0].display.disp.y + r_u32(a1 + 52u)),
        (sint32)r_u32(a1 + 64u), (sint32)r_u32(a1 + 68u));
    ob_native_pump();
    return (sint32)(frame_buffers[1].order_table_dma - 112u);
}

sint32 sub_8004E310(uint32 a1, sint32 a2)
{
    FUNCTION_MARKER(0x8004E310u, "SLES_008.65");
    uint32 input = r_u32(a1 + 32u);
    ob_draft_unresolved_call(0x8005F398u, 1u, (uint32)a2);
    ob_draft_unresolved_call(0x8005F428u, 1u, 0x8007FE08u);
    sint32 result = mesh_state.vertex_count;
    uint32 output = r_u32(0x80077574u);
    uint32 index = 0u;
    if (result != 0)
    {
        do
        {
            xport_gte_write_data(0u, r_u32(input));
            xport_gte_write_data(1u, r_u32(input + 4u));
            xport_gte_execute(0x480012u);
            uint32 mac1 = xport_gte_read_data(25u);
            uint32 mac2 = xport_gte_read_data(26u);
            w_u16(output + 8u, mac1);
            uint32 mac3 = xport_gte_read_data(27u);
            w_u16(output + 10u, mac2);
            w_u16(output + 12u, mac3);
            input += 8u;
            uint32 count = mesh_state.vertex_count;
            ++index;
            result = (sint32)index < (sint32)count;
            output += 24u;
        }
        while (result != 0);
    }
    return result;
}


sint32 sub_80045094(uint32 a1)
{
    FUNCTION_MARKER(0x80045094u, "SLES_008.65");
    uint32 child;
    while ((child = r_u32(a1 + 32u)) != 0u)
    {
        if (r_u32(child + 12u) == a1)
            sub_80045124(child);
        else
            ob_draft_unresolved_call(0x80045D0Cu, 1u, child);
    }
    ob_clear_owner_references(a1 + 144u);
    if (r_u32(a1 + 24u) != 0u)
        sub_8004514C(a1);
    w_u32(a1 + 8u, 0u);
    return (sint32)sub_80043664(a1);
}

sint32 sub_8004E584(uint32 a1, sint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x8004E584u, "SLES_008.65");
    sub_80043600(a1, a2, r_s32(a3));
    w_u32(a1, 0x800771A0u);
    uint32 selector = r_u32(a3 + 4u);
    uint32 component = selector != 0u ? sub_80043824(r_u32(a1 + 12u), 0x80077104u, selector)
        : sub_8004378C(r_u32(a1 + 12u), 0x80077104u);
    w_u32(a1 + 24u, component);
    return (sint32)sub_8004A2EC(a1);
}


sint32 sub_8002FE50(sint32 a1, uint32 a2, sint32 a3)
{
    FUNCTION_MARKER(0x8002FE50u, "SLES_008.65");
    uint32 flags = r_u32(a2 + 48u);
    if ((flags & 2u) == 0u)
    {
        set_geometry_rotation(a2, geometry_angles(a2));
        ob_native_pump();
    }
    return (sint32)sub_8002FED4((uint32)a1, a2, (uint32)a3);
}

sint32 sub_8004795C(uint32 a1)
{
    FUNCTION_MARKER(0x8004795Cu, "SLES_008.65");
    sint32 count = r_s32(a1 + 24u);
    w_u32(a1 + 196u, 0x7FFFFFFFu);
    uint32 table = r_u32(0x80077148u);
    w_u32(a1 + 200u, 0xFFFFFFFFu);
    uint32 result = table + 4u * (uint32)count;
    uint32 entry = r_u32(result);
    for (sint32 index = 0; index < count; ++index)
    {
        if ((r_u32(entry) & 0x8000u) == 0u)
        {
            sint32 distance = r_s32(entry + 4u);
            if (distance < r_s32(a1 + 196u))
            {
                w_u32(a1 + 200u, (uint32)index);
                w_u32(a1 + 196u, (uint32)distance);
            }
        }
        entry += 8u;
        result = index + 1 < count;
    }
    return (sint32)result;
}

sint32 sub_80044CD4(uint32 a1)
{
    FUNCTION_MARKER(0x80044CD4u, "SLES_008.65");
    uint32 resource = r_u32(a1 + 12u);
    if (resource != 0u)
        sub_800256CC(resource);
    sint32 count = r_s32(a1 + 4u);
    uint32 next = a1 + 20u;
    for (sint32 index = 0; index < count; ++index)
        next = (uint32)sub_80044CD4(next);
    return (sint32)next;
}

uint32 sub_800491B0(uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    FUNCTION_MARKER(0x800491B0u, "SLES_008.65");
    uint32 flags = r_u32(a4);
    uint32 packet = r_u32(0x800770F4u);
    uint32 shape = flags & 3u;
    uint32 command = flags & 0xF8u;
    if (shape != 1u && shape != 2u)
        return 128u;
    if (command != 8u && command != 16u && command != 32u && !(shape == 2u && command == 64u))
        return 128u;
    /* TODO: Common pair-store helper must preserve the fifth packet argument */
    ob_draft_unresolved_call(0x80048978u, 5u, a1, a2, a3, a4, packet);
    if (shape == 1u)
    {
        if (command == 8u)
            return ob_draft_unresolved_call(0x80049318u, 1u, packet);
        if (command == 32u)
            return sub_800493F8(packet);
        return sub_8004954C(packet);
    }
    if (command == 8u)
        return sub_800496D8(packet);
    if (command == 32u)
        return ob_draft_unresolved_call(0x800499C0u, 1u, packet);
    if (command == 16u)
        return sub_80049A10(packet);
    return ob_draft_unresolved_call(0x80049CECu, 1u, packet);
}
