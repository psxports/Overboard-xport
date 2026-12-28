#ifndef DESTRUCTION_EFFECTS_H
#define DESTRUCTION_EFFECTS_H

#include "xport.h"
#include "actors.h"

uint32 create_debris(uint32 owner, PROJECTILE_LAUNCH *motion, uint32 parent, uint32 time);
uint32 spawn_actor_180_and_fragments(uint32 object, uint32 time);
uint32 spawn_destruction_actor(uint32 object, uint32 time);
uint32 spawn_randomized_actor_pair(uint32 object, uint32 reference, uint32 time);

uint32 init_flame(uint32 object, uint32 owner, PROJECTILE_LAUNCH *motion, uint32 time);

#endif
