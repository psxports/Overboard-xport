#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include "heap_blocks.h"
#include "psx.h"
#include "xport.h"
#include "frame.h"
#include "scene_matrices.h"
#include "native_heap.h"
#include "sprite_packets.h"
#include "native_runtime.h"
#include "world_grid.h"
#include "collision_slots.h"
#include "session.h"
#include "sound.h"
#include "native_timers.h"
#include "actors.h"
#include "background.h"
#include "fixed_angles.h"
#include "game_camera.h"
#include "archive_files.h"
#include "native_cd_toc.h"
#include "game_clock.h"
#include "weapons.h"
#include "actor_slots.h"
#include "texture.h"
#include "results.h"
#include "xport_trace.h"
#include "scene_events.h"

static uint32 memory_bind_handle(HEAP_BLOCK *block, RESOURCE_SLOT *handle, uint32 flags);

uint32 memory_unlink_used(HEAP_BLOCK *block)
{
    FUNCTION_MARKER(0x80027978, "SLES_008.65");
    HEAP_BLOCK *previous = block->before;
    uint32 count = heap_accounting.used_count - 1;
    HEAP_BLOCK *next = block->after;
    previous->after = next;
    next->before = previous;
    block->after = NULL;
    block->before = NULL;
    heap_accounting.used_count = count;
    return count;
}

uint32 memory_merge_next(HEAP_BLOCK *block)
{
    FUNCTION_MARKER(0x80026950, "SLES_008.65");
    HEAP_BLOCK *next = block->next;
    heap_accounting.block_count -= 1;
    HEAP_BLOCK *successor = next->next;
    uint32 merged = block->capacity + 40 + next->capacity;
    block->capacity = merged;
    successor->previous = block;
    block->next = successor;
    free(next);
    return merged;
}

uint32 memory_coalesce_free(HEAP_BLOCK *block)
{
    FUNCTION_MARKER(0x80027154, "SLES_008.65");
    HEAP_BLOCK *previous = block->previous;
    if (previous != 0 && (previous->flags & 0x80u) != 0)
    {
        block = previous;
        memory_unlink_free(block);
        memory_merge_next(block);
    }
    HEAP_BLOCK *next = block->next;
    if (next != 0 && (next->flags & 0x80u) != 0)
    {
        memory_unlink_free(next);
        memory_merge_next(block);
    }
    return memory_insert_free(block);
}

uint32 memory_unlock_block(HEAP_BLOCK *block, uint32 flags)
{
    FUNCTION_MARKER(0x80027810, "SLES_008.65");
    if (flags & 1)
    {
        if ((uint32)block->references != 0)
            block->references -= 1u;
    }
    uint32 result = flags & 2;
    if (result != 0)
    {
        result = block->pins - 1;
        if ((uint32)block->pins != 0)
            block->pins = result;
    }
    return result;
}

uint32 align_value(uint32 value, uint32 alignment)
{
    FUNCTION_MARKER(0x8002DB6C, "SLES_008.65");
    uint32 mask = alignment - 1;
    return value + mask & ~mask;
}

uint32 memory_unlock_handle(RESOURCE_SLOT *handle, uint32 flags)
{
    FUNCTION_MARKER(0x800267C4, "SLES_008.65");
    return memory_unlock_block(handle->block, flags & 0xFF);
}

uint32 memory_payload_size(RESOURCE_SLOT *handle)
{
    FUNCTION_MARKER(0x800268D0, "SLES_008.65");
    return handle->block->capacity - handle->block->padding;
}

uint32 memory_release_reference(RESOURCE_SLOT *handle)
{
    FUNCTION_MARKER(0x800257A0, "SLES_008.65");
    if (!handle->block)
        return handle->tag & 3;
    uint32 count = handle->block->references - 1;
    handle->block->references = (uint16)count;
    return count;
}

void resize_heap_resource(RESOURCE_SLOT *handle, uint32 requested_size)
{
    FUNCTION_MARKER(0x80026734, "SLES_008.65");
    resize_heap_block(handle->block, requested_size);
    native_pump();
}

uint32 assign_resource_type(RESOURCE_SLOT *handle, uint32 type)
{
    FUNCTION_MARKER(0x80026898, "SLES_008.65");
    handle->block->type = (uint16)type;
    return notify_resource_load(handle->block);
}

uint32 release_heap_resource(RESOURCE_SLOT *handle)
{
    FUNCTION_MARKER(0x80026758, "SLES_008.65");
    HEAP_BLOCK *block = handle->block;
    unbind_heap_resource(block);
    memory_unlink_used(block);
    native_pump();
    uint32 available = memory_coalesce_free(block);
    native_pump();
    return available;
}

uint32 allocate_heap_resource(RESOURCE_SLOT *handle, uint32 size, uint32 flags)
{
    FUNCTION_MARKER(0x80026694, "SLES_008.65");
    HEAP_BLOCK *block = (flags & 1) ? allocate_movable_block(size, heap_roots.used_head) : allocate_fixed_block(size);
    if (!block)
    {
        native_pump();
        return 0;
    }
    return memory_bind_handle(block, handle, flags & 255);
}

void unbind_heap_resource(HEAP_BLOCK *block)
{
    FUNCTION_MARKER(0x800269D0, "SLES_008.65");
    notify_resource_release(block);
    block->slot->block = block->prior;
    block->type = 0;
    free(block->model);
    block->model = NULL;
    free(block->data);
    block->data = NULL;
}

uint32 shrink_heap_resource(RESOURCE_SLOT *handle, uint32 size)
{
    FUNCTION_MARKER(0x80026710, "SLES_008.65");
    return split_heap_block(handle->block, size);
}

static uint8 heap_group_bits[8];
static uint8 active_heap_groups;
static uint8 selected_heap_groups;

HEAP_ROOTS heap_roots;
HEAP_ACCOUNTING heap_accounting;

RESOURCE_SLOT geometry_reservation;

static HEAP_BLOCK *new_heap_block(uint32 offset)
{
    HEAP_BLOCK *block = calloc(1, sizeof(*block));
    if (!block)
    {
        xport_message_error("Overboard!", "Cannot allocate heap metadata");
        exit(1);
    }
    block->offset = offset;
    return block;
}

void shutdown_heap(void)
{
    HEAP_BLOCK *block = heap_roots.first;
    while (block && block != heap_roots.end)
    {
        HEAP_BLOCK *next = block->next;
        free(block->model);
        free(block->data);
        free(block);
        block = next;
    }
    heap_roots = (HEAP_ROOTS){0};
    geometry_reservation = (RESOURCE_SLOT){0};
}

static uint32 memory_init_groups(void)
{
    FUNCTION_MARKER(0x80026460, "SLES_008.65");
    for (uint32 index = 0; index < 8; ++index)
    {
        heap_group_bits[index] = (uint8)(1u << index);
    }
    active_heap_groups = 0;
    return 0;
}

void initialize_heap(uint32 size)
{
    FUNCTION_MARKER(0x80025da0, "SLES_008.65");
    uint32 length = size & ~3;
    static HEAP_BLOCK free_head, free_tail, used_head, used_tail, end;
    static RESOURCE_SLOT stop;
    HEAP_BLOCK *first = new_heap_block(0);
    heap_roots = (HEAP_ROOTS){first, &end, &free_head, &free_tail, &used_head, &used_tail};
    heap_accounting = (HEAP_ACCOUNTING){.block_count = 1, .free_count = 1, .capacity = length - 200, .available = length - 200};
    first->flags = 0x80;
    first->capacity = heap_accounting.available - 40;
    first->next = &end;
    end = (HEAP_BLOCK){.previous = first, .offset = heap_accounting.capacity};
    first->before = &free_head;
    first->after = &free_tail;
    free_head = (HEAP_BLOCK){.after = first, .flags = 0x80};
    free_tail = (HEAP_BLOCK){.before = first, .flags = 0x80, .capacity = UINT32_MAX};
    used_head = (HEAP_BLOCK){.after = &used_tail, .slot = &stop};
    stop.block = &used_head;
    used_tail = (HEAP_BLOCK){.before = &used_head};
    memory_init_groups();
    native_pump();
    allocate_heap_resource(&geometry_reservation, 0, 5);
    memory_lock_handle(&geometry_reservation, 1);
    native_pump();
    initialize_handle_directory();
    reserve_handle(0xffff);
    create_resource_type(0xffff);
    initialize_scene_pools();
}

void attach_resource_pages(void)
{
    FUNCTION_MARKER(0x80024ea8, "SLES_008.65");
    for (uint32 group = 0; group < 25; ++group)
    {
        attach_handle_page(group);
    }
}

uint32 memory_query_statistics(HEAP_STATISTICS *output)
{
    FUNCTION_MARKER(0x800260C8, "SLES_008.65");
    HEAP_BLOCK *head = heap_roots.free_tail;
    output->available = heap_accounting.available;
    uint32 size = head->before->capacity;
    output->free_count = heap_accounting.free_count;
    output->used_count = heap_accounting.used_count;
    output->largest_payload = size - 4;
    return output->largest_payload;
}

uint32 memory_unlink_free(HEAP_BLOCK *block)
{
    FUNCTION_MARKER(0x8002785C, "SLES_008.65");
    HEAP_BLOCK *previous = block->before;
    HEAP_BLOCK *next = block->after;
    previous->after = next;
    next->before = previous;
    block->after = NULL;
    block->before = NULL;
    block->flags &= 0x7F;
    uint32 count = heap_accounting.free_count - 1;
    heap_accounting.available = heap_accounting.available - 40 - block->capacity;
    heap_accounting.free_count = count;
    return count;
}

HEAP_BLOCK *memory_insert_physical(uint32 offset, HEAP_BLOCK *previous, uint32 size)
{
    FUNCTION_MARKER(0x8002691C, "SLES_008.65");
    HEAP_BLOCK *next = previous->next;
    HEAP_BLOCK *block = new_heap_block(offset);
    block->capacity = size;
    block->previous = previous;
    block->next = next;
    previous->next = block;
    next->previous = block;
    ++heap_accounting.block_count;
    return block;
}

uint32 memory_insert_free(HEAP_BLOCK *block)
{
    FUNCTION_MARKER(0x800278AC, "SLES_008.65");
    HEAP_BLOCK *previous = heap_roots.free_head;
    HEAP_BLOCK *next = previous->after;
    while (next->capacity < block->capacity)
    {
        previous = next;
        next = next->after;
    }
    block->before = previous;
    block->after = next;
    previous->after = block;
    next->before = block;
    block->flags = 0x80;
    uint32 available = heap_accounting.available;
    uint32 count = heap_accounting.free_count + 1;
    available += 40 + block->capacity;
    heap_accounting.available = available;
    heap_accounting.free_count = count;
    return available;
}

static uint32 memory_link_used(HEAP_BLOCK *block)
{
    FUNCTION_MARKER(0x800279A4, "SLES_008.65");
    HEAP_BLOCK *head = heap_roots.used_head;
    uint32 count = heap_accounting.used_count;
    HEAP_BLOCK *next = head->after;
    ++count;
    block->before = head;
    heap_accounting.used_count = count;
    block->after = next;
    head->after = block;
    next->before = block;
    return count;
}

static uint32 memory_bind_handle(HEAP_BLOCK *block, RESOURCE_SLOT *handle, uint32 flags)
{
    FUNCTION_MARKER(0x80026984, "SLES_008.65");
    block->slot = handle;
    block->prior = handle->block;
    handle->block = block;
    block->flags = (uint8)(flags & 0x7F);
    block->type = 0;
    block->pins = 0;
    block->references = 0;
    block->groups = selected_heap_groups;
    return memory_link_used(block);
}

uint32 memory_lock_block(HEAP_BLOCK *block, uint32 flags)
{
    FUNCTION_MARKER(0x800277D0, "SLES_008.65");
    if (flags & 1)
        block->references += 1u;
    uint32 result = flags & 2;
    if (result)
    {
        result = block->pins + 1;
        block->pins = result;
    }
    return result;
}

uint32 memory_lock_handle(RESOURCE_SLOT *handle, uint32 flags)
{
    FUNCTION_MARKER(0x8002679C, "SLES_008.65");
    return memory_lock_block(handle->block, flags & 0xFF);
}

RESOURCE_SLOT *registered_resource(uint32 identifier)
{
    FUNCTION_MARKER(0x80027AE4, "SLES_008.65");
    if (!(identifier & 0xFFFF))
        return NULL;
    RESOURCE_SLOT *slot = resource_slot(identifier);
    return slot && (slot->block || slot->tag) ? slot : NULL;
}

static void move_used_to_head(HEAP_BLOCK *block)
{
    FUNCTION_MARKER(0x80027920, "SLES_008.65");
    HEAP_BLOCK *next = block->after;
    HEAP_BLOCK *previous = block->before;
    HEAP_BLOCK *head = heap_roots.used_head;
    previous->after = next;
    next->before = previous;
    next = head->after;
    block->before = head;
    block->after = next;
    head->after = block;
    next->before = block;
}

static uint32 detach_group_blocks(uint32 mask)
{
    FUNCTION_MARKER(0x80026BC0, "SLES_008.65");
    HEAP_BLOCK *block = heap_roots.used_head->after;
    while (block->after)
    {
        if (mask & block->groups)
            block->groups ^= mask;
        block = block->after;
    }
    return 0;
}

static uint32 clear_heap_group(uint32 index)
{
    FUNCTION_MARKER(0x80026530, "SLES_008.65");
    uint32 mask = heap_group_bits[(uint8)index];
    detach_group_blocks(mask);
    active_heap_groups &= (uint8)~mask;
    return ~mask;
}

static uint32 promote_heap_handle(RESOURCE_SLOT *handle)
{
    FUNCTION_MARKER(0x800267EC, "SLES_008.65");
    HEAP_BLOCK *block = handle->block;
    move_used_to_head(block);
    block->groups |= selected_heap_groups;
    return block->groups;
}

GEOMETRY_HEAP geometry_heap;

void geometry_fatal_error(const char *name, const char *message)
{
    FUNCTION_MARKER(0x8002DB80, "SLES_008.65");
    for (;;)
    {
        DrawSync(0);
        native_pump();
        FntPrint("Function '%s' caused a FATAL run-time error!\n- %s\n", name, message);
        native_pump();
        FntFlush(-1);
        native_pump();
        error_frame_swap();
        native_pump();
    }
}

static uint32 release_geometry_heap(void)
{
    FUNCTION_MARKER(0x8002D940, "SLES_008.65");
    if (!geometry_reservation.block)
        return 0;
    return shrink_heap_resource(&geometry_reservation, 0);
}

uint32 shutdown_geometry_heap(void)
{
    FUNCTION_MARKER(0x8002D888, "SLES_008.65");
    return release_geometry_heap();
}

uint32 resize_geometry_heap(uint32 bytes)
{
    FUNCTION_MARKER(0x8002d8a8, "SLES_008.65");
    if (geometry_heap.base)
    {
        release_geometry_heap();
        native_pump();
    }
    uint32 size = bytes + 3 & ~3;
    resize_heap_resource(&geometry_reservation, size);
    geometry_heap.base = geometry_reservation.block->offset + 40;
    if (!geometry_heap.base)
        return 0;
    uint32 aligned = align_value(geometry_heap.base, 4);
    native_pump();
    geometry_heap.base = aligned;
    geometry_heap.end = aligned + size;
    geometry_heap.low = aligned;
    geometry_heap.high = geometry_heap.end;
    return 0xffffffff;
}

uint32 geometry_alloc_low(uint32 size)
{
    FUNCTION_MARKER(0x8002d98c, "SLES_008.65");
    uint32 start = geometry_heap.low;
    if (geometry_heap.high < start + size)
    {
        geometry_fatal_error("Undefined", "Heap A exhausted. - Increase size and try again....");
        return 0;
    }
    geometry_heap.low += size + 3 & ~3;
    return start;
}

uint32 geometry_alloc_high(uint32 size)
{
    FUNCTION_MARKER(0x8002D9FC, "SLES_008.65");
    if (geometry_heap.high - size < geometry_heap.low)
    {
        geometry_fatal_error("Undefined", "Heap B exhausted. - Increase size and try again....");
        return 0;
    }
    geometry_heap.high -= size + 3 & ~3;
    return geometry_heap.high;
}

static void geometry_restore_high(uint32 value)
{
    FUNCTION_MARKER(0x8002DA74, "SLES_008.65");
    geometry_heap.high = value;
}

static sint32 geometry_resize_low(uint32 pointer, uint32 size)
{
    FUNCTION_MARKER(0x8002DA80, "SLES_008.65");
    restore_heap_pointer(pointer);
    return geometry_alloc_low(size) ? -1 : 0;
}

static sint32 geometry_resize_high(uint32 pointer, uint32 size)
{
    FUNCTION_MARKER(0x8002DAB8, "SLES_008.65");
    geometry_restore_high(pointer);
    return geometry_alloc_high(size) ? -1 : 0;
}

uint32 snapshot_geometry_state(void)
{
    FUNCTION_MARKER(0x8002DB08, "SLES_008.65");
    uint32 state = geometry_heap.base;
    uint32 context = geometry_heap.end;
    geometry_heap.low = state;
    geometry_heap.high = context;
    return state;
}

static uint32 snapshot_geometry_context(void)
{
    FUNCTION_MARKER(0x8002DB3C, "SLES_008.65");
    uint32 context = geometry_heap.end;
    geometry_heap.high = context;
    return context;
}

uint32 init_geometry_workspace(void)
{
    FUNCTION_MARKER(0x80041B74, "SLES_008.65");
    model_queue.root = NULL;
    model_queue.remaining = 0x15E0;
    model_queue.count = 0;
    return snapshot_geometry_context();
}

void restore_heap_pointer(uint32 pointer)
{
    FUNCTION_MARKER(0x8002DA68, "SLES_008.65");
    geometry_heap.low = pointer;
}

void restore_render_mark(void)
{
    FUNCTION_MARKER(0x800355F4, "SLES_008.65");
    restore_heap_pointer(geometry_heap.render_mark);
}
