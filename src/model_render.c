#include "hd.h"
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "heap_blocks.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "archive_files.h"
#include "frame.h"
#include "texture.h"
#include "session.h"
#include "sound.h"
#include "native_cd_toc.h"
#include "native_runtime.h"
#include "profiler.h"
#include "game_clock.h"
#include "movies.h"
#include "psx.h"
#include "actor_slots.h"
#include "game_camera.h"
#include "collision_slots.h"
#include "world_grid.h"
#include "results.h"
#include "fixed_angles.h"
#include "actors.h"
#include "background.h"
#include "native_heap.h"
#include "native_timers.h"
#include "navigation.h"
#include "controls.h"
#include "loading.h"
#include "weapons.h"
#include "view_clipping.h"
#include "model_files.h"
#include "polygon_packets.h"
#include "viewport.h"
#include "model_render.h"
#include "native_card.h"
#include "menu.h"
#include "scene_events.h"
#include "psx_gpu.h"
#include "xport_trace.h"

uint32 draw_projected_model(const MODEL_DRAW *draw)
{
    FUNCTION_MARKER(0x80039100, "SLES_008.65");
    MATRIX model_rotation = {0};
    MATRIX projected_model = {0};
    const SHAPE_TRANSFORM *transform = draw->cell ? NULL : &scene_shape(draw->shape)->transform;
    clip_queue.object_count = 0;
    clip_queue.view_count = 0;
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 column = 0; column < 3; ++column)
        {
            sint16 element = draw->cell ? draw->cell->rotation->m[column][row] : transform->basis.m[column][row];
            model_rotation.m[row][column] = element >> 2;
        }
    }
    geometry_heap.render_mark = geometry_heap.low;
    if (!draw->cell && transform->flags & 0x100)
        projected_model = view_rotation;
    else
    {
        MulMatrix0(&view_rotation, &model_rotation, &projected_model);
        native_pump();
    }
    for (uint32 column = 0; column < 3; ++column)
    {
        projected_model.m[1][column] = (sint16)-projected_model.m[1][column];
    }
    uint32 scale = ((uint32)(draw->cell ? 256 : transform->scale) * draw->model->header.scale) >> 8;
    if ((uint16)scale > 0xFF00)
        scale = 0xFF00;
    scale &= 0xFFFF;
    if (!scale)
    {
        /* Original break 7 rejects division by a zero model scale */
        return native_missing_value(0x80039100, "Zero model scale division");
    }
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        sint32 coordinate = draw->position[axis];
        uint32 quotient = ((sint32)(((uint32)coordinate << 8) + (uint32)(coordinate <= 0 ? ((sint32)(0 - scale) >> 1) : (sint32)(scale >> 1)))) / (sint32)scale;
        if (axis == 1)
            quotient = 0 - quotient;
        projected_model.t[axis] = quotient;
    }
    uint32 shift = projection_fit_translation(&projected_model);
    if (!scene_clip.nesting)
    {
        geometry_scratch_remaining = 960;
    }
    mesh_allocate_projected(draw->model);
    if (shift)
    {
        for (uint32 row = 0; row < 3; ++row)
        {
            for (uint32 column = 0; column < 3; ++column)
            {
                projected_model.m[row][column] >>= shift;
            }
        }
    }
    MATRIX lighting = {0};
    MulMatrix0(&light_directions, &model_rotation, &lighting);
    native_pump();
    SetLightMatrix(&lighting);
    native_pump();
    model_lighting = lighting;
    SetRotMatrix(&projected_model);
    native_pump();
    SetTransMatrix(&projected_model);
    native_pump();
    SetGeomScreen(scene_clip.focal_length);
    load_model_vertices(draw->model);
    hd_terrain_begin(draw);
    project_model_vertices(draw->model);
    SetGeomScreen(scene_clip.scaled_focal_length);
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 column = 0; column < 3; ++column)
        {
            model_rotation.m[row][column] = projected_model.m[column][row];
        }
    }
    SetRotMatrix(&model_rotation);
    uint32 z = (uint16) - (projected_model.t[2] >> 1);
    xport_gte_write_data(0, ((uint16) - (projected_model.t[0] >> 1)) | (uint32)((uint16) - (projected_model.t[1] >> 1)) << 16);
    xport_gte_write_data(1, z);
    xport_gte_execute(0x486012);
    SHORT_VECTOR eye;
    eye.x = (sint16)xport_gte_read_data(25);
    eye.y = (sint16)xport_gte_read_data(26);
    eye.z = (sint16)xport_gte_read_data(27);
    mesh_filter_streams(draw->model, draw->flags, eye, shift << 1 | 1);
    uint32 flags = draw->flags;
    mesh_state.object_flags = (uint16)flags;
    mesh_state.set_flags = (uint16)((flags & 0x600) >> 2 | flags & 0x6000);
    mesh_state.keep_flags = (uint16) ~((flags & 0x1800) >> 4);
    if (!(flags & 1))
        draw_ordered_mesh(draw->model, draw);
    /* The original 3979C branch is an empty function */
    uint32 result = geometry_heap.render_mark;
    geometry_heap.low = result;
    return result;
}

static sint32 divide_model_scale(sint32 value, uint16 scale)
{
    if (!scale)
        xport_mips_break(7);
    return ((sint32)(((uint32)value << 8) + (uint32)((value <= 0 ? -scale : (sint32)scale) >> 1))) / scale;
}

static uint32 build_shape_planes(const MODEL_DRAW *draw)
{
    SHAPE_TRANSFORM *transform = &scene_shape(draw->shape)->transform;
    return build_object_planes(draw, transform->position, transform->scale);
}

void draw_model_record(MODEL_DRAW *draw)
{
    FUNCTION_MARKER(0x8003858c, "SLES_008.65");
    const MODEL_RESOURCE *model;
    sint32 eye_shift;
    sint16 inherited_clip;
    sint8 draw_mode;
    sint32 transform_flags;
    uint32 translation_x;
    uint32 translation_y;
    uint32 translation_z;
    sint32 within_x_limit;
    sint32 scaled_z;
    sint32 max_magnitude;
    sint32 abs_y;
    sint32 y_larger;
    sint32 abs_z;
    sint32 z_larger;
    sint32 fits_eye;
    sint32 scaled_x;
    sint32 scaled_y;
    sint32 eye_z;
    model = draw->model;
    gpu_packets.order_slot = (sint16)draw->order_slot;
    eye_shift = 0;
    if (gpu_packets.limit - gpu_packets.cursor >= (sint32)((uint32)model->header.polygons << 6))
    {
        if ((model->header.flags & 0x20) != 0)
        {
            draw_model_variant(draw);
            return;
        }
        if ((draw->mode & 1) == 0)
        {
            draw_projected_model(draw);
            clip_sources.inherited = 0;
            return;
        }
        if ((sint32)scene_clip.nesting)
        {
            if (!(sint16)clip_sources.inherited && !draw->plane_count && ((sint32)(((sint32)scene_clip.object_z_limit) * (uint32)((uint16)model->header.scale))) >> 8 < (sint32)draw->position[2])
            {
                goto LABEL_14;
            }
        }
        else if (!draw->plane_count && ((sint32)(((sint32)scene_clip.object_z_limit) * (uint32)((uint16)model->header.scale))) >> 8 < (sint32)draw->position[2])
        {
            clip_sources.inherited = 0;
        LABEL_14:
            draw_projected_model(draw);

            return;
        }
        geometry_heap.render_mark = (sint32)geometry_heap.low;
        geometry_alloc_low(528);
        clip_queue.object_count = 0;
        if ((sint32)scene_clip.nesting)
        {
            inherited_clip = (sint16)clip_sources.inherited;
            if ((sint16)clip_sources.inherited || draw->plane_count)
            {
                uint32 rejected = build_shape_planes(draw);
                native_pump();
                if (rejected)
                {
                    clip_sources.inherited = inherited_clip;
                    return;
                }
                clip_sources.inherited = inherited_clip;
            }
        }
        else if (draw->plane_count)
        {
            uint32 rejected = build_shape_planes(draw);
            native_pump();
            if (rejected)
                return;
        }
        else
        {
            clip_sources.inherited = 0;
        }
        draw_mode = draw->mode;
        SHAPE_TRANSFORM *transform = &scene_shape(draw->shape)->transform;
        draw->mode = (uint8)model->header.mode;
        SCENE_POSITION saved_position = transform->position;
        transform_flags = transform->flags;
        MATRIX basis;
        if (transform_flags & 0x100)
            basis = scene_camera.basis;
        else
        {
            transform->flags = transform_flags & ~32;
            basis = compose_geometry(&transform->basis, transform_flags);
            native_pump();
        }
        transform->flags |= 32;
        SCENE_POSITION translated = {draw->position[0], 0 - draw->position[1], draw->position[2]};
        uint16 scale = clamp_model_scale(((uint32)transform->scale * draw->model->header.scale) >> 8);
        native_pump();
        MATRIX scaled_model = project_model_transform(&basis, translated);
        clip_queue.view_count = 0;
        model_translation.x = divide_model_scale(scaled_model.t[0], scale);
        model_translation.y = divide_model_scale(scaled_model.t[1], scale);
        model_translation.z = divide_model_scale(scaled_model.t[2], scale);
        scene_clip.scaled_far_z = divide_model_scale((sint32)scene_clip.far_z, scale);
        uint32 culled = 0;
        if (draw_mode & 1)
        {
            translation_x = (sint32)model_translation.x;
            if (((sint32)model_translation.x) < 0)
                translation_x = (sint32)(0u - ((sint32)model_translation.x));
            translation_y = (sint32)model_translation.y;
            if (((sint32)model_translation.y) < 0)
                translation_y = (sint32)(0u - ((sint32)model_translation.y));
            translation_z = (sint32)model_translation.z;
            within_x_limit = translation_x < (sint32)scene_clip.object_xy_limit;
            if (((sint32)model_translation.z) < 0)
                translation_z = (sint32)(0u - ((sint32)model_translation.z));
            if (within_x_limit && translation_y < (sint32)scene_clip.object_xy_limit && translation_z < (sint32)scene_clip.object_z_limit)
            {
                scene_clip.positive_y = scene_clip.negative_y = 32760;
                scene_clip.right = scene_clip.left = 32760;
                scene_clip.far_distance = scene_clip.near_distance = 32760;
                culled = build_view_planes(draw->model);
                native_pump();
            }
        }
        if (culled)
        {
            transform->position = saved_position;
        }
        else
        {
            MATRIX model_rotation = {0};
            for (uint32 row = 0; row < 3; ++row)
            {
                for (uint32 column = 0; column < 3; ++column)
                {
                    model_rotation.m[row][column] = transform->basis.m[column][row] >> 2;
                }
            }
            MATRIX lighting = {0};
            MulMatrix0(&light_directions, &model_rotation, &lighting);
            native_pump();
            model_lighting = lighting;
            SetLightMatrix(&model_lighting);
            native_pump();
            if (!(sint32)scene_clip.nesting)
            {
                geometry_scratch_remaining = 960;
            }
            mesh_allocate_clipped(draw->model);
            scaled_x = divide_model_scale((sint32)translated.x, scale);
            scaled_y = divide_model_scale((sint32)translated.y, scale);
            scaled_z = divide_model_scale((sint32)translated.z, scale);
            max_magnitude = scaled_x;
            eye_z = scaled_z;
            if (scaled_x < 0)
                max_magnitude = 0u - scaled_x;
            abs_y = scaled_y;
            y_larger = max_magnitude < scaled_y;
            if (scaled_y < 0)
            {
                abs_y = 0u - scaled_y;
                y_larger = max_magnitude < ((sint32)(0u - scaled_y));
            }
            if (y_larger)
                max_magnitude = abs_y;
            abs_z = scaled_z;
            z_larger = max_magnitude < scaled_z;
            if (scaled_z < 0)
            {
                abs_z = 0u - scaled_z;
                z_larger = max_magnitude < ((sint32)(0u - scaled_z));
            }
            fits_eye = max_magnitude < 18901;
            if (!z_larger)
                goto LABEL_104;
            max_magnitude = abs_z;
            while (1)
            {
                fits_eye = max_magnitude < 18901;
            LABEL_104:
                max_magnitude >>= 1;

                if (fits_eye)
                    break;
                ++eye_shift;
                scaled_x >>= 1;
                eye_z >>= 1;
                scaled_y >>= 1;
            }

            SHORT_VECTOR to_eye = {(sint16) - (sint16)scaled_x, (sint16) - (sint16)scaled_y, (sint16) - (sint16)eye_z};
            sint16 components[3];
            for (uint32 row = 0; row < 3; ++row)
            {
                SHORT_VECTOR normal = {basis.m[row][0], basis.m[row][1], basis.m[row][2]};
                dot_product_q14(to_eye, normal, &components[row]);
            }
            native_pump();
            SHORT_VECTOR eye = {components[0], components[1], components[2]};
            mesh_filter_streams(draw->model, draw->flags, eye, eye_shift);
            uint32 projection_shift = model_prepare_projection(&scaled_model);
            SetRotMatrix(&model_projection);
            native_pump();
            SetTransMatrix(&model_projection);
            native_pump();
            load_model_vertices(draw->model);
            if ((sint16)clip_queue.view_count)
            {
                draw->mode = (uint8)(draw->mode | 0x40);
                project_view_points(model);
                native_pump();
            }
            else if ((sint16)clip_queue.object_count)
            {
                draw->mode = (uint8)(draw->mode | 0x40);
                project_object_points(model);
                native_pump();
            }
            else
            {
                hd_terrain_begin(draw);
                project_model_vertices(draw->model);
            }
            mesh_state.object_flags = draw->flags;
            mesh_state.set_flags = (uint16)((uint16)((sint16)mesh_state.object_flags & 0x600) >> 2 | (sint16)mesh_state.object_flags & 0x6000);
            mesh_state.keep_flags = (uint16) ~((uint16)((sint16)mesh_state.object_flags & 0x1800) >> 4);
            if (projection_shift)
                shift_object_planes(projection_shift);
            if ((draw->flags & 1) != 0)
            {
                native_pump();
            }
            else if ((draw->mode & 0x40) != 0)
            {
                draw_clipped_mesh(draw->model, draw);
                native_pump();
            }
            else
            {
                draw_ordered_mesh(draw->model, draw);
            }
            transform->position = saved_position;
            restore_render_mark();
            native_pump();
        }
    }
}

sint32 draw_ordered_mesh(const MODEL_RESOURCE *model, const MODEL_DRAW *draw)
{
    FUNCTION_MARKER(0x80039808, "SLES_008.65");
    build_geometry_order(model);
    return draw_mesh_polygons(draw);
}

MATRIX project_model_transform(MATRIX *basis, SCENE_POSITION translation)
{
    for (uint32 row = 0; row < 3; ++row)
    {
        basis->m[row][1] = (sint16)-basis->m[row][1];
    }
    return scale_view_transform(basis, translation);
}

sint32 draw_model_variant(const MODEL_DRAW *draw)
{
    FUNCTION_MARKER(0x800415e4, "SLES_008.65");
    const MODEL_RESOURCE *model;
    uint32 model_scale;
    sint32 numerator_x;
    sint32 rounding_x;
    sint32 rounded_x;
    sint32 numerator_y;
    sint32 rounding_y;
    sint32 numerator_z;
    sint32 rounding_z;
    sint32 scaled_z;
    sint32 result;
    uint32 vertex_bytes;
    MATRIX projection = scene_identity;
    projection.m[1][1] = (sint16)-projection.m[1][1];
    model = draw->model;
    uint32 cell_scale = draw->cell ? 256 : scene_shape(draw->shape)->transform.scale;
    model_scale = (cell_scale * model->header.scale) >> 8;
    if ((uint16)model_scale > 0xFF00)
        model_scale = model_scale & ~(65535 << 0) | ((0u - 256) & 65535) << 0;
    numerator_x = (uint32)((sint32)draw->position[0]) << (uint32)8;
    if ((sint32)draw->position[0] <= 0)
        rounding_x = (sint32)(0 - (uint32)((uint16)model_scale)) >> 1;
    else
        rounding_x = (uint16)model_scale >> 1;
    rounded_x = (uint32)numerator_x + (uint32)rounding_x;
    if (!((uint16)model_scale))
        return (sint32)native_missing_value(0x800415E4, "BREAK 7 signed division by zero");
    projection.t[0] = rounded_x / (uint16)model_scale;
    numerator_y = (uint32)((sint32)draw->position[1]) << (uint32)8;
    if ((sint32)draw->position[1] <= 0)
        rounding_y = (sint32)(0 - (uint32)((uint16)model_scale)) >> 1;
    else
        rounding_y = (uint16)model_scale >> 1;
    projection.t[1] = 0u - ((sint32)((uint32)numerator_y + (uint32)rounding_y)) / (uint16)model_scale;
    numerator_z = (uint32)((sint32)draw->position[2]) << (uint32)8;
    if ((sint32)draw->position[2] <= 0)
        rounding_z = (sint32)(0 - (uint32)((uint16)model_scale)) >> 1;
    else
        rounding_z = (uint16)model_scale >> 1;
    scaled_z = (sint32)((uint32)numerator_z + (uint32)rounding_z) / (uint16)model_scale;
    projection.t[2] = scaled_z;
    result = (uint32)scaled_z < (scene_clip.focal_length >> 1) + 10;
    if ((uint32)scaled_z >= (scene_clip.focal_length >> 1) + 10)
    {
        uint32 shift = projection_fit_translation(&projection);
        SetGeomScreen(scene_clip.focal_length);
        for (uint32 i = 0; i < 3; ++i)
        {
            projection.m[i][i] >>= shift;
        }
        SetRotMatrix(&projection);
        native_pump();
        SetTransMatrix(&projection);
        native_pump();
        vertex_bytes = 4 * model->header.vertices;
        if (vertex_bytes >= (sint32)geometry_scratch_remaining)
        {
            geometry_alloc_low(vertex_bytes);
        }
        else
        {
            geometry_scratch_remaining -= vertex_bytes;
        }
        mesh_state.vertex_count = model->header.vertices;
        load_model_vertices(model);
        hd_terrain_begin(draw);
        project_model_vertices(model);
        if (!scene_clip.nesting)
            gpu_packets.tail = mesh_order_head();
        uint32 saved_tag = *gpu_packets.tail;
        uint32 pose = hd_pose(draw);
        uint32 count = model->header.polygons;
        for (uint32 i = 0; i < count; ++i)
        {
            const MESH_FACE *face = &model->faces[i];
            uint32 xy[4];
            for (uint32 corner = 0; corner < 4; ++corner)
            {
                uint32 index = face->vertices[corner];
                if (index >= mesh_state.vertex_count)
                    return native_missing_value(0x800415E4, "variant quad index");
                xy[corner] = mesh_buffers.sequence.xy[index];
            }
            uint32 flags = 2 | face->flags & 0x100;
            uint8 *packet = gpu_packets.cursor;
            emit_material_face(&gpu_packets, xy, 4, flags, &face->material, NULL, NULL, FACE_VARIANT);
            hd_face(pose, face, flags, packet, NULL);
        }
        *gpu_packets.tail = *gpu_packets.tail & 0xFF000000 | saved_tag & 0xFFFFFF;
        SetGeomScreen(scene_clip.scaled_focal_length);
        native_pump();
        return 0;
    }
    return result;
}

uint32 draw_clipped_mesh(const MODEL_RESOURCE *descriptor, const MODEL_DRAW *draw)
{
    FUNCTION_MARKER(0x800397AC, "SLES_008.65");
    build_geometry_order(descriptor);
    uint32 result = clip_queue.view_count ? mesh_draw_view_clipped(descriptor, draw) : mesh_draw_object_clipped(descriptor, draw);
    native_pump();
    return result;
}

uint32 model_enqueue(const MODEL_SUBMISSION *submission, uint32 cull, uint32 partial_mode)
{
    FUNCTION_MARKER(0x80041D7C, "SLES_008.65");
    uint32 object = submission->shape;
    scene_shape(object)->flags = (uint16)(scene_shape(object)->flags & 0xBFFF);
    MODEL_VIEW view = model_view_position(scene_shape(submission->shape)->transform.position);
    uint32 partial = 0;
    if (cull)
    {
        RESOURCE_SLOT *handle = acquire_resource_by_id(submission->handle);
        const MODEL_RESOURCE *model = handle->block->model;
        uint32 scale = ((uint32)scene_shape(submission->shape)->transform.scale * model->header.scale) >> 8;
        if ((uint16)scale > 0xFF00)
            scale = 0xFF00;
        sint32 radius = (sint32)((uint32)model->header.radius * (uint16)scale) >> 8;
        memory_release_reference(handle);
        if ((sint32)view.position.z < (sint32)(scene_clip.near_z - radius) || (sint32)(scene_clip.far_z + radius) < (sint32)view.position.z)
            return 1;
        sint32 vertical = (uint32)(((sint64)(sint32)view.position.z * scene_clip.vertical.z) >> 14) + (uint32)(((sint64)((sint32)view.position.y < 0 ? (sint32)(0u - (sint32)view.position.y) : (sint32)view.position.y) * scene_clip.vertical.y) >> 14);
        if (vertical >= radius)
            return 0;
        sint32 horizontal = (uint32)(((sint64)(sint32)view.position.z * scene_clip.horizontal.z) >> 14) + (uint32)(((sint64)((sint32)view.position.x < 0 ? (sint32)(0u - (sint32)view.position.x) : (sint32)view.position.x) * scene_clip.horizontal.x) >> 14);
        if (hd_margin() && scene_clip.focal_length && (sint32)view.position.z > 0)
            horizontal -= (sint32)((sint64)hd_margin() * (sint32)view.position.z / scene_clip.focal_length);
        if (horizontal >= radius)
            return 0;
        if (radius < (horizontal < 0 ? (sint32)(0u - horizontal) : horizontal))
        {
            partial = radius >= (vertical < 0 ? (sint32)(0u - vertical) : vertical);
        }
        else
            partial = 1;
    }
    else
        partial = partial_mode != 0;
    uint32 bytes = 56 + 8 * clip_sources.active;
    if (model_queue.remaining < bytes)
    {
        model_queue.remaining = 5600;
        uint32 allocated = geometry_alloc_high(5600);
        native_pump();
        if (!allocated)
            return 0;
    }
    model_queue.remaining -= bytes;
    if (model_queue.count >= MODEL_QUEUE_CAPACITY)
        return native_missing_value(0x80041D7C, "model queue capacity");
    MODEL_NODE *node = &model_queue.nodes[model_queue.count];
    MODEL_DRAW draw = {
        .mode = (uint8)partial, .flags = submission->flags, .order_slot = (uint16)gpu_packets.order_slot, .position = {view.position.x, view.position.y, view.position.z},
                   .shape = submission->shape, .polygon_index = submission->polygon_index
    };
    node->model_id = submission->handle;
    node->draw = draw;
    node->nearer = NULL;
    node->farther = NULL;
    VECTOR squares;
    Square0(&view.rotated, &squares);
    native_pump();
    uint32 distance = SquareRoot0((sint32)((uint32)squares.vx + (uint32)squares.vy + (uint32)squares.vz));
    native_pump();
    node->distance = distance << view.shift;
    node->draw.plane_count = clip_sources.active;
    if (node->draw.plane_count)
    {
        clip_planes_copy(node->draw.planes);
        native_pump();
    }
    if (model_queue.count)
        insert_depth_node(model_queue.root, node);
    else
        model_queue.root = node;
    return ++model_queue.count;
}

uint32 model_queue_draw(void)
{
    FUNCTION_MARKER(0x800423d8, "SLES_008.65");
    uint32 flags = scene_camera.flags & ~0x20;
    scene_camera.flags = flags;
    if (model_queue.count)
        return model_tree_draw(model_queue.root);
    return flags;
}

uint32 model_draw_immediate(const MODEL_SUBMISSION *submission, uint32 cull, uint32 partial_mode)
{
    FUNCTION_MARKER(0x80042B54, "SLES_008.65");
    MODEL_VIEW view = model_view_position(scene_shape(submission->shape)->transform.position);
    RESOURCE_SLOT *handle = acquire_resource_by_id(submission->handle);
    const MODEL_RESOURCE *model = handle->block->model;
    uint32 partial = 0;
    if (cull)
    {
        uint32 scale = ((uint32)scene_shape(submission->shape)->transform.scale * model->header.scale) >> 8;
        if ((uint16)scale > 0xFF00)
            scale = 0xFF00;
        sint32 radius = (sint32)((uint32)model->header.radius * (uint16)scale) >> 8;
        if ((sint32)view.position.z < (sint32)(scene_clip.near_z - radius))
            goto release_model;
        if ((sint32)(scene_clip.far_z + radius) < (sint32)view.position.z)
            goto release_model;
        sint32 vertical = (uint32)(((sint64)(sint32)view.position.z * scene_clip.vertical.z) >> 14) + (uint32)(((sint64)((sint32)view.position.y < 0 ? (sint32)(0u - (sint32)view.position.y) : (sint32)view.position.y) * scene_clip.vertical.y) >> 14);
        if (radius < vertical)
            goto release_model;
        sint32 horizontal = (uint32)(((sint64)(sint32)view.position.z * scene_clip.horizontal.z) >> 14) + (uint32)(((sint64)((sint32)view.position.x < 0 ? (sint32)(0u - (sint32)view.position.x) : (sint32)view.position.x) * scene_clip.horizontal.x) >> 14);
        if (radius < horizontal)
            goto release_model;
        if ((horizontal < 0 ? (sint32)(0u - horizontal) : horizontal) < radius)
            partial = 1;
        else
        {
            partial = (vertical < 0 ? (sint32)(0u - vertical) : vertical) < radius;
        }
    }
    else
        partial = partial_mode != 0;
    {
        MODEL_DRAW draw = {
            .mode = (uint8)partial, .flags = submission->flags, .order_slot = (uint16)gpu_packets.order_slot, .position = {view.position.x, view.position.y, view.position.z},
                       .model = model, .shape = submission->shape, .polygon_index = submission->polygon_index
        };
        draw.plane_count = clip_sources.active;
        if (draw.plane_count)
        {
            clip_planes_copy(draw.planes);
            native_pump();
        }
        draw_model_record(&draw);
    }
release_model:
    return memory_release_reference(handle);
}

sint32 model_tree_draw(MODEL_NODE *node)
{
    FUNCTION_MARKER(0x80042424, "SLES_008.65");
    if (node->nearer)
        model_tree_draw(node->nearer);
    MODEL_DRAW *draw = &node->draw;
    RESOURCE_SLOT *handle = acquire_resource_by_id(node->model_id);
    draw->model = handle->block->model;
    if (draw->flags & 0x8000)
    {
        draw_indexed_model(draw);
        native_pump();
    }
    else
    {
        draw_model_record(draw);
    }
    draw->model = NULL;
    sint32 result = memory_release_reference(handle);
    native_pump();
    if (node->farther)
        return model_tree_draw(node->farther);
    return result;
}
