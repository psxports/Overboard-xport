#include <stdlib.h>
#include <string.h>

#include "model_files.h"
#include "scene_matrices.h"
#include "heap_blocks.h"
#include "xport.h"
#include "sprite_packets.h"
#include "psx.h"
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
#include "game_camera.h"
#include "weapons.h"
#include "native_heap.h"
#include "fixed_angles.h"
#include "actor_slots.h"
#include "collision_slots.h"
#include "world_grid.h"
#include "results.h"
#include "actors.h"
#include "loading.h"
#include "actor_lifecycle.h"

static MODEL_BRANCH *decode_branch(MODEL_RESOURCE *model, const uint8 *data, uint32 size, uint32 offset, uint32 *used, uint32 depth)
{
    if (!offset)
        return NULL;
    if (depth > 75 || offset & 3 || offset < model->header.tree_offset || offset > size - 12 || *used >= (uint32)model->header.planes + model->header.callbacks)
        abort();
    MODEL_BRANCH *node = &model->tree[(*used)++];
    uint32 links[2];
    memcpy(links, data + offset, 8);
    memcpy(&node->index, data + offset + 8, 2);
    if (!links[0] && !links[1])
    {
        if (!node->index || node->index > (size - offset - 10) / 2)
            abort();
        node->leaf = (const uint16 *)(data + offset + 10);
    }
    else if (links[0] == UINT32_MAX && links[1] == UINT32_MAX)
    {
        node->callback = 1;
        memcpy(&node->argument, data + offset + 10, 2);
    }
    else
    {
        if (node->index >= model->header.planes)
            abort();
        ++model->branch_count;
        node->left = decode_branch(model, data, size, links[0], used, depth + 1);
        node->right = decode_branch(model, data, size, links[1], used, depth + 1);
    }
    return node;
}

MODEL_RESOURCE *decode_geometry(RESOURCE_SLOT *slot)
{
    FUNCTION_MARKER(0x80035618, "SLES_008.65");
    const uint8 *data = slot->block->data;
    uint32 size = memory_payload_size(slot);
    MODEL_HEADER file;
    if (size < sizeof(file))
        abort();
    memcpy(&file, data, sizeof(file));
    if (file.vertices < 3 || file.vertices > MESH_VERTEX_CAPACITY || file.edges > 741 || !file.polygons || file.polygons > file.planes || file.planes > MESH_STREAM_CAPACITY || file.normals > 134 || file.callbacks > 5 || !(file.mode & 2) || file.flags & 64 || file.lod || file.vertex_offset != 80 && file.vertex_offset != 88 || file.edge_offset != file.vertex_offset + file.vertices * 8 || file.face_offset != file.edge_offset + file.edges * 4 || file.plane_offset < file.face_offset || file.plane_offset & 3 || file.plane_offset > size || size - file.plane_offset < 12 * file.planes + 8 * file.normals + 4u * file.polygons || file.normal_offset != file.plane_offset + file.planes * 12 || file.table_offset != file.normal_offset + file.normals * 8 || file.tree_offset != file.table_offset + file.polygons * 4 || size - file.table_offset < file.planes * 4u)
        abort();

    uint32 nodes = file.planes + file.callbacks;
    size_t bytes = sizeof(MODEL_RESOURCE) + nodes * sizeof(MODEL_BRANCH) + file.planes * sizeof(MODEL_PLANE) + file.normals * sizeof(SVECTOR) + file.polygons * sizeof(MESH_FACE) + file.planes;
    MODEL_RESOURCE *model = calloc(1, bytes);
    if (!model)
        abort();
    slot->block->model = model;
    model->header = file;
    if (file.mode & 16)
    {
        if (file.vertex_offset != 88)
            abort();
        memcpy(model->perimeter, data + 80, 8);
    }
    model->vertices = (const SVECTOR *)(data + file.vertex_offset);
    model->edges = (const uint16(*)[2])(data + file.edge_offset);
    model->tree = (MODEL_BRANCH *)(model + 1);
    model->planes = (MODEL_PLANE *)(model->tree + nodes);
    model->normals = (SVECTOR *)(model->planes + file.planes);
    model->faces = (MESH_FACE *)(model->normals + file.normals);
    model->stream_present = (uint8 *)(model->faces + file.polygons);
    memcpy(model->planes, data + file.plane_offset, file.planes * sizeof(MODEL_PLANE));
    memcpy(model->normals, data + file.normal_offset, file.normals * sizeof(SVECTOR));
    uint32 used = 0;
    decode_branch(model, data, size, file.tree_offset, &used, 0);
    for (uint32 i = 0; i < file.planes; ++i)
    {
        uint32 offset;
        memcpy(&offset, data + file.table_offset + i * 4, 4);
        model->stream_present[i] = offset != 0;
        if (i >= file.polygons)
            continue;
        if (offset < file.face_offset || offset & 3 || offset > file.plane_offset - 4)
            abort();
        MESH_FACE *face = &model->faces[i];
        memcpy(face, data + offset, 4);
        uint32 count = face->count;
        if (count < 2 || count > 4 || file.plane_offset - offset < 4 + 4 * count)
            abort();
        memcpy(face->edges, data + offset + 4, count * 2);
        memcpy(face->vertices, data + offset + 4 + count * 2, count * 2);
    }
    return model;
}

static uint32 expand_model_color(uint32 color)
{
    return color & 0xFF000000 | (color & 0x003F3F3F) << 2;
}

static void prepare_face_texture(MESH_FACE *face, const uint8 *data)
{
    uint32 id;
    memcpy(&id, data, 4);
    RESOURCE_SLOT *slot = resource_slot(id);
    uint32 pair = acquire_texture_pair(slot);
    FACE_MATERIAL *material = &face->material;
    memcpy(&material->color, data + 4, 4);
    material->color = expand_model_color(material->color);
    TEXTURE_REGION region = resolve_texture_region(pair);
    uint16 u[4], v[4];
    uint32 wrap_u = 0, wrap_v = 0;
    for (uint32 i = 0; i < face->count; ++i)
    {
        uint16 point[2];
        memcpy(point, data + 8 + 4 * i, 4);
        uint32 x = point[region.swap_axes != 0];
        uint32 y = point[!region.swap_axes];
        u[i] = (uint16)(region.u + ((x * region.width) >> 8));
        v[i] = (uint16)(region.v + ((y * region.height) >> 8));
        if (u[i] >= 256)
            wrap_u = region.width;
        if (v[i] >= 256)
            wrap_v = region.height;
    }
    for (uint32 i = 0; i < face->count; ++i)
    {
        material->uv[i] = (uint8)(u[i] - wrap_u) | ((uint8)(v[i] - wrap_v)) << 8;
    }
    if (face->flags & 0x200)
        material->window = (PSX_RECT){(uint8)region.u, (uint8)region.v, (uint8)region.width, (uint8)region.height};
    memory_release_reference(slot);
    material->page = region.page_clut;
}

static sint16 model_component(sint32 value)
{
    return (sint16)((value + (value < 0 ? -2 : 2)) >> 2);
}

static void convert_model_normal(SVECTOR *normal)
{
    normal->vx = model_component(normal->vx);
    normal->vy = model_component(normal->vy);
    normal->vz = model_component(normal->vz);
}

uint32 load_model_resource(RESOURCE_SLOT *handle)
{
    FUNCTION_MARKER(0x80033528, "SLES_008.65");
    memory_lock_handle(handle, 1);
    MODEL_RESOURCE *model = decode_geometry(handle);
    MODEL_HEADER *header = &model->header;
    const uint8 *data = handle->block->data;
    header->color = expand_model_color(header->color);
    for (uint32 i = 0; i < header->polygons; ++i)
    {
        MESH_FACE *face = &model->faces[i];
        uint32 offset;
        memcpy(&offset, data + header->table_offset + 4 * i, 4);
        offset += 4 + 4 * face->count;
        uint32 available = header->plane_offset - offset;
        uint32 kind = face->flags & 7;
        if (kind == 2)
        {
            if (available < 8 + 4u * face->count)
                abort();
            prepare_face_texture(face, data + offset);
        }
        else
        {
            if (kind != 1 && kind != 4 || available < 4)
                abort();
            FACE_MATERIAL *material = &face->material;
            memcpy(&material->color, data + offset, 4);
            material->color = expand_model_color(material->color);
            if (kind == 4)
            {
                uint32 bytes = face->count * 2;
                if (available < 4 + bytes * (header->normals ? 2 : 1))
                    abort();
                memcpy(material->weights, data + offset + 4, bytes);
                if (header->normals)
                {
                    memcpy(material->normals, data + offset + 4 + bytes, bytes);
                    for (uint32 j = 0; j < face->count; ++j)
                    {
                        if (material->normals[j] >= header->normals)
                            abort();
                    }
                }
            }
        }
    }
    for (uint32 i = 0; i < header->planes; ++i)
    {
        MODEL_PLANE *plane = &model->planes[i];
        convert_model_normal(&plane->normal);
        plane->distance = (sint32)((sint32)(uint32)plane->distance < 0 ? plane->distance - 0x2000u : plane->distance + 0x2000u) >> 14;
    }
    for (uint32 i = 0; i < header->normals; ++i)
    {
        convert_model_normal(&model->normals[i]);
    }
    return memory_unlock_handle(handle, 1);
}

uint32 relocate_model_resource(RESOURCE_SLOT *handle, uint32 previous)
{
    FUNCTION_MARKER(0x80033F24, "SLES_008.65");
    return handle->block->model->branch_count + 4;
}

MODEL_EXTENTS model_extents(uint32 identifier)
{
    FUNCTION_MARKER(0x800C1094, "GAME.BIN");
    RESOURCE_SLOT *slot = acquire_resource_by_id(identifier);
    if (!slot->block || memory_payload_size(slot) < 72)
        abort();
    MODEL_EXTENTS extents;
    extents.width = slot->block->model->header.maximum[0];
    extents.height = slot->block->model->header.maximum[2];
    memory_release_reference(slot);
    return extents;
}

uint32 mesh_allocate_projected(const MODEL_RESOURCE *model)
{
    FUNCTION_MARKER(0x800354C8, "SLES_008.65");
    uint32 count = model->header.vertices;
    mesh_buffers.descriptor = model;
    mesh_state.vertex_count = (uint16)count;
    mesh_state.polygon_count = model->header.polygons;
    mesh_state.edge_count = model->header.edges;
    mesh_state.stream_count = model->header.planes;
    mesh_state.indexed_attributes = model->header.normals;
    uint32 bytes = 4 * count;
    if (bytes >= geometry_scratch_remaining)
        geometry_alloc_low(bytes);
    else
        geometry_scratch_remaining -= bytes;
    uint32 words = mesh_state.polygon_count + 3 * model->header.callbacks;
    if (words > MESH_ORDER_CAPACITY || mesh_state.stream_count > MESH_STREAM_CAPACITY || mesh_state.polygon_count > mesh_state.stream_count)
        return native_missing_value(0x800354C8, "mesh sequence capacity");
    bytes = 2 * words + 3 & ~3;
    if (bytes >= geometry_scratch_remaining)
        geometry_alloc_low(bytes);
    else
        geometry_scratch_remaining -= bytes;
    bytes = 4 * mesh_state.stream_count;
    uint32 result;
    if (bytes >= geometry_scratch_remaining)
        result = geometry_alloc_low(bytes);
    else
    {
        uint32 cursor = 0x1F800400 - geometry_scratch_remaining;
        geometry_scratch_remaining -= bytes;
        result = cursor + bytes;
    }
    return result;
}

uint32 mesh_allocate_clipped(const MODEL_RESOURCE *model)
{
    FUNCTION_MARKER(0x800352b4, "SLES_008.65");
    mesh_state.vertex_count = model->header.vertices;
    mesh_state.polygon_count = model->header.polygons;
    mesh_state.edge_count = model->header.edges;
    mesh_state.stream_count = model->header.planes;
    mesh_state.indexed_attributes = model->header.normals;
    mesh_buffers.descriptor = model;
    return reserve_clipped_geometry(model->header.callbacks, model->header.edge_flags & 1, model->header.max_corners);
}

uint32 reserve_clipped_geometry(uint32 callbacks, uint32 attributes, uint32 attribute_count)
{
    if (mesh_state.vertex_count < 3 || mesh_state.vertex_count > MESH_VERTEX_CAPACITY)
        return native_missing_value(0x800352B4, "clip vertex count");
    uint32 bytes;
    bytes = 24 * mesh_state.vertex_count;
    if (bytes >= geometry_scratch_remaining)
        geometry_alloc_low(bytes);
    else
    {
        geometry_scratch_remaining -= bytes;
    }
    bytes = 44 * mesh_state.edge_count;
    if (bytes >= geometry_scratch_remaining)
        geometry_alloc_low(bytes);
    else
    {
        geometry_scratch_remaining -= bytes;
    }
    uint32 words = mesh_state.polygon_count + 3 * callbacks;
    if (words > MESH_ORDER_CAPACITY || mesh_state.stream_count > MESH_STREAM_CAPACITY || mesh_state.polygon_count > mesh_state.stream_count)
        return native_missing_value(0x800352B4, "mesh sequence capacity");
    bytes = 2 * words + 3 & ~3;
    if (bytes >= geometry_scratch_remaining)
        geometry_alloc_low(bytes);
    else
        geometry_scratch_remaining -= bytes;
    bytes = 4 * mesh_state.stream_count;
    if (bytes >= geometry_scratch_remaining)
        geometry_alloc_low(bytes);
    else
        geometry_scratch_remaining -= bytes;
    if (attributes)
    {
        bytes = 16 * attribute_count;
        if (bytes >= geometry_scratch_remaining)
            geometry_alloc_low(bytes);
        else
        {
            geometry_scratch_remaining -= bytes;
        }
    }
    if (geometry_scratch_remaining <= 528)
    {
        return geometry_alloc_low(528);
    }
    geometry_scratch_remaining -= 528;
    return 0x1F800400 - geometry_scratch_remaining;
}

CLIP_QUEUE_STATE reset_clip_queue(uint32 object, uint32 value)
{
    FUNCTION_MARKER(0x800A1BB4, "GAME.BIN");
    scene_entry(object)->parts.child_time = value;
    return (CLIP_QUEUE_STATE){0};
}

uint16 clamp_model_scale(uint32 scale)
{
    FUNCTION_MARKER(0x8002FA88, "SLES_008.65");
    return (uint16)scale > 0xFF00 ? 0xFF00 : (uint16)scale;
}

uint32 clip_planes_copy(MODEL_CLIP_PLANE *output)
{
    FUNCTION_MARKER(0x80032240, "SLES_008.65");
    if (!clip_sources.active)
        return 1;
    uint32 copied = 0;
    for (uint32 i = 0; i < CLIP_SLOT_COUNT && copied < clip_sources.active; ++i)
    {
        if (clip_sources.occupied[i])
            output[copied++] = clip_sources.slots[i];
    }
    XASSERT(copied == clip_sources.active);
    return 0;
}
