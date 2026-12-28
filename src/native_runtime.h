#ifndef NATIVE_RUNTIME_H
#define NATIVE_RUNTIME_H
#include "xport.h"
__declspec(noreturn) void native_missing(uint32 target, uint32 expected, uint32 supplied);
__declspec(noreturn) void native_guest_break(uint32 owner, uint32 code);
void native_runtime_init(void);
void native_pump(void);
void reset_menu_state(void);
void reset_game_state(void);

uint32 native_missing_value(uint32 owner, const char *carrier);
#endif
