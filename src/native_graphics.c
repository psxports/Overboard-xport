#include "native_graphics.h"
#include "native_runtime.h"
#include "psx.h"

static sint16 vram_width;
static sint16 vram_height;

static void graphics_arguments(uint32 target, uint32 count, uint32 required)
{
    if (count != required) ob_native_missing(target, required, count);
}

uint32 ob_native_reset_graph(uint32 mode)
{
    uint32 result = (uint32)ResetGraph((sint32)mode);
    if (result != UINT32_MAX && ((mode & 7u) == 0u || (mode & 7u) == 3u))
    {
        uint32 graph_type = (uint32)GetGraphType();
        static const sint16 heights[] = {512, 1024, 1024, 512, 1024};
        if (graph_type >= 5u) ob_native_missing(0x8005C064u, 4u, graph_type);
        vram_width = 1024;
        vram_height = heights[graph_type];
    }
    return result;
}

static uint32 native_environment_clip(uint32 command, sint16 x, sint16 y)
{
    sint32 width_limit = vram_width - 1;
    sint32 height_limit = vram_height - 1;
    sint32 clipped_x = x < 0 ? 0 : (x > width_limit ? width_limit : x);
    sint32 clipped_y = y < 0 ? 0 : (y > height_limit ? height_limit : y);
    /* TODO Support alternate GPU draw area encoding if reached */
    if ((uint32)GetGraphType() == 1u || (uint32)GetGraphType() == 2u)
        ob_native_missing(0x8005D3F0u, 0u, (uint32)GetGraphType());
    return command | ((uint32)clipped_x & 0x3FFu) | (((uint32)clipped_y & 0x3FFu) << 10);
}

sint32 ob_native_graphics_call(uint32 target, uint32 count, const uint32 *args, uint32 *result)
{
    switch (target)
    {
    case 0x8005F888u:
    {
        graphics_arguments(target, count, 4u);
        xport_gte_write_data(0u, r_u32(args[0]));
        xport_gte_write_data(1u, r_u32(args[0] + 4u));
        xport_gte_execute(0x180001u);
        w_u32(args[1], xport_gte_read_data(14u));
        w_u32(args[2], xport_gte_read_data(8u));
        PsxGteSnapshot snapshot;
        psx_gte_snapshot(&snapshot);
        sint32 depth = (sint32)xport_gte_read_data(19u);
        w_u32(args[3], (uint32)snapshot.flag);
        *result = (uint32)(depth >> 2);
        return 1;
    }
    case 0x8005F59Cu:
        graphics_arguments(target, count, 3u);
        /* NormalColorCol loads one packed normal and one color before NCCS */
        xport_gte_write_data(0u, r_u32(args[0]));
        xport_gte_write_data(1u, r_u32(args[0] + 4u));
        xport_gte_write_data(6u, r_u32(args[1]));
        xport_gte_execute(0x108041Bu);
        w_u32(args[2], xport_gte_read_data(22u));
        *result = 0u;
        return 1;
    case 0x8005F398u:
    {
        uint32 index;
        graphics_arguments(target, count, 1u);
        /* Original SetRotMatrix writes exactly five packed control words */
        for (index = 0u; index < 5u; ++index)
            xport_gte_write_control(index, r_u32(args[0] + 4u * index));
        *result = 0u;
        return 1;
    }
    case 0x8005F428u:
    {
        MATRIX translation;
        graphics_arguments(target, count, 1u);
        translation.t[0] = r_s32(args[0] + 20u);
        translation.t[1] = r_s32(args[0] + 24u);
        translation.t[2] = r_s32(args[0] + 28u);
        SetTransMatrix(&translation);
        *result = 0u;
        return 1;
    }
    case 0x8005F750u:
        graphics_arguments(target, count, 2u);
        /* Original Square0 reads and writes exactly three vector words */
        Square0((VECTOR *)psx_addr(args[0], 12u), (VECTOR *)psx_addr(args[1], 12u));
        *result = args[1];
        return 1;
    case 0x8005EF68u:
        graphics_arguments(target, count, 1u);
        *result = SquareRoot0((sint32)args[0]);
        return 1;
    case 0x8005BA48u:
        graphics_arguments(target, count, 2u);
        SetSemiTrans(psx_addr(args[0], 8u), (sint32)args[1]);
        *result = r_u8(args[0] + 7u);
        return 1;
    case 0x8005BAE8u:
        graphics_arguments(target, count, 1u);
        SetPolyF4(psx_addr(args[0], 24u));
        *result = 0x28u;
        return 1;
    case 0x8005B994u:
        graphics_arguments(target, count, 2u);
        AddPrim(psx_addr(args[0], 4u), psx_addr(args[1], 4u));
        *result = r_u32(args[0]);
        return 1;
    case 0x8005C954u:
        graphics_arguments(target, count, 2u);
        if ((sint32)args[1] <= 0 || args[1] > 0x80000u) ob_native_missing(target, 1u, args[1]);
        ClearOTag((uint32 *)psx_addr(args[0], (size_t)args[1] * 4u), (sint32)args[1]);
        *result = args[0] + (args[1] - 1u) * 4u;
        return 1;
    case 0x8005C064u:
        graphics_arguments(target, count, 1u);
        *result = ob_native_reset_graph(args[0]);
        return 1;
    case 0x8005C504u:
        graphics_arguments(target, count, 1u);
        *result = (uint32)DrawSync((sint32)args[0]);
        return 1;
    case 0x80059CA8u:
        graphics_arguments(target, count, 1u);
        *result = (uint32)VSync((sint32)args[0]);
        return 1;
    case 0x8005CB04u:
        graphics_arguments(target, count, 1u);
        DrawOTag((uint32 *)psx_addr(args[0], 4u));
        *result = 0u;
        return 1;
    case 0x8005C468u:
        graphics_arguments(target, count, 1u);
        SetDispMask((sint32)args[0]);
        *result = 0u;
        return 1;
    case 0x8005C7C8u:
    {
        PSX_RECT *rectangle;
        uint32 bytes;
        graphics_arguments(target, count, 2u);
        rectangle = (PSX_RECT *)psx_addr(args[0], sizeof(PSX_RECT));
        if (rectangle->w < 0 || rectangle->h < 0)
            ob_native_missing(target, 0u, (uint32)rectangle->w);
        bytes = (uint32)rectangle->w * (uint32)rectangle->h * 2u;
        *result = (uint32)LoadImagePSX(rectangle, (uint32 *)psx_addr(args[1], bytes));
        return 1;
    }
    case 0x8005BAFCu:
        graphics_arguments(target, count, 1u);
        SetPolyFT4(psx_addr(args[0], 8u));
        *result = 0x2Cu;
        return 1;
    case 0x8005BB10u:
        graphics_arguments(target, count, 1u);
        SetPolyG4(psx_addr(args[0], 8u));
        *result = 0x38u;
        return 1;
    case 0x8005BB38u:
        graphics_arguments(target, count, 1u);
        SetSprt8(psx_addr(args[0], 8u));
        *result = 0x74u;
        return 1;
    case 0x8005BB60u:
        graphics_arguments(target, count, 1u);
        SetSprt(psx_addr(args[0], 8u));
        *result = 0x64u;
        return 1;
    case 0x8005B76Cu:
        graphics_arguments(target, count, 4u);
        /* TODO Support the alternate GPU texture page encoding if reached */
        if ((uint32)GetGraphType() == 1u || (uint32)GetGraphType() == 2u)
            ob_native_missing(target, 0u, (uint32)GetGraphType());
        *result = GetTPage((sint32)args[0], (sint32)args[1], (sint32)args[2], (sint32)args[3]);
        return 1;
    case 0x8005B834u:
        graphics_arguments(target, count, 2u);
        *result = GetClut((sint32)args[0], (sint32)args[1]);
        return 1;
    default:
        return 0;
    }
}

uint32 write_draw_environment(uint32 packet, DRAWENV *environment)
{
    DR_ENV *commands = psx_addr(packet, sizeof(*commands));
    SetDrawEnv(commands, environment);
    commands->code[0] = native_environment_clip(0xE3000000u, environment->clip.x, environment->clip.y);
    commands->code[1] = native_environment_clip(0xE4000000u,
        (sint16)(environment->clip.x + environment->clip.w - 1),
        (sint16)(environment->clip.y + environment->clip.h - 1));
    if (environment->isbg)
    {
        sint32 width = environment->clip.w;
        sint32 height = environment->clip.h;
        sint32 max_width = vram_width - 1;
        sint32 max_height = vram_height - 1;
        uint16 x = (uint16)environment->clip.x;
        uint16 y = (uint16)environment->clip.y;
        uint32 code;
        width = width < 0 ? 0 : (width > max_width ? max_width : width);
        height = height < 0 ? 0 : (height > max_height ? max_height : height);
        code = (uint32)environment->r0 | ((uint32)environment->g0 << 8) | ((uint32)environment->b0 << 16);
        /* The original uses a VRAM fill when X and width are aligned */
        if ((x & 63u) || ((uint16)width & 63u))
        {
            code |= 0x60000000u;
            x = (uint16)(x - (uint16)environment->ofs[0]);
            y = (uint16)(y - (uint16)environment->ofs[1]);
        }
        else code |= 0x02000000u;
        commands->code[6] = code;
        commands->code[7] = x | ((uint32)y << 16);
        commands->code[8] = (uint16)width | ((uint32)(uint16)height << 16);
    }
    return commands->tag >> 24;
}
