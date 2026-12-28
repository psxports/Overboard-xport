#include <stdlib.h>
#include <stdio.h>

#include "view_clipping.h"
#include "collision_slots.h"
#include "weapons.h"
#include "heap_blocks.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "psx.h"
#include "actor_slots.h"
#include "frame.h"
#include "world_grid.h"
#include "session.h"
#include "fixed_angles.h"
#include "actors.h"
#include "native_runtime.h"
#include "background.h"
#include "native_heap.h"
#include "sound.h"
#include "navigation.h"
#include "native_cd_toc.h"
#include "profiler.h"
#include "controls.h"
#include "boss_behavior.h"
#include "game_clock.h"
#include "results.h"
#include "native_card.h"
#include "actor_lifecycle.h"

uint32 classify_view_points(CLIP_POINT *vertices, uint32 count)
{
    FUNCTION_MARKER(0x8002C4AC, "SLES_008.65");
    uint32 remaining = count - 1;
    count &= 0xFFFF;
    uint32 top = scene_clip.positive_y;
    uint32 bottom = scene_clip.negative_y;
    uint32 right = scene_clip.right;
    uint32 left = scene_clip.left;
    uint32 far = scene_clip.far_distance;
    uint32 middle = scene_clip.near_distance;
    uint32 near = scene_clip.projection_distance;
    if (count == 0)
        return right << 16;
    right = (uint32)(sint16)right;
    left = (uint32)(sint16)left;
    top = (uint32)(sint16)top;
    bottom = (uint32)(sint16)bottom;
    near = 0 - (uint32)(sint16)near;
    middle = 0 - (uint32)(sint16)middle;
    CLIP_POINT *output = vertices;
    do
    {
        uint32 z = output->camera[2];
        uint32 code = (sint32)z < (sint32)((uint32)output->camera[0] - right);
        if ((sint32)z < (sint32)(0 - ((uint32)output->camera[0] + left)))
            code |= 2;
        uint32 y = output->camera[1];
        if ((sint32)z < (sint32)(y - top))
            code |= 4;
        if ((sint32)z < (sint32)(0 - (y + bottom)))
            code |= 8;
        if ((sint32)z < (sint32)near)
        {
            code |= 0x40;
            if ((sint32)z < (sint32)middle)
                code |= 0x20;
        }
        else if ((sint16)far < (sint32)z)
            code |= 0x10;
        output->mask = code & 0xFFFF;
        ++output;
        uint32 result = remaining & 0xFFFF;
        --remaining;
        if (result == 0)
            return 0;
    } while (1);
}

uint32 classify_object_sphere(SCENE_POSITION *position, const MODEL_RESOURCE *resource)
{
    FUNCTION_MARKER(0x8003A430, "SLES_008.65");
    SVECTOR input;
    input.vx = (sint16)((sint32)(position->x - scene_camera.position.x) >> 4);
    input.vy = (sint16)((sint32)(position->y - scene_camera.position.y) >> 4);
    input.vz = (sint16)((sint32)(position->z - scene_camera.position.z) >> 4);
    input.pad = 0;
    VECTOR output;
    ApplyMatrix(&terrain_rotation, &input, &output);
    uint32 radius = resource->header.scale;
    radius = (sint32)((uint32)resource->header.radius * radius) >> 8;
    uint32 z = (uint32)output.vz << 4;
    if ((sint32)z < (sint32)(0 - radius))
        return 1;
    uint32 margin = (uint32)((sint32)(11585u * ((sint16)radius)) >> 14) << 1;
    uint32 coordinate = (uint32)output.vx << 4;
    if ((sint32)z < (sint32)(coordinate - margin) || (sint32)z < (sint32)(0 - (coordinate + margin)))
        return 1;
    coordinate = (uint32)output.vy << 4;
    if ((sint32)z < (sint32)(coordinate - margin))
        return 1;
    return (uint32)((sint32)z < (sint32)(0 - (coordinate + margin)));
}

static uint32 classify_remaining_planes(CLIP_POINT *object)
{
    FUNCTION_MARKER(0x80033074, "SLES_008.65");
    uint32 index = scene_clip.next_plane;
    while (index < clip_queue.object_count)
    {
        const OBJECT_PLANE *plane = &clip_queue.planes[index];
        uint32 projection = object_plane_projection(plane, object);
        if (plane->inverse)
            projection = 0 - projection;
        if (plane->distance < (sint32)projection)
            object->mask |= 1u << (index + 8);
        ++index;
    }
    return 0;
}

uint32 classify_view_point(CLIP_POINT *object)
{
    FUNCTION_MARKER(0x8002C5DC, "SLES_008.65");
    sint32 x = object->camera[0];
    sint32 right = (sint16)scene_clip.right;
    sint32 z = object->camera[2];
    object->mask = 0;
    if (z < x - right)
        object->mask = 1;
    if (object->camera[2] < -(object->camera[0] + ((sint16)scene_clip.left)))
        object->mask |= 2;
    if (object->camera[2] < object->camera[1] - ((sint16)scene_clip.positive_y))
        object->mask |= 4;
    if (object->camera[2] < -(object->camera[1] + ((sint16)scene_clip.negative_y)))
        object->mask |= 8;
    if (((sint16)scene_clip.far_distance) < object->camera[2])
        object->mask |= 16;
    sint32 result = -(sint16)scene_clip.projection_distance;
    if (object->camera[2] < result)
    {
        uint32 flags = object->mask;
        object->mask = flags | 0x40;
        result = flags | 0x60;
        if (object->camera[2] < -((sint16)scene_clip.near_distance))
            object->mask = result;
    }
    return result;
}

void project_object_points(const MODEL_RESOURCE *geometry)
{
    FUNCTION_MARKER(0x80037F0C, "SLES_008.65");
    CLIP_POINT *points = mesh_buffers.sequence.points;
    uint32 count = geometry->header.vertices;
    if (count > MESH_VERTEX_CAPACITY)
    {
        native_missing_value(0x80037F0C, "object vertex count");
        return;
    }
    const SVECTOR *input = mesh_buffers.sequence.vertices;
    uint32 i = 0;
    while (count - i >= 3)
    {
        for (uint32 slot = 0; slot < 3; ++slot)
        {
            load_gte_vertex(slot, input + slot);
        }
        xport_gte_execute(0x280030);
        for (uint32 slot = 0; slot < 3; ++slot)
        {
            points[i].xy = xport_gte_read_data(12 + slot);
            points[i].needs_projection = 0;
            points[i].status = 0;
            ++i;
        }
        input += 3;
    }
    while (i < count)
    {
        load_gte_vertex(0, input);
        xport_gte_execute(0x180001);
        points[i].xy = xport_gte_read_data(14);
        points[i].needs_projection = 0;
        points[i].status = 0;
        ++i;
        ++input;
    }
}

static sint32 view_divide(uint32 owner, sint32 value, sint32 divisor)
{
    if (!divisor)
        return (sint32)native_missing_value(owner, "BREAK 7 signed division by zero");
    if (divisor == -1 && value == (sint32)0x80000000)
        return (sint32)native_missing_value(owner, "BREAK 6 signed division overflow");
    return value / divisor;
}

static uint32 intersect_depth_plane(MESH_EDGE *object, CLIP_POINT *output, uint32 near_plane, uint32 owner)
{
    uint32 bit = near_plane ? 0x20 : 0x10;
    CLIP_POINT *second = object->second;
    object->pending |= bit;
    CLIP_POINT *first;
    CLIP_POINT **link;
    if (second->mask & bit)
    {
        first = object->first;
        link = &object->second;
        object->changed = 1;
    }
    else
    {
        first = second;
        link = &object->first;
        object->changed = 0;
        second = object->first;
    }
    uint32 plane = near_plane ? scene_clip.near_distance : scene_clip.far_distance;
    uint32 first_z = (uint16)first->camera[2];
    if (near_plane)
        plane = 0 - plane;
    object->numerator = (sint16)(plane - first_z);
    uint32 difference = ((uint16)second->camera[2]) - ((uint16)first->camera[2]);
    object->denominator = (sint16)difference;
    sint32 first_x = first->camera[0];
    sint32 quotient = view_divide(owner, (sint32)((uint32)(second->camera[0] - first_x) * (uint32)(sint32)object->numerator), (sint16)difference);
    sint32 first_y = first->camera[1];
    sint32 second_y = second->camera[1];
    output->camera[0] = (sint16)((uint32)first_x + (uint32)quotient);
    quotient = view_divide(owner, (sint32)((uint32)(second_y - first_y) * (uint32)(sint32)object->numerator), object->denominator);
    first_y = (uint16)first->camera[1];
    output->camera[2] = (sint16)plane;
    output->camera[1] = (sint16)((uint32)first_y + (uint32)quotient);
    *link = output;
    return classify_view_point(output);
}

static uint32 clip_far_depth(MESH_EDGE *object, CLIP_POINT *output)
{
    FUNCTION_MARKER(0x8002C018, "SLES_008.65");
    return intersect_depth_plane(object, output, 0, 0x8002C018);
}

static uint32 clip_near_depth(MESH_EDGE *object, CLIP_POINT *output)
{
    FUNCTION_MARKER(0x8002C16C, "SLES_008.65");
    return intersect_depth_plane(object, output, 1, 0x8002C16C);
}

static uint32 intersect_side_plane(MESH_EDGE *object, CLIP_POINT *output, uint32 bit, uint32 axis, const uint16 *threshold, uint32 positive, uint32 owner)
{
    CLIP_POINT *second = object->second;
    object->pending |= bit;
    CLIP_POINT *first;
    CLIP_POINT **link;
    if (second->mask & bit)
    {
        first = object->first;
        link = &object->second;
        object->changed = 1;
    }
    else
    {
        first = second;
        link = &object->first;
        object->changed = 0;
        second = object->first;
    }
    uint32 coordinate = (uint16)first->camera[axis];
    uint32 plane = *threshold;
    uint32 shift = positive ? plane : 0 - plane;
    first->camera[axis] = (sint16)(coordinate + shift);
    second->camera[axis] = (sint16)((uint16)second->camera[axis] + shift);
    uint32 depth = (uint16)first->camera[2];
    coordinate = (uint16)first->camera[axis];
    uint32 distance = positive ? depth + coordinate : depth - coordinate;
    object->numerator = (sint16)distance;
    uint32 second_axis = second->camera[axis];
    uint32 divisor = distance + (positive ? 0 - second_axis - (uint32)second->camera[2] : second_axis - (uint32)second->camera[2]);
    object->denominator = (sint16)divisor;
    sint32 first_x = first->camera[0];
    sint32 quotient = view_divide(owner, ((sint32)((uint32)(second->camera[0] - first_x) * (uint32)(sint32)object->numerator)), (sint16)divisor);
    sint32 first_y = first->camera[1];
    sint32 second_y = second->camera[1];
    output->camera[0] = (sint16)((uint32)first_x + (uint32)quotient);
    quotient = view_divide(owner, ((sint32)((uint32)(second_y - first_y) * (uint32)(sint32)object->numerator)), object->denominator);
    if (axis == 1)
    {
        uint32 y = (uint16)first->camera[1] + (uint32)quotient;
        output->camera[1] = (sint16)y;
        output->camera[2] = (sint16)(positive ? 0 - y : y);
        output->camera[1] = (sint16)((uint32)((uint16)output->camera[1]) - shift);
    }
    else if (!positive)
    {
        uint32 y = (uint16)first->camera[1];
        output->camera[2] = (sint16)((uint32)((uint16)output->camera[0]));
        output->camera[0] = (sint16)((uint32)((uint16)output->camera[0]) + plane);
        output->camera[1] = (sint16)(y + quotient);
    }
    else
    {
        uint32 y = (uint16)first->camera[1];
        uint32 x_depth = (uint16)output->camera[0];
        output->camera[0] = (sint16)((uint32)((uint16)output->camera[0]) - plane);
        output->camera[2] = (sint16)(0 - x_depth);
        output->camera[1] = (sint16)(y + quotient);
    }
    first->camera[axis] = (sint16)((uint16)first->camera[axis] - shift);
    second->camera[axis] = (sint16)((uint16)second->camera[axis] - shift);
    *link = output;
    return classify_view_point(output);
}

static uint32 clip_positive_y(MESH_EDGE *object, CLIP_POINT *output)
{
    FUNCTION_MARKER(0x8002B970, "SLES_008.65");
    return intersect_side_plane(object, output, 4, 1, &scene_clip.positive_y, 0, 0x8002B970);
}

static uint32 clip_right(MESH_EDGE *object, CLIP_POINT *output)
{
    FUNCTION_MARKER(0x8002BCC4, "SLES_008.65");
    return intersect_side_plane(object, output, 1, 0, &scene_clip.right, 0, 0x8002BCC4);
}

static uint32 clip_negative_y(MESH_EDGE *object, CLIP_POINT *output)
{
    FUNCTION_MARKER(0x8002BB18, "SLES_008.65");
    return intersect_side_plane(object, output, 8, 1, &scene_clip.negative_y, 1, 0x8002BB18);
}

static uint32 clip_left(MESH_EDGE *object, CLIP_POINT *output)
{
    FUNCTION_MARKER(0x8002BE6C, "SLES_008.65");
    return intersect_side_plane(object, output, 2, 0, &scene_clip.left, 1, 0x8002BE6C);
}

uint32 steer_child_to_node(uint32 object, uint32 player, uint32 selector, uint32 time)
{
    FUNCTION_MARKER(0x800A20D0, "GAME.BIN");
    uint32 source = find_scene_part(scene_parent(scene_entry(object)->node), (sint32)selector);
    uint32 target = scene_entry(*child_slot_at(player & 0xFF))->node;
    set_object_time(target, time);
    set_object_time(source, time);
    SCENE_POSITION *first = world_position_ref(scene_node(source), time);
    SCENE_POSITION *second = world_position_ref(scene_node(target), time);
    uint32 elapsed = time - scene_entry(object)->parts.child_time;
    if (!elapsed)
        return set_node_velocity(target, (SCENE_VELOCITY){0});
    uint32 velocity[3];
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 numerator = (first->axis[axis] - second->axis[axis]) << 8;
        velocity[axis] = view_divide(0x800A20D0, numerator, (sint32)elapsed);
    }
    return set_node_velocity(target, (SCENE_VELOCITY){velocity[0], velocity[1], velocity[2]});
}

static sint32 cull_extent(uint32 product)
{
    uint32 doubled = (uint32)((sint32)product >> 14) << 1;
    uint32 scaled = (uint32)(sint32)(sint16)doubled * 11585;
    scaled += ((doubled ^ 0x2D41) & 0x8000) ? -8192 : 8192;
    return (sint32)scaled >> 14;
}

static void append_view_plane(CLIP_OPERATION **next, uint32 mask, CLIP_INTERSECTION intersect, uint16 *threshold, uint32 delta)
{
    (*next)->mask = mask;
    (*next)->intersect = intersect;
    *threshold = (uint16)delta;
    ++clip_queue.view_count;
    ++*next;
}

uint32 build_view_planes(const MODEL_RESOURCE *object)
{
    FUNCTION_MARKER(0x8003A064, "SLES_008.65");
    CLIP_OPERATION *next = clip_queue.operations + clip_queue.object_count;
    sint32 x = cull_extent((uint32)(sint32)(sint16)object->header.radius * (uint32)(sint32)projection_scale->x);
    sint32 y = cull_extent((uint32)(sint32)(sint16)object->header.radius * (uint32)(sint32)projection_scale->y);
    sint32 z = cull_extent((uint32)(sint32)(sint16)object->header.radius * (uint32)(sint32)projection_scale->z);
    uint32 base = model_translation.z;
    uint32 other = model_translation.y;
    uint32 delta = base - other;
    if (y < (sint32)delta)
        scene_clip.positive_y = 32760;
    else
    {
        if ((sint32)(base + y) < (sint32)other)
            return 1;
        append_view_plane(&next, 4, clip_positive_y, &scene_clip.positive_y, delta);
    }
    base = model_translation.z;
    other = model_translation.y;
    delta = base + other;
    if (y < (sint32)delta)
        scene_clip.negative_y = 32760;
    else
    {
        if ((sint32)other < (sint32)(0 - base - y))
            return 1;
        append_view_plane(&next, 8, clip_negative_y, &scene_clip.negative_y, delta);
    }
    base = model_translation.z;
    other = model_translation.x;
    delta = base - other;
    if (x < (sint32)delta)
        scene_clip.right = 32760;
    else
    {
        if ((sint32)(base + x) < (sint32)other)
            return 1;
        append_view_plane(&next, 1, clip_right, &scene_clip.right, delta);
    }
    base = model_translation.z;
    other = model_translation.x;
    delta = base + other;
    if (x < (sint32)delta)
        scene_clip.left = 32760;
    else
    {
        if ((sint32)other < (sint32)(0 - base - x))
            return 1;
        append_view_plane(&next, 2, clip_left, &scene_clip.left, delta);
    }
    base = model_translation.z;
    delta = scene_clip.scaled_far_z - base;
    if ((sint32)delta >= z)
        scene_clip.far_distance = 32760;
    else
    {
        if ((sint32)(scene_clip.scaled_far_z + z) < (sint32)base)
            return 1;
        append_view_plane(&next, 16, clip_far_depth, &scene_clip.far_distance, delta);
    }
    base = model_translation.z;
    delta = base - scene_clip.projection_z;
    if ((sint32)delta >= z)
    {
        scene_clip.near_distance = 32760;
        return 0;
    }
    uint32 far_distance;
    if ((sint32)base < (sint32)(scene_clip.near_z - z))
        return 1;
    next->mask = 32;
    next->intersect = clip_near_depth;
    scene_clip.projection_distance = (uint16)delta;
    base = model_translation.z;
    far_distance = scene_clip.near_z;
    ++clip_queue.view_count;
    scene_clip.near_distance = (uint16)(base - far_distance);
    return 0;
}

static uint32 clip_object_plane(MESH_EDGE *edge, CLIP_POINT *output)
{
    FUNCTION_MARKER(0x80033158, "SLES_008.65");
    uint32 mask = (uint32)1 << (scene_clip.plane_index + 8 & 31);
    CLIP_POINT *vertex = edge->second;
    CLIP_POINT *second_vertex;
    edge->pending |= mask;
    CLIP_POINT **link;
    if (vertex->mask & mask)
    {
        link = &edge->second;
        second_vertex = vertex;
        edge->changed = 1;
        vertex = edge->first;
    }
    else
    {
        link = &edge->first;
        edge->changed = 0;
        second_vertex = edge->first;
    }
    const OBJECT_PLANE *plane = &clip_queue.planes[scene_clip.plane_index];
    uint32 first_distance = object_plane_projection(plane, vertex);
    uint32 second_distance = object_plane_projection(plane, second_vertex);
    uint32 inverse = plane->inverse;
    uint32 delta;
    if (inverse)
    {
        first_distance = 0 - first_distance;
        second_distance = 0 - second_distance;
        delta = first_distance - second_distance;
        edge->numerator = (sint16)(plane->distance - second_distance);
    }
    else
    {
        delta = second_distance - first_distance;
        edge->numerator = (sint16)(plane->distance - first_distance);
    }
    sint32 divisor = (sint16)delta;
    sint32 numerator = (uint32)(sint32)edge->numerator << 12;
    if (!divisor)
        return native_missing_value(0x80033158, "BREAK 7 division by zero");
    if (divisor == -1 && numerator == INT32_MIN)
        return native_missing_value(0x80033158, "BREAK 6 division overflow");
    uint32 fraction = numerator / divisor;
    edge->denominator = (sint16)delta;
    uint16 vector[3];
    for (uint32 index = 0; index < 3; ++index)
    {
        uint32 a = (uint16)(inverse ? vertex : second_vertex)->camera[index];
        uint32 b = (uint16)(inverse ? second_vertex : vertex)->camera[index];
        vector[index] = (uint16)(a - b);
    }
    xport_gte_write_control(0, (uint16)fraction);
    xport_gte_write_control(1, 0);
    xport_gte_write_control(2, (uint16)fraction);
    xport_gte_write_control(3, 0);
    xport_gte_write_control(4, (uint16)fraction);
    xport_gte_write_data(0, vector[0] | (uint32)vector[1] << 16);
    xport_gte_write_data(1, vector[2]);
    xport_gte_execute(0x486012);
    uint32 amounts[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        amounts[i] = xport_gte_read_data(25 + i);
    }
    CLIP_POINT *origin = inverse ? second_vertex : vertex;
    for (uint32 index = 0; index < 3; ++index)
    {
        uint32 amount = amounts[index];
        uint32 coordinate = (uint16)origin->camera[index];
        output->camera[index] = (sint16)(coordinate + amount);
    }
    if (inverse)
    {
        uint32 threshold = plane->distance;
        edge->denominator = (sint16)(second_distance - first_distance);
        edge->numerator = (sint16)(threshold - first_distance);
    }
    *link = output;
    if ((uint8)edge->either)
        classify_view_point(output);
    else
        output->mask = 0;
    return classify_remaining_planes(output);
}

static void mark_projection_flags(CLIP_POINT *output, uint32 flags)
{
    if (flags & 0x26000)
    {
        if (flags & 0x2000)
            output->status = 0x2000;
        if (flags & 0x4000)
            output->status = 0x4000;
        if (flags & 0x20000)
        {
            output->status = 0x1000;
            output->needs_projection = 0x80;
        }
    }
    else
        output->status = 0;
}

static void project_view_vertex(const SVECTOR *input, CLIP_POINT *output, uint32 clear_marker)
{
    load_gte_vertex(0, input);
    xport_gte_execute(0x180001);
    uint32 flags = xport_gte_read_flag();
    output->xy = xport_gte_read_data(14);
    if (clear_marker)
        output->needs_projection = 0;
    mark_projection_flags(output, flags);
}

static void mark_screen_bounds(CLIP_POINT *output, sint32 right, sint32 left, sint32 bottom, sint32 top)
{
    sint32 x = (sint16)output->xy;
    uint32 mask = right < x ? 2 : x < left ? 1 : 0;
    sint32 y = (sint16)(output->xy >> 16);
    if (bottom < y)
        mask |= 8;
    else if (y < top)
        mask |= 4;
    output->status |= mask;
}

uint32 project_view_points(const MODEL_RESOURCE *object)
{
    FUNCTION_MARKER(0x8003803C, "SLES_008.65");
    CLIP_POINT *output = mesh_buffers.sequence.points;
    uint32 right_word = scene_clip.screen_right;
    const SVECTOR *input = mesh_buffers.sequence.vertices;
    sint32 bottom = (sint16)scene_clip.screen_bottom;
    sint32 left = (sint16)scene_clip.screen_left;
    sint32 top = (sint16)scene_clip.screen_top;
    uint32 count = object->header.vertices;
    if (count > MESH_VERTEX_CAPACITY)
        return native_missing_value(0x8003803C, "view vertex count");
    sint32 right = (sint16)right_word;
    uint32 next = 3;
    if (count >= 3)
    {
        do
        {
            for (uint32 slot = 0; slot < 3; ++slot)
            {
                load_gte_vertex(slot, input + slot);
            }
            xport_gte_execute(0x280030);
            output[0].needs_projection = 0;
            output[1].needs_projection = 0;
            output[2].needs_projection = 0;
            output[0].xy = xport_gte_read_data(12);
            output[1].xy = xport_gte_read_data(13);
            uint32 flags = xport_gte_read_flag();
            output[2].xy = xport_gte_read_data(14);
            if (flags & 0x26000)
            {
                project_view_vertex(input, output, 0);
                project_view_vertex(input + 1, output + 1, 0);
                project_view_vertex(input + 2, output + 2, 0);
            }
            else
            {
                output[0].status = 0;
                output[1].status = 0;
                output[2].status = 0;
            }
            mark_screen_bounds(output, right, left, bottom, top);
            mark_screen_bounds(output + 1, right, left, bottom, top);
            mark_screen_bounds(output + 2, right, left, bottom, top);
            input += 3;
            output += 3;
            next += 3;
        } while (count >= (uint16)next);
    }
    next -= 2;
    if (count < (uint16)next)
        return right_word << 16;
    do
    {
        project_view_vertex(input, output, 1);
        mark_screen_bounds(output, right, left, bottom, top);
        ++input;
        ++output;
        ++next;
    } while (count >= (uint16)next);
    return 1;
}

MATRIX compose_geometry(const MATRIX *model, uint32 flags)
{
    FUNCTION_MARKER(0x8002E968, "SLES_008.65");
    if (!(flags & 2) || !(scene_camera.flags & 2))
    {
        native_pump();
        return identity_q14;
    }
    return compose_basis(model, &scene_camera.basis);
}

static void rotate_plane_vector(uint32 xy, uint32 z)
{
    xport_gte_write_data(0, xy);
    xport_gte_write_data(1, z);
    xport_gte_execute(0x486012);
}

static SHORT_VECTOR plane_vector_result(uint32 shift)
{
    SHORT_VECTOR vector;
    vector.x = (sint16)((sint32)xport_gte_read_data(25) >> shift);
    vector.y = (sint16)((sint32)xport_gte_read_data(26) >> shift);
    vector.z = (sint16)((sint32)xport_gte_read_data(27) >> shift);
    return vector;
}

static uint32 pack_plane_xy(SHORT_VECTOR vector)
{
    return (uint16)vector.x | (uint32)(uint16)vector.y << 16;
}

uint32 build_object_planes(const MODEL_DRAW *draw, SCENE_POSITION origin, uint32 scale)
{
    FUNCTION_MARKER(0x800322BC, "SLES_008.65");
    if (scale == 256)
        scale = draw->model->header.scale;
    else
    {
        scale = (scale * draw->model->header.scale) >> 8;
        if ((uint16)scale > 0xFF00)
            scale = 0xFF00;
    }
    if (!scene_clip.nesting)
        clip_sources.inherited = 0;
    uint32 index = clip_sources.inherited;
    if (draw->plane_count > CLIP_SLOT_COUNT || index > CLIP_SLOT_COUNT)
        return native_missing_value(0x800322BC, "clip source capacity");
    for (uint32 i = 0; i < draw->plane_count; ++i)
    {
        clip_sources.planes[index++] = draw->planes[i];
    }
    clip_sources.inherited = index;
    uint32 count = clip_sources.inherited;
    clip_queue.object_count = 0;
    if (!count)
        return 0;
    const uint32 position[] = {origin.x, origin.y, origin.z};
    scale &= 0xFFFF;
    index = 0;
    do
    {
        const MODEL_CLIP_PLANE *plane = &clip_sources.planes[index];
        uint32 delta[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            delta[axis] = plane->position[axis] - position[axis];
        }
        if (scale != 256)
        {
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                uint32 value = delta[axis];
                uint32 numerator = (value << 8) + ((sint32)value > 0 ? (scale >> 1) : ((uint32)((sint32)(0 - scale) >> 1)));
                if (!scale)
                    return native_missing_value(0x800322BC, "BREAK 7 plane scale division by zero");
                delta[axis] = (sint32)numerator / (sint32)scale;
            }
        }
        uint32 maximum = 0;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            uint32 value = delta[axis];
            if ((sint32)value < 0)
                value = 0 - value;
            if (!axis || (sint32)value > (sint32)maximum)
                maximum = value;
        }
        uint32 shifts = 0;
        while ((sint32)maximum >= 18901)
        {
            maximum = (sint32)maximum >> 1;
            delta[0] = (sint32)delta[0] >> 1;
            delta[1] = (sint32)delta[1] >> 1;
            delta[2] = (sint32)delta[2] >> 1;
            ++shifts;
        }
        uint32 xy = (uint16)delta[0] | delta[1] << 16;
        uint32 z = (uint16)delta[2];
        uint32 first_word = pack_plane_xy(plane->normal);
        uint32 second_word = (uint16)plane->normal.z;
        xport_gte_write_control(0, first_word);
        xport_gte_write_control(1, second_word);
        rotate_plane_vector(xy, z);
        uint32 distance = (uint32)((sint32)xport_gte_read_data(25) >> 2) << (shifts & 31);
        if (plane->inverse)
            distance = 0 - distance;
        if ((sint32)distance < (sint32)(uint32)draw->model->header.radius)
        {
            if ((sint32)(uint32)draw->model->header.radius < (sint32)(0 - distance))
                return 1;
            SetRotMatrix(&scaled_view_rotation);
            rotate_plane_vector(xy, z);
            SHORT_VECTOR offset = plane_vector_result(0);
            SetRotMatrix(&view_rotation);
            rotate_plane_vector(first_word, second_word);
            SHORT_VECTOR direction = plane_vector_result(0);
            xport_gte_write_control(0, (uint16)scene_clip.inverse_scale.x);
            uint32 third_scale = (uint16)scene_clip.inverse_scale.z;
            uint32 second_scale = (uint16)scene_clip.inverse_scale.y;
            xport_gte_write_control(1, 0);
            xport_gte_write_control(3, 0);
            xport_gte_write_control(4, third_scale);
            xport_gte_write_control(2, second_scale);
            rotate_plane_vector(pack_plane_xy(direction), (uint16)direction.z);
            direction = plane_vector_result(2);
            direction.y = (sint16)-direction.y;
            offset.y = (sint16)-offset.y;
            xport_gte_write_control(0, pack_plane_xy(direction));
            xport_gte_write_control(1, (uint16)direction.z);
            rotate_plane_vector(pack_plane_xy(offset), (uint16)offset.z);
            distance = (uint32)((sint32)xport_gte_read_data(25) >> 2) << (shifts & 31);
            if (clip_queue.object_count < 24)
            {
                OBJECT_PLANE *result = &clip_queue.planes[clip_queue.object_count];
                result->inverse = (uint8)plane->inverse;
                result->distance = (result->inverse ? 0 - distance : distance);
                result->xy = pack_plane_xy(direction);
                result->z = direction.z;
                uint32 bit = (uint32)1 << (clip_queue.object_count + 8 & 31);
                CLIP_OPERATION *operation = &clip_queue.operations[clip_queue.object_count++];
                operation->mask = bit;
                operation->intersect = clip_object_plane;
            }
        }
        count = clip_sources.inherited;
        ++index;
    } while ((sint32)index < (sint32)count);
    return 0;
}

static void project_plane_triplet(const CLIP_POINT *vertices, const OBJECT_PLANE *plane)
{
    uint32 second = (uint16)vertices[2].camera[0] | (uint32)(uint16)vertices[2].camera[1] << 16;
    xport_gte_write_control(0, (uint16)vertices[0].camera[0] | (uint32)(uint16)vertices[0].camera[1] << 16);
    xport_gte_write_control(3, second);
    xport_gte_write_control(4, (uint16)vertices[2].camera[2]);
    second = (uint16)vertices[1].camera[1] | (uint32)(uint16)vertices[1].camera[2] << 16;
    xport_gte_write_control(1, (uint16)vertices[0].camera[2] | (uint32)(uint16)vertices[1].camera[0] << 16);
    xport_gte_write_control(2, second);
    xport_gte_write_data(0, plane->xy);
    xport_gte_write_data(1, plane->z);
    xport_gte_execute(0x486012);
}

static void read_plane_triplet(uint32 values[3])
{
    for (uint32 i = 0; i < 3; ++i)
    {
        values[i] = xport_gte_read_data(25 + i);
    }
}

static void mark_plane_triplet(CLIP_POINT *vertices, const uint32 values[3], uint32 threshold, uint32 inverse, uint32 bit)
{
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        uint32 distance = (sint32)values[axis] >> 2;
        if (inverse)
            distance = 0 - distance;
        if ((sint32)threshold < (sint32)distance)
        {
            vertices[axis].mask |= bit;
        }
    }
}

uint32 classify_object_planes(CLIP_POINT *vertices, uint32 count)
{
    FUNCTION_MARKER(0x80032A68, "SLES_008.65");
    uint32 plane_index = 0;
    uint32 plane_count = clip_queue.object_count;
    uint32 values[3];
    if (!plane_count)
        return 0;
    uint32 bit_index = 8;
    do
    {
        const OBJECT_PLANE *plane = &clip_queue.planes[plane_index];
        uint32 inverse = plane->inverse;
        uint32 threshold = plane->distance;
        CLIP_POINT *current = vertices;
        uint32 reduced_count = count - 3;
        sint32 grouped_limit = (sint16)reduced_count;
        uint32 processed = 3;
        uint32 bit = (uint32)1 << (bit_index & 31);
        project_plane_triplet(current, plane);
        if (grouped_limit >= 3)
        {
            do
            {
                read_plane_triplet(values);
                project_plane_triplet(current + 3, plane);
                mark_plane_triplet(current, values, threshold, inverse, bit);
                processed += 3;
                current += 3;
            } while (grouped_limit >= (sint32)processed);
        }
        read_plane_triplet(values);
        mark_plane_triplet(current, values, threshold, inverse, bit);
        current += 3;
        count = reduced_count + 3;
        sint32 total = (sint16)count;
        if ((sint32)processed < total)
        {
            do
            {
                uint32 second = plane->z;
                xport_gte_write_control(0, plane->xy);
                xport_gte_write_control(1, second);
                xport_gte_write_data(0, (uint16)current->camera[0] | (uint32)(uint16)current->camera[1] << 16);
                xport_gte_write_data(1, (uint16)current->camera[2]);
                xport_gte_execute(0x486012);
                uint32 distance = (sint32)xport_gte_read_data(25) >> 2;
                if (inverse)
                    distance = 0 - distance;
                if ((sint32)threshold < (sint32)distance)
                    current->mask |= bit;
                ++processed;
                ++current;
            } while ((sint32)processed < total);
        }
        plane_count = clip_queue.object_count;
        ++plane_index;
        ++bit_index;
    } while ((sint32)plane_index < (sint32)plane_count);
    return 0;
}
