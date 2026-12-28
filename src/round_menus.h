#ifndef ROUND_MENUS_H
#define ROUND_MENUS_H

#include "xport.h"

uint32 run_pause_menu(void);
uint32 run_multiplayer_end_menu(void);
uint32 run_level_complete_menu(void);

uint32 draw_centered_panel_text(const char *text, uint32 y, uint32 style);
uint32 draw_round_countdown(uint32 seconds);
uint32 draw_pause_panel(uint32 phase, const char *message, uint32 submenu, uint32 selected, uint32 height);
uint32 draw_panel_frame(uint32 x, uint32 y, uint32 width, uint32 height);
uint32 draw_level_panel(uint32 phase, const char *message, uint32 submenu, uint32 selected, uint32 height);

#endif
