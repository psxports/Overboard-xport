#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>

#include "grid_effects.h"
#include "world_grid.h"
#include "scene_matrices.h"
#include "game_clock.h"
#include "psx.h"
#include "xport.h"
#include "heap_blocks.h"
#include "actor_slots.h"
#include "psx_gpu.h"
#include "native_heap.h"
#include "collision_slots.h"
#include "navigation.h"
#include "game_camera.h"
#include "archive_files.h"
#include "frame.h"
#include "session.h"
#include "results.h"
#include "sound.h"
#include "profiler.h"
#include "fixed_angles.h"
#include "sprite_packets.h"
#include "native_runtime.h"
#include "actors.h"
#include "native_timers.h"
#include "psx_spu.h"
#include "native_cd_toc.h"
#include "loading.h"
#include "background.h"
#include "controls.h"
#include "movies.h"
#include "native_card.h"
#include "texture.h"
#include "menu.h"
#include "weapons.h"
#include "view_clipping.h"
#include "model_render.h"
#include "actor_lifecycle.h"

void clear_effect_workspace(void)
{
    FUNCTION_MARKER(0x8004B3C4, "SLES_008.65");
    memset(world_grid.cell_effects, 0, sizeof(world_grid.cell_effects));
}

uint32 decrement_effect_counter(GRID_EFFECT *effect)
{
    FUNCTION_MARKER(0x8004E680, "SLES_008.65");
    uint32 result = effect->hidden - 1;
    effect->hidden = (uint8)result;
    return result;
}

void release_object_effect(GRID_EFFECT *effect)
{
    FUNCTION_MARKER(0x8004E644, "SLES_008.65");
    detach_object_effect(effect);
    release_pool_object(effect->handle);
    *effect = (GRID_EFFECT){0};
    native_pump();
}

uint32 draw_cell_effects(uint32 cell_index, uint32 options)
{
    FUNCTION_MARKER(0x8004cdf4, "SLES_008.65");
    uint32 result = init_geometry_workspace();
    GRID_EFFECT *first = world_grid.cell_effects[cell_index];
    if (!first)
        return result;
    result = queue_cell_effects(first, options);
    return result ? model_queue_draw() : result;
}

static sint32 grid_cell_divide(sint32 value, sint32 divisor)
{
    if (divisor == 0)
        return (sint32)native_missing_value(0x8004A5C4, "BREAK 7 signed division by zero");
    if (divisor == -1 && (uint32)value == 0x80000000)
        return (sint32)native_missing_value(0x8004A5C4, "BREAK 6 signed division overflow");
    return value / divisor;
}

void update_effect_cells(void)
{
    FUNCTION_MARKER(0x8004A5C4, "SLES_008.65");
    for (GRID_EFFECT *item = world_grid.registered_effects; item; item = item->next)
    {
        uint16 flags = item->flags;
        SCENE_POSITION *position;
        sint32 x, z, cell_x, cell_z, divisor;
        item->flags = flags & 0xFC2F;
        if ((item->flags & 9u) == 1)
            continue;
        if ((flags & 8u) != 0)
            item->flags = flags & 0xFC27 | 1;
        RESOURCE_SLOT *handle = acquire_resource_by_id(scene_shape(item->shape)->model);
        position = world_position_ref(scene_node(scene_shape(item->shape)->node), grid_sample_time);
        x = position->x;
        z = position->z;
        if ((item->flags & 4u) != 0 && grid_heading)
        {
            sint32 period = item->radius;
            sint32 half = period / 2;
            sint32 center = game_camera.target_x;
            if (x < (sint32)((uint32)center - (uint32)half))
                x = (uint32)x + (uint32)period;
            else if ((sint32)((uint32)center + (uint32)half) < x)
                x = (uint32)x - (uint32)period;
            cell_x = grid_cell_divide((sint32)(x + world_grid.origin_x), ((sint32)map_metadata.cell_size));
            center = game_camera.target_z;
            if (z < (sint32)((uint32)center - (uint32)half))
                z = (uint32)z + (uint32)period;
            else if ((sint32)((uint32)center + (uint32)half) < z)
                z = (uint32)z - (uint32)period;
            cell_z = grid_cell_divide((sint32)(world_grid.origin_z - z), (sint32)map_metadata.cell_size);
            item->cell = (uint8)((cell_x & 15) + 16 * (cell_z & 15));
            item->flags |= 0x40;
            item->sector = (uint8)(((sint32)((uint32)cell_x << 16) >> 20) + (uint32)((sint32)((uint32)cell_z << 16) >> 20) * (uint32)(sint32)map_metadata.sector_columns);
        }
        else
        {
            divisor = map_metadata.cell_size;
            cell_z = grid_cell_divide((sint32)(world_grid.origin_z - z), divisor);
            cell_x = grid_cell_divide((sint32)(x + world_grid.origin_x), divisor);
            item->cell = (uint8)(cell_x & 15 | (cell_z & 15u) << 4);
            item->sector = (uint8)(((sint32)((uint32)cell_x << 16) >> 20) + (uint32)((sint32)((uint32)cell_z << 16) >> 20) * (uint32)(sint32)map_metadata.sector_columns);
            if ((item->flags & 2u) == 0 && ((cell_x & 15u) == 0 || (cell_z & 15u) == 0 || (cell_x & 15u) == 15 || (cell_z & 15u) == 15))
                adjust_effect_cell(item, position);
        }
        memory_release_reference(handle);
    }
}

void detach_object_effect(GRID_EFFECT *effect)
{
    FUNCTION_MARKER(0x8004E614, "SLES_008.65");
    unregister_grid_effect(effect);
    unlink_scene_object(effect->handle);
    native_pump();
}

uint32 queue_cell_effects(GRID_EFFECT *first, uint32 options)
{
    FUNCTION_MARKER(0x8004CE64, "SLES_008.65");
    uint32 count = 0, mask = (options | 0x90) & 65535;
    for (GRID_EFFECT *item = first; item; item = item->cell_next)
    {
        if (item->flags & mask)
            continue;
        gpu_packets.order_slot = item->order_slot;
        ++count;
        draw_shape(item->shape, item->flash ? 0x4800 : 0, (item->flags & 2u) == 0);
        item->flash = 0;
        item->flags |= 0x80;
    }
    return count;
}

GRID_EFFECT *create_object_effect(uint32 owner, uint8 kind)
{
    FUNCTION_MARKER(0x8004E518, "SLES_008.65");
    GRID_EFFECT *effect = &scene_entry(owner)->grid_effect;
    XASSERT(!effect->handle);
    effect->handle = allocate_pool_object(56);
    init_object_effect(effect, owner);
    effect->order_slot = kind;
    return effect;
}

void draw_surface_effects(void)
{
    FUNCTION_MARKER(0x8004B634, "SLES_008.65");
    for (GRID_EFFECT *item = world_grid.surface_effects; item; item = item->cell_next)
    {
        if (!(item->flags & 0x400))
            continue;
        uint32 options = item->flash ? 0x4800 : 0;
        item->flash = 0;
        item->flags |= 0x80;
        draw_shape(item->shape, options, 5);
    }
}

void unregister_grid_effect(GRID_EFFECT *effect)
{
    FUNCTION_MARKER(0x8004A410, "SLES_008.65");
    GRID_EFFECT **link = &world_grid.registered_effects;
    while (*link && *link != effect)
    {
        link = &(*link)->next;
    }
    if (!*link)
        native_missing(0x8004A410, 1, effect->handle);
    if (effect->workspace)
    {
        release_pool_object(effect->workspace);
        effect->workspace = 0;
        native_pump();
    }
    *link = effect->next;
    effect->next = NULL;
}

GRID_CELL_POSITION effect_cell_position(uint8 sector, uint8 cell)
{
    FUNCTION_MARKER(0x8004B450, "SLES_008.65");
    sint32 columns = map_metadata.sector_columns;
    if (!columns)
        xport_mips_break(7);
    return (GRID_CELL_POSITION){(uint8)(((uint32)(sector % columns) << 4) + (cell & 15u)), (uint8)(((uint32)(sector / columns) << 4) + (cell >> 4))};
}

void register_grid_effect(GRID_EFFECT *effect)
{
    FUNCTION_MARKER(0x8004A2EC, "SLES_008.65");
    effect->next = world_grid.registered_effects;
    world_grid.registered_effects = effect;
    RESOURCE_SLOT *handle = acquire_resource_by_id(scene_shape(effect->shape)->model);
    const MODEL_RESOURCE *model = handle->block->model;
    uint32 product = model->header.scale * ((model->header.maximum[0] + model->header.maximum[2] - model->header.minimum[0] - model->header.minimum[2]) >> 3);
    if (model->header.flags & 0x40)
        effect->workspace = allocate_pool_object(256);
    memory_release_reference(handle);
    native_pump();
    effect->radius = (sint32)product / 256;
}

void collect_sector_effects(uint32 sector)
{
    FUNCTION_MARKER(0x8004A908, "SLES_008.65");
    GRID_EFFECT *item = world_grid.registered_effects;
    clear_effect_workspace();
    native_pump();
    for (; item; item = item->next)
    {
        if (item->sector != sector || item->hidden)
            continue;
        SCENE_POSITION *position = world_position_ref(scene_node(scene_shape(item->shape)->node), grid_sample_time);
        RESOURCE_SLOT *handle = acquire_resource_by_id(scene_shape(item->shape)->model);
        const MODEL_RESOURCE *model = handle->block->model;
        uint32 outside = classify_object_sphere(position, model);
        native_pump();
        if (!outside)
        {
            if (!(item->flags & 0x40))
            {
                if (item->flags & 2)
                {
                    GRID_CELL_POSITION cell = effect_cell_position(item->sector, item->cell);
                    uint32 blocked = terrain_blocks_effect(cell, position, item->radius);
                    native_pump();
                    if (blocked)
                        item->flags |= 0x100;
                }
                else
                    adjust_effect_cell(item, position);
            }
            item->cell_next = world_grid.cell_effects[item->cell];
            world_grid.cell_effects[item->cell] = item;
        }
        memory_release_reference(handle);
        native_pump();
    }
}

uint32 adjust_effect_cell(GRID_EFFECT *effect, SCENE_POSITION *position)
{
    FUNCTION_MARKER(0x8004aafc, "SLES_008.65");
    SCENE_POSITION *effect_position;
    sint32 edge_mask;
    sint32 effect_radius;
    sint32 grid_cell_size;
    sint32 remainder_x;
    sint32 position_z;
    sint32 remainder_z;
    sint32 offset_x;
    sint32 offset_z;
    sint32 packed_z;
    sint32 lower_z;
    sint32 upper_z;
    uint8 neighbor_x;
    uint8 neighbor_z;
    sint32 camera_before_neighbor;
    uint32 blocked;
    effect_position = position;
    edge_mask = 0;
    effect_radius = effect->radius;
    effect->flags |= 0x40;
    if (!position)
        effect_position = world_position_ref(scene_node(scene_shape(effect->shape)->node), grid_sample_time);
    grid_cell_size = map_metadata.cell_size;
    if (!map_metadata.cell_size)
        xport_mips_break(7);
    if (grid_cell_size == (sint32)(0u - 1) && effect_position->x == 0x80000000)
        xport_mips_break(6);
    remainder_x = (sint32)effect_position->x % grid_cell_size;
    position_z = effect_position->z;

    if (grid_cell_size == (sint32)(0u - 1) && position_z == 0x80000000)
        xport_mips_break(6);
    offset_x = remainder_x;
    remainder_z = position_z % grid_cell_size;
    offset_z = remainder_z;
    if ((remainder_x & 0x8000) != 0)
        offset_x = offset_x & ~(65535u << 0) | (((sint32)((uint32)remainder_x + (uint32)grid_cell_size)) & 65535u) << 0;
    if ((remainder_z & 0x8000) != 0)
        offset_z = (uint32)remainder_z + (uint32)grid_cell_size;
    if (((sint32)((uint32)((sint16)offset_x) - effect_radius)) >= 0)
    {
        packed_z = (uint32)offset_z << (uint32)16;
        if (grid_cell_size >= ((sint32)((uint32)((sint16)offset_x) + effect_radius)))
            goto LABEL_20;
        edge_mask = 3;
    }
    else
    {
        edge_mask = 1;
    }
    packed_z = (uint32)offset_z << (uint32)16;
LABEL_20:;

    lower_z = (uint32)(packed_z >> 16) - (uint32)effect_radius;
    upper_z = (uint32)(packed_z >> 16) + (uint32)effect_radius;
    if (lower_z >= 0)
    {
        lower_z = (sint32)map_metadata.cell_size < upper_z;
        if ((sint32)map_metadata.cell_size < upper_z)
            edge_mask |= 0xCu;
    }
    else
    {
        edge_mask |= 4u;
    }
    GRID_CELL_POSITION primary = effect_cell_position(effect->sector, effect->cell);
    GRID_CELL_POSITION alternate = primary;
    GRID_CELL_POSITION swap;
    EFFECT_CELL_INDEX chosen;
    if ((edge_mask & 1) == 0)
        goto LABEL_35;
    if ((edge_mask & 2) != 0 || !primary.x)
    {
        if (primary.x >= (sint32)((uint32)((sint32)(16 * (uint32)((sint16)map_metadata.sector_columns))) - (uint32)1))
            goto LABEL_36;
        if (primary.x >= (uint32)grid_view.camera_column)
        {
            neighbor_x = alternate.x + 1;
            goto LABEL_34;
        }
        ++primary.x;
    }
    else
    {
        if ((uint8)((sint8)grid_view.camera_column) >= (uint32)primary.x)
        {
            neighbor_x = alternate.x - 1;
        LABEL_34:
            alternate.x = neighbor_x;

            goto LABEL_35;
        }
        --primary.x;
    }
LABEL_35:;

LABEL_36:
    if (!(edge_mask & 4))
        goto LABEL_48;

    if ((edge_mask & 8) != 0)
    {
    }
    else
    {
        if (primary.z < (sint32)((uint32)((sint32)(16 * (uint32)((sint16)map_metadata.sector_rows))) - (uint32)1))
        {
            if (primary.z < (uint32)grid_view.camera_row)
            {
                neighbor_z = alternate.z + 1;
            LABEL_47:
                alternate.z = neighbor_z;

                goto LABEL_48;
            }
            ++primary.z;
            goto LABEL_48;
        }
    }
    if (!primary.z)
        goto LABEL_49;
    if ((uint8)((sint8)grid_view.camera_row) < (uint32)primary.z)
    {
        neighbor_z = alternate.z - 1;
        goto LABEL_47;
    }
    primary.z -= 1;
LABEL_48:;

LABEL_49:
    if (((sint32)((uint32)edge_mask << (uint32)16)))
    {
        if (((sint8)grid_view.direction & 1) != 0)
        {
            if ((sint8)grid_view.direction == 1 && alternate.x < (uint32)primary.x || (sint8)grid_view.direction == 3 && primary.x < (uint32)alternate.x)
                goto LABEL_70;
            if (primary.x != alternate.x)
                goto LABEL_71;
            if (alternate.z < (uint32)primary.z)
            {
                if (alternate.z >= (uint32)grid_view.camera_row)
                    goto LABEL_70;
            }
            if (!(primary.z < (uint32)alternate.z))
            {
            LABEL_71:
                blocked = terrain_blocks_effect(primary, effect_position, effect_radius);
                native_pump();

                if (blocked)
                {
                    effect->flags |= 0x100;
                    blocked = terrain_blocks_effect(alternate, effect_position, effect_radius);
                    native_pump();
                    if (blocked)
                    {
                        primary = alternate;
                    }
                }
                goto LABEL_76;
            }
            camera_before_neighbor = (uint8)((sint8)grid_view.camera_row) < (uint32)alternate.z;
        }
        else
        {
            if (!(sint8)grid_view.direction && primary.z < (uint32)alternate.z || (sint8)grid_view.direction == 2 && alternate.z < (uint32)primary.z)
                goto LABEL_70;
            if (primary.z != alternate.z)
                goto LABEL_71;
            if (alternate.x < (uint32)primary.x)
            {
                if (alternate.x >= (uint32)grid_view.camera_column)
                    goto LABEL_70;
            }
            if (!(primary.x < (uint32)alternate.x))
                goto LABEL_71;
            camera_before_neighbor = (uint8)((sint8)grid_view.camera_column) < (uint32)alternate.x;
        }
        if (!camera_before_neighbor)
        {
        LABEL_70:
            swap = primary;
            primary = alternate;
            alternate = swap;
            goto LABEL_71;
        }
        goto LABEL_71;
    }

    blocked = terrain_blocks_effect(primary, effect_position, effect_radius);
    native_pump();
    if (blocked)
    {
        effect->flags |= 0x100;
    }
LABEL_76:
    chosen = effect_cell_index(primary);
    native_pump();
    effect->sector = chosen.sector;
    effect->cell = chosen.cell;
    return (uint32)(sint32)(sint8)chosen.sector;
}

void init_object_effect(GRID_EFFECT *effect, uint32 owner)
{
    FUNCTION_MARKER(0x8004E584, "SLES_008.65");
    init_scene_object(effect->handle, owner, 0);
    scene_object(effect->handle)->kind = SCENE_GRID_EFFECT;
    effect->shape = first_scene_child(scene_parent(effect->handle), SCENE_GEOMETRY);
    register_grid_effect(effect);
}

EFFECT_CELL_INDEX effect_cell_index(GRID_CELL_POSITION position)
{
    FUNCTION_MARKER(0x8004B3E8, "SLES_008.65");
    uint32 columns = map_metadata.sector_columns;
    return (EFFECT_CELL_INDEX){(uint8)((position.x >> 4) + (position.z >> 4) * columns), (uint8)(position.x & 15u | (position.z & 15u) << 4)};
}

void set_effect_flags(GRID_EFFECT *effect, uint32 flags)
{
    FUNCTION_MARKER(0x8004E694, "SLES_008.65");
    effect->flags |= (uint16)(flags & 0x40E);
}

uint32 increment_effect_counter(GRID_EFFECT *effect)
{
    FUNCTION_MARKER(0x8004E66C, "SLES_008.65");
    uint32 result = effect->hidden + 1;
    effect->hidden = (uint8)result;
    return result;
}
