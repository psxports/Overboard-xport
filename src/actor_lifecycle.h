#ifndef ACTOR_LIFECYCLE_H
#define ACTOR_LIFECYCLE_H

#include "xport.h"
#include "actors.h"
#include "actor_slots.h"
#include "weapons.h"

void destroy_scene_entries(void);
uint32 actor_activate_last(uint32 time);
uint32 release_actor_group_and_health_bar(uint32 object);

void register_actor_parts(uint32 object, uint32 context, const ACTOR_PLACEMENT *initial, const ACTOR_PARTS *parts);
SCENE_ENTRY *scene_entry(uint32 object);
const ACTOR_PLACEMENT *initial_actor_placement(uint32 object);
PROJECTILE *projectile_state(uint32 object);
ACTOR_SLOT *projectile_shooter(uint32 object);
ACTOR_WEAPON *actor_weapon(uint32 object);
ACTOR_MODEL *actor_model(uint32 object);
uint32 actor_storage_size(uint32 flags);
void reset_scene_entries(void);

void stop_node_rotation(NODE_ROTATION *rotation);
void reset_node_rotations(void);
void release_node_rotations(SCENE_ENTRY *entry);
uint32 release_actor_slot(uint32 slot);
uint32 destroy_actor_and_slot(uint32 object);
uint32 stop_actor_parts(uint32 object);

void update_actor_sounds(uint32 time);

#endif
