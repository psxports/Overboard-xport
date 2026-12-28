#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "actor_animation.h"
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
#include "background.h"
#include "navigation.h"
#include "profiler.h"
#include "boss_behavior.h"
#include "controls.h"
#include "archive_files.h"
#include "actor_lifecycle.h"
#include "view_clipping.h"
#include "psx_gpu.h"
#include "native_timers.h"
#include "actor_events.h"

static uint32 start_actor_36_clip_5(uint32 object, uint32 time);

void disable_actor_clips(uint32 object)
{
    FUNCTION_MARKER(0x800A2C78, "GAME.BIN");
    actor_animation(object)->clips = NULL;
}

uint32 has_animation_table(uint32 object)
{
    FUNCTION_MARKER(0x800A2C80, "GAME.BIN");
    return actor_animation(object)->clips != NULL;
}

static uint32 unload_actor_clip(ACTOR_ANIMATION *entry)
{
    FUNCTION_MARKER(0x800ADD1C, "GAME.BIN");
    entry->frames = 0;
    RESOURCE_SLOT *slot = entry->clip_slot;
    entry->clip_slot = NULL;
    entry->rotations = NULL;
    entry->translations = NULL;
    return memory_release_reference(slot);
}

void queue_actor_clip(uint32 object, uint32 value)
{
    FUNCTION_MARKER(0x800A1BD4, "GAME.BIN");
    CLIP_QUEUE_STATE *queue = &actor_animation(object)->queue;
    queue->write = queue->write + 1 & 31;
    queue->states[queue->write] = (uint8)value;
}

static uint32 pop_actor_clip(uint32 object)
{
    FUNCTION_MARKER(0x800A1C68, "GAME.BIN");
    CLIP_QUEUE_STATE *queue = &actor_animation(object)->queue;
    queue->read = queue->read + 1 & 31;
    queue->current = queue->states[queue->read];
    return queue->current;
}

static void init_clip_skeleton(uint32 object, uint32 owner)
{
    FUNCTION_MARKER(0x8009F6CC, "GAME.BIN");
    init_scene_object(object, owner, 0);
    scene_object(object)->kind = SCENE_SKELETON;
}

static uint32 create_clip_skeleton(uint32 owner)
{
    FUNCTION_MARKER(0x8009F660, "GAME.BIN");
    uint32 allocated = allocate_pool_object(60);
    init_clip_skeleton(allocated, owner);
    native_pump();
    return allocated;
}

static void detach_clip_skeleton(ACTOR_ANIMATION *entry)
{
    FUNCTION_MARKER(0x8009F728, "GAME.BIN");
    if (entry->node_charge)
        release_pool_object(entry->node_charge);
    unlink_scene_object(entry->skeleton);
}

static void release_clip_skeleton(ACTOR_ANIMATION *entry)
{
    FUNCTION_MARKER(0x8009F6A4, "GAME.BIN");
    detach_clip_skeleton(entry);
    release_pool_object(entry->skeleton);
}

static uint32 apply_clip_angles(ACTOR_ANIMATION *entry, uint32 selector)
{
    FUNCTION_MARKER(0x800ADE68, "GAME.BIN");
    uint32 frame = (uint16)selector;
    if (frame >= entry->frames)
        abort();
    const uint16 *records = entry->rotations + frame * entry->part_count * 3;
    for (uint32 i = 0; i < entry->part_count; ++i)
    {
        uint32 node = entry->part_nodes[i];
        uint16 x = records[0], y = records[1], z = records[2];
        records += 3;
        MATRIX basis = identity_q14;
        rotate_basis(&basis, ROTATE_X, x);
        append_y_rotation(&basis, z);
        append_z_rotation(&basis, y);
        native_pump();
        set_node_basis(node, &basis);
    }
    return invalidate_object_matrix(entry->skeleton_node);
}

static uint32 update_clip_height(ACTOR_ANIMATION *entry, uint32 selector, uint32 time)
{
    FUNCTION_MARKER(0x800ADDA8, "GAME.BIN");
    set_object_time(entry->node, time);
    uint32 frame = (uint16)selector;
    if (frame > entry->frames)
        abort();
    const uint32 *table = entry->translations + frame * 3;
    SCENE_POSITION position = advance_node_position(entry->node, time);
    position.y -= table[2] - entry->last_height;
    set_node_position(entry->node, position, time);
    entry->last_x = table[0];
    entry->last_z = table[1];
    entry->last_height = table[2];
    return entry->last_height;
}

static uint32 apply_actor_frame(ACTOR_ANIMATION *entry, uint32 selector, uint32 time)
{
    FUNCTION_MARKER(0x800ADD44, "GAME.BIN");
    selector = (sint32)(sint16)selector;
    update_clip_height(entry, selector, time);
    native_pump();
    apply_clip_angles(entry, selector);
    native_pump();
    return invalidate_object_matrix(entry->node);
}

ACTOR_ANIMATION *create_actor_animation(uint32 node, uint32 actor)
{
    FUNCTION_MARKER(0x800ADAD8, "GAME.BIN");
    ACTOR_ANIMATION *entry = calloc(1, sizeof(*entry));
    if (!entry)
        abort();
    entry->pool_charge = allocate_pool_object(64);
    entry->actor = actor;
    entry->node = node;
    entry->skeleton = create_clip_skeleton(actor);
    entry->next = scene_lists.animation_head;
    scene_lists.animation_head = entry;
    return entry;
}

uint32 release_actor_animation(uint32 actor)
{
    FUNCTION_MARKER(0x800ADB68, "GAME.BIN");
    ACTOR_ANIMATION *entry = actor_animation(actor);
    if (entry->frames)
        unload_actor_clip(entry);
    ACTOR_ANIMATION **link = &scene_lists.animation_head;
    while (*link != entry)
    {
        link = &(*link)->next;
    }
    *link = entry->next;
    release_clip_skeleton(entry);
    uint32 result = release_pool_object(entry->pool_charge);
    free(entry);
    native_pump();
    return result;
}

static uint32 advance_clip_children(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A200C, "GAME.BIN");
    uint32 kind = scene_entry(object)->parts.type;
    ACTOR_PARTS *parts = &scene_entry(object)->parts;
    uint32 result = 36;
    if (kind == 33)
    {
        if (parts->children[0].serial != 0xFFFF)
        {
            steer_child_to_node(object, parts->children[0].index, 0x100BF, time);
            native_pump();
        }
        result = parts->children[1].serial;
        if (result != 0xFFFF)
        {
            result = steer_child_to_node(object, parts->children[1].index, 0x100C3, time);
            native_pump();
        }
    }
    else if (kind == 36)
    {
        result = steer_child_to_node(object, parts->children[0].index, 0x1018C, time);
        native_pump();
    }
    parts->child_time = time;
    return result;
}

uint32 switch_actor_clip(uint32 object, uint32 state, uint32 time)
{
    FUNCTION_MARKER(0x800A1CA8, "GAME.BIN");
    ACTOR_ANIMATION *entry = actor_animation(object);
    update_clip_height(entry, (uint32)(sint32)(sint16)entry->frames, time);
    unload_actor_clip(entry);
    state &= 255;
    load_actor_clip(entry, actor_clip(entry, state)->handle, time);
    native_pump();
    entry->queue.states[entry->queue.read] = (uint8)state;
    entry->queue.write = entry->queue.read;
    entry->queue.marker = actor_clip(entry, state)->marker_frame;
    uint32 result = advance_actor_animation(object, time);
    native_pump();
    entry->queue.current = (uint16)state;
    return result;
}

static uint32 bind_clip_nodes(ACTOR_ANIMATION *entry, const uint32 *parts, uint32 root_id)
{
    FUNCTION_MARKER(0x800ADF84, "GAME.BIN");
    uint32 node = first_scene_child(entry->actor, SCENE_TRANSFORM);
    entry->skeleton_node = node;
    if (entry->bound_count != entry->part_count)
    {
        if (entry->node_charge)
        {
            release_pool_object(entry->node_charge);
            native_pump();
        }
        entry->node_charge = allocate_pool_object((entry->part_count + 1) * 4);
        entry->bound_count = entry->part_count;
    }
    uint32 parent = scene_parent(node);
    for (uint32 i = 0; i < entry->part_count; ++i)
    {
        entry->part_nodes[i] = find_scene_part(parent, parts[i]);
    }
    entry->root_node = find_scene_part(parent, root_id);
    return 0;
}

uint32 load_actor_clip(ACTOR_ANIMATION *entry, uint32 identifier, uint32 time)
{
    FUNCTION_MARKER(0x800ADC1C, "GAME.BIN");
    RESOURCE_SLOT *slot = acquire_resource_by_id(identifier);
    if (!slot->block)
        abort();
    uint32 size = memory_payload_size(slot);
    const uint8 *data = slot->block->data;
    if (size < 12)
        abort();
    const uint32 *header = (const uint32 *)data;
    uint32 parts_offset = header[0], root_offset = header[1], count = header[2];
    if (!count || count > 20 || (parts_offset | root_offset) & 3)
        abort();
    if (root_offset > size - 12 || parts_offset > root_offset || 8 + count * 4 > root_offset - parts_offset)
        abort();
    const uint32 *parts = (const uint32 *)(data + parts_offset);
    const uint32 *root = (const uint32 *)(data + root_offset);
    uint32 frames = (uint16)parts[1 + count];
    uint32 offset = parts_offset + 8 + count * 4;
    if (!frames || frames * count * 6 > root_offset - offset || (frames + 1) * 12 > size - root_offset - 12)
        abort();
    entry->clip_slot = slot;
    entry->part_count = (uint16)count;
    entry->rotations = (const uint16 *)(data + offset);
    entry->translations = root + 3;
    entry->start_time = time;
    entry->last_height = entry->last_z = entry->last_x = 0;
    entry->frames = (uint16)frames;
    return bind_clip_nodes(entry, parts + 1, root[1]);
}

uint32 advance_actor_animation(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A1D74, "GAME.BIN");
    ACTOR_ANIMATION *animation = actor_animation(object);
    uint32 frame;
    for (;;)
    {
        frame = (sint32)(time - animation->start_time) / 40;
        sint32 narrow = (sint16)frame;
        if ((sint16)animation->queue.marker < narrow)
        {
            actor_clip(animation, animation->queue.current)->marker(object, time);
            native_pump();
            if ((sint16)animation->queue.marker < narrow)
                animation->queue.marker = 255;
        }
        if ((sint16)frame < (sint16)animation->frames)
            break;
        actor_clip(animation, animation->queue.current)->end(object, time);
        native_pump();
        sint32 frames = (sint16)animation->frames;
        uint32 start = animation->start_time + (uint32)frames * 40;
        update_clip_height(animation, frames, time);
        sint32 elapsed = time - start;
        if ((uint32)animation->queue.read == (uint32)animation->queue.write)
        {
            sint32 divisor = (sint16)animation->frames;
            if (!divisor)
                return native_missing_value(0x800A1D74, "BREAK 7 signed remainder by zero");
            if (divisor == -1 && elapsed == (sint32)0x80000000)
                return native_missing_value(0x800A1D74, "BREAK 6 signed remainder overflow");
            sint32 remainder = elapsed % divisor;
            animation->last_height = animation->last_z = animation->last_x = 0;
            animation->start_time = time - remainder;
        }
        else
        {
            unload_actor_clip(animation);
            uint32 selected = pop_actor_clip(object) & 0xFF;
            load_actor_clip(animation, actor_clip(animation, selected)->handle, start);
        }
        uint32 elapsed_now = time - animation->start_time;
        const ACTOR_CLIP *clip = actor_clip(animation, animation->queue.current);
        animation->queue.marker = clip->marker_frame;
        frame = (sint32)elapsed_now / 40;
        clip->start(object, time);
        native_pump();
        if ((sint16)frame < (sint16)animation->frames)
            break;
    }
    uint32 result = has_animation_table(object);
    if (result)
    {
        apply_actor_frame(animation, (uint32)(sint32)(sint16)frame, time);
        result = advance_clip_children(object, time);
    }
    return result;
}

SCENE_LISTS scene_lists;

void reset_scene_effects(void)
{
    FUNCTION_MARKER(0x800923F8, "GAME.BIN");
    while (scene_lists.effect_head)
    {
        SCENE_EFFECT *effect = scene_lists.effect_head;
        scene_lists.effect_head = effect->next;
        free(effect);
    }
}

void reset_actor_animations(void)
{
    FUNCTION_MARKER(0x800ADAC8, "GAME.BIN");
    while (scene_lists.animation_head)
    {
        ACTOR_ANIMATION *entry = scene_lists.animation_head;
        scene_lists.animation_head = entry->next;
        free(entry);
    }
}

const ACTOR_CLIP actor_41_clips[] = {
    {4673, idle_clip_event, idle_clip_event,         idle_clip_event,         0x0, 255},
    {4674, idle_clip_event, idle_clip_event,         idle_clip_event,         0x0, 255},
    {4675, idle_clip_event, idle_clip_event,         delay_actor_41_restart,  0x0, 255},
    {4676, idle_clip_event, idle_clip_event,         idle_clip_event,         0x0, 255},
    {4677, idle_clip_event, restore_actor_41_reverb, mute_actor_41_reverb,    0x0, 10 },
    {4678, idle_clip_event, idle_clip_event,         idle_clip_event,         0x0, 255},
    {4679, idle_clip_event, idle_clip_event,         restart_actor_41,        0x0, 255},
    {4680, idle_clip_event, idle_clip_event,         restart_actor_41,        0x0, 255},
    {4681, idle_clip_event, idle_clip_event,         restart_actor_41,        0x0, 255},
    {4682, idle_clip_event, idle_clip_event,         stamp_actor_41_deadline, 0x0, 255},
    {4683, idle_clip_event, idle_clip_event,         idle_clip_event,         0x0, 255},
    {4684, idle_clip_event, idle_clip_event,         idle_clip_event,         0x0, 255},
    {4685, idle_clip_event, fire_actor_41_pair,      idle_clip_event,         0x0, 18 },
    {4686, idle_clip_event, idle_clip_event,         stamp_actor_41_deadline, 0x0, 255},
};

const ACTOR_CLIP actor_33_clips[] = {
    {2523, idle_clip_event,  idle_clip_event,       queue_actor_33_motion,  0x0,  255},
    {2524, start_clip_voice, queue_actor_33_motion, stop_clip_voice,        2529, 255},
    {2525, idle_clip_event,  play_actor_33_clip_2,  finish_actor_33_clip_2, 2528, 7  },
    {2526, idle_clip_event,  play_actor_33_clip_3,  finish_actor_33_clip_3, 2528, 12 },
    {2527, idle_clip_event,  mark_actor_33_clip_4,  finish_actor_33_clip_4, 0x0,  10 },
};

const ACTOR_CLIP actor_36_clips[] = {
    {3607, idle_clip_event,       spawn_actor_36_effect, queue_actor_36_motion,  0x0,  7  },
    {3608, idle_clip_event,       mark_actor_36_attack,  queue_actor_36_motion,  0x0,  11 },
    {3609, idle_clip_event,       mark_actor_36_attack,  queue_actor_36_motion,  0x0,  20 },
    {3610, idle_clip_event,       play_clip_sound_256,   queue_actor_36_motion,  3617, 10 },
    {3611, idle_clip_event,       idle_clip_event,       idle_clip_event,        0x0,  255},
    {3612, start_actor_36_clip_5, idle_clip_event,       queue_actor_36_motion,  0x0,  255},
    {3613, play_clip_sound_256,   play_clip_sound_128,   finish_actor_36_clip_6, 3616, 30 },
    {3614, idle_clip_event,       mark_actor_36_attack,  queue_actor_36_motion,  0x0,  23 },
    {3615, idle_clip_event,       idle_clip_event,       idle_clip_event,        0x0,  255},
};

static uint32 start_actor_36_clip_5(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800AA720, "GAME.BIN");
    scene_entry(object)->parts.state = 33;
    return 33;
}

ACTOR_ANIMATION *actor_animation(uint32 actor)
{
    for (ACTOR_ANIMATION *entry = scene_lists.animation_head; entry; entry = entry->next)
    {
        if (entry->actor == actor)
            return entry;
    }
    abort();
}

const ACTOR_CLIP *actor_clip(ACTOR_ANIMATION *animation, uint32 index)
{
    if (!animation->clips || index >= (uint32)(animation->clips == actor_33_clips ? 5 : animation->clips == actor_36_clips ? 9 : 14))
        abort();
    return &animation->clips[index];
}

void tick_actor_animations(uint32 time)
{
    FUNCTION_MARKER(0x800A1964, "GAME.BIN");
    for (ACTOR_ANIMATION *entry = scene_lists.animation_head; entry; entry = entry->next)
    {
        uint32 active = has_animation_table(entry->actor);
        native_pump();
        if (active)
        {
            advance_actor_animation(entry->actor, time);
            native_pump();
        }
    }
}

uint32 stamp_actor_41_deadline(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009DC50, "GAME.BIN");
    scene_entry(object)->parts.timer = time;
    return 0;
}

uint32 finish_actor_33_clip_2(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A06D4, "GAME.BIN");
    return 0;
}

uint32 finish_actor_33_clip_3(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A0734, "GAME.BIN");
    return 0;
}

uint32 mark_actor_33_clip_4(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A073C, "GAME.BIN");
    return 0;
}

uint32 finish_actor_33_clip_4(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A0744, "GAME.BIN");
    return 0;
}

uint32 idle_clip_event(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A2318, "GAME.BIN");
    return 0;
}

uint32 finish_actor_36_clip_6(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800AA890, "GAME.BIN");
    return 0;
}

uint32 play_actor_33_clip_2(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A067C, "GAME.BIN");
    ACTOR_ANIMATION *animation = actor_animation(object);
    const ACTOR_CLIP *clip = actor_clip(animation, animation->queue.current);
    return sound_play_at_node(clip->sound, 112, 512, scene_entry(object)->node, time, 0);
}

uint32 play_actor_33_clip_3(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A06DC, "GAME.BIN");
    ACTOR_ANIMATION *animation = actor_animation(object);
    const ACTOR_CLIP *clip = actor_clip(animation, animation->queue.current);
    return sound_play_at_node(clip->sound, 112, 512, scene_entry(object)->node, time, 0);
}

uint32 play_clip_sound_256(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A2320, "GAME.BIN");
    ACTOR_ANIMATION *animation = actor_animation(object);
    const ACTOR_CLIP *clip = actor_clip(animation, animation->queue.current);
    return sound_play_at_node(clip->sound, 144, 256, scene_entry(object)->node, time, 0);
}

uint32 play_clip_sound_128(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A2378, "GAME.BIN");
    ACTOR_ANIMATION *animation = actor_animation(object);
    const ACTOR_CLIP *clip = actor_clip(animation, animation->queue.current);
    return sound_play_at_node(clip->sound, 144, 128, scene_entry(object)->node, time, 0);
}

uint32 delay_actor_41_restart(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009DC1C, "GAME.BIN");
    scene_entry(object)->parts.state = 31;
    scene_entry(object)->parts.timer = time + 2000;
    return 31;
}

uint32 restart_actor_41(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009DC30, "GAME.BIN");
    if (scene_entry(object)->parts.state != 3)
    {
        scene_entry(object)->parts.state = 31;
        scene_entry(object)->parts.timer = time;
    }
    return 31;
}

uint32 restore_actor_41_reverb(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009DDA8, "GAME.BIN");
    reverb_restore();
    set_reverb_depth_byte(127);
    return sound_play_resource(4688, 128, 15, 15, 256, 0, 0);
}

uint32 mute_actor_41_reverb(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009DDF8, "GAME.BIN");
    return reverb_mute();
}

uint32 start_clip_voice(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A2428, "GAME.BIN");
    if (scene_entry(object)->parts.voice != -1)
        return 1;
    ACTOR_ANIMATION *animation = actor_animation(object);
    const ACTOR_CLIP *clip = actor_clip(animation, animation->queue.current);
    uint32 result = sound_play_at_node(clip->sound, 144, 256, scene_entry(object)->node, time, 1);
    scene_entry(object)->parts.voice = (sint16)result;
    return result;
}

uint32 stop_clip_voice(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A2498, "GAME.BIN");
    sound_stop_voice(scene_entry(object)->parts.voice);
    scene_entry(object)->parts.voice = -1;
    return UINT32_MAX;
}

uint32 mark_actor_36_attack(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800AA684, "GAME.BIN");
    if (scene_entry(object)->parts.state == 30)
    {
        scene_entry(object)->parts.state = 32;
        return 32;
    }
    actor_animation(object)->queue.marker += 25;
    scene_entry(object)->parts.state = 30;
    cancel_event(&scene_entry(object)->event);
    queue_scene_event(object, 0, time + 50);
    return sound_play_at_node(3617, 144, 256, scene_entry(object)->node, time, 0);
}

static uint32 aim_actor_36_at_primary_player(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A9FDC, "GAME.BIN");
    return aim_actor_36_at_target(object, time, player_roster.primary);
}

uint32 queue_actor_36_motion(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800AA72C, "GAME.BIN");
    return aim_actor_36_at_primary_player(object, time);
}

static uint32 play_clip_sound_64(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A23D0, "GAME.BIN");
    ACTOR_ANIMATION *animation = actor_animation(object);
    const ACTOR_CLIP *clip = actor_clip(animation, animation->queue.current);
    return sound_play_at_node(clip->sound, 144, 64, scene_entry(object)->node, time, 0);
}

void restore_decay_counter(uint32 object, uint32 start, uint32 time)
{
    FUNCTION_MARKER(0x800A9188, "GAME.BIN");
    EMPLACEMENT *gun = &scene_entry(object)->parts.emplacement;
    sint32 remaining = time - start;
    sint32 counter = 126;
    sint32 sum = 0;
    if (remaining > 0)
    {
        while (counter > 0)
        {
            sum += 64000 / counter;
            --counter;
            if (sum >= remaining)
                break;
        }
    }
    gun->decay = (uint8)counter;
}

uint32 start_clip_6_defeat(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800AAC34, "GAME.BIN");
    switch_actor_clip(object, 6, time);
    native_pump();
    queue_actor_clip(object, 8);
    scene_entry(object)->parts.state = 3;
    cancel_event(&scene_entry(object)->event);
    set_object_time(scene_entry(object)->node, time);
    set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
    {
        uint32 call_result = release_actor_group_and_health_bar(object);
        native_pump();
        return call_result;
    }
}
