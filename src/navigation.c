#include "navigation.h"
#include "world_grid.h"
#include "profiler.h"
#include "native_runtime.h"
#include <string.h>

enum { SIDE = 21, CENTER = 10, CELLS = SIDE * SIDE, DISTANCES = CELLS };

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
        ob_native_missing(0x800A36A0u, TERRAIN_LAYERS, layer);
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
    uint32 sample = (uint32)((z + paths.offset_z) * TERRAIN_STRIDE + x + paths.offset_x);
    if (sample >= TERRAIN_STRIDE * TERRAIN_STRIDE)
        ob_native_missing(0x800A36A0u, TERRAIN_STRIDE * TERRAIN_STRIDE, sample);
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
        ob_native_missing(0x800A3574u, CELLS, paths.tail);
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
        ob_native_missing(0x800A4900u, DISTANCES, (uint32)distance);
    if (paths.count >= 2 * CELLS)
        ob_native_missing(0x800A4900u, 2 * CELLS, paths.count);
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
    game_profiler.flags |= 128u;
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
    game_profiler.flags &= ~128u;
    return game_profiler.flags;
}

static uint32 navigation_propagate(PATH_GRID *grid, uint32 flags, sint32 distance)
{
    FUNCTION_MARKER(0x800A43DC, "GAME.BIN");
    game_profiler.flags = flags | 128u;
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
    game_profiler.flags &= ~128u;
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
    game_profiler.flags |= 64u;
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
    game_profiler.flags &= ~64u;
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
        if (value < 0 || !((mode == -1 && value < expected) || (mode == 1 && expected < value)))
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
