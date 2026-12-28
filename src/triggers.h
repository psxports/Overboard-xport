#ifndef TRIGGERS_H
#define TRIGGERS_H

#include "xport.h"

uint32 request_gate_state(uint32 object, uint32 requested, uint32 time);
uint32 update_gate_panels(uint32 object, uint32 x, uint32 y, uint32 z, uint32 time);
uint32 tick_gate(uint32 object, uint32 context, uint32 time);

#endif
