#ifndef ACTOR_ANIMATION_H
#define ACTOR_ANIMATION_H

#include "xport.h"
#include "actors.h"

void disable_actor_clips(uint32 object);
uint32 has_animation_table(uint32 object);
void queue_actor_clip(uint32 object, uint32 value);
ACTOR_ANIMATION *create_actor_animation(uint32 node, uint32 actor);
uint32 release_actor_animation(uint32 actor);
uint32 switch_actor_clip(uint32 object, uint32 state, uint32 time);
uint32 load_actor_clip(ACTOR_ANIMATION *entry, uint32 identifier, uint32 time);
uint32 advance_actor_animation(uint32 object, uint32 time);
void reset_scene_effects(void);
void reset_actor_animations(void);
ACTOR_ANIMATION *actor_animation(uint32 actor);
const ACTOR_CLIP *actor_clip(ACTOR_ANIMATION *animation, uint32 index);
void tick_actor_animations(uint32 time);

uint32 stamp_actor_41_deadline(uint32 object, uint32 time);
uint32 finish_actor_33_clip_2(uint32 object, uint32 time);
uint32 finish_actor_33_clip_3(uint32 object, uint32 time);
uint32 mark_actor_33_clip_4(uint32 object, uint32 time);
uint32 finish_actor_33_clip_4(uint32 object, uint32 time);
uint32 idle_clip_event(uint32 object, uint32 time);
uint32 finish_actor_36_clip_6(uint32 object, uint32 time);
uint32 play_actor_33_clip_2(uint32 object, uint32 time);
uint32 play_actor_33_clip_3(uint32 object, uint32 time);
uint32 play_clip_sound_256(uint32 object, uint32 time);
uint32 play_clip_sound_128(uint32 object, uint32 time);
uint32 delay_actor_41_restart(uint32 object, uint32 time);
uint32 restart_actor_41(uint32 object, uint32 time);
uint32 restore_actor_41_reverb(uint32 object, uint32 time);
uint32 mute_actor_41_reverb(uint32 object, uint32 time);
uint32 start_clip_voice(uint32 object, uint32 time);
uint32 stop_clip_voice(uint32 object, uint32 time);
uint32 mark_actor_36_attack(uint32 object, uint32 time);
uint32 queue_actor_36_motion(uint32 object, uint32 time);
void restore_decay_counter(uint32 object, uint32 start, uint32 time);
uint32 start_clip_6_defeat(uint32 object, uint32 time);

#endif
