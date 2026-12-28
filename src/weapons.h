#ifndef OVERBOARD_WEAPONS_H
#define OVERBOARD_WEAPONS_H

#include "xport.h"
#include "actor_slots.h"

enum
{
    PLAYER_WEAPONS = 8,
    WEAPON_TYPES = 13,
    WEAPON_LEVELS = 5,
    AMMO_TYPES = 5
};

typedef struct
{
    uint8 owned[WEAPON_TYPES], level[WEAPON_TYPES], flash[PLAYER_WEAPONS], selection;
    uint16 ammo[AMMO_TYPES], angle, target, speed;
    uint32 reload[2];
} PLAYER_INVENTORY;

typedef struct
{
    sint16 projectile[4];
    sint16 cost, interval, magnitude;
} WEAPON_LEVEL;

enum
{
    FIRING_POINTS = 12
};

typedef struct
{
    uint32 deadline[2][FIRING_POINTS], advance_at[2];
    sint16 cooldown[2], advance_delay[2];
    uint8 point[2], timing, type, ammo;
    uint16 charge;
    WEAPON_LEVEL level;
} ACTOR_WEAPON;

uint32 firing_point_index(const ACTOR_WEAPON *weapon, uint32 side);

typedef struct
{
    uint8 mode, ammo;
    sint8 icon_x, icon_y;
    uint32 pickup;
    WEAPON_LEVEL levels[WEAPON_LEVELS];
} WEAPON_DEFINITION;

typedef struct
{
    uint16 angle;
    uint8 next, previous;
    uint32 fallback, icon;
    sint16 arena_x, arena_y;
} WEAPON_SELECTOR;

typedef struct
{
    uint32 pickup;
    sint32 limit;
} AMMO_DEFINITION;

extern const WEAPON_DEFINITION weapons[WEAPON_TYPES];
extern const WEAPON_SELECTOR weapon_selector[PLAYER_WEAPONS];
extern const AMMO_DEFINITION ammo_types[AMMO_TYPES];
extern const sint16 weapon_level_dots[WEAPON_LEVELS][2];

uint32 equip_weapon_level(ACTOR_WEAPON *weapon, uint32 type, uint32 variant);
uint32 equip_weapon_preset(ACTOR_WEAPON *weapon, uint32 kind);
uint32 initialize_actor_weapons(uint32 object, ACTOR_PLACEMENT *record, uint32 context);

uint32 advance_firing_point(uint32 slot, ACTOR_WEAPON *weapon, uint32 count, uint32 time);
uint32 firing_point_ready(uint32 slot, const ACTOR_WEAPON *weapon, uint32 time);
uint32 fire_weapon(uint32 object, uint32 slot, uint32 angle, uint32 time);

uint32 update_broadside_weapons(uint32 object, uint32 time);
uint32 fire_broadside(uint32 object, uint32 time);
void update_attack_firing_points(uint32 object, uint32 time);
uint32 update_actor_fire(uint32 object, uint32 time);
uint32 update_actor_aim_angle(uint32 object, uint32 time);
uint32 fire_actor_weapon_preset(uint32 object, uint32 time);

#endif
