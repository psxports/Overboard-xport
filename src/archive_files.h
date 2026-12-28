#ifndef ARCHIVE_FILES_H
#define ARCHIVE_FILES_H

#include "heap_blocks.h"
#include "xport.h"

uint32 archive_reset(void);
void archive_cache_release(void);
uint32 archive_cache_allocate(uint32 kib);
uint32 archive_cache_default(void);
sint32 open_resource_directory(void);
uint32 read_resource_block(RESOURCE_SLOT *handle);

enum
{
    STARTUP_DIRECTORY = 4748,
    MENU_DIRECTORY = 4753,
    COUNTDOWN_DIRECTORY = 5966,
    LOADING_DIRECTORY = 5969
};

uint32 install_resource_directory(uint16 identifier);

RESOURCE_SLOT *texture_resource_slot(uint32 identifier);
uint32 swap_bytes(uint32 value);
RESOURCE_SLOT *acquire_resource(RESOURCE_SLOT *handle);
RESOURCE_SLOT *acquire_resource_by_id(uint32 identifier);
uint32 discard_resource(RESOURCE_SLOT *handle);
sint32 ensure_resource_loaded(RESOURCE_SLOT *handle);
uint32 load_resource_list(RESOURCE_SLOT *handle);

#endif
