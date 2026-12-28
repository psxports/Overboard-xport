#ifndef ACTOR_MODELS_H
#define ACTOR_MODELS_H

#include "xport.h"
#include "actors.h"
#include "actor_slots.h"
#include "scene_matrices.h"

uint32 select_ship_models(uint32 object);
uint32 create_actor_model(uint32 object, ACTOR_PLACEMENT *record, uint32 context);
uint32 configure_actor_shape(uint32 object, ACTOR_PLACEMENT *descriptor);
const ACTOR_DEFAULTS *bind_actor_model(uint32 object);
void apply_actor_transform(uint32 object, ACTOR_PLACEMENT *descriptor, uint32 context);

uint32 retain_actor_attachment(uint32 object);
uint32 position_actor_159_child(uint32 object, uint32 time);
uint32 position_actor_36_child(uint32 object, uint32 time);
uint32 position_actor_33_children(uint32 object, uint32 time);
uint32 create_flanking_child(SCENE_POSITION position, uint32 object, uint32 time);
uint32 attach_player_233(uint32 object, uint32 value, uint32 time);
uint32 position_actor_attachment(uint32 object, ACTOR_PLACEMENT *record, uint32 time, uint32 distance);
ACTOR_PLACEMENT *create_offset_child(uint32 owner, ACTOR_PLACEMENT *record, ACTOR_PLACEMENT *output, uint32 distance, uint32 context);
void assign_attachment_ids(uint32 object, uint32 flags, ACTOR_PARTS *parts);
uint32 position_ground_attachment(uint32 object, uint32 time);

#endif
