#ifndef PARTICLE_EFFECTS_H
#define PARTICLE_EFFECTS_H

#include "xport.h"
#include "actors.h"
#include "scene_matrices.h"

uint32 emit_expanding_effect_466(uint32 node, uint32 unused, uint32 time);
uint32 spawn_material_impact(uint32 node, uint32 time);
uint32 spawn_oil_particle(uint32 node, SCENE_VELOCITY velocity, uint32 scale, uint32 duration, uint32 time);
uint32 emit_stationary_effect_1161(uint32 node, uint32 scale, uint32 time);
uint32 spawn_blast_particle(uint32 node, SCENE_VECTOR offset, uint32 delay, uint32 scale, uint32 flags, uint32 time);
uint32 emit_scaled_effect_593(uint32 node, uint32 scale, uint32 time);
uint32 emit_scaled_effect_579(uint32 node, uint32 scale, uint32 time);
uint32 emit_layered_radial_effect_483(uint32 node, uint32 scale, uint32 flags, uint32 time);
uint32 emit_radial_effect_1183(uint32 node, uint32 scale, uint32 flags, uint32 time);
uint32 emit_combined_effect_490_525(uint32 node, uint32 scale, uint32 flags, uint32 time);
uint32 emit_combined_effect_507_525(uint32 node, uint32 scale, uint32 flags, uint32 time);
uint32 emit_rising_particle(uint32 object, SCENE_POSITION *position, uint32 time, EFFECT_REQUEST *play);
uint32 emit_surface_change(uint32 x, uint32 z, uint32 first, uint32 second, uint32 time);
uint32 emit_scaled_effect_491(uint32 node, uint32 scale, uint32 flags, uint32 time);
uint32 emit_rotated_effect_450(uint32 node, uint32 scale, uint32 flags, uint32 time);
uint32 emit_height_effect_489(uint32 node, uint32 scale, uint32 time);
uint32 tick_moving_trail(uint32 object, uint32 unused, uint32 time);
uint32 spawn_fire_particle(uint32 node, uint32 size, uint32 height, uint32 time);
uint32 spawn_blast_column(uint32 node, uint32 time, uint32 count, uint32 step, uint32 spread, uint32 size);
uint32 spawn_falling_particles(uint32 node, uint32 count, uint32 step, uint32 time);
uint32 spawn_impact_burst(uint32 node, uint32 time);
uint32 spawn_water_ring(uint32 node, uint32 size, uint32 time);
uint32 emit_directional_effect_607(uint32 node, uint32 size, uint32 angle, uint32 heading, uint32 distance, uint32 time);
uint32 emit_oriented_effect_1173(uint32 node, uint32 unused, uint32 time);
uint32 spawn_shot_particles(uint32 node, uint32 time);
uint32 emit_scaled_effect_596(uint32 node, uint32 size, uint32 time);

#endif
