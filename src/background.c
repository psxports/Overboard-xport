#include <stdlib.h>

#include "background.h"
#include "actors.h"
#include "actor_slots.h"
#include "session.h"
#include "sprite_packets.h"
#include "world_grid.h"
#include "heap_blocks.h"
#include "scene_matrices.h"
#include "xport.h"
#include "psx.h"
#include "frame.h"
#include "native_runtime.h"
#include "psx_gpu.h"
#include "xport_trace.h"
#include "archive_files.h"
#include "actor_lifecycle.h"

uint16 collected_map_flags;

enum
{
    BACKGROUND_WIDTH = 384,
    BACKGROUND_HEIGHT = 256,
    BACKGROUND_PIXELS = BACKGROUND_WIDTH * BACKGROUND_HEIGHT,
    HUFFMAN_SYMBOLS = 256,
    HUFFMAN_FIRST_PARENT = HUFFMAN_SYMBOLS + 1,
    HUFFMAN_SENTINEL = 513
};

typedef struct HUFFMAN_NODE
{
    uint32 weight;
    uint16 child[2];
} HUFFMAN_NODE;

typedef struct BACKGROUND_IMAGE
{
    const uint16 *colors;
    uint32 color_count;
    const uint8 *stream;
    uint32 stream_bytes;
    uint32 pixel_count;
    HUFFMAN_NODE nodes[HUFFMAN_SENTINEL + 1];
} BACKGROUND_IMAGE;

static uint16 *background_pix;
uint32 background_waiting_for_frame;

void background_init(void)
{
    FUNCTION_MARKER(0x80021A38, "SLES_008.65");
    background_pix = calloc(BACKGROUND_PIXELS, sizeof(*background_pix));
    if (!background_pix)
        native_missing(0x80021A38, BACKGROUND_PIXELS, 0);
}

void background_release(void)
{
    FUNCTION_MARKER(0x80021AD8, "SLES_008.65");
    free(background_pix);
    background_pix = NULL;
}

static uint32 background_build_tree(HUFFMAN_NODE *nodes)
{
    FUNCTION_MARKER(0x80021C74, "SLES_008.65");
    uint32 count = HUFFMAN_FIRST_PARENT;
    nodes[HUFFMAN_SENTINEL].weight = 0xFFFF;
    for (;;)
    {
        uint32 lightest = HUFFMAN_SENTINEL;
        uint32 next_lightest = HUFFMAN_SENTINEL;
        for (uint32 idx = 0; idx < count; ++idx)
        {
            uint32 weight = nodes[idx].weight;
            if (!weight)
                continue;
            if (weight < nodes[lightest].weight)
            {
                next_lightest = lightest;
                lightest = idx;
            }
            else if (weight < nodes[next_lightest].weight)
                next_lightest = idx;
        }
        if (next_lightest == HUFFMAN_SENTINEL)
            break;
        HUFFMAN_NODE *parent = &nodes[count++];
        parent->weight = nodes[lightest].weight + nodes[next_lightest].weight;
        parent->child[0] = (uint16)lightest;
        parent->child[1] = (uint16)next_lightest;
        nodes[lightest].weight = 0;
        nodes[next_lightest].weight = 0;
    }
    return count - 1;
}

static void background_decode(const BACKGROUND_IMAGE *img, uint32 root)
{
    FUNCTION_MARKER(0x80021DE8, "SLES_008.65");
    if (root < HUFFMAN_FIRST_PARENT)
        native_missing(0x80021DE8, HUFFMAN_FIRST_PARENT, root);

    uint32 bit = 0;
    uint16 *dst = background_pix + BACKGROUND_PIXELS;
    for (uint32 remaining = img->pixel_count; remaining; --remaining)
    {
        uint32 node = root;
        do
        {
            uint32 byte_idx = bit >> 3;
            if (byte_idx >= img->stream_bytes)
                native_missing(0x80021DE8, byte_idx + 1, img->stream_bytes);
            node = img->nodes[node].child[(uint32)(img->stream[byte_idx] >> (7 - (bit & 7)) & 1)];
            ++bit;
        } while (node >= HUFFMAN_FIRST_PARENT);
        if (node >= img->color_count)
            native_missing(0x80021DE8, node + 1, img->color_count);
        *--dst = img->colors[node];
    }
}

static void background_unpack(BACKGROUND_IMAGE *img, const uint16 *frequencies)
{
    FUNCTION_MARKER(0x80021D80, "SLES_008.65");
    for (uint32 idx = 0; idx < HUFFMAN_SYMBOLS; ++idx)
    {
        img->nodes[idx].weight = frequencies[idx];
    }
    img->nodes[HUFFMAN_SYMBOLS].weight = 0;
    background_decode(img, background_build_tree(img->nodes));
}

void background_load(uint32 identifier)
{
    FUNCTION_MARKER(0x80021B20, "SLES_008.65");
    background_waiting_for_frame = 1;
    while (background_waiting_for_frame)
    {
        native_pump();
    }

    RESOURCE_SLOT *handle = acquire_resource_by_id(identifier);
    if (!handle->block || !background_pix)
        native_missing(0x80021B20, 0, identifier);
    uint32 bytes = memory_payload_size(handle);
    const uint16 *header = (const uint16 *)handle->block->data;
    if (!header || bytes < 12)
        native_missing(0x80021B20, 12, bytes);

    BACKGROUND_IMAGE img;
    img.pixel_count = (uint32)header[0] * header[1];
    img.color_count = header[4];
    uint32 stream_offset = 12 + 2 * (img.color_count + header[5]);
    if (!img.pixel_count || img.pixel_count > BACKGROUND_PIXELS)
        native_missing(0x80021B20, BACKGROUND_PIXELS, img.pixel_count);
    if (stream_offset >= bytes || bytes < 12 + 2 * (img.color_count + HUFFMAN_SYMBOLS))
        native_missing(0x80021B20, stream_offset + 1, bytes);
    img.colors = header + 6;
    img.stream = (const uint8 *)header + stream_offset;
    img.stream_bytes = bytes - stream_offset;
    background_unpack(&img, img.colors + img.color_count);
    memory_release_reference(handle);
}

void background_upload(void)
{
    FUNCTION_MARKER(0x80021C24, "SLES_008.65");
    PSX_RECT rect = {0, frame_page ? 0 : BACKGROUND_HEIGHT, BACKGROUND_WIDTH, BACKGROUND_HEIGHT};
    gpu_load_image_span(&rect, background_pix, BACKGROUND_PIXELS * sizeof(*background_pix));
    native_pump();
}

typedef struct
{
    sint8 origin_x, origin_z, offset_x, offset_y;
    sint16 scale;
} MAP_PROJECTION;

static const MAP_PROJECTION map_projections[15] = {
    {12, 6,   0,  10, 7420},
    {15, 27,  48, 0,  5859},
    {9,  12,  17, 0,  6422},
    {12, 12,  49, 0,  4986},
    {42, 120, 5,  0,  6422},
    {3,  3,   41, 0,  6128},
    {15, 3,   8,  0,  7719},
    {36, 39,  49, 0,  7104},
    {12, 9,   24, 0,  6422},
    {30, 24,  56, 0,  6272},
    {12, 6,   6,  0,  7298},
    {30, 33,  58, 0,  2984},
    {6,  6,   29, 0,  5734},
    {36, 78,  0,  43, 3942},
    {3,  3,   11, 0,  6580},
};

static uint32 draw_map_marker(uint32 sprite, uint32 x, uint32 z, uint32 x_offset, uint32 y_offset)
{
    FUNCTION_MARKER(0x80016390, "SLES_008.65");
    uint32 phase = game_session.level;
    uint32 result = phase + 1 & 3;
    sint32 world_x, world_z, projected_x, projected_y;
    sint32 high_x, high_z;
    if (result == 0)
        return result;
    world_x = x + world_grid.origin_x;
    world_z = world_grid.origin_z - z;
    high_x = (sint32)((world_x * 0x68DB8BADLL) >> 32);
    high_z = (sint32)((world_z * 0x68DB8BADLL) >> 32);
    const MAP_PROJECTION *projection = &map_projections[phase - (phase >> 2)];
    projected_x = (uint32)((high_x >> 10) - (world_x >> 31)) - (uint32)(sint32)projection->origin_x;
    projected_y = (uint32)((high_z >> 10) - (world_z >> 31)) - (uint32)(sint32)projection->origin_z;
    projected_x = (uint32)projected_x * (uint32)(sint32)projection->scale;
    projected_y = (uint32)projected_y * (uint32)(sint32)projection->scale;
    if (projected_x < 0)
        projected_x += 4095u;
    if (projected_y < 0)
        projected_y += 4095u;
    return append_textured_glyph(sprite, 0, 0, 15, 15, (projected_x >> 12) + projection->offset_x + 30 + x_offset, (projected_y >> 12) + projection->offset_y + 22 + y_offset, 0);
}

uint32 draw_map_markers(uint32 time)
{
    FUNCTION_MARKER(0x80016598, "SLES_008.65");
    const ACTOR_SLOT *best = NULL;
    uint32 best_distance = 100;
    uint16 group = scene_entry(player_roster.primary)->parts.player.marked_group;
    for (uint32 index = 0; index < ACTOR_SLOT_COUNT; ++index)
    {
        const ACTOR_PLACEMENT *location = &actor_slots[index].placement;
        uint32 kind = actor_slots[index].type;
        if (kind == 236)
        {
            if ((uint32)location->parameter < best_distance)
            {
                best_distance = location->parameter;
                best = &actor_slots[index];
            }
        }
        else if (kind == 235)
        {
            if ((uint32)location->mode != 0)
                draw_map_marker(2224, location->position.x, location->position.z, 4, (uint32)-7);
        }
        else if (kind >= 237 && kind < 242)
            draw_map_marker(2225, location->position.x, location->position.z, 0, 0);
        else if (kind != 0 && group != 0 && (uint32)location->group == group)
            draw_map_marker(2226, location->position.x, location->position.z, 0, 0);
    }
    if (best)
        draw_map_marker(2223, best->placement.position.x, best->placement.position.z, 3, (uint32)-6);
    set_object_time(scene_entry(player_roster.primary)->node, time);
    SCENE_POSITION world_position = node_world_position(scene_entry(player_roster.primary)->node, time);
    return draw_map_marker(2222, world_position.x, world_position.z, 1, (uint32)-5);
}

uint32 draw_map_border(void)
{
    FUNCTION_MARKER(0x80016768, "SLES_008.65");
    static const uint8 horizontal[2][12] = {
        {7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18},
        {7, 8, 9, 10, 11, 12, 13, 8,  9,  10, 11, 12},
    };
    const uint8 *sequence = horizontal[game_session.level >> 2 & 1];
    for (uint32 i = 0; i < 12; ++i)
    {
        uint32 glyph = 1493 + sequence[i];
        uint32 left = 24 + 14 * i;
        uint32 right = 346 - 14 * i;
        append_textured_glyph(glyph, 1, 1, 14, 14, left, 16, 0);
        append_textured_glyph(glyph, 0, 1, 14, 14, right, 16, 2);
        append_textured_glyph(glyph, 1, 0, 14, 14, left, 226, 4);
        append_textured_glyph(glyph, 0, 0, 14, 14, right, 226, 6);
    }
    for (uint32 i = 0; i < 7; ++i)
    {
        uint32 glyph = 1493 + (6 - i);
        uint32 top = 30 + 14 * i;
        uint32 bottom = 212 - 14 * i;
        append_textured_glyph(glyph, 1, 1, 14, 14, 24, top, 0);
        append_textured_glyph(glyph, 0, 1, 14, 14, 346, top, 2);
        append_textured_glyph(glyph, 1, 0, 14, 14, 24, bottom, 4);
        append_textured_glyph(glyph, 0, 0, 14, 14, 346, bottom, 6);
    }
    return 7;
}
