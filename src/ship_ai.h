#ifndef SHIP_AI_H
#define SHIP_AI_H

#include "xport.h"
#include "actors.h"
#include "scene_matrices.h"

uint32 update_actor_speed_if_ready(uint32 object, uint32 mode, uint32 time);
void update_actor_ai(uint32 object, uint32 time);
uint32 attack_in_range(uint32 object, uint32 time);
uint32 estimate_target_distance(SCENE_POSITION first, SCENE_POSITION second);
uint32 tick_ai_ship(uint32 object, uint32 context, uint32 time);
uint32 seek_actor_pickup(uint32 object, uint32 time);
uint32 set_ai_mode(ACTOR_AI *ai, uint32 state);
uint32 relative_target_angle(uint32 first, uint32 second, uint32 time);
uint32 steering_step_to_player(uint32 object, uint32 time);
void init_actor_ai(ACTOR_AI *ai, uint8 mode);

uint32 steer_formation_actor(uint32 object, uint32 time);
void advance_formation(uint32 object, uint32 time);
void reset_formation_frames(uint32 object, uint32 time);
uint32 tick_formation(uint32 object, uint32 context, uint32 time);
uint32 steer_formation_ship(uint32 object, uint32 time);

#endif
