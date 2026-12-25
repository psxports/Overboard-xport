#include "sprite_packets.h"
#include "batch12_frontier.h"
#include "frame.h"
#include "native_runtime.h"

uint8 show_fps, show_debug_info;
static const char glyph_keys[] = "*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ";

uint32 ob_append_fade_quad(uint32 intensity)
{
    FUNCTION_MARKER(0x80016C20u, "SLES_008.65");
    uint32 limit = gpu_packets.limit;
    uint32 packet = gpu_packets.cursor;
    if ((sint32)(limit - packet) < 12)
        return 1u;
    uint32 *previous = psx_addr(gpu_packets.tail, sizeof(*previous));
    uint32 old_link = *previous;
    POLY_F4 *poly = psx_addr(packet, sizeof(*poly));
    gpu_packets.cursor = packet + sizeof(*poly);
    gpu_packets.tail = packet;
    *previous = (old_link & 0xFF000000u) | (packet & 0x00FFFFFFu);
    setPolyF4(poly);
    setSemiTrans(poly, 1);
    setRGB0(poly, intensity, intensity, intensity);
    setXY4(poly, 0, 0, 384, 0, 0, 256, 384, 256);
    poly->tag = (poly->tag & 0xFF000000u) | (old_link & 0x00FFFFFFu);
    return poly->tag;
}

uint32 ob_append_draw_mode(uint32 blend)
{
    FUNCTION_MARKER(0x8002192Cu, "SLES_008.65");
    PSX_RECT window = {0, 0, 256, 256};
    uint32 packet = gpu_packets.cursor;
    if ((sint32)(gpu_packets.limit - packet) < 12)
        return 1u;
    uint32 *previous = psx_addr(gpu_packets.tail, sizeof(*previous));
    uint32 old_link = *previous;
    DR_MODE *mode = psx_addr(packet, sizeof(*mode));
    gpu_packets.cursor = packet + sizeof(*mode);
    uint32 graph = (uint32)GetGraphType();
    if (graph == 1 || graph == 2)
    {
        setlen(mode, 2);
        mode->code[0] = 0xE1001000u | ((blend & 3u) << 7);
        mode->code[1] = psx_texture_window(&window);
    }
    else
    {
        SetDrawMode(mode, 1, 0, getTPage(0, blend, 0, 0), &window);
    }
    gpu_packets.tail = packet;
    *previous = (*previous & 0xFF000000u) | (packet & 0x00FFFFFFu);
    mode->tag = (mode->tag & 0xFF000000u) | (old_link & 0x00FFFFFFu);
    return mode->tag;
}

uint32 ob_append_solid_quad(uint32 x, uint32 y, uint32 width, uint32 height, uint32 red, uint32 green, uint32 blue, uint32 flags)
{
    FUNCTION_MARKER(0x80020A70u, "SLES_008.65");
    uint32 packet = gpu_packets.cursor;
    uint32 *previous = psx_addr(gpu_packets.tail, sizeof(*previous));
    uint32 old_link = *previous;
    if ((sint32)(gpu_packets.limit - packet) < 24)
        return 1u;
    POLY_F4 *poly = psx_addr(packet, sizeof(*poly));
    gpu_packets.cursor = packet + sizeof(*poly);
    gpu_packets.tail = packet;
    *previous = (old_link & 0xFF000000u) | (packet & 0x00FFFFFFu);
    setPolyF4(poly);
    setSemiTrans(poly, flags & 1u);
    uint32 right = x + width;
    uint32 bottom = y + height;
    setXY4(poly, x, y, right, y, x, bottom, right, bottom);
    setRGB0(poly, red, green, blue);
    poly->tag = (poly->tag & 0xFF000000u) | (old_link & 0x00FFFFFFu);
    return poly->tag;
}

uint32 ob_append_textured_vertices(uint32 descriptor, uint32 u, uint32 v, uint32 u_end, uint32 v_end, uint32 point0, uint32 point1, uint32 point2, uint32 point3, uint32 flags)
{
    FUNCTION_MARKER(0x80020D64u, "SLES_008.65");
    uint32 packet = gpu_packets.cursor;
    uint32 *previous = psx_addr(gpu_packets.tail, sizeof(*previous));
    uint32 old_link = *previous;
    if ((sint32)(gpu_packets.limit - packet) < 40)
        return 1u;
    uint32 packed = r_u32(descriptor);
    uint32 palette_slot = ob_handle_slot_address(packed >> 17);
    packed = r_u32(descriptor);
    uint32 texture_slot = ob_handle_slot_address((packed >> 2) & 0x7FFFu);
    uint32 texture = r_u32(texture_slot);
    uint32 palette = r_u32(palette_slot);
    POLY_FT4 *poly = psx_addr(packet, sizeof(*poly));
    gpu_packets.cursor = packet + sizeof(*poly);
    gpu_packets.tail = packet;
    *previous = (old_link & 0xFF000000u) | (packet & 0x00FFFFFFu);
    setPolyFT4(poly);
    setSemiTrans(poly, flags & 1u);
    uint32 base_u = (texture >> 4) & 0xF0u;
    uint32 base_v = (texture >> 8) & 0xF0u;
    poly->p[0].xy.x = r_s16(point0);
    poly->p[0].xy.y = r_s16(point0 + 2u);
    poly->p[1].xy.x = r_s16(point1);
    poly->p[1].xy.y = r_s16(point1 + 2u);
    poly->p[2].xy.x = r_s16(point3);
    poly->p[2].xy.y = r_s16(point3 + 2u);
    poly->p[3].xy.x = r_s16(point2);
    poly->p[3].xy.y = r_s16(point2 + 2u);
    setRGB0(poly, 128, 128, 128);
    uint32 left_u = base_u + ((texture & 4u) ? v : u);
    uint32 right_u = base_u + ((texture & 4u) ? v_end : u_end);
    uint32 top_v = base_v + ((texture & 4u) ? u : v);
    uint32 bottom_v = base_v + ((texture & 4u) ? u_end : v_end);
    setUV4(poly, left_u, top_v, right_u, top_v, left_u, bottom_v, right_u, bottom_v);
    poly->p[0].attr = (uint16)(palette >> 2);
    poly->p[1].attr = (uint16)(texture >> 16);
    poly->tag = (poly->tag & 0xFF000000u) | (old_link & 0x00FFFFFFu);
    return poly->tag;
}

static uint32 ob_texture_quad_flags(uint32 texture, uint32 flags)
{
    if ((texture & 4u) != 0u)
    {
        if ((flags & 0x38u) == 0u)
            flags |= 8u;
        else if ((flags & 8u) != 0u)
            flags ^= 0x18u;
        else if ((flags & 0x10u) != 0u)
            flags ^= 0x30u;
        else
            flags ^= 0x20u;
        flags ^= 4u;
    }
    return flags;
}

uint32 ob_append_textured_glyph(uint32 descriptor, uint32 u, uint32 v, uint32 width, uint32 height, uint32 x, uint32 y, uint32 flags)
{
    FUNCTION_MARKER(0x80020450u, "SLES_008.65");
    uint32 packet = gpu_packets.cursor;
    uint32 *previous = psx_addr(gpu_packets.tail, sizeof(*previous));
    uint32 old_link = *previous;
    if ((sint32)(gpu_packets.limit - packet) < 40)
        return 1u;
    uint32 packed = r_u32(descriptor);
    uint32 palette_slot = ob_handle_slot_address(packed >> 17);
    packed = r_u32(descriptor);
    uint32 texture_slot = ob_handle_slot_address((packed >> 2) & 0x7FFFu);
    uint32 texture = r_u32(texture_slot);
    uint32 palette = r_u32(palette_slot);
    POLY_FT4 *poly = psx_addr(packet, sizeof(*poly));
    gpu_packets.cursor = packet + sizeof(*poly);
    gpu_packets.tail = packet;
    *previous = (old_link & 0xFF000000u) | (packet & 0x00FFFFFFu);
    setPolyFT4(poly);
    setSemiTrans(poly, flags & 1u);
    uint32 base_u = (texture >> 4) & 0xF0u;
    uint32 base_v = (texture >> 8) & 0xF0u;
    flags = ob_texture_quad_flags(texture, flags);
    uint32 right = x + width;
    uint32 bottom = y + height;
    uint32 left_u, right_u, top_v, bottom_v;
    if ((flags & 0x38u) == 0u)
    {
        left_u = base_u + u;
        top_v = base_v + v;
        right_u = left_u + width;
        bottom_v = top_v + height;
        setXY4(poly, x, y, right, y, x, bottom, right, bottom);
    }
    else if (flags & 8u)
    {
        left_u = base_u + v;
        top_v = base_v + u;
        right_u = left_u + height;
        bottom_v = top_v + width;
        setXY4(poly, right, y, right, bottom, x, y, x, bottom);
    }
    else if (flags & 0x10u)
    {
        left_u = base_u + u;
        top_v = base_v + v;
        right_u = left_u + width;
        bottom_v = top_v + height;
        setXY4(poly, right, bottom, x, bottom, right, y, x, y);
    }
    else
    {
        left_u = base_u + v;
        top_v = base_v + u;
        right_u = left_u + height;
        bottom_v = top_v + width;
        setXY4(poly, x, bottom, x, y, right, bottom, right, y);
    }
    setRGB0(poly, 128, 128, 128);
    if (flags & 2u)
    {
        uint32 swap = left_u;
        left_u = right_u;
        right_u = swap;
    }
    if (flags & 4u)
    {
        uint32 swap = top_v;
        top_v = bottom_v;
        bottom_v = swap;
    }
    setUV4(poly, left_u, top_v, right_u, top_v, left_u, bottom_v, right_u, bottom_v);
    poly->p[0].attr = (uint16)(palette >> 2);
    poly->p[1].attr = (uint16)(texture >> 16);
    poly->tag = (poly->tag & 0xFF000000u) | (old_link & 0x00FFFFFFu);
    return poly->tag;
}

void ob_append_text_glyphs(const char *string, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80013908u, "SLES_008.65");
    uint32 character;
    while ((character = (uint8)*string) != 0u)
    {
        if (((character - 97u) & 255u) < 26u)
            character = (character - 32u) & 255u;
        if (character == 32u)
            x += 9u;
        else
        {
            uint32 index = 0u;
            uint32 entry;
            while ((entry = glyph_keys[index]) != 0u && entry != character)
            {
                ++index;
            }
            if (entry != 0u)
            {
                uint32 column = (index % 7u) * 9u;
                uint32 row = (index / 7u) * 9u;
                ob_append_textured_glyph(0x8006664Cu,column+1u,row+1u,8u,8u,x,y,0u);
                x += 9u;
            }
        }
        ++string;
    }
}

uint32 ob_append_textured_rectangle(uint32 descriptor, uint32 u, uint32 v, uint32 texture_width, uint32 texture_height, uint32 x, uint32 y, uint32 screen_width, uint32 screen_height, uint32 flags)
{
    FUNCTION_MARKER(0x80020FD4u, "SLES_008.65");
    uint32 packet = gpu_packets.cursor;
    uint32 *previous = psx_addr(gpu_packets.tail, sizeof(*previous));
    uint32 old_link = *previous;
    if ((sint32)(gpu_packets.limit - packet) < 40)
        return 1u;
    uint32 packed = r_u32(descriptor);
    uint32 palette_slot = ob_handle_slot_address(packed >> 17);
    packed = r_u32(descriptor);
    uint32 texture_slot = ob_handle_slot_address((packed >> 2) & 0x7FFFu);
    uint32 texture = r_u32(texture_slot);
    uint32 palette = r_u32(palette_slot);
    POLY_FT4 *poly = psx_addr(packet, sizeof(*poly));
    gpu_packets.cursor = packet + sizeof(*poly);
    gpu_packets.tail = packet;
    *previous = (old_link & 0xFF000000u) | (packet & 0x00FFFFFFu);
    setPolyFT4(poly);
    setSemiTrans(poly, flags & 1u);
    uint32 base_u = (texture >> 4) & 0xF0u;
    uint32 base_v = (texture >> 8) & 0xF0u;
    flags = ob_texture_quad_flags(texture, flags);
    uint32 right = x + screen_width;
    uint32 bottom = y + screen_height;
    uint32 left_u, right_u, top_v, bottom_v;
    if ((flags & 0x38u) == 0u)
    {
        left_u = base_u + u;
        top_v = base_v + v;
        right_u = left_u + texture_width;
        bottom_v = top_v + texture_height;
        setXY4(poly, x, y, right, y, x, bottom, right, bottom);
    }
    else if (flags & 8u)
    {
        left_u = base_u + v;
        top_v = base_v + u;
        right_u = left_u + texture_height;
        bottom_v = top_v + texture_width;
        setXY4(poly, right, y, right, bottom, x, y, x, bottom);
    }
    else if (flags & 0x10u)
    {
        left_u = base_u + u;
        top_v = base_v + v;
        right_u = left_u + texture_width;
        bottom_v = top_v + texture_height;
        setXY4(poly, right, bottom, x, bottom, right, y, x, y);
    }
    else
    {
        left_u = base_u + v;
        top_v = base_v + u;
        right_u = left_u + texture_height;
        bottom_v = top_v + texture_width;
        setXY4(poly, x, bottom, x, y, right, bottom, right, y);
    }
    setRGB0(poly, 128, 128, 128);
    if (flags & 2u)
    {
        uint32 swap = left_u;
        left_u = right_u;
        right_u = swap;
    }
    if (flags & 4u)
    {
        uint32 swap = top_v;
        top_v = bottom_v;
        bottom_v = swap;
    }
    setUV4(poly, left_u, top_v, right_u, top_v, left_u, bottom_v, right_u, bottom_v);
    poly->p[0].attr = (uint16)(palette >> 2);
    poly->p[1].attr = (uint16)(texture >> 16);
    poly->tag = (poly->tag & 0xFF000000u) | (old_link & 0x00FFFFFFu);
    return poly->tag;
}

uint32 ob_append_colored_texture_quad(uint32 descriptor, uint32 u, uint32 v, uint32 width, uint32 height, uint32 x, uint32 y, uint32 flags, uint32 red, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x80020864u, "SLES_008.65");
    uint32 packet = gpu_packets.cursor;
    uint32 *previous = psx_addr(gpu_packets.tail, sizeof(*previous));
    uint32 old_link = *previous;
    if ((sint32)(gpu_packets.limit - packet) < 40)
        return 1u;
    uint32 packed = r_u32(descriptor);
    uint32 palette_slot = ob_handle_slot_address(packed >> 17);
    packed = r_u32(descriptor);
    uint32 texture_slot = ob_handle_slot_address((packed >> 2) & 0x7FFFu);
    uint32 texture = r_u32(texture_slot);
    uint32 palette = r_u32(palette_slot);
    POLY_FT4 *poly = psx_addr(packet, sizeof(*poly));
    gpu_packets.cursor = packet + sizeof(*poly);
    gpu_packets.tail = packet;
    *previous = (old_link & 0xFF000000u) | (packet & 0x00FFFFFFu);
    setPolyFT4(poly);
    setSemiTrans(poly, flags & 1u);
    uint32 base_u = (texture >> 4) & 0xF0u;
    uint32 base_v = (texture >> 8) & 0xF0u;
    uint32 left_u = base_u + u;
    uint32 top_v = base_v + v;
    uint32 right_u = left_u + width;
    uint32 bottom_v = top_v + height;
    uint32 right = x + width;
    uint32 bottom = y + height;
    setRGB0(poly, red, green, blue);
    setXY4(poly, x, y, right, y, x, bottom, right, bottom);
    setUV4(poly, left_u, top_v, right_u, top_v, left_u, bottom_v, right_u, bottom_v);
    poly->p[0].attr = (uint16)(palette >> 2);
    poly->p[1].attr = (uint16)(texture >> 16);
    poly->tag = (poly->tag & 0xFF000000u) | (old_link & 0x00FFFFFFu);
    return poly->tag;
}

uint32 ob_append_colored_texture_scaled(uint32 descriptor, uint32 u, uint32 v, uint32 width,
    uint32 height, uint32 x, uint32 y, uint32 scaled_width, uint32 scaled_height,
    uint32 flags, uint32 red, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x8002140Cu, "SLES_008.65");
    return ob_append_colored_texture_quad(descriptor, u, v, width, height, x, y,
        flags, red, green, blue);
}

void append_colored_text(uint32 text, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 flags)
{
    FUNCTION_MARKER(0x80013A6C, "SLES_008.65");
    uint32 character = r_u8(text);
    while (character)
    {
        if (((character - 97) & 0xFF) < 26) character -= 32;
        character &= 0xFF;
        if (character == 32) x += 9;
        else
        {
            uint32 index = 0;
            uint32 entry = glyph_keys[0];
            while (entry != character)
            {
                entry = glyph_keys[++index];
                if (!entry) break;
            }
            if (glyph_keys[index])
            {
                uint32 u = index % 7 * 9;
                uint32 v = index / 7 * 9;
                ob_append_colored_texture_quad(0x8006664C, u + 1, v + 1, 8, 8, x, y, flags, red, green, blue);
                x += 9;
            }
        }
        character = r_u8(++text);
    }
}
