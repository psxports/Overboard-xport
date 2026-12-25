#include "native_heap.h"
#include "game_camera.h"
#include "collision_slots.h"
#include "archive_files.h"
#include "frame.h"
#include "scene_matrices.h"
#include "world_grid.h"
#include "results.h"
#include "session.h"
#include "sound.h"
#include "game_clock.h"
#include "controls.h"
#include "loading.h"
#include "movies.h"
#include "fixed_angles.h"
#include "native_card.h"
#include "draft_signatures.h"
#include "native_runtime.h"
#include "psx.h"

/* Unverified draft bodies */

uint32 sub_800423D8(void)
{
    FUNCTION_MARKER(0x800423d8u, "SLES_008.65");
  uint32 result;
  uint32 v1;
  w_u8(0x8007763au, 2);
  result = (r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x800775d0u)) + (uint32)(48)))) & 0xFFFFFFDF);
  v1 = ((sint32)r_u32(0x800773d8u) == 0);
  w_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x800775d0u)) + (uint32)(48))), result);
  if (!v1)
    return sub_80042424((sint32)r_u32(0x80077554u));
  return result;
}




uint32 sub_800442F0(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x800442F0u, "SLES_008.65");
    uint32 attached = r_u32(a1 + 36u);
    if (attached)
    {
        /* TODO: Bind the original attached model rendering helper */
        return ob_draft_unresolved_call(0x8004492Cu, 5u,
            r_u32(a1 + 36u), r_u32(attached + 40u), a1, a2 & 0xFFFFu, a3 & 0xFFFFu);
    }
    return sub_8004434C(a1, a2 & 0xFFFFu, a3 & 0xFFFFu);
}


uint32 sub_8004F418(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x8004f418u, "SLES_008.65");
  sint32 v3;
  sint32 result;
  sint32 v5;
  v3 = r_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(24))))) + (uint32)(160))));
  result = (v3 & 0x60);
  if (((v3 & 0x60) != 0))
  {
    v5 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(208))));
    result = (v3 & 0x40);
    if (((v5 & 8) != 0))
    {
      if (((v3 & 0x40) != 0))
        w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(208))), (v5 | 0x80000000));
      return sub_8004F758(a1, a3);
    }
  }
  return result;
}


uint32 sub_8002328C(void)
{
    FUNCTION_MARKER(0x8002328cu, "SLES_008.65");
    /* TODO: Bind external adapter for sub_80044C58 */
  sint32 result;
  sub_80022E78();
  controllers_start();
  w_u32(0x80083E34, sub_800435AC(0, 0));
  /* TODO: Resolve the external return carried through the empty nullsub */
  result = ob_draft_unresolved_call(0x80044c58u, 0u);
  nullsub_25();
  w_u8(0x8008C6CC, 0);
  w_u8(0x8008C6CD, 0);
  w_u8(0x8008C6CE, 0);
  w_u8(0x8008CF74, 0);
  w_u8(0x8008CF75, 0);
  w_u8(0x8008CF76, 0);
  return result;
}


uint32 sub_80023138(void)
{
    FUNCTION_MARKER(0x80023138u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_8002D888 */
    /* TODO: Bind external adapter for sub_80063F28 */

  sint32 result;
  initialize_display(3);
  scene_clip.far_z = 5000000;
  scene_clip.near_z = 5;
  result = sub_8002D078(51200u, 291u, 2u, 5u, 5000000u);
  if (!result)
  {
    ob_draft_unresolved_call(0x8002d888u, 0u);
    return ob_draft_unresolved_call(0x80063f28u, 1u, 1);
  }
  return result;
}



uint32 sub_80029EEC(uint32 angle, uint32 output)
{
    FUNCTION_MARKER(0x80029EECu, "SLES_008.65");
    uint32 offset = ((((uint32)(uint16)angle + 8u) >> 4) << 1);
    uint32 sine = (uint16)angle_sine_q14[offset / 2];
    uint32 cosine = (uint16)angle_sine_q14[ANGLE_QUARTER_SAMPLES + offset / 2];
    w_u16(output + 4u, 0u);
    w_u16(output + 10u, 0u);
    w_u16(output + 12u, 0u);
    w_u16(output + 14u, 0u);
    w_u16(output + 16u, 0x4000u);
    w_u16(output + 2u, sine);
    w_u16(output, cosine);
    w_u16(output + 6u, 0u - sine);
    w_u16(output + 8u, cosine);
    return 0x4000u;
}





uint32 sub_80024EA8(void)
{
    FUNCTION_MARKER(0x80024ea8u, "SLES_008.65");
  uint32 v0;
  sint32 result;
  uint32 i;
  sint32 v3;
  nullsub_18();
  v0 = (0x8006bc44u);
  result = (sint32)r_u32(0x8006bc40u);
  for (i = 0; (i < (sint32)r_u32(0x8006bc40u)); result = (i < (sint32)r_u32(0x8006bc40u)))
  {
    v3 = (sint32)(r_u32(((v0 += 4u) - 4u)));
    sub_80027E54(i++, v3);
  }

  return result;
}




uint32 sub_80023AA8(void)
{
    FUNCTION_MARKER(0x80023aa8u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_80055FD8 */
  archive_cache_default();
  ob_draft_unresolved_call(0x80055fd8u, 2u, 0, (sint32)(0u - (uint32)(2146919536)));
  install_resource_directory(STARTUP_DIRECTORY);
  sub_800256CC((0x8006aa74u));
  sub_80023B28(0x8006AA78u, 0);
  sub_800259AC(0x8006AA78u);
  loading_begin();
  return archive_cache_release();
}


uint32 sub_8004E518(uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    FUNCTION_MARKER(0x8004e518u, "SLES_008.65");
    uint32 local_objects = ob_draft_scratch_acquire(4u);
  ;
  w_u32(local_objects + 0u, 0);
  sub_800262CC((local_objects + 0u), 56);
  sub_8004E584((sint32)r_u32(local_objects + 0u), a1, a2);
  w_u8((uint32)((sint32)((uint32)((sint32)r_u32(local_objects + 0u)) + (uint32)(54))), a4);
  { uint32 draft_return = (sint32)r_u32(local_objects + 0u); ob_draft_scratch_release(local_objects);  return draft_return; }
}



void sub_8004B634(void)
{
    FUNCTION_MARKER(0x8004b634u, "SLES_008.65");
  sint32 i;
  sint32 v2;
  sint16 v3;
  sint32 v4;
  for (i = (sint32)r_u32(0x800774d0u); i; i = r_u32((uint32)((sint32)((uint32)(i) + (uint32)(32)))))
  {
    if (((r_u16((uint32)((sint32)((uint32)(i) + (uint32)(38)))) & 0x400) != 0))
    {
      v2 = r_u8((uint32)((sint32)((uint32)(i) + (uint32)(55))));
      v3 = r_u16((uint32)((sint32)((uint32)(i) + (uint32)(38))));
      v4 = r_u32((uint32)((sint32)((uint32)(i) + (uint32)(24))));
      w_u8((uint32)((sint32)((uint32)(i) + (uint32)(55))), 0);
      w_u16((uint32)((sint32)((uint32)(i) + (uint32)(38))), (v3 | 0x80));
      sub_800442F0(v4, ((v2 != 0)) ? (0x4800) : (0), 5u);
    }
  }

}



uint32 sub_8004A410(uint32 a1)
{
    FUNCTION_MARKER(0x8004a410u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_800263B4 */
  uint32 v2;
  sint32 v3;
  sint32 result;
  v2 = (0x80077490u);
  if (((sint32)r_u32(0x80077490u) != a1))
  {
    do
    {
      v3 = r_u32((uint32)((sint32)((uint32)((sint32)r_u32(v2)) + (uint32)(28))));
      v2 = (uint32)((sint32)((uint32)((sint32)r_u32(v2)) + (uint32)(28)));
    }
    while ((v3 != a1));
  }
  if (r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(48)))))
    ob_draft_unresolved_call(0x800263b4u, 1u, (uint32)((sint32)((uint32)(a1) + (uint32)(48))));
  result = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(28))));
  w_u32(v2, result);
  w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(28))), 0);
  return result;
}



uint32 sub_80044474(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x80044474u, "SLES_008.65");
  sint32 result;
  sint32 v6;
  uint16 i;
  result = r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(60))));
  v6 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(32))));
  for (i = (result | 4); v6; v6 = r_u32((uint32)((sint32)((uint32)(v6) + (uint32)(28)))))
  {
    result = r_u32((uint32)((sint32)((uint32)(v6) + (uint32)(44))));
    if ((result == a2))
      result = sub_800442F0(v6, a3, i);
  }

  return result;
}


uint32 sub_80048020(uint32 a1)
{
    FUNCTION_MARKER(0x80048020u, "SLES_008.65");
  sint32 v1;
  uint32 v2;
  sint32 v3;
  sint32 result;
  v1 = r_u32((a1 + (19) * 4u));
  v2 = (uint32)(r_u32((a1 + (5) * 4u)));
  if ((v1 < (sint32)r_u32((a1 + (20) * 4u))))
    v1 = r_u32((a1 + (20) * 4u));
  v3 = r_u32((a1 + (18) * 4u));
  if (((sint32)(v3) < (sint32)(v1)))
    v3 = v1;
  if (((sint32)(v3) < (sint32)(0)))
  {
    result = (r_u32(v2) | 0x8000);
    w_u32((v2 + (1) * 4u), r_u32(a1));
    w_u32(v2, result);
  }
  else
  {
    w_u32(v2, ((r_u32(v2) & 0xFFFFFF07) | 0x10));
    return sub_800487B8(a1);
  }
  return result;
}


uint32 sub_80047F60(uint32 a1)
{
    FUNCTION_MARKER(0x80047f60u, "SLES_008.65");
  uint32 v2;
  sint32 v3;
  v2 = (uint32)(r_u32((a1 + (2) * 4u)));
  if ((!r_u32((a1 + (7) * 4u)) || !r_u32((v2 + (63) * 4u))))
    return sub_80047FF0(a1);
  v3 = r_u32((a1 + (3) * 4u));
  if ((r_u32((v2 + (65) * 4u)) == v3))
  {
    (w_u32((v2 + (66) * 4u), (r_u32((v2 + (66) * 4u)) + 1u)), r_u32((v2 + (66) * 4u)));
  }
  else
  {
    w_u32((v2 + (65) * 4u), v3);
    w_u32((v2 + (66) * 4u), 0);
  }
  return ob_draft_unresolved_call((uint32)(r_u32((v2 + (63) * 4u))), 3u, r_u32((v2 + (61) * 4u)), a1, r_u32((a1 + (3) * 4u)));
}


uint32 sub_80018454(void)
{
    FUNCTION_MARKER(0x80018454u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_800184EC */
    /* TODO: Bind external adapter for sub_800540F8 */
    /* TODO: Bind external adapter for sub_800541A8 */
  sint32 result;
  uint32 v1;
  result = ob_consume_button_edge((uint8)active_controls->button[0]);
  ob_native_pump();
  if (result)
    return ob_draft_unresolved_call(0x800184ecu, 0u);
  if (!ob_draft_unresolved_call(0x800540f8u, 1u, 0))
    return ob_draft_unresolved_call(0x800184ecu, 0u);
  result = 0;
  if (((uint8)((sint8)game_session.player_count) >= 2u))
  {
    result = 0;
    if (((sint32)((sint32)r_u32(0x8006c130u)) > (sint32)(0)))
    {
      v1 = (ob_draft_unresolved_call(0x800541a8u, 1u, 0) != 0);
      result = 0;
      if (!v1)
      {
        v1 = (ob_draft_unresolved_call(0x800541a8u, 1u, 4) != 0);
        result = 0;
        if (!v1)
          return ob_draft_unresolved_call(0x800184ecu, 0u);
      }
    }
  }
  return result;
}




uint32 sub_8002F4CC(uint32 a1)
{
    FUNCTION_MARKER(0x8002f4ccu, "SLES_008.65");
    /* TODO: Bind external adapter for sub_8002F560 */
  sint32 v2;
  sint32 v3;
  v2 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(48))));
  if (((v2 & 2) == 0))
  {
    if (((v2 & 1) != 0))
    {
      build_rotation_matrix(a1, geometry_angles(a1));
      ob_native_pump();
      v3 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(48))));
      w_u16((uint32)((sint32)((uint32)(a1) + (uint32)(18))), 0);
      w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(48))), ((v3 & 0xFFFFFFE1) | 2));
    }
    else
    {
      set_geometry_rotation(a1, (ROTATION_ANGLES){0});
      ob_native_pump();
    }
  }
  return ob_draft_unresolved_call(0x8002f560u, 1u, a1);
}


uint32 sub_8004DAA4(uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    FUNCTION_MARKER(0x8004daa4u, "SLES_008.65");
    uint32 local_objects = ob_draft_scratch_acquire(24u);
  sint32 v4;
  sint32 v5;
  sint32 v6;
  ;
  ;
  v4 = ((uint32)(r_u32((uint32)((sint32)r_u32(0x80077644u)))) << (uint32)((sint32)((uint32)(2) * (uint32)((sint32)((uint32)(2) - (uint32)(a3))))));
  v5 = (sint32)((uint32)(a1) * (uint32)(v4));
  v6 = (sint32)((uint32)(a2) * (uint32)(v4));
  w_u32(((local_objects + 0u) + (1) * 4u), a4);
  v4 /= 2;
  w_u32(((local_objects + 0u) + (0) * 4u), (sint32)((uint32)((sint32)((uint32)(v5) - (uint32)((sint32)world_grid.origin_x))) + (uint32)(v4)));
  w_u32(((local_objects + 0u) + (2) * 4u), (sint32)((uint32)((sint32)((uint32)((sint32)world_grid.origin_z) - (uint32)(v6))) - (uint32)(v4)));
  { uint32 draft_return = sub_8004DB40((local_objects + 0u), a3, (local_objects + 16u)); ob_draft_scratch_release(local_objects);  return draft_return; }
}


uint32 sub_80034114(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80034114u, "SLES_008.65");
    uint32 local_objects = ob_draft_scratch_acquire(4u);
  sint32 v4;
  sint16 v5;
  sint32 v6;
  ;
  w_u32(local_objects + 0u, 0);
  sub_800262CC((local_objects + 0u), 24);
  v4 = (sint32)r_u32(local_objects + 0u);
  v5 = r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(4))));
  w_u8((uint32)((sint32)((uint32)((sint32)r_u32(local_objects + 0u)) + (uint32)(10))), 0);
  v6 = (sint32)r_u32(local_objects + 0u);
  w_u16((uint32)((sint32)((uint32)(v4) + (uint32)(8))), v5);
  w_u32((uint32)((sint32)((uint32)(v6) + (uint32)(16))), (sint32)((uint32)((sint32)simulation_ms) + (uint32)(r_u16((uint32)((sint32)((uint32)(v6) + (uint32)(8)))))));
  if ((a2 == 1))
    w_u32(0x8007742cu, v6);
  else
    w_u32(0x80077464u, v6);
  { uint32 draft_return = (sint32)r_u32(local_objects + 0u); ob_draft_scratch_release(local_objects);  return draft_return; }
}



uint32 sub_8002D8A8(uint32 a1)
{
    FUNCTION_MARKER(0x8002d8a8u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_8002D940 */
    /* TODO: Bind external adapter for sub_8002DB6C */
  uint32 v2;
  sint32 result;
  sint32 v4;
  if ((sint32)r_u32(0x800770c8u))
    ob_draft_unresolved_call(0x8002d940u, 0u);
  v2 = ((sint32)((uint32)(a1) + (uint32)(3)) & 0xFFFFFFFC);
  sub_80026734(0x800770B4u, v2);
  w_u32(0x800770c8u, (sint32)r_u32(0x800770b4u));
  w_u32(0x800770c4u, (sint32)r_u32(0x800770b4u));
  result = 0;
  if ((sint32)r_u32(0x800770b4u))
  {
    v4 = ob_draft_unresolved_call(0x8002db6cu, 2u, (sint32)r_u32(0x800770b4u), 4);
    result = (sint32)(0u - (uint32)(1));
    w_u32(0x800770c8u, v4);
    w_u32(0x80077440u, ((uint32)(v2) + (uint32)(v4)));
    w_u32(0x800770ccu, v4);
    w_u32(0x80077354u, v4);
    w_u32(0x800770d0u, ((uint32)(v2) + (uint32)(v4)));
    w_u32(0x80077358u, ((uint32)(v2) + (uint32)(v4)));
  }
  return result;
}




uint32 sub_80022C1C(uint32 a1)
{
    FUNCTION_MARKER(0x80022c1cu, "SLES_008.65");
    /* TODO: Bind external adapter for sub_80063FB8 */
  sint32 v2;
  uint32 v3;
  uint32 v4;
  sint32 v5;
  v2 = 0;
  v3 = 0;
  v4 = a1;
  while ((v3 < ob_draft_unresolved_call(0x80063fb8u, 1u, a1)))
  {
    v5 = (uint8)(r_u8(v4));
    if ((v5 == 32))
    {
      v2 = ((uint32)(v2) + (uint32)(5));
    }
    else
    {
      if (((uint32)((sint32)((uint32)(v5) - (uint32)(97))) < 0x1A))
        w_u8(v4, (sint32)((uint32)(v5) - (uint32)(32)));
      v2 = ((uint32)(v2) + (uint32)((sint32)((uint32)(1) + (uint32)((sint8)r_u8((0x8006c09bu + ((uint8)(r_u8(v4))) * 1u))))));
    }
    ((v4 += 1u));
    ++v3;
  }

  return v2;
}


uint32 sub_8004B450(uint32 output, uint32 packed)
{
    FUNCTION_MARKER(0x8004B450u, "SLES_008.65");
    uint32 low_byte = (packed >> 16) & 255u;
    uint32 high_byte = packed >> 24;
    sint32 divisor = r_s16(r_u32(0x80077644u) + 4u);
    if (divisor == 0)
        xport_mips_break(7u);
    sint32 quotient = (sint32)low_byte / divisor;
    sint32 remainder = (sint32)low_byte % divisor;
    w_u8(output, ((uint32)remainder << 4) + (high_byte & 15u));
    w_u8(output + 1u, ((uint32)quotient << 4) + (high_byte >> 4));
    return output;
}



uint32 sub_800502AC(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x800502acu, "SLES_008.65");
  sint32 v3;
  uint32 v4;
  sint32 result;
  w_u32((a1 + (25) * 4u), 2147483393);
  if ((((sint32)((sint32)(0u - (uint32)(a3))) < (sint32)(a2)) && ((sint32)(a2) < (sint32)((sint32)((uint32)(a3) + (uint32)((sint32)world_grid.third_cell_q8))))))
    w_u32((a1 + (24) * 4u), 0);
  else
    w_u32((a1 + (24) * 4u), 2147483393);
  v3 = (sint32)world_grid.third_cell_q8;
  v4 = ((sint32)((sint32)((uint32)((sint32)world_grid.third_cell_q8) - (uint32)(a3))) >= (sint32)(a2));
  w_u32((a1 + (27) * 4u), 2147483393);
  if ((v4 || ((sint32)(a2) >= (sint32)((sint32)((uint32)(a3) + (uint32)((sint32)((uint32)(2) * (uint32)(v3))))))))
    w_u32((a1 + (26) * 4u), 2147483393);
  else
    w_u32((a1 + (26) * 4u), 0);
  result = ((sint32)((sint32)((uint32)((sint32)((uint32)(2) * (uint32)((sint32)world_grid.third_cell_q8))) - (uint32)(a3))) < (sint32)(a2));
  v4 = ((sint32)((sint32)((uint32)((sint32)((uint32)(2) * (uint32)((sint32)world_grid.third_cell_q8))) - (uint32)(a3))) >= (sint32)(a2));
  w_u32((a1 + (29) * 4u), 2147483393);
  if ((v4 || (result = ((sint32)(a2) < (sint32)((sint32)((uint32)(a3) + (uint32)((sint32)world_grid.cell_size_q8)))), ((sint32)(a2) >= (sint32)((sint32)((uint32)(a3) + (uint32)((sint32)world_grid.cell_size_q8)))))))
    w_u32((a1 + (28) * 4u), 2147483393);
  else
    w_u32((a1 + (28) * 4u), 0);
  return result;
}




uint32 sub_80047E2C(uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    FUNCTION_MARKER(0x80047e2cu, "SLES_008.65");
  sint32 v4;
  sint32 v5;
  sint32 v6;
  sint32 v7;
  w_u32(0x80078ED0, a1);
  w_u32(0x80078EF4, r_u32((a1 + (62) * 4u)));
  v4 = r_u32((a1 + (64) * 4u));
  w_u32(0x80078ED4, a3);
  w_u32(0x80078EE0, a4);
  w_u32(0x80078EF8, a2);
  w_u32(0x80078EE4, v4);
  v5 = r_u32((a2 + (61) * 4u));
  w_u32(0x80078F08, a2);
  w_u32(0x80078EFC, v5);
  w_u32(0x80078F2C, r_u32((a2 + (62) * 4u)));
  v6 = r_u32((a2 + (64) * 4u));
  w_u32(0x80078F0C, a3);
  w_u32(0x80078F18, a4);
  w_u32(0x80078F30, a1);
  w_u32(0x80078F1C, v6);
  v7 = r_u32((a1 + (61) * 4u));
  w_u32(0x80078F24, (sint32)r_u32(0x80078EEC));
  w_u32(0x80078F20, (sint32)r_u32(0x80078EE8));
  w_u16(0x80078F10, (0u - (uint32)(r_u16(0x80078ED8))));
  w_u32(0x80078F28, (sint32)r_u32(0x80078EF0));
  w_u16(0x80078F14, (0u - (uint32)(r_u16(0x80078EDC))));
  w_u16(0x80078F12, (0u - (uint32)(r_u16(0x80078EDA))));
  w_u32(0x80078EC8, (sint32)(0u - (uint32)(2146988288)));
  w_u32(0x80078F34, v7);
  w_u32(0x80078F00, 0);
  w_u32(0x80078ECC, 0);
  w_u32(0x80078F04, 0);
  return sub_80047F60((sint32)(0u - (uint32)(2146988344)));
}


uint32 sub_80050550(uint32 a1)
{
    FUNCTION_MARKER(0x80050550u, "SLES_008.65");
    /* TODO: Bind external adapter for nullsub_28 */
  sint32 result;
  sint32 v3;
  sint32 v4;
  sint32 v5;
  sint32 v6;
  sint32 v7;
  sint32 v8;
  sint32 v9;
  if ((!(r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(48))))) || sub_80050380((uint32)(a1))))
  {
    v3 = (sint16)r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(40))));
    v4 = r_u32((uint32)(a1));
    w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(84))), r_u32((uint32)(a1)));
    w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(108))), v4);
    if (v3)
    {
      v5 = 1;
    }
    else
    {
      v3 = (sint16)r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(44))));
      v5 = 4;
      if (!(r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(44))))))
      {
        v3 = (sint16)r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(42))));
        v5 = 2;
      }
    }
    if (((sint32)(v3) < (sint32)(0)))
      v5 |= 8u;
    v6 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(4))));
    v7 = (sint32)world_grid.origin_x_q8;
    v8 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(8))));
    v9 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(12))));
    w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(100))), v5);
    w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(104))), 1);
    result = (sint32)((uint32)((sint32)world_grid.origin_z_q8) - (uint32)(v9));
    w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(88))), (sint32)((uint32)(v6) - (uint32)(v7)));
    w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(92))), v8);
    w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(96))), result);
  }
  else
    if (r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(56)))))
  {
    /* The original nullsub preserves V0 from this field load */
    return r_u32(a1 + 56);
  }
  else
  {
    return sub_80050644(a1);
  }
  return result;
}


uint32 sub_8001CF58(void)
{
    FUNCTION_MARKER(0x8001CF58u, "SLES_008.65");
    return ob_native_load_profile() == 1;
}


uint32 sub_8004F51C(uint32 object, uint32 collision, uint32 time)
{
    FUNCTION_MARKER(0x8004F51Cu, "SLES_008.65");
    uint32 callback = r_u32(object + 148u);
    if (callback == 0u) return callback;
    uint32 packet = ob_draft_scratch_acquire(36u);
    w_u32(packet + 4u, collision);
    w_u32(packet, object);
    w_u32(packet + 8u, time);
    sint32 x_sign = (sint16)r_u16(object + 164u);
    w_u16(packet + 12u, (uint16)x_sign);
    sint32 y_sign = (sint16)r_u16(object + 166u);
    w_u16(packet + 14u, (uint16)y_sign);
    sint32 z_sign = (sint16)r_u16(object + 168u);
    w_u16(packet + 16u, (uint16)z_sign);
    uint32 coordinate = r_u32(object + 80u);
    if (x_sign != 0)
    {
        uint32 radius = r_u32(object + 68u);
        if (x_sign > 0) radius = 0u - radius;
        coordinate += radius;
    }
    w_u32(packet + 20u, (uint32)((sint32)coordinate >> 8));
    coordinate = r_u32(object + 84u);
    if (y_sign != 0)
    {
        uint32 radius = r_u32(object + 72u);
        if (y_sign > 0) radius = 0u - radius;
        coordinate += radius;
    }
    w_u32(packet + 24u, (uint32)((sint32)coordinate >> 8));
    coordinate = r_u32(object + 88u);
    if (z_sign != 0)
    {
        uint32 radius = r_u32(object + 76u);
        if (z_sign > 0) radius = 0u - radius;
        coordinate += radius;
    }
    w_u32(packet + 28u, (uint32)((sint32)coordinate >> 8));
    w_u32(packet + 32u, r_u32(object + 144u));
    callback = r_u32(object + 148u);
    uint32 owner = r_u32(object + 140u);
    /* Incoming time remains in a2 at the original callback transfer */
    uint32 result = ob_draft_unresolved_call(callback, 3u, owner, packet, time);
    ob_draft_scratch_release(packet);
    return result;
}



uint32 sub_80046AF8(uint32 object, uint32 state)
{
    FUNCTION_MARKER(0x80046AF8u, "SLES_008.65");
    uint32 object_index = r_u32(object + 24u);
    uint32 index = object_index + 1u;
    uint32 objects = r_u32(0x80077140u) + index * 4u;
    uint32 pairs = r_u32(0x80077148u) + index * 4u;
    uint32 pair_offset = object_index * 8u;
    while ((sint32)index <= collision_slots.highest)
    {
        uint32 other = r_u32(objects);
        if (other != 0u)
        {
            uint32 pair = r_u32(pairs) + pair_offset;
            uint32 previous_flags = r_u32(pair);
            sub_80046BE8(other, object, pair, state);
            sub_80047450(other, object, pair, previous_flags);
        }
        pairs += 4u;
        ++index;
        objects += 4u;
    }
    return 1u;
}


uint32 sub_80047050(uint32 object, uint32 state)
{
    FUNCTION_MARKER(0x80047050u, "SLES_008.65");
    uint32 object_index = r_u32(object + 24u);
    uint32 index = object_index + 1u;
    uint32 objects = r_u32(0x80077140u) + index * 4u;
    uint32 pairs = r_u32(0x80077148u) + index * 4u;
    uint32 pair_offset = object_index * 8u;
    while ((sint32)index <= collision_slots.highest)
    {
        uint32 other = r_u32(objects);
        if (other != 0u)
        {
            uint32 pair = r_u32(pairs) + pair_offset;
            uint32 previous_flags = r_u32(pair);
            sub_800477B8(other, object, state, pair);
            sub_80047450(other, object, pair, previous_flags);
        }
        pairs += 4u;
        ++index;
        objects += 4u;
    }
    return 1u;
}


uint32 sub_80049ED4(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x80049ed4u, "SLES_008.65");
    uint32 local_objects = ob_draft_scratch_acquire(32u);
  uint32 v6;
  ;
  ;
  v6 = (uint32)(r_u32((a1 + (8) * 4u)));
  update_node_position(v6, a3);
  w_u32(((local_objects + 0u) + (0) * 4u), (sint32)((uint32)((sint32)((uint32)((sint32)r_u32((v6 + (30) * 4u))) + (uint32)(r_u32((a1 + (22) * 4u))))) - (uint32)(r_u32((a1 + (19) * 4u)))));
  w_u32(((local_objects + 0u) + (1) * 4u), (sint32)((uint32)((sint32)((uint32)((sint32)r_u32((v6 + (31) * 4u))) + (uint32)(r_u32((a1 + (23) * 4u))))) - (uint32)(r_u32((a1 + (20) * 4u)))));
  w_u32(((local_objects + 0u) + (2) * 4u), (sint32)((uint32)((sint32)((uint32)((sint32)r_u32((v6 + (32) * 4u))) + (uint32)(r_u32((a1 + (24) * 4u))))) - (uint32)(r_u32((a1 + (21) * 4u)))));
  w_u32(((local_objects + 16u) + (0) * 4u), (sint32)((uint32)((sint32)((uint32)((sint32)r_u32((v6 + (30) * 4u))) + (uint32)(r_u32((a1 + (22) * 4u))))) + (uint32)(r_u32((a1 + (19) * 4u)))));
  w_u32(((local_objects + 16u) + (1) * 4u), (sint32)((uint32)((sint32)((uint32)((sint32)r_u32((v6 + (31) * 4u))) + (uint32)(r_u32((a1 + (23) * 4u))))) + (uint32)(r_u32((a1 + (20) * 4u)))));
  w_u32(((local_objects + 16u) + (2) * 4u), (sint32)((uint32)((sint32)((uint32)((sint32)r_u32((v6 + (32) * 4u))) + (uint32)(r_u32((a1 + (24) * 4u))))) + (uint32)(r_u32((a1 + (21) * 4u)))));
  { uint32 draft_return = sub_8004A048((local_objects + 0u), (local_objects + 16u), a2, a3); ob_draft_scratch_release(local_objects);  return draft_return; }
}


uint32 start_player_round(void)
{
    FUNCTION_MARKER(0x80019EE0u, "SLES_008.65");
  round_state.phase = ROUND_PLAYING;
  if (((sint32)((sint8)arena_options.timer) > (sint32)(0)))
    countdown_centiseconds = (sint32)((uint32)((sint32)((uint32)(100) * (uint32)((sint32)((uint32)((sint32)((uint32)(30) * (uint32)((sint8)arena_options.timer))) + (uint32)(30))))) + (uint32)(200));
  if (((uint8)(game_session.player_count) >= 2u))
    game_camera.index = 3;
  round_state.protected_players = 0;
  ob_draft_unresolved_call(0x80093D00u, 1u, (sint32)game_camera.index);
  init_player_inputs();
  ob_draft_unresolved_call(0x800A49A4u, 0u);
  return sub_8001A1CC();
}


uint32 sub_8004A2EC(uint32 a1)
{
    FUNCTION_MARKER(0x8004a2ecu, "SLES_008.65");
    /* TODO: Bind external adapter for sub_800257A0 */
    /* TODO: Confirm divide zero and overflow exception paths in the draft arithmetic */
  sint32 v1;
  sint32 v3;
  uint32 v4;
  uint32 v5;
  sint32 v6;
  sint32 result;
  v1 = (sint32)r_u32(0x80077490u);
  v3 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(24))));
  w_u32(0x80077490u, a1);
  w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(32))), 0);
  w_u8((uint32)((sint32)((uint32)(a1) + (uint32)(36))), 0);
  w_u8((uint32)((sint32)((uint32)(a1) + (uint32)(37))), 0);
  w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(48))), 0);
  w_u16((uint32)((sint32)((uint32)(a1) + (uint32)(38))), 0);
  w_u8((uint32)((sint32)((uint32)(a1) + (uint32)(52))), 0);
  w_u8((uint32)((sint32)((uint32)(a1) + (uint32)(53))), 0);
  w_u8((uint32)((sint32)((uint32)(a1) + (uint32)(55))), 0);
  w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(28))), v1);
  v4 = r_u32((uint32)((sint32)((uint32)(v3) + (uint32)(40))));
  if (((r_u32(v4) & 3) != 0))
  {
    v5 = (uint32)(sub_800257CC((sint32)(v4)));
  }
  else
  {
    (w_u16((uint32)(((uint32)(r_u32(v4)) - (uint32)(6))), (r_u16((uint32)(((uint32)(r_u32(v4)) - (uint32)(6)))) + 1u)), r_u16((uint32)(((uint32)(r_u32(v4)) - (uint32)(6)))));
    v5 = r_u32(r_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(24))))) + (uint32)(40)))));
  }
  v6 = ((uint32)((uint16)(r_u16((v5 + (4) * 2u)))) * (uint32)(((sint32)((sint32)((uint32)((sint32)((uint32)((sint32)((uint32)((sint16)(r_u16((v5 + (33) * 2u)))) + (uint32)((sint16)(r_u16((v5 + (35) * 2u)))))) - (uint32)((sint16)(r_u16((v5 + (30) * 2u)))))) - (uint32)((sint16)(r_u16((v5 + (32) * 2u)))))) >> 3)));
  if (((r_u16((v5 + (1) * 2u)) & 0x40) != 0))
    sub_800262CC((uint32)((sint32)((uint32)(a1) + (uint32)(48))), 256);
  result = ob_draft_unresolved_call(0x800257a0u, 1u, r_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(24))))) + (uint32)(40)))));
  w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(40))), ((sint32)(v6) / (sint32)(256)));
  return result;
}




uint32 sub_80016A50(uint32 a1)
{
    FUNCTION_MARKER(0x80016a50u, "SLES_008.65");
  uint32 v2;
  sint32 v3;
  uint32 v4;
  uint32 v5;
  sint8 v6;
  uint32 v7;
  uint16 v8;
  sint32 v9;
  sint32 v10;
  sint32 v11;
  sint32 v12;
  uint32 v13;
  sint16 v14;
  sint32 v15;
  uint32 v16;
  while (((sint32)((sint32)r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(16))))) > (sint32)(0)))
  {
    v2 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(20))));
    w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(20))), (v2 + (1) * 1u));
    v3 = r_u8(v2);
    w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(20))), (v2 + (2) * 1u));
    v4 = (v3 | ((uint32)(r_u8((v2 + (1) * 1u))) << (uint32)(8)));
    v5 = (v4 >> 4);
    w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(12))), ((uint32)(r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(12))))) - (uint32)(2)));
    if ((uint16)((v4 >> 4)))
    {
      v6 = (v4 & 0xF);
      do
      {
        v7 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(20))));
        w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(20))), (v7 + (1) * 1u));
        v8 = r_u8(v7);
        v9 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(4))));
        v10 = v8;
        (w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(12))), (r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(12)))) - 1u)), r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(12)))));
        v11 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(4))));
        v12 = ((sint32)(v10) >> r_u16((uint32)((sint32)((uint32)(v9) + (uint32)(6)))));
        w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(16))), ((uint32)(r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(16))))) - (uint32)((uint16)(v12))));
        if (((((sint32)((sint32)(r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(8)))))) >> v6) & 1) != 0))
          v13 = (uint32)((sint32)((uint32)((sint32)((uint32)(2) * (uint32)((uint8)((v10 & (sint32)((uint32)((sint32)((uint32)(1) << (uint32)(r_u16((uint32)((sint32)((uint32)(v11) + (uint32)(6))))))) - (uint32)(1))))))) + (uint32)(r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(24)))))));
        else
          v13 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(24))));
        v14 = (sint16)r_u16(v13);
        v15 = 0;
        if ((uint16)(v12))
        {
          do
          {
            v16 = r_u32((uint32)(a1));
            ++v15;
            w_u32((uint32)(a1), ((uint32)(r_u32((uint32)(a1))) + (uint32)(2)));
            w_u16(v16, v14);
          }
          while ((v15 != (uint16)(v12)));
        }
        --v5;
      }
      while ((uint16)(v5));
    }
  }

  return r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(12))));
}


uint32 sub_800493F8(uint32 a1)
{
    FUNCTION_MARKER(0x800493f8u, "SLES_008.65");
  sint32 v2;
  sint32 v3;
  sint32 v4;
  sint32 v5;
  sint32 v6;
  sint32 v7;
  uint32 v8;
  uint32 v9;
  sub_80048994((uint32)(a1));
  w_u32(0x80078ED8, 0);
  w_u16(0x80078EDA, 0);
  w_u16(0x80078EDC, 0);
  v2 = (r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(72)))) >= 0);
  if (((sint32)((sint32)r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(76))))) >= (sint32)(0)))
    ++v2;
  v3 = v2;
  if (((sint32)((sint32)r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(80))))) >= (sint32)(0)))
    v3 = (sint32)((uint32)(v2) + (uint32)(1));
  v4 = (uint16)((sint16)r_u16((0x80077134u + (v3) * 2u)));
  if (((sint32)((sint32)r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(72))))) >= (sint32)(0)))
  {
    v5 = ((uint32)(v5) & ~((uint32)65535u << 0) | (((uint32)((sint16)r_u16((0x80077134u + (v3) * 2u))) & 65535u) << 0));
    if ((r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(48)))) != r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(36))))))
      v5 = (sint32)(0u - (uint32)(v4));
    w_u32(0x80078ED8, v5);
  }
  if (((sint32)((sint32)r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(76))))) >= (sint32)(0)))
  {
    v6 = ((uint32)(v6) & ~((uint32)65535u << 0) | (((uint32)(v4) & 65535u) << 0));
    if ((r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(52)))) != r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(40))))))
      v6 = (sint32)(0u - (uint32)(v4));
    w_u16(0x80078EDA, v6);
  }
  if (((sint32)((sint32)r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(80))))) >= (sint32)(0)))
  {
    v7 = ((uint32)(v7) & ~((uint32)65535u << 0) | (((uint32)(v4) & 65535u) << 0));
    if ((r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(56)))) != r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(44))))))
      v7 = (sint32)(0u - (uint32)(v4));
    w_u16(0x80078EDC, v7);
  }
  w_u32(r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(20)))), ((r_u32(r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(20))))) & 0xFFFFFFCF) | 0x10));
  v8 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(8))));
  v9 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(4))));
  w_u32((v9 + (64) * 4u), (r_u32((v8 + (34) * 4u)) & r_u32((v9 + (42) * 4u))));
  w_u32((v8 + (64) * 4u), (r_u32((v9 + (34) * 4u)) & r_u32((v8 + (42) * 4u))));
  return 16;
}


uint32 sub_80024400(void)
{
    FUNCTION_MARKER(0x80024400u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_80024B70 */
    /* TODO: Bind external adapter for sub_80024B98 */
    /* TODO: Bind external adapter for sub_80024C3C */
    /* TODO: Bind external adapter for sub_80024CA4 */
  sint32 v0;
  sint32 result;
  w_u32(0x8006c228u, 0);
  sub_80023E30();
  do
  {
    load_level_resources();
    do
    {
      sub_80024938();
      do
      {
        sub_80024B40();
        do
          v0 = sub_80023E70();
        while (!v0);
        ob_draft_unresolved_call(0x80024b70u, 0u);
      }
      while ((v0 == 10));
      ob_draft_unresolved_call(0x80024b98u, 0u);
    }
    while (((((((v0 != 2) && ((uint32)((sint32)((uint32)(v0) - (uint32)(5))) >= 2)) && ((uint32)((sint32)((uint32)(v0) - (uint32)(8))) >= 2)) && (v0 != 7)) && (v0 != 3)) && (v0 != 11)));
    ob_draft_unresolved_call(0x80024c3cu, 0u);
  }
  while ((((((v0 != 2) && ((uint32)((sint32)((uint32)(v0) - (uint32)(7))) >= 2)) && (v0 != 9)) && (v0 != 5)) && (v0 != 11)));
  ob_draft_unresolved_call(0x80024ca4u, 0u);
  if ((v0 == 8))
  {
    sub_800224A0();
    movie_play_defeat();
    ob_native_pump();
    return 8;
  }
  else
  {
    result = v0;
    if ((v0 == 9))
    {
      sub_800224A0();
      movie_play_victory();
      ob_native_pump();
      return 9;
    }
  }
  return result;
}


uint32 sub_800342F0(uint32 a1)
{
    FUNCTION_MARKER(0x800342f0u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_8005C504 */
    /* TODO: Bind external adapter for sub_8005C7C8 */
    uint32 local_objects = ob_draft_scratch_acquire(1u);
  uint32 v2;
  uint32 v3;
  sint32 result;
  sint32 v5;
  sint32 v6;
  sint32 v7;
  sint32 v8;
  uint32 v9;
  sint32 v10;
  uint32 v11;
  uint32 v12;
  sint32 v13;
  sint16 v14;
  uint32 v15;
  sint32 v16;
  uint32 i;
  sint32 j;
  sint16 v19;
  ;
  v2 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(44))));
  v3 = (sint32)simulation_ms;
  result = ((sint32)simulation_ms < v2);
  v5 = 0;
  if (((sint32)simulation_ms >= v2))
  {
    v6 = r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(10))));
    do
    {
      w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(44))), ((uint32)(v2) + (uint32)(v6)));
      v2 = ((uint32)(v2) + (uint32)(v6));
      ++v5;
    }
    while ((v3 >= v2));
    v7 = r_u16((uint32)((sint32)((uint32)(a1) + (uint32)(8))));
    result = ((sint32)(v5) < (sint32)(v7));
    if (((sint32)(v5) >= (sint32)(v7)))
    {
      v8 = (sint32)((uint32)(v5) - (uint32)(v7));
      do
      {
        result = ((sint32)(v8) < (sint32)(v7));
        v9 = ((sint32)(v8) >= (sint32)(v7));
        v8 = ((uint32)(v8) - (uint32)(v7));
      }
      while (v9);
      v5 = (sint32)((uint32)(v8) + (uint32)(v7));
    }
    v10 = (sint32)((uint32)(v7) - (uint32)(v5));
    if (v5)
    {
      v11 = (uint32)((sint32)((uint32)((sint32)((uint32)(a1) + (uint32)((sint32)((uint32)(2) * (uint32)(v10))))) + (uint32)(12)));
      v12 = (local_objects + 0u);
      v13 = (sint32)((uint32)(v5) - (uint32)(1));
      do
      {
        v14 = (sint16)r_u16(((v11 += 2u) - 2u));
        --v13;
        w_u16((uint32)(v12), v14);
        v12 += (2) * 1u;
      }
      while ((v13 != (sint32)(0u - (uint32)(1))));
      v15 = (v11 - (1) * 2u);
      v16 = (sint32)((uint32)(v10) - (uint32)(1));
      for (i = (v12 - (2) * 1u); (v16 != (sint32)(0u - (uint32)(1))); ((v15 -= 2u)))
      {
        --v16;
        w_u16(v15, (sint16)r_u16((v15 + ((sint32)(0u - (uint32)(v5))) * 2u)));
      }

      for (j = (sint32)((uint32)(v5) - (uint32)(1)); (j != (sint32)(0u - (uint32)(1))); ((v15 -= 2u)))
      {
        v19 = r_u16((uint32)(i));
        i -= (2) * 1u;
        --j;
        w_u16(v15, v19);
      }

      ob_draft_unresolved_call(0x8005c504u, 1u, 0);
      ob_draft_unresolved_call(0x8005c7c8u, 2u, a1, (sint32)((uint32)(a1) + (uint32)(12)));
      { uint32 draft_return = ob_draft_unresolved_call(0x8005c504u, 1u, 0); ob_draft_scratch_release(local_objects);  return draft_return; }
    }
  }
  { uint32 draft_return = result; ob_draft_scratch_release(local_objects);  return draft_return; }
}
