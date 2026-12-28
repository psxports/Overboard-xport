#ifndef PROJECTILE_SETUP_H
#define PROJECTILE_SETUP_H

#include "xport.h"
#include "actors.h"
#include "collision_slots.h"

uint32 create_projectile_projection(uint32 owner, const PROJECTILE_LAUNCH *motion, uint32 time);
uint32 create_depth_charge(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 create_weapon_10_projectile(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 create_flame(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 create_lightning(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 create_mine(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 create_weapon_12_projectile(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 create_oil_slick(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 create_rocket(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 create_weapon_11_projectile(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 create_plasma(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 create_torpedo(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 destroy_projectile(uint32 object);
uint32 create_cannonball(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);
uint32 init_projectile(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time, PROJECTILE_SETUP setup);

uint32 contact_lightning(uint32 object, CONTACT_EVENT *contact, uint32 time);
uint32 contact_burst(uint32 object, CONTACT_EVENT *contact, uint32 time);
uint32 contact_torpedo(uint32 object, CONTACT_EVENT *contact, uint32 time);
uint32 contact_weapon_10(uint32 object, CONTACT_EVENT *contact, uint32 time);
uint32 contact_oil_slick(uint32 object, CONTACT_EVENT *contact, uint32 time);
uint32 contact_cannonball(uint32 object, CONTACT_EVENT *contact, uint32 time);
uint32 contact_mine(uint32 object, CONTACT_EVENT *contact, uint32 time);

#endif
