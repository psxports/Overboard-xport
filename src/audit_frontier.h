#ifndef OB_AUDIT_FRONTIER_H
#define OB_AUDIT_FRONTIER_H

#include "xport.h"

uint32 ob_memory_unlink_used(uint32 block);
uint32 ob_copy_string(uint32 destination, uint32 source);
uint32 ob_bcd_to_frame(uint32 source);
uint32 ob_memory_merge_next(uint32 block);
uint32 ob_memory_find_identifier(uint32 payload);

#endif
