#ifndef NATIVE_TIMERS_H
#define NATIVE_TIMERS_H
#include "xport.h"
void native_timers_init(void);
void native_timers_poll(void);
uint32 native_timers_dispatching(void);
void native_timers_critical(uint32 enabled);
uint32 native_timers_set(uint32 counter, uint32 target, uint32 mode);
uint32 native_timers_get(uint32 counter);
uint32 native_timers_start(uint32 counter);
uint32 native_timers_stop(uint32 counter);
#endif
