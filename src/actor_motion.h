#ifndef ACTOR_MOTION_H
#define ACTOR_MOTION_H

#include "xport.h"
#include "actor_slots.h"
#include "actors.h"

uint32 schedule_actor_33(uint32 object, uint32 context, uint32 time);
uint32 apply_actor_heading_velocity(uint32 object);
uint32 tick_ground_attachment_motion(uint32 object, uint32 context, uint32 time);
uint32 tick_rocking_ship(uint32 object, uint32 context, uint32 time);
uint32 tick_trigger_rotation(uint32 object, uint32 context, uint32 time);
uint32 tick_offset_pair(uint32 object, uint32 context, uint32 time);
void update_actor_rocking(uint32 object, uint32 time);
uint32 empty_actor_tick(uint32 object, uint32 context, uint32 time);
uint32 tick_actor_159(uint32 object, uint32 context, uint32 time);
uint32 tick_rotating_actor_165(uint32 object, uint32 context, uint32 time);
uint32 tick_vertical_model_change(uint32 object, uint32 context, uint32 time);
uint32 tick_rotating_follower(uint32 object, uint32 context, uint32 time);
uint32 tick_turn_cycle_attack(uint32 object, uint32 context, uint32 time);
uint32 tick_random_displacement(uint32 object, uint32 context, uint32 time);
uint32 tick_scaling_actor(uint32 object, uint32 context, uint32 time);
uint32 tick_mobile_actor(uint32 object, uint32 context, uint32 time);
uint32 adjust_motion_pitch(uint32 node, uint32 voice, uint32 pitch, uint32 time);
uint32 shrink_scaling_actor(uint32 object);
uint32 clear_actor_flag_8(ACTOR_SLOT *actor);
uint32 set_actor_flag_8(ACTOR_SLOT *actor);
uint32 actor_has_flag_8(ACTOR_SLOT *actor);
void set_rotation_rates(NODE_ROTATION *rotation, uint32 x, uint32 y, uint32 z, uint32 enabled);
uint32 set_actor_165_trigger(uint32 object, uint32 enabled, uint32 time);
uint32 start_actor_sinking(uint32 object, uint32 time);
uint32 start_actor_fall(uint32 object, uint32 time);
uint32 apply_ship_heading(uint32 object, const ACTOR_HEADING *angles, uint32 distance, uint32 node);
uint32 set_actor_travel_time(ACTOR_PLACEMENT *record, ACTOR_PARTS *parts);
uint32 launch_toward_player(uint32 object, uint32 spread, uint32 time);
uint32 resize_actor_224(uint32 object, uint32 scale, uint32 time);
void init_actor_rocking(ACTOR_ROCKING *rocking);
void init_heading_state(ACTOR_HEADING *slot, ACTOR_PLACEMENT *descriptor, uint32 context);
uint32 tick_air_actor(uint32 object, uint32 command, uint32 time);

#endif
