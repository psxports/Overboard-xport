#include "native_heap.h"
#include "archive_files.h"
#include "texture.h"
#include "background.h"
#include "draft_signatures.h"
#include "frame.h"
#include "loading.h"
#include "native_runtime.h"
#include "psx.h"

typedef struct LOADING_SCREEN
{
    uint32 active;
    uint32 loaded_bytes;
    uint32 tick;
    uint32 finish_requested;
    uint32 closing;
    uint32 done;
} LOADING_SCREEN;

static LOADING_SCREEN loading;
uint32 loading_total_bytes;
LOAD_PROGRESS_CALLBACK load_progress_callback;

static void loading_set_callback(LOAD_PROGRESS_CALLBACK callback)
{
    FUNCTION_MARKER(0x80024F18u, "SLES_008.65");
    load_progress_callback = callback;
}

static void loading_advance(uint32 bytes)
{
    FUNCTION_MARKER(0x80021FF4u, "SLES_008.65");
    uint32 total = loading.loaded_bytes + bytes;
    if (!loading_total_bytes)
        xport_mips_break(7u);
    uint32 percentage = (total * 100u) / loading_total_bytes;
    loading.loaded_bytes = total;
    if (percentage >= 95)
        loading.finish_requested = 1;
}

static void loading_draw_top_strip(uint32 step)
{
    FUNCTION_MARKER(0x80022234u, "SLES_008.65");
    sint16 y = 214;
    if (step == 1 || step == 9) y = 203;
    else if (step >= 2 && step <= 8) y = 192;
    PSX_RECT src = {128, frame_page ? y : y + 256, 20, 11};
    MoveImage(&src, 176, frame_page ? 352 : 96);
    ob_native_pump();
}

static void loading_draw_center_tile(uint32 step)
{
    FUNCTION_MARKER(0x800222FCu, "SLES_008.65");
    PSX_RECT src = {(sint16)(149 + step * 16), frame_page ? 192 : 448, 16, 16};
    MoveImage(&src, 176, frame_page ? 391 : 135);
    ob_native_pump();
}

static void loading_draw_sprite(uint32 step)
{
    FUNCTION_MARKER(0x800223A0u, "SLES_008.65");
    sint16 x = (sint16)((step % 12) * 32);
    sint16 y = (sint16)((step / 12) * 64);
    PSX_RECT src = {x, frame_page ? y : y + 256, 32, 64};
    MoveImage(&src, 176, frame_page ? 352 : 96);
    ob_native_pump();
}

static void loading_draw_caption(void)
{
    FUNCTION_MARKER(0x80022440u, "SLES_008.65");
    PSX_RECT src = {234, frame_page ? 196 : 452, 37, 5};
    MoveImage(&src, 173, frame_page ? 422 : 166);
    ob_native_pump();
}

static void loading_vsync(void)
{
    FUNCTION_MARKER(0x800220BCu, "SLES_008.65");
    background_waiting_for_frame = 0;
    if (!loading.closing)
    {
        loading_draw_sprite(0);
        uint32 step = loading.tick / 5;
        uint32 strip = step % 24;
        loading_draw_top_strip(strip);
        loading_draw_center_tile(step % 5);
        loading_draw_caption();
        if (loading.finish_requested && strip >= 2 && strip <= 5)
        {
            loading.closing = 1;
            loading.tick = 1;
        }
    }
    if (loading.closing)
    {
        if (loading.tick < 80)
            loading_draw_sprite(loading.tick >> 1);
        else if (loading.tick >= 120)
            loading.done = 1;
    }
    ++loading.tick;
}

void loading_begin(void)
{
    FUNCTION_MARKER(0x80021EFCu, "SLES_008.65");
    loading.loaded_bytes = 0;
    loading_total_bytes = UINT32_MAX;
    if (loading.active) return;

    allocate_packet_pages(1024);
    sub_800226D0();
    loading.closing = 0;
    loading.tick = 0;
    loading.done = 0;
    loading.finish_requested = 0;
    psx_bios_vsync_callback(loading_vsync);
    ob_native_pump();
    background_init();
    install_resource_directory(LOADING_DIRECTORY);
    sub_800256CC(0x800769CCu);
    background_load(0x800769D0u);
    background_upload();
    release_packet_pages();
    background_release();
    purge_unlocked_blocks();
    reset_texture_layout();
    ob_native_pump();
    loading_set_callback(loading_advance);
    loading.active = 1;
}

void loading_finish(void)
{
    FUNCTION_MARKER(0x80022058u, "SLES_008.65");
    loading.finish_requested = 1;
    while (!loading.done)
    {
        ob_native_pump();
    }
    psx_bios_vsync_callback(frame_present);
    ob_native_pump();
    loading_set_callback(NULL);
    loading.active = 0;
}
