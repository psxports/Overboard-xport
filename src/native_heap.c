#include <stdlib.h>

#include "native_heap.h"
#include "heap_blocks.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "psx.h"
#include "native_runtime.h"

static void heap_relocate_block(HEAP_BLOCK *original, HEAP_BLOCK *replacement)
{
    FUNCTION_MARKER(0x800275F8, "SLES_008.65");
    replacement->slot = original->slot;
    replacement->slot->block = replacement;
    replacement->prior = original->prior;
    replacement->before = original->before;
    replacement->after = original->after;
    original->before->after = replacement;
    original->after->before = replacement;
    original->before = original->after = NULL;
    replacement->flags = original->flags;
    replacement->groups = original->groups;
    replacement->references = original->references;
    replacement->pins = original->pins;
    replacement->type = original->type;
    replacement->model = original->model;
    original->model = NULL;
    replacement->data = original->data;
    original->data = NULL;
}

typedef struct
{
    RESOURCE_HANDLER load, release;
    RESOURCE_RELOCATOR relocate;
} RESOURCE_CALLBACKS;

static RESOURCE_CALLBACKS *resource_callbacks(uint16 type)
{
    switch (type)
    {
        case RESOURCE_LIST:
        {
            static RESOURCE_CALLBACKS callbacks;
            return &callbacks;
        }
        case RESOURCE_SAMPLE:
        {
            static RESOURCE_CALLBACKS callbacks;
            return &callbacks;
        }
        case RESOURCE_MODEL:
        {
            static RESOURCE_CALLBACKS callbacks;
            return &callbacks;
        }
        case RESOURCE_TEXTURE_PAIR:
        {
            static RESOURCE_CALLBACKS callbacks;
            return &callbacks;
        }
        case RESOURCE_PALETTE:
        {
            static RESOURCE_CALLBACKS callbacks;
            return &callbacks;
        }
        case RESOURCE_TEXTURE:
        {
            static RESOURCE_CALLBACKS callbacks;
            return &callbacks;
        }
        case RESOURCE_TREE:
        {
            static RESOURCE_CALLBACKS callbacks;
            return &callbacks;
        }
        case RESOURCE_WORLD_MAP:
        {
            static RESOURCE_CALLBACKS callbacks;
            return &callbacks;
        }
        case RESOURCE_POOL:
        {
            static RESOURCE_CALLBACKS callbacks;
            return &callbacks;
        }
        default:
            return NULL;
    }
}

sint32 create_resource_type(uint32 type)
{
    FUNCTION_MARKER(0x800279D4, "SLES_008.65");
    uint16 id = (uint16)type;
    RESOURCE_SLOT *cell = resource_slot(id);
    allocate_heap_resource(cell, 16, 4);
    RESOURCE_CALLBACKS *callbacks = resource_callbacks(id);
    if (callbacks)
        *callbacks = (RESOURCE_CALLBACKS){0};
    return (sint32)assign_resource_type(cell, 0xFFFF);
}

uint32 register_resource_load(uint16 type, RESOURCE_HANDLER handler)
{
    FUNCTION_MARKER(0x80027A3C, "SLES_008.65");
    RESOURCE_SLOT *slot = registered_resource(type);
    RESOURCE_CALLBACKS *callbacks = resource_callbacks(type);
    XASSERT(slot && callbacks);
    if (!slot || !callbacks)
        return 0;
    callbacks->load = handler;
    return slot->identifier;
}

uint32 register_resource_release(uint16 type, RESOURCE_HANDLER handler)
{
    FUNCTION_MARKER(0x80027A74, "SLES_008.65");
    RESOURCE_SLOT *slot = registered_resource(type);
    RESOURCE_CALLBACKS *callbacks = resource_callbacks(type);
    XASSERT(slot && callbacks);
    if (!slot || !callbacks)
        return 0;
    callbacks->release = handler;
    return slot->identifier;
}

uint32 register_resource_relocation(uint16 type, RESOURCE_RELOCATOR handler)
{
    FUNCTION_MARKER(0x80027AAC, "SLES_008.65");
    RESOURCE_SLOT *slot = registered_resource(type);
    RESOURCE_CALLBACKS *callbacks = resource_callbacks(type);
    XASSERT(slot && callbacks);
    if (!slot || !callbacks)
        return 0;
    callbacks->relocate = handler;
    return slot->identifier;
}

uint32 notify_resource_load(HEAP_BLOCK *block)
{
    FUNCTION_MARKER(0x800276B4, "SLES_008.65");
    uint16 type = block->type;
    RESOURCE_SLOT *slot = registered_resource(type);
    native_pump();
    RESOURCE_CALLBACKS *callbacks = resource_callbacks(type);
    if (!slot || !callbacks || !callbacks->load)
        return 0;
    uint32 result = callbacks->load(block->slot);
    native_pump();
    return result;
}

uint32 notify_resource_release(HEAP_BLOCK *block)
{
    FUNCTION_MARKER(0x80027710, "SLES_008.65");
    uint16 type = block->type;
    RESOURCE_SLOT *slot = registered_resource(type);
    RESOURCE_CALLBACKS *callbacks = resource_callbacks(type);
    if (!slot || !callbacks || !callbacks->release)
        return 0;
    uint32 result = callbacks->release(block->slot);
    native_pump();
    return result;
}

static uint32 heap_notify_relocation(HEAP_BLOCK *block, uint32 old_payload)
{
    FUNCTION_MARKER(0x8002776C, "SLES_008.65");
    uint16 type = block->type;
    RESOURCE_SLOT *slot = registered_resource(type);
    RESOURCE_CALLBACKS *callbacks = resource_callbacks(type);
    if (!slot || !callbacks || !callbacks->relocate)
        return 0;
    uint32 result = callbacks->relocate(block->slot, old_payload);
    native_pump();
    return result;
}

static void heap_exhausted(void)
{
    xport_message_error("Overboard!", "Insufficient contiguous heap space");
    exit(1);
}

uint32 split_heap_block(HEAP_BLOCK *block, uint32 size)
{
    FUNCTION_MARKER(0x800271ec, "SLES_008.65");
    uint32 padding = ((0 - size) & 3) + 4;
    uint32 required = size + padding;
    uint32 spare = block->capacity - required;
    if (spare < 56)
    {
        block->padding = padding + spare;
        return 1;
    }
    block->capacity = required;
    HEAP_BLOCK *tail = memory_insert_physical(block->offset + required + 40, block, spare - 40);
    uint32 result = memory_coalesce_free(tail);
    block->padding = padding;
    return result;
}

HEAP_BLOCK *allocate_movable_block(uint32 size, HEAP_BLOCK *stop)
{
    FUNCTION_MARKER(0x80026d30, "SLES_008.65");
    RESOURCE_SLOT *stop_handle = stop->slot;
    uint32 required = size + 7 & ~3;
    if (!heap_accounting.available || heap_roots.free_tail->before->capacity < required)
    {
        while (heap_accounting.available < required + 40)
        {
            if (!evict_unlocked_block(stop_handle->block))
                return 0;
        }
        if (heap_roots.free_tail->before->capacity < required)
        {
            for (;;)
            {
                compact_heap(required);
                native_pump();
                if (heap_roots.free_tail->before->capacity >= required)
                    break;
                if (!evict_unlocked_block(stop_handle->block))
                    return 0;
            }
        }
    }

    HEAP_BLOCK *chosen = heap_roots.end;
    HEAP_BLOCK *block = heap_roots.free_tail->before;
    while (block->capacity >= required)
    {
        if (block->offset < chosen->offset)
            chosen = block;
        block = block->before;
    }
    memory_unlink_free(chosen);
    chosen->padding = 0;
    split_heap_block(chosen, size);
    return chosen;
}

sint32 vacate_heap_block(HEAP_BLOCK *block)
{
    FUNCTION_MARKER(0x8002744c, "SLES_008.65");
    uint32 flags = block->flags;
    uint32 size = block->capacity - block->padding;
    if (flags & 1 && !block->references)
    {
        HEAP_BLOCK *stop = flags & 2 && !block->pins ? block : heap_roots.used_head;
        block->references += 1u;
        HEAP_BLOCK *replacement = allocate_movable_block(size, stop);
        block->references -= 1u;
        if (replacement)
        {
            heap_relocate_block(block, replacement);
            native_pump();
            native_pump();
            uint32 result = heap_notify_relocation(replacement, block->offset + 40);
            native_pump();
            block->flags = 0;
            return (sint32)result;
        }
    }
    if (!(block->flags & 2) || block->pins || block->references)
        heap_exhausted();
    unbind_heap_resource(block);
    uint32 result = memory_unlink_used(block);
    native_pump();
    block->flags = 0;
    return (sint32)result;
}

HEAP_BLOCK *allocate_fixed_block(uint32 size)
{
    FUNCTION_MARKER(0x80026f48, "SLES_008.65");
    uint32 required = size + 7 & ~3;
    uint32 span = 0;
    HEAP_BLOCK *block = heap_roots.end->previous;
    while (block)
    {
        if (block->flags & 0x80 || !block->references && (block->flags & 1 || block->flags & 2 && !block->pins))
        {
            span += 40 + block->capacity;
            if (span >= required + 40)
                break;
        }
        else
            span = 0;
        block = block->previous;
    }
    if (!block)
        heap_exhausted();

    uint32 take = required + 40 - (span - block->capacity - 40);
    if (take < 56)
        take = 56;
    uint32 prefix = block->capacity + 40 >= take ? block->capacity + 40 - take : 0;
    uint32 was_free = block->flags & 0x80;
    if (was_free)
    {
        memory_unlink_free(block);
        native_pump();
    }
    else
        vacate_heap_block(block);
    if (prefix >= 56)
    {
        HEAP_BLOCK *suffix = memory_insert_physical(block->offset + prefix, block, take - 40);
        native_pump();
        block->capacity = prefix - 40;
        if (was_free)
            memory_insert_free(block);
        else
            memory_coalesce_free(block);
        native_pump();
        block = suffix;
    }

    while (block->capacity < required)
    {
        HEAP_BLOCK *next = block->next;
        if (next->flags & 0x80)
        {
            memory_unlink_free(next);
            native_pump();
        }
        else
            vacate_heap_block(next);
        memory_merge_next(block);
        native_pump();
    }
    block->padding = block->capacity - size;
    return block;
}

void resize_heap_block(HEAP_BLOCK *block, sint32 size)
{
    FUNCTION_MARKER(0x80027274, "SLES_008.65");
    if (block->flags & 1 && !block->references)
    {
        move_resized_block(block, size);
        native_pump();
        return;
    }

    uint32 required = size + 7u & ~3;
    memory_lock_block(block, 2);
    native_pump();
    uint32 capacity = block->capacity;
    HEAP_BLOCK *last = block;
    while (capacity < required)
    {
        HEAP_BLOCK *next = last->next;
        if (next == heap_roots.end || !next)
            heap_exhausted();
        if (!(next->flags & 0x80))
        {
            if (!(next->flags & 3) || next->references || next->pins)
            {
                native_pump();
            }
            last = next;
            capacity += 40 + last->capacity;
            last->references += 1u;
            continue;
        }
        memory_unlink_free(next);
        native_pump();
        if (required < capacity + next->capacity + 40)
        {
            uint32 take = required - capacity;
            if (take < 56)
                take = 56;
            if (next->capacity >= take - 36)
                split_heap_block(next, take - 40);
        }
        uint32 extra = 40 + next->capacity;
        capacity += extra;
        last->padding += extra;
        memory_merge_next(last);
        native_pump();
    }
    while (block->capacity < required)
    {
        HEAP_BLOCK *next = block->next;
        next->references -= 1u;
        vacate_heap_block(next);
        memory_merge_next(block);
        native_pump();
    }
    split_heap_block(block, size);
    memory_unlock_block(block, 2);
    native_pump();
    return;
}

void move_resized_block(HEAP_BLOCK *header, uint32 size)
{
    FUNCTION_MARKER(0x8002755C, "SLES_008.65");
    HEAP_BLOCK *heap = heap_roots.used_head;
    RESOURCE_SLOT *link = header->slot;
    header->pins = (uint16)(header->pins + 1);
    HEAP_BLOCK *result = allocate_movable_block(size, heap);
    if (!result)
        heap_exhausted();
    HEAP_BLOCK *previous = link->block;
    --previous->pins;
    heap_relocate_block(previous, result);
    native_pump();
    native_pump();
    heap_notify_relocation(result, previous->offset + 40);
    native_pump();
    memory_coalesce_free(previous);
}

void compact_heap(uint32 requested)
{
    FUNCTION_MARKER(0x80026A0C, "SLES_008.65");
    HEAP_BLOCK *block = heap_roots.first;
    while (block)
    {
        if (heap_roots.free_tail->before->capacity >= requested)
            break;
        if (block->flags & 0x80)
        {
            HEAP_BLOCK *next = block->next;
            if (next)
            {
                uint32 capacity = block->capacity - 4;
                HEAP_BLOCK *candidate = heap_roots.end;
                while (next->offset < candidate->offset)
                {
                    if (candidate->flags & 1 && !candidate->references)
                    {
                        if (capacity >= candidate->capacity - candidate->padding)
                            break;
                    }
                    candidate = candidate->previous;
                }
                if (next->offset < candidate->offset)
                {
                    memory_unlink_free(block);
                    heap_relocate_block(candidate, block);
                    native_pump();
                    native_pump();
                    split_heap_block(block, candidate->capacity - candidate->padding);
                    heap_notify_relocation(block, candidate->offset + 40);
                    native_pump();
                    memory_coalesce_free(candidate);
                }
                else if (next->flags & 1 && !next->references)
                {
                    uint32 available = next->capacity - next->padding;
                    memory_unlink_free(block);
                    uint32 old_offset = next->offset + 40;
                    heap_relocate_block(next, block);
                    memory_merge_next(block);
                    native_pump();
                    native_pump();
                    heap_notify_relocation(block, old_offset);
                    native_pump();
                    split_heap_block(block, available);
                }
            }
        }
        block = block->next;
    }
}

sint32 evict_unlocked_block(HEAP_BLOCK *stop)
{
    FUNCTION_MARKER(0x80026EB8, "SLES_008.65");
    HEAP_BLOCK *node = heap_roots.used_tail;
    if (node == stop)
        return 0;
    do
    {
        if ((node->flags & 2u) != 0 && node->pins == 0 && node->references == 0)
            break;
        node = node->before;
    } while (node != stop);
    if (node == stop)
        return 0;
    uint32 result = node->capacity;
    release_heap_resource(node->slot);
    return (sint32)result;
}

uint32 purge_unlocked_blocks(void)
{
    FUNCTION_MARKER(0x80026418, "SLES_008.65");
    uint32 result;
    do
    {
        result = evict_unlocked_block(heap_roots.used_head);
    } while (result != 0);
    return result;
}

typedef struct
{
    RESOURCE_SLOT header, storage, slots[256];
    uint16 available;
    uint8 occupied[256];
} HANDLE_PAGE;

static HANDLE_PAGE handle_pages[256];

uint32 initialize_handle_directory(void)
{
    FUNCTION_MARKER(0x80027F54, "SLES_008.65");
    static RESOURCE_SLOT directory;
    allocate_heap_resource(&directory, 1028, 4);
    native_pump();
    return 256;
}

static void create_handle_page(uint32 group)
{
    FUNCTION_MARKER(0x80027ED8, "SLES_008.65");
    if (group >= 256)
        native_missing(0x80027ED8, 256, group);
    HANDLE_PAGE *page = &handle_pages[group];
    allocate_heap_resource(&page->header, 40, 4);
    native_pump();
    page->available = group ? 256 : 255;
    if (!group)
        page->occupied[0] = 1;
}

void attach_handle_page(uint32 group)
{
    FUNCTION_MARKER(0x80027E54, "SLES_008.65");
    create_handle_page(group);
    native_pump();
}

static void allocate_handle_page(uint32 group)
{
    FUNCTION_MARKER(0x80027E90, "SLES_008.65");
    create_handle_page(group);
    native_pump();
    allocate_heap_resource(&handle_pages[group].storage, 1024, 4);
    native_pump();
}

uint32 reserve_handle(uint16 identifier)
{
    FUNCTION_MARKER(0x80027CD0, "SLES_008.65");
    uint32 group = identifier >> 8;
    uint32 index = identifier & 255;
    if (!handle_pages[group].header.block)
        allocate_handle_page(group);
    HANDLE_PAGE *slots = &handle_pages[group];
    if (slots->occupied[index])
        return 0;
    --slots->available;
    slots->occupied[index] = 1;
    slots->slots[index].identifier = identifier;
    return UINT32_MAX;
}

uint32 allocate_handle(void)
{
    FUNCTION_MARKER(0x80027B24, "SLES_008.65");
    for (uint32 group = 0; group < 256; ++group)
    {
        if (!handle_pages[group].header.block)
            allocate_handle_page(group);
        HANDLE_PAGE *slots = &handle_pages[group];
        if (!slots->available)
            continue;
        for (uint32 index = 0; index < 256; ++index)
        {
            if (slots->occupied[index])
                continue;
            slots->occupied[index] = 1;
            --slots->available;
            slots->slots[index].identifier = (uint16)(group << 8 | index);
            return slots->slots[index].identifier;
        }
    }
    return 0;
}

uint32 release_handle(uint16 identifier)
{
    FUNCTION_MARKER(0x80027C28, "SLES_008.65");
    HANDLE_PAGE *page = &handle_pages[identifier >> 8];
    uint32 index = identifier & 255;
    RESOURCE_SLOT *slot = &page->slots[index];
    if (slot->block)
        release_heap_resource(slot);
    *slot = (RESOURCE_SLOT){0};
    ++page->available;
    page->occupied[index] = 0;
    return ~(128u >> (index & 7));
}

uint32 resource_identifier(const RESOURCE_SLOT *slot)
{
    FUNCTION_MARKER(0x80027D78, "SLES_008.65");
    return slot ? slot->identifier : 0;
}

RESOURCE_SLOT *resource_slot(uint32 identifier)
{
    FUNCTION_MARKER(0x80027DF8, "SLES_008.65");
    HANDLE_PAGE *page = &handle_pages[identifier >> 8 & 255];
    uint32 index = identifier & 255;
    if (!page->occupied[index])
        return NULL;
    return &page->slots[index];
}

enum
{
    POOL_CLASS_COUNT = 1024,
    POOL_PAGE_COUNT = 2048,
    POOL_PAGE_BYTES = 2024,
    POOL_MAX_ENTRIES = POOL_PAGE_BYTES / 12,
    POOL_EMPTY = 255,
    POOL_OCCUPIED = 254
};

typedef struct POOL_PAGE POOL_PAGE;

typedef struct
{
    POOL_PAGE *first, *current;
} POOL_CLASS;

struct POOL_PAGE
{
    RESOURCE_SLOT charge;
    POOL_PAGE *next;
    POOL_PAGE **link;
    POOL_CLASS *group;
    uint8 first, count;
    uint8 free_list[POOL_MAX_ENTRIES];
};

static POOL_CLASS pool_classes[POOL_CLASS_COUNT];
static POOL_PAGE pool_pages[POOL_PAGE_COUNT];

static void unlink_pool_page(POOL_PAGE *page)
{
    FUNCTION_MARKER(0x80026444, "SLES_008.65");
    *page->link = page->next;
    if (page->next)
        page->next->link = page->link;
}

static uint32 release_pool_page(RESOURCE_SLOT *slot)
{
    FUNCTION_MARKER(0x80026278, "SLES_008.65");
    POOL_PAGE *page = slot->pool;
    if (page->group->current == page)
        page->group->current = NULL;
    unlink_pool_page(page);
    return 0;
}

void initialize_scene_pools(void)
{
    FUNCTION_MARKER(0x800260F8, "SLES_008.65");
    static RESOURCE_SLOT directory;
    allocate_heap_resource(&directory, 0x2000, 4);
    native_pump();
    reserve_handle(RESOURCE_POOL);
    create_resource_type(RESOURCE_POOL);
    register_resource_release(RESOURCE_POOL, release_pool_page);
}

static POOL_PAGE *create_pool_page(POOL_PAGE **link, POOL_CLASS *group, uint32 size)
{
    FUNCTION_MARKER(0x80026164, "SLES_008.65");
    uint32 stride = size + 4;
    uint32 count = stride >= POOL_PAGE_BYTES ? 1u : POOL_PAGE_BYTES / stride;
    uint32 padding = stride >= POOL_PAGE_BYTES ? 0u : POOL_PAGE_BYTES % stride;
    if (padding > 256)
        padding = 0;
    uint32 index = 0;
    while (index < POOL_PAGE_COUNT && pool_pages[index].charge.block)
    {
        ++index;
    }
    if (index == POOL_PAGE_COUNT)
        heap_exhausted();
    POOL_PAGE *page = &pool_pages[index];
    page->charge.pool = page;
    allocate_heap_resource(&page->charge, count * stride + padding + 24, 6);
    page->next = NULL;
    page->link = link;
    page->group = group;
    *link = page;
    group->current = page;
    page->count = (uint8)count;
    page->first = 0;
    for (uint32 i = 0; i < count; ++i)
    {
        page->free_list[i] = i + 1 == count ? POOL_EMPTY : (uint8)(i + 1);
    }
    assign_resource_type(&page->charge, RESOURCE_POOL);
    return page;
}

uint32 allocate_pool_object(uint32 size)
{
    FUNCTION_MARKER(0x800262CC, "SLES_008.65");
    uint32 index = size ? (size - 1) >> 3 : 0;
    if (index >= POOL_CLASS_COUNT)
        heap_exhausted();
    POOL_CLASS *group = &pool_classes[index];
    POOL_PAGE *page = group->current;
    if (!page)
    {
        POOL_PAGE **link = &group->first;
        while (*link && (*link)->first == POOL_EMPTY)
        {
            link = &(*link)->next;
        }
        page = *link;
        if (!page)
            page = create_pool_page(link, group, (index + 1) * 8);
        group->current = page;
    }
    uint32 entry = page->first;
    page->first = page->free_list[entry];
    page->free_list[entry] = POOL_OCCUPIED;
    if (page->first == POOL_EMPTY)
        group->current = NULL;
    ++page->charge.block->pins;
    return ((uint32)(page - pool_pages) + 1u) << 12 | entry << 4;
}

uint32 release_pool_object(uint32 object)
{
    FUNCTION_MARKER(0x800263B4, "SLES_008.65");
    uint32 number = (object >> 12) - 1;
    uint32 entry = object >> 4 & 255;
    if (number >= POOL_PAGE_COUNT || object & 15)
        abort();
    POOL_PAGE *page = &pool_pages[number];
    if (!page->charge.block || entry >= page->count || page->free_list[entry] != POOL_OCCUPIED)
        abort();
    page->free_list[entry] = page->first;
    page->first = (uint8)entry;
    --page->charge.block->pins;
    POOL_PAGE *first = page->group->current;
    uint32 higher = !first || first->charge.block->offset < page->charge.block->offset;
    if (first && higher)
        page->group->current = page;
    return higher;
}
