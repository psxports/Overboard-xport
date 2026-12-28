#ifndef ACTOR_SETUP_H
#define ACTOR_SETUP_H

#include "xport.h"
#include "actor_slots.h"
#include "actors.h"
#include "collision_slots.h"

void apply_collision_preset(uint32 object, COLLISION_SETUP *attributes, const COLLISION_PRESET *preset);
uint32 setup_actor_collision(uint32 object, uint32 context, ACTOR_PLACEMENT *record);
NODE_ROTATION *start_node_rotation(NODE_ROTATION **owner, uint32 node, uint32 rate_x, uint32 rate_y, uint32 rate_z);
void copy_actor_placement(ACTOR_PLACEMENT *destination, const ACTOR_PLACEMENT *source);
uint32 create_actor(uint32 owner, ACTOR_PLACEMENT *record, uint32 context);
uint32 actor_base_health(uint32 resource);
uint32 actor_activation_flags(uint32 resource);
void set_collision_extents(COLLISION_SETUP *setup, uint32 value, uint32 middle);

#endif
