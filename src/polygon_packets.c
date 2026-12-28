#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>

#include "sprite_packets.h"
#include "heap_blocks.h"
#include "collision_slots.h"
#include "actors.h"
#include "weapons.h"
#include "actor_slots.h"
#include "game_camera.h"
#include "frame.h"
#include "hd.h"
#include "world_grid.h"
#include "native_cd_toc.h"
#include "results.h"
#include "session.h"
#include "native_runtime.h"
#include "scene_matrices.h"
#include "game_clock.h"
#include "psx.h"
#include "xport.h"
#include "background.h"
#include "native_heap.h"
#include "sound.h"
#include "fixed_angles.h"
#include "navigation.h"
#include "profiler.h"
#include "controls.h"
#include "native_card.h"
#include "polygon_packets.h"

sint32 draw_mesh_polygons(const MODEL_DRAW *draw)
{
    FUNCTION_MARKER(0x8003aa8c, "SLES_008.65");
    if (!scene_clip.nesting)
        gpu_packets.tail = mesh_order_head();
    uint32 pose = hd_pose(draw);
    GPU_PACKET_QUEUE local = {.cursor = gpu_packets.cursor, .tail = gpu_packets.tail};
    uint32 saved_tag = *local.tail;
    const uint16 *order = mesh_buffers.sequence.order;
    uint16 set_flags = mesh_state.set_flags;
    uint16 keep_flags = mesh_state.keep_flags;
    uint32 remaining = mesh_state.polygon_count + mesh_buffers.descriptor->header.callbacks;
    const MODEL_PLANE *normals = mesh_buffers.descriptor->planes;
    const SVECTOR *vertex_normals = mesh_buffers.descriptor->normals;
    for (; remaining; --remaining)
    {
        uint32 index = *order++;
        if (index == 0xFFFF)
        {
            uint16 indexed = mesh_state.indexed_attributes;
            uint32 scratch = geometry_scratch_remaining;
            uint32 mark = geometry_heap.render_mark;
            SAVED_RENDER_STATE parent;
            uint32 saved = render_save_state(&parent);
            uint32 argument = order[0] | (uint32)order[1] << 16;
            order += 2;
            gpu_packets.cursor = local.cursor;
            gpu_packets.tail = local.tail;
            ++scene_clip.nesting;
            if (draw->cell)
            {
                if (!draw->cell->draw_effects)
                    native_missing_value(0x8003AA8C, "cell effect callback");
                draw->cell->draw_effects();
                native_pump();
            }
            else
            {
                draw_shape_children(draw->shape, argument, draw->flags);
                native_pump();
            }
            local.cursor = gpu_packets.cursor;
            local.tail = gpu_packets.tail;
            --scene_clip.nesting;
            mesh_state.indexed_attributes = indexed;
            geometry_scratch_remaining = scratch;
            model_lighting = parent.lighting;
            geometry_heap.render_mark = mark;
            SetLightMatrix(&model_lighting);
            native_pump();
            render_restore_state(saved, &parent);
            if (gpu_packets.limit - local.cursor < (sint32)(remaining << 6))
            {
                *local.tail = *local.tail & 0xFF000000 | saved_tag & 0xFFFFFF;
                return (sint32)*local.tail;
            }
            continue;
        }
        MESH_FACE face;
        if (!load_visible_face(index, &face))
            continue;
        uint32 xy[4];
        for (uint32 i = 0; i < face.count; ++i)
        {
            xy[i] = mesh_buffers.sequence.xy[face.vertices[i]];
        }
        uint32 flags = (face.flags | set_flags) & keep_flags;
        const FACE_MATERIAL *material = &face.material;
        if (flags & 0x4000)
        {
            flags = flags & 0xFFF8 | 1;
        }
        uint8 *packet = local.cursor;
        emit_material_face(&local, xy, face.count, flags, material, &normals[index].normal, vertex_normals, FACE_PROJECTED);
        if (local.cursor != packet)
            hd_face(pose, &face, flags, packet, &normals[index].normal);
    }
    gpu_packets.cursor = local.cursor;
    gpu_packets.tail = local.tail;
    *local.tail = *local.tail & 0xFF000000 | saved_tag & 0xFFFFFF;
    return (sint32)0xFF000000;
}

void mesh_draw_edges(MESH_EDGE *node, uint32 color)
{
    FUNCTION_MARKER(0x8003DCDC, "SLES_008.65");
    while (node)
    {
        LINE_F2 *line = (LINE_F2 *)gpu_packets.cursor;
        *gpu_packets.tail = *gpu_packets.tail & 0xFF000000 | gpu_packet_link((uintptr)line);
        gpu_packets.tail = &line->tag;
        gpu_packets.cursor += sizeof(*line);
        line->p[0].xy = node->first->xy;
        line->p[1].xy = node->second->xy;
        line->rgbc.rgbc = color;
        setLineF2(line);
        setSemiTrans(line, active_polygon_flags & 0x100);
        node = node->next;
    }
}

uint32 mesh_wire_color(const FACE_MATERIAL *stream)
{
    FUNCTION_MARKER(0x8003D0EC, "SLES_008.65");
    uint32 flags = (active_polygon_flags | mesh_state.set_flags) & mesh_state.keep_flags;
    if (flags & 2)
    {
        flags = flags ^ 2 | 1;
    }
    else if (flags & 4)
        flags = flags ^ 4 | 1;
    active_polygon_flags = (uint16)flags;
    uint32 color = stream->color;
    if (flags & 0x80)
    {
        const MODEL_PLANE *normals = mesh_buffers.descriptor->planes;
        mesh_light_color(&normals[active_polygon_index].normal, color);
        return xport_gte_read_data(22);
    }
    return color;
}

uint32 mesh_draw_outline(const uint32 xy[4], uint32 color)
{
    FUNCTION_MARKER(0x8003DDB4, "SLES_008.65");
    uint32 count = scene_clip.vertex_count;
    uint32 command = active_polygon_flags & 0x100 ? 66 : 64;
    for (uint32 i = 0; i < count; ++i)
    {
        LINE_F2 *line = (LINE_F2 *)gpu_packets.cursor;
        *gpu_packets.tail = *gpu_packets.tail & 0xFF000000 | gpu_packet_link((uintptr)line);
        gpu_packets.tail = &line->tag;
        gpu_packets.cursor += sizeof(*line);
        line->p[0].xy = xy[i];
        line->p[1].xy = xy[i + 1 == count ? 0 : i + 1];
        line->rgbc.rgbc = color;
        setLineF2(line);
        setSemiTrans(line, active_polygon_flags & 0x100);
    }
    return command;
}

static uint32 link_edge_colors(MESH_EDGE *node, MESH_ATTRIBUTE **output)
{
    if (node->direction == 1)
    {
        node->end = *output;
        ++*output;
        node->start = *output;
        return 1;
    }
    node->start = *output;
    ++*output;
    node->end = *output;
    return 0;
}

uint32 mesh_prepare_attributes(const FACE_MATERIAL *stream, MESH_EDGE *first, MESH_EDGE *last, MESH_ATTRIBUTE *attributes)
{
    FUNCTION_MARKER(0x8003CC8C, "SLES_008.65");
    uint32 reverse = 0;
    uint32 corner = 0;
    uint32 flags = (active_polygon_flags | mesh_state.set_flags) & mesh_state.keep_flags;
    active_polygon_flags = (uint16)flags;
    if (flags & 1)
        return stream->color;
    uint32 base_color;
    MESH_EDGE *node = first;
    MESH_ATTRIBUTE *output = attributes;
    if (flags & 2)
    {
        polygon_texture_page = stream->page;
        base_color = stream->color;
        while (node)
        {
            reverse = node->direction == 1;
            if (reverse)
                node->end = output;
            else
                node->start = output;
            output->u = (uint8)stream->uv[corner];
            output->v = (uint8)(stream->uv[corner++] >> 8);
            ++output;
            if (reverse)
                node->start = output;
            else
                node->end = output;
            last = node;
            node = last->next;
        }
    }
    else if (flags & 4)
    {
        base_color = stream->color;
        if (mesh_state.indexed_attributes && flags & 0x80)
        {
            const SVECTOR *normals = mesh_buffers.descriptor->normals;
            while (node)
            {
                const SVECTOR *normal = &normals[stream->normals[corner++]];
                mesh_light_color(normal, base_color);
                uint32 lit = xport_gte_read_data(22);
                output->color.vx = (uint8)(lit >> 0);
                output->color.vy = (uint8)(lit >> 8);
                output->color.vz = (uint8)(lit >> 16);
                reverse = link_edge_colors(node, &output);
                last = node;
                node = last->next;
            }
        }
        else
        {
            const MODEL_PLANE *normals = mesh_buffers.descriptor->planes;
            while (node)
            {
                uint16 weight = stream->weights[corner++];
                uint32 color;
                if (active_polygon_flags & 0x80)
                {
                    const SVECTOR *normal = &normals[active_polygon_index].normal;
                    mesh_light_color(normal, base_color);
                    color = xport_gte_read_data(22);
                }
                else
                {
                    color = base_color;
                }
                uint32 product = weight * (uint8)color;
                output->color.vx = (sint32)product >> 4 & 255;
                product = weight * (uint8)(color >> 8);
                output->color.vy = (sint32)product >> 4 & 255;
                product = weight * (uint8)(color >> 16);
                output->color.vz = (sint32)product >> 4 & 255;
                reverse = link_edge_colors(node, &output);
                last = node;
                node = last->next;
            }
        }
    }
    else
        return 0;
    if (reverse)
        last->start = attributes;
    else
        last->end = attributes;
    return base_color;
}

static uint32 round_scale8(uint32 value, uint32 scale)
{
    uint32 numerator = (value << 8) + ((sint32)value > 0 ? scale >> 1 : (uint32)((sint32)(0 - scale) >> 1));
    if (!scale)
        return native_missing_value(0x80040E28, "BREAK 7 render scale division by zero");
    return (uint32)((sint32)numerator / (sint32)scale);
}

uint32 draw_indexed_model(const MODEL_DRAW *draw)
{
    FUNCTION_MARKER(0x80040E28, "SLES_008.65");
    if ((sint32)(gpu_packets.limit - gpu_packets.cursor) < 64)
        return 1;
    const SHAPE_TRANSFORM *transform = &scene_shape(draw->shape)->transform;
    MATRIX model_rotation = {0};
    MATRIX projected_model = {0};
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 column = 0; column < 3; ++column)
        {
            model_rotation.m[row][column] = transform->basis.m[column][row] >> 2;
        }
    }
    MulMatrix0(&view_rotation, &model_rotation, &projected_model);
    native_pump();
    for (uint32 column = 0; column < 3; ++column)
    {
        projected_model.m[1][column] = (sint16)-projected_model.m[1][column];
    }
    const MODEL_RESOURCE *resource = draw->model;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 value = draw->position[axis];
        uint32 scale = resource->header.scale;
        if (axis == 0)
            mesh_buffers.descriptor = resource;
        value = round_scale8(value, scale);
        if (axis == 1)
            value = 0 - value;
        projected_model.t[axis] = value;
    }
    uint32 origin[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        origin[axis] = round_scale8(transform->origin.axis[axis], resource->header.scale);
    }
    uint32 shifts = projection_fit_translation(&projected_model);
    MATRIX lighting = {0};
    MulMatrix0(&light_directions, &model_rotation, &lighting);
    native_pump();
    SetLightMatrix(&lighting);
    native_pump();
    SetGeomScreen(scene_clip.focal_length);
    if (shifts)
    {
        for (uint32 row = 0; row < 3; ++row)
        {
            for (uint32 column = 0; column < 3; ++column)
            {
                projected_model.m[row][column] >>= shifts;
            }
        }
    }
    SetRotMatrix(&projected_model);
    native_pump();
    SetTransMatrix(&projected_model);
    native_pump();
    uint32 polygon_index = draw->polygon_index;
    if (polygon_index >= resource->header.polygons)
        return native_missing_value(0x80040E28, "single polygon index");
    const MESH_FACE *face = &resource->faces[polygon_index];
    mesh_state.indexed_attributes = resource->header.normals;
    uint32 flags = face->flags;
    uint32 attributes = draw->flags;
    uint32 count = face->count;
    active_polygon_index = polygon_index;
    mesh_state.object_flags = (uint16)attributes;
    mesh_state.set_flags = (uint16)((attributes & 0x600) >> 2 | attributes & 0x6000);
    mesh_state.keep_flags = 0xFFFF;
    active_polygon_flags = (uint16)flags;
    if (count < 2 || count > 4)
        return native_missing_value(0x80040E28, "single polygon size");
    scene_clip.vertex_count = (uint16)count;
    const FACE_MATERIAL *material = &face->material;
    uint32 input[4][2], xy[4];
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 index = face->vertices[i];
        if (index >= resource->header.vertices)
            return native_missing_value(0x80040E28, "single polygon vertex");
        const SVECTOR *vertex = &resource->vertices[index];
        uint16 x = (uint16)(vertex->vx - origin[0]);
        uint16 y = (uint16)(vertex->vy - origin[1]);
        input[i][0] = x | (uint32)y << 16;
        input[i][1] = (uint16)(vertex->vz - origin[2]);
    }
    for (uint32 i = 0; i < 3; ++i)
    {
        uint32 corner = i < count ? i : 1;
        xport_gte_write_data(2 * i, input[corner][0]);
        xport_gte_write_data(2 * i + 1, input[corner][1]);
    }
    xport_gte_execute(0x280030);
    xy[0] = xport_gte_read_data(12);
    xy[1] = xport_gte_read_data(13);
    flags = xport_gte_read_flag();
    xy[2] = xport_gte_read_data(14);
    uint32 result = flags & 0x26000;
    uint32 restore_h;
    if (!result)
    {
        if (count == 4)
        {
            xport_gte_write_data(0, input[3][0]);
            xport_gte_write_data(1, input[3][1]);
            xport_gte_execute(0x180001);
            flags = xport_gte_read_flag();
            xy[3] = xport_gte_read_data(14);
        }
        uint32 *head = mesh_order_head();
        gpu_packets.tail = head;
        uint32 old_link = *head;
        uint8 *packet = gpu_packets.cursor;
        mesh_draw_indexed(xy, material, 1);
        if (!(mesh_state.object_flags & 0x3f) && gpu_packets.cursor != packet)
            hd_face(hd_polygon_pose(draw, origin, &lighting), face, flags | mesh_state.set_flags, packet, &resource->planes[polygon_index].normal);
        native_pump();
        head = gpu_packets.tail;
        restore_h = scene_clip.scaled_focal_length;
        result = *head & 0xFF000000 | old_link & 0xFFFFFF;
        *head = result;
    }
    else
        restore_h = scene_clip.scaled_focal_length;
    SetGeomScreen(restore_h);
    return result;
}

uint32 *mesh_order_head(void)
{
    if (gpu_packets.order_slot >= 8)
        native_missing_value(0x8003AA8C, "mesh ordering table slot");
    return &drawing_frame->order_table[gpu_packets.order_slot];
}

static void *link_polygon(GPU_PACKET_QUEUE *queue, uint32 size)
{
    uint32 *previous = queue->tail;
    void *packet = queue->cursor;
    queue->cursor += size;
    queue->tail = packet;
    *previous = *previous & 0xFF000000 | gpu_packet_link((uintptr)packet);
    return packet;
}

static void *link_texture(GPU_PACKET_QUEUE *queue, uint32 quad, uint32 flags, const FACE_MATERIAL *material, uint32 page, uint32 draw_mode)
{
    uint32 size = quad ? sizeof(POLY_FT4) : sizeof(POLY_FT3);
    if (!(flags & 0x200))
        return link_polygon(queue, size);
    DR_MODE *mode = link_polygon(queue, sizeof(*mode));
    PSX_RECT window = material->window;
    if (!draw_mode)
    {
        SetDrawMode(mode, 0, 1, (uint16)page, &window);
        native_pump();
        draw_mode = 0xE1000200;
    }
    else
    {
        mode->tag = 0x02000000;
        mode->code[0] = draw_mode + (uint16)page;
        mode->code[1] = mesh_texture_window(window);
    }
    void *packet = link_polygon(queue, size);
    DR_MODE *restore = link_polygon(queue, sizeof(*restore));
    restore->tag = 0x02000000;
    restore->code[0] = draw_mode;
    restore->code[1] = 0xE2000000;
    return packet;
}

static uint32 packet_corner(uint32 index, uint32 count)
{
    if (count == 4 && index >= 2)
        return 5 - index;
    return index < count ? index : 1;
}

static uint32 write_texture(void *packet, uint32 flags, uint32 count, const uint32 xy[4], const uint16 uv[4], uint32 page, uint32 color)
{
    POINT_T *points;
    if (count == 4)
    {
        POLY_FT4 *poly = packet;
        poly->rgbc.rgbc = color;
        setPolyFT4(poly);
        points = poly->p;
    }
    else
    {
        POLY_FT3 *poly = packet;
        poly->rgbc.rgbc = color;
        setPolyFT3(poly);
        points = poly->p;
    }
    for (uint32 i = 0; i < (count == 4 ? 4 : 3u); ++i)
    {
        POINT_T *point = &points[i];
        uint32 corner = packet_corner(i, count);
        point->xy.xy = xy[corner];
        point->uv.uv = uv[corner];
    }
    points[0].attr = (uint16)(page >> 16);
    points[1].attr = (uint16)page;
    setSemiTrans(packet, flags & 0x100);
    return getcode(packet);
}

static uint32 write_flat(GPU_PACKET_QUEUE *queue, uint32 flags, uint32 count, const uint32 xy[4], uint32 color)
{
    if (flags & 0x80)
        color = xport_gte_read_data(22);
    if (count == 4)
    {
        POLY_F4 *poly = link_polygon(queue, sizeof(*poly));
        poly->rgbc.rgbc = color;
        for (uint32 i = 0; i < 4; ++i)
        {
            poly->p[i].xy = xy[packet_corner(i, count)];
        }
        setPolyF4(poly);
        setSemiTrans(poly, flags & 0x100);
        return getcode(poly);
    }
    POLY_F3 *poly = link_polygon(queue, sizeof(*poly));
    poly->rgbc.rgbc = color;
    for (uint32 i = 0; i < 3; ++i)
    {
        poly->p[i].xy = xy[packet_corner(i, count)];
    }
    setPolyF3(poly);
    setSemiTrans(poly, flags & 0x100);
    return getcode(poly);
}

static POINT_C *link_shaded(GPU_PACKET_QUEUE *queue, uint32 count, const uint32 xy[4])
{
    POINT_C *points;
    if (count == 4)
    {
        POLY_G4 *poly = link_polygon(queue, sizeof(*poly));
        points = poly->p;
    }
    else
    {
        POLY_G3 *poly = link_polygon(queue, sizeof(*poly));
        points = poly->p;
    }
    for (uint32 i = 0; i < (count == 4 ? 4 : 3u); ++i)
    {
        points[i].xy.xy = xy[packet_corner(i, count)];
    }
    return points;
}

static uint32 finish_shaded(void *packet, uint32 flags, uint32 count)
{
    if (count == 4)
        setPolyG4(packet);
    else
        setPolyG3(packet);
    setSemiTrans(packet, flags & 0x100);
    return getcode(packet);
}

void mesh_draw_clipped(uint32 pose, const PROJECTED_VERTEX *vertices, MESH_EDGE *first, uint32 color, const FACE_MATERIAL *material)
{
    FUNCTION_MARKER(0x8003D20C, "SLES_008.65");
    const MODEL_PLANE *normals = mesh_buffers.descriptor->planes;
    if (mesh_state.object_flags & 0x3F)
    {
        mesh_draw_edges(first, color);
        return;
    }
    uint32 flags = active_polygon_flags;
    uint32 format;
    if (flags & 1)
        format = 1;
    else if (flags & 4)
        format = 4;
    else if (flags & 2)
        format = 2;
    else
        return;
    uint32 page = format == 2 ? polygon_texture_page : 0;
    for (uint32 cursor = 2; cursor < scene_clip.vertex_count;)
    {
        uint32 quad = cursor + 1 < scene_clip.vertex_count;
        uint32 count = quad ? 4 : 3;
        uint32 indices[4] = {0, cursor - 1, cursor, cursor + 1};
        uint32 xy[4];
        for (uint32 i = 0; i < count; ++i)
        {
            xy[i] = vertices[indices[i]].xy;
        }
        flags = active_polygon_flags;
        uint8 *packet_start = gpu_packets.cursor;
        if (format == 1)
        {
            uint32 white = quad && flags & 0x4000;
            if (!white && flags & 0x80)
                mesh_light_color(&normals[active_polygon_index].normal, color);
            write_flat(&gpu_packets, flags, count, xy, white ? 0xFFFFFF : color);
        }
        else if (format == 4)
        {
            POINT_C *points = link_shaded(&gpu_packets, count, xy);
            for (uint32 i = 0; i < count; ++i)
            {
                points[i].rgbc.rgbc = vertices[indices[packet_corner(i, count)]].rgb;
            }
            finish_shaded(gpu_packets.tail, flags, count);
        }
        else
        {
            void *packet = link_texture(&gpu_packets, quad, flags, material, page, 0);
            flags = active_polygon_flags;
            uint32 tint = 0x7F7F7F;
            if (flags & 0x80)
            {
                mesh_light_color(&normals[active_polygon_index].normal, tint);
                tint = xport_gte_read_data(22);
            }
            uint16 uv[4];
            for (uint32 i = 0; i < count; ++i)
            {
                uv[i] = vertices[indices[i]].uv;
            }
            write_texture(packet, flags, count, xy, uv, page, tint);
        }
        hd_clipped_face(pose, vertices, indices, count, (flags & ~7u) | format, page, packet_start);
        cursor += quad ? 2 : 1;
    }
}

uint32 mesh_texture_window(PSX_RECT window)
{
    /* preserve the carry from a zero-sized axis in the original additive command */
    return 0xE200001F + ((31u - ((window.h - 1) >> 3)) << 5) - ((window.w - 1) >> 3) + (((uint32)window.x >> 3) << 10) + (((uint32)window.y >> 3) << 15);
}

uint32 emit_material_face(GPU_PACKET_QUEUE *queue, const uint32 xy[4], uint32 count, uint32 flags, const FACE_MATERIAL *material, const SVECTOR *normal, const SVECTOR *vertex_normals, FACE_SOURCE source)
{
    uint32 quad = count == 4;
    int projected = source == FACE_PROJECTED;
    if (flags & 2)
    {
        uint32 page = material->page;
        void *packet = link_texture(queue, quad, flags, material, page, projected ? 0xE1000000 : 0xE1000200);
        uint32 color = 0x7F7F7F;
        if (flags & 0x80)
        {
            mesh_light_color(normal, color);
            color = xport_gte_read_data(22);
        }
        uint16 uv[4];
        for (uint32 i = 0; i < count; ++i)
        {
            uv[i] = material->uv[i];
        }
        return write_texture(packet, flags, count, xy, uv, page, color);
    }
    if (flags & 4)
    {
        if (flags & 0x80 && mesh_state.indexed_attributes)
        {
            for (uint32 i = 0; i < 3; ++i)
            {
                load_gte_vertex(i, &vertex_normals[material->normals[i]]);
            }
            xport_gte_write_data(6, material->color);
            xport_gte_execute(0x118043F);
            POINT_C *points = link_shaded(queue, count, xy);
            points[0].rgbc.rgbc = xport_gte_read_data(20);
            points[1].rgbc.rgbc = xport_gte_read_data(21);
            points[quad ? 3 : 2].rgbc.rgbc = xport_gte_read_data(22);
            if (quad)
            {
                mesh_light_color(&vertex_normals[material->normals[3]], material->color);
                points[2].rgbc.rgbc = xport_gte_read_data(22);
            }
            return finish_shaded(queue->tail, flags, count);
        }
        POINT_C *points = link_shaded(queue, count, xy);
        static const uint16 single_indices[] = {0, 1, 2, 3, 4, 5, 6, 0, 0, 0};
        uint32 corners = quad ? 4 : 3;
        uint32 color;
        if (flags & 0x80)
        {
            mesh_light_color(normal, material->color);
            points[1].rgbc.rgbc = xport_gte_read_data(22);
            if (projected)
                native_pump();
            color = points[1].rgbc.rgbc;
        }
        else if (source == FACE_SINGLE)
            color = single_indices[corners] | (uint32)single_indices[corners + 1] << 16;
        else
            color = material->color;
        for (uint32 i = 0; i < corners; ++i)
        {
            uint16 raw = source == FACE_SINGLE ? single_indices[corners + 2 + i] : material->weights[i];
            sint32 weight = projected ? (sint16)raw : raw;
            RGBC *rgb = &points[packet_corner(i, corners)].rgbc;
            rgb->r = (uint8)((weight * (uint8)color) >> 4);
            rgb->g = (uint8)((weight * (uint8)(color >> 8)) >> 4);
            rgb->b = (uint8)((weight * (uint8)(color >> 16)) >> 4);
        }
        return finish_shaded(queue->tail, flags, count);
    }
    if (!(flags & 1))
        return 4;
    uint32 white = (quad || projected) && flags & 0x4000;
    uint32 color = white ? 0xFFFFFF : material->color;
    if (!white && flags & 0x80)
        mesh_light_color(normal, color);
    return write_flat(queue, flags, count, xy, color);
}

uint32 mesh_draw_indexed(const uint32 xy[4], const FACE_MATERIAL *stream, int single_polygon)
{
    FUNCTION_MARKER(0x8003BB2C, "SLES_008.65");
    uint32 flags = (active_polygon_flags | mesh_state.set_flags) & mesh_state.keep_flags;
    const MODEL_RESOURCE *model = mesh_buffers.descriptor;
    const MODEL_PLANE *normals = model->planes;
    if (mesh_state.object_flags & 0x3F)
    {
        uint32 color = stream->color;
        if (flags & 0x80)
        {
            mesh_light_color(&normals[active_polygon_index].normal, color);
            color = xport_gte_read_data(22);
        }
        return mesh_draw_outline(xy, color);
    }
    const SVECTOR *vertex_normals = model->normals;
    return emit_material_face(&gpu_packets, xy, scene_clip.vertex_count, flags, stream, &normals[active_polygon_index].normal, vertex_normals, single_polygon ? FACE_SINGLE : FACE_INDEXED);
}

void insert_depth_node(MODEL_NODE *root, MODEL_NODE *inserted)
{
    FUNCTION_MARKER(0x80042368, "SLES_008.65");
    for (;;)
    {
        MODEL_NODE **child = root->distance < inserted->distance ? &root->farther : &root->nearer;
        if (!*child)
        {
            *child = inserted;
            return;
        }
        root = *child;
    }
}

typedef struct
{
    const MODEL_BRANCH *second_child;
    uint16 index;
} PENDING_POLYGON;

static uint32 collect_geometry_tree(const MODEL_RESOURCE *model, uint32 callbacks)
{
    const MODEL_BRANCH *node = model->tree;
    PENDING_POLYGON stack[200];
    uint32 depth = 0;
    uint32 written = 0;
    uint16 *order = mesh_buffers.sequence.order;
    uint32 limit = mesh_state.polygon_count + 3 * model->header.callbacks;
    while (node || depth)
    {
        if (node)
        {
            const MODEL_BRANCH *left = node->left, *right = node->right;
            uint16 index = node->index;
            if (node->leaf)
            {
                if (written + index > limit)
                    return native_missing_value(0x80039BD8, "polygon leaf size");
                for (uint32 i = 0; i < index; ++i)
                {
                    uint16 polygon = node->leaf[i];
                    if (polygon >= mesh_state.polygon_count)
                        return native_missing_value(0x80039BD8, "polygon leaf index");
                    order[written++] = polygon;
                }
                node = NULL;
            }
            else if (callbacks && node->callback)
            {
                if (written + 3 > limit)
                    return native_missing_value(0x80039BD8, "polygon callback size");
                order[written++] = 0xffff;
                order[written++] = index;
                order[written++] = node->argument;
                node = NULL;
            }
            else
            {
                if (depth >= 200 || index >= mesh_state.stream_count)
                    return native_missing_value(0x80039BD8, "polygon branch bounds");
                uint32 visible = mesh_buffers.sequence.visible[index];
                stack[depth++] = (PENDING_POLYGON){visible ? left : right, index};
                node = visible ? right : left;
            }
        }
        else
        {
            PENDING_POLYGON pending = stack[--depth];
            if (pending.index < mesh_state.polygon_count)
            {
                if (written >= limit)
                    return native_missing_value(0x80039BD8, "polygon order size");
                order[written++] = pending.index;
            }
            node = pending.second_child;
        }
    }
    if (written != limit)
        return native_missing_value(0x80039BD8, "incomplete polygon order");
    return 0;
}

static uint32 collect_geometry_indices(const MODEL_RESOURCE *model)
{
    FUNCTION_MARKER(0x80039E68, "SLES_008.65");
    return collect_geometry_tree(model, 0);
}

static uint32 collect_geometry_callbacks(const MODEL_RESOURCE *model)
{
    FUNCTION_MARKER(0x80039C30, "SLES_008.65");
    return collect_geometry_tree(model, 1);
}

uint32 build_geometry_order(const MODEL_RESOURCE *descriptor)
{
    FUNCTION_MARKER(0x80039BD8, "SLES_008.65");
    if (descriptor->header.callbacks)
        return collect_geometry_callbacks(descriptor);
    return collect_geometry_indices(descriptor);
}
