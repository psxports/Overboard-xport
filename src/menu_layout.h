#ifndef MENU_LAYOUT_H
#define MENU_LAYOUT_H

#include "xport.h"
#include "menu.h"

uint32 release_menu_models(void);
void reset_front_hints(void);
uint32 draw_front_hints(HINT_SET set);
void draw_button_hint(uint32 button, char *text, uint32 x, uint32 y);
uint32 draw_front_text(const char *text, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 flags);
uint32 draw_front_centered(const char *text, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 flags);
uint32 unhighlight_wheel_symbol(CODE_WHEEL *wheel, uint32 symbol);
void leave_menu(FRONT_MENU *menu);
sint32 update_menu(FRONT_MENU **current);
void init_menu_item(MENU_ITEM *item, const MENU_ITEM *definition);
uint32 draw_binding_column(uint32 player, uint32 unused_a1, uint32 locked, uint32 selected);
uint32 binding_action(uint32 row);
void assign_binding(MENU_ITEM *item, uint32 button);
uint32 set_menu_timeout(uint32 interval);
uint32 restart_menu_timeout(void);
void draw_menu_entries(FRONT_MENU *menu);
uint32 draw_arena_page(uint32 page, uint32 row, uint32 weapon_row);
uint32 change_wheel_symbol(CODE_WHEEL *wheel, uint32 symbol, uint32 active);

#endif
