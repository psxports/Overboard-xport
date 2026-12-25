#include "native_heap.h"
#include "actor_slots.h"
#include "collision_slots.h"
#include "game_signatures.h"
#include "native_graphics.h"
#include "world_grid.h"
#include "game_random.h"
#include "results.h"
#include "session.h"
#include "scene_matrices.h"
#include "sound.h"
#include "native_cd_toc.h"
#include "game_clock.h"
#include "controls.h"
#include "frame.h"
#include "fixed_angles.h"
#include "psx.h"
#include "draft_signatures.h"
#include "native_runtime.h"
#include <stdint.h>

/* Unverified draft bodies */

uint32 load_resource_list(uint32 a1)
{
    FUNCTION_MARKER(0x8002512cu, "SLES_008.65");
    /* TODO: Bind external adapter for sub_8002679C */
    /* TODO: Bind external adapter for sub_800268D0 */
    /* TODO: Bind external adapter for sub_80027DF8 */
    /* TODO: Bind external adapter for sub_800267C4 */
  uint32 v2;
  uint32 v3;
  uint32 i;
  uint32 v5;
  sint32 result;
  ob_draft_unresolved_call(0x8002679cu, 2u, a1, 1);
  v2 = ((uint32)(ob_draft_unresolved_call(0x800268d0u, 1u, a1)) >> 1);
  v3 = r_u32(a1);
  for (i = 0; (i < v2); ((v3 += 2u)))
  {
    v5 = (uint32)(ob_draft_unresolved_call(0x80027df8u, 1u, r_u16(v3)));
    if ((r_u32(v5) != 1))
      sub_800256CC(v5);
    ++i;
  }

  ob_draft_unresolved_call(0x800267c4u, 2u, a1, 1);
  sub_80026758(a1);
  result = 1;
  w_u32(a1, (uint32)(1));
  return result;
}



sint32 sub_80023B28(uint32 a1, sint32 a2)
{
    FUNCTION_MARKER(0x80023b28u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_800544EC */
    /* TODO: Bind external adapter for sub_80054320 */
    /* TODO: Bind external adapter for sub_8005C504 */
    /* TODO: Bind external adapter for sub_8002CFA8 */
  sint32 v4;
  sint32 result;
  v4 = 0;
  ob_draft_unresolved_call(0x800544ECu, 0u);
  if ((a2 > 0))
    countdown_centiseconds = a2;
  do
  {
    ob_draft_unresolved_call(0x80054320u, 0u);
    /* Deliver VSync and timer callbacks during the original frame wait */
    while (frame_pending)
    {
        ob_native_pump();
    }

    sub_80016B88(a1);
    ob_draft_unresolved_call(0x8005c504u, 1u, 0);
    pending_frame = drawing_frame;
    ob_draft_unresolved_call(0x8002cfa8u, 0u);
    frame_pending = 1;
    result = countdown_centiseconds;
    if ((countdown_centiseconds || (a2 <= 0)))
    {
      result = ob_consume_button_edge(14);
      ob_native_pump();
      if (!result)
        continue;
    }
    v4 = 1;
  }
  while (!v4);
  return result;
}


sint32 sub_80034430(uint32 a1)
{
    FUNCTION_MARKER(0x80034430u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_8005C504 */
    /* TODO: Bind external adapter for sub_8005C7C8 */
  sint32 v2;
  sint32 result;
  sint32 i;
  sint32 v5;
  uint32 v6;
  sint32 v7;
  sint32 v8;
  v2 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(16))));
  result = ((sint32)simulation_ms < v2);
  if ((simulation_ms >= (uint32)(v2)))
  {
    for (i = r_u8((uint32)((sint32)((uint32)(a1) + (uint32)(10)))); ((sint32)simulation_ms >= v2); ++i)
      v2 += r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(8))));

    w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(16))), v2);
    v5 = r_u8((uint32)((sint32)((uint32)(a1) + (uint32)(11))));
    if ((i >= v5))
    {
      i -= v5;
      do
      {
        v6 = (i >= v5);
        i -= v5;
      }
      while (v6);
      i = ((uint32)(i) & ~(255u << 0) | (((uint32)((sint32)((uint32)(i) + (uint32)(v5))) & 255u) << 0));
    }
    v7 = ((uint32)(r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(12))))) * (uint32)((uint8)(i)));
    v8 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(20))));
    w_u8((uint32)((sint32)((uint32)(a1) + (uint32)(10))), i);
    ob_draft_unresolved_call(0x8005c504u, 1u, 0);
    ob_draft_unresolved_call(0x8005c7c8u, 2u, a1, (sint32)((uint32)(v8) + (uint32)((sint32)((uint32)(4) * (uint32)(v7)))));
    return ob_draft_unresolved_call(0x8005c504u, 1u, 0);
  }
  return result;
}




void cd_position(sint32 frame, CdlLOC *position)
{
    FUNCTION_MARKER(0x80054E08u, "SLES_008.65");
    sint32 minutes = frame / 4500;
    sint32 seconds = frame / 75 - 60 * minutes;
    sint32 sectors = frame % 75;
    position->minute = (uint8)(minutes % 10 + 16 * (minutes / 10));
    position->second = (uint8)(seconds % 10 + 16 * (seconds / 10));
    position->sector = (uint8)(sectors % 10 + 16 * (sectors / 10));
}


uint32 sub_800262CC(uint32 a1, sint32 a2)
{
    FUNCTION_MARKER(0x800262ccu, "SLES_008.65");
  uint32 v3;
  uint32 v4;
  uint32 v5;
  uint32 v6;
  uint32 v7;
  uint32 v8;
  uint32 result;
  if (a2)
    v3 = ((uint32)((sint32)((uint32)(a2) - (uint32)(1))) >> 3);
  else
    v3 = 0;
  v4 = (uint32)((sint32)((uint32)((sint32)r_u32(0x800770B8u)) + (uint32)((sint32)((uint32)(8) * (uint32)(v3)))));
  v5 = (uint32)(r_u32((v4 + (1) * 4u)));
  if (!v5)
  {
    v5 = (uint32)(r_u32(v4));
    v6 = (uint32)((sint32)((uint32)((sint32)r_u32(0x800770B8u)) + (uint32)((sint32)((uint32)(8) * (uint32)(v3)))));
    if (!(r_u32(v4)))
      goto LABEL_9;
    do
    {
      if (r_u32((v5 + (2) * 4u)))
        break;
      v6 = (uint32)(v5);
      v5 = (uint32)(r_u32(v5));
    }
    while (v5);
    if (!v5)
      LABEL_9:
    v5 = sub_80026164(v6, (sint32)((uint32)((sint32)r_u32(0x800770B8u)) + (uint32)((sint32)((uint32)(8) * (uint32)(v3)))), (sint32)((uint32)(8) * (uint32)(((uint32)(v3) + (uint32)(1)))));

    w_u32((v4 + (1) * 4u), v5);
  }
  v7 = (uint32)(r_u32((v5 + (2) * 4u)));
  v8 = (r_u32(v7) != 0);
  w_u32((v5 + (2) * 4u), r_u32(v7));
  if (!v8)
    w_u32((v4 + (1) * 4u), 0);
  w_u32(v7, v5);
  (w_u16(((uint32)(v5) - (2) * 2u), (r_u16(((uint32)(v5) - (2) * 2u)) + 1u)), r_u16(((uint32)(v5) - (2) * 2u)));
  result = (v7 + (1) * 4u);
  w_u32(a1, (v7 + (1) * 4u));
  return result;
}


sint32 sub_8001627C(sint32 a1)
{
    FUNCTION_MARKER(0x8001627cu, "SLES_008.65");
    /* TODO: Bind external adapter for sub_800257A0 */
    /* TODO: Bind external adapter for sub_800544EC */
  sint32 result;
  uint32 v3;
  sint32 v4;
  result = ob_consume_button_edge((uint8)active_controls->button[9]);
  ob_native_pump();
  if (result)
  {
    result = (sint32)r_u32(0x8006C134u);
    if ((sint32)r_u32(0x8006C134u))
    {
      result = ((uint8)((sint8)game_session.level) < 0x14u);
      if (((uint8)((sint8)game_session.level) < 0x14u))
      {
        game_clock_pause();
        sound_mute_voices();
        v3 = (uint32)((sint32)r_u32(0x800682F4u));
        if ((((sint32)r_u32(0x800682F4u) & 3) != 0))
          v3 = (uint32)(sub_800257CC((0x800682F4u)));
        else
          (w_u16((uint32)((sint32)((uint32)((sint32)r_u32(0x800682F4u)) - (uint32)(6))), (r_u16((uint32)((sint32)((uint32)((sint32)r_u32(0x800682F4u)) - (uint32)(6)))) + 1u)), r_u16((uint32)((sint32)((uint32)((sint32)r_u32(0x800682F4u)) - (uint32)(6)))));
        v4 = sub_80016220(r_u16(v3));
        sub_80015FA8(a1, v4, v3);
        sub_80016254();
        ob_draft_unresolved_call(0x800257a0u, 1u, (0x800682F4u));
        sound_restore_voices();
        game_clock_resume();
        return ob_draft_unresolved_call(0x800544ecu, 0u);
      }
    }
  }
  return result;
}


sint32 sub_80016FC4(uint32 a1)
{
    FUNCTION_MARKER(0x80016fc4u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_8005C7C8 */
    /* TODO: Bind external adapter for sub_8005C504 */
    /* TODO: Bind external adapter for sub_800257A0 */
    uint32 local_objects = ob_draft_scratch_acquire(8u);
  sint32 v2;
  ;
  ;
  ;
  if ((((sint32)r_u32(a1) & 3) != 0))
  {
    v2 = sub_800257CC(a1);
  }
  else
  {
    (w_u16((uint32)((sint32)((uint32)((sint32)r_u32(a1)) - (uint32)(6))), (r_u16((uint32)((sint32)((uint32)((sint32)r_u32(a1)) - (uint32)(6)))) + 1u)), r_u16((uint32)((sint32)((uint32)((sint32)r_u32(a1)) - (uint32)(6)))));
    v2 = (sint32)r_u32(a1);
  }
  DRAWENV draw = {0};
  DISPENV display = {0};
  w_u16(local_objects, 0);
  w_u16(local_objects + 2u, 24);
  w_u16(local_objects + 4u, 640);
  w_u16(local_objects + 6u, 256);
  SetDefDrawEnv(&draw, 0, 0, 640, 256);
  ob_native_pump();
  SetDefDispEnv(&display, 0, 0, 640, 256);
  ob_native_pump();
  PutDrawEnv(&draw);
  ob_native_pump();
  PutDispEnv(&display);
  ob_native_pump();
  ob_draft_unresolved_call(0x8005c7c8u, 2u, local_objects, v2);
  ob_draft_unresolved_call(0x8005c504u, 1u, 0);
  { uint32 draft_return = ob_draft_unresolved_call(0x800257a0u, 1u, a1); ob_draft_scratch_release(local_objects);  return draft_return; }
}



sint32 sub_80053D20(sint32 x, sint32 z)
{
    FUNCTION_MARKER(0x80053D20u, "SLES_008.65");
    if (game_session.arena_mode != 0u)
    {
        uint32 scale_address = r_u32(0x80077644u);
        sint32 scale = (sint32)r_u32(scale_address);
        uint32 origin_x = world_grid.origin_x;
        uint32 origin_z = world_grid.origin_z;
        sint32 numerator_x = (sint32)((uint32)x + origin_x);
        sint32 numerator_z = (sint32)(origin_z - (uint32)z);
        if (scale == 0)
            return (sint32)ob_native_missing_value(0x80053D20u,"BREAK 7 signed division by zero");
        if (scale == -1 && ((uint32)numerator_x == 0x80000000u || (uint32)numerator_z == 0x80000000u))
            return (sint32)ob_native_missing_value(0x80053D20u,"BREAK 6 signed division overflow");
        sint32 cell_x = numerator_x / scale;
        sint32 cell_z = numerator_z / scale;
        uint32 objects = ob_draft_scratch_acquire(24u);
        locate_world_cell((uint32)cell_x * (uint32)scale - origin_x,
            origin_z - (uint32)cell_z * r_u32(scale_address), objects);
        uint32 surface = r_u32(objects + 8u);
        grid_draw_cell(cell_x,cell_z,surface);
        ob_draft_scratch_release(objects);
    }
    return 1;
}


uint32 load_effect_resource(uint32 a1)
{
    FUNCTION_MARKER(0x8004b7a0u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_8002679C */
    /* TODO: Bind external adapter for sub_8004B9B0 */
    /* TODO: Bind external adapter for sub_8004BA60 */
    /* TODO: Bind external adapter for sub_800267C4 */
  sint32 v2;
  sint32 v3;
  uint32 v4;
  uint32 v5;
  uint32 v6;
  v2 = r_u32(a1);
  ob_draft_unresolved_call(0x8002679cu, 2u, a1, 1u);
  v3 = 0;
  ob_draft_unresolved_call(0x8004b9b0u, 2u, v2, r_u32(a1));
  v4 = r_u32((uint32)((sint32)((uint32)(v2) + (uint32)(24))));
  if (r_u8((uint32)((sint32)((uint32)(v2) + (uint32)(11)))))
  {
    v5 = (v4 + (2) * 4u);
    do
    {
      if (r_u32(v4))
      {
        sub_800256CC(r_u32(v4));
        ob_draft_unresolved_call(0x8002679cu, 2u, r_u32(v4), 2u);
      }
      v6 = r_u32((v5 - (1) * 4u));
      if (v6)
      {
        sub_800256CC(v6);
        ob_draft_unresolved_call(0x8002679cu, 2u, r_u32((v5 - (1) * 4u)), 2u);
      }
      if (r_u32(v5))
      {
        sub_800256CC(r_u32(v5));
        ob_draft_unresolved_call(0x8002679cu, 2u, r_u32(v5), 2u);
      }
      v5 += (6) * 4u;
      ++v3;
      v4 += (6) * 4u;
    }
    while ((v3 < r_u8((uint32)((sint32)((uint32)(v2) + (uint32)(11))))));
  }
  ob_draft_unresolved_call(0x8004ba60u, 1u, v2);
  return ob_draft_unresolved_call(0x800267c4u, 2u, a1, 1u);
}


sint32 sub_8002744C(uint32 a1)
{
    FUNCTION_MARKER(0x8002744cu, "SLES_008.65");
    /* TODO: Bind external adapter for sub_800275F8 */
    /* TODO: Bind external adapter for sub_8002776C */
    /* TODO: Bind external adapter for nullsub_22 */
    /* TODO: Bind external adapter for sub_80027978 */
  sint8 v2;
  sint32 v3;
  sint32 v4;
  uint32 v5;
  uint32 v6;
  sint32 result;
  v2 = r_u8((uint32)((sint32)((uint32)(a1) + (uint32)(32))));
  v3 = ((uint32)(r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(16))))) - (uint32)(r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(20))))));
  if ((((v2 & 1) == 0) || r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(34))))))
    goto LABEL_15;
  if ((v2 & 2) == 0 || ((v4 = a1), r_u16(a1 + 36u)))
    v4 = (sint32)r_u32(0x80077228u);
  (w_u16((uint32)((sint32)((uint32)(a1) + (uint32)(34))), (r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(34)))) + 1u)), r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(34)))));
  v5 = sub_80026D30(v3, v4);
  v6 = v5;
  (w_u16((uint32)((sint32)((uint32)(a1) + (uint32)(34))), (r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(34)))) - 1u)), r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(34)))));
  if (v5)
  {
    ob_draft_unresolved_call(0x800275f8u, 2u, a1, v5);
    result = ob_draft_unresolved_call(0x8002776cu, 2u, v6, (sint32)((uint32)(a1) + (uint32)(40)));
    w_u8((uint32)((sint32)((uint32)(a1) + (uint32)(32))), 0);
  }
  else
  {
    LABEL_15:
    if (((((r_u8((uint32)((sint32)((uint32)(a1) + (uint32)(32)))) & 2) == 0) || r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(36))))) || r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(34))))))
    {
      return ob_draft_unresolved_call(0x800279ccu, 1u, v3);
    }
    else
    {
      sub_800269D0(a1);
      result = ob_draft_unresolved_call(0x80027978u, 1u, a1);
      w_u8((uint32)((sint32)((uint32)(a1) + (uint32)(32))), 0);
    }

  }
  return result;
}


sint32 sub_800454BC(uint32 a1)
{
    FUNCTION_MARKER(0x800454bcu, "SLES_008.65");
    /* TODO: Bind external adapter for sub_8002B7FC */
  sint32 result;
  sint32 v3;
  uint32 v4;
  sint32 v5;
  sint32 v6;
  sint32 v7;
  result = (r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(160)))) & 1);
  if (!result)
  {
    v3 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(24))));
    v4 = (uint32)((sint32)((uint32)(a1) + (uint32)(36)));
    if (v3)
    {
      sub_800454BC(r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(24)))));
      if (((r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(160)))) & 8) != 0))
      {
        ob_draft_unresolved_call(0x8002b7fcu, 2u, (uint32)((sint32)((uint32)(v3) + (uint32)(54))), (uint32)((sint32)((uint32)(a1) + (uint32)(54))));
        if (((r_u32((uint32)((sint32)((uint32)(v3) + (uint32)(160)))) & 4) != 0))
        {
          v5 = (r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(160)))) | 4);
          LABEL_14:
          w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(160))), v5);

          result = (r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(160)))) | 1);
          w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(160))), result);
          return result;
        }
        v6 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(160))));
        v7 = (0u - (uint32)(5));
      }
      else
      {
        if (((r_u32((uint32)((sint32)((uint32)(v3) + (uint32)(160)))) & 4) != 0))
          ob_draft_unresolved_call(0x8002b7fcu, 2u, (uint32)((sint32)((uint32)(a1) + (uint32)(36))), (uint32)((sint32)((uint32)(a1) + (uint32)(54))));
        else
          sub_8002B15C((uint32)((sint32)((uint32)(v3) + (uint32)(54))), (uint32)((sint32)((uint32)(a1) + (uint32)(36))), (uint32)((sint32)((uint32)(a1) + (uint32)(54))));
        v6 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(160))));
        v7 = (0u - (uint32)(5));
      }
    }
    else
    {
      ob_draft_unresolved_call(0x8002b7fcu, 2u, v4, (uint32)((sint32)((uint32)(a1) + (uint32)(54))));
      v7 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(160))));
      v5 = (v7 | 4);
      if (((v7 & 8) != 0))
        goto LABEL_14;
      v6 = (0u - (uint32)(5));
    }
    v5 = (v7 & v6);
    goto LABEL_14;
  }
  return result;
}


uint32 sub_80026164(uint32 a1, uint32 a2, sint32 a3)
{
    FUNCTION_MARKER(0x80026164u, "SLES_008.65");
  uint32 v6;
  uint32 v7;
  uint32 v8;
  uint32 v9;
  uint32 v10;
  uint32 v11;
  sint32 v12;
  uint32 v13;
  sint32 v14;
  v6 = (sint32)((uint32)(a3) + (uint32)(4));
  if (((uint32)((sint32)((uint32)(a3) + (uint32)(4))) >= 0x7E8))
  {
    v7 = 1;
    v8 = 0;
    v9 = (sint32)((uint32)(a3) + (uint32)(4));
  }
  else
  {
    if ((a3 == (0u - (uint32)(4))))
      return ob_native_missing_value(0x80026164u, "BREAK 7 unsigned division by zero");
    v7 = (0x7E8 / v6);
    v8 = (0x7E8 % v6);
    v9 = (sint32)((uint32)((0x7E8 / v6)) * (uint32)(v6));
    if (((0x7E8 % v6) >= 0x101))
      v8 = 0;
  }
  sub_80026694(a1, ((uint32)(((uint32)(v9) + (uint32)(v8))) + (uint32)(24)), 6);
  v10 = r_u32(a1);
  v11 = (r_u32(a1) + (2) * 4u);
  w_u32(v10, 0);
  w_u32((uint32)((sint32)((uint32)(a2) + (uint32)(4))), v10);
  w_u32((v10 + (4) * 4u), v7);
  v12 = r_u32((v10 + (4) * 4u));
  v13 = (v10 + (6) * 4u);
  w_u32((v10 + (1) * 4u), a2);
  w_u32((v10 + (3) * 4u), a3);
  v14 = (sint32)((uint32)(v12) - (uint32)(1));
  for (w_u32((v10 + (5) * 4u), v8); (v14 != (0u - (uint32)(1))); v13 = (uint32)((((uint32)(v13) + (a3) * 1u) + (4) * 1u)))
  {
    w_u32(v11, v13);
    v11 = v13;
    --v14;
  }

  w_u32(v11, 0);
  sub_80026898(a1, RESOURCE_POOL);
  return v10;
}




sint32 sub_80048BF4(uint32 object)
{
    FUNCTION_MARKER(0x80048BF4u, "SLES_008.65");
    sint32 times[3];
    for (uint32 i=0u; i<3u; ++i)
    {
        sint32 divisor = (sint32)r_u32(object+96u+i*4u);
        times[i] = 0x7FFFFF01;
        if (divisor != 0)
        {
            sint32 value = (sint32)(r_u32(object+24u+i*4u)-r_u32(object+84u+i*4u));
            if (divisor == -1 && (uint32)value == 0x80000000u)
                return (sint32)ob_native_missing_value(0x80048BF4u,"BREAK 6 signed division overflow");
            times[i] = value/divisor;
        }
    }
    sint32 minimum = times[1];
    if (times[2] < minimum) minimum = times[2];
    if (times[0] < minimum) minimum = times[0];
    uint32 result = r_u32(object)+(uint32)minimum+1u;
    w_u32(object+108u,result);
    return (sint32)result;
}



uint32 sub_80017328(uint32 a1, sint32 a2)
{
    FUNCTION_MARKER(0x80017328u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_80057CD0 */
  sint32 v4;
  sint32 v5;
  uint32 v6;
  uint32 result;
  sint32 v8;
  sint32 v9;
  sint32 v10;
  sint32 v11;
  sint32 v12;
  sint32 v13;
  sint32 v14;
  sint32 v15;
  sint32 v16;
  v4 = 0;
  if (((sint32)r_u32(0x80066018u) <= 0))
  {
    LABEL_5:
    v6 = (ob_draft_unresolved_call(0x80057cd0u, 2u, a1, a2) != 0);

    result = 0;
    if (v6)
    {
      if (((sint32)r_u32(0x80066018u) < 20))
      {
        v12 = (sint32)((uint32)(7) * (uint32)((sint32)r_u32(0x80066018u)));
        w_u32((0x80077670u + (v12) * 4u), a2);
        v13 = (sint32)r_u32((a1 + (1) * 4u));
        v14 = (sint32)r_u32((a1 + (2) * 4u));
        v15 = (sint32)r_u32((a1 + (3) * 4u));
        w_u32((0x80077674u + (v12) * 4u), (sint32)r_u32(a1));
        w_u32((0x80077678u + (v12) * 4u), v13);
        w_u32((0x8007767cu + (v12) * 4u), v14);
        w_u32((0x80077680u + (v12) * 4u), v15);
        v16 = (sint32)r_u32((a1 + (5) * 4u));
        w_u32((0x80077684u + (v12) * 4u), (sint32)r_u32((a1 + (4) * 4u)));
        w_u32((0x80077688u + (v12) * 4u), v16);
        (w_u32(0x80066018u, ((sint32)r_u32(0x80066018u) + 1u)), (sint32)r_u32(0x80066018u));
      }
      return a1;
    }
  }
  else
  {
    v5 = 0;
    while (1)
    {
      ++v4;
      if (((sint32)r_u32((0x80077670u + (v5) * 4u)) == a2))
        break;
      v5 += 7;
      if ((v4 >= (sint32)r_u32(0x80066018u)))
        goto LABEL_5;
    }

    v8 = (sint32)r_u32((0x80077678u + (v5) * 4u));
    v9 = (sint32)r_u32((0x8007767cu + (v5) * 4u));
    v10 = (sint32)r_u32((0x80077680u + (v5) * 4u));
    w_u32(a1, (sint32)r_u32((0x80077674u + (v5) * 4u)));
    w_u32((a1 + (1) * 4u), v8);
    w_u32((a1 + (2) * 4u), v9);
    w_u32((a1 + (3) * 4u), v10);
    v11 = (sint32)r_u32((0x80077688u + (v5) * 4u));
    w_u32((a1 + (4) * 4u), (sint32)r_u32((0x80077684u + (v5) * 4u)));
    w_u32((a1 + (5) * 4u), v11);
    return a1;
  }
  return result;
}



sint32 sub_800427AC(void)
{
    FUNCTION_MARKER(0x800427ACu, "SLES_008.65");
    ob_draft_unresolved_call(0x8002DC10u,1u,0x800895C0u);
    uint32 view = r_u32(r_u32(0x8007741Cu)+12u);
    sint32 width = (sint16)r_u32(view+24u);
    sint32 height = (sint16)r_u32(view+28u);
    sint32 minimum = height < width ? height : width;
    sint32 numerator = (sint32)((uint32)minimum << 16) >> 2;
    sint32 depth = (sint32)((r_u32(r_u32(0x800770C0u)+8u)*2u)&65535u);
    if (width == 0 || height == 0 || depth == 0)
        return (sint32)ob_native_missing_value(0x800427ACu,"BREAK 7 signed division by zero");
    sint32 scale_x = numerator/width;
    sint32 scale_y = numerator/height;
    sint32 scale_z = numerator/depth;
    w_u16(0x800895C2u,0u); w_u16(0x800895C4u,0u); w_u16(0x800895C6u,0u);
    w_u16(0x800895CAu,0u); w_u16(0x800895CCu,0u); w_u16(0x800895CEu,0u);
    uint32 result = r_u32(0x800895F0u)|0x12u;
    w_u32(0x800895F0u,result);
    w_u16(0x800895C0u,(uint32)scale_x);
    w_u16(0x800895C8u,(uint32)scale_y);
    w_u16(0x800895D0u,(uint32)scale_z);
    return (sint32)result;
}


sint32 sub_800171EC(sint32 a1, sint32 a2)
{
    FUNCTION_MARKER(0x800171ecu, "SLES_008.65");
    /* TODO: Bind external adapter for sub_80058A98 */
    /* TODO: Bind external adapter for sub_80058BA0 */
    /* TODO: Bind external adapter for sub_80059CA8 */
    /* TODO: Bind external adapter for sub_80063FC8 */

    uint32 local_objects = ob_draft_scratch_acquire(40u);
  /* TODO Original S0 is unwritten when every file search fails; report failure */
  sint32 v2 = -1;
  sint32 i;
  uint32 v6;
  ;
  ;
  ;
  ;
  for (i = 0; (i < 10); ++i)
  {
    if (sub_80017328((local_objects + 8u), a1))
    {
      v6 = ((uint32)((sint32)((uint32)((sint32)r_u32(local_objects + 12u)) + (uint32)(2047))) >> 11);
      CdlLOC position = {r_u8(local_objects + 8u), r_u8(local_objects + 9u), r_u8(local_objects + 10u), 0};
      if ((v6 >= 0x3E9))
        v6 = 1000;
      sub_80026694((local_objects + 32u), ((uint32)(v6) << (uint32)(11)), 0);
      cd_command(2, &position, 0);
      ob_draft_unresolved_call(0x80058a98u, 3u, v6, (sint32)r_u32(((local_objects + 32u) + (0) * 4u)), 128);
      while (1)
      {
        v2 = ob_draft_unresolved_call(0x80058ba0u, 2u, 1, 0);
        if ((v2 <= 0))
          break;
        ob_draft_unresolved_call(0x80059ca8u, 1u, 0);
      }

      ob_draft_unresolved_call(0x80063fc8u, 3u, a2, (sint32)r_u32(((local_objects + 32u) + (0) * 4u)), (sint32)r_u32(local_objects + 12u));
      sub_80026758((local_objects + 32u));
      if (!v2)
        { uint32 draft_return = (sint32)r_u32(local_objects + 12u); ob_draft_scratch_release(local_objects);  return draft_return; }
    }
  }

  if (!v2)
    { uint32 draft_return = (sint32)r_u32(local_objects + 12u); ob_draft_scratch_release(local_objects);  return draft_return; }
  cd_init();
  { uint32 draft_return = 0; ob_draft_scratch_release(local_objects);  return draft_return; }
}


sint32 sub_8002A9DC(uint32 a1, uint32 a2, uint32 a3)
{
    a2 = (uint16)a2;
    FUNCTION_MARKER(0x8002a9dcu, "SLES_008.65");
  sint32 v3;
  sint32 v4;
  sint32 v5;
  sint32 v6;
  sint32 v7;
  sint32 v8;
  sint32 v9;
  sint32 v10;
  sint32 v11;
  sint32 v12;
  sint32 v13;
  sint32 v14;
  sint32 v15;
  sint32 v16;
  sint32 v17;
  sint32 v18;
  sint32 v19;
  sint32 v20;
  sint32 v21;
  sint32 result;
  v3 = (sint32)((uint32)(2) * (uint32)((((uint32)(a2) + (uint32)(8)) >> 4)));
  v4 = (sint16)(r_u16((a1 + (1) * 2u)));
  v5 = angle_sine_q14[ANGLE_QUARTER_SAMPLES + v3 / 2];
  v6 = (sint16)(r_u16((a1 + (2) * 2u)));
  v7 = (sint32)((uint32)(v4) * (uint32)(v5));
  v8 = angle_sine_q14[v3 / 2];
  v9 = (sint32)((uint32)(v6) * (uint32)((0u - (uint32)(v8))));
  v10 = (sint32)((uint32)(v4) * (uint32)(v8));
  v11 = (sint32)((uint32)(v6) * (uint32)(v5));
  v12 = (sint16)(r_u16((a1 + (4) * 2u)));
  v13 = (sint32)((uint32)(v12) * (uint32)(v5));
  v14 = (sint16)(r_u16((a1 + (5) * 2u)));
  v15 = (sint32)((uint32)(v14) * (uint32)((0u - (uint32)(v8))));
  v16 = (sint32)((uint32)(v12) * (uint32)(v8));
  v17 = (sint32)((uint32)(v14) * (uint32)(v5));
  v18 = (sint16)(r_u16((a1 + (7) * 2u)));
  v19 = (sint32)((uint32)(v18) * (uint32)(v5));
  v20 = (sint16)(r_u16((a1 + (8) * 2u)));
  v21 = (sint32)((uint32)(v18) * (uint32)(v8));
  v18 = ((uint32)(v18) & ~(65535u << 0) | (((uint32)(r_u16(a1)) & 65535u) << 0));
  w_u16((a3 + (1) * 2u), ((sint32)((uint32)(v7) + (uint32)(v9)) >> 14));
  w_u16((a3 + (2) * 2u), ((sint32)((uint32)(v10) + (uint32)(v11)) >> 14));
  w_u16(a3, v18);
  v18 = ((uint32)(v18) & ~(65535u << 0) | (((uint32)(r_u16((a1 + (3) * 2u))) & 65535u) << 0));
  w_u16((a3 + (4) * 2u), ((sint32)((uint32)(v13) + (uint32)(v15)) >> 14));
  w_u16((a3 + (5) * 2u), ((sint32)((uint32)(v16) + (uint32)(v17)) >> 14));
  w_u16((a3 + (3) * 2u), v18);
  v18 = ((uint32)(v18) & ~(65535u << 0) | (((uint32)(r_u16((a1 + (6) * 2u))) & 65535u) << 0));
  w_u16((a3 + (7) * 2u), ((sint32)((uint32)(v19) + (uint32)((sint32)((uint32)(v20) * (uint32)((0u - (uint32)(v8)))))) >> 14));
  w_u16((a3 + (6) * 2u), v18);
  result = (sint32)((uint32)(v20) * (uint32)(v5));
  w_u16((a3 + (8) * 2u), ((sint32)((uint32)(v21) + (uint32)((sint32)((uint32)(v20) * (uint32)(v5)))) >> 14));
  return result;
}


uint32 sub_800217B4(sint32 a1)
{
    FUNCTION_MARKER(0x800217b4u, "SLES_008.65");
    uint32 packet = gpu_packets.cursor;
    uint32 old_tag = r_u32(gpu_packets.tail);
    if ((sint32)(gpu_packets.limit - packet) < 64)
        return 1;
    w_u32(gpu_packets.tail, (r_u32(gpu_packets.tail) & 0xFF000000u) | (packet & 0xFFFFFFu));
    DRAWENV draw = drawing_frame->draw;
    gpu_packets.tail = packet;
    gpu_packets.cursor = packet + 64u;
    draw.tpage = (uint16)a1;
    write_draw_environment(packet, &draw);
    ob_native_pump();
    uint32 result = (r_u32(gpu_packets.tail) & 0xFF000000u) | (old_tag & 0xFFFFFFu);
    w_u32(gpu_packets.tail, result);
    return result;
}



sint32 sub_800508D0(uint32 query)
{
    FUNCTION_MARKER(0x800508D0u, "SLES_008.65");
    sint32 last = r_s32(query + 344u) != 0
        ? r_s32(query + 392u) : r_s32(query + 384u);
    sint32 other_end = r_s32(query + 272u);
    w_u32(query + 192u, r_u32(query + 232u) + r_u32(query + 236u));
    uint32 cell = ob_draft_scratch_acquire(24u);
    for (uint32 offset = 0u; offset < 24u; offset += 4u)
        w_u32(cell + offset, r_u32(query + 132u + offset));
    ob_step_spatial_cell(cell, 0u, r_u32(query + 228u));
    uint32 coordinate = r_u32(query + 352u);
    sint32 current = r_s32(query + 384u);
    sint32 result;
    for (;;)
    {
        w_u32(query + 200u, coordinate);
        sint32 mask = r_s16(query + 46u);
        result = mask & r_s8(cell + 17u);
        if (result == 0)
        {
            if ((mask & r_u8(r_u32(cell + 12u) + 22u)) != 0)
            {
                result = (mask & r_u16(r_u32(cell + 4u))) != 0 ? 1 : 2;
                w_u8(query + 148u, result);
            }
            else
            {
                w_u32(query + 120u, current < other_end ? current : other_end);
                result = sub_80050B88(r_u32(cell + 8u), query);
            }
        }
        if (current == last) break;
        ob_step_spatial_cell(cell, 1u, r_u32(query + 348u));
        current = last;
        coordinate = r_u32(query + 200u) + r_u32(query + 356u);
    }
    ob_draft_scratch_release(cell);
    return result;
}



sint32 sub_8004A048(uint32 a1, uint32 a2, sint32 a3, sint32 a4)
{
    FUNCTION_MARKER(0x8004a048u, "SLES_008.65");
  uint32 v4;
  sint32 v9;
  uint32 v10;
  uint32 v11;
  uint32 v12;
  sint32 v13;
  sint32 v14;
  sint32 v15;
  sint32 v16;
  sint32 v17;
  sint32 v18;
  sint32 result;
  v4 = (uint32)((sint32)r_u32(0x80077140u));
  v9 = 0;
  if (((sint32)(uint32)collision_slots.highest < 0))
    return 0;
  while (1)
  {
    v10 = (uint32)(r_u32(v4));
    v11 = (r_u32(((v4 += 4u) - 4u)) == 0);
    if (((!v11 && !r_u32((v10 + (7) * 4u))) && ((r_u32((v10 + (34) * 4u)) & a3) != 0)))
    {
      v12 = (uint32)(r_u32((v10 + (8) * 4u)));
      update_node_position(v12, a4);
      v13 = r_u32((v10 + (19) * 4u));
      v14 = (sint32)((uint32)((sint32)r_u32((v12 + (30) * 4u))) + (uint32)(r_u32((v10 + (22) * 4u))));
      if (((r_s32(a1) < (sint32)((uint32)(v14) + (uint32)(v13))) && ((sint32)((uint32)(v14) - (uint32)(v13)) < r_s32(a2))))
      {
        v15 = r_u32((v10 + (21) * 4u));
        v16 = (sint32)((uint32)((sint32)r_u32((v12 + (32) * 4u))) + (uint32)(r_u32((v10 + (24) * 4u))));
        if (((r_s32((a1 + (2) * 4u)) < (sint32)((uint32)(v16) + (uint32)(v15))) && ((sint32)((uint32)(v16) - (uint32)(v15)) < r_s32((a2 + (2) * 4u)))))
        {
          v17 = r_u32((v10 + (20) * 4u));
          v18 = (sint32)((uint32)((sint32)r_u32((v12 + (31) * 4u))) + (uint32)(r_u32((v10 + (23) * 4u))));
          if ((r_s32((a1 + (1) * 4u)) < (sint32)((uint32)(v18) + (uint32)(v17))))
          {
            result = (0u - (uint32)(1));
            if (((sint32)((uint32)(v18) - (uint32)(v17)) < r_s32((a2 + (1) * 4u))))
              break;
          }
        }
      }
    }
    if (((sint32)(uint32)collision_slots.highest < ++v9))
      return 0;
  }

  return result;
}


sint32 sub_80024938(void)
{
    FUNCTION_MARKER(0x80024938u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_8004B70C */
    /* TODO: Bind external adapter for sub_80045D44 */
    /* TODO: Bind external adapter for sub_80054CA8 */
    /* TODO: Bind external adapter for sub_80034530 */
    /* TODO: Bind external adapter for sub_800544EC */
    /* TODO: Bind external adapter for sub_80063FF8 */
  sint32 v3;
  uint32 v4;
  if (game_session.level >= CAMPAIGN_LEVELS)
  {
    music.level_track = 3u + (game_session.level - CAMPAIGN_LEVELS) % 3u;
  }
  else
  {
    music.level_track = 6u + (game_session.level >> 2) * 5u + (game_session.level & 1u);
  }
  music.requested_track = music.level_track;
  music_play((sint32)music.level_track, 1);
  music_set_volume(game_options.music_volume);
  ob_draft_unresolved_call(0x8001df34u, 1u, game_options.effects_volume);
  w_u32(0x800C546C, 0);
  v3 = 0;
  if ((sint8)game_session.player_count)
  {
    v4 = 0x8006C138u;
    do
    {
      w_u32(v4, 0);
      ++v3;
      ((v4 += 4u));
    }
    while ((v3 < (uint8)((sint8)game_session.player_count)));
  }
  w_u32(0x8006C134u, 0);
  ob_draft_unresolved_call(0x8009450Cu, 2u, 0u, 0u);
  actor_scan_init();
  ob_native_pump();
  ob_draft_unresolved_call(0x800C190Cu, 0u);
  ob_draft_unresolved_call(0x8004b70cu, 0u);
  player_inputs[0].packet = 0;
  player_inputs[1].packet = 0;
  simulation_ms = 0;
  last_light_tick_ms = 0;
  round_state.frame_count = 0;
  round_state.game_over = 0;
  w_u32(0x800C8358, 0);
  w_u32(0x800D5C8C, 0);
  w_u16(0x80089B24, 0);
  ob_draft_unresolved_call(0x800A309Cu, 0u);
  ob_draft_unresolved_call(0x80045d44u, 0u);
  ob_draft_unresolved_call(0x80054ca8u, 0u);
  ob_stamp_object_records();
  ob_draft_unresolved_call(0x800923F8u, 0u);
  ob_draft_unresolved_call(0x800ADAC8u, 0u);
  start_player_round();
  ob_draft_unresolved_call(0x800C15E4u, 0u);
  sub_800544EC();
  ob_draft_unresolved_call(0x80063ff8u, 1u, 0);
  scene_random_seed(0u);
  sub_800224A0();
  return sub_800224A0();
}


uint32 sub_800487B8(uint32 a1)
{
    FUNCTION_MARKER(0x800487b8u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_80048FEC */
    /* TODO: Bind external adapter for sub_80048B60 */
  uint32 v2;
  sint32 v3;
  uint32 v4;
  uint32 result;
  v2 = (uint32)(r_u32((a1 + (5) * 4u)));
  v3 = sub_80048FEC(a1);
  if ((v3 != 0x7FFFFFFF))
  {
    v4 = r_u32(v2);
    w_u32((v2 + (1) * 4u), v3);
    result = (v4 & 0xFFFF7FFF);
    w_u32(v2, result);
    return result;
  }
  w_u32(v2, ((uint32)(r_u32(v2)) | (uint32)(0x8000u)));
  if (((r_u32((a1 + (15) * 4u)) || r_u32((a1 + (16) * 4u))) || r_u32((a1 + (17) * 4u))))
  {
    ob_draft_unresolved_call(0x80048b60u, 1u, a1);
    if (((((sint32)(r_u32((a1 + (21) * 4u))) < (sint32)(r_u32((a1 + (6) * 4u)))) && ((sint32)(r_u32((a1 + (22) * 4u))) < (sint32)(r_u32((a1 + (7) * 4u))))) && ((sint32)(r_u32((a1 + (23) * 4u))) < (sint32)(r_u32((a1 + (8) * 4u))))))
    {
      if ((((r_u32((a1 + (24) * 4u)) || ((r_u32((a1 + (18) * 4u)) & 0x80000000) != 0)) && (r_u32((a1 + (25) * 4u)) || ((r_u32((a1 + (19) * 4u)) & 0x80000000) != 0))) && (r_u32((a1 + (26) * 4u)) || ((r_u32((a1 + (20) * 4u)) & 0x80000000) != 0))))
      {
        sub_80048D2C(a1);
        result = ((uint32)(r_u32((a1 + (27) * 4u))) + (uint32)(1));
      }
      else
      {
        result = 2147483393;
      }
    }
    else
    {
      result = 2147483393;
    }
  }
  else
  {
    if (((((r_u32((a1 + (18) * 4u)) & 0x80000000) != 0) && ((r_u32((a1 + (19) * 4u)) & 0x80000000) != 0)) && ((r_u32((a1 + (20) * 4u)) & 0x80000000) != 0)))
    {
      result = r_u32(a1);
      w_u32((v2 + (1) * 4u), r_u32(a1));
      return result;
    }
    result = 2147483393;
  }
  w_u32((v2 + (1) * 4u), result);
  return result;
}


sint32 sub_80042424(uint32 a1)
{
    FUNCTION_MARKER(0x80042424u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_80040E28 */
    /* TODO: Bind external adapter for sub_800257A0 */
    uint32 local_objects = ob_draft_scratch_acquire(40u);
  sint32 v2;
  uint32 v3;
  sint32 v4;
  sint32 v5;
  uint32 v6;
  sint32 v7;
  sint32 v8;
  uint32 v9;
  sint32 v10;
  uint32 v11;
  sint32 result;
  sint32 v13;
  ;
  v2 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(48))));
  if (v2)
    sub_80042424(v2);
  v3 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(24))));
  if ((((sint32)r_u32(v3) & 3) != 0))
  {
    v4 = sub_800257CC(r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(24)))));
  }
  else
  {
    (w_u16((uint32)((sint32)((uint32)((sint32)r_u32(v3)) - (uint32)(6))), (r_u16((uint32)((sint32)((uint32)((sint32)r_u32(v3)) - (uint32)(6)))) + 1u)), r_u16((uint32)((sint32)((uint32)((sint32)r_u32(v3)) - (uint32)(6)))));
    v4 = (sint32)r_u32(v3);
  }
  v5 = (r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(2)))) & 0x8000);
  w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(24))), v4);
  if (v5)
  {
    ob_draft_unresolved_call(0x80040e28u, 1u, a1);
    v6 = v3;
  }
  else
  {
    v7 = 0;
    if (r_u32((uint32)((sint32)((uint32)(v4) + (uint32)(72)))))
    {
      do
      {
        v8 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(24))));
        if ((r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(20)))) >= r_u32((uint32)((sint32)((uint32)(v8) + (uint32)(76))))))
          break;
        w_u32(((local_objects + 0u) + (v7) * 4u), r_u32((uint32)((sint32)((uint32)(v8) + (uint32)(72)))));
        v9 = r_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(24))))) + (uint32)(72))));
        if (((r_u32(v9) & 3) != 0))
        {
          v10 = sub_800257CC((sint32)(v9));
        }
        else
        {
          (w_u16((uint32)(((uint32)(r_u32(v9)) - (uint32)(6))), (r_u16((uint32)(((uint32)(r_u32(v9)) - (uint32)(6)))) + 1u)), r_u16((uint32)(((uint32)(r_u32(v9)) - (uint32)(6)))));
          v10 = r_u32(r_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(24))))) + (uint32)(72)))));
        }
        w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(24))), v10);
        ++v7;
      }
      while (r_u32((uint32)((sint32)((uint32)(v10) + (uint32)(72)))));
      sub_8003858C(a1);
      if ((v7 > 0))
      {
        v11 = (uint32)((((local_objects + 0u) + ((sint32)((uint32)(v7) - (uint32)(1))) * 4u)));
        do
        {
          --v7;
          ob_draft_unresolved_call(0x800257a0u, 1u, r_u32(((v11 -= 4u) + 4u)));
        }
        while ((v7 > 0));
        v6 = v3;
        goto LABEL_20;
      }
    }
    else
    {
      sub_8003858C(a1);
    }
    v6 = v3;
  }
  LABEL_20:
  w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(24))), v6);

  result = ob_draft_unresolved_call(0x800257a0u, 1u, v6);
  v13 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(44))));
  if (v13)
    { uint32 draft_return = sub_80042424(v13); ob_draft_scratch_release(local_objects);  return draft_return; }
  { uint32 draft_return = result; ob_draft_scratch_release(local_objects);  return draft_return; }
}


sint32 sub_8004719C(uint32 a1, sint32 a2)
{
    FUNCTION_MARKER(0x8004719cu, "SLES_008.65");
    /* TODO: Bind external adapter for sub_80047A60 */
  sint32 v4;
  sint32 v5;
  sint32 v6;
  sint32 v7;
  sint32 v8;
  uint32 v9;
  uint32 i;
  sint32 v11;
  sint32 v12;
  sint32 v13;
  sint32 v14;
  v4 = r_u32((a1 + (45) * 4u));
  v5 = r_u32((a1 + (48) * 4u));
  v6 = 0;
  w_u32((a1 + (47) * 4u), 0x7FFFFFFF);
  v7 = (sint32)r_u32(0x80077140u);
  w_u32((a1 + (48) * 4u), (0u - (uint32)(1)));
  v8 = ((v4 == 1)) ? (v5) : (0);
  v9 = (uint32)((sint32)((uint32)(v7) + (uint32)((sint32)((uint32)(4) * (uint32)(v8)))));
  for (i = (uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)((sint32)((uint32)(4) * (uint32)(r_u32((a1 + (6) * 4u))))) + (uint32)((sint32)r_u32(0x80077148u)))))) + (uint32)((sint32)((uint32)(8) * (uint32)(v8))))); v4; ++v8)
  {
    v11 = r_u32(v9);
    if ((r_u32(v9) && ((r_u32(i) & 0x8000) != 0)))
    {
      sub_800477B8(a1, r_u32(v9), a2, i);
      if (((r_u32(i) & 0x8000) != 0))
      {
        v12 = r_u32((i + (1) * 4u));
        if ((v12 < (sint32)r_u32((a1 + (47) * 4u))))
        {
          w_u32((a1 + (47) * 4u), v12);
          w_u32((a1 + (48) * 4u), r_u32((uint32)((sint32)((uint32)(v11) + (uint32)(24)))));
        }
        ++v6;
      }
      else
      {
        v13 = r_u32((i + (1) * 4u));
        if ((v13 < (sint32)r_u32((a1 + (49) * 4u))))
        {
          w_u32((a1 + (49) * 4u), v13);
          w_u32((a1 + (50) * 4u), r_u32((uint32)((sint32)((uint32)(v11) + (uint32)(24)))));
        }
        (w_u32((uint32)((sint32)((uint32)(v11) + (uint32)(184))), (r_u32((uint32)((sint32)((uint32)(v11) + (uint32)(184)))) - 1u)), r_u32((uint32)((sint32)((uint32)(v11) + (uint32)(184)))));
      }
      if (((--v4 == 1) && (v8 < v5)))
      {
        v14 = (sint32)((uint32)((sint32)((uint32)(v5) - (uint32)(v8))) - (uint32)(1));
        v8 = (sint32)((uint32)(v5) - (uint32)(1));
        i += ((sint32)((uint32)(2) * (uint32)(v14))) * 4u;
        v9 += (v14) * 4u;
      }
    }
    i += (2) * 4u;
    ((v9 += 4u));
  }

  w_u32((a1 + (45) * 4u), v6);
  return ob_draft_unresolved_call(0x80047a60u, 1u, a1);
}


sint32 sub_80027274(uint32 a1, sint32 a2)
{
    FUNCTION_MARKER(0x80027274u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_8002755C */
    /* TODO: Bind external adapter for sub_800277D0 */
    /* TODO: Bind external adapter for nullsub_22 */
    /* TODO: Bind external adapter for sub_8002785C */
    /* TODO: Bind external adapter for sub_80026950 */
    /* TODO: Bind external adapter for sub_80027810 */
  uint32 v5;
  uint32 v6;
  sint32 v7;
  sint32 i;
  sint32 v9;
  sint32 v10;
  sint32 v11;
  sint32 v12;
  if ((((r_u8((uint32)((sint32)((uint32)(a1) + (uint32)(32)))) & 1) != 0) && !(r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(34)))))))
    return ob_draft_unresolved_call(0x8002755cu, 2u, a1, (uint32)a2);
  v5 = ((sint32)((uint32)(a2) + (uint32)(7)) & 0xFFFFFFFC);
  ob_draft_unresolved_call(0x800277d0u, 2u, a1, 2);
  v6 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(16))));
  v7 = a1;
  LABEL_5:
  for (i = (v6 < v5); i; i = (v6 < v5))
  {
    v9 = r_u32((uint32)((sint32)((uint32)(v7) + (uint32)(4))));
    if (((r_u8((uint32)((sint32)((uint32)(v9) + (uint32)(32)))) & 0x80) == 0))
    {
      if ((r_u8(v9 + 32u) & 3) == 0 || r_u16(v9 + 34u) || ((v7 = r_u32(v7 + 4u)), r_u16(v9 + 36u)))
      {
        v7 = v9;
        ob_draft_unresolved_call(0x800279ccu, 0u);
      }
      v6 += (sint32)((uint32)(40) + (uint32)(r_u32((uint32)((sint32)((uint32)(v7) + (uint32)(16))))));
      w_u16((uint32)((sint32)((uint32)(v7) + (uint32)(34))), ((uint32)(r_u16((uint32)((sint32)((uint32)(v9) + (uint32)(34))))) + (uint32)(1)));
      goto LABEL_5;
    }
    ob_draft_unresolved_call(0x8002785cu, 1u, r_u32((uint32)((sint32)((uint32)(v7) + (uint32)(4)))));
    if ((v5 < ((uint32)(((uint32)(v6) + (uint32)(r_u32((uint32)((sint32)((uint32)(v9) + (uint32)(16))))))) + (uint32)(40))))
    {
      v10 = 56;
      if ((((uint32)(v5) - (uint32)(v6)) >= 0x38))
        v10 = ((uint32)(v5) - (uint32)(v6));
      sub_800271EC(v9, (sint32)((uint32)(v10) - (uint32)(40)));
    }
    v11 = r_u32((uint32)((sint32)((uint32)(v9) + (uint32)(16))));
    v6 += (sint32)((uint32)(40) + (uint32)(v11));
    w_u32((uint32)((sint32)((uint32)(v7) + (uint32)(20))), ((uint32)(r_u32((uint32)((sint32)((uint32)(v7) + (uint32)(20))))) + (uint32)((sint32)((uint32)(40) + (uint32)(v11)))));
    ob_draft_unresolved_call(0x80026950u, 1u, v7);
  }


  while ((r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(16)))) < v5))
  {
    v12 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(4))));
    (w_u16((uint32)((sint32)((uint32)(v12) + (uint32)(34))), (r_u16((uint32)((sint32)((uint32)(v12) + (uint32)(34)))) - 1u)), r_u16((uint32)((sint32)((uint32)(v12) + (uint32)(34)))));
    sub_8002744C(v12);
    ob_draft_unresolved_call(0x80026950u, 1u, a1);
  }

  sub_800271EC(a1, a2);
  return ob_draft_unresolved_call(0x80027810u, 2u, a1, 2);
}


sint32 sub_80022E78(void)
{
    FUNCTION_MARKER(0x80022e78u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_8002CCC8 */
    /* TODO: Bind external adapter for sub_8005BAE8 */
    /* TODO: Bind external adapter for sub_8005BA48 */
  w_u32(0x800896C0, 256);
  w_u32(0x800881A0, 384);
  ob_draft_unresolved_call(0x8002ccc8u, 7u, 0x80084A58u, 0xFFFFFF40u, 0xFFFFFF80u, 192u, 128u, 192u, 128u);
  ob_draft_unresolved_call(0x8005bae8u, 1u, (0u - (uint32)(2146908472)));
  ob_draft_unresolved_call(0x8005bae8u, 1u, (0u - (uint32)(2146906256)));
  w_u8(0x8008C6CC, 0);
  w_u8(0x8008C6CD, 0);
  w_u8(0x8008C6CE, 0);
  w_u16(0x8008C6D0, 0);
  w_u16(0x8008C6D2, 0);
  w_u16(0x8008C6D4, 384);
  w_u16(0x8008C6D6, 0);
  w_u16(0x8008C6D8, 0);
  w_u16(0x8008C6DA, 256);
  w_u16(0x8008C6DC, 384);
  w_u16(0x8008C6DE, 256);
  w_u8(0x8008CF74, 0);
  w_u8(0x8008CF75, 0);
  w_u8(0x8008CF76, 0);
  w_u16(0x8008CF78, 0);
  w_u16(0x8008CF7A, 0);
  w_u16(0x8008CF7C, 384);
  w_u16(0x8008CF7E, 0);
  w_u16(0x8008CF80, 0);
  w_u16(0x8008CF82, 256);
  w_u16(0x8008CF84, 384);
  w_u16(0x8008CF86, 256);
  ob_draft_unresolved_call(0x8005bae8u, 1u, (0u - (uint32)(2146920296)));
  w_u8(0x8008989C, 0);
  w_u8(0x8008989D, 0);
  w_u8(0x8008989E, 0);
  w_u16(0x800898A0, 0);
  w_u16(0x800898A2, 0);
  w_u16(0x800898A4, 384);
  w_u16(0x800898A6, 0);
  w_u16(0x800898A8, 0);
  w_u16(0x800898AA, 256);
  w_u16(0x800898AC, 384);
  w_u16(0x800898AE, 256);
  ob_draft_unresolved_call(0x800425ecu, 7u, 0x8008CED0u, 0xFFFFFF40u, 0xFFFFFF80u, 192u, 128u, 192u, 128u);
  ob_draft_unresolved_call(0x8005bae8u, 1u, (0u - (uint32)(2146920704)));
  w_u8(0x80089704, 0);
  w_u8(0x80089705, 0);
  w_u8(0x80089706, 0);
  w_u16(0x80089708, 0);
  w_u16(0x8008970A, 0);
  w_u16(0x8008970C, 384);
  w_u16(0x8008970E, 0);
  w_u16(0x80089710, 0);
  w_u16(0x80089712, 256);
  w_u16(0x80089714, 384);
  w_u16(0x80089716, 256);
  ob_draft_unresolved_call(0x8005bae8u, 1u, (0u - (uint32)(2146920072)));
  w_u8(0x8008997C, 0);
  w_u8(0x8008997D, 0);
  w_u8(0x8008997E, 0);
  w_u16(0x80089980, 0);
  w_u16(0x80089982, 0);
  w_u16(0x80089984, 384);
  w_u16(0x80089986, 0);
  w_u16(0x80089988, 0);
  w_u16(0x8008998A, 256);
  w_u16(0x8008998C, 384);
  w_u16(0x8008998E, 256);
  ob_draft_unresolved_call(0x8005ba48u, 2u, (0u - (uint32)(2146920704)), 1);
  return ob_draft_unresolved_call(0x8005ba48u, 2u, (0u - (uint32)(2146920072)), 1);
}
