#include "game_camera.h"
#include "collision_slots.h"
#include "archive_files.h"
#include "scene_matrices.h"
#include "world_grid.h"
#include "session.h"
#include "sound.h"
#include "native_runtime.h"
#include "loading.h"
#include "psx.h"
#include "draft_signatures.h"

/* Unverified draft bodies */



uint32 sub_8001A4B0(uint32 x, uint32 z, uint32 x_origin, uint32 divisor_address)
{
    FUNCTION_MARKER(0x8001A4B0u, "SLES_008.65");
    sint32 divisor = r_s32(divisor_address);
    sint32 numerator_x = (sint32)(x + x_origin);
    sint32 numerator_z = (sint32)(world_grid.origin_z - z);
    sint32 cell_x, cell_z;
    sint32 chosen_x, chosen_z;
    uint32 step, result;
    if (divisor == 0)
        return ob_native_missing_value(0x8001A4B0u, "BREAK 7 signed division by zero");
    if (divisor == -1 && ((uint32)numerator_x == 0x80000000u || (uint32)numerator_z == 0x80000000u))
        return ob_native_missing_value(0x8001A4B0u, "BREAK 6 signed division overflow");
    cell_x = numerator_x / divisor;
    cell_z = numerator_z / divisor;
    chosen_x = cell_x;
    chosen_z = cell_z;
    if ((sub_8004BF54((uint32)(sint32)(sint16)cell_x, (uint32)(sint32)(sint16)cell_z) & 3u) != 1u)
    {
        if ((sub_8004BF54((uint32)(sint32)(sint16)cell_x, (uint32)(sint32)(sint16)cell_z - 1u) & 3u) == 1u)
            chosen_z = (sint32)((uint32)cell_z - 1u);
        else if ((sub_8004BF54((uint32)(sint32)(sint16)cell_x, (uint32)(sint32)(sint16)cell_z + 1u) & 3u) == 1u)
            chosen_z = (sint32)((uint32)cell_z + 1u);
        else if ((sub_8004BF54((uint32)(sint32)(sint16)cell_x - 1u, (uint32)(sint32)(sint16)cell_z) & 3u) == 1u)
            chosen_x = (sint32)((uint32)cell_x - 1u);
        else
        {
            uint32 adjacent = sub_8004BF54((uint32)(sint32)(sint16)cell_x + 1u, (uint32)(sint32)(sint16)cell_z);
            chosen_x = (sint32)((uint32)cell_x + 1u);
            if ((adjacent & 3u) != 1u)
                return (uint32)chosen_x;
        }
    }
    step = r_u32(r_u32(0x80077644u));
    w_u32(0x8008C6ECu, 0u);
    w_u32(0x8008C6E8u, (uint32)(sint32)(sint16)chosen_x * step - world_grid.origin_x + (uint32)((sint32)step >> 1));
    step = r_u32(r_u32(0x80077644u));
    result = world_grid.origin_z - (uint32)(sint32)(sint16)chosen_z * step - (uint32)((sint32)step >> 1);
    w_u32(0x8008C6F0u, result);
    return result;
}


uint32 sub_80050380(uint32 a1)
{
    FUNCTION_MARKER(0x80050380u, "SLES_008.65");
    uint32 local_objects = ob_draft_scratch_acquire(24u);
  sint32 v2;
  sint32 v3;
  uint32 v4;
  sint32 v5;
  sint32 v6;
  sint32 v7;
  sint32 v8;
  sint32 v9;
  sint32 v10;
  sint32 v11;
  sint32 v12;
  sint32 v13;
  sint8 v14;
  ;
  ;
  ;
  ;
  ;
  v2 = r_u32(a1);
  w_u32((a1 + (31) * 4u), 0);
  w_u32((a1 + (32) * 4u), 1);
  w_u32((a1 + (29) * 4u), v2);
  v3 = r_u32((a1 + (33) * 4u));
  v4 = (uint32)(r_u32((a1 + (34) * 4u)));
  v5 = r_u32((a1 + (35) * 4u));
  v6 = r_u32((a1 + (36) * 4u));
  w_u32(local_objects + 0u, v3);
  w_u32(local_objects + 4u, v4);
  w_u32(local_objects + 8u, v5);
  w_u32(local_objects + 12u, v6);
  v7 = r_u32((a1 + (38) * 4u));
  w_u32(local_objects + 16u, r_u32((a1 + (37) * 4u)));
  w_u32(local_objects + 20u, v7);
  w_u32(local_objects + 16u, ((uint32)((sint32)r_u32(local_objects + 16u)) & ~((uint32)255u << 0) | (((uint32)(2) & 255u) << 0)));
  v8 = r_u32((a1 + (66) * 4u));
  v9 = r_u32((a1 + (56) * 4u));
  for (w_u32((a1 + (48) * 4u), r_u32((a1 + (58) * 4u))); ((sint32)(v9) >= (sint32)(0)); --v9)
  {
    v10 = r_u32((a1 + (96) * 4u));
    v11 = r_u32((a1 + (86) * 4u));
    for (w_u32((a1 + (50) * 4u), r_u32((a1 + (88) * 4u))); ((sint32)(v11) >= (sint32)(0)); --v11)
    {
      v12 = (sint16)r_u16(((uint32)(a1) + (23) * 2u));
      if (((v12 & (sint8)(((sint32)r_u32(local_objects + 16u)) >> 8)) == 0))
      {
        if ((((uint8)(v12) & r_u8((uint32)((sint32)((uint32)((sint32)r_u32(local_objects + 12u)) + (uint32)(22))))) != 0))
        {
          v14 = 1;
          if ((((uint16)(v12) & r_u16(r_u32(local_objects + 4u))) == 0))
            v14 = 2;
          w_u8(((uint32)(a1) + (148) * 1u), v14);
        }
        else
        {
          v13 = v8;
          if (((sint32)(v10) < (sint32)(v8)))
            v13 = v10;
          w_u32((a1 + (30) * 4u), v13);
          sub_80050B88((sint32)r_u32(local_objects + 8u), a1);
        }
      }
      if (v11)
      {
        v10 = r_u32((a1 + (98) * 4u));
        ob_step_spatial_cell((local_objects + 0u), 1, r_u32((a1 + (87) * 4u)));
        w_u32((a1 + (50) * 4u), ((uint32)(r_u32((a1 + (50) * 4u))) + (uint32)(r_u32((a1 + (89) * 4u)))));
      }
    }

    if (r_u32((a1 + (86) * 4u)))
      ob_step_spatial_cell((local_objects + 0u), 1, (0u - (uint32)(r_u32((a1 + (87) * 4u)))));
    if (v9)
    {
      v8 = r_u32((a1 + (68) * 4u));
      ob_step_spatial_cell((local_objects + 0u), 0, r_u32((a1 + (57) * 4u)));
      w_u32((a1 + (48) * 4u), ((uint32)(r_u32((a1 + (48) * 4u))) + (uint32)(r_u32((a1 + (59) * 4u)))));
    }
  }

  { uint32 draft_return = 0; ob_draft_scratch_release(local_objects);  return draft_return; }
}



uint32 sub_80050088(uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    FUNCTION_MARKER(0x80050088u, "SLES_008.65");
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
  sint32 v22;
  sint32 v23;
  sint32 v24;
  sint32 v25;
  sint32 v26;
  sint32 v27;
  sint32 v28;
  sint32 result;
  sint32 v30;
  v4 = r_u32((a1 + (13) * 4u));
  v5 = r_u32((a1 + (14) * 4u));
  v6 = r_u32((a1 + (15) * 4u));
  v7 = r_u32((a1 + (16) * 4u));
  if (((sint32)(v6) < (sint32)(v4)))
  {
    v6 = ((uint32)(v6) + (uint32)(r_u32((a1 + (20) * 4u))));
    v8 = r_u32((a1 + (19) * 4u));
    v7 = ((uint32)(v7) + (uint32)(r_u32((a1 + (21) * 4u))));
    if (((sint32)(v7) >= (sint32)(v8)))
    {
      v6 = (sint32)((uint32)v6 + 1u);
      v7 = ((uint32)(v7) - (uint32)(v8));
    }
  }
  if ((r_u32((a1 + (6) * 4u)) == (sint32)(0u - (uint32)(1))))
    a2 = (sint32)((uint32)((sint32)world_grid.cell_size_q8) - (uint32)(a2));
  if ((v4 != a4))
    a2 = ((uint32)(a2) + (uint32)((sint32)((uint32)((sint32)((uint32)(v4) - (uint32)(a4))) * (uint32)(r_u32((a1 + (19) * 4u))))));
  v9 = r_u32((a1 + (19) * 4u));
  v10 = ((uint32)(a2) + (uint32)(a3));
  if ((((sint32)((sint32)(0u - (uint32)(v9))) >= (sint32)(v10)) || ((sint32)(v10) > (sint32)(0))))
  {
    if (v9 == 0)
      return ob_native_missing_value(0x80050088u, "BREAK 7 signed division by zero");
    if (v9 == -1 && (0u - (uint32)v10) == 0x80000000u)
      return ob_native_missing_value(0x80050088u, "BREAK 6 signed division overflow");
    v12 = ((sint32)(0u - (uint32)v10)) % v9;
    v11 = ((sint32)((sint32)(0u - (uint32)(v10))) / (sint32)(v9));
    v13 = v11;
    v14 = ((sint32)((sint32)(0u - (uint32)(v10))) % (sint32)(v9));
    if (((sint32)(v12) < (sint32)(0)))
    {
      v13 = (sint32)((uint32)(v11) - (uint32)(1));
      v14 = (sint32)((uint32)(v12) + (uint32)(v9));
    }
    v4 = ((uint32)(v4) + (uint32)(v13));
    v5 = v14;
    v7 = ((uint32)(v7) + (uint32)(v14));
    v6 = ((uint32)(v6) + (uint32)(v13));
    if (((sint32)(v7) >= (sint32)(v9)))
    {
      v6 = (sint32)((uint32)v6 + 1u);
      v7 = ((uint32)(v7) - (uint32)(v9));
    }
  }
  v15 = r_u32((a1 + (19) * 4u));
  if (v15 == 0)
    return ob_native_missing_value(0x80050088u, "BREAK 7 signed division by zero");
  if (v15 == -1 && world_grid.third_cell_q8 == 0x80000000u)
    return ob_native_missing_value(0x80050088u, "BREAK 6 signed division overflow");
  v16 = ((sint32)world_grid.third_cell_q8) % v15;
  v17 = ((sint32)((sint32)world_grid.third_cell_q8) / (sint32)(v15));
  v18 = ((sint32)((sint32)world_grid.third_cell_q8) % (sint32)(v15));
  if (((sint32)(v16) < (sint32)(0)))
  {
    v17 = (sint32)((uint32)(((sint32)((sint32)world_grid.third_cell_q8) / (sint32)(v15))) - (uint32)(1));
    v18 = (sint32)((uint32)(v16) + (uint32)(v15));
  }
  v19 = (sint32)((uint32)(v7) + (uint32)(v18));
  v20 = (sint32)((uint32)(v6) + (uint32)(v17));
  if (((sint32)(v19) >= (sint32)(v15)))
  {
    v20 = (sint32)((uint32)v20 + 1u);
    v19 = ((uint32)(v19) - (uint32)(v15));
  }
  if (((sint32)a4 >= v20))
  {
    w_u32((a1 + (24) * 4u), 2147483393);
    w_u32((a1 + (25) * 4u), 2147483393);
  }
  else
  {
    w_u32((a1 + (24) * 4u), v4);
    w_u32((a1 + (25) * 4u), v20);
  }
  v21 = r_u32((a1 + (19) * 4u));
  v22 = (sint32)((uint32)(v5) + (uint32)(v18));
  v23 = (sint32)((uint32)(v4) + (uint32)(v17));
  if (((sint32)(v22) >= (sint32)(v21)))
  {
    v23 = (sint32)((uint32)v23 + 1u);
    v22 = ((uint32)(v22) - (uint32)(v21));
  }
  v24 = (sint32)((uint32)(v19) + (uint32)(v18));
  v25 = (sint32)((uint32)(v20) + (uint32)(v17));
  if (((sint32)(v24) >= (sint32)(v21)))
  {
    v25 = (sint32)((uint32)v25 + 1u);
    v24 = ((uint32)(v24) - (uint32)(v21));
  }
  if (((sint32)a4 >= v25))
  {
    w_u32((a1 + (26) * 4u), 2147483393);
    w_u32((a1 + (27) * 4u), 2147483393);
  }
  else
  {
    w_u32((a1 + (26) * 4u), v23);
    w_u32((a1 + (27) * 4u), v25);
  }
  v26 = r_u32((a1 + (19) * 4u));
  v27 = (sint32)((uint32)(v23) + (uint32)(v17));
  if (((sint32)((sint32)((uint32)(v22) + (uint32)(v18))) >= (sint32)(v26)))
    v27 = (sint32)((uint32)v27 + 1u);
  v28 = (sint32)((uint32)(v24) + (uint32)(v18));
  result = ((sint32)(v28) < (sint32)(v26));
  v30 = (sint32)((uint32)(v25) + (uint32)(v17));
  if (((sint32)(v28) >= (sint32)(v26)))
    v30 = (sint32)((uint32)v30 + 1u);
  w_u32((a1 + (28) * 4u), v27);
  w_u32((a1 + (29) * 4u), v30);
  return result;
}


uint32 sub_800352B4(uint32 a1)
{
    FUNCTION_MARKER(0x800352b4u, "SLES_008.65");
  uint32 v2;
  uint16 v3;
  uint16 v4;
  uint16 v5;
  uint16 v6;
  uint32 v7;
  uint32 v8;
  uint32 v9;
  uint32 v10;
  sint32 result;
  v2 = r_u16(a1 + 10);
  v3 = r_u16(a1 + 14);
  v4 = r_u16(a1 + 12);
  v5 = r_u16(a1 + 16);
  v6 = r_u16(a1 + 18);
  w_u32(0x80077598u, (sint32)(a1));
  mesh_state.polygon_count = (uint16)(v3);
  mesh_state.edge_count = (uint16)(v4);
  mesh_state.stream_count = (uint16)(v5);
  mesh_state.indexed_attributes = (uint16)(v6);
  mesh_state.vertex_count = (uint16)(v2);
  if (((sint32)((uint32)(24) * (uint32)(v2)) >= (uint32)((sint32)geometry_scratch_remaining)))
  {
    w_u32(0x80077574u, sub_8002D98C((sint32)((uint32)(24) * (uint32)(v2))));
  }
  else
  {
    geometry_scratch_remaining = ((uint32)((sint32)geometry_scratch_remaining) - (uint32)((sint32)((uint32)(24) * (uint32)(v2))));
    w_u32(0x80077574u, (sint32)r_u32(0x80077530u));
    w_u32(0x80077530u, ((uint32)((sint32)r_u32(0x80077530u)) + (uint32)((sint32)((uint32)(24) * (uint32)(v2)))));
  }
  v7 = (sint32)((uint32)(44) * (uint32)((uint16)((sint16)mesh_state.edge_count)));
  if ((v7 >= (sint32)geometry_scratch_remaining))
  {
    w_u32(0x80077518u, sub_8002D98C((sint32)((uint32)(44) * (uint32)((uint16)((sint16)mesh_state.edge_count)))));
  }
  else
  {
    geometry_scratch_remaining = ((uint32)((sint32)geometry_scratch_remaining) - (uint32)(v7));
    w_u32(0x80077518u, (sint32)r_u32(0x80077530u));
    w_u32(0x80077530u, ((uint32)((sint32)r_u32(0x80077530u)) + (uint32)(v7)));
  }
  v8 = ((sint32)((uint32)((sint32)((uint32)(2) * (uint32)(((uint32)((uint16)((sint16)mesh_state.polygon_count)) + (uint32)((sint32)((uint32)(3) * (uint32)(r_u16(a1)))))))) + (uint32)(3)) & 0xFFFFFFFC);
  if ((v8 >= (sint32)geometry_scratch_remaining))
  {
    w_u32(0x800775e4u, sub_8002D98C(((sint32)((uint32)((sint32)((uint32)(2) * (uint32)(((uint32)((uint16)((sint16)mesh_state.polygon_count)) + (uint32)((sint32)((uint32)(3) * (uint32)(r_u16(a1)))))))) + (uint32)(3)) & 0xFFFFFFFC)));
  }
  else
  {
    geometry_scratch_remaining = ((uint32)((sint32)geometry_scratch_remaining) - (uint32)(v8));
    w_u32(0x800775e4u, (sint32)r_u32(0x80077530u));
    w_u32(0x80077530u, ((uint32)((sint32)r_u32(0x80077530u)) + (uint32)(v8)));
  }
  v9 = (sint32)((uint32)(4) * (uint32)((uint16)((sint16)mesh_state.stream_count)));
  if ((v9 >= (sint32)geometry_scratch_remaining))
  {
    w_u32(0x800773a4u, sub_8002D98C((sint32)((uint32)(4) * (uint32)((uint16)((sint16)mesh_state.stream_count)))));
  }
  else
  {
    geometry_scratch_remaining = ((uint32)((sint32)geometry_scratch_remaining) - (uint32)(v9));
    w_u32(0x800773a4u, (sint32)r_u32(0x80077530u));
    w_u32(0x80077530u, ((uint32)((sint32)r_u32(0x80077530u)) + (uint32)(v9)));
  }
  if (((r_u16(a1 + 6) & 1) != 0))
  {
    v10 = (sint32)((uint32)(16) * (uint32)(r_u16(a1 + 20)));
    if ((v10 >= (sint32)geometry_scratch_remaining))
    {
      w_u32(0x80077648u, sub_8002D98C((sint32)((uint32)(16) * (uint32)(r_u16(a1 + 20)))));
    }
    else
    {
      geometry_scratch_remaining = ((uint32)((sint32)geometry_scratch_remaining) - (uint32)(v10));
      w_u32(0x80077648u, (sint32)r_u32(0x80077530u));
      w_u32(0x80077530u, ((uint32)((sint32)r_u32(0x80077530u)) + (uint32)(v10)));
    }
  }
  if (((uint32)((sint32)geometry_scratch_remaining) <= 0x210))
  {
    result = sub_8002D98C(528);
    w_u32(0x800773dcu, result);
  }
  else
  {
    geometry_scratch_remaining = ((uint32)((sint32)geometry_scratch_remaining) - (uint32)(528));
    w_u32(0x800773dcu, (sint32)r_u32(0x80077530u));
    result = (sint32)((uint32)((sint32)r_u32(0x80077530u)) + (uint32)(528));
    w_u32(0x80077530u, ((uint32)((sint32)r_u32(0x80077530u)) + (uint32)(528)));
  }
  w_u32(0x80077628u, 0);
  return result;
}


uint32 sub_8004F758(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x8004f758u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_8004F9A0 */
    /* TODO Reconcile ground collision helper phantom stack contract */
    uint32 local_objects = ob_draft_scratch_acquire(16u);
  uint32 v4;
  uint32 v5;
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
  ;
  v4 = r_u32((uint32)(((uint32)(a1) + (uint32)(24))));
  v5 = (uint32)((sint32)r_u32(0x800770f4u));
  update_node_position(v4, a2);
  v6 = r_u32((uint32)(((uint32)(a1) + (uint32)(208))));
  w_u32((uint32)(((uint32)(a1) + (uint32)(156))), 2147483393);
  w_u32((uint32)(((uint32)(a1) + (uint32)(160))), 2147483393);
  w_u32((uint32)(((uint32)(a1) + (uint32)(152))), 2147483393);
  if (((v6 & 2) != 0))
    ob_draft_unresolved_call(0x8004f9a0u, 2u, a1, a2);
  if ((((sint32)r_u32((v4 + (40) * 4u)) & 0x10) == 0))
  {
    v7 = r_u32((uint32)(((uint32)(a1) + (uint32)(160))));
    v8 = ((uint32)(a2) + (uint32)(r_u32((uint32)(((uint32)(a1) + (uint32)(92))))));
    w_u32((uint32)(((uint32)(a1) + (uint32)(152))), (sint32)((uint32)(v8) - (uint32)(1)));
    if (((sint32)(v8) < (sint32)(v7)))
      v7 = v8;
    w_u32(((local_objects + 0u) + (0) * 4u), (sint32)((uint32)((sint32)r_u32((v4 + (30) * 4u))) + (uint32)(r_u32((uint32)(((uint32)(a1) + (uint32)(80)))))));
    w_u32(((local_objects + 0u) + (1) * 4u), (sint32)((uint32)((sint32)r_u32((v4 + (31) * 4u))) + (uint32)(r_u32((uint32)(((uint32)(a1) + (uint32)(84)))))));
    w_u32(((local_objects + 0u) + (2) * 4u), (sint32)((uint32)((sint32)r_u32((v4 + (32) * 4u))) + (uint32)(r_u32((uint32)(((uint32)(a1) + (uint32)(88)))))));
    sub_8004FA0C(v5, a1 + 68u, local_objects, v4 + 132u, v7, (sint32)a2);
    if (((r_u32((uint32)(((uint32)(a1) + (uint32)(208)))) & 2) != 0))
    {
      w_u32((v5 + (14) * 4u), (sint32)(0u - (uint32)(1)));
      w_u32((v5 + (15) * 4u), r_u32((uint32)(((uint32)(a1) + (uint32)(196)))));
      w_u32((v5 + (16) * 4u), r_u32((uint32)(((uint32)(a1) + (uint32)(200)))));
      w_u32((v5 + (17) * 4u), r_u32((uint32)(((uint32)(a1) + (uint32)(204)))));
      w_u32((v5 + (18) * 4u), r_u32((uint32)(((uint32)(a1) + (uint32)(192)))));
    }
    else
    {
      w_u32((v5 + (14) * 4u), 0);
    }
    if (((r_u32((uint32)(((uint32)(a1) + (uint32)(208)))) & 4) != 0))
      w_u32((v5 + (19) * 4u), (sint32)(0u - (uint32)(1)));
    else
      w_u32((v5 + (19) * 4u), 0);
    sub_80050550(v5);
    v9 = r_u32((v5 + (27) * 4u));
    if (((sint32)(v9) < (sint32)(v7)))
    {
      v10 = r_u32((v5 + (21) * 4u));
      if ((v10 == v9))
      {
        w_u32((uint32)(((uint32)(a1) + (uint32)(156))), v10);
        sub_8004F004(r_u32((v5 + (25) * 4u)), (uint32)(((uint32)(a1) + (uint32)(164))));
        w_u32((uint32)(((uint32)(a1) + (uint32)(172))), 1);
        w_u32((uint32)(((uint32)(a1) + (uint32)(176))), r_u32((v5 + (22) * 4u)));
        w_u32((uint32)(((uint32)(a1) + (uint32)(180))), r_u32((v5 + (23) * 4u)));
        w_u32((uint32)(((uint32)(a1) + (uint32)(184))), r_u32((v5 + (24) * 4u)));
        v11 = r_u32((v5 + (26) * 4u));
        w_u32((uint32)(((uint32)(a1) + (uint32)(144))), ((uint32)(a1) + (uint32)(212)));
        w_u32((uint32)(((uint32)(a1) + (uint32)(188))), v11);
        v12 = r_u32((v5 + (34) * 4u));
        v13 = r_u32((v5 + (35) * 4u));
        v14 = r_u32((v5 + (36) * 4u));
        w_u32((uint32)(((uint32)(a1) + (uint32)(212))), r_u32((v5 + (33) * 4u)));
        w_u32((uint32)(((uint32)(a1) + (uint32)(216))), v12);
        w_u32((uint32)(((uint32)(a1) + (uint32)(220))), v13);
        w_u32((uint32)(((uint32)(a1) + (uint32)(224))), v14);
        v15 = r_u32((v5 + (38) * 4u));
        w_u32((uint32)(((uint32)(a1) + (uint32)(228))), r_u32((v5 + (37) * 4u)));
        w_u32((uint32)(((uint32)(a1) + (uint32)(232))), v15);
        w_u32((uint32)(((uint32)(a1) + (uint32)(160))), 2147483393);
      }
      else
      {
        v16 = r_u32((v5 + (20) * 4u));
        w_u32((uint32)(((uint32)(a1) + (uint32)(156))), 2147483393);
        w_u32((uint32)(((uint32)(a1) + (uint32)(160))), v16);
      }
    }
  }
  { uint32 draft_return = ob_draft_unresolved_call(0x8004f354u, 1u, (uint32)(a1)); ob_draft_scratch_release(local_objects);  return draft_return; }
}


uint32 sub_80016768(void)
{
    FUNCTION_MARKER(0x80016768u, "SLES_008.65");
    uint32 phase = game_session.level & 252u;
    uint32 sequence = r_u32(0x80065F24u + phase);
    for (uint32 i = 0u; i < 12u; ++i)
    {
        uint32 glyph = r_u32(0x80065F48u + 4u * r_u8(sequence + i));
        uint32 left = 24u + 14u * i;
        uint32 right = 346u - 14u * i;
        ob_append_textured_glyph(glyph, 1u, 1u, 14u, 14u, left, 16u, 0u);
        ob_append_textured_glyph(glyph, 0u, 1u, 14u, 14u, right, 16u, 2u);
        ob_append_textured_glyph(glyph, 1u, 0u, 14u, 14u, left, 226u, 4u);
        ob_append_textured_glyph(glyph, 0u, 0u, 14u, 14u, right, 226u, 6u);
    }
    sequence = r_u32(0x80065F38u + (game_session.level & 252u));
    for (uint32 i = 0u; i < 7u; ++i)
    {
        uint32 glyph = r_u32(0x80065F48u + 4u * r_u8(sequence + i));
        uint32 top = 30u + 14u * i;
        uint32 bottom = 212u - 14u * i;
        ob_append_textured_glyph(glyph, 1u, 1u, 14u, 14u, 24u, top, 0u);
        ob_append_textured_glyph(glyph, 0u, 1u, 14u, 14u, 346u, top, 2u);
        ob_append_textured_glyph(glyph, 1u, 0u, 14u, 14u, 24u, bottom, 4u);
        ob_append_textured_glyph(glyph, 0u, 0u, 14u, 14u, 346u, bottom, 6u);
    }
    return 7u;
}


uint32 sub_80048D2C(uint32 state)
{
    FUNCTION_MARKER(0x80048D2Cu, "SLES_008.65");
    uint32 offset[3];
    sint32 entry[3];
    uint32 selected;
    uint32 result;
    w_u32(state + 108u, 0x7FFFFF01u);
    for (uint32 axis = 0u; axis < 3u; ++axis)
    {
        sint32 velocity;
        offset[axis] = r_u32(state + 84u + axis * 4u) + r_u32(state + 24u + axis * 4u);
        velocity = r_s32(state + 96u + axis * 4u);
        entry[axis] = -1;
        if (velocity != 0)
        {
            entry[axis] = 0;
            if ((sint32)offset[axis] < 0)
            {
                sint32 numerator = (sint32)(0u - offset[axis]);
                if (velocity == -1 && (uint32)numerator == 0x80000000u)
                    return ob_native_missing_value(0x80048D2Cu, "BREAK 6 signed division overflow");
                entry[axis] = numerator / velocity;
            }
        }
    }
    selected = entry[0] >= entry[1] ? (entry[0] >= entry[2] ? 0u : 2u) :
                                    (entry[1] >= entry[2] ? 1u : 2u);
    for (uint32 axis = 0u; axis < 3u; ++axis)
    {
        if (axis == selected)
            continue;
        uint32 position = offset[axis] + (uint32)entry[selected] * r_u32(state + 96u + axis * 4u);
        result = (sint32)(r_u32(state + 24u + axis * 4u) << 1) < (sint32)position;
        if (result != 0u)
            return result;
    }
    result = r_u32(state) + (uint32)entry[selected];
    w_u32(state + 108u, result);
    return result;
}


uint32 sub_800461E8(uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    FUNCTION_MARKER(0x800461e8u, "SLES_008.65");
  sint32 v7;
  sint32 v8;
  uint32 v9;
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
  sint32 v22;
  sub_80043600(a1, a2, r_u32(a3));
  w_u32(a1, (0x80077128u));
  v7 = reserve_collision_slot();
  w_u32((uint32)((sint32)((uint32)((sint32)((uint32)(4) * (uint32)(v7))) + (uint32)((sint32)r_u32(0x80077140u)))), a1);
  v8 = r_u32((a1 + (3) * 4u));
  w_u32((a1 + (6) * 4u), v7);
  v9 = (uint32)(sub_80043824(v8, (sint32)((0x8007711cu)), r_u32((a3 + (1) * 4u))));
  w_u32((a1 + (8) * 4u), v9);
  w_u32((a1 + (7) * 4u), 0);
  w_u32((a1 + (19) * 4u), ((uint32)(r_u32((a3 + (2) * 4u))) << (uint32)(8)));
  w_u32((a1 + (20) * 4u), ((uint32)(r_u32((a3 + (3) * 4u))) << (uint32)(8)));
  w_u32((a1 + (21) * 4u), ((uint32)(r_u32((a3 + (4) * 4u))) << (uint32)(8)));
  w_u32((a1 + (22) * 4u), ((uint32)(r_u32((a3 + (5) * 4u))) << (uint32)(8)));
  w_u32((a1 + (23) * 4u), ((uint32)(r_u32((a3 + (6) * 4u))) << (uint32)(8)));
  w_u32((a1 + (24) * 4u), ((uint32)(r_u32((a3 + (7) * 4u))) << (uint32)(8)));
  w_u32((a1 + (34) * 4u), r_u32((a3 + (9) * 4u)));
  w_u32((a1 + (35) * 4u), r_u32((a3 + (10) * 4u)));
  w_u32((a1 + (36) * 4u), r_u32((a3 + (11) * 4u)));
  w_u32((a1 + (41) * 4u), r_u32((a3 + (16) * 4u)));
  w_u32((a1 + (42) * 4u), r_u32((a3 + (17) * 4u)));
  w_u32((a1 + (40) * 4u), r_u32((a3 + (15) * 4u)));
  w_u32((a1 + (37) * 4u), r_u32((a3 + (12) * 4u)));
  w_u32((a1 + (39) * 4u), r_u32((a3 + (14) * 4u)));
  w_u32((a1 + (38) * 4u), r_u32((a3 + (13) * 4u)));
  v10 = r_u32((a3 + (16) * 4u));
  w_u32((a1 + (43) * 4u), v10);
  v11 = (v10 | r_u32((a3 + (17) * 4u)));
  w_u32((a1 + (43) * 4u), v11);
  v12 = (v11 | r_u32((a3 + (15) * 4u)));
  w_u32((a1 + (43) * 4u), v12);
  v13 = (v12 | r_u32((a3 + (12) * 4u)));
  w_u32((a1 + (43) * 4u), v13);
  v14 = (v13 | r_u32((a3 + (14) * 4u)));
  w_u32((a1 + (43) * 4u), v14);
  w_u32((a1 + (43) * 4u), (v14 | r_u32((a3 + (13) * 4u))));
  w_u32((a1 + (61) * 4u), r_u32((a3 + (18) * 4u)));
  w_u32((a1 + (62) * 4u), r_u32((a3 + (19) * 4u)));
  w_u32((a1 + (63) * 4u), r_u32((a3 + (20) * 4u)));
  w_u32((a1 + (44) * 4u), r_u32((a3 + (8) * 4u)));
  v15 = r_u32((v9 + (33) * 4u));
  if (((sint32)(v15) < (sint32)(0)))
    v15 = (sint32)(0u - (uint32)(v15));
  w_u32((a1 + (25) * 4u), v15);
  v16 = r_u32((v9 + (34) * 4u));
  if (((sint32)(v16) < (sint32)(0)))
    v16 = (sint32)(0u - (uint32)(v16));
  w_u32((a1 + (26) * 4u), v16);
  v17 = r_u32((v9 + (35) * 4u));
  w_u32((a1 + (28) * 4u), r_u32((a1 + (25) * 4u)));
  v18 = r_u32((a1 + (26) * 4u));
  if (((sint32)(v17) < (sint32)(0)))
    v17 = (sint32)(0u - (uint32)(v17));
  w_u32((a1 + (27) * 4u), v17);
  v19 = r_u32((a1 + (27) * 4u));
  w_u32((a1 + (31) * 4u), ((uint32)(a4) + (uint32)(10000)));
  w_u32((a1 + (32) * 4u), ((uint32)(a4) + (uint32)(10000)));
  w_u32((a1 + (33) * 4u), ((uint32)(a4) + (uint32)(10000)));
  w_u32((a1 + (29) * 4u), v18);
  w_u32((a1 + (30) * 4u), v19);
  sub_80043BAC(a1 + 204u, a1);
  v20 = r_u32((a1 + (54) * 4u));
  w_u32((a1 + (57) * 4u), 2);
  w_u32((a1 + (60) * 4u), 0x80047b54u);
  w_u32((a1 + (59) * 4u), 0);
  w_u32((a1 + (65) * 4u), 2147483393);
  w_u32((a1 + (66) * 4u), 0);
  w_u32((a1 + (45) * 4u), 0);
  w_u32((a1 + (46) * 4u), 0);
  w_u32((a1 + (54) * 4u), (sint32)((uint32)(v20) + (uint32)(1)));
  sub_80046914(a1, a4);
  sub_80043BAC(a1 + 36u, a1);
  v21 = r_u32((a1 + (8) * 4u));
  v22 = r_u32((a1 + (12) * 4u));
  w_u32((a1 + (18) * 4u), 0x8004670cu);
  w_u32((a1 + (12) * 4u), (sint32)((uint32)(v22) + (uint32)(1)));
  sub_800451E4(v21, a1 + 36u);
  return a1;
}


uint32 sub_80048124(uint32 state)
{
    FUNCTION_MARKER(0x80048124u, "SLES_008.65");
    uint32 pair = r_u32(state + 20u);
    uint32 result = ob_world_axis_entry_time(state);
    if (result != 0x7FFFFFFFu)
    {
        w_u32(pair + 4u, result);
        result = r_u32(pair) & 0xFFFF7FFFu;
        w_u32(pair, result);
        return result;
    }
    w_u32(pair, r_u32(pair) | 0x8000u);
    if (r_u32(state + 60u) == 0u && r_u32(state + 64u) == 0u && r_u32(state + 68u) == 0u)
    {
        sint32 x = r_s32(state + 72u), y = r_s32(state + 76u), z = r_s32(state + 80u);
        sint32 maximum = x > y ? x : y;
        if (maximum < z) maximum = z;
        if (maximum == 0 && ((x == 0 && y < 0 && z < 0) ||
                             (y == 0 && x < 0 && z < 0) ||
                             (z == 0 && x < 0 && y < 0)))
            result = r_u32(state);
        else
            result = 0x7FFFFF01u;
        w_u32(pair + 4u, result);
        return result;
    }
    sub_80048B60(state);
    for (uint32 axis = 0u; axis < 3u; ++axis)
    {
        if ((r_u32(state + 96u + axis * 4u) == 0u && r_s32(state + 72u + axis * 4u) > 0) ||
             r_s32(state + 24u + axis * 4u) < r_s32(state + 84u + axis * 4u))
        {
            w_u32(pair + 4u, 0x7FFFFF01u);
            return 0x7FFFFF01u;
        }
    }
    sub_80048D2C(state);
    result = r_u32(state + 108u);
    w_u32(pair + 4u, result);
    if ((sint32)result > 0x7FFFFF00)
        return 1u;
    {
        uint32 stationary_axes = 0u;
        for (uint32 axis = 0u; axis < 3u; ++axis)
            if (r_u32(state + 96u + axis * 4u) == 0u && r_u32(state + 72u + axis * 4u) == 0u)
                ++stationary_axes;
        if (stationary_axes == 0u)
        {
            result = r_u32(pair) | 0x10000u;
            w_u32(pair, result);
            return result;
        }
        result = stationary_axes == 1u ? result + 1u : 0x7FFFFF01u;
    }
    w_u32(pair + 4u, result);
    return result;
}


static sint32 ob_a_cell_divide(sint32 value, sint32 divisor)
{
    if (divisor == 0)
        return (sint32)ob_native_missing_value(0x8004A5C4u, "BREAK 7 signed division by zero");
    if (divisor == -1 && (uint32)value == 0x80000000u)
        return (sint32)ob_native_missing_value(0x8004A5C4u, "BREAK 6 signed division overflow");
    return value / divisor;
}

void sub_8004A5C4(void)
{
    FUNCTION_MARKER(0x8004A5C4u, "SLES_008.65");
    for (uint32 item = r_u32(0x80077490u); item != 0u; item = r_u32(item + 28u))
    {
        uint16 flags = r_u16(item + 38u);
        uint32 handle, map, position;
        sint32 x, z, cell_x, cell_z, divisor;
        w_u16(item + 38u, flags & 0xFC2Fu);
        if ((r_u32(item + 36u) & 0x90000u) == 0x10000u)
            continue;
        if ((flags & 8u) != 0u)
            w_u16(item + 38u, (flags & 0xFC27u) | 1u);
        handle = r_u32(r_u32(item + 24u) + 40u);
        map = r_u32(handle);
        if ((map & 3u) != 0u)
            sub_800257CC(handle);
        else
            w_u16(map - 6u, (uint16)(r_u16(map - 6u) + 1u));
        position = sub_80045464(r_u32(r_u32(item + 24u) + 52u), grid_sample_time);
        x = r_s32(position);
        z = r_s32(position + 8u);
        if ((r_u16(item + 38u) & 4u) != 0u && grid_follows_camera != 0u)
        {
            sint32 period = r_s32(item + 40u);
            sint32 half = period / 2;
            sint32 center = (sint32)game_camera.target_x;
            if (x < (sint32)((uint32)center - (uint32)half))
                x = (sint32)((uint32)x + (uint32)period);
            else if ((sint32)((uint32)center + (uint32)half) < x)
                x = (sint32)((uint32)x - (uint32)period);
            divisor = r_s32(r_u32(0x80077644u));
            cell_x = ob_a_cell_divide((sint32)((uint32)x + world_grid.origin_x), divisor);
            center = (sint32)game_camera.target_z;
            if (z < (sint32)((uint32)center - (uint32)half))
                z = (sint32)((uint32)z + (uint32)period);
            else if ((sint32)((uint32)center + (uint32)half) < z)
                z = (sint32)((uint32)z - (uint32)period);
            cell_z = ob_a_cell_divide((sint32)(world_grid.origin_z - (uint32)z), r_s32(r_u32(0x80077644u)));
            w_u8(item + 37u, (uint8)(((uint32)cell_x & 15u) + 16u * ((uint32)cell_z & 15u)));
            w_u16(item + 38u, r_u16(item + 38u) | 0x40u);
            map = r_u32(0x80077644u);
            w_u8(item + 36u, (uint8)(((sint32)((uint32)cell_x << 16) >> 20) +
                (uint32)((sint32)((uint32)cell_z << 16) >> 20) * (uint32)(sint32)r_s16(map + 4u)));
        }
        else
        {
            map = r_u32(0x80077644u);
            divisor = r_s32(map);
            cell_z = ob_a_cell_divide((sint32)(world_grid.origin_z - (uint32)z), divisor);
            cell_x = ob_a_cell_divide((sint32)((uint32)x + world_grid.origin_x), divisor);
            w_u8(item + 37u, (uint8)(((uint32)cell_x & 15u) | (((uint32)cell_z & 15u) << 4)));
            w_u8(item + 36u, (uint8)(((sint32)((uint32)cell_x << 16) >> 20) +
                (uint32)((sint32)((uint32)cell_z << 16) >> 20) * (uint32)(sint32)r_s16(map + 4u)));
            if ((r_u16(item + 38u) & 2u) == 0u &&
                (((uint32)cell_x & 15u) == 0u || ((uint32)cell_z & 15u) == 0u ||
                 ((uint32)cell_x & 15u) == 15u || ((uint32)cell_z & 15u) == 15u))
                sub_8004AAFC(item, position);
        }
        sub_800257A0(r_u32(r_u32(item + 24u) + 40u));
    }
}


uint32 sub_80047450(uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    FUNCTION_MARKER(0x80047450u, "SLES_008.65");
    sint32 other_index = r_s32(a2 + 24u);
  ;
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
  v6 = r_u32(a3);
  if (((a4 & 0x80) != 0))
  {
    if (((r_u32(a3) & 0x80) == 0))
    {
      v7 = r_u32((a3 + (1) * 4u));
      if (((v6 & 0x8000) != 0))
      {
        (w_u32((a1 + (45) * 4u), (r_u32((a1 + (45) * 4u)) + 1u)), r_u32((a1 + (45) * 4u)));
        (w_u32((uint32)(((uint32)(a2) + (uint32)(184))), (r_u32((uint32)(((uint32)(a2) + (uint32)(184)))) + 1u)), r_u32((uint32)(((uint32)(a2) + (uint32)(184)))));
        v8 = r_u32((a1 + (47) * 4u));
        if ((((sint32)(v7) < (sint32)(v8)) || ((v7 == v8) && (other_index < r_s32(a1 + 192u)))))
        {
          w_u32((a1 + (47) * 4u), v7);
          w_u32((a1 + (48) * 4u), other_index);
        }
      }
      else
      {
        v9 = r_u32((a1 + (49) * 4u));
        if ((((sint32)(v7) < (sint32)(v9)) || ((v7 == v9) && (other_index < r_s32(a1 + 200u)))))
        {
          w_u32((a1 + (49) * 4u), v7);
          w_u32((a1 + (50) * 4u), other_index);
        }
      }
    }
    { uint32 draft_return = ob_draft_unresolved_call(0x80047a60u, 1u, a1); return draft_return; }
  }
  v10 = r_u32((a3 + (1) * 4u));
  if (((a4 & 0x8000) != 0))
  {
    if (((v6 & 0x80) != 0))
    {
      (w_u32((a1 + (45) * 4u), (r_u32((a1 + (45) * 4u)) - 1u)), r_u32((a1 + (45) * 4u)));
      (w_u32((uint32)(((uint32)(a2) + (uint32)(184))), (r_u32((uint32)(((uint32)(a2) + (uint32)(184)))) - 1u)), r_u32((uint32)(((uint32)(a2) + (uint32)(184)))));
      if ((r_u32((a1 + (48) * 4u)) == other_index))
        goto LABEL_21;
      goto LABEL_50;
    }
    if (((v6 & 0x8000) != 0))
    {
      v11 = r_u32((a1 + (48) * 4u));
      if ((v11 == other_index))
      {
        v12 = r_u32((a1 + (47) * 4u));
        if (((sint32)(v10) >= (sint32)(v12)))
        {
          if (((sint32)(v12) < (sint32)(v10)))
          {
            LABEL_21:
            w_u32((a1 + (47) * 4u), 0x7FFFFFFF);

            w_u32((a1 + (48) * 4u), (sint32)(0u - (uint32)(1)));
          }
        }
        else
        {
          w_u32((a1 + (47) * 4u), v10);
        }
        LABEL_50:
        v17 = r_u32((a1 + (50) * 4u));

        goto LABEL_51;
      }
      v13 = r_u32((a1 + (47) * 4u));
      if (((sint32)(v10) < (sint32)(v13)))
      {
        LABEL_40:
        w_u32((a1 + (47) * 4u), v10);

        w_u32((a1 + (48) * 4u), other_index);
        goto LABEL_50;
      }
      v14 = ((sint32)(other_index) < (sint32)(v11));
      if ((v10 != v13))
        goto LABEL_50;
      LABEL_39:
      if (!v14)
        goto LABEL_50;

      goto LABEL_40;
    }
    (w_u32((a1 + (45) * 4u), (r_u32((a1 + (45) * 4u)) - 1u)), r_u32((a1 + (45) * 4u)));
    (w_u32((uint32)(((uint32)(a2) + (uint32)(184))), (r_u32((uint32)(((uint32)(a2) + (uint32)(184)))) - 1u)), r_u32((uint32)(((uint32)(a2) + (uint32)(184)))));
    if ((r_u32((a1 + (48) * 4u)) == other_index))
    {
      w_u32((a1 + (47) * 4u), 0x7FFFFFFF);
      w_u32((a1 + (48) * 4u), (sint32)(0u - (uint32)(1)));
    }
    v15 = r_u32((a1 + (49) * 4u));
    if (((sint32)(v10) < (sint32)(v15)))
    {
      LABEL_49:
      w_u32((a1 + (49) * 4u), v10);

      w_u32((a1 + (50) * 4u), other_index);
      goto LABEL_50;
    }
    if ((v10 != v15))
      goto LABEL_50;
    v16 = (other_index < r_s32(a1 + 200u));
    LABEL_48:
    if (!v16)
      goto LABEL_50;

    goto LABEL_49;
  }
  if (((v6 & 0x80) == 0))
  {
    if (((v6 & 0x8000) != 0))
    {
      (w_u32((a1 + (45) * 4u), (r_u32((a1 + (45) * 4u)) + 1u)), r_u32((a1 + (45) * 4u)));
      (w_u32((uint32)(((uint32)(a2) + (uint32)(184))), (r_u32((uint32)(((uint32)(a2) + (uint32)(184)))) + 1u)), r_u32((uint32)(((uint32)(a2) + (uint32)(184)))));
      if ((r_u32((a1 + (50) * 4u)) == other_index))
      {
        w_u32((a1 + (49) * 4u), 0x7FFFFFFF);
        w_u32((a1 + (50) * 4u), (sint32)(0u - (uint32)(1)));
      }
      v18 = r_u32((a1 + (47) * 4u));
      if (((sint32)(v10) < (sint32)(v18)))
        goto LABEL_40;
      if ((v10 != v18))
        goto LABEL_50;
      v14 = (other_index < r_s32(a1 + 192u));
      goto LABEL_39;
    }
    v19 = r_u32((a1 + (50) * 4u));
    if ((v19 != other_index))
    {
      v21 = r_u32((a1 + (49) * 4u));
      if (((sint32)(v10) < (sint32)(v21)))
        goto LABEL_49;
      v16 = ((sint32)(other_index) < (sint32)(v19));
      if ((v10 != v21))
        goto LABEL_50;
      goto LABEL_48;
    }
    v20 = r_u32((a1 + (49) * 4u));
    if (((sint32)(v10) < (sint32)(v20)))
    {
      w_u32((a1 + (49) * 4u), v10);
      goto LABEL_50;
    }
    if (((sint32)(v20) >= (sint32)(v10)))
      goto LABEL_50;
    LABEL_45:
    w_u32((a1 + (49) * 4u), 0x7FFFFFFF);

    w_u32((a1 + (50) * 4u), (sint32)(0u - (uint32)(1)));
    goto LABEL_50;
  }
  v17 = r_u32((a1 + (50) * 4u));
  if ((v17 == other_index))
    goto LABEL_45;
  LABEL_51:
  if ((v17 == (sint32)(0u - (uint32)(1))))
    sub_8004795C(a1);

  if ((r_u32((a1 + (48) * 4u)) == (sint32)(0u - (uint32)(1))))
    sub_800479E0(a1);
  { uint32 draft_return = ob_draft_unresolved_call(0x80047a60u, 1u, a1); return draft_return; }
}
