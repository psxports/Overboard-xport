#include "sound.h"
#include "native_cd_toc.h"
#include "session.h"
#include "game_clock.h"
#include "controls.h"
#include "frame.h"
#include "background.h"
#include "psx.h"
#include "front_signatures.h"
#include "native_runtime.h"
#include <stdint.h>

/* Unverified FRONT draft */
/* TODO: Main cleanup aliases still require obsolete guest SP context; pass actual object only */

void ob_front_8008EEEC(void)
{
    FUNCTION_MARKER(0x8008EEECu, "FRONT.BIN");
}

static void front_c_solid_quad(uint32 x, uint32 y, uint32 width, uint32 height)
{
    ob_append_solid_quad(x, y, width, height, 196u, 196u, 196u, 1u);
}

uint32 ob_front_8008E204(void)
{
    FUNCTION_MARKER(0x8008E204u, "FRONT.BIN");
    return ob_front_8008E20C(r_u32(0x8009BB8Cu));
}

uint32 ob_front_80092114(void)
{
    FUNCTION_MARKER(0x80092114u, "FRONT.BIN");
    w_u32(0x8009BB94u, 0x8009BD54u);
    return 0x8009BD54u;
}

uint32 ob_front_80092D1C(uint32 unused_a0, uint32 a2)
{
    FUNCTION_MARKER(0x80092D1Cu, "FRONT.BIN");
    uint32 value = r_u32(a2 + 4u) | 0x100u;
    w_u32(a2 + 4u, value);
    return value;
}

uint32 ob_front_8008E1A0(uint32 object)
{
    FUNCTION_MARKER(0x8008E1A0u, "FRONT.BIN");
    if ((r_u32(object + 120u) - 1u) < 2u)
        return 256u;
    sound_play_resource(0x8006ABFCu, 255u, 5u, 15u, 256u, 0u, 0u);
    ob_native_pump();
    w_u32(r_u32(0x8009BB88u) + 120u, 1u);
    return 1u;
}

uint32 ob_front_8008E20C(uint32 object)
{
    FUNCTION_MARKER(0x8008E20Cu, "FRONT.BIN");
    if ((r_u32(object + 120u) - 1u) < 2u)
        return 256u;
    sound_play_resource(0x8006ABFCu, 255u, 15u, 15u, 256u, 0u, 0u);
    ob_native_pump();
    w_u32(r_u32(0x8009BB8Cu) + 120u, 1u);
    return 1u;
}

uint32 ob_front_8008E4D8(void)
{
    FUNCTION_MARKER(0x8008E4D8u, "FRONT.BIN");
    uint32 object = r_u32(0x8009BB88u);
    w_u32(object + 140u, 250u);
    w_u32(object + 120u, 3u);
    uint32 played_voice = sound_play_resource(0x8006AC00u, 255u, 5u, 15u, 256u, 0u, 0u);
    ob_native_pump();
    return played_voice;
}

uint32 ob_front_80093A34(void)
{
    FUNCTION_MARKER(0x80093A34u, "FRONT.BIN");
    uint32 played_voice = sound_play_resource(0x8006AC30u, 255u, 15u, 15u, 256u, 0u, 0u);
    ob_native_pump();
    return played_voice;
}

uint32 ob_front_80093AF4(void)
{
    FUNCTION_MARKER(0x80093AF4u, "FRONT.BIN");
    uint32 played_voice = sound_play_resource(0x8006AC20u, 255u, 15u, 15u, 256u, 0u, 0u);
    ob_native_pump();
    return played_voice;
}

uint32 ob_front_800948D0(uint32 unused_a0, uint32 a2)
{
    FUNCTION_MARKER(0x800948D0u, "FRONT.BIN");
    uint32 object = r_u32(0x8009CF20u + 4u * r_u32(a2));
    w_u32(object + 116u, 80u);
    return ob_front_80094918(object, r_u8(object + 120u));
}

uint32 ob_front_800949AC(uint32 unused_a0, uint32 a2)
{
    FUNCTION_MARKER(0x800949ACu, "FRONT.BIN");
    uint32 object = r_u32(0x8009CF20u + 4u * r_u32(a2));
    w_u32(object + 116u, 40u);
    return ob_front_800949F4(object, r_u8(object + 120u));
}

uint32 ob_front_800928DC(void)
{
    FUNCTION_MARKER(0x800928DCu, "FRONT.BIN");
    uint32 i;
    for (i = 0u; i < 6u; ++i)
        ob_front_8009B8E4(0x8009CF20u + 4u * i);
    return 0u;
}

uint32 ob_front_80099890(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80099890u, "FRONT.BIN");
    if (a2 >= 9u)
        return 0u;
    return control_mappings[a1].button[ob_front_80092D30(a2)];
}

uint32 ob_front_8009B704(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x8009B704u, "FRONT.BIN");
    uint32 value;
    a2 &= 255u;
    w_u8(a1 + 120u, (uint8)a2);
    switch (a2)
    {
    case 0u: value = 0x8006AAF0u; break;
    case 1u: value = 0x8006AAF8u; break;
    case 2u: value = 0x8006AB00u; break;
    case 3u: value = 0x8006AB08u; break;
    default: return 3u;
    }
    w_u32(r_u32(a1 + 52u) + 40u, value);
    return value;
}

uint32 ob_front_8009B8E4(uint32 a1)
{
    FUNCTION_MARKER(0x8009B8E4u, "FRONT.BIN");
    uint32 object = r_u32(a1);
    sub_80045124(r_u32(object + 48u));
    ob_free_geometry_object( r_u32(r_u32(a1) + 52u));
    ob_draft_unresolved_call(0x800436ACu, 1u, r_u32(r_u32(a1)));
    return sub_800263B4(a1);
}

uint32 ob_front_8008DD3C(uint32 a1)
{
    FUNCTION_MARKER(0x8008DD3Cu, "FRONT.BIN");
    uint32 handle = ob_draft_scratch_acquire(4u);
    uint32 result;
    w_u32(handle, a1);
    sub_80045124(r_u32(a1 + 48u));
    ob_free_geometry_object( r_u32(r_u32(handle) + 52u));
    ob_draft_unresolved_call(0x800436ACu, 1u, r_u32(r_u32(handle)));
    result = sub_800263B4(handle);
    ob_draft_scratch_release(handle);
    return result;
}

uint32 ob_front_8009212C(uint32 unused_a0, uint32 a2)
{
    FUNCTION_MARKER(0x8009212Cu, "FRONT.BIN");
    uint32 mode = r_u32(a2 + 8u);
    uint32 resource;
    game_options.difficulty = (uint8)((uint8)mode);
    switch ((sint32)mode)
    {
    case 0: resource = 0x8006AC0Cu; break;
    case 1: resource = 0x8006AC10u; break;
    case 2: resource = 0x8006AC14u; break;
    default: return (sint32)mode < 2 ? 1u : 2u;
    }
    uint32 played_voice = sound_play_resource(resource,255u,15u,15u,256u,0u,0u);
    ob_native_pump();
    return played_voice;
}

uint32 ob_front_80094B7C(uint32 unused_a0, uint32 a2)
{
    FUNCTION_MARKER(0x80094B7Cu, "FRONT.BIN");
    uint32 object = r_u32(0x8009CF20u + 4u * r_u32(a2));
    uint32 result = r_u32(object + 124u);
    uint32 value;
    if (result)
        return result;
    value = r_u32(a2 + 8u);
    value = (sint32)value > 0 ? value - 1u : r_u32(a2 + 12u);
    w_u32(a2 + 8u, value);
    object = r_u32(0x8009CF20u + 4u * r_u32(a2));
    sound_play_resource(0x8006AC04u,128u,(uint32)(sint32)(sint8)r_u8(object + 112u),15u,256u,0u,0u);
    ob_native_pump();
    object = r_u32(0x8009CF20u + 4u * r_u32(a2));
    w_u32(object + 124u, 2u);
    object = r_u32(0x8009CF20u + 4u * r_u32(a2));
    result = r_u32(a2 + 8u);
    w_u8(object + 121u, (uint8)result);
    return result;
}

uint32 ob_front_800946F0(uint32 a1)
{
    FUNCTION_MARKER(0x800946F0u, "FRONT.BIN");
    uint32 width = 0u;
    uint32 i = 0u;
    uint32 cursor = a1;
    while ((sint32)i < (sint32)ob_draft_unresolved_call(0x80063FB8u,1u,a1))
    {
        uint32 character = r_u8(cursor);
        width += character == 32u ? 6u : 1u + (uint32)(sint32)(sint8)r_u8(0x8009CC53u + character);
        ++cursor;
        ++i;
    }
    return width;
}

uint32 ob_front_8009789C(uint32 a1)
{
    FUNCTION_MARKER(0x8009789Cu, "FRONT.BIN");
    uint32 target = r_u32(a1 + 16u);
    if (target)
        ob_draft_unresolved_call(target, 0u);
    target = r_u32(a1 + 28u);
    return target ? ob_draft_unresolved_call(target, 1u, a1) : 0u;
}

uint32 ob_front_80092CB0(uint32 a1)
{
    FUNCTION_MARKER(0x80092CB0u, "FRONT.BIN");
    uint32 item, target;
    background_load(0x8006AAB0u);
    frame_set_callback(background_upload);
    item = r_u32(a1 + 12u);
    target = r_u32(item + 48u);
    return target ? ob_draft_unresolved_call(target,1u,a1) : 0u;
}

uint32 ob_front_80094288(uint32 a1, uint32 a2, uint32 a3, uint32 a4, uint32 a5)
{
    FUNCTION_MARKER(0x80094288u, "FRONT.BIN");
    uint32 half_width = (uint32)((sint32)ob_front_800946F0(a1) / 2);
    uint32 left = a3 + 26u - half_width;
    uint32 row = a4 + 2u;
    if (a2 && a5 == 1u)
    {
        ob_draft_unresolved_call(0x80021460u,8u,0x8006ACD0u,0u,0u,32u,31u,a3,a4,0u);
        ob_draft_unresolved_call(0x80021460u,8u,0x8006ACD4u,0u,0u,31u,31u,a3 + 32u,a4,0u);
        return ob_front_80094488(a1,left,row,91u,15u,8u,0u);
    }
    ob_draft_unresolved_call(0x80021460u,8u,0x8006ACD8u,0u,0u,32u,31u,a3,a4,a2 ? 0u : 1u);
    ob_draft_unresolved_call(0x80021460u,8u,0x8006ACDCu,0u,0u,31u,31u,a3 + 32u,a4,a2 ? 0u : 1u);
    return ob_front_80094488(a1,left,row,45u,40u,22u,a2 ? 0u : 1u);
}

uint32 ob_front_80097FE8(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80097fe8u, "FRONT.BIN");
  sint32 v2;
  sint32 v3;
  v2 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(8))));
  if (v2)
  {
    v3 = r_u32((uint32)((sint32)((uint32)(v2) + (uint32)(20))));
    if ((v3 != v2))
    {
      do
      {
        v2 = r_u32((uint32)((sint32)((uint32)(v2) + (uint32)(20))));
        v3 = r_u32((uint32)((sint32)((uint32)(v2) + (uint32)(20))));
      }
      while ((v3 != r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(8))))));
    }
    w_u32((uint32)((sint32)((uint32)(a2) + (uint32)(16))), v2);
    w_u32((uint32)((sint32)((uint32)(a2) + (uint32)(20))), v3);
    w_u32((uint32)((sint32)((uint32)(v2) + (uint32)(20))), a2);
    w_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(8))))) + (uint32)(16))), a2);
  }
  else
  {
    w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(8))), a2);
    w_u32((uint32)((sint32)((uint32)(a2) + (uint32)(16))), a2);
    w_u32((uint32)((sint32)((uint32)(a2) + (uint32)(20))), a2);
    w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(12))), a2);
  }
  return a2;
}


uint32 ob_front_80093224(void)
{
    FUNCTION_MARKER(0x80093224u, "FRONT.BIN");
  uint32 v0;
  sint32 result;
  v0 = (ob_front_800947EC(12) != 0);
  result = 2;
  if (!v0)
  {
    v0 = (ob_front_800947EC(5) != 0);
    result = 5;
    if (!v0)
    {
      v0 = (ob_front_800947EC(7) != 0);
      result = 4;
      if (!v0)
      {
        v0 = (ob_front_800947EC(4) != 0);
        result = 6;
        if (!v0)
        {
          v0 = (ob_front_800947EC(6) != 0);
          result = 7;
          if (!v0)
            return ((ob_front_800947EC(14) != 0)) ? (0xA) : (0);
        }
      }
    }
  }
  return result;
}


uint32 ob_front_8009234C(uint32 a1)
{
    FUNCTION_MARKER(0x8009234cu, "FRONT.BIN");
  sint32 v2;
  uint32 v3;
  sint32 result;
  v2 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(8))));
  ob_front_80094488(0x8008d0f4u, 110, 34, 91, 0xfu, 0x8u, 0u);
  do
  {
    v3 = r_u32((uint32)((sint32)((uint32)(v2) + (uint32)(44))));
    if (v3)
      ob_draft_unresolved_call(v3, 2u, a1, v2);
    v2 = r_u32((uint32)((sint32)((uint32)(v2) + (uint32)(20))));
    result = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(8))));
  }
  while ((v2 != result));
  return result;
}


uint32 ob_front_80097E5C(uint32 a1)
{
    FUNCTION_MARKER(0x80097E5Cu, "FRONT.BIN");
    uint32 handle_cell = ob_draft_scratch_acquire(4u);
    w_u32(handle_cell, 0u);
    sub_800262CC(handle_cell, 36u);
    uint32 object = r_u32(handle_cell);
    ob_draft_scratch_release(handle_cell);
    if (!object)
        return 0u;
    for (uint32 offset = 0u; offset < 36u; offset += 4u)
        w_u32(object + offset, 0u);
    w_u32(object, r_u32(a1));
    for (uint32 index = 1u; index < 6u; ++index)
        w_u32(object + 12u + index * 4u, r_u32(a1 + index * 4u));
    return object;
}


uint32 ob_front_80092814(uint32 a1)
{
    FUNCTION_MARKER(0x80092814u, "FRONT.BIN");
  sint32 v2;
  uint32 v3;
  sint32 v4;
  sint32 v5;
  sint32 v6;
  sint32 v7;
  uint32 v8;
  uint32 result;
  background_load((sint32)(0u - (uint32)(2147046740)));
  v2 = 0;
  frame_set_callback(background_upload);
  v3 = (0x8009cf20u);
  v4 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(8))));
  do
  {
    v5 = ob_front_8009B540(v2, r_u32((uint32)((sint32)((uint32)(v4) + (uint32)(8)))));
    w_u32(v3, v5);
    v6 = (sint32)((uint32)(v2) + (uint32)(16));
    ++v2;
    w_u32((uint32)((sint32)((uint32)(v5) + (uint32)(108))), v6);
    v4 = r_u32((uint32)((sint32)((uint32)(v4) + (uint32)(20))));
    ((v3 += 4u));
  }
  while (((sint32)(v2) < (sint32)(6)));
  v7 = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(8))));
  w_u32((uint32)((sint32)((uint32)(a1) + (uint32)(12))), v7);
  v8 = r_u32((uint32)((sint32)((uint32)(v7) + (uint32)(48))));
  if (v8)
    ob_draft_unresolved_call(v8, 1u, a1);
  result = 0x8009C3B0u;
  w_u32(0x8009bb94u, result);
  return result;
}


uint32 ob_front_8009307C(void)
{
    FUNCTION_MARKER(0x8009307cu, "FRONT.BIN");
  uint32 v0;
  sint32 result;
  v0 = (ob_front_800947EC(12) != 0);
  result = 2;
  if (!v0)
  {
    if (ob_front_800947EC(5))
    {
      sound_play_resource((sint32)(0u - (uint32)(2147046368)), 255, 15, 15, 0x100u, 0u, 0u);
      return 5;
    }
    else
      if (ob_front_800947EC(7))
    {
      sound_play_resource((sint32)(0u - (uint32)(2147046368)), 255, 15, 15, 0x100u, 0u, 0u);
      return 4;
    }
    else
    {
      v0 = (ob_front_800947EC(4) != 0);
      result = 6;
      if (!v0)
      {
        v0 = (ob_front_800947EC(6) != 0);
        result = 7;
        if (!v0)
          return ((ob_front_800947EC(14) != 0)) ? (0xA) : (0);
      }
    }
  }
  return result;
}


uint32 ob_front_800996B8(uint32 a1)
{
    FUNCTION_MARKER(0x800996b8u, "FRONT.BIN");
  sint8 v1;
  uint32 v2;
  sint32 result;
  v1 = (sint32)((uint32)(16) * (uint32)(a1));
  v2 = (ob_front_800947EC(((sint32)((uint32)((sint32)((uint32)(16) * (uint32)(a1))) + (uint32)(4)) & 0xFC)) != 0);
  result = 1;
  if (!v2)
  {
    v2 = (ob_front_800947EC(((sint32)((uint32)(v1) + (uint32)(6)) & 0xFE)) != 0);
    result = 2;
    if (!v2)
    {
      v2 = (ob_front_800947EC((sint32)((uint32)(v1) + (uint32)(7))) != 0);
      result = 3;
      if (!v2)
      {
        v2 = (ob_front_800947EC((sint32)((uint32)(v1) + (uint32)(5))) != 0);
        result = 4;
        if (!v2)
        {
          v2 = (ob_front_800947EC(((sint32)((uint32)(v1) + (uint32)(14)) & 0xFE)) != 0);
          result = 5;
          if (!v2)
          {
            v2 = (ob_front_800947EC((sint32)((uint32)(v1) + (uint32)(15))) != 0);
            result = 6;
            if (!v2)
            {
              v2 = (ob_front_800947EC(((sint32)((uint32)(v1) + (uint32)(12)) & 0xFC)) != 0);
              result = 8;
              if (!v2)
                return ((ob_front_800947EC((sint32)((uint32)(v1) + (uint32)(3))) != 0)) ? (7) : (0);
            }
          }
        }
      }
    }
  }
  return result;
}


uint32 ob_front_800993B4(uint32 a1)
{
    FUNCTION_MARKER(0x800993b4u, "FRONT.BIN");
  sint32 v2;
  uint32 v3;
  sint32 v4;
  uint32 v5;
  sint32 result;
  sint32 v7;
  uint32 v8;
  uint32 v9;
  sint32 v10;
  v2 = 0;
  v3 = (uint32)((sint32)r_u32(0x8009c878u));
  v4 = 60;
  do
  {
    v5 = r_u32(((v3 += 4u) - 4u));
    v4 = ((uint32)(v4) + (uint32)(16));
    ++v2;
    ob_front_80094488(v5, 50, 0x3cu, 0x2du, 0x28u, 0x16u, 0u);
    result = ((sint32)(v2) < (sint32)(9));
  }
  while (((sint32)(v2) < (sint32)(9)));
  v7 = 0;
  if (((sint32)(a1) > (sint32)(0)))
  {
    v8 = 0x8009d040u;
    v9 = 0x8009d028u;
    do
    {
      v10 = (sint32)r_u32(((v8 += 4u) - 4u));
      ob_front_800994B0(v7++, a1, ((sint32)r_u32(v9) == 2), v10);
      result = ((sint32)(v7) < (sint32)(a1));
      ((v9 += 4u));
    }
    while (((sint32)(v7) < (sint32)(a1)));
  }
  return result;
}


uint32 ob_front_8009978C(uint32 a1)
{
    FUNCTION_MARKER(0x8009978cu, "FRONT.BIN");
  sint8 v1;
  uint32 v2;
  sint32 result;
  v1 = (sint32)((uint32)(16) * (uint32)(a1));
  v2 = (ob_front_800947EC(((sint32)((uint32)((sint32)((uint32)(16) * (uint32)(a1))) + (uint32)(4)) & 0xFC)) != 0);
  result = 4;
  if (!v2)
  {
    v2 = (ob_front_800947EC(((sint32)((uint32)(v1) + (uint32)(6)) & 0xFE)) != 0);
    result = 6;
    if (!v2)
    {
      v2 = (ob_front_800947EC(((sint32)((uint32)(v1) + (uint32)(14)) & 0xFE)) != 0);
      result = 14;
      if (!v2)
      {
        v2 = (ob_front_800947EC(((sint32)((uint32)(v1) + (uint32)(12)) & 0xFC)) != 0);
        result = 12;
        if (!v2)
        {
          v2 = (ob_front_800947EC((sint32)((uint32)(v1) + (uint32)(15))) != 0);
          result = 15;
          if (!v2)
          {
            v2 = (ob_front_800947EC((sint32)((uint32)(v1) + (uint32)(13))) != 0);
            result = 13;
            if (!v2)
            {
              v2 = (ob_front_800947EC((sint32)((uint32)(v1) + (uint32)(11))) != 0);
              result = 11;
              if (!v2)
              {
                v2 = (ob_front_800947EC((sint32)((uint32)(v1) + (uint32)(9))) != 0);
                result = 9;
                if (!v2)
                {
                  if (ob_front_800947EC(((sint32)((uint32)(v1) + (uint32)(10)) & 0xFE)))
                  {
                    return 10;
                  }
                  else
                  {
                    v2 = (ob_front_800947EC(((sint32)((uint32)(v1) + (uint32)(8)) & 0xF8)) != 0);
                    result = 8;
                    if (!v2)
                      return (sint32)(0u - (uint32)(1));
                  }
                }
              }
            }
          }
        }
      }
    }
  }
  return result;
}


uint32 ob_front_8008E65C(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x8008e65cu, "FRONT.BIN");
  sint32 v6;
  sint32 v7;
  sub_80021460((sint32)(0u - (uint32)(2147045980)), 0, 0, 32, 0x40u, 0x95u, a1, 0u);
  sub_80021460((sint32)(0u - (uint32)(2147045976)), 0, 0, 32, 0x40u, 0xb5u, a1, 0u);
  sub_80021460((sint32)(0u - (uint32)(2147045972)), 0, 0, 32, 0x40u, 0xd5u, a1, 0u);
  v6 = a2;
  if (a3)
  {
    ob_front_8009465C(a2, (sint32)((uint32)(a1) + (uint32)(5)), 91, 15, 0x8u, 0u);
    v6 = a3;
    v7 = (sint32)((uint32)(a1) + (uint32)(17));
  }
  else
  {
    v7 = (sint32)((uint32)(a1) + (uint32)(11));
  }
  return ob_front_8009465C(v6, v7, 91, 15, 0x8u, 0u);
}


uint32 ob_front_8008E828(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x8008e828u, "FRONT.BIN");
  sint32 result;
  result = r_u32((uint32)((sint32)((uint32)(a1) + (uint32)(12))));
  if ((result == a2))
  {
    sub_80021460((sint32)(0u - (uint32)(2147044712)), 0, 0, 32, 0x40u, 0x8bu, 0x28u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044708)), 0, 0, 32, 0x40u, 0xabu, 0x1eu, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044704)), 0, 0, 32, 0x20u, 0xabu, 0x5eu, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044700)), 0, 0, 32, 0x40u, 0xcbu, 0x20u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044696)), 0, 0, 32, 0x10u, 0xcbu, 0x60u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044692)), 0, 0, 16, 0x40u, 0xebu, 0x32u, 0u);
    return ob_front_8008E65C(130, (sint32)(0x8008d0a0u), 0);
  }
  return result;
}


uint32 ob_front_80092E84(uint32 a1)
{
    FUNCTION_MARKER(0x80092e84u, "FRONT.BIN");
    uint32 item = r_u32(a1 + 8u);
    uint32 head;
    do
    {
        uint32 row = r_u32(item);
        if (row < 18u)
            w_u32(item + 8u, ob_front_80099890(row / 9u, row % 9u));
        item = r_u32(item + 20u);
        head = r_u32(a1 + 8u);
    } while (item != head);
    return head;
}


uint32 ob_front_80092928(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80092928u, "FRONT.BIN");
    /* TODO: Resolve external symbol strcpy instead of the owning function adapter placeholder */
    /* TODO: Bind external adapter for strcpy */
    /* TODO: Confirm divide zero and overflow exception paths in the draft arithmetic */
    /* TODO: Bind original external target 0x8005c504 */
    uint32 local_objects = ob_draft_scratch_acquire(24u);
  sint8 v4;
  sint8 v5;
  sint32 v6;
  uint32 v7;
  ;
  ob_draft_unresolved_call(0x80092928u, 2u, (local_objects + 0u), 0x8008d1d8u);
  w_u8(((local_objects + 0u) + (18) * 1u), (sint8)r_u8(0x8008d1eau));
  v4 = (sint8)level_code_match();
  ob_native_pump();
  v5 = (sint32)((uint32)(v4) + (uint32)(1));
  w_u8(((local_objects + 0u) + (15) * 1u), ((uint32)(((uint8)((sint32)((uint32)(v4) + (uint32)(1))) / 0xAu)) + (uint32)(48)));
  w_u8(((local_objects + 0u) + (16) * 1u), ((uint32)(((uint8)((sint32)((uint32)(v4) + (uint32)(1))) % 0xAu)) + (uint32)(48)));
  if ((v4 == (sint32)(0u - (uint32)(1))))
    v6 = (sint32)(0u - (uint32)(2147046352));
  else
    v6 = (sint32)(0u - (uint32)(2147046356));
  sound_play_resource(v6, 255, 15, 15, 0x100u, 0u, 0u);
  countdown_centiseconds = 250;
  while (1)
  {
    ob_snapshot_controller_flags();
    sub_8002D25C((sint32)(0u - (uint32)(2146906416)), (sint32)(0u - (uint32)(2146931856)));
    update_sound_voices();
    music_update();
    ob_front_8009482C(a1);
    ob_front_800949AC(a1, a2);
    if (v5)
    {
      if (ob_front_800947EC(14))
        break;
    }
    if (((sint32)((sint32)countdown_centiseconds) <= (sint32)(0)))
      break;
    v7 = (local_objects + 0u);
    if (!v5)
      v7 = 0x8008d1ecu;
    ob_front_8009465C(v7, 128, 128, 128, 0x80u, 0u);
    while (frame_pending)
    {
        ob_native_pump();
    }

    ob_draft_unresolved_call(0x8005c504u, 1u, 0);
    pending_frame = drawing_frame;
    ob_switch_frame_buffer();
    frame_pending = 1;
  }

  ob_clear_button_edges();
  if (v5)
  {
    w_u32((uint32)((sint32)((uint32)(a2) + (uint32)(4))), ((uint32)(r_u32((uint32)((sint32)((uint32)(a2) + (uint32)(4))))) & (uint32)(~1u)));
    game_session.player_count = (uint8)(1);
    game_session.demo = (uint8)(0);
    game_session.level = (uint8)((sint32)((uint32)(v5) - (uint32)(1)));
    checkpoint_start_level();
  }
  else
  {
    ob_front_800948D0(a1, a2);
    w_u32((uint32)((sint32)((uint32)(a2) + (uint32)(4))), ((uint32)(r_u32((uint32)((sint32)((uint32)(a2) + (uint32)(4))))) | (uint32)(1u)));
  }
  { uint32 draft_return = ob_front_800947B4(); ob_draft_scratch_release(local_objects);  return draft_return; }
}


uint32 ob_front_8009350C(void)
{
    FUNCTION_MARKER(0x8009350cu, "FRONT.BIN");
  if (ob_front_800947EC(4))
  {
    sound_play_resource((sint32)(0u - (uint32)(2147046348)), 255, 15, 15, 0x100u, 0u, 0u);
    return 4;
  }
  else
    if (ob_front_800947EC(6))
  {
    sound_play_resource((sint32)(0u - (uint32)(2147046348)), 255, 15, 15, 0x100u, 0u, 0u);
    return 6;
  }
  else
    if (ob_front_800947EC(10))
  {
    sound_play_resource((sint32)(0u - (uint32)(2147046348)), 255, 15, 15, 0x100u, 0u, 0u);
    return 10;
  }
  else
    if (ob_front_800947EC(8))
  {
    sound_play_resource((sint32)(0u - (uint32)(2147046348)), 255, 15, 15, 0x100u, 0u, 0u);
    return 8;
  }
  else
    if (ob_front_800947EC(12))
  {
    sound_play_resource((sint32)(0u - (uint32)(2147046348)), 255, 15, 15, 0x100u, 0u, 0u);
    return 12;
  }
  else
    if (ob_front_800947EC(14))
  {
    sound_play_resource((sint32)(0u - (uint32)(2147046348)), 255, 15, 15, 0x100u, 0u, 0u);
    return 14;
  }
  else
    if (ob_front_800947EC(15))
  {
    sound_play_resource((sint32)(0u - (uint32)(2147046348)), 255, 15, 15, 0x100u, 0u, 0u);
    return 15;
  }
  else
    if (ob_front_800947EC(13))
  {
    sound_play_resource((sint32)(0u - (uint32)(2147046348)), 255, 15, 15, 0x100u, 0u, 0u);
    return 13;
  }
  else
    if (ob_front_800947EC(11))
  {
    sound_play_resource((sint32)(0u - (uint32)(2147046348)), 255, 15, 15, 0x100u, 0u, 0u);
    return 11;
  }
  else
    if (ob_front_800947EC(9))
  {
    sound_play_resource((sint32)(0u - (uint32)(2147046348)), 255, 15, 15, 0x100u, 0u, 0u);
    return 9;
  }
  else
  {
    return (sint32)(0u - (uint32)(1));
  }
}


uint32 ob_front_800923D4(uint32 a1)
{
    FUNCTION_MARKER(0x800923d4u, "FRONT.BIN");
    /* TODO: Bind original external target 0x8005c504 */
    uint32 local_objects = ob_draft_scratch_acquire(8u);
  sint32 v2;
  sint32 v3;
  sint32 v4;
  sint32 v5;
  ;
  v2 = 0;
  sound_play_resource((sint32)(0u - (uint32)(2147046352)), 255, 15, 15, 0x100u, 0u, 0u);
  v3 = 0;
  w_u32(((local_objects + 0u) + (0) * 4u), ob_front_80097E5C((sint32)r_u32(0x8009c914u)));
  do
  {
    v4 = ob_front_80097EF8((0x8009cc38u));
    w_u32((uint32)(ob_front_80097FE8((sint32)r_u32(((local_objects + 0u) + (0) * 4u)), v4)), v3++);
  }
  while (((sint32)(v3) < (sint32)(9)));
  ob_front_8009789C((sint32)r_u32(((local_objects + 0u) + (0) * 4u)));
  background_load((sint32)(0u - (uint32)(2147046732)));
  do
  {
    ob_snapshot_controller_flags();
    sub_8002D25C((sint32)(0u - (uint32)(2146906416)), (sint32)(0u - (uint32)(2146931856)));
    update_sound_voices();
    music_update();
    if (v2)
    {
      v5 = ob_front_8009350C();
      ob_draft_unresolved_call(r_u32((uint32)((sint32)((uint32)((sint32)r_u32(((local_objects + 0u) + (0) * 4u))) + (uint32)(24)))), 0u);
      if (((sint32)(v5) < (sint32)(0)))
        goto LABEL_14;
      ob_front_80092DAC((sint32)r_u32(((local_objects + 0u) + (0) * 4u)), r_u32((uint32)((sint32)((uint32)((sint32)r_u32(((local_objects + 0u) + (0) * 4u))) + (uint32)(12)))), v5);
      v5 = (sint32)(0u - (uint32)(1));
      v2 = 0;
      w_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)((sint32)r_u32(((local_objects + 0u) + (0) * 4u))) + (uint32)(12))))) + (uint32)(4))), ((uint32)(r_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)((sint32)r_u32(((local_objects + 0u) + (0) * 4u))) + (uint32)(12))))) + (uint32)(4))))) & (uint32)(~0x100u)));
      goto LABEL_13;
    }
    if (ob_front_800947EC(15))
    {
      control_mappings[0] = default_controls;
    }
    v5 = ob_front_80097944((local_objects + 0u));
    if (((sint32)(v5) >= (sint32)(0)))
    {
      v5 = (sint32)(0u - (uint32)(1));
      v2 = 1;
      ob_draft_unresolved_call(r_u32((uint32)((sint32)((uint32)((sint32)r_u32(((local_objects + 0u) + (0) * 4u))) + (uint32)(24)))), 0u);
      LABEL_13:
      ob_clear_button_edges();

      goto LABEL_14;
    }
    if ((v5 != (sint32)(0u - (uint32)(1))))
      break;
    LABEL_14:
    ob_front_80093E70((sint32)r_u32(0x8009c444u));

    while (frame_pending)
    {
        ob_native_pump();
    }

    ob_draft_unresolved_call(0x8005c504u, 1u, 0);
    pending_frame = drawing_frame;
    ob_switch_frame_buffer();
    frame_pending = 1;
  }
  while (((((sint32)r_u32(0x8009cc70u) != 1) || ((sint32)((sint32)countdown_centiseconds) > (sint32)(0))) && (v5 == (sint32)(0u - (uint32)(1)))));
  ob_front_800978F0((sint32)r_u32(((local_objects + 0u) + (0) * 4u)));
  ob_front_800981C8((local_objects + 0u));
  { uint32 draft_return = ob_front_8009789C(a1); ob_draft_scratch_release(local_objects);  return draft_return; }
}


uint32 ob_front_80098DFC(uint32 a1)
{
    FUNCTION_MARKER(0x80098dfcu, "FRONT.BIN");
    /* TODO: Bind original external target 0x800541a8 */
    /* TODO: Bind original external target 0x8005c504 */
    /* TODO: Recover original call carrier Call operand v0 */
  sint32 v2;
  sint32 v3;
  uint32 v4;
  uint32 v5;
  uint32 v6;
  sint32 v7;
  sint32 v8;
  uint8 *controller_cursor;
  sint32 v10;
  sint32 v12;
  uint32 v13;
  uint32 v14;
  sint32 v15;
  sint32 v16;
  sint32 v17;
  uint32 v18;
  sint32 v19;
  uint32 v20;
  sint32 v21;
  sint32 v23;
  v2 = 0;
  v3 = 0;
  if (((sint32)(a1) > (sint32)(0)))
  {
    v4 = 0x8009d040u;
    v5 = 0x8009d010u;
    v6 = 0x8009d028u;
    do
    {
      if (((sint32)r_u32(v5) == 1))
        w_u32(v6, (sint32)r_u32(v5));
      else
        w_u32(v6, 2);
      w_u32(v5, 0);
      w_u32(((v4 += 4u) - 4u), (sint32)(0u - (uint32)(1)));
      ((v5 += 4u));
      ++v2;
      ((v6 += 4u));
    }
    while (((sint32)(v2) < (sint32)(a1)));
  }
  frame_set_callback(background_upload);
  do
  {
    if (ob_draft_unresolved_call(0x800541a8u, 1u, 0))
    {
      v23 = 1;
      w_u32(0x8006C130, 1);
      v7 = 5;
    }
    else
      if (ob_draft_unresolved_call(0x800541a8u, 1u, 4))
    {
      v23 = 2;
      w_u32(0x8006C130, 2);
      v7 = 5;
    }
    else
    {
      v7 = 2;
      v23 = 0;
      w_u32(0x8006C130, 0);
    }
    while (frame_pending)
    {
        ob_native_pump();
    }

    ob_draft_unresolved_call(0x8005c504u, 1u, 0);
    pending_frame = drawing_frame;
    v8 = 0;
    ob_switch_frame_buffer();
    frame_pending = 1;
    ob_snapshot_controller_flags();
    sub_8002D25C((sint32)(0u - (uint32)(2146906416)), (sint32)(0u - (uint32)(2146931856)));
    music_update();
    update_sound_voices();
    front_c_solid_quad(40u, 36u, 304u, 176u);
    controller_cursor = game_session.controller;
    v10 = 0;
    v12 = 0;
    v13 = 0x8009d028u;
    v14 = 0x8009d040u;
    do
    {
      if (((uint32)((sint32)((uint32)(v8) - (uint32)(1))) >= 3))
      {
        v15 = v23;
      }
      else
      {
        v15 = v23;
        if ((v23 == 2))
        {
          *controller_cursor = (uint8)((sint32)((uint32)(v8) + (uint32)(4)));
          goto LABEL_23;
        }
      }
      if (v15)
        *controller_cursor = (uint8)(v8);
      else
        *controller_cursor = (uint8)((sint32)((uint32)(v12) * (uint32)(4)));
      LABEL_23:
      v16 = (sint32)r_u32(v13);

      if (((sint32)r_u32(v13) == 2))
      {
        v21 = ob_front_800996B8((sint8)*controller_cursor);
        if ((v21 == 5))
        {
          w_u32(v13, 1);
        }
        else
        {
          if ((v21 != 7))
          {
            ++controller_cursor;
            goto LABEL_60;
          }
          if (!v8)
            LABEL_58:
          v3 = 1;

        }
        goto LABEL_59;
      }
      if (((uint32)((sint32)r_u32(v13)) >= 3))
      {
        if ((v16 != 3))
        {
          ++controller_cursor;
          goto LABEL_60;
        }
        if (((v21 = (sint32)ob_front_8009978C((sint8)*controller_cursor)) != (sint32)(0u - (uint32)(1))))
        {
          ob_front_800999D8(v8, (sint32)r_u32((0x8009d040u + (v12) * 4u)), v21);
          w_u32(v13, 1);
        }
        LABEL_59:
        ++controller_cursor;

        goto LABEL_60;
      }
      if ((v16 == 1))
      {
        switch (ob_front_800996B8((sint8)*controller_cursor))
        {
          case 1:
            if (((sint32)r_u32(v14) == (sint32)(0u - (uint32)(1))))
            w_u32(v14, 8);
          else
            (w_u32(v14, ((sint32)r_u32(v14) - 1u)), (sint32)r_u32(v14));
            goto LABEL_59;

          case 2:
            if (((sint32)r_u32(v14) == 8))
            w_u32(v14, (sint32)(0u - (uint32)(1)));
          else
            (w_u32(v14, ((sint32)r_u32(v14) + 1u)), (sint32)r_u32(v14));
            goto LABEL_59;

          case 5:
            if (((sint32)r_u32(v14) == (sint32)(0u - (uint32)(1))))
          {
            v3 = 1;
            w_u32((0x8009d028u + (v12) * 4u), 2);
            v17 = 0;
            v18 = 0x8009d028u;
            do
            {
              if (((sint32)r_u32(v18) != 2))
                v3 = 0;
              ++v17;
              ((v18 += 4u));
            }
            while (((sint32)(v17) < (sint32)(v7)));
            ++controller_cursor;
          }
          else
          {
            ++controller_cursor;
            ob_clear_button_edges();
            w_u32((0x8009d028u + (v12) * 4u), 3);
          }
            break;

          case 6:
            control_mappings[v12] = default_controls;
            w_u32((0x8009cf5cu + (v10) * 4u), 4);
            w_u32((0x8009cf58u + (v10) * 4u), 11);
            w_u32((0x8009cf60u + (v10) * 4u), 6);
            w_u32((0x8009cf64u + (v10) * 4u), 14);
            w_u32((0x8009cf68u + (v10) * 4u), 13);
            w_u32((0x8009cf6cu + (v10) * 4u), 15);
            w_u32((0x8009cf70u + (v10) * 4u), 8);
            w_u32((0x8009cf74u + (v10) * 4u), 9);
            w_u32((0x8009cf78u + (v10) * 4u), 10);
            ++controller_cursor;
            break;

          case 7:
            goto LABEL_58;

          case 8:
            v3 = 1;
            v19 = 0;
            w_u32(v14, (sint32)(0u - (uint32)(1)));
            w_u32(v13, 2);
            v20 = 0x8009d028u;
            do
          {
            if (((sint32)r_u32(v20) != 2))
              v3 = 0;
            ++v19;
            ((v20 += 4u));
          }
          while (((sint32)(v19) < (sint32)(v7)));
            ++controller_cursor;
            break;

          default:
            goto LABEL_59;

        }

      }
      else
      {
        ++controller_cursor;
      }
      LABEL_60:
      v10 = ((uint32)(v10) + (uint32)(9));

      ++v12;
      ((v13 += 4u));
      ++v8;
      ((v14 += 4u));
    }
    while (((sint32)(v8) < (sint32)(v7)));
    ob_front_800993B4(v7);
  }
  while (!v3);
  return checkpoint_start_level();
}


uint32 ob_front_80098298(uint32 a1)
{
    FUNCTION_MARKER(0x80098298u, "FRONT.BIN");
    /* TODO: Bind original external target 0x800541a8 */
    /* TODO: Bind original external target 0x8005c504 */
  sint32 v2;
  uint32 v3;
  sint32 v4;
  uint32 v5;
  sint32 v6;
  sint32 v7;
  sint32 v8;
  uint32 v9;
  uint32 v10;
  sint32 v11;
  sint32 v12;
  sint32 v13;
  sint32 v14;
  uint32 v15;
  sint32 v16;
  uint32 v17;
  uint8 *controller_cursor;
  sint32 v19;
  uint32 v20;
  uint32 v21;
  sint32 v22;
  uint32 v23;
  sint32 v24;
  sint32 v25;
  uint32 v26;
  sint32 v27;
  sint32 v28;
  uint32 v29;
  sint32 v30;
  sint32 v31;
  uint8 *selected_cursor;
  uint32 v33;
  uint32 v34;
  sint32 v35;
  sint32 v36;
  uint32 v37;
  sint32 v39;
  sint32 v40;
  uint32 v41;
  v40 = 0;
  ob_clear_button_edges();
  v2 = 0;
  w_u32(0x8009d054u, 0);
  v39 = 0;
  if (((sint32)(a1) > (sint32)(0)))
  {
    v3 = (0x8009cf58u);
    do
    {
      v4 = 0;
      v5 = v3;
      do
        w_u32(((v5 += 4u) - 4u), ob_front_80099890(v2, v4++));
      while (((sint32)(v4) < (sint32)(9)));
      ++v2;
      v3 += (9) * 4u;
    }
    while (((sint32)(v2) < (sint32)(a1)));
  }
  ob_draft_unresolved_call(0x800541a8u, 1u, 0);
  ob_draft_unresolved_call(0x800541a8u, 1u, 4);
  background_load((sint32)(0u - (uint32)(2147046728)));
  frame_set_callback(background_upload);
  v6 = 1;
  if ((ob_draft_unresolved_call(0x800541a8u, 1u, 0) || ((v6 = 2), ob_draft_unresolved_call(0x800541a8u, 1u, 4))))
  {
    w_u32(0x8006C130, v6);
    v7 = 5;
  }
  else
  {
    v7 = 2;
    w_u32(0x8006C130, 0);
  }
  v8 = 0;
  v9 = 0x8009d010u;
  v10 = 0x8009cf40u;
  do
  {
    v11 = v8;
    if ((v7 == 2))
      v11 = (sint32)((uint32)(4) * (uint32)(v8));
    if (ob_controller_slot_ready(v11))
      w_u32(v10, 1);
    else
      w_u32(v10, 0);
    w_u32(((v9 += 4u) - 4u), 0);
    ++v8;
    ((v10 += 4u));
  }
  while (((sint32)(v8) < (sint32)(v7)));
  LABEL_18:
  v12 = 1;

  if ((ob_draft_unresolved_call(0x800541a8u, 1u, 0) || ((v12 = 2), ob_draft_unresolved_call(0x800541a8u, 1u, 4))))
  {
    w_u32(0x8006C130, v12);
    v13 = 5;
  }
  else
  {
    v12 = 0;
    v13 = 2;
    w_u32(0x8006C130, 0);
  }
  v14 = 0;
  ob_snapshot_controller_flags();
  sub_8002D25C((sint32)(0u - (uint32)(2146906416)), (sint32)(0u - (uint32)(2146931856)));
  front_c_solid_quad(40u, 36u, 304u, 190u);
  music_update();
  update_sound_voices();
  v15 = 0x8009cf40u;
  v16 = 0;
  v17 = 0x8009d010u;
  controller_cursor = game_session.controller;
  while (2)
  {
    if ((((uint32)((sint32)((uint32)(v14) - (uint32)(1))) < 3) && (v12 == 2)))
    {
      *controller_cursor = (uint8)((sint32)((uint32)(v14) + (uint32)(4)));
    }
    else
      if (v12)
    {
      *controller_cursor = (uint8)(v14);
    }
    else
    {
      *controller_cursor = (uint8)((sint32)((uint32)(v16) * (uint32)(4)));
    }
    v41 = v17;
    v19 = ob_front_800996B8((sint8)*controller_cursor);
    v20 = v41;
    switch (v19)
    {
      case 1:
        if (((sint32)r_u32(v15) != 1))
        goto LABEL_71;
        v21 = ((0x8009d010u + (v16) * 4u));
        if (v14)
      {
        if (!((sint32)r_u32(v21)))
          goto LABEL_44;
        w_u32(v21, 0);
      }
      else
        if ((sint32)r_u32((0x8009d010u + (0) * 4u)))
      {
        (w_u32((0x8009d010u + (0) * 4u), ((sint32)r_u32((0x8009d010u + (0) * 4u)) - 1u)), (sint32)r_u32((0x8009d010u + (0) * 4u)));
      }
      else
      {
        w_u32((0x8009d010u + (0) * 4u), 2);
      }
        goto LABEL_71;

      case 2:
        if (((sint32)r_u32(v15) == 1))
      {
        v21 = ((0x8009d010u + (v16) * 4u));
        if (v14)
        {
          if ((sint32)r_u32(v21))
            w_u32(v21, 0);
          else
            LABEL_44:
          w_u32(v21, 1);

        }
        else
          if (((sint32)r_u32((0x8009d010u + (0) * 4u)) == 2))
        {
          w_u32((0x8009d010u + (0) * 4u), 0);
        }
        else
        {
          (w_u32((0x8009d010u + (0) * 4u), ((sint32)r_u32((0x8009d010u + (0) * 4u)) + 1u)), (sint32)r_u32((0x8009d010u + (0) * 4u)));
        }
      }
        goto LABEL_71;

      case 5:
        if (((sint32)r_u32(v41) == 2))
      {
        arena_options_menu();
        v20 = v41;
        ((v15 += 4u));
      }
      else
      {
        w_u32((0x8009cf40u + (v16) * 4u), 2);
        v22 = 0;
        v23 = 0x8009cf40u;
        do
        {
          ++v22;
          ((v23 += 4u));
        }
        while (((sint32)(v22) < (sint32)(v13)));
        ((v15 += 4u));
      }
        goto LABEL_72;

      case 7:
        v27 = 0;
        if (!v14)
      {
        v28 = 0;
        v29 = 0x8009cf40u;
        do
        {
          if (((sint32)r_u32(v29) == 2))
            ++v27;
          ++v28;
          ((v29 += 4u));
        }
        while (((sint32)(v28) < (sint32)(v13)));
        if ((((sint32)r_u32((0x8009cf40u + (0) * 4u)) == 2) && ((sint32)(v27) >= (sint32)(2))))
          w_u32(0x8009d054u, 1);
      }
        goto LABEL_71;

      case 8:
        if (((sint32)r_u32(v15) == 2))
      {
        w_u32(v15, 1);
        v24 = 0;
        v25 = 0;
        v26 = 0x8009cf40u;
        do
        {
          if (((sint32)r_u32(v26) == 2))
            ++v25;
          ++v24;
          ((v26 += 4u));
        }
        while (((sint32)(v24) < (sint32)(v13)));
        if (((sint32)(v25) < (sint32)(2)))
        {
          w_u32(0x8009d054u, 0);
          ((v15 += 4u));
          goto LABEL_72;
        }
      }
      else
        if (!v14)
      {
        v39 = 1;
      }
        LABEL_71:
      ((v15 += 4u));

        LABEL_72:
      ++v16;

        v17 = (v20 + (1) * 4u);
        ++v14;
        ++controller_cursor;
        if (((sint32)(v14) < (sint32)(v13)))
        continue;
        v30 = 0;
        if (((sint32)r_u32(0x8009d054u) != 1))
        goto LABEL_88;
        game_session.selected_count = (uint8)(0);
        v31 = 0;
        selected_cursor = game_session.selected;
        v33 = 0x8009cf40u;
        v34 = 0x8009d010u;
        do
      {
        if (((sint32)r_u32(v34) == 1))
          v30 = 1;
        if (((sint32)r_u32(v33) == 2))
        {
          *selected_cursor = (uint8)(1);
          ++game_session.selected_count;
        }
        else
        {
          *selected_cursor = (uint8)(0);
        }
        ++selected_cursor;
        ((v33 += 4u));
        ++v31;
        ((v34 += 4u));
      }
      while (((sint32)(v31) < (sint32)(v13)));
        if (v30)
      {
        ob_front_80098DFC(v13);
        v36 = 0;
        v37 = 0x8009d010u;
        do
        {
          w_u32(v37, 0);
          ++v36;
          ((v37 += 4u));
        }
        while (((sint32)(v36) < (sint32)(v13)));
        w_u32(0x8009d054u, 0);
        LABEL_88:
        v35 = v13;

      }
      else
      {
        v40 = 1;
        game_session.player_count = (uint8)(5);
        v35 = v13;
      }
        ob_front_800988BC(v35);
        while (frame_pending)
        {
            ob_native_pump();
        }

        ob_draft_unresolved_call(0x8005c504u, 1u, 0);
        pending_frame = drawing_frame;
        ob_switch_frame_buffer();
        frame_pending = 1;
        if ((!v39 && !v40))
        goto LABEL_18;
        checkpoint_start_level();
        return (v39 ^ 1);

      default:
        goto LABEL_71;

    }

  }

}
