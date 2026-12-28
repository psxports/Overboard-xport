#include <stdio.h>
#include <stdint.h>

#include "menu_actions.h"
#include "native_heap.h"
#include "heap_blocks.h"
#include "xport.h"
#include "session.h"
#include "scene_matrices.h"
#include "sound.h"
#include "controls.h"
#include "frame.h"
#include "background.h"
#include "native_card.h"
#include "menu.h"
#include "native_runtime.h"
#include "psx.h"
#include "archive_files.h"
#include "scene_graph.h"
#include "menu_controls.h"
#include "hud.h"
#include "menu_layout.h"
#include "model_render.h"

void close_main_menu(void)
{
    FUNCTION_MARKER(0x8008e138, "FRONT.BIN");
    release_menu_models();
}

uint32 focus_campaign(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x8008e198, "FRONT.BIN");
    return highlight_campaign(&front_models.main[0]);
}

void close_start_menu(void)
{
    FUNCTION_MARKER(0x8008e654, "FRONT.BIN");
}

uint32 show_adjust_hints(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x800920fc, "FRONT.BIN");
    uint32 result;
    active_hints = HINT_ADJUST;
    result = active_hints;
    return result;
}

static uint32 play_second_binding_choice(void)
{
    FUNCTION_MARKER(0x80093ab4, "FRONT.BIN");
    return sound_play_resource(4862, 255, 15, 15, 0x100, 0x0, 0x0);
}

static uint32 play_menu_binding_move(void)
{
    FUNCTION_MARKER(0x80093b74, "FRONT.BIN");
    return sound_play_resource(4858, 255, 15, 15, 0x100, 0x0, 0x0);
}

uint32 change_music_volume(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x800921d0, "FRONT.BIN");
    sint32 volume;
    volume = item->value;
    game_options.music_volume = (uint8)((sint32)((uint32)26 * (uint32)volume));
    return music_set_volume((sint32)((uint32)26 * (uint32)volume) & 0xFE);
}

uint32 consume_menu_button(uint32 index)
{
    FUNCTION_MARKER(0x800947ec, "FRONT.BIN");
    sint32 result;
    sint32 pressed;
    result = consume_button_edge(index);
    native_pump();
    pressed = result;
    if (result)
    {
        restart_menu_timeout();
        return pressed;
    }
    return result;
}

uint32 blur_options(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x8008e588, "FRONT.BIN");
    front_models.main[2].recoil = 250;
    front_models.main[2].phase = 3;
    return sound_play_resource(4848, 255, 25, 15, 0x100, 0x0, 0x0);
}

uint32 arena_ammo_slot(uint32 weapon_index)
{
    FUNCTION_MARKER(0x8009b4e4, "FRONT.BIN");
    sint32 result;
    switch (weapon_index)
    {
        case 0:

        case 1:
            result = 0;
            break;

        case 2:

        case 4:
            result = 2;
            break;

        case 3:
            result = 1;
            break;

        case 5:
            result = 3;
            break;

        case 6:
            result = 4;
            break;

        case 7:
            result = 3;
            break;

        default:
            return weapon_index < 8;
    }

    return result;
}

void attach_owned_menu(FRONT_MENU *menu, MENU_ITEM *item, FRONT_MENU *child)
{
    FUNCTION_MARKER(0x80098058, "FRONT.BIN");
    append_menu_item(menu, item);
    item->submenu = child;
    child->parent = menu;
    item->flags |= 0x200;
}

static void open_pair_config_menu(FRONT_MENU *menu)
{
    FUNCTION_MARKER(0x80092bc4, "FRONT.BIN");
    background_load(4764);
    frame_set_callback(background_upload);
    if (menu->selected->focus)
    {
        menu->selected->focus(menu, menu->selected);
        native_pump();
    }
}

static void link_shared_menu(FRONT_MENU *menu, MENU_ITEM *item, FRONT_MENU *child)
{
    FUNCTION_MARKER(0x8009810c, "FRONT.BIN");
    append_menu_item(menu, item);
    item->submenu = child;
    child->parent = menu;
    item->flags &= ~0x200;
}

static void release_menu_item(MENU_ITEM *item)
{
    FUNCTION_MARKER(0x80098168, "FRONT.BIN");
    if (item->flags & 0x200 && item->submenu)
    {
        release_menu(item->submenu);
        item->submenu = NULL;
    }
    release_pool_object(item->pool_charge);
    item->pool_charge = 0;
    native_pump();
}

uint32 change_effects_volume(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x80092214, "FRONT.BIN");
    sint32 volume;
    volume = item->value;
    game_options.effects_volume = (uint8)((sint32)((uint32)26 * (uint32)volume));
    sound_set_effects_volume((sint32)((uint32)26 * (uint32)volume) & 0xFE);
    native_pump();
    return sound_play_resource(4850, 255, 15, 15, 0x100, 0x0, 0x0);
}

void draw_code_menu(FRONT_MENU *menu)
{
    FUNCTION_MARKER(0x8009482c, "FRONT.BIN");
    draw_menu_entries(menu);
    model_queue_draw();
}

static uint32 read_vertical_command(void)
{
    FUNCTION_MARKER(0x800932a0, "FRONT.BIN");
    uint32 pressed;
    sint32 result;
    pressed = consume_menu_button(12) != 0;
    result = 2;
    if (!pressed)
    {
        pressed = consume_menu_button(5) != 0;
        result = 6;
        if (!pressed)
        {
            pressed = consume_menu_button(7) != 0;
            result = 7;
            if (!pressed)
            {
                pressed = consume_menu_button(4) != 0;
                result = 4;
                if (!pressed)
                {
                    pressed = consume_menu_button(6) != 0;
                    result = 5;
                    if (!pressed)
                        return (consume_menu_button(14) != 0) ? 0xA : 0;
                }
            }
        }
    }
    return result;
}

static uint32 start_two_player_arena(void)
{
    FUNCTION_MARKER(0x8008ed3c, "FRONT.BIN");
    game_session.player_count = (uint8)2;
    game_session.level = (uint8)(arena_options.arena + 20);
    sound_play_resource(4859, 255, 0, 15, 0x100, 0x0, 0x0);
    sound_play_resource(4862, 255, 30, 15, 0x100, 0x0, 0x0);
    checkpoint_start_level();
    native_pump();
    return 0;
}

uint32 highlight_wheel_symbol(CODE_WHEEL *wheel, uint32 symbol)
{
    FUNCTION_MARKER(0x80094918, "FRONT.BIN");
    uint32 handle = 4781 + 2 * symbol;
    scene_shape(wheel->shape)->model = handle;
    return handle;
}

uint32 draw_campaign_entry(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x8008e2dc, "FRONT.BIN");
    MENU_MODEL *model = &front_models.main[0];
    uint32 active = menu->selected == item;
    scene_shape(model->shape)->model = (active ? 4805 : 4788);
    scene_shape(scene_shape(model->shape)->child)->model = (active ? 4806 : 4789);
    return update_menu_model(model);
}

static void create_menu_model(uint32 index)
{
    FUNCTION_MARKER(0x8008db20, "FRONT.BIN");
    MENU_MODEL *model = &front_models.main[index];
    *model = (MENU_MODEL){0};
    model->pool_charge = allocate_pool_object(144);
    model->pan = 5 + 10 * index;
    SCENE_POSITION position = {2500 * index - 2500, (uint32)-1400, 2500};
    uint32 node_id = 4768 + 2 * index;
    model->scene = allocate_scene_object(0, 0);
    RESOURCE_SLOT *node = acquire_resource_by_id(node_id);
    model->node = create_node_tree(model->scene, node, 0);
    memory_release_reference(node);
    native_pump();
    RESOURCE_SLOT *shape = acquire_resource_by_id(node_id + 1);
    model->shape = create_shape_tree(model->scene, shape);
    memory_release_reference(shape);
    native_pump();
    set_node_position(model->node, position, 0);
    resolve_shape_links(model->shape);
    native_pump();
    uint32 child = scene_shape(model->shape)->child;
    model->pivot = scene_shape(child)->node;
    model->glow = scene_shape(child)->next;
}

void open_main_menu(FRONT_MENU *menu)
{
    FUNCTION_MARKER(0x8008e090, "FRONT.BIN");
    background_load(4760);
    frame_set_callback(background_upload);
    for (uint32 i = 0; i < 3; ++i)
    {
        create_menu_model(i);
    }
    if (menu->selected->focus)
    {
        menu->selected->focus(menu, menu->selected);
        native_pump();
    }
    active_hints = HINT_MAIN;
    set_menu_timeout(3000);
}

uint32 draw_new_game_entry(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x8008e780, "FRONT.BIN");
    if (menu->selected == item)
    {
        append_sprite(5284, 0, 0, 32, 0x40, 0x31, 0x8f, 0x0);
        append_sprite(5285, 0, 0, 32, 0x40, 0x51, 0x86, 0x0);
        return draw_menu_banner(130, "Start", "Game");
    }
    return 0;
}

static uint32 load_card_status(uint32 unused)
{
    FUNCTION_MARKER(0x80096E3C, "FRONT.BIN");

    return native_load_game() == 1 ? 0 : 1;
}

void release_menu(FRONT_MENU *menu)
{
    FUNCTION_MARKER(0x800981c8, "FRONT.BIN");
    MENU_ITEM *item = menu->head;
    if (item)
    {
        item->prev->next = NULL;
        while (item)
        {
            MENU_ITEM *next = item->next;
            release_menu_item(item);
            item = next;
        }
    }
    release_pool_object(menu->pool_charge);
    *menu = (FRONT_MENU){0};
    native_pump();
}

static void draw_join_player(uint32 player_index, uint32 player_count, uint32 waiting, uint32 join_status, uint32 selection)
{
    FUNCTION_MARKER(0x8009898c, "FRONT.BIN");
    sint32 right_texture;
    sint32 origin_x;
    sint32 result;
    sint32 left_texture;
    char *hint;
    char move[] = "Move", select_label[] = "Select", back[] = "Back", exit_label[] = "Exit";
    sint32 hint_x;
    sint32 hint_y;
    sint32 controls_requested;
    sint32 ready_count;
    const char *heading;
    origin_x = (uint32)(((sint32)((uint32)384 - (uint32)((sint32)(56 * player_count)))) >> 1) + (uint32)((sint32)(56 * player_index));
    if (waiting)
    {
        append_sprite(4998, 0, 0, 32, 64, (sint32)((uint32)origin_x - (uint32)6), 36, waiting != 0);
        append_sprite(4999, 0, 0, 32, 64, (sint32)((uint32)origin_x + (uint32)26), 36, waiting != 0);
        draw_join_option("Start", 0, origin_x, 100, 0);
        draw_join_option("Control", 0, origin_x, 124, 0);
        if (player_index)
            return;
        draw_join_option("Options", 0, origin_x, 148, 0);
    }
    else
    {
        if (join_status == 2)
        {
            switch (player_index)
            {
                case 0:
                    right_texture = 4995;
                    left_texture = 4994;
                    break;

                case 1:
                    right_texture = 4991;
                    left_texture = 4990;
                    break;

                case 2:
                    right_texture = 4993;
                    left_texture = 4992;
                    break;

                case 3:
                    right_texture = 4997;
                    left_texture = 4996;
                    break;

                case 4:
                    right_texture = 4989;
                    left_texture = 4988;
                    break;

                default:
                    /* The original has no sprite pair outside player slots 0 through 4 */
                    return;
            }

            append_sprite(left_texture, 0, 0, 32, 64, (sint32)((uint32)origin_x - (uint32)6), 36, 0);
            append_sprite(right_texture, 0, 0, 32, 64, (sint32)((uint32)origin_x + (uint32)26), 36, 0);
            draw_join_option("Ready...", 1, origin_x, 100, 1);
            hint = back;
            hint_x = origin_x;
            hint_y = 172;
        }
        else
        {
            append_sprite(4998, 0, 0, 32, 64, (sint32)((uint32)origin_x - (uint32)6), 36, waiting != 0);
            append_sprite(4999, 0, 0, 32, 64, (sint32)((uint32)origin_x + (uint32)26), 36, waiting != 0);
            draw_join_option("Start", 1, origin_x, 100, selection == 0);
            draw_join_option("Control", 1, origin_x, 124, selection == 1);
            draw_button_hint(8, move, origin_x, 172);
            draw_button_hint(4, select_label, origin_x, 188);
            result = selection ^ 2;
            if (player_index)
                return;
            draw_join_option("Options", 1, origin_x, 148, result == 0);
            hint = exit_label;
            hint_x = origin_x;
            hint_y = 204;
        }
        draw_button_hint(7, hint, hint_x, hint_y);
    }
    controls_requested = 0;
    if (!player_index)
    {
        ready_count = 0;
        for (uint32 i = 0; i < CONTROL_PLAYERS; ++i)
        {
            if (arena_join[i].status == JOIN_READY)
            {
                ++ready_count;
                if (arena_join[i].option == JOIN_CONTROLS)
                    controls_requested = 1;
            }
        }
        if (ready_count < 2)
        {
            heading = "Waiting for additional players...";
            if (!ready_count)
                heading = "Waiting for players...";
        }
        else if (arena_join[0].status == JOIN_READY)
        {
            heading = "Player 1 press 'Start' to begin game";
            if (controls_requested)
                heading = "Player 1 press 'Start' to define controls";
        }
        else
        {
            heading = "Waiting for player 1...";
        }
        draw_front_centered(heading, 20, 128, 128, 128, 0);
    }
    return;
}

void draw_arena_join(uint32 players)
{
    FUNCTION_MARKER(0x800988BC, "FRONT.BIN");
    for (uint32 i = 0; i < players; ++i)
    {
        ARENA_JOIN_PLAYER *entry = &arena_join[i];
        uint32 ready = controller_slot_ready(game_session.controller[i]);
        native_pump();
        draw_join_player(i, players, !ready, entry->status, entry->option);
        if (!ready)
            entry->status = JOIN_ABSENT;
        else if (entry->status == JOIN_ABSENT)
            entry->status = JOIN_SELECT;
    }
}

uint32 read_start_command(void)
{
    FUNCTION_MARKER(0x80093150, "FRONT.BIN");
    uint32 pressed;
    sint32 result;
    pressed = consume_menu_button(12) != 0;
    result = 2;
    if (!pressed)
    {
        if (consume_menu_button(5))
        {
            sound_play_resource(4856, 255, 15, 15, 0x100, 0x0, 0x0);
            return 5;
        }
        else if (consume_menu_button(7))
        {
            sound_play_resource(4856, 255, 15, 15, 0x100, 0x0, 0x0);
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

uint32 advance_code_wheel(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x80094a88, "FRONT.BIN");
    CODE_WHEEL *wheel = &front_models.wheels[item->id];
    if (wheel->spin)
        return wheel->spin;
    item->value = (sint32)item->value >= (sint32)item->maximum ? 0 : item->value + 1;
    sound_play_resource(4849, 128, (sint8)wheel->pan, 15, 256, 0, 0);
    wheel->spin = 1;
    wheel->requested = (uint8)item->value;
    return item->value;
}

static uint32 read_second_binding_command(void)
{
    FUNCTION_MARKER(0x8009341c, "FRONT.BIN");
    uint32 pressed;
    sint32 result;
    pressed = consume_menu_button(21) != 0;
    result = 6;
    if (!pressed)
    {
        pressed = consume_menu_button(23) != 0;
        result = 7;
        if (!pressed)
        {
            if (consume_menu_button(20))
            {
                sound_play_resource(4858, 255, 15, 15, 0x100, 0x0, 0x0);
                return 4;
            }
            else if (consume_menu_button(22))
            {
                sound_play_resource(4858, 255, 15, 15, 0x100, 0x0, 0x0);
                return 5;
            }
            else if (consume_menu_button(30))
            {
                sound_play_resource(4860, 255, 15, 15, 0x100, 0x0, 0x0);
                return 10;
            }
            else
            {
                return 0;
            }
        }
    }
    return result;
}

uint32 read_binding_command(void)
{
    FUNCTION_MARKER(0x8009331c, "FRONT.BIN");
    uint32 pressed;
    sint32 result;
    pressed = consume_menu_button(12) != 0;
    result = 2;
    if (!pressed)
    {
        pressed = consume_menu_button(5) != 0;
        result = 6;
        if (!pressed)
        {
            pressed = consume_menu_button(7) != 0;
            result = 7;
            if (!pressed)
            {
                if (consume_menu_button(4))
                {
                    sound_play_resource(4857, 255, 15, 15, 0x100, 0x0, 0x0);
                    return 4;
                }
                else if (consume_menu_button(6))
                {
                    sound_play_resource(4857, 255, 15, 15, 0x100, 0x0, 0x0);
                    return 5;
                }
                else if (consume_menu_button(14))
                {
                    sound_play_resource(4859, 255, 15, 15, 0x100, 0x0, 0x0);
                    return 10;
                }
                else
                {
                    return 0;
                }
            }
        }
    }
    return result;
}

void open_options_menu(FRONT_MENU *menu)
{
    FUNCTION_MARKER(0x8008edd0, "FRONT.BIN");
    background_load(4761);
    frame_set_callback(background_upload);
    if (menu->selected->focus)
    {
        menu->selected->focus(menu, menu->selected);
        native_pump();
    }
    MENU_ITEM *effects = menu->head->next->next;
    menu->head->value = game_options.difficulty;
    effects->value = game_options.effects_volume / 26;
    effects->next->value = game_options.music_volume / 26;
    effects->next->next->value = game_options.audio_mode;
}

void assign_arena_button(uint32 player, uint32 row, uint32 button)
{
    FUNCTION_MARKER(0x800999D8, "FRONT.BIN");
    CONTROL_MAPPING *mapping = &control_mappings[player];
    uint32 *buttons = arena_join[player].buttons;
    for (uint32 i = 0; i < 9; ++i)
    {
        if (buttons[i] == button)
        {
            buttons[i] = buttons[row];
            mapping->button[binding_action(i)] = buttons[row];
        }
    }
    buttons[row] = button;
    mapping->button[binding_action(row)] = button;
}

uint32 draw_controls_entry(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x8008f684, "FRONT.BIN");
    if (menu->selected == item)
    {
        append_sprite(5301, 0, 0, 32, 0x40, 0x35, 0x16, 0x0);
        append_sprite(5302, 0, 0, 32, 0x40, 0x55, 0x16, 0x0);
        append_sprite(5303, 0, 0, 32, 0x40, 0x75, 0x16, 0x0);
        append_sprite(5304, 0, 0, 32, 0x40, 0x35, 0x56, 0x0);
        append_sprite(5305, 0, 0, 32, 0x40, 0x55, 0x56, 0x0);
        append_sprite(5306, 0, 0, 32, 0x10, 0x75, 0x56, 0x0);
        return draw_menu_banner(20, "Controls", NULL);
    }
    return 0;
}

static uint32 save_card_status(uint32 unused)
{
    FUNCTION_MARKER(0x80096EDC, "FRONT.BIN");

    return native_save_game() == 1 ? 0 : 1;
}

uint32 draw_card_entry(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x8008e998, "FRONT.BIN");
    if (menu->selected == item)
    {
        append_sprite(5276, 0, 0, 32, 0x40, 0xe9, 0x94, 0x0);
        append_sprite(5277, 0, 0, 32, 0x40, 0x109, 0x94, 0x0);
        append_sprite(5278, 0, 0, 32, 0x40, 0x129, 0x94, 0x0);
        append_sprite(5279, 0, 0, 32, 0x40, 0x117, 0x54, 0x0);
        append_sprite(5280, 0, 0, 32, 0x40, 0x137, 0x54, 0x0);
        append_sprite(5281, 0, 0, 16, 0x40, 0x157, 0x45, 0x0);
        append_sprite(5282, 0, 0, 32, 0x10, 0x126, 0x44, 0x0);
        append_sprite(5283, 0, 0, 16, 0x10, 0x146, 0x44, 0x0);
        return draw_menu_banner(130, "Memory", "Card");
    }
    return 0;
}

void create_code_wheel(uint32 index, uint32 symbol)
{
    FUNCTION_MARKER(0x8009b540, "FRONT.BIN");
    CODE_WHEEL *wheel = &front_models.wheels[index];
    *wheel = (CODE_WHEEL){0};
    wheel->pool_charge = allocate_pool_object(164);
    wheel->scene = allocate_scene_object(0, 0);
    if (!wheel->scene)
        return;
    wheel->node = create_default_node(wheel->scene, 0);
    if (!wheel->node)
        return;
    wheel->shape = create_default_shape(wheel->scene);
    if (!wheel->shape)
        return;
    scene_object(wheel->node)->identifier = 0x10000001;
    scene_shape(wheel->shape)->node_id = 0x10000001;
    wheel->pan = (uint8)(6 * index);
    wheel->requested = (uint8)symbol;
    wheel->position.x = 3000 * index - 7500;
    wheel->position.y = 7000;
    uint32 random = continuous_random15();
    native_pump();
    wheel->position.z = 12000;
    wheel->position.y += 1000 - (random & 0x7D0);
    wheel->angle = (symbol & 1) ? (uint32)-32768 : 0;
    wheel->rebound = 40;
    set_node_position(wheel->node, wheel->position, 0);
    resolve_shape_links(wheel->shape);
    native_pump();
    MATRIX basis = identity_q14;
    rotate_basis(&basis, ROTATE_X, (uint16)wheel->angle);
    native_pump();
    set_node_basis(wheel->node, &basis);
    init_wheel_symbol(wheel, symbol);
}

uint32 update_code_wheel(CODE_WHEEL *wheel, uint32 active)
{
    FUNCTION_MARKER(0x8009b94c, "FRONT.BIN");
    if (wheel->spin == 1 || wheel->spin == 2)
    {
        wheel->angle += wheel->spin == 1 ? 2048 : (uint32)-2048;
        uint32 phase = wheel->angle & 0x7fff;
        if (!phase)
            wheel->spin = 0;
        else if (phase == 0x4000)
            change_wheel_symbol(wheel, wheel->requested, active);
    }
    wheel->position.y += wheel->velocity;
    if ((sint32)wheel->position.y >= -3750)
        wheel->velocity -= 25;
    else
    {
        wheel->position.y = -3750;
        uint32 impact = 0 - wheel->velocity;
        if (wheel->rebound == 80)
        {
            if (impact / 3 > 0)
                sound_play_resource(4845, impact / 3, (sint8)wheel->pan, 15, 256, 0, 0);
            wheel->velocity = 500;
        }
        else
        {
            wheel->velocity = impact;
            if ((sint32)impact >= 26)
                sound_play_resource(4845, (sint32)impact / 3, (sint8)wheel->pan, 15, 256, 0, 0);
        }
        sint32 velocity = (sint32)(wheel->velocity * wheel->rebound) / 100;
        wheel->velocity = velocity < 26 ? 0 : (uint32)velocity;
    }
    MATRIX basis = identity_q14;
    rotate_basis(&basis, ROTATE_Y, (uint16)wheel->angle);
    native_pump();
    set_node_basis(wheel->node, &basis);
    set_node_position(wheel->node, wheel->position, 0);
    return draw_shape(wheel->shape, 0, 0);
}

static uint32 capture_second_binding_button(void)
{
    FUNCTION_MARKER(0x80093780, "FRONT.BIN");
    if (consume_menu_button(20))
    {
        sound_play_resource(4862, 255, 15, 15, 0x100, 0x0, 0x0);
        return 20;
    }
    else if (consume_menu_button(22))
    {
        sound_play_resource(4862, 255, 15, 15, 0x100, 0x0, 0x0);
        return 22;
    }
    else if (consume_menu_button(26))
    {
        sound_play_resource(4862, 255, 15, 15, 0x100, 0x0, 0x0);
        return 26;
    }
    else if (consume_menu_button(24))
    {
        sound_play_resource(4862, 255, 15, 15, 0x100, 0x0, 0x0);
        return 24;
    }
    else if (consume_menu_button(28))
    {
        sound_play_resource(4862, 255, 15, 15, 0x100, 0x0, 0x0);
        return 28;
    }
    else if (consume_menu_button(30))
    {
        sound_play_resource(4862, 255, 15, 15, 0x100, 0x0, 0x0);
        return 30;
    }
    else if (consume_menu_button(31))
    {
        sound_play_resource(4862, 255, 15, 15, 0x100, 0x0, 0x0);
        return 31;
    }
    else if (consume_menu_button(29))
    {
        sound_play_resource(4862, 255, 15, 15, 0x100, 0x0, 0x0);
        return 29;
    }
    else if (consume_menu_button(27))
    {
        sound_play_resource(4862, 255, 15, 15, 0x100, 0x0, 0x0);
        return 27;
    }
    else if (consume_menu_button(25))
    {
        sound_play_resource(4862, 255, 15, 15, 0x100, 0x0, 0x0);
        return 25;
    }
    else
    {
        return (sint32)(0u - 1);
    }
}

uint32 draw_arena_preview(uint32 inactive)
{
    FUNCTION_MARKER(0x8009AB74, "FRONT.BIN");
    append_solid_quad(212, 36, 132, 176, 196, 196, 196, 1);
    native_pump();
    char label[16];
    snprintf(label, sizeof(label), "Arena %d", (sint8)arena_options.arena + 1);
    native_pump();
    if (arena_options.arena >= 10)
        return 0;
    uint32 texture = 4880 + arena_options.arena * 2;
    if (inactive)
    {
        append_tinted_sprite(texture, 0, 0, 64, 64, 230, 50, 45, 40, 22, 0);
        append_tinted_sprite(texture + 1, 0, 0, 32, 64, 294, 50, 45, 40, 22, 0);
    }
    else
    {
        append_sprite(texture, 0, 0, 64, 64, 230, 50, 0);
        append_sprite(texture + 1, 0, 0, 32, 64, 294, 50, 0);
    }
    return draw_front_text(label, 278 - front_text_width(label) / 2, 120, inactive ? 45 : 91, inactive ? 40 : 15, inactive ? 22 : 8, 0);
}

uint32 update_menu_model(MENU_MODEL *model)
{
    FUNCTION_MARKER(0x8008dd94, "FRONT.BIN");
    switch (model->phase)
    {
        case 1:
            model->angle += 2500;
            if ((sint32)model->angle > 19000)
            {
                model->angle = 19000;
                model->phase = 2;
            }
            break;
        case 3:
            model->angle -= model->recoil;
            model->recoil += 1000;
            if ((sint32)model->angle <= 0)
            {
                model->angle = 0;
                model->phase = 4;
            }
            break;
        case 4:
            model->recoil = (sint32)model->recoil / 4;
            model->angle = model->recoil;
            model->phase = 5;
            break;
        case 5:
        {
            model->angle = 0;
            model->phase = (sint32)model->recoil < 11 ? 0 : 4;
            sint32 volume = (sint32)(255 * model->recoil) / 1812;
            if (volume - 1u < 255)
                sound_play_resource(4846, volume, model->pan, 15, 256, 0, 0);
            break;
        }
    }
    MATRIX basis = identity_q14;
    rotate_basis(&basis, ROTATE_X, (uint16)model->angle);
    native_pump();
    set_node_basis(model->pivot, &basis);
    scene_reset_lights(0, 0, 0);
    scene_add_light(menu_light, 255, 2, 255, 255, 255);
    if ((sint32)model->angle > 0)
    {
        uint32 flicker = continuous_random15();
        native_pump();
        sint32 light = (sint32)model->angle / 75 - 31 + (sint32)(flicker & 63);
        if (light >= 256)
            light = 255;
        if (light < 0)
            light = 0;
        sint16 intensity = (sint16)((sint32)model->angle / 160 - 15 + (sint32)(flicker & 31));
        if (intensity < 5)
            intensity = 5;
        set_shape_scale(model->glow, intensity);
        native_pump();
        scene_add_light(menu_fill_light, (sint16)light, 2, 255, 255, 0);
    }
    if ((sint32)model->angle < 500)
        scene_shape(model->glow)->attachment = !scene_shape(model->glow)->attachment;
    draw_shape(model->shape, 0, 3);
    if ((sint32)model->angle < 500)
        scene_shape(model->glow)->attachment = !scene_shape(model->glow)->attachment;
    return model_queue_draw();
}

uint32 draw_weapon_preview(uint32 inactive, uint32 selected)
{
    FUNCTION_MARKER(0x8009AE68, "FRONT.BIN");

    static const struct
    {
        uint32 texture;
        const char *label;
    } weapons[] = {
        {4964, "Front Cannon" },
        {4956, "Broadsides"   },
        {4960, "Depth Charge" },
        {4980, "Rockets"      },
        {4984, "Mines"        },
        {4976, "Oil Slick"    },
        {4972, "Lightning"    },
        {4968, "Flame Thrower"},
    };

    append_solid_quad(212, 36, 132, 176, 196, 196, 196, 1);
    native_pump();
    if (arena_weapon >= 8)
        return 0;
    uint32 active = !inactive && !selected;
    uint32 texture = weapons[arena_weapon].texture + (active ? 0 : 2);
    const char *name = weapons[arena_weapon].label;
    native_pump();
    append_sprite(texture, 0, 0, 32, 64, 246, 50, 0);
    append_sprite(texture + 1, 0, 0, 32, 64, 278, 50, 0);
    draw_front_text(name, 278 - front_text_width(name) / 2, 120, active ? 91 : 45, active ? 15 : 40, active ? 8 : 22, 0);
    uint32 result = 0;
    for (uint32 row = 1; row <= 2; ++row)
    {
        uint32 highlighted = !inactive && selected == row;
        uint32 red = highlighted ? 91 : 45;
        uint32 green = highlighted ? 15 : 40;
        uint32 blue = highlighted ? 8 : 22;
        uint32 y = 120 + 30 * row;
        draw_front_text(row == 1 ? "Weapon" : "Ammo", 222, y, red, green, blue, 0);
        char value[16];
        if (row == 1)
        {
            sint8 level = (sint8)arena_options.weapon_level[arena_weapon];
            if (level)
                snprintf(value, sizeof(value), "%d", level);
            else
                snprintf(value, sizeof(value), "Off");
        }
        else
        {
            uint32 slot = arena_ammo_slot(arena_weapon);
            snprintf(value, sizeof(value), "%d", (sint16)arena_options.ammo[slot]);
        }
        native_pump();
        result = draw_front_text(value, 334 - front_text_width(value), y, red, green, blue, 0);
    }
    return result;
}

uint32 draw_music_entry(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x80091274, "FRONT.BIN");
    sint32 result = 0;
    sint32 foreground_texture;
    sint32 foreground_width;
    sint32 shadow_texture;
    if (menu->selected == item)
    {
        append_sprite(5344, 0, 0, 32, 0x40, 0x103, 0x6a, 0x0);
        append_sprite(5345, 0, 0, 32, 0x40, 0xef, 0xaa, 0x0);
        append_sprite(5346, 0, 0, 32, 0x40, 0x10f, 0xaa, 0x0);
        switch (item->value)
        {
            case 0:
                foreground_texture = 5330;
                foreground_width = 32;
                goto LABEL_13;

            case 1:
                foreground_texture = 5331;
                foreground_width = 32;
                goto LABEL_13;

            case 2:
                foreground_texture = 5332;
                foreground_width = 32;
                goto LABEL_13;

            case 3:
                foreground_texture = 5333;
                foreground_width = 32;
                goto LABEL_13;

            case 4:
                append_sprite(5334, 0, 0, 32, 0x40, 0x107, 0x6a, 0x0);
                foreground_texture = 5335;
                foreground_width = 32;
                goto LABEL_13;

            case 5:
                foreground_texture = 5336;
                foreground_width = 32;
                goto LABEL_13;

            case 6:
                foreground_texture = 5337;
                foreground_width = 32;
                goto LABEL_13;

            case 7:
                append_sprite(5338, 0, 0, 32, 0x40, 0x10a, 0x6e, 0x0);
                foreground_texture = 5339;
                foreground_width = 16;
                goto LABEL_13;

            case 8:
                append_sprite(5340, 0, 0, 32, 0x40, 0x10a, 0x6e, 0x0);
                foreground_texture = 5341;
                foreground_width = 16;
                goto LABEL_13;

            case 9:
                append_sprite(5342, 0, 0, 16, 0x40, 0x10a, 0x6e, 0x0);
                foreground_texture = 5343;
                foreground_width = 32;
            LABEL_13:
                append_sprite(foreground_texture, 0, 0, foreground_width, 0x20, 0x118, 0x68, 0x0);

                break;

            default:
                return draw_menu_banner(20, "Music", "Volume");
        }

        return draw_menu_banner(20, "Music", "Volume");
    }
    else
    {
        switch (item->value)
        {
            case 0:
                append_sprite(5347, 0, 0, 16, 0x40, 0x106, 0x6b, 0x0);
                shadow_texture = 5348;
                goto LABEL_26;

            case 1:
                append_sprite(5349, 0, 0, 32, 0x40, 0x104, 0x6b, 0x0);
                shadow_texture = 5350;
                goto LABEL_26;

            case 2:
                append_sprite(5351, 0, 0, 32, 0x40, 0x106, 0x6a, 0x0);
                shadow_texture = 5352;
                goto LABEL_26;

            case 3:
                append_sprite(5353, 0, 0, 32, 0x40, 0x106, 0x6a, 0x0);
                shadow_texture = 5354;
                goto LABEL_26;

            case 4:
                append_sprite(5355, 0, 0, 32, 0x40, 0x106, 0x6a, 0x0);
                shadow_texture = 5356;
                goto LABEL_26;

            case 5:
                shadow_texture = 5357;
                goto LABEL_26;

            case 6:
                shadow_texture = 5358;
                goto LABEL_26;

            case 7:
                shadow_texture = 5359;
                goto LABEL_26;

            case 8:
                shadow_texture = 5360;
                goto LABEL_26;

            case 9:
                append_sprite(5361, 0, 0, 16, 0x40, 0x107, 0x6e, 0x0);
                shadow_texture = 5362;
            LABEL_26:
                result = append_sprite(shadow_texture, 0, 0, 32, 0x20, 0x117, 0x69, 0x0);

                break;

            default:
                return result;
        }
    }
    return result;
}

uint32 draw_difficulty_entry(FRONT_MENU *menu, MENU_ITEM *item)
{
    FUNCTION_MARKER(0x8008eef4, "FRONT.BIN");
    sint32 result;
    sint32 texture;
    sint32 width;
    if (menu->selected != item)
    {
        if ((sint32)item->value == 1)
        {
            append_sprite(5298, 0, 0, 32, 0x40, 0x48, 0x8e, 0x0);
            texture = 5299;
            width = 16;
        }
        else
        {
            result = 2;
            if (((sint32)item->value) < 2 || (sint32)item->value != 2)
                return result;
            append_sprite(5298, 0, 0, 32, 0x40, 0x48, 0x8e, 0x0);
            append_sprite(5299, 0, 0, 16, 0x40, 0x68, 0x8e, 0x0);
            texture = 5300;
            width = 32;
        }
        return append_sprite(texture, 0, 0, width, 0x40, 0x16, 0x8b, 0x0);
    }
    result = ((sint32)item->value) < 2;
    if ((sint32)item->value == 1)
    {
        append_sprite(5286, 0, 0, 32, 0x40, 0x16, 0x8b, 0x0);
        append_sprite(5287, 0, 0, 32, 0x40, 0x36, 0x8b, 0x0);
        append_sprite(5288, 0, 0, 32, 0x40, 0x56, 0x8b, 0x0);
        append_sprite(5289, 0, 0, 32, 0x40, 0x76, 0x8b, 0x0);
        append_sprite(5290, 0, 0, 16, 0x40, 0x96, 0x8b, 0x0);
        append_sprite(5291, 0, 0, 32, 0x20, 0x16, 0xcb, 0x0);
        append_sprite(5292, 0, 0, 32, 0x20, 0x36, 0xcb, 0x0);
        append_sprite(5293, 0, 0, 32, 0x20, 0x56, 0xcb, 0x0);
        append_sprite(5294, 0, 0, 32, 0x20, 0x76, 0xcb, 0x0);
        append_sprite(5295, 0, 0, 32, 0x40, 0x4b, 0x8d, 0x0);
        append_sprite(5296, 0, 0, 16, 0x40, 0x6b, 0x8d, 0x0);
        return draw_menu_banner(20, "Difficulty", "Medium");
    }
    else if (((sint32)item->value) >= 2)
    {
        result = 2;
        if ((sint32)item->value == 2)
        {
            append_sprite(5286, 0, 0, 32, 0x40, 0x16, 0x8b, 0x0);
            append_sprite(5287, 0, 0, 32, 0x40, 0x36, 0x8b, 0x0);
            append_sprite(5288, 0, 0, 32, 0x40, 0x56, 0x8b, 0x0);
            append_sprite(5289, 0, 0, 32, 0x40, 0x76, 0x8b, 0x0);
            append_sprite(5290, 0, 0, 16, 0x40, 0x96, 0x8b, 0x0);
            append_sprite(5291, 0, 0, 32, 0x20, 0x16, 0xcb, 0x0);
            append_sprite(5292, 0, 0, 32, 0x20, 0x36, 0xcb, 0x0);
            append_sprite(5293, 0, 0, 32, 0x20, 0x56, 0xcb, 0x0);
            append_sprite(5294, 0, 0, 32, 0x20, 0x76, 0xcb, 0x0);
            append_sprite(5295, 0, 0, 32, 0x40, 0x4b, 0x8d, 0x0);
            append_sprite(5296, 0, 0, 16, 0x40, 0x6b, 0x8d, 0x0);
            append_sprite(5297, 0, 0, 32, 0x40, 0x50, 0xac, 0x0);
            return draw_menu_banner(20, "Difficulty", "Hard");
        }
    }
    else if (!(sint32)item->value)
    {
        append_sprite(5286, 0, 0, 32, 0x40, 0x36, 0x8b, 0x0);
        append_sprite(5287, 0, 0, 32, 0x40, 0x56, 0x8b, 0x0);
        append_sprite(5288, 0, 0, 32, 0x40, 0x76, 0x8b, 0x0);
        append_sprite(5289, 0, 0, 32, 0x40, 0x96, 0x8b, 0x0);
        append_sprite(5290, 0, 0, 16, 0x20, 0x16, 0xcb, 0x0);
        append_sprite(5291, 0, 0, 32, 0x20, 0x36, 0xcb, 0x0);
        append_sprite(5292, 0, 0, 32, 0x20, 0x56, 0xcb, 0x0);
        append_sprite(5293, 0, 0, 32, 0x20, 0x76, 0xcb, 0x0);
        append_sprite(5294, 0, 0, 32, 0x40, 0x4f, 0xaa, 0x0);
        return draw_menu_banner(20, "Difficulty", "Easy");
    }
    return result;
}

uint32 load_front_checkpoint(void)
{
    FUNCTION_MARKER(0x80095094, "FRONT.BIN");
    /* Load directly without the original memory-card manager */
    if (native_load_game() != 1)
        return 0;
    return game_session.level != 0;
}
