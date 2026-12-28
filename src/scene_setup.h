#ifndef SCENE_SETUP_H
#define SCENE_SETUP_H

#include "xport.h"

uint32 init_scene_geometry(void);
uint32 clip_sources_init(void);
uint32 clear_scene_buffers(void);
uint32 start_scene_services(void);
uint32 start_display_renderer(void);

uint32 draw_current_environment(void);

void reset_level_lighting(void);
uint32 select_level_lighting(void);
uint32 start_light_cycle(void);
uint32 update_level_lighting(void);

#endif
