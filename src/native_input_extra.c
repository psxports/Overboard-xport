#include "controls.h"
#include "game_clock.h"
#include "draft_signatures.h"
#include "native_runtime.h"
#include "psx.h"
#include <string.h>

enum { PAD_SLOTS = 8, PAD_BUTTONS = 16, PAD_FLAGS = PAD_SLOTS * PAD_BUTTONS };
enum { PAD_HELD = 1, PAD_EDGE = 0x20 };

static uint8 packets[2][34];
static uint8 live_buttons[PAD_FLAGS];
static uint8 sampled_buttons[PAD_FLAGS];
static uint32 controller_users;

static void update_buttons(uint8 *flags, const uint8 *buttons)
{
    uint32 bits = buttons[0] | ((uint32)buttons[1] << 8);
    for (uint32 i = 0; i < PAD_BUTTONS; ++i)
    {
        if (bits & (1u << i))
            flags[i] &= 0xFEu;
        else
        {
            if (!(flags[i] & PAD_HELD))
                flags[i] |= PAD_EDGE;
            flags[i] |= 3u;
        }
    }
}

static void update_port(const uint8 *packet, uint8 *flags)
{
    if (packet[0] != 0u)
        return;
    uint32 type = packet[1] >> 4;
    if (type == 4u)
        update_buttons(flags, packet + 2);
    else if (type == 8u)
    {
        for (uint32 slot = 0; slot < 4; ++slot)
        {
            const uint8 *device = packet + 2 + slot * 8;
            if (device[0] != 0xFFu)
                update_buttons(flags + slot * PAD_BUTTONS, device + 2);
        }
    }
}

static GAME_TIMER pad_timer;

static void pad_poll(void)
{
    FUNCTION_MARKER(0x80053E2Cu, "SLES_008.65");
    update_port(packets[0], live_buttons);
    update_port(packets[1], live_buttons + 4 * PAD_BUTTONS);
    pad_timer.pending = 0;
}

uint32 ob_controller_slot_ready(uint32 index)
{
    FUNCTION_MARKER(0x800540F8u, "SLES_008.65");
    if (index >= PAD_SLOTS)
        return 0u;
    const uint8 *packet = packets[index / 4u];
    if (packet[0] != 0u)
        return 0u;
    uint32 slot = index % 4u;
    if ((packet[1] >> 4) != 8u)
        return slot == 0u;
    return packet[2 + slot * 8] != 0xFFu;
}

uint32 controller_multitap(uint32 port)
{
    FUNCTION_MARKER(0x800541A8u, "SLES_008.65");
    uint8 *packet = packets[port != 0u];
    if ((packet[1] >> 4) != 8u)
        return 0u;
    if (packet[0])
        packet[1] &= 15u;
    return 1u;
}

void controllers_start(void)
{
    FUNCTION_MARKER(0x80054264u, "SLES_008.65");
    if (++controller_users != 1u)
        return;
    memset(live_buttons, 0, sizeof(live_buttons));
    ob_native_pump();
    memset(sampled_buttons, 0, sizeof(sampled_buttons));
    ob_native_pump();
    timers_start();
    timer_register(&pad_timer, pad_poll, 60u);
    memset(packets, 0, sizeof(packets));
    InitPADNative(packets[0], sizeof(packets[0]), packets[1], sizeof(packets[1]));
    ob_native_pump();
    StartPAD();
    ob_native_pump();
    VSync(0);
    ob_native_pump();
    pad_timer.pending = 0;
}

uint32 ob_snapshot_controller_flags(void)
{
    FUNCTION_MARKER(0x80054320u, "SLES_008.65");
    memcpy(sampled_buttons, live_buttons, sizeof(sampled_buttons));
    for (uint32 i = 0; i < PAD_FLAGS; ++i)
    {
        live_buttons[i] &= 0xE1u;
    }
    return 0u;
}

uint32 ob_consume_button_edge(uint32 index)
{
    FUNCTION_MARKER(0x80054440u, "SLES_008.65");
    index &= 255u;
    if (index >= PAD_FLAGS || !(sampled_buttons[index] & PAD_EDGE))
        return 0u;
    live_buttons[index] &= 0xDFu;
    sampled_buttons[index] &= 0xDFu;
    return 0xFFFFFFFFu;
}

uint32 ob_clear_button_edges(void)
{
    FUNCTION_MARKER(0x800544ECu, "SLES_008.65");
    for (uint32 i = 0; i < PAD_FLAGS; ++i)
    {
        live_buttons[i] &= 0xDFu;
        sampled_buttons[i] &= 0xDFu;
    }
    return 0u;
}

uint32 controller_button_held(uint32 index)
{
    FUNCTION_MARKER(0x80054538u, "SLES_008.65");
    index &= 255u;
    if (index >= PAD_FLAGS)
        return 0u;
    return 0u - (sampled_buttons[index] & PAD_HELD);
}

uint32 controllers_stop(void)
{
    FUNCTION_MARKER(0x80054560u, "SLES_008.65");
    if (--controller_users)
        return controller_users;
    timer_remove(&pad_timer);
    timers_stop();
    return xport_bios_stop_pad();
}
