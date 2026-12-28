#include <string.h>

#include "navigation.h"
#include "world_grid.h"
#include "profiler.h"
#include "native_runtime.h"
#include "actors.h"
#include "psx.h"
#include "session.h"
#include "heap_blocks.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "fixed_angles.h"
#include "actor_lifecycle.h"
#include "ship_ai.h"

enum
{
    SIDE = 21,
    CENTER = 10,
    CELLS = SIDE * SIDE,
    DISTANCES = CELLS
};

typedef struct
{
    sint16 x, z, distance;
} PATH_CELL;

typedef struct
{
    sint16 x, z, next;
} PATH_LINK;

typedef struct
{
    sint8 distance[SIDE][SIDE];
} PATH_GRID;

static struct
{
    PATH_GRID layers[TERRAIN_LAYERS];
    PATH_CELL queue[CELLS + 1], scan[30];
    PATH_LINK links[2 * CELLS];
    sint16 heads[DISTANCES];
    uint32 head, tail, count;
    sint32 first, last, offset_x, offset_z;
} paths;

uint32 navigation_direction;

void navigation_reset(void)
{
    memset(&paths, 0, sizeof(paths));
    navigation_direction = 0;
}

static PATH_GRID *navigation_layer(uint32 layer)
{
    if (layer >= TERRAIN_LAYERS)
        native_missing(0x800A36A0, TERRAIN_LAYERS, layer);
    return &paths.layers[layer];
}

static PATH_GRID *navigation_start(uint32 layer)
{
    PATH_GRID *grid = navigation_layer(layer);
    memset(grid->distance, -2, sizeof(grid->distance));
    grid->distance[CENTER][CENTER] = 0;
    paths.head = 0;
    paths.tail = 1;
    paths.offset_x = terrain_window.offset_x[layer];
    paths.offset_z = terrain_window.offset_z[layer];
    return grid;
}

static sint32 navigation_height(sint32 x, sint32 z)
{
    uint32 sample = (z + paths.offset_z) * TERRAIN_STRIDE + x + paths.offset_x;
    if (sample >= TERRAIN_STRIDE * TERRAIN_STRIDE)
        native_missing(0x800A36A0, TERRAIN_STRIDE * TERRAIN_STRIDE, sample);
    return terrain_window.heights[sample];
}

static void navigation_enqueue(sint32 threshold, sint32 depth, PATH_GRID *grid, sint32 x, sint32 z)
{
    FUNCTION_MARKER(0x800A3574, "GAME.BIN");
    if (threshold < navigation_height(x, z))
    {
        grid->distance[x][z] = -1;
        return;
    }
    grid->distance[x][z] = (sint8)(depth + 1);
    if (paths.tail >= CELLS)
        native_missing(0x800A3574, CELLS, paths.tail);
    paths.queue[paths.tail++] = (PATH_CELL){(sint16)x, (sint16)z, (sint16)(depth + 1)};
    paths.queue[paths.tail].distance = -1;
}

static sint32 navigation_expand(sint32 threshold, PATH_GRID *grid, sint32 depth)
{
    FUNCTION_MARKER(0x800A3384, "GAME.BIN");
    for (;;)
    {
        PATH_CELL cell = paths.queue[paths.head];
        if (cell.distance == -1)
            return -1;
        if (depth < cell.distance)
            return 0;
        sint32 x = cell.x, z = cell.z;
        if (x > 0 && grid->distance[x - 1][z] == -2)
            navigation_enqueue(threshold, depth, grid, x - 1, z);
        if (x + 1 < SIDE && grid->distance[x + 1][z] == -2)
            navigation_enqueue(threshold, depth, grid, x + 1, z);
        if (z > 0 && grid->distance[x][z - 1] == -2)
            navigation_enqueue(threshold, depth, grid, x, z - 1);
        if (z + 1 < SIDE && grid->distance[x][z + 1] == -2)
            navigation_enqueue(threshold, depth, grid, x, z + 1);
        ++paths.head;
    }
}

sint32 navigation_flood(sint32 threshold, uint32 layer)
{
    FUNCTION_MARKER(0x800A3270, "GAME.BIN");
    PATH_GRID *grid = navigation_start((uint32)(sint16)layer);
    paths.queue[0] = (PATH_CELL){CENTER, CENTER, 0};
    paths.queue[1].distance = -1;
    sint32 depth = 0;
    while (navigation_expand(threshold, grid, depth) != -1)
    {
        ++depth;
    }
    return -1;
}

static void navigation_link(sint32 distance, sint32 x, sint32 z)
{
    FUNCTION_MARKER(0x800A4900, "GAME.BIN");
    if ((uint32)distance >= DISTANCES)
        native_missing(0x800A4900, DISTANCES, (uint32)distance);
    if (paths.count >= 2 * CELLS)
        native_missing(0x800A4900, 2 * CELLS, paths.count);
    paths.links[paths.count] = (PATH_LINK){(sint16)x, (sint16)z, paths.heads[distance]};
    paths.heads[distance] = (sint16)paths.count++;
}

static sint32 navigation_next(sint32 distance, sint32 previous)
{
    FUNCTION_MARKER(0x800A4958, "GAME.BIN");
    if (previous == -1)
        return paths.heads[distance];
    return paths.links[previous].next;
}

static void navigation_visit(sint32 distance, PATH_GRID *grid, sint32 x, sint32 z)
{
    FUNCTION_MARKER(0x800A4600, "GAME.BIN");
    grid->distance[x][z] = (sint8)(distance + 1);
    navigation_link(distance + 1, x, z);
    if (paths.last < distance + 1)
        paths.last = distance + 1;
}

static void navigation_neighbors(PATH_GRID *grid, sint32 distance, sint32 x, sint32 z)
{
    if (x > 0 && grid->distance[x - 1][z] == -2)
        navigation_visit(distance, grid, x - 1, z);
    if (x + 1 < SIDE && grid->distance[x + 1][z] == -2)
        navigation_visit(distance, grid, x + 1, z);
    if (z > 0 && grid->distance[x][z - 1] == -2)
        navigation_visit(distance, grid, x, z - 1);
    if (z + 1 < SIDE && grid->distance[x][z + 1] == -2)
        navigation_visit(distance, grid, x, z + 1);
}

uint32 navigation_scan(uint32 layer)
{
    FUNCTION_MARKER(0x800A419C, "GAME.BIN");
    game_profiler.flags |= 128;
    if (paths.first == 127)
        return 127;
    PATH_GRID *grid = navigation_layer((uint32)(sint16)layer);
    for (sint32 distance = paths.first; distance <= paths.last; ++distance)
    {
        for (uint32 i = 0; i < 30; ++i)
        {
            PATH_CELL *cell = &paths.scan[i];
            if (cell->distance == distance)
            {
                cell->distance = -1;
                navigation_neighbors(grid, distance, cell->x, cell->z);
            }
        }
    }
    game_profiler.flags &= ~128;
    return game_profiler.flags;
}

static uint32 navigation_propagate(PATH_GRID *grid, uint32 flags, sint32 distance)
{
    FUNCTION_MARKER(0x800A43DC, "GAME.BIN");
    game_profiler.flags = flags | 128;
    if (distance == 127)
        return 127;
    for (; distance <= paths.last; ++distance)
    {
        sint32 index = navigation_next(distance, -1);
        while (index != -1)
        {
            PATH_LINK link = paths.links[index];
            navigation_neighbors(grid, distance, link.x, link.z);
            index = navigation_next(distance, index);
        }
    }
    game_profiler.flags &= ~128;
    return game_profiler.flags;
}

static uint32 navigation_fill(PATH_GRID *grid)
{
    FUNCTION_MARKER(0x800A43CC, "GAME.BIN");
    return navigation_propagate(grid, game_profiler.flags, paths.first);
}

static void navigation_ray(PATH_GRID *grid, sint32 x, sint32 z, sint32 dx, sint32 dz, sint32 distance)
{
    while ((uint32)x < SIDE && (uint32)z < SIDE && grid->distance[x][z] != -1)
    {
        grid->distance[x][z] = (sint8)++distance;
        x += dx;
        z += dz;
    }
}

static void navigation_seed(PATH_GRID *grid)
{
    FUNCTION_MARKER(0x800A3834, "GAME.BIN");
    game_profiler.flags |= 64;
    navigation_ray(grid, 9, 10, -1, 0, 0);
    navigation_ray(grid, 11, 10, 1, 0, 0);
    navigation_ray(grid, 10, 9, 0, -1, 0);
    navigation_ray(grid, 10, 11, 0, 1, 0);
    for (sint32 distance = 1; distance <= CENTER; ++distance)
    {
        sint32 low = CENTER - distance, high = CENTER + distance;
        if (grid->distance[low][CENTER] == distance)
        {
            navigation_ray(grid, low, 9, 0, -1, distance);
            navigation_ray(grid, low, 11, 0, 1, distance);
        }
        if (grid->distance[CENTER][low] == distance)
        {
            navigation_ray(grid, 9, low, -1, 0, distance);
            navigation_ray(grid, 11, low, 1, 0, distance);
        }
        if (grid->distance[high][CENTER] == distance)
        {
            navigation_ray(grid, high, 9, 0, -1, distance);
            navigation_ray(grid, high, 11, 0, 1, distance);
        }
        if (grid->distance[CENTER][high] == distance)
        {
            navigation_ray(grid, 9, high, -1, 0, distance);
            navigation_ray(grid, 11, high, 1, 0, distance);
        }
    }
    for (uint32 i = 0; i < 30; ++i)
    {
        paths.scan[i].distance = -1;
    }
    memset(paths.heads, -1, sizeof(paths.heads));
    paths.count = 0;
    paths.first = 127;
    paths.last = 0;
    for (sint32 x = 0; x < SIDE; ++x)
    {
        for (sint32 z = 0; z < SIDE; ++z)
        {
            if (grid->distance[x][z] != -2)
                continue;
            sint32 best = 126, bx = 0, bz = 0, value;
            if (x > 0 && (value = grid->distance[x - 1][z]) >= 0 && value < best)
            {
                best = value;
                bx = x - 1;
                bz = z;
            }
            if (z > 0 && (value = grid->distance[x][z - 1]) >= 0 && value < best)
            {
                best = value;
                bx = x;
                bz = z - 1;
            }
            if (x + 1 < SIDE && (value = grid->distance[x + 1][z]) >= 0 && value < best)
            {
                best = value;
                bx = x + 1;
                bz = z;
            }
            if (z + 1 < SIDE && (value = grid->distance[x][z + 1]) >= 0 && value < best)
            {
                best = value;
                bx = x;
                bz = z + 1;
            }
            if (best < paths.first)
                paths.first = best;
            if (best != 126)
            {
                navigation_link(best, bx, bz);
                if (paths.last < best)
                    paths.last = best;
            }
        }
    }
    game_profiler.flags &= ~64;
}

uint32 navigation_build(uint32 height, uint32 layer)
{
    FUNCTION_MARKER(0x800A36A0, "GAME.BIN");
    PATH_GRID *grid = navigation_start((uint32)(sint16)layer);
    paths.scan[0].x = CENTER;
    paths.scan[0].z = CENTER;
    for (sint32 x = 0; x < SIDE; ++x)
    {
        for (sint32 z = 0; z < SIDE; ++z)
        {
            if ((sint32)height < navigation_height(x, z))
                grid->distance[x][z] = -1;
        }
    }
    navigation_seed(grid);
    return navigation_fill(grid);
}

static sint32 navigation_run(sint32 x, sint32 z, sint32 dx, sint32 dz, sint32 expected, sint32 mode)
{
    FUNCTION_MARKER(0x80099C74, "GAME.BIN");
    const PATH_GRID *grid = &paths.layers[0];
    x += dx;
    z += dz;
    if ((uint32)x >= SIDE || (uint32)z >= SIDE || grid->distance[x][z] != expected)
        return 0;
    sint32 count = 1;
    while (count < 5)
    {
        x += dx;
        z += dz;
        if ((uint32)x >= SIDE || (uint32)z >= SIDE)
            break;
        sint32 value = grid->distance[x][z];
        if (value < 0 || !(mode == -1 && value < expected || mode == 1 && expected < value))
            break;
        ++count;
        expected = value;
    }
    return count;
}

sint32 navigation_choose(uint32 x, uint32 z, uint32 *target_x, uint32 *target_z, sint32 mode)
{
    FUNCTION_MARKER(0x80099AFC, "GAME.BIN");
    static const sint8 dx[4] = {-1, 0, 1, 0};
    static const sint8 dz[4] = {0, -1, 0, 1};
    if (x >= SIDE || z >= SIDE)
        return -3;
    sint32 value = paths.layers[0].distance[x][z];
    if (value == -2 || value == -1)
        return -2;
    sint32 best = 0;
    uint32 direction = 0;
    for (uint32 i = 0; i < 4; ++i)
    {
        sint32 candidate = navigation_run(x, z, dx[i], dz[i], value + mode, mode);
        if (best < candidate)
        {
            best = candidate;
            direction = i;
        }
    }
    *target_x += 3 * dx[direction];
    navigation_direction = direction;
    *target_z += 3 * dz[direction];
    return best;
}

uint32 actor_target_init(void)
{
    FUNCTION_MARKER(0x80097E04, "GAME.BIN");
    player_target.fixed = 0;
    steering_target.fixed = 1;
    slot_target.fixed = 1;
    return 1;
}

uint32 sample_player_position(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x80092190, "GAME.BIN");
    if (game_session.player_count != 1)
        return 1;
    PICKUP_TRACKER *tracker = &scene_entry(object)->parts.tracker;
    actor_measure_target(object, &player_target, time);
    ACTOR_SLOT *slot = require_actor_slot(object);
    uint32 equal = player_target.x == slot->placement.position.x;
    if (equal != 0)
    {
        equal = player_target.y == slot->placement.position.y;
        if (equal != 0)
        {
            equal = player_target.z == slot->placement.position.z;
        }
    }
    if (equal != 0)
    {
        uint32 result = tracker->pickup != 0;
        if (result != 0)
            return result;
        result = tracker->stationary_samples + 1;
        tracker->stationary_samples = (uint16)result;
        return result;
    }
    tracker->stationary_samples = 0;
    /* Reload the slot and source before each ordered cache write */
    slot = require_actor_slot(object);
    slot->placement.position.x = player_target.x;
    slot = require_actor_slot(object);
    slot->placement.position.y = player_target.y;
    slot = require_actor_slot(object);
    slot->placement.position.z = player_target.z;
    return (uint32)(slot - actor_slots) * 104u;
}

ACTOR_TARGET player_target;
ACTOR_TARGET slot_target;
ACTOR_TARGET steering_target;

uint32 actor_measure_target(uint32 object, ACTOR_TARGET *target, uint32 time)
{
    FUNCTION_MARKER(0x80097578, "GAME.BIN");
    if (target->fixed == 0)
    {
        uint32 player = player_roster.objects[0];
        set_object_time(scene_entry(player)->node, time);
        player = player_roster.objects[0];
        uint32 motion = scene_entry(player)->node;
        update_node_position(scene_node(motion), time);
        target->x = scene_node(motion)->world.x;
        target->y = scene_node(motion)->world.y;
        target->z = scene_node(motion)->world.z;
    }
    ACTOR_AI *attributes = &scene_entry(object)->parts.ai;
    uint32 motion = scene_entry(object)->node;
    update_node_position(scene_node(motion), time);
    uint32 x = scene_node(motion)->world.x;
    uint32 y = scene_node(motion)->world.y;
    uint32 z = scene_node(motion)->world.z;
    attributes->position.x = x;
    attributes->position.y = y;
    attributes->position.z = z;
    uint32 heading = (attributes->body_aim & 1u) != 0 ? scene_entry(object)->parts.body_heading : actor_heading(object)->angle;
    POLAR_VECTOR polar = vector_polar((sint32)(target->z - z), (sint32)(target->x - x));
    target->angle = (uint16)(polar.angle - heading);
    target->distance = polar.distance;
    attributes->in_range = attributes->far_range >= polar.distance ? 1 : 0;
    uint32 result = target->fixed;
    if (result == 0)
    {
        attributes->player_angle = player_target.angle;
        result = player_target.distance;
        attributes->player_distance = result;
    }
    return result;
}

uint32 actor_turn_to_target(uint32 object, const ACTOR_TARGET *target, uint32 mode, uint32 time)
{
    FUNCTION_MARKER(0x80097850, "GAME.BIN");
    sint32 sign = 1;
    uint32 angle = target->angle;
    ACTOR_MODEL *state = actor_model(object);
    uint32 elapsed = time - scene_entry(object)->last_update;
    if ((uint16)mode == 1)
        angle -= 32768;
    if ((uint16)(angle + 32700) > 0xFF78)
        angle += 60 * ((scene_random15() & 6) - 3);
    if ((sint16)angle < 0)
    {
        sign = -1;
        angle = -(sint16)angle;
    }
    sint32 step = (sint16)(state->motion->turn_rate * elapsed);
    sint32 magnitude = (sint16)angle;
    sint32 change;
    if (magnitude >= step)
        change = sign * step;
    else if (magnitude >= step / 2)
        change = sign * step / 2;
    else if (magnitude >= step / 4)
        change = sign * step / 4;
    else
        return magnitude != (sint16)target->angle;
    ACTOR_HEADING *parameters = actor_heading(object);
    parameters->angle += change;
    return (sint16)angle != (sint16)target->angle;
}

uint32 actor_orbit_target(uint32 object, const ACTOR_TARGET *target, uint32 time)
{
    FUNCTION_MARKER(0x80097778, "GAME.BIN");
    ACTOR_AI *ai = &scene_entry(object)->parts.ai;
    uint32 previous = scene_entry(object)->last_update;
    uint32 distance = target->distance, angle = target->angle;
    uint32 limit = ai->near_range, elapsed = time - previous;
    if (distance < limit && ai->orbit_minimum < distance)
    {
        sint32 turn = (sint16)(angle + ((sint16)angle < 0 ? 16384 : -16384));
        sint32 sign = 1;
        if (turn < 0)
        {
            sign = -1;
            turn = -turn;
        }
        const ACTOR_MOTION *state = actor_model(object)->motion;
        uint32 step = state->turn_rate * elapsed;
        sint32 update = (sint16)turn >= (sint32)step;
        if (!update)
        {
            step = state->orbit_rate * elapsed;
            update = (sint32)step < (sint16)turn;
        }
        if (update)
        {
            ACTOR_HEADING *parameters = actor_heading(object);
            parameters->angle += sign * step;
        }
    }
    return (sint16)angle != (sint16)target->angle;
}

uint32 actor_target_speed_mode(uint32 object, const ACTOR_TARGET *target, uint32 time)
{
    FUNCTION_MARKER(0x800997FC, "GAME.BIN");
    sint32 angle = (sint16)target->angle;
    if (angle < 0)
        angle = -angle;
    uint32 result, mode;
    if (angle < 12288 && target->distance >= 2501)
    {
        result = 1;
        mode = 0;
    }
    else if (angle < 20481)
    {
        result = 3;
        mode = 3;
    }
    else
    {
        result = 4;
        mode = 6;
    }
    if (time != UINT32_MAX)
        update_actor_speed_if_ready(object, mode, time);
    return result;
}

uint32 target_angle_in_range(uint32 angle, const ACTOR_TARGET *target, uint32 limit)
{
    FUNCTION_MARKER(0x800ABF74, "GAME.BIN");
    sint32 difference = (sint16)angle - (sint16)target->angle;
    if (difference < 0)
        difference = -difference;
    return difference < (sint16)limit;
}

uint32 approximate_distance_xz(uint32 first_x, uint32 first_z, uint32 second_x, uint32 second_z)
{
    FUNCTION_MARKER(0x80099798, "GAME.BIN");
    uint32 x = first_x - second_x;
    if ((sint32)x < 0)
        x = second_x - first_x;
    uint32 z = first_z - second_z;
    if ((sint32)z < 0)
        z = second_z - first_z;
    return x < z ? z + (x >> 1) : x + (z >> 1);
}
