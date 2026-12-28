#include "hd.h"
#include <stdlib.h>
#include <stdint.h>

#include "frame.h"
#include "texture.h"
#include "background.h"
#include "heap_blocks.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "psx.h"
#include "native_runtime.h"
#include "psx_gpu.h"
#include "actor_slots.h"
#include "native_heap.h"
#include "collision_slots.h"
#include "navigation.h"
#include "game_camera.h"
#include "archive_files.h"
#include "world_grid.h"
#include "session.h"
#include "results.h"
#include "sound.h"
#include "profiler.h"
#include "game_clock.h"
#include "fixed_angles.h"
#include "actors.h"
#include "native_timers.h"
#include "native_cd_toc.h"
#include "psx_spu.h"
#include "scene_events.h"
#include "xport_trace.h"
#include "controls.h"

FRAME_BUFFER frame_buffers[2];
uint32 packet_pages[2][PACKET_PAGE_BYTES / 4];
static POLY_F4 startup_clear;
static RESOURCE_SLOT packet_reservations[2];

FRAME_BUFFER *drawing_frame;
FRAME_BUFFER *pending_frame;
void (*error_frame_swap)(void);

GPU_PACKET_QUEUE gpu_packets;
uint32 viewport_width, viewport_height;
uint32 display_width, display_height;
VIEWPORT scene_viewport;
uint32 viewport_ready;
FRAME_CALLBACK frame_callback;
uint32 frame_page;
uint32 frame_pending;

uint32 allocate_packet_pages(uint32 bytes)
{
    FUNCTION_MARKER(0x800174CC, "SLES_008.65");
    if (bytes < 196 || bytes > PACKET_PAGE_BYTES || bytes & 3)
        abort();
    if (!gpu_register_packet_range(packet_pages, sizeof(packet_pages)))
        abort();
    allocate_heap_resource(&packet_reservations[0], bytes, 0);
    allocate_heap_resource(&packet_reservations[1], bytes, 0);
    gpu_packets.page_bytes = bytes;
    return 1;
}

uint32 release_packet_pages(void)
{
    FUNCTION_MARKER(0x80017554, "SLES_008.65");
    release_heap_resource(&packet_reservations[0]);
    return release_heap_resource(&packet_reservations[1]);
}

void frame_set_callback(FRAME_CALLBACK callback)
{
    FUNCTION_MARKER(0x8002CFE4, "SLES_008.65");
    frame_callback = callback;
}

void swap_display_page(void)
{
    FUNCTION_MARKER(0x8002CF44, "SLES_008.65");
    frame_page = 1 - frame_page;
    drawing_frame = &frame_buffers[frame_page != 0];
    PutDrawEnv(&drawing_frame->draw);
    native_pump();
    PutDispEnv(&drawing_frame->display);
    native_pump();
}

void frame_present(void)
{
    FUNCTION_MARKER(0x8002CFF4, "SLES_008.65");
    background_waiting_for_frame = 0;
    if (!frame_pending)
        return;
    frame_pending = 0;
    PutDispEnv(&pending_frame->display);
    native_pump();
    PutDrawEnv(&pending_frame->draw);
    native_pump();
    if (frame_callback)
    {
        frame_callback();
        native_pump();
    }
    hd_draw_page((uint32)(pending_frame - frame_buffers));
    native_pump();
}

uint32 initialize_display(uint32 mode)
{
    FUNCTION_MARKER(0x8002C728, "SLES_008.65");
    select_display_mode(mode);
    frame_pending = 0;
    psx_bios_vsync_callback(frame_present);
    native_pump();
    return UINT32_MAX;
}

uint32 select_display_mode(uint32 mode)
{
    FUNCTION_MARKER(0x8002C77C, "SLES_008.65");
    if (mode == 1)
    {
        SetVideoMode(MODE_NTSC);
        native_pump();
        initialize_ntsc_display();
        native_pump();
    }
    else if (mode == 3)
    {
        SetVideoMode(MODE_PAL);
        native_pump();
        initialize_pal_display();
    }
    return UINT32_MAX;
}

uint32 initialize_ntsc_display(void)
{
    FUNCTION_MARKER(0x8002C7D8, "SLES_008.65");
    error_frame_swap = swap_display_page;
    display_width = 384;
    display_height = 240;
    for (uint32 i = 0; i < 2; ++i)
    {
        FRAME_BUFFER *page = &frame_buffers[i];
        if (!gpu_register_packet_range(page->order_table, sizeof(page->order_table)) || !gpu_register_packet_range(&page->clear, sizeof(page->clear)))
            abort();
    }
    POLY_F4 *poly = &startup_clear;
    if (!gpu_register_packet_range(poly, sizeof(*poly)))
        abort();
    setPolyF4(poly);
    native_pump();
    setRGB0(poly, 0, 0, 0);
    setXY4(poly, 0, 0, 384, 0, 0, 240, 384, 240);
    drawing_frame = &frame_buffers[1];
    ClearOTag(frame_buffers[1].order_table, 8);
    native_pump();
    drawing_frame = &frame_buffers[0];
    ClearOTag(frame_buffers[0].order_table, 8);
    native_pump();
    native_reset_graph(0);
    native_pump();
    SetDefDrawEnv(&frame_buffers[0].draw, 0, 0, 384, 240);
    native_pump();
    SetDefDispEnv(&frame_buffers[0].display, 0, 240, 384, 240);
    native_pump();
    SetDefDrawEnv(&frame_buffers[1].draw, 0, 240, 384, 240);
    native_pump();
    SetDefDispEnv(&frame_buffers[1].display, 0, 0, 384, 240);
    native_pump();
    set_texture_origins(384, 0);
    FntLoad(960, 256);
    native_pump();
    sint32 font = FntOpen(26, 32, 256, 200, 0, 512);
    native_pump();
    SetDumpFnt(font);
    native_pump();
    DrawSync(0);
    native_pump();
    VSync(0);
    native_pump();
    AddPrim(drawing_frame->order_table, poly);
    native_pump();
    PutDrawEnv(&frame_buffers[0].draw);
    native_pump();
    DrawOTag(drawing_frame->order_table);
    native_pump();
    DrawSync(0);
    native_pump();
    PutDrawEnv(&frame_buffers[1].draw);
    native_pump();
    DrawOTag(drawing_frame->order_table);
    native_pump();
    DrawSync(0);
    native_pump();
    drawing_frame = &frame_buffers[1];
    ClearOTag(frame_buffers[1].order_table, 8);
    native_pump();
    drawing_frame = &frame_buffers[0];
    ClearOTag(frame_buffers[0].order_table, 8);
    native_pump();
    SetDispMask(1);
    native_pump();
    PutDispEnv(&frame_buffers[0].display);
    native_pump();
    PutDrawEnv(&frame_buffers[0].draw);
    native_pump();
    frame_page = 0;
    return 0xFFFFFFFF;
}

sint32 initialize_pal_display(void)
{
    FUNCTION_MARKER(0x8002ca3c, "SLES_008.65");
    error_frame_swap = swap_display_page;
    display_width = 384;
    display_height = 256;
    for (uint32 i = 0; i < 2; ++i)
    {
        FRAME_BUFFER *page = &frame_buffers[i];
        if (!gpu_register_packet_range(page->order_table, sizeof(page->order_table)) || !gpu_register_packet_range(&page->clear, sizeof(page->clear)))
            abort();
    }
    POLY_F4 *poly = &startup_clear;
    if (!gpu_register_packet_range(poly, sizeof(*poly)))
        abort();
    setPolyF4(poly);
    native_pump();
    setRGB0(poly, 0, 0, 0);
    setXY4(poly, 0, 0, 384, 0, 0, 256, 384, 256);
    drawing_frame = &frame_buffers[1];
    ClearOTag(frame_buffers[1].order_table, 8);
    native_pump();
    drawing_frame = &frame_buffers[0];
    ClearOTag(frame_buffers[0].order_table, 8);
    native_pump();
    native_reset_graph(0);
    native_pump();
    SetDefDrawEnv(&frame_buffers[0].draw, 0, 0, 384, 256);
    native_pump();
    SetDefDispEnv(&frame_buffers[0].display, 0, 256, 384, 256);
    native_pump();
    SetDefDrawEnv(&frame_buffers[1].draw, 0, 256, 384, 256);
    native_pump();
    SetDefDispEnv(&frame_buffers[1].display, 0, 0, 384, 256);
    native_pump();
    set_texture_origins(384, 0);
    FntLoad(960, 256);
    native_pump();
    sint32 font = FntOpen(26, 32, 256, 200, 0, 512);
    native_pump();
    SetDumpFnt(font);
    native_pump();
    setRECT(&frame_buffers[0].display.screen, 0, 20, 256, 256);
    setRECT(&frame_buffers[1].display.screen, 0, 20, 256, 256);
    DrawSync(0);
    native_pump();
    VSync(0);
    native_pump();
    AddPrim(drawing_frame->order_table, poly);
    native_pump();
    PutDrawEnv(&frame_buffers[0].draw);
    native_pump();
    DrawOTag(drawing_frame->order_table);
    native_pump();
    DrawSync(0);
    native_pump();
    PutDrawEnv(&frame_buffers[1].draw);
    native_pump();
    DrawOTag(drawing_frame->order_table);
    native_pump();
    DrawSync(0);
    native_pump();
    drawing_frame = &frame_buffers[1];
    ClearOTag(frame_buffers[1].order_table, 8);
    native_pump();
    drawing_frame = &frame_buffers[0];
    ClearOTag(frame_buffers[0].order_table, 8);
    native_pump();
    SetDispMask(1);
    native_pump();
    PutDispEnv(&frame_buffers[0].display);
    native_pump();
    PutDrawEnv(&frame_buffers[0].draw);
    native_pump();
    frame_page = 0;
    return -1;
}

sint32 clear_video_memory(void)
{
    FUNCTION_MARKER(0x80024320, "SLES_008.65");
    DRAWENV draw = {0};
    PSX_RECT clear = {0, 0, 1023, 511};
    SetDefDrawEnv(&draw, 0, 0, 1024, 512);
    native_pump();
    draw.dfe = 1;
    draw.isbg = 0;
    PutDrawEnv(&draw);
    native_pump();
    ClearImage(&clear, 0, 0, 0);
    native_pump();
    sint32 result = DrawSync(0);
    native_pump();
    return result;
}

static sint16 vram_width;
static sint16 vram_height;

uint32 native_reset_graph(uint32 mode)
{
    uint32 result = ResetGraph((sint32)mode);
    if (result != UINT32_MAX && ((mode & 7) == 0 || (mode & 7) == 3))
    {
        uint32 graph_type = GetGraphType();
        static const sint16 heights[] = {512, 1024, 1024, 512, 1024};
        if (graph_type >= 5)
            native_missing(0x8005C064, 4, graph_type);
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
    if ((uint32)GetGraphType() == 1 || (uint32)GetGraphType() == 2)
        native_missing(0x8005D3F0, 0, (uint32)GetGraphType());
    return command | clipped_x & 0x3FF | (clipped_y & 0x3FFu) << 10;
}

uint32 write_draw_environment(DR_ENV *commands, DRAWENV *environment)
{
    SetDrawEnv(commands, environment);
    commands->code[0] = native_environment_clip(0xE3000000, environment->clip.x, environment->clip.y);
    commands->code[1] = native_environment_clip(0xE4000000, (sint16)(environment->clip.x + environment->clip.w - 1), (sint16)(environment->clip.y + environment->clip.h - 1));
    if (environment->isbg)
    {
        sint32 width = environment->clip.w;
        sint32 height = environment->clip.h;
        sint32 max_width = vram_width - 1;
        sint32 max_height = vram_height - 1;
        uint16 x = environment->clip.x;
        uint16 y = environment->clip.y;
        uint32 code;
        width = width < 0 ? 0 : (width > max_width ? max_width : width);
        height = height < 0 ? 0 : (height > max_height ? max_height : height);
        code = environment->r0 | (uint32)environment->g0 << 8 | (uint32)environment->b0 << 16;
        /* The original uses a VRAM fill when X and width are aligned */
        if (x & 63 || (uint16)width & 63)
        {
            code |= 0x60000000;
            x = (uint16)(x - environment->ofs[0]);
            y = (uint16)(y - environment->ofs[1]);
        }
        else
            code |= 0x02000000;
        commands->code[6] = code;
        commands->code[7] = x | (uint32)y << 16;
        commands->code[8] = (uint16)width | (uint32)(uint16)height << 16;
    }
    return commands->tag >> 24;
}

void switch_frame_buffer(void)
{
    FUNCTION_MARKER(0x8002CFA8, "SLES_008.65");
    uint32 state = 1 - frame_page;
    frame_page = state;
    drawing_frame = &frame_buffers[state != 0];
}

uint32 append_dithering_mode(uint32 mode)
{
    FUNCTION_MARKER(0x80016E4C, "SLES_008.65");
    if (gpu_packets.limit - gpu_packets.cursor < (sint32)sizeof(DR_ENV))
        return 1;
    DR_ENV *commands = (DR_ENV *)gpu_packets.cursor;
    uint32 old_tag = *gpu_packets.tail;
    *gpu_packets.tail = old_tag & 0xFF000000 | gpu_packet_link((uintptr)commands);
    DRAWENV draw = drawing_frame->draw;
    gpu_packets.tail = &commands->tag;
    gpu_packets.cursor += sizeof(*commands);
    draw.dtd = (uint8)mode;
    write_draw_environment(commands, &draw);
    native_pump();
    uint32 result = *gpu_packets.tail & 0xFF000000 | old_tag & 0xFFFFFF;
    *gpu_packets.tail = result;
    return result;
}

uint32 prepend_clear_quad(uint32 alternate)
{
    FUNCTION_MARKER(0x800242C4, "SLES_008.65");
    AddPrim(drawing_frame->order_table, &frame_buffers[alternate ? 0 : 1].clear);
    uint32 tag = drawing_frame->order_table[0];
    native_pump();
    return tag;
}

uint32 append_texture_page(sint32 page)
{
    FUNCTION_MARKER(0x800217b4, "SLES_008.65");
    if (gpu_packets.limit - gpu_packets.cursor < (sint32)sizeof(DR_ENV))
        return 1;
    DR_ENV *commands = (DR_ENV *)gpu_packets.cursor;
    uint32 old_tag = *gpu_packets.tail;
    *gpu_packets.tail = old_tag & 0xFF000000 | gpu_packet_link((uintptr)commands);
    DRAWENV draw = drawing_frame->draw;
    gpu_packets.tail = &commands->tag;
    gpu_packets.cursor += sizeof(*commands);
    draw.tpage = (uint16)page;
    write_draw_environment(commands, &draw);
    native_pump();
    uint32 result = *gpu_packets.tail & 0xFF000000 | old_tag & 0xFFFFFF;
    *gpu_packets.tail = result;
    return result;
}
