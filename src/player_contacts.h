#ifndef PLAYER_CONTACTS_H
#define PLAYER_CONTACTS_H

#include "xport.h"
#include "collision_slots.h"

uint32 contact_type_161(uint32 owner, CONTACT_EVENT *record, uint32 time);
uint32 resolve_heading_contact(uint32 object, uint32 time);
uint32 contact_player(uint32 object, CONTACT_EVENT *record, uint32 time);

#endif
