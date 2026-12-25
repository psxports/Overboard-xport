#include "actor_slots.h"
#include "game_clock.h"
#include "game_camera.h"
#include "session.h"
#include "profiler.h"
#include "controls.h"
#include "psx.h"
#include "game_signatures.h"
#include "draft_signatures.h"
#include "native_runtime.h"

#define DEFAULT_CONTROLS { { 3, 4, 6, 7, 5, 14, 13, 12, 15, 10, 11, 8, 9, 14 } }

CONTROL_MAPPING control_mappings[CONTROL_PLAYERS] = {
    DEFAULT_CONTROLS, DEFAULT_CONTROLS, DEFAULT_CONTROLS, DEFAULT_CONTROLS, DEFAULT_CONTROLS
};
const CONTROL_MAPPING *active_controls = &control_mappings[0];

const CONTROL_MAPPING default_controls = DEFAULT_CONTROLS;

PLAYER_INPUT player_inputs[CONTROL_PLAYERS];
static uint32 packet_acknowledgements;

static uint32 read_player_controls(uint32 player_index)
{
    FUNCTION_MARKER(0x800A636Cu, "GAME.BIN");
    uint32 device_offset = (uint32)(sint32)player_inputs[player_index].controller << 4;
    active_controls = &control_mappings[player_index];
    uint32 button = (active_controls->button[0] + device_offset) & 255u;
    uint32 result = controller_button_held(button);
    ob_native_pump();
    uint32 input_word = result != 0u ? 0x800u : 0u;
    static const uint32 actions[13] = { 1, 2, 3, 4, 5, 6, 9, 10, 11, 12, 7, 8, 13 };
    static const uint32 masks[13] = { 4u, 8u, 1u, 2u, 0x10u, 0x20u, 0x40u, 0x100u, 0x80u, 0x200u, 0x400u, 0x1000u, 0x2000u };
    uint32 index;
    for (index = 0u; index < 13u; ++index)
    {
        button = (active_controls->button[actions[index]] + device_offset) & 255u;
        if (index == 8u || index == 9u)
            result = ob_consume_button_edge(button);
        else
        {
            result = controller_button_held(button);
            ob_native_pump();
        }
        if (result != 0u) input_word |= masks[index];
    }
    return input_word;
}

static void send_player_controls(uint32 index, uint32 input)
{
    FUNCTION_MARKER(0x80019EA0u, "SLES_008.65");
    ob_game_800B0768(player_inputs[index].object, input, simulation_ms);
    ob_native_pump();
}

static uint32 read_player_packet(uint32 index)
{
    FUNCTION_MARKER(0x8001A05Cu, "SLES_008.65");
    PLAYER_INPUT *player = &player_inputs[index];
    return player->packet_count ? 0u : (0x8000u | player->packet);
}

static void restore_player_controls(void)
{
    for (uint32 i = 0; i < game_session.player_count; ++i)
    {
        player_inputs[i].read = read_player_controls;
        player_inputs[i].write = send_player_controls;
    }
}

static void append_player_packet(PLAYER_INPUT *player, uint32 value)
{
    FUNCTION_MARKER(0x8001A0F0u, "SLES_008.65");
    if (player->packet_count == 0)
    {
        player->packet = (uint8)value;
        ++player->packet_count;
    }
    restore_player_controls();
}

static void write_player_packet(uint32 index, uint32 value)
{
    FUNCTION_MARKER(0x8001A0CCu, "SLES_008.65");
    PLAYER_INPUT *player = &player_inputs[index];
    if (((value >> 8) ^ 0x80u) == player->packet_count)
    {
        append_player_packet(player, value);
        return;
    }
    if (value == 0 && player->packet_count == 1)
    {
        ++packet_acknowledgements;
        ++player->packet_count;
    }
    restore_player_controls();
}

void init_player_inputs(void)
{
    packet_acknowledgements = 0;
    for (uint32 i = 0; i < game_session.player_count; ++i)
    {
        PLAYER_INPUT *player = &player_inputs[i];
        player->flags = 0;
        player->write = write_player_packet;
        player->read = read_player_packet;
        player->packet_count = 0;
        player->selection = -1;
        player->object = 0;
        player->controller = (sint8)game_session.controller[i];
    }
}

static void update_player_selection(PLAYER_INPUT *player, uint32 input)
{
    FUNCTION_MARKER(0x8001AE60, "SLES_008.65");
    uint32 pressed = input & ~player->previous_input;
    if ((pressed & 4u) && player->selection > 0)
        --player->selection;
    if ((pressed & 8u) && player->selection < 2)
        ++player->selection;
    if (input & 0x30u)
    {
        if (player->selection == 1)
            player->flags |= 8u;
        else if (player->selection == 2)
            player->flags |= 4u;
        player->selection = -1;
    }
    player->previous_input = input;
}

static void apply_player_input(uint32 index, uint32 input)
{
    PLAYER_INPUT *player = &player_inputs[index];
    uint32 selecting = player->selection != -1;
    player->write(index, selecting ? 0 : input);
    ob_native_pump();
    if (selecting)
    {
        update_player_selection(player, input);
        ob_native_pump();
    }
    dispatch_due_events(simulation_ms);
    trigger_tick(simulation_ms);
    ob_native_pump();
    actor_scan_tick(simulation_ms, 0);
    ob_native_pump();
    cycle_camera_preset();
    ob_native_pump();
}

static uint32 poll_player_input(uint32 index)
{
    PLAYER_INPUT *player = &player_inputs[index];
    uint32 input = player->read(index);
    ob_native_pump();
    player->input = input;
    apply_player_input(index, input);
    return input;
}

static uint32 play_replay_inputs(uint32 deadline)
{
    static uint32 replay_offset;
    uint32 replay = r_u32(0x80076DB0u);
    if (replay & 3u)
        replay = sub_800257CC(0x80076DB0u);
    else if (replay)
        w_u16(replay - 6u, r_u16(replay - 6u) + 1u);
    if (!replay || (replay & 3u))
        ob_native_missing(0x8001994Cu, 0, replay);
    uint32 bytes = ob_memory_payload_size(0x80076DB0u);
    const uint32 *stream = xport_guest_cptr(replay, bytes);
    if (!stream)
        ob_native_missing(0x8001994Cu, bytes, 0);
    uint32 result = 0;
    while (deadline >= simulation_ms)
    {
        if (replay_offset >= bytes / 4u)
            ob_native_missing(0x8001994Cu, replay_offset + 1u, bytes / 4u);
        simulation_ms = stream[replay_offset];
        ob_native_pump();
        ++replay_offset;
        if (simulation_ms != 0xFFFFFFFFu)
        {
            uint32 input = read_player_controls(0);
            ob_native_pump();
            if (!input && !ob_consume_button_edge(0))
            {
                if (replay_offset >= bytes / 4u)
                    ob_native_missing(0x8001994Cu, replay_offset + 1u, bytes / 4u);
                input = stream[replay_offset];
                ob_native_pump();
                ++replay_offset;
                apply_player_input(0, input);
                continue;
            }
        }
        replay_offset = 0;
        replay_playing = 0;
        simulation_ms = deadline;
        result = 7;
        break;
    }
    sub_800257A0(0x80076DB0u);
    return result;
}

uint32 tick_player_inputs(void)
{
    FUNCTION_MARKER(0x8001994Cu, "SLES_008.65");
    uint32 deadline = game_clock_read();
    if (replay_playing == 1u)
        return play_replay_inputs(deadline);
    if (replay_recording)
    {
        while (deadline - 25u >= simulation_ms)
        {
            simulation_ms += 25u;
            for (uint32 i = 0; i < game_session.player_count; ++i)
            {
                uint32 input = poll_player_input(i);
                monitor_transfer(0, &simulation_ms, sizeof(simulation_ms));
                ob_native_pump();
                monitor_transfer(0, &input, sizeof(input));
                ob_native_pump();
            }
        }
        return 0;
    }
    simulation_ms = 25u * (uint32)((sint32)simulation_ms / 25);
    if (simulation_ms < deadline)
    {
        do
        {
            simulation_ms += 25u;
            if (deadline < simulation_ms)
                simulation_ms = deadline;
            for (uint32 i = 0; i < game_session.player_count; ++i)
            {
                if (r_u32(0x8006C138u + 4u * i))
                    poll_player_input(i);
            }
        } while (simulation_ms < deadline);
    }
    return 0;
}
