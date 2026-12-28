#include <stdio.h>
#include <stdlib.h>

#include "collision_slots.h"
#include "sound.h"
#include "game_clock.h"
#include "session.h"
#include "scene_matrices.h"
#include "heap_blocks.h"
#include "xport.h"
#include "sprite_packets.h"
#include "world_grid.h"
#include "actor_slots.h"
#include "psx.h"
#include "actors.h"
#include "native_runtime.h"
#include "actor_motion.h"
#include "actor_lifecycle.h"
#include "actor_damage.h"
#include "player_ship.h"
#include "emplacement.h"
#include "particle_effects.h"
#include "triggers.h"
#include "collectibles.h"
#include "actor_setup.h"
#include "boss_behavior.h"
#include "controls.h"
#include "frame.h"
#include "fixed_angles.h"
#include "profiler.h"
#include "contact_response.h"
#include "actor_events.h"

static uint32 trigger_update_deadlines(uint32 time, uint32 incoming_counter_v0)
{
    FUNCTION_MARKER(0x800BAA1C, "GAME.BIN");
    if ((sint32)incoming_counter_v0 <= 0)
    {
        uint32 result = incoming_counter_v0 - 1;
        actor_schedule.trigger_counter = result;
        return result;
    }
    actor_schedule.trigger_counter = 20;
    uint32 count = map_metadata.trigger_count;
    uint32 index = 0;
    while (index < count)
    {
        MAP_TRIGGER *record = &map_triggers[index];
        if (record->behavior == 3 && record->state)
        {
            if (record->deadline_or_direction && (sint32)time >= (sint32)record->deadline_or_direction)
                activate_trigger(index + 1 & 255, 255, time);
        }
        count = map_metadata.trigger_count;
        ++index;
    }
    return 0;
}

uint32 trigger_tick(uint32 time)
{
    FUNCTION_MARKER(0x800BAA14, "GAME.BIN");
    return trigger_update_deadlines(time, actor_schedule.trigger_counter);
}

static uint32 trigger_reset_table(void)
{
    FUNCTION_MARKER(0x800BB3D4, "GAME.BIN");
    uint32 count = map_metadata.trigger_count;
    uint32 index = 0;
    while (index < count)
    {
        MAP_TRIGGER *record = &map_triggers[index];
        if (record->behavior == 1)
            record->state = record->limit ? 0 : 1;
        record->deadline_or_direction = record->behavior == 4;
        count = map_metadata.trigger_count;
        ++index;
    }
    actor_schedule.trigger_counter = 20;
    return 20;
}

uint32 trigger_init(void)
{
    FUNCTION_MARKER(0x800BB3CC, "GAME.BIN");
    return trigger_reset_table();
}

static void trigger_animate_actor(const MAP_TRIGGER *trigger, const ACTOR_SLOT *record, uint32 time)
{
    if (record->type == 158)
    {
        uint32 object = record->object;
        if (object)
        {
            uint32 state = trigger->state;
            ACTOR_MODEL *properties = actor_model(object);
            uint32 geometry = scene_entry(object)->shape;
            scene_shape(geometry)->model = properties->resources[state ? 3 : 2];
        }
    }
    else if (record->type == 162)
    {
        uint32 object = record->object;
        if (object)
        {
            uint32 node = find_scene_part(scene_parent(scene_entry(object)->node), 0x10086);
            SCENE_ENTRY *entry = scene_entry(object);
            if (!entry->rotation)
            {
                entry->parts.rotation_deadline = time + 500;
                start_node_rotation(&entry->rotation, node, 0x3FFE, 0, 0);
            }
            else
                entry->parts.rotation_deadline += 500;
            entry->parts.trigger_angle ^= 0x8000;
        }
    }
    else if (record->type == 163)
    {
        uint32 object = record->object;
        if (!object)
            return;
        uint32 node = find_scene_part(scene_parent(scene_entry(object)->node), 0x1007B);
        uint32 state = trigger->state;
        SCENE_ENTRY *entry = scene_entry(object);
        if (state)
        {
            stop_node_rotation(entry->rotation);
            NODE_ROTATION *animation = start_node_rotation(&entry->rotation, node, 0x3FFE, 0, 0);
            animation->x = entry->parts.trigger_angle;
            entry->parts.rotation_deadline = time + 500;
            entry->parts.trigger_angle ^= 0x8000;
            node = find_scene_part(scene_parent(scene_entry(object)->node), 0x1007C);
            stop_node_rotation(entry->secondary_rotation);
            sint32 remaining = trigger->deadline_or_direction - time;
            if (!remaining)
            {
                native_missing_value(0x800BA234, "BREAK 7 trigger animation time division by zero");
                return;
            }
            start_node_rotation(&entry->secondary_rotation, node, 0, ((uint32)((sint32)0xFF9C0258 / remaining)), 0);
            uint32 voice = sound_play_at_node(2275, 255, 256, scene_entry(object)->node, time, 1);
            scene_entry(object)->parts.voice = (sint16)voice;
            scene_entry(object)->parts.volume = 255;
        }
        else
        {
            NODE_ROTATION *animation = start_node_rotation(&entry->rotation, node, 0xCCC, 0, 0);
            animation->x = entry->parts.trigger_angle;
            entry->parts.rotation_deadline = time + 166;
            entry->parts.trigger_angle ^= 0x8000;
            sound_stop_voice(scene_entry(object)->parts.voice);
            scene_entry(object)->parts.voice = -1;
            sound_play_at_node(37, 255, 256, scene_entry(object)->node, time, 0);
            stop_node_rotation(entry->secondary_rotation);
        }
    }
}

static uint32 trigger_set_actor_state(const MAP_TRIGGER *input, ACTOR_SLOT *member, uint32 time)
{
    FUNCTION_MARKER(0x800BB9E8, "GAME.BIN");
    uint32 object = member->object;
    if (object)
    {
        uint32 result = request_gate_state(object, input->state ? 14 : 15, time);
        native_pump();
        return result;
    }
    if (input->state)
    {
        member->saved_state = 12;
        member->placement.mode = (uint16)1;
        return 1;
    }
    member->saved_state = 13;
    member->placement.mode = (uint16)0;
    return 13;
}

static uint32 trigger_swap_surface(const MAP_TRIGGER *record, uint32 time)
{
    FUNCTION_MARKER(0x800BAB08, "GAME.BIN");
    GRID_CURSOR cursor;
    locate_grid_cell(record->target, record->row, &cursor);
    uint32 scale = map_metadata.cell_size;
    emit_surface_change(record->target * scale - world_grid.origin_x, world_grid.origin_z - record->row * scale, record->off_surface, record->on_surface, time);
    uint32 value = (uint32)record->state ? record->on_surface : record->off_surface;
    if (value >= map_metadata.surface_count)
        native_missing(0x800BAB08, map_metadata.surface_count, value);
    cursor.cell->surface = (uint8)value;
    uint32 result = refresh_world_cell(&cursor);
    native_pump();
    return result;
}

static uint32 trigger_rotate_surface(const MAP_TRIGGER *record, uint32 delta)
{
    FUNCTION_MARKER(0x800BABEC, "GAME.BIN");
    GRID_CURSOR locals;
    locate_grid_cell(record->target, record->row, &locals);
    uint32 old = locals.cell->elevation;
    locals.cell->elevation = (uint16)(old & 0xFFFC | old + delta & 3);
    uint32 result = refresh_world_cell(&locals);
    native_pump();
    return result;
}

static void trigger_target_group(const MAP_TRIGGER *record, uint32 time)
{
    FUNCTION_MARKER(0x800BAC58, "GAME.BIN");
    XASSERT(record->target <= map_metadata.max_group);
    if (record->target > map_metadata.max_group)
        return;
    ACTOR_SLOT *member = actor_groups[record->target];
    if (!member)
        return;
    do
    {
        if (member->type == 149 || member->type == 153)
            trigger_set_actor_state(record, member, time);
        else if (member->type == 165)
            set_actor_165_trigger(member->object, record->state, time);
        else if (member->type == 37)
            scene_entry(member->object)->parts.state = 4;
        else if (actor_has_flag_8(member))
            clear_actor_flag_8(member);
        else
            set_actor_flag_8(member);
        member = member->group_next;
    } while (member && member != actor_groups[record->target]);
}

static uint32 trigger_request_group(const MAP_TRIGGER *record)
{
    FUNCTION_MARKER(0x800BAD88, "GAME.BIN");
    return spawn_actor_group(record->target);
}

static void trigger_update_group(const MAP_TRIGGER *input, uint32 time)
{
    FUNCTION_MARKER(0x800BADAC, "GAME.BIN");
    uint32 group = input->target;
    XASSERT(group <= map_metadata.max_group);
    if (group > map_metadata.max_group)
        return;
    ACTOR_SLOT *member = actor_groups[group];
    while (member)
    {
        uint32 object = member->object;
        if (object)
        {
            uint32 kind = scene_entry(object)->parts.type;
            if (kind == 48 || kind == 58)
                destroy_emplacement(object, time);
            else if (kind >= 50 && kind <= 72 && !(kind & 1))
                destroy_emplacement(member->object, time);
            else if (kind == 157 || kind == 158)
                start_actor_fall(object, time);
            else if (kind == 240)
                shrink_scaling_actor(object);
            else if (kind == 33)
                sink_actor_before_pickup(object, time);
            else if (kind >= 20 && kind < 32)
                begin_ship_sinking(object, time);
            else if (kind == 11)
                destroy_actor_and_slot(object);
        }
        else
        {
            for (uint32 index = 0; index < ACTOR_SLOT_COUNT; ++index)
            {
                if ((uint32)actor_slots[index].serial == member->serial)
                {
                    if (member->placement.type >= 48 && member->placement.type <= 72 && !(member->placement.type & 1))
                        member->placement.type += 1;
                    else
                        release_actor_slot(index);
                }
            }
        }
        member = member->group_next;
        if (member == actor_groups[group])
            break;
    }
}

static uint32 trigger_spawn_treasure(const MAP_TRIGGER *input, uint32 time)
{
    FUNCTION_MARKER(0x800BB07C, "GAME.BIN");
    uint32 group = input->target;
    XASSERT(group <= map_metadata.max_group);
    if (group > map_metadata.max_group)
        return 0;
    ACTOR_SLOT *member = actor_groups[group];
    uint32 marker = 0;
    uint32 marker_known = 0;
    while (member)
    {
        if (member->type == 149 || member->type == 153)
            trigger_set_actor_state(input, member, time);
        else if (member->type == 235)
        {
            uint32 object = member->object;
            if (object)
            {
                scene_entry(object)->parts.treasure_phase = 1;
                schedule_treasure(member->object, 0, time);
            }
            choose_spawn_cell(member->placement.position.x, member->placement.position.z);
            native_pump();
            marker = member->placement.parameter;
            marker_known = 1;
            member->saved_state = 17;
            member->placement.mode = (uint16)1;
        }
        member = member->group_next;
        if (member == actor_groups[group])
            break;
    }
    uint32 count = map_metadata.placement_count;
    if (!count)
        return count;
    uint32 index = 0;
    do
    {
        ACTOR_PLACEMENT *record = &map_placements[index];
        if ((uint32)record->group == group)
        {
            if (record->type >= 229 && record->type < 231)
            {
                /* Without a marker, retain the descriptor's existing marker value */
                if (marker_known)
                    record->parameter = (uint16)marker;
                if (((uint32)game_options.difficulty != 0 || record->flags & 1) && ((uint32)game_options.difficulty != 1 || record->flags & 2) && ((uint32)game_options.difficulty != 2 || record->flags & 4))
                {
                    if ((uint32)map_metadata.spawn_limit < ((uint32)record->selector))
                    {
                        sint32 slot = (sint16)actor_spawn(record);
                        if ((uint32)slot < ACTOR_SLOT_COUNT)
                        {
                            append_group_actor(record->group, actor_slot_at(slot));
                            actor_slots[slot].placement_index = (uint16)index;
                        }
                    }
                }
            }
        }
        count = map_metadata.placement_count;
        ++index;
    } while (index < count);
    return 0;
}

static void trigger_empty_action(void)
{
    FUNCTION_MARKER(0x800BB3C4, "GAME.BIN");
}

void activate_trigger(uint32 index, uint32 mode, uint32 time)
{
    FUNCTION_MARKER(0x800BA234, "GAME.BIN");
    index &= 255;
    if (!index)
        return;
    XASSERT(index <= map_metadata.trigger_count);
    if (index > map_metadata.trigger_count)
        return;
    MAP_TRIGGER *trigger = &map_triggers[index - 1];
    mode &= 255;
    if (mode != 255)
    {
        if ((uint32)trigger->mode != 3 && (uint32)trigger->mode != mode)
            return;
    }
    if (trigger->mode == 3)
    {
        uint32 player = player_roster.objects[0];
        if (!player)
            return;
        PLAYER_STATE *stats = &scene_entry(player)->parts.player;
        if (stats->marked_group != (uint32)trigger->group)
            return;
        sound_play_resource(30, 128, 15, 15, 256, 0, 0);
        stats->marked_group = (uint8)0;
    }
    if (trigger->action >= 7)
    {
        uint32 x = trigger->target * map_metadata.cell_size - world_grid.origin_x;
        uint32 z = world_grid.origin_z - trigger->row * map_metadata.cell_size;
        sint32 heights[9];
        terrain_sample_cell(heights, x, z);
        sint32 minimum = INT32_MAX;
        sint32 maximum = INT32_MIN;
        for (uint32 sample = 0; sample < 9; ++sample)
        {
            sint32 height = heights[sample];
            if (height < minimum)
                minimum = height;
            if (maximum < height)
                maximum = height;
        }
        COLLISION_BOX bounds = {
            {x,                          (uint32)minimum, z - map_metadata.cell_size},
            {x + map_metadata.cell_size, (uint32)maximum, z                         }
        };
        sint32 blocked = query_world_box(&bounds, 0x182B2, time);
        native_pump();
        if (blocked)
        {
            sound_play_resource(37, 128, 15, 15, 128, 0, 0);
            return;
        }
    }
    if ((uint32)trigger->behavior == 1)
    {
        if ((uint32)trigger->state == (uint32)trigger->limit)
            return;
        trigger->state = trigger->limit;
    }
    else if ((uint32)trigger->behavior == 2)
    {
        trigger->state = (uint32)trigger->state < trigger->limit ? (uint32)trigger->state + 1 : 0;
    }
    else if ((uint32)trigger->behavior == 3)
    {
        if (mode == 255)
        {
            uint32 current = trigger->state;
            if (!current)
                return;
            --current;
            trigger->state = current;
            if (!(current & 255))
                trigger->deadline_or_direction = 0;
            else
                trigger->deadline_or_direction = time + trigger->delay * 500;
        }
        else
        {
            if ((uint32)trigger->state >= (uint32)trigger->limit)
                return;
            uint32 delay = trigger->delay;
            trigger->state += 1;
            trigger->deadline_or_direction = time + delay * 500;
        }
    }
    else if ((uint32)trigger->behavior == 4)
    {
        if (trigger->deadline_or_direction == 1)
        {
            if ((uint32)trigger->state < trigger->limit)
                trigger->state += 1;
            else
            {
                trigger->state -= 1;
                trigger->deadline_or_direction = 0xFFFFFFFF;
            }
        }
        else
        {
            if (trigger->state)
                trigger->state -= 1;
            else
            {
                trigger->state = 1;
                trigger->deadline_or_direction = 1;
            }
        }
    }
    else
        return;
    uint32 group = trigger->group;
    XASSERT(group <= map_metadata.max_group);
    if (group > map_metadata.max_group)
        return;
    ACTOR_SLOT *member = actor_groups[group];
    while (member)
    {
        trigger_animate_actor(trigger, member, time);
        member = member->group_next;
        if (member == actor_groups[trigger->group])
            break;
    }
    switch ((uint32)trigger->action)
    {
        case 1:
            trigger_target_group(trigger, time);
            break;
        case 2:
            if (mode == 255)
                trigger_update_group(trigger, time);
            else
                trigger_request_group(trigger);
            break;
        case 3:
            trigger_update_group(trigger, time);
            break;
        case 4:
            trigger_spawn_treasure(trigger, time);
            break;
        case 5:
            trigger_empty_action();
            break;
        case 8:
            trigger_swap_surface(trigger, time);
            break;
        case 9:
        case 10:
        case 11:
        {
            uint32 delta = trigger->action - 8;
            if (trigger->deadline_or_direction == 0xFFFFFFFF)
                delta = 0 - delta;
            trigger_rotate_surface(trigger, delta);
            break;
        }
    }
    uint32 next = trigger->next;
    if (next)
        activate_trigger(next, mode, time);
}

uint32 reset_trigger_actions(uint32 time)
{
    FUNCTION_MARKER(0x800BB494, "GAME.BIN");
    uint32 count = map_metadata.trigger_count;
    if (!count)
        return count;
    uint32 index = 0;
    do
    {
        MAP_TRIGGER *record = &map_triggers[index];
        while (record->state)
        {
            uint32 type = record->action;
            if (type <= 5 || type == 7)
                record->state = 0;
            else if (type == 8)
            {
                record->state = 0;
                trigger_swap_surface(record, time);
            }
            else if (type >= 9 && type <= 11)
            {
                --record->state;
                trigger_rotate_surface(record, 8 - type);
            }
        }
        count = map_metadata.trigger_count;
        ++index;
    } while ((sint32)index < (sint32)count);
    return 0;
}

uint32 request_gate_state(uint32 object, uint32 requested, uint32 time)
{
    FUNCTION_MARKER(0x800966EC, "GAME.BIN");
    uint32 previous = scene_entry(object)->parts.state;
    if (previous == requested)
        return previous;
    if (requested != 14 && requested != 15)
        return 15;
    if (requested == 14)
    {
        ACTOR_SLOT *slot = require_actor_slot(object);
        slot->placement.mode = 1;
        if (scene_entry(object)->parts.state == 12)
            return 25;
        uint32 active = (scene_entry(object)->event.link != NULL);
        scene_entry(object)->parts.update_period = (sint16)25;
        if (active)
            cancel_event(&scene_entry(object)->event);
        schedule_default_actor_event(object, 0, time);
        scene_entry(object)->parts.state = requested;
        return sound_play_at_node(279, 128, 256, scene_entry(object)->node, time, 0);
    }
    uint32 parent = scene_entry(object)->parts.offset_child;
    SCENE_POSITION *position = world_position_ref(scene_node(scene_entry(parent)->node), time);
    uint32 x = position->x, y = position->y, z = position->z;
    COLLISION_BOX bounds = {
        {x - 4500, y - 100, z - 4500},
        {x + 4500, y + 100, z + 4500}
    };
    sint32 hit = query_world_box(&bounds, 0x400080A0, time);
    native_pump();
    ACTOR_SLOT *slot = require_actor_slot(object);
    slot->placement.mode = 0;
    if (!hit)
    {
        if (scene_entry(object)->parts.state != 13)
        {
            uint32 shape = scene_entry(parent)->collision;
            if (collision_shape(shape)->suspended)
                resume_collision_shape(shape, time);
            uint32 active = (scene_entry(object)->event.link != NULL);
            scene_entry(object)->parts.update_period = (sint16)25;
            if (active)
                cancel_event(&scene_entry(object)->event);
            schedule_default_actor_event(object, 0, time);
            scene_entry(object)->parts.state = requested;
        }
        return sound_play_at_node(279, 128, 256, scene_entry(object)->node, time, 0);
    }
    uint32 active = (scene_entry(object)->event.link != NULL);
    scene_entry(object)->parts.update_period = (sint16)25;
    if (active)
        cancel_event(&scene_entry(object)->event);
    schedule_default_actor_event(object, 0, time + 25);
    scene_entry(object)->parts.state = 38;
    return 38;
}

static uint32 move_gate_collider(uint32 object, uint32 x, uint32 y, uint32 z, uint32 time)
{
    FUNCTION_MARKER(0x80095EEC, "GAME.BIN");
    uint32 parent = scene_entry(object)->parts.offset_child;
    SCENE_POSITION origin = advance_node_position(scene_entry(parent)->node, time);
    uint32 distance;
    switch ((sint16)scene_entry(object)->parts.body_heading)
    {
        case 0:
            distance = x - origin.x;
            break;
        case 16384:
            distance = origin.z - z;
            break;
        case -32768:
            distance = origin.x - x;
            break;
        case -16384:
            distance = z - origin.z;
            break;
        default:
            /* Only cardinal orientations define the original movement distance */
            return 0;
    }
    sint32 absolute = (sint32)distance < 0 ? (sint32)(0 - distance) : (sint32)distance;
    uint32 state = scene_entry(object)->parts.state;
    SCENE_VELOCITY velocity = {0};
    uint32 update = 0;
    if (state == 38)
    {
        if (absolute >= 4000)
        {
            uint32 effect = scene_entry(parent)->collision;
            if (!collision_shape(effect)->suspended)
                suspend_collision_shape(effect);
            set_node_velocity(scene_entry(parent)->node, (SCENE_VELOCITY){0});
        }
        else if (absolute < 51)
        {
            scene_entry(object)->parts.state = 13;
            set_node_velocity(scene_entry(parent)->node, (SCENE_VELOCITY){0});
        }
    }
    else if (state == 14 || state == 15)
    {
        if (state == 14 && absolute >= 4000)
        {
            uint32 effect = scene_entry(parent)->collision;
            if (!collision_shape(effect)->suspended)
                suspend_collision_shape(effect);
            scene_entry(object)->parts.state = 12;
        }
        else if (state == 15 && absolute < 51)
        {
            scene_entry(object)->parts.state = 13;
        }
        else
        {
            sint32 orientation = (sint16)require_actor_slot(object)->placement.heading;
            uint32 speed = state == 14 ? 1000 : (uint32)-1000;
            if (orientation == -32768)
                velocity.x = speed;
            else if (orientation == 0)
                velocity.x = 0 - speed;
            else if (orientation == 16384)
                velocity.z = speed;
            else if (orientation == -16384)
                velocity.z = 0 - speed;
        }
        update = 1;
        set_node_velocity(scene_entry(parent)->node, velocity);
    }
    if (update)
    {
        if ((scene_entry(object)->event.link != NULL))
            cancel_event(&scene_entry(object)->event);
        schedule_default_actor_event(object, 0, time + scene_entry(object)->parts.update_period);
    }
    return (uint32)(sint32)(sint16)distance;
}

uint32 update_gate_panels(uint32 object, uint32 x, uint32 y, uint32 z, uint32 time)
{
    FUNCTION_MARKER(0x80095DD4, "GAME.BIN");
    const ACTOR_PARTS *parts = &scene_entry(object)->parts;
    set_object_time(scene_entry(object)->node, time);
    set_object_time(scene_entry(scene_entry(object)->parts.attachments[1])->node, time);
    set_object_time(scene_entry(parts->offset_child)->node, time);
    uint32 distance = move_gate_collider(object, x, y, z, time);
    sint32 angle = (sint16)distance * parts->gate_angle / 4000;
    MATRIX matrix = heading_basis((uint16)(scene_entry(object)->parts.body_heading - (uint32)angle));
    set_node_basis(scene_entry(object)->node, &matrix);
    matrix = heading_basis((uint16)((uint32)angle + scene_entry(object)->parts.body_heading));
    uint32 result = set_node_basis(scene_entry(scene_entry(object)->parts.attachments[1])->node, &matrix);
    scene_entry(object)->last_update = time;
    return result;
}

uint32 tick_gate(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x80095D2C, "GAME.BIN");
    uint32 elapsed = time - scene_entry(object)->last_update;
    uint32 result = 38;
    if (scene_entry(object)->parts.state == 38)
        result = request_gate_state(object, 15, time);
    if (elapsed)
    {
        const ACTOR_PLACEMENT *row = actor_placement(object);
        result = update_gate_panels(object, row->position.x, row->position.y, row->position.z, time);
    }
    return result;
}
