#ifndef VIEW_CLIPPING_H
#define VIEW_CLIPPING_H

#include "xport.h"
#include "scene_matrices.h"

uint32 classify_object_sphere(SCENE_POSITION *position, const MODEL_RESOURCE *resource);
uint32 classify_view_point(CLIP_POINT *object);
void project_object_points(const MODEL_RESOURCE *geometry);
uint32 steer_child_to_node(uint32 object, uint32 player, uint32 selector, uint32 time);
uint32 build_view_planes(const MODEL_RESOURCE *object);
uint32 project_view_points(const MODEL_RESOURCE *object);
uint32 classify_object_planes(CLIP_POINT *vertices, uint32 count);

#endif
