#ifndef HUD_H
#define HUD_H

#include "xport.h"

void draw_game_hud(uint32 time_ms);
uint32 update_display_health_and_phase(void);
uint32 draw_battle_panel(uint32 kind, const char *text, uint32 submenu, uint32 selection, uint32 height);

uint32 draw_frame_rate(void);
uint32 append_sprite(uint32 descriptor, uint32 u, uint32 v, uint32 width, uint32 height, uint32 x, uint32 y, uint32 blend);
uint32 append_tinted_sprite(uint32 descriptor, uint32 u, uint32 v, uint32 width, uint32 height, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 blend);

#endif
