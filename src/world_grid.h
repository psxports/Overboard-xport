#ifndef WORLD_GRID_H
#define WORLD_GRID_H

#include "xport.h"

typedef struct
{
    uint32 origin_x, origin_z;
    uint32 origin_x_q8, origin_z_q8;
    uint32 width_q8, depth_q8;
    uint32 cell_size_q8;
    uint32 third_cell, third_cell_q8;
} WORLD_GRID;

typedef struct
{
    uint32 first_column, first_row;
    uint32 column, row;
    uint8 camera_column, camera_row;
    uint8 direction;
} GRID_VIEW;

extern const uint8 height_order[4][9];
enum { TERRAIN_STRIDE = 27, TERRAIN_LAYERS = 3 };

typedef struct
{
    sint32 heights[TERRAIN_STRIDE * TERRAIN_STRIDE];
    sint16 cell_x, cell_z;
    uint32 sample_time;
    uint32 threshold[TERRAIN_LAYERS], update_time[TERRAIN_LAYERS], layer_time[TERRAIN_LAYERS];
    sint8 offset_x[TERRAIN_LAYERS], offset_z[TERRAIN_LAYERS];
} TERRAIN_WINDOW;

extern TERRAIN_WINDOW terrain_window;
uint32 terrain_sample_cell(sint32 output[9], uint32 x, uint32 z);
sint32 terrain_height(uint32 x, uint32 z);
uint32 terrain_above_depth_limit(uint32 x, uint32 z);
uint32 terrain_read_window(uint32 position, uint32 columns, uint32 rows, sint32 *output);
extern WORLD_GRID world_grid;
extern GRID_VIEW grid_view;

uint32 locate_world_cell(uint32 x, uint32 z, uint32 state);
uint32 locate_grid_cell_q8(sint32 x, sint32 z, uint32 state);
void world_grid_init(void);
void grid_view_update(void);
void grid_prepare_order(void);
void grid_draw_visible(uint32 map);
uint32 grid_draw_cell(uint32 column, uint32 row, uint32 surface);

#endif
