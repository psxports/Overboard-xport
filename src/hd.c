#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "actor_lifecycle.h"
#include "ship_ai.h"
#include "frame.h"
#include "hd.h"
#include "game_clock.h"
#include "game_camera.h"
#include "psx_gpu.h"
#include "world_grid.h"
#include "vid.h"
#include "vid_psx_sampling.h"

enum
{
    WAKE_SIZE = 160,
    WAKE_CELL = 384,
    SIDE = 64,
    MASK = SIDE - 1,
    DIVISIONS = 4,
    WAVE_STEP_MS = 100,
    TILE_VERTICES = (DIVISIONS + 1) * (DIVISIONS + 1),
    TILE_INDICES = 6 * DIVISIONS * DIVISIONS,
    MAX_TILES = PACKET_PAGE_BYTES / sizeof(POLY_FT4),
    LAYER_SCENE = 0,
    LAYER_WATER = 1,
    LAYER_SCROLL = 2,
    LAYER_MODEL = 3,
    MAX_FACES = PACKET_PAGE_BYTES / sizeof(POLY_F3),
    CACHE_VERTICES = 131072
};

typedef struct
{
    sint32 x, z, step, scrolling;
    float depth[DIVISIONS + 1][DIVISIONS + 1];
} WATER_TILE;

typedef struct
{
    uintptr resource;
    uint32 shape, generation;
    uint32 edge_count;
    int beacon;
    sint32 pivot[3];
    float rows[6][4];
} POSE;

typedef struct
{
    VID_VERTEX16 corner[4];
    uint16 count, flags;
} MODEL_FACE;

typedef struct
{
    int enabled, sampled, loading, map;
    PSX_RECT image;
    sint32 margin;
    float anchor[PACKET_PAGE_BYTES / 4];
    float view[12][4];
    float wake[WAKE_SIZE][WAKE_SIZE][4];
    uint32 poses, faces;
    POSE pose[MAX_FACES];
    MODEL_FACE face[MAX_FACES];
    uint16 polygon[PACKET_PAGE_BYTES / 4];
    float field[SIDE][SIDE][4];
    uint16 slot[PACKET_PAGE_BYTES / 4];
    uint32 count;
    WATER_TILE tiles[PACKET_PAGE_BYTES / sizeof(POLY_FT4)];
} HD_PAGE;

// the pending page can be consumed while the next view is being assembled
static HD_PAGE pages[2];
static float height[2][SIDE][SIDE];
static uint32 tick;
static float camera[4][4];
static int camera_ready;
static const float radians_per_unit = 6.28318530718f / 65536.0f;

void hd_begin_page(void)
{
    HD_PAGE *page = &pages[frame_page];
    page->enabled = xport_hd;
    sint32 width, height_px;
    vid_resize(&width, &height_px);
    page->margin = 0;
    if (page->enabled && height_px > 0 && width * 3 > height_px * 4)
        page->margin = (sint32)ceilf(display_width * (0.375f * width / height_px - 0.5f));
    // keep the strip walker inside the original 32-column projection buffer
    if (page->margin > 640)
        page->margin = 640;
    memset(page->anchor, 0, sizeof(page->anchor));
    page->sampled = page->loading = page->map = 0;
    page->image = (PSX_RECT){0};
    page->view[0][0] = 2.0f / display_width;
    page->view[0][1] = 2.0f / display_height;
    page->poses = page->faces = 0;
    memset(page->polygon, 0, sizeof(page->polygon));
    page->count = 0;
    memset(page->slot, 0, sizeof(page->slot));
}

sint32 hd_margin(void)
{
    return pages[frame_page].margin;
}

void hd_anchor(const uint8 *start, float anchor)
{
    uintptr first = (uintptr)start - (uintptr)packet_pages[frame_page];
    uintptr end = (uintptr)gpu_packets.cursor - (uintptr)packet_pages[frame_page];
    if (end > PACKET_PAGE_BYTES)
        return;
    for (uintptr i = first; i < end; i += 4)
    {
        pages[frame_page].anchor[i / 4] = anchor;
    }
}

void hd_page_image(PSX_RECT image)
{
    pages[frame_page].image = image;
}

void hd_loading_page(uint32 visible)
{
    HD_PAGE *page = &pages[frame_page];
    page->loading = 1;
    page->image = frame_buffers[1 - visible].display.disp;
}

// share world positions using the same ordered perimeter spans as the software renderer
typedef struct
{
    float xyz[3];
} TERRAIN_POINT;

static TERRAIN_POINT border[sizeof(terrain_seams.xy) / sizeof(terrain_seams.xy[0])];
static TERRAIN_POINT perimeter[MESH_VERTEX_CAPACITY];
static uint32 perimeter_count;

void hd_terrain_begin(const MODEL_DRAW *draw)
{
    perimeter_count = 0;
    const MODEL_RESOURCE *model = draw->model;
    if (!draw->cell || !(model->header.mode & 0x10))
        return;
    for (uint32 i = 0; i < 8; ++i)
        perimeter_count += model->perimeter[i];
    if (perimeter_count > model->header.vertices || perimeter_count > MESH_VERTEX_CAPACITY)
        abort();
    for (uint32 i = 0; i < perimeter_count; ++i)
    {
        const SVECTOR *v = model->vertices + i;
        for (uint32 j = 0; j < 3; ++j)
        {
            const MATRIX *r = draw->cell->rotation;
            float local = (float)v->vx * r->m[0][j] + (float)v->vy * r->m[1][j] + (float)v->vz * r->m[2][j];
            perimeter[i].xyz[j] = (float)(sint32)draw->cell->position.axis[j] + local * (model->header.scale / (256.0f * 16384.0f));
        }
    }
}

void hd_terrain_read(uint32 vertex, const uint32 *slot)
{
    if (vertex < perimeter_count)
        perimeter[vertex] = border[slot - terrain_seams.xy];
}

void hd_terrain_write(uint32 vertex, const uint32 *slot)
{
    if (vertex < perimeter_count)
        border[slot - terrain_seams.xy] = perimeter[vertex];
}

// evaluate the original buoy wave between its 250 ms actor events
static void beacon_basis(float rows[6][4], const SCENE_SHAPE *shape, uint32 time, float scale)
{
    float phase = fmodf((float)(shape->beacon_phase & 4095) + (float)(time & 4095), 4096.0f);
    float roll = fabsf(phase - 1024.0f) - 1024.0f;
    if (phase > 3072)
        roll = 4096 - phase;
    float pitch = 512.0f - fabsf(fmodf(phase, 1024.0f) - 512.0f);
    float gain = shape->beacon_gain;
    if (gain > 1)
        gain -= fminf(1, (float)(time - shape->beacon_time) / 250.0f) / 16.0f;
    float angles[3] = {roll * gain * radians_per_unit, shape->beacon_heading * radians_per_unit, -pitch * gain * radians_per_unit};
    static const uint32 axis[] = {2, 1, 0};
    for (uint32 i = 0; i < 3; ++i)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            rows[i][j] = i == j ? scale : 0;
        }
    }
    for (uint32 n = 0; n < 3; ++n)
    {
        uint32 j = (axis[n] + 1) % 3, k = (axis[n] + 2) % 3;
        float c = cosf(angles[n]), s = sinf(angles[n]);
        for (uint32 i = 0; i < 3; ++i)
        {
            float a = rows[j][i], b = rows[k][i];
            rows[j][i] = a * c - b * s;
            rows[k][i] = a * s + b * c;
        }
    }
}

// capture model-local coordinates before the PSX packet loses its third dimension
uint32 hd_pose(const MODEL_DRAW *draw)
{
    HD_PAGE *page = &pages[frame_page];
    if (page->poses == MAX_FACES)
        abort();
    const SHAPE_TRANSFORM *shape = draw->cell ? NULL : &scene_shape(draw->shape)->transform;
    int billboard = draw->model->header.flags & 0x20;
    const MATRIX *basis = billboard ? &scene_camera.basis : shape ? &shape->basis : draw->cell->rotation;
    SCENE_POSITION origin = shape ? shape->position : draw->cell->position;
    const SCENE_SHAPE *geometry = shape ? scene_shape(draw->shape) : NULL;
    float size = shape ? (float)shape->scale : 256.0f;
    float elapsed = 0;
    if (geometry && geometry->pickup_scale)
    {
        // the pickup loses 50 scale units per 100 ms until the final removal event
        float duration = 100.0f * fmaxf(1, floorf((geometry->pickup_scale - 1.0f) / 50.0f));
        elapsed = fmaxf(0, (float)(sint32)(view_sample_time - geometry->pickup_start));
        size = geometry->pickup_scale * fmaxf(0, 1 - elapsed / duration);
    }
    float scale = size * (draw->model->header.scale / 256.0f);
    scale = fminf(scale, 65280.0f);
    float factor = scale / (256.0f * 16384.0f);
    POSE *pose = &page->pose[page->poses++];
    const SCENE_NODE *node = geometry && geometry->node ? scene_node(geometry->node) : NULL;
    pose->resource = (uintptr)draw->model;
    pose->edge_count = draw->cell && !(draw->mode & 0x40) ? perimeter_count : 0;
    pose->shape = draw->shape;
    pose->generation = geometry ? geometry->generation : 0;
    memset(pose->pivot, 0, sizeof(pose->pivot));
    for (uint32 row = 0; row < 3; ++row)
    {
        for (uint32 col = 0; col < 3; ++col)
        {
            sint32 value = !billboard && shape && (shape->flags & 0x100) ? (row == col ? 16384 : 0) : billboard ? basis->m[row][col] : basis->m[col][row];
            pose->rows[row][col] = value * factor;
        }
        for (uint32 col = 0; col < 3; ++col)
        {
            pose->rows[row + 3][col] = model_lighting.m[row][col] / 4096.0f;
        }
        pose->rows[row][3] = node && node->world.axis[row] == origin.axis[row] ? (float)(sint32)node->world_precise.axis[row] / 256.0f : (float)(sint32)origin.axis[row];
    }
    pose->beacon = geometry && geometry->beacon_gain > 0;
    if (pose->beacon)
        beacon_basis(pose->rows, geometry, view_sample_time, scale / 256.0f);
    else if (geometry && geometry->pickup_scale && geometry->pickup_rate && !billboard && node && (!node->parent || (node->parent->flags & 4)))
    {
        float angle = (geometry->pickup_heading + elapsed * geometry->pickup_rate) * radians_per_unit;
        float radius = scale / 256.0f;
        float x = radius * cosf(angle), z = radius * sinf(angle);
        pose->rows[0][0] = pose->rows[2][2] = x;
        pose->rows[0][2] = z;
        pose->rows[2][0] = -z;
        pose->rows[1][1] = radius;
        pose->rows[0][1] = pose->rows[1][0] = pose->rows[1][2] = pose->rows[2][1] = 0;
    }
    return page->poses;
}

uint32 hd_polygon_pose(const MODEL_DRAW *draw, const uint32 origin[3], const MATRIX *lighting)
{
    uint32 id = hd_pose(draw);
    if (!id)
        return 0;
    POSE *pose = &pages[frame_page].pose[id - 1];
    const MATRIX *basis = &scene_shape(draw->shape)->transform.basis;
    for (uint32 i = 0; i < 3; ++i)
    {
        pose->pivot[i] = (sint32)origin[i];
        for (uint32 j = 0; j < 3; ++j)
        {
            pose->rows[i][j] = (float)basis->m[j][i] * draw->model->header.scale / (256 * 16384);
            pose->rows[i + 3][j] = lighting->m[i][j] / 4096.0f;
        }
    }
    return id;
}

void hd_face(uint32 id, const MESH_FACE *face, uint32 flags, const void *packet, const SVECTOR *normal)
{
    HD_PAGE *page = &pages[frame_page];
    if (!id || face->count < 3 || face->count > 4)
        return;
    if ((flags & 2) && (flags & 0x200))
        packet = (const uint8 *)packet + sizeof(DR_MODE);
    uintptr offset = (uintptr)packet - (uintptr)packet_pages[frame_page];
    if (offset >= PACKET_PAGE_BYTES || page->faces == MAX_FACES)
        abort();
    MODEL_FACE *out = &page->face[page->faces++];
    page->polygon[offset / 4] = (uint16)page->faces;
    out->count = face->count;
    out->flags = (flags & 2 ? GPU_DRAW_TEXTURE : 0) | (flags & 0x100 ? GPU_DRAW_BLEND : 0);
    uint32 low[2] = {255, 255}, high[2] = {0, 0};
    for (uint32 i = 0; i < face->count; ++i)
    {
        uint32 j = face->count == 4 && i >= 2 ? 5 - i : i;
        const POSE *pose = &page->pose[id - 1];
        const MODEL_RESOURCE *model = (const MODEL_RESOURCE *)pose->resource;
        SVECTOR point = model->vertices[face->vertices[j]];
        VID_VERTEX16 v = {0};
        v.pos[0] = (sint16)((uint32)point.vx - pose->pivot[0]);
        v.pos[1] = (sint16)((uint32)point.vy - pose->pivot[1]);
        v.pos[2] = (sint16)((uint32)point.vz - pose->pivot[2]);
        v.pos[3] = (sint16)(id - 1);
        uint32 color;
        if (flags & 2)
        {
            color = face->count == 4 ? ((const POLY_FT4 *)packet)->rgbc.rgbc : ((const POLY_FT3 *)packet)->rgbc.rgbc;
            v.tex[0] = (uint16)face->material.page;
            v.tex[1] = (uint16)(face->material.page >> 16);
            for (uint32 axis = 0; axis < 2; ++axis)
            {
                uint32 uv = face->material.uv[j] >> (axis * 8) & 255;
                v.uv[axis] = (sint16)uv;
                if (uv < low[axis])
                    low[axis] = uv;
                if (uv > high[axis])
                    high[axis] = uv;
            }
        }
        else if (flags & 4)
            color = face->count == 4 ? ((const POLY_G4 *)packet)->p[i].rgbc.rgbc : ((const POLY_G3 *)packet)->p[i].rgbc.rgbc;
        else
            color = face->count == 4 ? ((const POLY_F4 *)packet)->rgbc.rgbc : ((const POLY_F3 *)packet)->rgbc.rgbc;
        v.tex[2] = 128 | out->flags;
        if (face->vertices[j] < pose->edge_count)
        {
            v.tex[2] |= 1024;
            memcpy(v.extra + 1, perimeter[face->vertices[j]].xyz, 3 * sizeof(float));
        }
        if (normal && (flags & 0x80) && !(flags & 0x4000) && (!(flags & 4) || mesh_state.indexed_attributes))
        {
            const SVECTOR *n = flags & 4 ? &mesh_buffers.descriptor->normals[face->material.normals[j]] : normal;
            v.n[0] = n->vx;
            v.n[1] = n->vy;
            v.n[2] = n->vz;
            v.tex[2] |= 512;
            color = flags & 2 ? 0x7f7f7f : face->material.color;
        }
        for (uint32 channel = 0; channel < 3; ++channel)
        {
            v.color[channel] = (uint8)(color >> (8 * channel));
        }
        out->corner[i] = v;
    }
    if (flags & 2)
    {
        for (uint32 i = 0; i < face->count; ++i)
        {
            VID_VERTEX16 *v = &out->corner[i];
            v->tex[3] = (uint16)(low[0] | low[1] << 8);
            v->extra[0] = (float)(high[0] - low[0] + 1 + (high[1] - low[1] + 1) * 512);
        }
    }
}

void hd_clipped_face(uint32 pose, const PROJECTED_VERTEX *vertices, const uint32 indices[4], uint32 count, uint32 flags, uint32 page, const void *packet)
{
    if (!pose)
        return;
    MESH_FACE face = {0};
    face.count = (uint16)count;
    face.material.page = page;
    if (flags & 2)
    {
        for (uint32 i = 0; i < count; ++i)
        {
            face.material.uv[i] = vertices[indices[i]].uv;
        }
    }
    hd_face(pose, &face, flags, packet, NULL);
    HD_PAGE *snapshot = &pages[frame_page];
    MODEL_FACE *out = &snapshot->face[snapshot->faces - 1];
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 j = count == 4 && i >= 2 ? 5 - i : i;
        VID_VERTEX16 *v = &out->corner[i];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            float position = vertices[indices[j]].local[axis];
            v->pos[axis] = 0;
            v->extra[axis + 1] = position;
        }
    }
}

static void advance_wave(void)
{
    const float(*now)[SIDE] = height[tick & 1];
    float(*next)[SIDE] = height[(tick + 1) & 1];
    for (uint32 z = 0; z < SIDE; ++z)
    {
        for (uint32 x = 0; x < SIDE; ++x)
        {
            float h = now[z][x];
            float laplacian = now[z][(x - 1) & MASK] + now[z][(x + 1) & MASK] + now[(z - 1) & MASK][x] + now[(z + 1) & MASK][x] - 4 * h;
            next[z][x] = h + 0.968f * (h - next[z][x]) + 0.105f * laplacian;
        }
    }
    // paired wind impulses keep the mean sea level fixed
    uint32 seed = (++tick) * 2654435761u;
    for (uint32 i = 0; i < 12; ++i)
    {
        seed = seed * 1664525u + 1013904223u;
        uint32 x = seed >> 26;
        uint32 z = (seed >> 14) & MASK;
        next[z][x] += 0.29f;
        next[z][(x + 2) & MASK] -= 0.29f;
    }
}

typedef struct
{
    float h, velocity, foam;
} WAKE_CELL_STATE;

typedef struct
{
    uint32 object, serial, time;
    float x, z;
} HULL_SAMPLE;

static struct
{
    WAKE_CELL_STATE grid[2][WAKE_SIZE][WAKE_SIZE];
    HULL_SAMPLE hull[ACTOR_SLOT_COUNT];
    sint32 x, z;
    uint32 time, current;
    int ready;
} wake;

// displace the impact centre down and the surrounding rim up on the same wave grid
void hd_water_impact(sint32 world_x, sint32 world_z)
{
    if (!wake.ready)
        return;
    float x = (float)world_x / WAKE_CELL - wake.x;
    float z = (float)world_z / WAKE_CELL - wake.z;
    const float radius = 1.6f;
    for (sint32 j = (sint32)floorf(z) - 5; j <= (sint32)ceilf(z) + 5; ++j)
    {
        if (j < 2 || j >= WAKE_SIZE - 2)
            continue;
        for (sint32 i = (sint32)floorf(x) - 5; i <= (sint32)ceilf(x) + 5; ++i)
        {
            if (i < 2 || i >= WAKE_SIZE - 2)
                continue;
            float r2 = ((i - x) * (i - x) + (j - z) * (j - z)) / (radius * radius);
            float weight = expf(-r2);
            WAKE_CELL_STATE *cell = &wake.grid[wake.current][j][i];
            cell->velocity += 0.72f * (r2 - 1) * weight;
            cell->foam = fminf(1, cell->foam + 1.8f * r2 * weight);
        }
    }
}

// push water out of the hull and leave a trough between two stern crests
static void displace_hull(float x, float z, float dx, float dz)
{
    float travel = sqrtf(dx * dx + dz * dz);
    if (travel < 0.003f || travel > 3 || x < -5 || z < -5 || x > WAKE_SIZE + 5 || z > WAKE_SIZE + 5)
        return;
    float power = fminf(travel, 0.8f);
    dx /= travel;
    dz /= travel;
    for (sint32 j = (sint32)z - 5; j <= (sint32)z + 5; ++j)
    {
        if (j < 2 || j >= WAKE_SIZE - 2)
            continue;
        for (sint32 i = (sint32)x - 5; i <= (sint32)x + 5; ++i)
        {
            if (i < 2 || i >= WAKE_SIZE - 2)
                continue;
            float along = (i - x) * dx + (j - z) * dz;
            float side = fabsf((i - x) * dz - (j - z) * dx);
            float edge = side - (1.45f - 0.32f * along);
            float hull = expf(-0.25f * along * along);
            float crest = expf(-1.6f * edge * edge);
            WAKE_CELL_STATE *cell = &wake.grid[wake.current][j][i];
            cell->velocity += 2.0f * power * hull * (0.13f * crest - 0.20f * expf(-side * side));
            cell->foam = fminf(1, cell->foam + power * hull * crest * 0.42f);
        }
    }
}

// shift the sampling window in whole cells so waves stay fixed in world space
static void step_wake(sint32 x, sint32 z)
{
    const WAKE_CELL_STATE(*src)[WAKE_SIZE] = wake.grid[wake.current];
    wake.current ^= 1;
    WAKE_CELL_STATE(*dst)[WAKE_SIZE] = wake.grid[wake.current];
    memset(dst, 0, sizeof(wake.grid[0]));
    for (sint32 j = 1; j < WAKE_SIZE - 1; ++j)
    {
        sint32 v = j + z - wake.z;
        if (v < 1 || v >= WAKE_SIZE - 1)
            continue;
        for (sint32 i = 1; i < WAKE_SIZE - 1; ++i)
        {
            sint32 u = i + x - wake.x;
            if (u < 1 || u >= WAKE_SIZE - 1)
                continue;
            WAKE_CELL_STATE c = src[v][u];
            float lap = src[v][u - 1].h + src[v][u + 1].h + src[v - 1][u].h + src[v + 1][u].h - 4 * c.h;
            sint32 a = i < WAKE_SIZE - 1 - i ? i : WAKE_SIZE - 1 - i;
            sint32 b = j < WAKE_SIZE - 1 - j ? j : WAKE_SIZE - 1 - j;
            float fade = fminf(1, (a < b ? a : b) * 0.125f);
            c.velocity = (0.956f * c.velocity + 0.046f * lap) * fade;
            c.h = (0.992f * c.h + c.velocity) * fade;
            c.foam *= 0.956f * fade;
            dst[j][i] = c;
        }
    }
    wake.x = x;
    wake.z = z;
}

static void sample_wake(HD_PAGE *page, uint32 time)
{
    if (!wake.ready || wake.time != time)
    {
        if (wake.ready && time - wake.time > 100)
            memset(&wake, 0, sizeof(wake));
        sint32 x = (sint32)floorf((float)(sint32)game_camera.target_x / WAKE_CELL) - WAKE_SIZE / 2;
        sint32 z = (sint32)floorf((float)(sint32)game_camera.target_z / WAKE_CELL) - WAKE_SIZE / 2;
        step_wake(x, z);
        for (const ACTOR_SLOT *slot = actor_schedule.first_active; slot; slot = slot->next_active)
        {
            if (!slot->object)
                continue;
            const SCENE_ENTRY *entry = scene_entry(slot->object);
            if (!entry->node || (slot->type != 255 && entry->event.handler != tick_ai_ship))
                continue;
            const SCENE_NODE *node = scene_node(entry->node);
            if (fabsf((float)(sint32)node->world.y) > 1600)
                continue;
            float px = (float)(sint32)node->world_precise.x / (256.0f * WAKE_CELL);
            float pz = (float)(sint32)node->world_precise.z / (256.0f * WAKE_CELL);
            HULL_SAMPLE *last = &wake.hull[slot - actor_slots];
            if (wake.ready && last->time == wake.time && last->serial == slot->serial && last->object == slot->object)
                displace_hull(px - x, pz - z, px - last->x, pz - last->z);
            *last = (HULL_SAMPLE){slot->object, slot->serial, time, px, pz};
        }
        wake.time = time;
        wake.ready = 1;
    }
    page->view[11][0] = (float)wake.x;
    page->view[11][1] = (float)wake.z;
    page->view[11][2] = 1.0f / WAKE_CELL;
    const WAKE_CELL_STATE(*g)[WAKE_SIZE] = wake.grid[wake.current];
    for (uint32 j = 1; j < WAKE_SIZE - 1; ++j)
    {
        for (uint32 i = 1; i < WAKE_SIZE - 1; ++i)
        {
            float *cell = page->wake[j][i];
            cell[0] = g[j][i].h;
            cell[1] = g[j][i - 1].h - g[j][i + 1].h;
            cell[2] = g[j - 1][i].h - g[j + 1][i].h;
            cell[3] = g[j][i].foam;
        }
    }
}

void hd_water_reset(void)
{
    memset(&wake, 0, sizeof(wake));
    camera_ready = 0;
    memset(height, 0, sizeof(height));
    tick = 0;
}

// keep the render camera independent of the quantized GTE basis
void hd_camera(float x, float z, uint16 heading)
{
    float distance = (float)(sint32)game_camera.distance;
    float pitch = game_camera.pitch * radians_per_unit;
    float yaw = heading * radians_per_unit;
    float height_offset = distance * sinf(pitch);
    float radius = game_camera.flags & 8 ? distance * cosf(pitch) : height_offset * (2.0f / 3.0f);
    camera[0][0] = x - radius * sinf(yaw);
    camera[0][1] = (float)(sint32)game_camera.target_y + height_offset;
    camera[0][2] = z - radius * cosf(yaw);
    yaw += game_camera.roll * radians_per_unit;
    if (game_camera.flags & 16)
    {
        SHORT_VECTOR d = game_camera.direction;
        float planar = sqrtf((float)d.x * d.x + (float)d.z * d.z);
        yaw = planar > 0 ? atan2f((float)d.x, (float)d.z) : 0;
        pitch = 15616.0f * radians_per_unit - atan2f((float)d.y, planar);
    }
    float c = cosf(yaw), s = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch);
    camera[1][0] = c;
    camera[1][1] = 0;
    camera[1][2] = -s;
    camera[2][0] = sp * s;
    camera[2][1] = cp;
    camera[2][2] = sp * c;
    camera[3][0] = cp * s;
    camera[3][1] = -sp;
    camera[3][2] = cp * c;
    camera_ready = 1;
}

void hd_water_sample(uint32 time)
{
    HD_PAGE *page = &pages[frame_page];
    page->sampled = 1;
    sample_wake(page, time);
    const MATRIX *colors = scene_light_colors();
    for (uint32 i = 0; i < 3; ++i)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            page->view[i + 8][j] = colors->m[i][j] / 4096.0f;
        }
    }
    page->view[7][0] = (float)scene_clip.near_z;
    page->view[7][1] = (float)scene_clip.far_z;
    uint32 target = time / WAVE_STEP_MS + 64;
    if (target < tick || target - tick > 64)
    {
        memset(height, 0, sizeof(height));
        tick = target <= 128 ? 0 : target - 64;
    }
    while (tick < target)
    {
        advance_wave();
    }
    float(*view)[4] = page->view;
    view[0][0] = 2.0f / display_width;
    view[0][1] = 2.0f / display_height;
    view[0][2] = scene_clip.center_x + scene_viewport.screen_left;
    view[0][3] = viewport_height - scene_clip.center_y + scene_viewport.screen_top;
    view[1][0] = (sint32)scene_camera.position.x;
    view[1][1] = (sint32)scene_camera.position.y;
    view[1][2] = (sint32)scene_camera.position.z;
    view[1][3] = scene_clip.focal_length;
    for (uint32 i = 0; i < 3; ++i)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            view[i + 2][j] = scene_camera.basis.m[j][i] / 16384.0f;
        }
    }
    if (camera_ready)
    {
        for (uint32 i = 0; i < 4; ++i)
        {
            memcpy(view[1 + i], camera[i], 3 * sizeof(float));
        }
    }
    // interpolate the two completed wave states only
    float field[SIDE][SIDE];
    float phase = (time % WAVE_STEP_MS) / (float)WAVE_STEP_MS;
    for (uint32 z = 0; z < SIDE; ++z)
    {
        for (uint32 x = 0; x < SIDE; ++x)
        {
            float previous = height[(tick + 1) & 1][z][x];
            field[z][x] = previous + phase * (height[tick & 1][z][x] - previous);
        }
    }
    const float(*h)[SIDE] = field;
    for (uint32 z = 0; z < SIDE; ++z)
    {
        for (uint32 x = 0; x < SIDE; ++x)
        {
            float *cell = page->field[z][x];
            cell[0] = h[z][x];
            cell[1] = h[z][(x - 1) & MASK] - h[z][(x + 1) & MASK];
            cell[2] = h[(z - 1) & MASK][x] - h[(z + 1) & MASK][x];
        }
    }
}

// read the same rotated 3x3 height samples as terrain_height without resource or timer side effects
static float seabed_depth(sint32 x, sint32 z)
{
    sint32 local_x = (uint32)x + world_grid.origin_x;
    sint32 local_z = world_grid.origin_z - (uint32)z;
    sint32 size = map_metadata.cell_size;
    if (local_x < 0 || local_z < 0 || size <= 0 || local_x / size >= map_metadata.sector_columns * 16 || local_z / size >= map_metadata.sector_rows * 16)
        return 6000;
    GRID_CELL_POSITION tile = {(uint8)(local_x / size), (uint8)(local_z / size)};
    const MAP_CELL *cell = terrain_cell_at(tile);
    const MAP_SURFACE *surface = &map_terrain.surfaces[cell->surface];
    uint32 index = local_z / 2500 % 3 * 3 + local_x / 2500 % 3;
    sint32 base = (sint16)(cell->elevation & 0xfffc) * 4;
    sint32 y = base + 64 * surface->height[height_order[cell->elevation & 3][index]];
    return y < 0 ? (float)-y : 0;
}

void hd_water_tile(const POLY_FT4 *source, sint32 x, sint32 z, sint32 step)
{
    HD_PAGE *page = &pages[frame_page];
    uintptr offset = (uintptr)source - (uintptr)packet_pages[frame_page];
    if (offset >= PACKET_PAGE_BYTES)
        abort();
    if (page->count >= PACKET_PAGE_BYTES / sizeof(POLY_FT4))
        abort();
    WATER_TILE *tile = &page->tiles[page->count++];
    page->slot[offset / 4] = (uint16)page->count;
    tile->x = x;
    tile->z = z;
    tile->scrolling = step < 0;
    tile->step = tile->scrolling ? -step : step;
    if (tile->scrolling)
        return;
    for (sint32 v = 0; v <= DIVISIONS; ++v)
    {
        for (sint32 u = 0; u <= DIVISIONS; ++u)
        {
            tile->depth[v][u] = seabed_depth(x + u * step / DIVISIONS, z + (v - DIVISIONS) * step / DIVISIONS);
        }
    }
}

// position stores world xz and periodic grid coordinates for water, display xy otherwise
static const char vertex_shader[] = "layout(location=0) in vec4 aPos;layout(location=1) in vec2 aUV;\n"
                                    "layout(location=2) in vec4 aColor;layout(location=3) in vec4 aNormal;layout(location=4) in vec4 aExtra;layout(location=5) in uvec4 aTex;layout(location=6) in uvec2 aWindow;\n"
                                    "uniform vec4 uDraw[12];uniform sampler2D uAux3;uniform sampler2D uAux0;uniform sampler2D uAux2;\n"
                                    "out vec2 vUV;out vec4 vColor;out float vDepth;out vec2 vFog;out vec3 vRay;out vec2 vGrid;\n"
                                    "flat out uvec4 vTex;flat out uint vWindow;out vec2 vPoint;\n"
                                    "void main(){vec2 p=aPos.xy;float w=1.0;vGrid=vec2(0);vRay=vec3(0);\n"
                                    "if((aTex.z&32u)!=0u){vGrid=aPos.zw;float h=texelFetch(uAux0,ivec2(vGrid)&63,0).r;\n"
                                    "ivec2 ij=ivec2(floor(aPos.xy*uDraw[11].z-uDraw[11].xy+0.5));\n"
                                    "float lift=texelFetch(uAux3,clamp(ij,ivec2(0),textureSize(uAux3,0)-1),0).r;\n"
                                    "vRay=vec3(aPos.x,h*275.0+lift*65.0,aPos.y)-uDraw[1].xyz;\n"
                                    "vec3 q=vec3(dot(vRay,uDraw[2].xyz),dot(vRay,uDraw[3].xyz),dot(vRay,uDraw[4].xyz));\n"
                                    "w=max(q.z,1.0);p=uDraw[0].zw+vec2(q.x,-q.y)*(uDraw[1].w/w);}\n"
                                    "float depth=0.0;if((aTex.z&128u)!=0u){int id=int(aPos.w);vec4 local=vec4(aPos.xyz+aExtra.yzw,1);\n"
                                    "vRay=((aTex.z&1024u)!=0u?aExtra.yzw:vec3(dot(texelFetch(uAux2,ivec2(0,id),0),local),dot(texelFetch(uAux2,ivec2(1,id),0),local),dot(texelFetch(uAux2,ivec2(2,id),0),local)))-uDraw[1].xyz;\n"
                                    "vec3 q=vec3(dot(vRay,uDraw[2].xyz),dot(vRay,uDraw[3].xyz),dot(vRay,uDraw[4].xyz));\n"
                                    "float n=uDraw[7].x;float f=uDraw[7].y;w=q.z;depth=((f+n)*w-2.0*n*f)/(f-n);\n"
                                    "vPoint=uDraw[0].zw*w+vec2(q.x,-q.y)*uDraw[1].w;}else vPoint=p*w;\n"
                                    "if((aTex.z&256u)!=0u)vPoint.x+=aPos.z*uDraw[7].w;\n"
                                    "gl_Position=vec4((vPoint*uDraw[0].xy-w)*vec2(uDraw[7].z,-1),depth,w);\n"
                                    "vUV=aUV;vColor=aColor/255.0;\n"
                                    "if((aTex.z&512u)!=0u){int id=int(aPos.w);vec3 n=aNormal.xyz/4096.0;\n"
                                    "vec3 energy=max(vec3(0),vec3(dot(texelFetch(uAux2,ivec2(3,id),0).xyz,n),dot(texelFetch(uAux2,ivec2(4,id),0).xyz,n),dot(texelFetch(uAux2,ivec2(5,id),0).xyz,n)));\n"
                                    "vColor.rgb=min(vec3(1),vColor.rgb*vec3(dot(uDraw[8].xyz,energy),dot(uDraw[9].xyz,energy),dot(uDraw[10].xyz,energy)));}\n"
                                    "vTex=aTex;vWindow=aWindow.x|(aWindow.y<<16);vDepth=aExtra.x;vFog=vec2(0);}\n";

// the ray footprint determinant measures concentration of sunlight on the bed
static const char fragment_shader[] = "uniform vec4 uDraw[12];uniform sampler2D uAux3;uniform sampler2D uAux0;uniform sampler2D uAux1;in vec3 vRay;in vec2 vGrid;in vec2 vPoint;\n"
                                      "flat in uvec4 vTex;flat in uint vWindow;\n"
                                      "uint vidPsxWord(ivec2 p){uvec4 q=uvec4(round(texelFetch(uTex,p,0)*vec4(31,31,31,1)));\n"
                                      "return q.r|(q.g<<5)|(q.b<<10)|(q.a<<15);}\n"
                                      "ivec2 boundedWindow(ivec2 pixel,ivec4 region,uint axes);\n"
                                      "#define VID_PSX_ADDRESS boundedWindow\n" VID_PSX_SAMPLING_GLSL "ivec2 boundedWindow(ivec2 pixel,ivec4 region,uint axes){uvec2 p=uvec2(vidPsxAddress(pixel,region,axes));\n"
                                      "uvec2 mask=(uvec2(vWindow,vWindow>>5)&31u)<<3;uvec2 off=(uvec2(vWindow>>10,vWindow>>15)&31u)<<3;\n"
                                      "return ivec2((p&~mask)|(off&mask));}\n"
                                      "vec2 slope(ivec2 p){return texelFetch(uAux0,p&63,0).gb;}\n"
                                      "vec2 waves(vec2 p){ivec2 k=ivec2(floor(p));vec2 f=smoothstep(vec2(0),vec2(1),fract(p));\n"
                                      "return mix(mix(slope(k),slope(k+ivec2(1,0)),f.x),mix(slope(k+ivec2(0,1)),slope(k+1),f.x),f.y);}\n"
                                      "const vec3 lightDir=vec3(0.319,0.629,0.708);\n"
                                      "vec4 hullWave(){vec2 p=(vRay.xz+uDraw[1].xz)*uDraw[11].z-uDraw[11].xy;\n"
                                      "p=clamp(p,vec2(0),vec2(textureSize(uAux3,0)-1));ivec2 k=min(ivec2(p),textureSize(uAux3,0)-2);vec2 f=p-vec2(k);\n"
                                      "return mix(mix(texelFetch(uAux3,k,0),texelFetch(uAux3,k+ivec2(1,0),0),f.x),\n"
                                      "mix(texelFetch(uAux3,k+ivec2(0,1),0),texelFetch(uAux3,k+1,0),f.x),f.y);}\n"
                                      "vec3 surfaceNormal(vec2 g,vec4 wake){\n"
                                      "vec2 s=wake.gb*0.19+waves(g)*0.19+waves(g*vec2(3,7))*0.13+waves(g*vec2(8,19))*0.085+waves(g*vec2(17,37))*0.035;\n"
                                      "return normalize(vec3(s.x,1,s.y));}\n"
                                      "vec2 underwater(vec3 ray,vec3 n){vec3 t=refract(ray,n,0.75);return t.xz/max(-t.y,0.25);}\n"
                                      "vec2 sunRay(vec2 g){vec2 s=waves(g*vec2(4,6))*0.26+waves(g*vec2(9,12))*0.125;\n"
                                      "return underwater(-lightDir,normalize(vec3(s.x,1,s.y)));}\n"
                                      "float caustic(vec2 g,float d){\n"
                                      "float eps=0.035;\n"
                                      "vec2 a=sunRay(g);vec2 b=sunRay(g+vec2(eps,0));vec2 c=sunRay(g+vec2(0,eps));\n"
                                      "mat2 j=mat2(1.0)+mat2(b-a,c-a)*(d/eps);\n"
                                      "return clamp(1.0/max(abs(determinant(j)),0.24)-1.0,-0.6,3.0);}\n"
                                      "vec3 seabed(){\n"
                                      "vec4 wake=hullWave();vec3 n=surfaceNormal(vGrid,wake);vec3 ray=normalize(vRay);\n"
                                      "float depth=clamp(vDepth,0.0,6000.0);vec2 path=underwater(ray,n);\n"
                                      "vec2 bend=(path-underwater(ray,vec3(0,1,0)))*min(depth,3500.0);\n"
                                      "vec3 delta=vec3(bend.x,0,bend.y);\n"
                                      "vec3 q=vec3(dot(delta,uDraw[2].xyz),dot(delta,uDraw[3].xyz),dot(delta,uDraw[4].xyz));\n"
                                      "float z=max(1.0,dot(vRay,uDraw[4].xyz));vec2 eye=vec2(dot(vRay,uDraw[2].xyz),dot(vRay,uDraw[3].xyz))/z;\n"
                                      "vec2 shift=(q.xy-eye*q.z)*uDraw[1].w/z;\n"
                                      "vec2 pixel=gl_FragCoord.xy+clamp(shift,vec2(-3),vec2(3))*vec2(uDraw[7].z,1)*uDraw[0].xy*0.5*uDraw[6].zw;\n"
                                      "pixel=clamp(pixel,uDraw[6].xy+0.5,uDraw[6].xy+uDraw[6].zw-0.5);\n"
                                      "vec3 base=texture(uAux1,pixel/vec2(textureSize(uAux1,0))).rgb;\n"
                                      "float d=depth/1875.0;vec2 g=vGrid+(path-underwater(-lightDir,vec3(0,1,0)))*d;\n"
                                      "float focus=caustic(g,min(d,1.8))*(1.0-smoothstep(2200.0,6100.0,depth));\n"
                                      "float distanceInWater=depth*length(vec3(path,1.0));\n"
                                      "vec3 transmission=exp(-distanceInWater*vec3(0.00019,0.00015,0.00014));\n"
                                      "vec3 haze=mix(vec3(0.27,0.36,0.30),vec3(0.035,0.115,0.135),smoothstep(300.0,4800.0,depth));\n"
                                      "return mix(haze,base*(1.0+vec3(0.105,0.125,0.095)*focus),transmission);}\n"
                                      "vec3 sea(){vec3 base=texelFetch(uAux1,ivec2(gl_FragCoord.xy),0).rgb;\n"
                                      "vec4 wake=hullWave();vec3 n=surfaceNormal(vGrid,wake);vec3 ray=normalize(vRay);vec3 r=reflect(ray,n);\n"
                                      "float y=max(r.y,0.0);float fresnel=pow(1.0-clamp(-dot(ray,n),0.0,1.0),4.0);\n"
                                      "vec3 sky=mix(vec3(0.86,0.94,1),vec3(0.12,0.47,0.87),sqrt(y));\n"
                                      "vec2 p=r.xz/(0.3+y);float cloud=sin(9.0*p.x+sin(11.0*p.y))+sin(15.0*p.y+sin(8.0*p.x));\n"
                                      "sky=mix(sky,vec3(1,0.98,0.89),0.66*smoothstep(0.45,1.65,cloud));\n"
                                      "float sun=max(dot(r,normalize(lightDir)),0.0);\n"
                                      "float foam=clamp(wake.a*(0.30+0.17*waves(vGrid*17.0).x)+0.17*max(wake.r,0.0),0.0,0.6);\n"
                                      "base=mix(base,vec3(0.76,0.94,0.91),foam);\n"
                                      "return mix(base*vec3(1.02,0.99,0.955),sky,0.029+0.10*fresnel)+vec3(0.052*pow(sun,72.0)+1.13*pow(sun,1650.0));}\n"
                                      "void main(){vec2 p=vPoint*gl_FragCoord.w;if(any(lessThan(p,uDraw[5].xy))||any(greaterThanEqual(p,uDraw[5].zw)))discard;\n"
                                      "if((vTex.z&64u)!=0u){ivec2 lo=ivec2(vTex.xy);ivec2 hi=lo+ivec2(vTex.w,vWindow)-1;\n"
                                      "vec2 uv=clamp(vUV-0.5,vec2(lo),vec2(hi));ivec2 a=ivec2(uv);ivec2 b=min(a+1,hi);vec2 f=fract(uv);\n"
                                      "vec3 c0=mix(texelFetch(uTex,a,0).rgb,texelFetch(uTex,ivec2(b.x,a.y),0).rgb,f.x);\n"
                                      "vec3 c1=mix(texelFetch(uTex,ivec2(a.x,b.y),0).rgb,texelFetch(uTex,b,0).rgb,f.x);\n"
                                      "outColor=vec4(mix(c0,c1,f.y),1);return;}\n"
                                      "vec3 c=vColor.rgb;bool blend=(vTex.z&2u)!=0u;\n"
                                      "if((vTex.z&4u)!=0u){uvec2 mask=(uvec2(vWindow,vWindow>>5)&31u)<<3;\n"
                                      "uvec2 off=(uvec2(vWindow>>10,vWindow>>15)&31u)<<3;\n"
                                      "ivec2 pixel=ivec2((uvec2(ivec2(floor(vUV)))&~mask)|(off&mask));uint word=vidPsxDecode(vTex.x,vTex.y,pixel);\n"
                                      "if(word==0u)discard;if(uParams[0].y>0.5){outColor=vec4(sea(),1);return;}blend=blend&&(word&32768u)!=0u;\n"
                                      "vec3 rgb=vidPsxColor(word,0u,false).rgb;\n"
                                      "if((vTex.z&128u)!=0u){int size=int(vDepth+0.5);ivec4 region=ivec4(int(vTex.w&255u),int(vTex.w>>8),size%512,size/512);\n"
                                      "rgb=vidPsxFilter(vUV-vec2(region.xy),vTex.x,vTex.y,region,0u,(word&32768u)!=0u?2u:1u,false).rgb;}\n"
                                      "else if(vTex.w!=0u){uint origin=vTex.w-1u;ivec4 region=ivec4(int(origin&255u),int(origin>>8),64,64);\n"
                                      "rgb=vidPsxFilter(vUV-vec2(region.xy),vTex.x,vTex.y,region,0u,(word&32768u)!=0u?2u:1u,false).rgb;}\n"
                                      "c=rgb*((vTex.z&1u)!=0u?vec3(1):c*2.0);}\n"
                                      "c=clamp(c,0.0,1.0);uint mode=(vTex.x>>5)&3u;\n"
                                      "if(uParams[0].z>0.5&&blend&&mode==0u){outColor=vec4(mix(seabed(),c,0.5),1);return;}\n"
                                      "if((uParams[0].w>0.5&&blend)||(uParams[0].w< -0.5&&!blend))discard;\n"
                                      "if(uParams[0].x>0.5){if(!blend)discard;outColor=vec4(c,1);return;}\n"
                                      "if(blend&&mode==2u)discard;float a=blend?(mode==0u?0.5:0.0):1.0;\n"
                                      "outColor=vec4(c*(blend?(mode==0u?0.5:(mode==3u?0.25:1.0)):1.0),a);}\n";

typedef struct
{
    uint32 first, count, material, layer;
    sint32 clip[4];
} DRAW_RUN;

enum
{
    MATERIAL_BLEND,
    MATERIAL_SUBTRACT,
    MATERIAL_SKY,
    MATERIAL_BED,
    MATERIAL_SOLID,
    MATERIAL_CUTOUT,
    MATERIAL_GLASS,
    MATERIAL_REVERSE,
    MATERIAL_COUNT
};

static struct
{
    VID_SHADER *shader;
    VID_TEXTURE *vram, *waves, *wake, *poses;
    VID_GEOMETRY *surface;
    VID_INDEX *topology;
    uint32 tiles, dirty_start, dirty_end, initialized;
    VID_GEOMETRY *models;
    VID_INDEX *indices;
    uint32 lookup[CACHE_VERTICES * 2];
    uint32 cached, uploaded, visible, committed;
    int changed;
    int history, commit_overlay;
    VID_MATERIAL *materials[MATERIAL_COUNT];
    VID_TARGET *target, *bottom;
    VID_GEOMETRY *mesh;
    DRAW_RUN *runs;
    uint32 used, capacity, count, run_capacity, version;
    sint32 top;
    int submitted, restoring;
} scene;

void hd_resume_scanout(void)
{
    if (scene.submitted)
    {
        gpu_frame_end();
        scene.submitted = scene.restoring = 0;
    }
}

void hd_release_level(void)
{
    // swaps finish synchronously, retain only the reusable GPU capacities
    scene.history = 0;
    scene.cached = scene.uploaded = scene.visible = scene.committed = 0;
    scene.initialized = scene.tiles = scene.count = scene.used = 0;
    scene.dirty_start = MAX_TILES;
    scene.dirty_end = 0;
    memset(scene.lookup, 0, sizeof(scene.lookup));
    memset(pages, 0, sizeof(pages));
    hd_water_reset();
}

static void hd_shutdown(void)
{
    hd_resume_scanout();
    for (uint32 i = 0; i < MATERIAL_COUNT; ++i)
    {
        vid_mat_free(scene.materials[i]);
    }
    vid_target_free(scene.bottom);
    vid_target_free(scene.target);
    vid_shader_free(scene.shader);
    vid_tex_free(scene.vram);
    vid_tex_free(scene.wake);
    vid_tex_free(scene.waves);
    vid_tex_free(scene.poses);
    vid_mesh_free(scene.surface);
    vid_index_free(scene.topology);
    vid_mesh_free(scene.models);
    vid_index_free(scene.indices);
    vid_mesh_free(scene.mesh);
    free(scene.runs);
    memset(&scene, 0, sizeof(scene));
}

static const uint32 quad[] = {0, 1, 2, 1, 3, 2};

static void build_topology(void)
{
    scene.surface = vid_mesh_create_2d(MAX_TILES * TILE_VERTICES);
    scene.topology = vid_index_create(MAX_TILES * TILE_INDICES);
    if (!scene.surface || !scene.topology)
        abort();
    uint32 *output = vid_index_data(scene.topology);
    for (uint32 tile = 0; tile < MAX_TILES; ++tile)
    {
        for (uint32 z = 0; z < DIVISIONS; ++z)
        {
            for (uint32 x = 0; x < DIVISIONS; ++x)
            {
                for (uint32 i = 0; i < 6; ++i)
                {
                    uint32 u = x + (quad[i] & 1);
                    uint32 v = z + (quad[i] >> 1);
                    *output++ = tile * TILE_VERTICES + v * (DIVISIONS + 1) + u;
                }
            }
        }
    }
    vid_index_commit(scene.topology, MAX_TILES * TILE_INDICES);
    vid_index_static(scene.topology);
}

static void prepare_scene(void)
{
    if (!scene.shader)
    {
        xport_set_cleanup(hd_shutdown);
        scene.shader = vid_shader_create(vertex_shader, fragment_shader);
        scene.vram = vid_tex_create_fmt(GPU_VRAM_WIDTH, GPU_VRAM_HEIGHT, VID_RGBA5551);
        scene.wake = vid_tex_create_fmt(WAKE_SIZE, WAKE_SIZE, VID_RGBA32F);
        scene.waves = vid_tex_create_fmt(SIDE, SIDE, VID_RGBA32F);
        scene.poses = vid_tex_create_fmt(6, MAX_FACES, VID_RGBA32F);
        scene.models = vid_mesh_create_16(CACHE_VERTICES);
        build_topology();
        scene.indices = vid_index_create(MAX_FACES * 6);
        if (!scene.models || !scene.indices || !scene.poses)
            abort();
        scene.target = vid_target_create();
        scene.bottom = vid_target_create();
        if (!scene.shader || !scene.vram || !scene.wake || !scene.waves || !scene.target || !scene.bottom)
            abort();
        for (uint32 i = 0; i < MATERIAL_COUNT; ++i)
        {
            scene.materials[i] = vid_mat_create();
            if (!scene.materials[i])
                abort();
            VID_MATERIAL_DATA *data = vid_mat_data(scene.materials[i]);
            data->shader = scene.shader;
            data->texture = scene.vram;
            data->aux[0] = scene.waves;
            data->aux[3] = scene.wake;
            data->aux[2] = scene.poses;
            data->depth_test = i >= MATERIAL_SOLID;
            data->depth_write = i == MATERIAL_SOLID || i == MATERIAL_CUTOUT;
            data->params[3] = i == MATERIAL_CUTOUT ? 1 : i == MATERIAL_GLASS ? -1 : 0;
            data->depth_compare = VID_DEPTH_LEQUAL;
            data->blend = i == MATERIAL_SUBTRACT || i == MATERIAL_REVERSE ? VID_BLEND_SUBTRACT : VID_BLEND_PREMULTIPLIED;
            if (i == MATERIAL_SKY || i == MATERIAL_BED)
            {
                data->aux[1] = vid_target_texture(scene.bottom);
                data->aux_filter[1] = VID_FILTER_LINEAR;
                if (i == MATERIAL_SKY)
                    data->blend = VID_BLEND_NONE;
                data->params[i == MATERIAL_SKY ? 1 : 2] = 1;
            }
            else
                data->params[0] = i == MATERIAL_SUBTRACT || i == MATERIAL_REVERSE;
            vid_mat_commit(scene.materials[i]);
        }
        scene.version = ~gpu_vram_version();
    }
    if (scene.version != gpu_vram_version())
    {
        uint16 *pixels = (uint16 *)vid_tex_data(scene.vram);
        for (uint32 i = 0; i < GPU_VRAM_WIDTH * GPU_VRAM_HEIGHT; ++i)
        {
            uint32 word = VRAM[i];
            pixels[i] = (uint16)((word & 31) << 11 | (word & 992) << 1 | (word & 31744) >> 9 | word >> 15);
        }
        vid_tex_commit(scene.vram);
        scene.version = gpu_vram_version();
    }
    scene.commit_overlay = 1;
    scene.count = scene.used = scene.visible = scene.tiles = 0;
    scene.dirty_start = MAX_TILES;
    scene.dirty_end = 0;
    if (scene.cached + MAX_FACES * 4 > CACHE_VERTICES)
    {
        memset(scene.lookup, 0, sizeof(scene.lookup));
        scene.cached = scene.uploaded = 0;
    }
}

static VID_VERTEX2D *reserve_vertices(uint32 count)
{
    if (scene.used + count > scene.capacity)
    {
        scene.capacity = scene.capacity ? scene.capacity * 2 : 8192;
        VID_GEOMETRY *mesh = vid_mesh_create_2d(scene.capacity);
        if (!mesh)
            abort();
        if (scene.used)
            memcpy(vid_mesh_data_2d(mesh), vid_mesh_data_2d(scene.mesh), scene.used * sizeof(VID_VERTEX2D));
        vid_mesh_free(scene.mesh);
        scene.mesh = mesh;
    }
    VID_VERTEX2D *vertices = vid_mesh_data_2d(scene.mesh) + scene.used;
    scene.used += count;
    return vertices;
}

static void add_run(const GpuDrawPrimitive *draw, uint32 first, uint32 count, uint32 material, uint32 layer)
{
    if (scene.count)
    {
        DRAW_RUN *last = &scene.runs[scene.count - 1];
        if (last->layer == layer && last->material == material && last->first + last->count == first && !memcmp(last->clip, draw->clip, sizeof(last->clip)))
        {
            last->count += count;
            return;
        }
    }
    if (scene.count == scene.run_capacity)
    {
        scene.run_capacity = scene.run_capacity ? scene.run_capacity * 2 : 128;
        scene.runs = realloc(scene.runs, scene.run_capacity * sizeof(DRAW_RUN));
        if (!scene.runs)
            abort();
    }
    DRAW_RUN *run = &scene.runs[scene.count++];
    run->first = first;
    run->count = count;
    run->material = material;
    run->layer = layer;
    memcpy(run->clip, draw->clip, sizeof(run->clip));
}

static void add_surface(const WATER_TILE *tile, const POLY_FT4 *source, VID_VERTEX2D vertex)
{
    VID_VERTEX2D data[TILE_VERTICES];
    vertex.tex[2] |= 32;
    vertex.color[0] = vertex.color[1] = vertex.color[2] = tile->scrolling ? 64 : 128;
    for (sint32 v = 0; v <= DIVISIONS; ++v)
    {
        for (sint32 u = 0; u <= DIVISIONS; ++u)
        {
            vertex.alpha = tile->scrolling ? 0 : tile->depth[v][u];
            vertex.pos[0] = tile->x + u * (float)tile->step / DIVISIONS;
            vertex.pos[1] = tile->z + (v - DIVISIONS) * (float)tile->step / DIVISIONS;
            vertex.pos[2] = vertex.pos[0] * DIVISIONS / tile->step;
            vertex.pos[3] = vertex.pos[1] * DIVISIONS / tile->step;
            vertex.uv[0] = source->p[0].uv.u + (tile->scrolling ? u : -v) * (63.0f / DIVISIONS);
            vertex.uv[1] = source->p[0].uv.v + (tile->scrolling ? v : u) * (63.0f / DIVISIONS);
            data[v * (DIVISIONS + 1) + u] = vertex;
        }
    }
    uint32 index = scene.tiles++;
    if (index >= MAX_TILES)
        abort();
    VID_VERTEX2D *output = vid_mesh_data_2d(scene.surface) + index * TILE_VERTICES;
    if (index >= scene.initialized || memcmp(output, data, sizeof(data)))
    {
        memcpy(output, data, sizeof(data));
        if (scene.dirty_start > index)
            scene.dirty_start = index;
        scene.dirty_end = index + 1;
        if (scene.initialized <= index)
            scene.initialized = index + 1;
    }
}

static void add_primitive(const GpuDrawPrimitive *draw, VID_VERTEX2D vertex)
{
    uint32 count = draw->count == 3 ? 3 : 6;
    VID_VERTEX2D *output = reserve_vertices(count);
    float nx = 0, ny = 0;
    if (draw->count == 2)
    {
        float dx = (float)(draw->vertex[1].x - draw->vertex[0].x);
        float dy = (float)(draw->vertex[1].y - draw->vertex[0].y);
        float length = (float)sqrt(dx * dx + dy * dy);
        nx = length ? -0.5f * dy / length : 0.5f;
        ny = length ? 0.5f * dx / length : 0;
    }
    int full = vertex.pos[2] == 2;
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 lane = quad[i];
        const GpuDrawVertex *point = &draw->vertex[draw->count == 2 ? lane & 1 : lane];
        vertex.pos[0] = (float)point->x;
        vertex.pos[1] = (float)(point->y - scene.top);
        if (full)
            vertex.pos[2] = point->x ? 1 : -1;
        if (draw->count == 2)
        {
            vertex.pos[0] += 0.5f + (lane < 2 ? nx : -nx);
            vertex.pos[1] += 0.5f + (lane < 2 ? ny : -ny);
            if (draw->vertex[0].x == draw->vertex[1].x && draw->vertex[0].y == draw->vertex[1].y)
                vertex.pos[1] += lane & 1;
        }
        vertex.color[0] = (uint8)(point->rgb >> 16);
        vertex.color[1] = (uint8)(point->rgb >> 8);
        vertex.color[2] = (uint8)point->rgb;
        vertex.uv[0] = (float)point->u;
        vertex.uv[1] = (float)point->v;
        output[i] = vertex;
    }
}

static uint16 surface_at(const HD_PAGE *page, const void *tag)
{
    uintptr offset = (uintptr)tag - (uintptr)packet_pages[page - pages];
    if (offset >= PACKET_PAGE_BYTES)
        return 0;
    return page->slot[offset / 4];
}

static void record_draw(const GpuDrawPrimitive *draw, const WATER_TILE *tile, const POLY_FT4 *source, uint32 layer)
{
    uint32 first = tile ? scene.tiles * TILE_INDICES : scene.used;
    VID_VERTEX2D vertex = {0};
    vertex.tex[0] = draw->page;
    vertex.tex[1] = draw->clut;
    vertex.tex[2] = (uint16)draw->flags;
    vertex.rect[0] = (uint16)draw->texture_window;
    vertex.rect[1] = (uint16)(draw->texture_window >> 16);
    if (layer == LAYER_SCENE)
    {
        for (uint32 p = 0; p < 2; ++p)
        {
            uintptr offset = (uintptr)source - (uintptr)packet_pages[p];
            if (offset >= PACKET_PAGE_BYTES)
                continue;
            vertex.pos[2] = pages[p].anchor[offset / 4];
            if (vertex.pos[2])
                vertex.tex[2] |= 256;
        }
    }
    if (layer == LAYER_WATER || layer == LAYER_SCROLL)
    {
        // both sets use 64px atlas cells, the surface starts at the right edge
        sint32 x = source->p[0].uv.u - (tile->scrolling ? 0 : 63);
        sint32 y = source->p[0].uv.v;
        if (x >= 0 && x <= 192 && y <= 192 && ((draw->page >> 7) & 3) < 3)
            vertex.tex[3] = (uint16)(1 + x + y * 256);
    }
    if (tile)
        add_surface(tile, source, vertex);
    else
        add_primitive(draw, vertex);
    uint32 subtract = (draw->flags & GPU_DRAW_BLEND) && ((draw->page >> 5) & 3) == 2;
    if (!subtract || (draw->flags & GPU_DRAW_TEXTURE))
        add_run(draw, first, tile ? TILE_INDICES : scene.used - first, 0, layer);
    if (subtract)
        add_run(draw, first, tile ? TILE_INDICES : scene.used - first, 1, layer);
}

static uint32 cache_corner(const VID_VERTEX16 *vertex)
{
    VID_VERTEX16 *data = vid_mesh_data_16(scene.models);
    const uint8 *bytes = (const uint8 *)vertex;
    uint32 hash = 2166136261u;
    for (uint32 i = 0; i < sizeof(*vertex); ++i)
    {
        hash = (hash ^ bytes[i]) * 16777619u;
    }
    uint32 slot = hash % (2 * CACHE_VERTICES);
    while (scene.lookup[slot])
    {
        uint32 index = scene.lookup[slot] - 1;
        if (!memcmp(&data[index], vertex, sizeof(*vertex)))
            return index;
        slot = (slot + 1) % (2 * CACHE_VERTICES);
    }
    data[scene.cached] = *vertex;
    scene.lookup[slot] = scene.cached + 1;
    return scene.cached++;
}

static void record_model(const MODEL_FACE *face)
{
    GpuRasterState raster;
    gpu_export_raster(&raster);
    GpuDrawPrimitive draw = {0};
    uint32 corners[4];
    uint32 page = face->flags & GPU_DRAW_TEXTURE ? face->corner[0].tex[0] : raster.draw_mode;
    for (uint32 i = 0; i < 4; ++i)
    {
        draw.clip[i] = raster.area[i] + (i >= 2);
        if (i < face->count)
        {
            VID_VERTEX16 v = face->corner[i];
            v.tex[0] = (uint16)page;
            v.rect[0] = (uint16)raster.texture_window;
            v.rect[1] = (uint16)(raster.texture_window >> 16);
            corners[i] = cache_corner(&v);
        }
    }
    uint32 first = scene.visible;
    uint32 count = face->count == 4 ? 6 : 3;
    uint32 *indices = vid_index_data(scene.indices);
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 index = corners[quad[i]];
        if (scene.visible >= scene.committed || indices[scene.visible] != index)
        {
            scene.changed = 1;
            indices[scene.visible] = index;
        }
        ++scene.visible;
    }
    int blend = face->flags & GPU_DRAW_BLEND;
    int subtract = blend && ((page >> 5) & 3) == 2;
    uint32 material = !blend ? MATERIAL_SOLID : subtract ? MATERIAL_REVERSE : MATERIAL_GLASS;
    add_run(&draw, first, count, material, LAYER_MODEL);
}

static const MODEL_FACE *model_at(const HD_PAGE *page, const void *tag)
{
    uintptr offset = (uintptr)tag - (uintptr)packet_pages[page - pages];
    if (offset >= PACKET_PAGE_BYTES || !page->sampled)
        return NULL;
    uint32 face = page->polygon[offset / 4];
    return face ? &page->face[face - 1] : NULL;
}

static void collect_draw(void *context, const GpuDrawPrimitive *draw)
{
    const POLY_FT4 *source = (const POLY_FT4 *)gpu_draw_observer_source(NULL);
    uint16 slot = surface_at(context, source);
    if (draw && !model_at(context, source) && !slot)
        record_draw(draw, NULL, source, LAYER_SCENE);
}

// submit the native tile once before either projected triangle can be rejected
static void collect_tile(void *context, const uint32 *tag)
{
    HD_PAGE *page = context;
    const MODEL_FACE *face = model_at(page, tag);
    if (face)
    {
        record_model(face);
        return;
    }
    uint16 slot = surface_at(page, tag);
    if (!slot)
        return;
    const WATER_TILE *tile = &page->tiles[slot - 1];
    const POLY_FT4 *source = (const POLY_FT4 *)tag;
    GpuRasterState raster;
    gpu_export_raster(&raster);
    GpuDrawPrimitive surface = {0};
    surface.flags = GPU_DRAW_TEXTURE | GPU_DRAW_BLEND;
    surface.page = source->p[1].attr;
    surface.clut = source->p[0].attr;
    surface.texture_window = raster.texture_window;
    for (uint32 i = 0; i < 4; ++i)
    {
        surface.clip[i] = raster.area[i] + (i >= 2);
    }
    record_draw(&surface, tile, source, tile->scrolling ? LAYER_SCROLL : LAYER_WATER);
}

static void submit_run(HD_PAGE *page, const DRAW_RUN *run, uint32 material)
{
    for (uint32 j = 0; j < 4; ++j)
    {
        page->view[5][j] = (float)(run->clip[j] - ((j & 1) ? scene.top : 0));
    }
    if (page->view[5][0] <= 0)
        page->view[5][0] -= page->view[7][3];
    if (page->view[5][2] >= display_width)
        page->view[5][2] += page->view[7][3];
    vid_uniforms(&page->view[0][0], 12);
    vid_pass(scene.materials[material]);
    int model = run->layer == LAYER_MODEL;
    int water = run->layer == LAYER_WATER || run->layer == LAYER_SCROLL;
    if (!vid_submit(model ? scene.models : water ? scene.surface : scene.mesh, model ? scene.indices : water ? scene.topology : NULL, run->first, run->count))
    {
        vid_cancel();
        abort();
    }
}

static void blend_rows(float *out, const float *from, const float *to, uint32 count, float phase)
{
    for (uint32 i = 0; i < count; ++i)
    {
        out[i] = from[i] + (to[i] - from[i]) * phase;
    }
}

static float dot3(const float *a, const float *b)
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

// use the largest quaternion component to keep half turns well conditioned
static int pose_rotation(const float *rows, float *q, float *scale)
{
    float m[3][3];
    for (uint32 i = 0; i < 3; ++i)
    {
        const float *row = rows + i * 4;
        scale[i] = sqrtf(dot3(row, row));
        if (scale[i] < 1e-7f)
            return 0;
        for (uint32 j = 0; j < 3; ++j)
            m[i][j] = row[j] / scale[i];
    }
    float trace = m[0][0] + m[1][1] + m[2][2];
    if (trace > 0)
    {
        q[3] = 0.5f * sqrtf(1 + trace);
        for (uint32 i = 0; i < 3; ++i)
        {
            uint32 j = (i + 1) % 3, k = (i + 2) % 3;
            q[i] = (m[k][j] - m[j][k]) / (4 * q[3]);
        }
    }
    else
    {
        uint32 i = m[1][1] > m[0][0] ? 1 : 0;
        if (m[2][2] > m[i][i])
            i = 2;
        uint32 j = (i + 1) % 3, k = (i + 2) % 3;
        q[i] = 0.5f * sqrtf(1 + 2 * m[i][i] - trace);
        q[j] = (m[i][j] + m[j][i]) / (4 * q[i]);
        q[k] = (m[i][k] + m[k][i]) / (4 * q[i]);
        q[3] = (m[k][j] - m[j][k]) / (4 * q[i]);
    }
    float length = sqrtf(dot3(q, q) + q[3] * q[3]);
    for (uint32 i = 0; i < 4; ++i)
        q[i] /= length;
    return 1;
}

// interpolate angular distance independently of translation and shrinking scale
static void blend_basis(float *out, const float *from, const float *to, float phase)
{
    float a[4], b[4], q[4], sa[3], sb[3];
    if (!pose_rotation(from, a, sa) || !pose_rotation(to, b, sb))
        return;
    float dot = dot3(a, b) + a[3] * b[3];
    float u = 1 - phase, v = phase;
    if (fabsf(dot) < 0.9995f)
    {
        float angle = acosf(fabsf(dot));
        u = sinf(u * angle) / sinf(angle);
        v = sinf(v * angle) / sinf(angle);
    }
    if (dot < 0)
        v = -v;
    for (uint32 i = 0; i < 4; ++i)
        q[i] = u * a[i] + v * b[i];
    float factor = 2 / (dot3(q, q) + q[3] * q[3]);
    for (uint32 i = 0; i < 3; ++i)
    {
        uint32 j = (i + 1) % 3, k = (i + 2) % 3;
        float scale = sa[i] + phase * (sb[i] - sa[i]);
        out[4 * i + i] = scale * (1 - factor * (q[j] * q[j] + q[k] * q[k]));
        out[4 * i + j] = scale * factor * (q[i] * q[j] - q[k] * q[3]);
        out[4 * i + k] = scale * factor * (q[i] * q[k] + q[j] * q[3]);
    }
}

static void prepare_poses(const HD_PAGE *page, float phase)
{
    const HD_PAGE *previous = &pages[1 - (page - pages)];
    float *out = (float *)vid_tex_data(scene.poses);
    for (uint32 i = 0; i < page->poses; ++i)
    {
        const POSE *current = &page->pose[i];
        const POSE *old = current;
        if (phase < 1 && current->shape)
        {
            for (uint32 j = 0; j < previous->poses; ++j)
            {
                const POSE *candidate = &previous->pose[j];
                if (candidate->shape == current->shape && candidate->generation == current->generation && (candidate->resource == current->resource || (candidate->beacon && current->beacon)))
                {
                    old = candidate;
                    break;
                }
            }
        }
        if (old == current)
            memcpy(out + i * 24, current->rows, sizeof(current->rows));
        else
        {
            blend_rows(out + i * 24, &old->rows[0][0], &current->rows[0][0], 24, phase);
            blend_basis(out + i * 24, &old->rows[0][0], &current->rows[0][0], phase);
        }
    }
    if (page->poses)
        vid_tex_commit_rows(scene.poses, 0, page->poses);
    if (scene.uploaded < scene.cached)
    {
        vid_mesh_commit_range(scene.models, scene.uploaded, scene.cached - scene.uploaded);
        scene.uploaded = scene.cached;
    }
    if (scene.visible && (scene.changed || scene.committed != scene.visible))
    {
        vid_index_commit(scene.indices, scene.visible);
        scene.committed = scene.visible;
        scene.changed = 0;
    }
}

static void present_scene(HD_PAGE *page, float phase)
{
    sint32 width, height_px;
    vid_resize(&width, &height_px);
    if (width <= 0 || height_px <= 0)
        return;
    float view[4][4];
    memcpy(view, page->view + 1, sizeof(view));
    if (page->sampled)
    {
        const HD_PAGE *previous = &pages[1 - (page - pages)];
        if (!previous->sampled)
            phase = 1;
        prepare_poses(page, phase);
        if (phase < 1)
        {
            blend_rows(&page->view[1][0], &previous->view[1][0], &view[0][0], 16, phase);
            blend_basis(&page->view[2][0], &previous->view[2][0], &view[1][0], phase);
            blend_rows((float *)vid_tex_data(scene.waves), &previous->field[0][0][0], &page->field[0][0][0], SIDE * SIDE * 4, phase);
        }
        else
            memcpy(vid_tex_data(scene.waves), page->field, sizeof(page->field));
        vid_tex_commit(scene.waves);
        float *output = (float *)vid_tex_data(scene.wake);
        sint32 dx = (sint32)(page->view[11][0] - previous->view[11][0]);
        sint32 dz = (sint32)(page->view[11][1] - previous->view[11][1]);
        if (phase >= 1)
            memcpy(output, page->wake, sizeof(page->wake));
        else
        {
            for (sint32 j = 0; j < WAKE_SIZE; ++j)
            {
                for (sint32 i = 0; i < WAKE_SIZE; ++i)
                {
                    const float *current = page->wake[j][i];
                    const float *old = (uint32)(i + dx) < WAKE_SIZE && (uint32)(j + dz) < WAKE_SIZE ? previous->wake[j + dz][i + dx] : current;
                    blend_rows(output, old, current, 4, phase);
                    output += 4;
                }
            }
        }
        vid_tex_commit(scene.wake);
    }
    if (scene.dirty_start < scene.dirty_end)
    {
        vid_mesh_commit_range(scene.surface, scene.dirty_start * TILE_VERTICES, (scene.dirty_end - scene.dirty_start) * TILE_VERTICES);
        scene.dirty_end = 0;
    }
    if (scene.used && scene.commit_overlay)
    {
        vid_mesh_commit_range(scene.mesh, 0, scene.used);
        scene.commit_overlay = 0;
    }
    if (!vid_prepare_target(scene.bottom, width, height_px) || !vid_begin(0, 0, 0))
        abort();
    if (!vid_target_select(scene.target))
    {
        vid_cancel();
        abort();
    }
    VID_RECT rect = vid_best_fit(width, height_px);
    float aspect = 0.75f * width / height_px;
    if (page->sampled && aspect > 1)
        rect = (VID_RECT){0, 0, width, height_px};
    else
        aspect = 1;
    page->view[7][2] = 1 / aspect;
    page->view[7][3] = display_width * (aspect - 1) * 0.5f;
    vid_viewport(rect);
    page->view[6][0] = (float)rect.x;
    page->view[6][1] = (float)(height_px - rect.y - rect.h);
    page->view[6][2] = (float)rect.w;
    page->view[6][3] = (float)rect.h;
    for (uint32 i = 0; i < scene.count;)
    {
        if (scene.runs[i].layer != LAYER_WATER)
        {
            const DRAW_RUN *run = &scene.runs[i];
            // opaque texels establish depth for this contiguous group before the ordered STP pass
            if (run->material == MATERIAL_GLASS || run->material == MATERIAL_REVERSE)
                submit_run(page, run, MATERIAL_CUTOUT);
            submit_run(page, run, run->material);
            ++i;
            continue;
        }
        // refract and attenuate the bed before drawing the original surface layers
        if (!vid_capture_target_color(scene.bottom))
        {
            vid_cancel();
            abort();
        }
        uint32 start = i;
        while (i < scene.count && (scene.runs[i].layer == LAYER_WATER || scene.runs[i].layer == LAYER_SCROLL))
        {
            const DRAW_RUN *run = &scene.runs[i];
            submit_run(page, run, run->layer == LAYER_WATER && !run->material ? MATERIAL_BED : run->material);
            ++i;
        }
        // keep the reflected sky and sun above the water column
        if (!vid_capture_target_color(scene.bottom))
        {
            vid_cancel();
            abort();
        }
        for (uint32 j = start; j < i; ++j)
        {
            if (scene.runs[j].layer == LAYER_WATER && !scene.runs[j].material)
                submit_run(page, &scene.runs[j], MATERIAL_SKY);
        }
    }
    memcpy(page->view + 1, view, sizeof(view));
    if (!vid_end())
        abort();
}

// raw image transfers have no texture-page wrapping or transparent zero
static void add_image(PSX_RECT image, sint32 x, sint32 y)
{
    GpuDrawPrimitive draw = {0};
    draw.clip[2] = x + image.w;
    draw.clip[3] = scene.top + y + image.h;
    draw.clip[1] = scene.top;
    add_run(&draw, scene.used, 6, 0, LAYER_SCENE);
    VID_VERTEX2D *vertices = reserve_vertices(6);
    for (uint32 i = 0; i < 6; ++i)
    {
        sint32 u = (quad[i] & 1) * image.w;
        sint32 v = (quad[i] >> 1) * image.h;
        VID_VERTEX2D vertex = {0};
        vertex.pos[0] = (float)(x + u);
        vertex.pos[1] = (float)(y + v);
        vertex.uv[0] = (float)(image.x + u);
        vertex.uv[1] = (float)(image.y + v);
        vertex.tex[0] = image.x;
        vertex.tex[1] = image.y;
        vertex.tex[2] = 64;
        vertex.tex[3] = image.w;
        vertex.rect[0] = image.h;
        vertices[i] = vertex;
    }
}

static void begin_output(void)
{
    if (!scene.submitted)
    {
        gpu_frame_begin();
        scene.submitted = 1;
    }
    scene.restoring = 0;
}

// the GP1 width mode selects 368 columns but the game draws a full 384 column page
static void select_scanout(PSX_RECT rect)
{
    gpu_set_display(rect.x, rect.y, rect.w, rect.h);
}

static void show_image(HD_PAGE *page, PSX_RECT image, int enhanced)
{
    if (!enhanced)
    {
        hd_resume_scanout();
        return;
    }
    begin_output();
    page->sampled = 0;
    page->view[0][0] = 2.0f / image.w;
    page->view[0][1] = 2.0f / image.h;
    scene.top = 0;
    prepare_scene();
    add_image(image, 0, 0);
    present_scene(page, 1);
}

void hd_show_image(PSX_RECT image)
{
    show_image(&pages[frame_page], image, xport_hd);
}

static void draw_page(uint32 index, uint32 *overlay, int enhanced)
{
    HD_PAGE *page = &pages[index];
    FRAME_BUFFER *frame = &frame_buffers[index];
    if (!enhanced)
    {
        DrawOTag(frame->order_table);
        if (overlay)
            DrawOTag(overlay);
        return;
    }
    begin_output();
    scene.top = frame_buffers[page->map ? index : 1 - index].display.disp.y;
    prepare_scene();
    if (page->image.w)
        add_image(page->image, (display_width - page->image.w) / 2, (display_height - page->image.h) / 2);
    else if (frame_callback)
        add_image((PSX_RECT){0, (sint16)scene.top, 384, 256}, 0, 0);
    gpu_set_raster(0);
    gpu_set_draw_observer(collect_draw, page);
    gpu_set_linked_tag_observer(collect_tile, page);
    DrawOTag(frame->order_table);
    if (overlay)
        DrawOTag(overlay);
    gpu_set_linked_tag_observer(NULL, NULL);
    gpu_set_draw_observer(NULL, NULL);
    gpu_set_raster(1);
}

void hd_draw_page(uint32 index)
{
    HD_PAGE *page = &pages[index];
    if (page->loading)
    {
        // both lists feed MoveImage, only the caption page is a display image
        DrawOTag(frame_buffers[index].order_table);
        select_scanout(page->image);
        show_image(page, page->image, page->enabled);
        return;
    }
    if (!page->enabled)
        select_scanout(frame_buffers[index].display.disp);
    draw_page(index, NULL, page->enabled);
    if (pages[index].enabled)
        present_scene(&pages[index], 1);
    else if (scene.restoring)
        hd_resume_scanout();
    else if (scene.submitted)
        scene.restoring = 1;
}

// keep implicit scanout suppressed between outer-loop presentations
void hd_stage_game(uint32 index, int enhanced, uint32 *overlay)
{
    begin_output();
    PutDrawEnv(&frame_buffers[index].draw);
    draw_page(index, overlay, enhanced);
    if (!enhanced)
        PutDispEnv(&frame_buffers[1 - index].display);
}

void hd_flip_game(uint32 index, int enhanced)
{
    if (enhanced)
        present_scene(&pages[index], scene.history ? game_clock_phase() : 1);
    else
    {
        select_scanout(frame_buffers[pages[index].map ? index : 1 - index].display.disp);
        hd_resume_scanout();
        gpu_present();
        begin_output();
    }
}

void hd_paused_panel(void)
{
    uint32 index = 1 - frame_page;
    int enhanced = xport_hd;
    scene.history = 0;
    hd_stage_game(index, enhanced, drawing_frame->order_table);
    hd_flip_game(index, enhanced);
}

void hd_skip_page(uint32 index)
{
    // execute state changes even when a later completed tick owns this swap
    PutDrawEnv(&frame_buffers[index].draw);
    gpu_set_raster(0);
    DrawOTag(frame_buffers[index].order_table);
    gpu_set_raster(1);
}

int hd_drawable(void)
{
    sint32 width, height_px;
    vid_resize(&width, &height_px);
    return width > 0 && height_px > 0;
}

void hd_history(int continuous)
{
    scene.history = continuous;
}

void hd_stage_map(uint32 index, int enhanced)
{
    pages[index].map = 1;
    begin_output();
    draw_page(index, NULL, enhanced);
}
