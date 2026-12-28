#ifndef SCENE_EVENTS_H
#define SCENE_EVENTS_H

#include "xport.h"

typedef uint32 (*EVENT_HANDLER)(uint32 owner, uint32 context, uint32 time);

typedef struct SCENE_EVENT
{
    struct SCENE_EVENT *next, **link;
    EVENT_HANDLER handler;
    uint32 owner, context, due, pool_charge;
    sint32 priority;
} SCENE_EVENT;

void initialize_event_queue(void);
void clear_event_queue(void);
void dispatch_due_events(uint32 time);
void invalidate_owner_events(uint32 owner);
void init_scene_event(SCENE_EVENT *event, uint32 owner);
void reset_scene_event(SCENE_EVENT *event);
SCENE_EVENT *allocate_event_record(uint32 owner);
uint32 enqueue_event(SCENE_EVENT *event);
uint32 cancel_event(SCENE_EVENT *event);

#endif
