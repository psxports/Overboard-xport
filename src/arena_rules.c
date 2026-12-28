#include <stdint.h>
#include <stdio.h>

#include "arena_rules.h"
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
#include "menu_actions.h"
#include "menu_controls.h"
#include "menu_layout.h"

static void draw_arena_panel(uint32 x, uint32 y, uint32 width, uint32 height)
{
    append_solid_quad(x, y, width, height, 196, 196, 196, 1);
}

ARENA_JOIN_PLAYER arena_join[CONTROL_PLAYERS];

static uint32 detect_arena_controllers(void)
{
    uint32 first = controller_multitap(0);
    native_pump();
    if (first)
        game_session.multitap_port = 1;
    else
    {
        uint32 second = controller_multitap(4);
        native_pump();
        game_session.multitap_port = second ? 2 : 0;
    }
    return game_session.multitap_port ? CONTROL_PLAYERS : 2;
}

static uint8 arena_controller_slot(uint32 player, uint32 port)
{
    if (!port)
        return (uint8)(4 * player);
    if (port == 2 && player > 0 && player < 4)
        return (uint8)(player + 4);
    return (uint8)player;
}

static void present_arena_frame(void)
{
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

static void refresh_binding_labels(uint32 player)
{
    for (uint32 row = 0; row < 9; ++row)
    {
        arena_join[player].buttons[row] = binding_button(player, row);
    }
}

static uint32 edit_arena_bindings(uint32 players)
{
    FUNCTION_MARKER(0x80098DFC, "FRONT.BIN");
    uint32 done = 0;
    for (uint32 i = 0; i < players; ++i)
    {
        ARENA_JOIN_PLAYER *entry = &arena_join[i];
        entry->editing = entry->option == JOIN_CONTROLS ? BIND_SELECT : BIND_LOCKED;
        entry->option = JOIN_START;
        entry->row = -1;
    }
    frame_set_callback(background_upload);
    do
    {
        players = detect_arena_controllers();
        uint32 port = game_session.multitap_port;
        present_arena_frame();
        snapshot_controller_flags();
        begin_scene_view();
        music_update();
        update_sound_voices();
        draw_arena_panel(40, 36, 304, 176);
        for (uint32 i = 0; i < players; ++i)
        {
            ARENA_JOIN_PLAYER *entry = &arena_join[i];
            uint8 slot = arena_controller_slot(i, port);
            game_session.controller[i] = slot;
            if (entry->editing == BIND_LOCKED)
            {
                uint32 action = arena_menu_action(slot);
                if (action == 5)
                    entry->editing = BIND_SELECT;
                else if (action == 7 && !i)
                    done = 1;
            }
            else if (entry->editing == BIND_WAIT)
            {
                uint32 button = read_binding_button(slot);
                if (button != UINT32_MAX)
                {
                    assign_arena_button(i, entry->row, button);
                    entry->editing = BIND_SELECT;
                }
            }
            else if (entry->editing == BIND_SELECT)
            {
                uint32 action = arena_menu_action(slot);
                switch (action)
                {
                    case 1:
                        entry->row = entry->row == -1 ? 8 : entry->row - 1;
                        break;
                    case 2:
                        entry->row = entry->row == 8 ? -1 : entry->row + 1;
                        break;
                    case 5:
                    case 8:
                        if (entry->row >= 0 && action == 5)
                        {
                            clear_button_edges();
                            entry->editing = BIND_WAIT;
                            break;
                        }
                        entry->row = -1;
                        entry->editing = BIND_LOCKED;
                        done = 1;
                        for (uint32 j = 0; j < players; ++j)
                        {
                            if (arena_join[j].editing != BIND_LOCKED)
                                done = 0;
                        }
                        break;
                    case 6:
                        control_mappings[i] = default_controls;
                        refresh_binding_labels(i);
                        break;
                    case 7:
                        done = 1;
                        break;
                }
            }
        }
        draw_binding_columns(players);
    } while (!done);
    return checkpoint_start_level();
}

static uint32 joined_players(uint32 players)
{
    uint32 count = 0;
    for (uint32 i = 0; i < players; ++i)
    {
        if (arena_join[i].status == JOIN_READY)
            ++count;
    }
    return count;
}

static uint32 arena_options_menu(void)
{
    FUNCTION_MARKER(0x80099AF4, "FRONT.BIN");

    enum
    {
        RULES,
        ARENA,
        WEAPONS
    };

    uint32 page = RULES;
    uint32 row = 0;
    uint32 weapon_row = 0;
    uint32 result;
    uint32 done = 0;
    clear_button_edges();
    do
    {
        while (frame_pending)
        {
            native_pump();
        }
        DrawSync(0);
        native_pump();
        pending_frame = drawing_frame;
        switch_frame_buffer();
        frame_pending = 1;
        snapshot_controller_flags();
        begin_scene_view();
        music_update();
        update_sound_voices();
        draw_arena_panel(40, 36, 132, 176);
        if (consume_menu_button(12))
        {
            if (page == RULES)
                done = 1;
            else
            {
                page = RULES;
                clear_button_edges();
            }
        }
        else if (page == ARENA)
        {
            if (consume_menu_button(7))
                arena_options.arena = arena_options.arena ? arena_options.arena - 1 : 9;
            else if (consume_menu_button(5))
                arena_options.arena = arena_options.arena == 9 ? 0 : arena_options.arena + 1;
        }
        else if (page == WEAPONS)
        {
            if (consume_menu_button(4))
                weapon_row = weapon_row ? weapon_row - 1 : 2;
            else if (consume_menu_button(6))
                weapon_row = weapon_row < 2 ? weapon_row + 1 : 0;
            else if (consume_menu_button(7))
            {
                if (weapon_row == 0)
                    arena_weapon = arena_weapon ? arena_weapon - 1 : 7;
                else if (weapon_row == 1)
                {
                    uint8 *level = &arena_options.weapon_level[arena_weapon];
                    *level = *level ? *level - 1 : 5;
                }
                else
                {
                    uint16 *ammo = &arena_options.ammo[arena_ammo_slot(arena_weapon)];
                    if ((sint16)*ammo > 0)
                        *ammo -= *ammo == 999 ? 49 : 50;
                }
            }
            else if (consume_menu_button(5))
            {
                if (weapon_row == 0)
                    arena_weapon = arena_weapon == 7 ? 0 : arena_weapon + 1;
                else if (weapon_row == 1)
                {
                    uint8 *level = &arena_options.weapon_level[arena_weapon];
                    *level = *level == 5 ? 0 : *level + 1;
                }
                else
                {
                    uint16 *ammo = &arena_options.ammo[arena_ammo_slot(arena_weapon)];
                    if ((sint16)*ammo < 999)
                    {
                        *ammo += 50;
                        if ((sint16)*ammo >= 1000)
                            *ammo = 999;
                    }
                }
            }
        }
        else if (consume_menu_button(4))
            row = row ? row - 1 : 5;
        else if (consume_menu_button(6))
            row = row < 5 ? row + 1 : 0;
        else if (consume_menu_button(14))
        {
            if (row >= 4)
            {
                page = row == 4 ? ARENA : WEAPONS;
                weapon_row = 0;
                clear_button_edges();
            }
        }
        else if (consume_menu_button(7))
        {
            switch (row)
            {
                case 0:
                    arena_options.wins = arena_options.wins == 1 ? 9 : arena_options.wins - 1;
                    break;
                case 1:
                    arena_options.timer = arena_options.timer ? arena_options.timer - 1 : 7;
                    break;
                case 2:
                    if (arena_options.survival == 1)
                        arena_options.survival = 0;
                    break;
                case 3:
                    if (arena_options.overlays == 1)
                        arena_options.overlays = 0;
                    break;
            }
        }
        else if (consume_menu_button(5))
        {
            switch (row)
            {
                case 0:
                    arena_options.wins = arena_options.wins == 9 ? 1 : arena_options.wins + 1;
                    break;
                case 1:
                    arena_options.timer = arena_options.timer == 7 ? 0 : arena_options.timer + 1;
                    break;
                case 2:
                    if (!arena_options.survival)
                        arena_options.survival = 1;
                    break;
                case 3:
                    if (!arena_options.overlays)
                        arena_options.overlays = 1;
                    break;
            }
        }
        draw_arena_page(page, row, weapon_row);
        HINT_SET panel;
        if (page == ARENA)
            panel = HINT_ARENA;
        else if (page == WEAPONS)
            panel = HINT_WEAPONS;
        else
            panel = row < 4 ? HINT_RULES : HINT_RULE_SELECT;
        result = draw_front_hints(panel);
    } while (!done);
    return result;
}

uint32 arena_join_menu(uint32 players)
{
    FUNCTION_MARKER(0x80098298, "FRONT.BIN");
    uint32 start = 0, cancel = 0, confirmed = 0;
    clear_button_edges();
    for (uint32 i = 0; i < players; ++i)
    {
        refresh_binding_labels(i);
    }
    controller_multitap(0);
    native_pump();
    controller_multitap(4);
    native_pump();
    background_load(4766);
    frame_set_callback(background_upload);
    players = detect_arena_controllers();
    for (uint32 i = 0; i < players; ++i)
    {
        arena_join[i].status = controller_slot_ready(players == 2 ? i * 4 : i) ? JOIN_SELECT : JOIN_ABSENT;
        arena_join[i].option = JOIN_START;
    }
    do
    {
        players = detect_arena_controllers();
        uint32 port = game_session.multitap_port;
        snapshot_controller_flags();
        begin_scene_view();
        draw_arena_panel(40, 36, 304, 190);
        music_update();
        update_sound_voices();
        for (uint32 i = 0; i < players; ++i)
        {
            ARENA_JOIN_PLAYER *entry = &arena_join[i];
            uint8 slot = arena_controller_slot(i, port);
            game_session.controller[i] = slot;
            uint32 action = arena_menu_action(slot);
            switch (action)
            {
                case 1:
                case 2:
                    if (entry->status != JOIN_SELECT)
                        break;
                    if (i)
                        entry->option = entry->option ? JOIN_START : JOIN_CONTROLS;
                    else if (action == 1)
                        entry->option = entry->option == JOIN_START ? JOIN_OPTIONS : entry->option - 1;
                    else
                        entry->option = entry->option == JOIN_OPTIONS ? JOIN_START : entry->option + 1;
                    break;
                case 5:
                    if (entry->option == JOIN_OPTIONS)
                        arena_options_menu();
                    else
                        entry->status = JOIN_READY;
                    break;
                case 7:
                    if (!i && entry->status == JOIN_READY && joined_players(players) >= 2)
                        confirmed = 1;
                    break;
                case 8:
                    if (entry->status == JOIN_READY)
                    {
                        entry->status = JOIN_SELECT;
                        if (joined_players(players) < 2)
                            confirmed = 0;
                    }
                    else if (!i)
                        cancel = 1;
                    break;
            }
        }
        if (confirmed)
        {
            uint32 edit = 0;
            game_session.selected_count = 0;
            for (uint32 i = 0; i < players; ++i)
            {
                if (arena_join[i].option == JOIN_CONTROLS)
                    edit = 1;
                game_session.selected[i] = arena_join[i].status == JOIN_READY;
                game_session.selected_count += game_session.selected[i];
            }
            if (edit)
            {
                edit_arena_bindings(players);
                for (uint32 i = 0; i < players; ++i)
                {
                    arena_join[i].option = JOIN_START;
                }
                confirmed = 0;
            }
            else
            {
                start = 1;
                game_session.player_count = CONTROL_PLAYERS;
            }
        }
        draw_arena_join(players);
        present_arena_frame();
    } while (!cancel && !start);
    checkpoint_start_level();
    return cancel ^ 1;
}

uint32 draw_audio_mode_entry(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x80091920, "FRONT.BIN");
    sint32 result;
    sint32 texture;
    sint32 width;
    if (menu->selected != item)
    {
        if ((sint32)item->value == 1)
        {
            append_sprite(5373, 0, 0, 32, 0x20, 0xf4, 0x24, 0);
            texture = 5374;
            width = 16;
        }
        else
        {
            result = 2;
            if (((sint32)item->value) < 2 || (sint32)item->value != 2)
                return result;
            append_sprite(5373, 0, 0, 32, 0x40, 0x114, 0x18, 0);
            append_sprite(5374, 0, 0, 16, 0x40, 0x134, 0x18, 0);
            append_sprite(5367, 0, 0, 32, 0x20, 0x154, 0x38, 0);
            append_sprite(5368, 0, 0, 32, 0x20, 0x12c, 0x58, 0);
            append_sprite(5369, 0, 0, 32, 0x20, 0x14c, 0x58, 0);
            texture = 5370;
            width = 32;
        }
        return append_sprite(texture, 0, 0, width, 0x10, 0x13e, 0x78, 0);
    }
    result = ((sint32)item->value) < 2;
    if ((sint32)item->value == 1)
    {
        append_sprite(5375, 0, 0, 32, 0x20, 0xf4, 0x24, 0);
        append_sprite(5376, 0, 0, 32, 0x40, 0x114, 0x18, 0);
        append_sprite(5377, 0, 0, 32, 0x40, 0x134, 0x18, 0);
        append_sprite(5378, 0, 0, 16, 0x20, 0x154, 0x38, 0);
        append_sprite(5379, 0, 0, 32, 0x20, 0x12c, 0x58, 0);
        append_sprite(5380, 0, 0, 32, 0x20, 0x14c, 0x58, 0);
        append_sprite(5381, 0, 0, 32, 0x10, 0x13e, 0x78, 0);
        append_sprite(5371, 0, 0, 32, 0x40, 0x137, 0x16, 0);
        append_sprite(5372, 0, 0, 16, 0x40, 0x157, 0x16, 0);
        return draw_menu_banner(20, "Sfx Mode", "Stereo");
    }
    else if (((sint32)item->value) >= 2)
    {
        result = 2;
        if ((sint32)item->value == 2)
        {
            append_sprite(5375, 0, 0, 32, 0x20, 0xf4, 0x24, 0);
            append_sprite(5376, 0, 0, 32, 0x40, 0x114, 0x18, 0);
            append_sprite(5377, 0, 0, 32, 0x40, 0x134, 0x18, 0);
            append_sprite(5378, 0, 0, 16, 0x20, 0x154, 0x38, 0);
            append_sprite(5379, 0, 0, 32, 0x20, 0x12c, 0x58, 0);
            append_sprite(5380, 0, 0, 32, 0x20, 0x14c, 0x58, 0);
            append_sprite(5381, 0, 0, 32, 0x10, 0x13e, 0x78, 0);
            append_sprite(5371, 0, 0, 32, 0x40, 0x137, 0x16, 0);
            append_sprite(5372, 0, 0, 16, 0x40, 0x157, 0x16, 0);
            append_sprite(5363, 0, 0, 32, 0x40, 0xf4, 0x1c, 0);
            append_sprite(5364, 0, 0, 32, 0x40, 0x114, 0x16, 0);
            append_sprite(5365, 0, 0, 32, 0x40, 0x134, 0x14, 0);
            append_sprite(5366, 0, 0, 32, 0x40, 0x154, 0x14, 0);
            return draw_menu_banner(20, "Sfx Mode", "Dolby");
        }
    }
    else if (!(sint32)item->value)
    {
        append_sprite(5375, 0, 0, 32, 0x40, 0x137, 0x16, 0);
        append_sprite(5376, 0, 0, 32, 0x40, 0x137, 0x16, 0);
        append_sprite(5377, 0, 0, 32, 0x40, 0x157, 0x16, 0);
        append_sprite(5378, 0, 0, 16, 0x40, 0xf4, 0x1c, 0);
        append_sprite(5379, 0, 0, 32, 0x40, 0x114, 0x16, 0);
        append_sprite(5380, 0, 0, 32, 0x40, 0x134, 0x14, 0);
        append_sprite(5381, 0, 0, 32, 0x40, 0x154, 0x14, 0);
        return draw_menu_banner(20, "Sfx Mode", "Mono");
    }
    return result;
}

uint32 draw_arena_rules(uint32 inactive, uint32 selected)
{
    FUNCTION_MARKER(0x8009A2E4, "FRONT.BIN");
    static const char *const labels[] = {"Wins", "Timer", "Survival", "Overlays", "Arena", "Weapons"};
    uint32 result = 0;
    for (uint32 row = 0; row < 6; ++row)
    {
        uint32 active = !inactive && selected == row;
        uint32 red = active ? 91 : 45;
        uint32 green = active ? 15 : 40;
        uint32 blue = active ? 8 : 22;
        uint32 y = 50 + 25 * row;
        result = draw_front_text(labels[row], 50, y, red, green, blue, 0);
        if (row >= 4)
        {
            if (active && row == 4)
                draw_arena_preview(1);
            if (active && row == 5)
                result = draw_weapon_preview(1, 0);
            continue;
        }
        char number[16];
        const char *value = number;
        if (!row)
        {
            snprintf(number, sizeof(number), "%d", (sint8)arena_options.wins);
            native_pump();
        }
        else if (row == 1)
        {
            sint32 timer = (sint8)arena_options.timer;
            if (timer)
            {
                sint32 seconds = 60 + (timer - 1) * 30;
                snprintf(number, sizeof(number), "%d:%02d", seconds / 60, seconds % 60);
            }
            else
                value = "Off";
            native_pump();
        }
        else
            value = (row == 2 ? arena_options.survival : arena_options.overlays) ? "On" : "Off";
        draw_front_text(value, 162 - front_text_width(value), y, red, green, blue, 0);
    }
    return result;
}
