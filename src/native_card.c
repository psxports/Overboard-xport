#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "native_card.h"
#include "weapons.h"
#include "session.h"
#include "psx.h"

typedef struct
{
    uint8 prefix[33];
    uint8 level;
    uint8 difficulty;
    uint8 effects_volume;
    uint8 music_volume;
    uint8 audio_mode;
    uint8 owned[13];
    uint8 weapon_level[13];
    uint16 ammo[5];
    uint8 selected_weapon;
    uint8 reserved[3];
    uint16 health;
    uint32 button[CONTROL_PLAYERS][CONTROL_SAVED_BUTTONS];
    uint8 arena_weapon_level[13];
    uint8 arena_reserved;
    uint16 arena_ammo[5];
    uint8 wins;
    uint8 timer;
    uint8 survival;
    uint8 overlays;
    uint8 arena;
    uint8 valid;
    uint8 suffix[6];
} SAVE_RECORD;

typedef struct
{
    uint8 magic[8];
    SAVE_RECORD profile;
    SAVE_RECORD progress;
} SAVE_FILE;

typedef char CHECK_OBSV_V1_SIZE[(sizeof(SAVE_RECORD) == 376 && sizeof(SAVE_FILE) == 760) ? 1 : -1];
typedef char CHECK_OBSV_V1_LAYOUT[(offsetof(SAVE_RECORD, level) == 33 && offsetof(SAVE_RECORD, owned) == 38 && offsetof(SAVE_RECORD, ammo) == 64 && offsetof(SAVE_RECORD, health) == 78 && offsetof(SAVE_RECORD, button) == 80 && offsetof(SAVE_RECORD, arena_weapon_level) == 340 && offsetof(SAVE_RECORD, arena_ammo) == 354 && offsetof(SAVE_RECORD, valid) == 369) ? 1 : -1];

/* preserve unclassified profile bytes across loads */
static uint8 profile_prefix[33];
static uint8 profile_reserved[3];
static uint8 arena_reserved;
static uint8 profile_suffix[6];

static void save_encode_record(SAVE_RECORD *output, uint8 level)
{
    FUNCTION_MARKER(0x8001D5F0, "SLES_008.65");
    memcpy(output->prefix, profile_prefix, sizeof(profile_prefix));
    output->level = level;
    output->difficulty = game_options.difficulty;
    output->effects_volume = game_options.effects_volume;
    output->music_volume = game_options.music_volume;
    output->audio_mode = game_options.audio_mode;
    memcpy(output->owned, checkpoint.owned, sizeof(output->owned));
    memcpy(output->weapon_level, checkpoint.weapon_level, sizeof(output->weapon_level));
    memcpy(output->ammo, checkpoint.ammo, sizeof(output->ammo));
    output->selected_weapon = checkpoint.selected_weapon;
    memcpy(output->reserved, profile_reserved, sizeof(profile_reserved));
    output->health = checkpoint.health;
    for (uint32 i = 0; i < CONTROL_PLAYERS; ++i)
    {
        memcpy(output->button[i], control_mappings[i].button, sizeof(output->button[i]));
    }
    memcpy(output->arena_weapon_level, arena_options.weapon_level, sizeof(output->arena_weapon_level));
    output->arena_reserved = arena_reserved;
    memcpy(output->arena_ammo, arena_options.ammo, sizeof(output->arena_ammo));
    output->wins = arena_options.wins;
    output->timer = arena_options.timer;
    output->survival = arena_options.survival;
    output->overlays = arena_options.overlays;
    output->arena = arena_options.arena;
    output->valid = 1;
    memcpy(output->suffix, profile_suffix, sizeof(profile_suffix));
}

static void save_restore_record(const SAVE_RECORD *input)
{
    FUNCTION_MARKER(0x8001D818, "SLES_008.65");
    memcpy(checkpoint.owned, input->owned, sizeof(checkpoint.owned));
    memcpy(checkpoint.weapon_level, input->weapon_level, sizeof(checkpoint.weapon_level));
    memcpy(checkpoint.ammo, input->ammo, sizeof(checkpoint.ammo));
    checkpoint.selected_weapon = input->selected_weapon;
    checkpoint.health = input->health;
    if (!input->level)
    {
        memcpy(profile_prefix, input->prefix, sizeof(profile_prefix));
        memcpy(profile_reserved, input->reserved, sizeof(profile_reserved));
        arena_reserved = input->arena_reserved;
        memcpy(profile_suffix, input->suffix, sizeof(profile_suffix));
        game_options.difficulty = input->difficulty;
        game_options.effects_volume = input->effects_volume;
        game_options.music_volume = input->music_volume;
        game_options.audio_mode = input->audio_mode;
        for (uint32 i = 0; i < CONTROL_PLAYERS; ++i)
        {
            memcpy(control_mappings[i].button, input->button[i], sizeof(input->button[i]));
        }
        memcpy(arena_options.weapon_level, input->arena_weapon_level, sizeof(arena_options.weapon_level));
        memcpy(arena_options.ammo, input->arena_ammo, sizeof(arena_options.ammo));
        arena_options.wins = input->wins;
        arena_options.timer = input->timer;
        arena_options.survival = input->survival;
        arena_options.overlays = input->overlays;
        arena_options.arena = input->arena;
    }
    else
    {
        game_session.player_count = 1;
        game_session.level = input->level;
    }
    for (uint32 i = 0; i < CONTROL_PLAYERS; ++i)
    {
        memcpy(checkpoint.button[i], control_mappings[i].button, sizeof(checkpoint.button[i]));
    }
}

static sint32 native_read_save(SAVE_FILE *data)
{
    sint32 size = xport_load(data, sizeof(SAVE_FILE));
    if (size == 0)
        return 0;
    if (size != sizeof(SAVE_FILE) || memcmp(data->magic, "OBSV\1\0\0\0", 8) != 0)
    {
        fprintf(stderr, "Overboard: Cannot read game save (%d)\n", size);
        return -1;
    }
    const SAVE_RECORD *records[] = {&data->profile, &data->progress};
    for (uint32 i = 0; i < 2; ++i)
    {
        for (uint32 weapon = 0; weapon < WEAPON_TYPES; ++weapon)
        {
            if (records[i]->weapon_level[weapon] >= WEAPON_LEVELS)
                return -1;
            if (records[i]->arena_weapon_level[weapon] > WEAPON_LEVELS)
                return -1;
            if (weapon >= PLAYER_WEAPONS && records[i]->arena_weapon_level[weapon])
                return -1;
        }
    }
    return 1;
}

sint32 native_save_game(void)
{
    SAVE_FILE data;
    memcpy(data.magic, "OBSV\1\0\0\0", sizeof(data.magic));
    save_encode_record(&data.profile, 0);
    save_encode_record(&data.progress, game_session.level);
    sint32 result = xport_save(&data, sizeof(data));
    if (result != 1)
        fprintf(stderr, "Overboard: Cannot write game save\n");
    return result;
}

static sint32 native_restore_save(sint32 resume)
{
    SAVE_FILE data;
    sint32 result = native_read_save(&data);
    if (result != 1)
        return result;
    save_restore_record(&data.profile);
    if (resume)
    {
        save_restore_record(&data.progress);
    }
    return 1;
}

sint32 native_load_game(void)
{
    return native_restore_save(1);
}

sint32 native_load_profile(void)
{
    return native_restore_save(0);
}
