#ifndef NATIVE_HEAP_H
#define NATIVE_HEAP_H
#include "heap_blocks.h"
#include "xport.h"

typedef uint32 (*RESOURCE_HANDLER)(RESOURCE_SLOT *handle);
typedef uint32 (*RESOURCE_RELOCATOR)(RESOURCE_SLOT *handle, uint32 previous);

enum
{
    RESOURCE_LIST = 2,
    RESOURCE_SAMPLE = 64,
    RESOURCE_MODEL = 65,
    RESOURCE_TEXTURE_PAIR = 68,
    RESOURCE_PALETTE = 71,
    RESOURCE_TEXTURE = 72,
    RESOURCE_TREE = 135,
    RESOURCE_WORLD_MAP = 625,
    RESOURCE_POOL = 65534,
};

uint32 register_resource_load(uint16 type, RESOURCE_HANDLER handler);
uint32 register_resource_release(uint16 type, RESOURCE_HANDLER handler);
uint32 register_resource_relocation(uint16 type, RESOURCE_RELOCATOR handler);
sint32 create_resource_type(uint32 type);
uint32 notify_resource_load(HEAP_BLOCK *block);
uint32 notify_resource_release(HEAP_BLOCK *block);

uint32 split_heap_block(HEAP_BLOCK *block, uint32 size);
HEAP_BLOCK *allocate_movable_block(uint32 size, HEAP_BLOCK *stop);
sint32 vacate_heap_block(HEAP_BLOCK *block);
HEAP_BLOCK *allocate_fixed_block(uint32 size);
void resize_heap_block(HEAP_BLOCK *block, sint32 size);
void move_resized_block(HEAP_BLOCK *header, uint32 size);
void compact_heap(uint32 requested);

sint32 evict_unlocked_block(HEAP_BLOCK *stop);
uint32 purge_unlocked_blocks(void);

uint32 initialize_handle_directory(void);
void attach_handle_page(uint32 group);
uint32 reserve_handle(uint16 identifier);
uint32 allocate_handle(void);
uint32 release_handle(uint16 identifier);
void initialize_scene_pools(void);
uint32 allocate_pool_object(uint32 size);
uint32 release_pool_object(uint32 object);

uint32 resource_identifier(const RESOURCE_SLOT *slot);
RESOURCE_SLOT *resource_slot(uint32 identifier);
#endif
