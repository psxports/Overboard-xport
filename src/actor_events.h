#ifndef ACTOR_EVENTS_H
#define ACTOR_EVENTS_H

#include "xport.h"
#include "actor_slots.h"
#include "actors.h"

uint32 queue_scene_event(uint32 object, uint32 context, uint32 due);
void schedule_actor_events(uint32 object, uint32 context, ACTOR_PLACEMENT *record);
uint32 schedule_default_actor_event(uint32 object, uint32 value, uint32 context);
SCENE_ENTRY *register_scene_entry(uint32 object, uint32 data, SCENE_DESTRUCTOR destroy, uint32 context);

#endif
