#ifndef SPRITE_PACKETS_H
#define SPRITE_PACKETS_H

#include "xport.h"

uint32 ob_append_fade_quad(uint32 intensity);
uint32 ob_append_draw_mode(uint32 blend);
uint32 ob_append_solid_quad(uint32 x, uint32 y, uint32 width, uint32 height, uint32 red, uint32 green, uint32 blue, uint32 flags);
uint32 ob_append_textured_vertices(uint32 descriptor, uint32 u, uint32 v, uint32 u_end, uint32 v_end, uint32 point0, uint32 point1, uint32 point2, uint32 point3, uint32 flags);
uint32 ob_append_textured_glyph(uint32 descriptor, uint32 u, uint32 v, uint32 width, uint32 height, uint32 x, uint32 y, uint32 flags);
extern uint8 show_fps, show_debug_info;
void ob_append_text_glyphs(const char *string, uint32 x, uint32 y);
uint32 ob_append_textured_rectangle(uint32 descriptor, uint32 u, uint32 v, uint32 texture_width, uint32 texture_height, uint32 x, uint32 y, uint32 screen_width, uint32 screen_height, uint32 flags);
uint32 ob_append_colored_texture_quad(uint32 descriptor, uint32 u, uint32 v, uint32 width, uint32 height, uint32 x, uint32 y, uint32 flags, uint32 red, uint32 green, uint32 blue);
uint32 ob_append_colored_texture_scaled(uint32 descriptor, uint32 u, uint32 v, uint32 width, uint32 height, uint32 x, uint32 y, uint32 scaled_width, uint32 scaled_height, uint32 flags, uint32 red, uint32 green, uint32 blue);
void append_colored_text(uint32 text, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 flags);

#endif
