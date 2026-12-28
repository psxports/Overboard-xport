#ifndef SCENE_GRAPH_H
#define SCENE_GRAPH_H

#include "xport.h"
#include "heap_blocks.h"

uint32 detach_owner_child(uint32 object);
uint32 free_geometry_object(uint32 object);
uint32 free_object_record(uint32 object);
uint32 detach_foreign_node(uint32 object);
uint32 allocate_scene_object(uint32 parent, uint32 identifier);

uint32 register_resource_tree(void);
uint32 create_shape_tree(uint32 owner, RESOURCE_SLOT *slot);
uint32 create_default_shape(uint32 owner);
sint32 release_node_tree(uint32 root);
void set_shape_model(uint32 shape, uint32 geometry);
void set_shape_scale(uint32 object, uint32 value);

#endif
