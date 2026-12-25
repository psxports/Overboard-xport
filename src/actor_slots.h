#ifndef ACTOR_SLOTS_H
#define ACTOR_SLOTS_H

#include "scene_matrices.h"

enum { ACTOR_SLOT_COUNT = 400 };

typedef struct
{
    uint16 health;
} ACTOR_SLOT;

extern ACTOR_SLOT actor_slots[ACTOR_SLOT_COUNT];
ACTOR_SLOT *actor_slot_at(uint32 index);

typedef struct
{
    uint32 object_serial;
    uint16 next_slot_serial;
    sint16 last_slot;
} ACTOR_SEQUENCE;

typedef struct
{
    uint32 scan_delay, scan_last_slot, trigger_counter;
    uint16 scan_phase, linked_count;
} ACTOR_SCHEDULE;

typedef struct
{
    uint32 horizontal, vertical;
} SPAWN_EXTENTS;

extern SCENE_POSITION boss_home;
uint32 set_boss_home(SCENE_POSITION position);
void restore_boss_position(uint32 time);

extern ACTOR_SCHEDULE actor_schedule;
extern SPAWN_EXTENTS spawn_extents;
uint32 actor_scan_tick(uint32 time, uint32 flags);
uint32 actor_scan_init(void);
uint32 trigger_tick(uint32 time);
uint32 trigger_init(void);

extern ACTOR_SEQUENCE actor_sequence;
uint32 actor_slot_find_free(void);
uint32 actor_slot_create(uint32 descriptor, uint32 owner);
uint32 actor_slot_clear(uint32 record);
uint32 actor_slots_clear(void);

#endif
