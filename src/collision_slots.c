#include "collision_slots.h"
#include "native_heap.h"
#include "scene_matrices.h"
#include "native_runtime.h"
#include "actors.h"
#include "heap_blocks.h"
#include "xport.h"
#include "sprite_packets.h"
#include "psx.h"
#include "actor_lifecycle.h"

COLLISION_SLOTS collision_slots;
static NODE_OBSERVER *node_observers;

void attach_node_observer(NODE_OBSERVER *observer)
{
    FUNCTION_MARKER(0x800451E4, "SLES_008.65");
    NODE_OBSERVER **link = &node_observers;
    while (*link)
    {
        if (*link == observer)
            native_missing(0x800451E4, 0, observer->node);
        link = &(*link)->next;
    }
    observer->next = NULL;
    *link = observer;
}

void detach_node_observer(NODE_OBSERVER *observer)
{
    FUNCTION_MARKER(0x80045284, "SLES_008.65");
    NODE_OBSERVER **link = &node_observers;
    while (*link && *link != observer)
    {
        link = &(*link)->next;
    }
    if (*link)
        *link = observer->next;
    observer->next = NULL;
}

void clear_node_observers(uint32 node)
{
    NODE_OBSERVER **link = &node_observers;
    while (*link)
    {
        NODE_OBSERVER *observer = *link;
        if (observer->node == node)
        {
            *link = observer->next;
            observer->next = NULL;
        }
        else
            link = &observer->next;
    }
}

void notify_node_observers(uint32 node)
{
    FUNCTION_MARKER(0x80045204, "SLES_008.65");
    for (NODE_OBSERVER *observer = node_observers; observer; observer = observer->next)
    {
        if (observer->node != node)
            continue;
        observer->notify(*observer->handle, scene_node(node)->time);
        native_pump();
    }
}

static uint32 init_collision_shape(uint32 shape, uint32 owner, const COLLISION_SETUP *setup, uint32 time);
static CONTACT_PAIR *contact_pair_at(uint32 major, uint32 minor);
static void classify_contact_pair(uint32 first, uint32 second, CONTACT_PAIR *pair, uint32 time);
static uint32 update_contact_schedule(uint32 first, uint32 second, const CONTACT_PAIR *pair, uint32 previous_flags);
static void trace_contact_pair(uint32 first, uint32 second, uint32 time, CONTACT_PAIR *pair);
static uint32 resolve_contact_pair(uint32 first, uint32 second, uint32 time, CONTACT_PAIR *pair);
static uint32 clear_upper_collision_pairs(uint32 shape);
static uint32 cancel_collision_event(uint32 shape);
static uint32 clear_shape_contacts(uint32 shape);
static uint32 classify_shape_contacts(uint32 shape, uint32 time);
static uint32 trace_shape_contacts(uint32 shape, uint32 time);
static uint32 classify_upper_pairs(uint32 object, uint32 state);
static uint32 trace_upper_pairs(uint32 object, uint32 state);
static uint32 clear_lower_collision_pairs(uint32 shape);
static uint32 classify_lower_pairs(uint32 shape, uint32 time);
static uint32 trace_lower_pairs(uint32 shape, uint32 time);
static sint32 recheck_lower_contacts(uint32 shape, sint32 time);
static uint32 recheck_upper_contacts(uint32 shape, uint32 time);
static uint32 recheck_contacts(uint32 shape, uint32 time);

CONTACT_HANDLER child_contact_handler;
static CONTACT_EVENT contacts[2];

static uint32 dispatch_contact(CONTACT_EVENT *event)
{
    FUNCTION_MARKER(0x80047F60, "SLES_008.65");
    uint32 shape = event->shape;
    if (!event->flags)
        return forward_contact(event);
    COLLISION_SHAPE *slot = collision_shape(shape);
    CONTACT_HANDLER callback = slot->callback;
    if (!callback)
        return forward_contact(event);
    if (slot->last_time == event->time)
        ++slot->repeats;
    else
    {
        slot->last_time = event->time;
        slot->repeats = 0;
    }
    uint32 result = callback(slot->owner, event, event->time);
    native_pump();
    return result;
}

uint32 forward_contact(CONTACT_EVENT *event)
{
    FUNCTION_MARKER(0x80047FF0, "SLES_008.65");
    CONTACT_EVENT *next = event->next;
    event->processed = UINT32_MAX;
    return next ? dispatch_contact(next) : UINT32_MAX;
}

uint32 notify_contact(uint32 first, uint32 second, uint32 time, uint32 kind)
{
    FUNCTION_MARKER(0x80047E2C, "SLES_008.65");
    CONTACT_EVENT *a = &contacts[0], *b = &contacts[1];
    a->shape = first;
    a->part = collision_shape(first)->part;
    a->time = time;
    a->kind = kind;
    a->other_shape = second;
    a->flags = collision_shape(first)->contact_flags;
    a->other_owner = collision_shape(second)->owner;
    b->shape = second;
    b->part = collision_shape(second)->part;
    b->time = time;
    b->kind = kind;
    b->other_shape = first;
    b->flags = collision_shape(second)->contact_flags;
    b->other_owner = collision_shape(first)->owner;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        b->gap[axis] = a->gap[axis];
        b->normal[axis] = (sint16)-a->normal[axis];
    }
    a->other_serial = scene_entry(a->other_owner)->parts.contact.serial;
    b->other_serial = scene_entry(b->other_owner)->parts.contact.serial;
    a->next = b;
    b->next = NULL;
    a->processed = b->processed = 0;
    return dispatch_contact(a);
}

uint32 initialize_collision_slots(uint32 capacity)
{
    FUNCTION_MARKER(0x80045F4C, "SLES_008.65");
    XASSERT(capacity == LEVEL_COLLISION_SLOTS);
    if (capacity != LEVEL_COLLISION_SLOTS)
        native_missing(0x80045F4C, LEVEL_COLLISION_SLOTS, capacity);
    collision_slots.capacity = capacity;
    collision_slots.available = capacity;
    for (uint32 i = 0; i < capacity; ++i)
    {
        reset_scene_event(&collision_slots.shapes[i].event);
        detach_node_observer(&collision_slots.shapes[i].observer);
        collision_slots.shapes[i].handle = 0;
        collision_slots.shapes[i].callback = NULL;
        for (uint32 j = 0; j < i; ++j)
        {
            *contact_pair_at(i, j) = (CONTACT_PAIR){128u, 0x7FFFFFFFu};
        }
    }
    collision_slots.highest = -1;
    return UINT32_MAX;
}

void release_collision_slots(void)
{
    FUNCTION_MARKER(0x80046064, "SLES_008.65");
    collision_slots.available = 0;
    for (uint32 i = 0; i < collision_slots.capacity; ++i)
    {
        reset_scene_event(&collision_slots.shapes[i].event);
        detach_node_observer(&collision_slots.shapes[i].observer);
        collision_slots.shapes[i].handle = 0;
        collision_slots.shapes[i].callback = NULL;
    }
}

static CONTACT_PAIR *contact_pair_at(uint32 major, uint32 minor)
{
    XASSERT(major < collision_slots.capacity && minor < major);
    if (major >= collision_slots.capacity || minor >= major)
        native_missing(0x80045F4C, major, minor);
    return &collision_slots.pairs[major * (major - 1) / 2 + minor];
}

uint32 reserve_collision_slot(void)
{
    FUNCTION_MARKER(0x800460B0, "SLES_008.65");
    uint32 index = 0;
    while ((sint32)index < (sint32)collision_slots.capacity && collision_slots.shapes[index].handle)
    {
        ++index;
    }
    XASSERT(index < collision_slots.capacity);
    if (index >= collision_slots.capacity)
        native_missing(0x800460B0, collision_slots.capacity, index);
    if (collision_slots.highest < (sint32)index)
        collision_slots.highest = index;
    --collision_slots.available;
    return index;
}

uint32 free_collision_slot(uint32 index)
{
    FUNCTION_MARKER(0x80046124, "SLES_008.65");
    XASSERT(index < collision_slots.capacity);
    if (index >= collision_slots.capacity)
        native_missing(0x80046124, collision_slots.capacity, index);
    detach_node_observer(&collision_slots.shapes[index].observer);
    collision_slots.shapes[index].handle = 0;
    collision_slots.shapes[index].callback = NULL;
    if (index == (uint32)collision_slots.highest)
    {
        --index;
        while ((sint32)index >= 0 && !collision_slots.shapes[index].handle)
        {
            --index;
        }
        collision_slots.highest = index;
    }
    return ++collision_slots.available;
}

typedef struct
{
    uint32 time, first, second, first_node, second_node;
    CONTACT_PAIR *pair;
    uint32 radius[3], delta[3], distance[3], velocity[3], gap[3];
    uint32 offset[3], speed[3], crossing;
} CONTACT_SWEEP;

static const uint16 contact_normal_scale[] = {0, 16384, 11585, 9459};

static uint32 check_overlap_start(CONTACT_SWEEP *sweep);
static void check_face_start(CONTACT_SWEEP *sweep);
static uint32 predict_face_entry(CONTACT_SWEEP *state);
static uint32 predict_face_change(CONTACT_SWEEP *object);
static uint32 predict_face_exit(CONTACT_SWEEP *object);
static uint32 predict_overlap_exit(CONTACT_SWEEP *sweep);
static uint32 predict_overlap_entry(CONTACT_SWEEP *sweep);
static void begin_contact(uint32 first, uint32 second, uint32 time, CONTACT_PAIR *pair, CONTACT_SWEEP *sweep);
static void sample_contact(CONTACT_SWEEP *sweep);
static uint32 collision_normalize_axes(CONTACT_SWEEP *collision);
static sint32 contact_exit_time(CONTACT_SWEEP *object);
static uint32 contact_entry_time(CONTACT_SWEEP *state);
static uint32 world_axis_entry_time(CONTACT_SWEEP *record);
static uint32 resolve_overlap_start(CONTACT_SWEEP *contact);
static uint32 resolve_overlap_exit(CONTACT_SWEEP *sweep);
static uint32 resolve_overlap_entry(CONTACT_SWEEP *sweep);
static uint32 resolve_face_start(CONTACT_SWEEP *sweep);
static uint32 resolve_face_exit(CONTACT_SWEEP *contact);
static uint32 resolve_face_entry(CONTACT_SWEEP *sweep);
static uint32 resolve_face_change(CONTACT_SWEEP *contact);

static void trace_contact_pair(uint32 first, uint32 second, uint32 time, CONTACT_PAIR *pair)
{
    FUNCTION_MARKER(0x800477B8, "SLES_008.65");
    uint32 shape = pair->flags & 3;
    uint32 command = pair->flags & 0xF8;
    pair->flags &= 0xBFFEFFFF;
    if (shape != 1 && shape != 2)
        return;
    if (command != 8 && command != 16 && command != 32 && !(shape == 2 && command == 64))
        return;
    CONTACT_SWEEP sweep;
    begin_contact(first, second, time, pair, &sweep);
    sample_contact(&sweep);
    if (shape == 1)
    {
        if (command == 32)
            predict_overlap_exit(&sweep);
        else if (command == 8)
            check_overlap_start(&sweep);
        else
            predict_overlap_entry(&sweep);
    }
    else if (command == 8)
        check_face_start(&sweep);
    else if (command == 16)
        predict_face_entry(&sweep);
    else
    {
        if (command == 32)
            predict_face_exit(&sweep);
        else
            predict_face_change(&sweep);
        native_pump();
    }
}

static uint32 check_overlap_start(CONTACT_SWEEP *sweep)
{
    FUNCTION_MARKER(0x80048020, "SLES_008.65");
    sint32 yz_gap;
    CONTACT_PAIR *contact_pair;
    sint32 largest_gap;
    sint32 result;
    yz_gap = sweep->gap[1];
    contact_pair = sweep->pair;
    if (yz_gap < (sint32)sweep->gap[2])
        yz_gap = sweep->gap[2];
    largest_gap = sweep->gap[0];
    if (largest_gap < yz_gap)
        largest_gap = yz_gap;
    if (largest_gap < 0)
    {
        result = contact_pair->flags | 0x8000;
        contact_pair->time = sweep->time;
        contact_pair->flags = result;
    }
    else
    {
        contact_pair->flags = contact_pair->flags & 0xFFFFFF07 | 0x10;
        return predict_overlap_entry(sweep);
    }
    return result;
}

static void check_face_start(CONTACT_SWEEP *sweep)
{
    FUNCTION_MARKER(0x800480A8, "SLES_008.65");
    sint32 maximum = sweep->gap[1];
    if (maximum < (sint32)sweep->gap[2])
        maximum = sweep->gap[2];
    if ((sint32)sweep->gap[0] > maximum)
        maximum = sweep->gap[0];
    if (maximum >= 0)
    {
        predict_face_entry(sweep);
        return;
    }
    sweep->pair->time = sweep->time;
    sweep->pair->flags |= 0x8000;
}

static uint32 predict_face_entry(CONTACT_SWEEP *state)
{
    FUNCTION_MARKER(0x80048124, "SLES_008.65");
    CONTACT_PAIR *pair = state->pair;
    uint32 result = world_axis_entry_time(state);
    if (result != 0x7FFFFFFF)
    {
        pair->time = result;
        result = pair->flags & 0xFFFF7FFF;
        pair->flags = result;
        return result;
    }
    pair->flags |= 0x8000;
    if (state->velocity[0] == 0 && state->velocity[1] == 0 && state->velocity[2] == 0)
    {
        sint32 x = state->gap[0], y = state->gap[1], z = state->gap[2];
        sint32 maximum = x > y ? x : y;
        if (maximum < z)
            maximum = z;
        if (maximum == 0 && (x == 0 && y < 0 && z < 0 || y == 0 && x < 0 && z < 0 || z == 0 && x < 0 && y < 0))
            result = state->time;
        else
            result = 0x7FFFFF01;
        pair->time = result;
        return result;
    }
    collision_normalize_axes(state);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        if (state->speed[axis] == 0 && (sint32)state->gap[axis] > 0 || (sint32)state->radius[axis] < (sint32)state->offset[axis])
        {
            pair->time = 0x7FFFFF01;
            return 0x7FFFFF01;
        }
    }
    contact_entry_time(state);
    result = state->crossing;
    pair->time = result;
    if ((sint32)result > 0x7FFFFF00)
        return 1;
    {
        uint32 stationary_axes = 0;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            if (state->speed[axis] == 0 && state->gap[axis] == 0)
                ++stationary_axes;
        }
        if (stationary_axes == 0)
        {
            result = pair->flags | 0x10000;
            pair->flags = result;
            return result;
        }
        result = stationary_axes == 1 ? result + 1 : 0x7FFFFF01;
    }
    pair->time = result;
    return result;
}

static uint32 predict_face_change(CONTACT_SWEEP *object)
{
    FUNCTION_MARKER(0x80048418, "SLES_008.65");
    CONTACT_PAIR *result_record = object->pair;
    result_record->flags |= 0x8000;
    if (!object->gap[0] && (sint32)object->gap[1] < 0 && (sint32)object->gap[2] < 0 || !object->gap[1] && (sint32)object->gap[2] < 0 && (sint32)object->gap[0] < 0 || !object->gap[2] && (sint32)object->gap[0] < 0 && (sint32)object->gap[1] < 0)
    {
        uint32 result = 0x7FFFFF01;
        if (object->velocity[0] || object->velocity[1] || object->velocity[2])
        {
            collision_normalize_axes(object);
            uint32 axis = !object->gap[0] ? 0 : !object->gap[1] ? 1 : 2;
            if ((sint32)object->speed[axis] > 0)
            {
                if ((sint32)object->offset[axis] > 0)
                    result = object->time + 1;
                else
                {
                    result_record->time = object->time;
                    result = result_record->flags | 0x10000;
                    result_record->flags = result;
                    return result;
                }
            }
            else
            {
                contact_exit_time(object);
                result = object->crossing;
            }
        }
        result_record->time = result;
        return result;
    }
    uint32 result = object->time;
    result_record->time = result;
    return result;
}

static uint32 predict_face_exit(CONTACT_SWEEP *object)
{
    FUNCTION_MARKER(0x80048610, "SLES_008.65");
    CONTACT_PAIR *record = object->pair;
    record->flags |= 0x8000;
    uint32 result;
    if ((sint32)object->gap[0] >= 0 || (sint32)object->gap[1] >= 0 || (sint32)object->gap[2] >= 0)
        result = object->time;
    else if (object->velocity[0] || object->velocity[1] || object->velocity[2])
    {
        collision_normalize_axes(object);
        contact_exit_time(object);
        result = object->crossing;
    }
    else
        result = 0x7FFFFF01;
    record->time = result;
    return result;
}

static uint32 predict_overlap_exit(CONTACT_SWEEP *sweep)
{
    FUNCTION_MARKER(0x800486E4, "SLES_008.65");
    CONTACT_PAIR *contact = sweep->pair;
    contact->flags |= 0x8000;
    uint32 result;
    if ((sint32)sweep->gap[0] < 0 && (sint32)sweep->gap[1] < 0 && (sint32)sweep->gap[2] < 0)
    {
        if ((sweep->velocity[0] | sweep->velocity[1] | sweep->velocity[2]) != 0)
        {
            collision_normalize_axes(sweep);
            native_pump();
            contact_exit_time(sweep);
            result = sweep->crossing;
        }
        else
            result = 2147483393;
    }
    else
        result = sweep->time;
    contact->time = result;
    return result;
}

static uint32 predict_overlap_entry(CONTACT_SWEEP *sweep)
{
    FUNCTION_MARKER(0x800487b8, "SLES_008.65");
    CONTACT_PAIR *contact_pair;
    sint32 entry_time;
    uint32 pair_flags;
    uint32 result;
    contact_pair = sweep->pair;
    entry_time = world_axis_entry_time(sweep);
    if (entry_time != 0x7FFFFFFF)
    {
        pair_flags = contact_pair->flags;
        contact_pair->time = entry_time;
        result = pair_flags & 0xFFFF7FFF;
        contact_pair->flags = result;
        return result;
    }
    contact_pair->flags |= 0x8000;
    if (sweep->velocity[0] || sweep->velocity[1] || sweep->velocity[2])
    {
        collision_normalize_axes(sweep);
        native_pump();
        if ((sint32)sweep->offset[0] < (sint32)sweep->radius[0] && (sint32)sweep->offset[1] < (sint32)sweep->radius[1] && (sint32)sweep->offset[2] < (sint32)sweep->radius[2])
        {
            if ((sweep->speed[0] || (sweep->gap[0] & 0x80000000) != 0) && (sweep->speed[1] || (sweep->gap[1] & 0x80000000) != 0) && (sweep->speed[2] || (sweep->gap[2] & 0x80000000) != 0))
            {
                contact_entry_time(sweep);
                result = sweep->crossing + 1;
            }
            else
            {
                result = 2147483393;
            }
        }
        else
        {
            result = 2147483393;
        }
    }
    else
    {
        if ((sweep->gap[0] & 0x80000000) != 0 && (sweep->gap[1] & 0x80000000) != 0 && (sweep->gap[2] & 0x80000000) != 0)
        {
            result = sweep->time;
            contact_pair->time = sweep->time;
            return result;
        }
        result = 2147483393;
    }
    contact_pair->time = result;
    return result;
}

static void begin_contact(uint32 first, uint32 second, uint32 time, CONTACT_PAIR *pair, CONTACT_SWEEP *sweep)
{
    FUNCTION_MARKER(0x80048978, "SLES_008.65");
    sweep->time = time;
    sweep->first = first;
    sweep->second = second;
    sweep->pair = pair;
}

static void sample_contact(CONTACT_SWEEP *sweep)
{
    FUNCTION_MARKER(0x80048994, "SLES_008.65");
    uint32 first = sweep->first, second = sweep->second;
    sweep->first_node = collision_shape(first)->observer.node;
    update_node_position(scene_node(sweep->first_node), sweep->time);
    sweep->second_node = collision_shape(second)->observer.node;
    update_node_position(scene_node(sweep->second_node), sweep->time);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sweep->radius[axis] = collision_shape(first)->radius[axis] + collision_shape(second)->radius[axis];
        uint32 a = scene_node(sweep->first_node)->world_precise.axis[axis] + collision_shape(first)->offset[axis];
        uint32 b = scene_node(sweep->second_node)->world_precise.axis[axis] + collision_shape(second)->offset[axis];
        uint32 delta = b - a;
        sweep->delta[axis] = delta;
        sweep->distance[axis] = (sint32)delta < 0 ? 0 - delta : delta;
        sweep->gap[axis] = sweep->distance[axis] - sweep->radius[axis];
        sweep->velocity[axis] = scene_node(sweep->second_node)->velocity.axis[axis] - scene_node(sweep->first_node)->velocity.axis[axis];
    }
}

static uint32 collision_normalize_axes(CONTACT_SWEEP *collision)
{
    FUNCTION_MARKER(0x80048B60, "SLES_008.65");
    /* Map 80048B60..80048B90 */
    uint32 speed = collision->velocity[0];
    uint32 coordinate = collision->delta[0];
    collision->speed[0] = (sint32)speed < 0 ? 0 - speed : speed;
    if ((sint32)speed < 0)
        coordinate = 0 - coordinate;
    collision->offset[0] = coordinate;
    /* Map 80048B90..80048BC0 */
    speed = collision->velocity[1];
    coordinate = collision->delta[1];
    collision->speed[1] = (sint32)speed < 0 ? 0 - speed : speed;
    if ((sint32)speed < 0)
        coordinate = 0 - coordinate;
    collision->offset[1] = coordinate;
    /* Map 80048BC0..80048BF4 */
    speed = collision->velocity[2];
    coordinate = collision->delta[2];
    collision->speed[2] = (sint32)speed < 0 ? 0 - speed : speed;
    if ((sint32)speed < 0)
        coordinate = 0 - coordinate;
    collision->offset[2] = coordinate;
    return coordinate;
}

static sint32 contact_exit_time(CONTACT_SWEEP *object)
{
    FUNCTION_MARKER(0x80048BF4, "SLES_008.65");
    sint32 times[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        sint32 divisor = object->speed[i];
        times[i] = 0x7FFFFF01;
        if (divisor != 0)
        {
            sint32 value = object->radius[i] - object->offset[i];
            if (divisor == -1 && (uint32)value == 0x80000000)
                return (sint32)native_missing_value(0x80048BF4, "BREAK 6 signed division overflow");
            times[i] = value / divisor;
        }
    }
    sint32 minimum = times[1];
    if (times[2] < minimum)
        minimum = times[2];
    if (times[0] < minimum)
        minimum = times[0];
    uint32 result = object->time + minimum + 1;
    object->crossing = result;
    return (sint32)result;
}

static uint32 contact_entry_time(CONTACT_SWEEP *state)
{
    FUNCTION_MARKER(0x80048D2C, "SLES_008.65");
    uint32 offset[3];
    sint32 entry[3];
    uint32 selected;
    uint32 result;
    state->crossing = 0x7FFFFF01;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 velocity;
        offset[axis] = state->offset[axis] + state->radius[axis];
        velocity = state->speed[axis];
        entry[axis] = -1;
        if (velocity != 0)
        {
            entry[axis] = 0;
            if ((sint32)offset[axis] < 0)
            {
                sint32 numerator = 0 - offset[axis];
                if (velocity == -1 && (uint32)numerator == 0x80000000)
                    return native_missing_value(0x80048D2C, "BREAK 6 signed division overflow");
                entry[axis] = numerator / velocity;
            }
        }
    }
    selected = entry[0] >= entry[1] ? (entry[0] >= entry[2] ? 0 : 2) : (entry[1] >= entry[2] ? 1 : 2);
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        if (axis == selected)
            continue;
        result = (sint32)(state->radius[axis] << 1) < (sint32)(offset[axis] + entry[selected] * state->speed[axis]);
        if (result != 0)
            return result;
    }
    result = state->time + entry[selected];
    state->crossing = result;
    return result;
}

static uint32 world_axis_entry_time(CONTACT_SWEEP *record)
{
    FUNCTION_MARKER(0x80048FEC, "SLES_008.65");
    uint32 first = record->first;
    uint32 second = record->second;
    sint32 entry_time[3];
    sint32 maximum;
    sint32 first_limit, second_limit;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 gap = record->gap[axis];
        entry_time[axis] = 0;
        if (gap > 0)
        {
            sint32 denominator = (uint32)collision_shape(first)->bound[axis] + (uint32)collision_shape(second)->bound[axis];
            if (denominator == 0)
                return 0x7FFFFF01;
            /* Positive gap excludes the original signed overflow BREAK */
            entry_time[axis] = gap / denominator;
        }
    }
    maximum = entry_time[1];
    if (maximum < entry_time[2])
        maximum = entry_time[2];
    if (maximum < entry_time[0])
        maximum = entry_time[0];
    first_limit = collision_shape(first)->parameter;
    second_limit = collision_shape(second)->parameter;
    if (second_limit < first_limit)
        first_limit = second_limit;
    if (first_limit < maximum)
        return record->time + maximum;
    return 0x7FFFFFFF;
}

static uint32 resolve_contact_pair(uint32 first, uint32 second, uint32 time, CONTACT_PAIR *pair)
{
    FUNCTION_MARKER(0x800491B0, "SLES_008.65");
    uint32 shape = pair->flags & 3;
    uint32 command = pair->flags & 0xF8;
    if (shape != 1 && shape != 2 || command != 8 && command != 16 && command != 32 && !(shape == 2 && command == 64))
        return 128;
    CONTACT_SWEEP sweep;
    begin_contact(first, second, time, pair, &sweep);
    native_pump();
    uint32 result;
    if (shape == 1)
    {
        if (command == 32)
            return resolve_overlap_exit(&sweep);
        if (command == 16)
            return resolve_overlap_entry(&sweep);
        result = resolve_overlap_start(&sweep);
    }
    else
    {
        if (command == 8)
            return resolve_face_start(&sweep);
        if (command == 16)
            return resolve_face_entry(&sweep);
        result = command == 32 ? resolve_face_exit(&sweep) : resolve_face_change(&sweep);
    }
    native_pump();
    return result;
}

static uint32 resolve_overlap_start(CONTACT_SWEEP *contact)
{
    FUNCTION_MARKER(0x80049318, "SLES_008.65");
    CONTACT_PAIR *state = contact->pair;
    uint32 first = contact->first, second = contact->second;
    sample_contact(contact);
    sint32 maximum = contact->gap[1];
    sint32 value = contact->gap[2];
    if (maximum < value)
        maximum = value;
    value = contact->gap[0];
    if (value < maximum)
        value = maximum;
    uint32 flags = state->flags & 0xFFFFFFF7;
    state->flags = flags;
    if (value >= 0)
    {
        state->flags = flags | 16;
        collision_shape(first)->contact_flags = 0;
        collision_shape(second)->contact_flags = 0;
        return 0;
    }
    state->flags = flags | 32;
    uint32 mask = collision_shape(second)->category & collision_shape(first)->masks[5];
    uint32 other = collision_shape(first)->category;
    collision_shape(first)->contact_flags = mask;
    collision_shape(second)->contact_flags = other & collision_shape(second)->masks[5];
    return 8;
}

static uint32 resolve_overlap_exit(CONTACT_SWEEP *sweep)
{
    FUNCTION_MARKER(0x800493F8, "SLES_008.65");
    sample_contact(sweep);
    uint32 count = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        contacts[0].normal[axis] = (sint16)0;
        if ((sint32)sweep->gap[axis] >= 0)
            ++count;
    }
    uint32 scale = contact_normal_scale[count];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        if ((sint32)sweep->gap[axis] >= 0)
            contacts[0].normal[axis] = (sint16)(sweep->distance[axis] == sweep->delta[axis] ? scale : 0 - scale);
    }
    sweep->pair->flags = sweep->pair->flags & ~32 | 16;
    collision_shape(sweep->first)->contact_flags = collision_shape(sweep->second)->category & collision_shape(sweep->first)->masks[7];
    collision_shape(sweep->second)->contact_flags = collision_shape(sweep->first)->category & collision_shape(sweep->second)->masks[7];
    return 16;
}

static uint32 resolve_overlap_entry(CONTACT_SWEEP *sweep)
{
    FUNCTION_MARKER(0x8004954C, "SLES_008.65");
    sample_contact(sweep);
    sint32 maximum = sweep->gap[0];
    uint32 count = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        contacts[0].normal[axis] = (sint16)0;
        sint32 gap = sweep->gap[axis];
        if (gap > maximum)
        {
            maximum = gap;
            count = 0;
        }
        if (gap == maximum)
            ++count;
    }
    uint32 scale = contact_normal_scale[count];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        if ((sint32)sweep->gap[axis] != maximum)
            continue;
        uint32 negative = sweep->distance[axis] == sweep->delta[axis];
        contacts[0].normal[axis] = (sint16)(negative ? 0 - scale : scale);
    }
    uint32 first = sweep->first, second = sweep->second;
    if (maximum >= 0)
    {
        collision_shape(first)->contact_flags = 0;
        collision_shape(second)->contact_flags = 0;
        return 0;
    }
    sweep->pair->flags = sweep->pair->flags & ~16 | 32;
    uint32 mask = collision_shape(second)->category & collision_shape(first)->masks[6];
    uint32 category = collision_shape(first)->category;
    collision_shape(first)->contact_flags = mask;
    collision_shape(second)->contact_flags = category & collision_shape(second)->masks[6];
    return 32;
}

static uint32 resolve_face_start(CONTACT_SWEEP *sweep)
{
    FUNCTION_MARKER(0x800496d8, "SLES_008.65");
    CONTACT_PAIR *contact_pair;
    uint32 first_shape;
    uint32 second_shape;
    sint32 gap_y;
    sint32 gap_x;
    sint32 first_category;
    sint32 second_mask;
    sint32 result;
    sint32 x_flags;
    sint32 x_contact_flags;
    sint16 x_direction;
    sint32 y_flags;
    sint32 y_contact_flags;
    sint16 y_direction;
    sint32 z_flags;
    sint32 z_contact_flags;
    sint16 z_direction;
    contact_pair = sweep->pair;
    first_shape = ((sint32)sweep->first);
    second_shape = ((sint32)sweep->second);
    contact_pair->flags = ((sint32)contact_pair->flags) & ~8u;
    sample_contact(sweep);
    contacts[0].gap[0] = (sint32)sweep->gap[0];
    contacts[0].gap[1] = (sint32)sweep->gap[1];
    contacts[0].gap[2] = (sint32)sweep->gap[2];
    gap_y = sweep->gap[1];
    if (gap_y < ((sint32)sweep->gap[2]))
        gap_y = sweep->gap[2];
    gap_x = sweep->gap[0];
    if (gap_x < gap_y)
        gap_x = gap_y;
    if (gap_x < 0)
    {
        contact_pair->flags = ((sint32)contact_pair->flags) | 0x20u;
        first_category = collision_shape(first_shape)->category;
        collision_shape(first_shape)->contact_flags = collision_shape(second_shape)->category & collision_shape(first_shape)->masks[5];
        second_mask = collision_shape(second_shape)->masks[5];
        result = 8;
    LABEL_35:
        collision_shape(second_shape)->contact_flags = first_category & second_mask;

        return result;
    }
    if (gap_x)
        goto LABEL_36;
    if ((sint32)sweep->gap[0])
    {
    }
    else
    {
        if (((sint32)sweep->gap[1]) < 0 && ((sint32)sweep->gap[2]) < 0)
        {
            x_flags = contact_pair->flags;
            contact_pair->flags = ((sint32)contact_pair->flags) | 0x40u;
            x_contact_flags = x_flags | 0x140;
            if ((sint32)sweep->distance[0] == (sint32)sweep->delta[0])
                x_contact_flags = x_flags | 0x240;
            contact_pair->flags = x_contact_flags;
            x_direction = 0x4000;
            if ((sint32)sweep->distance[0] == (sint32)sweep->delta[0])
                x_direction = (sint32)(0u - 16384);
            contacts[0].normal[0] = x_direction;
            contacts[0].normal[1] = (sint16)0;
            contacts[0].normal[2] = (sint16)0;
        LABEL_34:
            first_category = collision_shape(first_shape)->category;

            collision_shape(first_shape)->contact_flags = collision_shape(second_shape)->category & collision_shape(first_shape)->masks[3];
            second_mask = collision_shape(second_shape)->masks[3];
            result = 65;
            goto LABEL_35;
        }
    }
    if ((sint32)sweep->gap[1])
        goto LABEL_25;
    if (((sint32)sweep->gap[2]) < 0)
    {
        if (((sint32)sweep->gap[0]) < 0)
        {
            y_flags = contact_pair->flags;
            contact_pair->flags = ((sint32)contact_pair->flags) | 0x40u;
            y_contact_flags = y_flags | 0x440;
            if ((sint32)sweep->distance[1] == (sint32)sweep->delta[1])
                y_contact_flags = y_flags | 0x840;
            contact_pair->flags = y_contact_flags;
            contacts[0].normal[0] = (sint16)0;
            y_direction = 0x4000;
            if ((sint32)sweep->distance[1] == (sint32)sweep->delta[1])
                y_direction = (sint32)(0u - 16384);
            contacts[0].normal[1] = y_direction;
            contacts[0].normal[2] = (sint16)0;
            goto LABEL_34;
        }
    LABEL_25:;
    }
    if (!(sint32)sweep->gap[2] && ((sint32)sweep->gap[0]) < 0 && ((sint32)sweep->gap[1]) < 0)
    {
        z_flags = contact_pair->flags;
        contact_pair->flags = ((sint32)contact_pair->flags) | 0x40u;
        z_contact_flags = z_flags | 0x1040;
        if ((sint32)sweep->distance[2] == (sint32)sweep->delta[2])
            z_contact_flags = z_flags | 0x2040;
        contact_pair->flags = z_contact_flags;
        contacts[0].normal[0] = (sint16)0;
        contacts[0].normal[1] = (sint16)0;
        z_direction = 0x4000;
        if ((sint32)sweep->distance[2] == (sint32)sweep->delta[2])
            z_direction = (sint32)(0u - 16384);
        contacts[0].normal[2] = z_direction;
        goto LABEL_34;
    }
LABEL_36:
    result = 0;

    contact_pair->flags = ((sint32)contact_pair->flags) | 0x10u;
    collision_shape(first_shape)->contact_flags = 0;
    collision_shape(second_shape)->contact_flags = 0;
    return result;
}

static uint32 resolve_face_exit(CONTACT_SWEEP *contact)
{
    FUNCTION_MARKER(0x800499C0, "SLES_008.65");
    CONTACT_PAIR *state = contact->pair;
    uint32 first = contact->first;
    uint32 second = contact->second;
    state->flags = state->flags & 0xFFFFFFDF | 16;
    collision_shape(first)->contact_flags = collision_shape(second)->category & collision_shape(first)->masks[7];
    collision_shape(second)->contact_flags = collision_shape(first)->category & collision_shape(second)->masks[7];
    return 16;
}

static uint32 resolve_face_entry(CONTACT_SWEEP *sweep)
{
    FUNCTION_MARKER(0x80049A10, "SLES_008.65");
    sample_contact(sweep);
    contacts[0].gap[0] = sweep->gap[0];
    contacts[0].gap[1] = sweep->gap[1];
    sint32 maximum = sweep->gap[0];
    uint32 count = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        contacts[0].normal[axis] = (sint16)0;
        sint32 gap = sweep->gap[axis];
        if (gap > maximum)
        {
            maximum = gap;
            count = 0;
        }
        if (gap == maximum)
            ++count;
    }
    contacts[0].gap[2] = sweep->gap[2];
    uint32 scale = contact_normal_scale[count];
    uint32 face = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        if ((sint32)sweep->gap[axis] != maximum)
            continue;
        uint32 negative = sweep->distance[axis] == sweep->delta[axis];
        contacts[0].normal[axis] = (sint16)(negative ? 0 - scale : scale);
        if (!maximum)
            face = (negative ? 512 : 256u) << (axis * 2);
    }
    uint32 first = sweep->first, second = sweep->second;
    collision_shape(first)->contact_flags = 0;
    collision_shape(second)->contact_flags = 0;
    uint32 result = 0;
    if (count == 1 && !maximum)
    {
        sweep->pair->flags = sweep->pair->flags & ~16 | 64 | face;
        collision_shape(first)->contact_flags = collision_shape(second)->category & collision_shape(first)->masks[3];
        collision_shape(second)->contact_flags = collision_shape(first)->category & collision_shape(second)->masks[3];
        result = 65;
    }
    if (sweep->pair->flags & 0x10000)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            if (sweep->velocity[axis] && contacts[0].normal[axis])
            {
                uint32 mask = collision_shape(second)->category & collision_shape(first)->masks[2];
                collision_shape(first)->contact_flags = collision_shape(first)->contact_flags | mask;
                mask = collision_shape(first)->category & collision_shape(second)->masks[2];
                collision_shape(second)->contact_flags = collision_shape(second)->contact_flags | mask;
                return result | 4;
            }
        }
    }
    return result;
}

static uint32 resolve_face_change(CONTACT_SWEEP *contact)
{
    FUNCTION_MARKER(0x80049CEC, "SLES_008.65");
    sample_contact(contact);
    contacts[0].gap[0] = contact->gap[0];
    contacts[0].gap[1] = contact->gap[1];
    uint32 value = contact->gap[2];
    contacts[0].normal[0] = (sint16)0;
    contacts[0].normal[1] = (sint16)0;
    contacts[0].normal[2] = (sint16)0;
    contacts[0].gap[2] = value;
    CONTACT_PAIR *state = contact->pair;
    uint32 first = contact->first;
    uint32 flags = state->flags, second = contact->second;
    uint32 field, result;
    if (flags & 0x10000)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            if (!contact->gap[axis])
                contacts[0].normal[axis] = (sint16)(contact->distance[axis] == contact->delta[axis] ? (uint32)-16384 : 16384);
        }
        field = 2;
        result = 68;
    }
    else
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            if (axis)
                flags = state->flags;
            uint32 bit = 0x100 << (axis * 2);
            if (flags & bit * 3)
                contacts[0].normal[axis] = (sint16)(flags & bit ? 16384 : (uint32)-16384);
        }
        state->flags = state->flags & 0xFFFFC0BF | 16;
        field = 4;
        result = 2;
    }
    uint32 mask = collision_shape(second)->category & collision_shape(first)->masks[field];
    uint32 other = collision_shape(first)->category;
    collision_shape(first)->contact_flags = mask;
    collision_shape(second)->contact_flags = other & collision_shape(second)->masks[field];
    return result;
}

static COLLISION_BOX sample_shape_box(uint32 shape, uint32 time)
{
    uint32 node = collision_shape(shape)->observer.node;
    update_node_position(scene_node(node), time);
    COLLISION_BOX bounds;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 center = scene_node(node)->world_precise.axis[axis] + collision_shape(shape)->offset[axis];
        uint32 radius = collision_shape(shape)->radius[axis];
        bounds.minimum[axis] = center - radius;
        bounds.maximum[axis] = center + radius;
    }
    return bounds;
}

static sint32 overlaps_collision_shape(const COLLISION_BOX *box, uint32 categories, uint32 time)
{
    FUNCTION_MARKER(0x8004A048, "SLES_008.65");
    for (sint32 index = 0; index <= collision_slots.highest; ++index)
    {
        uint32 shape = collision_slots.shapes[index].handle;
        if (!shape || collision_slots.shapes[index].suspended || !(collision_slots.shapes[index].category & categories))
            continue;
        COLLISION_BOX candidate = sample_shape_box(shape, time);
        static const uint8 order[] = {0, 2, 1};
        uint32 i;
        for (i = 0; i < 3; ++i)
        {
            uint32 axis = order[i];
            if ((sint32)box->minimum[axis] >= (sint32)candidate.maximum[axis] || (sint32)candidate.minimum[axis] >= (sint32)box->maximum[axis])
                break;
        }
        if (i == 3)
            return -1;
    }
    return 0;
}

sint32 query_world_box(const COLLISION_BOX *box, uint32 categories, uint32 time)
{
    FUNCTION_MARKER(0x80049FCC, "SLES_008.65");
    COLLISION_BOX fixed;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        fixed.minimum[axis] = box->minimum[axis] << 8;
        fixed.maximum[axis] = box->maximum[axis] << 8;
    }
    return overlaps_collision_shape(&fixed, categories, time);
}

sint32 query_shape_contacts(uint32 shape, uint32 categories, uint32 time)
{
    FUNCTION_MARKER(0x80049ED4, "SLES_008.65");
    COLLISION_BOX bounds = sample_shape_box(shape, time);
    return overlaps_collision_shape(&bounds, categories, time);
}

static const CONTACT_CHOICE no_contact = {0x7FFFFFFF, -1};

static CONTACT_SCHEDULE *contact_schedule(uint32 shape)
{
    return &collision_shape(shape)->schedule;
}

static void consider_contact(CONTACT_CHOICE *choice, sint32 time, sint32 index)
{
    if (time < choice->time || time == choice->time && index < choice->index)
    {
        choice->time = time;
        choice->index = index;
    }
}

static uint32 schedule_collision_event(uint32 object)
{
    FUNCTION_MARKER(0x80047A60, "SLES_008.65");
    CONTACT_SCHEDULE *schedule = contact_schedule(object);
    sint32 minimum = 0x7FFFFF01;
    if (schedule->flagged.time < minimum)
        minimum = schedule->flagged.time;
    if (schedule->unflagged.time < minimum)
        minimum = schedule->unflagged.time;
    SCENE_EVENT *event = &collision_shape(object)->event;
    if ((uint32)minimum == event->due && event->link)
        return 1;
    if (event->link)
        cancel_event(event);
    event->due = minimum;
    if (!event->handler)
        return 0;
    if (minimum > 0x7FFFFF00)
        return 1;
    return enqueue_event(event);
}

static uint32 clear_lower_collision_pairs(uint32 shape)
{
    FUNCTION_MARKER(0x80046CDC, "SLES_008.65");
    uint32 slot = scene_object(shape)->collision_index;
    CONTACT_SCHEDULE *schedule = contact_schedule(shape);
    schedule->flagged = schedule->unflagged = no_contact;
    schedule->lower_count = 0;
    for (uint32 i = 0; i < slot; ++i)
    {
        CONTACT_PAIR *pair = contact_pair_at(slot, i);
        if (pair->flags & 0x8000)
            --collision_slots.shapes[i].schedule.upper_count;
        pair->flags = 128;
        pair->time = 0x7FFFFFFF;
    }
    return cancel_collision_event(shape);
}

static uint32 scan_lower_contacts(uint32 shape, uint32 time, int classify)
{
    uint32 slot = scene_object(shape)->collision_index;
    CONTACT_SCHEDULE *schedule = contact_schedule(shape);
    CONTACT_CHOICE flagged = no_contact, unflagged = no_contact;
    uint32 count = 0;
    for (uint32 i = 0; i < slot; ++i)
    {
        uint32 other = collision_slots.shapes[i].handle;
        if (!other)
            continue;
        CONTACT_PAIR *pair = contact_pair_at(slot, i);
        uint32 previous = pair->flags;
        if (classify)
            classify_contact_pair(shape, other, pair, time);
        else
            trace_contact_pair(shape, other, time, pair);
        if (pair->flags & 0x8000)
        {
            consider_contact(&flagged, (sint32)pair->time, (sint32)i);
            ++count;
            if (!(previous & 0x8000))
                ++collision_slots.shapes[i].schedule.upper_count;
        }
        else
        {
            consider_contact(&unflagged, (sint32)pair->time, (sint32)i);
            if (previous & 0x8000)
                --collision_slots.shapes[i].schedule.upper_count;
        }
    }
    schedule->lower_count = count;
    schedule->flagged = flagged;
    schedule->unflagged = unflagged;
    uint32 result = schedule_collision_event(shape);
    native_pump();
    return result;
}

static uint32 classify_lower_pairs(uint32 shape, uint32 time)
{
    FUNCTION_MARKER(0x80046954, "SLES_008.65");
    return scan_lower_contacts(shape, time, 1);
}

static uint32 trace_lower_pairs(uint32 shape, uint32 time)
{
    FUNCTION_MARKER(0x80046EAC, "SLES_008.65");
    return scan_lower_contacts(shape, time, 0);
}

static void select_unflagged_contact(uint32 shape)
{
    FUNCTION_MARKER(0x8004795C, "SLES_008.65");
    uint32 slot = scene_object(shape)->collision_index;
    CONTACT_CHOICE *choice = &contact_schedule(shape)->unflagged;
    *choice = no_contact;
    for (uint32 i = 0; i < slot; ++i)
    {
        CONTACT_PAIR *pair = contact_pair_at(slot, i);
        if (!(pair->flags & 0x8000))
            consider_contact(choice, (sint32)pair->time, (sint32)i);
    }
}

static void select_flagged_contact(uint32 shape)
{
    FUNCTION_MARKER(0x800479E0, "SLES_008.65");
    uint32 slot = scene_object(shape)->collision_index;
    CONTACT_SCHEDULE *schedule = contact_schedule(shape);
    schedule->flagged = no_contact;
    for (uint32 i = 0, remaining = schedule->lower_count; remaining; ++i)
    {
        CONTACT_PAIR *pair = contact_pair_at(slot, i);
        if (pair->flags & 0x8000)
        {
            consider_contact(&schedule->flagged, (sint32)pair->time, (sint32)i);
            --remaining;
        }
    }
}

static uint32 update_contact_schedule(uint32 first, uint32 second, const CONTACT_PAIR *pair, uint32 previous_flags)
{
    FUNCTION_MARKER(0x80047450, "SLES_008.65");
    CONTACT_SCHEDULE *schedule = contact_schedule(first);
    CONTACT_SCHEDULE *other = contact_schedule(second);
    sint32 index = scene_object(second)->collision_index;
    CONTACT_CHOICE *before = (previous_flags & 0x8000) ? &schedule->flagged : &schedule->unflagged;
    CONTACT_CHOICE *after = (pair->flags & 0x8000) ? &schedule->flagged : &schedule->unflagged;
    if (previous_flags & 0x80)
        before = NULL;
    if (pair->flags & 0x80)
        after = NULL;
    if (before != after)
    {
        if (before == &schedule->flagged)
        {
            --schedule->lower_count;
            --other->upper_count;
        }
        if (after == &schedule->flagged)
        {
            ++schedule->lower_count;
            ++other->upper_count;
        }
    }
    if (before && before->index == index)
    {
        if (before != after || (sint32)pair->time > before->time)
            *before = no_contact;
        else
            before->time = pair->time;
    }
    else if (before == after && after)
        consider_contact(after, (sint32)pair->time, index);
    if (after && before != after)
        consider_contact(after, (sint32)pair->time, index);
    if (before)
    {
        if (schedule->unflagged.index == -1)
            select_unflagged_contact(first);
        if (schedule->flagged.index == -1)
            select_flagged_contact(first);
    }
    uint32 result = schedule_collision_event(first);
    native_pump();
    return result;
}

static sint32 recheck_lower_contacts(uint32 shape, sint32 time)
{
    FUNCTION_MARKER(0x8004719C, "SLES_008.65");
    CONTACT_SCHEDULE *schedule = contact_schedule(shape);
    sint32 previous = schedule->flagged.index;
    uint32 remaining = schedule->lower_count;
    uint32 count = 0, slot = scene_object(shape)->collision_index;
    schedule->flagged = no_contact;
    for (sint32 i = remaining == 1 ? previous : 0; remaining; ++i)
    {
        CONTACT_PAIR *pair = contact_pair_at(slot, i);
        uint32 other = collision_slots.shapes[i].handle;
        if (!other || !(pair->flags & 0x8000))
            continue;
        trace_contact_pair(shape, other, time, pair);
        if (pair->flags & 0x8000)
        {
            consider_contact(&schedule->flagged, (sint32)pair->time, i);
            ++count;
        }
        else
        {
            if ((sint32)pair->time < schedule->unflagged.time)
            {
                schedule->unflagged.time = pair->time;
                schedule->unflagged.index = i;
            }
            --collision_slots.shapes[i].schedule.upper_count;
        }
        if (--remaining == 1 && i < previous)
            i = previous - 1;
    }
    schedule->lower_count = count;
    uint32 result = schedule_collision_event(shape);
    native_pump();
    return (sint32)result;
}

static uint32 recheck_upper_contacts(uint32 shape, uint32 time)
{
    FUNCTION_MARKER(0x8004735C, "SLES_008.65");
    uint32 slot = scene_object(shape)->collision_index;
    uint32 remaining = contact_schedule(shape)->upper_count;
    uint32 result = 4 * (slot + 1);
    for (uint32 i = slot + 1; remaining; ++i)
    {
        if (i >= collision_slots.capacity)
            native_missing(0x8004735C, collision_slots.capacity, i);
        uint32 other = collision_slots.shapes[i].handle;
        if (!other)
            continue;
        CONTACT_PAIR *pair = contact_pair_at(i, slot);
        uint32 previous = pair->flags;
        if (!(previous & 0x8000))
            continue;
        --remaining;
        trace_contact_pair(other, shape, time, pair);
        result = update_contact_schedule(other, shape, pair, previous);
    }
    return result;
}

static uint32 recheck_contacts(uint32 shape, uint32 time)
{
    FUNCTION_MARKER(0x80047140, "SLES_008.65");
    CONTACT_SCHEDULE *schedule = contact_schedule(shape);
    if (schedule->lower_count)
        recheck_lower_contacts(shape, (sint32)time);
    if (schedule->upper_count)
        return recheck_upper_contacts(shape, time);
    return 0;
}

uint32 process_collision_event(uint32 shape, uint32 context, uint32 due)
{
    FUNCTION_MARKER(0x80047B54, "SLES_008.65");
    sint32 time = due;
    CONTACT_SCHEDULE *schedule = contact_schedule(shape);
    uint32 slot = scene_object(shape)->collision_index;
    if (time == schedule->unflagged.time)
    {
        sint32 cutoff = time + 25u;
        if (schedule->flagged.time < cutoff)
            cutoff = schedule->flagged.time;
        CONTACT_CHOICE next = no_contact;
        for (uint32 i = 0; i < slot; ++i)
        {
            uint32 other = collision_slots.shapes[i].handle;
            CONTACT_PAIR *pair = contact_pair_at(slot, i);
            if (!other || pair->flags & 0x8000)
                continue;
            if (cutoff < (sint32)pair->time)
            {
                consider_contact(&next, (sint32)pair->time, (sint32)i);
                continue;
            }
            trace_contact_pair(shape, other, time, pair);
            if (pair->flags & 0x8000)
            {
                ++schedule->lower_count;
                ++collision_slots.shapes[i].schedule.upper_count;
                consider_contact(&schedule->flagged, (sint32)pair->time, (sint32)i);
            }
            else if ((sint32)pair->time < next.time)
            {
                next.index = i;
                next.time = time;
            }
        }
        schedule->unflagged = next;
    }
    if (time != schedule->flagged.time)
    {
        uint32 result = schedule_collision_event(shape);
        native_pump();
        return (sint32)result;
    }
    uint32 index = schedule->flagged.index;
    CONTACT_PAIR *pair = contact_pair_at(slot, index);
    uint32 other = collision_slots.shapes[index].handle;
    uint32 kind = resolve_contact_pair(shape, other, time, pair);
    pair->time = 0x7FFFFF01;
    pair->flags = pair->flags & 0xBFFF7FFF | 0x40000000;
    schedule->flagged = no_contact;
    --schedule->lower_count;
    --collision_slots.shapes[index].schedule.upper_count;
    select_flagged_contact(shape);
    native_pump();
    if (kind)
        notify_contact(shape, other, time, kind);
    if (!(pair->flags & 0x40000000))
        return 0;
    trace_contact_pair(shape, other, time, pair);
    return (sint32)update_contact_schedule(shape, other, pair, 128);
}

COLLISION_SHAPE *collision_shape(uint32 handle)
{
    uint32 index = scene_object(handle)->collision_index;
    if (index >= collision_slots.capacity)
        native_missing(0x800461E8, collision_slots.capacity, index);
    return &collision_slots.shapes[index];
}

static sint32 axis_speed(uint32 node, uint32 axis)
{
    uint32 speed = scene_node(node)->velocity.axis[axis];
    return (sint32)((sint32)speed < 0 ? 0 - speed : speed);
}

static uint32 init_collision_shape(uint32 shape, uint32 owner, const COLLISION_SETUP *setup, uint32 time)
{
    FUNCTION_MARKER(0x800461E8, "SLES_008.65");
    init_scene_object(shape, owner, setup->identifier);
    scene_object(shape)->kind = SCENE_COLLISION;
    uint32 index = reserve_collision_slot();
    COLLISION_SHAPE *slot = &collision_slots.shapes[index];
    slot->handle = shape;
    scene_object(shape)->collision_index = index;
    slot->observer.node = find_typed_part(scene_parent(shape), SCENE_TRANSFORM, setup->node_id);
    slot->suspended = 0;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        slot->radius[axis] = setup->radius[axis] << 8;
        slot->offset[axis] = setup->offset[axis] << 8;
        slot->bound[axis] = slot->peak[axis] = axis_speed(slot->observer.node, axis);
        slot->expiry[axis] = time + 10000;
    }
    slot->category = setup->category;
    slot->combined = 0;
    for (uint32 i = 0; i < 8; ++i)
    {
        slot->masks[i] = setup->masks[i];
        if (i >= 2)
            slot->combined |= slot->masks[i];
    }
    slot->owner = setup->owner;
    slot->part = setup->part;
    slot->callback = setup->callback;
    slot->parameter = setup->parameter;
    init_scene_event(&slot->event, shape);
    slot->event.priority = 2;
    slot->event.handler = process_collision_event;
    slot->last_time = 0x7FFFFF01;
    slot->repeats = 0;
    slot->schedule.lower_count = slot->schedule.upper_count = 0;
    classify_shape_contacts(shape, time);
    slot->observer.notify = update_shape_motion;
    slot->observer.handle = &slot->handle;
    attach_node_observer(&slot->observer);
    return shape;
}

static void classify_contact_pair(uint32 first, uint32 second, CONTACT_PAIR *pair, uint32 time)
{
    FUNCTION_MARKER(0x80046BE8, "SLES_008.65");
    const COLLISION_SHAPE *a = collision_shape(first), *b = collision_shape(second);
    if (!a->suspended && !b->suspended && (a->category & b->combined || b->category & a->combined))
    {
        pair->flags = (a->category & b->masks[0] || b->category & a->masks[0]) ? 9 : 10;
        trace_contact_pair(first, second, time, pair);
        return;
    }
    pair->flags = 128;
    pair->time = 0x7FFFFFFF;
}

uint32 update_shape_motion(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8004670C, "SLES_008.65");
    COLLISION_SHAPE *shape = collision_shape(object);
    uint32 changed = 0;
    if (scene_node(shape->observer.node)->flags & 32)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            sint32 speed = axis_speed(shape->observer.node, axis);
            if (shape->bound[axis] < speed)
            {
                changed = 1;
                shape->bound[axis] = (uint32)speed + (uint32)(speed >> 2);
                shape->expiry[axis] = time + 10000;
            }
            else if (shape->peak[axis] < speed)
                shape->peak[axis] = speed;
            else if ((sint32)time >= shape->expiry[axis])
            {
                shape->bound[axis] = shape->peak[axis];
                shape->expiry[axis] = time + 10000;
                shape->peak[axis] = 0;
            }
        }
    }
    if (changed || scene_node(shape->observer.node)->flags & 64)
        return trace_shape_contacts(object, time);
    return recheck_contacts(object, time);
}

uint32 suspend_collision_shape(uint32 shape)
{
    FUNCTION_MARKER(0x80046544, "SLES_008.65");
    COLLISION_SHAPE *slot = collision_shape(shape);
    if (!slot->suspended)
    {
        clear_shape_contacts(shape);
        detach_node_observer(&slot->observer);
    }
    return ++slot->suspended;
}

uint32 resume_collision_shape(uint32 shape, uint32 time)
{
    FUNCTION_MARKER(0x8004659C, "SLES_008.65");
    COLLISION_SHAPE *slot = collision_shape(shape);
    if (--slot->suspended)
        return slot->suspended;
    classify_shape_contacts(shape, time);
    attach_node_observer(&slot->observer);
    return 2;
}

static uint32 clear_upper_collision_pairs(uint32 shape)
{
    FUNCTION_MARKER(0x80046D98, "SLES_008.65");
    uint32 slot = scene_object(shape)->collision_index;
    for (uint32 i = slot + 1; (sint32)i <= collision_slots.highest; ++i)
    {
        uint32 other = collision_slots.shapes[i].handle;
        if (!other)
            continue;
        CONTACT_PAIR *pair = contact_pair_at(i, slot);
        uint32 previous = pair->flags;
        pair->flags = 128;
        pair->time = 0x7FFFFFFF;
        update_contact_schedule(other, shape, pair, previous);
    }
    return 1;
}

static uint32 cancel_collision_event(uint32 shape)
{
    FUNCTION_MARKER(0x80047B24, "SLES_008.65");
    SCENE_EVENT *event = &collision_shape(shape)->event;
    if (!event->link)
        return 0;
    uint32 result = cancel_event(event);
    native_pump();
    return result;
}

static uint32 clear_shape_contacts(uint32 shape)
{
    FUNCTION_MARKER(0x80046CAC, "SLES_008.65");
    clear_lower_collision_pairs(shape);
    return clear_upper_collision_pairs(shape);
}

static uint32 classify_shape_contacts(uint32 shape, uint32 time)
{
    FUNCTION_MARKER(0x80046914, "SLES_008.65");
    classify_lower_pairs(shape, time);
    return classify_upper_pairs(shape, time);
}

static uint32 trace_shape_contacts(uint32 shape, uint32 time)
{
    FUNCTION_MARKER(0x80046E6C, "SLES_008.65");
    trace_lower_pairs(shape, time);
    return trace_upper_pairs(shape, time);
}

static uint32 detach_collision_shape(uint32 shape)
{
    FUNCTION_MARKER(0x800464BC, "SLES_008.65");
    detach_node_observer(&collision_shape(shape)->observer);
    native_pump();
    if (!collision_shape(shape)->suspended)
        clear_shape_contacts(shape);
    free_collision_slot(scene_object(shape)->collision_index);
    reset_scene_event(&collision_shape(shape)->event);
    native_pump();
    uint32 result = unlink_scene_object(shape);
    native_pump();
    return result;
}

sint32 release_collision_shape(uint32 shape)
{
    FUNCTION_MARKER(0x8004651C, "SLES_008.65");
    detach_collision_shape(shape);
    return (sint32)release_pool_object(shape);
}

uint32 enable_contact_pair(uint32 first, uint32 second, uint32 time)
{
    FUNCTION_MARKER(0x80046660, "SLES_008.65");
    uint32 major = first, minor = second;
    if ((sint32)scene_object(second)->collision_index >= (sint32)scene_object(first)->collision_index)
    {
        major = second;
        minor = first;
    }
    CONTACT_PAIR *record = contact_pair_at(scene_object(major)->collision_index, scene_object(minor)->collision_index);
    uint32 old = record->flags;
    classify_contact_pair(major, minor, record, time);
    return update_contact_schedule(major, minor, record, old);
}

uint32 create_collision_shape(uint32 owner, const COLLISION_SETUP *setup, uint32 time)
{
    FUNCTION_MARKER(0x80046184, "SLES_008.65");
    uint32 result = allocate_pool_object(268);
    init_collision_shape(result, owner, setup, time);
    return result;
}

static uint32 classify_upper_pairs(uint32 object, uint32 state)
{
    FUNCTION_MARKER(0x80046AF8, "SLES_008.65");
    uint32 object_index = scene_object(object)->collision_index;
    uint32 index = object_index + 1;
    while ((sint32)index <= collision_slots.highest)
    {
        uint32 other = collision_slots.shapes[index].handle;
        if (other != 0)
        {
            CONTACT_PAIR *pair = contact_pair_at(index, object_index);
            uint32 previous_flags = pair->flags;
            classify_contact_pair(other, object, pair, state);
            update_contact_schedule(other, object, pair, previous_flags);
        }
        ++index;
    }
    return 1;
}

static uint32 trace_upper_pairs(uint32 object, uint32 state)
{
    FUNCTION_MARKER(0x80047050, "SLES_008.65");
    uint32 object_index = scene_object(object)->collision_index;
    uint32 index = object_index + 1;
    while ((sint32)index <= collision_slots.highest)
    {
        uint32 other = collision_slots.shapes[index].handle;
        if (other != 0)
        {
            CONTACT_PAIR *pair = contact_pair_at(index, object_index);
            uint32 previous_flags = pair->flags;
            trace_contact_pair(other, object, state, pair);
            update_contact_schedule(other, object, pair, previous_flags);
        }
        ++index;
    }
    return 1;
}

sint32 disable_contact_pair(uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x800465E8, "SLES_008.65");
    uint32 larger = first;
    uint32 smaller = second;
    if ((sint32)scene_object(second)->collision_index >= (sint32)scene_object(first)->collision_index)
    {
        larger = second;
        smaller = first;
    }
    CONTACT_PAIR *record = contact_pair_at(scene_object(larger)->collision_index, scene_object(smaller)->collision_index);
    uint32 previous_flags = record->flags;
    record->time = 0x7FFFFFFF;
    record->flags = 128;
    return (sint32)update_contact_schedule(larger, smaller, record, previous_flags);
}
