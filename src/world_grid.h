#ifndef WORLD_GRID_H
#define WORLD_GRID_H

#include "scene_matrices.h"
#include "xport.h"
#include "actor_slots.h"

enum
{
    WORLD_MAP_ID = 358,
    MAP_SECTOR_LIMIT = 8,
    MAP_BLOCK_GROUPS = 36,
    MAP_CELL_GROUPS = 356,
    MAP_SURFACES = 95
};

typedef struct
{
    uint8 surface, damage;
    uint16 elevation;
} MAP_CELL;

typedef struct
{
    uint32 mesh[3];
    sint8 height[9];
    uint8 durability, mask;
    sint8 maximum;
} MAP_SURFACE;

typedef struct
{
    uint16 sectors[MAP_SECTOR_LIMIT * MAP_SECTOR_LIMIT];
    uint16 blocks[MAP_BLOCK_GROUPS * 16];
    MAP_CELL cells[MAP_CELL_GROUPS * 16];
    MAP_SURFACE surfaces[MAP_SURFACES];
} MAP_TERRAIN;

extern MAP_TERRAIN map_terrain;

typedef struct
{
    uint8 sector, block, cell;
} GRID_CURSOR_AXIS;

typedef struct
{
    uint16 *sector, *block;
    MAP_CELL *cell;
    const MAP_SURFACE *surface;
    uint8 level, flags;
    GRID_CURSOR_AXIS x, z;
} GRID_CURSOR;

uint32 locate_grid_cell(uint32 x, uint32 z, GRID_CURSOR *output);
uint32 step_grid_cell(GRID_CURSOR *state, uint32 axis, uint32 increment);

typedef struct GRID_EFFECT
{
    struct GRID_EFFECT *next, *cell_next;
    uint32 handle, shape, radius, workspace;
    uint16 flags;
    uint8 sector, cell, hidden, order_slot, flash;
} GRID_EFFECT;

GRID_EFFECT *create_object_effect(uint32 owner, uint8 kind);
void init_object_effect(GRID_EFFECT *effect, uint32 owner);
void detach_object_effect(GRID_EFFECT *effect);
void release_object_effect(GRID_EFFECT *effect);
void register_grid_effect(GRID_EFFECT *effect);
void unregister_grid_effect(GRID_EFFECT *effect);
uint32 adjust_effect_cell(GRID_EFFECT *effect, SCENE_POSITION *position);
uint32 queue_cell_effects(GRID_EFFECT *first, uint32 options);
void set_effect_flags(GRID_EFFECT *effect, uint32 flags);
uint32 increment_effect_counter(GRID_EFFECT *effect);
uint32 decrement_effect_counter(GRID_EFFECT *effect);

typedef struct
{
    uint32 origin_x, origin_z;
    uint32 origin_x_q8, origin_z_q8;
    uint32 width_q8, depth_q8;
    uint32 cell_size_q8;
    uint32 third_cell, third_cell_q8;
    GRID_EFFECT *registered_effects, *surface_effects;
    GRID_EFFECT *cell_effects[16 * 16];
} WORLD_GRID;

typedef struct
{
    uint8 x, z;
} GRID_CELL_POSITION;

typedef struct
{
    uint8 sector, cell;
} EFFECT_CELL_INDEX;

MAP_CELL *terrain_cell_at(GRID_CELL_POSITION tile);
uint32 terrain_blocks_effect(GRID_CELL_POSITION tile, SCENE_POSITION *position, uint32 radius);
uint32 terrain_cell_flags(uint32 x, uint32 z);
uint32 terrain_matches_height_band(sint32 height, uint32 x, uint32 z);
GRID_CELL_POSITION effect_cell_position(uint8 sector, uint8 cell);
EFFECT_CELL_INDEX effect_cell_index(GRID_CELL_POSITION position);

typedef struct
{
    uint32 first_column, first_row;
    uint32 column, row;
    uint8 camera_column, camera_row;
    uint8 direction;
} GRID_VIEW;

typedef struct
{
    uint32 *vertices;
    uint8 requested;
    sint8 capacity;
    uint8 coordinate, matched;
} TERRAIN_SPAN;

enum
{
    SPANS_PER_LAYER = 48,
    SPANS_PER_SIDE = 3 * SPANS_PER_LAYER
};

typedef struct
{
    TERRAIN_SPAN south[SPANS_PER_SIDE];
    /* pitched views can index one sector beyond the current row bank */
    TERRAIN_SPAN adjacent[3 * SPANS_PER_SIDE + 1];
    uint32 xy[4096];
    uint32 used, rotation;
} TERRAIN_SEAMS;

extern TERRAIN_SEAMS terrain_seams;
uint32 reserve_terrain_span(TERRAIN_SPAN *span, uint32 requested, uint32 stride);

extern const uint8 height_order[4][9];

enum
{
    TERRAIN_STRIDE = 27,
    TERRAIN_LAYERS = 3
};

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
uint32 terrain_read_window(SCENE_POSITION *position, uint32 columns, uint32 rows, sint32 *output);

typedef struct
{
    uint32 cell_size;
    sint16 sector_columns, sector_rows;
    uint16 cell_groups;
    uint8 block_groups, surface_count;
    uint16 placement_count;
    uint8 trigger_count, max_group;
    uint32 origin_x, origin_y, origin_z;
    uint8 theme, environment, spawn_limit, light_category, light_period;
} MAP_METADATA;

typedef struct
{
    uint8 behavior, mode, action, state, limit, group, next, delay;
    uint32 deadline_or_direction;
    uint8 target, row, off_surface, on_surface;
} MAP_TRIGGER;

enum
{
    MAP_TRIGGER_CAPACITY = 65
};

enum
{
    MAP_PLACEMENT_CAPACITY = 353
};

extern ACTOR_PLACEMENT map_placements[MAP_PLACEMENT_CAPACITY];
extern MAP_TRIGGER map_triggers[MAP_TRIGGER_CAPACITY];
void activate_trigger(uint32 index, uint32 mode, uint32 time);
uint32 reset_trigger_actions(uint32 time);

extern MAP_METADATA map_metadata;
extern WORLD_GRID world_grid;
extern GRID_VIEW grid_view;

uint32 locate_world_cell(uint32 x, uint32 z, GRID_CURSOR *state);
uint32 locate_grid_cell_q8(sint32 x, sint32 z, GRID_CURSOR *state);
void world_grid_init(void);
void grid_view_update(void);
void grid_prepare_order(void);
void grid_draw_visible(void);
uint32 grid_draw_cell(uint32 column, uint32 row, const MAP_CELL *surface);

uint32 register_world_map(void);
uint32 restore_map_cells(void);
uint32 refresh_world_cell(const GRID_CURSOR *state);
uint32 destroy_world_surface(uint32 x, uint32 z);
void draw_scrolling_grid(void);
void draw_sea_grid(void);

#endif
