#include "hd.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>

#include "terrain_render.h"
#include "heap_blocks.h"
#include "native_heap.h"
#include "collision_slots.h"
#include "sprite_packets.h"
#include "world_grid.h"
#include "session.h"
#include "scene_matrices.h"
#include "sound.h"
#include "game_clock.h"
#include "frame.h"
#include "fixed_angles.h"
#include "xport.h"
#include "psx.h"
#include "native_runtime.h"
#include "native_cd_toc.h"
#include "actors.h"
#include "background.h"
#include "actor_slots.h"
#include "game_camera.h"
#include "archive_files.h"
#include "results.h"
#include "controls.h"
#include "loading.h"
#include "movies.h"
#include "native_card.h"
#include "psx_gpu.h"
#include "texture.h"
#include "profiler.h"
#include "menu.h"
#include "native_timers.h"
#include "scene_events.h"
#include "xport_trace.h"
#include "navigation.h"
#include "weapons.h"
#include "scene_setup.h"
#include "grid_effects.h"
#include "actor_lifecycle.h"

static void transform_grid_bounds(uint32 level)
{
    FUNCTION_MARKER(0x8004E310, "SLES_008.65");
    /* original SLES_008.65 corner sets at 0x80073704, 0x80073744 and 0x80073784 */
    static const SHORT_VECTOR extents[3] = {
        {3320, 208,  3320},
        {3273, 818,  3273},
        {2713, 2713, 2713},
    };
    SHORT_VECTOR size = extents[level];
    SetRotMatrix(&terrain_rotation);
    native_pump();
    SetTransMatrix(&scene_identity);
    native_pump();
    for (uint32 i = 0; i < 8; ++i)
    {
        uint16 x = (uint16)(i & 4 ? size.x : -size.x);
        uint16 y = (uint16)(i & 2 ? size.y : -size.y);
        uint16 z = (uint16)(i & 1 ? size.z : -size.z);
        xport_gte_write_data(0, x | (uint32)y << 16);
        xport_gte_write_data(1, z);
        xport_gte_execute(0x480012);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            grid_bounds[level][i].camera[axis] = (sint16)xport_gte_read_data(25 + axis);
        }
    }
}

static void prepare_grid_bounds(void)
{
    FUNCTION_MARKER(0x8004a48c, "SLES_008.65");
    uint32 mark = geometry_heap.low;
    for (uint32 level = 0; level < 3; ++level)
    {
        mesh_state.vertex_count = 8;
        mesh_state.edge_count = 12;
        mesh_state.polygon_count = 6;
        mesh_state.stream_count = 6;
        mesh_state.indexed_attributes = 0;
        reserve_clipped_geometry(0, 1, 4);
        transform_grid_bounds(level);
        restore_heap_pointer(mark);
    }
}

static sint32 configure_terrain_scale(void)
{
    FUNCTION_MARKER(0x800427AC, "SLES_008.65");
    terrain_scale = (SHORT_VECTOR){0};
    native_pump();
    sint32 width = (sint16)scene_viewport.screen_width + 2 * hd_margin();
    sint32 height = (sint16)scene_viewport.screen_height;
    sint32 numerator = (sint32)((uint32)(height < width ? height : width) << 16) >> 2;
    sint32 depth = scene_clip.focal_length * 2 & 65535;
    if (!width || !height || !depth)
        return (sint32)native_missing_value(0x800427AC, "BREAK 7 signed division by zero");
    terrain_scale.x = (sint16)(numerator / width);
    terrain_scale.y = (sint16)(numerator / height);
    terrain_scale.z = (sint16)(numerator / depth);
    return 0x12;
}

static uint32 prepare_terrain_projection(void)
{
    FUNCTION_MARKER(0x8004e3b0, "SLES_008.65");
    configure_terrain_scale();
    terrain_basis = scaled_view_basis(&scene_camera.basis, terrain_scale);
    scene_camera.flags |= 0x20;
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 column = 0; column < 3; ++column)
        {
            terrain_rotation.m[row][column] = terrain_basis.m[column][row] >> 2;
        }
    }
    return (uint16)terrain_basis.m[2][2] >> 2;
}

uint32 test_grid_region(uint32 column, uint32 row, uint32 level, uint32 elevation)
{
    FUNCTION_MARKER(0x8004DAA4, "SLES_008.65");
    if (level > 2)
        return native_missing_value(0x8004DAA4, "terrain level");
    uint32 span = map_metadata.cell_size << (2 * (2 - level));
    uint32 half = (sint32)span / 2;
    SCENE_POSITION center = {column * span - world_grid.origin_x + half, elevation, world_grid.origin_z - row * span - half};
    return classify_grid_region(center, level);
}

uint32 grid_draw_cell(uint32 column, uint32 row, const MAP_CELL *surface)
{
    FUNCTION_MARKER(0x8004e028, "SLES_008.65");
    static const MATRIX rotations[4] = {
        {.m = {{16384, 0, 0}, {0, 16384, 0}, {0, 0, 16384}}},
        {.m = {{0, 0, -16384}, {0, 16384, 0}, {16384, 0, 0}}},
        {.m = {{-16384, 0, 0}, {0, 16384, 0}, {0, 0, -16384}}},
        {.m = {{0, 0, 16384}, {0, 16384, 0}, {-16384, 0, 0}}},
    };
    static void (*surface_callback)(void);
    uint32 index = column & 15 | (row & 15) << 4;
    gpu_packets.order_slot = 6;
    grid_view.column = column - grid_view.first_column;
    game_profiler.flags |= 8;
    sint32 size = (sint16)map_metadata.cell_size;
    grid_view.row = row - grid_view.first_row;
    sint32 half = size / 2;
    draw_cell_effects(index, 1280);
    uint32 elevation = (sint32)(sint16)surface->elevation;
    terrain_seams.rotation = elevation & 3;
    world_grid.surface_effects = world_grid.cell_effects[index];
    CELL_MODEL cell = {
        .rotation = &rotations[elevation & 3], .position = {.x = column * size - world_grid.origin_x + half, .y = (elevation & ~3u) * 4, .z = world_grid.origin_z - row * size - half}
    };
    native_pump();
    const MAP_SURFACE *record = &map_terrain.surfaces[surface->surface];
    uint32 primary = record->mesh[0];
    if (primary)
    {
        surface_callback = draw_surface_effects;
        cell.draw_effects = surface_callback;
        gpu_packets.order_slot = 6;
        draw_cell_model(&cell, primary);
    }
    if (level_effects.extra_mesh == 1)
    {
        uint32 extra = record->mesh[1];
        if (extra)
        {
            cell.draw_effects = surface_callback;
            gpu_packets.order_slot = 0;
            draw_cell_model(&cell, extra);
        }
    }
    game_profiler.flags |= 0x10;
    draw_cell_effects(index, 0);
    game_profiler.flags &= ~0x18;
    return game_profiler.flags;
}

uint32 draw_world_grid(uint32 sample_time)
{
    FUNCTION_MARKER(0x8004c944, "SLES_008.65");
    sint32 result;
    game_profiler.flags = 4;
    grid_sample_time = sample_time;
    scene_clip.grid_tests = 0;
    terrain_seams.used = 0;
    for (uint32 i = 0; i < SPANS_PER_SIDE; ++i)
    {
        terrain_seams.adjacent[i].vertices = NULL;
        terrain_seams.adjacent[SPANS_PER_SIDE + i].vertices = NULL;
        terrain_seams.adjacent[2 * SPANS_PER_SIDE + 1 + i].vertices = NULL;
        terrain_seams.south[i].vertices = NULL;
    }
    game_profiler.flags = 2;
    acquire_resource_by_id(WORLD_MAP_ID);
    /* retain reset and translation event points for the four fixed rotations */
    for (uint32 turn = 0; turn < 4; ++turn)
    {
        native_pump();
        native_pump();
    }
    prepare_terrain_projection();
    if (!game_session.arena_mode)
        prepare_grid_bounds();
    grid_view_update();
    uint32 direction = grid_view_direction();
    native_pump();
    grid_view.direction = (uint8)direction;
    clip_sources_init();
    if (!game_session.arena_mode)
    {
        grid_prepare_order();
        native_pump();
    }
    update_effect_cells();
    if (!game_session.arena_mode)
    {
        grid_draw_visible();
        if (!game_session.arena_mode)
        {
            memory_release_reference(resource_slot(WORLD_MAP_ID));
            native_pump();
        }
    }
    if ((sint32)level_effects.scrolling_grid == 1 && map_metadata.environment != 4)
        draw_scrolling_grid();
    draw_sea_grid();
    result = 1;
    if (game_session.arena_mode)
    {
        memory_release_reference(resource_slot(WORLD_MAP_ID));
        native_pump();
        result = 1;
    }
    game_profiler.flags = 1;
    return result;
}

sint32 draw_cell_model(const CELL_MODEL *cell, uint32 identifier)
{
    FUNCTION_MARKER(0x80043120, "SLES_008.65");
    MODEL_VIEW view = model_view_position(cell->position);
    RESOURCE_SLOT *handle = acquire_resource_by_id(identifier);
    MODEL_DRAW draw = {
        .flags = 128, .order_slot = (uint16)gpu_packets.order_slot, .position = {view.position.x, view.position.y, view.position.z},
                .model = handle->block->model, .cell = cell
    };
    draw_model_record(&draw);
    uint32 result = memory_release_reference(handle);
    native_pump();
    return (sint32)result;
}

static sint32 scale_region_distance(uint32 value, uint32 scale)
{
    return (sint32)((value << 8) + ((sint32)value <= 0 ? (-(sint32)scale >> 1) : (sint32)scale >> 1)) / (sint32)scale;
}

sint32 classify_grid_region(SCENE_POSITION center, uint32 level)
{
    FUNCTION_MARKER(0x8004DB40, "SLES_008.65");
    static const uint16 scales[3] = {4626, 1173, 353};
    uint32 scale = scales[level];
    SCENE_VECTOR offset = {center.x - scene_camera.position.x, center.y - scene_camera.position.y, center.z - scene_camera.position.z};
    ++scene_clip.grid_tests;
    SCENE_VECTOR view = rotate_translation_q14(offset, &terrain_basis);
    sint32 x = scale_region_distance(view.x, scale);
    sint32 y = scale_region_distance(view.y, scale);
    sint32 z = scale_region_distance(view.z, scale);
    scene_clip.scaled_far_z = scale_region_distance(scene_clip.far_z, scale);
    sint32 vertical = scene_clip.vertical_margin;
    sint32 horizontal = scene_clip.horizontal_margin;
    sint32 depth = scene_clip.depth_margin;
    uint32 mask = 0;
    sint32 negative_y_distance, right_distance, left_distance;
    sint16 near_gap, far_gap;
    if ((sint32)scene_clip.vertical_margin < (sint32)((uint32)z - (uint32)y))
    {
        scene_clip.positive_y = 32760;
        negative_y_distance = (uint32)z + (uint32)y;
    }
    else
    {
        if ((sint32)((uint32)z + (uint32)((sint32)scene_clip.vertical_margin)) < y)
            return -1;
        mask |= 4;
        scene_clip.positive_y = (uint16)((sint32)((uint32)z - (uint32)y));
        negative_y_distance = (uint32)z + (uint32)y;
    }
    if (vertical < negative_y_distance)
    {
        scene_clip.negative_y = 32760;
        right_distance = (uint32)z - (uint32)x;
    }
    else
    {
        if (y < (sint32)(0u - z - vertical))
            return -1;
        mask |= 8;
        scene_clip.negative_y = (uint16)negative_y_distance;
        right_distance = (uint32)z - (uint32)x;
    }
    if (horizontal < right_distance)
    {
        scene_clip.right = 32760;
        left_distance = (uint32)z + (uint32)x;
    }
    else
    {
        if ((sint32)((uint32)z + (uint32)horizontal) < x)
            return -1;
        mask |= 1;
        scene_clip.right = (uint16)right_distance;
        left_distance = (uint32)z + (uint32)x;
    }
    if (horizontal < left_distance)
    {
        scene_clip.left = 32760;
    }
    else
    {
        if (x < (sint32)(0u - z - horizontal))
            return -1;
        mask |= 2;
        scene_clip.left = (uint16)left_distance;
    }
    near_gap = (sint32)((uint32)z - (uint32)((sint32)scene_clip.near_z));
    if ((sint32)((uint32)z - (uint32)((sint32)scene_clip.near_z)) >= depth)
    {
        scene_clip.near_distance = 32760;
    }
    else
    {
        if (z < (sint32)((uint32)((sint32)scene_clip.near_z) - (uint32)depth))
            return -1;
        mask |= 0x20;
        scene_clip.near_distance = near_gap;
    }
    far_gap = (sint32)((uint32)((sint32)scene_clip.scaled_far_z) - (uint32)z);
    if ((sint32)((uint32)((sint32)scene_clip.scaled_far_z) - (uint32)z) >= depth)
    {
        scene_clip.far_distance = 32760;
    }
    else
    {
        if ((sint32)((uint32)((sint32)scene_clip.far_z) + (uint32)depth) < z)
            return -1;
        mask |= 0x10;
        scene_clip.far_distance = far_gap;
    }
    if (!mask)
        return 1;
    CLIP_POINT *corners = grid_bounds[level];
    classify_view_points(corners, 8);
    native_pump();
    uint32 all = UINT32_MAX;
    uint32 any = 0;
    for (uint32 corner = 0; corner < 8; ++corner)
    {
        all &= corners[corner].mask;
        any |= corners[corner].mask;
    }
    return all ? -1 : any != 0;
}

uint32 grid_view_direction(void)
{
    FUNCTION_MARKER(0x8004A564, "SLES_008.65");
    uint32 x = scene_camera.basis.m[0][2];
    uint32 y = (scene_camera.flags & 2) ? (uint32)scene_camera.basis.m[2][2] : 0x4000;
    uint32 result = 0;
    if ((sint32)x < (sint32)(0 - y))
    {
        result = 2;
        x = 0 - x;
        y = 0 - y;
    }
    if ((sint16)y < (sint16)x)
        result |= 1;
    return result;
}

uint32 reserve_terrain_span(TERRAIN_SPAN *span, uint32 requested, uint32 stride)
{
    FUNCTION_MARKER(0x800357DC, "SLES_008.65");
    if (span->vertices && (sint32)requested <= span->capacity)
        return 0;
    while ((sint32)stride < (sint32)requested)
    {
        stride += 4;
    }
    if (stride > sizeof(terrain_seams.xy) / sizeof(terrain_seams.xy[0]) - terrain_seams.used)
        return native_missing_value(0x800357DC, "terrain vertex cache capacity");
    span->requested = (uint8)requested;
    span->capacity = (sint8)stride;
    span->vertices = terrain_seams.xy + terrain_seams.used;
    terrain_seams.used += stride;
    return stride * 4;
}

uint32 reset_terrain_window(void)
{
    FUNCTION_MARKER(0x800A309C, "GAME.BIN");
    terrain_window.cell_x = 0x7FFF;
    terrain_window.cell_z = 0x7FFF;
    terrain_window.sample_time = 0;
    for (uint32 i = 0; i < TERRAIN_LAYERS; ++i)
    {
        terrain_window.update_time[i] = 0;
        terrain_window.layer_time[i] = 0;
    }
    terrain_window.threshold[0] = 0;
    terrain_window.threshold[1] = 10000;
    terrain_window.threshold[2] = 0 - 5000u;
    return 0 - 5000u;
}

TERRAIN_WINDOW terrain_window;

uint32 terrain_sample_cell(sint32 output[9], uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x8004C2C4, "SLES_008.65");
    sint32 local_x;
    sint32 local_z;
    acquire_resource_by_id(WORLD_MAP_ID);
    local_x = x + world_grid.origin_x;
    local_z = world_grid.origin_z - z;
    if (local_x < 0 || local_z < 0)
        goto outside;
    {
        sint32 cell_x, cell_z;
        uint32 orientation;
        sint32 base;
        if ((sint32)map_metadata.cell_size == 0)
            return native_missing_value(0x8004C2C4, "BREAK 7 signed division by zero");
        cell_x = local_x / (sint32)map_metadata.cell_size;
        if (cell_x >= map_metadata.sector_columns * 16)
            goto outside;
        cell_z = local_z / (sint32)map_metadata.cell_size;
        if (cell_z >= map_metadata.sector_rows * 16)
            goto outside;
        GRID_CELL_POSITION tile = {(uint8)cell_x, (uint8)cell_z};
        const MAP_CELL *cell = terrain_cell_at(tile);
        native_pump();
        orientation = cell->elevation;
        base = (sint32)((orientation & 65532) << 16) >> 14;
        const MAP_SURFACE *surface = &map_terrain.surfaces[cell->surface];
        for (uint32 i = 0; i < 9; ++i)
        {
            uint32 height = surface->height[height_order[orientation & 3][i]];
            output[i] = base + (height << 6);
        }
        return memory_release_reference(resource_slot(WORLD_MAP_ID));
    }
outside:
    for (uint32 i = 0; i < 9; ++i)
    {
        output[i] = 0x0DEA2B16;
    }
    return memory_release_reference(resource_slot(WORLD_MAP_ID));
}

sint32 terrain_height(uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x800B50C4, "GAME.BIN");
    sint32 column = (sint32)(x + world_grid.origin_x) / 2500 % 3;
    sint32 row = (sint32)(world_grid.origin_z - z) / 2500 % 3;
    sint32 heights[9];
    terrain_sample_cell(heights, x, z);
    uint32 index = row * 3 + column;
    /* outside cells contain the same sentinel in all nine samples */
    return heights[index < 9 ? index : 0];
}

uint32 terrain_above_depth_limit(uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x800AC238, "GAME.BIN");
    sint32 local_x = x + world_grid.origin_x;
    sint32 local_z = world_grid.origin_z - z;
    sint32 coarse_x = local_x / 7500;
    sint32 coarse_z = local_z / 7500;
    sint32 fine_x = local_x / 2500;
    sint32 fine_z = local_z / 2500;
    sint32 heights[9];
    terrain_sample_cell(heights, x, z);
    uint32 index = (fine_x - coarse_x * 3) * 3 + (fine_z - coarse_z * 3);
    /* outside cells contain the same sentinel in all nine samples */
    return heights[index < 9 ? index : 0] >= -2560;
}

static void terrain_copy_cell(sint32 *output, const GRID_CURSOR *state, uint32 stride)
{
    FUNCTION_MARKER(0x8004C4D4, "SLES_008.65");
    const uint8 *order = height_order[(uint32)state->cell->elevation & 3];
    uint32 base = (sint32)(((uint32)state->cell->elevation & 0xFFFC) << 16) >> 14;
    const MAP_SURFACE *record = state->surface;
    for (uint32 i = 0; i < 9; ++i)
    {
        uint32 height = record->height[order[i]];
        output[i / 3 * stride + i % 3] = base + (height << 6);
    }
}

uint32 terrain_read_window(SCENE_POSITION *position, uint32 columns, uint32 rows, sint32 *output)
{
    FUNCTION_MARKER(0x8004C64C, "SLES_008.65");
    GRID_CURSOR state;
    acquire_resource_by_id(WORLD_MAP_ID);

    uint32 size = map_metadata.cell_size;
    uint32 stride = 3 * columns;
    uint32 offset = 0;
    sint32 width = columns;
    sint32 height = rows;
    uint32 x = position->x;
    uint32 z = position->z;
    while ((sint32)x < (sint32)(0 - world_grid.origin_x))
    {
        offset += 3;
        --width;
        x += size;
        position->x = x;
    }
    uint32 right = x + width * size;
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
        position->z = z;
    }
    uint32 bottom = z - height * size;
    while ((sint32)bottom < (sint32)(0 - world_grid.origin_z))
    {
        bottom += size;
        --height;
    }
    if (width != (sint32)columns || height != (sint32)rows)
    {
        for (uint32 i = 0; i < 9 * columns * rows; ++i)
        {
            output[i] = 0x7FFFFFF7;
        }
        native_pump();
    }
    if (width > 0 && height > 0)
    {
        locate_world_cell(x, z, &state);
        sint32 step = 1;
        for (sint32 row = 0; row < height; ++row)
        {
            for (sint32 column = 0; column < width; ++column)
            {
                if (column)
                {
                    step_grid_cell(&state, 0, step);
                    native_pump();
                    offset += (uint32)(3 * step);
                }
                terrain_copy_cell(output + offset, &state, stride);
                native_pump();
            }
            step = -step;
            step_grid_cell(&state, 1, 1);
            native_pump();
            offset += 3 * stride;
        }
    }
    uint32 result = memory_release_reference(resource_slot(WORLD_MAP_ID));
    native_pump();
    return result;
}

uint32 refresh_terrain_window(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A3134, "GAME.BIN");
    SCENE_POSITION position = node_world_position(scene_entry(object)->node, time);
    uint32 x = position.x - 1250;
    uint32 z = position.z + 1250;
    sint32 quotient_x = ((sint32)(x + world_grid.origin_x)) / 7500;
    sint32 quotient_z = ((sint32)(world_grid.origin_z - z)) / 7500;
    sint32 cell_x = (sint16)(uint16)quotient_x;
    sint32 cell_z = (sint16)(uint16)quotient_z;
    uint32 result;
    if (cell_x < terrain_window.cell_x + 1 && terrain_window.cell_x - 1 < cell_x)
    {
        if (cell_z < terrain_window.cell_z + 1)
        {
            result = terrain_window.cell_z - 1 < cell_z;
            if (result != 0)
            {
                return result;
            }
        }
    }
    SCENE_POSITION origin = {.x = x - 30000, .z = z + 30000};
    terrain_window.cell_z = (sint16)quotient_z;
    terrain_window.cell_x = (sint16)quotient_x;
    result = terrain_read_window(&origin, 9, 9, terrain_window.heights);
    terrain_window.sample_time = time;
    return result;
}
