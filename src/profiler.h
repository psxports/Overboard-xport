#ifndef PROFILER_H
#define PROFILER_H

#include "game_clock.h"

typedef struct
{
    uint32 samples[512];
    uint32 head;
    uint32 tail;
    uint32 pending;
    uint32 enabled;
    uint32 flags;
    uint32 last_sample;
    uint32 handle;
    sint32 counter_event;
} GAME_PROFILER;

extern GAME_PROFILER game_profiler;
extern GAME_TIMER profiler_timer;
void profiler_sample(void);

uint32 monitor_transfer(uint32 handle, const void *data, uint32 size);
uint32 monitor_transfer_chunk(uint32 operation, uint32 handle, uint32 size, const uint8 *data);

#endif
