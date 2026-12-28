#ifndef PLAYER_SHIP_H
#define PLAYER_SHIP_H

#include "xport.h"

void update_ship_attachment(uint32 object);
uint32 apply_player_motion(uint32 object);
uint32 update_player_attachments(uint32 object, uint32 time);
void position_player_surface(uint32 object);

void select_player_origin(uint32 identifier);
uint32 choose_spawn_cell(uint32 x, uint32 z);
uint32 spawn_players(void);
uint32 spawn_single_player_actor(void);

uint32 begin_player_sinking(uint32 object, uint32 time);

#endif
