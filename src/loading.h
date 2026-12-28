#ifndef LOADING_H
#define LOADING_H

#include "xport.h"
#include "heap_blocks.h"

typedef void (*LOAD_PROGRESS_CALLBACK)(uint32 bytes);

extern LOAD_PROGRESS_CALLBACK load_progress_callback;
extern uint32 loading_total_bytes;

void draw_small_text(char *text, uint32 x, uint32 y);
void loading_begin(void);
void loading_finish(void);

sint32 show_startup_image(RESOURCE_SLOT *resource, sint32 duration_cs);
sint32 init_screen_quads(void);

#endif
