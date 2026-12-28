#ifndef COLLECTIBLES_H
#define COLLECTIBLES_H

#include "xport.h"
#include "collision_slots.h"

uint32 tick_map_collectible(uint32 object, uint32 context, uint32 time);
uint32 schedule_pickup_emitter(uint32 object, uint32 first, uint32 second);
uint32 schedule_treasure(uint32 object, uint32 first, uint32 second);
uint32 sink_actor_before_pickup(uint32 object, uint32 time);
uint32 contact_map_collectible(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 spawn_pickup_flash(uint32 node, uint32 time);
uint32 spawn_actor_pickup(uint32 object, uint32 time);
uint32 contact_pickup(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 spawn_random_actor_237(void);
uint32 apply_pickup(uint32 object, uint32 target, uint32 time);
uint32 tick_pickup(uint32 object, uint32 context, uint32 time);
uint32 refresh_level_treasure(void);

#endif
