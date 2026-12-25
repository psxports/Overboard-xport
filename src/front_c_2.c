#include "sound.h"
#include "native_cd_toc.h"
#include "session.h"
#include "frame.h"
#include "psx.h"
#include "front_signatures.h"
#include "native_runtime.h"
#include <stdint.h>

/* Unverified FRONT draft */
/* TODO: Main cleanup aliases still require obsolete guest SP context; pass actual object only */

static void front_c_solid_quad(uint32 x, uint32 y, uint32 width, uint32 height)
{
    ob_append_solid_quad(x, y, width, height, 196u, 196u, 196u, 1u);
}

uint32 arena_options_menu(void)
{
    FUNCTION_MARKER(0x80099AF4u, "FRONT.BIN");
    enum { RULES, ARENA, WEAPONS };
    uint32 page = RULES;
    uint32 row = 0;
    uint32 weapon_row = 0;
    uint32 result;
    uint32 done = 0;
    ob_clear_button_edges();
    do
    {
        while (frame_pending)
        {
            ob_native_pump();
        }
        ob_draft_unresolved_call(0x8005C504u, 1u, 0u);
        pending_frame = drawing_frame;
        ob_switch_frame_buffer();
        frame_pending = 1;
        ob_snapshot_controller_flags();
        sub_8002D25C(0x8008CED0u, 0x80086B70u);
        music_update();
        update_sound_voices();
        front_c_solid_quad(40u, 36u, 132u, 176u);
        if (ob_front_800947EC(12))
        {
            if (page == RULES)
                done = 1;
            else
            {
                page = RULES;
                ob_clear_button_edges();
            }
        }
        else if (page == ARENA)
        {
            if (ob_front_800947EC(7))
                arena_options.arena = arena_options.arena ? arena_options.arena - 1 : 9;
            else if (ob_front_800947EC(5))
                arena_options.arena = arena_options.arena == 9 ? 0 : arena_options.arena + 1;
        }
        else if (page == WEAPONS)
        {
            if (ob_front_800947EC(4))
                weapon_row = weapon_row ? weapon_row - 1 : 2;
            else if (ob_front_800947EC(6))
                weapon_row = weapon_row < 2 ? weapon_row + 1 : 0;
            else if (ob_front_800947EC(7))
            {
                if (weapon_row == 0)
                    arena_weapon = arena_weapon ? arena_weapon - 1 : 7;
                else if (weapon_row == 1)
                {
                    uint8 *level = &arena_options.weapon_level[arena_weapon];
                    *level = *level ? *level - 1 : 5;
                }
                else
                {
                    uint16 *ammo = &arena_options.ammo[ob_front_8009B4E4(arena_weapon)];
                    if ((sint16)*ammo > 0)
                        *ammo -= *ammo == 999 ? 49 : 50;
                }
            }
            else if (ob_front_800947EC(5))
            {
                if (weapon_row == 0)
                    arena_weapon = arena_weapon == 7 ? 0 : arena_weapon + 1;
                else if (weapon_row == 1)
                {
                    uint8 *level = &arena_options.weapon_level[arena_weapon];
                    *level = *level == 5 ? 0 : *level + 1;
                }
                else
                {
                    uint16 *ammo = &arena_options.ammo[ob_front_8009B4E4(arena_weapon)];
                    if ((sint16)*ammo < 999)
                    {
                        *ammo += 50;
                        if ((sint16)*ammo >= 1000)
                            *ammo = 999;
                    }
                }
            }
        }
        else if (ob_front_800947EC(4))
            row = row ? row - 1 : 5;
        else if (ob_front_800947EC(6))
            row = row < 5 ? row + 1 : 0;
        else if (ob_front_800947EC(14))
        {
            if (row >= 4)
            {
                page = row == 4 ? ARENA : WEAPONS;
                weapon_row = 0;
                ob_clear_button_edges();
            }
        }
        else if (ob_front_800947EC(7))
        {
            switch (row)
            {
            case 0: arena_options.wins = arena_options.wins == 1 ? 9 : arena_options.wins - 1; break;
            case 1: arena_options.timer = arena_options.timer ? arena_options.timer - 1 : 7; break;
            case 2: if (arena_options.survival == 1) arena_options.survival = 0; break;
            case 3: if (arena_options.overlays == 1) arena_options.overlays = 0; break;
            }
        }
        else if (ob_front_800947EC(5))
        {
            switch (row)
            {
            case 0: arena_options.wins = arena_options.wins == 9 ? 1 : arena_options.wins + 1; break;
            case 1: arena_options.timer = arena_options.timer == 7 ? 0 : arena_options.timer + 1; break;
            case 2: if (!arena_options.survival) arena_options.survival = 1; break;
            case 3: if (!arena_options.overlays) arena_options.overlays = 1; break;
            }
        }
        ob_front_8009A248(page, row, weapon_row);
        uint32 panel;
        if (page == ARENA)
            panel = r_u32(0x8009C728u);
        else if (page == WEAPONS)
            panel = r_u32(0x8009C7BCu);
        else
            panel = row < 4 ? r_u32(0x8009C600u) : r_u32(0x8009C694u);
        result = ob_front_80093E70(panel);
    }
    while (!done);
    return result;
}


uint32 ob_front_80091920(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80091920u, "FRONT.BIN");
  sint32 v2;
  sint32 result;
  sint32 v4;
  sint32 v5;
  sint32 v6;
  if ((r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(12)))) != a2))
  {
    v4 = r_u32((uint32)((sint32)((uint32)(a2) + (uint32)(8))));
    if ((v4 == 1))
    {
      sub_80021460((sint32)(0u - (uint32)(2147044300)), 0, 0, 32, 0x20u, 0xf4u, 0x24u, 0u);
      v5 = (sint32)(0u - (uint32)(2147044296));
      v6 = 16;
    }
    else
    {
      result = 2;
      if ((((sint32)(v4) < (sint32)(2)) || (v4 != 2)))
        return result;
      sub_80021460((sint32)(0u - (uint32)(2147044300)), 0, 0, 32, 0x40u, 0x114u, 0x18u, 0u);
      sub_80021460((sint32)(0u - (uint32)(2147044296)), 0, 0, 16, 0x40u, 0x134u, 0x18u, 0u);
      sub_80021460((sint32)(0u - (uint32)(2147044324)), 0, 0, 32, 0x20u, 0x154u, 0x38u, 0u);
      sub_80021460((sint32)(0u - (uint32)(2147044320)), 0, 0, 32, 0x20u, 0x12cu, 0x58u, 0u);
      sub_80021460((sint32)(0u - (uint32)(2147044316)), 0, 0, 32, 0x20u, 0x14cu, 0x58u, 0u);
      v5 = (sint32)(0u - (uint32)(2147044312));
      v6 = 32;
    }
    return sub_80021460(v5, 0, 0, v6, 0x10u, 0x13eu, 0x78u, 0u);
  }
  v2 = r_u32((uint32)((sint32)((uint32)(a2) + (uint32)(8))));
  result = ((sint32)(v2) < (sint32)(2));
  if ((v2 == 1))
  {
    sub_80021460((sint32)(0u - (uint32)(2147044292)), 0, 0, 32, 0x20u, 0xf4u, 0x24u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044288)), 0, 0, 32, 0x40u, 0x114u, 0x18u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044284)), 0, 0, 32, 0x40u, 0x134u, 0x18u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044280)), 0, 0, 16, 0x20u, 0x154u, 0x38u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044276)), 0, 0, 32, 0x20u, 0x12cu, 0x58u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044272)), 0, 0, 32, 0x20u, 0x14cu, 0x58u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044268)), 0, 0, 32, 0x10u, 0x13eu, 0x78u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044308)), 0, 0, 32, 0x40u, 0x137u, 0x16u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044304)), 0, 0, 16, 0x40u, 0x157u, 0x16u, 0u);
    return ob_front_8008E65C(20, (sint32)(0x8008d1b4u), (sint32)(0x8008d1c8u));
  }
  else
    if (((sint32)(v2) >= (sint32)(2)))
  {
    result = 2;
    if ((v2 == 2))
    {
      sub_80021460((sint32)(0u - (uint32)(2147044292)), 0, 0, 32, 0x20u, 0xf4u, 0x24u, 0u);
      sub_80021460((sint32)(0u - (uint32)(2147044288)), 0, 0, 32, 0x40u, 0x114u, 0x18u, 0u);
      sub_80021460((sint32)(0u - (uint32)(2147044284)), 0, 0, 32, 0x40u, 0x134u, 0x18u, 0u);
      sub_80021460((sint32)(0u - (uint32)(2147044280)), 0, 0, 16, 0x20u, 0x154u, 0x38u, 0u);
      sub_80021460((sint32)(0u - (uint32)(2147044276)), 0, 0, 32, 0x20u, 0x12cu, 0x58u, 0u);
      sub_80021460((sint32)(0u - (uint32)(2147044272)), 0, 0, 32, 0x20u, 0x14cu, 0x58u, 0u);
      sub_80021460((sint32)(0u - (uint32)(2147044268)), 0, 0, 32, 0x10u, 0x13eu, 0x78u, 0u);
      sub_80021460((sint32)(0u - (uint32)(2147044308)), 0, 0, 32, 0x40u, 0x137u, 0x16u, 0u);
      sub_80021460((sint32)(0u - (uint32)(2147044304)), 0, 0, 16, 0x40u, 0x157u, 0x16u, 0u);
      sub_80021460((sint32)(0u - (uint32)(2147044340)), 0, 0, 32, 0x40u, 0xf4u, 0x1cu, 0u);
      sub_80021460((sint32)(0u - (uint32)(2147044336)), 0, 0, 32, 0x40u, 0x114u, 0x16u, 0u);
      sub_80021460((sint32)(0u - (uint32)(2147044332)), 0, 0, 32, 0x40u, 0x134u, 0x14u, 0u);
      sub_80021460((sint32)(0u - (uint32)(2147044328)), 0, 0, 32, 0x40u, 0x154u, 0x14u, 0u);
      return ob_front_8008E65C(20, (sint32)(0x8008d1b4u), (sint32)(0x8008d1d0u));
    }
  }
  else
    if (!v2)
  {
    sub_80021460((sint32)(0u - (uint32)(2147044292)), 0, 0, 32, 0x40u, 0x137u, 0x16u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044288)), 0, 0, 32, 0x40u, 0x137u, 0x16u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044284)), 0, 0, 32, 0x40u, 0x157u, 0x16u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044280)), 0, 0, 16, 0x40u, 0xf4u, 0x1cu, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044276)), 0, 0, 32, 0x40u, 0x114u, 0x16u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044272)), 0, 0, 32, 0x40u, 0x134u, 0x14u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044268)), 0, 0, 32, 0x40u, 0x154u, 0x14u, 0u);
    return ob_front_8008E65C(20, (sint32)(0x8008d1b4u), (sint32)(0x8008d1c0u));
  }
  return result;
}


uint32 ob_front_8009A2E4(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x8009a2e4u, "FRONT.BIN");
    /* TODO: Bind original external target 0x80064028 */
    /* TODO: Confirm divide zero and overflow exception paths in the draft arithmetic */
    /* TODO: Recover original call carrier Call operand s2 */
    /* TODO: Recover original call carrier Call operand s6 */
    uint32 local_objects = ob_draft_scratch_acquire(16u);
    uint32 literal_0 = ob_draft_scratch_acquire(3u);
    w_u8(literal_0 + 0u, 37u);
    w_u8(literal_0 + 1u, 100u);
    w_u8(literal_0 + 2u, 0u);
  sint32 v3;
  sint32 v4;
  uint32 v5;
  sint32 v6;
  uint32 v7;
  sint32 v8;
  sint32 v9;
  sint32 v10;
  sint32 v11;
  uint32 v12;
  sint32 v13;
  uint32 v14;
  sint32 v15;
  sint32 v16;
  uint32 v17;
  sint32 v18;
  uint32 v19;
  sint32 v20;
  ;
  if (a1)
  {
    ob_front_80094488((uint32)(0x8008d9c8u), 50, 0x32u, 0x2du, 0x28u, 0x16u, 0u);
    ob_draft_unresolved_call(0x80064028u, 3u, (local_objects + 0u), literal_0, arena_options.wins);
    v3 = ob_front_800946F0((local_objects + 0u));
    ob_front_80094488((local_objects + 0u), (sint32)((uint32)(162) - (uint32)(v3)), 0x32u, 0x2du, 0x28u, 0x16u, 0u);
    ob_front_80094488((uint32)(0x8008d9d4u), 50, 0x4bu, 0x2du, 0x28u, 0x16u, 0u);
    if (arena_options.timer)
      ob_draft_unresolved_call(0x80064028u, 4u, (local_objects + 0u), 0x8008d9e0u, ((sint32)((sint32)((uint32)((sint32)((uint32)(30) * (uint32)(((uint32)(arena_options.timer) - (uint32)(1))))) + (uint32)(60))) / (sint32)(60)), ((sint32)((sint32)((uint32)((sint32)((uint32)(30) * (uint32)(((uint32)(arena_options.timer) - (uint32)(1))))) + (uint32)(60))) % (sint32)(60)));
    else
      ob_draft_unresolved_call(0x80064028u, 2u, (local_objects + 0u), 0x8008d9dcu);
    v4 = ob_front_800946F0((local_objects + 0u));
    ob_front_80094488((local_objects + 0u), (sint32)((uint32)(162) - (uint32)(v4)), 0x4bu, 0x2du, 0x28u, 0x16u, 0u);
    ob_front_80094488((uint32)(0x8008d9e8u), 50, (0x4bu + 0x19u), 0x2du, 0x28u, 0x16u, 0u);
    v5 = 0x8008d9f4u;
    if (!arena_options.survival)
      v5 = 0x8008d9dcu;
    v6 = ob_front_800946F0((uint32)(v5));
    ob_front_80094488((uint32)(v5), (sint32)((uint32)(162) - (uint32)(v6)), (0x4bu + 0x19u), 0x2du, 0x28u, 0x16u, 0u);
    ob_front_80094488((uint32)(0x8008d9f8u), 50, ((0x4bu + 0x19u) + 0x19u), 0x2du, 0x28u, 0x16u, 0u);
    v7 = 0x8008d9f4u;
    if (!arena_options.overlays)
      v7 = 0x8008d9dcu;
    v8 = ob_front_800946F0((uint32)(v7));
    ob_front_80094488((uint32)(v7), (sint32)((uint32)(162) - (uint32)(v8)), ((0x4bu + 0x19u) + 0x19u), 0x2du, 0x28u, 0x16u, 0u);
    ob_front_80094488((uint32)(0x8008da04u), 50, (((0x4bu + 0x19u) + 0x19u) + 0x19u), 0x2du, 0x28u, 0x16u, 0u);
    { uint32 draft_return = ob_front_80094488(0x8008DA0Cu, 50u, 175u, 45u, 40u, 22u, 0u); ob_draft_scratch_release(local_objects); ob_draft_scratch_release(literal_0);  return draft_return; }
  }
  ob_front_80094488((uint32)(0x8008d9c8u), 50, 0x32u, 0x2du, 0x28u, 0x16u, 0u);
  ob_draft_unresolved_call(0x80064028u, 3u, (local_objects + 0u), literal_0, arena_options.wins);
  v9 = ob_front_800946F0((local_objects + 0u));
  ob_front_80094488((local_objects + 0u), (sint32)((uint32)(162) - (uint32)(v9)), 0x32u, 0x2du, 0x28u, 0x16u, 0u);
  if ((a2 == 1))
  {
    ob_front_80094488((uint32)(0x8008d9d4u), 50, ((((0x4bu + 0x19u) + 0x19u) + 0x19u) + 0x19u), 0x5bu, 0xfu, 0x8u, 0u);
    if (arena_options.timer)
      goto LABEL_15;
    LABEL_14:
    ob_draft_unresolved_call(0x80064028u, 2u, (local_objects + 0u), 0x8008d9dcu);

    goto LABEL_16;
  }
  ob_front_80094488((uint32)(0x8008d9d4u), 50, ((((0x4bu + 0x19u) + 0x19u) + 0x19u) + 0x19u), 0x2du, 0x28u, 0x16u, 0u);
  if (!arena_options.timer)
    goto LABEL_14;
  LABEL_15:
  ob_draft_unresolved_call(0x80064028u, 4u, (local_objects + 0u), 0x8008d9e0u, ((sint32)((sint32)((uint32)((sint32)((uint32)(30) * (uint32)(((uint32)(arena_options.timer) - (uint32)(1))))) + (uint32)(60))) / (sint32)(60)), ((sint32)((sint32)((uint32)((sint32)((uint32)(30) * (uint32)(((uint32)(arena_options.timer) - (uint32)(1))))) + (uint32)(60))) % (sint32)(60)));

  LABEL_16:
  v10 = (sint32)((uint32)(162) - (uint32)(ob_front_800946F0((local_objects + 0u))));

  ob_front_80094488((local_objects + 0u), v10, ((((0x4bu + 0x19u) + 0x19u) + 0x19u) + 0x19u), 0x2du, 0x28u, 0x16u, 0u);
  if ((a2 == 2))
  {
    ob_front_80094488((uint32)(0x8008d9e8u), 50, (((((0x4bu + 0x19u) + 0x19u) + 0x19u) + 0x19u) + 0x19u), 0x5bu, 0xfu, 0x8u, 0u);
    if (arena_options.survival)
    {
      v11 = ob_front_800946F0((uint32)(0x8008d9f4u));
      v12 = 0x8008d9f4u;
    }
    else
    {
      v11 = ob_front_800946F0((uint32)(0x8008d9dcu));
      v12 = 0x8008d9dcu;
    }
    v13 = (sint32)((uint32)(162) - (uint32)(v11));
  }
  else
  {
    ob_front_80094488((uint32)(0x8008d9e8u), 50, (((((0x4bu + 0x19u) + 0x19u) + 0x19u) + 0x19u) + 0x19u), 0x2du, 0x28u, 0x16u, 0u);
    v14 = 0x8008d9f4u;
    if (!arena_options.survival)
      v14 = 0x8008d9dcu;
    v15 = ob_front_800946F0((uint32)(v14));
    v12 = v14;
    v13 = (sint32)((uint32)(162) - (uint32)(v15));
  }
  ob_front_80094488((uint32)(v12), v13, (((((0x4bu + 0x19u) + 0x19u) + 0x19u) + 0x19u) + 0x19u), 0x2du, 0x28u, 0x16u, 0u);
  if ((a2 == 3))
  {
    ob_front_80094488((uint32)(0x8008d9f8u), 50, ((((((0x4bu + 0x19u) + 0x19u) + 0x19u) + 0x19u) + 0x19u) + 0x19u), 0x5bu, 0xfu, 0x8u, 0u);
    if (arena_options.overlays)
    {
      v16 = ob_front_800946F0((uint32)(0x8008d9f4u));
      v17 = 0x8008d9f4u;
    }
    else
    {
      v16 = ob_front_800946F0((uint32)(0x8008d9dcu));
      v17 = 0x8008d9dcu;
    }
    v18 = (sint32)((uint32)(162) - (uint32)(v16));
  }
  else
  {
    ob_front_80094488((uint32)(0x8008d9f8u), 50, ((((((0x4bu + 0x19u) + 0x19u) + 0x19u) + 0x19u) + 0x19u) + 0x19u), 0x2du, 0x28u, 0x16u, 0u);
    v19 = 0x8008d9f4u;
    if (!arena_options.overlays)
      v19 = 0x8008d9dcu;
    v20 = ob_front_800946F0((uint32)(v19));
    v17 = v19;
    v18 = (sint32)((uint32)(162) - (uint32)(v20));
  }
  ob_front_80094488((uint32)(v17), v18, ((((((0x4bu + 0x19u) + 0x19u) + 0x19u) + 0x19u) + 0x19u) + 0x19u), 0x2du, 0x28u, 0x16u, 0u);
  ob_front_80094488((uint32)(0x8008da04u), 50, (((((((0x4bu + 0x19u) + 0x19u) + 0x19u) + 0x19u) + 0x19u) + 0x19u) + 0x19u), 0x5bu, 0xfu, 0x8u, 0u);
  if ((a2 == 4))
    ob_front_8009AB74(1);
  if ((a2 == 5))
  {
    ob_front_80094488((uint32)(0x8008da0cu), 50, (((((((0x4bu + 0x19u) + 0x19u) + 0x19u) + 0x19u) + 0x19u) + 0x19u) + 0x19u), 0x2du, 0x28u, 0x16u, 0u);
    { uint32 draft_return = ob_front_8009AE68(1, 0); ob_draft_scratch_release(local_objects); ob_draft_scratch_release(literal_0);  return draft_return; }
  }
  { uint32 draft_return = ob_front_80094488(0x8008DA0Cu, 50u, 175u, 45u, 40u, 22u, 0u); ob_draft_scratch_release(local_objects); ob_draft_scratch_release(literal_0);  return draft_return; }
}


