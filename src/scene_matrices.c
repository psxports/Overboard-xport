#include "draft_signatures.h"
#include "scene_matrices.h"
#include "native_runtime.h"
#include <string.h>

SCENE_POSITION view_position;
uint32 grid_follows_camera, grid_sample_time, view_sample_time;
MESH_STATE mesh_state;
uint32 geometry_scratch_remaining;
uint16 active_polygon_flags;
CLIP_QUEUE clip_queue;
SCENE_CLIP scene_clip;
MATRIX view_rotation;
MATRIX scaled_view_rotation;
MATRIX light_directions;
MATRIX model_lighting;
uint32 scene_light_count;
static MATRIX light_colors;
sint16 menu_light[3], menu_fill_light[3];
const sint16 loading_light[3] = {-16384, 0, 0};

sint32 scene_prepare_view(void)
{
    FUNCTION_MARKER(0x80043404u, "SLES_008.65");
    uint32 camera = r_u32(0x800775D0u);
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 column = 0; column < 3; ++column)
        {
            uint32 offset = (3 * column + row) * 2;
            view_rotation.m[row][column] = r_s16(camera + offset) >> 2;
            scaled_view_rotation.m[row][column] = r_s16(0x8008CAD0u + offset) >> 2;
        }
    }
    return scaled_view_rotation.m[2][2];
}

sint32 scene_reset_lights(uint32 red, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x80030700u, "SLES_008.65");
    scene_light_count = 0;
    memset(&light_directions, 0, sizeof(light_directions));
    memset(&light_colors, 0, sizeof(light_colors));
    SetBackColor(red & 255u, green & 255u, blue & 255u);
    ob_native_pump();
    return 0;
}

uint32 scene_add_light(const sint16 direction[3], uint32 intensity, uint32 kind, uint32 red, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x8003077Cu, "SLES_008.65");
    (void)kind;
    if (scene_light_count < 3)
    {
        uint32 index = scene_light_count;
        sint32 level = (sint16)intensity;
        if (level > 255)
            level = 255;
        sint16 scale = (sint16)((level * 16384) / 255);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            sint32 component = direction[axis];
            sint16 scaled = (sint16)((uint32)(-component * scale) >> 14);
            light_directions.m[index][axis] = scaled >> 2;
        }
        light_colors.m[0][index] = (sint16)(red << 4);
        light_colors.m[1][index] = (sint16)(green << 4);
        light_colors.m[2][index] = (sint16)(blue << 4);
        ++scene_light_count;
    }
    SetColorMatrix(&light_colors);
    ob_native_pump();
    return 0;
}

sint32 set_scene_view(SCENE_POSITION position, uint32 rotation, uint32 time)
{
    FUNCTION_MARKER(0x80044DBCu, "SLES_008.65");
    view_sample_time = time;
    view_position = position;
    sub_8002B7FC(rotation, 0x80084388u);
    sub_8002F9C4(0x80086B70u, 0x80084388u);
    set_geometry_translation(0x80086B70u, view_position);
    return (sint32)sub_8002F4CC(0x80086B70u);
}

uint32 set_geometry_translation(uint32 geometry, SCENE_POSITION position)
{
    FUNCTION_MARKER(0x8002FAA8u, "SLES_008.65");
    w_u32(geometry + 0x18u, position.x);
    w_u32(geometry + 0x1Cu, position.y);
    w_u32(geometry + 0x20u, position.z);
    uint32 flags = r_u32(geometry + 0x30u) | 0x20u;
    w_u32(geometry + 0x30u, flags);
    return flags;
}

uint32 update_geometry_dimensions(void)
{
    FUNCTION_MARKER(0x80035270u, "SLES_008.65");
    uint32 display = r_u32(r_u32(0x800770C0u) + 4u);
    scene_clip.half_width = (sint16)r_u32(display + 64u) >> 1;
    scene_clip.half_height = (sint16)r_u32(display + 68u) >> 1;
    return (uint32)scene_clip.half_width;
}

sint32 update_clip_normals(void)
{
    FUNCTION_MARKER(0x80041BB8u, "SLES_008.65");
    sint16 projection = (sint16)r_u32(r_u32(0x800770C0u) + 8u);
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
        return (sint32)ob_native_missing_value(0x80041BB8u, "BREAK 7 signed division by zero");
    sint32 span = 4700 * (edge.z - horizontal.z);
    scene_clip.object_z_limit = 0u - (uint32)(depth / divisor);
    scene_clip.object_xy_limit = (uint32)(span / divisor);
    return span;
}

uint32 update_inverse_scale(uint32 matrix)
{
    FUNCTION_MARKER(0x800328ECu, "SLES_008.65");
    sint32 x = (sint16)r_u16(matrix);
    sint32 y = (sint16)r_u16(matrix + 8u);
    sint32 z = (sint16)r_u16(matrix + 16u);
    sint32 reciprocal_x;
    sint32 reciprocal_y;
    sint32 reciprocal_z;
    sint32 maximum;
    sint32 magnitude;
    if (x == 0 || y == 0 || z == 0)
        xport_mips_break(7u);
    reciprocal_x = 0x10000000 / x;
    reciprocal_y = 0x10000000 / y;
    reciprocal_z = 0x10000000 / z;
    maximum = reciprocal_x < 0 ? -reciprocal_x : reciprocal_x;
    magnitude = reciprocal_y < 0 ? -reciprocal_y : reciprocal_y;
    if (magnitude > maximum) maximum = magnitude;
    magnitude = reciprocal_z < 0 ? -reciprocal_z : reciprocal_z;
    if (magnitude > maximum) maximum = magnitude;
    while (maximum >= 18901)
    {
        reciprocal_x >>= 1;
        reciprocal_y >>= 1;
        reciprocal_z >>= 1;
        maximum >>= 1;
    }
    SHORT_VECTOR inverse = {(sint16)reciprocal_x, (sint16)reciprocal_y, (sint16)reciprocal_z};
    return (uint32)normalize_polar_q14(inverse, &scene_clip.inverse_scale);
}

static uint32 rotate_short_pair(sint16 *first, sint16 *second, uint32 angle)
{
    FUNCTION_MARKER(0x8002E8D8u, "SLES_008.65");
    uint32 index = ((angle & 65535u) + 8u) >> 4;
    uint32 cosine = (uint32)angle_sine_q14[ANGLE_QUARTER_SAMPLES + index];
    uint32 sine = (uint32)angle_sine_q14[index];
    uint32 x = (uint32)*first;
    uint32 y = (uint32)*second;
    uint32 result = (cosine * y - sine * x) >> 14;
    *first = (sint16)((cosine * x + sine * y) >> 14);
    *second = (sint16)result;
    return result;
}

uint32 rotate_short_vector(SHORT_VECTOR vector, ROTATION_ANGLES angles, SHORT_VECTOR *out)
{
    FUNCTION_MARKER(0x8002FADC, "SLES_008.65");
    *out = vector;
    rotate_short_pair(&out->x, &out->y, 0u - angles.roll);
    rotate_short_pair(&out->z, &out->y, angles.pitch);
    return rotate_short_pair(&out->x, &out->z, angles.yaw);
}

ROTATION_ANGLES extract_rotation_angles(uint32 matrix, uint32 cache)
{
    FUNCTION_MARKER(0x8002F310u, "SLES_008.65");
    POLAR_VECTOR planar = vector_polar(r_s16(matrix + 16), r_s16(matrix + 12));
    ROTATION_ANGLES angles = {.yaw = planar.angle};
    if (cache) w_u16(matrix + 70, angles.yaw);
    angles.pitch = (uint16)(0u - angle_atan2(planar.distance, r_s16(matrix + 14)));
    if (cache) w_u16(matrix + 72, angles.pitch);
    SHORT_VECTOR row = {r_s16(matrix), r_s16(matrix + 2), r_s16(matrix + 4)};
    rotate_short_pair(&row.x, &row.z, 0u - angles.yaw);
    ob_native_pump();
    if (cache) angles.pitch = r_u16(matrix + 72);
    rotate_short_pair(&row.z, &row.y, 0u - angles.pitch);
    ob_native_pump();
    angles.roll = (uint16)angle_atan2(row.x, row.y);
    if (cache)
    {
        w_u16(matrix + 74, angles.roll);
        angles.yaw = r_u16(matrix + 70);
        angles.pitch = r_u16(matrix + 72);
    }
    return angles;
}

ROTATION_ANGLES geometry_angles(uint32 matrix)
{
    FUNCTION_MARKER(0x8002F284u, "SLES_008.65");
    uint32 flags = r_u32(matrix + 48);
    if (flags & 1u)
        return (ROTATION_ANGLES){r_u16(matrix + 70), r_u16(matrix + 72), r_u16(matrix + 74)};
    if (flags & 2u)
        return extract_rotation_angles(matrix, 0);
    return (ROTATION_ANGLES){0};
}

uint32 set_geometry_angles(uint32 matrix, ROTATION_ANGLES angles)
{
    FUNCTION_MARKER(0x8002FA40, "SLES_008.65");
    w_u16(matrix + 70, angles.yaw);
    w_u16(matrix + 72, angles.pitch);
    w_u16(matrix + 74, angles.roll);
    uint32 flags = (r_u32(matrix + 48) & 0xFFFFFFE0) | 1;
    w_u32(matrix + 48, flags);
    return flags;
}

uint32 set_geometry_rotation(uint32 matrix, ROTATION_ANGLES angles)
{
    FUNCTION_MARKER(0x8002F594, "SLES_008.65");
    set_geometry_angles(matrix, angles);
    build_rotation_matrix(matrix, angles);
    ob_native_pump();
    uint32 flags = r_u32(matrix + 48);
    w_u16(matrix + 18, 0);
    flags = (flags & 0xFFFFFFE1) | 2;
    w_u32(matrix + 48, flags);
    return flags;
}

uint32 update_velocity_flags(uint32 node)
{
    FUNCTION_MARKER(0x80045ADCu, "SLES_008.65");
    uint32 flags = r_u32(node + 160u);
    if (r_u32(node + 132u) || r_u32(node + 136u) || r_u32(node + 140u))
        flags &= ~0x10u;
    else
        flags |= 0x10u;
    w_u32(node + 160u, flags | 0x20u);
    sub_80045204(node);
    uint32 result = r_u32(node + 160u) & ~0x20u;
    w_u32(node + 160u, result);
    return result;
}

uint32 set_node_velocity(uint32 node, SCENE_VELOCITY velocity)
{
    FUNCTION_MARKER(0x80045A44u, "SLES_008.65");
    w_u32(node + 132u, velocity.x);
    w_u32(node + 136u, velocity.y);
    w_u32(node + 140u, velocity.z);
    return update_velocity_flags(node);
}

SCENE_VELOCITY node_velocity(uint32 node)
{
    FUNCTION_MARKER(0x80045410u, "SLES_008.65");
    return (SCENE_VELOCITY){r_u32(node + 132u), r_u32(node + 136u), r_u32(node + 140u)};
}

SCENE_VELOCITY rotate_velocity_y(SCENE_VELOCITY velocity, uint32 angle)
{
    uint32 index = ((angle & 0xFFFFu) + 8u) >> 4;
    sint32 sine = angle_sine_q14[index];
    sint32 cosine = angle_sine_q14[ANGLE_QUARTER_SAMPLES + index];
    sint64 x = (sint32)velocity.x;
    sint64 z = (sint32)velocity.z;
    /* round each q14 term before adding */
    velocity.x = (uint32)((x * cosine) >> 14) + (uint32)((z * sine) >> 14);
    velocity.z = (uint32)((x * -sine) >> 14) + (uint32)((z * cosine) >> 14);
    return velocity;
}

SCENE_VECTOR transform_vector_q14(SCENE_VECTOR vector, uint32 matrix)
{
    FUNCTION_MARKER(0x80029B70u, "SLES_008.65");
    uint32 components[3];
    for (uint32 column = 0; column < 3; ++column)
    {
        uint32 axis = matrix + column * 2;
        uint32 x = (uint32)(((sint64)(sint32)vector.x * r_s16(axis)) >> 14);
        uint32 y = (uint32)(((sint64)(sint32)vector.y * r_s16(axis + 6)) >> 14);
        uint32 z = (uint32)(((sint64)(sint32)vector.z * r_s16(axis + 12)) >> 14);
        components[column] = x + y + z;
    }
    return (SCENE_VECTOR){components[0], components[1], components[2]};
}

static uint32 checked_component_sum(uint32 first, uint32 second)
{
    uint32 result = first + second;
    if ((~(first ^ second) & (first ^ result) & 0x80000000u) != 0)
        return ob_native_missing_value(0x80029CD0u, "Original signed ADD overflow");
    return result;
}

SCENE_VECTOR inverse_transform_vector_q14(SCENE_VECTOR vector, uint32 matrix)
{
    FUNCTION_MARKER(0x80029CD0u, "SLES_008.65");
    uint32 components[3];
    for (uint32 row = 0; row < 3; ++row)
    {
        uint32 axis = matrix + row * 6;
        uint32 x = (uint32)(((sint64)(sint32)vector.x * r_s16(axis)) >> 14);
        uint32 y = (uint32)(((sint64)(sint32)vector.y * r_s16(axis + 2)) >> 14);
        uint32 sum = checked_component_sum(y, x);
        uint32 z = (uint32)(((sint64)(sint32)vector.z * r_s16(axis + 4)) >> 14);
        components[row] = checked_component_sum(z, sum);
    }
    return (SCENE_VECTOR){components[0], components[1], components[2]};
}

uint32 update_node_position(uint32 node, uint32 time)
{
    FUNCTION_MARKER(0x800455DCu, "SLES_008.65");
    uint32 flags = r_u32(node + 160);
    uint32 cached_time = (flags & 2) ? r_u32(node + 104) : 0;
    if ((flags & 2) && time == cached_time)
    {
        uint32 previous = r_u32(node + 76);
        if (time != previous)
            return ob_advance_object(node, time, previous);
        return previous;
    }
    ob_advance_object(node, time, cached_time);
    uint32 parent = r_u32(node + 24);
    if (parent)
    {
        sub_800454BC(parent);
        update_node_position(parent, time);
        SCENE_POSITION offset = {r_u32(node + 92), r_u32(node + 96), r_u32(node + 100)};
        if (!(r_u32(parent + 160) & 4))
            offset = transform_vector_q14(offset, parent + 54);
        uint32 x = r_u32(parent + 120) + offset.x;
        w_u32(node + 120, x);
        w_u32(node + 108, (uint32)((sint32)x >> 8));
        uint32 y = r_u32(parent + 124) + offset.y;
        w_u32(node + 124, y);
        w_u32(node + 112, (uint32)((sint32)y >> 8));
        uint32 z = r_u32(parent + 128) + offset.z;
        w_u32(node + 128, z);
        w_u32(node + 116, (uint32)((sint32)z >> 8));
    }
    else
    {
        SCENE_POSITION position = {r_u32(node + 80), r_u32(node + 84), r_u32(node + 88)};
        SCENE_POSITION precise = {r_u32(node + 92), r_u32(node + 96), r_u32(node + 100)};
        w_u32(node + 108, position.x);
        w_u32(node + 112, position.y);
        w_u32(node + 116, position.z);
        w_u32(node + 120, precise.x);
        w_u32(node + 124, precise.y);
        w_u32(node + 128, precise.z);
    }
    flags = r_u32(node + 160) | 2;
    w_u32(node + 104, time);
    w_u32(node + 160, flags);
    return flags;
}

SCENE_POSITION node_world_position(uint32 node, uint32 time)
{
    FUNCTION_MARKER(0x80045378u, "SLES_008.65");
    update_node_position(node, time);
    return (SCENE_POSITION){r_u32(node + 108), r_u32(node + 112), r_u32(node + 116)};
}

SCENE_POSITION advance_node_position(uint32 node, uint32 time)
{
    FUNCTION_MARKER(0x800453C4u, "SLES_008.65");
    ob_advance_object(node, time, 0);
    return (SCENE_POSITION){r_u32(node + 80), r_u32(node + 84), r_u32(node + 88)};
}

uint32 set_node_position(uint32 node, SCENE_POSITION position, uint32 time)
{
    FUNCTION_MARKER(0x800458B4u, "SLES_008.65");
    w_u32(node + 72, time);
    w_u32(node + 76, time);
    w_u32(node + 80, position.x);
    w_u32(node + 84, position.y);
    w_u32(node + 88, position.z);
    w_u32(node + 92, position.x << 8);
    w_u32(node + 96, position.y << 8);
    w_u32(node + 100, position.z << 8);
    ob_invalidate_object_position(node);
    w_u32(node + 160, r_u32(node + 160) | 0x40u);
    sub_80045204(node);
    uint32 flags = r_u32(node + 160) & ~0x40u;
    w_u32(node + 160, flags);
    return flags;
}
