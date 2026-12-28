#ifndef SESSION_H
#define SESSION_H

#include "controls.h"
#include "xport.h"

typedef struct
{
    uint8 difficulty;
    uint8 effects_volume;
    uint8 music_volume;
    uint8 audio_mode;
} GAME_OPTIONS;

typedef struct
{
    uint32 arena_mode;
    uint32 multitap_port;
    uint8 player_count;
    uint8 level;
    uint8 demo;
    uint8 demo_index;
    uint8 selected_count;
    uint8 selected[CONTROL_PLAYERS];
    uint8 controller[CONTROL_PLAYERS];
} GAME_SESSION;

typedef struct
{
    uint8 survival;
    uint8 wins;
    uint8 arena;
    uint8 timer;
    uint8 overlays;
    uint16 ammo[5];
    uint8 weapon_level[13];
} ARENA_OPTIONS;

typedef struct
{
    uint8 owned[13];
    uint8 weapon_level[13];
    uint16 ammo[5];
    uint8 selected_weapon;
    uint16 health;
    uint32 button[CONTROL_PLAYERS][CONTROL_SAVED_BUTTONS];
} CHECKPOINT;

enum
{
    CAMPAIGN_LEVELS = 20,
    LEVEL_CODE_LENGTH = 6
};

extern const uint8 level_codes[CAMPAIGN_LEVELS][LEVEL_CODE_LENGTH];
sint32 level_code_match(void);

#define HUD_SCALE 1u
extern uint32 hud_blink_phase;

extern CHECKPOINT checkpoint;
extern ARENA_OPTIONS arena_options;
extern uint32 arena_weapon;
extern GAME_OPTIONS game_options;

typedef struct
{
    uint32 primary;
    uint32 objects[CONTROL_PLAYERS];
} PLAYER_ROSTER;

extern PLAYER_ROSTER player_roster;
void clear_player_slots(void);
extern GAME_SESSION game_session;

typedef struct
{
    uint32 extra_mesh, scrolling_grid, spawn_group;
    sint16 phase_step;
    uint32 phase;
} LEVEL_EFFECTS;

extern LEVEL_EFFECTS level_effects;

typedef struct
{
    uint32 health, maximum_health;
    uint16 treasure_count;
    sint16 player;
} LEVEL_HUD;

extern LEVEL_HUD level_hud;
extern uint32 treasure_tally_frame;

uint32 checkpoint_start_level(void);
void checkpoint_advance(uint32 level);

void scene_random_seed(uint32 seed);
uint32 scene_random15(void);
uint32 continuous_random15(void);

#endif
