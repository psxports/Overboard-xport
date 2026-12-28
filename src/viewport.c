#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "frame.h"
#include "hd.h"
#include "psx.h"
#include "xport.h"
#include "game_camera.h"
#include "scene_matrices.h"
#include "psx_gpu.h"
#include "native_heap.h"
#include "collision_slots.h"
#include "actor_slots.h"
#include "world_grid.h"
#include "native_runtime.h"
#include "psx_spu.h"
#include "game_clock.h"
#include "heap_blocks.h"
#include "sprite_packets.h"
#include "session.h"
#include "sound.h"
#include "fixed_angles.h"
#include "native_cd_toc.h"
#include "background.h"
#include "texture.h"
#include "actors.h"
#include "profiler.h"
#include "controls.h"
#include "archive_files.h"
#include "native_timers.h"
#include "navigation.h"
#include "results.h"
#include "loading.h"
#include "viewport.h"

uint32 clip_viewport(VIEWPORT *record, uint32 left, uint32 top, uint32 right, uint32 bottom, uint32 dx, uint32 dy)
{
    FUNCTION_MARKER(0x8002CCC8, "SLES_008.65");
    if ((sint32)left >= (sint32)right)
        return 0;
    uint32 x0 = left + dx;
    if ((sint32)top >= (sint32)bottom)
        return 0;
    uint32 y0 = top + dy;
    uint32 x1 = right + dx;
    uint32 y1 = bottom + dy;
    record->left = left;
    record->top = top;
    record->right = right;
    record->bottom = bottom;
    if ((sint32)x0 < 0 && (sint32)x1 < 0)
        return 0;
    uint32 width = display_width;
    if ((sint32)width < (sint32)x0 && (sint32)width < (sint32)x1 || (sint32)y0 < 0 && (sint32)y1 < 0)
        return 0;
    uint32 height = display_height;
    if ((sint32)height < (sint32)y0 && (sint32)height < (sint32)y1)
        return 0;
    if ((sint32)x0 < 0)
    {
        record->screen_left = 0;
        record->clipped_left = left - x0;
    }
    else
    {
        record->screen_left = x0;
        record->clipped_left = left;
    }
    if ((sint32)y0 < 0)
    {
        record->screen_top = 0;
        record->clipped_top = top - y0;
    }
    else
    {
        record->screen_top = y0;
        record->clipped_top = top;
    }
    if ((sint32)x1 >= (sint32)width)
    {
        record->screen_right = width - 1;
        record->clipped_right = right - 1 - (x1 - width);
    }
    else
    {
        record->screen_right = x1;
        record->clipped_right = right;
    }
    if ((sint32)y1 >= (sint32)height)
    {
        record->screen_bottom = height - 1;
        record->clipped_bottom = bottom - 1 - (y1 - height);
    }
    else
    {
        record->screen_bottom = y1;
        record->clipped_bottom = bottom;
    }
    uint32 end_x = record->clipped_right;
    uint32 start_x = record->clipped_left;
    uint32 start_y = record->clipped_top;
    record->dx = dx;
    record->dy = dy;
    uint32 end_y = record->clipped_bottom;
    record->width = end_x - start_x + 1;
    end_x = record->screen_right;
    start_x = record->screen_left;
    record->height = end_y - start_y + 1;
    end_y = record->screen_bottom;
    start_y = record->screen_top;
    record->screen_width = end_x - start_x + 1;
    record->screen_height = end_y - start_y + 1;
    return 1;
}

static uint32 configure_projection_scale(void)
{
    FUNCTION_MARKER(0x80042644, "SLES_008.65");
    viewport_scale = (SHORT_VECTOR){0};
    native_pump();
    uint16 focal = (uint16)scene_clip.focal_length;
    uint32 limited = focal < 251 ? focal : 250;
    uint32 numerator = limited << 14;
    if (!focal)
        xport_mips_break(7);
    uint32 depth_scale = numerator / focal;
    uint32 plane_scale = numerator / 250;
    viewport_scale = (SHORT_VECTOR){(sint16)plane_scale, (sint16)plane_scale, (sint16)depth_scale};
    if (limited == focal)
    {
        if (!plane_scale)
            xport_mips_break(7);
        scene_clip.scaled_focal_length = (uint16)(numerator / plane_scale);
    }
    else
    {
        uint32 product = (uint32)(sint32)(sint16)focal * (uint32)(sint32)(sint16)depth_scale;
        scene_clip.scaled_focal_length = (uint16)(((focal ^ depth_scale) & 0x8000 ? product - 0x2000 : product + 0x2000) >> 14);
    }
    return update_inverse_scale(viewport_scale);
}

uint32 configure_viewport(uint32 left, uint32 top, uint32 right, uint32 bottom, uint32 dx, uint32 dy)
{
    FUNCTION_MARKER(0x800425EC, "SLES_008.65");
    clip_viewport(&scene_viewport, left, top, right, bottom, dx, dy);
    configure_projection_scale();
    viewport_ready = 1;
    return 1;
}

static SCENE_VECTOR rotate_view_offset(SCENE_VECTOR offset)
{
    FUNCTION_MARKER(0x8002FE50, "SLES_008.65");
    if (!(scene_camera.flags & 2))
    {
        scene_camera.basis = identity_q14;
        scene_camera.flags |= 1;
        native_pump();
        scene_camera.flags |= 2;
        native_pump();
    }
    return rotate_translation_q14(offset, &scene_camera.basis);
}

XY project_world_point(SCENE_POSITION point)
{
    FUNCTION_MARKER(0x8004EEF4, "SLES_008.65");
    SCENE_VECTOR offset = {point.x - scene_camera.position.x, point.y - scene_camera.position.y, point.z - scene_camera.position.z};
    SCENE_VECTOR rotated = rotate_view_offset(offset);
    MATRIX translation = {0};
    translation.t[0] = (sint32)rotated.x >> 3;
    translation.t[1] = (sint32)rotated.y >> 3;
    translation.t[2] = (sint32)rotated.z >> 3;
    SetTransMatrix(&translation);
    native_pump();
    SetRotMatrix(&view_rotation);
    native_pump();
    SetGeomScreen((sint32)scene_clip.focal_length);
    xport_gte_write_data(0, 0);
    xport_gte_write_data(1, 0);
    xport_gte_execute(0x180001);
    uint32 packed = xport_gte_read_data(14);
    native_pump();
    return (XY){.x = (sint16)packed, .y = (sint16)(viewport_height - (packed >> 16))};
}

void apply_viewport(const VIEWPORT *view)
{
    FUNCTION_MARKER(0x8002CEB0, "SLES_008.65");
    for (uint32 page = 0; page < 2; ++page)
    {
        SetDefDrawEnv(&frame_buffers[page].draw, (sint32)view->screen_left, (sint32)((uint32)frame_buffers[1 - page].display.disp.y + view->screen_top), (sint32)view->screen_width, (sint32)view->screen_height);
        native_pump();
    }
}

MATRIX scale_view_transform(const MATRIX *source, SCENE_POSITION translation)
{
    FUNCTION_MARKER(0x80042928, "SLES_008.65");
    MATRIX result = scaled_view_basis(source, *projection_scale);
    result.t[0] = (sint32)(((sint64)(sint32)translation.x * projection_scale->x) >> 14);
    result.t[1] = (sint32)(((sint64)(sint32)translation.y * projection_scale->y) >> 14);
    result.t[2] = (sint32)(((sint64)(sint32)translation.z * projection_scale->z) >> 14);
    return result;
}

sint32 begin_scene_view(void)
{
    FUNCTION_MARKER(0x8002d25c, "SLES_008.65");
    sint64 far_product;
    sint32 scaled_x;
    sint32 x_product;
    sint32 rounded_x;
    sint32 scaled_y;
    sint32 y_product;
    sint32 rounded_y;
    sint32 scaled_z;
    sint32 z_product;
    sint32 rounded_z;
    if (!viewport_ready)
        return 0;
    apply_viewport(&scene_viewport);
    projection_scale = &viewport_scale;
    scene_clip.center_x = (uint16)(scene_viewport.screen_width >> 1);
    scene_clip.center_y = (uint16)(scene_viewport.screen_height >> 1);
    snapshot_geometry_state();
    native_pump();
    update_geometry_dimensions();
    native_pump();
    if (scene_light_count == 0)
        geometry_fatal_error("LightVector", "No light vectors defined for this 3d frame!!");
    init_geometry_workspace();
    native_pump();
    update_clip_normals();
    SetGeomScreen((uint16)((sint16)scene_clip.scaled_focal_length));
    SetGeomOffset((sint16)scene_clip.center_x, (sint16)scene_clip.center_y);

    scene_clip.near_z = (uint32)(((uint64)((sint64)projection_scale->z) * (uint64)((uint32)((sint32)scene_clip.base_near_z))) >> 14);
    if ((sint32)scene_clip.near_z <= 0)
        scene_clip.near_z = 1;
    far_product = projection_scale->z * (sint64)scene_clip.base_far_z;
    scene_clip.projection_z = (uint32)((uint16)((sint16)scene_clip.scaled_focal_length) >> 1) + (uint32)10;
    scene_clip.far_z = (uint32)(far_product >> 14);
    gpu_packets.cursor = (uint8 *)packet_pages[frame_page != 0];
    hd_begin_page();
    gpu_packets.limit = gpu_packets.cursor + gpu_packets.page_bytes - 196;
    ClearOTag(drawing_frame->order_table, 8);
    native_pump();
    gpu_packets.tail = &drawing_frame->order_table[6];
    MATRIX scaled_camera = scale_view_transform(&scene_camera.basis, (scene_camera.flags & 32) ? scene_camera.position : (SCENE_POSITION){0});
    scene_prepare_view(&scaled_camera);
    scaled_x = (sint32)(2375 * (uint32)projection_scale->x) >> 13;
    uint32 x = ((sint16)scene_clip.center_x) - scene_viewport.dx;
    uint32 y = ((sint16)scene_clip.center_y) - scene_viewport.dy;
    scene_clip.screen_left = x + scene_viewport.screen_left;
    scene_clip.screen_right = x + scene_viewport.screen_right;
    scene_clip.screen_top = y + scene_viewport.screen_top;
    scene_clip.screen_bottom = y + scene_viewport.screen_bottom;
    x_product = (uint32)11585 * (uint32)((sint16)((sint32)((uint32)2 * (uint32)scaled_x)));
    if ((((sint32)((uint32)2 * (uint32)scaled_x) ^ 0x2D41) & 0x8000) != 0)
        rounded_x = (uint32)x_product - (uint32)0x2000;
    else
        rounded_x = (uint32)x_product + (uint32)0x2000;
    scene_clip.horizontal_margin = rounded_x >> 14;
    scaled_y = (sint32)(2375 * (uint32)projection_scale->y) >> 13;
    y_product = (uint32)11585 * (uint32)((sint16)((sint32)((uint32)2 * (uint32)scaled_y)));
    if ((((sint32)((uint32)2 * (uint32)scaled_y) ^ 0x2D41) & 0x8000) != 0)
        rounded_y = (uint32)y_product - (uint32)0x2000;
    else
        rounded_y = (uint32)y_product + (uint32)0x2000;
    scene_clip.vertical_margin = rounded_y >> 14;
    scaled_z = (sint32)(2375 * (uint32)projection_scale->z) >> 13;
    z_product = (uint32)11585 * (uint32)((sint16)((sint32)((uint32)2 * (uint32)scaled_z)));
    if ((((sint32)((uint32)2 * (uint32)scaled_z) ^ 0x2D41) & 0x8000) != 0)
        rounded_z = (uint32)z_product - (uint32)0x2000;
    else
        rounded_z = (uint32)z_product + (uint32)0x2000;
    scene_clip.depth_margin = rounded_z >> 14;
    return 0u - 1;
}

void load_model_vertices(const MODEL_RESOURCE *model)
{
    uint32 count = model->header.vertices;
    if (count != mesh_state.vertex_count || count < 3 || count > MESH_VERTEX_CAPACITY)
    {
        native_missing_value(0x8003584C, "model input count");
        return;
    }
    for (uint32 i = 0; i < count; ++i)
    {
        mesh_buffers.sequence.vertices[i] = model->vertices[i];
    }
}

void load_gte_vertex(uint32 slot, const SVECTOR *vertex)
{
    xport_gte_write_data(slot * 2, (uint16)vertex->vx | (uint32)(uint16)vertex->vy << 16);
    xport_gte_write_data(slot * 2 + 1, (uint16)vertex->vz | (uint32)(uint16)vertex->pad << 16);
}

static SVECTOR model_vertex(uint32 index)
{
    if (index >= mesh_state.vertex_count)
        native_missing_value(0x8003584C, "terrain vertex index");
    return mesh_buffers.sequence.vertices[index];
}

void project_model_vertices(const MODEL_RESOURCE *model)
{
    FUNCTION_MARKER(0x8003584c, "SLES_008.65");
    uint32 count = model->header.vertices;
    if (count < 3 || count > MESH_VERTEX_CAPACITY)
    {
        native_missing_value(0x8003584C, "projected vertex count");
        return;
    }
    uint32 *xy = mesh_buffers.sequence.xy;
    uint32 lengths[8], perimeter = 0;
    uint32 mask = 0, stride = 0, rotation = 0;
    uint32 row = grid_view.row, column = grid_view.column;
    TERRAIN_SPAN *left = NULL, *right = NULL, *top = NULL, *bottom = NULL;
    if (model->header.mode & 0x10)
    {
        for (uint32 i = 0; i < 8; ++i)
        {
            lengths[i] = model->perimeter[i];
            perimeter += lengths[i];
        }
        if (perimeter > count)
            native_missing_value(0x8003584C, "terrain perimeter");
        for (uint32 i = 0; i < 8; i += 2)
        {
            if (lengths[i] + lengths[i + 1] + lengths[i + 2 & 7] > 7)
                native_missing_value(0x8003584C, "terrain edge length");
        }
        uint32 layer = gpu_packets.order_slot == 0 ? 0 : gpu_packets.order_slot == 2 ? 1 : 2;
        stride = layer == 1 ? 2 : 8;
        rotation = layer == 1 ? 0 : terrain_seams.rotation;
        if (column >= SPANS_PER_LAYER || row >= SPANS_PER_LAYER + 16 || rotation >= 4)
            native_missing_value(0x8003584C, "terrain seam index");
        uint32 base = layer * SPANS_PER_LAYER;
        TERRAIN_SPAN *west = &terrain_seams.adjacent[base + row];
        TERRAIN_SPAN *east = &terrain_seams.adjacent[SPANS_PER_SIDE + base + row];
        TERRAIN_SPAN *north = &terrain_seams.adjacent[2 * SPANS_PER_SIDE + 1 + base + column];
        TERRAIN_SPAN *south = &terrain_seams.south[base + column];
        west->matched = west->vertices && west->coordinate == column - 1;
        east->matched = east->vertices && east->coordinate == column + 1;
        north->matched = north->vertices && north->coordinate == row - 1;
        south->matched = south->vertices && south->coordinate == row + 1;
        TERRAIN_SPAN *sides[] = {west, north, east, south};
        left = sides[rotation];
        top = sides[rotation + 1 & 3];
        right = sides[rotation + 2 & 3];
        bottom = sides[rotation + 3 & 3];
        mask = left->matched ? 1 : right->matched ? 4 : 0;
        mask |= top->matched ? 2 : bottom->matched ? 8 : 0;
        const uint32 *limit = terrain_seams.xy + sizeof(terrain_seams.xy) / sizeof(terrain_seams.xy[0]);
        if (mask & 1 && (uint32)(limit - left->vertices) < lengths[0] + lengths[1] + lengths[2] || mask & 2 && (uint32)(limit - top->vertices) < lengths[2] + lengths[3] + lengths[4] || mask & 4 && (uint32)(limit - right->vertices) < lengths[4] + lengths[5] + lengths[6] || mask & 8 && (uint32)(limit - bottom->vertices) < lengths[6] + lengths[7] + lengths[0])
            native_missing_value(0x8003584C, "terrain seam capacity");
    }

    SVECTOR input[3];
    sint32 screen[3], depth[3], flags;
    uint32 cursor = 0;
    if (!mask)
    {
        while (cursor + 3 <= count)
        {
            input[0] = model_vertex(cursor);
            input[1] = model_vertex(cursor + 1);
            input[2] = model_vertex(cursor + 2);
            gte_project3_full_depth(input, screen, depth, &flags);
            xy[cursor++] = screen[0];
            xy[cursor++] = screen[1];
            xy[cursor++] = screen[2];
        }
    }
    else
    {
        /* each corner takes the following side, including the wrap to the left */
        const uint32 *cached[8] = {0};
        TERRAIN_SPAN *sides[] = {left, top, right, bottom};
        for (uint32 side = 0; side < 4; ++side)
        {
            if (!(mask & 1u << side))
                continue;
            uint32 start = side * 2;
            cached[start] = sides[side]->vertices;
            cached[start + 1] = cached[start] + lengths[start];
            uint32 end = start + 2 & 7;
            if (!(mask & 1u << (end / 2)))
                cached[end] = cached[start + 1] + lengths[start + 1];
        }
        for (uint32 part = 0; part < 8; ++part)
        {
            for (uint32 i = 0; i < lengths[part]; ++i)
            {
                if (cached[part])
                {
                    xy[cursor] = cached[part][i];
                    hd_terrain_read(cursor, cached[part] + i);
                }
                else
                {
                    input[0] = model_vertex(cursor);
                    gte_project_full_depth(input, &screen[2], &flags);
                    xy[cursor] = screen[2];
                }
                ++cursor;
            }
        }
    }
    while (cursor < count)
    {
        input[0] = model_vertex(cursor);
        gte_project_full_depth(input, &screen[2], &flags);
        xy[cursor++] = screen[2];
    }
    if (!left)
        return;

    /* reserve opposite edges in draw order and store each span backwards */
    uint8 horizontal = (uint8)((rotation & 1) ? row : column);
    uint8 vertical = (uint8)((rotation & 1) ? column : row);
    uint32 *to_right = NULL, *to_top = NULL, *to_bottom = NULL, *to_left = NULL;
    cursor = 0;
    for (uint32 part = 0; part < 8; ++part)
    {
        if (part == 0 && !(mask & 1))
        {
            uint32 size = lengths[0] + lengths[1] + lengths[2];
            reserve_terrain_span(right, size, stride);
            native_pump();
            to_right = right->vertices + size;
            right->coordinate = horizontal;
        }
        if (part == 0 && !(mask & 8))
        {
            reserve_terrain_span(top, lengths[6] + lengths[7] + lengths[0], stride);
            native_pump();
            to_top = top->vertices + lengths[0];
            top->coordinate = vertical;
        }
        if (part == 2 && !(mask & 2))
        {
            uint32 size = lengths[2] + lengths[3] + lengths[4];
            reserve_terrain_span(bottom, size, stride);
            native_pump();
            to_bottom = bottom->vertices + size;
            bottom->coordinate = vertical;
        }
        if (part == 4 && !(mask & 4))
        {
            uint32 size = lengths[4] + lengths[5] + lengths[6];
            reserve_terrain_span(left, size, stride);
            native_pump();
            to_left = left->vertices + size;
            left->coordinate = horizontal;
        }
        if (part == 6 && to_top)
            to_top = top->vertices + lengths[6] + lengths[7] + lengths[0];
        for (uint32 i = 0; i < lengths[part]; ++i)
        {
            if (to_right && part <= 2)
            {
                *--to_right = xy[cursor];
                hd_terrain_write(cursor, to_right);
            }
            if (to_bottom && part >= 2 && part <= 4)
            {
                *--to_bottom = xy[cursor];
                hd_terrain_write(cursor, to_bottom);
            }
            if (to_left && part >= 4 && part <= 6)
            {
                *--to_left = xy[cursor];
                hd_terrain_write(cursor, to_left);
            }
            if (to_top && (part == 0 || part >= 6))
            {
                *--to_top = xy[cursor];
                hd_terrain_write(cursor, to_top);
            }
            ++cursor;
        }
    }
}
