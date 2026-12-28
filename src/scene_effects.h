#ifndef SCENE_EFFECTS_H
#define SCENE_EFFECTS_H

#include "xport.h"
#include "actors.h"

uint32 destroy_scene_effect(uint32 object);
void unregister_scene_entry(uint32 object);
uint32 init_effect_record(uint32 node, uint32 time, EFFECT_REQUEST *play);
uint32 create_scene_effect(uint32 owner, uint32 time, uint32 flags, const EFFECT_REQUEST *play);
void tick_scene_effects(uint32 time);

#endif
