#include "game_clock.h"
#include "game_signatures.h"
#include "scene_matrices.h"
#include <string.h>

static const sint16 level_directions[3][3] = {
    {4096, -16384, 16384},
    {-6144, -4096, -2048},
    {6144, -4096, -20480}
};

static const uint8 light_presets[2][3][9] = {
    {
        {200, 200, 200, 165, 110, 34, 66, 66, 66},
        {200, 200, 200, 150, 150, 150, 96, 96, 96},
        {116, 166, 241, 9, 21, 47, 38, 55, 80}
    },
    {
        {150, 150, 150, 140, 95, 25, 40, 40, 40},
        {150, 150, 150, 120, 120, 120, 66, 66, 66},
        {100, 133, 200, 9, 18, 40, 30, 45, 70}
    }
};

static struct
{
    uint32 targets[3][9];
    uint32 duration[8];
    uint32 delta[9], color[9];
    uint32 phase;
    uint16 remaining;
} lighting;

uint32 last_light_tick_ms;

void reset_level_lighting(void)
{
    memset(&lighting, 0, sizeof(lighting));
}

uint32 select_level_lighting(void)
{
    FUNCTION_MARKER(0x800C1104u, "GAME.BIN");
    uint32 type = r_u8(r_u32(0x80077190u) + 41u);
    if (type >= 5)
        return type * 4;
    for (uint32 target = 0; target < 3; ++target)
    {
        for (uint32 channel = 0; channel < 9; ++channel)
        {
            lighting.targets[target][channel] = (uint32)light_presets[type == 2][target][channel] << 16;
        }
    }
    return lighting.targets[2][8];
}

uint32 start_light_cycle(void)
{
    FUNCTION_MARKER(0x800C15E4u, "GAME.BIN");
    static const uint8 shifts[8] = {5, 4, 5, 7, 5, 4, 5, 7};
    uint32 descriptor = r_u32(0x80077190u);
    uint32 period = r_u8(descriptor + 44);
    for (uint32 i = 0; i < 8; ++i)
    {
        lighting.duration[i] = period << shifts[i];
    }
    uint32 category = r_u8(descriptor + 43);
    uint32 phase = 7;
    if (category >= 6 && category <= 18)
        phase = category == 6 ? 1 : category < 18 ? 3 : 5;
    uint32 target = phase == 3 ? 1 : phase == 7 ? 2 : 0;
    memcpy(lighting.color, lighting.targets[target], sizeof(lighting.color));
    lighting.remaining = (uint16)lighting.duration[phase];
    memset(lighting.delta, 0, sizeof(lighting.delta));
    lighting.phase = phase;
    return lighting.duration[phase];
}

uint32 set_light_phase(uint32 phase)
{
    FUNCTION_MARKER(0x800C17F0u, "GAME.BIN");
    if (!r_u8(r_u32(0x80077190u) + 44))
        return 0;
    XASSERT(phase < 8);
    if (phase >= 8)
        return 0;
    lighting.remaining = (uint16)lighting.duration[phase];
    if (phase & 1)
    {
        memset(lighting.delta, 0, sizeof(lighting.delta));
        return 0;
    }
    static const uint8 from[4] = {2, 0, 1, 0};
    static const uint8 to[4] = {0, 1, 0, 2};
    sint32 divisor = (sint16)lighting.remaining;
    for (uint32 i = 0; i < 9; ++i)
    {
        uint32 difference = lighting.targets[to[phase / 2]][i] - lighting.targets[from[phase / 2]][i];
        if (!divisor)
            xport_mips_break(7u);
        if (divisor == -1 && difference == 0x80000000u)
            xport_mips_break(6u);
        lighting.delta[i] = (uint32)((sint32)difference / divisor);
    }
    return 0;
}

uint32 update_level_lighting(void)
{
    FUNCTION_MARKER(0x800C136Cu, "GAME.BIN");
    scene_reset_lights(0, 0, 0);
    while ((sint32)(event_time_ms - last_light_tick_ms) >= 501)
    {
        last_light_tick_ms += 500;
        --lighting.remaining;
        if ((sint16)lighting.remaining <= 0)
        {
            lighting.phase = (lighting.phase + 1) & 7;
            set_light_phase(lighting.phase);
        }
        for (uint32 i = 0; i < 9; ++i)
        {
            lighting.color[i] += lighting.delta[i];
        }
    }
    uint32 result = 0;
    for (uint32 i = 0; i < 3; ++i)
    {
        const uint32 *rgb = &lighting.color[i * 3];
        result = scene_add_light(level_directions[i], 255, 4,
            (uint8)(rgb[0] >> 16), (uint8)(rgb[1] >> 16), (uint8)(rgb[2] >> 16));
    }
    return result;
}
