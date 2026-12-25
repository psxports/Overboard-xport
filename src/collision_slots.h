#ifndef COLLISION_SLOTS_H
#define COLLISION_SLOTS_H

#include "xport.h"

enum { LEVEL_COLLISION_SLOTS = 80 };

typedef struct
{
    uint32 capacity, available;
    sint32 highest;
} COLLISION_SLOTS;

extern COLLISION_SLOTS collision_slots;

uint32 initialize_collision_slots(uint32 capacity);
uint32 release_collision_slots(void);
uint32 reserve_collision_slot(void);
uint32 free_collision_slot(uint32 index);

#endif
