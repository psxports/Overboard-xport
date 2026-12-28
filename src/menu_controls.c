#include <stdint.h>

#include "menu_controls.h"
#include "native_heap.h"
#include "sound.h"
#include "native_cd_toc.h"
#include "session.h"
#include "game_clock.h"
#include "controls.h"
#include "frame.h"
#include "background.h"
#include "psx.h"
#include "menu.h"
#include "native_runtime.h"
#include "hud.h"
#include "menu_layout.h"
#include "menu_actions.h"
#include "scene_graph.h"

void close_options_menu(void)
{
    FUNCTION_MARKER(0x8008EEEC, "FRONT.BIN");
}

static uint32 highlight_arena(MENU_MODEL *model)
{
    FUNCTION_MARKER(0x8008E20C, "FRONT.BIN");
    if (model->phase - 1 < 2)
        return 256;
    sound_play_resource(4847, 255, 15, 15, 256, 0, 0);
    native_pump();
    model->phase = 1;
    return 1;
}

uint32 focus_arena(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x8008E204, "FRONT.BIN");
    return highlight_arena(&front_models.main[1]);
}

uint32 show_options_hints(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x80092114, "FRONT.BIN");
    active_hints = HINT_OPTIONS;
    return active_hints;
}

uint32 wait_for_binding(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x80092D1C, "FRONT.BIN");
    item->flags |= 0x100;
    return item->flags;
}

uint32 highlight_campaign(MENU_MODEL *model)
{
    FUNCTION_MARKER(0x8008E1A0, "FRONT.BIN");
    if (model->phase - 1 < 2)
        return 256;
    sound_play_resource(4847, 255, 5, 15, 256, 0, 0);
    native_pump();
    model->phase = 1;
    return 1;
}

uint32 blur_campaign(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x8008E4D8, "FRONT.BIN");
    front_models.main[0].recoil = 250;
    front_models.main[0].phase = 3;
    uint32 played_voice = sound_play_resource(4848, 255, 5, 15, 256, 0, 0);
    native_pump();
    return played_voice;
}

static uint32 play_menu_binding_prompt(void)
{
    FUNCTION_MARKER(0x80093A34, "FRONT.BIN");
    uint32 played_voice = sound_play_resource(4860, 255, 15, 15, 256, 0, 0);
    native_pump();
    return played_voice;
}

static uint32 play_menu_sound_4856(void)
{
    FUNCTION_MARKER(0x80093AF4, "FRONT.BIN");
    uint32 played_voice = sound_play_resource(4856, 255, 15, 15, 256, 0, 0);
    native_pump();
    return played_voice;
}

uint32 focus_code_wheel(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x800948D0, "FRONT.BIN");
    CODE_WHEEL *wheel = &front_models.wheels[item->id];
    wheel->rebound = 80;
    return highlight_wheel_symbol(wheel, wheel->displayed);
}

uint32 blur_code_wheel(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x800949AC, "FRONT.BIN");
    CODE_WHEEL *wheel = &front_models.wheels[item->id];
    wheel->rebound = 40;
    return unhighlight_wheel_symbol(wheel, wheel->displayed);
}

static uint32 release_code_wheel(uint32 index)
{
    FUNCTION_MARKER(0x8009B8E4, "FRONT.BIN");
    CODE_WHEEL *model = &front_models.wheels[index];
    release_node_tree(model->node);
    free_geometry_object(model->shape);
    free_object_record(model->scene);
    native_pump();
    uint32 released = release_pool_object(model->pool_charge);
    *model = (CODE_WHEEL){0};
    return released;
}

void close_code_menu(void)
{
    FUNCTION_MARKER(0x800928DC, "FRONT.BIN");
    uint32 i;
    for (i = 0; i < LEVEL_CODE_LENGTH; ++i)
    {
        release_code_wheel(i);
    }
}

uint32 binding_button(uint32 player_index, uint32 row)
{
    FUNCTION_MARKER(0x80099890, "FRONT.BIN");
    if (row >= 9)
        return 0;
    return control_mappings[player_index].button[binding_action(row)];
}

uint32 init_wheel_symbol(CODE_WHEEL *wheel, uint32 symbol)
{
    FUNCTION_MARKER(0x8009B704, "FRONT.BIN");
    wheel->displayed = (uint8)symbol;
    return unhighlight_wheel_symbol(wheel, wheel->displayed);
}

uint32 release_menu_model(MENU_MODEL *model)
{
    FUNCTION_MARKER(0x8008DD3C, "FRONT.BIN");
    release_node_tree(model->node);
    free_geometry_object(model->shape);
    free_object_record(model->scene);
    native_pump();
    uint32 released = release_pool_object(model->pool_charge);
    *model = (MENU_MODEL){0};
    return released;
}

uint32 change_difficulty(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x8009212C, "FRONT.BIN");
    uint32 mode = item->value;
    uint32 resource;
    game_options.difficulty = ((uint8)mode);
    switch ((sint32)mode)
    {
        case 0:
            resource = 4851;
            break;
        case 1:
            resource = 4852;
            break;
        case 2:
            resource = 4853;
            break;
        default:
            return (sint32)mode < 2 ? 1 : 2;
    }
    uint32 played_voice = sound_play_resource(resource, 255, 15, 15, 256, 0, 0);
    native_pump();
    return played_voice;
}

uint32 reverse_code_wheel(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x80094B7C, "FRONT.BIN");
    CODE_WHEEL *wheel = &front_models.wheels[item->id];
    if (wheel->spin)
        return wheel->spin;
    item->value = (sint32)item->value > 0 ? item->value - 1 : item->maximum;
    sound_play_resource(4849, 128, (sint8)wheel->pan, 15, 256, 0, 0);
    native_pump();
    wheel->spin = 2;
    wheel->requested = (uint8)item->value;
    return item->value;
}

const uint8 front_glyph_width[96] = {2, 5, 6, 5, 9, 9, 2, 4, 4, 5, 7, 2, 3, 2, 3, 5, 4, 5, 5, 6, 5, 5, 5, 5, 5, 2, 2, 6, 6, 6, 5, 10, 8, 7, 7, 8, 7, 7, 8, 9, 4, 6, 9, 7, 11, 9, 8, 7, 8, 7, 6, 8, 8, 8, 12, 8, 8, 7, 3, 3, 3, 5, 6, 2, 5, 6, 4, 5, 5, 5, 6, 7, 4, 4, 7, 4, 10, 7, 5, 6, 6, 5, 4, 4, 6, 6, 9, 6, 6, 5, 4, 3, 4, 10, 10, 10};

uint32 front_text_width(const char *text)
{
    FUNCTION_MARKER(0x800946F0, "FRONT.BIN");
    uint32 width = 0;
    for (;;)
    {
        native_pump();
        uint32 ch = (uint8)*text++;
        if (!ch)
            return width;
        if (ch == 32)
            width += 6;
        else
        {
            if (ch - 33 >= 96)
                return native_missing_value(0x800946F0, "menu font character");
            width += 1 + front_glyph_width[ch - 33];
        }
    }
}

void enter_menu(FRONT_MENU *menu)
{
    FUNCTION_MARKER(0x8009789C, "FRONT.BIN");
    if (menu->enter)
    {
        menu->enter(menu);
        native_pump();
    }
}

void open_controls_menu(FRONT_MENU *menu)
{
    FUNCTION_MARKER(0x80092CB0, "FRONT.BIN");
    background_load(4764);
    frame_set_callback(background_upload);
    if (menu->selected->focus)
    {
        menu->selected->focus(menu, menu->selected);
        native_pump();
    }
}

uint32 draw_join_option(const char *label, uint32 enabled, uint32 x, uint32 y, uint32 selected)
{
    FUNCTION_MARKER(0x80094288, "FRONT.BIN");
    uint32 half_width = (sint32)front_text_width(label) / 2;
    uint32 left = x + 26 - half_width;
    uint32 row = y + 2;
    if (enabled && selected == 1)
    {
        append_sprite(4900, 0, 0, 32, 31, x, y, 0);
        native_pump();
        append_sprite(4901, 0, 0, 31, 31, x + 32, y, 0);
        native_pump();
        return draw_front_text(label, left, row, 91, 15, 8, 0);
    }
    append_sprite(4902, 0, 0, 32, 31, x, y, enabled ? 0 : 1);
    native_pump();
    append_sprite(4903, 0, 0, 31, 31, x + 32, y, enabled ? 0 : 1);
    native_pump();
    return draw_front_text(label, left, row, 45, 40, 22, enabled ? 0 : 1);
}

void append_menu_item(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x80097fe8, "FRONT.BIN");
    if (!menu->head)
    {
        menu->head = menu->selected = item;
        item->next = item->prev = item;
        return;
    }
    item->next = menu->head;
    item->prev = menu->head->prev;
    item->prev->next = item;
    menu->head->prev = item;
}

uint32 read_horizontal_command(void)
{
    FUNCTION_MARKER(0x80093224, "FRONT.BIN");
    uint32 pressed;
    sint32 result;
    pressed = consume_menu_button(12) != 0;
    result = 2;
    if (!pressed)
    {
        pressed = consume_menu_button(5) != 0;
        result = 5;
        if (!pressed)
        {
            pressed = consume_menu_button(7) != 0;
            result = 4;
            if (!pressed)
            {
                pressed = consume_menu_button(4) != 0;
                result = 6;
                if (!pressed)
                {
                    pressed = consume_menu_button(6) != 0;
                    result = 7;
                    if (!pressed)
                        return (consume_menu_button(14) != 0) ? 0xA : 0;
                }
            }
        }
    }
    return result;
}

void draw_controls_menu(FRONT_MENU *menu)
{
    FUNCTION_MARKER(0x8009234c, "FRONT.BIN");
    draw_front_text("Controls", 110, 34, 91, 15, 8, 0);
    draw_menu_entries(menu);
}

void init_menu(FRONT_MENU *menu, const FRONT_MENU *definition)
{
    FUNCTION_MARKER(0x80097E5C, "FRONT.BIN");
    *menu = *definition;
    menu->pool_charge = allocate_pool_object(36);
}

void open_code_menu(FRONT_MENU *menu)
{
    FUNCTION_MARKER(0x80092814, "FRONT.BIN");
    background_load(4763);
    frame_set_callback(background_upload);
    MENU_ITEM *item = menu->head;
    for (uint32 i = 0; i < LEVEL_CODE_LENGTH; ++i)
    {
        create_code_wheel(i, item->value);
        item = item->next;
    }
    menu->selected = menu->head;
    if (menu->selected->focus)
    {
        menu->selected->focus(menu, menu->selected);
        native_pump();
    }
    active_hints = HINT_SPIN;
}

uint32 read_option_command(void)
{
    FUNCTION_MARKER(0x8009307c, "FRONT.BIN");
    uint32 pressed;
    sint32 result;
    pressed = consume_menu_button(12) != 0;
    result = 2;
    if (!pressed)
    {
        if (consume_menu_button(5))
        {
            sound_play_resource(4856, 255, 15, 15, 0x100, 0, 0);
            return 5;
        }
        else if (consume_menu_button(7))
        {
            sound_play_resource(4856, 255, 15, 15, 0x100, 0, 0);
            return 4;
        }
        else
        {
            pressed = consume_menu_button(4) != 0;
            result = 6;
            if (!pressed)
            {
                pressed = consume_menu_button(6) != 0;
                result = 7;
                if (!pressed)
                    return (consume_menu_button(14) != 0) ? 0xA : 0;
            }
        }
    }
    return result;
}

uint32 arena_menu_action(uint32 player_index)
{
    FUNCTION_MARKER(0x800996b8, "FRONT.BIN");
    sint8 button_base;
    uint32 command_pressed;
    sint32 result;
    button_base = (sint32)(16 * player_index);
    command_pressed = consume_menu_button((sint32)((uint32)((sint32)(16 * player_index)) + (uint32)4) & 0xFC) != 0;
    result = 1;
    if (!command_pressed)
    {
        command_pressed = consume_menu_button((sint32)((uint32)button_base + 6) & 0xFE) != 0;
        result = 2;
        if (!command_pressed)
        {
            command_pressed = consume_menu_button((sint32)((uint32)button_base + 7)) != 0;
            result = 3;
            if (!command_pressed)
            {
                command_pressed = consume_menu_button((sint32)((uint32)button_base + 5)) != 0;
                result = 4;
                if (!command_pressed)
                {
                    command_pressed = consume_menu_button((sint32)((uint32)button_base + 14) & 0xFE) != 0;
                    result = 5;
                    if (!command_pressed)
                    {
                        command_pressed = consume_menu_button((sint32)((uint32)button_base + 15)) != 0;
                        result = 6;
                        if (!command_pressed)
                        {
                            command_pressed = consume_menu_button((sint32)((uint32)button_base + 12) & 0xFC) != 0;
                            result = 8;
                            if (!command_pressed)
                                return (consume_menu_button((sint32)((uint32)button_base + 3)) != 0) ? 7 : 0;
                        }
                    }
                }
            }
        }
    }
    return result;
}

uint32 draw_binding_columns(uint32 players)
{
    FUNCTION_MARKER(0x800993B4, "FRONT.BIN");
    for (uint32 action = 0; action < 9; ++action)
    {
        draw_front_text(control_labels[action], 50, 60 + action * 16, 45, 40, 22, 0);
    }
    for (sint32 player = 0; player < (sint32)players; ++player)
    {
        draw_binding_column(player, players, arena_join[player].editing == BIND_LOCKED, arena_join[player].row);
    }
    return 0;
}

uint32 read_binding_button(uint32 player_index)
{
    FUNCTION_MARKER(0x8009978c, "FRONT.BIN");
    sint8 button_base;
    uint32 command_pressed;
    sint32 result;
    button_base = (sint32)(16 * player_index);
    command_pressed = consume_menu_button((sint32)((uint32)((sint32)(16 * player_index)) + (uint32)4) & 0xFC) != 0;
    result = 4;
    if (!command_pressed)
    {
        command_pressed = consume_menu_button((sint32)((uint32)button_base + 6) & 0xFE) != 0;
        result = 6;
        if (!command_pressed)
        {
            command_pressed = consume_menu_button((sint32)((uint32)button_base + 14) & 0xFE) != 0;
            result = 14;
            if (!command_pressed)
            {
                command_pressed = consume_menu_button((sint32)((uint32)button_base + 12) & 0xFC) != 0;
                result = 12;
                if (!command_pressed)
                {
                    command_pressed = consume_menu_button((sint32)((uint32)button_base + 15)) != 0;
                    result = 15;
                    if (!command_pressed)
                    {
                        command_pressed = consume_menu_button((sint32)((uint32)button_base + 13)) != 0;
                        result = 13;
                        if (!command_pressed)
                        {
                            command_pressed = consume_menu_button((sint32)((uint32)button_base + 11)) != 0;
                            result = 11;
                            if (!command_pressed)
                            {
                                command_pressed = consume_menu_button((sint32)((uint32)button_base + 9)) != 0;
                                result = 9;
                                if (!command_pressed)
                                {
                                    if (consume_menu_button((sint32)((uint32)button_base + 10) & 0xFE))
                                    {
                                        return 10;
                                    }
                                    else
                                    {
                                        command_pressed = consume_menu_button((sint32)((uint32)button_base + 8) & 0xF8) != 0;
                                        result = 8;
                                        if (!command_pressed)
                                            return (sint32)(0u - 1);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return result;
}

uint32 draw_menu_banner(uint32 y, const char *title, const char *subtitle)
{
    FUNCTION_MARKER(0x8008E65C, "FRONT.BIN");
    append_sprite(4953, 0, 0, 32, 64, 149, y, 0);
    append_sprite(4954, 0, 0, 32, 64, 181, y, 0);
    append_sprite(4955, 0, 0, 32, 64, 213, y, 0);
    if (!subtitle)
        return draw_front_centered(title, y + 11, 91, 15, 8, 0);
    draw_front_centered(title, y + 5, 91, 15, 8, 0);
    return draw_front_centered(subtitle, y + 17, 91, 15, 8, 0);
}

uint32 draw_password_entry(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x8008e828, "FRONT.BIN");
    if (menu->selected == item)
    {
        append_sprite(5270, 0, 0, 32, 0x40, 0x8b, 0x28, 0);
        append_sprite(5271, 0, 0, 32, 0x40, 0xab, 0x1e, 0);
        append_sprite(5272, 0, 0, 32, 0x20, 0xab, 0x5e, 0);
        append_sprite(5273, 0, 0, 32, 0x40, 0xcb, 0x20, 0);
        append_sprite(5274, 0, 0, 32, 0x10, 0xcb, 0x60, 0);
        append_sprite(5275, 0, 0, 16, 0x40, 0xeb, 0x32, 0);
        return draw_menu_banner(130, "Password", NULL);
    }
    return 0;
}

void refresh_bindings(FRONT_MENU *menu)
{
    FUNCTION_MARKER(0x80092e84, "FRONT.BIN");
    MENU_ITEM *item = menu->head;
    do
    {
        uint32 row = item->id;
        if (row < 18)
            item->value = binding_button(row / 9, row % 9);
        item = item->next;
    } while (item != menu->head);
}

uint32 show_password_result(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x80092928, "FRONT.BIN");
    char message[] = "Starting Level 00";
    uint8 level = (uint8)(level_code_match() + 1);
    native_pump();
    message[15] = (char)('0' + level / 10);
    message[16] = (char)('0' + level % 10);
    sound_play_resource(level ? 4859 : 4860, 255, 15, 15, 256, 0, 0);
    countdown_centiseconds = 250;
    while (1)
    {
        snapshot_controller_flags();
        begin_scene_view();
        update_sound_voices();
        music_update();
        draw_code_menu(menu);
        blur_code_wheel(menu, item);
        if (level)
        {
            if (consume_menu_button(14))
                break;
        }
        if (((sint32)countdown_centiseconds) <= 0)
            break;
        draw_front_centered(level ? message : "Incorrect Password", 128, 128, 128, 128, 0);
        while (frame_pending)
        {
            native_pump();
        }

        DrawSync(0);
        native_pump();
        pending_frame = drawing_frame;
        switch_frame_buffer();
        frame_pending = 1;
    }

    clear_button_edges();
    if (level)
    {
        item->flags &= ~1;
        game_session.player_count = (uint8)1;
        game_session.demo = (uint8)0;
        game_session.level = (uint8)((sint32)((uint32)level - 1));
        checkpoint_start_level();
    }
    else
    {
        focus_code_wheel(menu, item);
        item->flags |= 1;
    }
    return restart_menu_timeout();
}

static uint32 capture_binding_button(void)
{
    FUNCTION_MARKER(0x8009350c, "FRONT.BIN");
    if (consume_menu_button(4))
    {
        sound_play_resource(4861, 255, 15, 15, 0x100, 0, 0);
        return 4;
    }
    else if (consume_menu_button(6))
    {
        sound_play_resource(4861, 255, 15, 15, 0x100, 0, 0);
        return 6;
    }
    else if (consume_menu_button(10))
    {
        sound_play_resource(4861, 255, 15, 15, 0x100, 0, 0);
        return 10;
    }
    else if (consume_menu_button(8))
    {
        sound_play_resource(4861, 255, 15, 15, 0x100, 0, 0);
        return 8;
    }
    else if (consume_menu_button(12))
    {
        sound_play_resource(4861, 255, 15, 15, 0x100, 0, 0);
        return 12;
    }
    else if (consume_menu_button(14))
    {
        sound_play_resource(4861, 255, 15, 15, 0x100, 0, 0);
        return 14;
    }
    else if (consume_menu_button(15))
    {
        sound_play_resource(4861, 255, 15, 15, 0x100, 0, 0);
        return 15;
    }
    else if (consume_menu_button(13))
    {
        sound_play_resource(4861, 255, 15, 15, 0x100, 0, 0);
        return 13;
    }
    else if (consume_menu_button(11))
    {
        sound_play_resource(4861, 255, 15, 15, 0x100, 0, 0);
        return 11;
    }
    else if (consume_menu_button(9))
    {
        sound_play_resource(4861, 255, 15, 15, 0x100, 0, 0);
        return 9;
    }
    else
    {
        return (sint32)(0u - 1);
    }
}

uint32 edit_controls(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x800923d4, "FRONT.BIN");
    FRONT_MENU controls;
    FRONT_MENU *current = &controls;
    MENU_ITEM rows[9];
    uint32 waiting = 0;
    sint32 command;
    sound_play_resource(4860, 255, 15, 15, 0x100, 0, 0);
    init_menu(current, &controls_menu_template);
    for (uint32 i = 0; i < 9; ++i)
    {
        init_menu_item(&rows[i], &binding_entry);
        append_menu_item(current, &rows[i]);
        rows[i].id = i;
    }
    enter_menu(current);
    background_load(4765);
    do
    {
        snapshot_controller_flags();
        begin_scene_view();
        update_sound_voices();
        music_update();
        if (waiting)
        {
            command = capture_binding_button();
            current->draw(current);
            native_pump();
            if (command >= 0)
            {
                assign_binding(current->selected, command);
                command = -1;
                waiting = 0;
                current->selected->flags &= ~0x100;
                clear_button_edges();
            }
        }
        else
        {
            if (consume_menu_button(15))
                control_mappings[0] = default_controls;
            command = update_menu(&current);
            if (command >= 0)
            {
                command = -1;
                waiting = 1;
                current->draw(current);
                native_pump();
                clear_button_edges();
            }
            else if (command != -1)
                break;
        }
        draw_front_hints(HINT_CONTROLS);
        while (frame_pending)
        {
            native_pump();
        }
        DrawSync(0);
        native_pump();
        pending_frame = drawing_frame;
        switch_frame_buffer();
        frame_pending = 1;
    } while ((menu_timeout.enabled != 1 || (sint32)countdown_centiseconds > 0) && command == -1);
    leave_menu(current);
    release_menu(current);
    enter_menu(menu);
    return 0;
}
