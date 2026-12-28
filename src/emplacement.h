#ifndef EMPLACEMENT_H
#define EMPLACEMENT_H

#include "xport.h"
#include "actors.h"

uint32 schedule_emplacement_decay(uint32 object, uint32 context, uint32 time);
uint32 tick_emplacement(uint32 object, uint32 unused, uint32 time);
uint32 create_turret_model(uint32 object, const ACTOR_MODEL *descriptor, uint32 mode, uint32 time);
uint32 destroy_emplacement(uint32 object, uint32 time);

#endif
