#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>

#include "scene_matrices.h"
#include "collision_slots.h"
#include "frame.h"
#include "heap_blocks.h"
#include "xport.h"
#include "sprite_packets.h"
#include "psx.h"
#include "native_runtime.h"
#include "fixed_angles.h"
#include "session.h"
#include "actor_slots.h"
#include "psx_gpu.h"
#include "background.h"
#include "native_heap.h"
#include "world_grid.h"
#include "native_cd_toc.h"
#include "profiler.h"
#include "texture.h"
#include "actors.h"
#include "psx_spu.h"
#include "sound.h"
#include "native_timers.h"
#include "archive_files.h"
#include "game_clock.h"
#include "loading.h"
#include "controls.h"
#include "navigation.h"
#include "game_camera.h"
#include "results.h"
#include "movies.h"
#include "native_card.h"
#include "scene_events.h"
#include "xport_trace.h"
#include "weapons.h"

static SCENE_OBJECT *object_heads[1024];

static SCENE_OBJECT **object_link(uint32 handle)
{
    SCENE_OBJECT **link = &object_heads[handle >> 2 & 1023];
    while (*link && (*link)->handle != handle)
    {
        link = &(*link)->bucket_next;
    }
    return link;
}

SCENE_OBJECT *scene_object(uint32 handle)
{
    SCENE_OBJECT *record = *object_link(handle);
    if (!record)
        abort();
    return record;
}

uint32 scene_parent(uint32 handle)
{
    SCENE_OBJECT *parent = scene_object(handle)->parent;
    return parent ? parent->handle : 0;
}

SCENE_OBJECT *allocate_scene_record(uint32 handle)
{
    SCENE_OBJECT **link = object_link(handle);
    if (!handle || *link)
        abort();
    *link = calloc(1, sizeof(**link));
    if (!*link)
        abort();
    (*link)->handle = handle;
    return *link;
}

void free_scene_record(SCENE_OBJECT *record)
{
    SCENE_OBJECT **link = object_link(record->handle);
    if (*link != record || record->parent || record->first || record->entry || record->motion)
        abort();
    *link = record->bucket_next;
    free(record->geometry);
    free(record);
}

void reset_scene_objects(uint32 keep)
{
    for (uint32 i = 0; i < 1024; ++i)
    {
        SCENE_OBJECT **link = &object_heads[i];
        while (*link)
        {
            SCENE_OBJECT *record = *link;
            if (record->handle == keep)
            {
                record->first = NULL;
                link = &record->bucket_next;
                continue;
            }
            *link = record->bucket_next;
            free(record->motion);
            free(record->geometry);
            free(record);
        }
    }
}

SCENE_SHAPE *scene_shape(uint32 handle)
{
    SCENE_SHAPE *geometry = scene_object(handle)->geometry;
    if (!geometry)
        abort();
    return geometry;
}

SCENE_NODE *register_scene_node(uint32 handle)
{
    SCENE_OBJECT *object = scene_object(handle);
    if (object->motion)
        abort();
    object->motion = calloc(1, sizeof(*object->motion));
    if (!object->motion)
        abort();
    object->motion->handle = handle;
    return object->motion;
}

SCENE_NODE *scene_node(uint32 handle)
{
    SCENE_NODE *node = scene_object(handle)->motion;
    if (!node)
        abort();
    return node;
}

void unregister_scene_node(uint32 handle)
{
    SCENE_OBJECT *object = scene_object(handle);
    if (!object->motion || object->motion->parent || object->motion->child)
        abort();
    free(object->motion);
    object->motion = NULL;
}

const MATRIX identity_q14 = {
    .m = {{16384, 0, 0}, {0, 16384, 0}, {0, 0, 16384}}
};
uint32 grid_sample_time, view_sample_time;
MESH_STATE mesh_state;
MESH_BUFFERS mesh_buffers;
uint32 geometry_scratch_remaining;
uint16 active_polygon_flags;
uint32 active_polygon_index, polygon_texture_page;
MODEL_QUEUE model_queue;
SHORT_VECTOR viewport_scale, terrain_scale;
const SHORT_VECTOR *projection_scale;
SCENE_CAMERA scene_camera;
CLIP_SOURCES clip_sources;
CLIP_QUEUE clip_queue;
SCENE_CLIP scene_clip;
MATRIX model_projection, scene_identity;
MATRIX terrain_basis, terrain_rotation;
CLIP_POINT grid_bounds[3][8];

MATRIX scaled_view_basis(const MATRIX *source, SHORT_VECTOR factors)
{
    sint32 scale[3] = {factors.x, factors.y, factors.z};
    MATRIX basis = {0};
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 column = 0; column < 3; ++column)
        {
            sint32 value = source->m[row][column];
            sint32 factor = scale[column];
            sint32 rounding = (value ^ factor) < 0 ? -0x2000 : 0x2000;
            basis.m[row][column] = (sint16)((uint32)(value * factor + rounding) >> 14);
        }
    }
    return basis;
}

SCENE_POSITION model_translation;
MATRIX view_rotation;
MATRIX scaled_view_rotation;
MATRIX light_directions;
MATRIX model_lighting;
uint32 scene_light_count;
static MATRIX light_colors;

const MATRIX *scene_light_colors(void)
{
    return &light_colors;
}

sint16 menu_light[3], menu_fill_light[3];
const sint16 loading_light[3] = {-16384, 0, 0};

sint32 scene_prepare_view(const MATRIX *scaled)
{
    FUNCTION_MARKER(0x80043404, "SLES_008.65");
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 column = 0; column < 3; ++column)
        {
            view_rotation.m[row][column] = scene_camera.basis.m[column][row] >> 2;
            scaled_view_rotation.m[row][column] = scaled->m[column][row] >> 2;
        }
    }
    return scaled_view_rotation.m[2][2];
}

sint32 scene_reset_lights(uint32 red, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x80030700, "SLES_008.65");
    scene_light_count = 0;
    memset(&light_directions, 0, sizeof(light_directions));
    memset(&light_colors, 0, sizeof(light_colors));
    SetBackColor(red & 255, green & 255, blue & 255);
    native_pump();
    return 0;
}

uint32 scene_add_light(const sint16 direction[3], uint32 intensity, uint32 kind, uint32 red, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x8003077C, "SLES_008.65");
    if (scene_light_count < 3)
    {
        uint32 index = scene_light_count;
        sint32 level = (sint16)intensity;
        if (level > 255)
            level = 255;
        sint16 scale = (sint16)(level * 16384 / 255);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            sint16 scaled = (sint16)((uint32)(-direction[axis] * scale) >> 14);
            light_directions.m[index][axis] = scaled >> 2;
        }
        light_colors.m[0][index] = (sint16)(red << 4);
        light_colors.m[1][index] = (sint16)(green << 4);
        light_colors.m[2][index] = (sint16)(blue << 4);
        ++scene_light_count;
    }
    SetColorMatrix(&light_colors);
    native_pump();
    return 0;
}

sint32 set_scene_view(SCENE_POSITION position, const MATRIX *rotation, uint32 time)
{
    FUNCTION_MARKER(0x80044DBC, "SLES_008.65");
    view_sample_time = time;
    scene_camera.position = position;
    scene_camera.basis = *rotation;
    scene_camera.flags = 0x22;
    return (sint32)transpose_view();
}

uint32 set_geometry_translation(SHAPE_TRANSFORM *geometry, SCENE_POSITION position)
{
    FUNCTION_MARKER(0x8002FAA8, "SLES_008.65");
    geometry->position = position;
    geometry->flags |= 0x20;
    return geometry->flags;
}

uint32 update_geometry_dimensions(void)
{
    FUNCTION_MARKER(0x80035270, "SLES_008.65");
    scene_clip.half_width = (sint16)scene_viewport.screen_width >> 1;
    scene_clip.half_height = (sint16)scene_viewport.screen_height >> 1;
    return scene_clip.half_width;
}

sint32 update_clip_normals(void)
{
    FUNCTION_MARKER(0x80041BB8, "SLES_008.65");
    sint16 projection = (sint16)scene_clip.focal_length;
    SHORT_VECTOR vertical = {0, projection, (sint16)-scene_clip.half_height};
    SHORT_VECTOR horizontal = {projection, 0, (sint16)-scene_clip.half_width};
    SHORT_VECTOR edge = {(sint16)-projection, 0, 1024};
    normalize_polar_q14(vertical, &scene_clip.vertical);
    normalize_polar_q14(horizontal, &scene_clip.horizontal);
    normalize_polar_q14(edge, &edge);

    horizontal = scene_clip.horizontal;
    sint32 depth = 4700 * (edge.x - horizontal.x);
    sint32 divisor = (sint32)((uint32)(edge.z * horizontal.x) - (uint32)(horizontal.z * edge.x)) >> 14;
    if (!divisor)
        return (sint32)native_missing_value(0x80041BB8, "BREAK 7 signed division by zero");
    sint32 span = 4700 * (edge.z - horizontal.z);
    scene_clip.object_z_limit = 0u - depth / divisor;
    scene_clip.object_xy_limit = span / divisor;
    return span;
}

uint32 update_inverse_scale(SHORT_VECTOR scale)
{
    FUNCTION_MARKER(0x800328EC, "SLES_008.65");
    sint32 x = scale.x;
    sint32 y = scale.y;
    sint32 z = scale.z;
    sint32 reciprocal_x;
    sint32 reciprocal_y;
    sint32 reciprocal_z;
    sint32 maximum;
    sint32 magnitude;
    if (x == 0 || y == 0 || z == 0)
        xport_mips_break(7);
    reciprocal_x = 0x10000000 / x;
    reciprocal_y = 0x10000000 / y;
    reciprocal_z = 0x10000000 / z;
    maximum = reciprocal_x < 0 ? -reciprocal_x : reciprocal_x;
    magnitude = reciprocal_y < 0 ? -reciprocal_y : reciprocal_y;
    if (magnitude > maximum)
        maximum = magnitude;
    magnitude = reciprocal_z < 0 ? -reciprocal_z : reciprocal_z;
    if (magnitude > maximum)
        maximum = magnitude;
    while (maximum >= 18901)
    {
        reciprocal_x >>= 1;
        reciprocal_y >>= 1;
        reciprocal_z >>= 1;
        maximum >>= 1;
    }
    SHORT_VECTOR inverse = {(sint16)reciprocal_x, (sint16)reciprocal_y, (sint16)reciprocal_z};
    return normalize_polar_q14(inverse, &scene_clip.inverse_scale);
}

static uint32 rotate_short_pair(sint16 *first, sint16 *second, uint32 angle)
{
    FUNCTION_MARKER(0x8002E8D8, "SLES_008.65");
    uint32 index = ((angle & 65535) + 8) >> 4;
    uint32 c = angle_sine_q14[ANGLE_QUARTER_SAMPLES + index];
    uint32 s = angle_sine_q14[index];
    uint32 x = (uint32)*first;
    uint32 y = (uint32)*second;
    uint32 result = (c * y - s * x) >> 14;
    *first = (sint16)((c * x + s * y) >> 14);
    *second = (sint16)result;
    return result;
}

uint32 rotate_short_vector(SHORT_VECTOR vector, ROTATION_ANGLES angles, SHORT_VECTOR *out)
{
    FUNCTION_MARKER(0x8002FADC, "SLES_008.65");
    *out = vector;
    rotate_short_pair(&out->x, &out->y, -angles.roll);
    rotate_short_pair(&out->z, &out->y, angles.pitch);
    return rotate_short_pair(&out->x, &out->z, angles.yaw);
}

static ROTATION_ANGLES extract_view_angles(const MATRIX *basis)
{
    FUNCTION_MARKER(0x8002F310, "SLES_008.65");
    POLAR_VECTOR planar = vector_polar(basis->m[2][2], basis->m[2][0]);
    ROTATION_ANGLES angles = {.yaw = planar.angle};
    angles.pitch = (uint16)(0 - angle_atan2(planar.distance, basis->m[2][1]));
    SHORT_VECTOR row = {basis->m[0][0], basis->m[0][1], basis->m[0][2]};
    rotate_short_pair(&row.x, &row.z, -angles.yaw);
    native_pump();
    rotate_short_pair(&row.z, &row.y, -angles.pitch);
    native_pump();
    angles.roll = (uint16)angle_atan2(row.x, row.y);
    return angles;
}

ROTATION_ANGLES view_angles(void)
{
    FUNCTION_MARKER(0x8002F284, "SLES_008.65");
    if ((scene_camera.flags & 3) == 2)
        return extract_view_angles(&scene_camera.basis);
    return (ROTATION_ANGLES){0};
}

uint32 update_velocity_flags(uint32 node)
{
    FUNCTION_MARKER(0x80045ADC, "SLES_008.65");
    uint32 flags = scene_node(node)->flags;
    if (scene_node(node)->velocity.x || scene_node(node)->velocity.y || scene_node(node)->velocity.z)
        flags &= ~0x10;
    else
        flags |= 0x10;
    scene_node(node)->flags = flags | 0x20;
    notify_node_observers(node);
    uint32 result = scene_node(node)->flags & ~0x20;
    scene_node(node)->flags = result;
    return result;
}

void store_node_velocity(uint32 node, SCENE_VELOCITY velocity)
{
    scene_node(node)->velocity = velocity;
}

uint32 set_node_velocity(uint32 node, SCENE_VELOCITY velocity)
{
    FUNCTION_MARKER(0x80045A44, "SLES_008.65");
    store_node_velocity(node, velocity);
    return update_velocity_flags(node);
}

SCENE_VELOCITY node_velocity(uint32 node)
{
    FUNCTION_MARKER(0x80045410, "SLES_008.65");
    return scene_node(node)->velocity;
}

SCENE_VELOCITY rotate_velocity_y(SCENE_VELOCITY velocity, uint32 angle)
{
    uint32 index = ((angle & 0xFFFF) + 8) >> 4;
    sint32 s = angle_sine_q14[index];
    sint32 c = angle_sine_q14[ANGLE_QUARTER_SAMPLES + index];
    sint64 x = (sint32)velocity.x;
    sint64 z = (sint32)velocity.z;
    /* round each q14 term before adding */
    velocity.x = (uint32)((x * c) >> 14) + (uint32)((z * s) >> 14);
    velocity.z = (uint32)((x * -s) >> 14) + (uint32)((z * c) >> 14);
    return velocity;
}

static uint32 checked_component_sum(uint32 first, uint32 second)
{
    uint32 result = first + second;
    if ((~(first ^ second) & (first ^ result) & 0x80000000) != 0)
        return native_missing_value(0x80029CD0, "Original signed ADD overflow");
    return result;
}

SCENE_VECTOR inverse_transform_vector_q14(SCENE_VECTOR vector, const MATRIX *matrix)
{
    FUNCTION_MARKER(0x80029CD0, "SLES_008.65");
    uint32 components[3];
    for (uint32 row = 0; row < 3; ++row)
    {
        uint32 sum = checked_component_sum(((uint32)(((sint64)(sint32)vector.y * matrix->m[row][1]) >> 14)), ((uint32)(((sint64)(sint32)vector.x * matrix->m[row][0]) >> 14)));
        uint32 z = (uint32)(((sint64)(sint32)vector.z * matrix->m[row][2]) >> 14);
        components[row] = checked_component_sum(z, sum);
    }
    return (SCENE_VECTOR){components[0], components[1], components[2]};
}

uint32 update_node_position(SCENE_NODE *node, uint32 time)
{
    FUNCTION_MARKER(0x800455DC, "SLES_008.65");
    uint32 cached_time = (node->flags & 2) ? node->sampled : 0;
    if (node->flags & 2 && time == cached_time)
        return advance_node_motion(node, time, node->advanced);
    advance_node_motion(node, time, cached_time);
    SCENE_NODE *parent = node->parent;
    if (parent)
    {
        update_node_basis(parent);
        update_node_position(parent, time);
        SCENE_POSITION offset = node->precise;
        if (!(parent->flags & 4))
            offset = rotate_translation_q14(offset, &parent->world_basis);
        for (uint32 i = 0; i < 3; ++i)
        {
            uint32 component = parent->world_precise.axis[i] + offset.axis[i];
            node->world_precise.axis[i] = component;
            node->world.axis[i] = (sint32)component >> 8;
        }
    }
    else
    {
        node->world = node->local;
        node->world_precise = node->precise;
    }
    node->sampled = time;
    node->flags |= 2;
    return node->flags;
}

SCENE_POSITION node_world_position(uint32 node, uint32 time)
{
    FUNCTION_MARKER(0x80045378, "SLES_008.65");
    return *world_position_ref(scene_node(node), time);
}

SCENE_POSITION advance_node_position(uint32 node, uint32 time)
{
    FUNCTION_MARKER(0x800453C4, "SLES_008.65");
    return *local_position_ref(scene_node(node), time);
}

uint32 set_node_position(uint32 node, SCENE_POSITION position, uint32 time)
{
    FUNCTION_MARKER(0x800458B4, "SLES_008.65");
    SCENE_NODE *motion = scene_node(node);
    motion->time = motion->advanced = time;
    motion->local = position;
    for (uint32 i = 0; i < 3; ++i)
    {
        motion->precise.axis[i] = position.axis[i] << 8;
    }
    invalidate_object_position(node);
    motion->flags |= 0x40;
    notify_node_observers(node);
    motion = scene_node(node);
    motion->flags &= ~0x40;
    return motion->flags;
}

void shift_object_planes(uint32 shift)
{
    for (uint32 i = 0; i < clip_queue.object_count; ++i)
    {
        clip_queue.planes[i].distance >>= shift & 31;
    }
}

uint32 object_plane_projection(const OBJECT_PLANE *plane, const CLIP_POINT *vertex)
{
    xport_gte_write_control(0, plane->xy);
    xport_gte_write_control(1, plane->z | (uint32)plane->inverse << 16);
    xport_gte_write_data(0, (uint16)vertex->camera[0] | (uint32)(uint16)vertex->camera[1] << 16);
    xport_gte_write_data(1, (uint16)vertex->camera[2]);
    xport_gte_execute(0x486012);
    return (uint32)((sint32)xport_gte_read_data(25) >> 2);
}

MODEL_VIEW model_view_position(SCENE_POSITION point)
{
    sint32 x = point.x - scene_camera.position.x;
    sint32 y = point.y - scene_camera.position.y;
    sint32 z = point.z - scene_camera.position.z;
    uint32 shift = (x < 0 ? (sint32)(0u - x) : x) >= 16000 || (y < 0 ? (sint32)(0u - y) : y) >= 16000 || (z < 0 ? (sint32)(0u - z) : z) >= 16000 ? 4 : 0;
    SetRotMatrix(&view_rotation);
    xport_gte_write_data(0, (uint16)(x >> shift) | (uint32)(y >> shift) << 16);
    xport_gte_write_data(1, (uint16)(z >> shift));
    xport_gte_execute(0x486012);
    MODEL_VIEW result = {0};
    result.shift = shift;
    result.rotated.vx = xport_gte_read_data(25);
    result.rotated.vy = xport_gte_read_data(26);
    result.rotated.vz = xport_gte_read_data(27);
    result.position.x = (uint32)result.rotated.vx << shift;
    result.position.y = (uint32)result.rotated.vy << shift;
    result.position.z = (uint32)result.rotated.vz << shift;
    return result;
}

uint32 projection_fit_translation(MATRIX *matrix)
{
    uint32 maximum = 0;
    for (uint32 i = 0; i < 3; ++i)
    {
        uint32 value = matrix->t[i];
        if ((sint32)value < 0)
            value = 0 - value;
        if (value > maximum)
            maximum = value;
    }
    uint32 shift = 0;
    while (maximum >= 0x7FF9)
    {
        maximum >>= 1;
        ++shift;
    }
    for (uint32 i = 0; i < 3; ++i)
    {
        matrix->t[i] >>= shift;
    }
    return shift;
}

uint32 model_prepare_projection(const MATRIX *transform)
{
    model_projection.t[0] = model_translation.x;
    model_projection.t[1] = model_translation.y;
    model_projection.t[2] = model_translation.z;
    uint32 shift = projection_fit_translation(&model_projection);
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 col = 0; col < 3; ++col)
        {
            model_projection.m[row][col] = (sint16)(transform->m[col][row] >> (shift + 2));
        }
    }
    return shift;
}

void show_mesh_faces(const MODEL_RESOURCE *model)
{
    for (uint32 i = 0; i < mesh_state.stream_count; ++i)
    {
        mesh_buffers.sequence.visible[i] = model->stream_present[i];
    }
}

int load_visible_face(uint32 index, MESH_FACE *face)
{
    if (index >= mesh_state.polygon_count)
        return native_missing_value(0x80039BD8, "visible face index");
    if (!mesh_buffers.sequence.visible[index])
        return 0;
    *face = mesh_buffers.descriptor->faces[index];
    for (uint32 i = 0; i < face->count; ++i)
    {
        if (face->vertices[i] >= mesh_state.vertex_count)
            return native_missing_value(0x80039BD8, "visible face vertex");
    }
    return 1;
}

static uint32 pack_components(sint16 lo, sint16 hi)
{
    return (uint16)lo | (uint32)(uint16)hi << 16;
}

static void mesh_project_normals(const MODEL_PLANE *planes, SHORT_VECTOR eye)
{
    uint32 xy = pack_components(planes[0].normal.vx, planes[0].normal.vy);
    uint32 last_xy = pack_components(planes[2].normal.vx, planes[2].normal.vy);
    uint32 last_z = pack_components(planes[2].normal.vz, planes[2].normal.pad);
    xport_gte_write_control(0, xy);
    xport_gte_write_control(3, last_xy);
    xport_gte_write_control(4, last_z);
    xport_gte_write_control(1, pack_components(planes[0].normal.vz, planes[1].normal.vx));
    xport_gte_write_control(2, pack_components(planes[1].normal.vy, planes[1].normal.vz));
    xport_gte_write_data(0, (uint16)eye.x | (uint32)(uint16)eye.y << 16);
    xport_gte_write_data(1, (uint16)eye.z);
    xport_gte_execute(0x486012);
}

void mesh_filter_streams(const MODEL_RESOURCE *model, uint32 flags, SHORT_VECTOR eye, uint32 shift)
{
    FUNCTION_MARKER(0x80039838, "SLES_008.65");
    uint8 *output = mesh_buffers.sequence.visible;
    sint32 polygons = model->header.polygons;
    const uint8 *streams = model->stream_present;
    sint32 count = model->header.planes;
    if (!(flags & 0x80))
    {
        if (!(flags & 1))
            show_mesh_faces(model);
        return;
    }
    const MODEL_PLANE *normals = model->planes;
    sint32 last_group = (sint16)(polygons - 3);
    sint32 i = 0;
    shift &= 31;
    if (polygons >= 3)
        mesh_project_normals(normals, eye);
    while (i <= last_group)
    {
        sint32 facing[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            facing[axis] = xport_gte_read_data(25 + axis);
        }
        if (i + 3 <= last_group)
            mesh_project_normals(normals + 3, eye);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            sint32 threshold = normals->distance >> shift;
            *output++ = threshold < facing[axis] && *streams != 0;
            ++streams;
            ++normals;
        }
        i += 3;
    }
    for (; i < count; ++i)
    {
        xport_gte_write_control(0, pack_components(normals->normal.vx, normals->normal.vy));
        xport_gte_write_control(1, pack_components(normals->normal.vz, normals->normal.pad));
        xport_gte_write_data(0, (uint16)eye.x | (uint32)(uint16)eye.y << 16);
        xport_gte_write_data(1, (uint16)eye.z);
        xport_gte_execute(0x486012);
        sint32 facing = xport_gte_read_data(25);
        if (normals->distance >> shift >= facing)
        {
            *output++ = 0;
            ++streams;
        }
        else if (polygons < i)
            *output++ = 1;
        else
        {
            *output++ = *streams != 0;
            ++streams;
        }
        ++normals;
    }
}

void mesh_light_color(const SVECTOR *normal, uint32 color)
{
    load_gte_vertex(0, normal);
    xport_gte_write_data(6, color);
    xport_gte_execute(0x108041B);
}

uint32 advance_node_motion(SCENE_NODE *node, uint32 time, uint32 incoming_result)
{
    FUNCTION_MARKER(0x80045758, "SLES_008.65");
    uint32 delta = time - node->advanced;
    if (!delta)
        return incoming_result;
    uint32 result = node->flags & 0x10;
    if (!result)
    {
        for (uint32 i = 0; i < 3; ++i)
        {
            node->precise.axis[i] += node->velocity.axis[i] * delta;
            node->local.axis[i] = (sint32)node->precise.axis[i] >> 8;
        }
        result = node->local.z;
    }
    node->advanced = time;
    return result;
}

static uint32 clear_object_flags(uint32 object, uint32 mask)
{
    FUNCTION_MARKER(0x80045C98, "SLES_008.65");
    uint32 flags = scene_node(object)->flags;
    mask &= 0xFF;
    uint32 result = ~mask;
    if ((flags & mask) != 0)
    {
        result &= flags;
        scene_node(object)->flags = result;
        SCENE_NODE *child = scene_node(object)->child;
        while (child)
        {
            result = clear_object_flags(child->handle, mask);
            child = child->next;
        }
    }
    return result;
}

uint32 invalidate_object_position(uint32 object)
{
    FUNCTION_MARKER(0x80045C30, "SLES_008.65");
    uint32 flags = scene_node(object)->flags;
    uint32 result = 0xFFFFFFFD;
    if ((flags & 2) != 0)
    {
        result = flags & 0xFFFFFFFD;
        scene_node(object)->flags = result;
        SCENE_NODE *child = scene_node(object)->child;
        while (child)
        {
            result = clear_object_flags(child->handle, 2);
            child = child->next;
        }
    }
    return result;
}

uint32 invalidate_object_matrix(uint32 object)
{
    FUNCTION_MARKER(0x80045B74, "SLES_008.65");
    uint32 flags = scene_node(object)->flags;
    if ((flags & 8) != 0)
    {
        uint32 first = (uint16)scene_node(object)->local_basis.m[0][0];
        if (first != 0x4000 || (uint16)scene_node(object)->local_basis.m[1][1] != first || (uint16)scene_node(object)->local_basis.m[2][2] != first)
        {
            flags = scene_node(object)->flags;
            scene_node(object)->flags = flags & 0xFFFFFFF7;
        }
    }
    flags = scene_node(object)->flags;
    uint32 result = 0xFFFFFFFE;
    if ((flags & 1) != 0)
    {
        result = flags & 0xFFFFFFFE;
        scene_node(object)->flags = result;
        SCENE_NODE *child = scene_node(object)->child;
        while (child)
        {
            result = clear_object_flags(child->handle, 3);
            child = child->next;
        }
    }
    return result;
}

uint32 set_object_time(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x80045A7C, "SLES_008.65");
    uint32 result = scene_node(object)->flags & 0x10;
    if (result != 0)
        scene_node(object)->advanced = time;
    else
    {
        advance_node_motion(scene_node(object), time, result);
        result = invalidate_object_position(object);
    }
    scene_node(object)->time = time;
    return result;
}

static uint32 advance_node_rotations(uint32 time, uint32 previous_time)
{
    FUNCTION_MARKER(0x800A9C38, "GAME.BIN");
    uint32 elapsed = time - previous_time;
    uint32 result = previous_time;
    for (NODE_ROTATION *rotation = actor_schedule.rotation_head; rotation; rotation = rotation->next)
    {
        result = rotation->enabled;
        if (!result)
            continue;
        rotation->z = (uint16)(rotation->z + (sint32)(rotation->rate_z * elapsed) / 100);
        rotation->x = (uint16)(rotation->x + (sint32)(rotation->rate_x * elapsed) / 100);
        rotation->y = (uint16)(rotation->y + (sint32)(rotation->rate_y * elapsed) / 100);
        MATRIX basis = roll_basis(rotation->z);
        append_x_rotation(&basis, rotation->x);
        append_y_rotation(&basis, rotation->y);
        result = set_node_basis(rotation->node, &basis);
    }
    actor_schedule.rotation_time = time;
    return result;
}

SCENE_POSITION *local_position_ref(SCENE_NODE *node, uint32 time)
{
    FUNCTION_MARKER(0x80045490, "SLES_008.65");
    advance_node_motion(node, time, 0);
    return &node->local;
}

SCENE_POSITION *world_position_ref(SCENE_NODE *node, uint32 time)
{
    FUNCTION_MARKER(0x80045464, "SLES_008.65");
    update_node_position(node, time);
    return &node->world;
}

uint32 tick_node_rotations(uint32 time)
{
    FUNCTION_MARKER(0x800A9C30, "GAME.BIN");
    return advance_node_rotations(time, actor_schedule.rotation_time);
}

uint32 transpose_basis(MATRIX *basis)
{
    FUNCTION_MARKER(0x8002F560, "SLES_008.65");
    uint16 first = basis->m[0][1];
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 col = row + 1; col < 3; ++col)
        {
            sint16 value = basis->m[row][col];
            basis->m[row][col] = basis->m[col][row];
            basis->m[col][row] = value;
        }
    }
    return first;
}

void append_y_rotation(MATRIX *basis, uint16 angle)
{
    FUNCTION_MARKER(0x8002AF54, "SLES_008.65");
    uint32 index = (angle + 8u) >> 4;
    uint32 c = angle_sine_q14[ANGLE_QUARTER_SAMPLES + index];
    uint32 s = angle_sine_q14[index];
    for (uint32 row = 0; row < 3; ++row)
    {
        uint32 a = basis->m[row][2];
        uint32 b = basis->m[row][0];
        basis->m[row][2] = (sint16)((sint32)(a * c - b * s) >> 14);
        basis->m[row][0] = (sint16)((sint32)(a * s + b * c) >> 14);
    }
}

static uint32 dot_pair_q14(uint32 first, uint32 first_coefficient, uint32 second, uint32 second_coefficient)
{
    return (uint32)((sint32)(first * first_coefficient + second * second_coefficient) >> 14);
}

uint32 rotate_basis(MATRIX *basis, ROTATION_AXIS axis, uint16 angle)
{
    uint32 index = (angle + 8u) >> 4;
    uint32 s = angle_sine_q14[index];
    uint32 c = angle_sine_q14[ANGLE_QUARTER_SAMPLES + index];
    uint32 first = (axis + 1u) % 3u;
    uint32 second = (axis + 2u) % 3u;
    uint32 result = axis == ROTATE_Z ? (uint16)basis->m[2][2] : (uint32)basis->m[2][2] * c;
    for (uint32 column = 0; column < 3; ++column)
    {
        uint32 a = basis->m[first][column];
        uint32 b = basis->m[second][column];
        basis->m[first][column] = (sint16)dot_pair_q14(a, c, b, s);
        basis->m[second][column] = (sint16)dot_pair_q14(a, 0 - s, b, c);
    }
    return result;
}

MATRIX basis_from_direction(SHORT_VECTOR direction)
{
    FUNCTION_MARKER(0x8002A110, "SLES_008.65");
    sint32 x = direction.x, z = direction.z;
    uint32 length = refined_sqrt(x * x + (uint32)(z * z));
    sint32 divisor = (sint16)length;
    if (divisor)
    {
        sint32 first = (sint32)((uint32)x << 14) / divisor;
        sint32 second = (sint32)((uint32)z << 14) / divisor;
        sint32 y = -direction.y;
        return (MATRIX){
            .m = {{(sint16)second, 0, (sint16)-first}, {(sint16)((y * (sint16)first) >> 14), (sint16)length, (sint16)((y * (sint16)second) >> 14)}, {direction.x, direction.y, direction.z}}
        };
    }
    sint16 vertical = direction.y > 0 ? 16384 : -16384;
    return (MATRIX){
        .m = {{16384, 0, 0}, {0, 0, (sint16)-vertical}, {0, vertical, 0}}
    };
}

void append_z_rotation(MATRIX *basis, uint16 angle)
{
    FUNCTION_MARKER(0x8002ACA8, "SLES_008.65");
    uint32 index = (angle + 8u) >> 4;
    uint32 c = angle_sine_q14[ANGLE_QUARTER_SAMPLES + index];
    uint32 s = angle_sine_q14[index];
    for (uint32 row = 0; row < 3; ++row)
    {
        uint32 a = basis->m[row][0];
        uint32 b = basis->m[row][1];
        basis->m[row][0] = (sint16)((sint32)(a * c - b * s) >> 14);
        basis->m[row][1] = (sint16)((sint32)(a * s + b * c) >> 14);
    }
}

MATRIX node_local_basis(uint32 node)
{
    FUNCTION_MARKER(0x8004545C, "SLES_008.65");
    return scene_node(node)->local_basis;
}

static uint32 reset_node_basis(uint32 object)
{
    FUNCTION_MARKER(0x80045804, "SLES_008.65");
    store_node_basis(object, &identity_q14);
    invalidate_object_matrix(object);
    uint32 result = scene_node(object)->flags | 8;
    scene_node(object)->flags = result;
    return result;
}

MATRIX roll_basis(uint16 angle)
{
    FUNCTION_MARKER(0x80029EEC, "SLES_008.65");
    MATRIX basis = identity_q14;
    rotate_basis(&basis, ROTATE_Z, angle);
    return basis;
}

uint32 transpose_view(void)
{
    FUNCTION_MARKER(0x8002F4CC, "SLES_008.65");
    uint32 first = transpose_basis(&scene_camera.basis);
    native_pump();
    return first;
}

SCENE_VECTOR rotate_translation_q14(SCENE_VECTOR vector, const MATRIX *basis)
{
    FUNCTION_MARKER(0x8002FED4, "SLES_008.65");
    uint32 output[3];
    for (uint32 column = 0; column < 3; ++column)
    {
        sint64 sum = ((sint64)(sint32)vector.z * basis->m[2][column]) >> 14;
        sum += ((sint64)(sint32)vector.y * basis->m[1][column]) >> 14;
        sum += ((sint64)(sint32)vector.x * basis->m[0][column]) >> 14;
        output[column] = (uint32)sum;
    }
    return (SCENE_VECTOR){output[0], output[1], output[2]};
}

MATRIX compose_basis(const MATRIX *local, const MATRIX *parent)
{
    FUNCTION_MARKER(0x8002B15C, "SLES_008.65");
    MATRIX product = {0};
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 column = 0; column < 3; ++column)
        {
            uint32 sum = 0;
            for (uint32 k = 0; k < 3; ++k)
            {
                sum += local->m[row][k] * parent->m[k][column];
            }
            product.m[row][column] = (sint16)((sint32)sum >> 14);
        }
    }
    return product;
}

void store_node_basis(uint32 node, const MATRIX *basis)
{
    MATRIX *local = &scene_node(node)->local_basis;
    for (uint32 i = 0; i < 3; ++i)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            local->m[i][j] = basis->m[i][j];
        }
    }
}

sint32 set_node_basis(uint32 node, const MATRIX *basis)
{
    FUNCTION_MARKER(0x80045848, "SLES_008.65");
    store_node_basis(node, basis);
    return (sint32)invalidate_object_matrix(node);
}

MATRIX node_world_basis(SCENE_NODE *node)
{
    FUNCTION_MARKER(0x80045430, "SLES_008.65");
    update_node_basis(node);
    return node->world_basis;
}

uint32 set_geometry_basis(SHAPE_TRANSFORM *geometry, const MATRIX *basis)
{
    FUNCTION_MARKER(0x8002F9C4, "SLES_008.65");
    geometry->basis = *basis;
    geometry->flags = geometry->flags & ~31 | 2;
    return geometry->flags;
}

void update_node_basis(SCENE_NODE *node)
{
    FUNCTION_MARKER(0x800454BC, "SLES_008.65");
    if (node->flags & 1)
        return;
    SCENE_NODE *parent = node->parent;
    uint32 identity;
    if (parent)
    {
        update_node_basis(parent);
        if (node->flags & 8)
        {
            node->world_basis = parent->world_basis;
            native_pump();
            identity = parent->flags & 4;
        }
        else
        {
            if (parent->flags & 4)
            {
                node->world_basis = node->local_basis;
                native_pump();
            }
            else
                node->world_basis = compose_basis(&node->local_basis, &parent->world_basis);
            identity = 0;
        }
    }
    else
    {
        node->world_basis = node->local_basis;
        native_pump();
        identity = (node->flags & 8) ? 4 : 0;
    }
    node->flags = node->flags & ~4 | identity | 1;
}

void append_x_rotation(MATRIX *basis, uint16 angle)
{
    FUNCTION_MARKER(0x8002A9DC, "SLES_008.65");
    uint32 index = (angle + 8u) >> 4;
    uint32 c = angle_sine_q14[ANGLE_QUARTER_SAMPLES + index];
    uint32 s = angle_sine_q14[index];
    for (uint32 row = 0; row < 3; ++row)
    {
        uint32 a = basis->m[row][1];
        uint32 b = basis->m[row][2];
        basis->m[row][1] = (sint16)((sint32)(a * c - b * s) >> 14);
        basis->m[row][2] = (sint16)((sint32)(a * s + b * c) >> 14);
    }
}

uint32 unsigned_bit_length(uint32 value)
{
    FUNCTION_MARKER(0x800283C0, "SLES_008.65");
    /* Map 800283C0..800283C8 */
    uint32 count = 0;
    /* Map 800283C8..800283D4 */
    while (value != 0)
    {
        value >>= 1;
        count += 1;
    }
    /* Map 800283D4..800283DC */
    return count;
}

MATRIX heading_basis(uint16 angle)
{
    FUNCTION_MARKER(0x800AD6E0, "GAME.BIN");
    MATRIX basis = identity_q14;
    rotate_basis(&basis, ROTATE_Y, angle);
    return basis;
}

SCENE_VELOCITY scale_direction_q14(SHORT_VECTOR direction, uint32 scale)
{
    FUNCTION_MARKER(0x800285A4, "SLES_008.65");
    sint64 factor = (sint32)scale;
    return (SCENE_VELOCITY){(uint32)((factor * direction.x) >> 14), (uint32)((factor * direction.y) >> 14), (uint32)((factor * direction.z) >> 14)};
}
