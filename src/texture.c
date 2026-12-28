#include <stdlib.h>
#include <string.h>

#include "texture.h"
#include "game_clock.h"
#include "psx_gpu.h"
#include "xport_trace.h"
#include "native_heap.h"
#include "psx.h"
#include "heap_blocks.h"
#include "xport.h"
#include "native_runtime.h"
#include "scene_matrices.h"
#include "sprite_packets.h"
#include "archive_files.h"
#include "actor_slots.h"
#include "collision_slots.h"
#include "navigation.h"
#include "game_camera.h"
#include "frame.h"
#include "world_grid.h"
#include "session.h"
#include "results.h"
#include "sound.h"
#include "profiler.h"
#include "fixed_angles.h"
#include "actors.h"
#include "native_timers.h"
#include "background.h"
#include "native_cd_toc.h"
#include "psx_spu.h"

typedef struct
{
    uint16 x, y, width, height;
    uint16 offset_x, offset_y, active, key;
} TEXTURE_SLOT;

enum
{
    TEXTURE_SLOT_COUNT = 15
};

static TEXTURE_SLOT slots[TEXTURE_SLOT_COUNT];
static uint32 origin_x, origin_y;
static uint32 texture_x, texture_y, texture_count;
static uint32 palette_x, palette_y, palette_count;

typedef struct
{
    PSX_RECT rect;
    uint16 period, stride_words;
    uint8 frame, count;
    uint32 deadline, bytes;
    uint16 *data;
} TEXTURE_SEQUENCE;

typedef struct TEXTURE_ANIMATION
{
    struct TEXTURE_ANIMATION *next;
    uint16 type;
    TEXTURE_SEQUENCE palette, image;
    uint16 cycle[16], cycle_count;
} TEXTURE_ANIMATION;

static TEXTURE_ANIMATION *animations, *last_animation;
static TEXTURE_SEQUENCE *palette_sequence, *image_sequence;
static TEXTURE_ANIMATION *palette_cycle;
static uint16 frame_height, frame_colors;

static void release_palette_cycle(TEXTURE_ANIMATION *entry)
{
    FUNCTION_MARKER(0x800346CC, "SLES_008.65");
    free(entry);
}

static void release_texture_sequence(TEXTURE_ANIMATION *entry)
{
    FUNCTION_MARKER(0x800346EC, "SLES_008.65");
    free(entry->type == 1 ? entry->palette.data : entry->image.data);
    free(entry);
}

static void release_texture_sequences(TEXTURE_ANIMATION *entry)
{
    FUNCTION_MARKER(0x80034724, "SLES_008.65");
    free(entry->palette.data);
    free(entry->image.data);
    free(entry);
}

void release_texture_animations(void)
{
    FUNCTION_MARKER(0x80034608, "SLES_008.65");
    while (animations)
    {
        TEXTURE_ANIMATION *entry = animations;
        animations = entry->next;
        if (!entry->type)
            release_palette_cycle(entry);
        else if (entry->type == 3)
            release_texture_sequences(entry);
        else
            release_texture_sequence(entry);
        native_pump();
    }
    last_animation = palette_cycle = NULL;
    palette_sequence = image_sequence = NULL;
}

void reset_texture_animations(void)
{
    FUNCTION_MARKER(0x80033F90, "SLES_008.65");
    if (animations)
        release_texture_animations();
}

typedef struct
{
    uint16 width, height, period, flags;
    uint8 reserved[3], cycle;
    uint16 colors, unused;
    uint32 palette, image;
} TEXTURE_PAIR_HEADER;

static void init_palette_cycle(TEXTURE_ANIMATION *entry, const TEXTURE_PAIR_HEADER *desc)
{
    FUNCTION_MARKER(0x800340A0, "SLES_008.65");
    entry->cycle_count = desc->cycle;
    if (!entry->cycle_count)
        entry->cycle_count = (uint8)desc->colors;
    entry->palette.period = desc->period;
    entry->palette.deadline = simulation_ms + entry->palette.period;
    palette_cycle = entry;
}

static void init_texture_sequence(TEXTURE_ANIMATION *entry, const TEXTURE_PAIR_HEADER *desc)
{
    FUNCTION_MARKER(0x80034114, "SLES_008.65");
    TEXTURE_SEQUENCE *sequence;
    if (entry->type == 1)
        sequence = palette_sequence = &entry->palette;
    else
        sequence = image_sequence = &entry->image;
    sequence->period = desc->period;
    sequence->deadline = simulation_ms + sequence->period;
}

static void init_texture_sequences(TEXTURE_ANIMATION *entry, const TEXTURE_PAIR_HEADER *desc)
{
    FUNCTION_MARKER(0x800341A4, "SLES_008.65");
    palette_sequence = &entry->palette;
    image_sequence = &entry->image;
    palette_sequence->period = image_sequence->period = desc->period;
    palette_sequence->deadline = image_sequence->deadline = simulation_ms + palette_sequence->period;
}

static void append_texture_animation(const TEXTURE_PAIR_HEADER *desc)
{
    FUNCTION_MARKER(0x80033FB0, "SLES_008.65");
    TEXTURE_ANIMATION *entry = calloc(1, sizeof(*entry));
    if (!entry)
        abort();
    if (animations)
        last_animation->next = entry;
    else
        animations = entry;
    last_animation = entry;
    uint16 flags = desc->flags;
    if (flags & 0x8000)
        init_palette_cycle(entry, desc);
    entry->type = flags >> 13 & 3;
    if (entry->type)
    {
        frame_height = desc->height;
        frame_colors = desc->colors;
        if (entry->type == 3)
        {
            init_texture_sequences(entry, desc);
            native_pump();
        }
        else
            init_texture_sequence(entry, desc);
    }
}

static uint32 load_texture_pair(RESOURCE_SLOT *handle)
{
    FUNCTION_MARKER(0x80034910, "SLES_008.65");
    TEXTURE_PAIR_HEADER desc;
    if (memory_payload_size(handle) < sizeof(desc))
        abort();
    memcpy(&desc, handle->block->data, sizeof(desc));
    palette_cycle = NULL;
    palette_sequence = image_sequence = NULL;
    if (desc.flags & 0xE000)
        append_texture_animation(&desc);
    RESOURCE_SLOT *palette = resource_slot(desc.palette);
    RESOURCE_SLOT *image = resource_slot(desc.image);
    uint32 packed = (resource_identifier(palette) << 17) + 4 * (resource_identifier(image) & 0x7FFF) + 2;
    ensure_resource_loaded(palette);
    ensure_resource_loaded(image);
    uint32 result = release_heap_resource(handle);
    handle->tag = packed;
    return result;
}

uint32 acquire_texture_pair(RESOURCE_SLOT *handle)
{
    return acquire_resource(handle)->tag;
}

TEXTURE_REGION resolve_texture_region(uint32 pair)
{
    uint32 palette = acquire_resource_by_id(pair >> 17)->tag;
    uint32 image = acquire_resource_by_id(pair >> 2 & 0x7FFF)->tag;
    uint32 shape = image >> 4 & 15;
    if (shape >= 9)
        native_missing_value(0x80033528, "texture shape");
    /* inverse of upload_texture_resource, original size table at 0x800735f0 */
    TEXTURE_REGION region;
    region.page_clut = (palette >> 2) << 16 | image >> 16;
    region.u = image >> 4 & 0xF0;
    region.v = image >> 8 & 0xF0;
    region.width = (uint16)(16u << (shape / 3));
    region.height = (uint16)(16u << (shape % 3));
    region.swap_axes = (image & 4) != 0;
    return region;
}

void stamp_texture_animations(void)
{
    FUNCTION_MARKER(0x80034530, "SLES_008.65");
    uint32 time = simulation_ms;
    for (TEXTURE_ANIMATION *entry = animations; entry; entry = entry->next)
    {
        if (entry->type != 2)
            entry->palette.deadline = time + entry->palette.period;
        if (entry->type >= 2)
            entry->image.deadline = time + entry->image.period;
    }
}

static void rotate_palette(TEXTURE_ANIMATION *entry)
{
    FUNCTION_MARKER(0x800342F0, "SLES_008.65");
    TEXTURE_SEQUENCE *palette = &entry->palette;
    uint32 count = entry->cycle_count;
    uint32 time = simulation_ms;
    if (time < palette->deadline || !palette->rect.w)
        return;
    if (!palette->period || !count || count > 16)
        abort();
    uint32 steps = 0;
    do
    {
        palette->deadline += palette->period;
        ++steps;
    } while (time >= palette->deadline);
    steps %= count;
    if (!steps)
        return;
    uint16 tail[16];
    uint32 keep = count - steps;
    memcpy(tail, entry->cycle + keep, steps * sizeof(uint16));
    memmove(entry->cycle + steps, entry->cycle, keep * sizeof(uint16));
    memcpy(entry->cycle, tail, steps * sizeof(uint16));
    DrawSync(0);
    native_pump();
    gpu_load_image_span(&palette->rect, entry->cycle, sizeof(entry->cycle));
    native_pump();
    DrawSync(0);
    native_pump();
}

static void advance_texture_sequence(TEXTURE_SEQUENCE *sequence)
{
    FUNCTION_MARKER(0x80034430, "SLES_008.65");
    uint32 time = simulation_ms;
    if (time < sequence->deadline || !sequence->data)
        return;
    if (!sequence->period || !sequence->count)
        abort();
    uint32 frame = sequence->frame;
    while ((sint32)time >= (sint32)sequence->deadline)
    {
        sequence->deadline += sequence->period;
        ++frame;
    }
    sequence->frame = (uint8)(frame % sequence->count);
    uint32 offset = sequence->stride_words * sequence->frame * 4;
    if (offset > sequence->bytes)
        abort();
    DrawSync(0);
    native_pump();
    gpu_load_image_span(&sequence->rect, sequence->data + offset / 2, sequence->bytes - offset);
    native_pump();
    DrawSync(0);
    native_pump();
}

static void advance_texture_sequences(TEXTURE_ANIMATION *entry)
{
    FUNCTION_MARKER(0x80034500, "SLES_008.65");
    advance_texture_sequence(&entry->palette);
    advance_texture_sequence(&entry->image);
}

void update_texture_animations(void)
{
    FUNCTION_MARKER(0x80034234, "SLES_008.65");
    for (TEXTURE_ANIMATION *entry = animations; entry; entry = entry->next)
    {
        if (entry->type == 0)
            rotate_palette(entry);
        else if (entry->type == 1)
            advance_texture_sequence(&entry->palette);
        else if (entry->type == 2)
            advance_texture_sequence(&entry->image);
        else
        {
            advance_texture_sequences(entry);
            native_pump();
        }
    }
}

void set_texture_origins(uint32 x, uint32 y)
{
    origin_x = x;
    origin_y = y;
}

uint32 reset_texture_layout(void)
{
    FUNCTION_MARKER(0x80035220, "SLES_008.65");
    texture_count = palette_count = 0;
    texture_x = origin_x + 512;
    palette_x = origin_x;
    texture_y = palette_y = origin_y;
    for (uint32 i = TEXTURE_SLOT_COUNT; i > 0; --i)
    {
        slots[i - 1].active = 0;
    }
    return texture_x;
}

uint32 register_texture_callbacks(void)
{
    FUNCTION_MARKER(0x80035178, "SLES_008.65");
    register_resource_load(RESOURCE_PALETTE, upload_palette_resource);
    register_resource_load(RESOURCE_TEXTURE, upload_texture_resource);
    register_resource_load(RESOURCE_TEXTURE_PAIR, load_texture_pair);
    return reset_texture_layout();
}

static void advance_texture_page(void)
{
    texture_x += 16;
    if ((sint32)texture_x >= 1024)
    {
        texture_x = origin_x;
        texture_y += 64;
    }
}

typedef struct
{
    uint16 page, u, v;
} TEXTURE_LOCATION;

static PSX_RECT animation_rect;

typedef struct
{
    uint16 unused, width, height, format, key, flags;
} TEXTURE_HEADER;

static void pack_texture_indices(uint8 *pixels, uint32 count)
{
    FUNCTION_MARKER(0x800348B4, "SLES_008.65");
    for (uint32 i = 0; i < count; i += 2)
    {
        pixels[i / 2] = (uint8)(pixels[i] + (pixels[i + 1] << 4));
    }
}

static TEXTURE_LOCATION upload_texture_tile(const uint8 *pixels, uint32 bytes, uint32 x, uint32 y, uint32 width, uint32 height, uint16 format, uint32 pixel_shift)
{
    FUNCTION_MARKER(0x80034768, "SLES_008.65");
    PSX_RECT rect = {(sint16)x, (sint16)y, (sint16)width, (sint16)height};
    if (image_sequence)
        animation_rect = rect;
    if (!width || rect.w < 0 || rect.h < 0)
        abort();
    // a short tile supplies only complete rows
    uint32 rows = bytes / (2 * width);
    if (rows < height)
        rect.h = (sint16)rows;
    DrawSync(0);
    native_pump();
    if (rect.h)
        gpu_load_image_span(&rect, pixels, bytes);
    native_pump();
    DrawSync(0);
    native_pump();
    uint32 blend = (format & 0x200) ? 1 : (format & 0x400) ? 2 : (format & 0x800) ? 3 : 0;
    TEXTURE_LOCATION location;
    location.page = GetTPage((uint8)format >= 17, blend, x & ~63u, y & ~255u);
    native_pump();
    location.u = (uint16)((x & 63) << pixel_shift);
    location.v = (uint16)(y & 255);
    return location;
}

uint32 upload_texture_resource(RESOURCE_SLOT *handle)
{
    FUNCTION_MARKER(0x800349D8, "SLES_008.65");
    TEXTURE_HEADER header;
    uint32 size = memory_payload_size(handle);
    if (size < sizeof(header))
        abort();
    uint8 *resource = handle->block->data;
    if (!resource)
        abort();
    memcpy(&header, resource, sizeof(header));
    uint8 *pixels = resource + sizeof(header);
    uint32 bytes = size - (uint32)sizeof(header);
    uint32 pixel_shift = (uint8)header.format >= 17 ? 1 : 2;
    if (pixel_shift == 2 && !(header.flags & 2))
    {
        uint32 count = (uint32)header.width * header.height;
        if (count > bytes || count & 1 && count == bytes)
            abort();
        pack_texture_indices(pixels, count);
        native_pump();
        bytes = (count + 1) >> 1;
    }

    if (image_sequence)
    {
        uint16 frame_pixels = (uint16)((uint32)header.width * frame_height);
        uint32 pixel_count = (uint32)header.width * header.height;
        uint32 pixel_bytes = pixel_count >> (pixel_shift - 1);
        XASSERT(frame_pixels != 0);
        if (!frame_pixels)
            abort();
        if (pixel_bytes > bytes)
            abort();
        image_sequence->count = (uint8)(pixel_count / frame_pixels);
        image_sequence->stride_words = (uint16)(frame_pixels >> (pixel_shift + 1));
        uint16 *frames = malloc(pixel_bytes);
        if (!frames)
            abort();
        memcpy(frames, pixels, pixel_bytes);
        free(image_sequence->data);
        image_sequence->bytes = pixel_bytes;
        image_sequence->data = frames;
        native_pump();
    }

    TEXTURE_LOCATION location;
    uint16 key = header.key;
    if (key == 9 || key == 21)
    {
        location = upload_texture_tile(pixels, bytes, texture_x, texture_y, 16, 64, header.format, pixel_shift);
        advance_texture_page();
    }
    else
    {
        TEXTURE_SLOT uncached;
        TEXTURE_SLOT *slot = NULL;
        for (uint32 i = 0; i < TEXTURE_SLOT_COUNT; ++i)
        {
            if (slots[i].active == 1 && slots[i].key == key)
            {
                slot = &slots[i];
                break;
            }
        }
        if (!slot)
        {
            /* a full table leaves this upload uncached */
            slot = &uncached;
            for (uint32 i = 0; i < TEXTURE_SLOT_COUNT; ++i)
            {
                if (!slots[i].active)
                {
                    slot = &slots[i];
                    break;
                }
            }
            slot->offset_x = slot->offset_y = 0;
            slot->x = (uint16)texture_x;
            slot->y = (uint16)texture_y;
            slot->width = (uint16)(header.width >> pixel_shift);
            slot->height = image_sequence ? frame_height : header.height;
            slot->active = 1;
            slot->key = key;
            advance_texture_page();
        }
        location = upload_texture_tile(pixels, bytes, slot->x + slot->offset_x, slot->y + slot->offset_y, slot->width, slot->height, header.format, pixel_shift);
        slot->offset_x = (uint16)(slot->offset_x + slot->width);
        if (slot->offset_x >= 16)
        {
            slot->offset_x = 0;
            slot->offset_y = (uint16)(slot->offset_y + slot->height);
        }
        if (slot->offset_y >= 64)
            slot->active = 0;
    }
    ++texture_count;
    uint32 packed = ((uint32)location.page << 16) + ((uint32)(location.v >> 4) << 12) + ((uint32)(location.u >> 4) << 8) + 16 * ((uint16)(((uint32)(image_sequence ? frame_height : header.height) >> 5) + 3 * (header.width >> 5)));
    if (header.flags & 1)
        packed += 4;
    uint32 result = release_heap_resource(handle);
    handle->tag = packed + 2;
    if (image_sequence)
    {
        result = (uint16)animation_rect.x | (uint32)(uint16)animation_rect.y << 16;
        image_sequence->rect = animation_rect;
    }
    return result;
}

uint32 upload_palette_resource(RESOURCE_SLOT *handle)
{
    FUNCTION_MARKER(0x80034E10, "SLES_008.65");
    uint32 size = memory_payload_size(handle);
    const uint8 *header = handle->block->data;
    if (size < 4)
        abort();
    uint16 format;
    memcpy(&format, header + 2, sizeof(format));
    uint32 total = format & 0x7FFF;
    uint32 colors = palette_sequence ? frame_colors : total;
    if (!colors || colors > 256 || total > (size - 4) / 3 || colors > total)
        abort();
    uint16 single[256];
    uint16 *pixels = single;
    uint32 count = 1, stride = colors;
    if (palette_cycle)
    {
        if (colors > 16 || palette_cycle->cycle_count > colors)
            abort();
        pixels = palette_cycle->cycle;
    }
    else if (palette_sequence)
    {
        count = total / colors;
        stride = colors + 3 & ~3;
        uint16 *frames = calloc(stride * count, sizeof(uint16));
        if (!frames)
            abort();
        free(palette_sequence->data);
        pixels = palette_sequence->data = frames;
        palette_sequence->bytes = 2 * stride * count;
        palette_sequence->stride_words = (uint16)(stride >> 1);
        palette_sequence->count = (uint8)count;
    }
    const uint8 *src = header + 4;
    for (uint32 frame = 0; frame < count; ++frame)
    {
        for (uint32 i = 0; i < colors; ++i, src += 3)
        {
            uint32 r = src[0] >> 1, g = src[1] >> 1, b = src[2] >> 1;
            uint16 color = (uint16)(r + (g << 5) + (b << 10) | 0x8000);
            pixels[frame * stride + i] = !i && format & 0x8000 ? 0 : color;
        }
    }
    if ((sint32)(palette_x + colors) >= (sint32)(origin_x + 512))
    {
        palette_x = origin_x;
        ++palette_y;
    }
    PSX_RECT rect = {(sint16)palette_x, (sint16)palette_y, (sint16)colors, 1};
    if (palette_cycle)
        palette_cycle->palette.rect = rect;
    else if (palette_sequence)
        palette_sequence->rect = rect;
    DrawSync(0);
    native_pump();
    gpu_load_image_span(&rect, pixels, colors * sizeof(uint16));
    native_pump();
    DrawSync(0);
    native_pump();
    uint16 clut = GetClut((sint32)palette_x, (sint32)palette_y);
    native_pump();
    palette_x = palette_x + colors + 15 & ~15;
    if ((sint32)palette_x > (sint32)(origin_x + 512))
    {
        palette_x = origin_x;
        ++palette_y;
    }
    ++palette_count;
    release_heap_resource(handle);
    uint32 result = 4 * clut + 2;
    handle->tag = result;
    return result;
}

static uint32 upload_tile_and_palette(uint32 packed, const uint16 pixels[64], const uint16 palette[16])
{
    FUNCTION_MARKER(0x80020BD8, "SLES_008.65");
    RESOURCE_SLOT *palette_slot = texture_resource_slot(packed >> 17);
    RESOURCE_SLOT *page_slot = texture_resource_slot(packed >> 2 & 32767);
    uint32 page = page_slot->tag;
    uint32 clut = (palette_slot->tag >> 2) << 4;
    PSX_RECT tile = {(sint16)(((page >> 16 & 15) << 6) + (page >> 6 & 60)), (sint16)((page >> 8 & 240) + ((page >> 16) << 4 & 256)), 4, 16};
    DrawSync(0);
    native_pump();
    gpu_load_image_span(&tile, pixels, 64 * sizeof(*pixels));
    native_pump();
    PSX_RECT colors = {(sint16)(clut & 1023), (sint16)(clut >> 10), 16, 1};
    gpu_load_image_span(&colors, palette, 16 * sizeof(*palette));
    native_pump();
    uint32 result = DrawSync(0);
    native_pump();
    return result;
}

static uint32 upload_tile_palette(uint32 packed, const uint16 palette[16])
{
    FUNCTION_MARKER(0x80020CD4, "SLES_008.65");
    RESOURCE_SLOT *palette_slot = texture_resource_slot(packed >> 17);
    texture_resource_slot(packed >> 2 & 32767);
    uint32 clut = (palette_slot->tag >> 2) << 4;
    PSX_RECT colors = {(sint16)(clut & 1023), (sint16)(clut >> 10), 16, 1};
    gpu_load_image_span(&colors, palette, 16 * sizeof(*palette));
    native_pump();
    uint32 result = DrawSync(0);
    native_pump();
    return result;
}
