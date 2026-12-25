#include "scene_matrices.h"
#include "game_camera.h"
#include "world_grid.h"
#include "psx.h"
#include "draft_signatures.h"
#include "native_runtime.h"

const uint8 height_order[4][9] = {
    {6, 7, 8, 3, 4, 5, 0, 1, 2},
    {0, 3, 6, 1, 4, 7, 2, 5, 8},
    {2, 1, 0, 5, 4, 3, 8, 7, 6},
    {8, 5, 2, 7, 4, 1, 6, 3, 0}
};

WORLD_GRID world_grid;
GRID_VIEW grid_view;

void world_grid_init(void)
{
    FUNCTION_MARKER(0x8004A1C0u, "SLES_008.65");
    uint32 map = r_u32(0x800665D8u);
    if (map & 3u)
        map = sub_800257CC(0x800665D8u);
    else
        w_u16(map - 6u, r_u16(map - 6u) + 1u);
    w_u32(0x80077644u, map);
    w_u32(0x80077490u, 0);
    ob_clear_effect_workspace();
    ob_native_pump();

    map = r_u32(0x80077644u);
    uint32 size = r_u32(map);
    uint32 span_x = (uint32)r_s16(map + 4u) * size;
    uint32 span_z = (uint32)r_s16(map + 6u) * size;
    world_grid.cell_size_q8 = size << 8;
    world_grid.origin_x = span_x * 8u;
    world_grid.origin_z = span_z * 8u;
    world_grid.origin_x_q8 = span_x << 11;
    world_grid.origin_z_q8 = span_z << 11;
    world_grid.width_q8 = span_x << 12;
    world_grid.depth_q8 = span_z << 12;
    world_grid.third_cell_q8 = (uint32)((sint32)world_grid.cell_size_q8 / 3);
    world_grid.third_cell = (uint32)((sint32)size / 3);
}

static sint32 grid_divide(sint32 numerator, sint32 denominator, uint32 fault)
{
    if (denominator == 0)
        return (sint32)ob_draft_unresolved_call(fault, 1u, 7u);
    if ((uint32)numerator == 0x80000000u && denominator == -1)
        return (sint32)ob_draft_unresolved_call(fault, 1u, 6u);
    return numerator / denominator;
}

void grid_view_update(void)
{
    FUNCTION_MARKER(0x8004CD2Cu, "SLES_008.65");
    uint32 table = r_u32(0x80077644u);
    uint32 numerator = view_position.x + world_grid.origin_x;
    sint32 first = grid_divide((sint32)numerator, r_s32(table), 0x8004CD58u);
    grid_view.camera_column = (uint8)first;
    numerator = world_grid.origin_z - view_position.z;
    sint32 second = grid_divide((sint32)numerator, r_s32(table), 0x8004CDC8u);
    grid_view.first_column = ((uint32)first & 0xF0u) - 16u;
    grid_view.camera_row = (uint8)second;
    uint32 result = ((uint32)second & 0xF0u) - 16u;
    grid_view.first_row = result;
}

/* source SLES_008.65 0x800736DC */
static const uint8 cell_order[4][4] = {
    {0, 1, 2, 3},
    {1, 0, 2, 3},
    {2, 3, 1, 0},
    {3, 2, 1, 0}
};

/* source SLES_008.65 0x800736EC */
static const sint8 column_order[4][3] = {
    {0, 1, -1},
    {0, 1, -128},
    {0, -1, 1},
    {0, -1, -128}
};

/* source SLES_008.65 0x800736F8 */
static const sint8 row_order[4][3] = {
    {0, -1, -128},
    {0, 1, -1},
    {0, 1, -128},
    {0, -1, 1}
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
    FUNCTION_MARKER(0x8004CF28u, "SLES_008.65");
    uint32 phase = (position >> 2) & 3u;
    sint32 center = (sint32)position >> 4;
    axis->count = 0;
    for (uint32 i = 0; i < 3; ++i)
    {
        sint32 step = order[i];
        if (step == -128) continue;
        sint32 coordinate = center + step;
        if (coordinate < 0 || coordinate >= limit) continue;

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
            sector->detail[0] = position & 3u;
            sector->detail[1] = (phase & 1u) ? 3 : 0;
            sector->detail[2] = phase >= 2 ? 3 : 0;
            sector->detail[3] = sector->detail[2];
        }
    }
}

void grid_prepare_order(void)
{
    FUNCTION_MARKER(0x8004D0F8u, "SLES_008.65");
    uint32 row = grid_view.camera_row;
    if ((sint16)game_camera.pitch >= 0x2C01) row += 2;
    uint32 map = r_u32(0x80077644u);
    build_grid_axis(&columns, column_order[grid_view.direction], grid_view.camera_column, r_s16(map + 4));
    build_grid_axis(&rows, row_order[grid_view.direction], row, r_s16(map + 6));
}

static void draw_columns_cells(uint32 descriptor, uint8 x_order, uint8 z_order, uint32 condition, sint32 coarse_x, sint32 coarse_z)
{
    FUNCTION_MARKER(0x8004D4A0u, "SLES_008.65");
    for (uint32 x = 0; x < 4; ++x)
    {
        for (uint32 z = 0; z < 4; ++z)
        {
            uint32 dx = cell_order[x_order][x];
            uint32 dz = cell_order[z_order][z];
            uint32 cell = r_u32(r_u32(0x80077644u) + 20);
            uint32 block = r_u16(descriptor) & 0xFFF0u;
            if (block) cell += (block + dx + 4u * dz) * 4u;
            uint32 column = (uint32)coarse_x * 4u + dx;
            uint32 row = (uint32)coarse_z * 4u + dz;
            uint32 depth = condition;
            if (depth)
            {
                uint32 height = r_u16(cell + 2) & 0xFFFCu;
                depth = sub_8004DAA4((sint8)column, (sint8)row, 2, (uint32)((sint32)(height << 16) >> 14));
            }
            if (depth != UINT32_MAX) grid_draw_cell(column, row, cell);
        }
    }
}

static void draw_columns_blocks(uint32 descriptor, const GRID_SECTOR *column, const GRID_SECTOR *row, uint32 condition)
{
    FUNCTION_MARKER(0x8004D2FCu, "SLES_008.65");
    for (uint32 x = 0; x < 4; ++x)
    {
        for (uint32 z = 0; z < 4; ++z)
        {
            uint32 dx = cell_order[column->phase][x];
            uint32 dz = cell_order[row->phase][z];
            uint32 cell = r_u32(r_u32(0x80077644u) + 16);
            uint32 block = r_u16(descriptor) & 0xFFF0u;
            if (block) cell += (block + dx + 4u * dz) * 2u;
            sint32 coarse_x = (sint8)(dx + 4u * column->sector);
            sint32 coarse_z = (sint8)(dz + 4u * row->sector);
            uint32 depth = condition;
            if (depth) depth = sub_8004DAA4(coarse_x, coarse_z, 1, 0);
            if (depth != UINT32_MAX)
                draw_columns_cells(cell, column->detail[x], row->detail[z], depth, coarse_x, coarse_z);
        }
    }
}

static void draw_grid_columns(uint32 map)
{
    FUNCTION_MARKER(0x8004D1C0u, "SLES_008.65");
    for (uint32 x = 0; x < columns.count; ++x)
    {
        for (uint32 z = 0; z < rows.count; ++z)
        {
            const GRID_SECTOR *column = &columns.sectors[x];
            const GRID_SECTOR *row = &rows.sectors[z];
            uint32 index = column->sector + row->sector * (uint32)r_s16(map + 4);
            uint32 cell = r_u32(map + 12) + 2u * index;
            uint32 depth = sub_8004DAA4(column->sector, row->sector, 0, 0);
            if (depth == UINT32_MAX) continue;
            sub_8004A908(index & 255u);
            draw_columns_blocks(cell, column, row, depth);
            ob_native_pump();
        }
    }
}

static void draw_rows_cells(uint32 descriptor, uint8 x_order, uint8 z_order, uint32 condition, sint32 coarse_x, sint32 coarse_z)
{
    FUNCTION_MARKER(0x8004D910u, "SLES_008.65");
    for (uint32 z = 0; z < 4; ++z)
    {
        for (uint32 x = 0; x < 4; ++x)
        {
            uint32 dx = cell_order[x_order][x];
            uint32 dz = cell_order[z_order][z];
            uint32 cell = r_u32(r_u32(0x80077644u) + 20);
            uint32 block = r_u16(descriptor) & 0xFFF0u;
            if (block) cell += (block + dx + 4u * dz) * 4u;
            uint32 column = (uint32)coarse_x * 4u + dx;
            uint32 row = (uint32)coarse_z * 4u + dz;
            uint32 depth = condition;
            if (depth)
            {
                uint32 height = r_u16(cell + 2) & 0xFFFCu;
                depth = sub_8004DAA4((sint8)column, (sint8)row, 2, (uint32)((sint32)(height << 16) >> 14));
            }
            if (depth != UINT32_MAX) grid_draw_cell(column, row, cell);
        }
    }
}

static void draw_rows_blocks(uint32 descriptor, const GRID_SECTOR *column, const GRID_SECTOR *row, uint32 condition)
{
    FUNCTION_MARKER(0x8004D76Cu, "SLES_008.65");
    for (uint32 z = 0; z < 4; ++z)
    {
        for (uint32 x = 0; x < 4; ++x)
        {
            uint32 dx = cell_order[column->phase][x];
            uint32 dz = cell_order[row->phase][z];
            uint32 cell = r_u32(r_u32(0x80077644u) + 16);
            uint32 block = r_u16(descriptor) & 0xFFF0u;
            if (block) cell += (block + dx + 4u * dz) * 2u;
            sint32 coarse_x = (sint8)(dx + 4u * column->sector);
            sint32 coarse_z = (sint8)(dz + 4u * row->sector);
            uint32 depth = condition;
            if (depth) depth = sub_8004DAA4(coarse_x, coarse_z, 1, 0);
            if (depth != UINT32_MAX)
                draw_rows_cells(cell, column->detail[x], row->detail[z], depth, coarse_x, coarse_z);
        }
    }
}

static void draw_grid_rows(uint32 map)
{
    FUNCTION_MARKER(0x8004D634u, "SLES_008.65");
    for (uint32 z = 0; z < rows.count; ++z)
    {
        for (uint32 x = 0; x < columns.count; ++x)
        {
            const GRID_SECTOR *column = &columns.sectors[x];
            const GRID_SECTOR *row = &rows.sectors[z];
            uint32 index = column->sector + row->sector * (uint32)r_s16(map + 4);
            uint32 cell = r_u32(map + 12) + 2u * index;
            uint32 depth = sub_8004DAA4(column->sector, row->sector, 0, 0);
            if (depth == UINT32_MAX) continue;
            sub_8004A908(index & 255u);
            draw_rows_blocks(cell, column, row, depth);
        }
    }
}

void grid_draw_visible(uint32 map)
{
    FUNCTION_MARKER(0x8004DFB8u, "SLES_008.65");
    if (grid_view.direction == 1 || grid_view.direction == 3)
    {
        draw_grid_columns(map);
        ob_native_pump();
    }
    else if (grid_view.direction == 0 || grid_view.direction == 2)
        draw_grid_rows(map);
}

uint32 locate_world_cell(uint32 x, uint32 z, uint32 state)
{
    FUNCTION_MARKER(0x80051400u, "SLES_008.65");
    return locate_grid_cell_q8((sint32)((x << 8) + world_grid.origin_x_q8),
        (sint32)(world_grid.origin_z_q8 - (z << 8)), state);
}

uint32 locate_grid_cell_q8(sint32 x, sint32 z, uint32 state)
{
    FUNCTION_MARKER(0x80051450u, "SLES_008.65");
    sint32 size = (sint32)world_grid.cell_size_q8;
    if (size == 0)
        return ob_native_missing_value(0x80051450u, "BREAK 7 signed division by zero");
    if (size == -1 && ((uint32)x == 0x80000000u || (uint32)z == 0x80000000u))
        return ob_native_missing_value(0x80051450u, "BREAK 6 signed division overflow");
    return ob_locate_spatial_cell((uint32)(x / size), (uint32)(z / size), state);
}
