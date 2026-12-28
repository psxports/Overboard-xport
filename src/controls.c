#include <string.h>

#include "controls.h"
#include "game_clock.h"
#include "heap_blocks.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "psx.h"
#include "native_runtime.h"
#include "actors.h"
#include "scene_events.h"
#include "actor_slots.h"
#include "game_camera.h"
#include "session.h"
#include "profiler.h"
#include "archive_files.h"
#include "player_controls.h"
#include "actor_lifecycle.h"

enum
{
    PAD_SLOTS = 8,
    PAD_BUTTONS = 16,
    PAD_FLAGS = PAD_SLOTS * PAD_BUTTONS
};

enum
{
    PAD_HELD = 1,
    PAD_EDGE = 0x20
};

static uint8 packets[2][34];
static uint8 live_buttons[PAD_FLAGS];
static uint8 sampled_buttons[PAD_FLAGS];
static uint32 controller_users;

static void update_buttons(uint8 *flags, const uint8 *buttons)
{
    uint32 bits = buttons[0] | (uint32)buttons[1] << 8;
    for (uint32 i = 0; i < PAD_BUTTONS; ++i)
    {
        if (bits & 1u << i)
            flags[i] &= 0xFE;
        else
        {
            if (!(flags[i] & PAD_HELD))
                flags[i] |= PAD_EDGE;
            flags[i] |= 3;
        }
    }
}

static void update_port(const uint8 *packet, uint8 *flags)
{
    if (packet[0] != 0)
        return;
    uint32 type = packet[1] >> 4;
    if (type == 4)
        update_buttons(flags, packet + 2);
    else if (type == 8)
    {
        for (uint32 slot = 0; slot < 4; ++slot)
        {
            const uint8 *device = packet + 2 + slot * 8;
            if (device[0] != 0xFF)
                update_buttons(flags + slot * PAD_BUTTONS, device + 2);
        }
    }
}

static GAME_TIMER pad_timer;

static void pad_poll(void)
{
    FUNCTION_MARKER(0x80053E2C, "SLES_008.65");
    update_port(packets[0], live_buttons);
    update_port(packets[1], live_buttons + 4 * PAD_BUTTONS);
    pad_timer.pending = 0;
}

uint32 controller_slot_ready(uint32 index)
{
    FUNCTION_MARKER(0x800540F8, "SLES_008.65");
    if (index >= PAD_SLOTS)
        return 0;
    const uint8 *packet = packets[index / 4];
    if (packet[0] != 0)
        return 0;
    uint32 slot = index % 4;
    if (packet[1] >> 4 != 8)
        return slot == 0;
    return packet[2 + slot * 8] != 0xFF;
}

uint32 controller_multitap(uint32 port)
{
    FUNCTION_MARKER(0x800541A8, "SLES_008.65");
    uint8 *packet = packets[port != 0];
    if (packet[1] >> 4 != 8)
        return 0;
    if (packet[0])
        packet[1] &= 15;
    return 1;
}

void controllers_start(void)
{
    FUNCTION_MARKER(0x80054264, "SLES_008.65");
    if (++controller_users != 1u)
        return;
    memset(live_buttons, 0, sizeof(live_buttons));
    native_pump();
    memset(sampled_buttons, 0, sizeof(sampled_buttons));
    native_pump();
    timers_start();
    timer_register(&pad_timer, pad_poll, 60);
    memset(packets, 0, sizeof(packets));
    InitPADNative(packets[0], sizeof(packets[0]), packets[1], sizeof(packets[1]));
    native_pump();
    StartPAD();
    native_pump();
    VSync(0);
    native_pump();
    pad_timer.pending = 0;
}

uint32 snapshot_controller_flags(void)
{
    FUNCTION_MARKER(0x80054320, "SLES_008.65");
    memcpy(sampled_buttons, live_buttons, sizeof(sampled_buttons));
    for (uint32 i = 0; i < PAD_FLAGS; ++i)
    {
        live_buttons[i] &= 0xE1;
    }
    return 0;
}

uint32 consume_button_edge(uint32 index)
{
    FUNCTION_MARKER(0x80054440, "SLES_008.65");
    index &= 255;
    if (index >= PAD_FLAGS || !(sampled_buttons[index] & PAD_EDGE))
        return 0;
    live_buttons[index] &= 0xDF;
    sampled_buttons[index] &= 0xDF;
    return 0xFFFFFFFF;
}

uint32 clear_button_edges(void)
{
    FUNCTION_MARKER(0x800544EC, "SLES_008.65");
    for (uint32 i = 0; i < PAD_FLAGS; ++i)
    {
        live_buttons[i] &= 0xDF;
        sampled_buttons[i] &= 0xDF;
    }
    return 0;
}

uint32 controller_button_held(uint32 index)
{
    FUNCTION_MARKER(0x80054538, "SLES_008.65");
    index &= 255;
    if (index >= PAD_FLAGS)
        return 0;
    return 0u - (sampled_buttons[index] & PAD_HELD);
}

uint32 controllers_stop(void)
{
    FUNCTION_MARKER(0x80054560, "SLES_008.65");
    if (--controller_users)
        return controller_users;
    timer_remove(&pad_timer);
    timers_stop();
    return xport_bios_stop_pad();
}

static uint32 queue_player_input(uint32 object, uint32 input_word, uint32 time)
{
    FUNCTION_MARKER(0x800B0768, "GAME.BIN");
    uint32 state = scene_entry(object)->parts.state;
    if (state == 3)
        return 3;
    if (state == 20 || state == 22)
        return 22;
    SCENE_EVENT *request = allocate_event_record(object);
    request->handler = apply_player_controls;
    request->due = time;
    request->context = input_word;
    request->priority = 1;
    return enqueue_event(request);
}

#define DEFAULT_CONTROLS \
    { \
        {3, 4, 6, 7, 5, 14, 13, 12, 15, 10, 11, 8, 9, 14} \
}

CONTROL_MAPPING control_mappings[CONTROL_PLAYERS] = {DEFAULT_CONTROLS, DEFAULT_CONTROLS, DEFAULT_CONTROLS, DEFAULT_CONTROLS, DEFAULT_CONTROLS};
const CONTROL_MAPPING *active_controls = &control_mappings[0];

const CONTROL_MAPPING default_controls = DEFAULT_CONTROLS;

PLAYER_INPUT player_inputs[CONTROL_PLAYERS];
static uint32 packet_acknowledgements;

static uint32 read_player_controls(uint32 player_index)
{
    FUNCTION_MARKER(0x800A636C, "GAME.BIN");
    uint32 device_offset = (uint32)player_inputs[player_index].controller << 4;
    active_controls = &control_mappings[player_index];
    uint32 button;
    uint32 result = controller_button_held(active_controls->button[0] + device_offset & 255);
    native_pump();
    uint32 input_word = result != 0 ? 0x800 : 0;
    static const uint32 actions[13] = {1, 2, 3, 4, 5, 6, 9, 10, 11, 12, 7, 8, 13};
    static const uint32 masks[13] = {4, 8, 1, 2, 0x10, 0x20, 0x40, 0x100, 0x80, 0x200, 0x400, 0x1000, 0x2000};
    uint32 index;
    for (index = 0; index < 13; ++index)
    {
        button = active_controls->button[actions[index]] + device_offset & 255;
        if (index == 8 || index == 9)
            result = consume_button_edge(button);
        else
        {
            result = controller_button_held(button);
            native_pump();
        }
        if (result != 0)
            input_word |= masks[index];
    }
    return input_word;
}

static void send_player_controls(uint32 index, uint32 input)
{
    FUNCTION_MARKER(0x80019EA0, "SLES_008.65");
    queue_player_input(player_inputs[index].object, input, simulation_ms);
    native_pump();
}

static uint32 read_player_packet(uint32 index)
{
    FUNCTION_MARKER(0x8001A05C, "SLES_008.65");
    PLAYER_INPUT *player = &player_inputs[index];
    return player->packet_count ? 0 : (0x8000 | player->packet);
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
    FUNCTION_MARKER(0x8001A0F0, "SLES_008.65");
    if (player->packet_count == 0)
    {
        player->packet = (uint8)value;
        ++player->packet_count;
    }
    restore_player_controls();
}

static void write_player_packet(uint32 index, uint32 value)
{
    FUNCTION_MARKER(0x8001A0CC, "SLES_008.65");
    PLAYER_INPUT *player = &player_inputs[index];
    if ((value >> 8 ^ 0x80) == player->packet_count)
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
    if (pressed & 4 && player->selection > 0)
        --player->selection;
    if (pressed & 8 && player->selection < 2)
        ++player->selection;
    if (input & 0x30)
    {
        if (player->selection == 1)
            player->flags |= 8;
        else if (player->selection == 2)
            player->flags |= 4;
        player->selection = -1;
    }
    player->previous_input = input;
}

static void apply_player_input(uint32 index, uint32 input)
{
    PLAYER_INPUT *player = &player_inputs[index];
    uint32 selecting = player->selection != -1;
    player->write(index, selecting ? 0 : input);
    native_pump();
    if (selecting)
    {
        update_player_selection(player, input);
        native_pump();
    }
    dispatch_due_events(simulation_ms);
    trigger_tick(simulation_ms);
    native_pump();
    actor_scan_tick(simulation_ms, 0);
    native_pump();
    cycle_camera_preset();
    native_pump();
}

static uint32 poll_player_input(uint32 index)
{
    PLAYER_INPUT *player = &player_inputs[index];
    uint32 input = player->read(index);
    native_pump();
    player->input = input;
    apply_player_input(index, input);
    return input;
}

static uint32 play_replay_inputs(uint32 deadline)
{
    static uint32 replay_offset;
    RESOURCE_SLOT *replay = acquire_resource_by_id(6219);
    if (!replay->block)
        native_missing(0x8001994C, 0, replay->tag);
    uint32 bytes = memory_payload_size(replay);
    const uint32 *stream = (const uint32 *)replay->block->data;
    if (!stream)
        native_missing(0x8001994C, bytes, 0);
    uint32 result = 0;
    while (deadline >= simulation_ms)
    {
        if (replay_offset >= bytes / 4)
            native_missing(0x8001994C, replay_offset + 1, bytes / 4);
        simulation_ms = stream[replay_offset];
        native_pump();
        ++replay_offset;
        if (simulation_ms != 0xFFFFFFFF)
        {
            uint32 input = read_player_controls(0);
            native_pump();
            if (!input && !consume_button_edge(0))
            {
                if (replay_offset >= bytes / 4)
                    native_missing(0x8001994C, replay_offset + 1, bytes / 4);
                input = stream[replay_offset];
                native_pump();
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
    memory_release_reference(replay);
    return result;
}

uint32 tick_player_inputs(void)
{
    FUNCTION_MARKER(0x8001994C, "SLES_008.65");
    uint32 deadline = game_clock_read();
    if (replay_playing == 1)
        return play_replay_inputs(deadline);
    simulation_ms = 25u * ((sint32)simulation_ms / 25);
    if (simulation_ms < deadline)
    {
        do
        {
            simulation_ms += 25;
            if (deadline < simulation_ms)
                simulation_ms = deadline;
            for (uint32 i = 0; i < game_session.player_count; ++i)
            {
                if (player_roster.objects[i])
                    poll_player_input(i);
            }
        } while (simulation_ms < deadline);
    }
    return 0;
}
