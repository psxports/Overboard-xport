#ifndef TERRAIN_RENDER_H
#define TERRAIN_RENDER_H

#include "xport.h"

uint32 test_grid_region(uint32 column, uint32 row, uint32 level, uint32 elevation);
uint32 draw_world_grid(uint32 sample_time);

uint32 reset_terrain_window(void);
uint32 refresh_terrain_window(uint32 object, uint32 time);

#endif
