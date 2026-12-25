#ifndef LOADING_H
#define LOADING_H

#include "xport.h"

typedef void (*LOAD_PROGRESS_CALLBACK)(uint32 bytes);

extern LOAD_PROGRESS_CALLBACK load_progress_callback;
extern uint32 loading_total_bytes;

void loading_begin(void);
void loading_finish(void);

#endif
