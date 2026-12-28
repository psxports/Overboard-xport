#ifndef ACTOR_CONTACTS_H
#define ACTOR_CONTACTS_H

#include "xport.h"
#include "collision_slots.h"

void set_collision_cube(COLLISION_SETUP *setup, uint32 value);
uint32 contact_type_159(uint32 object, CONTACT_EVENT *reference, uint32 time);
uint32 ship_terrain_contact(uint32 object, const TERRAIN_CONTACT *contact, uint32 time);
uint32 contact_type_242(uint32 object, CONTACT_EVENT *reference, uint32 time);
uint32 start_player_collision_window(uint32 object, uint32 time);
uint32 capture_contact(uint32 object, uint32 kind);
uint32 contact_type_175(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 contact_type_241(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 attenuate_strength_by_distance(uint32 first, uint32 second, uint32 radius, uint32 strength);
uint32 bounce_terrain_contact(uint32 object, const TERRAIN_CONTACT *contact, uint32 time);
uint32 contact_type_2(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 contact_type_40(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 contact_type_239(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 contact_type_162(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 contact_type_15(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 contact_type_157(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 contact_type_3(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 contact_type_36(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 contact_type_41(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 contact_type_33(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 contact_type_37(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 contact_child_159(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 contact_type_32(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 contact_child_36(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 contact_type_39(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 contact_type_13(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 contact_type_6(uint32 object, CONTACT_EVENT *record, uint32 time);
uint32 contact_child_33(uint32 object, CONTACT_EVENT *record, uint32 time);

#endif
