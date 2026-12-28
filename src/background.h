#ifndef BACKGROUND_H
#define BACKGROUND_H

#include "xport.h"

extern uint32 background_waiting_for_frame;

void background_init(void);
void background_release(void);
void background_load(uint32 identifier);
void background_upload(void);

enum
{
    PAUSE_MAP_WIDTH = 308,
    PAUSE_MAP_HEIGHT = 196
};

typedef struct
{
    uint16 width, height, colors, shift;
    uint32 reserved, length, stream_offset, palette_offset;
} PAUSE_MAP_HEADER;

typedef struct
{
    const uint8 *cursor;
    uint32 remaining;
    uint16 flags, colors, shift;
    uint16 palette[256];
} PAUSE_MAP_DECODER;

extern uint16 collected_map_flags;
void init_pause_map(PAUSE_MAP_DECODER *decoder, const PAUSE_MAP_HEADER *image, uint32 bytes, uint16 flags);
void decode_map_row(PAUSE_MAP_DECODER *decoder, uint16 *output);
uint32 decode_pause_map(uint16 *output, uint32 pixels, const PAUSE_MAP_HEADER *image, uint32 bytes, uint16 flags);
void reserve_map_row(uint32 width);
void release_map_row(void);
uint32 draw_map_border(void);
uint32 draw_map_markers(uint32 time);
uint32 show_pause_map(uint32 time, const PAUSE_MAP_HEADER *image, uint32 bytes);
sint32 check_pause_map(uint32 time);

#endif
