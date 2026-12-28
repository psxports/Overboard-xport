#ifndef MENU_CONTROLS_H
#define MENU_CONTROLS_H

#include "xport.h"
#include "menu.h"

void close_options_menu(void);
uint32 focus_arena(FRONT_MENU *menu, MENU_ITEM *item);
uint32 show_options_hints(FRONT_MENU *menu, MENU_ITEM *item);
uint32 wait_for_binding(FRONT_MENU *menu, MENU_ITEM *item);
uint32 highlight_campaign(MENU_MODEL *model);
uint32 blur_campaign(FRONT_MENU *menu, MENU_ITEM *item);
uint32 focus_code_wheel(FRONT_MENU *menu, MENU_ITEM *item);
uint32 blur_code_wheel(FRONT_MENU *menu, MENU_ITEM *item);
void close_code_menu(void);
uint32 binding_button(uint32 player_index, uint32 row);
uint32 init_wheel_symbol(CODE_WHEEL *wheel, uint32 symbol);
uint32 release_menu_model(MENU_MODEL *model);
uint32 change_difficulty(FRONT_MENU *menu, MENU_ITEM *item);
uint32 reverse_code_wheel(FRONT_MENU *menu, MENU_ITEM *item);
uint32 front_text_width(const char *text);
void enter_menu(FRONT_MENU *menu);
void open_controls_menu(FRONT_MENU *menu);
uint32 draw_join_option(const char *label, uint32 enabled, uint32 x, uint32 y, uint32 selected);
void append_menu_item(FRONT_MENU *menu, MENU_ITEM *item);
uint32 read_horizontal_command(void);
void draw_controls_menu(FRONT_MENU *menu);
void init_menu(FRONT_MENU *menu, const FRONT_MENU *definition);
void open_code_menu(FRONT_MENU *menu);
uint32 read_option_command(void);
uint32 arena_menu_action(uint32 player_index);
uint32 draw_binding_columns(uint32 players);
uint32 read_binding_button(uint32 player_index);
uint32 draw_menu_banner(uint32 y, const char *title, const char *subtitle);
uint32 draw_password_entry(FRONT_MENU *menu, MENU_ITEM *item);
void refresh_bindings(FRONT_MENU *menu);
uint32 show_password_result(FRONT_MENU *menu, MENU_ITEM *item);
uint32 edit_controls(FRONT_MENU *menu, MENU_ITEM *item);

#endif
