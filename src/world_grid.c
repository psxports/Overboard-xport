#include <string.h>

#include "world_grid.h"
#include "heap_blocks.h"
#include "xport.h"
#include "session.h"
#include "frame.h"
#include "hd.h"
#include "actor_slots.h"
#include "game_clock.h"
#include "actors.h"
#include "native_heap.h"
#include "scene_matrices.h"
#include "game_camera.h"
#include "psx.h"
#include "sprite_packets.h"
#include "native_runtime.h"
#include "archive_files.h"
#include "grid_effects.h"
#include "particle_effects.h"
#include "terrain_render.h"

TERRAIN_SEAMS terrain_seams;

const uint8 height_order[4][9] = {
    {6, 7, 8, 3, 4, 5, 0, 1, 2},
    {0, 3, 6, 1, 4, 7, 2, 5, 8},
    {2, 1, 0, 5, 4, 3, 8, 7, 6},
    {8, 5, 2, 7, 4, 1, 6, 3, 0},
};

WORLD_GRID world_grid;
MAP_TERRAIN map_terrain;
MAP_METADATA map_metadata;
ACTOR_PLACEMENT map_placements[MAP_PLACEMENT_CAPACITY];
MAP_TRIGGER map_triggers[MAP_TRIGGER_CAPACITY];
GRID_VIEW grid_view;

void world_grid_init(void)
{
    FUNCTION_MARKER(0x8004A1C0, "SLES_008.65");
    acquire_resource_by_id(WORLD_MAP_ID);
    world_grid.registered_effects = NULL;
    world_grid.surface_effects = NULL;
    clear_effect_workspace();
    native_pump();

    uint32 size = map_metadata.cell_size;
    uint32 span_x = map_metadata.sector_columns * size;
    uint32 span_z = map_metadata.sector_rows * size;
    world_grid.cell_size_q8 = size << 8;
    world_grid.origin_x = span_x * 8;
    world_grid.origin_z = span_z * 8;
    world_grid.origin_x_q8 = span_x << 11;
    world_grid.origin_z_q8 = span_z << 11;
    world_grid.width_q8 = span_x << 12;
    world_grid.depth_q8 = span_z << 12;
    world_grid.third_cell_q8 = (sint32)world_grid.cell_size_q8 / 3;
    world_grid.third_cell = (sint32)size / 3;
}

static sint32 grid_divide(sint32 numerator, sint32 denominator, uint32 fault)
{
    if (denominator == 0)
        native_missing(fault, UINT32_MAX, 1);
    if ((uint32)numerator == 0x80000000 && denominator == -1)
        native_missing(fault, UINT32_MAX, 1);
    return numerator / denominator;
}

void grid_view_update(void)
{
    FUNCTION_MARKER(0x8004CD2C, "SLES_008.65");
    sint32 first = grid_divide((sint32)(scene_camera.position.x + world_grid.origin_x), (sint32)map_metadata.cell_size, 0x8004CD58);
    grid_view.camera_column = (uint8)first;
    sint32 second = grid_divide((sint32)(world_grid.origin_z - scene_camera.position.z), (sint32)map_metadata.cell_size, 0x8004CDC8);
    grid_view.first_column = (first & 0xF0) - 16;
    grid_view.camera_row = (uint8)second;
    grid_view.first_row = (second & 0xF0) - 16;
}

/* source SLES_008.65 0x800736DC */
static const uint8 cell_order[4][4] = {
    {0, 1, 2, 3},
    {1, 0, 2, 3},
    {2, 3, 1, 0},
    {3, 2, 1, 0},
};

/* source SLES_008.65 0x800736EC */
static const sint8 column_order[4][3] = {
    {0, 1,  -1  },
    {0, 1,  -128},
    {0, -1, 1   },
    {0, -1, -128},
};

/* source SLES_008.65 0x800736F8 */
static const sint8 row_order[4][3] = {
    {0, -1, -128},
    {0, 1,  -1  },
    {0, 1,  -128},
    {0, -1, 1   },
};

typedef struct
{
    uint8 sector;
    uint8 phase;
    uint8 detail[4];
} GRID_SECTOR;

typedef struct
{
    uint32 count;
    GRID_SECTOR sectors[3];
} GRID_AXIS;

static GRID_AXIS columns, rows;

static void build_grid_axis(GRID_AXIS *axis, const sint8 order[3], uint32 position, sint32 limit)
{
    FUNCTION_MARKER(0x8004CF28, "SLES_008.65");
    uint32 phase = position >> 2 & 3;
    axis->count = 0;
    for (uint32 i = 0; i < 3; ++i)
    {
        sint32 step = order[i];
        if (step == -128)
            continue;
        sint32 coordinate = ((sint32)position >> 4) + step;
        if (coordinate < 0 || coordinate >= limit)
            continue;

        GRID_SECTOR *sector = &axis->sectors[axis->count++];
        sector->sector = (uint8)coordinate;
        if (step)
        {
            sector->phase = step < 0 ? 3 : 0;
            for (uint32 j = 0; j < 4; ++j)
            {
                sector->detail[j] = sector->phase;
            }
        }
        else
        {
            sector->phase = (uint8)phase;
            sector->detail[0] = position & 3;
            sector->detail[1] = (phase & 1) ? 3 : 0;
            sector->detail[2] = phase >= 2 ? 3 : 0;
            sector->detail[3] = sector->detail[2];
        }
    }
}

void grid_prepare_order(void)
{
    FUNCTION_MARKER(0x8004D0F8, "SLES_008.65");
    uint32 row = grid_view.camera_row;
    if ((sint16)game_camera.pitch >= 0x2C01)
        row += 2;
    build_grid_axis(&columns, column_order[grid_view.direction], grid_view.camera_column, map_metadata.sector_columns);
    build_grid_axis(&rows, row_order[grid_view.direction], row, map_metadata.sector_rows);
}

static void draw_columns_cells(const uint16 *descriptor, uint8 x_order, uint8 z_order, uint32 condition, sint32 coarse_x, sint32 coarse_z)
{
    FUNCTION_MARKER(0x8004D4A0, "SLES_008.65");
    for (uint32 x = 0; x < 4; ++x)
    {
        for (uint32 z = 0; z < 4; ++z)
        {
            uint32 dx = cell_order[x_order][x];
            uint32 dz = cell_order[z_order][z];
            MAP_CELL *cell = map_terrain.cells;
            uint32 block = *descriptor & 0xFFF0u;
            if (block)
                cell += block + dx + 4 * dz;
            uint32 column = coarse_x * 4u + dx;
            uint32 row = coarse_z * 4u + dz;
            uint32 depth = condition;
            if (depth)
            {
                depth = test_grid_region((sint8)column, (sint8)row, 2, (uint32)((sint32)((cell->elevation & 0xFFFCu) << 16) >> 14));
            }
            if (depth != UINT32_MAX)
                grid_draw_cell(column, row, cell);
        }
    }
}

static void draw_columns_blocks(const uint16 *descriptor, const GRID_SECTOR *column, const GRID_SECTOR *row, uint32 condition)
{
    FUNCTION_MARKER(0x8004D2FC, "SLES_008.65");
    for (uint32 x = 0; x < 4; ++x)
    {
        for (uint32 z = 0; z < 4; ++z)
        {
            uint32 dx = cell_order[column->phase][x];
            uint32 dz = cell_order[row->phase][z];
            uint16 *cell = map_terrain.blocks;
            uint32 block = *descriptor & 0xFFF0u;
            if (block)
                cell += block + dx + 4 * dz;
            sint32 coarse_x = (sint8)(dx + 4u * column->sector);
            sint32 coarse_z = (sint8)(dz + 4u * row->sector);
            uint32 depth = condition;
            if (depth)
                depth = test_grid_region(coarse_x, coarse_z, 1, 0);
            if (depth != UINT32_MAX)
                draw_columns_cells(cell, column->detail[x], row->detail[z], depth, coarse_x, coarse_z);
        }
    }
}

static void draw_grid_columns(void)
{
    FUNCTION_MARKER(0x8004D1C0, "SLES_008.65");
    for (uint32 x = 0; x < columns.count; ++x)
    {
        for (uint32 z = 0; z < rows.count; ++z)
        {
            const GRID_SECTOR *column = &columns.sectors[x];
            const GRID_SECTOR *row = &rows.sectors[z];
            uint32 index = column->sector + row->sector * map_metadata.sector_columns;
            uint16 *cell = &map_terrain.sectors[index];
            uint32 depth = test_grid_region(column->sector, row->sector, 0, 0);
            if (depth == UINT32_MAX)
                continue;
            collect_sector_effects(index & 255);
            draw_columns_blocks(cell, column, row, depth);
            native_pump();
        }
    }
}

static void draw_rows_cells(const uint16 *descriptor, uint8 x_order, uint8 z_order, uint32 condition, sint32 coarse_x, sint32 coarse_z)
{
    FUNCTION_MARKER(0x8004D910, "SLES_008.65");
    for (uint32 z = 0; z < 4; ++z)
    {
        for (uint32 x = 0; x < 4; ++x)
        {
            uint32 dx = cell_order[x_order][x];
            uint32 dz = cell_order[z_order][z];
            MAP_CELL *cell = map_terrain.cells;
            uint32 block = *descriptor & 0xFFF0u;
            if (block)
                cell += block + dx + 4 * dz;
            uint32 column = coarse_x * 4u + dx;
            uint32 row = coarse_z * 4u + dz;
            uint32 depth = condition;
            if (depth)
            {
                depth = test_grid_region((sint8)column, (sint8)row, 2, (uint32)((sint32)((cell->elevation & 0xFFFCu) << 16) >> 14));
            }
            if (depth != UINT32_MAX)
                grid_draw_cell(column, row, cell);
        }
    }
}

static void draw_rows_blocks(const uint16 *descriptor, const GRID_SECTOR *column, const GRID_SECTOR *row, uint32 condition)
{
    FUNCTION_MARKER(0x8004D76C, "SLES_008.65");
    for (uint32 z = 0; z < 4; ++z)
    {
        for (uint32 x = 0; x < 4; ++x)
        {
            uint32 dx = cell_order[column->phase][x];
            uint32 dz = cell_order[row->phase][z];
            uint16 *cell = map_terrain.blocks;
            uint32 block = *descriptor & 0xFFF0u;
            if (block)
                cell += block + dx + 4 * dz;
            sint32 coarse_x = (sint8)(dx + 4u * column->sector);
            sint32 coarse_z = (sint8)(dz + 4u * row->sector);
            uint32 depth = condition;
            if (depth)
                depth = test_grid_region(coarse_x, coarse_z, 1, 0);
            if (depth != UINT32_MAX)
                draw_rows_cells(cell, column->detail[x], row->detail[z], depth, coarse_x, coarse_z);
        }
    }
}

static void draw_grid_rows(void)
{
    FUNCTION_MARKER(0x8004D634, "SLES_008.65");
    for (uint32 z = 0; z < rows.count; ++z)
    {
        for (uint32 x = 0; x < columns.count; ++x)
        {
            const GRID_SECTOR *column = &columns.sectors[x];
            const GRID_SECTOR *row = &rows.sectors[z];
            uint32 index = column->sector + row->sector * map_metadata.sector_columns;
            uint16 *cell = &map_terrain.sectors[index];
            uint32 depth = test_grid_region(column->sector, row->sector, 0, 0);
            if (depth == UINT32_MAX)
                continue;
            collect_sector_effects(index & 255);
            draw_rows_blocks(cell, column, row, depth);
        }
    }
}

void grid_draw_visible(void)
{
    FUNCTION_MARKER(0x8004DFB8, "SLES_008.65");
    if (grid_view.direction == 1 || grid_view.direction == 3)
    {
        draw_grid_columns();
        native_pump();
    }
    else if (grid_view.direction == 0 || grid_view.direction == 2)
        draw_grid_rows();
}

uint32 locate_world_cell(uint32 x, uint32 z, GRID_CURSOR *state)
{
    FUNCTION_MARKER(0x80051400, "SLES_008.65");
    return locate_grid_cell_q8((sint32)((x << 8) + world_grid.origin_x_q8), (sint32)(world_grid.origin_z_q8 - (z << 8)), state);
}

uint32 locate_grid_cell_q8(sint32 x, sint32 z, GRID_CURSOR *state)
{
    FUNCTION_MARKER(0x80051450, "SLES_008.65");
    sint32 size = world_grid.cell_size_q8;
    if (size == 0)
        return native_missing_value(0x80051450, "BREAK 7 signed division by zero");
    if (size == -1 && ((uint32)x == 0x80000000 || (uint32)z == 0x80000000))
        return native_missing_value(0x80051450, "BREAK 6 signed division overflow");
    return locate_grid_cell((uint32)(x / size), (uint32)(z / size), state);
}

typedef struct
{
    uint32 cell_size;
    sint16 columns, rows;
    uint16 cells;
    uint8 blocks, surfaces;
    uint32 sector_offset, block_offset, cell_offset, surface_offset, context_offset;
} MAP_FILE_HEADER;

typedef struct
{
    uint16 placements;
    uint8 triggers, max_group;
    uint32 placement_offset, trigger_offset, reserved;
    uint32 origin_x, origin_y, origin_z;
    uint8 unused[12];
    uint8 theme, environment, spawn_limit, light_category, light_period;
} MAP_FILE_CONTEXT;

static const uint8 *map_section(const RESOURCE_SLOT *map, uint32 offset, uint32 length)
{
    uint32 bytes = map->block->capacity - map->block->padding;
    if (offset > bytes || length > bytes - offset)
        native_missing(0x8004B7A0, bytes, offset);
    return map->block->data + offset;
}

static void bind_map_placements(const RESOURCE_SLOT *map, const MAP_FILE_CONTEXT *context)
{
    FUNCTION_MARKER(0x8004B9B0, "SLES_008.65");
    const uint8 *placements = map_section(map, context->placement_offset, context->placements * 28);
    for (uint32 i = 0; i < context->placements; ++i)
    {
        const uint8 *record = placements + 28 * i;
        ACTOR_PLACEMENT *placement = &map_placements[i];
        memcpy(placement->position.axis, record, 12);
        memcpy(&placement->type, record + 12, 4);
        memcpy(&placement->heading, record + 16, 2);
        memcpy(&placement->mode, record + 18, 2);
        memcpy(&placement->parameter, record + 20, 2);
        memcpy(&placement->group, record + 22, 2);
        placement->flags = record[24];
        placement->selector = record[25];
        placement->action = record[26];
        placement->trigger = record[27];
    }
    const uint8 *triggers = map_section(map, context->trigger_offset, context->triggers * 16);
    for (uint32 i = 0; i < context->triggers; ++i)
    {
        const uint8 *record = triggers + 16 * i;
        MAP_TRIGGER *trigger = &map_triggers[i];
        *trigger = (MAP_TRIGGER){.behavior = record[0], .mode = record[1], .action = record[2], .state = record[3], .limit = record[4], .group = record[5], .next = record[6], .delay = record[7], .target = record[12], .row = record[13], .off_surface = record[14], .on_surface = record[15]};
        memcpy(&trigger->deadline_or_direction, record + 8, 4);
    }
}

static uint32 classify_map_surface(MAP_SURFACE *block)
{
    FUNCTION_MARKER(0x8004BA98, "SLES_008.65");
    sint32 maximum = block->height[0];
    uint32 mask = block->mesh[0] != 0 ? (block->mesh[1] != 0) : (block->mesh[1] != 0 ? 7 : 15);
    for (uint32 index = 1; index < 9; ++index)
    {
        sint32 sample = block->height[index];
        if (maximum < sample)
            maximum = sample;
    }
    if (maximum >= -127)
        mask &= ~8;
    if (maximum >= -39)
        mask &= ~4;
    if (maximum > 0)
        mask &= ~2;
    if (maximum >= 101)
        mask &= ~1;
    block->maximum = (sint8)maximum;
    block->mask = (uint8)mask;
    return 0xFFFFFFFE;
}

static uint32 classify_map_surfaces(void)
{
    FUNCTION_MARKER(0x8004BC2C, "SLES_008.65");
    uint32 count = map_metadata.surface_count;
    MAP_SURFACE *block = map_terrain.surfaces;
    uint32 result = 0xFFFFFFFF;
    for (uint32 index = 0; index < count; ++index)
    {
        result = classify_map_surface(block);
        ++block;
    }
    return result;
}

static uint32 classify_map_block(uint16 *cell)
{
    FUNCTION_MARKER(0x8004BB48, "SLES_008.65");
    uint32 mask = 15;
    uint32 encoded = *cell;
    const MAP_CELL *record = map_terrain.cells + (encoded & 0xFFF0);
    for (uint32 index = 0; index < 16; ++index)
    {
        uint32 block_index = record->surface;
        const MAP_SURFACE *block = &map_terrain.surfaces[block_index];
        uint32 block_mask = block->mask;
        if (block_mask != 0)
            mask &= block_mask;
        else
        {
            mask &= 1;
            if ((((sint32)((uint32)record->elevation << 16)) >> 22) + block->maximum >= 100)
                mask = 0;
        }
        ++record;
    }
    uint32 result = *cell & 0xFFF0u | mask;
    *cell = (uint16)result;
    return result;
}

static uint32 classify_map_blocks(void)
{
    FUNCTION_MARKER(0x8004BC88, "SLES_008.65");
    uint32 count = map_metadata.block_groups << 4;
    uint16 *cell = map_terrain.blocks;
    uint32 result = 0xFFFFFFFF;
    for (uint32 index = 0; index < count; ++index)
    {
        result = classify_map_block(cell);
        ++cell;
    }
    return result;
}

static uint32 classify_map_sector(uint16 *cell)
{
    FUNCTION_MARKER(0x8004BBE4, "SLES_008.65");
    uint32 mask = 15;
    uint32 encoded = *cell;
    const uint16 *entry = map_terrain.blocks + (encoded & 0xFFF0);
    for (uint32 index = 0; index < 16; ++index)
    {
        mask &= *entry;
        ++entry;
    }
    uint32 result = *cell & 0xFFF0u | mask;
    *cell = (uint16)result;
    return result;
}

static uint32 classify_map_sectors(void)
{
    FUNCTION_MARKER(0x8004BCF8, "SLES_008.65");
    uint16 *cell = map_terrain.sectors;
    uint32 remaining = map_metadata.sector_columns * map_metadata.sector_rows - 1;
    uint32 result = 0xFFFFFFFF;
    while (remaining != 0xFFFFFFFF)
    {
        result = classify_map_sector(cell);
        --remaining;
        ++cell;
    }
    return result;
}

static uint32 classify_world_map(void)
{
    FUNCTION_MARKER(0x8004BA60, "SLES_008.65");
    classify_map_surfaces();
    classify_map_blocks();
    return classify_map_sectors();
}

static void decode_map_terrain(const RESOURCE_SLOT *map, const MAP_FILE_HEADER *header)
{
    uint32 width = map_metadata.sector_columns;
    uint32 depth = map_metadata.sector_rows;
    uint32 blocks = map_metadata.block_groups;
    uint32 cells = map_metadata.cell_groups;
    uint32 surfaces = map_metadata.surface_count;
    if (!width || width > MAP_SECTOR_LIMIT || !depth || depth > MAP_SECTOR_LIMIT || !blocks || blocks > MAP_BLOCK_GROUPS || !cells || cells > MAP_CELL_GROUPS || !surfaces || surfaces > MAP_SURFACES)
        native_missing(0x8004B7A0, MAP_SECTOR_LIMIT, width);

    const uint8 *source = map_section(map, header->sector_offset, width * depth * 2);
    for (uint32 i = 0; i < width * depth; ++i)
    {
        uint16 value;
        memcpy(&value, source + 2 * i, sizeof(value));
        if ((uint32)value >> 4 >= blocks)
            native_missing(0x8004B7A0, blocks, value >> 4);
        map_terrain.sectors[i] = value;
    }
    source = map_section(map, header->block_offset, blocks * 32);
    for (uint32 i = 0; i < blocks * 16; ++i)
    {
        uint16 value;
        memcpy(&value, source + 2 * i, sizeof(value));
        if ((uint32)value >> 4 >= cells)
            native_missing(0x8004B7A0, cells, value >> 4);
        map_terrain.blocks[i] = value;
    }
    source = map_section(map, header->cell_offset, cells * 64);
    for (uint32 i = 0; i < cells * 16; ++i, source += 4)
    {
        MAP_CELL cell = {.surface = source[0], .damage = source[1]};
        memcpy(&cell.elevation, source + 2, 2);
        if (cell.surface >= surfaces)
            native_missing(0x8004B7A0, surfaces, cell.surface);
        map_terrain.cells[i] = cell;
    }
    source = map_section(map, header->surface_offset, surfaces * 24);
    for (uint32 i = 0; i < surfaces; ++i, source += 24)
    {
        MAP_SURFACE *surface = &map_terrain.surfaces[i];
        memcpy(surface->mesh, source, 12);
        memcpy(surface->height, source + 12, 9);
        surface->durability = source[21];
    }
}

static uint32 load_world_map(RESOURCE_SLOT *handle)
{
    FUNCTION_MARKER(0x8004B7A0, "SLES_008.65");
    memory_lock_handle(handle, 1);
    native_pump();
    MAP_FILE_HEADER header;
    MAP_FILE_CONTEXT context = {0};
    memcpy(&header, map_section(handle, 0, sizeof(header)), sizeof(header));
    memcpy(&context, map_section(handle, header.context_offset, 45), 45);
    map_metadata = (MAP_METADATA){.cell_size = header.cell_size, .sector_columns = header.columns, .sector_rows = header.rows, .cell_groups = header.cells, .block_groups = header.blocks, .surface_count = header.surfaces, .placement_count = context.placements, .trigger_count = context.triggers, .max_group = context.max_group, .origin_x = context.origin_x, .origin_y = context.origin_y, .origin_z = context.origin_z, .theme = context.theme, .environment = context.environment, .spawn_limit = context.spawn_limit, .light_category = context.light_category, .light_period = context.light_period};
    XASSERT(map_metadata.max_group < ACTOR_GROUP_COUNT);
    if (map_metadata.max_group >= ACTOR_GROUP_COUNT)
        native_missing(0x8004B7A0, ACTOR_GROUP_COUNT, map_metadata.max_group);
    for (uint32 group = 0; group <= map_metadata.max_group; ++group)
    {
        actor_groups[group] = NULL;
    }
    XASSERT(map_metadata.trigger_count <= MAP_TRIGGER_CAPACITY);
    if (map_metadata.trigger_count > MAP_TRIGGER_CAPACITY)
        native_missing(0x8004B7A0, MAP_TRIGGER_CAPACITY, map_metadata.trigger_count);
    XASSERT(map_metadata.placement_count <= MAP_PLACEMENT_CAPACITY);
    if (map_metadata.placement_count > MAP_PLACEMENT_CAPACITY)
        native_missing(0x8004B7A0, MAP_PLACEMENT_CAPACITY, map_metadata.placement_count);
    bind_map_placements(handle, &context);
    native_pump();
    decode_map_terrain(handle, &header);
    for (uint32 i = 0; i < map_metadata.surface_count; ++i)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            uint32 dependency = map_terrain.surfaces[i].mesh[j];
            if (!dependency)
                continue;
            ensure_resource_loaded(resource_slot(dependency));
            memory_lock_handle(resource_slot(dependency), 2);
            native_pump();
        }
    }
    classify_world_map();
    native_pump();
    uint32 result = memory_unlock_handle(handle, 1);
    native_pump();
    return result;
}

static uint32 release_world_map(RESOURCE_SLOT *handle)
{
    FUNCTION_MARKER(0x8004B8AC, "SLES_008.65");
    memory_lock_handle(handle, 1);
    for (uint32 i = 0; i < map_metadata.surface_count; ++i)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            uint32 dependency = map_terrain.surfaces[i].mesh[j];
            if (dependency)
                memory_unlock_handle(resource_slot(dependency), 2);
        }
    }
    uint32 result = memory_unlock_handle(handle, 1);
    map_metadata = (MAP_METADATA){0};
    return result;
}

static uint32 relocate_world_map(RESOURCE_SLOT *handle, uint32 previous)
{
    FUNCTION_MARKER(0x8004B98C, "SLES_008.65");
    /* logical compaction leaves decoded arrays in place */
    return 0;
}

uint32 register_world_map(void)
{
    FUNCTION_MARKER(0x8004B6AC, "SLES_008.65");
    register_resource_load(RESOURCE_WORLD_MAP, load_world_map);
    register_resource_release(RESOURCE_WORLD_MAP, release_world_map);
    return register_resource_relocation(RESOURCE_WORLD_MAP, relocate_world_map);
}

uint32 restore_map_cells(void)
{
    FUNCTION_MARKER(0x8004B70C, "SLES_008.65");
    uint32 count = map_metadata.cell_groups << 4;
    MAP_CELL *record = map_terrain.cells;
    uint32 result = 0xFFFFFFFF;
    for (uint32 index = 0; index < count; ++index)
    {
        result = (uint32)record->damage >> 6;
        if ((uint32)record->damage != 0)
        {
            uint32 block_index = record->surface - result;
            if (block_index >= map_metadata.surface_count)
                native_missing(0x8004B70C, map_metadata.surface_count, block_index);
            record->surface = (uint8)block_index;
            block_index &= 0xFF;
            result = map_terrain.surfaces[block_index].durability;
            record->damage = (uint8)result;
        }
        ++record;
    }
    return result;
}

static uint32 refresh_map_masks(const GRID_CURSOR *state)
{
    FUNCTION_MARKER(0x8004BD7C, "SLES_008.65");
    acquire_resource_by_id(WORLD_MAP_ID);
    classify_map_block(state->block);
    classify_map_sector(state->sector);
    return memory_release_reference(resource_slot(WORLD_MAP_ID));
}

uint32 refresh_world_cell(const GRID_CURSOR *state)
{
    FUNCTION_MARKER(0x8004BD74, "SLES_008.65");
    return refresh_map_masks(state);
}

uint32 destroy_world_surface(uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x8004BE08, "SLES_008.65");
    acquire_resource_by_id(WORLD_MAP_ID);
    GRID_CURSOR locals;
    locate_world_cell(x, z, &locals);
    MAP_CELL *cell = locals.cell;
    if (cell->damage)
    {
        uint32 original = cell->surface;
        uint32 count = (uint32)cell->damage >> 6;
        if (cell->damage & 63)
        {
            do
            {
                if (cell->surface + 1u >= map_metadata.surface_count)
                    native_missing(0x8004BE08, map_metadata.surface_count, cell->surface + 1);
                ++cell->surface;
                uint32 entry = cell->surface;
                ++count;
                if (!map_terrain.surfaces[entry].durability)
                    break;
            } while (1);
        }
        emit_surface_change(x, z, original, cell->surface, simulation_ms);
        cell->damage = (uint8)(count << 6);
        classify_map_block(locals.block);
        classify_map_sector(locals.sector);
    }
    return memory_release_reference(resource_slot(WORLD_MAP_ID));
}

static POLY_FT4 sea_surface;

static uint32 sea_clip_side(XY a, XY b, XY c, XY d)
{
    sint32 margin = hd_margin();
    if (a.x < -margin && b.x < -margin && c.x < -margin && d.x < -margin)
        return 1;
    if (a.y < 0 && b.y < 0 && c.y < 0 && d.y < 0)
        return 2;
    if (a.x > (sint32)viewport_width + margin && b.x > (sint32)viewport_width + margin && c.x > (sint32)viewport_width + margin && d.x > (sint32)viewport_width + margin)
        return 3;
    if (a.y > (sint32)viewport_height && b.y > (sint32)viewport_height && c.y > (sint32)viewport_height && d.y > (sint32)viewport_height)
        return 4;
    return 0;
}

static sint32 append_sea_surface(XY first, XY second, XY third, XY fourth)
{
    FUNCTION_MARKER(0x8004E9E4, "SLES_008.65");
    uint32 side = sea_clip_side(first, second, third, fourth);
    if (side)
        return (sint32)side;
    uint8 *packet = gpu_packets.cursor;
    uint32 *slot = &drawing_frame->order_table[2];
    gpu_packets.tail = slot;
    uint32 *previous = slot;
    uint32 old_tag = *previous;
    if ((sint32)(gpu_packets.limit - packet) < 40)
        return 1;
    gpu_packets.cursor = packet + sizeof(sea_surface);
    gpu_packets.tail = (uint32 *)packet;
    *previous = old_tag & 0xFF000000 | gpu_packet_link((uintptr)packet);
    POLY_FT4 *poly = (POLY_FT4 *)packet;
    *poly = sea_surface;
    native_pump();
    uint32 *tail = gpu_packets.tail;
    poly->p[0].xy = first;
    poly->p[1].xy = second;
    poly->p[2].xy = third;
    poly->p[3].xy = fourth;
    *tail = *tail & 0xFF000000 | old_tag & 0xFFFFFF;
    return 0;
}

static POLY_FT4 sea_tiles[4];

static uint32 initialize_sea_tiles(void)
{
    FUNCTION_MARKER(0x8004E814, "SLES_008.65");
    uint32 descriptors[4];
    for (uint32 tile = 0; tile < 4; ++tile)
    {
        descriptors[tile] = resource_slot(620 + tile)->tag;
    }
    for (uint32 tile = 0; tile < 4; ++tile)
    {
        uint32 descriptor = descriptors[tile];
        RESOURCE_SLOT *palette_slot = texture_resource_slot(descriptor >> 17);
        native_pump();
        RESOURCE_SLOT *texture_slot = texture_resource_slot(descriptor >> 2 & 0x7FFF);
        native_pump();
        uint32 palette = palette_slot->tag;
        uint32 texture = texture_slot->tag;
        POLY_FT4 *poly = &sea_tiles[tile];
        SetPolyFT4(poly);
        native_pump();
        SetSemiTrans(poly, 1);
        native_pump();
        setRGB0(poly, 64, 64, 64);
        uint32 u = texture >> 4 & 0xF0;
        uint32 v = texture >> 8 & 0xF0;
        setUV4(poly, u, v, u + 63, v, u, v + 63, u + 63, v + 63);
        poly->p[0].attr = (uint16)(palette >> 2);
        poly->p[1].attr = (uint16)(texture >> 16);
    }
    return 0;
}

static uint32 append_sea_tile(XY first, XY second, XY third, XY fourth, sint32 tile_index)
{
    FUNCTION_MARKER(0x8004EC6C, "SLES_008.65");
    uint32 side = sea_clip_side(first, second, third, fourth);
    if (side)
        return side;
    uint32 index = (sint32)(sint16)tile_index;
    uint8 *packet = gpu_packets.cursor;
    uint32 *slot = &drawing_frame->order_table[2];
    gpu_packets.tail = slot;
    uint32 *previous = slot;
    uint32 old_tag = *previous;
    if ((sint32)(gpu_packets.limit - packet) < 40)
        return 1;
    XASSERT(index < 4);
    if (index >= 4)
        native_missing(0x8004EC6C, 4, index);
    POLY_FT4 *poly = (POLY_FT4 *)packet;
    gpu_packets.cursor = packet + sizeof(*poly);
    gpu_packets.tail = (uint32 *)packet;
    *previous = old_tag & 0xFF000000 | gpu_packet_link((uintptr)packet);
    *poly = sea_tiles[index];
    poly->p[0].xy = first;
    poly->p[1].xy = second;
    poly->p[2].xy = third;
    poly->p[3].xy = fourth;
    poly->tag = poly->tag & 0xFF000000 | old_tag & 0xFFFFFF;
    return 0;
}

static uint32 initialize_sea_surface(void)
{
    FUNCTION_MARKER(0x8004E70C, "SLES_008.65");
    uint32 descriptor = resource_slot(762)->tag;
    RESOURCE_SLOT *first_slot = resource_slot(descriptor >> 17);
    descriptor = resource_slot(762)->tag;
    RESOURCE_SLOT *second_slot = resource_slot(descriptor >> 2 & 0x7FFF);
    uint32 first = first_slot->tag;
    uint32 second = second_slot->tag;
    setPolyFT4(&sea_surface);
    setSemiTrans(&sea_surface, 1);
    setRGB0(&sea_surface, 128, 128, 128);
    uint32 u = second >> 4 & 0xF0;
    uint32 v = second >> 8 & 0xF0;
    setUV4(&sea_surface, u + 63, v, u + 63, v + 63, u, v, u, v + 63);
    sea_surface.p[0].attr = (uint16)(first >> 2);
    sea_surface.p[1].attr = (uint16)(second >> 16);
    return u;
}

static sint32 draw_sea_cell(sint32 x, sint32 z)
{
    FUNCTION_MARKER(0x80053D20, "SLES_008.65");
    if (game_session.arena_mode != 0)
    {
        sint32 scale = map_metadata.cell_size;
        uint32 origin_x = world_grid.origin_x;
        uint32 origin_z = world_grid.origin_z;
        sint32 numerator_x = x + origin_x;
        sint32 numerator_z = origin_z - z;
        if (scale == 0)
            return (sint32)native_missing_value(0x80053D20, "BREAK 7 signed division by zero");
        if (scale == -1 && ((uint32)numerator_x == 0x80000000 || (uint32)numerator_z == 0x80000000))
            return (sint32)native_missing_value(0x80053D20, "BREAK 6 signed division overflow");
        sint32 cell_x = numerator_x / scale;
        sint32 cell_z = numerator_z / scale;
        GRID_CURSOR objects;
        locate_world_cell(cell_x * (uint32)scale - origin_x, origin_z - cell_z * map_metadata.cell_size, &objects);
        const MAP_CELL *surface = objects.cell;
        grid_draw_cell(cell_x, cell_z, surface);
    }
    return 1;
}

static uint32 grid_tile_origin(uint32 coordinate)
{
    if ((sint32)coordinate >= 0)
        return coordinate / 7500 * 7500;
    /* negative multiples belong to the preceding tile */
    return coordinate + (sint32)(0 - coordinate) % 7500 - 7500;
}

enum
{
    SEA_STEP = 7500,
    SEA_ROW_POINTS = 32
};

typedef struct
{
    XY points[SEA_ROW_POINTS];
    SCENE_POSITION edge;
    uint32 extent;
} SEA_ROW;

typedef struct
{
    SEA_ROW left, right;
    uint32 x;
} SEA_STRIP;

static void sea_extend(SEA_ROW *row, uint32 column, uint32 right)
{
    XASSERT(column < SEA_ROW_POINTS);
    if (column >= SEA_ROW_POINTS)
        native_missing(0x8004EEF4, SEA_ROW_POINTS, column);
    row->edge.x += right ? SEA_STEP : 0u - SEA_STEP;
    row->points[column] = project_world_point(row->edge);
}

static void sea_start_strip(SEA_STRIP *strip, uint32 x, uint32 z)
{
    strip->x = x;
    strip->left.edge = (SCENE_POSITION){x, 0, z};
    strip->right.edge = (SCENE_POSITION){x + SEA_STEP, 0, z};
    strip->left.points[0] = project_world_point(strip->left.edge);
    strip->right.points[0] = project_world_point(strip->right.edge);
}

static uint32 sea_draw_quad(XY a, XY b, XY c, XY d, uint32 scrolling, uint32 tile, uint32 x, uint32 z, uint32 center)
{
    if (scrolling)
    {
        uint32 result = append_sea_tile(a, b, c, d, (sint32)tile);
        if (!result)
            hd_water_tile((const POLY_FT4 *)gpu_packets.tail, (sint32)x, (sint32)z, -SEA_STEP);
        native_pump();
        return (uint16)result == 0;
    }
    uint32 visible = (uint16)append_sea_surface(a, b, c, d) == 0;
    if (visible)
        hd_water_tile((POLY_FT4 *)gpu_packets.tail, (sint32)x, (sint32)z, SEA_STEP);
    if (center || visible)
    {
        if (!draw_sea_cell((sint32)x, (sint32)z) && !center)
            return 0;
    }
    return visible;
}

static uint32 sea_draw_center(const SEA_STRIP *lower, const SEA_STRIP *upper, uint32 scrolling, uint32 tile)
{
    return sea_draw_quad(lower->left.points[0], lower->right.points[0], upper->left.points[0], upper->right.points[0], scrolling, tile, upper->x, upper->left.edge.z, 1);
}

static uint32 sea_draw_column(const SEA_ROW *lower, const SEA_ROW *upper, uint32 column, uint32 right, uint32 scrolling, uint32 tile, uint32 edge_x)
{
    uint32 left_index = column - right;
    uint32 right_index = column - (1 - right);
    return sea_draw_quad(lower->points[left_index], lower->points[right_index], upper->points[left_index], upper->points[right_index], scrolling, tile, edge_x - right * SEA_STEP, upper->edge.z, 0);
}

static void sea_first_row(SEA_ROW *lower, SEA_ROW *upper, uint32 right, uint32 scrolling, uint32 tile)
{
    uint32 column = 0;
    do
    {
        ++column;
        tile ^= 1;
        sea_extend(lower, column, right);
        sea_extend(upper, column, right);
    } while (sea_draw_column(lower, upper, column, right, scrolling, tile, lower->edge.x));
    lower->extent = upper->extent = column;
}

static uint32 sea_next_row(SEA_ROW *prev, SEA_ROW *row, uint32 positive_z, uint32 right, uint32 scrolling, uint32 tile, uint32 center_visible)
{
    uint32 accepted = center_visible;
    for (uint32 column = 1;; ++column)
    {
        sea_extend(row, column, right);
        if (column > prev->extent)
            sea_extend(prev, column, right);
        tile ^= 1;
        const SEA_ROW *lower = positive_z ? prev : row;
        const SEA_ROW *upper = positive_z ? row : prev;
        uint32 visible = sea_draw_column(lower, upper, column, right, scrolling, tile, row->edge.x);
        if (!center_visible)
            accepted += visible;
        if (center_visible ? !visible : column > prev->extent)
        {
            row->extent = column;
            return accepted;
        }
    }
}

static void sea_draw_half(SEA_STRIP *first, uint32 positive_z, uint32 scrolling, uint32 tile)
{
    SEA_STRIP alternate;
    SEA_STRIP *prev = first;
    SEA_STRIP *row = &alternate;
    uint32 x = first->x;
    uint32 z = first->left.edge.z;
    for (;;)
    {
        z += positive_z ? SEA_STEP : 0u - SEA_STEP;
        tile ^= 2;
        sea_start_strip(row, x, z);
        uint32 center = positive_z ? sea_draw_center(prev, row, scrolling, tile) : sea_draw_center(row, prev, scrolling, tile);
        uint32 left = sea_next_row(&prev->left, &row->left, positive_z, 0, scrolling, tile, center);
        uint32 right_tile = tile;
        if (positive_z && !center)
            right_tile ^= row->left.extent & 1;
        uint32 right = sea_next_row(&prev->right, &row->right, positive_z, 1, scrolling, right_tile, center);
        if (!left && !right)
            return;
        SEA_STRIP *swap = prev;
        prev = row;
        row = swap;
    }
}

static void sea_draw_grid(uint32 x, uint32 z, uint32 scrolling, uint32 tile)
{
    SEA_STRIP lower, upper;
    sea_start_strip(&lower, x, z);
    sea_start_strip(&upper, x, z + SEA_STEP);
    sea_draw_center(&lower, &upper, scrolling, tile);
    sea_first_row(&lower.left, &upper.left, 0, scrolling, tile);
    sea_first_row(&lower.right, &upper.right, 1, scrolling, tile);
    sea_draw_half(&lower, 0, scrolling, tile);
    sea_draw_half(&upper, 1, scrolling, tile);
}

void draw_sea_grid(void)
{
    FUNCTION_MARKER(0x80051974, "SLES_008.65");
    hd_water_sample(grid_sample_time);
    if (!grid_heading)
        return;
    initialize_sea_surface();
    native_pump();
    if (game_session.arena_mode)
        collect_sector_effects(8);
    uint32 z = game_session.arena_mode ? game_camera.position.z : game_camera.target_z;
    sea_draw_grid(grid_tile_origin(game_camera.target_x), grid_tile_origin(z), 0, 0);
}

static uint32 scrolling_origin(uint32 coordinate)
{
    if ((sint32)coordinate >= 0)
        return coordinate - coordinate % 22500 / 3;
    return coordinate + (sint32)(0 - coordinate) % 22500 / 3;
}

void draw_scrolling_grid(void)
{
    FUNCTION_MARKER(0x80052A68, "SLES_008.65");
    if (!grid_heading || !level_effects.scrolling_grid)
        return;
    initialize_sea_tiles();
    uint32 x = scrolling_origin(game_camera.target_x);
    uint32 z = scrolling_origin(game_camera.target_z);
    uint32 tile = (uint32)((sint32)x / 22500) & 1 | ((uint32)((sint32)z / 22500) & 1) << 1;
    if (!game_camera.flags)
    {
        uint32 angle = grid_heading->angle;
        uint32 sample = (angle + 8) >> 4;
        x -= 6144 + angle_sine_q14[sample] / 3;
        z -= angle_sine_q14[ANGLE_QUARTER_SAMPLES + sample] / 3;
        tile ^= 2;
        if (angle - 0x2000 < 0x4000)
        {
            x += 15000;
            z -= SEA_STEP;
        }
        else if (angle - 0x6000 < 0x4000)
            z -= 22500;
        else if ((uint16)(angle + 0x6000) < 0x4000)
        {
            x -= 15000;
            z -= SEA_STEP;
        }
        else
            z += SEA_STEP;
    }
    sint32 phase = level_effects.phase;
    z += (uint32)(phase % SEA_STEP);
    if (phase >= SEA_STEP)
        tile ^= 2;
    sea_draw_grid(x, z, 1, tile);
}

uint32 terrain_blocks_effect(GRID_CELL_POSITION tile, SCENE_POSITION *position, uint32 radius)
{
    FUNCTION_MARKER(0x8004B0B0, "SLES_008.65");
    const MAP_CELL *cell = terrain_cell_at(tile);
    uint32 kind = cell->surface;
    uint32 cell_height = cell->elevation;
    const MAP_SURFACE *record = &map_terrain.surfaces[kind];
    /* Map 8004B12C..8004B154 */
    uint32 y;
    uint32 ceiling;
    uint32 orientation = 0;
    if ((sint32)(position->y - (((sint32)((cell_height & 0xFFFCu) << 16) >> 14) + (((uint32)record->maximum) << 6))) >= 0)
        return 0;
    /* Map 8004B154..8004B1B0 */
    uint32 extent = map_metadata.cell_size;
    uint32 dx = position->x - scene_camera.position.x;
    uint32 horizontal = position->x + world_grid.origin_x - tile.x * extent;
    uint32 dz = position->z - scene_camera.position.z;
    uint32 negative_z = 0 - dz;
    uint32 vertical = world_grid.origin_z - position->z - tile.z * extent;
    /* Map 8004B1B0..8004B1DC */
    if ((sint32)dx < (sint32)negative_z)
    {
        orientation = 2;
        dx = 0 - dx;
        dz = negative_z;
    }
    if ((sint32)dz < (sint32)dx)
        orientation |= 1;
    /* Map 8004B1DC..8004B204 */
    if ((orientation & 1) == 0)
    {
        uint32 swap = horizontal;
        horizontal = extent - vertical;
        vertical = swap;
    }
    if ((orientation & 2) != 0)
    {
        horizontal = extent - horizontal;
        vertical = extent - vertical;
    }
    /* Map 8004B204..8004B22C */
    uint32 lower = vertical - radius;
    if ((sint32)horizontal < 0 && (sint32)extent < (sint32)horizontal || (sint32)(vertical + radius) < 0 || (sint32)extent < (sint32)lower)
        goto border_outside;
    /* Map 8004B22C..8004B25C */
    uint32 from = 3;
    uint32 to = 3;
    uint32 unit = world_grid.third_cell;
    if ((sint32)unit < (sint32)lower)
    {
        from = 4;
        to = 4;
        if ((sint32)(unit << 1) < (sint32)lower)
        {
            from = 5;
            to = 5;
        }
    }
    /* Map 8004B25C..8004B2A4 */
    if (to < 5)
    {
        if (to < 4 && (sint32)world_grid.third_cell < (sint32)(vertical + radius))
            to = 4;
        if ((sint32)(world_grid.third_cell << 1) < (sint32)(vertical + radius))
            to = 5;
    }
    /* Map 8004B2A4..8004B2B8 */
    unit = world_grid.third_cell;
    if ((sint32)horizontal < (sint32)unit)
        return 0;
    /* Map 8004B2B8..8004B2E8 */
    uint32 rotation = (uint32)(sint16)cell->elevation - orientation & 3;
    const uint8 *order = height_order[rotation];
    if ((sint32)to < (sint32)from)
        return 0;
    /* Map 8004B2E8..8004B304 */
    uint32 cursor = from;
    do
    {
        if ((sint32)(unit << 1) < (sint32)horizontal)
        {
            /* Map 8004B304..8004B338 */
            uint32 sample = order[cursor];
            sample = record->height[sample];
            if ((sint32)position->y < (sint32)(((sint32)(((uint32)cell->elevation & 0xFFFCu) << 16) >> 14) + (sample << 6)))
                return 1;
        }
        /* Map 8004B338..8004B36C */
        uint32 sample = order[cursor + 3];
        sample = record->height[sample];
        y = position->y;
        ceiling = ((sint32)(((uint32)cell->elevation & 0xFFFC) << 16) >> 14) + (sample << 6);
        ++cursor;
        if ((sint32)y < (sint32)ceiling)
            return 1;
        /* Map 8004B36C..8004B380 */
    } while (cursor <= to);
    return 0;
border_outside:
    /* Map 8004B380..8004B39C */
    if ((sint32)horizontal < 0)
        return 0;
    return (uint32)((sint32)map_metadata.cell_size < (sint32)horizontal);
    /* Map 8004B39C..8004B3C4 */
}

MAP_CELL *terrain_cell_at(GRID_CELL_POSITION tile)
{
    FUNCTION_MARKER(0x8004B514, "SLES_008.65");
    uint32 x = tile.x, z = tile.z;
    if (x >= (uint32)map_metadata.sector_columns * 16)
        x = map_metadata.sector_columns * 16 - 1;
    if (z >= (uint32)map_metadata.sector_rows * 16)
        z = map_metadata.sector_rows * 16 - 1;
    uint32 group = map_terrain.sectors[(x >> 4) + (z >> 4) * (uint32)map_metadata.sector_columns] & 0xFFF0;
    group = map_terrain.blocks[(group ? group + (x >> 2 & 3) + 4 * (z >> 2 & 3) : 0)] & 0xFFF0;
    return &map_terrain.cells[group ? group + (x & 3) + 4 * (z & 3) : 0];
}

uint32 terrain_cell_flags(uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x8004BF54, "SLES_008.65");
    uint32 result = 0;
    acquire_resource_by_id(WORLD_MAP_ID);
    if ((sint32)x < 0 || (sint32)x >= map_metadata.sector_columns * 16 || (sint32)z < 0 || (sint32)z >= map_metadata.sector_rows * 16)
        result = 3;
    else
    {
        GRID_CELL_POSITION tile = {(uint8)x, (uint8)z};
        const MAP_CELL *cell = terrain_cell_at(tile);
        native_pump();
        const MAP_SURFACE *descriptor = &map_terrain.surfaces[cell->surface];
        if (descriptor->mesh[0] != 0)
            result |= 2;
        if (descriptor->mesh[2] != 0)
            result |= 1;
        if (cell->damage != 0)
            result |= 4;
    }
    memory_release_reference(resource_slot(WORLD_MAP_ID));
    return result;
}

uint32 terrain_matches_height_band(sint32 height, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x8004C0D0, "SLES_008.65");
    acquire_resource_by_id(WORLD_MAP_ID);
    sint32 cell_size = map_metadata.cell_size;
    uint32 numerator = x + world_grid.origin_x;
    if (!cell_size)
        native_guest_break(0x8004C0D0, 7);
    if (cell_size == -1 && numerator == 0x80000000)
        native_guest_break(0x8004C0D0, 6);
    sint32 column = (sint32)numerator / cell_size;
    numerator = world_grid.origin_z - z;
    if (!cell_size)
        native_guest_break(0x8004C0D0, 7);
    if (cell_size == -1 && numerator == 0x80000000)
        native_guest_break(0x8004C0D0, 6);
    sint32 row = (sint32)numerator / cell_size;
    if (column < 0 || column >= map_metadata.sector_columns * 16 || row < 0 || row >= map_metadata.sector_rows * 16)
    {
        memory_release_reference(resource_slot(WORLD_MAP_ID));
        return 0;
    }
    GRID_CELL_POSITION tile = {(uint8)column, (uint8)row};
    const MAP_CELL *cell = terrain_cell_at(tile);
    uint32 kind = cell->surface;
    const MAP_SURFACE *record = &map_terrain.surfaces[kind];
    uint32 flag;
    if (height < -2500)
        flag = 8;
    else if (height < -50)
        flag = 4;
    else if (height < 6400)
        flag = 2;
    else
        flag = 1;
    memory_release_reference(resource_slot(WORLD_MAP_ID));
    return (record->mask & flag) != 0;
}

static uint16 outside_sector, outside_block;
static MAP_CELL outside_cell;
static const MAP_SURFACE outside_surface = {
    .height = {127, 127, 127, 127, 127, 127, 127, 127, 127},
    .mask = 127
};

uint32 locate_grid_cell(uint32 x, uint32 z, GRID_CURSOR *output)
{
    FUNCTION_MARKER(0x800514E4, "SLES_008.65");
    sint32 sector_x = (sint8)(x >> 4);
    sint32 sector_z = (sint8)(z >> 4);
    sint32 width = map_metadata.sector_columns;
    sint32 depth = map_metadata.sector_rows;
    XASSERT(sector_x >= 0 && sector_x < width && sector_z >= 0 && sector_z < depth);
    if (sector_x < 0 || sector_x >= width || sector_z < 0 || sector_z >= depth)
        return native_missing_value(0x800514E4, "valid initial map sector");
    output->x = (GRID_CURSOR_AXIS){(uint8)sector_x, x >> 2 & 3, x & 3};
    output->z = (GRID_CURSOR_AXIS){(uint8)sector_z, z >> 2 & 3, z & 3};
    output->sector = &map_terrain.sectors[sector_x + sector_z * width];
    uint32 group = *output->sector & 0xFFF0u;
    output->block = &map_terrain.blocks[group ? group + output->x.block + 4 * output->z.block : 0];
    group = *output->block & 0xFFF0u;
    output->cell = &map_terrain.cells[group ? group + output->x.cell + 4 * output->z.cell : 0];
    output->surface = &map_terrain.surfaces[output->cell->surface];
    output->level = 2;
    output->flags = output->surface->mask;
    return output->flags;
}

uint32 step_grid_cell(GRID_CURSOR *state, uint32 axis, uint32 increment)
{
    FUNCTION_MARKER(0x8005160C, "SLES_008.65");
    GRID_CURSOR_AXIS *coordinate = axis == 1 ? &state->z : &state->x;
    uint32 coarse = coordinate->sector;
    uint32 middle = coordinate->block;
    uint32 fine = coordinate->cell;
    uint32 original_coarse = coarse;
    uint32 original_middle = middle;
    sint32 level = (sint8)state->level;
    if (level == 0)
        coarse += increment;
    else if (level == 1)
    {
        uint32 sum = middle + increment;
        middle = sum;
        if ((sint8)sum < 0)
        {
            middle = sum + 4;
            --coarse;
        }
        else if ((sint8)sum >= 4)
        {
            middle = sum - 4;
            ++coarse;
        }
    }
    else if (level == 2)
    {
        uint32 sum = fine + increment;
        fine = sum;
        if ((sint8)sum < 0)
        {
            fine = sum + 4;
            --middle;
            if ((sint8)middle < 0)
            {
                middle += 4;
                --coarse;
            }
        }
        else if ((sint8)sum >= 4)
        {
            fine = sum - 4;
            ++middle;
            if ((sint8)middle >= 4)
            {
                middle -= 4;
                ++coarse;
            }
        }
    }
    *coordinate = (GRID_CURSOR_AXIS){(uint8)coarse, (uint8)middle, (uint8)fine};
    sint32 sector_x = (sint8)state->x.sector;
    sint32 sector_z = (sint8)state->z.sector;
    if (sector_x < 0 || sector_x >= map_metadata.sector_columns || sector_z < 0 || sector_z >= map_metadata.sector_rows)
    {
        /* keep the original outside records until both coordinates return to the map */
        state->sector = &outside_sector;
        state->block = &outside_block;
        state->cell = &outside_cell;
        state->surface = &outside_surface;
    }
    else
    {
        uint32 sector_changed = (sint8)original_coarse != (sint8)coarse || state->sector == &outside_sector;
        if (sector_changed)
            state->sector = &map_terrain.sectors[sector_x + sector_z * map_metadata.sector_columns];
        if (sector_changed || (sint8)original_middle != (sint8)middle)
        {
            uint32 group = *state->sector & 0xFFF0u;
            state->block = &map_terrain.blocks[group + state->x.block + 4 * state->z.block];
        }
        uint32 group = *state->block & 0xFFF0u;
        state->cell = &map_terrain.cells[group + state->x.cell + 4 * state->z.cell];
        state->surface = &map_terrain.surfaces[state->cell->surface];
    }
    uint32 result;
    if (level == 0 || level == 1)
        result = level == 1 ? *state->block : *state->sector;
    else if (level == 2)
        result = state->surface->mask;
    else
        return level < 2 ? 1 : 2;
    state->flags = (uint8)result;
    return result;
}
