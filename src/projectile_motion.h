#ifndef PROJECTILE_MOTION_H
#define PROJECTILE_MOTION_H

#include "xport.h"
#include "actors.h"
#include "collision_slots.h"

uint32 init_weapon_10_projectile(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 init_lightning(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 init_mine(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 init_weapon_12_projectile(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 init_oil_slick(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 init_rocket(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 init_weapon_11_projectile(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 init_plasma(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 init_torpedo(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 tick_explosive_barrel(uint32 object, uint32 context, uint32 time);
uint32 schedule_weapon_10_emitter(uint32 object, uint32 first, uint32 second);
uint32 projectile_terrain_contact(uint32 object, const TERRAIN_CONTACT *contact, uint32 time);
uint32 tick_projectile_gravity(uint32 object, uint32 unused, uint32 time);

#endif
