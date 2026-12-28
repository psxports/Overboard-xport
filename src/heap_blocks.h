#ifndef HEAP_BLOCKS_H
#define HEAP_BLOCKS_H

#include "xport.h"

typedef struct
{
    uint32 block_count, free_count, used_count;
    uint32 capacity, available;
} HEAP_ACCOUNTING;

typedef struct
{
    uint32 available, largest_payload, free_count, used_count;
} HEAP_STATISTICS;

typedef struct HEAP_BLOCK HEAP_BLOCK;

typedef struct
{
    HEAP_BLOCK *block;
    struct POOL_PAGE *pool;
    uint32 tag;
    uint16 identifier;
} RESOURCE_SLOT;

struct HEAP_BLOCK
{
    HEAP_BLOCK *previous, *next;
    HEAP_BLOCK *before, *after;
    HEAP_BLOCK *prior;
    RESOURCE_SLOT *slot;
    uint8 *data;
    struct MODEL_RESOURCE *model;
    uint32 offset, capacity, padding;
    uint16 references, pins, type;
    uint8 flags, groups;
};

extern RESOURCE_SLOT geometry_reservation;

typedef struct
{
    HEAP_BLOCK *first, *end;
    HEAP_BLOCK *free_head, *free_tail;
    HEAP_BLOCK *used_head, *used_tail;
} HEAP_ROOTS;

extern HEAP_ROOTS heap_roots;
extern HEAP_ACCOUNTING heap_accounting;

uint32 memory_unlink_used(HEAP_BLOCK *block);
uint32 memory_merge_next(HEAP_BLOCK *block);
uint32 memory_coalesce_free(HEAP_BLOCK *block);
uint32 memory_unlock_block(HEAP_BLOCK *block, uint32 flags);
uint32 align_value(uint32 value, uint32 alignment);
uint32 memory_unlock_handle(RESOURCE_SLOT *handle, uint32 flags);
uint32 memory_payload_size(RESOURCE_SLOT *handle);
uint32 memory_release_reference(RESOURCE_SLOT *handle);
void resize_heap_resource(RESOURCE_SLOT *handle, uint32 requested_size);
uint32 assign_resource_type(RESOURCE_SLOT *handle, uint32 type);
uint32 release_heap_resource(RESOURCE_SLOT *handle);
uint32 allocate_heap_resource(RESOURCE_SLOT *handle, uint32 size, uint32 flags);
void unbind_heap_resource(HEAP_BLOCK *block);
uint32 shrink_heap_resource(RESOURCE_SLOT *handle, uint32 size);
void shutdown_heap(void);
void initialize_heap(uint32 size);
void attach_resource_pages(void);
uint32 memory_query_statistics(HEAP_STATISTICS *output);
uint32 memory_unlink_free(HEAP_BLOCK *block);
HEAP_BLOCK *memory_insert_physical(uint32 offset, HEAP_BLOCK *previous, uint32 size);
uint32 memory_insert_free(HEAP_BLOCK *block);
uint32 memory_lock_block(HEAP_BLOCK *block, uint32 flags);
uint32 memory_lock_handle(RESOURCE_SLOT *handle, uint32 flags);
RESOURCE_SLOT *registered_resource(uint32 identifier);

typedef struct
{
    uint32 base, end, low, high, render_mark;
} GEOMETRY_HEAP;

extern GEOMETRY_HEAP geometry_heap;

void geometry_fatal_error(const char *name, const char *message);
uint32 shutdown_geometry_heap(void);
uint32 resize_geometry_heap(uint32 bytes);
uint32 geometry_alloc_low(uint32 size);
uint32 geometry_alloc_high(uint32 size);
uint32 snapshot_geometry_state(void);
uint32 init_geometry_workspace(void);
void restore_heap_pointer(uint32 pointer);
void restore_render_mark(void);

#endif
