#include <stdlib.h>

#include "actor_setup.h"
#include "scene_matrices.h"
#include "collision_slots.h"
#include "psx.h"
#include "heap_blocks.h"
#include "xport.h"
#include "sprite_packets.h"
#include "actors.h"
#include "actor_slots.h"
#include "world_grid.h"
#include "fixed_angles.h"
#include "native_runtime.h"
#include "results.h"
#include "session.h"
#include "controls.h"
#include "native_heap.h"
#include "boss_behavior.h"
#include "native_cd_toc.h"
#include "actor_definitions.h"
#include "actor_lifecycle.h"
#include "actor_animation.h"
#include "actor_models.h"
#include "actor_contacts.h"
#include "player_ship.h"
#include "collectibles.h"
#include "player_contacts.h"
#include "contact_response.h"
#include "ship_ai.h"
#include "actor_motion.h"
#include "weapons.h"
#include "model_files.h"
#include "actor_events.h"
#include "scene_graph.h"

const COLLISION_PRESET preset_player = {200, 0x20, 0x2400000, 0x389FCF76};
const COLLISION_PRESET preset_player_172 = {200, 0x1000000, 0x400000, 0x0};
const COLLISION_PRESET preset_player_180 = {200, 0x40000000, 0x400000, 0x20000000};
const COLLISION_PRESET preset_type_6 = {200, 0x8000, 0x0, 0x3097C636};
const COLLISION_PRESET preset_type_239 = {200, 0x2000000, 0x20, 0x0};
const COLLISION_PRESET preset_type_33 = {200, 0x2, 0x0, 0x1080C420};
const COLLISION_PRESET preset_child_33 = {200, 0x200, 0x0, 0x1080C420};
const COLLISION_PRESET preset_type_36 = {200, 0x200, 0x0, 0x1080C420};
const COLLISION_PRESET preset_child_36 = {200, 0x200, 0x0, 0x1080C420};
const COLLISION_PRESET preset_type_10 = {200, 0x4000000, 0x0, 0x10804400};
const COLLISION_PRESET preset_type_37 = {200, 0x200, 0x0, 0x1080C420};
const COLLISION_PRESET preset_type_32 = {200, 0x200, 0x0, 0x1090C420};
const COLLISION_PRESET preset_type_39 = {200, 0x2, 0x0, 0x1080C420};
const COLLISION_PRESET preset_type_2 = {200, 0x80, 0x0, 0x100000};
const COLLISION_PRESET preset_type_8 = {200, 0x80, 0x0, 0x100000};
const COLLISION_PRESET preset_type_3 = {200, 0x100, 0x0, 0x10804520};
const COLLISION_PRESET preset_type_15 = {200, 0x2000, 0x0, 0x10804400};
const COLLISION_PRESET preset_type_224 = {200, 0x10000, 0x0, 0x3017C636};
const COLLISION_PRESET preset_type_241 = {1000, 0x40000, 0x0, 0x1080C420};
const COLLISION_PRESET preset_type_157 = {200, 0x4, 0x0, 0x1080C420};
const COLLISION_PRESET preset_type_160 = {200, 0x80000, 0x20, 0x0};
const COLLISION_PRESET preset_type_13 = {200, 0x40000, 0x0, 0x108020};
const COLLISION_PRESET preset_type_231_wide = {200, 0x20000000, 0x0, 0x40108020};
const COLLISION_PRESET preset_type_175 = {200, 0x2000000, 0x8020, 0x0};
const COLLISION_PRESET preset_type_159 = {200, 0x4, 0x0, 0x18020};
const COLLISION_PRESET preset_child_159 = {200, 0x200, 0x0, 0x18020};
const COLLISION_PRESET preset_type_161 = {200, 0x400000, 0x41000020, 0x0};
const COLLISION_PRESET preset_type_171 = {200, 0x40, 0x0, 0x20};
const COLLISION_PRESET preset_mode_25 = {200, 0x80000, 0x20, 0x0};

const COLLISION_PRESET *child_collision_preset;
uint32 child_246_extents[3];

void apply_collision_preset(uint32 object, COLLISION_SETUP *attributes, const COLLISION_PRESET *preset)
{
    FUNCTION_MARKER(0x8008FFE0, "GAME.BIN");
    attributes->parameter = preset->parameter;
    attributes->category = preset->category;
    attributes->masks[0] = preset->secondary_mask;
    attributes->masks[1] = preset->primary_mask;
    attributes->masks[3] = 0;
    attributes->masks[4] = 0;
    attributes->masks[2] = preset->primary_mask;
    attributes->masks[5] = preset->primary_mask;
    attributes->masks[7] = preset->secondary_mask;
    attributes->owner = object;
    attributes->part = 0;
    attributes->masks[6] = preset->secondary_mask;
    attributes->node_id = scene_object(scene_entry(object)->node)->identifier;
}

static uint32 resolve_actor_effect_kind(uint32 kind, const ACTOR_PLACEMENT *record)
{
    FUNCTION_MARKER(0x800C0868, "GAME.BIN");
    sint32 value = (sint32)(sint16)kind;
    if (value == 100)
        value = (sint32)record->position.y < 0 ? 1 : 6;
    else if (value == 101)
        value = 102;
    return value;
}

uint32 setup_actor_collision(uint32 object, uint32 context, ACTOR_PLACEMENT *record)
{
    FUNCTION_MARKER(0x800BE604, "GAME.BIN");
    COLLISION_SETUP attributes;
    const COLLISION_PRESET *descriptor;
    uint32 type, result;
    PLAYER_STATE *stats;
    CONTACT_HANDLER callback = NULL;
    uint32 angle, mode;
    sint32 heading, distance, dx, dz, extent;
    static const sint16 distances[] = {4000, 4000, 4000, 5000, 5500};
    attributes.node_id = 0x10000001;
    attributes.identifier = 0;
    type = scene_entry(object)->parts.type;
    switch (type)
    {
        case 2u:
        case 7u:
        case 12u:
            set_collision_cube(&attributes, 500);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_2);
            native_pump();
            callback = contact_type_2;
            goto set_callback;
        case 3u:
        case 4u:
            set_collision_extents(&attributes, 1000, 1000);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_3);
            native_pump();
            result = scene_shape(scene_entry(object)->shape)->node_id;
            attributes.callback = contact_type_3;
            attributes.node_id = result;
            goto create;
        case 6u:
        case 20u:
        case 21u:
        case 22u:
        case 23u:
        case 24u:
        case 25u:
        case 26u:
        case 27u:
        case 28u:
        case 29u:
        case 30u:
        case 31u:
            set_collision_cube(&attributes, 1000);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_6);
            native_pump();
            callback = contact_type_6;
            goto set_callback;
        case 8u:
            set_collision_cube(&attributes, 500);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_8);
            native_pump();
            callback = contact_type_2;
            goto set_callback;
        case 10u:
            set_collision_extents(&attributes, 1000, 500);
            native_pump();
            attributes.offset[1] = 610;
            apply_collision_preset(object, &attributes, &preset_type_10);
            native_pump();
            result = scene_shape(scene_entry(object)->shape)->node_id;
            attributes.callback = contact_type_3;
            attributes.node_id = result;
            goto create;
        case 11u:
            set_collision_cube(&attributes, 1000);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_239);
            native_pump();
            callback = contact_type_6;
            goto set_callback;
        case 13u:
            set_collision_extents(&attributes, 1500, 1000);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_13);
            native_pump();
            callback = contact_type_13;
            goto set_callback;
        case 15u:
        case 16u:
        case 52u:
        case 54u:
        case 60u:
        case 66u:
        case 68u:
        case 70u:
            set_collision_extents(&attributes, 1000, 1200);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_15);
            native_pump();
            callback = contact_type_15;
            goto set_callback;
        case 33u:
            set_collision_extents(&attributes, 3000, 500);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_33);
            native_pump();
            callback = contact_type_33;
            attributes.node_id = 65714;
            goto create_with_extra;
        case 36u:
            set_collision_extents(&attributes, 3000, 500);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_36);
            native_pump();
            callback = contact_type_36;
            attributes.node_id = 65913;
            goto create_with_extra;
        case 37u:
            set_collision_extents(&attributes, 800, 3200);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_37);
            native_pump();
            callback = contact_type_37;
            goto set_callback;
        case 41u:
            set_collision_extents(&attributes, 1000, 10000);
            native_pump();
            attributes.offset[1] = 5000;
            apply_collision_preset(object, &attributes, &preset_type_10);
            native_pump();
            callback = contact_type_41;
            goto create_with_extra;
        case 48u:
        case 50u:
            set_collision_extents(&attributes, 1600, 1200);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_15);
            native_pump();
            result = scene_shape(scene_entry(object)->shape)->node_id;
            attributes.callback = contact_type_15;
            attributes.node_id = result;
            goto create;
        case 56u:
        case 58u:
        case 62u:
        case 64u:
        case 72u:
            set_collision_extents(&attributes, 1000, 1200);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_15);
            native_pump();
            result = scene_shape(scene_entry(object)->shape)->node_id;
            attributes.callback = contact_type_15;
            attributes.node_id = result;
            goto create;
        case 157u:
        case 158u:
        case 172u:
            set_collision_extents(&attributes, 550, 1000);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_157);
            native_pump();
            result = scene_shape(scene_entry(object)->shape)->node_id;
            attributes.callback = contact_type_157;
            attributes.node_id = result;
            goto create;
        case 159u:
            set_collision_extents(&attributes, 1500, 1000);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_159);
            native_pump();
            callback = contact_type_159;
            goto set_callback;
        case 162u:
        case 163u:
        case 173u:
            set_collision_extents(&attributes, 1000, 1000);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_157);
            native_pump();
            result = scene_shape(scene_entry(object)->shape)->node_id;
            attributes.callback = contact_type_162;
            attributes.node_id = result;
            goto create;
        case 175u:
            set_collision_extents(&attributes, 1500, 1000);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_175);
            native_pump();
            callback = contact_type_175;
            goto set_callback;
        case 224u:
            set_collision_cube(&attributes, 1300);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_224);
            native_pump();
            result = scene_shape(scene_entry(object)->shape)->node_id;
            attributes.callback = contact_type_224;
            attributes.node_id = result;
            goto create;
        case 236u:
            set_collision_extents(&attributes, 500, 500);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_171);
            native_pump();
            result = scene_shape(scene_entry(object)->shape)->node_id;
            attributes.callback = contact_map_collectible;
            attributes.node_id = result;
            goto create;
        case 239u:
            set_collision_extents(&attributes, 1000, 1200);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_239);
            native_pump();
            callback = contact_type_239;
            goto set_callback;
        case 241u:
            set_collision_cube(&attributes, 500);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_241);
            native_pump();
            callback = contact_type_241;
            goto set_callback;
        case 32u:
            set_collision_extents(&attributes, 6500, 10);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_32);
            native_pump();
            attributes.callback = contact_type_32;
            result = create_collision_shape(object, &attributes, context);
            scene_entry(object)->collision = result;
            set_collision_extents(&attributes, 4000, 2000);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_32);
            native_pump();
            attributes.callback = contact_type_32;
            result = create_collision_shape(object, &attributes, context);
            scene_entry(object)->parts.extra_collision = result;
            return result;
        case 38u:
            if (!child_collision_preset)
                native_missing(0x800BE604, 1, 0);
            apply_collision_preset(object, &attributes, child_collision_preset);
            native_pump();
            set_collision_extents(&attributes, spawn_extents.horizontal, spawn_extents.vertical);
            native_pump();
            callback = child_contact_handler;
            goto set_callback;
        case 39u:
            if (scene_entry(object)->parts.state == 20)
                return 20;
            apply_collision_preset(object, &attributes, &preset_type_39);
            native_pump();
            set_collision_extents(&attributes, 2500, 7000);
            native_pump();
            callback = contact_type_39;
            goto set_callback;
        case 40u:
            apply_collision_preset(object, &attributes, &preset_type_39);
            native_pump();
            set_collision_cube(&attributes, 500);
            native_pump();
            callback = contact_type_40;
            goto set_callback;
        case 171u:
            set_collision_extents(&attributes, 1000, 500);
            native_pump();
            set_collision_extents(&attributes, 1000, 500);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_171);
            native_pump();
            callback = contact_pickup;
            goto set_callback;
        case 229u:
        case 230u:
            mode = record->mode;
            set_collision_extents(&attributes, 1000, 500);
            native_pump();
            descriptor = mode == 25 ? &preset_mode_25 : &preset_type_171;
            apply_collision_preset(object, &attributes, descriptor);
            native_pump();
            attributes.callback = contact_pickup;
            result = create_collision_shape(object, &attributes, context);
            scene_entry(object)->collision = result;
            if ((uint32)record->mode == 17)
            {
                result = suspend_collision_shape(result);
                native_pump();
                return result;
            }
            return 17;
        case 231u:
            descriptor = &preset_type_13;
            result = scene_shape(scene_entry(object)->shape)->node_id;
            attributes.callback = contact_type_13;
            attributes.node_id = result;
            set_collision_extents(&attributes, 1000, 1000);
            native_pump();
            mode = scene_entry(object)->parts.parameter;
            if (mode == 149 || mode == 153)
            {
                attributes.radius[1] = 300;
                descriptor = &preset_type_231_wide;
                if (record->heading & 0x4000)
                {
                    attributes.radius[2] = 1000;
                    attributes.radius[0] = 3500;
                }
                else
                {
                    attributes.radius[2] = 3500;
                    attributes.radius[0] = 1000;
                }
            }
            else if (mode == 174)
            {
                heading = (sint16)record->heading;
                if (heading == -16384 || heading == 16384)
                    attributes.radius[0] = 4000;
                else if (heading == -32768 || heading == 0)
                    attributes.radius[2] = 4000;
            }
            else if (mode == 238)
            {
                set_collision_extents(&attributes, 1000, 1200);
                native_pump();
                descriptor = &preset_type_239;
                attributes.callback = contact_type_239;
            }
            if ((uint32)record->parameter == 246)
            {
                mode = child_246_extents[2];
                attributes.radius[0] = child_246_extents[0];
                attributes.radius[1] = child_246_extents[1];
                attributes.radius[2] = mode;
            }
            apply_collision_preset(object, &attributes, descriptor);
            native_pump();
            goto create;
        case 160u:
            mode = record->mode;
            if (mode == 1)
            {
                attributes.offset[0] = 0;
                attributes.offset[1] = 0;
                attributes.offset[2] = 0;
                heading = (sint16)record->heading;
                result = map_metadata.cell_size;
                if (heading != 0 && heading != -32768)
                {
                    attributes.radius[1] = 100;
                    attributes.radius[0] = (sint32)result >> 1;
                    attributes.radius[2] = map_metadata.cell_size;
                }
                else
                {
                    attributes.radius[1] = 100;
                    attributes.radius[0] = result;
                    attributes.radius[2] = (sint32)map_metadata.cell_size >> 1;
                }
            }
            else if (mode == 0 || mode == 2)
            {
                extent = map_metadata.cell_size;
                if (mode == 0)
                    extent >>= 1;
                set_collision_extents(&attributes, extent, 100);
                native_pump();
            }
            apply_collision_preset(object, &attributes, &preset_type_160);
            native_pump();
            attributes.callback = contact_type_160;
            result = create_collision_shape(object, &attributes, context);
            scene_entry(object)->collision = result;
            result = query_shape_contacts(result, 32, context);
            native_pump();
            if (result != 0)
            {
                activate_trigger(record->trigger, 1, context);
                native_pump();
            }
            return result;
        case 242u:
            set_collision_extents(&attributes, (uint32)(((sint32)map_metadata.cell_size) >> 2), 100);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_160);
            native_pump();
            callback = contact_type_242;
            goto set_callback;
        case 243u:
        case 244u:
        case 245u:
        case 246u:
            set_collision_extents(&attributes, (uint32)((((sint32)map_metadata.cell_size) / 3) >> 1), 100);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_160);
            native_pump();
            attributes.callback = contact_type_242;
            result = create_collision_shape(object, &attributes, context);
            type = scene_entry(object)->parts.type;
            scene_entry(object)->collision = result;
            angle = (scene_entry(object)->parts.body_heading + 8u) >> 4;
            /* Keep the created attributes if the type no longer names a distance entry */
            if (type - 243 >= 5)
                return result;
            distance = distances[type - 243];
            dx = (uint32)distance * (uint32)((sint32)((uint32)(uint16)angle_sine_q14[ANGLE_QUARTER_SAMPLES + angle] << 16) >> 30);
            dz = (uint32)distance * (uint32)((sint32)((uint32)(uint16)angle_sine_q14[angle] << 16) >> 30);
            SCENE_POSITION point = {record->position.x + dx, 0, record->position.z + dz};
            create_flanking_child(point, object, context);
            native_pump();
            point.x = record->position.x - dx;
            point.z = record->position.z - dz;
            result = create_flanking_child(point, object, context);
            native_pump();
            return result;
        case 247u:
            set_collision_extents(&attributes, ((sint32)map_metadata.cell_size) / 3 * 2u, 100);
            native_pump();
            apply_collision_preset(object, &attributes, &preset_type_160);
            native_pump();
            callback = contact_type_242;
            goto set_callback;
        case 161u:
        case 168u:
            apply_collision_preset(object, &attributes, &preset_type_161);
            native_pump();
            if (initial_actor_placement(object)->group != 0)
            {
                set_collision_extents(&attributes, 33, 10000);
                native_pump();
            }
            else
            {
                set_collision_extents(&attributes, 1075, 1000);
                native_pump();
            }
            callback = contact_type_161;
            goto set_callback;
        case 255u:
            set_collision_extents(&attributes, 800, 1200);
            native_pump();
            attributes.offset[1] = 1200;
            stats = &scene_entry(object)->parts.player;
            if (stats->collision_time != 0)
                descriptor = &preset_player_180;
            else if ((sint16)stats->passage_active != 0)
                descriptor = &preset_player_172;
            else
                descriptor = &preset_player;
            apply_collision_preset(object, &attributes, descriptor);
            native_pump();
            callback = contact_player;
            goto set_callback;
        default:
            /* The jump table leaves its default target in the original return carrier */
            return type - 2 < 254 ? 0x800BF4D4 : 0;
    }
create_with_extra:
    attributes.callback = callback;
    result = create_collision_shape(object, &attributes, context);
    scene_entry(object)->collision = result;
    result = advance_actor_animation(object, context);
    native_pump();
    return result;
set_callback:
    attributes.callback = callback;
create:
    result = create_collision_shape(object, &attributes, context);
    scene_entry(object)->collision = result;
    return result;
}

static uint32 object_init_parameters(uint32 object, uint32 properties_value, ACTOR_PLACEMENT *record, uint32 limit, ACTOR_PARTS *parts)
{
    FUNCTION_MARKER(0x800A5184, "GAME.BIN");
    uint32 serial = actor_sequence.object_serial;
    parts->update_period = (sint16)limit;
    parts->state = properties_value;
    parts->contact.serial = (uint16)serial;
    uint32 heading = record->heading;
    actor_sequence.object_serial = serial + 1;
    uint32 object_type = parts->type;
    parts->body_heading = (uint16)heading;
    uint32 pitch = record->mode;
    parts->contact.other_serial = 0xFFFF;
    parts->voice = -1;
    parts->mode = (sint16)pitch;
    uint32 result;
    if (object_type == 64)
        result = 64;
    else if (object_type < 65)
    {
        if (object_type == 58)
            result = 1;
        else if (object_type < 59)
        {
            if (object_type == 6)
            {
                result = 0 - 750u;
                record->position.y = result;
                return result;
            }
            result = 56;
            if (object_type != 56)
                return result;
        }
        else
        {
            result = 62;
            if (object_type != 60 && object_type != 62)
                return result;
        }
    }
    else if (object_type == 77 || object_type == 75)
    {
        result = parts->body_heading - 0x8000;
        parts->body_heading = (uint16)result;
        return result;
    }
    else if (object_type < 78)
    {
        result = 75;
        if (object_type != 72)
            return result;
    }
    else
    {
        result = object_type == 167 ? 0 - 1000u : 200;
        if (object_type == 167 || object_type == 235)
            record->position.y = result;
        return result;
    }
    parts->body_heading = 0;
    record->heading = parts->body_heading;
    return result;
}

static uint32 initialize_actor_base(uint32 object, uint32 owner, ACTOR_PLACEMENT *record, uint32 context, ACTOR_PARTS *parts)
{
    FUNCTION_MARKER(0x800BCFBC, "GAME.BIN");
    init_scene_object(object, owner, 0);
    uint32 child = parts->attachments[0];
    if (child != 0)
        init_scene_object(child, (sint32)owner, 0);
    parts->spawn_owner = owner;
    uint32 resource = parts->type;
    const ACTOR_DEFINITION *definition = actor_definition(resource, 0);
    native_pump();
    object_init_parameters(object, definition->initial_state, record, definition->update_period, parts);
    native_pump();
    if ((parts->flags & 16) != 0)
    {
        init_actor_rocking(&parts->rocking);
        native_pump();
    }
    uint32 type = record->type;
    uint32 result;
    uint32 variant;
    switch (type)
    {
        case 2u:
            parts->angle_parameter = 2048;
            parts->action_mode = 4;
            return 4;
        case 13u:
            result = set_actor_travel_time(record, parts);
            native_pump();
            return result;
        case 33u:
            parts->children[0].health = 19200;
            parts->children[1].health = 19200;
            result = (parts->ai.orbit_minimum * 3) >> 1;
            parts->ai.orbit_outer = result;
            return result;
        case 48u:
        case 50u:
            if (type == 48)
                parts->emplacement.direction = record->mode;
            variant = (uint32)record->flags >> 4 & 3;
            result = variant == 0 ? 1000 : variant == 1 ? 800 : 600;
            if (variant < 3)
                parts->emplacement.interval = result;
            return result;
        case 52u:
            parts->emplacement.active_time = 5000;
            variant = (uint32)record->flags >> 4 & 3;
            result = variant == 0 ? 1000 : variant == 1 ? 3500 : variant == 2 ? 2000 : 600;
            if (variant < 3)
            {
                parts->emplacement.interval = variant == 0 ? 1000 : variant == 1 ? 800 : 600;
                parts->emplacement.pause_time = variant == 0 ? 5000 : result;
            }
            return result;
        case 54u:
        case 66u:
        case 74u:
        case 75u:
            parts->emplacement.active_time = record->mode;
            result = record->parameter;
            parts->emplacement.pause_time = result;
            return result;
        case 56u:
        case 58u:
            parts->emplacement.direction = record->mode;
            result = record->parameter;
            parts->emplacement.interval = result;
            return result;
        case 60u:
        case 62u:
            if (type == 60)
                parts->emplacement.direction = record->mode;
            variant = (uint32)record->flags >> 4 & 3;
            if (variant < 3)
            {
                parts->emplacement.active_time = variant == 0 ? 5000 : variant == 1 ? 3200 : 1800;
                result = variant == 0 ? 1000 : variant == 1 ? 800 : 600;
                parts->emplacement.interval = result;
                return result;
            }
            return 1800;
        case 70u:
        case 77u:
            parts->emplacement.interval = 2500;
            return 2500;
        case 72u:
            variant = (uint32)record->flags >> 4 & 3;
            if (variant < 3)
            {
                parts->emplacement.active_time = variant == 0 ? 6000 : variant == 1 ? 4000 : 1000;
                result = variant == 0 ? 3000 : variant == 1 ? 2000 : 1000;
                parts->emplacement.interval = result;
                return result;
            }
            return 1000;
        case 149u:
        case 153u:
            parts->gate_angle = type == 149 ? 13955 : 16384;
            parts->behavior_flags = type == 149 ? 2 : 1;
            break;
        case 164u:
        case 167u:
            parts->emitter.projectile_time = 100;
            parts->emitter.smoke_time = 100;
            return 0;
        case 229u:
        case 230u:
            parts->pickup_mode = record->mode;
            parts->pickup_expiry = record->parameter * 1000 + context;
            return parts->pickup_expiry;
        case 234u:
            result = record->parameter;
            parts->formation.options = (uint8)result;
            return result;
        case 236u:
            return 20;
        case 238u:
            set_actor_travel_time(record, parts);
            native_pump();
            /* Fall through to the shared attached-object initialization */
        case 174u:
            break;
        case 255u:
        {
            PLAYER_INVENTORY *inventory = &parts->inventory;
            PLAYER_STATE *stats = &parts->player;
            uint32 initial = arena_options.wins;
            stats->weapon_voice = (uint16)65535;
            stats->lives_or_wins = (uint8)initial;
            if (game_session.player_count >= 2)
            {
                stats->lives_or_wins = (uint8)0;
                for (uint32 i = 0; i < 8; ++i)
                {
                    sint32 value = (sint8)arena_options.weapon_level[i];
                    if (value != 0)
                    {
                        inventory->level[i] = (uint8)(value - 1u);
                        inventory->owned[i] = (uint8)1;
                    }
                    else
                        inventory->owned[i] = (uint8)0;
                }
                for (uint32 i = 0; i < 5; ++i)
                {
                    inventory->ammo[i] = arena_options.ammo[i];
                }
            }
            else
            {
                stats->lives_or_wins = checkpoint.selected_weapon;
                for (uint32 i = 0; i < 13; ++i)
                {
                    inventory->owned[i] = checkpoint.owned[i];
                    inventory->level[i] = checkpoint.weapon_level[i];
                }
                for (uint32 i = 0; i < 5; ++i)
                {
                    inventory->ammo[i] = checkpoint.ammo[i];
                }
            }
            for (uint32 table = 0; table < CONTROL_PLAYERS; ++table)
            {
                for (uint32 i = 0; i < CONTROL_SAVED_BUTTONS; ++i)
                {
                    uint32 value = checkpoint.button[table][i];
                    control_mappings[table].button[i] = value;
                }
            }
            stats->heading = record->heading;
            round_state.fade_time_ms = context + 500;
            parts->heading.resume_time = context;
            round_state.fade_intensity = 255;
            parts->heading.steer_time = context;
            parts->heading.angle = record->heading;
            return 1;
        }
        default:
            /* Preserve the actual switch arithmetic or default jump-address return */
            return type - 2 < 254 ? 0x800BD7C4 : (type - 2) * 4;
    }
    child = scene_lists.offset_child;
    parts->offset_child = child;
    scene_entry(child)->parts.link_flags = 1;
    scene_entry(child)->parts.peer = object;
    return child;
}

NODE_ROTATION *start_node_rotation(NODE_ROTATION **owner, uint32 node, uint32 rate_x, uint32 rate_y, uint32 rate_z)
{
    FUNCTION_MARKER(0x800A9D9C, "GAME.BIN");
    NODE_ROTATION *rotation = calloc(1, sizeof(*rotation));
    if (!rotation)
        abort();
    rotation->owner = owner;
    rotation->node = node;
    set_rotation_rates(rotation, rate_x, rate_y, rate_z, 1);
    rotation->next = actor_schedule.rotation_head;
    actor_schedule.rotation_head = rotation;
    *owner = rotation;
    return rotation;
}

static void initialize_actor_behavior(uint32 object, uint32 owner, ACTOR_PLACEMENT *record, uint32 context)
{
    FUNCTION_MARKER(0x800BFF00, "GAME.BIN");
    uint32 resource = scene_entry(object)->parts.type;
    uint32 result;
    uint32 node;
    SCENE_ENTRY *entry = scene_entry(object);
    uint32 size;
    if (resource == 40)
    {
        node = find_scene_part(scene_parent(scene_entry(object)->node), 65861);
        native_pump();
        start_node_rotation(&entry->rotation, node, 0, 0, 0);
        native_pump();
        entry->rotation->y = (uint16)-record->heading;
        return;
    }
    if (resource == 165)
    {
        node = find_scene_part(scene_parent(scene_entry(object)->node), 65781);
        native_pump();
        if ((uint32)record->group != 0)
        {
            start_node_rotation(&entry->rotation, node, 0, 0, 0);
            native_pump();
            result = 24;
        }
        else
        {
            uint32 offset = 0 - 60 * scene_entry(object)->parts.mode;
            start_node_rotation(&entry->rotation, node, 0, 0, offset);
            native_pump();
            result = 25;
        }
        scene_entry(object)->parts.state = result;
        return;
    }
    if (resource >= 166)
    {
        if (resource >= 229 && resource < 231)
        {
            start_node_rotation(&entry->rotation, scene_entry(object)->node, 0, 500, 0);
            native_pump();
        }
        return;
    }
    if (resource == 159)
    {
        node = find_scene_part(scene_parent(scene_entry(object)->node), 65574);
        native_pump();
        start_node_rotation(&entry->rotation, node, 0, 5000 - record->mode, 0);
        native_pump();
        bind_actor_children(object, 1);
        native_pump();
        position_actor_159_child(object, context);
        native_pump();
        return;
    }
    if (resource == 33 || resource == 36 || resource == 41)
    {
        CLIP_QUEUE_STATE queue = reset_clip_queue(object, context);
        native_pump();
        if (resource != 41)
            entry->parts.ai.repeat_delay = 260;
        ACTOR_ANIMATION *animation = create_actor_animation(scene_node(scene_entry(object)->node)->child->handle, object);
        native_pump();
        animation->queue = queue;
        const ACTOR_CLIP *clips = resource == 33 ? actor_33_clips : resource == 36 ? actor_36_clips : actor_41_clips;
        load_actor_clip(animation, clips[0].handle, context);
        native_pump();
        if (resource != 41)
            animation->clips = clips;
        animation->queue.marker = clips[0].marker_frame;
        entry->parts.approach_end = context + 5000;
        entry->parts.approach_start = context + 4000;
        if (resource == 33)
        {
            bind_actor_children(object, 2);
            native_pump();
            scene_entry(object)->parts.angle_parameter = 4096;
            scene_entry(object)->parts.action_mode = 1;
            advance_actor_animation(object, context);
            native_pump();
            position_actor_33_children(object, context);
            native_pump();
            uint32 current_resource = scene_entry(object)->parts.type;
            music.requested_track = 8;
            actor_schedule.boss = object;
            size = actor_base_health(current_resource) & 0xFFFF;
            native_pump();
            size += entry->parts.children[0].health;
            size += entry->parts.children[1].health;
            level_hud.maximum_health = size;
            level_hud.health = size;
            {
                set_boss_home(record->position);
                native_pump();
                return;
            }
        }
        uint32 current_resource;
        if (resource == 36)
        {
            bind_actor_children(object, 1);
            native_pump();
            advance_actor_animation(object, context);
            native_pump();
            position_actor_36_child(object, context);
            native_pump();
            music.requested_track = 18;
            queue_actor_clip(object, 0);
            native_pump();
            current_resource = scene_entry(object)->parts.type;
        }
        else
        {
            disable_actor_clips(object);
            native_pump();
            current_resource = scene_entry(object)->parts.type;
            music.requested_track = 28;
        }
        actor_schedule.boss = object;
        size = actor_base_health(current_resource) & 0xFFFF;
        native_pump();
        level_hud.maximum_health = size;
        level_hud.health = size;
        {
            set_boss_home((SCENE_POSITION){0});
            native_pump();
            return;
        }
    }
    if (resource == 39)
    {
        if ((uint32)record->mode != 0)
        {
            node = find_scene_part(object, 65842);
            native_pump();
            set_shape_model(node, 163);
            native_pump();
            scene_entry(object)->parts.state = 20;
        }
        else
        {
            node = find_scene_part(scene_parent(scene_entry(object)->node), 65843);
            native_pump();
            start_node_rotation(&entry->rotation, node, 0, 300, 0);
            native_pump();
            uint32 current_resource = scene_entry(object)->parts.type;
            scene_entry(object)->parts.angle_parameter = 0x2000;
            actor_schedule.boss = object;
            size = actor_base_health(current_resource) & 0xFFFF;
            native_pump();
            level_hud.maximum_health = size;
            level_hud.health = size;
            scene_entry(object)->parts.behavior_time = context;
        }
        for (uint32 i = 0; i < ACTOR_SLOT_COUNT; ++i)
        {
            uint32 candidate = actor_slots[i].object;
            if (candidate != 0 && actor_slots[i].type == 40)
            {
                set_rotation_rates(scene_entry(candidate)->rotation, 0, 1200, 0, 1);
                native_pump();
            }
        }
        music.requested_track = 13;
        {
            set_boss_home(record->position);
            native_pump();
            return;
        }
    }
    if (resource == 37)
    {
        set_boss_home(record->position);
        native_pump();
        return;
    }
    if (resource == 32)
    {
        boss_turrets_init(owner, object, context);
        native_pump();
        node = find_scene_part(scene_parent(scene_entry(object)->node), 66002);
        native_pump();
        start_node_rotation(&entry->rotation, node, 0, 300, 0);
        native_pump();
        uint32 current_resource = scene_entry(object)->parts.type;
        music.requested_track = 23;
        actor_schedule.boss = object;
        size = (actor_base_health(current_resource) & 0xFFFF) + 64000;
        native_pump();
        level_hud.maximum_health = size;
        level_hud.health = size;
        set_boss_home((SCENE_POSITION){0});
        native_pump();
        scene_entry(object)->parts.parameter = 5;
        scene_entry(object)->parts.behavior_time = context;
    }
}

void copy_actor_placement(ACTOR_PLACEMENT *destination, const ACTOR_PLACEMENT *source)
{
    FUNCTION_MARKER(0x800C0FA8, "GAME.BIN");
    *destination = *source;
}

static void clear_actor_parts(ACTOR_PARTS *parts)
{
    FUNCTION_MARKER(0x800C1068, "GAME.BIN");
    *parts = (ACTOR_PARTS){0};
}

static void apply_actor_defaults(uint32 object, const ACTOR_DEFAULTS *defaults)
{
    FUNCTION_MARKER(0x800900E0, "GAME.BIN");
    uint32 type = scene_entry(object)->parts.type;
    if (!defaults || type == 229 || type == 235 || type == 230 || type == 160 || type == 242 || type == 237 || type == 240 || type == 254)
        return;

    ACTOR_PARTS *parts = &scene_entry(object)->parts;
    if (!(parts->flags & 1))
        return;
    ACTOR_AI *output = &parts->ai;
    output->far_range = defaults->far_range;
    output->near_range = defaults->near_range;
    output->action_delay = (sint16)defaults->action_delay;
    output->repeat_delay = (sint16)defaults->repeat_delay;
}

static uint32 apply_object_difficulty(uint32 object)
{
    FUNCTION_MARKER(0x80099514, "GAME.BIN");
    if (scene_entry(object)->parts.type == 255)
        return 1;
    uint32 difficulty = game_options.difficulty;
    if (difficulty == 0 || difficulty == 2 || difficulty == 3)
    {
        ACTOR_SLOT *slot = scene_entry(object)->slot;
        if (slot)
        {
            uint32 value = slot->health;
            if (difficulty == 0)
                value >>= 1;
            else if (difficulty == 2)
                value = (value * 3) >> 1;
            else
                value <<= 1;
            slot->health = (uint16)value;
        }
    }
    if (!(scene_entry(object)->parts.flags & 2))
        return 1;
    ACTOR_WEAPON *weapon = actor_weapon(object);
    difficulty = game_options.difficulty;
    if (difficulty == 1)
        return 1;
    if (difficulty == 0)
        return (uint16)weapon->cooldown[0];
    if (difficulty != 2 && difficulty != 3)
        return 3;
    sint32 fourth = weapon->advance_delay[1];
    for (uint32 i = 0; i < 2; ++i)
    {
        weapon->cooldown[i] /= (sint32)difficulty;
        weapon->advance_delay[i] /= (sint32)difficulty;
    }
    if (difficulty == 2)
        return weapon->advance_delay[1];
    return (uint32)((uint64)((sint64)fourth * 1431655766) >> 32);
}

static uint32 setup_actor_effects(uint32 object, uint32 context, ACTOR_PLACEMENT *record)
{
    FUNCTION_MARKER(0x800BF4FC, "GAME.BIN");
    const uint32 *attachments = scene_entry(object)->parts.attachments;
    const ACTOR_DEFINITION *details;
    uint32 nodes[4], index = 0, node, result, type;
    TERRAIN_SETUP setup = {.node_id = 0x10000001};
    const TERRAIN_PRESET *preset;
    uint32 model;
    SCENE_POSITION position;
    sint32 kind, parameter;
    nodes[0] = object;
    nodes[1] = attachments[0];
    nodes[2] = attachments[1];
    nodes[3] = attachments[2];
    do
    {
        details = actor_definition(scene_entry(object)->parts.type, (uint32)(sint32)(sint16)index);
        parameter = details->effect_flags;
        kind = (sint16)resolve_actor_effect_kind(details->effect_kind, record);
        native_pump();
        /* The descriptor array contains the owner and at most three attachments */
        if (kind != 102 && (uint32)(sint32)(sint16)index < 4)
        {
            node = nodes[(uint32)(sint32)(sint16)index];
            set_effect_flags(create_object_effect(node, (uint8)kind), parameter);
            native_pump();
        }
        ++index;
    } while (details->part_count >= 2);
    type = scene_entry(object)->parts.type;
    if (type < 152)
    {
        if (type >= 150)
        {
            model = scene_entry(object)->node;
            scene_entry(object)->parts.state = 8;
            scene_node(model)->velocity.y = -1000;
            goto activate;
        }
        if (type < 9)
        {
            if (type >= 6 || type == 2)
                goto ordinary;
            if (type >= 2 && type < 5)
            {
                setup.node_id = scene_shape(scene_entry(object)->shape)->node_id;
                goto create_effect;
            }
            return type < 5;
        }
        if (type >= 17)
        {
            if (type >= 32 || type < 20)
                return type < 20;
            goto ordinary;
        }
        if (type >= 15)
        {
            if (record->position.y != 0)
            {
                model = scene_entry(object)->node;
                scene_entry(object)->parts.state = 8;
                scene_node(model)->velocity.y = 1000;
            }
            else
            {
                model = scene_entry(object)->node;
                scene_entry(object)->parts.state = 6;
                set_node_velocity(model, (SCENE_VELOCITY){0});
            }
            schedule_default_actor_event(object, 0, context + scene_entry(object)->parts.update_period);
            native_pump();
            update_velocity_flags(scene_entry(object)->node);
            type = scene_entry(object)->parts.type;
            if (type == 15)
                setup.node_id = 65801;
            else if (type == 16)
                setup.node_id = 65806;
            goto create_effect;
        }
        if (type == 10)
            goto create_effect;
        return 10;
    }
    if (type == 224)
        goto stationary;
    if (type >= 225)
    {
        if (type == 238)
        {
            setup.node_id = 65897;
            goto stationary;
        }
        if (type < 239)
        {
            if (type >= 231 || type < 229)
                return type < 229;
            if (scene_entry(object)->parts.pickup_mode == 17)
            {
                uint32 rotation_node = scene_entry(object)->node;
                native_pump();
                uint32 heading = record->heading;
                MATRIX orientation = heading_basis((uint16)heading);
                store_node_basis(rotation_node, &orientation);
                SCENE_VELOCITY velocity = {0};
                if (record->position.y != 0)
                {
                    velocity.y = 1500;
                    velocity.z = 1000;
                }
                set_node_velocity(scene_entry(object)->node, rotate_velocity_y(velocity, heading));
                invalidate_object_matrix(scene_entry(object)->node);
                position.x = record->position.x;
                position.y = (sint32)record->position.y;
                position.z = record->position.z;
                if ((sint32)record->position.y < 0)
                {
                    record->position.y = 10;
                    position.y = 10;
                }
                set_node_position(scene_entry(object)->node, position, context);
                invalidate_object_matrix(scene_entry(object)->node);
                scene_entry(object)->parts.state = 8;
                goto activate;
            }
            if ((sint32)record->position.y > 0)
            {
                model = scene_entry(object)->node;
                scene_entry(object)->parts.state = 8;
                scene_node(model)->velocity.y = 1000;
            }
            else if ((sint32)record->position.y < 0)
            {
                model = scene_entry(object)->node;
                scene_entry(object)->parts.state = 4;
                set_node_velocity(model, (SCENE_VELOCITY){.y = 2000});
            }
            else
            {
                model = scene_entry(object)->node;
                scene_entry(object)->parts.state = 6;
                set_node_velocity(model, (SCENE_VELOCITY){0});
            }
            goto activate;
        }
        if (type != 255)
            return 255;
        setup.node_id = 65605;
        preset = &terrain_player;
        setup.callback = player_terrain_contact;
        goto create_stationary;
    }
    if (type == 160)
        return 1;
    if (type >= 161)
    {
        if (type >= 182 || type < 180)
            return type < 180;
        goto create_effect;
    }
    if (type == 156)
    {
        increment_effect_counter(&scene_entry(object)->grid_effect);
        native_pump();
        set_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
        result = attachments[0];
        if (result != 0)
        {
            increment_effect_counter(&scene_entry(result)->grid_effect);
            native_pump();
            return set_node_velocity(scene_entry(attachments[0])->node, (SCENE_VELOCITY){0});
        }
        return result;
    }
    if (type == 159)
    {
        if (game_session.player_count < 2)
            return 1;
        uint32 counter = increment_effect_counter(&scene_entry(attachments[0])->grid_effect);
        native_pump();
        return counter;
    }
    return 159;
ordinary:
    /* The type is reloaded after earlier effect creation */
    switch (scene_entry(object)->parts.type)
    {
        case 2u:
            setup.node_id = 65836;
            break;
        case 20u:
            setup.node_id = 65557;
            break;
        case 21u:
            setup.node_id = 65546;
            break;
        case 22u:
            setup.node_id = 65690;
            break;
        case 23u:
            setup.node_id = 65770;
            break;
        case 24u:
            setup.node_id = 65795;
            break;
        case 25u:
            setup.node_id = 65699;
            break;
        case 26u:
            setup.node_id = 65648;
            break;
        case 27u:
            setup.node_id = 65675;
            break;
        case 28u:
            setup.node_id = 65786;
            break;
        case 29u:
            setup.node_id = 65815;
            break;
        case 30u:
            setup.node_id = 65885;
            break;
        case 31u:
            setup.node_id = 65903;
            break;
        default:
            break;
    }
    preset = &terrain_ship;
    setup.callback = ship_terrain_contact;
    goto create_stationary;
stationary:
    preset = &terrain_bounce;
    setup.callback = bounce_terrain_contact;
create_stationary:
    apply_terrain_preset(object, &setup, preset);
    native_pump();
    result = create_terrain_collider(object, &setup, context);
    scene_entry(object)->terrain = result;
    return result;
activate:
    update_velocity_flags(scene_entry(object)->node);
create_effect:
    result = create_landing_collider(object, &setup, context);
    native_pump();
    return result;
}

static uint32 setup_actor(uint32 object, uint32 owner, ACTOR_PLACEMENT *record, uint32 context, ACTOR_PARTS *parts)
{
    FUNCTION_MARKER(0x800BC718, "GAME.BIN");
    ACTOR_PLACEMENT initial;
    copy_actor_placement(&initial, record);
    initialize_actor_base(object, owner, record, context, parts);
    native_pump();
    register_actor_parts(object, context, &initial, parts);
    native_pump();
    const ACTOR_DEFAULTS *defaults = bind_actor_model(object);
    native_pump();
    apply_actor_defaults(object, defaults);
    native_pump();
    create_actor_model(object, record, context);
    native_pump();
    configure_actor_shape(object, record);
    native_pump();
    initialize_actor_weapons(object, record, context);
    native_pump();
    uint32 object_type;
    if (record->type != 234 && record->type != 254 && record->type != 164 && record->type != 167 && record->type - 248 >= 2 && record->type != 160)
    {
        resolve_shape_links(scene_entry(object)->shape);
    }
    apply_actor_transform(object, record, context);
    native_pump();
    object_type = scene_entry(object)->parts.type;
    if (object_type != 237 && object_type != 240)
    {
        initialize_actor_behavior(object, owner, record, context);
        native_pump();
        if (!actor_heading(object) || scene_entry(object)->parts.type == 255)
        {
            stop_actor_parts(object);
            native_pump();
        }
        else
        {
            store_node_velocity(scene_entry(object)->node, (SCENE_VELOCITY){0});
            native_pump();
            update_velocity_flags(scene_entry(object)->node);
            native_pump();
        }
    }
    setup_actor_collision(object, context, record);
    native_pump();
    setup_actor_effects(object, context, record);
    native_pump();
    apply_object_difficulty(object);
    native_pump();
    /* Original 800A499C is jr ra followed by nop */
    schedule_actor_events(object, context, record);
    native_pump();
    return object;
}

uint32 create_actor(uint32 owner, ACTOR_PLACEMENT *record, uint32 context)
{
    FUNCTION_MARKER(0x800BC3D8, "GAME.BIN");
    ACTOR_PLACEMENT temporary_record = {0};
    uint32 object = 0;
    const ACTOR_DEFINITION *details = actor_definition(record->type, 0);
    uint32 object_type = record->type;
    uint32 flags = details->creation_flags;
    switch (object_type)
    {
        case 33u:
        case 36u:
        case 159u:
        {
            uint32 saved_index;
            uint32 mode;
            if (object_type == 33)
            {
                saved_index = record->group;
                child_collision_preset = &preset_child_33;
                spawn_extents = (SPAWN_EXTENTS){2000u, 2000u};
                child_contact_handler = contact_child_33;
                mode = 2;
            }
            else if (object_type == 36)
            {
                saved_index = record->group;
                child_collision_preset = &preset_child_36;
                spawn_extents = (SPAWN_EXTENTS){2000u, 625u};
                child_contact_handler = contact_child_36;
                mode = 1;
            }
            else
            {
                child_collision_preset = &preset_child_159;
                child_contact_handler = contact_child_159;
                spawn_extents = (SPAWN_EXTENTS){2000u, 1000u};
                saved_index = record->group;
                mode = 1;
            }
            create_actor_children(owner, record, &temporary_record, mode, context);
            native_pump();
            record->group = (uint16)saved_index;
            break;
        }
        case 48u:
        case 50u:
        case 52u:
        case 54u:
        case 56u:
        case 58u:
        case 60u:
        case 62u:
        case 64u:
        case 66u:
        case 70u:
        case 72u:
        case 74u:
        case 75u:
        case 77u:
            flags |= 3;
            break;
        case 149u:
        case 153u:
        case 174u:
        case 238u:
        {
            uint32 saved_index = record->group;
            record = create_offset_child(owner, record, &temporary_record, (object_type == 149 ? 3350 : object_type == 153 ? 3400 : 0), context);
            record->group = (uint16)saved_index;
            break;
        }
        case 248u:
            choose_spawn_cell(record->position.x, record->position.z);
            native_pump();
            break;
        default:
            break;
    }
    if ((sint32)collision_slots.available > 0)
    {
        uint32 size = actor_storage_size(flags);
        native_pump();
        object = allocate_pool_object(size);
        native_pump();
        ACTOR_PARTS parts;
        clear_actor_parts(&parts);
        native_pump();
        if (object != 0)
        {
            parts.flags = flags;
            parts.parameter = (uint8)record->parameter;
            assign_attachment_ids(object, flags, &parts);
            native_pump();
            uint32 mode;
            if ((flags & 4) != 0)
            {
                init_heading_state(&parts.heading, record, context);
                native_pump();
                mode = 1;
            }
            else
                mode = 6;
            if ((flags & 1) != 0)
            {
                init_actor_ai(&parts.ai, (uint8)mode);
                native_pump();
                if ((flags & 0x40) != 0)
                {
                    parts.ai.body_aim = 1;
                }
            }
            parts.type = record->type;
            setup_actor(object, owner, record, context, &parts);
            native_pump();
            scene_entry(object)->last_update = context;
        }
    }
    return object;
}

uint32 actor_base_health(uint32 resource)
{
    FUNCTION_MARKER(0x800901A8, "GAME.BIN");
    const ACTOR_DEFINITION *properties = actor_definition(resource, 0);
    native_pump();
    return properties->defaults ? properties->defaults->health : 0;
}

uint32 actor_activation_flags(uint32 resource)
{
    FUNCTION_MARKER(0x800A0D10, "GAME.BIN");
    const ACTOR_DEFINITION *properties = actor_definition(resource, 0);
    native_pump();
    return properties->activation_flags;
}

void set_collision_extents(COLLISION_SETUP *setup, uint32 value, uint32 middle)
{
    FUNCTION_MARKER(0x800C0F70, "GAME.BIN");
    setup->radius[0] = value;
    setup->radius[1] = middle;
    setup->radius[2] = value;
    setup->offset[0] = 0;
    setup->offset[1] = 0;
    setup->offset[2] = 0;
}
