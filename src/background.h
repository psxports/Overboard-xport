#ifndef BACKGROUND_H
#define BACKGROUND_H

#include "xport.h"

extern uint32 background_waiting_for_frame;

void background_init(void);
void background_release(void);
void background_load(uint32 handle);
void background_upload(void);

#endif
