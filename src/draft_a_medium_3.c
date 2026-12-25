#include "archive_files.h"
#include "frame.h"
#include "session.h"
#include "scene_matrices.h"
#include "sound.h"
#include "native_cd_toc.h"
#include "native_runtime.h"
#include "profiler.h"
#include "game_clock.h"
#include "movies.h"
#include "draft_signatures.h"
#include "psx.h"

/* Unverified draft bodies */


uint32 sub_80041D7C(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x80041D7Cu, "SLES_008.65");
    uint32 object = r_u32(a1 + 12u);
    w_u16(object + 56u, r_u16(object + 56u) & 0xBFFFu);
    uint32 transform = r_u32(a1 + 8u);
    uint32 camera = r_u32(0x800775D0u);
    sint32 x = (sint32)(r_u32(transform + 24u) - r_u32(camera + 24u));
    sint32 y = (sint32)(r_u32(transform + 28u) - r_u32(camera + 28u));
    sint32 z = (sint32)(r_u32(transform + 32u) - r_u32(camera + 32u));
    w_u32(0x1F800008u, (uint32)x);
    w_u32(0x1F80000Cu, (uint32)y);
    w_u32(0x1F800010u, (uint32)z);
    sint32 abs_x = x < 0 ? (sint32)(0u - (uint32)x) : x;
    sint32 abs_y = y < 0 ? (sint32)(0u - (uint32)y) : y;
    sint32 abs_z = z < 0 ? (sint32)(0u - (uint32)z) : z;
    uint32 large = abs_x >= 16000 || abs_y >= 16000 || abs_z >= 16000;
    w_u16(0x1F800000u, (uint32)(large ? x >> 4 : x));
    w_u16(0x1F800002u, (uint32)(large ? y >> 4 : y));
    w_u16(0x1F800004u, (uint32)(large ? z >> 4 : z));
    SetRotMatrix(&view_rotation);
    xport_gte_write_data(0u, r_u32(0x1F800000u));
    xport_gte_write_data(1u, r_u32(0x1F800004u));
    xport_gte_execute(0x486012u);
    for (uint32 index = 0u; index < 3u; ++index)
        w_u32(0x1F800008u + 4u * index, xport_gte_read_data(25u + index));
    for (uint32 index = 0u; index < 3u; ++index)
        w_u32(0x1F800018u + 4u * index,
            r_u32(0x1F800008u + 4u * index) << (large ? 4u : 0u));
    uint32 partial = 0u;
    if (a2)
    {
        uint32 handle = r_u32(a1 + 4u);
        uint32 model = r_u32(handle);
        if (model & 3u)
            model = sub_800257CC(handle);
        else
        {
            w_u16(model - 6u, r_u16(model - 6u) + 1u);
            model = r_u32(r_u32(a1 + 4u));
        }
        uint32 scale = ((uint32)r_u16(r_u32(a1 + 8u) + 76u) * r_u16(model + 8u)) >> 8u;
        if ((uint16)scale > 0xFF00u)
            scale = 0xFF00u;
        sint32 radius = (sint32)((uint32)r_u16(model + 22u) * (uint16)scale) >> 8;
        sub_800257A0(r_u32(a1 + 4u));
        sint32 camera_x = (sint32)r_u32(0x1F800018u);
        sint32 camera_y = (sint32)r_u32(0x1F80001Cu);
        sint32 camera_z = (sint32)r_u32(0x1F800020u);
        if (camera_z < (sint32)(scene_clip.near_z - (uint32)radius))
            return 1u;
        if ((sint32)(scene_clip.far_z + (uint32)radius) < camera_z)
            return 1u;
        sint32 magnitude_y = camera_y < 0 ? (sint32)(0u - (uint32)camera_y) : camera_y;
        sint32 vertical = (sint32)((uint32)(((sint64)camera_z * scene_clip.vertical.z) >> 14)
            + (uint32)(((sint64)magnitude_y * scene_clip.vertical.y) >> 14));
        if (vertical >= radius)
            return 0u;
        sint32 magnitude_x = camera_x < 0 ? (sint32)(0u - (uint32)camera_x) : camera_x;
        sint32 horizontal = (sint32)((uint32)(((sint64)camera_z * scene_clip.horizontal.z) >> 14)
            + (uint32)(((sint64)magnitude_x * scene_clip.horizontal.x) >> 14));
        if (horizontal >= radius)
            return 0u;
        sint32 magnitude_horizontal = horizontal < 0 ? (sint32)(0u - (uint32)horizontal) : horizontal;
        if (radius < magnitude_horizontal)
        {
            sint32 magnitude_vertical = vertical < 0 ? (sint32)(0u - (uint32)vertical) : vertical;
            partial = radius >= magnitude_vertical;
        }
        else
            partial = 1u;
    }
    else
        partial = a3 != 0u;
    uint32 bytes = 56u + 8u * r_u16(0x800775A2u);
    if (r_u32(0x80077614u) < bytes)
    {
        w_u32(0x80077614u, 5600u);
        uint32 allocated = ob_draft_unresolved_call(0x8002D9FCu, 1u, 5600u);
        w_u32(0x800770F0u, allocated);
        if (!allocated)
            return 0u;
    }
    w_u32(0x80077614u, r_u32(0x80077614u) - bytes);
    uint32 node = r_u32(0x800770F0u);
    w_u8(node + 1u, partial);
    w_u16(node + 2u, r_u16(a1));
    w_u16(node + 4u, gpu_packets.order_slot);
    w_u32(node + 12u, r_u32(0x1F800018u));
    w_u32(node + 16u, r_u32(0x1F80001Cu));
    w_u32(node + 20u, r_u32(0x1F800020u));
    node = r_u32(0x800770F0u);
    w_u32(node + 24u, r_u32(a1 + 4u));
    w_u32(node + 44u, 0u);
    w_u32(node + 48u, 0u);
    w_u32(node + 28u, r_u32(a1 + 8u));
    w_u32(node + 32u, r_u32(a1 + 12u));
    w_u32(node + 36u, r_u32(a1 + 16u));
    w_u32(node + 40u, r_u32(a1 + 20u));
    ob_draft_unresolved_call(0x8005F750u, 2u, 0x1F800008u, 0x1F800024u);
    uint32 distance = ob_draft_unresolved_call(0x8005EF68u, 1u,
        r_u32(0x1F800024u) + r_u32(0x1F800028u) + r_u32(0x1F80002Cu));
    w_u32(r_u32(0x800770F0u) + 8u, distance << (large ? 4u : 0u));
    uint32 next = r_u32(0x800770F0u) + 56u;
    uint32 count = r_u16(0x800775A2u);
    if (count)
    {
        w_u16(r_u32(0x800770F0u) + 52u, count);
        ob_draft_unresolved_call(0x80032240u, 1u, next);
        next += 8u * r_u16(0x800775A2u);
    }
    else
        w_u16(r_u32(0x800770F0u) + 52u, 0u);
    node = r_u32(0x800770F0u);
    w_u16(node + 54u, 0u);
    if (r_u32(0x800773D8u))
        sub_80042368(r_u32(0x80077554u));
    else
    {
        w_u32(0x80077554u, node);
        w_u32(node + 44u, 0u);
        w_u32(node + 48u, 0u);
    }
    w_u32(0x800770F0u, next);
    uint32 result = r_u32(0x800773D8u) + 1u;
    w_u32(0x800773D8u, result);
    return result;
}


uint32 sub_80039100(uint32 a1)
{
    FUNCTION_MARKER(0x80039100u, "SLES_008.65");
    MATRIX model_rotation = {0};
    MATRIX projected_model = {0};
    uint32 transform = r_u32(a1 + 28u);
    clip_queue.object_count = 0u;
    clip_queue.view_count = 0u;
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 column = 0; column < 3; ++column)
        {
            model_rotation.m[row][column] = r_s16(transform + (column * 3 + row) * 2) >> 2;
        }
    }
    w_u32(0x800773C0u, r_u32(0x80077354u));
    if (r_u32(transform + 48u) & 0x100u)
        projected_model = view_rotation;
    else
    {
        MulMatrix0(&view_rotation, &model_rotation, &projected_model);
        ob_native_pump();
    }
    for (uint32 column = 0; column < 3; ++column)
    {
        projected_model.m[1][column] = (sint16)-projected_model.m[1][column];
    }
    uint32 scale = ((uint32)r_u16(r_u32(a1 + 28u) + 76u) * r_u16(r_u32(a1 + 24u) + 8u)) >> 8u;
    if ((uint16)scale > 0xFF00u)
        scale = 0xFF00u;
    scale &= 0xFFFFu;
    if (!scale)
    {
        /* Original break 7 rejects division by a zero model scale */
        return ob_native_missing_value(0x80039100u, "Zero model scale division");
    }
    for (uint32 axis = 0u; axis < 3u; ++axis)
    {
        sint32 coordinate = (sint32)r_u32(a1 + 12u + axis * 4u);
        sint32 rounding = coordinate <= 0 ? ((sint32)(0u - scale) >> 1) : (sint32)(scale >> 1u);
        sint32 numerator = (sint32)(((uint32)coordinate << 8u) + (uint32)rounding);
        uint32 quotient = (uint32)(numerator / (sint32)scale);
        if (axis == 1u)
            quotient = 0u - quotient;
        projected_model.t[axis] = (sint32)quotient;
    }
    uint32 magnitude = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 coordinate = projected_model.t[axis];
        uint32 absolute = coordinate < 0 ? 0u - (uint32)coordinate : (uint32)coordinate;
        if (magnitude < absolute)
            magnitude = absolute;
    }
    uint32 shift = 0;
    while (magnitude >= 0x7FF9u)
    {
        magnitude >>= 1;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            projected_model.t[axis] >>= 1;
        }
        ++shift;
    }
    if (!scene_clip.nesting)
    {
        geometry_scratch_remaining = 960u;
        w_u32(0x80077530u, 0x1F800040u);
    }
    sub_800354C8(r_u32(a1 + 24u));
    if (shift)
    {
        for (uint32 row = 0; row < 3; ++row)
        {
            for (uint32 column = 0; column < 3; ++column)
            {
                projected_model.m[row][column] >>= shift;
            }
        }
    }
    MATRIX lighting = {0};
    MulMatrix0(&light_directions, &model_rotation, &lighting);
    ob_native_pump();
    SetLightMatrix(&lighting);
    ob_native_pump();
    model_lighting = lighting;
    SetRotMatrix(&projected_model);
    ob_native_pump();
    SetTransMatrix(&projected_model);
    ob_native_pump();
    sub_8005F488(r_u32(r_u32(0x800770C0u) + 8u));
    sub_8003584C(r_u32(a1 + 24u));
    sub_8005F488(r_u16(0x80077498u));
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 column = 0; column < 3; ++column)
        {
            model_rotation.m[row][column] = projected_model.m[column][row];
        }
    }
    SetRotMatrix(&model_rotation);
    uint32 x = (uint16)-(projected_model.t[0] >> 1);
    uint32 y = (uint16)-(projected_model.t[1] >> 1);
    uint32 z = (uint16)-(projected_model.t[2] >> 1);
    xport_gte_write_data(0u, x | (y << 16));
    xport_gte_write_data(1u, z);
    xport_gte_execute(0x486012u);
    for (uint32 index = 0; index < 3; ++index)
    {
        w_u16(0x1F800020u + index * 2u, xport_gte_read_data(25u + index));
    }
    sub_80039838(r_u32(a1 + 24u), r_u16(a1 + 2u), 0x1F800020u, (shift << 1u) | 1u);
    uint32 flags = r_u16(a1 + 2u);
    mesh_state.object_flags = (uint16)(flags);
    mesh_state.set_flags = (uint16)(((flags & 0x600u) >> 2u) | (flags & 0x6000u));
    mesh_state.keep_flags = (uint16)(~((flags & 0x1800u) >> 4u));
    if (!(flags & 1u))
        sub_80039808((sint32)r_u32(a1 + 24u), (sint32)a1);
    /* The original 3979C branch is an empty function */
    uint32 result = r_u32(0x800773C0u);
    w_u32(0x80077354u, result);
    return result;
}


uint32 load_model_resource(uint32 a1)
{
    FUNCTION_MARKER(0x80033528u, "SLES_008.65");
  sint32 v1;
  uint32 v2;
  sint32 v3;
  sint32 v4;
  sint32 v5;
  uint32 v6;
  sint8 v7;
  sint8 v8;
  uint32 v9;
  uint32 v10;
  uint16 v11;
  uint32 v12;
  sint32 v13;
  uint32 v14;
  sint32 v15;
  uint32 v16;
  uint32 v17;
  sint32 v18;
  sint8 v19;
  sint8 v20;
  uint32 v21;
  uint32 v22;
  sint32 v23;
  sint32 v24;
  sint32 v25;
  sint32 v26;
  uint16 v27;
  uint16 v28;
  uint32 v29;
  sint32 v30;
  uint32 v31;
  sint16 v32;
  uint32 v33;
  uint32 v34;
  sint32 v35;
  uint32 v36;
  sint8 v37;
  sint8 v38;
  sint32 v39;
  uint32 v40;
  sint32 v41;
  sint8 v42;
  uint32 v43;
  uint32 v44;
  sint32 v45;
  uint32 v46;
  sint32 v47;
  sint32 v48;
  uint32 v49;
  sint32 v50;
  sint8 v51;
  sint8 v52;
  uint32 v53;
  uint32 v54;
  sint32 v55;
  sint32 v56;
  sint32 v57;
  sint32 v58;
  uint16 v59;
  uint16 v60;
  uint32 v61;
  sint32 v62;
  uint32 v63;
  sint16 v64;
  uint32 v65;
  uint32 v66;
  uint32 v67;
  sint32 v68;
  uint32 v69;
  sint8 v70;
  sint8 v71;
  sint32 v72;
  uint32 v73;
  sint32 v74;
  sint8 v75;
  uint32 v76;
  sint32 v77;
  uint32 v78;
  sint32 v79;
  sint32 v80;
  sint32 v81;
  sint32 v82;
  sint32 v83;
  sint32 v84;
  sint32 v85;
  sint32 v86;
  uint32 v87;
  sint32 v88;
  uint32 v89;
  sint32 v90;
  sint32 v91;
  sint32 v92;
  sint32 v93;
  sint32 v94;
  sint32 v95;
  v1 = r_u32(a1);
  sub_8002679C(a1, 1u);
  v2 = a1;
  v3 = r_u32(a1);
  v4 = v1;
  if (((r_u16((uint32)(((uint32)(r_u32(a1)) + (uint32)(2)))) & 0x40) != 0))
  {
    sub_800256CC(r_u32((uint32)((sint32)((uint32)(v3) + (uint32)(80)))));
    v2 = a1;
    v4 = v1;
  }
  v5 = 0;
  sub_80035618(r_u32(v2), v4);
  v6 = r_u32((uint32)((sint32)((uint32)(v3) + (uint32)(52))));
  v7 = r_u8((uint32)((sint32)((uint32)(v3) + (uint32)(25))));
  w_u8((uint32)((sint32)((uint32)(v3) + (uint32)(24))), ((uint32)(r_u8((uint32)((sint32)((uint32)(v3) + (uint32)(24))))) * (uint32)(4)));
  v8 = r_u8((uint32)((sint32)((uint32)(v3) + (uint32)(26))));
  w_u8((uint32)((sint32)((uint32)(v3) + (uint32)(25))), (sint32)((uint32)(4) * (uint32)(v7)));
  v9 = (r_u16((uint32)((sint32)((uint32)(v3) + (uint32)(14)))) == 0);
  w_u8((uint32)((sint32)((uint32)(v3) + (uint32)(26))), (sint32)((uint32)(4) * (uint32)(v8)));
  if (!v9)
  {
    do
    {
      v10 = r_u32(v6);
      v11 = r_u16(r_u32(v6));
      if (((v11 & 1) == 0))
      {
        if (((v11 & 6) == 6))
        {
          v12 = r_u32(v6);
          v13 = r_u16((v10 + (1) * 2u));
          v14 = v10 + 4u * (uint32)v13 + 4u;
          v15 = r_u32(r_u32((uint32)(v14)));
          v16 = v14;
          if (((v15 & 3) != 0))
          {
            v17 = sub_800257CC(r_u32((uint32)(v14)));
          }
          else
          {
            (w_u16((uint32)((sint32)((uint32)(v15) - (uint32)(6))), (r_u16((uint32)((sint32)((uint32)(v15) - (uint32)(6)))) + 1u)), r_u16((uint32)((sint32)((uint32)(v15) - (uint32)(6)))));
            v17 = r_u32(r_u32((uint32)(v14)));
          }
          v18 = ((v17 >> 2) & 0x7FFF);
          v19 = r_u8(((uint32)(v14) + (6) * 1u));
          w_u8(((uint32)(v14) + (4) * 1u), ((uint32)(r_u8(((uint32)(v14) + (4) * 1u))) * (uint32)(4)));
          v20 = r_u8(((uint32)(v14) + (5) * 1u));
          w_u8(((uint32)(v14) + (6) * 1u), (sint32)((uint32)(4) * (uint32)(v19)));
          w_u8(((uint32)(v14) + (5) * 1u), (sint32)((uint32)(4) * (uint32)(v20)));
          v21 = sub_80025700((v17 >> 17));
          v22 = sub_80025700(v18);
          v23 = ((v22 >> 4) & 0xF0);
          v24 = ((v22 >> 8) & 0xF0);
          v25 = ((uint32)(((uint32)((v21 >> 2)) << (uint32)(16))) + (uint32)((uint16)((v22) >> 16)));
          v26 = ((uint8)(v22) >> 4);
          v27 = (sint16)r_u16((0x800735f0u + ((sint32)((uint32)(3) * (uint32)(v26))) * 2u));
          v28 = (sint16)r_u16((0x800735f2u + ((sint32)((uint32)(3) * (uint32)(v26))) * 2u));
          v29 = (uint32)((v14 + (4) * 2u));
          if (((v22 & 4) != 0))
          {
            v30 = 0;
            if (v13)
            {
              v31 = (uint32)((v14 + (5) * 2u));
              do
              {
                v32 = (sint16)r_u16(v29);
                ++v30;
                w_u16(v29, (sint16)r_u16(v31));
                w_u16(v31, v32);
                v31 += (2) * 2u;
                v29 += (2) * 2u;
              }
              while (((sint32)(v30) < (sint32)(v13)));
            }
          }
          v33 = (v14 + (4) * 2u);
          v10 = v33;
          v34 = v33;
          v35 = 0;
          if (v13)
          {
            do
            {
              w_u16(v10, (uint32)v23 + (uint32)((sint32)((uint32)r_u16(v10) * v27) >> 8));
              v36 = (v10 + (1) * 2u);
              ++v35;
              w_u16(v36, (uint32)v24 + (uint32)((sint32)((uint32)r_u16(v36) * v28) >> 8));
              v10 = v36 + 2u;
            }
            while (((sint32)(v35) < (sint32)(v13)));
          }
          v37 = 0;
          v38 = 0;
          v39 = 0;
          if (v13)
          {
            v40 = v33;
            do
            {
              if ((r_u16(v40) >= 0x100u))
                v37 = (sint8)v27;
              if ((r_u16((v40 + (1) * 2u)) >= 0x100u))
                v38 = (sint8)v28;
              ++v39;
              v40 += (2) * 2u;
            }
            while (((sint32)(v39) < (sint32)(v13)));
          }
          v41 = 0;
          if (v13)
          {
            do
            {
              ++v41;
              w_u8((uint32)(v34), ((uint32)(r_u8((uint32)(v33))) - (uint32)(v37)));
              v42 = r_u8(((uint32)(v33) + (2) * 1u));
              v33 += (2) * 2u;
              w_u8(((uint32)(((v34 += 2u) - 2u)) + (1) * 1u), (sint32)((uint32)(v42) - (uint32)(v38)));
            }
            while (((sint32)(v41) < (sint32)(v13)));
          }
          if (((r_u16(v12) & 0x200) != 0))
          {
            w_u8(((uint32)(v16) + (16) * 1u), v23);
            w_u8(((uint32)(v16) + (17) * 1u), v24);
            w_u8(((uint32)(v16) + (18) * 1u), v27);
            w_u8(((uint32)(v16) + (19) * 1u), v28);
          }
          sub_800257A0(r_u32((uint32)(v16)));
          w_u32((uint32)(v16), v25);
        }
        else
          if (((v11 & 4) == 0))
        {
          v44 = r_u32(v6);
          if (((v11 & 2) != 0))
          {
            v45 = r_u16((v10 + (1) * 2u));
            v46 = v10 + 4u * (uint32)v45 + 4u;
            v47 = r_u32((uint32)((sint32)r_u32(v46)));
            v48 = (sint32)(v44 + 4u * (uint32)v45 + 4u);
            if (((v47 & 3) != 0))
            {
              v49 = sub_800257CC((sint32)r_u32(v46));
            }
            else
            {
              (w_u16((uint32)((sint32)((uint32)(v47) - (uint32)(6))), (r_u16((uint32)((sint32)((uint32)(v47) - (uint32)(6)))) + 1u)), r_u16((uint32)((sint32)((uint32)(v47) - (uint32)(6)))));
              v49 = r_u32((uint32)((sint32)r_u32(v46)));
            }
            v50 = ((v49 >> 2) & 0x7FFF);
            v51 = r_u8((uint32)((sint32)((uint32)(v48) + (uint32)(6))));
            w_u8((uint32)((sint32)((uint32)(v48) + (uint32)(4))), ((uint32)(r_u8((uint32)((sint32)((uint32)(v48) + (uint32)(4))))) * (uint32)(4)));
            v52 = r_u8((uint32)((sint32)((uint32)(v48) + (uint32)(5))));
            w_u8((uint32)((sint32)((uint32)(v48) + (uint32)(6))), (sint32)((uint32)(4) * (uint32)(v51)));
            w_u8((uint32)((sint32)((uint32)(v48) + (uint32)(5))), (sint32)((uint32)(4) * (uint32)(v52)));
            v53 = sub_80025700((v49 >> 17));
            v54 = sub_80025700(v50);
            v55 = ((v54 >> 4) & 0xF0);
            v56 = ((v54 >> 8) & 0xF0);
            v57 = ((uint32)(((uint32)((v53 >> 2)) << (uint32)(16))) + (uint32)((uint16)((v54) >> 16)));
            v58 = ((uint8)(v54) >> 4);
            v59 = (sint16)r_u16((0x800735f0u + ((sint32)((uint32)(3) * (uint32)(v58))) * 2u));
            v60 = (sint16)r_u16((0x800735f2u + ((sint32)((uint32)(3) * (uint32)(v58))) * 2u));
            v61 = (uint32)((sint32)((uint32)(v48) + (uint32)(8)));
            if (((v54 & 4) != 0))
            {
              v62 = 0;
              if (v45)
              {
                v63 = (uint32)((sint32)((uint32)(v48) + (uint32)(10)));
                do
                {
                  v64 = (sint16)r_u16(v61);
                  ++v62;
                  w_u16(v61, (sint16)r_u16(v63));
                  w_u16(v63, v64);
                  v63 += (2) * 2u;
                  v61 += (2) * 2u;
                }
                while (((sint32)(v62) < (sint32)(v45)));
              }
            }
            v65 = (v46 + (2) * 4u);
            v66 = v65;
            v67 = v65;
            v68 = 0;
            if (v45)
            {
              do
              {
                w_u16(v66, (uint32)v55 + (uint32)((sint32)((uint32)r_u16(v66) * v59) >> 8));
                v69 = (v66 + (1) * 2u);
                ++v68;
                w_u16(v69, (uint32)v56 + (uint32)((sint32)((uint32)r_u16(v69) * v60) >> 8));
                v66 = (v69 + (1) * 2u);
              }
              while (((sint32)(v68) < (sint32)(v45)));
            }
            v70 = 0;
            v71 = 0;
            v72 = 0;
            if (v45)
            {
              v73 = (uint32)(v65);
              do
              {
                if ((r_u16(v73) >= 0x100u))
                  v70 = (sint8)v59;
                if ((r_u16((v73 + (1) * 2u)) >= 0x100u))
                  v71 = (sint8)v60;
                ++v72;
                v73 += (2) * 2u;
              }
              while (((sint32)(v72) < (sint32)(v45)));
            }
            v74 = 0;
            if (v45)
            {
              do
              {
                ++v74;
                w_u8(v67, ((uint32)(r_u8(v65)) - (uint32)(v70)));
                v75 = r_u8((v65 + (2) * 1u));
                v65 += (4) * 1u;
                w_u8((v67 + (1) * 1u), (sint32)((uint32)(v75) - (uint32)(v71)));
                v67 += (2) * 1u;
              }
              while (((sint32)(v74) < (sint32)(v45)));
            }
            if (((r_u16(v44) & 0x200) != 0))
            {
              w_u8((uint32)((sint32)((uint32)(v48) + (uint32)(16))), v55);
              w_u8((uint32)((sint32)((uint32)(v48) + (uint32)(17))), v56);
              w_u8((uint32)((sint32)((uint32)(v48) + (uint32)(18))), v59);
              w_u8((uint32)((sint32)((uint32)(v48) + (uint32)(19))), v60);
            }
            sub_800257A0(r_u32((uint32)(v48)));
            w_u32((uint32)(v48), v57);
          }
          goto LABEL_51;
        }
      }
      v43 = v10 + 4u * r_u16(v10 + 2u) + 4u;
      w_u8((uint32)(v43), ((uint32)(r_u8((uint32)(v43))) * (uint32)(4)));
      v43 = (uint32)(((uint32)(v43) + (1) * 1u));
      w_u8((uint32)(v43), ((uint32)(r_u8((uint32)(v43))) * (uint32)(4)));
      w_u8(((uint32)(v43) + (1) * 1u), ((uint32)(r_u8(((uint32)(v43) + (1) * 1u))) * (uint32)(4)));
      LABEL_51:
      ++v5;

      ((v6 += 4u));
    }
    while ((v5 < r_u16((uint32)((sint32)((uint32)(v3) + (uint32)(14))))));
  }
  v76 = r_u32((uint32)((sint32)((uint32)(v3) + (uint32)(44))));
  v77 = 0;
  if (r_u16((uint32)((sint32)((uint32)(v3) + (uint32)(16)))))
  {
    v78 = (uint32)((v76 + (4) * 2u));
    do
    {
      v79 = (sint16)r_u16(v76);
      if (((sint32)(v79) >= (sint32)(0)))
        v80 = (sint32)((uint32)(v79) + (uint32)(2));
      else
        v80 = (sint32)((uint32)(v79) - (uint32)(2));
      w_u16(v76, ((sint32)(v80) >> 2));
      v81 = (sint16)r_u16(((uint32)(v78) - (3) * 2u));
      if (((sint32)(v81) >= (sint32)(0)))
        v82 = (sint32)((uint32)(v81) + (uint32)(2));
      else
        v82 = (sint32)((uint32)(v81) - (uint32)(2));
      w_u16(((uint32)(v78) - (3) * 2u), ((sint32)(v82) >> 2));
      v83 = (sint16)r_u16(((uint32)(v78) - (2) * 2u));
      if (((sint32)(v83) >= (sint32)(0)))
        v84 = (sint32)((uint32)(v83) + (uint32)(2));
      else
        v84 = (sint32)((uint32)(v83) - (uint32)(2));
      w_u16(((uint32)(v78) - (2) * 2u), ((sint32)(v84) >> 2));
      v85 = (sint32)r_u32(v78);
      if (((sint32)((sint32)r_u32(v78)) >= (sint32)(0)))
        v86 = (sint32)((uint32)(v85) + (uint32)(0x2000));
      else
        v86 = (sint32)((uint32)(v85) - (uint32)(0x2000));
      w_u32(v78, ((sint32)(v86) >> 14));
      v78 += (3) * 4u;
      ++v77;
      v76 += (6) * 2u;
    }
    while ((v77 < r_u16((uint32)((sint32)((uint32)(v3) + (uint32)(16))))));
  }
  v87 = r_u32((uint32)((sint32)((uint32)(v3) + (uint32)(48))));
  v88 = 0;
  if (r_u16((uint32)((sint32)((uint32)(v3) + (uint32)(18)))))
  {
    v89 = (v87 + (2) * 2u);
    do
    {
      v90 = (sint16)r_u16(v87);
      if (((sint32)(v90) >= (sint32)(0)))
        v91 = (sint32)((uint32)(v90) + (uint32)(2));
      else
        v91 = (sint32)((uint32)(v90) - (uint32)(2));
      w_u16(v87, ((sint32)(v91) >> 2));
      v92 = (sint16)r_u16((v89 - (1) * 2u));
      if (((sint32)(v92) >= (sint32)(0)))
        v93 = (sint32)((uint32)(v92) + (uint32)(2));
      else
        v93 = (sint32)((uint32)(v92) - (uint32)(2));
      w_u16((v89 - (1) * 2u), ((sint32)(v93) >> 2));
      v94 = (sint16)r_u16(v89);
      if (((sint32)(v94) >= (sint32)(0)))
        v95 = (sint32)((uint32)(v94) + (uint32)(2));
      else
        v95 = (sint32)((uint32)(v94) - (uint32)(2));
      w_u16(v89, ((sint32)(v95) >> 2));
      v89 += (4) * 2u;
      ++v88;
      v87 += (4) * 2u;
    }
    while ((v88 < r_u16((uint32)((sint32)((uint32)(v3) + (uint32)(18))))));
  }
  return sub_800267C4(a1, 1u);
}



void sub_80022CD4(void)
{
    FUNCTION_MARKER(0x80022CD4u, "SLES_008.65");
    uint32 requested_size = 0x190000u;
    uint32 heap;
    uint32 state = 0u;
    uint32 local = ob_draft_scratch_acquire(8u);
    /* The linked executable contains no constructor entries */
    if (r_u32(0x80075E9Cu) == 0u) w_u32(0x80075E9Cu, 1u);
    /* ResetCallback and CdInit use SDK adapters */
    ob_draft_unresolved_call(0x80059EACu, 0u);
    cd_init();
    w_u32(0x80078DC0u, 0u);
    do
    {
        heap = ob_draft_unresolved_call(0x80064008u, 1u, requested_size);
        w_u32(0x80078DC0u, heap);
        requested_size -= 0x400u;
    } while (heap == 0u && !xport_isquit());
    if (xport_isquit()) { ob_draft_scratch_release(local); return; }
    sub_80025DA0(heap, requested_size);
    cd_init();
    sub_80024EA8();
    archive_reset();
    cd_init();
    while (ob_draft_unresolved_call(0x80055FD8u, 2u, 0u, local) != 2u)
        if (xport_isquit()) { ob_draft_scratch_release(local); return; }
    sub_80026694(local + 4u, 0xEA60u, 0u);
    archive_cache_default();
    sub_80026758(local + 4u);
    cd_init();
    while (ob_draft_unresolved_call(0x80055FD8u, 2u, 0u, local) != 2u)
        if (xport_isquit()) { ob_draft_scratch_release(local); return; }
    open_resource_directory();
    archive_cache_release();
    sub_80023138();
    timers_start();
    countdown_start();
    sub_8002328C();
    start_configured_sound();
    /* Native saves do not initialize or poll memory cards */
    clear_video_memory();
    /* Skip the startup warning resource load, display and countdown */
    clear_video_memory();
    sub_800170D0();
    movie_play_startup();
    sub_80023AA8();
    sub_8001CF58();
    music_set_volume(game_options.music_volume);
    sound_set_effects_volume(game_options.effects_volume);
    while (!xport_isquit())
    {
        sub_80023308(state == 5u ? 2u : 0u);
        start_configured_sound();
        state = sub_80024400();
    }
    ob_draft_scratch_release(local);
}
