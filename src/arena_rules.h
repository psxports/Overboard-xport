#ifndef ARENA_RULES_H
#define ARENA_RULES_H

#include "xport.h"
#include "menu.h"

uint32 arena_join_menu(uint32 players);
uint32 draw_audio_mode_entry(FRONT_MENU *menu, MENU_ITEM *item);
uint32 draw_arena_rules(uint32 inactive, uint32 selected);

#endif
