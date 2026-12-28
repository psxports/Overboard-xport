#ifndef MODEL_FILES_H
#define MODEL_FILES_H

#include "xport.h"
#include "actors.h"
#include "heap_blocks.h"
#include "scene_matrices.h"

uint32 load_model_resource(RESOURCE_SLOT *handle);
uint32 relocate_model_resource(RESOURCE_SLOT *handle, uint32 previous);
MODEL_EXTENTS model_extents(uint32 identifier);

uint32 mesh_allocate_projected(const MODEL_RESOURCE *model);
uint32 mesh_allocate_clipped(const MODEL_RESOURCE *model);
CLIP_QUEUE_STATE reset_clip_queue(uint32 object, uint32 value);

#endif
