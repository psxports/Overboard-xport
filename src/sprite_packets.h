#ifndef SPRITE_PACKETS_H
#define SPRITE_PACKETS_H

#include "psx.h"

uint32 append_segmented_beam(uint32 x1, uint32 y1, uint32 x2, uint32 y2, uint32 width, uint32 red, uint32 green, uint32 blue);
void reset_beam_pattern(void);
uint32 append_screen_gradient(uint32 intensity);
uint32 append_fade_quad(uint32 intensity);
uint32 append_draw_mode(uint32 blend);
uint32 append_solid_quad(uint32 x, uint32 y, uint32 width, uint32 height, uint32 red, uint32 green, uint32 blue, uint32 flags);
uint32 append_textured_vertices(uint32 descriptor, uint32 u, uint32 v, uint32 u_end, uint32 v_end, const XY corners[4], uint32 flags);
uint32 append_textured_glyph(uint32 descriptor, uint32 u, uint32 v, uint32 width, uint32 height, uint32 x, uint32 y, uint32 flags);
extern uint8 show_fps, show_debug_info;
void append_text_glyphs(const char *string, uint32 x, uint32 y);
uint32 append_textured_rectangle(uint32 descriptor, uint32 u, uint32 v, uint32 texture_width, uint32 texture_height, uint32 x, uint32 y, uint32 screen_width, uint32 screen_height, uint32 flags);
uint32 append_colored_texture_quad(uint32 descriptor, uint32 u, uint32 v, uint32 width, uint32 height, uint32 x, uint32 y, uint32 flags, uint32 red, uint32 green, uint32 blue);
uint32 append_colored_texture_scaled(uint32 descriptor, uint32 u, uint32 v, uint32 width, uint32 height, uint32 x, uint32 y, uint32 scaled_width, uint32 scaled_height, uint32 flags, uint32 red, uint32 green, uint32 blue);
void append_colored_text(const char *text, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 flags);

#endif
