#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>

#include "scene_graph.h"
#include "scene_matrices.h"
#include "sound.h"
#include "psx.h"
#include "xport.h"
#include "scene_events.h"
#include "heap_blocks.h"
#include "native_heap.h"
#include "sprite_packets.h"
#include "game_clock.h"
#include "fixed_angles.h"
#include "actor_slots.h"
#include "psx_gpu.h"
#include "collision_slots.h"
#include "navigation.h"
#include "game_camera.h"
#include "archive_files.h"
#include "frame.h"
#include "world_grid.h"
#include "session.h"
#include "results.h"
#include "profiler.h"
#include "native_runtime.h"
#include "actors.h"
#include "native_timers.h"
#include "native_cd_toc.h"
#include "background.h"
#include "loading.h"
#include "psx_spu.h"
#include "controls.h"
#include "movies.h"
#include "native_card.h"
#include "texture.h"

uint32 scene_object_root;

void link_scene_object(SCENE_OBJECT *parent, SCENE_OBJECT *child)
{
    FUNCTION_MARKER(0x800436D4, "SLES_008.65");
    child->parent = parent;
    child->sibling = parent->first;
    parent->first = child;
}

void resolve_shape_links(uint32 root)
{
    FUNCTION_MARKER(0x80044130, "SLES_008.65");
    uint32 current = root;
    uint32 parent = scene_parent(root);
    while (current != 0)
    {
        uint32 identifier = scene_shape(current)->node_id;
        if (identifier != 0)
            scene_shape(current)->node = find_typed_part(parent, SCENE_TRANSFORM, identifier);
        current = next_owned_shape(root, current);
    }
}

uint32 find_typed_part(uint32 parent, SCENE_KIND kind, uint32 identifier)
{
    FUNCTION_MARKER(0x80043824, "SLES_008.65");
    for (SCENE_OBJECT *child = scene_object(parent)->first; child; child = child->sibling)
    {
        if (child->kind != kind)
            continue;
        uint32 result = match_scene_part(child, identifier);
        if (result)
            return result;
    }
    return 0;
}

uint32 match_scene_part(SCENE_OBJECT *object, uint32 identifier)
{
    FUNCTION_MARKER(0x8004389C, "SLES_008.65");
    if (object->identifier == identifier)
        return object->handle;
    for (SCENE_OBJECT *child = object->first; child; child = child->sibling)
    {
        if (child->kind != object->kind)
            continue;
        uint32 result = match_scene_part(child, identifier);
        if (result)
            return result;
    }
    return 0;
}

uint32 next_owned_shape(uint32 root, uint32 object)
{
    FUNCTION_MARKER(0x800441AC, "SLES_008.65");
    SCENE_OBJECT *current = scene_object(object);
    for (SCENE_OBJECT *child = current->first; child; child = child->sibling)
    {
        if (child->kind == SCENE_GEOMETRY)
            return child->handle;
    }
    while (current->handle != root)
    {
        for (SCENE_OBJECT *item = current->sibling; item; item = item->sibling)
        {
            if (item->kind == SCENE_GEOMETRY)
                return item->handle;
        }
        current = current->parent;
    }
    return 0;
}

static uint32 detach_child_list(uint32 object)
{
    SCENE_SHAPE *shape = scene_shape(object);
    uint32 *link = &scene_shape(shape->parent)->child;
    while (*link != object)
    {
        link = &scene_shape(*link)->next;
    }
    uint32 result = shape->next;
    *link = result;
    shape->next = shape->parent = 0;
    return result;
}

uint32 detach_owner_child(uint32 object)
{
    FUNCTION_MARKER(0x8004514C, "SLES_008.65");
    SCENE_NODE *node = scene_node(object);
    SCENE_NODE **link = &node->parent->child;
    while (*link != node)
    {
        link = &(*link)->next;
    }
    *link = node->next;
    uint32 next = node->next ? node->next->handle : 0;
    node->parent = node->next = NULL;
    return next;
}

static uint32 detach_geometry_child(uint32 object)
{
    FUNCTION_MARKER(0x800440E8, "SLES_008.65");
    return detach_child_list(object);
}

static uint32 detach_foreign_geometry_child(uint32 object)
{
    FUNCTION_MARKER(0x800440C8, "SLES_008.65");
    return detach_geometry_child(object);
}

void detach_scene_object(SCENE_OBJECT *child)
{
    FUNCTION_MARKER(0x800436EC, "SLES_008.65");
    SCENE_OBJECT **link = &child->parent->first;
    while (*link != child)
    {
        link = &(*link)->sibling;
    }
    *link = child->sibling;
    child->sibling = child->parent = NULL;
}

void clear_scene_record(SCENE_OBJECT *record)
{
    FUNCTION_MARKER(0x80043CF0, "SLES_008.65");
    invalidate_owner_events(record->handle);
    free_scene_record(record);
}

uint32 unlink_scene_object(uint32 object)
{
    FUNCTION_MARKER(0x80043664, "SLES_008.65");
    SCENE_OBJECT *record = scene_object(object);
    if (record->parent)
        detach_scene_object(record);
    clear_scene_record(record);
    return object;
}

static uint32 destroy_geometry_object(uint32 object)
{
    FUNCTION_MARKER(0x80043FD0, "SLES_008.65");
    uint32 child = scene_shape(object)->child;
    while (child != 0)
    {
        if (scene_parent(child) == object)
            free_geometry_object(child);
        else
            detach_foreign_geometry_child(child);
        child = scene_shape(object)->child;
    }
    uint32 parent = scene_shape(object)->parent;
    if (parent != 0)
        detach_geometry_child(object);
    return unlink_scene_object(object);
}

uint32 free_geometry_object(uint32 object)
{
    FUNCTION_MARKER(0x80044058, "SLES_008.65");
    destroy_geometry_object(object);
    return release_pool_object(object);
}

uint32 free_object_record(uint32 object)
{
    FUNCTION_MARKER(0x800436AC, "SLES_008.65");
    unlink_scene_object(object);
    return release_pool_object(object);
}

uint32 first_scene_child(uint32 parent, SCENE_KIND kind)
{
    FUNCTION_MARKER(0x8004378C, "SLES_008.65");
    for (SCENE_OBJECT *child = scene_object(parent)->first; child; child = child->sibling)
    {
        if (child->kind == kind)
            return child->handle;
    }
    return 0;
}

SCENE_OBJECT *create_scene_record(uint32 handle, uint32 identifier)
{
    FUNCTION_MARKER(0x80043CDC, "SLES_008.65");
    SCENE_OBJECT *record = allocate_scene_record(handle);
    record->identifier = identifier;
    return record;
}

uint32 detach_foreign_node(uint32 object)
{
    FUNCTION_MARKER(0x80045D0C, "SLES_008.65");
    update_node_basis(scene_node(object));
    return detach_owner_child(object);
}

uint32 allocate_scene_object(uint32 parent, uint32 identifier)
{
    FUNCTION_MARKER(0x800435AC, "SLES_008.65");
    uint32 allocated = allocate_pool_object(24);
    init_scene_object(allocated, parent, identifier);
    return allocated;
}

void reset_shape_transform(SHAPE_TRANSFORM *record)
{
    FUNCTION_MARKER(0x8002DC10, "SLES_008.65");
    *record = (SHAPE_TRANSFORM){.scale = 256};
}

static void preload_shape_models(SCENE_TREE_CURSOR *cursor)
{
    FUNCTION_MARKER(0x80044CD4, "SLES_008.65");
    SHAPE_FILE_RECORD file;
    if (cursor->remaining < sizeof(file))
        abort();
    memcpy(&file, cursor->data, sizeof(file));
    cursor->data += sizeof(file);
    cursor->remaining -= sizeof(file);
    if (file.model)
        ensure_resource_loaded(resource_slot(file.model));
    for (uint32 i = 0; i < file.children; ++i)
    {
        preload_shape_models(cursor);
    }
}

static uint32 load_resource_tree(RESOURCE_SLOT *slot)
{
    FUNCTION_MARKER(0x80044C90, "SLES_008.65");
    memory_lock_handle(slot, 1);
    native_pump();
    SCENE_TREE_CURSOR cursor = {slot->block->data, memory_payload_size(slot)};
    preload_shape_models(&cursor);
    uint32 result = memory_unlock_handle(slot, 1);
    native_pump();
    return result;
}

uint32 register_resource_tree(void)
{
    FUNCTION_MARKER(0x80044C58, "SLES_008.65");
    return register_resource_load(RESOURCE_TREE, load_resource_tree);
}

static uint32 init_shape_tree(uint32 shape, uint32 owner, SCENE_TREE_CURSOR *cursor)
{
    FUNCTION_MARKER(0x80043EAC, "SLES_008.65");
    SHAPE_FILE_RECORD file = {0};
    if (cursor)
    {
        if (cursor->remaining < sizeof(file))
            abort();
        memcpy(&file, cursor->data, sizeof(file));
        cursor->data += sizeof(file);
        cursor->remaining -= sizeof(file);
    }
    init_scene_object(shape, owner, file.identifier);
    SCENE_OBJECT *record = scene_object(shape);
    record->kind = SCENE_GEOMETRY;
    SCENE_SHAPE *model = calloc(1, sizeof(*model));
    if (!model)
        abort();
    static uint32 generation;
    model->generation = ++generation;
    record->geometry = model;
    model->model = file.model;
    model->node_id = file.node_id;
    model->attachment = file.attachment;
    model->flags = 128;
    model->scale = 256;
    model->polygon_index = UINT32_MAX;
    reset_shape_transform(&model->transform);
    if (cursor)
    {
        uint32 *link = &model->child;
        for (uint32 count = file.children; count; --count)
        {
            uint32 child = allocate_pool_object(164);
            init_shape_tree(child, shape, cursor);
            SCENE_SHAPE *part = scene_shape(child);
            part->parent = shape;
            *link = child;
            link = &part->next;
        }
    }
    return shape;
}

uint32 create_shape_tree(uint32 owner, RESOURCE_SLOT *slot)
{
    FUNCTION_MARKER(0x80043E3C, "SLES_008.65");
    uint32 shape = allocate_pool_object(164);
    SCENE_TREE_CURSOR cursor = {slot->block->data, memory_payload_size(slot)};
    return init_shape_tree(shape, owner, &cursor);
}

uint32 create_default_shape(uint32 owner)
{
    uint32 shape = allocate_pool_object(164);
    return init_shape_tree(shape, owner, NULL);
}

uint32 create_node_tree(uint32 owner, RESOURCE_SLOT *slot, uint32 time)
{
    FUNCTION_MARKER(0x80044E5C, "SLES_008.65");
    uint32 node = allocate_pool_object(164);
    SCENE_TREE_CURSOR cursor = {slot->block->data, memory_payload_size(slot)};
    return init_node_tree(node, owner, &cursor, time);
}

uint32 create_default_node(uint32 owner, uint32 time)
{
    uint32 node = allocate_pool_object(164);
    return init_node_tree(node, owner, NULL, time);
}

static void update_shape_transform(uint32 shape, uint32 time)
{
    FUNCTION_MARKER(0x800444F4, "SLES_008.65");
    SCENE_SHAPE *model = scene_shape(shape);
    SCENE_NODE *node = scene_node(model->node);
    update_node_basis(node);
    update_node_position(node, time);
    SHAPE_TRANSFORM *transform = &model->transform;
    set_geometry_basis(transform, &node->world_basis);
    set_geometry_translation(transform, node->world);
    transform->origin = model->origin;
    transform->scale = model->scale;
    if (node->flags & 4)
        transform->flags |= 0x100;
    else
        transform->flags &= ~0x100;
}

uint32 submit_shape(uint32 shape, uint32 flags, uint32 options)
{
    FUNCTION_MARKER(0x8004434C, "SLES_008.65");
    uint32 result = scene_shape(shape)->model;
    scene_shape(shape)->draw_flags = (uint16)flags;
    scene_shape(shape)->options = (uint16)options;
    if (result)
    {
        update_shape_transform(shape, view_sample_time);
        MODEL_SUBMISSION submission = {.shape = shape, .flags = (uint16)(flags | scene_shape(shape)->flags), .handle = scene_shape(shape)->model, .polygon_index = scene_shape(shape)->polygon_index};
        if (submission.polygon_index != UINT32_MAX)
            submission.flags |= 0x8000;
        uint32 cull = options >> 1 & 1;
        if (options & 4)
            result = model_draw_immediate(&submission, cull, options & 1);
        else
            result = model_enqueue(&submission, cull, options & 1);
    }
    for (uint32 child = scene_shape(shape)->child; child; child = scene_shape(child)->next)
    {
        result = scene_shape(child)->attachment;
        if (!result)
            result = draw_shape(child, flags & 0xFFFF, options & 0xFFFF);
    }
    return result;
}

uint32 draw_shape(uint32 shape, uint32 flags, uint32 options)
{
    FUNCTION_MARKER(0x800442F0, "SLES_008.65");
    return submit_shape(shape, (uint16)flags, (uint16)options);
}

void draw_shape_children(uint32 shape, uint32 attachment, uint32 flags)
{
    FUNCTION_MARKER(0x80044474, "SLES_008.65");
    if (!shape)
        native_missing_value(0x80044474, "missing parent shape");
    uint16 options = scene_shape(shape)->options | 4;
    for (uint32 child = scene_shape(shape)->child; child; child = scene_shape(child)->next)
    {
        if (scene_shape(child)->attachment == attachment)
            draw_shape(child, flags, options);
    }
}

uint32 init_node_tree(uint32 node, uint32 owner, SCENE_TREE_CURSOR *cursor, uint32 time)
{
    FUNCTION_MARKER(0x80044EDC, "SLES_008.65");
    NODE_FILE_RECORD file = {0};
    if (cursor)
    {
        if (cursor->remaining < sizeof(file))
            abort();
        memcpy(&file, cursor->data, sizeof(file));
        cursor->data += sizeof(file);
        cursor->remaining -= sizeof(file);
    }
    init_scene_object(node, owner, file.identifier);
    scene_object(node)->kind = SCENE_TRANSFORM;
    SCENE_NODE *motion = register_scene_node(node);
    motion->time = motion->advanced = time;
    if (cursor)
        motion->local = (SCENE_POSITION){file.x, file.y, file.z};
    native_pump();
    for (uint32 i = 0; i < 3; ++i)
    {
        motion->precise.axis[i] = motion->local.axis[i] << 8;
    }
    MATRIX basis = identity_q14;
    if (cursor)
    {
        for (uint32 row = 0; row < 3; ++row)
        {
            for (uint32 column = 0; column < 3; ++column)
            {
                basis.m[row][column] = file.basis[row][column];
            }
        }
    }
    store_node_basis(node, &basis);
    native_pump();
    if (basis.m[0][0] == 0x4000 && basis.m[1][1] == 0x4000 && basis.m[2][2] == 0x4000)
        motion->flags |= 8;
    motion->world_basis = identity_q14;
    native_pump();
    motion->flags |= 0x10;
    clear_node_observers(node);
    native_pump();
    if (cursor)
    {
        SCENE_NODE **link = &motion->child;
        for (uint32 count = file.children; count; --count)
        {
            uint32 child = allocate_pool_object(164);
            init_node_tree(child, node, cursor, time);
            *link = scene_node(child);
            (*link)->parent = motion;
            link = &(*link)->next;
        }
    }
    return node;
}

static sint32 destroy_node_tree(uint32 root)
{
    FUNCTION_MARKER(0x80045094, "SLES_008.65");
    SCENE_NODE *node = scene_node(root);
    while (node->child)
    {
        uint32 child = node->child->handle;
        if (scene_parent(child) == root)
            release_node_tree(child);
        else
        {
            detach_foreign_node(child);
            native_pump();
        }
    }
    clear_node_observers(root);
    if (node->parent)
        detach_owner_child(root);
    unregister_scene_node(root);
    return (sint32)unlink_scene_object(root);
}

sint32 release_node_tree(uint32 root)
{
    FUNCTION_MARKER(0x80045124, "SLES_008.65");
    destroy_node_tree(root);
    return (sint32)release_pool_object(root);
}

uint32 init_scene_object(uint32 object, uint32 parent, uint32 identifier)
{
    FUNCTION_MARKER(0x80043600, "SLES_008.65");
    SCENE_OBJECT *record = create_scene_record(object, identifier);
    record->kind = SCENE_GROUP;
    if (parent)
        link_scene_object(scene_object(parent), record);
    return object;
}

uint32 find_scene_part(uint32 parent, uint32 identifier)
{
    FUNCTION_MARKER(0x800437C4, "SLES_008.65");
    for (SCENE_OBJECT *child = scene_object(parent)->first; child; child = child->sibling)
    {
        uint32 result = match_scene_part(child, identifier);
        if (result)
            return result;
    }
    return 0;
}

void set_shape_model(uint32 shape, uint32 geometry)
{
    FUNCTION_MARKER(0x80044080, "SLES_008.65");
    scene_shape(shape)->model = geometry;
}

void set_shape_scale(uint32 object, uint32 value)
{
    FUNCTION_MARKER(0x800440B8, "SLES_008.65");
    scene_shape(object)->scale = ((uint16)value);
}
