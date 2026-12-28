#ifndef FRAME_H
#define FRAME_H

#include "psx.h"
#include "scene_matrices.h"
#include "xport.h"

typedef struct
{
    DRAWENV draw;
    DISPENV display;
    uint32 order_table[8];
    POLY_F4 clear;
} FRAME_BUFFER;

typedef struct
{
    uint32 left, top, right, bottom;
    uint32 clipped_left, clipped_top, clipped_right, clipped_bottom;
    uint32 width, height, dx, dy;
    uint32 screen_left, screen_top, screen_right, screen_bottom;
    uint32 screen_width, screen_height;
} VIEWPORT;

extern uint32 display_width, display_height;
extern VIEWPORT scene_viewport;
extern uint32 viewport_ready;
uint32 clip_viewport(VIEWPORT *record, uint32 left, uint32 top, uint32 right, uint32 bottom, uint32 dx, uint32 dy);
uint32 configure_viewport(uint32 left, uint32 top, uint32 right, uint32 bottom, uint32 dx, uint32 dy);
void apply_viewport(const VIEWPORT *view);
sint32 begin_scene_view(void);
uint32 init_scene_renderer(uint32 bytes, uint32 focal_length, uint32 near_z, uint32 far_z);

extern FRAME_BUFFER frame_buffers[2];
extern FRAME_BUFFER *drawing_frame;
extern FRAME_BUFFER *pending_frame;
extern void (*error_frame_swap)(void);

uint32 initialize_display(uint32 mode);
uint32 select_display_mode(uint32 mode);
uint32 initialize_ntsc_display(void);
sint32 initialize_pal_display(void);
void swap_display_page(void);

typedef void (*FRAME_CALLBACK)(void);

typedef struct
{
    uint32 page_bytes;
    uint8 *cursor, *limit;
    uint32 *tail;
    uint32 order_slot;
} GPU_PACKET_QUEUE;

typedef enum
{
    FACE_PROJECTED,
    FACE_INDEXED,
    FACE_SINGLE,
    FACE_VARIANT
} FACE_SOURCE;

uint32 *mesh_order_head(void);
uint32 emit_material_face(GPU_PACKET_QUEUE *queue, const uint32 xy[4], uint32 count, uint32 flags, const FACE_MATERIAL *material, const SVECTOR *normal, const SVECTOR *vertex_normals, FACE_SOURCE source);

enum
{
    PACKET_PAGE_BYTES = 71680
};

extern uint32 packet_pages[2][PACKET_PAGE_BYTES / 4];
extern GPU_PACKET_QUEUE gpu_packets;
uint32 prepend_clear_quad(uint32 alternate);
void switch_frame_buffer(void);
extern uint32 viewport_width, viewport_height;
extern FRAME_CALLBACK frame_callback;
extern uint32 frame_page;
extern uint32 frame_pending;

uint32 allocate_packet_pages(uint32 bytes);
uint32 release_packet_pages(void);
void frame_set_callback(FRAME_CALLBACK callback);
void frame_present(void);

sint32 clear_video_memory(void);

uint32 write_draw_environment(DR_ENV *commands, DRAWENV *environment);
uint32 native_reset_graph(uint32 mode);

uint32 append_dithering_mode(uint32 mode);
uint32 append_texture_page(sint32 page);

#endif
