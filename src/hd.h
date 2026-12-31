#pragma once

#include "scene_matrices.h"

void hd_begin_page(void);
void hd_camera(float x, float z, uint16 heading);
void hd_terrain_begin(const MODEL_DRAW *draw);
void hd_terrain_read(uint32 vertex, const uint32 *slot);
void hd_terrain_write(uint32 vertex, const uint32 *slot);
void hd_water_reset(void);
void hd_water_impact(sint32 world_x, sint32 world_z);
void hd_water_sample(uint32 time);
void hd_water_tile(const POLY_FT4 *source, sint32 x, sint32 z, sint32 step);
void hd_page_image(PSX_RECT image);
void hd_loading_page(uint32 visible);
void hd_show_image(PSX_RECT image);
void hd_draw_page(uint32 index);
void hd_resume_scanout(void);
void hd_stage_game(uint32 index, int enhanced, uint32 *overlay);
void hd_flip_game(uint32 index, int enhanced);
void hd_paused_panel(void);
uint32 hd_pose(const MODEL_DRAW *draw);
void hd_face(uint32 id, const MESH_FACE *face, uint32 flags, const void *packet, const SVECTOR *normal);
void hd_history(int continuous);
sint32 hd_margin(void);
void hd_anchor(const uint8 *start, float anchor);
void hd_stage_map(uint32 index, int enhanced);
uint32 hd_polygon_pose(const MODEL_DRAW *draw, const uint32 origin[3], const MATRIX *lighting);
void hd_clipped_face(uint32 pose, const PROJECTED_VERTEX *vertices, const uint32 indices[4], uint32 count, uint32 flags, uint32 page, const void *packet);
void hd_skip_page(uint32 index);
int hd_drawable(void);
void hd_release_level(void);
