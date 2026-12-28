#ifndef MENU_ACTIONS_H
#define MENU_ACTIONS_H

#include "xport.h"
#include "menu.h"

void close_main_menu(void);
uint32 focus_campaign(FRONT_MENU *menu, MENU_ITEM *item);
void close_start_menu(void);
uint32 show_adjust_hints(FRONT_MENU *menu, MENU_ITEM *item);
uint32 change_music_volume(FRONT_MENU *menu, MENU_ITEM *item);
uint32 consume_menu_button(uint32 index);
uint32 blur_options(FRONT_MENU *menu, MENU_ITEM *item);
uint32 arena_ammo_slot(uint32 weapon_index);
void attach_owned_menu(FRONT_MENU *menu, MENU_ITEM *item, FRONT_MENU *child);
uint32 change_effects_volume(FRONT_MENU *menu, MENU_ITEM *item);
void draw_code_menu(FRONT_MENU *menu);
uint32 highlight_wheel_symbol(CODE_WHEEL *wheel, uint32 symbol);
uint32 draw_campaign_entry(FRONT_MENU *menu, MENU_ITEM *item);
void open_main_menu(FRONT_MENU *menu);
uint32 draw_new_game_entry(FRONT_MENU *menu, MENU_ITEM *item);
void release_menu(FRONT_MENU *menu);
void draw_arena_join(uint32 players);
uint32 read_start_command(void);
uint32 advance_code_wheel(FRONT_MENU *menu, MENU_ITEM *item);
uint32 read_binding_command(void);
void open_options_menu(FRONT_MENU *menu);
void assign_arena_button(uint32 player, uint32 row, uint32 button);
uint32 draw_controls_entry(FRONT_MENU *menu, MENU_ITEM *item);
uint32 draw_card_entry(FRONT_MENU *menu, MENU_ITEM *item);
void create_code_wheel(uint32 index, uint32 symbol);
uint32 update_code_wheel(CODE_WHEEL *wheel, uint32 active);
uint32 draw_arena_preview(uint32 inactive);
uint32 update_menu_model(MENU_MODEL *model);
uint32 draw_weapon_preview(uint32 inactive, uint32 selected);
uint32 draw_music_entry(FRONT_MENU *menu, MENU_ITEM *item);
uint32 draw_difficulty_entry(FRONT_MENU *menu, MENU_ITEM *item);
uint32 load_front_checkpoint(void);

#endif
