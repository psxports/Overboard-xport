#include <stdlib.h>

#include "background.h"
#include "draft_signatures.h"
#include "frame.h"
#include "native_runtime.h"
#include "psx_gpu.h"
#include "xport_trace.h"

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
    FUNCTION_MARKER(0x80021A38u, "SLES_008.65");
    background_pix = calloc(BACKGROUND_PIXELS, sizeof(*background_pix));
    if (!background_pix)
        ob_native_missing(0x80021A38u, BACKGROUND_PIXELS, 0);
}

void background_release(void)
{
    FUNCTION_MARKER(0x80021AD8u, "SLES_008.65");
    free(background_pix);
    background_pix = NULL;
}

static uint32 background_build_tree(HUFFMAN_NODE *nodes)
{
    FUNCTION_MARKER(0x80021C74u, "SLES_008.65");
    uint32 count = HUFFMAN_FIRST_PARENT;
    nodes[HUFFMAN_SENTINEL].weight = 0xFFFF;
    for (;;)
    {
        uint32 lightest = HUFFMAN_SENTINEL;
        uint32 next_lightest = HUFFMAN_SENTINEL;
        for (uint32 idx = 0; idx < count; ++idx)
        {
            uint32 weight = nodes[idx].weight;
            if (!weight) continue;
            if (weight < nodes[lightest].weight)
            {
                next_lightest = lightest;
                lightest = idx;
            }
            else if (weight < nodes[next_lightest].weight)
                next_lightest = idx;
        }
        if (next_lightest == HUFFMAN_SENTINEL) break;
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
    FUNCTION_MARKER(0x80021DE8u, "SLES_008.65");
    if (root < HUFFMAN_FIRST_PARENT)
        ob_native_missing(0x80021DE8u, HUFFMAN_FIRST_PARENT, root);

    uint32 bit = 0;
    uint16 *dst = background_pix + BACKGROUND_PIXELS;
    for (uint32 remaining = img->pixel_count; remaining; --remaining)
    {
        uint32 node = root;
        do
        {
            uint32 byte_idx = bit >> 3;
            if (byte_idx >= img->stream_bytes)
                ob_native_missing(0x80021DE8u, byte_idx + 1, img->stream_bytes);
            uint32 branch = (img->stream[byte_idx] >> (7 - (bit & 7))) & 1;
            node = img->nodes[node].child[branch];
            ++bit;
        } while (node >= HUFFMAN_FIRST_PARENT);
        if (node >= img->color_count)
            ob_native_missing(0x80021DE8u, node + 1, img->color_count);
        *--dst = img->colors[node];
    }
}

static void background_unpack(BACKGROUND_IMAGE *img, const uint16 *frequencies)
{
    FUNCTION_MARKER(0x80021D80u, "SLES_008.65");
    for (uint32 idx = 0; idx < HUFFMAN_SYMBOLS; ++idx)
    {
        img->nodes[idx].weight = frequencies[idx];
    }
    img->nodes[HUFFMAN_SYMBOLS].weight = 0;
    uint32 root = background_build_tree(img->nodes);
    background_decode(img, root);
}

void background_load(uint32 handle)
{
    FUNCTION_MARKER(0x80021B20u, "SLES_008.65");
    background_waiting_for_frame = 1;
    while (background_waiting_for_frame)
    {
        ob_native_pump();
    }

    uint32 src = r_u32(handle);
    if (src & 3)
        src = sub_800257CC(handle);
    else
    {
        w_u16(src - 6, r_u16(src - 6) + 1);
        src = r_u32(handle);
    }
    if (!src || (src & 3) || !background_pix)
        ob_native_missing(0x80021B20u, 0, src);

    uint32 bytes = ob_memory_payload_size(handle);
    const uint16 *header = xport_guest_cptr(src, bytes);
    if (!header || bytes < 12)
        ob_native_missing(0x80021B20u, 12, bytes);

    BACKGROUND_IMAGE img;
    img.pixel_count = (uint32)header[0] * header[1];
    img.color_count = header[4];
    uint32 stream_offset = 12 + 2 * (img.color_count + header[5]);
    if (!img.pixel_count || img.pixel_count > BACKGROUND_PIXELS)
        ob_native_missing(0x80021B20u, BACKGROUND_PIXELS, img.pixel_count);
    if (stream_offset >= bytes || bytes < 12 + 2 * (img.color_count + HUFFMAN_SYMBOLS))
        ob_native_missing(0x80021B20u, stream_offset + 1, bytes);
    img.colors = header + 6;
    img.stream = (const uint8 *)header + stream_offset;
    img.stream_bytes = bytes - stream_offset;
    background_unpack(&img, img.colors + img.color_count);
    ob_memory_release_reference(handle);
}

void background_upload(void)
{
    FUNCTION_MARKER(0x80021C24u, "SLES_008.65");
    PSX_RECT rect = {0, frame_page ? 0 : BACKGROUND_HEIGHT, BACKGROUND_WIDTH, BACKGROUND_HEIGHT};
    gpu_load_image_span(&rect, background_pix, BACKGROUND_PIXELS * sizeof(*background_pix));
    ob_native_pump();
}
