#ifndef FRAME_H
#define FRAME_H

#include "psx.h"

typedef struct
{
    DRAWENV draw;
    DISPENV display;
    uint32 order_table_dma;
} FRAME_BUFFER;

extern FRAME_BUFFER frame_buffers[2];
extern FRAME_BUFFER *drawing_frame;
extern FRAME_BUFFER *pending_frame;
extern uint32 (*error_frame_swap)(void);

uint32 initialize_display(uint32 mode);
uint32 select_display_mode(uint32 mode);
uint32 initialize_ntsc_display(void);
sint32 initialize_pal_display(void);
uint32 swap_display_page(void);

typedef void (*FRAME_CALLBACK)(void);

typedef struct
{
    uint32 page_bytes;
    uint32 page_zero, page_one;
    uint32 cursor, limit, tail;
    uint32 order_slot;
    uint32 allocated, shared_page;
} GPU_PACKET_QUEUE;

extern GPU_PACKET_QUEUE gpu_packets;
extern FRAME_CALLBACK frame_callback;
extern uint32 frame_page;
extern uint32 frame_pending;

uint32 allocate_packet_pages(uint32 bytes);
uint32 release_packet_pages(void);
void frame_set_callback(FRAME_CALLBACK callback);
void frame_present(void);

sint32 clear_video_memory(void);
#endif
