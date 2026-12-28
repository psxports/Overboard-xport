#ifndef CONTACT_RESPONSE_H
#define CONTACT_RESPONSE_H

#include "xport.h"
#include "actor_slots.h"
#include "collision_slots.h"

uint32 update_ground_collision_time(uint32 object);
uint32 update_terrain_plane_time(uint32 object, uint32 time);
uint32 release_terrain_collider(uint32 collider);
void decode_terrain_normal(uint32 mask, sint16 normal[3]);
sint32 set_terrain_collision_enabled(uint32 collider, sint32 enabled);

uint32 rebound_player(uint32 object, uint32 contact_xy, uint32 contact_z, uint32 time, uint32 minimum);
uint32 player_terrain_contact(uint32 object, const TERRAIN_CONTACT *contact, uint32 time);
ACTOR_PLACEMENT *actor_placement(uint32 object);
uint32 contact_type_160(uint32 object, CONTACT_EVENT *contact, uint32 time);

uint32 apply_directional_force(uint32 object);
uint32 resolve_velocity_contact(uint32 object, uint32 time);
uint32 contact_type_224(uint32 object, CONTACT_EVENT *record, uint32 time);

#endif
