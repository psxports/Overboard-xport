#include "actor_slots.h"
#include "native_runtime.h"
#include "psx.h"
#include <string.h>
#include "session.h"

GAME_OPTIONS game_options = {
    .difficulty = 1,
    .effects_volume = 208,
    .music_volume = 208,
    .audio_mode = 1
};

LEVEL_HUD level_hud;
uint32 pending_actor_slot;
uint32 treasure_tally_frame;

LEVEL_EFFECTS level_effects = {1, 1, 1, 50, 0};

GAME_SESSION game_session = {
    .player_count = 1,
    .selected_count = 2,
    .controller = {0, 1, 2, 3, 4}
};

ARENA_OPTIONS arena_options = {
    .wins = 3,
    .timer = 5,
    .ammo = {50, 50, 50, 50, 50},
    .weapon_level = {1, 1, 1, 1, 1, 1, 1, 1}
};

uint32 arena_weapon;

CHECKPOINT checkpoint;
uint32 hud_blink_phase;

enum { LEVEL_COUNT = 30 };

typedef struct
{
    uint8 weapon_level[13];
    uint16 ammo[5];
} LEVEL_LOADOUT;

static const LEVEL_LOADOUT level_loadouts[LEVEL_COUNT] = {
    {{1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {200, 0, 0, 0, 0}},
    {{2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {200, 0, 0, 0, 0}},
    {{3, 2, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0}, {200, 20, 10, 50, 0}},
    {{3, 3, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0}, {200, 20, 10, 50, 0}},
    {{1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {300, 20, 10, 50, 0}},
    {{2, 2, 1, 1, 1, 1, 0, 1, 0, 0, 0, 0, 0}, {300, 40, 10, 100, 0}},
    {{2, 2, 1, 1, 2, 2, 0, 1, 0, 0, 0, 0, 0}, {300, 40, 20, 100, 0}},
    {{3, 3, 2, 2, 2, 3, 0, 2, 0, 0, 0, 0, 0}, {300, 40, 20, 100, 0}},
    {{1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {300, 60, 20, 150, 0}},
    {{2, 2, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {350, 60, 30, 150, 50}},
    {{2, 2, 2, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0}, {350, 80, 30, 200, 50}},
    {{3, 3, 3, 3, 3, 3, 2, 3, 0, 0, 0, 0, 0}, {350, 80, 30, 200, 50}},
    {{1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {350, 80, 40, 200, 100}},
    {{2, 2, 1, 1, 1, 2, 1, 1, 0, 0, 0, 0, 0}, {350, 100, 40, 250, 100}},
    {{3, 3, 2, 2, 2, 3, 2, 2, 0, 0, 0, 0, 0}, {400, 100, 50, 250, 150}},
    {{4, 4, 3, 3, 4, 4, 3, 3, 0, 0, 0, 0, 0}, {400, 100, 50, 250, 150}},
    {{1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {400, 120, 50, 300, 150}},
    {{3, 2, 2, 1, 2, 2, 2, 2, 0, 0, 0, 0, 0}, {400, 120, 60, 300, 200}},
    {{4, 4, 3, 3, 4, 4, 3, 4, 0, 0, 0, 0, 0}, {400, 120, 60, 350, 200}},
    {{5, 5, 5, 5, 5, 5, 5, 5, 0, 0, 0, 0, 0}, {400, 120, 60, 350, 200}},
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}},
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}},
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}},
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}},
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}},
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}},
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}},
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}},
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}},
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}}
};

uint32 checkpoint_start_level(void)
{
    FUNCTION_MARKER(0x8001D1B0u, "SLES_008.65");
    uint32 level = game_session.level;
    if (level >= LEVEL_COUNT) ob_native_missing(0x8001D1B0u, LEVEL_COUNT, level);
    const LEVEL_LOADOUT *loadout = &level_loadouts[level];
    checkpoint.selected_weapon = 2;
    for (uint32 i = 0; i < 13; ++i)
    {
        uint8 item = loadout->weapon_level[i];
        checkpoint.owned[i] = item != 0;
        checkpoint.weapon_level[i] = item ? item - 1 : 0;
    }
    memcpy(checkpoint.ammo, loadout->ammo, sizeof(checkpoint.ammo));
    for (uint32 i = 0; i < CONTROL_PLAYERS; ++i)
    {
        memcpy(checkpoint.button[i], control_mappings[i].button, sizeof(checkpoint.button[i]));
    }
    return 0;
}

static void checkpoint_capture_player(void)
{
    FUNCTION_MARKER(0x8001D404, "SLES_008.65");
    uint32 data = r_u32(r_u32(0x8006C138) + 108);
    for (uint32 index = 0; index < 13; ++index)
    {
        if (!r_s8(data + index + 106))
        {
            checkpoint.owned[index] = 0;
            checkpoint.weapon_level[index] = 0;
        }
        else
        {
            checkpoint.owned[index] = 1;
            checkpoint.weapon_level[index] = r_u8(data + index + 130);
        }
    }
    for (uint32 index = 0; index < 5; ++index)
    {
        checkpoint.ammo[index] = r_u16(data + 120 + index * 2);
    }
    uint32 selected = r_u8(data + 44);
    uint32 player = r_u32(0x8006C138);
    checkpoint.selected_weapon = selected;
    uint32 slot = (uint32)(sint32)r_s16(player + 326);
    uint32 result = actor_slot_at(slot)->health;
    checkpoint.health = result;
}

static void checkpoint_start_chapter(uint32 level)
{
    FUNCTION_MARKER(0x8001D4E4, "SLES_008.65");
    if (level >= LEVEL_COUNT) ob_native_missing(0x8001D4E4u, LEVEL_COUNT, level);
    const LEVEL_LOADOUT *loadout = &level_loadouts[level];
    uint32 player = r_u32(0x8006C138);
    uint32 data = r_u32(player + 108);
    for (uint32 i = 0; i < 13; ++i)
    {
        uint8 item = loadout->weapon_level[i];
        checkpoint.owned[i] = item != 0;
        checkpoint.weapon_level[i] = item ? item - 1 : 0;
    }
    memcpy(checkpoint.ammo, loadout->ammo, sizeof(checkpoint.ammo));
    checkpoint.selected_weapon = r_u8(data + 44);
    uint32 slot = (uint32)(sint32)r_s16(player + 326);
    checkpoint.health = actor_slot_at(slot)->health;
}

void checkpoint_advance(uint32 level)
{
    FUNCTION_MARKER(0x8001D3C0, "SLES_008.65");
    if (level & 3)
        checkpoint_capture_player();
    else
        checkpoint_start_chapter(level);
    ob_native_pump();
}

/* source SLES_008.65 0x8006C264 */
const uint8 level_codes[CAMPAIGN_LEVELS][LEVEL_CODE_LENGTH] = {
    {0, 0, 0, 0, 0, 0},
    {2, 3, 1, 0, 2, 0},
    {2, 0, 3, 2, 0, 1},
    {3, 2, 1, 0, 0, 2},
    {1, 1, 0, 2, 3, 0},
    {3, 0, 0, 1, 0, 2},
    {1, 0, 2, 2, 2, 3},
    {0, 1, 2, 3, 3, 1},
    {2, 3, 3, 1, 0, 3},
    {1, 3, 0, 1, 3, 1},
    {1, 1, 2, 3, 1, 2},
    {2, 0, 2, 1, 0, 1},
    {3, 3, 0, 2, 1, 1},
    {2, 0, 3, 1, 1, 0},
    {3, 2, 3, 3, 1, 2},
    {2, 1, 2, 1, 2, 0},
    {0, 2, 1, 3, 1, 2},
    {1, 2, 0, 3, 2, 1},
    {2, 1, 3, 0, 0, 3},
    {3, 2, 0, 1, 2, 3}
};

sint32 level_code_match(void)
{
    FUNCTION_MARKER(0x80024E04, "SLES_008.65");
    for (sint32 level = 0; level < CAMPAIGN_LEVELS; ++level)
    {
        sint32 match = 1;
        for (uint32 i = 0; i < LEVEL_CODE_LENGTH; ++i)
        {
            uint32 object = r_u32(0x8009CF20 + i * 4);
            uint8 symbol = r_u8(object + 121);
            if (symbol != level_codes[level][i]) match = 0;
        }
        if (match) return level;
    }
    return -1;
}
