#include <stdlib.h>

#include "scene_effects.h"
#include "actor_slots.h"
#include "native_heap.h"
#include "world_grid.h"
#include "native_runtime.h"
#include "sound.h"
#include "scene_matrices.h"
#include "collision_slots.h"
#include "session.h"
#include "fixed_angles.h"
#include "psx.h"
#include "actors.h"
#include "heap_blocks.h"
#include "xport.h"
#include "sprite_packets.h"
#include "scene_graph.h"
#include "actor_events.h"
#include "actor_lifecycle.h"

static SCENE_EFFECT *unlink_scene_effect(uint32 object)
{
    FUNCTION_MARKER(0x80092C14, "GAME.BIN");
    SCENE_EFFECT **link = &scene_lists.effect_head;
    while (*link && (*link)->object != object)
    {
        link = &(*link)->next;
    }
    SCENE_EFFECT *effect = *link;
    if (!effect)
        abort();
    *link = effect->next;
    return effect;
}

static void release_scene_effect_parts(SCENE_EFFECT *effect)
{
    FUNCTION_MARKER(0x80092A8C, "GAME.BIN");
    uint32 object = effect->object;
    if (!effect->attached)
    {
        release_object_effect(&effect->display_owner->grid_effect);
        native_pump();
        free_geometry_object(effect->shape);
        native_pump();
        release_node_tree(scene_entry(object)->node);
        native_pump();
    }
    else if (effect->display_owner)
    {
        set_shape_model(effect->shape, 0);
        native_pump();
    }
    effect->display_owner = NULL;
    native_pump();
    unregister_scene_entry(object);
    unlink_scene_object(object);
    native_pump();
}

uint32 destroy_scene_effect(uint32 object)
{
    FUNCTION_MARKER(0x80092B30, "GAME.BIN");
    SCENE_EFFECT *effect = unlink_scene_effect(object);
    release_scene_effect_parts(effect);
    free(effect);
    return release_pool_object(object);
}

static uint32 expire_scene_effect(uint32 object, uint32 unused, uint32 time)
{
    FUNCTION_MARKER(0x80092BA8, "GAME.BIN");
    return destroy_scene_effect(object);
}

void unregister_scene_entry(uint32 object)
{
    FUNCTION_MARKER(0x800955B0, "GAME.BIN");
    reset_scene_event(&scene_entry(object)->event);
    native_pump();
    SCENE_ENTRY *previous = NULL;
    SCENE_ENTRY *entry = scene_lists.first_object;
    while (entry && entry->object != object)
    {
        previous = entry;
        entry = entry->next;
    }
    if (!entry)
        abort();
    if (grid_heading == &entry->parts.heading)
        grid_heading = NULL;
    if (previous)
        previous->next = entry->next;
    else
        scene_lists.first_object = entry->next;
    if (entry == scene_lists.last_object)
        scene_lists.last_object = previous;
    for (SCENE_EFFECT *effect = scene_lists.effect_head; effect; effect = effect->next)
    {
        if (effect->display_owner == entry)
            effect->display_owner = NULL;
    }
    release_node_rotations(entry);
    scene_object(object)->entry = NULL;
    free(entry);
}

static const uint32 texture_handles_450[] = {
    450,
    451,
    452,
    453,
    454,
    455,
    456,
    457,
    458,
    459,
    460,
    461,
    462,
    463,
    163,
    163,
};
const EFFECT_FRAMES effect_frames_450 = {texture_handles_450, 16};

static const uint32 texture_handles_1363[] = {
    1363,
    1364,
    1365,
    1366,
    1367,
    1368,
    1369,
    1370,
    1371,
    1372,
    1373,
    1374,
    1375,
    1376,
    1377,
    1378,
};
const EFFECT_FRAMES effect_frames_1363 = {texture_handles_1363, 16};

static const uint32 texture_handles_607[] = {
    607,
    608,
    609,
    610,
    611,
    612,
    613,
};
const EFFECT_FRAMES effect_frames_607 = {texture_handles_607, 7};

static const uint32 texture_handles_466[] = {
    466,
    467,
    468,
    469,
    470,
    471,
    472,
    473,
};
const EFFECT_FRAMES effect_frames_466 = {texture_handles_466, 8};

static const uint32 texture_handles_1161[] = {
    1161,
    1162,
    1163,
    1164,
    1165,
    1166,
    1167,
    1168,
    1169,
    1170,
    1171,
    1172,
};
const EFFECT_FRAMES effect_frames_1161 = {texture_handles_1161, 12};

static const uint32 texture_handles_1173[] = {
    1173,
    1174,
    1175,
    1176,
    1177,
    1178,
    1179,
    1180,
    1181,
};
const EFFECT_FRAMES effect_frames_1173 = {texture_handles_1173, 9};

static const uint32 texture_handles_418[] = {
    418,
    419,
    420,
    421,
    422,
    423,
    424,
    425,
};
const EFFECT_FRAMES effect_frames_418 = {texture_handles_418, 8};

static const uint32 texture_handles_442[] = {
    442,
    443,
    444,
    445,
    446,
    447,
    448,
    449,
};
const EFFECT_FRAMES effect_frames_442 = {texture_handles_442, 8};

static const uint32 texture_handles_554[] = {
    554, 555, 556, 557, 558, 559, 554, 555, 556, 557, 558, 559, 554, 555, 556, 557, 558, 559, 554, 555, 556, 557, 558, 559, 554, 555, 556, 557, 558, 559, 554, 555, 556, 557, 558, 559, 554, 555, 556, 557, 558, 559, 554, 555, 556, 557, 558, 559, 554, 555, 556, 557, 558, 559, 554, 555, 556, 557, 558, 559,
};
const EFFECT_FRAMES effect_frames_554 = {texture_handles_554, 60};

static const uint32 texture_handles_560[] = {
    560,
    561,
    562,
};
const EFFECT_FRAMES effect_frames_560 = {texture_handles_560, 3};

static const uint32 texture_handles_42[] = {
    42,
};
const EFFECT_FRAMES effect_frames_42 = {texture_handles_42, 1};

static const uint32 texture_handles_563[] = {
    563,
    564,
    565,
    566,
    567,
    568,
    569,
    570,
};
const EFFECT_FRAMES effect_frames_563 = {texture_handles_563, 8};

static const uint32 texture_handles_483[] = {
    483,
    484,
    485,
    486,
    487,
};
const EFFECT_FRAMES effect_frames_483 = {texture_handles_483, 5};

static const uint32 texture_handles_1183[] = {
    1183,
    1184,
    1185,
    1186,
    1187,
};
const EFFECT_FRAMES effect_frames_1183 = {texture_handles_1183, 5};

static const uint32 texture_handles_1188[] = {
    1188,
    1189,
    1190,
    1191,
    1192,
    1193,
    1194,
    1195,
    1196,
    1197,
    1198,
    1199,
    1200,
    1201,
    1202,
    1203,
};
const EFFECT_FRAMES effect_frames_1188 = {texture_handles_1188, 16};

static const uint32 texture_handles_489[] = {
    489,
};
const EFFECT_FRAMES effect_frames_489 = {texture_handles_489, 1};

static const uint32 texture_handles_490[] = {
    490,
};
const EFFECT_FRAMES effect_frames_490 = {texture_handles_490, 1};

static const uint32 texture_handles_530[] = {
    530,
    531,
    532,
    533,
    534,
    535,
    536,
    537,
};
const EFFECT_FRAMES effect_frames_530 = {texture_handles_530, 8};

static const uint32 texture_handles_538[] = {
    538,
    539,
    540,
    541,
    542,
    543,
    544,
    545,
};
const EFFECT_FRAMES effect_frames_538 = {texture_handles_538, 8};

static const uint32 texture_handles_491[] = {
    491,
    492,
    493,
    494,
    495,
    496,
    497,
    498,
    499,
    500,
    501,
    502,
    503,
    504,
    505,
    506,
};
const EFFECT_FRAMES effect_frames_491 = {texture_handles_491, 16};

static const uint32 texture_handles_507[] = {
    507,
    508,
    509,
    510,
    511,
    512,
    513,
    514,
    515,
    516,
    517,
    518,
    519,
    520,
    521,
    522,
    523,
    524,
};
const EFFECT_FRAMES effect_frames_507 = {texture_handles_507, 18};

static const uint32 texture_handles_525[] = {
    525,
    526,
    527,
    528,
    529,
    529,
};
const EFFECT_FRAMES effect_frames_525 = {texture_handles_525, 6};

static const uint32 texture_handles_546[] = {
    546,
    547,
    548,
    549,
    550,
    551,
    552,
    553,
};
const EFFECT_FRAMES effect_frames_546 = {texture_handles_546, 8};

static const uint32 texture_handles_579[] = {
    579,
    580,
    581,
    582,
    583,
    584,
    585,
    586,
    587,
    588,
    589,
    590,
    591,
    592,
};
const EFFECT_FRAMES effect_frames_579 = {texture_handles_579, 14};

static const uint32 texture_handles_593[] = {
    593,
    594,
    595,
    596,
    597,
    598,
    599,
    600,
    601,
    602,
    603,
    604,
    605,
    606,
};
const EFFECT_FRAMES effect_frames_593 = {texture_handles_593, 14};

static const uint32 texture_handles_1207[] = {
    1207,
    1207,
};
const EFFECT_FRAMES effect_frames_1207 = {texture_handles_1207, 2};

const EFFECT_FRAMES effect_frames_450_short = {texture_handles_450, 14};
const EFFECT_FRAMES effect_frames_451 = {texture_handles_450 + 1, 5};
const EFFECT_FRAMES effect_frames_596 = {texture_handles_593 + 3, 11};

uint32 init_effect_record(uint32 node, uint32 time, EFFECT_REQUEST *play)
{
    FUNCTION_MARKER(0x800B8E40, "GAME.BIN");
    play->basis = identity_q14;
    play->position = node_world_position(node, time);
    play->attachment = 0;
    play->mode = 4;
    play->velocity = (SCENE_VELOCITY){0};
    play->pause = 0;
    play->repeats = 1;
    play->flags = 0;
    return 1;
}

static uint32 schedule_scene_effect(uint32 object, uint32 value, uint32 expires)
{
    FUNCTION_MARKER(0x80092B74, "GAME.BIN");
    scene_entry(object)->event.handler = expire_scene_effect;
    scene_entry(object)->event.context = value;
    scene_entry(object)->event.due = expires;
    uint32 queued = enqueue_event(&scene_entry(object)->event);
    native_pump();
    return queued;
}

static void link_scene_effect(SCENE_EFFECT *effect)
{
    FUNCTION_MARKER(0x80092BD8, "GAME.BIN");
    effect->next = scene_lists.effect_head;
    scene_lists.effect_head = effect;
}

uint32 create_scene_effect(uint32 owner, uint32 time, uint32 flags, const EFFECT_REQUEST *play)
{
    FUNCTION_MARKER(0x80092408, "GAME.BIN");
    uint32 allocated = allocate_pool_object(204);
    uint32 object = allocated;
    init_scene_object(object, owner, 0);
    scene_object(object)->kind = SCENE_PARTICLE;
    register_scene_entry(object, 30, destroy_scene_effect, time);
    SCENE_EFFECT *effect = calloc(1, sizeof(*effect));
    if (!effect)
        abort();
    effect->object = object;
    effect->attached = play->attachment != 0;
    if (effect->attached)
    {
        effect->shape = play->shape;
        effect->display_owner = scene_entry(play->attachment);
    }
    else
    {
        scene_entry(object)->node = create_default_node(object, time);
        uint32 shape = create_default_shape(object);
        uint32 node = scene_entry(object)->node;
        scene_entry(object)->shape = shape;
        scene_object(node)->identifier = 0x10000001;
        scene_shape(scene_entry(object)->shape)->node_id = 0x10000001;
        shape = scene_entry(object)->shape;
        scene_shape(shape)->model = play->textures.handles[0];
        resolve_shape_links(scene_entry(object)->shape);
        set_node_position(scene_entry(object)->node, play->position, time);
        set_node_velocity(scene_entry(object)->node, play->velocity);
        node = scene_entry(object)->node;
        set_node_basis(node, &play->basis);
        GRID_EFFECT *behavior = create_object_effect(object, (uint8)flags);
        set_effect_flags(behavior, play->flags == 0 ? 2 : 8);
        native_pump();
        effect->display_owner = scene_entry(object);
        effect->shape = scene_entry(object)->shape;
    }
    effect->start = time;
    effect->frame_count = play->frame_count;
    effect->mode = play->mode;
    effect->initial = play->initial;
    effect->final = play->final;
    effect->textures = play->textures;
    effect->duration = play->duration;
    uint32 initial = effect->initial, final = effect->final;
    if (initial == final)
        effect->angle = initial;
    uint32 mode = effect->mode;
    switch (mode)
    {
        case 1u:
        case 2u:
        case 4u:
        case 8u:
        case 16u:
        case 64u:
        {
            uint32 duration = effect->duration;
            uint32 pause = play->pause;
            uint32 repeats = mode == 64 ? 1 : play->repeats;
            if (mode == 2 || mode == 8)
                duration *= 2;
            effect->duration = duration;
            effect->lifetime = (duration + pause) * repeats;
            if (mode == 4 || mode == 8 || mode == 16 || mode == 64)
            {
                effect->angle = play->angle;
                effect->base = effect->angle;
                if (mode != 16)
                {
                    effect->direction = effect->base == initial ? 1 : 255;
                    effect->reverse_base = effect->base == initial ? effect->final : effect->initial;
                }
            }
            break;
        }
        case 32u:
            effect->x = play->x;
            effect->y = play->y;
            effect->z = play->z;
            effect->dx = (uint16)((sint32)play->dx / 1024);
            effect->dy = (uint16)((sint32)play->dy / 1024);
            effect->dz = (uint16)((sint32)play->dz / 1024);
            break;
        default:
            break;
    }
    set_shape_scale(effect->shape, (uint32)(sint32)(sint16)effect->angle);
    effect->half_duration = (sint32)effect->duration / 2;
    effect->repeats = play->repeats == 1 ? 0 : play->repeats;
    uint32 pause = play->pause;
    if (pause != 0)
    {
        effect->pause = pause;
        if ((uint32)play->pause_mode == 1)
        {
            if (play->frame_count >= 2)
                scene_shape(effect->shape)->model = 163;
            effect->pause_start = 0;
            effect->pause_end = pause;
        }
        else if ((uint32)play->pause_mode == 2 || (uint32)play->pause_mode == 3)
        {
            uint32 delay = (uint32)play->pause_mode == 2 ? effect->duration : effect->half_duration;
            effect->pause_start = delay;
            effect->pause_end = delay + pause;
        }
    }
    if ((sint32)play->repeats >= 0)
        schedule_scene_effect(object, 0, time + effect->lifetime);
    link_scene_effect(effect);
    return allocated;
}

/* Preserve the original signed division traps before evaluating native C division */

static uint32 scene_tick_divide(uint32 numerator, uint32 denominator, int remainder)
{
    if (denominator == 0)
        return native_missing_value(0x80092C6C, "Original break 7: signed division by zero");
    if (numerator == 0x80000000 && denominator == 0xFFFFFFFF)
        return native_missing_value(0x80092C6C, "Original break 6: signed division overflow");
    if (remainder)
        return (uint32)((sint32)numerator % (sint32)denominator);
    return (uint32)((sint32)numerator / (sint32)denominator);
}

static int scene_tick_pause(const SCENE_EFFECT *effect, uint32 *elapsed)
{
    uint32 end = effect->pause_end;
    if ((sint32)*elapsed <= (sint32)end && (sint32)effect->pause_start < (sint32)*elapsed)
        return 1;
    if ((sint32)*elapsed >= (sint32)end)
        *elapsed -= end - effect->pause_start;
    return 0;
}

static uint32 scene_tick_angular_product(const SCENE_EFFECT *effect, uint32 elapsed, int reverse)
{
    uint32 range = effect->final - effect->initial;
    uint32 direction = (sint32)(sint8)effect->direction;
    if (reverse)
        direction = 0 - direction;
    return direction * range * elapsed;
}

static void scene_tick_apply_angle(const SCENE_EFFECT *effect)
{
    uint32 angle = effect->angle;
    set_shape_scale(effect->shape, angle == 0 ? 1 : (uint32)(sint32)(sint16)angle);
}

static void set_effect_frame(uint32 shape, EFFECT_FRAMES textures, uint32 frame)
{
    if (frame >= textures.count)
        native_missing(0x80092C6C, frame + 1, textures.count);
    scene_shape(shape)->model = textures.handles[frame];
}

void tick_scene_effects(uint32 time)
{
    FUNCTION_MARKER(0x80092C6C, "GAME.BIN");
    for (SCENE_EFFECT *effect = scene_lists.effect_head; effect; effect = effect->next)
    {
        SCENE_ENTRY *entry = scene_entry(effect->object);
        uint32 elapsed = time - effect->start;
        if (elapsed == 0)
            goto stamp;
        if (!effect->display_owner)
            goto stamp;
        if ((effect->display_owner->grid_effect.flags & 0x10u) != 0)
            goto stamp;
        uint32 mode = effect->mode;
        if (mode == 16)
        {
            uint32 random = continuous_random15();
            uint32 lower = effect->initial;
            uint32 remainder = scene_tick_divide(random, effect->final - lower, 1);
            uint32 angle = lower + remainder;
            effect->angle = (uint16)angle;
            set_shape_scale(effect->shape, (uint32)(sint32)(sint16)angle);
            goto stamp;
        }
        if (mode == 32)
        {
            uint32 delta = time - entry->last_update;
            uint32 z = (uint32)effect->z + ((sint16)effect->dz) * delta;
            effect->x = (uint16)((uint32)effect->x + ((sint16)effect->dx) * delta);
            effect->z = (uint16)z;
            effect->y = (uint16)((uint32)effect->y + ((sint16)effect->dy) * delta);
            MATRIX basis = roll_basis((uint16)z);
            append_x_rotation(&basis, effect->x);
            append_y_rotation(&basis, effect->y);
            set_node_basis(effect->display_owner->node, &basis);
            goto stamp;
        }
        if (mode != 1 && mode != 2 && mode != 4 && mode != 8 && mode != 64)
            goto stamp;

        uint32 repeat = mode == 1 ? 0 : effect->repeats;
        uint32 pause = effect->pause;
        uint32 group_size = 0;
        if (mode == 64 && repeat != 0)
            group_size = scene_tick_divide(effect->frame_count, repeat, 0);
        uint32 duration = 0;
        int retained_duration = repeat != 0 && pause != 0;
        if (repeat != 0)
        {
            duration = effect->duration;
            elapsed = scene_tick_divide(elapsed, duration + pause, 1);
        }
        if (pause != 0 && scene_tick_pause(effect, &elapsed))
        {
            if (mode == 4 || mode == 8 || mode == 64)
                scene_tick_apply_angle(effect);
            goto stamp;
        }

        if (mode == 1 || mode == 2)
        {
            uint32 product = elapsed * effect->frame_count;
            if (!retained_duration)
                duration = effect->duration;
            uint32 frame = scene_tick_divide(product, duration, 0);
            if (mode == 1)
            {
                effect->frame = (uint8)frame;
                set_effect_frame(effect->shape, effect->textures, ((uint8)frame));
            }
            else
            {
                effect->frame = (uint8)frame;
                if ((sint32)elapsed >= (sint32)effect->half_duration)
                {
                    frame = effect->frame_count - (frame + 1);
                    effect->frame = (uint8)frame;
                    set_effect_frame(effect->shape, effect->textures, ((uint8)frame));
                }
            }
            goto stamp;
        }

        if (mode == 8)
        {
            uint32 half = effect->half_duration;
            int reverse = (sint32)elapsed > (sint32)half;
            uint32 product = scene_tick_angular_product(effect, reverse ? elapsed - half : elapsed, reverse);
            uint32 quotient = scene_tick_divide(product, half, 0);
            effect->angle = (uint16)((reverse ? effect->reverse_base : effect->base) + quotient);
            if ((uint32)effect->frame_count >= 2)
            {
                product = elapsed * effect->frame_count;
                duration = effect->duration;
                uint32 frame = scene_tick_divide(product, duration, 0);
                if (!reverse)
                {
                    effect->frame = (uint8)frame;
                    frame = ((uint8)frame);
                }
                else
                {
                    effect->frame = (uint8)frame;
                    if ((sint32)elapsed >= (sint32)effect->half_duration)
                    {
                        frame = effect->frame_count - (frame + 1);
                        effect->frame = (uint8)frame;
                    }
                    frame = effect->frame;
                }
                set_effect_frame(effect->shape, effect->textures, frame);
            }
            scene_tick_apply_angle(effect);
            goto stamp;
        }

        {
            uint32 product = scene_tick_angular_product(effect, elapsed, 0);
            if (!retained_duration)
                duration = effect->duration;
            uint32 quotient = scene_tick_divide(product, duration, 0);
            effect->angle = (uint16)(effect->base + quotient);
            if ((uint32)effect->frame_count >= 2)
            {
                product = elapsed * effect->frame_count;
                duration = effect->duration;
                uint32 frame = scene_tick_divide(product, duration, 0);
                if (mode == 64 && repeat != 0)
                {
                    frame = scene_tick_divide(frame, group_size, 1);
                    effect->frame = (uint8)frame;
                    set_effect_frame(effect->shape, effect->textures, ((uint8)frame));
                }
                else
                {
                    effect->frame = (uint8)frame;
                    set_effect_frame(effect->shape, effect->textures, ((uint8)frame));
                }
            }
            scene_tick_apply_angle(effect);
        }

    stamp:
        entry->last_update = time;
    }
}
