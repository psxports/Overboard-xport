#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#include "loading.h"
#include "hd.h"
#include "scene_matrices.h"
#include "native_heap.h"
#include "archive_files.h"
#include "texture.h"
#include "background.h"
#include "heap_blocks.h"
#include "xport.h"
#include "sprite_packets.h"
#include "psx.h"
#include "frame.h"
#include "native_runtime.h"
#include "hud.h"
#include "game_camera.h"
#include "psx_gpu.h"
#include "collision_slots.h"
#include "actor_slots.h"
#include "world_grid.h"
#include "psx_spu.h"
#include "game_clock.h"
#include "actors.h"
#include "fixed_angles.h"
#include "session.h"
#include "sound.h"
#include "native_cd_toc.h"
#include "native_timers.h"
#include "scene_events.h"
#include "xport_trace.h"
#include "results.h"
#include "controls.h"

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
    FUNCTION_MARKER(0x80024F18, "SLES_008.65");
    load_progress_callback = callback;
}

static void loading_advance(uint32 bytes)
{
    FUNCTION_MARKER(0x80021FF4, "SLES_008.65");
    uint32 total = loading.loaded_bytes + bytes;
    if (!loading_total_bytes)
        xport_mips_break(7);
    uint32 percentage = total * 100 / loading_total_bytes;
    loading.loaded_bytes = total;
    if (percentage >= 95)
        loading.finish_requested = 1;
}

static void loading_draw_top_strip(uint32 step)
{
    FUNCTION_MARKER(0x80022234, "SLES_008.65");
    sint16 y = 214;
    if (step == 1 || step == 9)
        y = 203;
    else if (step >= 2 && step <= 8)
        y = 192;
    PSX_RECT src = {128, frame_page ? y : y + 256, 20, 11};
    MoveImage(&src, 176, frame_page ? 352 : 96);
    native_pump();
}

static void loading_draw_center_tile(uint32 step)
{
    FUNCTION_MARKER(0x800222FC, "SLES_008.65");
    PSX_RECT src = {(sint16)(149 + step * 16), frame_page ? 192 : 448, 16, 16};
    MoveImage(&src, 176, frame_page ? 391 : 135);
    native_pump();
}

static void loading_draw_sprite(uint32 step)
{
    FUNCTION_MARKER(0x800223A0, "SLES_008.65");
    sint16 x = (sint16)(step % 12 * 32);
    sint16 y = (sint16)(step / 12 * 64);
    PSX_RECT src = {x, frame_page ? y : y + 256, 32, 64};
    MoveImage(&src, 176, frame_page ? 352 : 96);
    native_pump();
}

static void loading_draw_caption(void)
{
    FUNCTION_MARKER(0x80022440, "SLES_008.65");
    PSX_RECT src = {234, frame_page ? 196 : 452, 37, 5};
    MoveImage(&src, 173, frame_page ? 422 : 166);
    native_pump();
}

static void loading_vsync(void)
{
    FUNCTION_MARKER(0x800220BC, "SLES_008.65");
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
    hd_show_image((PSX_RECT){0, frame_page ? 256 : 0, 384, 256});
}

static char loading_label[] = "Loading";
static const uint8 small_width[26] = {5, 5, 5, 5, 5, 5, 5, 5, 1, 5, 5, 5, 7, 5, 5, 5, 5, 5, 5, 5, 5, 5, 7, 5, 5, 5};

static uint32 measure_loading_label(void)
{
    FUNCTION_MARKER(0x80022C1C, "SLES_008.65");
    uint32 width = 0;
    for (char *p = loading_label;; ++p)
    {
        native_pump();
        if (!*p)
            return width;
        if (*p >= 'a' && *p <= 'z')
            *p -= 'a' - 'A';
        width += 1 + small_width[*p - 'A'];
    }
}

void draw_small_text(char *text, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80022AD4, "SLES_008.65");
    for (char *p = text;; ++p)
    {
        native_pump();
        if (!*p)
            return;
        if (*p == ' ')
        {
            x += 5;
            continue;
        }
        if (*p >= 'a' && *p <= 'z')
            *p -= 'a' - 'A';
        uint32 glyph = *p - 'A';
        if (glyph >= 26)
            native_missing_value(0x80022AD4, "small font character");
        append_colored_texture_quad(1557, (glyph & 7) * 8, (glyph >> 3) * 8, 7, 5, x, y, 0, 128, 128, 128);
        x += 1 + small_width[glyph];
    }
}

static sint32 present_loading_screen(void)
{
    FUNCTION_MARKER(0x800226d0, "SLES_008.65");
    scene_reset_lights(0, 0, 0);
    scene_add_light(loading_light, 255, 2, 255, 255, 255);
    begin_scene_view();
    prepend_clear_quad(!frame_page);
    while (frame_pending)
    {
        native_pump();
    }

    DrawSync(0);
    native_pump();
    pending_frame = drawing_frame;
    switch_frame_buffer();
    native_pump();
    begin_scene_view();
    prepend_clear_quad(!frame_page);
    // the parrot copies into this page using MoveImage during loading
    hd_loading_page(frame_page);
    uint32 width = measure_loading_label();
    draw_small_text(loading_label, 192 - width / 2, 166);
    while (frame_pending)
    {
        native_pump();
    }

    DrawSync(0);
    native_pump();
    pending_frame = drawing_frame;
    switch_frame_buffer();
    native_pump();
    frame_pending = 1;
    begin_scene_view();
    // build the animation sheet offscreen while keeping the caption visible
    hd_loading_page(1 - frame_page);
    draw_small_text(loading_label, 234, 196);
    append_sprite(1550, 0, 0, 32, 64, 0, 0, 0);
    append_sprite(1551, 0, 0, 16, 32, 135, 193, 0);
    append_sprite(1552, 0, 0, 16, 16, 150, 192, 0);
    append_sprite(1553, 0, 0, 16, 16, 166, 192, 0);
    append_sprite(1554, 0, 0, 16, 16, 182, 192, 0);
    append_sprite(1555, 0, 0, 16, 16, 198, 192, 0);
    append_sprite(1556, 0, 0, 16, 16, 214, 192, 0);
    prepend_clear_quad(!frame_page);
    while (frame_pending)
    {
        native_pump();
    }

    DrawSync(0);
    native_pump();
    pending_frame = drawing_frame;
    switch_frame_buffer();
    native_pump();
    frame_pending = 1;
    while (frame_pending)
    {
        native_pump();
    }

    uint32 sync_result = DrawSync(0);
    native_pump();
    return sync_result;
}

void loading_begin(void)
{
    FUNCTION_MARKER(0x80021EFC, "SLES_008.65");
    loading.loaded_bytes = 0;
    loading_total_bytes = UINT32_MAX;
    if (loading.active)
        return;

    allocate_packet_pages(1024);
    present_loading_screen();
    loading.closing = 0;
    loading.tick = 0;
    loading.done = 0;
    loading.finish_requested = 0;
    psx_bios_vsync_callback(loading_vsync);
    native_pump();
    background_init();
    install_resource_directory(LOADING_DIRECTORY);
    ensure_resource_loaded(resource_slot(5970));
    background_load(5971);
    background_upload();
    release_packet_pages();
    background_release();
    purge_unlocked_blocks();
    reset_texture_layout();
    native_pump();
    loading_set_callback(loading_advance);
    loading.active = 1;
}

void loading_finish(void)
{
    FUNCTION_MARKER(0x80022058, "SLES_008.65");
    loading.finish_requested = 1;
    while (!loading.done)
    {
        native_pump();
    }
    psx_bios_vsync_callback(frame_present);
    native_pump();
    loading_set_callback(NULL);
    loading.active = 0;
}

static uint32 upload_startup_image(RESOURCE_SLOT *resource)
{
    FUNCTION_MARKER(0x80016B88, "SLES_008.65");
    acquire_resource(resource);
    if (memory_payload_size(resource) < 196628)
        return native_missing_value(0x80016B88, "startup image size");
    PSX_RECT rect = {0, frame_page ? 0 : 256, 384, 256};
    const void *pixels = resource->block->data + 20;
    if (!pixels)
        return native_missing_value(0x80016B88, "startup pixels");
    hd_begin_page();
    hd_page_image(rect);
    gpu_load_image_span(&rect, pixels, 196608);
    native_pump();
    return memory_release_reference(resource);
}

static sint32 upload_countdown_image(RESOURCE_SLOT *resource)
{
    FUNCTION_MARKER(0x80016fc4, "SLES_008.65");
    acquire_resource(resource);
    if (memory_payload_size(resource) < 327680)
        return native_missing_value(0x80016FC4, "countdown image size");
    DRAWENV draw = {0};
    DISPENV display = {0};
    PSX_RECT rect = {0, 24, 640, 256};
    SetDefDrawEnv(&draw, 0, 0, 640, 256);
    native_pump();
    SetDefDispEnv(&display, 0, 0, 640, 256);
    native_pump();
    PutDrawEnv(&draw);
    native_pump();
    PutDispEnv(&display);
    native_pump();
    /* this transfer starts at the header */
    const void *pixels = resource->block->data;
    if (!pixels)
        return native_missing_value(0x80016FC4, "countdown pixels");
    gpu_load_image_span(&rect, pixels, 327680);
    hd_show_image((PSX_RECT){0, 0, 640, 256});
    native_pump();
    DrawSync(0);
    native_pump();
    uint32 result = memory_release_reference(resource);
    native_pump();
    return (sint32)result;
}

static sint32 show_countdown_image(void)
{
    FUNCTION_MARKER(0x80023A10, "SLES_008.65");
    archive_cache_default();
    cd_completion();
    install_resource_directory(COUNTDOWN_DIRECTORY);
    ensure_resource_loaded(resource_slot(5967));
    archive_cache_release();
    upload_countdown_image(resource_slot(5968));
    countdown_centiseconds = 500;
    /* Deliver the hardware timer callback while the original countdown waits */
    while ((sint32)countdown_centiseconds > 0 && !xport_isquit())
    {
        native_pump();
    }
    return (sint32)discard_resource(resource_slot(5968));
}

sint32 show_startup_image(RESOURCE_SLOT *resource, sint32 duration_cs)
{
    FUNCTION_MARKER(0x80023b28, "SLES_008.65");
    sint32 done;
    sint32 result;
    done = 0;
    clear_button_edges();
    native_pump();
    if (duration_cs > 0)
        countdown_centiseconds = duration_cs;
    do
    {
        snapshot_controller_flags();
        native_pump();
        /* Deliver VSync and timer callbacks during the original frame wait */
        while (frame_pending)
        {
            native_pump();
        }

        upload_startup_image(resource);
        DrawSync(0);
        native_pump();
        pending_frame = drawing_frame;
        switch_frame_buffer();
        native_pump();
        frame_pending = 1;
        result = countdown_centiseconds;
        if (countdown_centiseconds || duration_cs <= 0)
        {
            result = consume_button_edge(14);
            native_pump();
            if (!result)
                continue;
        }
        done = 1;
    } while (!done);
    return result;
}

sint32 init_screen_quads(void)
{
    FUNCTION_MARKER(0x80022e78, "SLES_008.65");
    viewport_height = 256;
    viewport_width = 384;
    VIEWPORT initial;
    clip_viewport(&initial, -192, -128, 192, 128, 192, 128);
    native_pump();
    for (uint32 page = 0; page < 2; ++page)
    {
        POLY_F4 *poly = &frame_buffers[page].clear;
        setPolyF4(poly);
        native_pump();
    }
    for (uint32 page = 0; page < 2; ++page)
    {
        POLY_F4 *poly = &frame_buffers[page].clear;
        setRGB0(poly, 0, 0, 0);
        setXY4(poly, 0, 0, 384, 0, 0, 256, 384, 256);
    }
    POLY_F4 opaque = {0};
    setPolyF4(&opaque);
    native_pump();
    setRGB0(&opaque, 0, 0, 0);
    setXY4(&opaque, 0, 0, 384, 0, 0, 256, 384, 256);
    configure_viewport(-192, -128, 192, 128, 192, 128);
    native_pump();
    POLY_F4 overlays[2] = {0};
    for (uint32 page = 0; page < 2; ++page)
    {
        POLY_F4 *poly = &overlays[page];
        setPolyF4(poly);
        native_pump();
        setRGB0(poly, 0, 0, 0);
        setXY4(poly, 0, 0, 384, 0, 0, 256, 384, 256);
    }
    setSemiTrans(&overlays[0], 1);
    native_pump();
    setSemiTrans(&overlays[1], 1);
    native_pump();
    return getcode(&overlays[1]);
}
