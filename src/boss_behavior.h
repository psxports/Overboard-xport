#ifndef BOSS_BEHAVIOR_H
#define BOSS_BEHAVIOR_H

#include "xport.h"
#include "collision_slots.h"

uint32 tick_actor_37(uint32 object, uint32 context, uint32 time);
uint32 tick_actor_41(uint32 object, uint32 context, uint32 time);
uint32 tick_paired_actor_rotation(uint32 object, uint32 context, uint32 time);
uint32 queue_actor_33_motion(uint32 object, uint32 time);
uint32 tick_actor_36(uint32 object, uint32 context, uint32 time);
uint32 spawn_actor_36_effect(uint32 object, uint32 time);
uint32 fire_actor_41_pair(uint32 object, uint32 time);
uint32 aim_actor_36_at_target(uint32 object, uint32 time, uint32 target_v0);

void boss_turrets_reset(void);
uint32 boss_turrets_alive(void);
uint32 boss_turrets_init(uint32 unused, uint32 object, uint32 time);
uint32 boss_turrets_tick(uint32 object, uint32 context, uint32 time);
uint32 contact_turret(uint32 object, CONTACT_EVENT *event, uint32 time);
uint32 boss_turrets_fire(uint32 object, uint32 side, uint32 angle, uint32 time);

uint32 release_turret_shapes(void);

#endif
