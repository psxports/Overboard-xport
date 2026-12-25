#include "sound.h"
#include "session.h"
#include "game_clock.h"
#include "controls.h"
#include "frame.h"
#include "background.h"
#include "psx.h"
#include "front_signatures.h"
#include "native_runtime.h"

uint32 ob_front_a_callback(uint32 target,uint32 available,uint32 first,uint32 second);

uint32 ob_front_8008E380(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x8008e380u, "FRONT.BIN");
  sint32 v2;
  sint32 v3;
  if ((r_u32((uint32)(((uint32)(a1) + (uint32)(12)))) == a2))
  {
    v2 = (sint32)r_u32(0x8009bb8cu);
    w_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x8009bb8cu)) + (uint32)(52))))) + (uint32)(40))), (sint32)(0u - (uint32)(2147046572)));
    w_u32((uint32)(((uint32)(r_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)(v2) + (uint32)(52))))) + (uint32)(32))))) + (uint32)(40))), (sint32)(0u - (uint32)(2147046540)));
  }
  else
  {
    v3 = (sint32)r_u32(0x8009bb8cu);
    w_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x8009bb8cu)) + (uint32)(52))))) + (uint32)(40))), (sint32)(0u - (uint32)(2147046640)));
    w_u32((uint32)(((uint32)(r_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)(v3) + (uint32)(52))))) + (uint32)(32))))) + (uint32)(40))), (sint32)(0u - (uint32)(2147046580)));
  }
  return ob_front_8008DD94((uint32)((sint32)r_u32(0x8009bb8cu)));
}


uint32 ob_front_8008E424(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x8008e424u, "FRONT.BIN");
  sint32 v2;
  sint32 v3;
  if ((r_u32((uint32)(((uint32)(a1) + (uint32)(12)))) == a2))
  {
    v2 = (sint32)r_u32(0x8009bb90u);
    w_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x8009bb90u)) + (uint32)(52))))) + (uint32)(40))), (sint32)(0u - (uint32)(2147046572)));
    w_u32((uint32)(((uint32)(r_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)(v2) + (uint32)(52))))) + (uint32)(32))))) + (uint32)(40))), (sint32)(0u - (uint32)(2147046536)));
  }
  else
  {
    v3 = (sint32)r_u32(0x8009bb90u);
    w_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x8009bb90u)) + (uint32)(52))))) + (uint32)(40))), (sint32)(0u - (uint32)(2147046640)));
    w_u32((uint32)(((uint32)(r_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)(v3) + (uint32)(52))))) + (uint32)(32))))) + (uint32)(40))), (sint32)(0u - (uint32)(2147046576)));
  }
  ob_front_8008DD94((uint32)((sint32)r_u32(0x8009bb90u)));
  return ob_front_80093E70(0x8009BB98u);
}


uint32 ob_front_8008E530(void)
{
    FUNCTION_MARKER(0x8008e530u, "FRONT.BIN");
  sint32 v0;
  v0 = (sint32)r_u32(0x8009bb8cu);
  w_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x8009bb8cu)) + (uint32)(140))), 250);
  w_u32((uint32)((sint32)((uint32)(v0) + (uint32)(120))), 3);
  return sound_play_resource((sint32)(0u - (uint32)(2147046400)), 255, 15, 15, 256u, 0u, 0u);
}


uint32 ob_front_8008E5E0(uint32 a1)
{
    FUNCTION_MARKER(0x8008e5e0u, "FRONT.BIN");
  uint32 v2;
  uint32 result;
  background_load((sint32)(0u - (uint32)(2147046744)));
  frame_set_callback(background_upload);
  v2 = r_u32((uint32)(((uint32)(r_u32((uint32)(((uint32)(a1) + (uint32)(12))))) + (uint32)(48))));
  if (v2)
    ob_front_a_callback(v2,2u,a1,r_u32(a1+12u));
  result = 0x8009BC2Cu;
  w_u32(0x8009bb94u,0x8009BC2Cu);
  return result;
}


uint32 ob_front_8008EB5C(void)
{
    FUNCTION_MARKER(0x8008eb5cu, "FRONT.BIN");
  game_session.player_count = (uint8)(1);
  game_session.level = (uint8)(0);
  game_session.demo = (uint8)(0);
  game_session.demo_index = (uint8)(0);
  sound_play_resource((sint32)(0u - (uint32)(2147046356)), 255, 15, 15, 256u, 0u, 0u);
  return checkpoint_start_level();
}


uint32 ob_front_8008EBC8(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x8008ebc8u, "FRONT.BIN");
  sint32 result;
  result = r_u32((uint32)(((uint32)(a1) + (uint32)(12))));
  if ((result == a2))
  {
    sub_80021460((sint32)(0u - (uint32)(2147044712)), 0, 0, 32, 64u, 139u, 40u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044708)), 0, 0, 32, 64u, 171u, 30u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044704)), 0, 0, 32, 32u, 171u, 94u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044700)), 0, 0, 32, 64u, 203u, 32u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044696)), 0, 0, 32, 16u, 203u, 96u, 0u);
    sub_80021460((sint32)(0u - (uint32)(2147044692)), 0, 0, 16, 64u, 235u, 50u, 0u);
    return ob_front_8008E65C(197, 0x8008D0BCu, 0x8008D0C8u);
  }
  return result;
}


uint32 ob_front_80092D30(uint32 a1)
{
    FUNCTION_MARKER(0x80092d30u, "FRONT.BIN");
  a1 &= 255u;
  sint32 result;
  switch (a1)
  {
    case 0:
      result = 10;
      break;

    case 1:
      result = 1;
      break;

    case 2:
      result = 2;
      break;

    case 3:
      result = 5;
      break;

    case 4:
      result = 6;
      break;

    case 5:
      result = 8;
      break;

    case 6:
      result = 11;
      break;

    case 7:
      result = 12;
      break;

    case 8:
      result = 9;
      break;

    default:
      result = 0;
      break;

  }

  return result;
}


void ob_front_80092DAC(uint32 menu, uint32 item, uint32 button)
{
    FUNCTION_MARKER(0x80092DACu, "FRONT.BIN");
    (void)menu;
    uint32 row = r_u32(item);
    uint32 action = ob_front_80092D30(row % 9u);
    CONTROL_MAPPING *mapping = &control_mappings[row / 9u];
    for (uint32 i = 0; i < CONTROL_SAVED_BUTTONS; ++i)
    {
        if (mapping->button[i] == button)
            mapping->button[i] = mapping->button[action];
    }
    w_u32(item + 8u, button);
    mapping->button[action] = button;
}


uint32 ob_front_800939F4(void)
{
    FUNCTION_MARKER(0x800939f4u, "FRONT.BIN");
  return sound_play_resource((sint32)(0u - (uint32)(2147046356)), 255, 15, 15, 256u, 0u, 0u);
}


uint32 ob_front_80093A74(void)
{
    FUNCTION_MARKER(0x80093a74u, "FRONT.BIN");
  return sound_play_resource((sint32)(0u - (uint32)(2147046348)), 255, 15, 15, 256u, 0u, 0u);
}


uint32 ob_front_80093B34(void)
{
    FUNCTION_MARKER(0x80093b34u, "FRONT.BIN");
  return sound_play_resource((sint32)(0u - (uint32)(2147046364)), 255, 15, 15, 256u, 0u, 0u);
}


uint32 ob_front_80094790(uint32 a1)
{
    FUNCTION_MARKER(0x80094790u, "FRONT.BIN");
  sint32 result;
  result = 1;
  w_u32(0x8009cc70u, 1);
  w_u32(0x8009cc6cu, a1);
  countdown_centiseconds = a1;
  return result;
}


uint32 ob_front_800947B4(void)
{
    FUNCTION_MARKER(0x800947b4u, "FRONT.BIN");
  sint32 result;
  result = (sint32)r_u32(0x8009cc6cu);
  countdown_centiseconds = (sint32)r_u32(0x8009cc6cu);
  return result;
}


uint32 ob_front_80094894(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80094894u, "FRONT.BIN");
  return ob_front_8009B94C((sint32)r_u32((0x8009cf20u + (r_u32(a2)) * 4u)), (r_u32((uint32)(((uint32)(a1) + (uint32)(12)))) == (uint32)(a2)));
}


uint32 ob_front_80097DFC(uint32 a1)
{
    FUNCTION_MARKER(0x80097dfcu, "FRONT.BIN");
  sint32 v2;
  uint32 v3;
  sint32 result;
  v2 = r_u32((uint32)(((uint32)(a1) + (uint32)(8))));
  do
  {
    v3 = r_u32((uint32)((sint32)((uint32)(v2) + (uint32)(44))));
    if (v3)
      ob_front_a_callback(v3,2u,a1,(uint32)v2);
    v2 = r_u32((uint32)((sint32)((uint32)(v2) + (uint32)(20))));
    result = r_u32((uint32)(((uint32)(a1) + (uint32)(8))));
  }
  while ((v2 != result));
  return result;
}


uint32 ob_front_800980B0(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x800980b0u, "FRONT.BIN");
  sint32 result;
  ob_front_80097FE8(a1, a2);
  result = a3;
  w_u32((uint32)(((uint32)(a2) + (uint32)(28))), a3);
  w_u32((uint32)(((uint32)(a3) + (uint32)(4))), a1);
  w_u32((uint32)(((uint32)(a2) + (uint32)(4))), ((uint32)(r_u32((uint32)(((uint32)(a2) + (uint32)(4))))) & (uint32)(~0x200u)));
  return result;
}


uint32 ob_front_8009A248(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x8009a248u, "FRONT.BIN");
    /* TODO: IDA supplied excess carriers to sub_8009AB74; frozen prototype governs the draft call */
  sint32 result;
  if ((a1 == 1))
  {
    ob_front_8009A2E4(1, a2);
    return ob_front_8009AB74(0);
  }
  else
  {
    result = ((sint32)a1 < 2);
    if (((sint32)a1 >= 2))
    {
      result = 2;
      if ((a1 == 2))
      {
        ob_front_8009A2E4(1, a2);
        return ob_front_8009AE68(0, a3);
      }
    }
    else
      if (!a1)
    {
      return ob_front_8009A2E4(0, a2);
    }
  }
  return result;
}


uint32 ob_front_8009B7A0(uint32 a1, uint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x8009b7a0u, "FRONT.BIN");
  sint32 result;
  result = r_u8((uint32)(((uint32)(a1) + (uint32)(120))));
  if ((result != a2))
  {
    w_u8((uint32)(((uint32)(a1) + (uint32)(120))), a2);
    if (a3)
    {
      if (((uint8)(a2) == 1))
      {
        result = (sint32)(0u - (uint32)(2147046660));
        w_u32((uint32)(((uint32)(r_u32((uint32)(((uint32)(a1) + (uint32)(52))))) + (uint32)(40))), (sint32)(0u - (uint32)(2147046660)));
      }
      else
        if (((uint8)(a2) >= 2u))
      {
        result = 3;
        if (((uint8)(a2) == 2))
        {
          result = (sint32)(0u - (uint32)(2147046652));
          w_u32((uint32)(((uint32)(r_u32((uint32)(((uint32)(a1) + (uint32)(52))))) + (uint32)(40))), (sint32)(0u - (uint32)(2147046652)));
        }
        else
          if (((uint8)(a2) == 3))
        {
          result = (sint32)(0u - (uint32)(2147046644));
          w_u32((uint32)(((uint32)(r_u32((uint32)(((uint32)(a1) + (uint32)(52))))) + (uint32)(40))), (sint32)(0u - (uint32)(2147046644)));
        }
      }
      else
      {
        result = (sint32)(0u - (uint32)(2147046668));
        w_u32((uint32)(((uint32)(r_u32((uint32)(((uint32)(a1) + (uint32)(52))))) + (uint32)(40))), (sint32)(0u - (uint32)(2147046668)));
      }
    }
    else
      if (((uint8)(a2) == 1))
    {
      result = (sint32)(0u - (uint32)(2147046664));
      w_u32((uint32)(((uint32)(r_u32((uint32)(((uint32)(a1) + (uint32)(52))))) + (uint32)(40))), (sint32)(0u - (uint32)(2147046664)));
    }
    else
      if (((uint8)(a2) >= 2u))
    {
      result = 3;
      if (((uint8)(a2) == 2))
      {
        result = (sint32)(0u - (uint32)(2147046656));
        w_u32((uint32)(((uint32)(r_u32((uint32)(((uint32)(a1) + (uint32)(52))))) + (uint32)(40))), (sint32)(0u - (uint32)(2147046656)));
      }
      else
        if (((uint8)(a2) == 3))
      {
        result = (sint32)(0u - (uint32)(2147046648));
        w_u32((uint32)(((uint32)(r_u32((uint32)(((uint32)(a1) + (uint32)(52))))) + (uint32)(40))), (sint32)(0u - (uint32)(2147046648)));
      }
    }
    else
    {
      result = (sint32)(0u - (uint32)(2147046672));
      w_u32((uint32)(((uint32)(r_u32((uint32)(((uint32)(a1) + (uint32)(52))))) + (uint32)(40))), (sint32)(0u - (uint32)(2147046672)));
    }
  }
  return result;
}
