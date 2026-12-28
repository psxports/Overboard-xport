#include <stdlib.h>
#include <string.h>

#include "weapons.h"
#include "psx.h"
#include "actors.h"
#include "native_runtime.h"
#include "sound.h"
#include "heap_blocks.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "actor_definitions.h"
#include "actor_lifecycle.h"
#include "collision_slots.h"
#include "actor_slots.h"
#include "projectile_setup.h"
#include "native_heap.h"
#include "world_grid.h"
#include "navigation.h"
#include "controls.h"
#include "session.h"
#include "game_clock.h"
#include "fixed_angles.h"
#include "profiler.h"
#include "game_camera.h"
#include "texture.h"
#include "frame.h"
#include "results.h"
#include "native_cd_toc.h"
#include "actor_damage.h"
#include "collectibles.h"
#include "particle_effects.h"

const WEAPON_DEFINITION weapons[WEAPON_TYPES] = {
    {0,
     0, 44,
     23, 50,
     {
         {{10, 6000, -1024, 32767}, 1, 360, 208},
         {{12, 6750, -1024, 32767}, 1, 340, 224},
         {{14, 7500, -1024, 32767}, 1, 320, 240},
         {{16, 8250, -1024, 32767}, 1, 300, 256},
         {{18, 9000, -1024, 32767}, 1, 280, 272},
     }},
    {0,
     0, 43,
     61, 50,
     {
         {{8, 6000, -1024, 32767}, 1, 560, 176},
         {{9, 6750, -1074, 32767}, 1, 520, 184},
         {{10, 7500, -1124, 32767}, 1, 480, 192},
         {{11, 8250, -1174, 32767}, 1, 440, 200},
         {{12, 9000, -1224, 32767}, 1, 400, 208},
     }},
    {0,
     2, 62,
     43, 5,
     {
         {{-8212, 400, 4000, 2000}, 1, 1000, 256},
         {{-8227, 400, 5000, 2000}, 1, 1000, 272},
         {{-8242, 400, 6000, 2000}, 1, 1000, 288},
         {{-8257, 400, 7000, 2000}, 1, 1000, 304},
         {{-8272, 400, 8000, 2000}, 1, 1000, 320},
     }},
    {0,
     1, 23,
     41, 5,
     {
         {{30, 2500, 4000, 500}, 1, 700, 256},
         {{42, 2500, 4000, 500}, 1, 625, 276},
         {{54, 2500, 4000, 500}, 1, 550, 301},
         {{67, 2500, 4000, 500}, 1, 475, 326},
         {{80, 2500, 4000, 500}, 1, 400, 356},
     }},
    {0,
     2, 56,
     56, 5,
     {
         {{-8242, 750, 500, 5000}, 1, 800, 288},
         {{-8292, 750, 500, 5000}, 1, 800, 304},
         {{-8342, 750, 500, 5000}, 1, 800, 320},
         {{-8392, 750, 500, 5000}, 1, 800, 336},
         {{-8442, 750, 500, 5000}, 1, 800, 352},
     }},
    {1,
     3, 27,
     27, 25,
     {
         {{-8197, 750, 3000, 8000}, 1, 200, 4},
         {{-8199, 750, 4000, 8000}, 1, 200, 4},
         {{-8201, 750, 5000, 8000}, 1, 200, 4},
         {{-8203, 750, 6000, 8000}, 1, 200, 4},
         {{-8205, 750, 7000, 8000}, 1, 200, 4},
     }},
    {0,
     4, 30,
     55, 30,
     {
         {{3, 0, 10000, 200}, 1, 100, 90},
         {{4, 0, 10500, 200}, 1, 100, 90},
         {{5, 0, 11000, 200}, 1, 100, 90},
         {{6, 0, 11500, 200}, 1, 100, 90},
         {{7, 0, 12000, 200}, 1, 100, 90},
     }},
    {1,
     3, 55,
     28, 25,
     {
         {{6, 2400, -1024, 400}, 1, 120, 34},
         {{6, 2850, -1024, 405}, 1, 117, 38},
         {{6, 3300, -1024, 410}, 1, 115, 42},
         {{6, 3750, -1024, 415}, 1, 112, 46},
         {{6, 4300, -1024, 420}, 1, 110, 50},
     }},
    {0,
     0, 0,
     0,  0,
     {
         {{16, 1300, 0, 14000}, 1, 4260, 256},
         {{16, 1300, 0, 14000}, 1, 4260, 256},
         {{16, 1300, 0, 14000}, 1, 4260, 256},
         {{16, 1300, 0, 14000}, 1, 4260, 256},
         {{16, 1300, 0, 14000}, 1, 4260, 256},
     }},
    {0,
     0, 0,
     0,  0,
     {
         {{4, 2500, 512, 32767}, 1, 40, 480},
         {{16, 2500, 512, 32767}, 1, 40, 480},
         {{32, 2500, 512, 32767}, 1, 40, 480},
         {{48, 2500, 512, 32767}, 1, 40, 480},
         {{40, 5000, 512, 2000}, 1, 140, 960},
     }},
    {0,
     0, 0,
     0,  0,
     {
         {{0, 0, 0, 0}, 0, 0, 0},
         {{0, 0, 0, 0}, 0, 0, 0},
         {{0, 0, 0, 0}, 0, 0, 0},
         {{0, 0, 0, 0}, 0, 0, 0},
         {{0, 0, 0, 0}, 0, 0, 0},
     }},
    {0,
     0, 0,
     0,  0,
     {
         {{16, 2500, 0, 7000}, 1, 4260, 256},
         {{16, 2500, 0, 7000}, 1, 4260, 256},
         {{16, 2500, 0, 7000}, 1, 4260, 256},
         {{16, 2500, 0, 7000}, 1, 4260, 256},
         {{16, 2500, 0, 7000}, 1, 4260, 256},
     }},
    {0,
     0, 0,
     0,  0,
     {
         {{16, 3500, 0, 1500}, 1, 4260, 200},
         {{16, 3500, 0, 1500}, 1, 4260, 200},
         {{16, 3500, 0, 1500}, 1, 4260, 200},
         {{16, 3500, 0, 1500}, 1, 4260, 200},
         {{16, 3500, 0, 1500}, 1, 4260, 200},
     }},
};

const WEAPON_SELECTOR weapon_selector[PLAYER_WEAPONS] = {
    {0,     7, 5, 0, 402, 7, 6},
    {32768, 6, 4, 0, 404, 6, 5},
    {16384, 4, 7, 1, 403, 6, 7},
    {49152, 5, 6, 3, 405, 6, 5},
    {24576, 1, 2, 1, 408, 6, 5},
    {57344, 0, 3, 4, 406, 5, 5},
    {40960, 3, 1, 7, 409, 6, 5},
    {8192,  2, 0, 1, 407, 5, 5},
};

const AMMO_DEFINITION ammo_types[AMMO_TYPES] = {
    {100, 999},
    {15,  999},
    {20,  999},
    {50,  999},
    {20,  999},
};

const sint16 weapon_level_dots[WEAPON_LEVELS][2] = {
    {42, 53},
    {45, 54},
    {48, 54},
    {51, 54},
    {54, 53},
};

static void set_weapon_level(ACTOR_WEAPON *weapon, uint8 type, const WEAPON_LEVEL *level)
{
    for (uint32 side = 0; side < 2; ++side)
    {
        weapon->advance_at[side] = 0;
        weapon->point[side] = 0;
        weapon->advance_delay[side] = 0;
        weapon->cooldown[side] = level->interval;
    }
    weapon->timing = 0;
    weapon->type = type;
    weapon->ammo = weapons[type].ammo;
    weapon->level = *level;
    weapon->charge = 0;
}

uint32 equip_weapon_level(ACTOR_WEAPON *weapon, uint32 type, uint32 variant)
{
    FUNCTION_MARKER(0x800B7C7C, "GAME.BIN");
    const WEAPON_DEFINITION *definition = &weapons[(sint16)type];
    const WEAPON_LEVEL *level = &definition->levels[(sint16)variant];
    set_weapon_level(weapon, (uint8)type, level);
    return 128;
}

typedef struct
{
    uint8 type;
    WEAPON_LEVEL level;
} WEAPON_PRESET;

static const WEAPON_PRESET weapon_presets[] = {
    {1,  {{4, 6000, -1024, 32767}, 0, 1000, 208} },
    {1,  {{8, 6000, -1024, 32767}, 0, 1000, 240} },
    {1,  {{12, 6000, -1024, 32767}, 0, 1000, 272}},
    {7,  {{8, 3500, -1024, 400}, 1, 120, 34}     },
    {7,  {{8, 4500, -1024, 400}, 1, 120, 42}     },
    {7,  {{8, 5500, -1024, 400}, 1, 120, 50}     },
    {5,  {{-8205, 1500, 10000, 16000}, 1, 200, 4}},
    {4,  {{-8272, 0, 0, 1000}, 1, 4000, 288}     },
    {2,  {{-8232, 0, 8000, 1}, 1, 1000, -224}    },
    {6,  {{3, 0, 7500, 200}, 1, 100, 90}         },
    {6,  {{4, 0, 10000, 200}, 1, 100, 90}        },
    {6,  {{6, 0, 12500, 200}, 1, 100, 90}        },
    {3,  {{20, 2500, -16, 2000}, 1, 700, 384}    },
    {3,  {{25, 2500, -16, 2250}, 1, 700, 400}    },
    {3,  {{30, 2500, -16, 2500}, 1, 700, 416}    },
    {10, {{20, 6000, 0, 32767}, 0, 1000, 384}    },
    {10, {{30, 6000, 0, 32767}, 0, 1000, 384}    },
    {10, {{40, 6000, 0, 32767}, 0, 1000, 384}    },
    {6,  {{4, 0, 14000, 200}, 1, 100, 90}        },
    {6,  {{4, 0, 20000, 200}, 0, 100, 90}        },
    {6,  {{10, 0, 10000, 200}, 1, 100, 90}       },
    {6,  {{20, 0, 17500, 200}, 1, 100, 90}       },
    {6,  {{40, 0, 25000, 200}, 1, 100, 90}       },
    {3,  {{20, 2500, -16, 2200}, 1, 700, 384}    },
    {3,  {{25, 2500, -16, 2200}, 1, 700, 400}    },
    {3,  {{30, 2500, -16, 2200}, 1, 700, 416}    },
    {8,  {{20, 1300, 0, 2200}, 1, 700, 416}      },
    {8,  {{25, 1300, 0, 2200}, 1, 700, 416}      },
    {8,  {{30, 1300, 0, 2200}, 1, 700, 416}      },
    /* type 2 variant 3 reads the first selector fallback words */
    {0,  {{0, 0, 1, 0}, 3, 0, 1}                 },
};

uint32 equip_weapon_preset(ACTOR_WEAPON *weapon, uint32 kind)
{
    FUNCTION_MARKER(0x800B7DA8, "GAME.BIN");
    const WEAPON_PRESET *preset = &weapon_presets[kind];
    set_weapon_level(weapon, preset->type, &preset->level);
    return 128;
}

uint32 initialize_actor_weapons(uint32 object, ACTOR_PLACEMENT *record, uint32 context)
{
    FUNCTION_MARKER(0x800BDE48, "GAME.BIN");
    const ACTOR_DEFINITION *details = actor_definition(scene_entry(object)->parts.type, 0);
    switch ((uint32)details->weapon_mode)
    {
        case 1u:
            scene_entry(object)->parts.action_mode = 0;
            scene_entry(object)->parts.angle_parameter = 2048;
            /* Fall through to the record-selected animation */
        case 4u:
        {
            uint32 variant = (uint32)record->flags >> 4 & 3;
            ACTOR_WEAPON *selection = actor_weapon(object);
            equip_weapon_preset(selection, details->weapon_index + variant);
            native_pump();
            break;
        }
        case 2u:
            equip_weapon_level(actor_weapon(object), details->weapon_index, 0);
            native_pump();
            break;
        case 3u:
            equip_weapon_preset(actor_weapon(object), details->weapon_index);
            native_pump();
            break;
        case 5u:
        {
            PLAYER_INVENTORY *inventory = &scene_entry(object)->parts.inventory;
            uint32 index = 0;
            while ((sint8)inventory->owned[index] == 0)
            {
                ++index;
                if (index >= 8)
                    break;
            }
            if (index < 8)
            {
                equip_weapon_level(actor_weapon(object), index, (uint32)(sint32)(sint8)inventory->level[index]);
                native_pump();
                actor_weapon(object)->type = index;
                inventory->selection = (uint8)index;
                uint32 angle = weapon_selector[index].angle;
                inventory->speed = (uint16)angle;
                inventory->target = (uint16)angle;
                inventory->angle = (uint16)angle;
            }
            else
            {
                equip_weapon_level(actor_weapon(object), 0, (uint32)(sint32)(sint8)inventory->level[0]);
                native_pump();
                actor_weapon(object)->type = 0;
                inventory->selection = (uint8)0;
                uint32 angle = weapon_selector[0].angle;
                inventory->speed = (uint16)angle;
                inventory->target = (uint16)angle;
                inventory->angle = (uint16)angle;
            }
            break;
        }
        default:
            break;
    }
    uint32 object_type = scene_entry(object)->parts.type;
    uint32 sound;
    uint32 volume = 255;
    uint32 pitch = 256;
    uint32 enabled = 1;
    uint32 result = 255;
    switch (object_type)
    {
        case 2u:
        {
            uint32 slot = sound_play_at_node(3004, 128, 256, scene_entry(object)->node, context, 1);
            native_pump();
            ACTOR_WEAPON *selection = actor_weapon(object);
            scene_entry(object)->parts.voice = (sint16)slot;
            selection->timing = 1;
            return 8;
        }
        case 3u:
            result = sound_play_at_node(36, 128, 256, scene_entry(object)->node, context, 1);
            native_pump();
            scene_entry(object)->parts.voice = (sint16)result;
            return result;
        case 11u:
            sound = 2748;
            break;
        case 16u:
            sound = 1157;
            break;
        case 15u:
        case 56u:
        case 58u:
            sound = 1159;
            break;
        case 32u:
            sound = 4155;
            break;
        case 174u:
            sound = 3134;
            break;
        case 238u:
            sound = 3557;
            break;
        case 175u:
            sound = 253;
            volume = 128;
            pitch = 206;
            result = 160;
            break;
        case 229u:
        case 230u:
            sound = 1145;
            volume = 138;
            enabled = 0;
            result = 138;
            break;
        case 255u:
        {
            ACTOR_WEAPON *weapon = actor_weapon(object);
            for (uint32 index = 0; index < FIRING_POINTS; ++index)
            {
                weapon->deadline[0][index] = 0;
                weapon->deadline[1][index] = 0;
            }
            return 48;
        }
        default:
            if (object_type < 4)
                return 2;
            if (object_type < 16)
                return 11;
            if (object_type < 33)
                return 16;
            if (object_type < 59)
                return 56;
            if (object_type < 175)
            {
                if (object_type == 156)
                    scene_entry(object)->parts.tracker.voice = -1;
                return 0xFFFFFFFF;
            }
            if (object_type < 231)
                return 175;
            return 255;
    }
    uint32 slot = sound_play_at_node(sound, volume, pitch, scene_entry(object)->node, context, enabled);
    native_pump();
    if (enabled != 0)
        scene_entry(object)->parts.voice = (sint16)slot;
    scene_entry(object)->parts.volume = (uint8)result;
    return result;
}

uint32 advance_firing_point(uint32 slot, ACTOR_WEAPON *weapon, uint32 count, uint32 time)
{
    FUNCTION_MARKER(0x800B5BD8, "GAME.BIN");
    slot &= 255;
    uint32 index = firing_point_index(weapon, slot);
    uint32 deadline = weapon->advance_at[slot];
    count &= 255;
    if ((sint32)time < (sint32)deadline || count == 0)
        return deadline;
    weapon->point[slot] = (uint8)((index + 1) % count);
    weapon->advance_at[slot] = 0x7FFFFFFF;
    return 0x7FFFFFFF;
}

uint32 firing_point_index(const ACTOR_WEAPON *weapon, uint32 side)
{
    XASSERT(side < 2 && weapon->point[side] < FIRING_POINTS);
    if (side >= 2 || weapon->point[side] >= FIRING_POINTS)
        native_missing(0x800B5C50, 2, side);
    return weapon->point[side];
}

uint32 firing_point_ready(uint32 slot, const ACTOR_WEAPON *weapon, uint32 time)
{
    FUNCTION_MARKER(0x800B5C50, "GAME.BIN");
    slot &= 255;
    uint32 index = firing_point_index(weapon, slot);
    return (sint32)weapon->deadline[slot][index] < (sint32)time;
}

static uint32 firing_point_id(uint32 slot, const ACTOR_WEAPON *weapon, const uint32 *identifiers)
{
    FUNCTION_MARKER(0x800B5C80, "GAME.BIN");
    uint32 index = firing_point_index(weapon, slot & 255);
    return identifiers[index];
}

static uint32 prepare_projectile_transform(uint32 object, uint32 slot, PROJECTILE_LAUNCH *motion, uint32 angle, uint32 time)
{
    FUNCTION_MARKER(0x800B762C, "GAME.BIN");
    /* Other slots leave both original node and heading carriers undefined */
    if ((slot & 255) > 4)
        return 0;
    ACTOR_MODEL *properties = actor_model(object);
    uint32 node;
    uint32 heading;
    motion->basis = identity_q14;
    motion->heading_owner = object;
    angle = (sint32)(sint16)angle;
    slot &= 255;
    if (slot < 2)
    {
        const uint32 *selector = properties->muzzle_ids[slot];
        if (selector)
        {
            uint32 identifier = firing_point_id(slot, actor_weapon(object), selector);
            native_pump();
            node = find_scene_part(scene_parent(scene_entry(object)->node), (sint32)identifier);
        }
        else
            node = scene_entry(object)->node;
        motion->muzzle = node;
        uint32 type = scene_entry(object)->parts.type;
        if (type == 255)
        {
            ACTOR_WEAPON *weapon = actor_weapon(object);
            const uint16 *table = properties->angles[slot];
            PLAYER_STATE *stats = &scene_entry(object)->parts.player;
            uint32 index = firing_point_index(weapon, slot);
            heading = angle + stats->heading + table[index];
            motion->basis = heading_basis((uint16)heading);
            native_pump();
            weapon = actor_weapon(object);
            index = firing_point_index(weapon, slot);
            table = properties->angles[slot];
            motion->heading_offset = (uint16)(table[index] + angle);
            motion->heading_source = HEADING_PLAYER;
        }
        else
        {
            const uint16 *table = slot == 0 ? properties->angles[0] : NULL;
            if (slot == 0 && !table)
            {
                heading = 0;
                node = scene_entry(object)->node;
                motion->heading_offset = (uint16)0;
                motion->heading_source = HEADING_NONE;
            }
            else
            {
                ACTOR_HEADING *player = actor_heading(object);
                ACTOR_WEAPON *weapon;
                uint32 index;
                uint32 base_heading;
                if (player)
                {
                    weapon = actor_weapon(object);
                    if (slot == 1)
                        table = properties->angles[1];
                    index = firing_point_index(weapon, slot);
                    base_heading = player->angle;
                }
                else
                {
                    weapon = actor_weapon(object);
                    if (slot == 1)
                        table = properties->angles[1];
                    index = firing_point_index(weapon, slot);
                    base_heading = scene_entry(object)->parts.body_heading;
                }
                XASSERT(table);
                if (!table)
                    native_missing(0x800B762C, 1, type);
                uint32 offset;
                heading = angle + base_heading + table[index];
                motion->basis = heading_basis((uint16)heading);
                native_pump();
                weapon = actor_weapon(object);
                index = firing_point_index(weapon, slot);
                table = properties->angles[slot];
                offset = table[index];
                if (player)
                {
                    motion->heading_offset = (uint16)(offset + angle);
                    motion->heading_source = HEADING_DRIVE;
                }
                else if (slot == 0)
                {
                    motion->heading_source = HEADING_BODY;
                    motion->heading_offset = (uint16)(offset + angle);
                }
                else
                {
                    motion->heading_offset = (uint16)(offset + angle);
                    motion->heading_source = HEADING_BODY;
                }
            }
        }
    }
    else
    {
        uint32 identifier = slot == 2 ? 0x10047 : slot == 3 ? 0x10046 : 0x1004C;
        node = find_scene_part(scene_parent(scene_entry(object)->node), identifier);
        PLAYER_STATE *stats = &scene_entry(object)->parts.player;
        heading = stats->heading + angle;
        if (slot == 3)
            heading -= 32768;
        if (slot != 4)
            motion->basis = heading_basis((uint16)heading);
        native_pump();
    }
    rotate_basis(&motion->basis, ROTATE_X, motion->pitch);
    native_pump();
    motion->heading = (uint16)heading;
    if (scene_entry(object)->parts.type == 255)
    {
        ACTOR_WEAPON *weapon = actor_weapon(object);
        PLAYER_INVENTORY *inventory = &scene_entry(object)->parts.inventory;
        uint32 index = (sint32)(sint8)weapon->ammo;
        uint32 cost = (uint16)weapon->level.cost;
        uint32 ammunition = inventory->ammo[index];
        inventory->ammo[index] = (uint16)(ammunition - cost);
    }
    motion->position = node_world_position(node, time);
    uint32 result = 0;
    if (properties->angles[0] || properties->angles[1])
    {
        motion->velocity = node_velocity(scene_entry(object)->node);
        result = motion->velocity.x;
    }
    else
    {
        motion->velocity = (SCENE_VELOCITY){0};
    }
    return result;
}

static uint32 schedule_weapon_cooldown(uint32 slot, ACTOR_WEAPON *weapon, uint32 time)
{
    FUNCTION_MARKER(0x800B7C08, "GAME.BIN");
    slot &= 255;
    if (slot >= 2)
        slot = 0;
    uint32 index = firing_point_index(weapon, slot);
    uint32 mode = weapon->timing;
    weapon->deadline[slot][index] = time + weapon->cooldown[mode];
    uint32 result = time + weapon->advance_delay[mode];
    weapon->advance_at[slot] = result;
    return result;
}

uint32 fire_weapon(uint32 object, uint32 slot, uint32 angle, uint32 time)
{
    FUNCTION_MARKER(0x800B5CB4, "GAME.BIN");
    uint32 spawned = 0;
    uint32 side = 999;
    ACTOR_WEAPON *weapon = actor_weapon(object);
    PLAYER_INVENTORY *inventory = &scene_entry(object)->parts.inventory;
    PLAYER_STATE *stats = &scene_entry(object)->parts.player;
    uint32 type = scene_entry(object)->parts.type;
    if (type == 255)
    {
        if (((sint16)inventory->ammo[((uint32)(sint32)(sint8)weapon->ammo)]) - weapon->level.cost < 0)
            return 0;
        side = (sint32)scene_node(scene_entry(object)->node)->local.y > 0;
    }
    PROJECTILE_LAUNCH motion = {0};
    motion.side = (uint8)((slot & 255) < 2 ? slot : 0);
    motion.source_type = scene_entry(object)->parts.type;
    motion.shooter = require_actor_slot(object);
    uint32 magnitude = (uint16)weapon->level.projectile[0];
    motion.magnitude = (uint16)(magnitude - 1 < 128 ? magnitude : 16);
    sint32 kind = (sint8)weapon->type;
    motion.kind = (uint16)kind;
    uint32 flags;
    if (scene_entry(object)->parts.type == 255)
        flags = 1024;
    else if ((uint16)(kind - 1) < 2u || kind == 10 || kind == 4)
        flags = 0x08000000;
    else
        flags = 0x4000;
    motion.category = flags;
    uint32 (*create_projectile)(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
    uint32 attach_owner = 0;
    switch (kind)
    {
        case 0:
        case 1:
            motion.pitch = weapon->level.projectile[2];
            motion.speed = weapon->level.projectile[1];
            motion.scale = weapon->level.magnitude;
            motion.magnitude = weapon->level.projectile[0];
            create_projectile = create_cannonball;
            break;
        case 2:
            motion.pitch = (uint16)0;
            motion.speed = weapon->level.projectile[1];
            motion.magnitude = weapon->level.projectile[0];
            motion.scale = weapon->level.magnitude;
            motion.secondary = weapon->level.projectile[2];
            motion.duration = weapon->level.projectile[3];
            create_projectile = create_depth_charge;
            attach_owner = 1;
            break;
        case 3:
            motion.pitch = (uint16)(side == 999 ? (uint16)weapon->level.projectile[2] : side != 0 ? 0x4000 : 0xC000);
            motion.speed = weapon->level.projectile[1];
            motion.magnitude = (uint16)(-weapon->level.projectile[0] & 0xDFFF);
            motion.scale = weapon->level.magnitude;
            motion.secondary = (uint16)((uint32)weapon->level.magnitude << 3);
            motion.duration = weapon->level.projectile[3];
            create_projectile = create_rocket;
            attach_owner = 1;
            break;
        case 4:
            motion.pitch = (uint16)12288;
            motion.speed = weapon->level.projectile[1];
            motion.magnitude = weapon->level.projectile[0];
            motion.scale = weapon->level.magnitude;
            motion.secondary = (uint16)(weapon->level.magnitude * 14);
            motion.duration = weapon->level.projectile[3];
            create_projectile = create_mine;
            attach_owner = 1;
            break;
        case 5:
            if (((uint16)weapon->level.magnitude & 0x4000u) != 0)
            {
                motion.pitch = (uint16)1;
                weapon->level.magnitude = (uint16)weapon->level.magnitude & 0xBFFFu;
            }
            else
                motion.pitch = (uint16)0;
            motion.speed = weapon->level.projectile[1];
            motion.magnitude = weapon->level.projectile[0];
            motion.scale = weapon->level.magnitude;
            motion.secondary = weapon->level.projectile[2];
            motion.duration = weapon->level.projectile[3];
            create_projectile = create_oil_slick;
            attach_owner = 1;
            break;
        case 6:
            motion.pitch = (uint16)(side == 999 ? 2 : side != 0);
            motion.magnitude = weapon->level.projectile[0];
            motion.secondary = weapon->level.projectile[2];
            motion.scale = weapon->level.magnitude;
            motion.duration = weapon->level.projectile[3];
            create_projectile = create_lightning;
            break;
        case 7:
            motion.category = 0x10000000;
            motion.pitch = (uint16)0xFFF0;
            motion.speed = weapon->level.projectile[1];
            motion.duration = weapon->level.projectile[3];
            motion.magnitude = weapon->level.projectile[0];
            magnitude = (uint16)weapon->level.magnitude;
            motion.scale = (uint16)48;
            motion.secondary = (uint16)magnitude;
            motion.serial = motion.shooter->serial;
            create_projectile = create_flame;
            break;
        case 8:
            motion.pitch = (uint16)0;
            motion.scale = weapon->level.magnitude;
            motion.duration = weapon->level.projectile[3];
            motion.magnitude = weapon->level.projectile[0];
            motion.speed = weapon->level.projectile[1];
            create_projectile = create_torpedo;
            break;
        case 9:
        case 10:
        case 11:
        case 12:
            if (kind == 10)
            {
                motion.pitch = weapon->level.projectile[2];
                motion.speed = weapon->level.projectile[1];
                motion.magnitude = weapon->level.projectile[0];
                motion.scale = weapon->level.magnitude;
            }
            else
            {
                motion.speed = weapon->level.projectile[1];
                motion.scale = weapon->level.magnitude;
                motion.pitch = weapon->level.projectile[2];
                motion.magnitude = weapon->level.projectile[0];
            }
            motion.duration = weapon->level.projectile[3];
            create_projectile = kind == 9 ? create_plasma : kind == 10 ? create_weapon_10_projectile : kind == 11 ? create_weapon_11_projectile : create_weapon_12_projectile;
            attach_owner = kind == 10;
            break;
        default:
            goto finished;
    }
    prepare_projectile_transform(object, slot & 255, &motion, (uint32)(sint32)(sint16)angle, time);
    if (kind == 2)
        motion.velocity.y -= 200;
    else if (kind == 4)
        motion.velocity.y += weapon->level.projectile[2];
    else if (kind == 5)
        motion.velocity.y += 500;
    spawned = create_projectile(scene_entry(object)->parts.spawn_owner, &motion, time);
    native_pump();
    if (spawned == 0)
        goto finished;
    if (attach_owner != 0)
    {
        PROJECTILE *shot = projectile_state(spawned);
        shot->excluded = require_actor_slot(object);
        shot->excluded_serial = shot->excluded->serial;
    }
    uint32 geometry = scene_entry(spawned)->collision;
    if (geometry != 0)
    {
        uint32 owner_geometry = scene_entry(object)->collision;
        if (owner_geometry != 0)
            disable_contact_pair(geometry, owner_geometry);
    }
    schedule_weapon_cooldown(slot & 255, weapon, time);
    if (scene_entry(object)->parts.type != 255)
        goto finished;
    for (;;)
    {
        sint32 ammunition = (sint16)inventory->ammo[((uint32)(sint32)(sint8)weapon->ammo)];
        if (ammunition - weapon->level.cost >= 0 && ammunition != 0)
            break;
        uint32 next = weapon_selector[((uint32)(sint32)(sint8)weapon->type)].fallback;
        if (next == 0 || next == 3)
            break;
        uint32 selected = (sint32)(sint8)next;
        weapon->type = next;
        if ((sint8)inventory->owned[selected] != 0)
        {
            equip_weapon_level(weapon, selected, (uint32)(sint32)(sint8)inventory->level[selected]);
            native_pump();
            inventory->target = weapon_selector[((uint32)(sint32)(sint8)weapon->type)].angle;
            inventory->selection = weapon->type;
        }
        sound_stop_voice(((uint32)(sint32)(sint16)stats->weapon_voice));
        stats->weapon_voice = (uint16)0xFFFF;
        stats->weapon_sound_state = 0;
    }
    if (weapon_selector[((uint32)(sint32)(sint8)weapon->type)].fallback == 999)
    {
        uint32 selected = 0;
        for (uint32 candidate = 0; candidate < 8; ++candidate)
        {
            if ((sint16)inventory->ammo[((uint32)(sint32)weapons[candidate].ammo)] > 0 && (sint8)inventory->owned[candidate] != 0)
            {
                selected = candidate;
                break;
            }
        }
        weapon->type = selected;
        equip_weapon_level(weapon, selected, (uint32)(sint32)(sint8)inventory->level[selected]);
        native_pump();
        inventory->target = weapon_selector[((uint32)(sint32)(sint8)weapon->type)].angle;
        inventory->selection = weapon->type;
    }
    if ((sint16)inventory->ammo[0] == 0 && (sint32)inventory->reload[0] < (sint32)time)
        inventory->reload[0] = time + 1000;
    if ((sint16)inventory->ammo[1] == 0 && (sint32)inventory->reload[1] < (sint32)time)
        inventory->reload[1] = time + 2000;
finished:
    return spawned;
}

static uint32 advance_broadside_timer(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800ABCA0, "GAME.BIN");
    uint32 remaining = scene_entry(object)->parts.timer - (time - scene_entry(object)->last_update);
    if ((sint32)remaining > 0)
    {
        scene_entry(object)->parts.timer = remaining;
        return 0;
    }
    scene_entry(object)->parts.timer = 2000;
    return 1;
}

uint32 update_broadside_weapons(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800ABCD4, "GAME.BIN");
    uint32 type = scene_entry(object)->parts.type, result;
    ACTOR_MODEL *state = actor_model(object);
    if (type == 20 || type == 23 || type == 26)
        return fire_broadside(object, time);
    if (type == 27)
    {
        if (player_target.distance >= 9000)
            return 0;
        result = target_angle_in_range((sint16)scene_entry(object)->parts.aim_angle, &player_target, 4096);
        if (!result)
            return result;
        if ((uint32)scene_entry(object)->parts.aim_angle - 2048 >= 0x7000 && firing_point_ready(0, actor_weapon(object), time))
        {
            state->angles[0][0] = scene_entry(object)->parts.aim_angle;
            fire_weapon(object, 0, 0, time);
        }
        if ((uint16)(scene_entry(object)->parts.aim_angle + 30719) < 0x7000)
            return 1;
        result = firing_point_ready(1, actor_weapon(object), time);
        if (!result)
            return result;
        state->angles[1][0] = scene_entry(object)->parts.aim_angle;
        return fire_weapon(object, 1, 0, time);
    }
    if (type == 30)
    {
        result = advance_broadside_timer(object, time);
        if (!result)
            return result;
    }
    if (type == 22 || type == 25 || type == 28 || type == 30)
    {
        if (player_target.distance >= 9000)
            return 0;
        result = target_angle_in_range((sint16)scene_entry(object)->parts.aim_angle, &player_target, 4096);
        if (!result)
            return result;
        state->angles[0][0] = scene_entry(object)->parts.aim_angle;
        result = firing_point_ready(0, actor_weapon(object), time);
        if (!result)
            return result;
        return fire_weapon(object, 0, 0, time);
    }
    if (type == 31)
    {
        if ((sint32)time % 5000 < 3001)
            return 1;
        result = firing_point_ready(0, actor_weapon(object), time);
        if (!result)
            return result;
        return fire_weapon(object, 0, 0, time);
    }
    if (type == 2 || type == 21 || type == 24 || type == 29)
    {
        if (player_target.distance >= (uint32)(type == 24 ? 8000 : 11000))
            return 0;
        result = target_angle_in_range(0, &player_target, 2048);
        if (!result)
            return result;
        result = firing_point_ready(0, actor_weapon(object), time);
        if (!result)
            return result;
        state->angles[0][0] = 0;
        return fire_weapon(object, 0, 0, time);
    }
    return type - 2 >= 30 ? 0 : 0x800ABF58;
}

static uint32 classify_broadside_angle(uint32 angle, uint32 tolerance)
{
    FUNCTION_MARKER(0x800ABC3C, "GAME.BIN");
    sint32 value = (uint16)angle, range = (uint16)tolerance;
    if (16384 - range < value && value < 16384 + range)
        return 1;
    if (49152 - range < value)
        return 2 * (value < 49152 + range);
    return 0;
}

uint32 fire_broadside(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800AB9F8, "GAME.BIN");
    if (scene_entry(object)->parts.ai.player_distance >= 12000)
        return 0;
    uint32 sides = classify_broadside_angle(scene_entry(object)->parts.ai.player_angle, 4096);
    if (scene_entry(object)->parts.type == 20)
    {
        actor_weapon(object)->point[0] = 0;
        actor_weapon(object)->point[1] = 0;
        if (sides & 2 && firing_point_ready(0, actor_weapon(object), time))
        {
            fire_weapon(object, 0, 0, time);
            for (uint32 i = 1; i < 4; ++i)
            {
                actor_weapon(object)->point[0] = i;
                fire_weapon(object, 0, 0, time);
            }
        }
        uint32 result = sides & 1;
        if (result)
        {
            result = firing_point_ready(1, actor_weapon(object), time);
            if (result)
            {
                result = fire_weapon(object, 1, 0, time);
                for (uint32 i = 1; i < 4; ++i)
                {
                    actor_weapon(object)->point[1] = i;
                    result = fire_weapon(object, 1, 0, time);
                }
            }
        }
        return result;
    }
    if (sides & 2)
        advance_firing_point(0, actor_weapon(object), 1, time);
    if (sides & 1)
        advance_firing_point(1, actor_weapon(object), 1, time);
    if (sides & 2 && firing_point_ready(0, actor_weapon(object), time))
        fire_weapon(object, 0, 0, time);
    uint32 result = sides & 1;
    if (result)
    {
        result = firing_point_ready(1, actor_weapon(object), time);
        if (result)
            return fire_weapon(object, 1, 0, time);
    }
    return result;
}

static void set_attack_particles(uint32 enabled)
{
    FUNCTION_MARKER(0x800B5CA4, "GAME.BIN");
    scene_lists.attack_particles = (uint16)enabled;
}

void update_attack_firing_points(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800B006C, "GAME.BIN");
    ACTOR_AI *ai = &scene_entry(object)->parts.ai;
    uint32 counts[2];
    counts[0] = actor_model(object)->point_count[0];
    counts[1] = actor_model(object)->point_count[1];
    for (uint32 side = 0; side < 2; ++side)
    {
        if (!counts[side] && !(scene_entry(object)->parts.action_mode & 16))
            continue;
        advance_firing_point(side, actor_weapon(object), counts[side], time);
        if (!firing_point_ready(side, actor_weapon(object), time))
            continue;
        sint32 angle = (sint16)ai->player_angle;
        uint32 tolerance = scene_entry(object)->parts.angle_parameter;
        if (angle < 0)
            angle = -angle;
        if (angle >= (sint32)tolerance || scene_entry(object)->parts.behavior_flags & 4)
            continue;
        uint32 mode = scene_entry(object)->parts.action_mode & 15, shots;
        switch (mode)
        {
            case 0:
            case 4:
                fire_weapon(object, side, 0, time);
                shots = 1;
                break;
            case 1:
                for (sint32 offset = -8192; offset <= 8192; offset += 2048)
                {
                    fire_weapon(object, side, offset, time);
                }
                shots = 9;
                break;
            case 2:
            {
                sint32 spread = (sint16)((scene_random15() & 255) * 910 / 128 + 910);
                set_attack_particles(0);
                fire_weapon(object, side, spread, time);
                fire_weapon(object, side, spread, time);
                fire_weapon(object, side, -spread, time);
                fire_weapon(object, side, -spread, time);
                set_attack_particles(1);
                fire_weapon(object, side, 0, time);
                shots = 5;
                break;
            }
            case 3:
                scene_random15();
                set_attack_particles(0);
                for (uint32 i = 0; i < 4; ++i)
                {
                    fire_weapon(object, side, 0, time);
                }
                set_attack_particles(1);
                fire_weapon(object, side, 0, time);
                shots = 5;
                break;
            default:
                continue;
        }
        ai->shots = (uint8)(ai->shots + shots);
    }
}

uint32 update_actor_fire(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800AAF14, "GAME.BIN");
    ACTOR_FIRE *fire = &scene_entry(object)->fire;
    if (!fire->pool_charge)
        return 0;
    if ((sint32)fire->next_particle < (sint32)time)
    {
        sint32 size = (sint32)(fire->expires - time) >> 7;
        if (size < 150)
            size = 150;
        spawn_fire_particle(scene_entry(object)->node, size, 4000, time);
        fire->next_particle = time + ((sint32)(20000 - (uint32)((sint32)(fire->expires - time) / 2)) >> 8);
    }
    if ((sint32)fire->next_pickup < (sint32)time)
    {
        require_actor_slot(object)->placement.action = 17;
        spawn_actor_pickup(object, time);
        sound_play_at_node(31, 128, 256, scene_entry(object)->node, time, 0);
        fire->next_pickup = time + 3000;
    }
    if (require_actor_slot(object)->health && damage_actor(object, 150, time))
    {
        begin_ship_sinking(object, time);
        return 1;
    }
    if ((sint32)fire->expires < (sint32)time)
        extinguish_actor(object);
    return 0;
}

uint32 update_actor_aim_angle(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800ABFA8, "GAME.BIN");
    uint32 angle = scene_entry(object)->parts.aim_angle, elapsed = time - scene_entry(object)->last_update;
    actor_measure_target(object, &player_target, time);
    sint32 delta = (sint16)(player_target.angle - angle);
    sint32 step = (sint16)(15 * elapsed), magnitude = delta < 0 ? -delta : delta;
    sint32 change = (uint32)(delta ? delta / magnitude : 1) * (uint32)step;
    if (magnitude >= step)
        scene_entry(object)->parts.aim_angle = (uint16)(scene_entry(object)->parts.aim_angle + change);
    else if (magnitude >= step / 2)
        scene_entry(object)->parts.aim_angle = (uint16)(scene_entry(object)->parts.aim_angle + change / 2);
    else if (magnitude >= step / 4)
        scene_entry(object)->parts.aim_angle = (uint16)(scene_entry(object)->parts.aim_angle + change / 4);
    uint32 child = scene_shape(scene_entry(object)->shape)->child;
    if (!child)
        return 0;
    MATRIX basis;
    if (actor_definition(scene_entry(object)->parts.type, 0) == &actor_definitions[10])
    {
        sint32 absolute = (sint16)scene_entry(object)->parts.aim_angle;
        if (absolute < 0)
            absolute = -absolute;
        basis = heading_basis((uint16)(absolute - 0x4000));
        set_node_basis(scene_shape(scene_shape(scene_entry(object)->shape)->child)->node, &basis);
        invalidate_object_matrix(scene_shape(scene_shape(scene_entry(object)->shape)->child)->node);
        basis = heading_basis((uint16)(0x4000 - absolute));
        set_node_basis(scene_shape(scene_shape(scene_shape(scene_entry(object)->shape)->child)->next)->node, &basis);
        child = scene_shape(scene_shape(scene_entry(object)->shape)->child)->next;
    }
    else
    {
        basis = heading_basis((uint16)(sint16)scene_entry(object)->parts.aim_angle);
        set_node_basis(scene_shape(scene_shape(scene_entry(object)->shape)->child)->node, &basis);
        child = scene_shape(scene_entry(object)->shape)->child;
    }
    return invalidate_object_matrix(scene_shape(child)->node);
}

uint32 fire_actor_weapon_preset(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A9680, "GAME.BIN");
    uint32 node = scene_entry(object)->collision;
    ACTOR_MODEL *data = actor_model(object);
    suspend_collision_shape(node);
    uint8 saved = data->point_count[0];
    data->point_count[0] = 0;
    equip_weapon_preset(actor_weapon(object), 8);
    native_pump();
    advance_firing_point(0, actor_weapon(object), data->point_count[0], time);
    uint32 result = firing_point_ready(0, actor_weapon(object), time);
    if (result)
        result = fire_weapon(object, 0, 0, time);
    data->point_count[0] = saved;
    return result;
}
