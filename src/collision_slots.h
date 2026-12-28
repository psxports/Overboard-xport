#ifndef COLLISION_SLOTS_H
#define COLLISION_SLOTS_H

#include "xport.h"
#include "scene_events.h"
#include "world_grid.h"

typedef struct
{
    uint32 minimum[3], maximum[3];
} COLLISION_BOX;

sint32 query_world_box(const COLLISION_BOX *box, uint32 categories, uint32 time);
sint32 query_shape_contacts(uint32 shape, uint32 categories, uint32 time);

typedef struct
{
    uint32 radius[3], offset[3], interval;
} TERRAIN_PRESET;

typedef struct NODE_OBSERVER
{
    struct NODE_OBSERVER *next;
    const uint32 *handle;
    uint32 node;
    uint32 (*notify)(uint32 handle, uint32 time);
} NODE_OBSERVER;

void attach_node_observer(NODE_OBSERVER *observer);
void detach_node_observer(NODE_OBSERVER *observer);
void clear_node_observers(uint32 node);
void notify_node_observers(uint32 node);
uint32 on_terrain_node_change(uint32 handle, uint32 time);

typedef struct TERRAIN_COLLIDER TERRAIN_COLLIDER;

typedef struct
{
    TERRAIN_COLLIDER *collider;
    uint32 kind;
    sint16 normal[3];
} TERRAIN_CONTACT;

typedef uint32 (*TERRAIN_HANDLER)(uint32 object, const TERRAIN_CONTACT *contact, uint32 time);

struct TERRAIN_COLLIDER
{
    TERRAIN_COLLIDER *next;
    NODE_OBSERVER observer;
    SCENE_EVENT event;
    TERRAIN_HANDLER callback;
    GRID_CURSOR cursor;
    uint32 handle, owner, last_contact;
    uint32 radius[3], offset[3], interval, flags;
    uint32 refresh_time, hit_time, plane_time, kind;
    uint32 hit[3], plane[3], plane_offset;
    sint16 normal[3];
};

TERRAIN_COLLIDER *terrain_collider(uint32 handle);
void reset_terrain_colliders(void);
void remove_terrain_collider(uint32 handle);

typedef struct
{
    TERRAIN_PRESET bounds;
    uint32 node_id;
    TERRAIN_HANDLER callback;
} TERRAIN_SETUP;

extern const TERRAIN_PRESET terrain_bounce, terrain_player, terrain_ship, terrain_landing;
uint32 create_terrain_collider(uint32 owner, const TERRAIN_SETUP *setup, uint32 time);
void init_terrain_collider(uint32 collider, uint32 owner, const TERRAIN_SETUP *setup, uint32 time);
void apply_terrain_preset(uint32 object, TERRAIN_SETUP *setup, const TERRAIN_PRESET *preset);
uint32 create_landing_collider(uint32 object, TERRAIN_SETUP *setup, uint32 time);

enum
{
    LEVEL_COLLISION_SLOTS = 80
};

typedef struct CONTACT_EVENT CONTACT_EVENT;
typedef uint32 (*CONTACT_HANDLER)(uint32 owner, CONTACT_EVENT *event, uint32 time);

struct CONTACT_EVENT
{
    CONTACT_EVENT *next;
    uint16 other_serial;
    uint32 processed, shape, time;
    sint16 normal[3];
    uint32 kind, flags, gap[3], part, other_shape, other_owner;
};

extern CONTACT_HANDLER child_contact_handler;
uint32 forward_contact(CONTACT_EVENT *event);
uint32 notify_contact(uint32 first, uint32 second, uint32 time, uint32 kind);

typedef struct
{
    uint32 flags, time;
} CONTACT_PAIR;

typedef struct
{
    sint32 time, index;
} CONTACT_CHOICE;

typedef struct
{
    uint32 lower_count, upper_count;
    CONTACT_CHOICE flagged, unflagged;
} CONTACT_SCHEDULE;

typedef struct
{
    NODE_OBSERVER observer;
    SCENE_EVENT event;
    uint32 handle, suspended;
    uint32 radius[3], offset[3];
    sint32 bound[3], peak[3], expiry[3];
    uint32 category, masks[8], combined;
    sint32 parameter;
    uint32 owner, part, contact_flags, last_time, repeats;
    CONTACT_HANDLER callback;
    CONTACT_SCHEDULE schedule;
} COLLISION_SHAPE;

COLLISION_SHAPE *collision_shape(uint32 handle);

typedef struct
{
    COLLISION_SHAPE shapes[LEVEL_COLLISION_SLOTS];
    CONTACT_PAIR pairs[LEVEL_COLLISION_SLOTS * (LEVEL_COLLISION_SLOTS - 1) / 2];
    uint32 capacity, available;
    sint32 highest;
} COLLISION_SLOTS;

typedef struct
{
    uint32 identifier, node_id;
    uint32 radius[3], offset[3];
    uint32 parameter, category, masks[8];
    uint32 owner, part;
    CONTACT_HANDLER callback;
} COLLISION_SETUP;

uint32 create_collision_shape(uint32 owner, const COLLISION_SETUP *setup, uint32 time);

extern COLLISION_SLOTS collision_slots;

uint32 initialize_collision_slots(uint32 capacity);
void release_collision_slots(void);
uint32 reserve_collision_slot(void);
uint32 free_collision_slot(uint32 index);

sint32 release_collision_shape(uint32 shape);
uint32 enable_contact_pair(uint32 first, uint32 second, uint32 time);
sint32 disable_contact_pair(uint32 first, uint32 second);
uint32 process_collision_event(uint32 shape, uint32 context, uint32 due);
uint32 update_shape_motion(uint32 object, uint32 time);
uint32 suspend_collision_shape(uint32 shape);
uint32 resume_collision_shape(uint32 shape, uint32 time);
#endif
