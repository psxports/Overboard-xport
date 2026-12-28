#ifndef ACTOR_DAMAGE_H
#define ACTOR_DAMAGE_H

#include "xport.h"

uint32 damage_actor(uint32 object, uint32 rate, uint32 time);
uint32 clear_actor_health_and_collision(uint32 object, uint32 time);
uint32 set_sunken_ship_model(uint32 object);
void extinguish_actor(uint32 object);
uint32 projectile_damage(uint32 object, uint32 source);
uint32 begin_ship_sinking(uint32 object, uint32 time);
void ignite_actor(uint32 object, uint32 time);

#endif
