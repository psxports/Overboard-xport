#include "hd.h"
#include <stdlib.h>

#include "collision_slots.h"
#include "actor_slots.h"
#include "session.h"
#include "psx_gpu.h"
#include "background.h"
#include "heap_blocks.h"
#include "native_heap.h"
#include "sprite_packets.h"
#include "world_grid.h"
#include "scene_matrices.h"
#include "native_cd_toc.h"
#include "profiler.h"
#include "frame.h"
#include "texture.h"
#include "fixed_angles.h"
#include "psx.h"
#include "xport.h"
#include "native_runtime.h"
#include "actors.h"
#include "psx_spu.h"
#include "sound.h"
#include "view_clipping.h"

static uint32 interpolate_rounded_attributes(MESH_EDGE *edge, MESH_ATTRIBUTE *output)
{
    FUNCTION_MARKER(0x8002C2C4, "SLES_008.65");
    MESH_ATTRIBUTE *base;
    MESH_ATTRIBUTE *other;
    MESH_ATTRIBUTE **target;
    if (edge->changed == 1)
    {
        base = edge->start;
        other = edge->end;
        target = &edge->end;
    }
    else
    {
        base = edge->end;
        other = edge->start;
        target = &edge->start;
    }
    uint32 result;
    if (active_polygon_flags & 2)
    {
        uint32 product = (other->u - base->u) * edge->numerator;
        uint32 difference_y = other->v - base->v;
        sint32 half = edge->denominator >> 1;
        uint32 rounded = (sint32)product > 0 ? product + half : product - half;
        sint32 divisor = edge->denominator;
        if (!divisor)
            native_guest_break(0x8002C2C4, 7);
        if (divisor == -1 && rounded == 0x80000000)
            native_guest_break(0x8002C2C4, 6);
        output->u = (sint32)rounded / divisor + base->u;
        product = difference_y * edge->numerator;
        half = edge->denominator >> 1;
        rounded = (sint32)product > 0 ? product + half : product - half;
        divisor = edge->denominator;
        if (!divisor)
            native_guest_break(0x8002C2C4, 7);
        if (divisor == -1 && rounded == 0x80000000)
            native_guest_break(0x8002C2C4, 6);
        result = (sint32)rounded / divisor + base->v;
        output->v = result;
    }
    else
    {
        sint32 numerator = edge->numerator * 4096;
        sint32 divisor = edge->denominator;
        if (!divisor)
            native_guest_break(0x8002C2C4, 7);
        /* A signed 16-bit factor scaled by 4096 cannot reach INT32_MIN */
        sint32 weight = numerator / divisor;
        result = LoadAverageShort12(&base->color, &other->color, (sint32)(4096u - weight), weight, &output->color);
    }
    *target = output;
    return result;
}

typedef struct CLIP_BLOCK
{
    struct CLIP_BLOCK *previous;
    CLIP_POINT points[64];
} CLIP_BLOCK;

typedef struct
{
    CLIP_BLOCK *head;
    uint32 used;
} CLIP_STORAGE;

static CLIP_POINT *allocate_intersection(CLIP_STORAGE *storage)
{
    if (!storage->head || storage->used == 64)
    {
        CLIP_BLOCK *block = malloc(sizeof(*block));
        if (!block)
            native_missing_value(0x8003DF98, "intersection storage");
        block->previous = storage->head;
        storage->head = block;
        storage->used = 0;
    }
    return &storage->head->points[storage->used++];
}

typedef struct
{
    uint32 used, capacity, stride, ready;
} CLIP_BUDGET;

static sint32 clip_divide(uint32 numerator, uint32 denominator)
{
    if (!denominator)
        return (sint32)native_missing_value(0x8003DF98, "BREAK 7 signed division by zero");
    if (denominator == 0xFFFFFFFF && numerator == 0x80000000)
        return (sint32)native_missing_value(0x8003DF98, "BREAK 6 signed division overflow");
    return (sint32)numerator / (sint32)denominator;
}

static void transform_clip_point(const SVECTOR *input, CLIP_POINT *output)
{
    load_gte_vertex(0, input);
    xport_gte_execute(0x480012);
    uint32 x = xport_gte_read_data(25);
    uint32 y = xport_gte_read_data(26);
    output->camera[0] = (sint16)x;
    uint32 z = xport_gte_read_data(27);
    output->camera[1] = (sint16)y;
    output->camera[2] = (sint16)z;
}

static void charge_clip_slot(CLIP_BUDGET *pool)
{
    if (!pool->ready)
    {
        /* Allocate attributes on first use if the model omitted its pool flag */
        if (!pool->capacity)
            pool->capacity = 1;
        geometry_alloc_low(pool->capacity * pool->stride);
        pool->used = 0;
        pool->ready = 1;
    }
    pool->used = pool->used + 1 & 0xFFFF;
    if (pool->used == pool->capacity)
    {
        geometry_alloc_low(pool->used * pool->stride);
        pool->used = 0;
    }
}

static void interpolate_color(const SVECTOR *first, const SVECTOR *second, uint32 first_weight, uint32 second_weight, SVECTOR *output)
{
    uint32 xy = (uint16)first->vx | (uint32)(uint16)first->vy << 16;
    uint32 z = (uint16)first->vz;
    xport_gte_write_data(8, first_weight);
    xport_gte_write_data(9, xy & 0xFFFF);
    xport_gte_write_data(10, (uint32)((sint32)xy >> 16));
    xport_gte_write_data(11, z & 0xFFFF);
    xport_gte_execute(0x198003D);
    xy = (uint16)second->vx | (uint32)(uint16)second->vy << 16;
    z = (uint16)second->vz;
    xport_gte_read_data(31);
    xport_gte_write_data(8, second_weight);
    xport_gte_write_data(9, xy & 0xFFFF);
    xport_gte_write_data(10, (uint32)((sint32)xy >> 16));
    xport_gte_write_data(11, z & 0xFFFF);
    xport_gte_execute(0x1A8003E);
    uint32 x = xport_gte_read_data(9);
    uint32 y = xport_gte_read_data(10);
    z = xport_gte_read_data(11);
    output->vx = (sint16)x;
    output->vy = (sint16)y;
    output->vz = (sint16)z;
}

static MESH_ATTRIBUTE *interpolate_edge_attributes(MESH_EDGE *edge, CLIP_BUDGET *pool, MESH_ATTRIBUTE *output)
{
    charge_clip_slot(pool);
    MESH_ATTRIBUTE **destination = &edge->start;
    MESH_ATTRIBUTE *first;
    MESH_ATTRIBUTE *second;
    if (edge->changed == 1)
    {
        first = edge->start;
        second = edge->end;
        destination = &edge->end;
    }
    else
    {
        first = edge->end;
        second = edge->start;
    }
    if (active_polygon_flags & 2)
    {
        uint32 target;
        uint32 base;
        uint32 delta = clip_divide((second->u - first->u) * edge->numerator, edge->denominator);
        base = first->v;
        target = second->v;
        output->u = delta + first->u;
        delta = clip_divide((target - base) * edge->numerator, edge->denominator);
        output->v = delta + first->v;
    }
    else
    {
        uint32 fraction = clip_divide((uint32)edge->numerator << 12, edge->denominator);
        interpolate_color(&first->color, &second->color, 4096 - fraction, fraction, &output->color);
    }
    *destination = output;
    return output;
}

static void project_view_intersection(CLIP_POINT *point)
{
    if (!point->needs_projection)
        return;
    if (point->mask & 0x40)
    {
        uint32 scale = scene_clip.scaled_focal_length;
        uint16 screen_x = (uint16)clip_divide((point->camera[0] + ((uint32)model_projection.t[0])) * scale, point->camera[2] + (uint32)model_projection.t[2]);
        uint32 quotient = clip_divide((point->camera[1] + (uint32)model_projection.t[1]) * scale, point->camera[2] + (uint32)model_projection.t[2]);
        point->xy = (uint16)(screen_x + scene_clip.center_x) | (uint32)(uint16)(quotient + scene_clip.center_y) << 16;
    }
    else
    {
        xport_gte_write_data(0, (uint16)point->camera[0] | (uint32)(uint16)point->camera[1] << 16);
        xport_gte_write_data(1, (uint16)point->camera[2]);
        xport_gte_execute(0x180001);
        point->xy = xport_gte_read_data(14);
    }
    point->needs_projection = 0;
}

static uint32 close_mesh_chain(CLIP_STORAGE *storage, uint32 saved_tag, uint32 exhausted)
{
    while (storage->head)
    {
        CLIP_BLOCK *block = storage->head;
        storage->head = block->previous;
        free(block);
    }
    uint32 *head = gpu_packets.tail;
    uint32 tag = *head & 0xFF000000 | saved_tag & 0xFFFFFF;
    *head = tag;
    return exhausted ? gpu_packet_link((uintptr)head) : tag;
}

static void intersect_model_plane(MESH_EDGE *edge, CLIP_POINT *point);
static void project_object_intersection(CLIP_POINT *point);

enum
{
    MESH_EDGE_CAPACITY = 741
};

typedef struct
{
    MESH_EDGE bridges[CLIPPED_VERTEX_CAPACITY];
    MESH_ATTRIBUTE original[4], crossings[2 * CLIPPED_VERTEX_CAPACITY];
} POLYGON_CLIP;

static MESH_EDGE *clip_polygon_edges(CLIP_STORAGE *storage, POLYGON_CLIP *polygon, MESH_EDGE *first_edge, uint32 any, uint32 pending, int include_view, uint32 *previous_state, CLIP_BUDGET *points, CLIP_BUDGET *attributes)
{
    enum
    {
        bridges_per_block = 12
    };

    uint32 intersections = 0;
    scene_clip.next_plane = 1;
    MESH_EDGE *bridge = polygon->bridges;
    uint32 crossing_count = 0;
    uint32 plane_index = 0;
    while ((sint32)plane_index < (include_view ? clip_queue.view_count : 0) + clip_queue.object_count)
    {
        scene_clip.plane_index = scene_clip.next_plane - 1;
        if (clip_queue.operations[plane_index].mask & any || pending)
        {
            MESH_EDGE *link = 0;
            MESH_EDGE *edge = first_edge;
            scene_clip.vertex_count = 0;
            while (edge)
            {
                uint32 mask = clip_queue.operations[plane_index].mask;
                if (edge->both & mask)
                    *previous_state = 0;
                else if (edge->either & mask || edge->pending & mask)
                {
                    ++scene_clip.vertex_count;
                    CLIP_POINT *point;
                    MESH_ATTRIBUTE *attribute = NULL;
                    if (crossing_count >= 2 * CLIPPED_VERTEX_CAPACITY)
                    {
                        native_missing_value(0x8003D20C, "polygon bridge capacity");
                        return NULL;
                    }
                    MESH_ATTRIBUTE *crossing = &polygon->crossings[crossing_count++];
                    if (edge->pending & clip_queue.operations[plane_index].mask)
                    {
                        point = edge->changed ? edge->second : edge->first;
                        if (active_polygon_flags & 6)
                            attribute = interpolate_edge_attributes(edge, attributes, crossing);
                        point->needs_projection = 128;
                    }
                    else
                    {
                        charge_clip_slot(points);
                        point = allocate_intersection(storage);
                        point->needs_projection = 128;
                        if (edge->pending)
                            edge->pending |= 0x80;
                        const CLIP_POINT *a = edge->first;
                        const CLIP_POINT *b = edge->second;
                        if (include_view)
                        {
                            clip_queue.operations[plane_index].intersect(edge, point);
                            native_pump();
                        }
                        else
                            intersect_model_plane(edge, point);
                        // use the same directed edge fraction as the material attributes
                        float amount = edge->denominator ? (float)edge->numerator / edge->denominator : 0;
                        if (!edge->changed)
                            amount = 1 - amount;
                        for (uint32 axis = 0; axis < 3; ++axis)
                        {
                            point->local[axis] = a->local[axis] + amount * (b->local[axis] - a->local[axis]);
                        }
                        uint32 either = edge->first->mask | edge->second->mask;
                        edge->both = edge->first->mask & edge->second->mask;
                        uint32 both = edge->both;
                        any |= either;
                        edge->either = either;
                        if (both != either)
                            edge->pending |= 0x80;
                        if (active_polygon_flags & 6)
                            attribute = interpolate_edge_attributes(edge, attributes, crossing);
                    }
                    ++intersections;
                    if ((intersections & 0xFFFF) > bridges_per_block * 2)
                    {
                        geometry_alloc_low(bridges_per_block * 44);
                        intersections = 1;
                    }
                    if (intersections & 1)
                    {
                        if (link)
                            link->next = edge;
                        else
                            first_edge = edge;
                        bridge->first = point;
                        if (active_polygon_flags & 6)
                            bridge->start = attribute;
                        link = edge;
                    }
                    else
                    {
                        bridge->second = point;
                        if (active_polygon_flags & 6)
                            bridge->end = attribute;
                        if (*previous_state && *previous_state != 2)
                        {
                            if (link)
                                link->next = edge;
                            else
                                first_edge = edge;
                            MESH_EDGE *next = edge->next;
                            link = bridge;
                            bridge->next = next;
                            edge->next = link;
                            edge = link;
                        }
                        else
                        {
                            if (link)
                                link->next = bridge;
                            else
                                first_edge = bridge;
                            link = edge;
                            bridge->next = edge;
                        }
                        CLIP_POINT *first = bridge->first;
                        CLIP_POINT *second = bridge->second;
                        ++scene_clip.vertex_count;
                        uint32 first_flags = first->mask;
                        uint32 second_flags = second->mask;
                        bridge->pending = 0;
                        bridge->changed = 0;
                        bridge->both = first_flags & second_flags;
                        bridge->either = first_flags | second_flags;
                        ++bridge;
                    }
                    *previous_state = 2;
                }
                else
                {
                    *previous_state = 1;
                    ++scene_clip.vertex_count;
                    if (link)
                        link->next = edge;
                    else
                        first_edge = edge;
                    link = edge;
                }
                edge = edge->next;
            }
            if (link)
                link->next = 0;
            else
                first_edge = 0;
        }
        ++plane_index;
        ++scene_clip.next_plane;
    }
    return first_edge;
}

static void project_polygon_edges(PROJECTED_VERTEX *vertices, MESH_EDGE *first_edge, void (*project)(CLIP_POINT *))
{
    uint32 count = 0;
    if (!first_edge)
    {
        if (scene_clip.vertex_count >= 3 && !(mesh_state.object_flags & 0x3F))
            native_missing_value(0x8003D20C, "missing polygon edges");
        return;
    }
    MESH_EDGE *edge = first_edge;
    CLIP_POINT *previous_second = edge->second;
    CLIP_POINT *previous_first = edge->first;
    while (edge)
    {
        CLIP_POINT *first = edge->first;
        project(first);
        CLIP_POINT *second = edge->second;
        project(second);
        uint32 selected = 0;
        if (first == previous_second)
            selected = second != first ? 2 : 1;
        else if (second == previous_second || first == previous_first)
            selected = 1;
        else if (second == previous_first)
            selected = 2;
        if (selected)
        {
            CLIP_POINT *point = selected == 1 ? first : second;
            if (count >= CLIPPED_VERTEX_CAPACITY)
            {
                native_missing_value(0x8003D20C, "clipped polygon capacity");
                return;
            }
            PROJECTED_VERTEX *vertex = &vertices[count++];
            vertex->xy = point->xy;
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                vertex->local[axis] = point->local[axis];
            }
            if (active_polygon_flags & 6)
            {
                const MESH_ATTRIBUTE *attribute = selected == 1 ? edge->start : edge->end;
                if (active_polygon_flags & 2)
                    vertex->uv = (uint16)((uint8)attribute->u | (uint8)attribute->v << 8);
                else
                    vertex->rgb = (uint8)attribute->color.vx | (uint8)attribute->color.vy << 8 | (uint8)attribute->color.vz << 16;
            }
            previous_second = point;
            previous_first = selected == 1 ? second : first;
        }
        edge = edge->next;
    }
    if (!(mesh_state.object_flags & 0x3F) && scene_clip.vertex_count >= 3 && (count < scene_clip.vertex_count || (active_polygon_flags & 7) == 6))
        native_missing_value(0x8003D20C, "incomplete polygon projection");
}

static void draw_visible_face(const MESH_FACE *face, uint32 pose)
{
    uint32 xy[4];
    for (uint32 i = 0; i < face->count; ++i)
    {
        xy[i] = mesh_buffers.sequence.points[face->vertices[i]].xy;
    }
    uint8 *packet = gpu_packets.cursor;
    mesh_draw_indexed(xy, &face->material, 0);
    if (!(mesh_state.object_flags & 0x3f) && gpu_packets.cursor != packet)
        hd_face(pose, face, (active_polygon_flags | mesh_state.set_flags) & mesh_state.keep_flags, packet, &mesh_buffers.descriptor->planes[active_polygon_index].normal);
}

uint32 mesh_draw_view_clipped(const MODEL_RESOURCE *object, const MODEL_DRAW *draw)
{
    FUNCTION_MARKER(0x8003DF98, "SLES_008.65");
    uint32 pose = hd_pose(draw);
    for (uint32 i = 0; i < mesh_state.vertex_count; ++i)
    {
        const SVECTOR *v = &mesh_buffers.sequence.vertices[i];
        float *local = mesh_buffers.sequence.points[i].local;
        local[0] = v->vx;
        local[1] = v->vy;
        local[2] = v->vz;
    }
    CLIP_STORAGE storage = {0};
    uint32 previous_state = 0;
    if (!scene_clip.nesting)
        gpu_packets.tail = mesh_order_head();
    uint32 saved_tag = *gpu_packets.tail;
    if (clip_queue.object_count)
    {
        const SVECTOR *input = mesh_buffers.sequence.vertices;
        SetRotMatrix(&model_projection);
        SetTransMatrix(&scene_identity);
        uint32 count = mesh_state.vertex_count;
        CLIP_POINT *output = mesh_buffers.sequence.points;
        for (uint32 index = 0; index < count; ++index)
        {
            transform_clip_point(input, output);
            ++input;
            output->status |= 0x8000;
            ++output;
        }
        classify_view_points(mesh_buffers.sequence.points, mesh_state.vertex_count);
        classify_object_planes(mesh_buffers.sequence.points, mesh_state.vertex_count);
    }
    MESH_EDGE edges[MESH_EDGE_CAPACITY];
    POLYGON_CLIP polygon;
    uint32 count = mesh_state.edge_count;
    if (count > MESH_EDGE_CAPACITY)
        return native_missing_value(0x800352B4, "model edge capacity");
    for (uint32 index = 0; index < count; ++index)
    {
        edges[index].pending = 128;
    }
    uint32 capacity = mesh_state.vertex_count >> 1;
    CLIP_BUDGET points = {0, capacity, 24, 1};
    CLIP_BUDGET attributes = {0, capacity, 16, 0};
    geometry_alloc_low(capacity * 24);
    if (object->header.edge_flags & 1)
    {
        attributes.capacity = capacity;
        geometry_alloc_low(capacity * 16);
        attributes.ready = 1;
    }
    const uint16 *order = mesh_buffers.sequence.order;
    uint32 remaining = mesh_state.polygon_count + mesh_buffers.descriptor->header.callbacks;
    while (remaining)
    {
        --remaining;
        uint32 identifier = order[0];
        if (identifier == 0xFFFF)
        {
            SAVED_RENDER_STATE parent;
            uint32 saved = render_save_state(&parent);
            uint32 low = order[1];
            uint32 shape = draw->shape;
            ++scene_clip.nesting;
            draw_shape_children(shape, ((uint32)order[2] << 16) + low, draw->flags);
            native_pump();
            --scene_clip.nesting;
            render_restore_state(saved, &parent);
            order += 3;
            if ((sint32)(gpu_packets.limit - gpu_packets.cursor) < (sint32)(remaining << 6))
                return close_mesh_chain(&storage, saved_tag, 1);
            continue;
        }
        active_polygon_index = identifier;
        MESH_FACE face;
        ++order;
        if (!load_visible_face(identifier, &face))
            continue;
        uint32 planes = clip_queue.object_count;
        active_polygon_flags = face.flags;
        count = face.count;
        scene_clip.vertex_count = count;
        uint32 all = 0xFFFFFFFF;
        uint32 any = 0;
        CLIP_POINT *vertices = mesh_buffers.sequence.points;
        const FACE_MATERIAL *material = &face.material;
        if (!planes)
        {
            sint32 max_x = 0, min_x = 0, max_y = 0, min_y = 0;
            for (uint32 index = 0; index < count; ++index)
            {
                uint32 id = face.vertices[index];
                CLIP_POINT *vertex = &vertices[id];
                uint32 code = (sint32)(sint16)vertex->status;
                sint32 x = (sint16)vertex->xy;
                all &= code;
                any |= code;
                sint32 y = (sint16)(vertex->xy >> 16);
                if (max_x < x)
                    max_x = x;
                if (max_y < y)
                    max_y = y;
                if (x < min_x)
                    min_x = x;
                if (y < min_y)
                    min_y = y;
            }
            if (all & 0xFFF)
                continue;
            if (!any || max_x - min_x < 1023 && max_y - min_y < 500 && !(any & 0x7000))
            {
                count = scene_clip.vertex_count;
                draw_visible_face(&face, pose);
                continue;
            }
        }
        else
        {
            for (uint32 index = 0; index < count; ++index)
            {
                uint32 code = vertices[face.vertices[index]].mask;
                all &= code;
                any |= code;
            }
            if (all & 0xFFFFFFBF)
                continue;
            if (!any)
            {
                count = scene_clip.vertex_count;
                draw_visible_face(&face, pose);
                continue;
            }
        }
        all = 0xFFFFFFFF;
        uint32 pending = 0;
        SetRotMatrix(&model_projection);
        SetTransMatrix(&scene_identity);
        any = 0;
        count = scene_clip.vertex_count;
        if (!count || count > 4)
            return native_missing_value(0x800352B4, "polygon edge count");
        MESH_EDGE *first_edge = NULL;
        MESH_EDGE *tail = 0;
        vertices = mesh_buffers.sequence.points;
        const SVECTOR *original_vertices = mesh_buffers.sequence.vertices;
        for (uint32 index = 0; index < count; ++index)
        {
            uint32 edge_index = face.edges[index];
            uint32 reverse = (edge_index & 0x4000) != 0;
            if (reverse)
                edge_index &= 0x3FFF;
            if (edge_index >= mesh_state.edge_count)
                return native_missing_value(0x800352B4, "polygon edge index");
            MESH_EDGE *edge_cursor = &edges[edge_index];
            edge_cursor->direction = reverse ? 1 : 2;
            if (edge_cursor->pending & 0x80)
            {
                uint32 first = object->edges[edge_index][0];
                uint32 second = object->edges[edge_index][1];
                if (first >= mesh_state.vertex_count || second >= mesh_state.vertex_count)
                    return native_missing_value(0x800352B4, "edge endpoint index");
                edge_cursor->first = &vertices[first];
                edge_cursor->second = &vertices[second];
                CLIP_POINT *point = edge_cursor->first;
                if ((sint16)point->status >= 0)
                {
                    transform_clip_point(original_vertices + first, point);
                    classify_view_point(point);
                    point->status |= 0x8000;
                }
                point = edge_cursor->second;
                if ((sint16)point->status >= 0)
                {
                    transform_clip_point(original_vertices + second, point);
                    classify_view_point(point);
                    point->status |= 0x8000;
                }
                uint32 first_flags = edge_cursor->first->mask;
                uint32 second_flags = edge_cursor->second->mask;
                edge_cursor->pending = 0;
                edge_cursor->changed = 0;
                edge_cursor->both = first_flags & second_flags;
                edge_cursor->either = first_flags | second_flags;
            }
            uint32 both = edge_cursor->both;
            uint32 either = edge_cursor->either;
            uint32 extra = edge_cursor->pending;
            if (tail)
                tail->next = edge_cursor;
            else
                first_edge = edge_cursor;
            tail = edge_cursor;
            all &= both;
            any |= either;
            pending += extra;
        }
        if (all & 0xFFFFFFBF)
            continue;
        uint32 wire = mesh_state.object_flags & 0x3F;
        tail->next = NULL;
        uint32 color = wire ? mesh_wire_color(material) : mesh_prepare_attributes(material, first_edge, tail, polygon.original);
        if (any & 0xFFFFFFBF || pending)
            first_edge = clip_polygon_edges(&storage, &polygon, first_edge, any, pending, 1, &previous_state, &points, &attributes);
        SetRotMatrix(&scene_identity);
        SetTransMatrix(&model_projection);
        PROJECTED_VERTEX projected[CLIPPED_VERTEX_CAPACITY];
        project_polygon_edges(projected, first_edge, project_view_intersection);
        if ((sint32)(gpu_packets.limit - gpu_packets.cursor) < (sint32)(scene_clip.vertex_count << 6))
            return close_mesh_chain(&storage, saved_tag, 1);
        mesh_draw_clipped(pose, projected, first_edge, color, material);
        if ((sint32)(gpu_packets.limit - gpu_packets.cursor) < (sint32)(remaining << 6))
            return close_mesh_chain(&storage, saved_tag, 1);
    }
    return close_mesh_chain(&storage, saved_tag, 0);
}

static void intersect_model_plane(MESH_EDGE *edge, CLIP_POINT *point)
{
    uint32 bit = (uint32)1 << (scene_clip.plane_index + 8 & 31);
    CLIP_POINT *outside = edge->second;
    edge->pending |= bit;
    CLIP_POINT *inside;
    CLIP_POINT **destination;
    if (outside->mask & bit)
    {
        destination = &edge->second;
        inside = edge->first;
        edge->changed = 1;
    }
    else
    {
        inside = outside;
        outside = edge->first;
        destination = &edge->first;
        edge->changed = 0;
    }
    const OBJECT_PLANE *plane = &clip_queue.planes[scene_clip.plane_index];
    uint32 inside_distance = object_plane_projection(plane, inside);
    uint32 outside_distance = object_plane_projection(plane, outside);
    uint32 inverted = plane->inverse;
    uint32 denominator;
    if (inverted)
    {
        inside_distance = 0 - inside_distance;
        outside_distance = 0 - outside_distance;
        edge->numerator = (sint16)(plane->distance - outside_distance);
        denominator = inside_distance - outside_distance;
    }
    else
    {
        edge->numerator = (sint16)(plane->distance - inside_distance);
        denominator = outside_distance - inside_distance;
    }
    uint32 fraction = clip_divide((uint32)edge->numerator << 12, (uint32)(sint32)(sint16)denominator);
    edge->denominator = (sint16)denominator;
    CLIP_POINT *base = inverted ? outside : inside;
    CLIP_POINT *target = inverted ? inside : outside;
    uint32 delta_x = (uint16)((uint16)target->camera[0] - (uint16)base->camera[0]);
    uint32 delta_y = (uint16)((uint16)target->camera[1] - (uint16)base->camera[1]);
    uint32 delta_z = (uint16)((uint16)target->camera[2] - (uint16)base->camera[2]);
    xport_gte_write_control(0, (uint16)fraction);
    xport_gte_write_control(1, 0);
    xport_gte_write_control(2, (uint16)fraction);
    xport_gte_write_control(3, 0);
    xport_gte_write_control(4, (uint16)fraction);
    xport_gte_write_data(0, delta_x | delta_y << 16);
    /* The original temporary vector's upper padding half is unused by GTE */
    xport_gte_write_data(1, delta_z);
    xport_gte_execute(0x486012);
    uint32 amount_x = xport_gte_read_data(25);
    uint32 amount_y = xport_gte_read_data(26);
    uint32 amount_z = xport_gte_read_data(27);
    point->camera[0] = (sint16)((uint16)base->camera[0] + amount_x);
    point->camera[1] = (sint16)((uint16)base->camera[1] + amount_y);
    point->camera[2] = (sint16)((uint16)base->camera[2] + amount_z);
    if (inverted)
    {
        uint32 distance = plane->distance;
        edge->denominator = (sint16)(outside_distance - inside_distance);
        edge->numerator = (sint16)(distance - inside_distance);
    }
    *destination = point;
    uint32 index = scene_clip.next_plane;
    plane = clip_queue.planes + index;
    point->mask = 0;
    while ((sint32)index < clip_queue.object_count)
    {
        uint32 distance = object_plane_projection(plane, point);
        if (plane->inverse)
            distance = 0 - distance;
        if (plane->distance < (sint32)distance)
            point->mask |= (uint32)1 << (index + 8 & 31);
        ++index;
        ++plane;
    }
}

static void project_object_intersection(CLIP_POINT *point)
{
    if (!point->needs_projection)
        return;
    xport_gte_write_data(0, (uint16)point->camera[0] | (uint32)(uint16)point->camera[1] << 16);
    xport_gte_write_data(1, (uint16)point->camera[2]);
    xport_gte_execute(0x180001);
    point->xy = xport_gte_read_data(14);
    point->needs_projection = 0;
}

uint32 mesh_draw_object_clipped(const MODEL_RESOURCE *object, const MODEL_DRAW *draw)
{
    FUNCTION_MARKER(0x8003F528, "SLES_008.65");
    uint32 pose = hd_pose(draw);
    for (uint32 i = 0; i < mesh_state.vertex_count; ++i)
    {
        const SVECTOR *v = &mesh_buffers.sequence.vertices[i];
        float *local = mesh_buffers.sequence.points[i].local;
        local[0] = v->vx;
        local[1] = v->vy;
        local[2] = v->vz;
    }
    CLIP_STORAGE storage = {0};
    uint32 previous_state = 0;
    if (!scene_clip.nesting)
        gpu_packets.tail = mesh_order_head();
    uint32 saved_tag = *gpu_packets.tail;
    SetRotMatrix(&model_projection);
    SetTransMatrix(&scene_identity);
    const SVECTOR *input = mesh_buffers.sequence.vertices;
    uint32 vertex_count = mesh_state.vertex_count;
    CLIP_POINT *transformed = mesh_buffers.sequence.points;
    for (uint32 index = 0; index < vertex_count; ++index)
    {
        transform_clip_point(input, transformed);
        ++input;
        uint32 cached = transformed->status;
        transformed->mask = 0;
        transformed->status = cached | 0x8000;
        ++transformed;
    }
    classify_object_planes(mesh_buffers.sequence.points, mesh_state.vertex_count);
    MESH_EDGE edges[MESH_EDGE_CAPACITY];
    POLYGON_CLIP polygon;
    uint32 count = mesh_state.edge_count;
    if (count > MESH_EDGE_CAPACITY)
        return native_missing_value(0x800352B4, "model edge capacity");
    for (uint32 index = 0; index < count; ++index)
    {
        edges[index].pending = 128;
    }
    uint32 capacity = mesh_state.vertex_count >> 1;
    CLIP_BUDGET points = {0, capacity, 24, 1};
    CLIP_BUDGET attributes = {0, capacity, 16, 0};
    geometry_alloc_low(capacity * 24);
    if (object->header.edge_flags & 1)
    {
        attributes.capacity = capacity;
        geometry_alloc_low(capacity * 16);
        attributes.ready = 1;
    }
    const uint16 *order = mesh_buffers.sequence.order;
    SetTransMatrix(&model_projection);
    uint32 remaining = mesh_state.polygon_count + mesh_buffers.descriptor->header.callbacks;
    while (remaining)
    {
        --remaining;
        uint32 identifier = order[0];
        if (identifier == 0xFFFF)
        {
            SAVED_RENDER_STATE parent;
            uint32 saved = render_save_state(&parent);
            uint32 low = order[1];
            uint32 shape = draw->shape;
            ++scene_clip.nesting;
            draw_shape_children(shape, ((uint32)order[2] << 16) + low, draw->flags);
            native_pump();
            --scene_clip.nesting;
            render_restore_state(saved, &parent);
            order += 3;
            if ((sint32)(gpu_packets.limit - gpu_packets.cursor) < (sint32)(remaining << 6))
                return close_mesh_chain(&storage, saved_tag, 1);
            continue;
        }
        active_polygon_index = identifier;
        MESH_FACE face;
        ++order;
        if (!load_visible_face(identifier, &face))
            continue;
        active_polygon_flags = face.flags;
        count = face.count;
        scene_clip.vertex_count = count;
        uint32 all = 0xFFFFFFFF;
        uint32 any = 0;
        CLIP_POINT *vertices = mesh_buffers.sequence.points;
        const FACE_MATERIAL *material = &face.material;
        for (uint32 index = 0; index < count; ++index)
        {
            uint32 code = vertices[face.vertices[index]].mask;
            all &= code;
            any |= code;
        }
        if (all)
            continue;
        if (!any)
        {
            count = scene_clip.vertex_count;
            draw_visible_face(&face, pose);
            continue;
        }
        all = 0xFFFFFFFF;
        uint32 pending = 0;
        any = 0;
        count = scene_clip.vertex_count;
        if (!count || count > 4)
            return native_missing_value(0x800352B4, "polygon edge count");
        MESH_EDGE *first_edge = NULL;
        MESH_EDGE *tail = 0;
        vertices = mesh_buffers.sequence.points;
        for (uint32 index = 0; index < count; ++index)
        {
            uint32 edge_index = face.edges[index];
            uint32 reverse = (edge_index & 0x4000) != 0;
            if (reverse)
                edge_index &= 0x3FFF;
            if (edge_index >= mesh_state.edge_count)
                return native_missing_value(0x800352B4, "polygon edge index");
            MESH_EDGE *edge_cursor = &edges[edge_index];
            edge_cursor->direction = reverse ? 1 : 2;
            if (edge_cursor->pending & 0x80)
            {
                uint32 first = object->edges[edge_index][0];
                uint32 second = object->edges[edge_index][1];
                if (first >= mesh_state.vertex_count || second >= mesh_state.vertex_count)
                    return native_missing_value(0x800352B4, "edge endpoint index");
                edge_cursor->first = &vertices[first];
                edge_cursor->second = &vertices[second];
                uint32 first_flags = edge_cursor->first->mask;
                uint32 second_flags = edge_cursor->second->mask;
                edge_cursor->pending = 0;
                edge_cursor->changed = 0;
                edge_cursor->both = first_flags & second_flags;
                edge_cursor->either = first_flags | second_flags;
            }
            uint32 both = edge_cursor->both;
            uint32 either = edge_cursor->either;
            uint32 extra = edge_cursor->pending;
            if (tail)
                tail->next = edge_cursor;
            else
                first_edge = edge_cursor;
            tail = edge_cursor;
            all &= both;
            any |= either;
            pending += extra;
        }
        if (all)
            continue;
        uint32 wire = mesh_state.object_flags & 0x3F;
        tail->next = NULL;
        uint32 color = wire ? mesh_wire_color(material) : mesh_prepare_attributes(material, first_edge, tail, polygon.original);
        first_edge = clip_polygon_edges(&storage, &polygon, first_edge, any, pending, 0, &previous_state, &points, &attributes);
        SetRotMatrix(&scene_identity);
        PROJECTED_VERTEX projected[CLIPPED_VERTEX_CAPACITY];
        project_polygon_edges(projected, first_edge, project_object_intersection);
        if ((sint32)(gpu_packets.limit - gpu_packets.cursor) < (sint32)(scene_clip.vertex_count << 6))
            return close_mesh_chain(&storage, saved_tag, 1);
        mesh_draw_clipped(pose, projected, first_edge, color, material);
        if ((sint32)(gpu_packets.limit - gpu_packets.cursor) < (sint32)(remaining << 6))
            return close_mesh_chain(&storage, saved_tag, 1);
    }
    return close_mesh_chain(&storage, saved_tag, 0);
}
