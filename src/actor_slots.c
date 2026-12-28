#include "actor_slots.h"
#include "game_clock.h"
#include "world_grid.h"
#include "native_runtime.h"
#include "psx.h"
#include "heap_blocks.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "actors.h"
#include "actor_setup.h"
#include "session.h"
#include "background.h"
#include "collision_slots.h"
#include "collectibles.h"
#include "actor_lifecycle.h"
#include "player_ship.h"

ACTOR_SLOT actor_slots[ACTOR_SLOT_COUNT];
ACTOR_SLOT *actor_groups[ACTOR_GROUP_COUNT];
uint32 suppress_group_triggers;

void append_group_actor(uint32 group, ACTOR_SLOT *actor)
{
    XASSERT(group <= map_metadata.max_group && group < ACTOR_GROUP_COUNT);
    if (group > map_metadata.max_group || group >= ACTOR_GROUP_COUNT)
        native_missing(0x800A4AD0, map_metadata.max_group, group);
    ACTOR_SLOT *head = actor_groups[group];
    if (!head)
    {
        actor->group_next = actor;
        actor_groups[group] = actor;
        return;
    }
    ACTOR_SLOT *tail = head;
    while (tail->group_next != head)
    {
        tail = tail->group_next;
    }
    tail->group_next = actor;
    actor->group_next = head;
}

void unlink_group_actor(ACTOR_SLOT *actor)
{
    FUNCTION_MARKER(0x8009B0F0, "GAME.BIN");
    if (!actor->group_next)
        return;
    uint32 group = actor->placement.group;
    XASSERT(group <= map_metadata.max_group && group < ACTOR_GROUP_COUNT);
    if (group > map_metadata.max_group || group >= ACTOR_GROUP_COUNT)
        native_missing(0x8009B0F0, map_metadata.max_group, group);
    if (actor->group_next == actor)
    {
        actor->group_next = NULL;
        actor_groups[group] = NULL;
        if (!suppress_group_triggers)
        {
            activate_trigger(actor->placement.trigger, 2, event_time_ms);
            native_pump();
        }
        return;
    }
    ACTOR_SLOT *previous = actor->group_next;
    while (previous->group_next != actor)
    {
        previous = previous->group_next;
    }
    previous->group_next = actor->group_next;
    actor->group_next = NULL;
    actor_groups[group] = previous;
}

static void clear_group_links(void)
{
    for (uint32 i = ACTOR_SLOT_COUNT; i > 0; --i)
    {
        actor_slots[i - 1].group_next = NULL;
    }
}

uint32 reset_actor_groups(void)
{
    FUNCTION_MARKER(0x800A4A34, "GAME.BIN");
    for (uint32 i = 0; i <= map_metadata.max_group; ++i)
    {
        actor_groups[i] = NULL;
    }
    clear_group_links();
    return 0 - 104u;
}

uint32 clear_grouped_actors(void)
{
    FUNCTION_MARKER(0x800A0C34, "GAME.BIN");
    clear_group_links();
    for (uint32 i = 0; i < map_metadata.max_group; ++i)
    {
        actor_groups[i] = NULL;
    }
    return actor_slots_clear();
}

ACTOR_SLOT *actor_slot_at(uint32 index)
{
    XASSERT(index < ACTOR_SLOT_COUNT);
    if (index >= ACTOR_SLOT_COUNT)
        native_missing(0x800CBA00, ACTOR_SLOT_COUNT, index);
    return &actor_slots[index];
}

ACTOR_SEQUENCE actor_sequence = {.next_slot_serial = 1};

uint32 actor_slot_create(const ACTOR_PLACEMENT *descriptor, uint32 created_time)
{
    FUNCTION_MARKER(0x800A0930, "GAME.BIN");
    uint32 slot = actor_slot_find_free();
    native_pump();
    actor_sequence.last_slot = (sint16)slot;
    if (slot == 0xFFFFFFFF)
        return slot;

    ACTOR_SLOT *actor = actor_slot_at(slot);
    actor->type = descriptor->type;
    /* Selector 3 reads an unwritten original local; native objects use zero scale */
    static const uint32 scales[4] = {64, 96, 128, 0};
    uint32 selector = (uint32)descriptor->flags >> 4 & 3;
    uint32 size = actor_base_health(descriptor->type) & 0xFFFF;
    native_pump();
    uint32 product = scales[selector] * size;
    if ((sint32)product < 0)
        product += 63;
    actor_slot_at(slot)->health = (uint16)((sint32)product >> 6);

    copy_actor_placement(&actor_slots[slot].original, descriptor);
    native_pump();
    copy_actor_placement(&actor_slots[slot].placement, descriptor);
    native_pump();
    actor->object = 0;
    actor_slots[slot].saved_x = descriptor->position.x;
    uint32 coordinate = descriptor->position.z;
    actor_slots[slot].respawn_flags = 0;
    actor_slots[slot].saved_z = coordinate;
    uint32 flags = actor_activation_flags(descriptor->type);
    native_pump();
    if ((flags & 1) != 0)
        actor_slots[slot].activity = 1;
    else
    {
        actor_slots[slot].activity = 2;
        link_active_actor(&actor_slots[slot]);
        native_pump();
    }

    uint32 serial = actor_sequence.next_slot_serial;
    actor_slots[slot].placement_index = 0xFFFF;
    actor_slots[slot].created_time = created_time;
    actor_sequence.next_slot_serial = (uint16)(serial + 1);
    actor_slots[slot].serial = (uint16)serial;
    if ((serial + 1 & 0xFFFF) == 0)
        actor_sequence.next_slot_serial = 1;
    return slot;
}

uint32 actor_slot_clear(uint32 slot)
{
    FUNCTION_MARKER(0x800A0B38, "GAME.BIN");
    ACTOR_SLOT *actor = actor_slot_at(slot);
    actor->saved_state = 16;
    actor->type = 0;
    actor->object = 0;
    actor->placement_index = 0xFFFF;
    actor->serial = 0;
    actor->next_active = 0;
    actor->original.type = 0;
    actor->original.group = 0xFFFF;
    actor->placement.type = 0;
    actor->placement.group = 0xFFFF;
    return 0xFFFF;
}

uint32 actor_slots_clear(void)
{
    FUNCTION_MARKER(0x800A0BE8, "GAME.BIN");
    for (uint32 index = 0; index < ACTOR_SLOT_COUNT; ++index)
    {
        actor_slot_clear(index);
        native_pump();
    }
    return 0;
}

uint32 actor_slot_find_free(void)
{
    FUNCTION_MARKER(0x800A0CB0, "GAME.BIN");
    sint16 slot = -1;
    for (uint32 index = 0; index < ACTOR_SLOT_COUNT; ++index)
    {
        if (actor_slots[index].type == 0)
        {
            slot = (sint16)index;
            break;
        }
    }
    actor_sequence.last_slot = slot;
    return slot;
}

void initialize_map_actors(void)
{
    FUNCTION_MARKER(0x800A49A4, "GAME.BIN");
    actor_slots_clear();
    native_pump();
    trigger_init();
    native_pump();
    /* preserve the pump after the retired spawn reset */
    native_pump();
    reset_actor_groups();
    native_pump();
    spawn_map_selection(0);
    native_pump();
    spawn_single_player_actor();
    native_pump();
    refresh_level_treasure();
    native_pump();
    if (level_effects.spawn_group)
    {
        for (uint32 i = 0; i < 10; ++i)
        {
            spawn_random_actor_237();
            native_pump();
        }
    }
}

static uint32 spawn_map_actors(uint32 selector, uint32 count)
{
    FUNCTION_MARKER(0x800A4AD0, "GAME.BIN");
    uint32 index = 0;
    if (count != 0)
    {
        do
        {
            ACTOR_PLACEMENT *record = &map_placements[index];
            uint32 type = record->type;
            uint32 create = 0;
            if (type == 242)
            {
                create = collected_map_flags == (uint32)(sint32)((sint16)((1u << (map_metadata.spawn_limit + 1u & 31u)) - 2u));
            }
            else
            {
                if (!((uint32)game_options.difficulty == 0 && (record->flags & 1u) == 0 || (uint32)game_options.difficulty == 1 && (record->flags & 2u) == 0 || (uint32)game_options.difficulty == 2 && (record->flags & 4u) == 0 || (uint32)record->selector != selector || type == 250))
                {
                    if (type == 5)
                        record->type = 3;
                    type = record->type;
                    create = type - 169 >= 2;
                }
            }
            if (create)
            {
                sint32 slot = (sint16)actor_spawn(record);
                if ((uint32)slot < ACTOR_SLOT_COUNT)
                {
                    append_group_actor(record->group, actor_slot_at(slot));
                    actor_slots[slot].placement_index = (uint16)index;
                }
            }
            ++index;
        } while (index < map_metadata.placement_count);
    }
    uint32 result = map_metadata.trigger_count;
    index = 0;
    if (result != 0)
    {
        const MAP_TRIGGER *record = map_triggers;
        do
        {
            if (record->action < 7 && record->state != 0)
            {
                XASSERT(record->target <= map_metadata.max_group);
                ACTOR_SLOT *member = record->target <= map_metadata.max_group ? actor_groups[record->target] : NULL;
                while (member)
                {
                    if (member->placement.type == 149 || member->placement.type == 153)
                        member->placement.mode = (uint16)1;
                    member = member->group_next;
                    if (!member || member->group_next == actor_groups[record->target])
                        break;
                }
            }
            ++index;
            result = index < map_metadata.trigger_count;
            ++record;
        } while (result != 0);
    }
    return result;
}

uint32 spawn_map_selection(uint32 selector)
{
    FUNCTION_MARKER(0x800A4AC8, "GAME.BIN");
    return spawn_map_actors(selector, map_metadata.placement_count);
}

uint32 actor_spawn(ACTOR_PLACEMENT *record)
{
    FUNCTION_MARKER(0x800A50BC, "GAME.BIN");
    uint32 allocated = actor_slot_create(record, event_time_ms);
    native_pump();
    sint32 slot = (sint16)allocated;
    if ((uint32)slot >= ACTOR_SLOT_COUNT)
        return UINT32_MAX;
    if (actor_slots[slot].activity == 2)
    {
        uint32 object = create_actor(scene_object_root, record, event_time_ms);
        native_pump();
        if (object != 0)
        {
            scene_entry(object)->slot = &actor_slots[slot];
            actor_slots[slot].object = object;
            actor_slots[slot].saved_state = (uint8)scene_entry(object)->parts.state;
        }
    }
    return slot;
}
