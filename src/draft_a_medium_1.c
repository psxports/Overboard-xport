#include "native_heap.h"
#include "collision_slots.h"
#include "sprite_packets.h"
#include "memory_frontier.h"
#include "world_grid.h"
#include "session.h"
#include "scene_matrices.h"
#include "sound.h"
#include "game_clock.h"
#include "frame.h"
#include "fixed_angles.h"
#include "draft_signatures.h"
#include "native_runtime.h"
#include "native_cd_toc.h"
#include "psx.h"

/* Unverified draft bodies */

uint32 sub_80031FEC(void)
{
    FUNCTION_MARKER(0x80031fecu, "SLES_008.65");
  sint32 v0;
  sint32 v1;
  sint32 v2;
  sint32 v3;
  sint32 result;
  v0 = sub_8002D98C(480);
  v1 = 0;
  v2 = 0;
  v3 = (sint32)(0u - (uint32)(2146906144));
  w_u32(0x80077404u, v0);
  w_u16(0x80077550u, 0);
  w_u16(0x80077346u, 0);
  w_u16(0x800775a2u, 0);
  clip_queue.object_count = 0;
  do
  {
    w_u16((uint32)(v3), v1);
    w_u32((uint32)((sint32)((uint32)(v2) - (uint32)(2146926168))), 0);
    v2 = ((uint32)(v2) + (uint32)(8));
    result = ((sint32)(++v1) < (sint32)(24));
    v3 = ((uint32)(v3) + (uint32)(2));
  }
  while (((sint32)(v1) < (sint32)(24)));
  w_u16(0x800773c4u, 0);
  return result;
}


uint32 sub_8004CDF4(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x8004cdf4u, "SLES_008.65");
  sint32 result;
  sint32 v5;
  sint32 v6;
  result = sub_80041B74();
  v5 = r_u32((uint32)((sint32)((uint32)((sint32)((uint32)(4) * (uint32)(a1))) - (uint32)(2146941544))));
  v6 = 0;
  if (v5)
  {
    result = sub_8004CE64(v5, a2);
    v6 = result;
  }
  if (v6)
    return sub_800423D8();
  return result;
}


uint32 sub_800170F8(uint32 a1)
{
    FUNCTION_MARKER(0x800170f8u, "SLES_008.65");
    if (a1 > 1u) ob_native_missing(0x800170F8u, 1u, a1);
  sint32 v1;
  uint32 v2;
  uint32 v3;
  sint32 result;
  w_u32(0x80065ff8u, a1);
  w_u32(0x80065ffcu, (sint32)r_u32(0x800117c4u));
  v1 = a1;
  cd_init();
  v2 = ((0x8006600cu + (v1) * 4u));
  v3 = ((0x80066000u + (v1) * 4u));
  do
  {
    result = sub_800171EC(r_u32(v2), r_u32(0x80065FFCu));
    w_u32(v3, result);
  }
  while (!result);
  ob_native_overlay_loaded(a1);
  return result;
}


uint32 sub_8002D98C(uint32 a1)
{
    FUNCTION_MARKER(0x8002d98cu, "SLES_008.65");
    /* TODO: Bind external adapter for sub_8002DB80 */
  sint32 result;
  if (((sint32)r_u32(0x80077358u) < (uint32)(((uint32)(a1) + (uint32)((sint32)r_u32(0x80077354u))))))
  {
    ob_draft_unresolved_call(0x8002db80u, 4u, 22, 0x800109B4u, 0, 0);
    w_u32(0x80077474u, 0);
    return 0;
  }
  else
  {
    result = (sint32)r_u32(0x80077354u);
    w_u32(0x80077584u, (sint32)r_u32(0x80077354u));
    w_u32(0x80077354u, ((uint32)((sint32)r_u32(0x80077354u)) + (uint32)((((uint32)(a1) + (uint32)(3)) & 0xFFFFFFFC))));
  }
  return result;
}




uint32 sub_800271EC(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x800271ecu, "SLES_008.65");
  sint32 v3;
  sint32 v4;
  uint32 v5;
  sint32 result;
  uint32 v7;
  v3 = ((uint32)(((0u - (uint32)(a2)) & 3)) + (uint32)(4));
  v4 = ((uint32)(a2) + (uint32)(v3));
  v5 = ((uint32)(r_u32((uint32)(((uint32)(a1) + (uint32)(16))))) - (uint32)(v4));
  result = (v5 < 0x38);
  if ((v5 < 0x38))
  {
    w_u32((uint32)(((uint32)(a1) + (uint32)(20))), (sint32)((uint32)(v3) + (uint32)(v5)));
  }
  else
  {
    w_u32((uint32)(((uint32)(a1) + (uint32)(16))), v4);
    v7 = (uint32)(((uint32)(((uint32)(a1) + (uint32)(v4))) + (uint32)(40)));
    sub_8002691C((sint32)(v7), a1, ((uint32)(v5) - (uint32)(40)));
    result = sub_80027154(v7);
    w_u32((uint32)(((uint32)(a1) + (uint32)(20))), v3);
  }
  return result;
}


uint32 draw_frame_rate(void)
{
    FUNCTION_MARKER(0x800231E4u, "SLES_008.65");
    if (show_fps)
    {
        sint32 elapsed = (sint32)(simulation_ms - fps_previous_ms);
        char text[24];
        if (elapsed <= 0)
            elapsed = 1;
        snprintf(text, sizeof(text), "fps:%d", 1000 / elapsed);
        ob_native_pump();
        ob_append_text_glyphs(text, 282, 13);
    }
    fps_previous_ms = simulation_ms;
    return fps_previous_ms;
}




uint32 sub_80046CDC(uint32 a1)
{
    FUNCTION_MARKER(0x80046cdcu, "SLES_008.65");
    /* TODO: IDA supplied excess carriers to sub_80047B24; frozen prototype governs the draft call */
  sint32 v2;
  sint32 v3;
  sint32 v4;
  uint32 v5;
  sint32 v6;
  v2 = (sint32)r_u32(0x80077140u);
  v3 = r_u32((a1 + (6) * 4u));
  w_u32((a1 + (49) * 4u), 0x7FFFFFFF);
  w_u32((a1 + (47) * 4u), 0x7FFFFFFF);
  v4 = (sint32)r_u32(0x80077148u);
  w_u32((a1 + (50) * 4u), (sint32)(0u - (uint32)(1)));
  w_u32((a1 + (48) * 4u), (sint32)(0u - (uint32)(1)));
  w_u32((a1 + (45) * 4u), 0);
  v5 = r_u32((uint32)((sint32)((uint32)((sint32)((uint32)(4) * (uint32)(v3))) + (uint32)(v4))));
  v6 = 0;
  if (((sint32)(v3) > (sint32)(0)))
  {
    do
    {
      if (((r_u32(v5) & 0x8000) != 0))
        (w_u32((uint32)(((uint32)(r_u32((uint32)(v2))) + (uint32)(184))), (r_u32((uint32)(((uint32)(r_u32((uint32)(v2))) + (uint32)(184)))) - 1u)), r_u32((uint32)(((uint32)(r_u32((uint32)(v2))) + (uint32)(184)))));
      w_u32(v5, 128);
      w_u32((v5 + (1) * 4u), 0x7FFFFFFF);
      v5 += (2) * 4u;
      ++v6;
      v2 = ((uint32)(v2) + (uint32)(4));
    }
    while ((v6 < (sint32)r_u32((a1 + (6) * 4u))));
  }
  return sub_80047B24(a1);
}


void sub_8004A48C(uint32 a1)
{
    FUNCTION_MARKER(0x8004a48cu, "SLES_008.65");
  sint32 v2;
  v2 = (sint32)r_u32(0x80077354u);
  sub_800352B4((uint32)((0x80073900u)));
  w_u32(0x80077574u, (sint32)(0u - (uint32)(2146960680)));
  sub_8004E310((0x80073900u), a1);
  ob_restore_heap_pointer((uint32)v2);
  sub_800352B4((uint32)((0x80073954u)));
  w_u32(0x80077574u, (sint32)(0u - (uint32)(2146960488)));
  sub_8004E310((0x80073954u), a1);
  ob_restore_heap_pointer((uint32)v2);
  sub_800352B4((uint32)((0x800739a8u)));
  w_u32(0x80077574u, (sint32)(0u - (uint32)(2146960296)));
  sub_8004E310((0x800739a8u), a1);
  ob_restore_heap_pointer((uint32)v2);
}


uint32 load_texture_pair(uint32 a1)
{
    FUNCTION_MARKER(0x80034910u, "SLES_008.65");
  sint32 v2;
  sint16 v3;
  sint32 v4;
  sint16 v5;
  sint32 result;
  v2 = r_u32(a1);
  v3 = r_u16((uint32)(((uint32)(r_u32(a1)) + (uint32)(6))));
  w_u32(0x80077578u, 0);
  w_u32(0x8007742cu, 0);
  w_u32(0x80077464u, 0);
  w_u32(0x800773a8u, 0);
  if (((v3 & 0xE000) != 0))
    sub_80033FB0(v2);
  v4 = sub_80027D78(r_u32((uint32)((sint32)((uint32)(v2) + (uint32)(16)))));
  v5 = sub_80027D78(r_u32((uint32)((sint32)((uint32)(v2) + (uint32)(20)))));
  sub_800256CC(r_u32((uint32)((sint32)((uint32)(v2) + (uint32)(16)))));
  sub_800256CC(r_u32((uint32)((sint32)((uint32)(v2) + (uint32)(20)))));
  result = sub_80026758(a1);
  w_u32(a1, (sint32)((uint32)((sint32)((uint32)((sint32)((uint32)(v4) << (uint32)(17))) + (uint32)((sint32)((uint32)(4) * (uint32)((v5 & 0x7FFF)))))) + (uint32)(2)));
  return result;
}


uint32 sub_800444F4(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x800444f4u, "SLES_008.65");
  sint32 v4;
  sint32 v5;
  sint32 v6;
  sint16 v7;
  uint32 result;
  v4 = r_u32((uint32)(((uint32)(a1) + (uint32)(52))));
  sub_800454BC(v4);
  update_node_position(v4, a2);
  sub_8002F9C4(((uint32)(a1) + (uint32)(64)), (sint32)((uint32)(v4) + (uint32)(54)));
  SCENE_POSITION position = {r_u32((uint32)v4 + 108u), r_u32((uint32)v4 + 112u), r_u32((uint32)v4 + 116u)};
  set_geometry_translation((uint32)a1 + 64u, position);
  v5 = r_u32((uint32)(((uint32)(a1) + (uint32)(148))));
  v6 = r_u32((uint32)(((uint32)(a1) + (uint32)(152))));
  v7 = r_u16((uint32)(((uint32)(a1) + (uint32)(160))));
  w_u32((uint32)(((uint32)(a1) + (uint32)(100))), r_u32((uint32)(((uint32)(a1) + (uint32)(144)))));
  w_u32((uint32)(((uint32)(a1) + (uint32)(104))), v5);
  w_u32((uint32)(((uint32)(a1) + (uint32)(108))), v6);
  w_u16((uint32)(((uint32)(a1) + (uint32)(140))), v7);
  if (((r_u32((uint32)((sint32)((uint32)(v4) + (uint32)(160)))) & 4) != 0))
    result = (r_u32((uint32)(((uint32)(a1) + (uint32)(112)))) | 0x100);
  else
    result = (r_u32((uint32)(((uint32)(a1) + (uint32)(112)))) & 0xFFFFFEFF);
  w_u32((uint32)(((uint32)(a1) + (uint32)(112))), result);
  return result;
}


uint32 sub_80046D98(uint32 a1)
{
    FUNCTION_MARKER(0x80046d98u, "SLES_008.65");
  sint32 v1;
  sint32 v2;
  uint32 v3;
  uint32 v4;
  sint32 v5;
  sint32 result;
  sint32 i;
  sint32 v8;
  uint32 v9;
  v1 = r_u32((uint32)(((uint32)(a1) + (uint32)(24))));
  v2 = (sint32)((uint32)((sint32)((uint32)(4) * (uint32)(v1))) + (uint32)(4));
  v3 = (uint32)((sint32)((uint32)((sint32)r_u32(0x80077140u)) + (uint32)(v2)));
  v4 = (uint32)((sint32)((uint32)((sint32)r_u32(0x80077148u)) + (uint32)(v2)));
  v5 = (sint32)((uint32)(v1) + (uint32)(1));
  result = ((sint32)((sint32)(uint32)collision_slots.highest) < (sint32)((sint32)((uint32)(v1) + (uint32)(1))));
  for (i = (sint32)((uint32)(8) * (uint32)(v1)); ((sint32)((sint32)(uint32)collision_slots.highest) >= (sint32)(v5)); ((v3 += 4u)))
  {
    v8 = (sint32)r_u32(v3);
    if ((sint32)r_u32(v3))
    {
      v9 = (uint32)(((uint32)(r_u32(v4)) + (uint32)(i)));
      uint32 previous_flags = r_u32(v9);
      w_u32(v9, 128);
      w_u32((v9 + (1) * 4u), 0x7FFFFFFF);
      sub_80047450((uint32)v8, a1, v9, previous_flags);
    }
    ((v4 += 4u));
    result = ((sint32)((sint32)(uint32)collision_slots.highest) < (sint32)(++v5));
  }

  return result;
}




void sub_8005F998(void)
{
    FUNCTION_MARKER(0x8005f998u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_8005FB18 */
  uint32 v1;
  v1 = (0x800771f8u);
  do
    w_u32(((v1 += 4u) - 4u), 0);
  while (((uint32)(v1) < 0x8008D018));
  w_u32(0x80075ea4u, (sint32)((uint32)((sint32)((uint32)((sint32)((uint32)((sint32)r_u32(0x80075ec4u)) - (uint32)(8))) - (uint32)((sint32)r_u32(0x80075ec0u)))) - (uint32)(878440)));
  w_u32(0x80075ea0u, (sint32)(0u - (uint32)(2146605208)));
  /* Native entry has no guest return-address continuation to save */
  ob_draft_unresolved_call(0x8005FB18, 2, 0x800D676C, r_u32(0x80075EA4));
  sub_80022CD4();
}



uint32 sub_8004735C(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x8004735cu, "SLES_008.65");
  sint32 v4;
  sint32 v5;
  sint32 result;
  uint32 v7;
  uint32 v8;
  sint32 v9;
  sint32 v10;
  v4 = r_u32((uint32)(((uint32)(a1) + (uint32)(24))));
  v5 = r_u32((uint32)(((uint32)(a1) + (uint32)(184))));
  result = (sint32)((uint32)((sint32)((uint32)(4) * (uint32)(v4))) + (uint32)(4));
  v7 = (uint32)((sint32)((uint32)((sint32)r_u32(0x80077140u)) + (uint32)(result)));
  v8 = (uint32)((sint32)((uint32)((sint32)r_u32(0x80077148u)) + (uint32)(result)));
  if (v5)
  {
    v9 = (sint32)((uint32)(8) * (uint32)(v4));
    do
    {
      v10 = r_u32(v7);
      if (r_u32(v7))
      {
        uint32 collision_pair = r_u32(v8) + (uint32)v9;
        uint32 previous_flags = r_u32(collision_pair);
        result = previous_flags & 0x8000u;
        if (result)
        {
          --v5;
          sub_800477B8(r_u32(v7), a1, a2, ((uint32)(r_u32(v8)) + (uint32)(v9)));
          result = sub_80047450((uint32)v10, a1, collision_pair, previous_flags);
        }
      }
      ((v8 += 4u));
      ((v7 += 4u));
    }
    while (v5);
  }
  return result;
}


uint32 sub_8004EEF4(uint32 input, uint32 output)
{
    FUNCTION_MARKER(0x8004eef4u, "SLES_008.65");
    uint32 locals = ob_draft_scratch_acquire(72u);
    uint32 camera = r_u32(0x800775D0u);
    uint32 axis;
    uint32 result;

    for (axis = 0u; axis < 3u; ++axis)
        w_u32(locals + axis * 4u,
            r_u32(input + axis * 4u) - r_u32(camera + 24u + axis * 4u));
    sub_8002FE50(locals, camera, locals + 16u);
    /* SetTransMatrix reads the translation after the packed rotation */
    for (axis = 0u; axis < 3u; ++axis)
    {
        sint32 coordinate = (sint32)r_u32(locals + 16u + axis * 4u) >> 3;
        w_u32(locals + 16u + axis * 4u, (uint32)coordinate);
        w_u32(locals + 52u + axis * 4u, (uint32)coordinate);
    }
    ob_draft_unresolved_call(0x8005F428u, 1u, locals + 32u);
    SetRotMatrix(&view_rotation);
    ob_native_pump();
    sub_8005F488(r_u32(r_u32(0x800770C0u) + 8u));
    ob_draft_unresolved_call(0x8005F888u, 4u,
        0x800771ACu, output, locals + 64u, locals + 68u);
    result = r_u32(0x800896C0u) - r_u16(output + 2u);
    w_u16(output + 2u, result);
    ob_draft_scratch_release(locals);
    return result;
}


uint32 sub_8004E3B0(void)
{
    FUNCTION_MARKER(0x8004e3b0u, "SLES_008.65");
  sint32 v0;
  uint32 v1;
  sint32 v2;
  sint32 result;
  sub_800427AC();
  v0 = (sint32)r_u32(0x80077590u);
  w_u32(0x80077590u, (sint32)(0u - (uint32)(2146921024)));
  sub_8002DC10((uint32)(0x800898B0));
  v1 = (uint32)((sint32)r_u32(0x800775d0u));
  w_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x800775d0u)) + (uint32)(48))), ((uint32)(r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x800775d0u)) + (uint32)(48))))) & (uint32)(~0x20u)));
  sub_80042928(v1, (sint32)(0u - (uint32)(2146920272)));
  v2 = r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x800775d0u)) + (uint32)(48))));
  w_u32(0x80077590u, v0);
  w_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x800775d0u)) + (uint32)(48))), (v2 | 0x20));
  w_u16(0x80083EA0, ((sint32)((sint16)((sint32)r_u32(0x800898B0))) >> 2));
  w_u16(0x80083EA2, ((sint32)((sint16)(r_u16(0x800898B6))) >> 2));
  w_u16(0x80083EA4, ((sint32)((sint16)(r_u16(0x800898BC))) >> 2));
  w_u16(0x80083EA6, ((sint32)((sint16)(r_u16(0x800898B2))) >> 2));
  w_u16(0x80083EA8, ((sint32)((sint16)(r_u16(0x800898B8))) >> 2));
  w_u16(0x80083EAA, ((sint32)((sint16)(r_u16(0x800898BE))) >> 2));
  w_u16(0x80083EAC, ((sint32)((sint16)(r_u16(0x800898B4))) >> 2));
  w_u16(0x80083EAE, ((sint32)((sint16)(r_u16(0x800898BA))) >> 2));
  result = (((uint32)(r_u16(0x800898C0)) << (uint32)(16)) >> 18);
  w_u16(0x80083EB0, ((sint32)((sint16)(r_u16(0x800898C0))) >> 2));
  return result;
}



uint32 dispatch_due_events(uint32 a1)
{
    FUNCTION_MARKER(0x80045d70u, "SLES_008.65");
    /* TODO Resolve the frozen release helper ABI without inventing unused incoming carriers */
  sint32 result;
  uint32 i;
  sint32 v4;
  sint32 v5;
  uint32 v6;
  sint32 v7;
  result = (sint32)(0u - (uint32)(2146920720));
  for (i = (uint32)((sint32)r_u32(0x800896F0)); ((sint32)r_u32(0x800896F0) != (sint32)(0u - (uint32)(2146920716))); i = (uint32)((sint32)r_u32(0x800896F0)))
  {
    v4 = (sint32)r_u32((i + (5) * 4u));
    if (v4)
    {
      v5 = (sint32)r_u32((i + (7) * 4u));
      result = ((sint32)a1 < v5);
      if (((sint32)a1 < v5))
        break;
      v6 = (uint32)((sint32)r_u32((i + (9) * 4u)));
      if (!v6)
        break;
      v7 = (sint32)r_u32((i + (8) * 4u));
      sub_80043C94(i);
      if (!(sint32)r_u32((i + (3) * 4u)))
        ob_draft_unresolved_call(0x80043C6Cu, 1u, i);
      event_time_ms = v5;
      result = ob_native_event_dispatch(v6, v4, v7, v5, i);
    }
    else
    {
      sub_80043C94(i);
      result = (sint32)r_u32((i + (3) * 4u));
      if (!result)
        result = ob_draft_unresolved_call(0x80043C6Cu, 1u, i);
    }
  }

  event_time_ms = a1;
  return result;
}


uint32 sub_8004434C(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x8004434Cu, "SLES_008.65");
    uint32 result = r_u32(a1 + 40u);
    w_u16(a1 + 58u, a2);
    w_u16(a1 + 60u, a3);
    if (result)
    {
        sub_800444F4(a1, view_sample_time);
        uint32 descriptor = ob_draft_scratch_acquire(24u);
        uint32 flags = a2 | r_u16(a1 + 56u);
        w_u16(descriptor, flags);
        w_u32(descriptor + 4u, r_u32(a1 + 40u));
        w_u32(descriptor + 8u, a1 + 64u);
        w_u32(descriptor + 12u, a1);
        w_u32(descriptor + 16u, 0x80044474u);
        uint32 depth = r_u32(a1 + 156u);
        if (depth != 0xFFFFFFFFu)
        {
            w_u32(descriptor + 20u, depth);
            w_u16(descriptor, flags | 0x8000u);
        }
        if (a3 & 4u)
            result = sub_80042B54(descriptor, (a3 >> 1u) & 1u, a3 & 1u);
        else
            result = sub_80041D7C(descriptor, (a3 >> 1u) & 1u, a3 & 1u);
        ob_draft_scratch_release(descriptor);
    }
    for (uint32 child = r_u32(a1 + 32u); child; child = r_u32(child + 28u))
    {
        result = r_u32(child + 44u);
        if (!result)
            result = sub_800442F0(child, a2 & 0xFFFFu, a3 & 0xFFFFu);
    }
    return result;
}


uint32 sub_80043EAC(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x80043eacu, "SLES_008.65");
    uint32 local_objects = ob_draft_scratch_acquire(4u);
  uint32 v4;
  sint32 v6;
  sint32 v7;
  uint32 i;
  sint32 v9;
  ;
  v4 = r_u32(a3);
  sub_80043600((uint32)(a1), a2, r_u32(r_u32(a3)));
  w_u32((uint32)(a1), (0x80077104u));
  w_u32((uint32)(((uint32)(a1) + (uint32)(24))), 0);
  w_u32((uint32)(((uint32)(a1) + (uint32)(28))), 0);
  w_u32((uint32)(((uint32)(a1) + (uint32)(32))), 0);
  w_u32((uint32)(((uint32)(a1) + (uint32)(40))), (sint32)r_u32((v4 + (3) * 4u)));
  w_u32((uint32)(((uint32)(a1) + (uint32)(48))), (sint32)r_u32((v4 + (2) * 4u)));
  v6 = (sint32)r_u32((v4 + (4) * 4u));
  w_u16((uint32)(((uint32)(a1) + (uint32)(56))), 128);
  w_u32((uint32)(((uint32)(a1) + (uint32)(36))), 0);
  w_u32((uint32)(((uint32)(a1) + (uint32)(52))), 0);
  w_u32((uint32)(((uint32)(a1) + (uint32)(144))), 0);
  w_u32((uint32)(((uint32)(a1) + (uint32)(148))), 0);
  w_u32((uint32)(((uint32)(a1) + (uint32)(152))), 0);
  w_u16((uint32)(((uint32)(a1) + (uint32)(160))), 256);
  w_u32((uint32)(((uint32)(a1) + (uint32)(156))), (sint32)(0u - (uint32)(1)));
  w_u32((uint32)(((uint32)(a1) + (uint32)(44))), v6);
  sub_8002DC10((uint32)(((uint32)(a1) + (uint32)(64))));
  w_u32(a3, r_u32(a3) + 20u);
  v7 = (sint32)((uint32)((sint32)r_u32((v4 + (1) * 4u))) - (uint32)(1));
  for (i = (uint32)(((uint32)(a1) + (uint32)(32))); (v7 != (sint32)(0u - (uint32)(1))); i = (uint32)((sint32)((uint32)((sint32)r_u32(local_objects + 0u)) + (uint32)(28))))
  {
    w_u32(local_objects + 0u, 0);
    sub_800262CC((local_objects + 0u), 164);
    sub_80043EAC((sint32)r_u32(local_objects + 0u), a1, a3);
    v9 = (sint32)r_u32(local_objects + 0u);
    w_u32((uint32)((sint32)((uint32)((sint32)r_u32(local_objects + 0u)) + (uint32)(24))), a1);
    w_u32(i, v9);
    --v7;
  }

  { uint32 draft_return = a1; ob_draft_scratch_release(local_objects);  return draft_return; }
}


uint32 sub_80016390(uint32 sprite, uint32 position, uint32 x_offset, uint32 y_offset)
{
    FUNCTION_MARKER(0x80016390u, "SLES_008.65");
    uint32 phase = game_session.level;
    uint32 result = (phase + 1u) & 3u;
    uint32 table;
    sint32 world_x, world_z, projected_x, projected_y;
    sint32 high_x, high_z, scale;
    if (result == 0u)
        return result;
    world_x = (sint32)(r_u32(position) + world_grid.origin_x);
    world_z = (sint32)(world_grid.origin_z - r_u32(position + 8u));
    high_x = (sint32)(((sint64)world_x * 0x68DB8BADLL) >> 32);
    high_z = (sint32)(((sint64)world_z * 0x68DB8BADLL) >> 32);
    table = 0x80065F98u + (phase - (phase >> 2)) * 6u;
    scale = r_s16(table + 4u);
    projected_x = (sint32)((uint32)((high_x >> 10) - (world_x >> 31)) - (uint32)(sint32)r_s8(table));
    projected_y = (sint32)((uint32)((high_z >> 10) - (world_z >> 31)) - (uint32)(sint32)r_s8(table + 1u));
    projected_x = (sint32)((uint32)projected_x * (uint32)scale);
    projected_y = (sint32)((uint32)projected_y * (uint32)scale);
    if (projected_x < 0)
        projected_x = (sint32)((uint32)projected_x + 4095u);
    if (projected_y < 0)
        projected_y = (sint32)((uint32)projected_y + 4095u);
    return ob_append_textured_glyph(sprite, 0u, 0u, 15u, 15u,
        (uint32)(projected_x >> 12) + (uint32)(sint32)r_s8(table + 2u) + 30u + x_offset,
        (uint32)(projected_y >> 12) + (uint32)(sint32)r_s8(table + 3u) + 22u + y_offset, 0u);
}


uint32 sub_800354C8(uint32 a1)
{
    FUNCTION_MARKER(0x800354C8u, "SLES_008.65");
    uint32 count = r_u16(a1 + 10u);
    w_u32(0x80077598u, a1);
    mesh_state.vertex_count = (uint16)(count);
    mesh_state.polygon_count = r_u16(a1 + 14u);
    mesh_state.edge_count = r_u16(a1 + 12u);
    mesh_state.stream_count = r_u16(a1 + 16u);
    mesh_state.indexed_attributes = r_u16(a1 + 18u);
    uint32 bytes = 4u * count;
    if (bytes >= geometry_scratch_remaining)
        w_u32(0x80077574u, sub_8002D98C(bytes));
    else
    {
        geometry_scratch_remaining = geometry_scratch_remaining - bytes;
        uint32 cursor = r_u32(0x80077530u);
        w_u32(0x80077574u, cursor);
        w_u32(0x80077530u, cursor + bytes);
    }
    bytes = (2u * (mesh_state.polygon_count + 3u * r_u16(a1)) + 3u) & 0xFFFFFFFCu;
    if (bytes >= geometry_scratch_remaining)
        w_u32(0x800775E4u, sub_8002D98C(bytes));
    else
    {
        geometry_scratch_remaining = geometry_scratch_remaining - bytes;
        uint32 cursor = r_u32(0x80077530u);
        w_u32(0x800775E4u, cursor);
        w_u32(0x80077530u, cursor + bytes);
    }
    bytes = 4u * mesh_state.stream_count;
    uint32 result;
    if (bytes >= geometry_scratch_remaining)
    {
        result = sub_8002D98C(bytes);
        w_u32(0x800773A4u, result);
    }
    else
    {
        geometry_scratch_remaining = geometry_scratch_remaining - bytes;
        uint32 cursor = r_u32(0x80077530u);
        w_u32(0x800773A4u, cursor);
        result = cursor + bytes;
        w_u32(0x80077530u, result);
    }
    w_u32(0x80077628u, 0u);
    return result;
}

uint32 sub_8004BF54(uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x8004BF54u, "SLES_008.65");
    uint32 map = r_u32(0x800665D8u);
    uint32 result = 0u;
    if ((map & 3u) != 0u)
        map = sub_800257CC(0x800665D8u);
    else
        w_u16(map - 6u, (uint16)(r_u16(map - 6u) + 1u));
    w_u32(0x80077644u, map);
    if ((sint32)x < 0 || (sint32)x >= (sint32)r_s16(map + 4u) * 16 ||
        (sint32)y < 0 || (sint32)y >= (sint32)r_s16(map + 6u) * 16)
        result = 3u;
    else
    {
        uint32 packed = ((x & 255u) | ((y & 255u) << 8)) << 16;
        uint32 cell = ob_draft_unresolved_call(0x8004B514u, 2u, packed, map);
        uint32 descriptor = r_u32(r_u32(0x80077644u) + 24u) + 24u * r_u8(cell);
        if (r_u32(descriptor) != 0u) result |= 2u;
        if (r_u32(descriptor + 8u) != 0u) result |= 1u;
        if (r_u8(cell + 1u) != 0u) result |= 4u;
    }
    sub_800257A0(0x800665D8u);
    return result;
}



uint32 sub_8004954C(uint32 a1)
{
    FUNCTION_MARKER(0x8004954cu, "SLES_008.65");
    uint32 local_objects = ob_draft_scratch_acquire(8u);
  sint32 v2;
  sint32 v3;
  sint32 v4;
  sint32 v5;
  sint32 v6;
  sint32 v7;
  sint32 v8;
  ;
  ;
  sint32 result;
  sint32 v12;
  sub_80048994((uint32)(a1));
  w_u16(0x80078ED8, 0);
  w_u16(0x80078EDA, 0);
  w_u16(0x80078EDC, 0);
  v2 = r_u32((uint32)(((uint32)(a1) + (uint32)(72))));
  v3 = r_u32((uint32)(((uint32)(a1) + (uint32)(76))));
  v4 = 1;
  if (((sint32)(v3) >= (sint32)(v2)))
  {
    if ((v3 == v2))
      v4 = 2;
    else
      v2 = r_u32((uint32)(((uint32)(a1) + (uint32)(76))));
  }
  v5 = r_u32((uint32)(((uint32)(a1) + (uint32)(80))));
  if (((sint32)(v5) >= (sint32)(v2)))
  {
    ++v4;
    if ((v5 != v2))
    {
      v2 = r_u32((uint32)(((uint32)(a1) + (uint32)(80))));
      v4 = 1;
    }
  }
  v6 = (uint16)((sint16)r_u16((0x80077134u + (v4) * 2u)));
  if ((r_u32((uint32)(((uint32)(a1) + (uint32)(72)))) == v2))
  {
    v7 = ((uint32)(v7) & ~((uint32)65535u << 0) | (((uint32)(v6) & 65535u) << 0));
    if ((r_u32((uint32)(((uint32)(a1) + (uint32)(48)))) == r_u32((uint32)(((uint32)(a1) + (uint32)(36))))))
      v7 = (sint32)(0u - (uint32)(v6));
    w_u16(0x80078ED8, v7);
  }
  if ((r_u32((uint32)(((uint32)(a1) + (uint32)(76)))) == v2))
  {
    v8 = ((uint32)(v8) & ~((uint32)65535u << 0) | (((uint32)(v6) & 65535u) << 0));
    if ((r_u32((uint32)(((uint32)(a1) + (uint32)(52)))) == r_u32((uint32)(((uint32)(a1) + (uint32)(40))))))
      v8 = (sint32)(0u - (uint32)(v6));
    w_u16(0x80078EDA, v8);
  }
  if ((r_u32((uint32)(((uint32)(a1) + (uint32)(80)))) == v2))
  {
    if ((r_u32((uint32)(((uint32)(a1) + (uint32)(56)))) == r_u32((uint32)(((uint32)(a1) + (uint32)(44))))))
      v6 = (sint32)(0u - (uint32)(v6));
    w_u16(0x80078EDC, v6);
  }
  w_u32(local_objects + 0u, r_u32((uint32)(((uint32)(a1) + (uint32)(4)))));
  w_u32(local_objects + 4u, r_u32((uint32)(((uint32)(a1) + (uint32)(8)))));
  result = 0;
  if (((sint32)(v2) < (sint32)(0)))
  {
    w_u32(r_u32((uint32)(((uint32)(a1) + (uint32)(20)))), ((r_u32(r_u32((uint32)(((uint32)(a1) + (uint32)(20))))) & 0xFFFFFFCF) | 0x20));
    v12 = r_u32(((local_objects + 0u) + (34) * 4u));
    w_u32(((local_objects + 0u) + (64) * 4u), (r_u32(((local_objects + 4u) + (34) * 4u)) & r_u32(((local_objects + 0u) + (41) * 4u))));
    result = 32;
    w_u32(((local_objects + 4u) + (64) * 4u), (v12 & r_u32(((local_objects + 4u) + (41) * 4u))));
  }
  else
  {
    w_u32(((local_objects + 0u) + (64) * 4u), 0);
    w_u32(((local_objects + 4u) + (64) * 4u), 0);
  }
  { uint32 draft_return = result; ob_draft_scratch_release(local_objects);  return draft_return; }
}



uint32 sub_80026D30(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80026d30u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_80026A0C */
  uint32 v2;
  uint32 v3;
  uint32 v4;
  uint32 result;
  uint32 v6;
  uint32 v7;
  sint32 i;
  v2 = r_u32((uint32)(((uint32)(a2) + (uint32)(24))));
  v3 = (((uint32)(a1) + (uint32)(7)) & 0xFFFFFFFC);
  if (((sint32)heap_accounting.available && (r_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x80077224u)) + (uint32)(8))))) + (uint32)(16)))) >= v3)))
  {
    LABEL_10:
    v6 = r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x80077224u)) + (uint32)(8))));

    v7 = (sint32)r_u32(0x8007721cu);
    for (i = (v6 < (sint32)r_u32(0x8007721cu)); (r_u32((uint32)(((uint32)(v6) + (uint32)(16)))) >= v3); i = (v6 < v7))
    {
      if (i)
        v7 = v6;
      v6 = r_u32((uint32)(((uint32)(v6) + (uint32)(8))));
    }

    sub_8002785C(v7);
    w_u32((uint32)(((uint32)(v7) + (uint32)(20))), 0);
    sub_800271EC(v7, a1);
    return v7;
  }
  if (((sint32)heap_accounting.available >= ((uint32)(v3) + (uint32)(40))))
  {
    LABEL_6:
    if ((r_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x80077224u)) + (uint32)(8))))) + (uint32)(16)))) < v3))
    {
      while (1)
      {
        ob_draft_unresolved_call(0x80026a0cu, 1u, v3);
        if ((r_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x80077224u)) + (uint32)(8))))) + (uint32)(16)))) >= v3))
          break;
        v4 = (evict_unlocked_block(((uint32)(r_u32(v2)) - (uint32)(40))) == 0);
        result = 0;
        if (v4)
          return result;
      }

    }

    goto LABEL_10;
  }
  while (1)
  {
    v4 = (evict_unlocked_block(((uint32)(r_u32(v2)) - (uint32)(40))) == 0);
    result = 0;
    if (v4)
      return result;
    if (((sint32)heap_accounting.available >= ((uint32)(v3) + (uint32)(40))))
      goto LABEL_6;
  }

}



uint32 sub_800477B8(uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    FUNCTION_MARKER(0x800477b8u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_80048610 */
    /* TODO: Bind external adapter for sub_80048418 */
  sint32 v4;
  sint32 v5;
  sint32 v6;
  sint32 result;
  uint32 v8;
  uint32 v9;
  v4 = r_u32(a4);
  v5 = (sint32)r_u32(0x800770f4u);
  v6 = (r_u32(a4) & 3);
  w_u32(a4, ((uint32)(r_u32(a4)) & (uint32)(0xBFFEFFFF)));
  result = 2;
  if ((v6 == 1))
  {
    v9 = (v4 & 0xF8);
    if ((v9 == 32))
    {
      ob_world_store_pair(a1, a2, a3, a4, (uint32)v5);
      sub_80048994(v5);
      return sub_800486E4(v5);
    }
    else
    {
      result = 8;
      if ((v9 < 0x21))
      {
        result = 16;
        if ((v9 == 8))
        {
          ob_world_store_pair(a1, a2, a3, a4, (uint32)v5);
          sub_80048994(v5);
          return sub_80048020(v5);
        }
        else
          if ((v9 == 16))
        {
          ob_world_store_pair(a1, a2, a3, a4, (uint32)v5);
          sub_80048994(v5);
          return sub_800487B8(v5);
        }
      }
    }
  }
  else
  {
    v8 = (v4 & 0xF8);
    if ((v6 == 2))
    {
      if ((v8 == 32))
      {
        ob_world_store_pair(a1, a2, a3, a4, (uint32)v5);
        sub_80048994(v5);
        return ob_draft_unresolved_call(0x80048610u, 1u, v5);
      }
      else
        if ((v8 >= 0x21))
      {
        result = 64;
        if ((v8 == 64))
        {
          ob_world_store_pair(a1, a2, a3, a4, (uint32)v5);
          sub_80048994(v5);
          return ob_draft_unresolved_call(0x80048418u, 1u, v5);
        }
      }
      else
      {
        result = 16;
        if ((v8 == 8))
        {
          ob_world_store_pair(a1, a2, a3, a4, (uint32)v5);
          sub_80048994(v5);
          return sub_800480A8(v5);
        }
        else
          if ((v8 == 16))
        {
          ob_world_store_pair(a1, a2, a3, a4, (uint32)v5);
          sub_80048994(v5);
          return sub_80048124(v5);
        }
      }
    }
  }
  return result;
}


uint32 render_save_state(SAVED_RENDER_STATE *parent)
{
    FUNCTION_MARKER(0x800409e0u, "SLES_008.65");
  sint32 result;
  sint32 v8;
  sint32 v9;
  sint32 v10;
  sint32 v11;
  sint32 v12;
  sint32 v13;
  sint32 v14;
  sint32 v15;
  sint32 v16;
  sint32 v18;
  sint32 v21;
  sint32 v22;
  sint32 v32;
  sint32 v33;
  sint32 v34;
  result = sub_8002D98C(120);
  v8 = (sint32)r_u32(0x80077598u);
  v9 = (sint32)r_u32(0x80077574u);
  v10 = (sint32)r_u32(0x80077518u);
  v11 = (sint32)r_u32(0x80077628u);
  v12 = (sint32)r_u32(0x800775ecu);
  v13 = (sint32)r_u32(0x80077610u);
  v14 = (sint32)r_u32(0x800773a4u);
  v15 = (sint32)r_u32(0x800775e4u);
  v16 = (sint32)r_u32(0x80077420u);
  w_u32((uint32)((sint32)((uint32)(result) + (uint32)(16))), v8);
  w_u32((uint32)((sint32)((uint32)(result) + (uint32)(24))), v9);
  w_u32((uint32)((sint32)((uint32)(result) + (uint32)(28))), v10);
  w_u32((uint32)((sint32)((uint32)(result) + (uint32)(32))), v11);
  w_u32((uint32)((sint32)((uint32)(result) + (uint32)(36))), v12);
  w_u32((uint32)((sint32)((uint32)(result) + (uint32)(40))), v13);
  w_u32((uint32)((sint32)((uint32)(result) + (uint32)(44))), v14);
  w_u32((uint32)((sint32)((uint32)(result) + (uint32)(48))), v15);
  w_u32((uint32)((sint32)((uint32)(result) + (uint32)(52))), v16);
  v18 = (sint32)r_u32(0x80077530u);
  v21 = (sint32)r_u32(0x800773c0u);
  parent->scratch_remaining = geometry_scratch_remaining;
  parent->mesh = mesh_state;
  parent->lighting = model_lighting;
  parent->queue = clip_queue;
  w_u32((uint32)((sint32)((uint32)(result) + (uint32)(64))), v18);
  w_u32((uint32)((sint32)((uint32)(result) + (uint32)(108))), v21);
  if (clip_queue.view_count || clip_queue.object_count)
  {
    parent->positive_y = scene_clip.positive_y;
    parent->negative_y = scene_clip.negative_y;
    parent->right = scene_clip.right;
    parent->left = scene_clip.left;
    parent->far_distance = scene_clip.far_distance;
    parent->near_distance = scene_clip.near_distance;
    parent->projection_distance = scene_clip.projection_distance;
    v22 = (sint32)r_u32(0x800775b8u);
    v32 = (sint32)r_u32(0x80077560u);
    v33 = (sint32)r_u32(0x80077558u);
    v34 = (sint32)r_u32(0x80077648u);
    w_u32((uint32)((sint32)((uint32)(result) + (uint32)(68))), (sint32)r_u32(0x800773dcu));
    w_u32((uint32)((sint32)((uint32)(result) + (uint32)(72))), v22);
    w_u32((uint32)((sint32)((uint32)(result) + (uint32)(104))), v32);
    w_u32((uint32)((sint32)((uint32)(result) + (uint32)(112))), v33);
    w_u32((uint32)((sint32)((uint32)(result) + (uint32)(116))), v34);
  }
  return result;
}


uint32 sub_800224A0(void)
{
    FUNCTION_MARKER(0x800224a0u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_8005B994 */
    /* TODO: Bind external adapter for sub_8005C504 */
  sint32 v0;
  sint32 v1;
  sint32 v2;
  sint32 result;
  ;
  ;
  scene_reset_lights(0, 0, 0);
  scene_add_light(loading_light, 255u, 2u, 255u, 255u, 255u);
  sub_8002D25C((sint32)(0u - (uint32)(2146906416)), (sint32)(0u - (uint32)(2146931856)));
  if ((sint32)frame_page)
    v0 = (sint32)(0u - (uint32)(2146906256));
  else
    v0 = (sint32)(0u - (uint32)(2146908472));
  ob_draft_unresolved_call(0x8005b994u, 2u, drawing_frame->order_table_dma, v0);
  while (frame_pending)
  {
      ob_native_pump();
  }

  ob_draft_unresolved_call(0x8005c504u, 1u, 0);
  pending_frame = drawing_frame;
  sub_8002CFA8();
  sub_8002D25C((sint32)(0u - (uint32)(2146906416)), (sint32)(0u - (uint32)(2146931856)));
  if ((sint32)frame_page)
    v1 = (sint32)(0u - (uint32)(2146906256));
  else
    v1 = (sint32)(0u - (uint32)(2146908472));
  ob_draft_unresolved_call(0x8005b994u, 2u, drawing_frame->order_table_dma, v1);
  while (frame_pending)
  {
      ob_native_pump();
  }

  ob_draft_unresolved_call(0x8005c504u, 1u, 0);
  pending_frame = drawing_frame;
  sub_8002CFA8();
  frame_pending = 1;
  sub_8002D25C((sint32)(0u - (uint32)(2146906416)), (sint32)(0u - (uint32)(2146931856)));
  if ((sint32)frame_page)
    v2 = (sint32)(0u - (uint32)(2146906256));
  else
    v2 = (sint32)(0u - (uint32)(2146908472));
  ob_draft_unresolved_call(0x8005b994u, 2u, drawing_frame->order_table_dma, v2);
  while (frame_pending)
  {
      ob_native_pump();
  }

  ob_draft_unresolved_call(0x8005c504u, 1u, 0);
  pending_frame = drawing_frame;
  sub_8002CFA8();
  result = 1;
  frame_pending = 1;
  { uint32 draft_return = result;  return draft_return; }
}


uint32 sub_80046EAC(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80046eacu, "SLES_008.65");
  sint32 v3;
  uint32 v4;
  sint32 v5;
  sint32 v6;
  sint32 v7;
  uint32 v8;
  sint32 v9;
  uint32 v10;
  sint32 v11;
  sint32 v12;
  sint32 v13;
  sint32 v16;
  sint32 v17;
  sint32 v18;
  v3 = 0x7FFFFFFF;
  v16 = (sint32)(0u - (uint32)(1));
  v4 = (uint32)((sint32)r_u32(0x80077140u));
  v5 = 0x7FFFFFFF;
  v6 = 0;
  v17 = (sint32)(0u - (uint32)(1));
  v7 = r_u32((a1 + (6) * 4u));
  v8 = r_u32((uint32)((sint32)((uint32)((sint32)((uint32)(4) * (uint32)(v7))) + (uint32)((sint32)r_u32(0x80077148u)))));
  v9 = 0;
  if (((sint32)(v7) > (sint32)(0)))
  {
    v10 = (v8 + (1) * 4u);
    do
    {
      v11 = r_u32(v4);
      if (r_u32(v4))
      {
        v12 = (sint32)r_u32(v8);
        v18 = v3;
        sub_800477B8(a1, r_u32(v4), a2, v8);
        v3 = v18;
        if ((((sint32)r_u32(v8) & 0x8000) != 0))
        {
          if (((sint32)((sint32)r_u32(v10)) < (sint32)(v5)))
          {
            v5 = (sint32)r_u32(v10);
            v17 = r_u32((uint32)((sint32)((uint32)(v11) + (uint32)(24))));
          }
          ++v9;
          if (((v12 & 0x8000) != 0))
            goto LABEL_14;
          v13 = ((uint32)(r_u32((uint32)((sint32)((uint32)(v11) + (uint32)(184))))) + (uint32)(1));
        }
        else
        {
          if (((sint32)((sint32)r_u32(v10)) < (sint32)(v18)))
          {
            v3 = (sint32)r_u32(v10);
            v16 = r_u32((uint32)((sint32)((uint32)(v11) + (uint32)(24))));
          }
          if (((v12 & 0x8000) == 0))
            goto LABEL_14;
          v13 = ((uint32)(r_u32((uint32)((sint32)((uint32)(v11) + (uint32)(184))))) - (uint32)(1));
        }
        w_u32((uint32)((sint32)((uint32)(v11) + (uint32)(184))), v13);
      }
      LABEL_14:
      v10 += (2) * 4u;

      v8 += (2) * 4u;
      ++v6;
      ((v4 += 4u));
    }
    while ((v6 < (sint32)r_u32((a1 + (6) * 4u))));
  }
  w_u32((a1 + (45) * 4u), v9);
  w_u32((a1 + (50) * 4u), v16);
  w_u32((a1 + (49) * 4u), v3);
  w_u32((a1 + (48) * 4u), v17);
  w_u32((a1 + (47) * 4u), v5);
  return ob_draft_unresolved_call(0x80047a60u, 1u, a1);
}


uint32 sub_80016598(uint32 time)
{
    FUNCTION_MARKER(0x80016598u, "SLES_008.65");
    uint32 best = 0u;
    uint32 best_distance = 100u;
    uint32 position = ob_draft_scratch_acquire(16u);
    uint32 result;
    w_u16(0x80077668u, r_u8(r_u32(r_u32(0x8006C134u) + 108u) + 178u));
    for (uint32 index = 0u; index < 400u; ++index)
    {
        uint32 object = 0x800CBA00u + index * 104u;
        uint32 location = object + 32u;
        uint32 kind = r_u32(location + 64u);
        if (kind == 236u)
        {
            uint32 distance = r_u16(location + 20u);
            if (distance < best_distance)
            {
                best_distance = distance;
                best = object;
            }
        }
        else if (kind == 235u)
        {
            if (r_u16(location + 18u) != 0u)
                sub_80016390(0x80068300u, location, 4u, (uint32)-7);
        }
        else if (kind >= 237u && kind < 242u)
            sub_80016390(0x80068304u, location, 0u, 0u);
        else if (kind != 0u && r_u16(0x80077668u) != 0u &&
                 r_u16(location + 22u) == r_u16(0x80077668u))
            sub_80016390(0x80068308u, location, 0u, 0u);
    }
    if (best != 0u)
        sub_80016390(0x800682FCu, best + 32u, 3u, (uint32)-6);
    ob_set_object_time(r_u32(r_u32(0x8006C134u) + 44u), time);
    SCENE_POSITION world_position = node_world_position(r_u32(r_u32(0x8006C134u) + 44u), time);
    w_u32(position, world_position.x);
    w_u32(position + 4, world_position.y);
    w_u32(position + 8, world_position.z);
    result = sub_80016390(0x800682F8u, position, 1u, (uint32)-5);
    ob_draft_scratch_release(position);
    return result;
}
