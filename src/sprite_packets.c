#include "hd.h"
#include "sprite_packets.h"
#include "session.h"
#include "fixed_angles.h"
#include "heap_blocks.h"
#include "xport.h"
#include "frame.h"
#include "native_runtime.h"
#include "native_heap.h"
#include "archive_files.h"

uint8 show_fps, show_debug_info;
static const char glyph_keys[] = "*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ";

uint32 append_fade_quad(uint32 intensity)
{
    FUNCTION_MARKER(0x80016C20, "SLES_008.65");
    uint8 *packet = gpu_packets.cursor;
    if ((sint32)(gpu_packets.limit - packet) < 12)
        return 1;
    uint32 *previous = gpu_packets.tail;
    uint32 old_link = *previous;
    POLY_F4 *poly = (POLY_F4 *)packet;
    gpu_packets.cursor = packet + sizeof(*poly);
    gpu_packets.tail = (uint32 *)packet;
    *previous = old_link & 0xFF000000 | gpu_packet_link((uintptr)packet);
    setPolyF4(poly);
    setSemiTrans(poly, 1);
    hd_anchor(packet, 2);
    setRGB0(poly, intensity, intensity, intensity);
    setXY4(poly, 0, 0, 384, 0, 0, 256, 384, 256);
    poly->tag = poly->tag & 0xFF000000 | old_link & 0x00FFFFFF;
    return poly->tag;
}

uint32 append_draw_mode(uint32 blend)
{
    FUNCTION_MARKER(0x8002192C, "SLES_008.65");
    PSX_RECT window = {0, 0, 256, 256};
    uint8 *packet = gpu_packets.cursor;
    if ((sint32)(gpu_packets.limit - packet) < 12)
        return 1;
    uint32 *previous = gpu_packets.tail;
    uint32 old_link = *previous;
    DR_MODE *mode = (DR_MODE *)packet;
    gpu_packets.cursor = packet + sizeof(*mode);
    uint32 graph = GetGraphType();
    if (graph == 1 || graph == 2)
    {
        setlen(mode, 2);
        mode->code[0] = 0xE1001000 | (blend & 3) << 7;
        mode->code[1] = psx_texture_window(&window);
    }
    else
    {
        SetDrawMode(mode, 1, 0, getTPage(0, blend, 0, 0), &window);
    }
    gpu_packets.tail = (uint32 *)packet;
    *previous = *previous & 0xFF000000 | gpu_packet_link((uintptr)packet);
    mode->tag = mode->tag & 0xFF000000 | old_link & 0x00FFFFFF;
    return mode->tag;
}

uint32 append_solid_quad(uint32 x, uint32 y, uint32 width, uint32 height, uint32 red, uint32 green, uint32 blue, uint32 flags)
{
    FUNCTION_MARKER(0x80020A70, "SLES_008.65");
    uint8 *packet = gpu_packets.cursor;
    uint32 *previous = gpu_packets.tail;
    uint32 old_link = *previous;
    if ((sint32)(gpu_packets.limit - packet) < 24)
        return 1;
    POLY_F4 *poly = (POLY_F4 *)packet;
    gpu_packets.cursor = packet + sizeof(*poly);
    gpu_packets.tail = (uint32 *)packet;
    *previous = old_link & 0xFF000000 | gpu_packet_link((uintptr)packet);
    if (!x && width == display_width)
        hd_anchor(packet, 2);
    setPolyF4(poly);
    setSemiTrans(poly, flags & 1u);
    uint32 right = x + width;
    uint32 bottom = y + height;
    setXY4(poly, x, y, right, y, x, bottom, right, bottom);
    setRGB0(poly, red, green, blue);
    poly->tag = poly->tag & 0xFF000000 | old_link & 0x00FFFFFF;
    return poly->tag;
}

uint32 append_textured_vertices(uint32 descriptor, uint32 u, uint32 v, uint32 u_end, uint32 v_end, const XY corners[4], uint32 flags)
{
    FUNCTION_MARKER(0x80020D64, "SLES_008.65");
    uint8 *packet = gpu_packets.cursor;
    uint32 *previous = gpu_packets.tail;
    uint32 old_link = *previous;
    if ((sint32)(gpu_packets.limit - packet) < 40)
        return 1;
    uint32 packed = resource_slot(descriptor)->tag;
    RESOURCE_SLOT *palette_slot = texture_resource_slot(packed >> 17);
    packed = resource_slot(descriptor)->tag;
    RESOURCE_SLOT *texture_slot = texture_resource_slot(packed >> 2 & 0x7FFF);
    uint32 texture = texture_slot->tag;
    uint32 palette = palette_slot->tag;
    POLY_FT4 *poly = (POLY_FT4 *)packet;
    gpu_packets.cursor = packet + sizeof(*poly);
    gpu_packets.tail = (uint32 *)packet;
    *previous = old_link & 0xFF000000 | gpu_packet_link((uintptr)packet);
    setPolyFT4(poly);
    setSemiTrans(poly, flags & 1u);
    uint32 base_u = texture >> 4 & 0xF0;
    uint32 base_v = texture >> 8 & 0xF0;
    for (uint32 i = 0; i < 4; ++i)
    {
        poly->p[i].xy = corners[i];
    }
    setRGB0(poly, 128, 128, 128);
    uint32 left_u = base_u + ((texture & 4) ? v : u);
    uint32 right_u = base_u + ((texture & 4) ? v_end : u_end);
    uint32 top_v = base_v + ((texture & 4) ? u : v);
    uint32 bottom_v = base_v + ((texture & 4) ? u_end : v_end);
    setUV4(poly, left_u, top_v, right_u, top_v, left_u, bottom_v, right_u, bottom_v);
    poly->p[0].attr = (uint16)(palette >> 2);
    poly->p[1].attr = (uint16)(texture >> 16);
    poly->tag = poly->tag & 0xFF000000 | old_link & 0x00FFFFFF;
    return poly->tag;
}

static uint32 texture_quad_flags(uint32 texture, uint32 flags)
{
    if ((texture & 4) != 0)
    {
        if ((flags & 0x38) == 0)
            flags |= 8;
        else if ((flags & 8) != 0)
            flags ^= 0x18;
        else if ((flags & 0x10) != 0)
            flags ^= 0x30;
        else
            flags ^= 0x20;
        flags ^= 4;
    }
    return flags;
}

uint32 append_textured_glyph(uint32 descriptor, uint32 u, uint32 v, uint32 width, uint32 height, uint32 x, uint32 y, uint32 flags)
{
    FUNCTION_MARKER(0x80020450, "SLES_008.65");
    uint8 *packet = gpu_packets.cursor;
    uint32 *previous = gpu_packets.tail;
    uint32 old_link = *previous;
    if ((sint32)(gpu_packets.limit - packet) < 40)
        return 1;
    uint32 packed = resource_slot(descriptor)->tag;
    RESOURCE_SLOT *palette_slot = texture_resource_slot(packed >> 17);
    packed = resource_slot(descriptor)->tag;
    RESOURCE_SLOT *texture_slot = texture_resource_slot(packed >> 2 & 0x7FFF);
    uint32 texture = texture_slot->tag;
    uint32 palette = palette_slot->tag;
    POLY_FT4 *poly = (POLY_FT4 *)packet;
    gpu_packets.cursor = packet + sizeof(*poly);
    gpu_packets.tail = (uint32 *)packet;
    *previous = old_link & 0xFF000000 | gpu_packet_link((uintptr)packet);
    setPolyFT4(poly);
    setSemiTrans(poly, flags & 1u);
    uint32 base_u = texture >> 4 & 0xF0;
    uint32 base_v = texture >> 8 & 0xF0;
    flags = texture_quad_flags(texture, flags);
    uint32 right = x + width;
    uint32 bottom = y + height;
    uint32 left_u, right_u, top_v, bottom_v;
    if ((flags & 0x38) == 0)
    {
        left_u = base_u + u;
        top_v = base_v + v;
        right_u = left_u + width;
        bottom_v = top_v + height;
        setXY4(poly, x, y, right, y, x, bottom, right, bottom);
    }
    else if (flags & 8)
    {
        left_u = base_u + v;
        top_v = base_v + u;
        right_u = left_u + height;
        bottom_v = top_v + width;
        setXY4(poly, right, y, right, bottom, x, y, x, bottom);
    }
    else if (flags & 0x10)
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
    if (flags & 2)
    {
        uint32 swap = left_u;
        left_u = right_u;
        right_u = swap;
    }
    if (flags & 4)
    {
        uint32 swap = top_v;
        top_v = bottom_v;
        bottom_v = swap;
    }
    setUV4(poly, left_u, top_v, right_u, top_v, left_u, bottom_v, right_u, bottom_v);
    poly->p[0].attr = (uint16)(palette >> 2);
    poly->p[1].attr = (uint16)(texture >> 16);
    poly->tag = poly->tag & 0xFF000000 | old_link & 0x00FFFFFF;
    return poly->tag;
}

void append_text_glyphs(const char *string, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80013908, "SLES_008.65");
    uint32 character;
    while ((character = (uint8)*string) != 0u)
    {
        if ((character - 97 & 255) < 26)
            character = character - 32 & 255;
        if (character == 32)
            x += 9;
        else
        {
            uint32 index = 0;
            uint32 entry;
            while ((entry = glyph_keys[index]) != 0u && entry != character)
            {
                ++index;
            }
            if (entry != 0)
            {
                append_textured_glyph(387, index % 7 * 9 + 1, index / 7 * 9 + 1, 8, 8, x, y, 0);
                x += 9;
            }
        }
        ++string;
    }
}

uint32 append_textured_rectangle(uint32 descriptor, uint32 u, uint32 v, uint32 texture_width, uint32 texture_height, uint32 x, uint32 y, uint32 screen_width, uint32 screen_height, uint32 flags)
{
    FUNCTION_MARKER(0x80020FD4, "SLES_008.65");
    uint8 *packet = gpu_packets.cursor;
    uint32 *previous = gpu_packets.tail;
    uint32 old_link = *previous;
    if ((sint32)(gpu_packets.limit - packet) < 40)
        return 1;
    uint32 packed = resource_slot(descriptor)->tag;
    RESOURCE_SLOT *palette_slot = texture_resource_slot(packed >> 17);
    packed = resource_slot(descriptor)->tag;
    RESOURCE_SLOT *texture_slot = texture_resource_slot(packed >> 2 & 0x7FFF);
    uint32 texture = texture_slot->tag;
    uint32 palette = palette_slot->tag;
    POLY_FT4 *poly = (POLY_FT4 *)packet;
    gpu_packets.cursor = packet + sizeof(*poly);
    gpu_packets.tail = (uint32 *)packet;
    *previous = old_link & 0xFF000000 | gpu_packet_link((uintptr)packet);
    setPolyFT4(poly);
    setSemiTrans(poly, flags & 1u);
    uint32 base_u = texture >> 4 & 0xF0;
    uint32 base_v = texture >> 8 & 0xF0;
    flags = texture_quad_flags(texture, flags);
    uint32 right = x + screen_width;
    uint32 bottom = y + screen_height;
    uint32 left_u, right_u, top_v, bottom_v;
    if ((flags & 0x38) == 0)
    {
        left_u = base_u + u;
        top_v = base_v + v;
        right_u = left_u + texture_width;
        bottom_v = top_v + texture_height;
        setXY4(poly, x, y, right, y, x, bottom, right, bottom);
    }
    else if (flags & 8)
    {
        left_u = base_u + v;
        top_v = base_v + u;
        right_u = left_u + texture_height;
        bottom_v = top_v + texture_width;
        setXY4(poly, right, y, right, bottom, x, y, x, bottom);
    }
    else if (flags & 0x10)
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
    if (flags & 2)
    {
        uint32 swap = left_u;
        left_u = right_u;
        right_u = swap;
    }
    if (flags & 4)
    {
        uint32 swap = top_v;
        top_v = bottom_v;
        bottom_v = swap;
    }
    setUV4(poly, left_u, top_v, right_u, top_v, left_u, bottom_v, right_u, bottom_v);
    poly->p[0].attr = (uint16)(palette >> 2);
    poly->p[1].attr = (uint16)(texture >> 16);
    poly->tag = poly->tag & 0xFF000000 | old_link & 0x00FFFFFF;
    return poly->tag;
}

uint32 append_colored_texture_quad(uint32 descriptor, uint32 u, uint32 v, uint32 width, uint32 height, uint32 x, uint32 y, uint32 flags, uint32 red, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x80020864, "SLES_008.65");
    uint8 *packet = gpu_packets.cursor;
    uint32 *previous = gpu_packets.tail;
    uint32 old_link = *previous;
    if ((sint32)(gpu_packets.limit - packet) < 40)
        return 1;
    uint32 packed = resource_slot(descriptor)->tag;
    RESOURCE_SLOT *palette_slot = texture_resource_slot(packed >> 17);
    packed = resource_slot(descriptor)->tag;
    RESOURCE_SLOT *texture_slot = texture_resource_slot(packed >> 2 & 0x7FFF);
    uint32 texture = texture_slot->tag;
    uint32 palette = palette_slot->tag;
    POLY_FT4 *poly = (POLY_FT4 *)packet;
    gpu_packets.cursor = packet + sizeof(*poly);
    gpu_packets.tail = (uint32 *)packet;
    *previous = old_link & 0xFF000000 | gpu_packet_link((uintptr)packet);
    setPolyFT4(poly);
    setSemiTrans(poly, flags & 1u);
    uint32 left_u = (texture >> 4 & 0xF0) + u;
    uint32 top_v = (texture >> 8 & 0xF0) + v;
    uint32 right_u = left_u + width;
    uint32 bottom_v = top_v + height;
    uint32 right = x + width;
    uint32 bottom = y + height;
    setRGB0(poly, red, green, blue);
    setXY4(poly, x, y, right, y, x, bottom, right, bottom);
    setUV4(poly, left_u, top_v, right_u, top_v, left_u, bottom_v, right_u, bottom_v);
    poly->p[0].attr = (uint16)(palette >> 2);
    poly->p[1].attr = (uint16)(texture >> 16);
    poly->tag = poly->tag & 0xFF000000 | old_link & 0x00FFFFFF;
    return poly->tag;
}

uint32 append_colored_texture_scaled(uint32 descriptor, uint32 u, uint32 v, uint32 width, uint32 height, uint32 x, uint32 y, uint32 scaled_width, uint32 scaled_height, uint32 flags, uint32 red, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x8002140C, "SLES_008.65");
    return append_colored_texture_quad(descriptor, u, v, width, height, x, y, flags, red, green, blue);
}

void append_colored_text(const char *text, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 flags)
{
    FUNCTION_MARKER(0x80013A6C, "SLES_008.65");
    uint32 character = (uint8)*text;
    while (character)
    {
        if ((character - 97 & 0xFF) < 26)
            character -= 32;
        character &= 0xFF;
        if (character == 32)
            x += 9;
        else
        {
            uint32 index = 0;
            uint32 entry = glyph_keys[0];
            while (entry != character)
            {
                entry = glyph_keys[++index];
                if (!entry)
                    break;
            }
            if (glyph_keys[index])
            {
                append_colored_texture_quad(387, index % 7 * 9 + 1, index / 7 * 9 + 1, 8, 8, x, y, flags, red, green, blue);
                x += 9;
            }
        }
        character = (uint8) * ++text;
    }
}

static uint32 append_gradient_packet(uint32 intensity, uint8 *end)
{
    FUNCTION_MARKER(0x80016D2C, "SLES_008.65");
    uint8 *packet = gpu_packets.cursor;
    if ((sint32)(end - packet) < 12)
        return 1;
    uint32 *previous = gpu_packets.tail;
    uint32 old_tag = *previous;
    POLY_G4 *poly = (POLY_G4 *)packet;
    gpu_packets.cursor = packet + sizeof(*poly);
    gpu_packets.tail = (uint32 *)packet;
    *previous = old_tag & 0xFF000000 | gpu_packet_link((uintptr)packet);
    setPolyG4(poly);
    setSemiTrans(poly, 1);
    hd_anchor(packet, 2);
    setRGB0(poly, intensity, intensity, intensity);
    setRGB1(poly, intensity, intensity, intensity);
    setRGB2(poly, 0, 0, 0);
    setRGB3(poly, 0, 0, 0);
    poly->p[0].xy = (XY){.x = 0, .y = 0};
    poly->p[1].xy = (XY){.x = 384, .y = 0};
    poly->p[2].xy = (XY){.x = 0, .y = 256};
    poly->p[3].xy = (XY){.x = 384, .y = 256};
    poly->tag = poly->tag & 0xFF000000 | old_tag & 0xFFFFFF;
    return poly->tag;
}

uint32 append_screen_gradient(uint32 intensity)
{
    FUNCTION_MARKER(0x80016D24, "SLES_008.65");
    return append_gradient_packet(intensity, gpu_packets.limit);
}

typedef struct
{
    uint16 turn;
    sint16 amplitude;
} BEAM_STEP;

static const BEAM_STEP beam_patterns[8][12] = {
    {{61734, 286}, {63184, 440}, {5500, 286},  {2485, 308},  {65471, 265}, {60422, 376}, {62798, 368}, {5940, 440},  {3264, 487},  {1102, 547},  {0, 278},     {0, 346}    },
    {{59821, 464}, {242, 296},   {1311, 421},  {5302, 447},  {3219, 385},  {0, 355},     {64174, 279}, {61852, 434}, {64502, 316}, {5888, 204},  {62004, 477}, {2918, 296} },
    {{4288, 494},  {4750, 205},  {63308, 494}, {62377, 426}, {59925, 573}, {63313, 217}, {64821, 557}, {887, 241},   {857, 296},   {65485, 288}, {65253, 355}, {4583, 363} },
    {{599, 393},   {59922, 295}, {274, 532},   {64427, 402}, {3359, 330},  {63604, 321}, {64109, 357}, {4757, 236},  {1857, 397},  {2166, 550},  {5379, 326},  {2225, 652} },
    {{4363, 311},  {2139, 435},  {61342, 258}, {61054, 455}, {3074, 234},  {61111, 264}, {3721, 237},  {775, 405},   {61819, 496}, {62464, 311}, {3136, 455},  {4851, 492} },
    {{4802, 306},  {60954, 313}, {63212, 488}, {1877, 362},  {63659, 313}, {3563, 187},  {65245, 214}, {62411, 474}, {1401, 488},  {65256, 425}, {3000, 290},  {65289, 336}},
    {{288, 378},   {63658, 222}, {3434, 420},  {64874, 416}, {61389, 506}, {630, 430},   {971, 392},   {3461, 236},  {63104, 270}, {2261, 274},  {803, 315},   {63159, 326}},
    {{6287, 340},  {1310, 315},  {60994, 260}, {59831, 510}, {65474, 301}, {1802, 295},  {651, 295},   {804, 336},   {62279, 385}, {0, 364},     {0, 475},     {4117, 465} },
};

static uint32 beam_pattern, beam_counter;

void reset_beam_pattern(void)
{
    beam_pattern = 0;
    beam_counter = 0;
}

uint32 append_segmented_beam(uint32 x1, uint32 y1, uint32 x2, uint32 y2, uint32 width, uint32 red, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x800AF0EC, "GAME.BIN");
    PSX_RECT window = {0, 0, 256, 256};
    uint32 jitter_mask = 7;
    uint32 jitter_center = 3;
    if ((sint32)beam_counter++ >= 5)
    {
        beam_pattern = (continuous_random15() >> 2) % 8;
        beam_counter = 0;
    }
    uint8 *mode_packet = gpu_packets.cursor;
    if (gpu_packets.limit - mode_packet < (sint32)(sizeof(DR_MODE) + 24 * sizeof(POLY_G4)))
        return 1;
    uint32 *previous = gpu_packets.tail;
    uint32 old_tag = *previous;
    DR_MODE *mode = (DR_MODE *)mode_packet;
    gpu_packets.cursor = mode_packet + sizeof(*mode);
    SetDrawMode(mode, 1, 0, (uint16)GetTPage(0, 1, 0, 0), &window);
    POLY_G4 *polygons = (POLY_G4 *)gpu_packets.cursor;
    gpu_packets.tail = (uint32 *)mode_packet;
    *previous = *previous & 0xFF000000 | gpu_packet_link((uintptr)mode_packet);
    for (uint32 index = 0; index < 24; ++index)
    {
        POLY_G4 *poly = &polygons[index];
        setPolyG4(poly);
        setSemiTrans(poly, 1);
        setRGB0(poly, 0, 0, 0);
        setRGB1(poly, 0, 0, 0);
        setRGB2(poly, red, green, blue);
        setRGB3(poly, red, green, blue);
    }
    uint32 dx = x2 - x1;
    uint32 dy = y2 - y1;
    uint32 angle = angle_atan2(dx, dy);
    uint32 perpendicular = (((angle + 0x4000 & 65535) + 8) >> 4) * 2;
    sint32 offset_x = (sint32)(width * (uint32)angle_sine_q14[ANGLE_QUARTER_SAMPLES + perpendicular / 2]) / 16384;
    sint32 offset_y = (sint32)(width * (uint32)angle_sine_q14[perpendicular / 2]) / 16384;
    polygons[0].p[2].xy = (XY){.x = (sint16)x1, .y = (sint16)y1};
    uint32 length = estimate_sqrt(dx * dx + dy * dy);
    if ((sint32)length < 48)
    {
        jitter_mask = 3;
        jitter_center = 1;
    }
    for (uint32 step = 0; step < 11; ++step)
    {
        POLY_G4 *packet = &polygons[step];
        const BEAM_STEP *bend = &beam_patterns[beam_pattern][step];
        angle += bend->turn;
        uint32 sample = ((angle & 65535) + 8) >> 4;
        sint32 delta_x = (sint32)((uint32)bend->amplitude * (uint32)angle_sine_q14[ANGLE_QUARTER_SAMPLES + sample] * length) / 0x4000000;
        sint32 delta_y = (sint32)((uint32)bend->amplitude * (uint32)angle_sine_q14[sample] * length) / 0x4000000;
        XY start = packet->p[2].xy;
        uint32 center_x = (uint16)(start.x + delta_x);
        uint32 center_y = (uint16)(start.y + delta_y);
        center_x += (continuous_random15() >> 4 & jitter_mask) - jitter_center;
        center_y += (continuous_random15() >> 4 & jitter_mask) - jitter_center;
        packet->p[0].xy = (XY){.x = (sint16)(start.x + offset_x), .y = (sint16)(start.y + offset_y)};
        packet->p[3].xy = (XY){.x = (sint16)center_x, .y = (sint16)center_y};
        packet->p[1].xy = (XY){.x = (sint16)(center_x + offset_x), .y = (sint16)(center_y + offset_y)};
        polygons[step + 1].p[2].xy = packet->p[3].xy;
    }
    XY start = polygons[11].p[2].xy;
    XY end = {.x = (sint16)x2, .y = (sint16)y2};
    polygons[11].p[0].xy = (XY){.x = (sint16)(start.x + offset_x), .y = (sint16)(start.y + offset_y)};
    polygons[11].p[1].xy = polygons[11].p[3].xy = end;
    for (uint32 step = 0; step < 12; ++step)
    {
        POLY_G4 *opposite = &polygons[12 + step];
        for (uint32 point = 0; point < 2; ++point)
        {
            XY center = polygons[step].p[2 + point].xy;
            opposite->p[point].xy = (XY){.x = (sint16)(center.x - offset_x), .y = (sint16)(center.y - offset_y)};
            opposite->p[2 + point].xy = center;
        }
    }
    polygons[23].p[1].xy = polygons[23].p[3].xy = end;
    polygons[0].p[0].xy = polygons[12].p[0].xy = polygons[0].p[2].xy;
    previous = &mode->tag;
    for (uint32 index = 0; index < 24; ++index)
    {
        uint8 *tail = gpu_packets.cursor;
        gpu_packets.cursor = tail + sizeof(POLY_G4);
        gpu_packets.tail = (uint32 *)tail;
        *previous = *previous & 0xFF000000 | gpu_packet_link((uintptr)tail);
        previous = &polygons[index].tag;
    }
    uint32 result = old_tag & 0xFFFFFF;
    *previous = *previous & 0xFF000000 | result;
    return result;
}
