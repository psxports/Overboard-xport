#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "scene_setup.h"
#include "scene_matrices.h"
#include "session.h"
#include "controls.h"
#include "psx.h"
#include "xport.h"
#include "heap_blocks.h"
#include "native_heap.h"
#include "sprite_packets.h"
#include "collision_slots.h"
#include "world_grid.h"
#include "sound.h"
#include "game_clock.h"
#include "frame.h"
#include "fixed_angles.h"
#include "native_runtime.h"
#include "native_cd_toc.h"
#include "actors.h"
#include "background.h"
#include "actor_slots.h"
#include "game_camera.h"
#include "archive_files.h"
#include "results.h"
#include "loading.h"
#include "movies.h"
#include "native_card.h"
#include "psx_gpu.h"
#include "texture.h"
#include "profiler.h"
#include "scene_graph.h"
#include "model_files.h"
#include "psx_spu.h"

uint32 init_scene_geometry(void)
{
    FUNCTION_MARKER(0x80044D50, "SLES_008.65");
    view_sample_time = 0;
    scene_camera = (SCENE_CAMERA){0};
    return 500;
}

static uint32 init_object_callbacks(void)
{
    FUNCTION_MARKER(0x80033F48, "SLES_008.65");
    register_resource_load(RESOURCE_MODEL, load_model_resource);
    return register_resource_relocation(RESOURCE_MODEL, relocate_model_resource);
}

uint32 clip_sources_init(void)
{
    FUNCTION_MARKER(0x80031fec, "SLES_008.65");
    geometry_alloc_low(480);
    clip_sources.batch_used = 0;
    clip_sources.total = 0;
    clip_sources.active = 0;
    clip_queue.object_count = 0;
    for (uint32 i = 0; i < CLIP_SLOT_COUNT; ++i)
    {
        clip_sources.free_slots[i] = (uint16)i;
        clip_sources.occupied[i] = 0;
    }
    clip_sources.depth = 0;
    return 0;
}

uint32 render_save_state(SAVED_RENDER_STATE *parent)
{
    FUNCTION_MARKER(0x800409e0, "SLES_008.65");
    uint32 result = geometry_alloc_low(120);
    parent->descriptor = mesh_buffers.descriptor;
    parent->sequence = mesh_buffers.sequence;
    parent->scratch_remaining = geometry_scratch_remaining;
    parent->mesh = mesh_state;
    parent->lighting = model_lighting;
    parent->queue = clip_queue;
    parent->heap_mark = geometry_heap.render_mark;
    if (clip_queue.view_count || clip_queue.object_count)
    {
        parent->projection = model_projection;
        parent->positive_y = scene_clip.positive_y;
        parent->negative_y = scene_clip.negative_y;
        parent->right = scene_clip.right;
        parent->left = scene_clip.left;
        parent->far_distance = scene_clip.far_distance;
        parent->near_distance = scene_clip.near_distance;
        parent->projection_distance = scene_clip.projection_distance;
    }
    return result;
}

uint32 clear_scene_buffers(void)
{
    FUNCTION_MARKER(0x800224a0, "SLES_008.65");
    sint32 result;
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
    frame_pending = 1;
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
    result = 1;
    frame_pending = 1;
    {
        return result;
    }
}

uint32 start_scene_services(void)
{
    FUNCTION_MARKER(0x8002328C, "SLES_008.65");
    init_screen_quads();
    controllers_start();
    scene_object_root = allocate_scene_object(0, 0);
    uint32 result = register_resource_tree();
    native_pump();
    return result;
}

uint32 start_display_renderer(void)
{
    FUNCTION_MARKER(0x80023138, "SLES_008.65");

    sint32 result;
    initialize_display(3);
    scene_clip.far_z = 5000000;
    scene_clip.near_z = 5;
    result = init_scene_renderer(51200, 291, 5, 5000000);
    if (!result)
    {
        shutdown_geometry_heap();
        native_pump();
        exit(1);
    }
    return result;
}

uint32 init_scene_renderer(uint32 bytes, uint32 focal_length, uint32 near_z, uint32 far_z)
{
    FUNCTION_MARKER(0x8002d078, "SLES_008.65");
    InitGeom();
    native_pump();
    scene_clip.focal_length = focal_length;
    scene_clip.view_width = display_width;
    scene_clip.view_height = display_height;
    scene_clip.near_z = near_z;
    scene_clip.far_z = far_z;
    if (!resize_geometry_heap(bytes))
    {
        fputs("Init3d - Could not allocate memory for heap!\n", stdout);
        native_pump();
        return 0;
    }
    register_texture_callbacks();
    native_pump();
    reset_texture_animations();
    init_object_callbacks();
    native_pump();
    scene_identity.m[0][0] = 4096;
    scene_identity.m[1][1] = 4096;
    scene_identity.m[2][2] = 4096;
    scene_clip.nesting = 0;
    scene_clip.base_near_z = near_z;
    scene_clip.base_far_z = far_z;
    native_pump();
    return 0xffffffff;
}

void render_restore_state(uint32 restore_mark, SAVED_RENDER_STATE *parent)
{
    FUNCTION_MARKER(0x80040bf0, "SLES_008.65");
    mesh_buffers.descriptor = parent->descriptor;
    mesh_buffers.sequence = parent->sequence;
    geometry_scratch_remaining = parent->scratch_remaining;
    mesh_state = parent->mesh;
    model_lighting = parent->lighting;
    clip_queue = parent->queue;
    geometry_heap.render_mark = parent->heap_mark;
    if (clip_queue.view_count || clip_queue.object_count)
    {
        scene_clip.positive_y = parent->positive_y;
        scene_clip.negative_y = parent->negative_y;
        scene_clip.right = parent->right;
        scene_clip.left = parent->left;
        scene_clip.far_distance = parent->far_distance;
        scene_clip.near_distance = parent->near_distance;
        scene_clip.projection_distance = parent->projection_distance;
        model_projection = parent->projection;
        SetRotMatrix(&model_projection);
        native_pump();
        SetTransMatrix(&model_projection);
        native_pump();
    }
    SetLightMatrix(&model_lighting);
    native_pump();
    restore_heap_pointer(restore_mark);
}

static uint32 draw_environment_overlay(uint32 type)
{
    FUNCTION_MARKER(0x800BA1D0, "GAME.BIN");
    if (type != 4)
        return 4;
    if (!player_roster.primary)
        return 0;
    append_draw_mode(0);
    append_dithering_mode(1);
    return append_screen_gradient(255);
}

uint32 draw_current_environment(void)
{
    FUNCTION_MARKER(0x800BA1C8, "GAME.BIN");
    return draw_environment_overlay(map_metadata.environment);
}

static const sint16 level_directions[3][3] = {
    {4096,  -16384, 16384 },
    {-6144, -4096,  -2048 },
    {6144,  -4096,  -20480},
};

static const uint8 light_presets[2][3][9] = {
    {{200, 200, 200, 165, 110, 34, 66, 66, 66}, {200, 200, 200, 150, 150, 150, 96, 96, 96}, {116, 166, 241, 9, 21, 47, 38, 55, 80}},
    {{150, 150, 150, 140, 95, 25, 40, 40, 40},  {150, 150, 150, 120, 120, 120, 66, 66, 66}, {100, 133, 200, 9, 18, 40, 30, 45, 70}},
};

static struct
{
    uint32 targets[3][9];
    uint32 duration[8];
    uint32 delta[9], color[9];
    uint32 phase;
    uint16 remaining;
} lighting;

uint32 last_light_tick_ms;

void reset_level_lighting(void)
{
    memset(&lighting, 0, sizeof(lighting));
}

uint32 select_level_lighting(void)
{
    FUNCTION_MARKER(0x800C1104, "GAME.BIN");
    uint32 type = map_metadata.environment;
    if (type >= 5)
        return type * 4;
    for (uint32 target = 0; target < 3; ++target)
    {
        for (uint32 channel = 0; channel < 9; ++channel)
        {
            lighting.targets[target][channel] = (uint32)light_presets[type == 2][target][channel] << 16;
        }
    }
    return lighting.targets[2][8];
}

uint32 start_light_cycle(void)
{
    FUNCTION_MARKER(0x800C15E4, "GAME.BIN");
    static const uint8 shifts[8] = {5, 4, 5, 7, 5, 4, 5, 7};
    uint32 period = map_metadata.light_period;
    for (uint32 i = 0; i < 8; ++i)
    {
        lighting.duration[i] = period << shifts[i];
    }
    uint32 phase = 7;
    if ((uint32)map_metadata.light_category >= 6 && (uint32)map_metadata.light_category <= 18)
        phase = (uint32)map_metadata.light_category == 6 ? 1 : (uint32)map_metadata.light_category < 18 ? 3 : 5;
    uint32 target = phase == 3 ? 1 : phase == 7 ? 2 : 0;
    memcpy(lighting.color, lighting.targets[target], sizeof(lighting.color));
    lighting.remaining = (uint16)lighting.duration[phase];
    memset(lighting.delta, 0, sizeof(lighting.delta));
    lighting.phase = phase;
    return lighting.duration[phase];
}

static uint32 set_light_phase(uint32 phase)
{
    FUNCTION_MARKER(0x800C17F0, "GAME.BIN");
    if (!map_metadata.light_period)
        return 0;
    XASSERT(phase < 8);
    if (phase >= 8)
        return 0;
    lighting.remaining = (uint16)lighting.duration[phase];
    if (phase & 1)
    {
        memset(lighting.delta, 0, sizeof(lighting.delta));
        return 0;
    }
    static const uint8 from[4] = {2, 0, 1, 0};
    static const uint8 to[4] = {0, 1, 0, 2};
    sint32 divisor = (sint16)lighting.remaining;
    for (uint32 i = 0; i < 9; ++i)
    {
        uint32 difference = lighting.targets[to[phase / 2]][i] - lighting.targets[from[phase / 2]][i];
        if (!divisor)
            xport_mips_break(7);
        if (divisor == -1 && difference == 0x80000000)
            xport_mips_break(6);
        lighting.delta[i] = (sint32)difference / divisor;
    }
    return 0;
}

uint32 update_level_lighting(void)
{
    FUNCTION_MARKER(0x800C136C, "GAME.BIN");
    scene_reset_lights(0, 0, 0);
    while ((sint32)(event_time_ms - last_light_tick_ms) >= 501)
    {
        last_light_tick_ms += 500;
        --lighting.remaining;
        if ((sint16)lighting.remaining <= 0)
        {
            lighting.phase = lighting.phase + 1 & 7;
            set_light_phase(lighting.phase);
        }
        for (uint32 i = 0; i < 9; ++i)
        {
            lighting.color[i] += lighting.delta[i];
        }
    }
    uint32 result = 0;
    for (uint32 i = 0; i < 3; ++i)
    {
        const uint32 *rgb = &lighting.color[i * 3];
        result = scene_add_light(level_directions[i], 255, 4, (uint8)(rgb[0] >> 16), (uint8)(rgb[1] >> 16), (uint8)(rgb[2] >> 16));
    }
    return result;
}
