#include "native_runtime.h"
#include "actor_slots.h"
#include "psx.h"
#include "draft_signatures.h"
#include "game_signatures.h"

ACTOR_SLOT actor_slots[ACTOR_SLOT_COUNT];

ACTOR_SLOT *actor_slot_at(uint32 index)
{
    XASSERT(index < ACTOR_SLOT_COUNT);
    if (index >= ACTOR_SLOT_COUNT)
        ob_native_missing(0x800CBA00u, ACTOR_SLOT_COUNT, index);
    return &actor_slots[index];
}

ACTOR_SEQUENCE actor_sequence = {.next_slot_serial = 1};

uint32 actor_slot_create(uint32 descriptor, uint32 owner)
{
    FUNCTION_MARKER(0x800A0930u, "GAME.BIN");
    uint32 slot = actor_slot_find_free();
    ob_native_pump();
    actor_sequence.last_slot = (sint16)slot;
    if (slot == 0xFFFFFFFFu)
        return slot;

    uint32 record = 0x800CBA00u + 104u * slot;
    w_u32(record + 96u, r_u32(descriptor + 12u));
    /* Selector 3 reads an unwritten original local; native objects use zero scale */
    static const uint32 scales[4] = {64, 96, 128, 0};
    uint32 selector = (r_u8(descriptor + 24u) >> 4) & 3u;
    uint32 size = ob_draft_unresolved_call(0x800901A8u, 1u,
        r_u32(descriptor + 12u)) & 0xFFFFu;
    uint32 scale = scales[selector];
    uint32 product = scale * size;
    if ((sint32)product < 0)
        product += 63u;
    actor_slot_at(slot)->health = (uint16)((sint32)product >> 6);

    ob_draft_unresolved_call(0x800C0FA8u, 2u, record + 4u, descriptor);
    ob_draft_unresolved_call(0x800C0FA8u, 2u, record + 32u, descriptor);
    w_u32(record + 80u, 0u);
    w_u32(record + 84u, 0u);
    w_u32(record + 60u, r_u32(descriptor));
    uint32 coordinate = r_u32(descriptor + 8u);
    w_u8(record + 93u, 0u);
    w_u32(record + 64u, coordinate);
    if ((ob_draft_unresolved_call(0x800A0D10u, 1u, descriptor) & 1u) != 0u)
        w_u8(record + 92u, 1u);
    else
    {
        w_u8(record + 92u, 2u);
        ob_draft_unresolved_call(0x800AEF70u, 1u, record);
    }

    uint32 serial = actor_sequence.next_slot_serial;
    w_u16(record + 88u, 0xFFFFu);
    w_u32(record, owner);
    actor_sequence.next_slot_serial = (uint16)(serial + 1u);
    w_u16(record + 68u, serial);
    if (((serial + 1u) & 0xFFFFu) == 0u)
        actor_sequence.next_slot_serial = 1;
    return slot;
}

uint32 actor_slot_clear(uint32 record)
{
    FUNCTION_MARKER(0x800A0B38u, "GAME.BIN");
    w_u32(record + 100u, 16u);
    w_u32(record + 96u, 0u);
    w_u32(record + 80u, 0u);
    w_u16(record + 88u, 0xFFFFu);
    w_u16(record + 68u, 0u);
    w_u32(record + 76u, 0u);
    w_u32(record + 16u, 0u);
    w_u16(record + 26u, 0xFFFFu);
    w_u32(record + 44u, 0u);
    w_u16(record + 54u, 0xFFFFu);
    return 0xFFFFu;
}

uint32 actor_slots_clear(void)
{
    FUNCTION_MARKER(0x800A0BE8u, "GAME.BIN");
    uint32 record = 0x800CBA00u;
    for (uint32 index = 0u; index < ACTOR_SLOT_COUNT; ++index)
    {
        actor_slot_clear(record);
        ob_native_pump();
        record += 104u;
    }
    return 0u;
}
