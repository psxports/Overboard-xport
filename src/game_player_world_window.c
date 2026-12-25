#include "scene_matrices.h"
#include "world_grid.h"
#include "psx.h"
#include "game_signatures.h"
#include "draft_signatures.h"
#include "native_runtime.h"

TERRAIN_WINDOW terrain_window;

uint32 terrain_sample_cell(sint32 output[9], uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x8004C2C4u, "SLES_008.65");
    uint32 map = r_u32(0x800665D8u);
    sint32 local_x;
    sint32 local_z;
    if ((map & 3u) != 0u)
        map = sub_800257CC(0x800665D8u);
    else
        w_u16(map - 6u, (uint16)(r_u16(map - 6u) + 1u));
    w_u32(0x80077644u, map);
    local_x = (sint32)(x + world_grid.origin_x);
    local_z = (sint32)(world_grid.origin_z - z);
    if (local_x < 0 || local_z < 0)
        goto outside;
    {
        sint32 divisor = r_s32(map);
        sint32 cell_x, cell_z;
        uint32 cell, orientation, heights, packed;
        sint32 base;
        if (divisor == 0)
            return ob_native_missing_value(0x8004C2C4u, "BREAK 7 signed division by zero");
        cell_x = local_x / divisor;
        if (cell_x >= (sint32)r_s16(map + 4u) * 16)
            goto outside;
        cell_z = local_z / divisor;
        if (cell_z >= (sint32)r_s16(map + 6u) * 16)
            goto outside;
        packed = (((uint32)cell_x & 255u) | (((uint32)cell_z & 255u) << 8)) << 16;
        cell = ob_draft_unresolved_call(0x8004B514u, 2u, packed, map);
        orientation = r_u16(cell + 2u);
        base = (sint32)((orientation & 65532u) << 16) >> 14;
        heights = r_u32(r_u32(0x80077644u) + 24u) + 24u * r_u8(cell);
        for (uint32 i = 0u; i < 9u; ++i)
        {
            sint32 offset = height_order[orientation & 3u][i];
            uint32 height = (uint32)(sint32)r_s8(heights + (uint32)offset + 12u);
            output[i] = (sint32)((uint32)base + (height << 6));
        }
        return sub_800257A0(0x800665D8u);
    }
outside:
    for (uint32 i = 0u; i < 9u; ++i)
    {
        output[i] = 0x0DEA2B16;
    }
    return sub_800257A0(0x800665D8u);
}

sint32 terrain_height(uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x800B50C4, "GAME.BIN");
    sint32 column = (sint32)(x + world_grid.origin_x) / 2500 % 3;
    sint32 row = (sint32)(world_grid.origin_z - z) / 2500 % 3;
    sint32 heights[9];
    terrain_sample_cell(heights, x, z);
    uint32 index = (uint32)(row * 3 + column);
    /* outside cells contain the same sentinel in all nine samples */
    return heights[index < 9u ? index : 0];
}

uint32 terrain_above_depth_limit(uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x800AC238, "GAME.BIN");
    sint32 local_x = (sint32)(x + world_grid.origin_x);
    sint32 local_z = (sint32)(world_grid.origin_z - z);
    sint32 coarse_x = local_x / 7500;
    sint32 coarse_z = local_z / 7500;
    sint32 fine_x = local_x / 2500;
    sint32 fine_z = local_z / 2500;
    sint32 heights[9];
    terrain_sample_cell(heights, x, z);
    uint32 column = (uint32)fine_x - (uint32)coarse_x * 3;
    uint32 row = (uint32)fine_z - (uint32)coarse_z * 3;
    uint32 index = column * 3u + row;
    /* outside cells contain the same sentinel in all nine samples */
    return heights[index < 9u ? index : 0] >= -2560;
}

static void terrain_copy_cell(sint32 *output, uint32 state, uint32 stride)
{
    FUNCTION_MARKER(0x8004C4D4u, "SLES_008.65");
    uint32 packed = r_u16(r_u32(state + 8u) + 2u);
    const uint8 *order = height_order[packed & 3u];
    uint32 base = (uint32)((sint32)((packed & 0xFFFCu) << 16) >> 14);
    uint32 record = r_u32(state + 12u);
    for (uint32 i = 0; i < 9; ++i)
    {
        uint32 height = (uint32)r_s8(record + order[i] + 12u);
        output[i / 3 * stride + i % 3] = (sint32)(base + (height << 6));
    }
}

uint32 terrain_read_window(uint32 position, uint32 columns, uint32 rows, sint32 *output)
{
    FUNCTION_MARKER(0x8004C64Cu, "SLES_008.65");
    uint32 state = ob_draft_scratch_acquire(24u);
    uint32 map = r_u32(0x800665D8u);
    if (map & 3u)
        map = sub_800257CC(0x800665D8u);
    else
        w_u16(map - 6u, r_u16(map - 6u) + 1u);
    w_u32(0x80077644u, map);

    uint32 size = r_u32(map);
    uint32 stride = 3u * columns;
    uint32 offset = 0;
    sint32 width = (sint32)columns;
    sint32 height = (sint32)rows;
    uint32 x = r_u32(position);
    uint32 z = r_u32(position + 8u);
    while ((sint32)x < (sint32)(0u - world_grid.origin_x))
    {
        offset += 3u;
        --width;
        x += size;
        w_u32(position, x);
    }
    uint32 right = x + (uint32)width * size;
    while ((sint32)right > (sint32)world_grid.origin_x)
    {
        right -= size;
        --width;
    }
    while ((sint32)z > (sint32)world_grid.origin_z)
    {
        offset += stride;
        --height;
        z -= size;
        w_u32(position + 8u, z);
    }
    uint32 bottom = z - (uint32)height * size;
    while ((sint32)bottom < (sint32)(0u - world_grid.origin_z))
    {
        bottom += size;
        --height;
    }
    if (width != (sint32)columns || height != (sint32)rows)
    {
        for (uint32 i = 0; i < 9u * columns * rows; ++i)
        {
            output[i] = 0x7FFFFFF7;
        }
        ob_native_pump();
    }
    if (width > 0 && height > 0)
    {
        locate_world_cell(x, z, state);
        sint32 step = 1;
        for (sint32 row = 0; row < height; ++row)
        {
            for (sint32 column = 0; column < width; ++column)
            {
                if (column)
                {
                    ob_step_spatial_cell(state, 0, (uint32)step);
                    ob_native_pump();
                    offset += (uint32)(3 * step);
                }
                terrain_copy_cell(output + offset, state, stride);
                ob_native_pump();
            }
            step = -step;
            ob_step_spatial_cell(state, 1, 1);
            ob_native_pump();
            offset += 3u * stride;
        }
    }
    uint32 result = sub_800257A0(0x800665D8u);
    ob_native_pump();
    ob_draft_scratch_release(state);
    return result;
}

uint32 ob_game_800A3134(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A3134u, "GAME.BIN");
    SCENE_POSITION position = node_world_position(r_u32(object + 44u), time);
    uint32 x = position.x - 1250u;
    sint32 relative_x = (sint32)(x + world_grid.origin_x);
    uint32 z = position.z + 1250u;
    sint32 relative_z = (sint32)(world_grid.origin_z - z);
    sint32 previous_x = terrain_window.cell_x;
    sint32 quotient_x = relative_x / 7500;
    sint32 quotient_z = relative_z / 7500;
    sint32 cell_x = (sint16)(uint16)quotient_x;
    sint32 cell_z = (sint16)(uint16)quotient_z;
    uint32 result;
    if (cell_x < previous_x + 1 && previous_x - 1 < cell_x)
    {
        sint32 previous_z = terrain_window.cell_z;
        result = cell_z < previous_z + 1;
        if (result != 0u)
        {
            result = previous_z - 1 < cell_z;
            if (result != 0u)
            {
                return result;
            }
        }
    }
    uint32 origin = ob_draft_scratch_acquire(16u);
    terrain_window.cell_z = (sint16)quotient_z;
    w_u32(origin, x - 30000u);
    w_u8(0x800D6492u, 0u);
    terrain_window.cell_x = (sint16)quotient_x;
    /* Only the horizontal coordinates belong to the window input */
    w_u32(origin + 8u, z + 30000u);
    result = terrain_read_window(origin, 9u, 9u, terrain_window.heights);
    terrain_window.sample_time = time;
    ob_draft_scratch_release(origin);
    return result;
}
