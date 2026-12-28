#include "player_controls.h"
#include "scene_matrices.h"
#include "collision_slots.h"
#include "weapons.h"
#include "sound.h"
#include "actor_slots.h"
#include "game_camera.h"
#include "native_runtime.h"
#include "session.h"
#include "results.h"
#include "fixed_angles.h"
#include "psx.h"
#include "heap_blocks.h"
#include "xport.h"
#include "sprite_packets.h"
#include "actors.h"
#include "actor_lifecycle.h"
#include "player_ship.h"
#include "actor_damage.h"
#include "particle_effects.h"
#include "terrain_render.h"
#include "contact_response.h"
#include "actor_setup.h"
#include "collectibles.h"

static int weapon_has_ammo(const PLAYER_INVENTORY *inventory, uint32 index)
{
    if (!inventory->owned[index])
        return 0;
    const WEAPON_DEFINITION *weapon = &weapons[index];
    return ((sint16)inventory->ammo[weapon->ammo]) >= weapon->levels[(sint8)inventory->level[index]].cost;
}

uint32 apply_player_controls(uint32 object, uint32 input_word, uint32 time)
{
    FUNCTION_MARKER(0x800b07e4, "GAME.BIN");
    ACTOR_PARTS *parts = &scene_entry(object)->parts;
    PLAYER_INVENTORY *inventory = &parts->inventory;
    PLAYER_STATE *stats = &parts->player;
    ACTOR_WEAPON *weapon = actor_weapon(object);
    ACTOR_HEADING *motion = actor_heading(object);
    uint32 ready;
    sint32 fired;
    sint32 thrust_bonus;
    const ACTOR_MODEL *model;
    sint32 turn_delta;
    sint32 result;
    sint32 elapsed;
    sint32 voice_handle;
    ACTOR_FIRE *fire = &scene_entry(object)->fire;
    sint32 engine_volume;
    uint32 point_busy;
    sint32 sound_node;
    sint32 initial_volume;
    sint32 remaining_time;
    uint32 buttons;
    sint32 target_speed;
    sint16 pitch_rate;
    sint32 initial_rate;
    sint32 previous_rate;
    sint16 increased_rate;
    sint32 turn_rate;
    sint32 left_drift;
    sint16 decreased_drift;
    sint32 right_drift;
    sint16 increased_drift;
    sint32 damped_drift;
    sint32 remaining_drift;
    sint32 turn_magnitude;
    sint32 turn_product;
    sint32 reverse_product;
    sint16 wake_angle;
    sint32 previous_attempts;
    sint32 previous_weapon;
    sint16 previous_angle;
    sint32 next_attempts;
    sint32 next_weapon;
    sint16 next_angle;
    sint32 selection_mask;
    sint32 old_selection;
    sint8 selected_weapon;
    sint32 new_selection;
    sint32 terrain_handle;
    sint32 secondary_owner;
    sint32 secondary_point;
    sint32 secondary_shots;
    sint32 muzzle_count;
    sint32 shot_time;
    sint32 secondary_charge;
    sint32 primary_shots;
    sint32 primary_owner;
    sint32 primary_point;
    sint32 primary_charge;
    sint32 attachment_owner;
    sint32 drift_magnitude;

    const ACTOR_MOTION *drive;
    sint32 wake_speed;
    fired = 0;
    thrust_bonus = 0;
    model = actor_model(object);
    turn_delta = 0;
    if (game_session.player_count == 1)
    {
        refresh_terrain_window(object, time);
        native_pump();
    }
    result = scene_entry(object)->last_update;
    elapsed = time - result;
    drive = model->motion;
    if (time != (uint32)result)
    {
        if (!require_actor_slot(object)->health)
        {
            if ((sint32)parts->state != 3 && (sint32)parts->state != 22 && (sint32)parts->state != 20)
            {
                uint32 angle_roll = scene_random15();
                native_pump();
                stats->sink_angle = (uint16)angle_roll;
                uint32 speed_roll = scene_random15();
                native_pump();
                stats->sink_rate = (uint16)((speed_roll & 0x1FFF) + 4096);
                begin_player_sinking(object, time);
                native_pump();
            }
        }
        voice_handle = parts->voice;
        if (voice_handle < 0)
        {
            initial_volume = ((sint32)motion->speed) >> 7;
            if (((sint32)motion->speed) < 1001)
            {
                remaining_time = parts->timer - elapsed;
                parts->timer = remaining_time;
                if (remaining_time < 0)
                {
                    sound_play_resource(1081, 32, 15, 15, 256, 0, 0);
                    parts->timer += 2500;
                }
            }
            else
            {
                uint32 spatial_voice = sound_play_at_node(1082, initial_volume, 256, scene_entry(object)->node, time, 1);
                native_pump();
                parts->voice = (sint16)spatial_voice;
                stats->engine_sound = 1082;
            }
        }
        else
        {
            if (fire->pool_charge)
            {
                sound_update_at_node(voice_handle, scene_entry(object)->node, (uint8)((sint32)((fire->expires - time) << 7) / 32000), time);
                native_pump();
                goto LABEL_22;
            }
            engine_volume = 128;
            if (stats->engine_sound == 1082)
            {
                engine_volume = ((sint32)motion->speed) >> 7;
                if (((sint32)motion->speed) < 1001)
                {
                    sound_stop_voice(voice_handle);
                    native_pump();
                    parts->voice = -1;
                    goto LABEL_22;
                }
                sound_node = scene_entry(object)->node;
            }
            else
            {
                sound_node = scene_entry(object)->node;
            }
            sound_update_at_node(voice_handle, sound_node, engine_volume, time);
            native_pump();
        }
    LABEL_22:

        buttons = input_word;
        if (object == game_camera.target_object)
            update_game_camera(time);
        update_node_basis(scene_node(scene_entry(object)->node));
        wake_speed = (uint16)refined_sqrt(stats->velocity[0] * stats->velocity[0] + stats->velocity[2] * stats->velocity[2]);
        if ((sint32)time < (sint32)motion->resume_time)
        {
        LABEL_94:;

            wake_angle = (sint16)angle_atan2(stats->velocity[2], stats->velocity[0]);
            if ((sint32)stats->collision_time != 0 && (sint32)(time - (sint32)stats->collision_time) >= 101)
            {
                stats->collision_time = 0;
                release_collision_shape(scene_entry(object)->collision);
                setup_actor_collision(object, time, NULL);
            }
            if (!inventory->ammo[0] && (sint32)inventory->reload[0] < (sint32)time)
                ++inventory->ammo[0];
            if (!inventory->ammo[1] && (sint32)inventory->reload[1] < (sint32)time)
                ++inventory->ammo[1];
            if ((buttons & 0x80) != 0)
            {
                previous_attempts = 0;
                previous_weapon = (sint8)weapon->type;
                do
                {
                    if ((sint8)inventory->selection != (sint8)weapon->type)
                        break;
                    previous_weapon = weapon_selector[previous_weapon].previous;
                    if (weapon_has_ammo(inventory, previous_weapon))
                    {
                        previous_angle = inventory->angle;
                        inventory->selection = (uint8)previous_weapon;
                        inventory->angle = (uint16)((sint32)((uint32)previous_angle - 2));
                        inventory->target = weapon_selector[previous_weapon].angle;
                    }
                    ++previous_attempts;
                } while (previous_attempts < 8);
            }
            if (!((sint32)(buttons & 0x200) == 0))
            {
                next_attempts = 0;
                next_weapon = (sint8)weapon->type;
                do
                {
                    if ((sint8)inventory->selection != (sint8)weapon->type)
                        break;
                    next_weapon = weapon_selector[next_weapon].next;
                    if (weapon_has_ammo(inventory, next_weapon))
                    {
                        next_angle = inventory->angle;
                        inventory->selection = (uint8)next_weapon;
                        inventory->angle = (uint16)((sint32)((uint32)next_angle + 2));
                        inventory->target = weapon_selector[next_weapon].angle;
                    }
                    ++next_attempts;
                } while (next_attempts < 8);
            }
            if (buttons & 0x1000)
            {
                selection_mask = buttons >> 2 & 1;
                if ((buttons & 2) != 0)
                    selection_mask |= 2u;
                if ((buttons & 8) != 0)
                    selection_mask |= 4u;
                if ((buttons & 1) != 0)
                    selection_mask |= 8u;
                old_selection = (sint8)inventory->selection;
                switch (selection_mask)
                {
                    case 1:
                        inventory->selection = (uint8)0;
                        break;

                    case 2:
                        selected_weapon = 2;
                        goto LABEL_135;

                    case 3:
                        selected_weapon = 7;
                        goto LABEL_135;

                    case 4:
                        selected_weapon = 1;
                        goto LABEL_135;

                    case 6:
                        selected_weapon = 4;
                        goto LABEL_135;

                    case 8:
                        selected_weapon = 3;
                        goto LABEL_135;

                    case 9:
                        selected_weapon = 5;
                        goto LABEL_135;

                    case 12:
                        selected_weapon = 6;
                    LABEL_135:
                        inventory->selection = selected_weapon;

                        break;

                    default:
                        break;
                }

                new_selection = (sint8)inventory->selection;
                if (new_selection != old_selection)
                {
                    if (weapon_has_ammo(inventory, new_selection))
                    {
                        inventory->target = weapon_selector[new_selection].angle;
                    }
                    else
                    {
                        inventory->selection = (uint8)old_selection;
                    }
                }
            }
            else
            {
                if ((sint8)weapon->type != (sint8)inventory->selection)
                {
                    weapon->type = inventory->selection;
                    uint32 selected = (sint32)(sint8)weapon->type;
                    equip_weapon_level(weapon, selected, (uint32)(sint32)(sint8)inventory->level[selected]);
                }
            }
            terrain_handle = scene_entry(object)->terrain;
            if ((terrain_collider(terrain_handle)->flags & 8) == 0 && (sint32)time >= (sint32)motion->resume_time)
                set_terrain_collision_enabled(terrain_handle, 1);
            if (stats->passage_active)
            {
            LABEL_212:;

                if (stats->requested_power == 4)
                {
                    if (fired)
                        stats->power_remaining = 1;
                }
                if (!(buttons & 0x30))
                {
                    if ((sint32)stats->weapon_sound_state)
                    {
                        if ((uint32)((sint32)((uint32)((sint32)weapon->type) - (uint32)6)) >= 2)
                        {
                            if ((sint8)((sint32)weapon->type) != 5)
                                goto LABEL_224;
                            if ((sint32)stats->weapon_sound_state != 2)
                            {
                                advance_firing_point(0, weapon, model->point_count[0], time);
                                native_pump();
                                weapon->level.magnitude |= 0x4000;
                                fire_weapon(object, 3, 0, time);
                                weapon->level.magnitude &= ~0x4000;
                            }
                        }
                        else
                        {
                            sound_stop_voice((sint16)stats->weapon_voice);
                            native_pump();
                            stats->weapon_voice = (uint16)((sint32)(0u - 1));
                        }
                        stats->weapon_sound_state = 0;
                    }
                }
            LABEL_224:

                if (((sint16)weapon->charge) > 0)
                    --weapon->charge;
                attachment_owner = object;
                if (!fire->pool_charge)
                    goto LABEL_242;
                if ((sint32)fire->next_particle < (sint32)time && !stats->passage_active)
                {
                    sint32 size = (sint32)(fire->expires - time) >> 7;
                    if (size < 150)
                        size = 150;
                    spawn_fire_particle(scene_entry(object)->node, size, 4000, time);
                    native_pump();
                    fire->next_particle = time + ((sint32)(20000u - (sint32)(fire->expires - time) / 2) >> 8);
                }
                if ((sint32)fire->next_pickup < (sint32)time)
                {
                    if (round_state.protected_players)
                    {
                    LABEL_240:
                        attachment_owner = object;

                        if ((sint32)fire->expires < (sint32)time)
                        {
                            extinguish_actor(object);
                            native_pump();
                            attachment_owner = object;
                        }
                    LABEL_242:
                        update_player_attachments(attachment_owner, time);

                        result = wake_speed < 401;
                        if (wake_speed >= 401)
                        {
                            result = (sint32)stats->next_wake < (sint32)time;
                            if ((sint32)stats->next_wake < (sint32)time)
                            {
                                result = (sint8)scene_entry(object)->grid_effect.hidden;
                                if (!result)
                                {
                                    result = 1374355456;
                                    if (((sint32)scene_node(scene_entry(object)->node)->local.y) <= 0)
                                    {
                                        emit_directional_effect_607(scene_entry(object)->node, (sint32)((uint32)(wake_speed / 50) + (uint32)180), wake_angle, (sint16)stats->heading, 800, time);
                                        native_pump();
                                        drift_magnitude = (sint16)stats->drift;
                                        if (drift_magnitude < 0)
                                            drift_magnitude = 0u - drift_magnitude;
                                        result = time + ((sint32)(0u - drift_magnitude)) / 300 + (uint32)40 + (uint32)(((sint32)((uint32)6800 - (uint32)wake_speed)) / 120);
                                        stats->next_wake = result;
                                    }
                                }
                            }
                        }
                        scene_entry(object)->last_update = time;
                        {
                            return result;
                        }
                    }
                    require_actor_slot(object)->placement.action = 17;
                    spawn_actor_pickup(object, time);
                    native_pump();
                    fire->next_pickup = time + 5000;
                    damage_actor(object, 15, (sint32)(0u - 1));
                    native_pump();
                    sound_play_at_node(31, 128, 256, scene_entry(object)->node, time, 0);
                    native_pump();
                }
                if (!round_state.protected_players)
                {
                    uint32 hit = damage_actor(object, 150, time);
                    native_pump();
                    if (hit)
                    {
                        if ((sint32)parts->state != 3 && (sint32)parts->state != 20)
                        {
                            begin_player_sinking(object, time);
                            native_pump();
                        }
                    }
                }
                goto LABEL_240;
            }
            if ((buttons & 0x10) != 0)
            {
                point_busy = !firing_point_ready(0, weapon, time);
                native_pump();
                if (point_busy)
                {
                LABEL_178:
                    if (buttons & 0x20)
                    {
                        if (((sint8)inventory->owned[(sint8)weapon->type]) > 0)
                        {
                            switch (weapon->type)
                            {
                                case 0:
                                    ready = firing_point_ready(0, weapon, time);
                                    native_pump();
                                    if (ready)
                                    {
                                        fired = 1;
                                        advance_firing_point(0, weapon, 1, time);
                                        native_pump();
                                        primary_owner = object;
                                        primary_point = 2;
                                        goto LABEL_211;
                                    }
                                    break;

                                case 1:
                                    primary_shots = 0;
                                    ready = firing_point_ready(1, weapon, time);
                                    native_pump();
                                    if (ready)
                                    {
                                        fired = 1;
                                        weapon->point[1] = 0;
                                        do
                                        {
                                            advance_firing_point(1, weapon, model->point_count[1], time);
                                            native_pump();
                                            fire_weapon(object, 1, 0, time);
                                            ++primary_shots;
                                        } while (((sint16)primary_shots) < 4);
                                    }
                                    break;

                                case 2:

                                case 4:
                                    ready = firing_point_ready(0, weapon, time);
                                    native_pump();
                                    if (ready)
                                    {
                                        fired = 1;
                                        advance_firing_point(0, weapon, model->point_count[0], time);
                                        native_pump();
                                        primary_owner = object;
                                        primary_point = 3;
                                        goto LABEL_211;
                                    }
                                    break;

                                case 3:
                                    ready = firing_point_ready(0, weapon, time);
                                    native_pump();
                                    if (ready)
                                    {
                                        fired = 1;
                                        advance_firing_point(0, weapon, model->point_count[0], time);
                                        native_pump();
                                        primary_owner = object;
                                        primary_point = 4;
                                        goto LABEL_211;
                                    }
                                    break;

                                case 5:
                                    ready = firing_point_ready(0, weapon, time);
                                    native_pump();
                                    if (ready)
                                    {
                                        if ((sint32)stats->weapon_sound_state != 2)
                                        {
                                            primary_charge = (sint16)weapon->charge;
                                            if (primary_charge >= ((sint32)((uint32)((sint16)weapon->level.magnitude) << (uint32)6)))
                                            {
                                                if ((sint32)stats->weapon_sound_state == 1)
                                                {
                                                    advance_firing_point(0, weapon, model->point_count[0], time);
                                                    native_pump();
                                                    weapon->level.magnitude |= 0x4000;
                                                    fire_weapon(object, 3, 0, time);
                                                    fired = 1;
                                                    weapon->level.magnitude &= ~0x4000;
                                                    stats->weapon_sound_state = 2;
                                                }
                                            }
                                            else
                                            {
                                                weapon->charge = (uint16)(primary_charge + 64);
                                                fired = 1;
                                                advance_firing_point(0, weapon, model->point_count[0], time);
                                                native_pump();
                                                fire_weapon(object, 3, 0, time);
                                                stats->weapon_sound_state = 1;
                                            }
                                        }
                                    }
                                    break;

                                case 6:
                                    ready = firing_point_ready(0, weapon, time);
                                    native_pump();
                                    if (ready)
                                    {
                                        if (!stats->weapon_sound_state)
                                        {
                                            if (((sint16)stats->weapon_voice) >= 0)
                                            {
                                                sound_stop_voice((sint16)stats->weapon_voice);
                                                native_pump();
                                            }
                                            uint32 spatial_voice = sound_play_at_node(1157, 255, 256, scene_entry(object)->node, time, 1);
                                            native_pump();
                                            stats->weapon_voice = (uint16)spatial_voice;
                                            sound_play_at_node(1158, 128, 256, scene_entry(object)->node, time, 0);
                                            native_pump();
                                        }
                                        stats->weapon_sound_state = 1;
                                        fired = 1;
                                        advance_firing_point(0, weapon, model->point_count[0], time);
                                        native_pump();
                                        primary_owner = object;
                                        primary_point = 4;
                                        goto LABEL_211;
                                    }
                                    break;

                                case 7:
                                    ready = firing_point_ready(1, weapon, time);
                                    native_pump();
                                    if (ready)
                                    {
                                        if (!stats->weapon_sound_state)
                                        {
                                            if (((sint16)stats->weapon_voice) >= 0)
                                            {
                                                sound_stop_voice((sint16)stats->weapon_voice);
                                                native_pump();
                                            }
                                            uint32 spatial_voice = sound_play_at_node(1159, 255, 256, scene_entry(object)->node, time, 1);
                                            native_pump();
                                            stats->weapon_voice = (uint16)spatial_voice;
                                            stats->weapon_sound_state = 1;
                                        }
                                        weapon->point[1] = 1;
                                        fired = 1;
                                        advance_firing_point(1, weapon, model->point_count[1], time);
                                        native_pump();
                                        primary_owner = object;
                                        primary_point = 1;
                                        goto LABEL_211;
                                    }
                                    break;

                                default:
                                    ready = firing_point_ready(0, weapon, time);
                                    native_pump();
                                    if (ready)
                                    {
                                        fired = 1;
                                        advance_firing_point(0, weapon, model->point_count[0], time);
                                        native_pump();
                                        primary_owner = object;
                                        primary_point = 0;
                                    LABEL_211:
                                        fire_weapon(primary_owner, primary_point, 0, time);
                                    }
                                    break;
                            }
                        }
                    }

                    goto LABEL_212;
                }
                if (((sint8)inventory->owned[(sint8)weapon->type]) > 0)
                {
                    switch (weapon->type)
                    {
                        case 0:
                            fired = 1;
                            advance_firing_point(0, weapon, 1, time);
                            native_pump();
                            secondary_owner = object;
                            secondary_point = 2;
                            goto LABEL_176;

                        case 1:
                            secondary_shots = 0;
                            weapon->point[0] = 0;
                            do
                            {
                                if (weapon->type != 1)
                                    break;
                                advance_firing_point(0, weapon, model->point_count[0], time);
                                native_pump();
                                fire_weapon(object, 0, 0, time);
                                ++secondary_shots;
                            } while (((sint16)secondary_shots) < 4);
                            fired = 1;
                            break;

                        case 2:

                        case 4:
                            fired = 1;
                            advance_firing_point(0, weapon, model->point_count[0], time);
                            native_pump();
                            secondary_owner = object;
                            secondary_point = 3;
                            goto LABEL_176;

                        case 3:
                            fired = 1;
                            advance_firing_point(0, weapon, model->point_count[0], time);
                            native_pump();
                            secondary_owner = object;
                            secondary_point = 4;
                            goto LABEL_176;

                        case 5:;
                            if ((sint32)stats->weapon_sound_state == 2)
                                goto LABEL_178;
                            secondary_charge = (sint16)weapon->charge;
                            if (secondary_charge < ((sint32)((uint32)((sint16)weapon->level.magnitude) << (uint32)6)))
                            {
                                weapon->charge = (uint16)(secondary_charge + 64);
                                fired = 1;
                                advance_firing_point(0, weapon, model->point_count[0], time);
                                native_pump();
                                fire_weapon(object, 3, 0, time);
                                stats->weapon_sound_state = 1;
                                break;
                            }
                            if ((sint32)stats->weapon_sound_state != 1)
                                goto LABEL_178;
                            advance_firing_point(0, weapon, model->point_count[0], time);
                            native_pump();
                            weapon->level.magnitude |= 0x4000;
                            fire_weapon(object, 3, 0, time);
                            fired = 1;
                            weapon->level.magnitude &= ~0x4000;
                            stats->weapon_sound_state = 2;
                            break;

                        case 6:
                            if (!stats->weapon_sound_state)
                            {
                                if (((sint16)stats->weapon_voice) >= 0)
                                {
                                    sound_stop_voice((sint16)stats->weapon_voice);
                                    native_pump();
                                }
                                uint32 spatial_voice = sound_play_at_node(1157, 255, 256, scene_entry(object)->node, time, 1);
                                native_pump();
                                stats->weapon_voice = (uint16)spatial_voice;
                                sound_play_at_node(1158, 128, 256, scene_entry(object)->node, time, 0);
                                native_pump();
                            }
                            stats->weapon_sound_state = 1;
                            fired = 1;
                            advance_firing_point(0, weapon, model->point_count[0], time);
                            native_pump();
                            secondary_owner = object;
                            secondary_point = 4;
                            goto LABEL_176;

                        case 7:
                            weapon->point[0] = 1;
                            if (!stats->weapon_sound_state)
                            {
                                if (((sint16)stats->weapon_voice) >= 0)
                                {
                                    sound_stop_voice((sint16)stats->weapon_voice);
                                    native_pump();
                                }
                                uint32 spatial_voice = sound_play_at_node(1159, 255, 256, scene_entry(object)->node, time, 1);
                                native_pump();
                                stats->weapon_voice = (uint16)spatial_voice;
                                stats->weapon_sound_state = 1;
                            }
                            muzzle_count = model->point_count[0];
                            shot_time = time;
                            goto LABEL_175;

                        default:
                            muzzle_count = model->point_count[0];
                            shot_time = time;
                        LABEL_175:
                            fired = 1;

                            advance_firing_point(0, weapon, muzzle_count, shot_time);
                            native_pump();
                            secondary_owner = object;
                            secondary_point = 0;
                        LABEL_176:
                            fire_weapon(secondary_owner, secondary_point, 0, time);

                            break;
                    }
                }
            }
            goto LABEL_178;
        }
        if ((sint32)time < (sint32)motion->steer_time)
        {
        LABEL_93:
            motion->angle += (uint16)turn_delta;

            stats->velocity[0] = (sint32)(motion->speed * (uint32)angle_sine_q14[((motion->angle + 8u) >> 4)]) / 16384;
            stats->velocity[2] = (sint32)(motion->speed * (uint32)angle_sine_q14[ANGLE_QUARTER_SAMPLES + ((motion->angle + 8u) >> 4)]) / 16384;
            stats->heading = (uint16)(motion->angle + stats->drift);
            goto LABEL_94;
        }
        if ((buttons & 0x1000) == 0)
            thrust_bonus = ((buttons & 4) != 0) ? 0x3E8 : 0;
        if (stats->power == 2)
            thrust_bonus = (uint32)thrust_bonus + (uint32)1500;
        if (stats->requested_power == 4)
        {
            target_speed = (uint32)(thrust_bonus / 10) + (uint32)150;
        }
        else
        {
            target_speed = (uint32)thrust_bonus + (uint32)2500;
            if (stats->requested_power == 1)
                target_speed = (uint32)(thrust_bonus / 4) + (uint32)1500;
        }
        if ((buttons & 0x1000) != 0)
        {
        LABEL_59:
            turn_rate = (sint16)stats->drift_rate;

            if (turn_rate > 0)
            {
                stats->drift_rate = (uint16)((sint32)((uint32)turn_rate - (uint32)100));
                if (((sint32)((uint32)turn_rate - (uint32)100) & 0x8000) == 0)
                    goto LABEL_65;
                stats->drift_rate = (uint16)0;
                turn_rate = (sint16)stats->drift_rate;
            }
            if (turn_rate < 0)
            {
                stats->drift_rate = (uint16)((sint32)((uint32)turn_rate + (uint32)100));
                if (((sint32)((uint32)((sint32)((uint32)turn_rate + (uint32)100)) << (uint32)16)) > 0)
                    stats->drift_rate = (uint16)0;
            }
        LABEL_65:
            turn_delta = stats->drift_rate;

            if ((buttons & 0x1000) != 0)
            {
            LABEL_81:;

                if ((uint16)((sint32)((uint32)((sint16)stats->drift) + 40)) < 0x51u)
                {
                    stats->drift = (uint16)0;
                }
                else
                {
                    turn_delta = (uint32)turn_delta + (uint32)(((sint16)stats->drift) / 8);
                    damped_drift = (uint32)stats->drift - ((sint16)stats->drift) / 16;
                    stats->drift = (uint16)damped_drift;
                    if (((sint16)damped_drift) >= 41)
                        stats->drift = (uint16)((sint32)((uint32)damped_drift - (uint32)40));
                    remaining_drift = (sint16)stats->drift;
                    if (remaining_drift < ((sint32)(0u - 40)))
                        stats->drift = (uint16)((sint32)((uint32)remaining_drift + (uint32)40));
                }
                turn_magnitude = (sint16)turn_delta;
                if ((turn_delta & 0x8000u) != 0)
                    turn_magnitude = 0 - (uint32)((sint16)turn_delta);
                if (turn_magnitude >= 21)
                {
                    turn_product = 160 * (uint32)((sint16)turn_delta);
                    reverse_product = ((sint32)(0u - 160)) * (uint32)((sint16)turn_delta);
                    if (turn_product > 0)
                        reverse_product = (uint32)511 - (uint32)turn_product;
                    stats->tilt_rate[0] = (uint16)(stats->tilt_rate[0] - (reverse_product >> 9));
                }
                goto LABEL_93;
            }
            if ((buttons & 9) == 9)
            {
                left_drift = (sint16)stats->drift;
                decreased_drift = (sint32)((uint32)left_drift - (uint32)336);
                if (left_drift >= ((sint32)(0u - 18431)))
                {
                    stats->drift = decreased_drift;
                    if (decreased_drift < ((sint32)(0u - 18432)))
                        stats->drift = (uint16)((sint32)(0u - 18432));
                }
            }
            if (!((sint32)(buttons & 0xA) != 10))
            {
                right_drift = (sint16)stats->drift;
                increased_drift = (sint32)((uint32)right_drift + (uint32)336);
                if (right_drift < 18432)
                {
                    stats->drift = increased_drift;
                    if (increased_drift < 18433)
                        goto LABEL_76;
                    stats->drift = (uint16)18432;
                }
            }
        LABEL_76:
            if ((sint32)(buttons & 0xB) == 8)
            {
                motion->speed -= drive->acceleration;
                if (((sint32)motion->speed) < 0)
                    motion->speed = 0;
                if (((sint32)motion->speed) >= 21)
                    stats->tilt_rate[1] = (uint16)(stats->tilt_rate[1] + 64);
            }

            goto LABEL_81;
        }
        if ((buttons & 0x100) != 0)
        {
            motion->speed += drive->acceleration;
            if (target_speed < ((sint32)motion->speed))
            {
                motion->speed = (sint32)((uint32)(sint32)motion->speed - (uint32)((sint32)(2 * (uint32)drive->acceleration)));
                if (((sint32)motion->speed) < target_speed)
                    motion->speed = target_speed;
                goto LABEL_49;
            }
            if (((sint32)((uint32)target_speed - (uint32)(sint32)motion->speed)) < 2000)
            {
                stats->tilt_rate[1] = (uint16)((uint32)stats->tilt_rate[1] + ((sint32)((uint32)((sint32)(0u - 464)) * (uint32)((sint32)((uint32)target_speed - (uint32)(sint32)motion->speed)))) / 4000);
            LABEL_48:;

            LABEL_49:
                if (buttons & 3)
                {
                    if ((buttons & 1) != 0)
                    {
                        initial_rate = (sint16)stats->drift_rate;
                        if (initial_rate >= ((sint32)(0u - 459)))
                        {
                            stats->drift_rate = (uint16)((sint32)((uint32)initial_rate - (uint32)140));
                            if (((sint16)((sint32)((uint32)initial_rate - (uint32)140))) < ((sint32)(0u - 460)))
                                stats->drift_rate = (uint16)((sint32)(0u - 460));
                        }
                    }
                    if (buttons & 2)
                    {
                        previous_rate = (sint16)stats->drift_rate;
                        increased_rate = (sint32)((uint32)previous_rate + (uint32)140);
                        if (previous_rate < 460)
                        {
                            stats->drift_rate = increased_rate;
                            if (increased_rate >= 461)
                                stats->drift_rate = (uint16)460;
                        }
                    }
                }

                goto LABEL_59;
            }
            if (drive->acceleration >= (sint32)motion->speed)
                goto LABEL_48;
            pitch_rate = (uint32)stats->tilt_rate[1] - 464;
        }
        else
        {
            motion->speed -= drive->acceleration;
            if (((sint32)motion->speed) < 0)
                motion->speed = 0;
            if (((sint32)motion->speed) < 21)
                goto LABEL_49;
            pitch_rate = (uint32)stats->tilt_rate[1] + 64;
        }
        stats->tilt_rate[1] = pitch_rate;
        goto LABEL_48;
    }
    {
        return result;
    }
}
