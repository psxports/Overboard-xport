#include "native_heap.h"
#include "psx.h"
#include "texture.h"
#include "batch5_frontier.h"
#include "native_runtime.h"
#include "draft_signatures.h"

typedef struct
{
    uint16 x, y, width, height;
    uint16 offset_x, offset_y, active, key;
} TEXTURE_SLOT;

enum { TEXTURE_SLOT_COUNT = 15 };
static TEXTURE_SLOT slots[TEXTURE_SLOT_COUNT];
static uint32 origin_x, origin_y;
static uint32 texture_x, texture_y, texture_count;
static uint32 palette_x, palette_y, palette_count;

void set_texture_origins(uint32 x, uint32 y)
{
    origin_x = x;
    origin_y = y;
}

uint32 reset_texture_layout(void)
{
    FUNCTION_MARKER(0x80035220u, "SLES_008.65");
    texture_count = palette_count = 0;
    texture_x = origin_x + 512u;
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
    FUNCTION_MARKER(0x80035178u, "SLES_008.65");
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

static uint32 animation_xy, animation_size;

static TEXTURE_LOCATION upload_texture_tile(uint32 pixels, uint32 x, uint32 y, uint32 width,
                                            uint32 height, uint16 format, uint32 pixel_shift)
{
    FUNCTION_MARKER(0x80034768u, "SLES_008.65");
    uint32 rect = ob_draft_scratch_acquire(8u);
    uint32 xy = (uint16)x | (y << 16);
    uint32 size = (uint16)width | (height << 16);
    w_u32(rect, xy);
    w_u32(rect + 4, size);
    if (r_u32(0x80077464u))
    {
        animation_xy = xy;
        animation_size = size;
    }
    ob_draft_unresolved_call(0x8005c504u, 1u, 0);
    ob_draft_unresolved_call(0x8005c7c8u, 2u, rect, pixels);
    ob_draft_unresolved_call(0x8005c504u, 1u, 0);
    uint32 blend = (format & 0x200) ? 1 : (format & 0x400) ? 2 : (format & 0x800) ? 3 : 0;
    TEXTURE_LOCATION location;
    location.page = (uint16)ob_draft_unresolved_call(0x8005b76cu, 4u,
        (uint32)((uint8)format >= 17), blend, x & ~63u, y & ~255u);
    location.u = (uint16)((x & 63u) << pixel_shift);
    location.v = (uint16)(y & 255u);
    ob_draft_scratch_release(rect);
    return location;
}

uint32 upload_texture_resource(uint32 handle)
{
    FUNCTION_MARKER(0x800349d8u, "SLES_008.65");
    uint32 header = r_u32(handle);
    uint32 pixels = header + 12;
    uint32 pixel_shift = r_u8(header + 6) >= 17 ? 1 : 2;
    if (pixel_shift == 2 && !(r_u16(header + 10) & 2))
        ob_draft_unresolved_call(0x800348b4u, 2u, header, pixels);

    uint32 animation = r_u32(0x80077464u);
    if (animation)
    {
        uint32 width = r_u16(header + 2);
        uint16 frame_pixels = (uint16)(width * r_u16(r_u32(0x800773a8u) + 2));
        uint32 pixel_count = width * r_u16(header + 4);
        uint32 pixel_bytes = pixel_count >> (pixel_shift - 1);
        XASSERT(frame_pixels != 0);
        if (!frame_pixels)
            abort();
        w_u8(animation + 11, (uint8)(pixel_count / frame_pixels));
        w_u16(animation + 12, (uint16)(frame_pixels >> (pixel_shift + 1)));
        sub_80026694(animation + 20, pixel_bytes, 0);
        ob_draft_unresolved_call(0x80063fc8u, 3u, r_u32(r_u32(0x80077464u) + 20), pixels, pixel_bytes);
    }

    TEXTURE_LOCATION location;
    uint16 key = r_u16(header + 8);
    if (key == 9 || key == 21)
    {
        location = upload_texture_tile(pixels, texture_x, texture_y, 16, 64, r_u16(header + 6), pixel_shift);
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
            slot->width = (uint16)(r_u16(header + 2) >> pixel_shift);
            slot->height = r_u32(0x80077464u) ? r_u16(r_u32(0x800773A8u) + 2) : r_u16(header + 4);
            slot->active = 1;
            slot->key = key;
            advance_texture_page();
        }
        location = upload_texture_tile(pixels, slot->x + slot->offset_x, slot->y + slot->offset_y,
                     slot->width, slot->height, r_u16(header + 6), pixel_shift);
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
    uint32 height = r_u32(0x80077464u) ? r_u16(r_u32(0x800773a8u) + 2) : r_u16(header + 4);
    uint16 shape = (uint16)((height >> 5) + 3u * (r_u16(header + 2) >> 5));
    uint32 packed = ((uint32)location.page << 16) + ((uint32)(location.v >> 4) << 12)
                  + ((uint32)(location.u >> 4) << 8) + 16u * shape;
    if (r_u16(header + 10) & 1)
        packed += 4;
    uint32 result = sub_80026758(handle);
    w_u32(handle, packed + 2);
    animation = r_u32(0x80077464u);
    if (animation)
    {
        result = animation_xy;
        w_u32(animation, animation_xy);
        w_u32(animation + 4, animation_size);
    }
    return result;
}

uint32 upload_palette_resource(uint32 handle)
{
    FUNCTION_MARKER(0x80034e10u, "SLES_008.65");
    /* TODO: Confirm divide zero and overflow exception paths in the draft arithmetic */
    /* TODO: Bind external adapter for sub_8005C504 */
    /* TODO: Bind external adapter for sub_8005C7C8 */
    uint32 local_objects = ob_draft_scratch_acquire(8u);
  sint32 v2;
  uint16 colors;
  uint32 v4;
  sint32 v5;
  sint32 v6;
  sint32 v7;
  sint32 v8;
  sint32 v9;
  uint32 v10;
  sint32 v11;
  sint32 v12;
  uint32 v13;
  uint32 v14;
  uint32 v15;
  uint32 v16;
  sint32 v17;
  sint16 v18;
  uint32 v19;
  sint32 v20;
  sint32 v21;
  sint32 v22;
  uint16 clut;
  sint32 result;
  ;
  ;
  v2 = (sint32)r_u32(handle);
  if ((sint32)r_u32(0x8007742Cu))
    colors = r_u16((uint32)((sint32)((uint32)((sint32)r_u32(0x800773A8u)) + (uint32)(12))));
  else
    colors = (r_u16((uint32)((sint32)((uint32)(v2) + (uint32)(2)))) & 0x7FFF);
  v4 = (uint32)((sint32)((uint32)((sint32)r_u32(handle)) + (uint32)(4)));
  v5 = 1;
  v6 = 0;
  if ((sint32)r_u32(0x80077578u))
  {
    v7 = (sint32)r_u32(0x80077578u);
  }
  else
    if ((sint32)r_u32(0x8007742Cu))
  {
    v5 = ((r_u16((uint32)((sint32)((uint32)(v2) + (uint32)(2)))) & 0x7FFF) / colors);
    v6 = ((sint32)((uint32)(256) - (uint32)(colors)) & 3);
    v8 = ((uint32)(colors) + (uint32)(v6));
    sub_80026694((sint32)((uint32)((sint32)r_u32(0x8007742Cu)) + (uint32)(20)), (sint32)((uint32)((sint32)((uint32)(2) * (uint32)(v8))) * (uint32)(v5)), 0);
    v9 = (sint32)r_u32(0x8007742Cu);
    v7 = r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x8007742Cu)) + (uint32)(20))));
    w_u16((uint32)((sint32)((uint32)((sint32)r_u32(0x8007742Cu)) + (uint32)(12))), (v8 >> 1));
    w_u8((uint32)((sint32)((uint32)(v9) + (uint32)(11))), v5);
  }
  else
  {
    v7 = (0u - (uint32)(2146907960));
  }
  v10 = (uint32)(v7);
  v11 = 0;
  if (v5)
  {
    do
    {
      v12 = 0;
      if (colors)
      {
        do
        {
          v13 = r_u8(v4);
          v14 = (v4 + (1) * 1u);
          v15 = r_u8(((v14 += 1u) - 1u));
          v16 = r_u8(v14);
          v4 = (v14 + (1) * 1u);
          v17 = ((uint32)(((uint32)(((uint32)((v16 >> 1)) << (uint32)(10))) + (uint32)((v13 >> 1)))) + (uint32)((sint32)((uint32)(32) * (uint32)((v15 >> 1)))));
          if (v12)
          {
            v18 = (v17 | 0x8000);
          }
          else
          {
            v18 = (v17 | 0x8000);
            if (((r_u16((uint32)((sint32)((uint32)(v2) + (uint32)(2)))) & 0x8000) != 0))
              v18 = 0;
          }
          w_u16(v10, v18);
          ++v12;
          ((v10 += 2u));
        }
        while ((v12 < colors));
      }
      ++v11;
      v10 += (v6) * 2u;
    }
    while ((v11 < v5));
  }
  if ((sint32)(palette_x + colors) >= (sint32)(origin_x + 512u))
  {
      palette_x = origin_x;
      ++palette_y;
  }
  w_u32(local_objects + 4u, colors | 0x10000u);
  w_u32(local_objects, (uint16)palette_x | (palette_y << 16));
  if ((sint32)r_u32(0x80077578u))
  {
    v19 = r_u32((uint32)((sint32)((uint32)((sint32)r_u32(0x80077564u)) + (uint32)(8))));
    v20 = (sint32)r_u32(local_objects + 4u);
    w_u32(v19, (sint32)r_u32(local_objects + 0u));
    w_u32((v19 + (1) * 4u), v20);
  }
  else
  {
    v21 = (sint32)r_u32(0x8007742Cu);
    if ((sint32)r_u32(0x8007742Cu))
    {
      v22 = (sint32)r_u32(local_objects + 4u);
      w_u32((uint32)((sint32)r_u32(0x8007742Cu)), (sint32)r_u32(local_objects + 0u));
      w_u32((uint32)((sint32)((uint32)(v21) + (uint32)(4))), v22);
    }
  }
  ob_draft_unresolved_call(0x8005c504u, 1u, 0);
  ob_draft_unresolved_call(0x8005c7c8u, 2u, (local_objects + 0u), v7);
  ob_draft_unresolved_call(0x8005c504u, 1u, 0);
  clut = (uint16)GetClut((sint32)palette_x, (sint32)palette_y);
  ob_native_pump();
  palette_x = (palette_x + colors + 15u) & ~15u;
  if ((sint32)palette_x > (sint32)(origin_x + 512u))
  {
      palette_x = origin_x;
      ++palette_y;
  }
  ++palette_count;
  sub_80026758(handle);
  result = (sint32)((uint32)((sint32)((uint32)(4) * (uint32)(clut))) + (uint32)(2));
  w_u32(handle, result);
  { uint32 draft_return = result; ob_draft_scratch_release(local_objects);  return draft_return; }
}
