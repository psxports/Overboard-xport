#include <stdlib.h>
#include <string.h>

#include "actor_models.h"
#include "native_heap.h"
#include "collision_slots.h"
#include "actor_slots.h"
#include "world_grid.h"
#include "scene_matrices.h"
#include "navigation.h"
#include "controls.h"
#include "session.h"
#include "game_clock.h"
#include "sound.h"
#include "fixed_angles.h"
#include "xport.h"
#include "psx.h"
#include "actors.h"
#include "heap_blocks.h"
#include "sprite_packets.h"
#include "native_runtime.h"
#include "psx_gpu.h"
#include "game_camera.h"
#include "archive_files.h"
#include "frame.h"
#include "results.h"
#include "profiler.h"
#include "native_timers.h"
#include "actor_definitions.h"
#include "actor_lifecycle.h"
#include "scene_graph.h"
#include "emplacement.h"
#include "model_files.h"
#include "weapons.h"
#include "texture.h"
#include "native_cd_toc.h"
#include "background.h"
#include "actor_setup.h"
#include "triggers.h"

static uint32 create_simple_model(uint32 object, uint32 geometry, uint32 context);

uint32 select_ship_models(uint32 object)
{
    FUNCTION_MARKER(0x800C0B78, "GAME.BIN");
    SHIP_BEHAVIOR *ship = &scene_entry(object)->parts.ship;
    MODEL_EXTENTS info = model_extents(scene_shape(scene_entry(object)->shape)->model);
    sint32 width = info.width, height = info.height;
    uint32 level = game_session.level;
    if (level - 8 < 4 && scene_entry(object)->parts.type != 31 || level - 12 < 4 && scene_entry(object)->parts.type != 28 && scene_entry(object)->parts.type != 30)
    {
        ship->front_model = 4;
        return 4;
    }
    ship->side_model = width >= 1601;
    ship->front_model = height >= 2601 ? 1 : height >= 2001 ? 2 : 3;
    ship->diagonal_model = (uint8)((ship->front_model + ship->side_model) / 2);
    return ship->diagonal_model;
}

static uint32 construct_actor_trees(uint32 object, uint32 node_id, uint32 shape_id, uint32 time)
{
    FUNCTION_MARKER(0x800AD5E8, "GAME.BIN");
    RESOURCE_SLOT *node = acquire_resource_by_id(node_id);
    scene_entry(object)->node = create_node_tree(object, node, time);
    memory_release_reference(node);
    RESOURCE_SLOT *geometry = acquire_resource_by_id(shape_id);
    scene_entry(object)->shape = create_shape_tree(object, geometry);
    memory_release_reference(geometry);
    return set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
}

static uint32 create_model_with_attachment(uint32 object, uint32 geometry, uint32 context)
{
    FUNCTION_MARKER(0x800C0654, "GAME.BIN");
    const uint32 *attachments = scene_entry(object)->parts.attachments;
    create_simple_model(object, geometry, context);
    uint32 child = attachments[0];
    if (child == 0)
        return child;
    const ACTOR_DEFINITION *details = actor_definition(scene_entry(object)->parts.type, 1);
    const ACTOR_MODEL *resource = details->model;
    if ((details->model_flags & 64u) == 0)
    {
        return create_simple_model(attachments[0], resource->resources[1], context);
    }
    child = attachments[0];
    uint32 artic = scene_entry(object)->node;
    scene_entry(child)->node = artic;
    uint32 shape = create_default_shape(attachments[0]);
    child = attachments[0];
    scene_entry(child)->shape = shape;
    shape = scene_entry(attachments[0])->shape;
    artic = scene_entry(object)->node;
    scene_shape(shape)->node = artic;
    shape = scene_entry(attachments[0])->shape;
    scene_shape(shape)->node_id = 0x10000001;
    shape = scene_entry(attachments[0])->shape;
    uint32 model = resource->resources[1];
    scene_shape(shape)->model = model;
    return model;
}

static uint32 create_actor_trees(uint32 object, const ACTOR_MODEL *properties, uint32 context)
{
    FUNCTION_MARKER(0x800AD4D0, "GAME.BIN");
    return construct_actor_trees(object, properties->resources[0], properties->resources[1], context);
}

static uint32 create_part_model(uint32 object, uint32 variant, uint32 target, uint32 source, uint32 context)
{
    FUNCTION_MARKER(0x800C07BC, "GAME.BIN");
    const ACTOR_DEFINITION *properties = actor_definition(scene_entry(object)->parts.type, (uint32)(sint32)(sint16)variant);
    native_pump();
    const ACTOR_MODEL *model = properties->model;
    if ((properties->model_flags & 0x40u) == 0)
    {
        uint32 created = create_simple_model(target, model->resources[1], context);
        native_pump();
        return created;
    }
    scene_entry(target)->node = scene_entry(source)->node;
    uint32 node = create_default_shape(target);
    native_pump();
    scene_entry(target)->shape = node;
    scene_shape(node)->node = scene_entry(source)->node;
    scene_shape(scene_entry(target)->shape)->node_id = 0x10000001;
    uint32 current_node = scene_entry(target)->shape;
    uint32 result = model->resources[1];
    scene_shape(current_node)->model = result;
    return result;
}

static const uint32 pickup_models[PICKUP_MODE_COUNT] = {
    51, 46, 57, 54, 53, 55, 52, 49, 58, 60, 62, 59, 61, 56, 50, 45, 63, 43, 47, 38, 47, 48, 39, 41, 44, 40,
};

static uint32 create_simple_model(uint32 object, uint32 geometry, uint32 context)
{
    FUNCTION_MARKER(0x800C05CC, "GAME.BIN");
    uint32 model = create_default_node(object, context);
    scene_entry(object)->node = model;
    uint32 shape = create_default_shape(object);
    model = scene_entry(object)->node;
    scene_entry(object)->shape = shape;
    scene_object(model)->identifier = 0x10000001;
    scene_shape(scene_entry(object)->shape)->node_id = 0x10000001;
    scene_shape(scene_entry(object)->shape)->model = geometry;
    resolve_shape_links(scene_entry(object)->shape);
    /* The incoming result is the shape pointer; a completed traversal returns zero */
    return 0;
}

uint32 create_actor_model(uint32 object, ACTOR_PLACEMENT *record, uint32 context)
{
    FUNCTION_MARKER(0x800BD8E8, "GAME.BIN");
    const uint32 *attachments = scene_entry(object)->parts.attachments;
    uint32 result;
    const ACTOR_MODEL *properties;
    const ACTOR_MODEL *geometry;
    uint32 model;
    uint32 selector;

    uint32 object_type = scene_entry(object)->parts.type;
    result = object_type - 2 < 254 ? 0x800BDCC4 : 0;
    properties = actor_model(object);
    switch (object_type)
    {
        case 2:
        case 3:
        case 4:
        case 20:
        case 21:
        case 22:
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
        case 28:
        case 29:
        case 30:
        case 31:
        case 32:
        case 33:
        case 36:
        case 37:
        case 39:
        case 40:
        case 41:
        case 156:
        case 159:
        case 162:
        case 163:
        case 165:
        case 174:
        case 235:
        case 238:
            create_actor_trees(object, properties, context);
            native_pump();
            result = attachments[0];
            if (result)
            {
                const ACTOR_DEFINITION *details = actor_definition(scene_entry(object)->parts.type, 1);
                geometry = details->model;
                if ((details->model_flags & 0x40u) != 0)
                {
                    scene_entry(attachments[0])->node = scene_entry(object)->node;
                    uint32 shape = create_default_shape(attachments[0]);
                    native_pump();
                    scene_entry(attachments[0])->shape = shape;
                    scene_shape(scene_entry(attachments[0])->shape)->node = scene_entry(object)->node;
                    scene_shape(scene_entry(attachments[0])->shape)->node_id = 0x10000001;
                    result = geometry->resources[1];
                    scene_shape(scene_entry(attachments[0])->shape)->model = result;
                }
                else if (geometry->resources[0])
                {
                    create_actor_trees(attachments[0], geometry, context);
                    native_pump();
                    uint32 child = attachments[0];
                    uint32 root = scene_entry(child)->shape;
                    resolve_shape_links(root);
                    return root != 0 ? 0 : child;
                }
                else
                {
                    uint32 created = create_simple_model(attachments[0], geometry->resources[1], context);
                    native_pump();
                    return created;
                }
            }
            return result;
        case 6:
        case 7:
        case 10:
        case 11:
        case 12:
        case 13:
        case 38:
        case 150:
        case 151:
        case 157:
        case 158:
        case 161:
        case 166:
        case 168:
        case 171:
        case 172:
        case 173:
        case 175:
        case 180:
        case 181:
        case 224:
        case 231:
        case 233:
        case 234:
        case 236:
        case 239:
        case 241:
        case 243:
        case 244:
        case 245:
        case 246:
        case 254:
            return create_model_with_attachment(object, properties->resources[1], context);
        case 8:
            if ((uint32)record->group == 53712)
            {
                model = 3606;
                scene_entry(object)->parts.behavior_time = context + 10000;
            }
            else
            {
                scene_entry(object)->parts.behavior_time = context + 60000;
                model = properties->resources[1];
            }
            return create_model_with_attachment(object, model, context);
        case 15:
        case 16:
        case 48:
        case 50:
        case 52:
        case 54:
        case 56:
        case 58:
        case 60:
        case 62:
        case 64:
        case 66:
        case 68:
        case 70:
        case 72:
        case 74:
        case 75:
        case 76:
        case 77:
            result = create_turret_model(object, properties, 0, context);
            native_pump();
            return result;
        case 49:
        case 51:
        case 53:
        case 55:
        case 57:
        case 59:
        case 61:
        case 63:
        case 65:
        case 67:
        case 69:
        case 71:
        case 73:

            scene_entry(object)->parts.link_flags |= 2;
            result = create_turret_model(object, properties, 1, context);
            native_pump();
            return result;
        case 149:
        case 153:
            create_part_model(object, 0, object, 0, context);
            native_pump();
            create_part_model(object, 1, attachments[0], object, context);
            native_pump();
            create_part_model(object, 2, attachments[1], attachments[0], context);
            native_pump();
            result = create_part_model(object, 3, attachments[2], attachments[1], context);
            native_pump();
            return result;
        case 160:
            selector = record->mode;
            if (selector == 1)
            {
                return create_model_with_attachment(object, 374, context);
            }
            if (selector < 2)
            {
                return create_model_with_attachment(object, 373, context);
            }
            result = 2;
            if (selector != 2)
                return result;
            return create_model_with_attachment(object, 375, context);
        case 164:
        case 167:
        case 247:
        case 248:
        case 249:
            return create_model_with_attachment(object, 163, context);
        case 229:
        case 230:
            selector = scene_entry(object)->parts.pickup_mode;
            if (selector >= PICKUP_MODE_COUNT)
                return native_missing_value(0x800BD8E8, "pickup model");
            return create_model_with_attachment(object, pickup_models[selector], context);
        case 232:
            selector = record->mode;
            result = 1;
            if (selector)
            {
                if (selector != 1)
                    return result;
                model = properties->resources[2];
            }
            else
            {
                model = properties->resources[1];
            }
            return create_model_with_attachment(object, model, context);
        case 237:
        case 240:
            selector = record->mode;
            if (selector == 1)
            {
                model = properties->resources[1];
            }
            else if (selector >= 2)
            {
                result = 2;
                if (selector != 2)
                    return result;
                model = properties->resources[2];
            }
            else
            {
                model = properties->resources[0];
            }
            return create_model_with_attachment(object, model, context);
        case 242:
            return create_model_with_attachment(object, 255, context);
        case 255:
            create_actor_trees(object, properties, context);
            native_pump();
            create_part_model(object, 1, attachments[0], object, context);
            native_pump();
            result = create_part_model(object, 2, attachments[1], attachments[0], context);
            native_pump();
            return result;
        default:
            return result;
    }
}

uint32 configure_actor_shape(uint32 object, ACTOR_PLACEMENT *descriptor)
{
    FUNCTION_MARKER(0x800BDCE0, "GAME.BIN");
    uint32 resource = scene_entry(object)->parts.type;
    if (resource == 233)
    {
        set_shape_scale(scene_entry(object)->shape, 400);
        native_pump();
        return 0;
    }
    if (resource < 234)
    {
        if (resource == 166)
        {
            set_shape_scale(scene_entry(object)->shape, 380);
            native_pump();
            return 0;
        }
        uint32 result = resource < 231;
        if (resource >= 166)
        {
            result = resource < 229;
            if (resource < 231 && resource >= 229)
            {
                result = 23;
                if (scene_entry(object)->parts.pickup_mode == 23)
                {
                    set_shape_scale(scene_entry(object)->shape, 100);
                    native_pump();
                    return 0;
                }
            }
        }
        return result;
    }
    uint32 result = resource < 239;
    if (resource == 238)
        return result;
    if (resource < 239)
    {
        result = 1;
        if (resource == 235 && (uint32)descriptor->mode == 1)
        {
            uint32 scene = scene_entry(object)->shape;
            ACTOR_MODEL *properties = actor_model(object);
            uint32 material = scene_shape(scene)->child;
            result = properties->resources[3];
            scene_shape(material)->model = result;
        }
        return result;
    }
    result = 1;
    if (resource != 239)
        return result;
    sint32 variant = scene_entry(object)->parts.mode;
    result = variant < 2;
    if (variant == 1)
    {
        set_shape_scale(scene_entry(object)->shape, 400);
        native_pump();
        return 0;
    }
    if (variant >= 2)
    {
        result = 2;
        if (variant == 2)
        {
            set_shape_scale(scene_entry(object)->shape, 600);
            native_pump();
            return 0;
        }
    }
    else if (variant == 0)
    {
        set_shape_scale(scene_entry(object)->shape, 200);
        native_pump();
        return 0;
    }
    return result;
}

const ACTOR_DEFAULTS *bind_actor_model(uint32 object)
{
    FUNCTION_MARKER(0x800BD8AC, "GAME.BIN");
    const ACTOR_DEFINITION *definition = actor_definition(scene_entry(object)->parts.type, 0);
    scene_entry(object)->model = definition->model;
    return definition->defaults;
}

void apply_actor_transform(uint32 object, ACTOR_PLACEMENT *descriptor, uint32 context)
{
    FUNCTION_MARKER(0x800C08BC, "GAME.BIN");
    const uint32 *attachments = scene_entry(object)->parts.attachments;
    uint32 resource = scene_entry(object)->parts.type;
    if (resource == 237)
    {
        MATRIX matrix = heading_basis(0);
        native_pump();
        set_node_basis(scene_entry(object)->node, &matrix);
        native_pump();
        set_node_position(scene_entry(object)->node, descriptor->position, context);
        native_pump();
        matrix = heading_basis(descriptor->heading);
        native_pump();
        sint32 random = continuous_random15();
        native_pump();
        store_node_velocity(scene_entry(object)->node, scale_direction_q14((SHORT_VECTOR){matrix.m[2][0], matrix.m[2][1], matrix.m[2][2]}, random >> 7));
        native_pump();
        update_velocity_flags(scene_entry(object)->node);
        native_pump();
        return;
    }
    if (resource == 240)
    {
        MATRIX matrix = heading_basis(0);
        native_pump();
        set_node_basis(scene_entry(object)->node, &matrix);
        native_pump();
        descriptor->position.y = 5000;
        set_node_position(scene_entry(object)->node, descriptor->position, context);
        native_pump();
        matrix = heading_basis(descriptor->heading);
        native_pump();
        store_node_velocity(scene_entry(object)->node, scale_direction_q14((SHORT_VECTOR){matrix.m[2][0], matrix.m[2][1], matrix.m[2][2]}, 256));
        native_pump();
        update_velocity_flags(scene_entry(object)->node);
        native_pump();
        scene_entry(object)->parts.state = 34;
        uint32 scene = scene_entry(object)->shape;
        ACTOR_PARTS *parts = &scene_entry(object)->parts;
        parts->full_scale = (sint16)scene_shape(scene)->scale;
        sint32 scale = parts->full_scale;
        parts->scale_step = 1;
        if (scale < 0)
            scale += 15;
        set_shape_scale(scene_entry(object)->shape, scale >> 4);
        return;
    }

    MATRIX matrix = heading_basis(descriptor->heading);
    native_pump();
    set_node_basis(scene_entry(object)->node, &matrix);
    native_pump();
    set_node_position(scene_entry(object)->node, descriptor->position, context);
    native_pump();
    if (attachments[0] != 0)
    {
        const ACTOR_DEFINITION *details = actor_definition(scene_entry(object)->parts.type, 1);
        native_pump();
        if ((details->model_flags & 0x40u) == 0)
        {
            matrix = heading_basis(descriptor->heading);
            native_pump();
            set_node_basis(scene_entry(attachments[0])->node, &matrix);
            native_pump();
            set_node_position(scene_entry(attachments[0])->node, descriptor->position, context);
            native_pump();
        }
    }
    if (attachments[1] != 0)
    {
        const ACTOR_DEFINITION *details = actor_definition(scene_entry(object)->parts.type, 2);
        native_pump();
        if ((details->model_flags & 0x40u) == 0)
        {
            matrix = heading_basis(descriptor->heading);
            native_pump();
            set_node_basis(scene_entry(attachments[1])->node, &matrix);
            native_pump();
            set_node_position(scene_entry(attachments[1])->node, descriptor->position, context);
            native_pump();
        }
    }
    if (attachments[2] != 0)
    {
        const ACTOR_DEFINITION *details = actor_definition(scene_entry(object)->parts.type, 3);
        native_pump();
        if ((details->model_flags & 0x40u) == 0)
        {
            matrix = heading_basis(descriptor->heading);
            native_pump();
            set_node_basis(scene_entry(attachments[2])->node, &matrix);
            native_pump();
            set_node_position(scene_entry(attachments[2])->node, descriptor->position, context);
            native_pump();
        }
    }
}

uint32 retain_actor_attachment(uint32 object)
{
    FUNCTION_MARKER(0x800BCA98, "GAME.BIN");
    return 0;
}

static uint32 position_child_at_node(uint32 object, uint32 player, uint32 identifier, uint32 time)
{
    FUNCTION_MARKER(0x800A2284, "GAME.BIN");
    uint32 part = find_scene_part(scene_parent(scene_entry(object)->node), identifier);
    uint32 target = scene_entry(*child_slot_at(player))->node;
    set_object_time(part, time);
    invalidate_object_matrix(part);
    SCENE_POSITION position = node_world_position(part, time);
    return set_node_position(target, position, time);
}

uint32 position_actor_159_child(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A76A8, "GAME.BIN");
    ACTOR_PARTS *parts = &scene_entry(object)->parts;
    uint32 result = 0xFFFF;
    if (parts->children[0].serial != 0xFFFF)
    {
        result = position_child_at_node(object, parts->children[0].index, 0x10027, time);
        native_pump();
        parts->child_time = time;
    }
    return result;
}

uint32 position_actor_36_child(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800AA62C, "GAME.BIN");
    ACTOR_PARTS *parts = &scene_entry(object)->parts;
    uint32 result = 0xFFFF;
    if (parts->children[0].serial != 0xFFFF)
    {
        result = position_child_at_node(object, parts->children[0].index, 0x1018C, time);
        native_pump();
    }
    parts->child_time = time;
    return result;
}

uint32 *child_slot_at(uint32 index)
{
    XASSERT(index < CHILD_SLOT_COUNT);
    if (index >= CHILD_SLOT_COUNT)
        native_missing(0x800A296C, CHILD_SLOT_COUNT, index);
    return &actor_schedule.children[index];
}

uint32 allocate_child_index(void)
{
    FUNCTION_MARKER(0x800A296C, "GAME.BIN");
    uint32 count = actor_schedule.child_count;
    for (uint32 index = 0; index < count; ++index)
    {
        if (!*child_slot_at(index))
            return index;
    }
    XASSERT(count < CHILD_SLOT_COUNT);
    if (count >= CHILD_SLOT_COUNT)
        native_missing(0x800A296C, CHILD_SLOT_COUNT, count);
    actor_schedule.child_count = (uint8)(count + 1);
    return count;
}

uint32 position_actor_33_children(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A08A0, "GAME.BIN");
    ACTOR_PARTS *parts = &scene_entry(object)->parts;
    if (parts->children[0].serial != 0xFFFF)
        position_child_at_node(object, parts->children[0].index, 0x100BF, time);
    uint32 result = parts->children[1].serial;
    if (result != 0xFFFF)
        result = position_child_at_node(object, parts->children[1].index, 0x100C3, time);
    parts->child_time = time;
    return result;
}

uint32 create_flanking_child(SCENE_POSITION position, uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800C0EB0, "GAME.BIN");
    ACTOR_PLACEMENT attributes = {0};
    attributes.position.y = 0;
    attributes.position.x = position.x;
    attributes.position.z = position.z;
    uint32 identifier = scene_entry(object)->parts.body_heading;
    attributes.mode = (uint16)0;
    attributes.heading = (uint16)identifier;
    uint32 kind = scene_entry(object)->parts.type;
    attributes.group = (uint16)0;
    attributes.type = 231;
    attributes.parameter = (uint16)kind;
    if (scene_entry(object)->parts.type == 246)
    {
        child_246_extents[0] = 2000;
        child_246_extents[1] = 1000;
        child_246_extents[2] = 2000;
    }
    return create_actor(scene_object_root, &attributes, time);
}

uint32 attach_player_233(uint32 object, uint32 value, uint32 time)
{
    FUNCTION_MARKER(0x800B4FF8, "GAME.BIN");
    PLAYER_STATE *stats = &scene_entry(object)->parts.player;
    if ((sint32)value < 0)
        stats->velocity[1] -= value;
    else
        stats->velocity[1] = value;
    uint32 result = stats->surface_actor;
    if (!result)
    {
        ACTOR_PLACEMENT attributes = {0};
        SCENE_POSITION spawn_origin = advance_node_position(scene_entry(object)->node, time);
        attributes.position.x = spawn_origin.x;
        attributes.position.y = spawn_origin.y;
        attributes.position.z = spawn_origin.z;
        attributes.position.y = 0;
        ACTOR_HEADING *resource = actor_heading(object);
        uint32 owner = scene_object_root;
        uint32 identifier = resource->angle;
        attributes.type = 233;
        attributes.heading = (uint16)identifier;
        stats->surface_actor = create_actor(owner, &attributes, time);
        increment_effect_counter(&scene_entry(scene_entry(object)->parts.attachments[0])->grid_effect);
        result = increment_effect_counter(&scene_entry(scene_entry(object)->parts.attachments[1])->grid_effect);
    }
    return result;
}

uint32 bind_actor_children(uint32 object, uint32 count)
{
    FUNCTION_MARKER(0x800A29E0, "GAME.BIN");
    ACTOR_CHILD *children = scene_entry(object)->parts.children;
    for (uint32 i = 0; i < 2; ++i)
    {
        if (i >= count)
        {
            children[i].serial = 0xFFFF;
            children[i].index = 0xFF;
            continue;
        }
        children[i].index = actor_schedule.child_indices[i];
        ACTOR_PARTS *child = &scene_entry(*child_slot_at(children[i].index))->parts;
        children[i].serial = child->contact.serial;
        child->child_parent = object;
    }
    return children[1].index;
}

void create_actor_children(uint32 owner, ACTOR_PLACEMENT *original, ACTOR_PLACEMENT *output, uint32 count, uint32 time)
{
    FUNCTION_MARKER(0x800A2760, "GAME.BIN");
    output->heading = original->heading;
    output->mode = original->mode;
    uint32 angle = original->parameter;
    output->group = (uint16)0;
    output->type = 38;
    output->parameter = (uint16)angle;
    output->position.y = original->position.y;
    output->position.z = original->position.z - ((sint32)((uint32)(sint32)angle_sine_q14[ANGLE_QUARTER_SAMPLES + (((uint32)original->heading + 8) >> 4)] * 375) >> 12);
    output->position.x = original->position.x - ((sint32)((uint32)(sint32)angle_sine_q14[(((uint32)original->heading + 8) >> 4)] * 125) >> 12);
    actor_schedule.child_indices[0] = (uint8)allocate_child_index();
    uint32 child = create_actor(owner, output, time);
    *child_slot_at(actor_schedule.child_indices[0]) = child;
    if (count == 2)
    {
        output->position.x = original->position.x + ((sint32)((uint32)(sint32)angle_sine_q14[(((uint32)original->heading + 8) >> 4)] * 125) >> 12);
        actor_schedule.child_indices[1] = (uint8)allocate_child_index();
        child = create_actor(owner, output, time);
        *child_slot_at(actor_schedule.child_indices[1]) = child;
    }
    output->position.x = original->position.x;
    output->position.z = original->position.z;
    output->type = original->type;
}

uint32 position_actor_attachment(uint32 object, ACTOR_PLACEMENT *record, uint32 time, uint32 distance)
{
    FUNCTION_MARKER(0x8009696C, "GAME.BIN");
    uint32 type = scene_entry(object)->parts.type;
    if (type == 149)
        distance = 3350;
    else if (type == 153)
        distance = 3400;
    SCENE_POSITION position;
    position.x = record->position.x;
    position.y = record->position.y;
    position.z = record->position.z;
    sint32 heading = (sint16)record->heading;
    uint32 offset = (sint32)(distance << 16) >> 15;
    if (heading == -16384)
        position.x = record->position.x - offset;
    else if (heading == -32768)
        position.z = record->position.z - offset;
    else if (heading == 0)
        position.z = record->position.z + offset;
    else if (heading == 16384)
        position.x = record->position.x + offset;
    set_node_position(scene_entry(scene_entry(object)->parts.attachments[1])->node, position, time);
    if ((uint32)record->mode == 0)
        scene_entry(object)->parts.state = 13;
    else if ((uint32)record->mode == 1)
        scene_entry(object)->parts.state = 12;
    if (scene_entry(object)->parts.state != 12)
    {
        return 12;
    }
    uint32 child = scene_entry(object)->parts.offset_child;
    set_object_time(scene_entry(child)->node, time);
    /* The original geometry helper never consumes its caller's time */
    suspend_collision_shape(scene_entry(child)->collision);
    SCENE_POSITION child_position = advance_node_position(scene_entry(child)->node, time);
    heading = (sint16)record->heading;
    if (heading == -16384)
        child_position.z -= 4000;
    else if (heading == -32768)
        child_position.x += 4000;
    else if (heading == 0)
        child_position.x -= 4000;
    else if (heading == 16384)
        child_position.z += 4000;
    set_node_position(scene_entry(child)->node, child_position, time);
    uint32 result = update_gate_panels(object, record->position.x, record->position.y, record->position.z, time);
    native_pump();
    return result;
}

ACTOR_PLACEMENT *create_offset_child(uint32 owner, ACTOR_PLACEMENT *record, ACTOR_PLACEMENT *output, uint32 distance, uint32 context)
{
    FUNCTION_MARKER(0x80096244, "GAME.BIN");
    uint32 y = record->position.y;
    uint32 z = record->position.z;
    output->position.x = record->position.x;
    output->position.y = y;
    output->position.z = z;
    output->heading = record->heading;
    output->mode = record->mode;
    uint32 type = record->type;
    output->group = (uint16)0;
    output->type = 231;
    output->parameter = (uint16)type;
    uint32 object = create_actor(owner, output, context);
    uint32 offset = ((output->heading + 8u) >> 4) << 1;
    uint32 dx = distance * ((sint32)((uint32)((uint16)angle_sine_q14[offset / 2]) << 16) >> 30);
    uint32 dz = distance * ((sint32)((uint32)((uint16)angle_sine_q14[ANGLE_QUARTER_SAMPLES + offset / 2]) << 16) >> 30);
    scene_lists.offset_child = object;
    output->type = record->type;
    output->position.x -= (uint32)(sint32)(sint16)dx;
    output->position.z -= (uint32)(sint32)(sint16)dz;
    output->parameter = record->parameter;
    return output;
}

void assign_attachment_ids(uint32 object, uint32 flags, ACTOR_PARTS *parts)
{
    FUNCTION_MARKER(0x800BCD2C, "GAME.BIN");
    uint32 count = (flags & 0x8000000) ? 3 : (flags & 0x4000000) ? 2 : (flags & 0x2000000) ? 1 : 0;
    for (uint32 i = 0; i < count; ++i)
    {
        parts->attachments[i] = object | (i + 1) << 2;
    }
}

uint32 position_ground_attachment(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800916A0, "GAME.BIN");
    uint32 child = scene_entry(object)->parts.attachments[0];
    if (child == 0)
        return child;
    SCENE_POSITION position = advance_node_position(scene_entry(object)->node, time);
    if (scene_entry(object)->parts.type == 156)
        position.y = 0;
    else
    {
        sint32 height = terrain_height(position.x, position.z);
        native_pump();
        position.y = height < 0 ? 0 : (uint32)height;
    }
    child = scene_entry(object)->parts.attachments[0];
    return set_node_position(scene_entry(child)->node, position, time);
}
