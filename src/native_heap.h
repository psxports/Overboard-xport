#ifndef OB_NATIVE_HEAP_H
#define OB_NATIVE_HEAP_H
#include "xport.h"

typedef uint32 (*RESOURCE_HANDLER)(uint32 handle);
typedef uint32 (*RESOURCE_RELOCATOR)(uint32 handle, uint32 previous);

enum
{
    RESOURCE_LIST = 2,
    RESOURCE_SAMPLE = 64,
    RESOURCE_MODEL = 65,
    RESOURCE_TEXTURE_PAIR = 68,
    RESOURCE_PALETTE = 71,
    RESOURCE_TEXTURE = 72,
    RESOURCE_TREE = 135,
    RESOURCE_EFFECT = 625,
    RESOURCE_POOL = 65534,
};

uint32 register_resource_load(uint16 type, RESOURCE_HANDLER handler);
uint32 register_resource_release(uint16 type, RESOURCE_HANDLER handler);
uint32 register_resource_relocation(uint16 type, RESOURCE_RELOCATOR handler);
sint32 create_resource_type(uint32 type);
uint32 notify_resource_load(uint32 block);
uint32 notify_resource_release(uint32 block);

uint32 ob_native_heap_call(uint32 target, uint32 count, const uint32 *args, uint32 *result);

sint32 evict_unlocked_block(sint32 stop);
uint32 purge_unlocked_blocks(void);
#endif
