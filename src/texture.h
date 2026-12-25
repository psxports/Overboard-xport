#ifndef OB_TEXTURE_H
#define OB_TEXTURE_H
#include "xport.h"
void set_texture_origins(uint32 x, uint32 y);
uint32 reset_texture_layout(void);
uint32 register_texture_callbacks(void);
uint32 upload_texture_resource(uint32 handle);
uint32 upload_palette_resource(uint32 handle);
#endif
