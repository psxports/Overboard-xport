#ifndef ACTOR_SLOTS_H
#define ACTOR_SLOTS_H

#include "scene_matrices.h"
#include "xport.h"

enum
{
    ACTOR_SLOT_COUNT = 400,
    CHILD_SLOT_COUNT = 32
};

typedef struct
{
    SCENE_POSITION position;
    uint32 type;
    uint16 heading, mode, parameter, group;
    uint8 flags, selector, action, trigger;
} ACTOR_PLACEMENT;

typedef struct
{
    uint32 speed, resume_time, steer_time;
    uint16 angle;
} ACTOR_HEADING;

extern const ACTOR_HEADING *grid_heading;
ACTOR_HEADING *actor_heading(uint32 object);

typedef struct ACTOR_SLOT
{
    struct ACTOR_SLOT *group_next, *next_active;
    ACTOR_PLACEMENT original, placement;
    uint32 type, object;
    uint32 saved_state, created_time;
    uint32 saved_x, saved_z;
    uint16 health, serial, placement_index;
    uint8 activity, respawn_flags;
} ACTOR_SLOT;

enum
{
    ACTOR_GROUP_COUNT = 103
};

extern ACTOR_SLOT *actor_groups[ACTOR_GROUP_COUNT];
extern uint32 suppress_group_triggers;
void append_group_actor(uint32 group, ACTOR_SLOT *actor);
void unlink_group_actor(ACTOR_SLOT *actor);
uint32 reset_actor_groups(void);
uint32 clear_grouped_actors(void);
uint32 spawn_actor_group(uint32 group);

extern ACTOR_SLOT actor_slots[ACTOR_SLOT_COUNT];
ACTOR_SLOT *actor_slot_at(uint32 index);
ACTOR_SLOT *require_actor_slot(uint32 object);
sint32 actor_slot_index(uint32 object);

typedef struct
{
    uint32 object_serial;
    uint16 next_slot_serial;
    sint16 last_slot;
} ACTOR_SEQUENCE;

typedef struct
{
    const struct ACTOR_MODEL *model;
    SCENE_NODE node;
    uint32 speed;
    uint16 heading, serial;
    uint8 kind;
} CONTACT_MOTION;

typedef struct
{
    ACTOR_SLOT *first_active;
    ACTOR_PLACEMENT actor_41_spawn, shared_spawn;
    struct NODE_ROTATION *rotation_head;
    uint32 boss, rotation_time;
    uint32 event_offset, contact_sequence;
    CONTACT_MOTION contacts[2];
    uint32 children[CHILD_SLOT_COUNT];
    uint32 scan_delay, scan_last_slot, trigger_counter;
    uint16 scan_phase, linked_count;
    uint8 child_count, child_indices[2];
} ACTOR_SCHEDULE;

typedef struct
{
    uint32 horizontal, vertical;
} SPAWN_EXTENTS;

extern ACTOR_PLACEMENT player_spawn;
extern SCENE_POSITION boss_home;
uint32 set_boss_home(SCENE_POSITION position);
void restore_boss_position(uint32 time);

extern uint32 scene_object_root;
extern ACTOR_SCHEDULE actor_schedule;
uint32 *child_slot_at(uint32 index);
uint32 allocate_child_index(void);
void create_actor_children(uint32 owner, ACTOR_PLACEMENT *original, ACTOR_PLACEMENT *output, uint32 count, uint32 time);
uint32 bind_actor_children(uint32 object, uint32 count);
uint32 actor_list_eligible(const ACTOR_SLOT *actor);
uint32 link_active_actor(ACTOR_SLOT *actor);
uint32 unlink_active_actor(ACTOR_SLOT *actor);
extern SPAWN_EXTENTS spawn_extents;
uint32 actor_scan_tick(uint32 time, uint32 flags);
uint32 actor_scan_init(void);
void remember_actor_target(uint32 object, uint32 target, uint32 time);
uint32 trigger_tick(uint32 time);
uint32 trigger_init(void);

extern ACTOR_SEQUENCE actor_sequence;
uint32 actor_slot_find_free(void);
uint32 actor_slot_create(const ACTOR_PLACEMENT *descriptor, uint32 created_time);
uint32 actor_slot_clear(uint32 slot);
uint32 actor_slots_clear(void);
uint32 activate_actor_slot(uint32 slot, uint32 time);
uint32 deactivate_actor_slot(uint32 slot, uint32 time);
uint32 activate_nearby_actor(uint32 time, uint32 distance, uint32 slot, uint32 threshold);
uint32 deactivate_distant_actor(uint32 time, uint32 distance, uint32 slot, uint32 threshold);

void initialize_map_actors(void);
uint32 spawn_map_selection(uint32 selector);
uint32 actor_spawn(ACTOR_PLACEMENT *record);

#endif
