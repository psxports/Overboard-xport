#include <string.h>

#include "session.h"
#include "actors.h"
#include "menu.h"
#include "actor_slots.h"
#include "native_runtime.h"
#include "psx.h"
#include "actor_lifecycle.h"

GAME_OPTIONS game_options = {.difficulty = 1, .effects_volume = 208, .music_volume = 208, .audio_mode = 1};

PLAYER_ROSTER player_roster;

void clear_player_slots(void)
{
    for (uint32 i = 0; i < game_session.player_count; ++i)
    {
        player_roster.objects[i] = 0;
    }
}

LEVEL_HUD level_hud;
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

enum
{
    LEVEL_COUNT = 30
};

typedef struct
{
    uint8 weapon_level[13];
    uint16 ammo[5];
} LEVEL_LOADOUT;

static const LEVEL_LOADOUT level_loadouts[LEVEL_COUNT] = {
    {{1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {200, 0, 0, 0, 0}       },
    {{2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {200, 0, 0, 0, 0}       },
    {{3, 2, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0}, {200, 20, 10, 50, 0}    },
    {{3, 3, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0}, {200, 20, 10, 50, 0}    },
    {{1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {300, 20, 10, 50, 0}    },
    {{2, 2, 1, 1, 1, 1, 0, 1, 0, 0, 0, 0, 0}, {300, 40, 10, 100, 0}   },
    {{2, 2, 1, 1, 2, 2, 0, 1, 0, 0, 0, 0, 0}, {300, 40, 20, 100, 0}   },
    {{3, 3, 2, 2, 2, 3, 0, 2, 0, 0, 0, 0, 0}, {300, 40, 20, 100, 0}   },
    {{1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {300, 60, 20, 150, 0}   },
    {{2, 2, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {350, 60, 30, 150, 50}  },
    {{2, 2, 2, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0}, {350, 80, 30, 200, 50}  },
    {{3, 3, 3, 3, 3, 3, 2, 3, 0, 0, 0, 0, 0}, {350, 80, 30, 200, 50}  },
    {{1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {350, 80, 40, 200, 100} },
    {{2, 2, 1, 1, 1, 2, 1, 1, 0, 0, 0, 0, 0}, {350, 100, 40, 250, 100}},
    {{3, 3, 2, 2, 2, 3, 2, 2, 0, 0, 0, 0, 0}, {400, 100, 50, 250, 150}},
    {{4, 4, 3, 3, 4, 4, 3, 3, 0, 0, 0, 0, 0}, {400, 100, 50, 250, 150}},
    {{1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {400, 120, 50, 300, 150}},
    {{3, 2, 2, 1, 2, 2, 2, 2, 0, 0, 0, 0, 0}, {400, 120, 60, 300, 200}},
    {{4, 4, 3, 3, 4, 4, 3, 4, 0, 0, 0, 0, 0}, {400, 120, 60, 350, 200}},
    {{5, 5, 5, 5, 5, 5, 5, 5, 0, 0, 0, 0, 0}, {400, 120, 60, 350, 200}},
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}    },
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}    },
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}    },
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}    },
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}    },
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}    },
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}    },
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}    },
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}    },
    {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0}, {50, 50, 50, 50, 50}    },
};

uint32 checkpoint_start_level(void)
{
    FUNCTION_MARKER(0x8001D1B0, "SLES_008.65");
    uint32 level = game_session.level;
    if (level >= LEVEL_COUNT)
        native_missing(0x8001D1B0, LEVEL_COUNT, level);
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
    PLAYER_INVENTORY *inventory = &scene_entry(player_roster.objects[0])->parts.inventory;
    PLAYER_STATE *stats = &scene_entry(player_roster.objects[0])->parts.player;
    for (uint32 index = 0; index < 13; ++index)
    {
        if (!(sint8)inventory->owned[index])
        {
            checkpoint.owned[index] = 0;
            checkpoint.weapon_level[index] = 0;
        }
        else
        {
            checkpoint.owned[index] = 1;
            checkpoint.weapon_level[index] = inventory->level[index];
        }
    }
    for (uint32 index = 0; index < 5; ++index)
    {
        checkpoint.ammo[index] = inventory->ammo[index];
    }
    uint32 player = player_roster.objects[0];
    checkpoint.selected_weapon = stats->lives_or_wins;
    ACTOR_SLOT *slot = require_actor_slot(player);
    checkpoint.health = slot->health;
}

static void checkpoint_start_chapter(uint32 level)
{
    FUNCTION_MARKER(0x8001D4E4, "SLES_008.65");
    if (level >= LEVEL_COUNT)
        native_missing(0x8001D4E4, LEVEL_COUNT, level);
    const LEVEL_LOADOUT *loadout = &level_loadouts[level];
    uint32 player = player_roster.objects[0];
    PLAYER_STATE *stats = &scene_entry(player)->parts.player;
    for (uint32 i = 0; i < 13; ++i)
    {
        uint8 item = loadout->weapon_level[i];
        checkpoint.owned[i] = item != 0;
        checkpoint.weapon_level[i] = item ? item - 1 : 0;
    }
    memcpy(checkpoint.ammo, loadout->ammo, sizeof(checkpoint.ammo));
    checkpoint.selected_weapon = stats->lives_or_wins;
    ACTOR_SLOT *slot = require_actor_slot(player);
    checkpoint.health = slot->health;
}

void checkpoint_advance(uint32 level)
{
    FUNCTION_MARKER(0x8001D3C0, "SLES_008.65");
    if (level & 3)
        checkpoint_capture_player();
    else
        checkpoint_start_chapter(level);
    native_pump();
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
    {3, 2, 0, 1, 2, 3},
};

sint32 level_code_match(void)
{
    FUNCTION_MARKER(0x80024E04, "SLES_008.65");
    for (sint32 level = 0; level < CAMPAIGN_LEVELS; ++level)
    {
        sint32 match = 1;
        for (uint32 i = 0; i < LEVEL_CODE_LENGTH; ++i)
        {
            if (front_models.wheels[i].requested != level_codes[level][i])
                match = 0;
        }
        if (match)
            return level;
    }
    return -1;
}

static uint32 scene_seed;
static uint32 continuous_seed;

void scene_random_seed(uint32 seed)
{
    FUNCTION_MARKER(0x8001B048, "SLES_008.65");
    scene_seed = seed;
}

uint32 scene_random15(void)
{
    FUNCTION_MARKER(0x8001AFC8, "SLES_008.65");
    scene_seed = scene_seed * 12345 + 1;
    return scene_seed & 0x7FFF;
}

uint32 continuous_random15(void)
{
    FUNCTION_MARKER(0x8001B008, "SLES_008.65");
    continuous_seed = continuous_seed * 12345 + 1;
    return continuous_seed & 0x7FFF;
}
