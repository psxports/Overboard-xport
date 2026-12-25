#include "navigation.h"
#include "actor_slots.h"
#include "controls.h"
#include "archive_files.h"
#include "memory_frontier.h"
#include "world_grid.h"
#include "results.h"
#include "session.h"
#include "scene_matrices.h"
#include "sound.h"
#include "native_cd_toc.h"
#include "game_clock.h"
#include "loading.h"
#include "frame.h"
#include "psx.h"
#include "draft_signatures.h"
#include "native_runtime.h"
#include <stdint.h>

/* Unverified draft bodies */

sint32 sub_80042928(uint32 a1, uint32 a2)
{
    FUNCTION_MARKER(0x80042928u, "SLES_008.65");
  uint32 v4;
  uint32 v5;
  uint32 v6;
  sint32 v7;
  sint32 v8;
  sint32 v9;
  uint32 v10;
  sint32 v11;
  uint32 v12;
  sint32 v13;
  uint32 v14;
  sint32 v15;
  uint32 v16;
  sint32 v17;
  uint32 v18;
  sint32 v19;
  uint32 v20;
  sint32 v21;
  uint32 v22;
  sint32 v23;
  uint32 v24;
  sint32 v25;
  uint32 v26;
  sint32 v27;
  uint32 v28;
  sint32 result;
  v4 = (uint32)(a2);
  v5 = a1;
  v6 = (a1 + (40) * 2u);
  do
  {
    v7 = r_u32(((uint32)(v5) + (1) * 4u));
    v8 = r_u32(((uint32)(v5) + (2) * 4u));
    v9 = r_u32(((uint32)(v5) + (3) * 4u));
    w_u32(v4, r_u32((uint32)(v5)));
    w_u32((v4 + (1) * 4u), v7);
    w_u32((v4 + (2) * 4u), v8);
    w_u32((v4 + (3) * 4u), v9);
    v5 += (8) * 2u;
    v4 += (4) * 4u;
  }
  while ((v5 != v6));
  v10 = (uint32)((sint32)r_u32(0x80077590u));
  v11 = (sint32)((uint32)((sint16)r_u16(a1)) * (uint32)((sint16)r_u16((uint32)((sint32)r_u32(0x80077590u)))));
  if ((((sint16)r_u16(a1) ^ (sint16)r_u16((uint32)((sint32)r_u32(0x80077590u)))) < 0))
    v12 = (sint32)((uint32)(v11) - (uint32)(0x2000));
  else
    v12 = (sint32)((uint32)(v11) + (uint32)(0x2000));
  w_u16((uint32)(a2), (v12 >> 14));
  v13 = (sint32)((uint32)((sint16)r_u16((a1 + (1) * 2u))) * (uint32)((sint16)r_u16((v10 + (4) * 2u))));
  v14 = (sint32)((uint32)(v13) + (uint32)(0x2000));
  if ((((sint16)r_u16((a1 + (1) * 2u)) ^ (sint16)r_u16((v10 + (4) * 2u))) < 0))
    v14 = (sint32)((uint32)(v13) - (uint32)(0x2000));
  w_u16((uint32)((sint32)((uint32)(a2) + (uint32)(2))), (v14 >> 14));
  v15 = (sint32)((uint32)((sint16)r_u16((a1 + (2) * 2u))) * (uint32)((sint16)r_u16((v10 + (8) * 2u))));
  v16 = (sint32)((uint32)(v15) + (uint32)(0x2000));
  if ((((sint16)r_u16((a1 + (2) * 2u)) ^ (sint16)r_u16((v10 + (8) * 2u))) < 0))
    v16 = (sint32)((uint32)(v15) - (uint32)(0x2000));
  w_u16((uint32)((sint32)((uint32)(a2) + (uint32)(4))), (v16 >> 14));
  v17 = (sint32)((uint32)((sint16)r_u16((a1 + (3) * 2u))) * (uint32)((sint16)r_u16(v10)));
  v18 = (sint32)((uint32)(v17) + (uint32)(0x2000));
  if ((((sint16)r_u16((a1 + (3) * 2u)) ^ (sint16)r_u16(v10)) < 0))
    v18 = (sint32)((uint32)(v17) - (uint32)(0x2000));
  w_u16((uint32)((sint32)((uint32)(a2) + (uint32)(6))), (v18 >> 14));
  v19 = (sint32)((uint32)((sint16)r_u16((a1 + (4) * 2u))) * (uint32)((sint16)r_u16((v10 + (4) * 2u))));
  v20 = (sint32)((uint32)(v19) + (uint32)(0x2000));
  if ((((sint16)r_u16((a1 + (4) * 2u)) ^ (sint16)r_u16((v10 + (4) * 2u))) < 0))
    v20 = (sint32)((uint32)(v19) - (uint32)(0x2000));
  w_u16((uint32)((sint32)((uint32)(a2) + (uint32)(8))), (v20 >> 14));
  v21 = (sint32)((uint32)((sint16)r_u16((a1 + (5) * 2u))) * (uint32)((sint16)r_u16((v10 + (8) * 2u))));
  v22 = (sint32)((uint32)(v21) + (uint32)(0x2000));
  if ((((sint16)r_u16((a1 + (5) * 2u)) ^ (sint16)r_u16((v10 + (8) * 2u))) < 0))
    v22 = (sint32)((uint32)(v21) - (uint32)(0x2000));
  w_u16((uint32)((sint32)((uint32)(a2) + (uint32)(10))), (v22 >> 14));
  v23 = (sint32)((uint32)((sint16)r_u16((a1 + (6) * 2u))) * (uint32)((sint16)r_u16(v10)));
  v24 = (sint32)((uint32)(v23) + (uint32)(0x2000));
  if ((((sint16)r_u16((a1 + (6) * 2u)) ^ (sint16)r_u16(v10)) < 0))
    v24 = (sint32)((uint32)(v23) - (uint32)(0x2000));
  w_u16((uint32)((sint32)((uint32)(a2) + (uint32)(12))), (v24 >> 14));
  v25 = (sint32)((uint32)((sint16)r_u16((a1 + (7) * 2u))) * (uint32)((sint16)r_u16((v10 + (4) * 2u))));
  v26 = (sint32)((uint32)(v25) + (uint32)(0x2000));
  if ((((sint16)r_u16((a1 + (7) * 2u)) ^ (sint16)r_u16((v10 + (4) * 2u))) < 0))
    v26 = (sint32)((uint32)(v25) - (uint32)(0x2000));
  w_u16((uint32)((sint32)((uint32)(a2) + (uint32)(14))), (v26 >> 14));
  v27 = (sint32)((uint32)((sint16)r_u16((a1 + (8) * 2u))) * (uint32)((sint16)r_u16((v10 + (8) * 2u))));
  v28 = (sint32)((uint32)(v27) + (uint32)(0x2000));
  if ((((sint16)r_u16((a1 + (8) * 2u)) ^ (sint16)r_u16((v10 + (8) * 2u))) < 0))
    v28 = (sint32)((uint32)(v27) - (uint32)(0x2000));
  w_u16((uint32)((sint32)((uint32)(a2) + (uint32)(16))), (v28 >> 14));
  if (((r_u32(((uint32)(a1) + (12) * 4u)) & 0x20) != 0))
    sub_8002FED4(((uint32)(a1) + (6) * 4u), v10, (uint32)((sint32)((uint32)(a2) + (uint32)(24))));
  result = (r_u32((uint32)((sint32)((uint32)(a2) + (uint32)(48)))) | 0x10);
  w_u32((uint32)((sint32)((uint32)(a2) + (uint32)(48))), result);
  return result;
}


sint32 sub_8001578C(sint32 a1, sint32 a2, sint32 a3, sint32 a4)
{
    FUNCTION_MARKER(0x8001578Cu, "SLES_008.65");
    const uint32 scale = HUD_SCALE;
    uint32 offset_x = scale * 2u;
    uint32 offset_y = scale * (a4 != 0 ? 20u : 3u);
    uint32 player_cell = 0x8006C138u + (uint32)a1 * 4u;
    uint32 attributes = r_u32(r_u32(player_cell) + 108u);
    uint32 divisor = ob_draft_unresolved_call(0x800901A8u, 1u, 255u) & 0xFFFFu;
    uint32 numerator = r_u16(attributes + 174u) * 59u;
    uint32 state = r_u32(r_u32(player_cell) + 288u);
    if (divisor == 0u)
        xport_mips_break(7u);
    sint32 amount = (sint32)numerator / (sint32)divisor;
    uint32 result;
    uint32 red;
    uint32 green;
    uint32 blue;
    if (state == 21u || state == 23u)
    {
        red = 250u;
        green = 250u;
        blue = 250u;
    }
    else if (amount < 19)
    {
        result = hud_blink_phase & 2u;
        if (result == 0u)
            goto border;
        red = 200u;
        green = 0u;
        blue = 50u;
    }
    else if (amount < 38)
    {
        red = 200u;
        green = 200u;
        blue = 0u;
    }
    else
    {
        red = 0u;
        green = 200u;
        blue = 50u;
    }
    result = ob_append_solid_quad((uint32)a2 + offset_x, (uint32)a3 + offset_y,
        (uint32)amount * scale, 10u * scale, red, green, blue, 0u);
border:
    if (a4 == 0)
    {
        return (sint32)ob_append_textured_rectangle(0x800666B4u, 0u, 0u, 63u, 15u,
            (uint32)a2, 236u - scale * 16u, scale * 63u, scale * 15u, 0u);
    }
    return (sint32)result;
}

uint32 sub_8004FA0C(uint32 a1, uint32 a2, uint32 a3, uint32 a4, sint32 a5, sint32 a6)
{
    FUNCTION_MARKER(0x8004fa0cu, "SLES_008.65");
  sint32 v10;
  sint32 v13;
  sint32 v14;
  sint32 v15;
  sint16 v16;
  sint32 v17;
  sint32 v18;
  uint32 result;
  uint32 v20;
  sint32 v21;
  sint32 v22;
  sint32 v23;
  sint32 v24;
  sint32 v25;
  sint32 v26;
  sint32 v27;
  sint32 v28;
  sint32 v29;
  sint8 v30;
  v10 = (sint32)world_grid.origin_x_q8;
  w_u32((uint32)(a1), a6);
  w_u32((uint32)(((uint32)(a1) + (uint32)(4))), ((uint32)(r_u32(a3)) + (uint32)(v10)));
  w_u32((uint32)(((uint32)(a1) + (uint32)(8))), r_u32((a3 + (1) * 4u)));
  w_u32((uint32)(((uint32)(a1) + (uint32)(12))), (sint32)((uint32)((sint32)world_grid.origin_z_q8) - (uint32)(r_u32((a3 + (2) * 4u)))));
  w_u32((uint32)(((uint32)(a1) + (uint32)(16))), r_u32(a2));
  w_u32((uint32)(((uint32)(a1) + (uint32)(20))), r_u32((a2 + (1) * 4u)));
  w_u32((uint32)(((uint32)(a1) + (uint32)(24))), r_u32((a2 + (2) * 4u)));
  w_u16((uint32)(((uint32)(a1) + (uint32)(40))), r_u32(a4));
  w_u16((uint32)(((uint32)(a1) + (uint32)(42))), r_u32((a4 + (1) * 4u)));
  v13 = r_u32((a4 + (2) * 4u));
  w_u32((uint32)(((uint32)(a1) + (uint32)(108))), 2147483393);
  w_u32((uint32)(((uint32)(a1) + (uint32)(84))), 2147483393);
  w_u32((uint32)(((uint32)(a1) + (uint32)(80))), 2147483393);
  v14 = (sint16)r_u16((uint32)(((uint32)(a1) + (uint32)(42))));
  w_u32((uint32)(((uint32)(a1) + (uint32)(100))), 0);
  w_u32((uint32)(((uint32)(a1) + (uint32)(52))), a5);
  w_u16((uint32)(((uint32)(a1) + (uint32)(44))), (0u - (uint32)((sint16)(v13))));
  if (v14)
  {
    w_u16((uint32)(((uint32)(a1) + (uint32)(46))), 0);
  }
  else
  {
    v15 = r_u32((uint32)(((uint32)(a1) + (uint32)(8))));
    v16 = 8;
    if (v15 >= -640000)
    {
      v16 = 4;
      if (v15 >= -12800)
      {
        v16 = 1;
        if ((v15 <= 1638399))
          v16 = 2;
      }
    }
    w_u16((uint32)(((uint32)(a1) + (uint32)(46))), v16);
  }
  v17 = r_u32((uint32)(((uint32)(a1) + (uint32)(4))));
  v18 = r_u32((uint32)(((uint32)(a1) + (uint32)(16))));
  result = (uint32)((sint32)((uint32)(v17) - (uint32)(v18)));
  v20 = ((sint32)((uint32)(v17) - (uint32)(v18)) < 0);
  v21 = (sint32)((uint32)(v17) + (uint32)(v18));
  if (v20 || (result = (uint32)((sint32)world_grid.width_q8 < v21)) != 0 || ((v22 = r_u32(a1 + 12u)), (v23 = r_u32(a1 + 24u)), (result = v22 - v23), (v20 = (sint32)(v22 - v23) < 0), (v24 = (sint32)(v22 + v23)), v20) || (result = (uint32)((sint32)world_grid.depth_q8 < v24)) != 0)
  {
    w_u32((uint32)(((uint32)(a1) + (uint32)(48))), 0);
  }
  else
  {
    v25 = r_u32((uint32)(((uint32)(a1) + (uint32)(4))));
    v26 = r_u32((uint32)(((uint32)(a1) + (uint32)(8))));
    v27 = r_u32((uint32)(((uint32)(a1) + (uint32)(12))));
    w_u32((uint32)(((uint32)(a1) + (uint32)(48))), (0u - (uint32)(1)));
    w_u32((uint32)(((uint32)(a1) + (uint32)(176))), a6);
    w_u32((uint32)(((uint32)(a1) + (uint32)(164))), v25);
    w_u32((uint32)(((uint32)(a1) + (uint32)(168))), v26);
    w_u32((uint32)(((uint32)(a1) + (uint32)(172))), v27);
    locate_grid_cell_q8((sint32)v25, (sint32)v27, a1 + 132u);
    v28 = (sint32)world_grid.cell_size_q8;
    v29 = r_u32((uint32)(((uint32)(a1) + (uint32)(144))));
    w_u32((uint32)(((uint32)(a1) + (uint32)(156))), 2);
    w_u8((uint32)(((uint32)(a1) + (uint32)(148))), 2);
    w_u32((uint32)(((uint32)(a1) + (uint32)(160))), v28);
    v30 = r_u8((uint32)((sint32)((uint32)(v29) + (uint32)(22))));
    w_u32((uint32)(((uint32)(a1) + (uint32)(296))), a1);
    w_u32((uint32)(((uint32)(a1) + (uint32)(416))), a1);
    w_u8((uint32)(((uint32)(a1) + (uint32)(149))), v30);
    ob_draft_unresolved_call(0x8004fc64u, 7u, ((uint32)(a1) + (uint32)(204)), r_u32((uint32)(((uint32)(a1) + (uint32)(4)))), r_u32(a4), r_u32((uint32)(((uint32)(a1) + (uint32)(16)))), (uint32)a6, r_u32(a1 + 160u), 0u);
    ob_draft_unresolved_call(0x8004fc64u, 7u, ((uint32)(a1) + (uint32)(324)), r_u32((uint32)(((uint32)(a1) + (uint32)(12)))), (0u - (uint32)(r_u32((a4 + (2) * 4u)))), r_u32((uint32)(((uint32)(a1) + (uint32)(24)))), (uint32)a6, r_u32(a1 + 160u), 1u);
    w_u32((uint32)(((uint32)(a1) + (uint32)(208))), 0x800508D0u);
    result = 0x80050A2Cu;
    w_u32((uint32)(((uint32)(a1) + (uint32)(328))), 0x80050A2Cu);
  }
  return result;
}


sint32 sub_8004E9E4(uint32 a1, uint32 a2, uint32 a3, uint32 a4)
{
    FUNCTION_MARKER(0x8004e9e4u, "SLES_008.65");
  sint32 result;
  sint32 v9;
  sint32 v10;
  sint32 v11;
  uint32 v12;
  if ((((((sint16)r_u16(a1) >= 0) || ((sint16)r_u16(a2) >= 0)) || ((sint16)r_u16(a3) >= 0)) || (result = 1, ((sint16)r_u16(a4) >= 0))))
  {
    if ((((((sint16)r_u16((a1 + (1) * 2u)) >= 0) || ((sint16)r_u16((a2 + (1) * 2u)) >= 0)) || ((sint16)r_u16((a3 + (1) * 2u)) >= 0)) || (result = 2, ((sint16)r_u16((a4 + (1) * 2u)) >= 0))))
    {
      if ((((((sint32)r_u32(0x800881A0) >= (sint16)r_u16(a1)) || ((sint32)r_u32(0x800881A0) >= (sint16)r_u16(a2))) || ((sint32)r_u32(0x800881A0) >= (sint16)r_u16(a3))) || (result = 3, ((sint32)r_u32(0x800881A0) >= (sint16)r_u16(a4)))))
      {
        if ((((((sint32)r_u32(0x800896C0) >= (sint16)r_u16((a1 + (1) * 2u))) || ((sint32)r_u32(0x800896C0) >= (sint16)r_u16((a2 + (1) * 2u)))) || ((sint32)r_u32(0x800896C0) >= (sint16)r_u16((a3 + (1) * 2u)))) || (result = 4, ((sint32)r_u32(0x800896C0) >= (sint16)r_u16((a4 + (1) * 2u))))))
        {
          v9 = (sint32)gpu_packets.cursor;
          result = drawing_frame->order_table_dma + 8u;
          gpu_packets.tail = drawing_frame->order_table_dma + 8u;
          v10 = r_u32((uint32)(drawing_frame->order_table_dma + 8u));
          if (((sint32)((uint32)((sint32)gpu_packets.limit) - (uint32)((sint32)gpu_packets.cursor)) >= 40))
          {
            gpu_packets.cursor = ((uint32)((sint32)gpu_packets.cursor) + (uint32)(40));
            v11 = r_u32((uint32)(drawing_frame->order_table_dma + 8u));
            gpu_packets.tail = v9;
            w_u32((uint32)(drawing_frame->order_table_dma + 8u), ((v11 & 0xFF000000) | (v9 & 0xFFFFFF)));
            ob_draft_unresolved_call(0x800C1030u, 3u, v9, (0u - (uint32)(2146941840)), 40);
            v12 = (uint32)((sint32)gpu_packets.tail);
            w_u16((uint32)((sint32)((uint32)(v9) + (uint32)(8))), (sint16)r_u16(a1));
            w_u16((uint32)((sint32)((uint32)(v9) + (uint32)(10))), (sint16)r_u16((a1 + (1) * 2u)));
            w_u16((uint32)((sint32)((uint32)(v9) + (uint32)(16))), (sint16)r_u16(a2));
            w_u16((uint32)((sint32)((uint32)(v9) + (uint32)(18))), (sint16)r_u16((a2 + (1) * 2u)));
            w_u16((uint32)((sint32)((uint32)(v9) + (uint32)(24))), (sint16)r_u16(a3));
            w_u16((uint32)((sint32)((uint32)(v9) + (uint32)(26))), (sint16)r_u16((a3 + (1) * 2u)));
            w_u16((uint32)((sint32)((uint32)(v9) + (uint32)(32))), (sint16)r_u16(a4));
            w_u16((uint32)((sint32)((uint32)(v9) + (uint32)(34))), (sint16)r_u16((a4 + (1) * 2u)));
            result = 0;
            w_u32(v12, ((r_u32(v12) & 0xFF000000) | (v10 & 0xFFFFFF)));
          }
        }
      }
    }
  }
  return result;
}


sint32 load_level_resources(void)
{
    FUNCTION_MARKER(0x80024640u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_80055FD8 */

    /* TODO: Bind external adapter for nullsub_20 */
    /* TODO: Bind external adapter for sub_80013820 */
  static const uint16 demo_directory[5] = {6217, 6221, 6222, 6223, 6224};
  static const uint16 level_directory[30] = {
      3, 2238, 2376, 2481, 2570, 2988, 3026, 3081, 3227, 3489,
      3545, 3599, 3692, 4022, 4074, 4107, 4207, 4500, 4629, 4664,
      6151, 6190, 6199, 6201, 6203, 6205, 6207, 6211, 6213, 6215
  };
  sint32 v0;
  uint32 v1;
  w_u32(0x80084590, 0);
  actor_sequence.object_serial = 0;
  actor_schedule.scan_phase = (uint16)0;
  round_state.frame_count = 0;
  round_state.level_complete = 0;
  round_state.round_start = 0;
  v0 = 0;
  if ((sint8)game_session.player_count)
  {
    v1 = 0x8006C138u;
    do
    {
      w_u32(v1, 0);
      ++v0;
      ((v1 += 4u));
    }
    while ((v0 < (uint8)((sint8)game_session.player_count)));
  }
  w_u32(0x8006C134u, 0);
  ob_draft_unresolved_call(0x8009450Cu, 2u, 0u, 0u);
  start_configured_sound();
  ob_draft_unresolved_call(0x80055fd8u, 2u, 0, r_u32(0x80089900));
  cd_init();
  while ((ob_draft_unresolved_call(0x80055fd8u, 2u, 0, (0u - (uint32)(2146920192))) != 2))
    ;

  archive_cache_allocate(64);
  loading_begin();
  if (((sint8)game_session.demo == 1))
  {
    XASSERT(game_session.demo_index < 5);
    if (game_session.demo_index >= 5)
        abort();
    install_resource_directory(demo_directory[game_session.demo_index]);
    sub_800256CC((0x80076DACu));
    replay_playing = 1;
  }
  loading_begin();
  XASSERT(game_session.level < 30);
  if (game_session.level >= 30)
      abort();
  loading_total_bytes = install_resource_directory(level_directory[game_session.level]);
  cd_init();
  sub_800256CC(0x80066050u);
  loading_finish();
  music_init();
  sub_800224A0();
  ob_draft_unresolved_call(0x80024310u, 0u);
  archive_cache_release();
  allocate_packet_pages(71680);
  world_grid_init();
  actor_target_init();
  ob_native_pump();
  ob_draft_unresolved_call(0x80013820u, 0u);
  ob_draft_unresolved_call(0x800C1104u, 0u);
  scene_reset_lights(0, 0, 0);
  static const sint16 initial_light[3] = {0, 0, 0};
  scene_add_light(initial_light, 255u, 2u, 0u, 255u, 0u);
  ob_draft_unresolved_call(0x80093C44u, 0u);
  if (game_session.player_count >= 2)
  {
      level_effects.extra_mesh = 0;
      level_effects.scrolling_grid = 0;
      level_effects.spawn_group = 0;
      return 0;
  }
  level_effects.extra_mesh = 1;
  uint32 descriptor = r_u32(0x80077190u);
  uint8 type = r_u8(descriptor + 41);
  if (type > 4)
      return (sint32)descriptor;
  static const sint16 steps[5] = {50, 100, 150, 250, 50};
  level_effects.scrolling_grid = type != 4;
  level_effects.phase_step = steps[type];
  level_effects.spawn_group = type >= 1 && type <= 3;
  return level_effects.phase_step;
}




sint32 sub_80043120(uint32 descriptor)
{
    FUNCTION_MARKER(0x80043120u, "SLES_008.65");
    uint32 matrix = r_u32(descriptor+8u);
    uint32 camera = r_u32(0x800775D0u);
    sint32 delta[3];
    uint32 scaled = 0u;
    for (uint32 i=0u; i<3u; ++i)
    {
        delta[i] = (sint32)(r_u32(matrix+24u+i*4u)-r_u32(camera+24u+i*4u));
        w_u32(0x1F800008u+i*4u,(uint32)delta[i]);
        sint32 absolute = delta[i] < 0 ? (sint32)(0u-(uint32)delta[i]) : delta[i];
        if (absolute >= 16000) scaled = 1u;
    }
    for (uint32 i=0u; i<3u; ++i)
        w_u16(0x1F800000u+i*2u,(uint32)(scaled ? delta[i] >> 4 : delta[i]));
    SetRotMatrix(&view_rotation);
    xport_gte_write_data(0u,r_u32(0x1F800000u));
    xport_gte_write_data(1u,r_u32(0x1F800004u));
    xport_gte_execute(0x486012u);
    for (uint32 i=0u; i<3u; ++i)
        w_u32(0x1F800008u+i*4u,xport_gte_read_data(25u+i));
    for (uint32 i=0u; i<3u; ++i)
    {
        uint32 value = r_u32(0x1F800008u+i*4u);
        w_u32(0x1F800018u+i*4u,scaled ? value << 4 : value);
    }
    uint32 handle = r_u32(descriptor+4u);
    uint32 resource = r_u32(handle);
    if (resource & 3u)
        resource = (uint32)sub_800257CC((sint32)handle);
    else
    {
        w_u16(resource-6u,r_u16(resource-6u)+1u);
        resource = r_u32(r_u32(descriptor+4u));
    }
    uint32 record = ob_draft_scratch_acquire(56u);
    w_u8(record,2u); w_u8(record+1u,0u);
    w_u16(record+2u,r_u16(descriptor));
    w_u16(record+4u,gpu_packets.order_slot);
    for (uint32 i=0u; i<3u; ++i)
        w_u32(record+12u+i*4u,r_u32(0x1F800018u+i*4u));
    w_u32(record+24u,resource);
    w_u32(record+28u,r_u32(descriptor+8u));
    w_u32(record+32u,r_u32(descriptor+12u));
    w_u32(record+36u,r_u32(descriptor+16u));
    w_u32(record+40u,r_u32(descriptor+20u));
    w_u32(record+44u,0u); w_u32(record+48u,0u);
    w_u16(record+52u,0u); w_u16(record+54u,0u);
    sub_8003858C((sint32)record);
    sint32 result = (sint32)ob_draft_unresolved_call(0x800257A0u,1u,r_u32(descriptor+4u));
    ob_draft_scratch_release(record);
    return result;
}


sint32 sub_80047B54(uint32 a1, sint32 a2, sint32 a3)
{
    FUNCTION_MARKER(0x80047b54u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_80047A60 */
    /* TODO: Bind external adapter for sub_800479E0 */
  sint32 v5;
  sint32 v6;
  sint32 v7;
  uint32 v8;
  sint32 v9;
  uint32 v10;
  sint32 v11;
  uint32 v12;
  sint32 v13;
  sint32 v14;
  sint32 v15;
  sint32 v16;
  sint32 v17;
  uint32 v18;
  sint32 v19;
  sint32 v20;
  sint32 v21;
  sint32 v22;
  sint32 result;
  sint32 v24;
  if ((a3 == r_u32((a1 + (49) * 4u))))
  {
    v5 = (sint32)((uint32)(a3) + (uint32)(25));
    v6 = (0u - (uint32)(1));
    if ((r_u32((a1 + (47) * 4u)) < (sint32)((uint32)(a3) + (uint32)(25))))
      v5 = r_u32((a1 + (47) * 4u));
    v7 = 0x7FFFFFFF;
    v8 = (uint32)((sint32)r_u32(0x80077140u));
    v9 = r_u32((a1 + (6) * 4u));
    v10 = r_u32((uint32)((sint32)((uint32)((sint32)((uint32)(4) * (uint32)(v9))) + (uint32)((sint32)r_u32(0x80077148u)))));
    v11 = 0;
    if ((v9 > 0))
    {
      v12 = (v10 + (1) * 4u);
      do
      {
        v13 = (sint32)r_u32(v8);
        if (((sint32)r_u32(v8) && (((sint32)r_u32(v10) & 0x8000) == 0)))
        {
          if ((v5 < (sint32)r_u32(v12)))
          {
            if (((sint32)r_u32(v12) < v7))
            {
              v6 = v11;
              v7 = (sint32)r_u32(v12);
            }
          }
          else
          {
            v24 = v5;
            sub_800477B8((sint32)(a1), (sint32)r_u32(v8), a3, v10);
            v14 = (sint32)r_u32(v12);
            v5 = v24;
            if ((((sint32)r_u32(v10) & 0x8000) != 0))
            {
              (w_u32((a1 + (45) * 4u), (r_u32((a1 + (45) * 4u)) + 1u)), r_u32((a1 + (45) * 4u)));
              (w_u32((uint32)((sint32)((uint32)(v13) + (uint32)(184))), (r_u32((uint32)((sint32)((uint32)(v13) + (uint32)(184)))) + 1u)), r_u32((uint32)((sint32)((uint32)(v13) + (uint32)(184)))));
              v15 = r_u32((a1 + (47) * 4u));
              if (((v14 < v15) || ((v14 == v15) && (r_u32((uint32)((sint32)((uint32)(v13) + (uint32)(24)))) < r_u32((a1 + (48) * 4u))))))
              {
                w_u32((a1 + (47) * 4u), v14);
                w_u32((a1 + (48) * 4u), v11);
              }
            }
            else
              if (((sint32)r_u32(v12) < v7))
            {
              v6 = v11;
              v7 = a3;
            }
          }
        }
        v12 += (2) * 4u;
        v10 += (2) * 4u;
        ++v11;
        ((v8 += 4u));
      }
      while ((v11 < (sint32)r_u32((a1 + (6) * 4u))));
    }
    w_u32((a1 + (50) * 4u), v6);
    w_u32((a1 + (49) * 4u), v7);
  }
  if ((a3 != r_u32((a1 + (47) * 4u))))
    return ob_draft_unresolved_call(0x80047a60u, 1u, a1);
  v16 = r_u32((a1 + (48) * 4u));
  v17 = r_u32((uint32)((sint32)((uint32)((sint32)((uint32)(4) * (uint32)(v16))) + (uint32)((sint32)r_u32(0x80077140u)))));
  v18 = (uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)((sint32)((uint32)(4) * (uint32)(r_u32((a1 + (6) * 4u))))) + (uint32)((sint32)r_u32(0x80077148u)))))) + (uint32)((sint32)((uint32)(8) * (uint32)(v16)))));
  v19 = sub_800491B0(a1, v17, a3, v18);
  v20 = (sint32)r_u32(v18);
  v21 = v19;
  w_u32((v18 + (1) * 4u), 2147483393);
  w_u32(v18, ((v20 & 0xBFFF7FFF) | 0x40000000));
  v22 = r_u32((a1 + (45) * 4u));
  w_u32((a1 + (48) * 4u), (0u - (uint32)(1)));
  w_u32((a1 + (47) * 4u), 0x7FFFFFFF);
  w_u32((a1 + (45) * 4u), (sint32)((uint32)(v22) - (uint32)(1)));
  (w_u32((uint32)((sint32)((uint32)(v17) + (uint32)(184))), (r_u32((uint32)((sint32)((uint32)(v17) + (uint32)(184)))) - 1u)), r_u32((uint32)((sint32)((uint32)(v17) + (uint32)(184)))));
  ob_draft_unresolved_call(0x800479e0u, 1u, a1);
  if (v21)
    sub_80047E2C(a1, v17, a3, v21);
  result = ((sint32)r_u32(v18) & 0x40000000);
  if (result)
  {
    sub_800477B8((sint32)(a1), v17, a3, v18);
    return sub_80047450(a1, v17, v18, 128);
  }
  return result;
}


sint32 sub_80023E70(void)
{
    FUNCTION_MARKER(0x80023e70u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_80054320 */
    /* TODO: Bind external adapter for sub_800159C8 */
    /* TODO: Confirm divide zero and overflow exception paths in the draft arithmetic */
    /* TODO: Bind external adapter for sub_80013A6C */
    /* TODO: Bind external adapter for sub_8005B994 */
    /* TODO: Bind external adapter for sub_80013818 */
    /* TODO: Bind external adapter for sub_8005C504 */
    /* TODO: Bind external adapter for sub_8002CFA8 */
    /* TODO: Bind external adapter for sub_80018DB0 */
    /* TODO: Bind external adapter for sub_80017C10 */
  sint32 v0;
  sint32 v1;
  sint32 v2;
  sint32 result;
  sint32 v4;
  ob_draft_unresolved_call(0x800A9C30u, 1u, simulation_ms);
  ob_draft_unresolved_call(0x80092C6Cu, 1u, simulation_ms);
  ob_draft_unresolved_call(0x800A1964u, 1u, simulation_ms);
  ob_draft_unresolved_call(0x800A5528u, 1u, simulation_ms);
  ob_draft_unresolved_call(0x80054320u, 0u);
  v0 = tick_player_inputs();
  ob_draft_unresolved_call(0x800944C4u, 1u, simulation_ms);
  music_update();
  if ((music.requested_track != music.level_track))
  {
    music_pause_or_stop();
    ob_native_pump();
    music_play(music.requested_track, 1);
    music_set_volume(game_options.music_volume);
    music.previous_track = music.level_track;
    music.level_track = music.requested_track;
  }
  ++round_state.frame_count;
  if (!(sint8)game_session.demo)
    sub_8001627C(simulation_ms);
  sub_8002D25C((0u - (uint32)(2146906416)), (0u - (uint32)(2146931856)));
  ob_draft_unresolved_call(0x800BA1C8u, 0u);
  ob_draft_unresolved_call(0x800159c8u, 0u);
  if (!v0)
    v0 = round_transition();
  draw_frame_rate();
  draw_game_hud(simulation_ms);
  if ((((sint8)game_session.demo == 1) && (((sint32)simulation_ms % 1000) < 500)))
    ob_draft_unresolved_call(0x80013A6Cu, 7u, 0x80010934u, 156u, 206u, 128u, 128u, 128u, 0u);
  ob_draft_unresolved_call(0x800C136Cu, 0u);
  if ((sint32)r_u32((0x8006c138u + (0) * 4u)))
  {
    v1 = r_u32((uint32)((sint32)((uint32)((sint32)r_u32((0x8006c138u + (0) * 4u))) + (uint32)(124))));
    grid_follows_camera = 1u;
    w_u32(0x80077428u, (sint32)((uint32)(v1) + (uint32)(4)));
  }
  else
  {
    grid_follows_camera = 0u;
    w_u32(0x80077428u, 0);
  }
  sub_8004C944(simulation_ms);
  if ((sint32)frame_page)
    v2 = (0u - (uint32)(2146908472));
  else
    v2 = (0u - (uint32)(2146906256));
  ob_draft_unresolved_call(0x8005b994u, 2u, drawing_frame->order_table_dma, v2);
  if (((!(sint8)game_session.demo && (r_u32((uint32)((sint32)((uint32)((sint32)r_u32((0x8006c138u + (0) * 4u))) + (uint32)(288)))) != 23)) && !v0))
    v0 = ob_draft_unresolved_call(0x80013818u, 0u);
  sub_80034234();
  update_sound_voices();
  while (frame_pending)
  {
      ob_native_pump();
  }

  ob_draft_unresolved_call(0x8005c504u, 1u, 0);
  pending_frame = drawing_frame;
  ob_draft_unresolved_call(0x8002cfa8u, 0u);
  frame_pending = 1;
  if (((!(sint8)game_session.demo && (r_u32((uint32)((sint32)((uint32)((sint32)r_u32((0x8006c138u + (0) * 4u))) + (uint32)(288)))) != 23)) && !v0))
    v0 = sub_80018454();
  if (((sint32)round_state.level_complete == 1))
  {
    v0 = 9;
    if (((sint8)game_session.level != 19))
      v0 = ob_draft_unresolved_call(0x80018db0u, 0u);
  }
  result = v0;
  if (round_state.game_over)
  {
    v4 = 8;
    if (((uint8)((sint8)game_session.player_count) >= 2u))
      return ob_draft_unresolved_call(0x80017c10u, 0u);
    return v4;
  }
  return result;
}



sint32 sub_800226D0(void)
{
    FUNCTION_MARKER(0x800226d0u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_8005B994 */
    /* TODO: Bind external adapter for sub_8005C504 */
    /* TODO: Bind external adapter for sub_8002CFA8 */
    /* TODO: Confirm divide zero and overflow exception paths in the draft arithmetic */
  sint32 v0;
  sint32 v1;
  sint32 v2;
  sint32 v3;
  ;
  ;
  scene_reset_lights(0, 0, 0);
  scene_add_light(loading_light, 255u, 2u, 255u, 255u, 255u);
  sub_8002D25C((0u - (uint32)(2146906416)), (0u - (uint32)(2146931856)));
  if ((sint32)frame_page)
    v0 = (0u - (uint32)(2146906256));
  else
    v0 = (0u - (uint32)(2146908472));
  ob_draft_unresolved_call(0x8005b994u, 2u, drawing_frame->order_table_dma, v0);
  while (frame_pending)
  {
      ob_native_pump();
  }

  ob_draft_unresolved_call(0x8005c504u, 1u, 0);
  pending_frame = drawing_frame;
  ob_draft_unresolved_call(0x8002cfa8u, 0u);
  sub_8002D25C((0u - (uint32)(2146906416)), (0u - (uint32)(2146931856)));
  if ((sint32)frame_page)
    v1 = (0u - (uint32)(2146906256));
  else
    v1 = (0u - (uint32)(2146908472));
  ob_draft_unresolved_call(0x8005b994u, 2u, drawing_frame->order_table_dma, v1);
  v2 = sub_80022C1C(0x80010874u);
  sub_80022AD4(0x80010874u, 192u - (uint32)(v2 / 2), 166u, 128u, 128u, 128u, 0u);
  while (frame_pending)
  {
      ob_native_pump();
  }

  ob_draft_unresolved_call(0x8005c504u, 1u, 0);
  pending_frame = drawing_frame;
  ob_draft_unresolved_call(0x8002cfa8u, 0u);
  frame_pending = 1;
  sub_8002D25C((0u - (uint32)(2146906416)), (0u - (uint32)(2146931856)));
  sub_80022AD4(0x80010874u, 234u, 196u, 128u, 128u, 128u, 0u);
  sub_80021460((0x80067878u), 0, 0, 32, 64u, 0u, 0u, 0u);
  sub_80021460((0x8006787Cu), 0, 0, 16, 32u, 135u, 193u, 0u);
  sub_80021460((0x80067880u), 0, 0, 16, 16u, 150u, 192u, 0u);
  sub_80021460((0x80067884u), 0, 0, 16, 16u, 166u, 192u, 0u);
  sub_80021460((0x80067888u), 0, 0, 16, 16u, 182u, 192u, 0u);
  sub_80021460((0x8006788Cu), 0, 0, 16, 16u, 198u, 192u, 0u);
  sub_80021460((0x80067890u), 0, 0, 16, 16u, 214u, 192u, 0u);
  if ((sint32)frame_page)
    v3 = (0u - (uint32)(2146906256));
  else
    v3 = (0u - (uint32)(2146908472));
  ob_draft_unresolved_call(0x8005b994u, 2u, drawing_frame->order_table_dma, v3);
  while (frame_pending)
  {
      ob_native_pump();
  }

  ob_draft_unresolved_call(0x8005c504u, 1u, 0);
  pending_frame = drawing_frame;
  ob_draft_unresolved_call(0x8002cfa8u, 0u);
  frame_pending = 1;
  while (frame_pending)
  {
      ob_native_pump();
  }

  { uint32 draft_return = ob_draft_unresolved_call(0x8005c504u, 1u, 0);  return draft_return; }
}


sint32 sub_8004DB40(uint32 a1, sint32 a2, uint32 a3)
{
    FUNCTION_MARKER(0x8004db40u, "SLES_008.65");
    /* TODO: Confirm divide zero and overflow exception paths in the draft arithmetic */
    /* TODO: Bind external adapter for sub_8002C4AC */
    uint32 local_objects = ob_draft_scratch_acquire(32u);
  sint32 v5;
  uint16 v6;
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
  sint32 result;
  sint32 v19;
  sint32 v20;
  sint32 v21;
  sint16 v22;
  sint16 v23;
  sint32 v24;
  sint32 v25;
  sint32 v26;
  sint32 v27;
  sint32 i;
  sint32 v29;
  ;
  ;
  ;
  ;
  w_u32(a3, 0);
  w_u32(((local_objects + 16u) + (0) * 4u), ((uint32)(r_u32(a1)) - (uint32)(r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x800775D0u)) + (uint32)(24)))))));
  w_u32(((local_objects + 16u) + (1) * 4u), ((uint32)(r_u32((a1 + (1) * 4u))) - (uint32)(r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x800775D0u)) + (uint32)(28)))))));
  v5 = ((uint32)(r_u32((a1 + (2) * 4u))) - (uint32)(r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x800775D0u)) + (uint32)(32))))));
  ++scene_clip.grid_tests;
  w_u32(((local_objects + 16u) + (2) * 4u), v5);
  sub_8002FED4((local_objects + 16u), (uint32)(0x800898B0), (local_objects + 0u));
  if ((a2 == 2))
  {
    v6 = 353;
  }
  else
  {
    v6 = 4626;
    if ((a2 == 1))
      v6 = 1173;
  }
  if (((sint32)r_u32(local_objects + 0u) <= 0))
    v7 = ((sint32)(0u - (uint32)v6) >> 1);
  else
    v7 = (v6 >> 1);
  v8 = ((sint32)((uint32)((sint32)((uint32)((sint32)r_u32(local_objects + 0u)) << (uint32)(8))) + (uint32)(v7)) / v6);
  if (((sint32)r_u32(local_objects + 4u) <= 0))
    v9 = ((sint32)(0u - (uint32)v6) >> 1);
  else
    v9 = (v6 >> 1);
  v10 = ((sint32)((uint32)((sint32)((uint32)((sint32)r_u32(local_objects + 4u)) << (uint32)(8))) + (uint32)(v9)) / v6);
  if (((sint32)r_u32(local_objects + 8u) <= 0))
    v11 = ((sint32)(0u - (uint32)v6) >> 1);
  else
    v11 = (v6 >> 1);
  v12 = ((sint32)((uint32)((sint32)((uint32)((sint32)r_u32(local_objects + 8u)) << (uint32)(8))) + (uint32)(v11)) / v6);
  v13 = v6;
  if (((sint32)scene_clip.far_z <= 0))
    v14 = ((sint32)(0u - (uint32)v6) >> 1);
  else
    v14 = (v6 >> 1);
  v15 = (sint32)scene_clip.vertical_margin;
  scene_clip.scaled_far_z = ((sint32)((uint32)((sint32)((uint32)((sint32)scene_clip.far_z) << (uint32)(8))) + (uint32)(v14)) / v13);
  v16 = (sint32)scene_clip.horizontal_margin;
  v17 = (sint32)scene_clip.depth_margin;
  if (((sint32)scene_clip.vertical_margin < (sint32)((uint32)(v12) - (uint32)(v10))))
  {
    scene_clip.positive_y = 32760;
    v19 = (sint32)((uint32)(v12) + (uint32)(v10));
  }
  else
  {
    result = (0u - (uint32)(1));
    if (((sint32)((uint32)(v12) + (uint32)((sint32)scene_clip.vertical_margin)) < v10))
      { uint32 draft_return = result; ob_draft_scratch_release(local_objects);  return draft_return; }
    w_u32(a3, ((uint32)(r_u32(a3)) | (uint32)(4u)));
    scene_clip.positive_y = (uint16)((sint32)((uint32)(v12) - (uint32)(v10)));
    v19 = (sint32)((uint32)(v12) + (uint32)(v10));
  }
  if ((v15 < v19))
  {
    scene_clip.negative_y = 32760;
    v20 = (sint32)((uint32)(v12) - (uint32)(v8));
  }
  else
  {
    result = (0u - (uint32)(1));
    if ((v10 < (sint32)((uint32)((0u - (uint32)(v12))) - (uint32)(v15))))
      { uint32 draft_return = result; ob_draft_scratch_release(local_objects);  return draft_return; }
    w_u32(a3, ((uint32)(r_u32(a3)) | (uint32)(8u)));
    scene_clip.negative_y = (uint16)(v19);
    v20 = (sint32)((uint32)(v12) - (uint32)(v8));
  }
  if ((v16 < v20))
  {
    scene_clip.right = 32760;
    v21 = (sint32)((uint32)(v12) + (uint32)(v8));
  }
  else
  {
    result = (0u - (uint32)(1));
    if (((sint32)((uint32)(v12) + (uint32)(v16)) < v8))
      { uint32 draft_return = result; ob_draft_scratch_release(local_objects);  return draft_return; }
    w_u32(a3, ((uint32)(r_u32(a3)) | (uint32)(1u)));
    scene_clip.right = (uint16)(v20);
    v21 = (sint32)((uint32)(v12) + (uint32)(v8));
  }
  if ((v16 < v21))
  {
    scene_clip.left = 32760;
  }
  else
  {
    result = (0u - (uint32)(1));
    if ((v8 < (sint32)((uint32)((0u - (uint32)(v12))) - (uint32)(v16))))
      { uint32 draft_return = result; ob_draft_scratch_release(local_objects);  return draft_return; }
    w_u32(a3, ((uint32)(r_u32(a3)) | (uint32)(2u)));
    scene_clip.left = (uint16)(v21);
  }
  v22 = (sint32)((uint32)(v12) - (uint32)((sint32)scene_clip.near_z));
  if (((sint32)((uint32)(v12) - (uint32)((sint32)scene_clip.near_z)) >= v17))
  {
    scene_clip.near_distance = 32760;
  }
  else
  {
    result = (0u - (uint32)(1));
    if ((v12 < (sint32)((uint32)((sint32)scene_clip.near_z) - (uint32)(v17))))
      { uint32 draft_return = result; ob_draft_scratch_release(local_objects);  return draft_return; }
    w_u32(a3, ((uint32)(r_u32(a3)) | (uint32)(0x20u)));
    scene_clip.near_distance = (uint16)(v22);
  }
  v23 = (sint32)((uint32)((sint32)scene_clip.scaled_far_z) - (uint32)(v12));
  if (((sint32)((uint32)((sint32)scene_clip.scaled_far_z) - (uint32)(v12)) >= v17))
  {
    scene_clip.far_distance = 32760;
  }
  else
  {
    result = (0u - (uint32)(1));
    if (((sint32)((uint32)((sint32)scene_clip.far_z) + (uint32)(v17)) < v12))
      { uint32 draft_return = result; ob_draft_scratch_release(local_objects);  return draft_return; }
    w_u32(a3, ((uint32)(r_u32(a3)) | (uint32)(0x10u)));
    scene_clip.far_distance = (uint16)(v23);
  }
  if (!(r_u32(a3)))
    { uint32 draft_return = 1; ob_draft_scratch_release(local_objects);  return draft_return; }
  if ((a2 == 2))
  {
    v24 = (0u - (uint32)(2146960296));
    v25 = (0u - (uint32)(2146960296));
  }
  else
  {
    v24 = (0u - (uint32)(2146960680));
    v25 = (0u - (uint32)(2146960680));
    if ((a2 == 1))
    {
      v24 = (0u - (uint32)(2146960488));
      v25 = (0u - (uint32)(2146960488));
    }
  }
  ob_draft_unresolved_call(0x8002c4acu, 2u, v25, 8);
  v26 = (0u - (uint32)(1));
  v27 = 0;
  for (i = 7; (i >= 0); --i)
  {
    v29 = r_u32((uint32)((sint32)((uint32)(v24) + (uint32)(16))));
    v24 += 24;
    v26 &= v29;
    v27 |= v29;
  }

  result = (0u - (uint32)(1));
  if (!v26)
    { uint32 draft_return = (v27 != 0); ob_draft_scratch_release(local_objects);  return draft_return; }
  { uint32 draft_return = result; ob_draft_scratch_release(local_objects);  return draft_return; }
}


sint32 sub_800415E4(uint32 a1)
{
    FUNCTION_MARKER(0x800415e4u, "SLES_008.65");
    /* TODO: Bind external adapter for sub_8005F398 */
    /* TODO: Bind external adapter for sub_8005F428 */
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
  sint32 v14;
  sint32 v15;
  sint32 v16;
  sint32 result;
  uint32 v18;
  uint32 v19;
  uint32 v20;
  sint32 v21;
  uint32 v22;
  sint32 v23;
  uint32 v24;
  uint32 v25;
  sint32 v26;
  sint32 v27;
  sint32 v28;
  uint32 v29;
  sint32 v30;
  uint32 v31;
  sint32 v32;
  sint32 v33;
  sint16 v34;
  sint8 v35;
  uint32 v36;
  sint32 v37;
  w_u32(0x1F800020, r_u32(0x8007FE08));
  w_u32(0x1F800024, r_u32(0x8007FE0C));
  w_u32(0x1F800028, r_u32(0x8007FE10));
  w_u32(0x1F80002C, r_u32(0x8007FE14));
  w_u32(0x1F800030, r_u32(0x8007FE18));
  w_u32(0x1F800034, r_u32(0x8007FE1C));
  w_u32(0x1F800038, r_u32(0x8007FE20));
  w_u32(0x1F80003C, r_u32(0x8007FE24));
  w_u16(0x1F800028, (0u - (uint32)(r_u32(0x8007FE10))));
  v2 = r_u32((a1 + (6) * 4u));
  v3 = 0;
  v4 = (((uint32)(r_u16((uint32)(((uint32)(r_u32((a1 + (7) * 4u))) + (uint32)(76))))) * (uint32)((uint32)(r_u16((uint32)((sint32)((uint32)(v2) + (uint32)(8))))))) >> 8);
  if (((uint16)(v4) > 0xFF00u))
    v4 = ((uint32)(v4) & ~(65535u << 0) | (((uint32)((0u - (uint32)(256))) & 65535u) << 0));
  v5 = r_u32((a1 + (3) * 4u));
  v6 = (sint32)((uint32)(v5) << (uint32)(8));
  if ((v5 <= 0))
    v7 = (sint32)(0u - (uint32)((uint16)v4)) >> 1;
  else
    v7 = ((uint16)(v4) >> 1);
  v8 = (sint32)((uint32)(v6) + (uint32)(v7));
  if (!((uint16)(v4)))
    return (sint32)ob_native_missing_value(0x800415E4u,"BREAK 7 signed division by zero");
  w_u32(0x1F800034, (v8 / (uint16)(v4)));
  v9 = r_u32((a1 + (4) * 4u));
  v10 = (sint32)((uint32)(v9) << (uint32)(8));
  if ((v9 <= 0))
    v11 = (sint32)(0u - (uint32)((uint16)v4)) >> 1;
  else
    v11 = ((uint16)(v4) >> 1);
  v12 = (sint32)((uint32)(v10) + (uint32)(v11));
  w_u32(0x1F800038, (0u - (uint32)((v12 / (uint16)(v4)))));
  v13 = r_u32((a1 + (5) * 4u));
  v14 = (sint32)((uint32)(v13) << (uint32)(8));
  if ((v13 <= 0))
    v15 = (sint32)(0u - (uint32)((uint16)v4)) >> 1;
  else
    v15 = ((uint16)(v4) >> 1);
  v16 = ((sint32)((uint32)(v14) + (uint32)(v15)) / (uint16)(v4));
  w_u32(0x1F80003C, v16);
  result = ((uint32)v16 < (uint32)(((uint32)((r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x800770C0u)) + (uint32)(8)))) >> 1)) + (uint32)(10))));
  if (((uint32)v16 >= (uint32)(((uint32)((r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x800770C0u)) + (uint32)(8)))) >> 1)) + (uint32)(10)))))
  {
    v18 = r_u32(0x1F800038);
    v19 = r_u32(0x1F800034);
    if (((sint32)r_u32(0x1F800034) < 0))
      v19 = (0u - (uint32)(r_u32(0x1F800034)));
    if (((sint32)r_u32(0x1F800038) < 0))
      v18 = (0u - (uint32)(r_u32(0x1F800038)));
    if ((v19 < v18))
      v19 = v18;
    v20 = v16;
    if ((v16 < 0))
      v20 = (0u - (uint32)(v16));
    v21 = (v19 < 0x7FF9);
    if ((v19 >= v20))
      goto LABEL_29;
    v19 = v20;
    while (1)
    {
      v21 = (v19 < 0x7FF9);
      LABEL_29:
      v19 >>= 1;

      if (v21)
        break;
      ++v3;
      w_u32(0x1F800034, ((sint32)(r_u32(0x1F800034)) >> 1));
      w_u32(0x1F80003C, ((sint32)(r_u32(0x1F80003C)) >> 1));
      w_u32(0x1F800038, ((sint32)(r_u32(0x1F800038)) >> 1));
    }

    sub_8005F488(r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x800770C0u)) + (uint32)(8)))));
    if (v3)
    {
      for (uint32 i=0u; i<9u; ++i)
        w_u16(0x1F800020u+i*2u,(uint32)((sint32)r_s16(0x1F800020u+i*2u) >> (v3 & 31)));
    }
    ob_draft_unresolved_call(0x8005f398u, 1u, 528482336);
    ob_draft_unresolved_call(0x8005f428u, 1u, 528482336);
    v22 = (sint32)((uint32)(4) * (uint32)(r_u16((uint32)((sint32)((uint32)(v2) + (uint32)(10))))));
    if ((v22 >= (sint32)geometry_scratch_remaining))
    {
      w_u32(0x80077574u, sub_8002D98C(v22));
    }
    else
    {
      geometry_scratch_remaining = ((uint32)((sint32)geometry_scratch_remaining) - (uint32)(v22));
      w_u32(0x80077574u, (sint32)r_u32(0x80077530u));
      w_u32(0x80077530u, ((uint32)((sint32)r_u32(0x80077530u)) + (uint32)(v22)));
    }
    mesh_state.vertex_count = r_u16((uint32)((sint32)((uint32)(v2) + (uint32)(10))));
    sub_8003584C(v2);
    if (!(sint32)scene_clip.nesting)
      gpu_packets.tail = drawing_frame->order_table_dma + 4u * gpu_packets.order_slot;
    v23 = (sint32)gpu_packets.cursor;
    v24 = (uint32)((sint32)gpu_packets.tail);
    v25 = r_u32((uint32)((sint32)((uint32)(v2) + (uint32)(40))));
    v26 = r_u16((uint32)((sint32)((uint32)(v2) + (uint32)(14))));
    v27 = (sint32)r_u32(0x80077574u);
    v28 = r_u32((uint32)((sint32)gpu_packets.tail));
    if (r_u16((uint32)((sint32)((uint32)(v2) + (uint32)(14)))))
    {
      v29 = (v25 + (17) * 2u);
      v30 = (sint32)((uint32)((sint32)gpu_packets.cursor) - (uint32)(33));
      do
      {
        v31 = (uint32)(v23);
        v32 = r_u32((uint32)((v29 - (7) * 2u)));
        w_u32(v24, ((r_u32(v24) & 0xFF000000) | (v23 & 0xFFFFFF)));
        v30 += 40;
        w_u32((uint32)((sint32)((uint32)(v30) + (uint32)(1))), r_u32((uint32)((sint32)((uint32)((sint32)((uint32)(4) * (uint32)((uint16)((sint16)r_u16((v29 - (11) * 2u)))))) + (uint32)(v27)))));
        w_u32((uint32)((sint32)((uint32)(v30) + (uint32)(9))), r_u32((uint32)((sint32)((uint32)((sint32)((uint32)(4) * (uint32)((uint16)((sint16)r_u16((v29 - (10) * 2u)))))) + (uint32)(v27)))));
        w_u32((uint32)((sint32)((uint32)(v30) + (uint32)(25))), r_u32((uint32)((sint32)((uint32)((sint32)((uint32)(4) * (uint32)((uint16)((sint16)r_u16((v29 - (9) * 2u)))))) + (uint32)(v27)))));
        v33 = r_u32((uint32)((sint32)((uint32)((sint32)((uint32)(4) * (uint32)((uint16)((sint16)r_u16((v29 - (8) * 2u)))))) + (uint32)(v27))));
        w_u32((uint32)((sint32)((uint32)(v30) - (uint32)(3))), 8355711);
        w_u32((uint32)((sint32)((uint32)(v30) + (uint32)(17))), v33);
        w_u16((uint32)((sint32)((uint32)(v30) + (uint32)(5))), (sint16)r_u16((v29 - (3) * 2u)));
        w_u16((uint32)((sint32)((uint32)(v30) + (uint32)(13))), (sint16)r_u16((v29 - (2) * 2u)));
        v23 += 40;
        w_u16((uint32)((sint32)((uint32)(v30) + (uint32)(29))), (sint16)r_u16((v29 - (1) * 2u)));
        v34 = (sint16)r_u16(v29);
        w_u16((uint32)((sint32)((uint32)(v30) + (uint32)(7))), (uint16)((v32) >> 16));
        w_u16((uint32)((sint32)((uint32)(v30) + (uint32)(15))), v32);
        w_u16((uint32)((sint32)((uint32)(v30) + (uint32)(21))), v34);
        v24 = v31;
        if (((r_u16(v25) & 0x100) != 0))
          v35 = 46;
        else
          v35 = 44;
        w_u8((uint32)((sint32)((uint32)(v30) - (uint32)(4))), 9);
        w_u8((uint32)(v30), v35);
        v29 += (22) * 2u;
        --v26;
        v25 += (22) * 2u;
      }
      while ((v26 > 0));
    }
    v36 = r_u32(v24);
    v37 = (uint16)((sint16)r_u16(0x80077498u));
    gpu_packets.cursor = v23;
    gpu_packets.tail = (sint32)(v24);
    w_u32(v24, ((v36 & 0xFF000000) | (v28 & 0xFFFFFF)));
    return (sint32)ob_draft_unresolved_call(0x8005F488u, 1u, (uint32)v37);
  }
  return result;
}


sint32 sub_8002D25C(uint32 a1, sint32 a2)
{
    FUNCTION_MARKER(0x8002d25cu, "SLES_008.65");
    /* TODO: Bind external adapter for sub_8002DB08 */
    /* TODO: Bind external adapter for sub_8002DB80 */
    /* TODO: Bind external adapter for sub_80041B74 */
    /* TODO: Resolve external symbol __PAIR64__ instead of the owning function adapter placeholder */
    /* TODO: Bind external adapter for __PAIR64__ */
    /* TODO: Bind external adapter for sub_8005C954 */
  sint32 v5;
  sint32 v6;
  sint32 v7;
  sint64 v9;
  sint64 v10;
  sint32 v12;
  uint32 v13;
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
  sint32 v29;
  sint32 v30;
  sint32 v31;
  sint32 v32;
  sint32 v33;
  sint32 v34;
  sint32 v35;
  if ((r_u32((a1 + (38) * 4u)) != 2137281625))
    return 0;
  sub_8002CEB0(a1);
  v5 = r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x8007741Cu)) + (uint32)(12))));
  v6 = r_u32((uint32)((sint32)((uint32)(v5) + (uint32)(24))));
  v7 = r_u32((uint32)((sint32)((uint32)(v5) + (uint32)(28))));
  w_u32(0x80077590u, (sint32)((a1 + (18) * 4u)));
  w_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x800770C0u)) + (uint32)(4))), a1);
  w_u16(0x800774A4u, (v6 >> 1));
  w_u16(0x800774A6u, (v7 >> 1));
  ob_draft_unresolved_call(0x8002db08u, 0u);
  update_geometry_dimensions();
  ob_native_pump();
  w_u32(0x800775D0u, a2);
  if ((scene_light_count == 0))
    ob_draft_unresolved_call(0x8002db80u, 4u, 18u, 0x80010984u, 0u, 0u);
  ob_draft_unresolved_call(0x80041b74u, 0u);
  update_clip_normals();
  sub_8005F488((uint16)((sint16)r_u16(0x80077498u)));
  sub_8005F468((sint16)r_u16(0x800774A4u), (sint16)r_u16(0x800774A6u));
  v9 = (sint64)(sint16)r_u16(r_u32(0x80077590u) + 16u);

  scene_clip.near_z = (uint32)(((uint64)(v9) * (uint64)((uint32)((sint32)scene_clip.base_near_z))) >> 14);
  if (((sint32)scene_clip.near_z <= 0))
    scene_clip.near_z = 1;
  v10 = (sint64)(sint16)r_u16(r_u32(0x80077590u) + 16u) * (sint64)scene_clip.base_far_z;
  scene_clip.projection_z = ((uint32)(((uint16)((sint16)r_u16(0x80077498u)) >> 1)) + (uint32)(10));
  scene_clip.far_z = (uint32)(v10 >> 14);
  gpu_packets.cursor = frame_page ? gpu_packets.page_one : gpu_packets.page_zero;
  gpu_packets.limit = gpu_packets.cursor + gpu_packets.page_bytes - 196u;
  ob_draft_unresolved_call(0x8005c954u, 2u, drawing_frame->order_table_dma, 8);
  gpu_packets.tail = drawing_frame->order_table_dma + 24u;
  sub_80042928((sint32)r_u32(0x800775D0u), (0u - (uint32)(2146907440)));
  scene_prepare_view();
  v12 = ((sint32)((uint32)(2375) * (uint32)((sint16)r_u16((uint32)((sint32)r_u32(0x80077590u))))) >> 13);
  v13 = r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x8007741Cu)) + (uint32)(12))));
  w_u32(0x8007738Cu, ((uint32)(((uint32)(r_u32((v13 + (2) * 4u))) - (uint32)(r_u32(v13)))) + (uint32)((sint16)r_u16(0x800774A4u))));
  v14 = ((uint32)(((uint32)(r_u32((v13 + (4) * 4u))) - (uint32)(r_u32(v13)))) + (uint32)((sint16)r_u16(0x800774A4u)));
  v15 = ((uint32)(r_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x8007741Cu)) + (uint32)(12))))) + (uint32)(12))))) - (uint32)(r_u32((uint32)(((uint32)(r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x8007741Cu)) + (uint32)(12))))) + (uint32)(4))))));
  v16 = r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x8007741Cu)) + (uint32)(12))));
  w_u32(0x80077398u, v14);
  v17 = r_u32((uint32)((sint32)((uint32)(v16) + (uint32)(20))));
  v18 = r_u32((uint32)((sint32)((uint32)(v16) + (uint32)(4))));
  w_u32(0x80077390u, (sint32)((uint32)(v15) + (uint32)((sint16)r_u16(0x800774A6u))));
  w_u32(0x8007739Cu, (sint32)((uint32)((sint32)((uint32)(v17) - (uint32)(v18))) + (uint32)((sint16)r_u16(0x800774A6u))));
  v19 = (sint32)((uint32)(11585) * (uint32)((sint16)((sint32)((uint32)(2) * (uint32)(v12)))));
  if (((((sint32)((uint32)(2) * (uint32)(v12)) ^ 0x2D41) & 0x8000) != 0))
    v20 = (sint32)((uint32)(v19) - (uint32)(0x2000));
  else
    v20 = (sint32)((uint32)(v19) + (uint32)(0x2000));
  scene_clip.horizontal_margin = (v20 >> 14);
  v21 = ((sint32)((uint32)(2375) * (uint32)((sint16)r_u16((uint32)((sint32)((uint32)((sint32)r_u32(0x80077590u)) + (uint32)(8)))))) >> 13);
  v22 = (sint32)((uint32)(11585) * (uint32)((sint16)((sint32)((uint32)(2) * (uint32)(v21)))));
  if (((((sint32)((uint32)(2) * (uint32)(v21)) ^ 0x2D41) & 0x8000) != 0))
    v23 = (sint32)((uint32)(v22) - (uint32)(0x2000));
  else
    v23 = (sint32)((uint32)(v22) + (uint32)(0x2000));
  scene_clip.vertical_margin = (v23 >> 14);
  v24 = ((sint32)((uint32)(2375) * (uint32)((sint16)r_u16((uint32)((sint32)((uint32)((sint32)r_u32(0x80077590u)) + (uint32)(16)))))) >> 13);
  v25 = (sint32)((uint32)(11585) * (uint32)((sint16)((sint32)((uint32)(2) * (uint32)(v24)))));
  if (((((sint32)((uint32)(2) * (uint32)(v24)) ^ 0x2D41) & 0x8000) != 0))
    v26 = (sint32)((uint32)(v25) - (uint32)(0x2000));
  else
    v26 = (sint32)((uint32)(v25) + (uint32)(0x2000));
  scene_clip.depth_margin = (v26 >> 14);
  v27 = ((sint32)((uint32)(5875) * (uint32)((sint16)r_u16((uint32)((sint32)r_u32(0x80077590u))))) >> 14);
  v28 = (sint32)((uint32)(11585) * (uint32)((sint16)((sint32)((uint32)(2) * (uint32)(v27)))));
  if (((((sint32)((uint32)(2) * (uint32)(v27)) ^ 0x2D41) & 0x8000) != 0))
    v29 = (sint32)((uint32)(v28) - (uint32)(0x2000));
  else
    v29 = (sint32)((uint32)(v28) + (uint32)(0x2000));
  w_u32(0x800774BCu, (v29 >> 14));
  v30 = ((sint32)((uint32)(5875) * (uint32)((sint16)r_u16((uint32)((sint32)((uint32)((sint32)r_u32(0x80077590u)) + (uint32)(8)))))) >> 14);
  v31 = (sint32)((uint32)(11585) * (uint32)((sint16)((sint32)((uint32)(2) * (uint32)(v30)))));
  if (((((sint32)((uint32)(2) * (uint32)(v30)) ^ 0x2D41) & 0x8000) != 0))
    v32 = (sint32)((uint32)(v31) - (uint32)(0x2000));
  else
    v32 = (sint32)((uint32)(v31) + (uint32)(0x2000));
  w_u32(0x800774C4u, (v32 >> 14));
  v33 = ((sint32)((uint32)(5875) * (uint32)((sint16)r_u16((uint32)((sint32)((uint32)((sint32)r_u32(0x80077590u)) + (uint32)(16)))))) >> 14);
  v34 = (sint32)((uint32)(11585) * (uint32)((sint16)((sint32)((uint32)(2) * (uint32)(v33)))));
  if (((((sint32)((uint32)(2) * (uint32)(v33)) ^ 0x2D41) & 0x8000) != 0))
    v35 = (sint32)((uint32)(v34) - (uint32)(0x2000));
  else
    v35 = (sint32)((uint32)(v34) + (uint32)(0x2000));
  w_u32(0x800774C8u, (v35 >> 14));
  return (0u - (uint32)(1));
}
