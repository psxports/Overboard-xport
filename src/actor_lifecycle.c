#include <stdlib.h>
#include <string.h>

#include "actor_lifecycle.h"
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
#include "navigation.h"
#include "actor_setup.h"
#include "contact_response.h"
#include "particle_effects.h"
#include "actor_motion.h"
#include "model_files.h"
#include "actor_animation.h"
#include "scene_graph.h"
#include "actor_damage.h"
#include "actor_definitions.h"
#include "grid_effects.h"
#include "actor_events.h"
#include "actor_models.h"
#include "boss_behavior.h"
#include "scene_effects.h"

void destroy_scene_entries(void)
{
    FUNCTION_MARKER(0x800954CC, "GAME.BIN");
    while (scene_lists.first_object)
    {
        SCENE_ENTRY *entry = scene_lists.first_object;
        entry->destroy(entry->object);
        native_pump();
    }
}

uint32 spawn_actor_group(uint32 group)
{
    FUNCTION_MARKER(0x800A4E4C, "GAME.BIN");
    if (!map_metadata.placement_count)
        return 0;
    uint32 index = 0;
    for (;;)
    {
        ACTOR_PLACEMENT *entry = &map_placements[index];
        if ((uint32)entry->group == group)
        {
            if (((uint32)game_options.difficulty != 0 || entry->flags & 1) && ((uint32)game_options.difficulty != 1 || entry->flags & 2) && ((uint32)game_options.difficulty != 2 || entry->flags & 4) && map_metadata.spawn_limit < (uint32)entry->selector)
            {
                if (entry->type != 250)
                {
                    if (entry->type == 5)
                        entry->type = 3;
                    if (entry->type - 169 >= 2)
                    {
                        uint32 slot = actor_spawn(entry);
                        if (slot < ACTOR_SLOT_COUNT)
                        {
                            append_group_actor(entry->group, actor_slot_at(slot));
                            actor_slots[slot].placement_index = (uint16)index;
                        }
                    }
                }
            }
        }
        ++index;
        if ((sint32)index >= map_metadata.placement_count)
            return 0;
    }
}

uint32 actor_activate_last(uint32 time)
{
    FUNCTION_MARKER(0x800AEEE8, "GAME.BIN");
    uint32 slot = actor_sequence.last_slot;
    if (slot >= ACTOR_SLOT_COUNT)
        return 0;
    if (actor_slots[slot].activity != 2)
        activate_actor_slot(slot, time);
    slot = actor_sequence.last_slot;
    if (slot >= ACTOR_SLOT_COUNT)
        return 0;
    return actor_slot_at(slot)->object;
}

uint32 release_actor_group_and_health_bar(uint32 object)
{
    FUNCTION_MARKER(0x800A2C8C, "GAME.BIN");
    spawn_map_selection(1);
    ACTOR_SLOT *slot = require_actor_slot(object);
    ACTOR_SLOT *child = slot->group_next;
    if (child)
    {
        unlink_group_actor(child);
        unlink_group_actor(require_actor_slot(object));
        slot = require_actor_slot(object);
    }
    level_hud.health = 0;
    uint32 result = (uint32)(slot - actor_slots) * 104;
    slot->placement.group = 0;
    return result;
}

uint32 activate_nearby_actor(uint32 time, uint32 distance, uint32 slot, uint32 threshold)
{
    FUNCTION_MARKER(0x800AEE18, "GAME.BIN");
    ACTOR_SLOT *actor = actor_slot_at(slot);
    if ((actor->activity & 0xF0u) != 0)
    {
        uint32 result = actor->activity - 16;
        actor->activity = (uint8)result;
        return result;
    }
    if (distance < threshold)
    {
        return activate_actor_slot(slot, time);
    }
    if (actor->type == 33)
        return 1;
    if (actor->type != 229)
        return 229;
    uint32 elapsed = time - actor->created_time + 1000;
    if ((sint32)((uint32)actor->placement.parameter) < (sint32)elapsed)
        return actor_slot_clear(slot);
    return elapsed;
}

uint32 deactivate_distant_actor(uint32 time, uint32 distance, uint32 slot, uint32 threshold)
{
    FUNCTION_MARKER(0x800AEEB8, "GAME.BIN");
    if (distance < threshold)
        return time;
    return deactivate_actor_slot(slot, time);
}

uint32 activate_actor_slot(uint32 slot, uint32 time)
{
    FUNCTION_MARKER(0x800AE36C, "GAME.BIN");
    ACTOR_SLOT *actor = actor_slot_at(slot);
    uint32 object = create_actor(scene_object_root, &actor->placement, time);
    if (object == 0)
        return 0;
    scene_entry(object)->slot = actor;
    uint32 state = actor->saved_state;
    if (state != 16)
        scene_entry(object)->parts.state = state;
    else
    {
        if (actor->type == 224)
        {
            uint32 random = scene_random15();
            native_pump();
            actor->saved_x = (sint32)random / 64 - 256u;
            random = scene_random15();
            native_pump();
            actor->saved_z = (sint32)random / 64 - 256u;
            actor->placement.mode = (uint16)256;
        }
        else if (actor->type == 238)
        {
            uint32 random = scene_random15();
            native_pump();
            actor->saved_x = (((random & 0x7FFF) >> 8) - 64) << 2;
            random = scene_random15();
            native_pump();
            actor->saved_z = (((random & 0x7FFF) >> 8) - 64) << 2;
        }
        switch (actor->type)
        {
            case 3u:
            case 4u:
            case 10u:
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
            case 33u:
            case 36u:
            case 40u:
            case 48u:
            case 50u:
            case 52u:
            case 54u:
            case 56u:
            case 58u:
            case 60u:
            case 62u:
            case 64u:
            case 66u:
            case 70u:
            case 157u:
            case 158u:
            case 159u:
            case 162u:
            case 163u:
            case 165u:
            case 172u:
            case 173u:
            case 235u:
            case 236u:
            case 243u:
            case 244u:
            case 245u:
            case 246u:
            {
                MODEL_EXTENTS bounds = model_extents(scene_shape(scene_entry(object)->shape)->model);
                native_pump();
                uint32 height = ((sint16)((bounds.width + bounds.height) / 2));
                emit_height_effect_489(scene_entry(object)->node, height, time);
                native_pump();
                break;
            }
            default:
                break;
        }
    }
    actor->activity = 2;
    actor->object = object;
    if ((scene_entry(object)->parts.link_flags & 2u) != 0)
    {
        restore_decay_counter(object, actor->created_time, time);
        native_pump();
    }

    uint32 type = actor->type;
    switch (type)
    {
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
            if (actor->respawn_flags == 1 && scene_entry(object)->event.link != NULL)
                cancel_event(&scene_entry(object)->event);
            break;
        case 4u:
            launch_toward_player(object, 0, time);
            native_pump();
            scene_entry(object)->last_update = time;
            break;
        case 224u:
        case 238u:
        {
            if (type == 224)
            {
                uint32 shape = scene_entry(object)->shape;
                uint32 height = actor->placement.mode;
                scene_shape(shape)->scale = (uint16)height;
                shape = scene_entry(object)->shape;
                resize_actor_224(object, (uint32)(sint32)(sint16)scene_shape(shape)->scale, time);
                native_pump();
                uint32 child = scene_entry(object)->parts.attachments[0];
                if (child != 0)
                    set_shape_scale(scene_entry(child)->shape, (uint32)(sint32)(sint16)scene_shape(scene_entry(object)->shape)->scale);
            }
            SCENE_VELOCITY velocity = {actor->saved_x, 0, actor->saved_z};
            set_object_time(scene_entry(object)->node, time);
            set_node_velocity(scene_entry(object)->node, velocity);
            invalidate_object_matrix(scene_entry(object)->node);
            scene_entry(object)->last_update = time;
            break;
        }
        case 158u:
        {
            ACTOR_PLACEMENT *record = actor_placement(object);
            native_pump();
            uint32 index = record->trigger;
            XASSERT(index <= map_metadata.trigger_count);
            if (index > map_metadata.trigger_count)
                native_missing(0x800AE36C, map_metadata.trigger_count, index);
            const ACTOR_MODEL *descriptor = actor_model(object);
            uint32 enabled = index != 0 && map_triggers[index - 1].state != 0;
            uint32 shape = scene_entry(object)->shape;
            uint32 model = descriptor->resources[enabled ? 3 : 2];
            scene_shape(shape)->model = model;
            break;
        }
        case 162u:
        {
            ACTOR_PLACEMENT *record = actor_placement(object);
            native_pump();
            uint32 index = record->trigger;
            XASSERT(index <= map_metadata.trigger_count);
            if (index > map_metadata.trigger_count)
                native_missing(0x800AE36C, map_metadata.trigger_count, index);
            if (index != 0 && map_triggers[index - 1].state != 0)
            {
                uint32 node = find_scene_part(scene_parent(scene_entry(object)->node), 0x10086);
                native_pump();
                MATRIX orientation = identity_q14;
                rotate_basis(&orientation, ROTATE_X, 0x8000);
                store_node_basis(node, &orientation);
                invalidate_object_matrix(node);
            }
            break;
        }
        case 163u:
        {
            ACTOR_PLACEMENT *record = actor_placement(object);
            native_pump();
            uint32 index = record->trigger;
            XASSERT(index <= map_metadata.trigger_count);
            if (index > map_metadata.trigger_count)
                native_missing(0x800AE36C, map_metadata.trigger_count, index);
            if (index == 0 || map_triggers[index - 1].state == 0)
                break;
            uint32 node = find_scene_part(scene_parent(scene_entry(object)->node), 0x1007B);
            set_object_time(node, time);
            MATRIX basis = identity_q14;
            rotate_basis(&basis, ROTATE_X, 0x8000);
            set_node_basis(node, &basis);
            scene_entry(object)->parts.trigger_angle = 0x8000;
            node = find_scene_part(scene_parent(scene_entry(object)->node), 0x1007C);
            set_object_time(node, time);
            index = record->trigger;
            XASSERT(index <= map_metadata.trigger_count);
            if (index > map_metadata.trigger_count)
                native_missing(0x800AE36C, map_metadata.trigger_count, index);
            if (!index)
                native_missing(0x800AE36C, 1, index);
            const MAP_TRIGGER *entry = &map_triggers[index - 1];
            uint32 duration = entry->delay * 500;
            if (duration == 0)
                return native_missing_value(0x800AE36C, "BREAK 7 actor duration division by zero");
            uint32 rate = (sint32)0xFF9C0258 / (sint32)duration;
            uint32 numerator = (uint32)((sint32)(duration - (entry->deadline_or_direction - time)) / 1000) << 16;
            sint32 denominator = duration / 1000;
            if (denominator == 0)
                return native_missing_value(0x800AE36C, "BREAK 7 actor phase division by zero");
            if (denominator == -1 && numerator == 0x80000000)
                return native_missing_value(0x800AE36C, "BREAK 6 actor phase division overflow");
            uint32 phase = (sint32)numerator / denominator;
            NODE_ROTATION *rotation = start_node_rotation(&scene_entry(object)->secondary_rotation, node, 0, rate, 0);
            native_pump();
            rotation->y = (uint16)(0 - phase);
            uint32 voice = sound_play_at_node(2275, 255, 256, scene_entry(object)->node, time, 1);
            native_pump();
            uint32 artic = scene_entry(object)->node;
            scene_entry(object)->parts.voice = (sint16)voice;
            scene_entry(object)->parts.volume = 255;
            invalidate_object_matrix(artic);
            break;
        }
        default:
            if ((type == 2 || type >= 20 && type < 32) && scene_entry(object)->parts.state == 3)
            {
                if (scene_entry(object)->event.link != NULL)
                    cancel_event(&scene_entry(object)->event);
                scene_entry(object)->grid_effect.order_slot = 1;
                uint32 rotation_node = scene_entry(object)->node;
                native_pump();
                uint32 random = scene_random15();
                native_pump();
                MATRIX orientation = identity_q14;
                rotate_basis(&orientation, ROTATE_X, (uint16)((random & 0x1FFF) + 4096));
                store_node_basis(rotation_node, &orientation);
                invalidate_object_matrix(scene_entry(object)->node);
                SCENE_POSITION position = advance_node_position(scene_entry(object)->node, time);
                position.y = 0xFFFFF600;
                set_node_position(scene_entry(object)->node, position, time);
                invalidate_object_matrix(scene_entry(object)->node);
                suspend_collision_shape(scene_entry(object)->collision);
                increment_effect_counter(&scene_entry(scene_entry(object)->parts.attachments[0])->grid_effect);
                native_pump();
                set_sunken_ship_model(object);
                native_pump();
            }
            break;
    }
    if ((actor_activation_flags(actor->placement.type) & 1) != 0)
        link_active_actor(actor);
    return object;
}

ACTOR_SCHEDULE actor_schedule;
SPAWN_EXTENTS spawn_extents;

static uint32 actor_scan_after_delay(uint32 time, uint32 flags, uint32 delay)
{
    FUNCTION_MARKER(0x800AE100, "GAME.BIN");
    if ((sint32)delay > 0)
    {
        --delay;
        actor_schedule.scan_delay = delay;
        return delay;
    }
    uint32 counter = actor_schedule.scan_phase + 1;
    actor_schedule.scan_phase = (uint16)counter;
    uint32 result = flags & 1;
    if (((sint16)counter) % 15 != 0 && result == 0)
        return result;
    result = player_roster.objects[0];
    if (result == 0)
        return result;
    uint32 threshold = game_session.player_count == 1 ? 53900 : 960000;
    set_object_time(scene_entry(player_roster.objects[0])->node, time);
    SCENE_POSITION player_position = node_world_position(scene_entry(player_roster.objects[0])->node, time);
    result = actor_schedule.scan_last_slot;
    if ((sint32)result >= 0)
    {
        uint32 slot = 0;
        do
        {
            if (actor_slots[slot].type != 0 && (actor_activation_flags(actor_slots[slot].placement.type) & 1) != 0)
            {
                uint32 kind = actor_slots[slot].activity & 15;
                if (kind == 1)
                {
                    activate_nearby_actor(time, approximate_distance_xz(player_position.x, player_position.z, actor_slots[slot].placement.position.x, actor_slots[slot].placement.position.z), slot, threshold);
                }
                else if (kind == 2 && game_session.player_count == 1)
                {
                    uint32 distance;
                    if ((flags & 2) != 0)
                        distance = threshold * 10;
                    else
                    {
                        uint32 object = actor_slots[slot].object;
                        SCENE_POSITION actor_position = node_world_position(scene_entry(object)->node, time);
                        distance = approximate_distance_xz(player_position.x, player_position.z, actor_position.x, actor_position.z);
                    }
                    deactivate_distant_actor(time, distance, slot, 55000);
                }
            }
            uint32 maximum = actor_schedule.scan_last_slot;
            ++slot;
            result = (sint32)maximum < (sint32)slot;
        } while (result == 0);
    }
    return result;
}

uint32 actor_scan_tick(uint32 time, uint32 flags)
{
    FUNCTION_MARKER(0x800AE0F8, "GAME.BIN");
    return actor_scan_after_delay(time, flags, actor_schedule.scan_delay);
}

uint32 actor_list_eligible(const ACTOR_SLOT *actor)
{
    FUNCTION_MARKER(0x800AF07C, "GAME.BIN");
    uint32 resource = actor->type;
    if (resource < 235)
    {
        if (resource >= 233 || resource == 168)
            return 0;
        if (resource >= 169)
            return resource != 175;
        return resource != 160;
    }
    return resource != 237 && resource != 240;
}

uint32 link_active_actor(ACTOR_SLOT *actor)
{
    FUNCTION_MARKER(0x800AEF70, "GAME.BIN");
    uint32 result = actor_list_eligible(actor) << 16;
    if (result != 0)
    {
        ACTOR_SLOT *previous = actor_schedule.first_active;
        uint32 count = actor_schedule.linked_count;
        actor_schedule.first_active = actor;
        result = count + 1;
        actor->next_active = previous;
        actor_schedule.linked_count = (uint16)result;
    }
    return result;
}

uint32 actor_scan_init(void)
{
    FUNCTION_MARKER(0x800AE0C4, "GAME.BIN");
    actor_schedule.scan_delay = 0;
    actor_schedule.scan_phase = (uint16)0;
    actor_schedule.first_active = 0;
    actor_schedule.linked_count = (uint16)0;
    actor_schedule.scan_last_slot = ACTOR_SLOT_COUNT - 1u;
    return ACTOR_SLOT_COUNT - 1u;
}

void register_actor_parts(uint32 object, uint32 context, const ACTOR_PLACEMENT *initial, const ACTOR_PARTS *parts)
{
    FUNCTION_MARKER(0x800BD7E4, "GAME.BIN");
    const ACTOR_DEFINITION *properties = actor_definition(parts->type, 0);
    native_pump();
    scene_object(object)->kind = SCENE_ACTOR;
    uint32 data = properties->scene_data;
    SCENE_ENTRY *entry = register_scene_entry(object, data, destroy_actor_and_slot, context);
    entry->initial_placement = *initial;
    entry->parts = *parts;
    native_pump();
    for (uint32 i = 0; i < 3; ++i)
    {
        uint32 attachment = entry->parts.attachments[i];
        if (attachment)
        {
            if (i)
                create_scene_record(attachment, 0);
            register_scene_entry(attachment, data, retain_actor_attachment, context);
            native_pump();
        }
    }
}

SCENE_ENTRY *scene_entry(uint32 object)
{
    SCENE_ENTRY *entry = scene_object(object)->entry;
    if (!entry)
        native_missing(0x800BD7E4, 1, object);
    return entry;
}

const ACTOR_PLACEMENT *initial_actor_placement(uint32 object)
{
    return &scene_entry(object)->initial_placement;
}

PROJECTILE *projectile_state(uint32 object)
{
    return &scene_entry(object)->projectile;
}

ACTOR_SLOT *projectile_shooter(uint32 object)
{
    ACTOR_SLOT *shooter = projectile_state(object)->shooter;
    XASSERT(shooter);
    if (!shooter)
        native_missing(0x800B66C4, 1, object);
    return shooter;
}

ACTOR_WEAPON *actor_weapon(uint32 object)
{
    return &scene_entry(object)->weapon;
}

ACTOR_MODEL *actor_model(uint32 object)
{
    return scene_entry(object)->model;
}

ACTOR_HEADING *actor_heading(uint32 object)
{
    return (scene_entry(object)->parts.flags & 4) ? &scene_entry(object)->parts.heading : NULL;
}

ACTOR_SLOT *require_actor_slot(uint32 object)
{
    ACTOR_SLOT *slot = scene_entry(object)->slot;
    XASSERT(slot);
    if (!slot)
        native_missing(0x800CBA00, ACTOR_SLOT_COUNT, UINT32_MAX);
    return slot;
}

sint32 actor_slot_index(uint32 object)
{
    const ACTOR_SLOT *slot = scene_entry(object)->slot;
    return slot ? (sint32)(slot - actor_slots) : -1;
}

uint32 actor_storage_size(uint32 flags)
{
    FUNCTION_MARKER(0x800BCBB8, "GAME.BIN");
    flags &= 0x3FFFFFFF;
    uint32 size = (flags & 1) != 0 ? 472 : 352;
    if ((flags & 2) != 0)
        size += 140;
    if ((flags & 4) != 0)
        size += 16;
    if ((flags & 8) != 0)
        size += 28;
    if ((flags & 0x10) != 0)
        size += 20;
    if ((flags & 0x40) != 0)
        size += 28;
    if ((flags & 0x80) != 0)
        size += 8;
    if ((flags & 0x200) != 0)
        size += 32;
    if ((flags & 0x400) != 0)
        size += 196;
    if ((flags & 0x1000) != 0)
        size += 92;
    if ((flags & 0x2000) != 0)
        size += 24;
    if ((flags & 0x8000) != 0)
        size += 12;
    if ((flags & 0x20000) != 0)
        size += 8;
    if ((flags & 0x40000) != 0)
        size += 16;
    if ((flags & 0x100000) != 0)
        size += 8;
    if ((flags & 0x200000) != 0)
        size += 188;
    if ((flags & 0x400000) != 0)
        size += 8;
    if ((flags & 0x800000) != 0)
        size += 24;
    if ((flags & 0x4000) != 0)
        size += 20;
    if ((flags & 0x1000000) != 0)
        size += 12;
    if ((flags & 0x2000000) != 0)
        size += 104;
    if ((flags & 0x4000000) != 0)
        size += 208;
    if ((flags & 0x8000000) != 0)
        size += 312;
    if ((flags & 0x10000000) != 0)
        size += 16;
    if ((flags & 0x100) != 0)
        size += 4;
    return size;
}

void reset_scene_entries(void)
{
    FUNCTION_MARKER(0x80095494, "GAME.BIN");
    clear_event_queue();
    grid_heading = NULL;
    reset_scene_effects();
    reset_node_rotations();
    reset_scene_objects(scene_object_root);
    world_grid.registered_effects = NULL;
    world_grid.surface_effects = NULL;
    clear_effect_workspace();
    while (scene_lists.first_object)
    {
        SCENE_ENTRY *entry = scene_lists.first_object;
        scene_lists.first_object = entry->next;
        free(entry);
    }
    scene_lists.last_object = NULL;
    reset_terrain_colliders();
}

void stop_node_rotation(NODE_ROTATION *rotation)
{
    FUNCTION_MARKER(0x800A9E48, "GAME.BIN");
    if (!rotation)
        return;
    NODE_ROTATION **link = &actor_schedule.rotation_head;
    while (*link && *link != rotation)
    {
        link = &(*link)->next;
    }
    if (!*link)
        return;
    *link = rotation->next;
    if (*rotation->owner == rotation)
        *rotation->owner = NULL;
    free(rotation);
}

void reset_node_rotations(void)
{
    while (actor_schedule.rotation_head)
    {
        stop_node_rotation(actor_schedule.rotation_head);
    }
}

void release_node_rotations(SCENE_ENTRY *entry)
{
    NODE_ROTATION *rotation = actor_schedule.rotation_head;
    while (rotation)
    {
        NODE_ROTATION *next = rotation->next;
        if (rotation->owner == &entry->rotation || rotation->owner == &entry->secondary_rotation)
            stop_node_rotation(rotation);
        rotation = next;
    }
}

uint32 unlink_active_actor(ACTOR_SLOT *actor)
{
    FUNCTION_MARKER(0x800AEFCC, "GAME.BIN");
    uint32 result = actor_list_eligible(actor) << 16;
    if (result == 0 || !actor_schedule.first_active)
        return result;
    ACTOR_SLOT **link = &actor_schedule.first_active;
    while (*link != actor)
    {
        link = &(*link)->next_active;
        if (!*link)
            return 0;
    }
    result = actor_schedule.linked_count - 1;
    *link = actor->next_active;
    actor->next_active = 0;
    actor_schedule.linked_count = (uint16)result;
    return result;
}

uint32 release_actor_slot(uint32 slot)
{
    FUNCTION_MARKER(0x800A0B6C, "GAME.BIN");
    slot = (sint32)(sint16)slot;
    if (slot == UINT32_MAX)
        return UINT32_MAX;
    unlink_group_actor(actor_slot_at(slot));
    return actor_slot_clear(slot);
}

/* These cleanup callsites do not consume an original return carrier */

static void release_actor_components(uint32 object)
{
    FUNCTION_MARKER(0x800BC8D8, "GAME.BIN");
    if (object == 0)
        return;
    GRID_EFFECT *behavior = &scene_entry(object)->grid_effect;
    if (behavior->handle)
    {
        release_object_effect(behavior);
        native_pump();
    }
    uint32 geometry = scene_entry(object)->collision;
    if (geometry != 0)
        release_collision_shape(geometry);
    uint32 node = scene_entry(object)->node;
    if (node != 0)
        release_node_tree(node);
    unregister_scene_entry(object);
    unlink_scene_object(object);
}

static uint32 release_actor_parts(uint32 object)
{
    FUNCTION_MARKER(0x800BC958, "GAME.BIN");
    const ACTOR_PARTS *actor = &scene_entry(object)->parts;
    uint32 type = actor->type;
    const uint32 *attachments = actor->attachments;
    uint32 parts[4];
    parts[0] = object;
    parts[1] = attachments[0];
    parts[2] = attachments[1];
    parts[3] = attachments[2];
    if ((sint32)actor->flags < 0)
        release_terrain_collider(scene_entry(object)->terrain);
    free_geometry_object(scene_entry(object)->shape);
    for (uint32 index = 0; index < 4; ++index)
    {
        if (index != 0)
            free_geometry_object(scene_entry(parts[index])->shape);
        const ACTOR_DEFINITION *properties = actor_definition(type, index);
        if ((properties->model_flags & 64) != 0)
            scene_entry(parts[index])->node = 0;
        release_actor_components(parts[index]);
        if (index == 3 || parts[index + 1] == 0)
            return 0;
    }
    return 0;
}

static uint32 release_actor_behavior(uint32 object)
{
    FUNCTION_MARKER(0x800BE25C, "GAME.BIN");
    sound_stop_voice(scene_entry(object)->parts.voice);
    scene_entry(object)->parts.voice = -1;
    uint32 type = scene_entry(object)->parts.type;
    uint32 index;
    ACTOR_CHILD *children = scene_entry(object)->parts.children;
    switch (type)
    {
        case 20:
        case 21:
        case 22:
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
        case 28:
        case 29:
        case 30:
        case 31:
        case 255:
            extinguish_actor(object);
            native_pump();
            break;
        case 32:
            release_turret_shapes();
            native_pump();
            release_collision_shape(scene_entry(object)->parts.extra_collision);
            find_scene_part(scene_parent(scene_entry(object)->node), 0x101D2);
            stop_node_rotation(scene_entry(object)->rotation);
            native_pump();
            break;
        case 33:
        case 36:
            index = children[0].index;
            if (index != 255)
                destroy_actor_and_slot(*child_slot_at(index));
            if (type == 33)
            {
                index = children[1].index;
                if (index != 255)
                    destroy_actor_and_slot(*child_slot_at(index));
            }
            release_actor_animation(object);
            native_pump();
            break;
        case 38:
            children = scene_entry(scene_entry(object)->parts.child_parent)->parts.children;
            index = scene_entry(object)->parts.contact.serial;
            if (index == children[0].serial)
            {
                *child_slot_at(children[0].index) = 0;
                children[0].index = 255;
            }
            else if (index == children[1].serial)
            {
                *child_slot_at(children[1].index) = 0;
                children[1].index = 255;
            }
            break;
        case 39:
        case 40:
        {
            SCENE_ENTRY *entry = scene_entry(object);
            if (entry->rotation)
            {
                stop_node_rotation(entry->rotation);
                native_pump();
            }
            break;
        }
        case 41:
            release_actor_animation(object);
            native_pump();
            break;
        case 156:
        {
            PICKUP_TRACKER *tracker = &scene_entry(object)->parts.tracker;
            if (tracker->voice != -1)
            {
                sound_stop_voice(tracker->voice);
                tracker->voice = -1;
            }
            break;
        }
        case 159:
            stop_node_rotation(scene_entry(object)->rotation);
            native_pump();
            index = scene_entry(object)->parts.children[0].index;
            if (index != 255)
                destroy_actor_and_slot(*child_slot_at(index));
            break;
        case 162:
        case 163:
        {
            SCENE_ENTRY *entry = scene_entry(object);
            if (entry->rotation)
            {
                stop_node_rotation(entry->rotation);
                native_pump();
            }
            if (entry->secondary_rotation)
            {
                stop_node_rotation(entry->secondary_rotation);
                native_pump();
            }
            break;
        }
        case 165:
        case 229:
        case 230:
            stop_node_rotation(scene_entry(object)->rotation);
            native_pump();
            break;
        default:
            break;
    }
    return update_sound_voices();
}

static void release_offset_child(uint32 object)
{
    FUNCTION_MARKER(0x80096360, "GAME.BIN");
    ACTOR_PARTS *parts = &scene_entry(object)->parts;
    uint32 child = parts->offset_child;
    if (!child)
        return;
    release_actor_behavior(child);
    release_actor_parts(child);
    release_pool_object(child);
    parts->offset_child = 0;
}

static uint32 destroy_active_actor(uint32 object)
{
    FUNCTION_MARKER(0x800BCAD4, "GAME.BIN");
    if ((scene_entry(object)->parts.link_flags & 1) != 0)
        object = scene_entry(object)->parts.peer;
    if ((scene_entry(object)->parts.flags & 0x20000) != 0)
        release_offset_child(object);
    ACTOR_SLOT *slot = scene_entry(object)->slot;
    if (slot)
        unlink_active_actor(slot);
    release_actor_behavior(object);
    release_actor_parts(object);
    return release_pool_object(object);
}

uint32 destroy_actor_and_slot(uint32 object)
{
    FUNCTION_MARKER(0x800BCAA0, "GAME.BIN");
    uint32 slot = actor_slot_index(object);
    destroy_active_actor(object);
    return release_actor_slot(slot);
}

uint32 deactivate_actor_slot(uint32 slot, uint32 time)
{
    FUNCTION_MARKER(0x800AEB60, "GAME.BIN");
    ACTOR_SLOT *actor = actor_slot_at(slot);
    uint32 object = actor->object;
    actor->saved_state = scene_entry(object)->parts.state;
    SCENE_POSITION snapshot = node_world_position(scene_entry(object)->node, time);
    actor->placement.position.x = snapshot.x;
    actor->placement.position.y = snapshot.y;
    uint32 vertical_kind = actor->placement.type - 229;
    actor->placement.position.z = snapshot.z;
    if (vertical_kind < 2)
        actor->placement.position.y = 0;
    if (actor->type >= 2 && actor->type <= 8 || actor->type == 12 || actor->type >= 20 && actor->type < 32)
    {
        object = actor->object;
        uint32 state = scene_entry(object)->parts.state;
        if ((state == 3 || state == 1) && (actor->respawn_flags == 0 || scene_entry(object)->parts.type == 6))
        {
            return destroy_actor_and_slot(object);
        }
    }
    else if (actor->type >= 49 && actor->type <= 73 && (actor->type & 1) != 0)
    {
        actor->respawn_flags = 1;
        object = actor->object;
    }
    else if (actor->type == 149 || actor->type == 153)
    {
        XASSERT(actor->placement_index < map_metadata.placement_count);
        if (actor->placement_index >= map_metadata.placement_count)
            native_missing(0x800AEB60, map_metadata.placement_count, actor->placement_index);
        SCENE_POSITION position = map_placements[actor->placement_index].position;
        uint32 x = position.x, y = position.y, z = position.z;
        actor->placement.position.x = x;
        actor->placement.position.y = y;
        actor->placement.position.z = z;
        object = actor->object;
    }
    else if (actor->type == 224)
    {
        object = actor->object;
        actor->placement.mode = scene_shape(scene_entry(object)->shape)->scale;
        set_object_time(scene_entry(object)->node, time);
        SCENE_VELOCITY velocity = node_velocity(scene_entry(actor->object)->node);
        object = actor->object;
        actor->saved_x = velocity.x;
        actor->saved_z = velocity.z;
    }
    else
        object = actor->object;
    destroy_active_actor(object);
    actor->activity = 1;
    actor->object = 0;
    return 1;
}

uint32 stop_actor_parts(uint32 object)
{
    FUNCTION_MARKER(0x800C0DD4, "GAME.BIN");
    const uint32 *attachments = scene_entry(object)->parts.attachments;
    set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
    update_velocity_flags(scene_entry(object)->node);
    for (uint32 index = 0; index < 2; ++index)
    {
        uint32 child = attachments[index];
        if (child != 0)
        {
            set_node_velocity(scene_entry(child)->node, (SCENE_VELOCITY){0});
            child = attachments[index];
            update_velocity_flags(scene_entry(child)->node);
        }
    }
    uint32 child = attachments[2];
    if (child == 0)
        return child;
    set_node_velocity(scene_entry(child)->node, (SCENE_VELOCITY){0});
    child = attachments[2];
    return update_velocity_flags(scene_entry(child)->node);
}

void update_actor_sounds(uint32 time)
{
    FUNCTION_MARKER(0x800A5528, "GAME.BIN");
    for (uint32 slot = ACTOR_SLOT_COUNT - 1; slot > 0; --slot)
    {
        uint32 object = actor_slot_at(slot)->object;
        if (object != 0)
        {
            switch (scene_entry(object)->parts.type)
            {
                case 2u:
                case 3u:
                case 5u:
                case 11u:
                case 15u:
                case 16u:
                case 32u:
                case 33u:
                case 39u:
                case 41u:
                case 54u:
                case 56u:
                case 58u:
                case 64u:
                case 66u:
                case 74u:
                case 75u:
                case 156u:
                case 163u:
                case 164u:
                case 165u:
                case 169u:
                case 174u:
                case 175u:
                case 238u:
                case 239u:
                case 240u:
                {
                    sint32 index = (sint16)(uint16)scene_entry(object)->parts.voice;
                    if (index != -1)
                    {
                        sound_update_at_node(index, scene_entry(object)->node, scene_entry(object)->parts.volume, time);
                        native_pump();
                    }
                    break;
                }
                default:
                    break;
            }
        }
    }
}
