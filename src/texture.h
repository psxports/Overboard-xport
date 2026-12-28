#ifndef TEXTURE_H
#define TEXTURE_H
#include "xport.h"
#include "heap_blocks.h"

typedef struct
{
    uint32 page_clut;
    uint16 u, v, width, height;
    uint8 swap_axes;
} TEXTURE_REGION;

uint32 acquire_texture_pair(RESOURCE_SLOT *handle);
TEXTURE_REGION resolve_texture_region(uint32 pair);
void set_texture_origins(uint32 x, uint32 y);
uint32 reset_texture_layout(void);
uint32 register_texture_callbacks(void);
uint32 upload_texture_resource(RESOURCE_SLOT *handle);
uint32 upload_palette_resource(RESOURCE_SLOT *handle);
void release_texture_animations(void);
void reset_texture_animations(void);
void stamp_texture_animations(void);
void update_texture_animations(void);
#endif
