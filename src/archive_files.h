#ifndef OB_ARCHIVE_FILES_H
#define OB_ARCHIVE_FILES_H
#include "xport.h"

uint32 archive_reset(void);
uint32 archive_close(uint32 index);
uint32 archive_seek(uint32 index, uint32 offset, uint32 origin);
uint32 archive_size(uint32 index);
uint32 archive_read(uint32 destination, uint32 bytes, uint32 index);
uint32 archive_cache_release(void);
uint32 archive_cache_allocate(uint32 kib);
uint32 archive_cache_default(void);
uint32 archive_read_sectors(uint32 frame, uint32 destination, uint32 sectors);
extern uint32 resource_pin_depth;
sint32 open_resource_directory(void);
uint32 read_resource_block(uint32 handle);
enum
{
    STARTUP_DIRECTORY = 4748,
    MENU_DIRECTORY = 4753,
    COUNTDOWN_DIRECTORY = 5966,
    LOADING_DIRECTORY = 5969
};

uint32 install_resource_directory(uint16 identifier);
#endif
