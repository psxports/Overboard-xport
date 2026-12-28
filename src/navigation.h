#ifndef NAVIGATION_H
#define NAVIGATION_H

#include "xport.h"

extern uint32 navigation_direction;
void navigation_reset(void);
sint32 navigation_flood(sint32 threshold, uint32 layer);
uint32 navigation_scan(uint32 layer);
uint32 navigation_build(uint32 height, uint32 layer);
sint32 navigation_choose(uint32 x, uint32 z, uint32 *target_x, uint32 *target_z, sint32 mode);

typedef struct
{
    uint16 angle;
    uint32 distance;
    sint16 fixed;
    uint32 x, y, z;
} ACTOR_TARGET;

extern ACTOR_TARGET player_target;
extern ACTOR_TARGET slot_target;
extern ACTOR_TARGET steering_target;

uint32 actor_measure_target(uint32 object, ACTOR_TARGET *target, uint32 time);
uint32 actor_turn_to_target(uint32 object, const ACTOR_TARGET *target, uint32 mode, uint32 time);
uint32 actor_orbit_target(uint32 object, const ACTOR_TARGET *target, uint32 time);
uint32 actor_target_speed_mode(uint32 object, const ACTOR_TARGET *target, uint32 time);
uint32 target_angle_in_range(uint32 angle, const ACTOR_TARGET *target, uint32 limit);
uint32 actor_target_init(void);
uint32 approximate_distance_xz(uint32 first_x, uint32 first_z, uint32 second_x, uint32 second_z);

uint32 sample_player_position(uint32 object, uint32 time);

#endif
