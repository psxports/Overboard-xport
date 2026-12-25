#include "texture.h"
#include "background.h"
#include "draft_signatures.h"
#include "frame.h"
#include "native_runtime.h"
#include "psx.h"

FRAME_BUFFER frame_buffers[2] = {
    { .order_table_dma = 0x80086AB8u },
    { .order_table_dma = 0x80086B48u }
};
FRAME_BUFFER *drawing_frame;
FRAME_BUFFER *pending_frame;
uint32 (*error_frame_swap)(void);

GPU_PACKET_QUEUE gpu_packets;
FRAME_CALLBACK frame_callback;
uint32 frame_page;
uint32 frame_pending;

uint32 allocate_packet_pages(uint32 bytes)
{
    FUNCTION_MARKER(0x800174CCu, "SLES_008.65");
    sub_80026694(0x8006601Cu, bytes, 0);
    sub_80026694(0x80066020u, bytes, 0);
    gpu_packets.shared_page = 0;
    gpu_packets.page_bytes = bytes;
    gpu_packets.allocated = 1;
    gpu_packets.page_one = r_u32(0x8006601Cu);
    gpu_packets.page_zero = r_u32(0x80066020u);
    return 1;
}

uint32 release_packet_pages(void)
{
    FUNCTION_MARKER(0x80017554u, "SLES_008.65");
    sub_80026758(0x8006601Cu);
    uint32 result = gpu_packets.shared_page;
    if (!result)
        result = sub_80026758(0x80066020u);
    gpu_packets.allocated = 0;
    return result;
}

void frame_set_callback(FRAME_CALLBACK callback)
{
    FUNCTION_MARKER(0x8002CFE4u, "SLES_008.65");
    frame_callback = callback;
}

uint32 swap_display_page(void)
{
    FUNCTION_MARKER(0x8002CF44, "SLES_008.65");
    frame_page = 1u - frame_page;
    drawing_frame = &frame_buffers[frame_page != 0];
    PutDrawEnv(&drawing_frame->draw);
    ob_native_pump();
    uint32 display_address = drawing_frame->order_table_dma - 20u;
    PutDispEnv(&drawing_frame->display);
    ob_native_pump();
    return display_address;
}

void frame_present(void)
{
    FUNCTION_MARKER(0x8002CFF4u, "SLES_008.65");
    background_waiting_for_frame = 0;
    if (!frame_pending) return;
    frame_pending = 0;
    PutDispEnv(&pending_frame->display);
    ob_native_pump();
    PutDrawEnv(&pending_frame->draw);
    ob_native_pump();
    if (frame_callback)
    {
        frame_callback();
        ob_native_pump();
    }
    ob_draft_unresolved_call(0x8005CB04u, 1u, pending_frame->order_table_dma);
}

uint32 initialize_display(uint32 mode)
{
    FUNCTION_MARKER(0x8002C728u, "SLES_008.65");
    w_u32(0x8007741Cu, 0x80084450u);
    w_u32(0x800773ACu, 0x80086A30u);
    select_display_mode(mode);
    frame_pending = 0;
    psx_bios_vsync_callback(frame_present);
    ob_native_pump();
    return UINT32_MAX;
}

uint32 select_display_mode(uint32 mode)
{
    FUNCTION_MARKER(0x8002C77Cu, "SLES_008.65");
    if (mode == 1)
    {
        SetVideoMode(MODE_NTSC);
        ob_native_pump();
        initialize_ntsc_display();
        ob_native_pump();
    }
    else if (mode == 3)
    {
        SetVideoMode(MODE_PAL);
        ob_native_pump();
        initialize_pal_display();
    }
    return UINT32_MAX;
}

uint32 initialize_ntsc_display(void)
{
    FUNCTION_MARKER(0x8002C7D8, "SLES_008.65");
    uint32 viewport = r_u32(0x800773AC);
    uint32 camera = r_u32(0x8007741C);
    error_frame_swap = swap_display_page;
    w_u32(viewport + 12, 256);
    w_u32(viewport, 384);
    w_u32(viewport + 4, 240);
    w_u32(viewport + 8, 384);
    w_u32(camera, 0);
    w_u32(camera + 4, viewport);
    w_u32(camera + 8, 0);
    w_u32(camera + 12, 0);
    w_u32(camera + 16, 1);
    w_u32(camera + 20, 0);
    uint32 primitive = ob_draft_scratch_acquire(24);
    POLY_F4 *poly = psx_addr(primitive, sizeof(*poly));
    setPolyF4(poly);
    ob_native_pump();
    setRGB0(poly, 0, 0, 0);
    setXY4(poly, 0, 0, 384, 0, 0, 240, 384, 240);
    drawing_frame = &frame_buffers[1];
    ob_draft_unresolved_call(0x8005C954, 2, frame_buffers[1].order_table_dma, 8);
    drawing_frame = &frame_buffers[0];
    ob_draft_unresolved_call(0x8005C954, 2, frame_buffers[0].order_table_dma, 8);
    ob_draft_unresolved_call(0x8005C064, 1, 0);
    SetDefDrawEnv(&frame_buffers[0].draw, 0, 0, 384, 240);
    ob_native_pump();
    SetDefDispEnv(&frame_buffers[0].display, 0, 240, 384, 240);
    ob_native_pump();
    SetDefDrawEnv(&frame_buffers[1].draw, 0, 240, 384, 240);
    ob_native_pump();
    SetDefDispEnv(&frame_buffers[1].display, 0, 0, 384, 240);
    ob_native_pump();
    set_texture_origins(384, 0);
    FntLoad(960, 256);
    ob_native_pump();
    sint32 font = FntOpen(26, 32, 256, 200, 0, 512);
    ob_native_pump();
    SetDumpFnt(font);
    ob_native_pump();
    ob_draft_unresolved_call(0x8005C504, 1, 0);
    ob_draft_unresolved_call(0x80059CA8, 1, 0);
    ob_draft_unresolved_call(0x8005B994, 2, drawing_frame->order_table_dma, primitive);
    PutDrawEnv(&frame_buffers[0].draw);
    ob_native_pump();
    ob_draft_unresolved_call(0x8005CB04, 1, drawing_frame->order_table_dma);
    ob_draft_unresolved_call(0x8005C504, 1, 0);
    PutDrawEnv(&frame_buffers[1].draw);
    ob_native_pump();
    ob_draft_unresolved_call(0x8005CB04, 1, drawing_frame->order_table_dma);
    ob_draft_unresolved_call(0x8005C504, 1, 0);
    drawing_frame = &frame_buffers[1];
    ob_draft_unresolved_call(0x8005C954, 2, frame_buffers[1].order_table_dma, 8);
    drawing_frame = &frame_buffers[0];
    ob_draft_unresolved_call(0x8005C954, 2, frame_buffers[0].order_table_dma, 8);
    ob_draft_unresolved_call(0x8005C468, 1, 1);
    PutDispEnv(&frame_buffers[0].display);
    ob_native_pump();
    PutDrawEnv(&frame_buffers[0].draw);
    ob_native_pump();
    frame_page = 0;
    ob_draft_scratch_release(primitive);
    return 0xFFFFFFFF;
}

sint32 initialize_pal_display(void)
{
    FUNCTION_MARKER(0x8002ca3cu, "SLES_008.65");
    uint32 primitive = ob_draft_scratch_acquire(24u);
    error_frame_swap = swap_display_page;
    uint32 viewport = r_u32(0x800773ACu);
    uint32 camera = r_u32(0x8007741Cu);
    w_u32(viewport, 384);
    w_u32(viewport + 4, 256);
    w_u32(viewport + 8, 384);
    w_u32(viewport + 12, 256);
    w_u32(camera + 4, viewport);
    w_u32(camera, 0);
    w_u32(camera + 8, 0);
    w_u32(camera + 12, 0);
    w_u32(camera + 16, 3);
    w_u32(camera + 20, 0);
    POLY_F4 *poly = psx_addr(primitive, sizeof(*poly));
    setPolyF4(poly);
    ob_native_pump();
    setRGB0(poly, 0, 0, 0);
    setXY4(poly, 0, 0, 384, 0, 0, 256, 384, 256);
    drawing_frame = &frame_buffers[1];
    ob_draft_unresolved_call(0x8005c954u, 2u, frame_buffers[1].order_table_dma, 8);
    drawing_frame = &frame_buffers[0];
    ob_draft_unresolved_call(0x8005c954u, 2u, frame_buffers[0].order_table_dma, 8);
    ob_draft_unresolved_call(0x8005c064u, 1u, 0);
    SetDefDrawEnv(&frame_buffers[0].draw, 0, 0, 384, 256);
    ob_native_pump();
    SetDefDispEnv(&frame_buffers[0].display, 0, 256, 384, 256);
    ob_native_pump();
    SetDefDrawEnv(&frame_buffers[1].draw, 0, 256, 384, 256);
    ob_native_pump();
    SetDefDispEnv(&frame_buffers[1].display, 0, 0, 384, 256);
    ob_native_pump();
    set_texture_origins(384, 0);
    FntLoad(960, 256);
    ob_native_pump();
    sint32 font = FntOpen(26, 32, 256, 200, 0, 512);
    ob_native_pump();
    SetDumpFnt(font);
    ob_native_pump();
    setRECT(&frame_buffers[0].display.screen, 0, 20, 256, 256);
    setRECT(&frame_buffers[1].display.screen, 0, 20, 256, 256);
    ob_draft_unresolved_call(0x8005c504u, 1u, 0);
    ob_draft_unresolved_call(0x80059ca8u, 1u, 0);
    ob_draft_unresolved_call(0x8005b994u, 2u, drawing_frame->order_table_dma, primitive);
    PutDrawEnv(&frame_buffers[0].draw);
    ob_native_pump();
    ob_draft_unresolved_call(0x8005cb04u, 1u, drawing_frame->order_table_dma);
    ob_draft_unresolved_call(0x8005c504u, 1u, 0);
    PutDrawEnv(&frame_buffers[1].draw);
    ob_native_pump();
    ob_draft_unresolved_call(0x8005cb04u, 1u, drawing_frame->order_table_dma);
    ob_draft_unresolved_call(0x8005c504u, 1u, 0);
    drawing_frame = &frame_buffers[1];
    ob_draft_unresolved_call(0x8005c954u, 2u, frame_buffers[1].order_table_dma, 8);
    drawing_frame = &frame_buffers[0];
    ob_draft_unresolved_call(0x8005c954u, 2u, frame_buffers[0].order_table_dma, 8);
    ob_draft_unresolved_call(0x8005c468u, 1u, 1);
    PutDispEnv(&frame_buffers[0].display);
    ob_native_pump();
    PutDrawEnv(&frame_buffers[0].draw);
    ob_native_pump();
    frame_page = 0;
    ob_draft_scratch_release(primitive);
    return -1;
}

sint32 clear_video_memory(void)
{
    FUNCTION_MARKER(0x80024320u, "SLES_008.65");
    DRAWENV draw = {0};
    PSX_RECT clear = {0, 0, 1023, 511};
    SetDefDrawEnv(&draw, 0, 0, 1024, 512);
    ob_native_pump();
    draw.dfe = 1;
    draw.isbg = 0;
    PutDrawEnv(&draw);
    ob_native_pump();
    ClearImage(&clear, 0, 0, 0);
    ob_native_pump();
    sint32 result = DrawSync(0);
    ob_native_pump();
    return result;
}
