#include <stdlib.h>
#include <string.h>

#include "actor_events.h"
#include "game_camera.h"
#include "heap_blocks.h"
#include "weapons.h"
#include "native_heap.h"
#include "scene_matrices.h"
#include "fixed_angles.h"
#include "actor_slots.h"
#include "collision_slots.h"
#include "texture.h"
#include "frame.h"
#include "world_grid.h"
#include "results.h"
#include "session.h"
#include "sound.h"
#include "native_cd_toc.h"
#include "native_runtime.h"
#include "game_clock.h"
#include "xport.h"
#include "psx.h"
#include "actors.h"
#include "sprite_packets.h"
#include "actor_definitions.h"
#include "actor_models.h"
#include "actor_lifecycle.h"
#include "actor_motion.h"
#include "emplacement.h"
#include "collectibles.h"
#include "projectile_motion.h"

uint32 queue_scene_event(uint32 object, uint32 context, uint32 due)
{
    FUNCTION_MARKER(0x800BCB90, "GAME.BIN");
    scene_entry(object)->event.context = context;
    scene_entry(object)->event.due = due;
    return enqueue_event(&scene_entry(object)->event);
}

void schedule_actor_events(uint32 object, uint32 context, ACTOR_PLACEMENT *record)
{
    FUNCTION_MARKER(0x800BFC18, "GAME.BIN");
    uint32 counter = actor_schedule.event_offset;
    uint32 resource = scene_entry(object)->parts.type;
    actor_schedule.event_offset = counter + 20;
    uint32 (*schedule)(uint32, uint32, uint32) = schedule_default_actor_event;
    sint32 divisor;
    switch (resource)
    {
        case 15u:
        case 16u:
        case 68u:
        case 76u:
        case 235u:
        case 239u:
        case 248u:
        case 249u:
            return;
        case 33u:
            schedule_actor_33(object, 0, context + (sint32)actor_schedule.event_offset % 250 + 5);
            native_pump();
            return;
        case 49u:
        case 51u:
        case 53u:
        case 55u:
        case 57u:
        case 59u:
        case 61u:
        case 63u:
        case 65u:
        case 67u:
        case 69u:
        case 71u:
        case 73u:
            schedule_emplacement_decay(object, 0, context + (sint32)actor_schedule.event_offset % 500 + 5);
            native_pump();
            return;
        case 149u:
        case 153u:
            position_actor_attachment(object, record, context, resource == 149 ? 3350 : 3400);
            return;
        case 159u:
        {
            uint32 index = scene_entry(object)->parts.children[0].index;
            uint32 node = *child_slot_at(index);
            uint32 sound = sound_play_at_node(230, 112, 128, scene_entry(node)->node, context, 1);
            native_pump();
            scene_entry(node)->parts.voice = (sint16)sound;
            schedule_default_actor_event(object, 0, context + 100);
            native_pump();
            return;
        }
        case 229u:
        case 230u:
            if ((sint32)record->position.y <= 0)
                return;
            divisor = scene_entry(object)->parts.update_period;
            break;
        case 20u:
        case 21u:
        case 22u:
        case 23u:
        case 24u:
        case 25u:
        case 26u:
        case 27u:
        case 28u:
        case 29u:
        case 30u:
        case 31u:
            select_ship_models(object);
            native_pump();
            divisor = scene_entry(object)->parts.update_period;
            break;
        case 164u:
            divisor = scene_entry(object)->parts.update_period;
            schedule = schedule_weapon_10_emitter;
            break;
        case 167u:
            divisor = scene_entry(object)->parts.update_period;
            schedule = schedule_pickup_emitter;
            break;
        default:
            divisor = scene_entry(object)->parts.update_period;
            if (divisor == 0)
                return;
            break;
    }
    counter = actor_schedule.event_offset;
    if (divisor == 0)
        xport_mips_break(7);
    if (divisor == -1 && counter == 0x80000000)
        xport_mips_break(6);
    schedule(object, 0u, context + (sint32)counter % divisor + 5u);
    native_pump();
}

uint32 schedule_default_actor_event(uint32 object, uint32 value, uint32 context)
{
    FUNCTION_MARKER(0x800C0744, "GAME.BIN");
    const ACTOR_DEFINITION *details = actor_definition(scene_entry(object)->parts.type, 0);
    uint32 result = 0x800C377C + (uint32)(details - actor_definitions) * 40u;
    EVENT_HANDLER properties = details->event_handler;
    if (properties)
    {
        result = (scene_entry(object)->event.link != NULL);
        if (result == 0)
        {
            scene_entry(object)->event.handler = properties;
            scene_entry(object)->event.context = value;
            scene_entry(object)->event.due = context;
            result = enqueue_event(&scene_entry(object)->event);
            native_pump();
        }
    }
    return result;
}

SCENE_ENTRY *register_scene_entry(uint32 object, uint32 data, SCENE_DESTRUCTOR destroy, uint32 context)
{
    FUNCTION_MARKER(0x80095528, "GAME.BIN");
    SCENE_ENTRY *entry = calloc(1, sizeof(*entry));
    if (!entry)
        abort();
    entry->object = object;
    entry->destroy = destroy;
    if (scene_lists.last_object)
        scene_lists.last_object->next = entry;
    else
        scene_lists.first_object = entry;
    scene_lists.last_object = entry;
    scene_object(object)->entry = entry;
    entry->scene_data = data;
    entry->last_update = context;
    init_scene_event(&entry->event, object);
    native_pump();
    return entry;
}

static SCENE_EVENT *first_event;

void init_scene_event(SCENE_EVENT *event, uint32 owner)
{
    FUNCTION_MARKER(0x80043BAC, "SLES_008.65");
    *event = (SCENE_EVENT){.owner = owner};
}

SCENE_EVENT *allocate_event_record(uint32 owner)
{
    FUNCTION_MARKER(0x80043B68, "SLES_008.65");
    uint32 charge = allocate_pool_object(40);
    SCENE_EVENT *event = malloc(sizeof(*event));
    if (!event)
        abort();
    init_scene_event(event, owner);
    event->pool_charge = charge;
    native_pump();
    return event;
}

static void insert_event(SCENE_EVENT *event)
{
    FUNCTION_MARKER(0x800439BC, "SLES_008.65");
    SCENE_EVENT **link = &first_event;
    while (*link)
    {
        SCENE_EVENT *current = *link;
        if ((sint32)current->due > (sint32)event->due)
            break;
        if (current->due == event->due && current->priority < event->priority)
            break;
        link = &current->next;
    }
    event->next = *link;
    if (event->next)
        event->next->link = &event->next;
    event->link = link;
    *link = event;
}

uint32 enqueue_event(SCENE_EVENT *event)
{
    FUNCTION_MARKER(0x80045EF4, "SLES_008.65");
    if (event->link)
        native_missing(0x80045EF4, 0, event->owner);
    insert_event(event);
    return event->pool_charge ? 1 : 2;
}

static void unlink_event(SCENE_EVENT *event)
{
    FUNCTION_MARKER(0x80043C94, "SLES_008.65");
    *event->link = event->next;
    if (event->next)
        event->next->link = event->link;
    event->link = NULL;
    event->next = NULL;
}

void reset_scene_event(SCENE_EVENT *event)
{
    FUNCTION_MARKER(0x80043C18, "SLES_008.65");
    if (event->link)
        unlink_event(event);
    *event = (SCENE_EVENT){0};
}

static uint32 free_input_event(SCENE_EVENT *event)
{
    FUNCTION_MARKER(0x80043C6C, "SLES_008.65");
    uint32 charge = event->pool_charge;
    reset_scene_event(event);
    free(event);
    return release_pool_object(charge);
}

uint32 cancel_event(SCENE_EVENT *event)
{
    FUNCTION_MARKER(0x80045F20, "SLES_008.65");
    if (!event->link)
        return 0;
    unlink_event(event);
    return event->pool_charge ? free_input_event(event) : 1;
}

void invalidate_owner_events(uint32 owner)
{
    FUNCTION_MARKER(0x80043D78, "SLES_008.65");
    for (SCENE_EVENT *event = first_event; event; event = event->next)
    {
        if (event->owner == owner)
            event->owner = 0;
    }
}

void clear_event_queue(void)
{
    FUNCTION_MARKER(0x80045E98, "SLES_008.65");
    while (first_event)
    {
        cancel_event(first_event);
    }
}

void initialize_event_queue(void)
{
    FUNCTION_MARKER(0x80045D44, "SLES_008.65");
    clear_event_queue();
    event_time_ms = 0;
}

void dispatch_due_events(uint32 time)
{
    FUNCTION_MARKER(0x80045D70, "SLES_008.65");
    while (first_event)
    {
        SCENE_EVENT *event = first_event;
        uint32 owner = event->owner;
        uint32 due = event->due;
        EVENT_HANDLER handler = event->handler;
        if (owner && ((sint32)time < (sint32)due || !handler))
            break;
        uint32 context = event->context;
        unlink_event(event);
        if (event->pool_charge)
        {
            free_input_event(event);
            native_pump();
        }
        if (!owner)
            continue;
        event_time_ms = due;
        handler(owner, context, due);
        native_pump();
    }
    event_time_ms = time;
}
