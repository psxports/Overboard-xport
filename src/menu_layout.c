#include <stdio.h>
#include <string.h>

#include "menu_layout.h"
#include "scene_matrices.h"
#include "heap_blocks.h"
#include "xport.h"
#include "sprite_packets.h"
#include "loading.h"
#include "native_heap.h"
#include "sound.h"
#include "session.h"
#include "psx.h"
#include "menu.h"
#include "native_runtime.h"
#include "game_clock.h"
#include "controls.h"
#include "frame.h"
#include "background.h"
#include "menu_actions.h"
#include "menu_controls.h"
#include "hud.h"
#include "arena_rules.h"

static uint32 focus_options(FRONT_MENU *menu, MENU_ITEM *item);
static void close_controls_menu(void);
static uint32 change_audio_mode(FRONT_MENU *menu, MENU_ITEM *item);
static uint32 draw_control_entry(FRONT_MENU *menu, MENU_ITEM *item);
static uint32 draw_effects_entry(FRONT_MENU *menu, MENU_ITEM *item);
static uint32 draw_arena_entry(FRONT_MENU *menu, MENU_ITEM *item);
static uint32 draw_options_entry(FRONT_MENU *menu, MENU_ITEM *item);
static uint32 blur_arena(FRONT_MENU *menu, MENU_ITEM *item);
static void open_start_menu(FRONT_MENU *menu);
static uint32 start_campaign(FRONT_MENU *menu, MENU_ITEM *item);
static uint32 draw_code_wheel(FRONT_MENU *menu, MENU_ITEM *item);

FRONT_MODELS front_models;

/* Geometry and color fields consumed by the existing main renderer */

static uint32 draw_menu_glyph(uint32 texture, uint32 u, uint32 v, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 flags)
{
    return append_colored_texture_quad(texture, u, v, 15, 15, x, y, flags, red, green, blue);
}

MENU_TIMEOUT menu_timeout;
const FRONT_MENU main_menu_template = {0xc0, draw_menu_entries, open_main_menu, close_main_menu};
const FRONT_MENU start_menu_template = {0x0, draw_menu_entries, open_start_menu, close_start_menu};
const FRONT_MENU options_menu_template = {0x0, draw_menu_entries, open_options_menu, close_options_menu};
const FRONT_MENU password_menu_template = {0x0, draw_code_menu, open_code_menu, close_code_menu};
const FRONT_MENU controls_menu_template = {0x0, draw_controls_menu, open_controls_menu, close_controls_menu};
const MENU_ITEM campaign_entry = {0, 0x10, 0, 0, read_horizontal_command, draw_campaign_entry, focus_campaign, blur_campaign, NULL, NULL, NULL};
const MENU_ITEM arena_entry = {200, 0x8, 0, 0, read_horizontal_command, draw_arena_entry, focus_arena, blur_arena, NULL, NULL, NULL};
const MENU_ITEM options_entry = {0, 0x10, 0, 0, read_horizontal_command, draw_options_entry, focus_options, blur_options, NULL, NULL, NULL};
const MENU_ITEM new_game_entry = {1, 0x8, 0, 0, read_start_command, draw_new_game_entry, NULL, NULL, NULL, NULL, start_campaign};
const MENU_ITEM password_entry = {0, 0x10, 0, 0, read_start_command, draw_password_entry, NULL, NULL, NULL, NULL, NULL};
const MENU_ITEM card_entry = {100, 0x8, 0, 0, read_start_command, draw_card_entry, NULL, NULL, NULL, NULL, NULL};
const MENU_ITEM difficulty_entry = {0, 0x2, 0, 2, read_option_command, draw_difficulty_entry, show_adjust_hints, NULL, change_difficulty, change_difficulty, NULL};
const MENU_ITEM controls_entry = {0, 0x0, 0, 0, read_option_command, draw_controls_entry, show_options_hints, NULL, NULL, NULL, edit_controls};
const MENU_ITEM effects_entry = {0, 0x2, 0, 9, read_option_command, draw_effects_entry, show_adjust_hints, NULL, change_effects_volume, change_effects_volume, NULL};
const MENU_ITEM music_entry = {0, 0x2, 0, 9, read_option_command, draw_music_entry, NULL, NULL, change_music_volume, change_music_volume, NULL};
const MENU_ITEM mode_entry = {0, 0x2, 0, 2, read_option_command, draw_audio_mode_entry, show_adjust_hints, NULL, change_audio_mode, change_audio_mode, NULL};
const MENU_ITEM wheel_entry = {0, 0x40e, 0, 3, read_horizontal_command, draw_code_wheel, focus_code_wheel, blur_code_wheel, advance_code_wheel, reverse_code_wheel, show_password_result};
const MENU_ITEM binding_entry = {0, 0x8, 0, 0, read_binding_command, draw_control_entry, NULL, NULL, NULL, NULL, wait_for_binding};

uint32 release_menu_models(void)
{
    FUNCTION_MARKER(0x8008E140, "FRONT.BIN");
    release_menu_model(&front_models.main[0]);
    release_menu_model(&front_models.main[1]);
    return release_menu_model(&front_models.main[2]);
}

static uint32 highlight_options(MENU_MODEL *model)
{
    FUNCTION_MARKER(0x8008E278, "FRONT.BIN");
    if (model->phase - 1 < 2)
        return 256;
    sound_play_resource(4847, 255, 25, 15, 256, 0, 0);
    model->phase = 1;
    return 1;
}

static uint32 focus_options(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x8008E270, "FRONT.BIN");
    return highlight_options(&front_models.main[2]);
}

static void close_controls_menu(void)
{
    FUNCTION_MARKER(0x80092D14, "FRONT.BIN");
}

static uint32 change_audio_mode(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x80092280, "FRONT.BIN");
    uint32 value = item->value, sound;
    if (value == 0)
    {
        apply_sound_mode(1);
        native_pump();
        sound = 4855;
    }
    else if (value == 1)
    {
        apply_sound_mode(2);
        native_pump();
        sound = 4863;
    }
    else if (value == 2)
    {
        apply_sound_mode(4);
        native_pump();
        sound = 4854;
    }
    else
    {
        game_options.audio_mode = (uint8)value;
        return value;
    }
    sound_play_resource(sound, 255, 15, 15, 256, 0, 0);
    value = item->value;
    game_options.audio_mode = (uint8)value;
    return value;
}

const char *const control_labels[9] = {"Accelerate", "Boost", "Decelerate", "Fire Left", "Fire Right", "Weapons", "Weapon \x80", "Weapon \x7F", "Map"};

static void draw_binding_button(uint32 code, uint32 x, uint32 y, uint32 selected, uint32 flags)
{
    FUNCTION_MARKER(0x80093BB4, "FRONT.BIN");
    uint32 texture;
    switch (code)
    {
        case 4:
        case 20:
            texture = 4941;
            break;
        case 5:
        case 21:
            texture = 4943;
            break;
        case 6:
        case 22:
            texture = 4940;
            break;
        case 7:
        case 23:
            texture = 4942;
            break;
        case 8:
        case 24:
            texture = selected ? 4931 : 4946;
            goto basic;
        case 9:
        case 25:
            texture = selected ? 4933 : 4948;
            goto basic;
        case 10:
        case 26:
            texture = selected ? 4930 : 4945;
            goto basic;
        case 11:
        case 27:
            texture = selected ? 4932 : 4947;
            goto basic;
        case 12:
        case 28:
            texture = selected ? 4937 : 4952;
            goto basic;
        case 13:
        case 29:
            texture = selected ? 4934 : 4949;
            goto basic;
        case 14:
        case 30:
            texture = selected ? 4935 : 4950;
            goto basic;
        case 15:
        case 31:
            texture = selected ? 4936 : 4951;
            goto basic;
        default:
            return;
    }
    append_tinted_sprite(texture, 0, 0, 16, 16, x, y, selected ? 91 : 45, selected ? 15 : 40, selected ? 8 : 22, flags);
    return;
basic:
    append_sprite(texture, 0, 0, 16, 16, x, y, flags);
}

static uint32 draw_control_entry(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x80092704, "FRONT.BIN");
    uint32 y = item->id * 17 + 55;
    refresh_bindings(menu);
    uint32 selected = menu->selected == item;
    draw_binding_button(item->value, 164, y, selected, (uint32)(selected && (item->flags & 256) != 0));
    uint32 action = item->id;
    if (action >= 9)
        return native_missing_value(0x80092704, "control label");
    return draw_front_text(control_labels[action], 90, y, selected ? 91 : 45, selected ? 15 : 40, selected ? 8 : 22, 0);
}

static void draw_pair_config_menu(FRONT_MENU *menu)
{
    FUNCTION_MARKER(0x80092C30, "FRONT.BIN");
    draw_front_centered("Two Player Configuration", 50, 91, 15, 8, 0);
    draw_menu_entries(menu);
}

typedef struct
{
    uint32 button;
    char text[20];
    sint32 x, y;
    uint32 width;
} BUTTON_HINT;

typedef struct
{
    uint32 count;
    BUTTON_HINT items[4];
} HINT_PANEL;

static const HINT_PANEL initial_hints[HINT_SET_COUNT] = {
    {0},
    {2, {{9, "Move", -1, -1, 0}, {4, "Select", -1, -1, 0}}},
    {3, {{9, "Move", -1, -1, 0}, {4, "Select", -1, -1, 0}, {7, "Exit", -1, -1, 0}}},
    {3, {{9, "Move", 170, 176, 0}, {8, "Change", 170, 196, 0}, {7, "Exit", 170, 216, 0}}},
    {3, {{9, "Move", 170, 176, 0}, {4, "Select", 170, 196, 0}, {7, "Exit", 170, 216, 0}}},
    {4, {{9, "Move", -1, -1, 0}, {8, "Spin", -1, -1, 0}, {4, "Done", -1, -1, 0}, {7, "Exit", -1, -1, 0}}},
    {4, {{8, "Move", -1, -1, 0}, {4, "Select", -1, -1, 0}, {5, "Reset", -1, -1, 0}, {7, "Exit", -1, -1, 0}}},
    {4, {{8, "Move", -1, -1, 0}, {4, "Select", -1, -1, 0}, {5, "Reset", -1, -1, 0}, {7, "Done", -1, -1, 0}}},
    {3, {{8, "Move", -1, -1, 0}, {9, "Change", -1, -1, 0}, {7, "Exit", -1, -1, 0}}},
    {3, {{8, "Move", -1, -1, 0}, {4, "Select", -1, -1, 0}, {7, "Exit", -1, -1, 0}}},
    {2, {{9, "Change", -1, -1, 0}, {7, "Back", -1, -1, 0}}},
    {3, {{8, "Move", -1, -1, 0}, {9, "Change", -1, -1, 0}, {7, "Back", -1, -1, 0}}},
};

static HINT_PANEL panels[HINT_SET_COUNT];
HINT_SET active_hints;

void reset_front_hints(void)
{
    active_hints = HINT_NONE;
    memcpy(panels, initial_hints, sizeof(panels));
}

uint32 draw_front_hints(HINT_SET set)
{
    FUNCTION_MARKER(0x80093E70, "FRONT.BIN");
    HINT_PANEL *panel = &panels[set];
    for (uint32 i = 0; i < panel->count; ++i)
    {
        BUTTON_HINT *hint = &panel->items[i];
        hint->width = front_text_width(hint->text) + 18;
    }
    if (!panel->count)
        native_guest_break(0x80093E70, 7);
    sint32 spacing = 357 / (sint32)panel->count;
    sint32 position = 12;
    for (uint32 i = 0; i < panel->count; ++i)
    {
        BUTTON_HINT *hint = &panel->items[i];
        if (hint->x == -1)
            hint->x = position + (spacing - (sint32)hint->width) / 2;
        else if (hint->x == -2)
            hint->x = 12 + (136 - (sint32)hint->width) / 2;
        else if (hint->x == -3)
            hint->x = 233 + (136 - (sint32)hint->width) / 2;
        if (hint->y == -1)
            hint->y = 220;
        position += spacing;
        draw_button_hint(hint->button, hint->text, hint->x, hint->y);
    }
    return 0;
}

void draw_button_hint(uint32 button, char *text, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80094030, "FRONT.BIN");
    uint32 texture = 0, code = 0;
    switch (button)
    {
        case 0:
            texture = 4941;
            break;
        case 1:
            texture = 4940;
            break;
        case 2:
            code = 7;
            break;
        case 3:
            code = 5;
            break;
        case 4:
            code = 14;
            break;
        case 5:
            code = 15;
            break;
        case 6:
            code = 3;
            break;
        case 7:
            code = 12;
            break;
        case 8:
            texture = 4939;
            break;
        case 9:
            texture = 4938;
            break;
        case 10:
            texture = 4944;
            break;
        default:
            draw_small_text(text, x, y + 5);
            return;
    }
    if (texture)
        append_tinted_sprite(texture, 0, 0, 16, 16, x, y, 91, 15, 8, 0);
    else
        draw_binding_button(code, x, y, 1, 0);
    draw_small_text(text, x + 18, y + 5);
}

uint32 draw_front_text(const char *text, uint32 x, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 flags)
{
    FUNCTION_MARKER(0x80094488, "FRONT.BIN");
    for (;;)
    {
        native_pump();
        uint32 character = (uint8)*text++;
        if (!character)
            return 0;
        if (character == 32)
        {
            x += 6;
            continue;
        }
        uint32 glyph = character - 33;
        if (glyph >= 96)
            return native_missing_value(0x80094488, "menu font character");
        draw_menu_glyph(4924 + glyph / 16, (glyph & 3) * 16, (glyph >> 2 & 3) * 16, x, y, red, green, blue, flags);
        x += 1 + front_glyph_width[glyph];
    }
}

uint32 draw_front_centered(const char *text, uint32 y, uint32 red, uint32 green, uint32 blue, uint32 flags)
{
    FUNCTION_MARKER(0x8009465C, "FRONT.BIN");
    uint32 width = front_text_width(text);
    return draw_front_text(text, (uint32)((sint32)(386 - width) / 2), y, red, green, blue, flags);
}

uint32 unhighlight_wheel_symbol(CODE_WHEEL *wheel, uint32 symbol)
{
    FUNCTION_MARKER(0x800949F4, "FRONT.BIN");
    uint32 handle = 4780 + 2 * symbol;
    scene_shape(wheel->shape)->model = handle;
    return handle;
}

void leave_menu(FRONT_MENU *menu)
{
    FUNCTION_MARKER(0x800978F0, "FRONT.BIN");
    if (menu->leave)
    {
        menu->leave();
        native_pump();
    }
}

sint32 update_menu(FRONT_MENU **current)
{
    FUNCTION_MARKER(0x80097944, "FRONT.BIN");
    FRONT_MENU *menu = *current;
    MENU_ITEM *item = menu->selected;
    uint32 command = item->read_command();
    native_pump();
    switch (command)
    {
        case 1:
        case 3:
            if (!(menu->flags & 64))
                return command == 1 ? -2 : -3;
            break;
        case 2:
            if (menu->flags & 64)
                break;
            leave_menu(menu);
            if (!menu->parent)
                return -2;
            *current = menu->parent;
            enter_menu(*current);
            break;
        case 4:
        case 5:
            if (item->blur)
            {
                item->blur(menu, item);
                native_pump();
            }
            menu->selected = item = command == 4 ? item->prev : item->next;
            if (item->focus)
            {
                item->focus(menu, item);
                native_pump();
            }
            break;
        case 6:
        case 7:
        {
            if (!(item->flags & 0x400))
            {
                if (command == 6)
                {
                    if ((sint32)item->value < (sint32)item->maximum)
                        ++item->value;
                    else if (item->flags & 4)
                        item->value = 0;
                    else
                        break;
                }
                else if ((sint32)item->value > 0)
                    --item->value;
                else if (item->flags & 4)
                    item->value = item->maximum;
                else
                    break;
            }
            ITEM_ACTION adjust = command == 6 ? item->increase : item->decrease;
            if (adjust)
            {
                adjust(menu, item);
                native_pump();
            }
            break;
        }
        case 10:
            if (item->activate)
            {
                item->activate(menu, item);
                native_pump();
                item = menu->selected;
                if (item->flags & 1)
                    return -1;
            }
            if (item->flags & 0x10)
            {
                leave_menu(menu);
                *current = item->submenu;
                (*current)->parent = menu;
                enter_menu(*current);
                if (!((*current)->flags & 0x80))
                    (*current)->selected = (*current)->head;
            }
            else if (item->flags & 0x20)
            {
                leave_menu(menu);
                *current = menu->parent;
                enter_menu(*current);
                if (!(menu->flags & 0x80))
                    menu->selected = menu->head;
            }
            else if (item->flags & 8)
            {
                leave_menu(menu);
                return (sint32)menu->selected->id;
            }
            break;
    }
    menu = *current;
    if (menu->draw)
    {
        menu->draw(menu);
        native_pump();
    }
    return -1;
}

void init_menu_item(MENU_ITEM *item, const MENU_ITEM *definition)
{
    FUNCTION_MARKER(0x80097EF8, "FRONT.BIN");
    *item = *definition;
    item->pool_charge = allocate_pool_object(68);
}

uint32 draw_binding_column(uint32 player, uint32 unused_a1, uint32 locked, uint32 selected)
{
    FUNCTION_MARKER(0x800994B0, "FRONT.BIN");
    uint32 x = 150 + player * 40;
    char text[16];
    snprintf(text, sizeof(text), "%dUP", (sint32)(player + 1));
    native_pump();
    uint32 heading_selected = !locked && selected == 0xFFFFFFFF;
    draw_front_text(text, x, 42, heading_selected ? 91 : 45, heading_selected ? 15 : 40, heading_selected ? 8 : 22, locked ? 1 : 0);
    for (uint32 i = 0; i < 9; ++i)
    {
        uint32 active = !locked && selected == i;
        draw_binding_button(arena_join[player].buttons[i], x, 61 + i * 16, active, locked ? 1u : active && arena_join[player].editing == BIND_WAIT);
    }
    return draw_front_hints(HINT_BINDINGS);
}

static uint32 draw_effects_entry(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x8008F7F0, "FRONT.BIN");
    static const uint32 selected_geometry[14][3] = {
        {64, 169, 63 },
        {64, 201, 65 },
        {64, 233, 70 },
        {16, 201, 129},
        {32, 158, 108},
        {32, 138, 112},
        {32, 140, 100},
        {32, 144, 94 },
        {32, 174, 114},
        {32, 152, 120},
        {32, 158, 100},
        {32, 134, 123},
        {32, 140, 106},
        {32, 144, 84 },
    };
    static const uint32 idle_geometry[9][2] = {
        {136, 112},
        {140, 100},
        {140, 90 },
        {175, 115},
        {150, 120},
        {156, 100},
        {134, 123},
        {136, 106},
        {146, 86 },
    };
    uint32 volume = item->value;
    if (menu->selected == item)
    {
        if (volume < 10)
            for (uint32 i = 0; i < 5 + volume; ++i)
            {
                append_sprite(5307 + i, 0, 0, 32, selected_geometry[i][0], selected_geometry[i][1], selected_geometry[i][2], 0);
            }
        return draw_menu_banner(20, "Sfx", "Volume");
    }
    if (volume >= 10)
        return 0;
    /* The zero-volume jump leaves the original epilogue address in the return carrier */
    uint32 result = 0x80091250;
    for (uint32 i = 0; i < volume; ++i)
    {
        result = append_sprite(5321 + i, 0, 0, 32, 32, idle_geometry[i][0], idle_geometry[i][1], 0);
    }
    return result;
}

static uint32 draw_arena_entry(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x8008e380, "FRONT.BIN");
    MENU_MODEL *model = &front_models.main[1];
    uint32 active = menu->selected == item;
    scene_shape(model->shape)->model = (active ? 4805 : 4788);
    scene_shape(scene_shape(model->shape)->child)->model = (active ? 4813 : 4803);
    return update_menu_model(model);
}

static uint32 draw_options_entry(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x8008e424, "FRONT.BIN");
    MENU_MODEL *model = &front_models.main[2];
    uint32 active = menu->selected == item;
    scene_shape(model->shape)->model = (active ? 4805 : 4788);
    scene_shape(scene_shape(model->shape)->child)->model = (active ? 4814 : 4804);
    update_menu_model(model);
    return draw_front_hints(HINT_MAIN);
}

static uint32 blur_arena(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x8008e530, "FRONT.BIN");
    front_models.main[1].recoil = 250;
    front_models.main[1].phase = 3;
    return sound_play_resource(4848, 255, 15, 15, 256, 0, 0);
}

static void open_start_menu(FRONT_MENU *menu)
{
    FUNCTION_MARKER(0x8008e5e0, "FRONT.BIN");
    background_load(4762);
    frame_set_callback(background_upload);
    if (menu->selected->focus)
    {
        menu->selected->focus(menu, menu->selected);
        native_pump();
    }
    active_hints = HINT_SELECT;
}

static uint32 start_campaign(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x8008eb5c, "FRONT.BIN");
    game_session.player_count = (uint8)1;
    game_session.level = (uint8)0;
    game_session.demo = (uint8)0;
    game_session.demo_index = (uint8)0;
    sound_play_resource(4859, 255, 15, 15, 256, 0, 0);
    return checkpoint_start_level();
}

static uint32 draw_pair_config_entry(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x8008ebc8, "FRONT.BIN");
    if (menu->selected == item)
    {
        append_sprite(5270, 0, 0, 32, 64, 139, 40, 0);
        append_sprite(5271, 0, 0, 32, 64, 171, 30, 0);
        append_sprite(5272, 0, 0, 32, 32, 171, 94, 0);
        append_sprite(5273, 0, 0, 32, 64, 203, 32, 0);
        append_sprite(5274, 0, 0, 32, 16, 203, 96, 0);
        append_sprite(5275, 0, 0, 16, 64, 235, 50, 0);
        return draw_menu_banner(197, "2 Player", "Config");
    }
    return 0;
}

uint32 binding_action(uint32 row)
{
    FUNCTION_MARKER(0x80092d30, "FRONT.BIN");
    row &= 255;
    sint32 result;
    switch (row)
    {
        case 0:
            result = 10;
            break;

        case 1:
            result = 1;
            break;

        case 2:
            result = 2;
            break;

        case 3:
            result = 5;
            break;

        case 4:
            result = 6;
            break;

        case 5:
            result = 8;
            break;

        case 6:
            result = 11;
            break;

        case 7:
            result = 12;
            break;

        case 8:
            result = 9;
            break;

        default:
            result = 0;
            break;
    }

    return result;
}

void assign_binding(MENU_ITEM *item, uint32 button)
{
    FUNCTION_MARKER(0x80092DAC, "FRONT.BIN");
    uint32 row = item->id;
    uint32 action = binding_action(row % 9);
    CONTROL_MAPPING *mapping = &control_mappings[row / 9];
    for (uint32 i = 0; i < CONTROL_SAVED_BUTTONS; ++i)
    {
        if (mapping->button[i] == button)
            mapping->button[i] = mapping->button[action];
    }
    item->value = button;
    mapping->button[action] = button;
}

static uint32 play_menu_accept(void)
{
    FUNCTION_MARKER(0x800939f4, "FRONT.BIN");
    return sound_play_resource(4859, 255, 15, 15, 256, 0, 0);
}

static uint32 play_menu_binding_choice(void)
{
    FUNCTION_MARKER(0x80093a74, "FRONT.BIN");
    return sound_play_resource(4861, 255, 15, 15, 256, 0, 0);
}

static uint32 play_menu_sound_4857(void)
{
    FUNCTION_MARKER(0x80093b34, "FRONT.BIN");
    return sound_play_resource(4857, 255, 15, 15, 256, 0, 0);
}

uint32 set_menu_timeout(uint32 interval)
{
    FUNCTION_MARKER(0x80094790, "FRONT.BIN");
    menu_timeout.enabled = 1;
    menu_timeout.interval = interval;
    countdown_centiseconds = interval;
    return 1;
}

uint32 restart_menu_timeout(void)
{
    FUNCTION_MARKER(0x800947b4, "FRONT.BIN");
    countdown_centiseconds = menu_timeout.interval;
    return menu_timeout.interval;
}

static uint32 draw_code_wheel(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x80094894, "FRONT.BIN");
    return update_code_wheel(&front_models.wheels[item->id], menu->selected == item);
}

void draw_menu_entries(FRONT_MENU *menu)
{
    FUNCTION_MARKER(0x80097dfc, "FRONT.BIN");
    MENU_ITEM *item = menu->head;
    do
    {
        if (item->draw)
        {
            item->draw(menu, item);
            native_pump();
        }
        item = item->next;
    } while (item != menu->head);
}

static void attach_shared_menu(FRONT_MENU *menu, MENU_ITEM *item, FRONT_MENU *child)
{
    FUNCTION_MARKER(0x800980b0, "FRONT.BIN");
    append_menu_item(menu, item);
    item->submenu = child;
    child->parent = menu;
    item->flags &= ~0x200;
}

uint32 draw_arena_page(uint32 page, uint32 row, uint32 weapon_row)
{
    FUNCTION_MARKER(0x8009a248, "FRONT.BIN");
    sint32 result;
    if (page == 1)
    {
        draw_arena_rules(1, row);
        return draw_arena_preview(0);
    }
    else
    {
        result = (sint32)page < 2;
        if ((sint32)page >= 2)
        {
            result = 2;
            if (page == 2)
            {
                draw_arena_rules(1, row);
                return draw_weapon_preview(0, weapon_row);
            }
        }
        else if (!page)
        {
            return draw_arena_rules(0, row);
        }
    }
    return result;
}

uint32 change_wheel_symbol(CODE_WHEEL *wheel, uint32 symbol, uint32 active)
{
    FUNCTION_MARKER(0x8009b7a0, "FRONT.BIN");
    if (wheel->displayed == symbol)
        return symbol;
    wheel->displayed = (uint8)symbol;
    if (active)
        return highlight_wheel_symbol(wheel, symbol);
    return unhighlight_wheel_symbol(wheel, symbol);
}
