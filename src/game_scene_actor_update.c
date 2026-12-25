#include "sound.h"
#include "scene_matrices.h"
#include "navigation.h"
#include "game_random.h"
#include "fixed_angles.h"
#include "psx.h"
#include "game_signatures.h"
#include "draft_signatures.h"
#include "native_extra_signatures.h"
#include "native_runtime.h"

uint32 ob_game_80090CB4(uint32 object, uint32 command, uint32 time)
{
    FUNCTION_MARKER(0x80090CB4u, "GAME.BIN");
    if (r_u32(object + 288u) == 1u)
        return ob_draft_unresolved_call(0x800916A0u, 2u, object, time);
    ob_set_object_time(r_u32(object + 44u), time);
    uint32 child = r_u32(object + 136u);
    if (child != 0u) ob_set_object_time(r_u32(child + 44u), time);
    uint32 previous_time = r_u32(object + 28u);
    uint32 elapsed = time - previous_time;
    if (elapsed == 0u)
        return ob_draft_unresolved_call(0x800916A0u, 2u, object, time);
    uint32 type = r_u32(object + 292u);
    if (type == 150u || type == 151u)
    {
        uint32 model = r_u32(object + 44u);
        uint32 height = r_u32(model + 136u);
        if (height != 0u)
        {
            w_u32(model + 136u, height - 3u * elapsed);
            update_velocity_flags(r_u32(object + 44u));
            ob_invalidate_object_matrix(r_u32(object + 44u));
            goto finish;
        }
        if (r_u32(model + 112u) != 0u)
        {
            uint32 descriptor = r_u32(object + 112u);
            uint8 saved = r_u8(descriptor + 40u);
            w_u8(descriptor + 40u, 0u);
            ob_draft_unresolved_call(0x800B7DA8u, 2u, r_u32(object + 120u), 8u);
            ob_draft_unresolved_call(0x800B5BD8u, 4u, 0u, r_u32(object + 120u), (uint32)r_u8(descriptor + 40u), time);
            if (ob_draft_unresolved_call(0x800B5C50u, 3u, 0u, r_u32(object + 120u), time) != 0u)
                ob_draft_unresolved_call(0x800B5CB4u, 4u, object, 0u, 0u, time);
            w_u8(descriptor + 40u, saved);
        }
        return ob_draft_unresolved_call(0x800BCAA0u, 1u, object);
    }
    if (type != 3u && type != 4u && type != 156u) goto finish;

    /* Addressable vectors and packed rotation matrix, without ABI home slots */
    uint32 storage = ob_draft_scratch_acquire(54u);
    SCENE_POSITION position;
    uint32 matrix = storage + 36u;
    if (type == 3u || type == 4u)
    {
        if (type == 3u)
            ob_draft_unresolved_call(0x80097E28u, 3u, 0u, object, time);
        else
        {
            actor_measure_target(object, &player_target, time);
            ob_native_pump();
            ob_draft_unresolved_call(0x80098088u, 3u, object, 0u, time);
            actor_turn_to_target(object, &player_target, 0u, time);
            ob_native_pump();
        }
        uint32 heading = r_u16(r_u32(object + 124) + 4);
        ob_y_angle_matrix14(heading, matrix);
        SCENE_VELOCITY velocity = rotate_velocity_y((SCENE_VELOCITY){.z = r_u32(r_u32(object + 124))}, heading);
        set_node_velocity(r_u32(object + 44), velocity);
        sub_80045848(r_u32(object + 44u), matrix);
        ob_invalidate_object_matrix(r_u32(object + 44u));
        if (type == 4u)
            ob_draft_unresolved_call(0x80091C9Cu, 3u, object, r_u32(object + 116u), time);
    }
    else
    {
        uint32 state = r_u32(object + 288u);
        uint32 record = r_u32(object + 108u);
        if (state == 0u)
        {
            w_u16(object + 308u, 50u);
            set_node_velocity(r_u32(object + 44u), (SCENE_VELOCITY){0});
            child = r_u32(object + 136u);
            if (child != 0u) set_node_velocity(r_u32(child + 44u), (SCENE_VELOCITY){0});
            ob_draft_unresolved_call(0x80092190u, 2u, object, time);
            if (r_s16(record) == 0 || r_s16(record + 2u) >= 3)
                w_u16(record + 12u, (uint16)(r_u16(record + 12u) | 1u));
            if ((r_u16(record + 12u) & 1u) != 0u && r_s16(record + 4u) == 0)
            {
                uint32 material = r_u32(r_u32(r_u32(object + 48u) + 32u) + 32u);
                w_u32(material + 40u, 0x800662CCu);
                sound_stop_voice((uint32)(sint32)r_s16(record + 14u));
                w_u16(record + 14u, 0xFFFFu);
                uint32 angle = scene_random15();
                ob_native_pump();
                uint32 offset = 2u * (((angle & 0xFFFFu) + 8u) >> 4);
                sint32 sine = angle_sine_q14[offset / 2];
                SCENE_VELOCITY velocity = {
                    (uint32)((-5000 * sine) >> 14), 0,
                    (uint32)((-5000 * (sint32)angle_sine_q14[ANGLE_QUARTER_SAMPLES + offset / 2]) >> 14)};
                set_node_velocity(r_u32(object + 44u), velocity);
                child = r_u32(object + 136u);
                if (child != 0u) set_node_velocity(r_u32(child + 44u), velocity);
                w_u16(object + 308u, 1638u);
                w_u32(object + 288u, 31u);
                w_u16(record, 0xFFFFu);
                w_u16(record + 12u, 0xFFFEu);
            }
            else
            {
                uint32 material = r_u32(r_u32(r_u32(object + 48u) + 32u) + 32u);
                w_u32(material + 40u, 0x8006775Cu);
                if (r_s16(record + 14u) == -1)
                    w_u16(record + 14u, (uint16)sound_play_resource(0x80067750u, 128u, 15u, 15u, 256u, 2u, 1u));
                if (r_s16(record + 4u) != 0)
                {
                    uint32 spawned = r_u32(record + 8u);
                    ob_set_object_time(r_u32(spawned + 44u), time);
                    if ((sint32)node_world_position(r_u32(spawned + 44u), time).y >= 6001)
                    {
                        ob_draft_unresolved_call(0x800BCAA0u, 1u, spawned);
                        w_u32(record + 8u, 0u);
                        w_u16(record + 4u, 0u);
                    }
                }
                else if ((r_u16(record + 12u) & 1u) == 0u)
                {
                    uint32 player = r_u32(0x8006C138u);
                    uint32 player_index = (uint32)(sint32)r_s16(player + 326u);
                    w_u8(0x800CBA3Au + 104u * player_index, 17u);
                    uint32 spawned = ob_draft_unresolved_call(0x800A6C34u, 3u, r_u32(0x8006C138u), 17u, time);
                    if (spawned)
                    {
                        w_u16(record + 4u, 1u);
                        w_u32(record + 8u, spawned);
                        w_u32(r_u32(spawned + 44u) + 132u, 0u);
                        w_u32(r_u32(spawned + 44u) + 136u, 700u);
                        w_u32(r_u32(spawned + 44u) + 140u, 0u);
                        uint32 model = r_u32(spawned + 44u);
                        w_u32(spawned + 288u, 9u);
                        update_velocity_flags(model);
                        /* Incoming time is unused by the real one-argument helper */
                        sub_80046544(r_u32(spawned + 52u));
                        sound_play_at_node(0x800660BCu, 144u, 256u, r_u32(object + 44u), time, 0u);
                        ob_native_pump();
                        w_u16(record + 2u, (uint16)(r_u16(record + 2u) + 1u));
                    }
                }
            }
        }
        else if (state == 31u)
        {
            w_u16(object + 308u, 30000u);
            SCENE_VELOCITY current_velocity = node_velocity(r_u32(object + 44u));
            ob_native_pump();
            if ((current_velocity.x | current_velocity.z) != 0u)
            {
                set_node_velocity(r_u32(object + 44u), (SCENE_VELOCITY){0});
                child = r_u32(object + 136u);
                if (child != 0u) set_node_velocity(r_u32(child + 44u), (SCENE_VELOCITY){0});
                ob_main_8004E66C(r_u32(object + 60u));
                child = r_u32(object + 136u);
                if (child != 0u) ob_main_8004E66C(r_u32(child + 60u));
                sound_stop_voice((uint32)(sint32)r_s16(object + 306u));
                w_u16(object + 306u, 0xFFFFu);
            }
            ob_draft_unresolved_call(0x80092190u, 2u, object, time);
            if (r_s16(record) >= 20 || (sint32)(time - r_u32(object + 316u)) > 600000)
            {
                uint32 effect = r_u32(object + 60u);
                w_u32(object + 316u, time);
                ob_draft_unresolved_call(0x8004E680u, 1u, effect);
                child = r_u32(object + 136u);
                if (child != 0u) ob_draft_unresolved_call(0x8004E680u, 1u, r_u32(child + 60u));
                uint32 material = r_u32(r_u32(r_u32(object + 48u) + 32u) + 32u);
                w_u32(material + 40u, 0x800662CCu);
                sound_stop_voice((uint32)(sint32)r_s16(record + 14u));
                w_u16(record + 14u, 0xFFFFu);
                uint32 angle = scene_random15();
                ob_native_pump();
                uint32 px = player_target.x;
                uint32 py = player_target.y;
                uint32 pz = player_target.z;
                position.x = px;
                position.y = py;
                position.z = pz;
                uint32 offset = 2u * (((angle & 0xFFFFu) + 8u) >> 4);
                sint32 sine = angle_sine_q14[offset / 2];
                position.y = 6500u;
                position.x = position.x + (uint32)((32000 * sine) >> 14);
                position.z = position.z + (uint32)((32000 * (sint32)angle_sine_q14[ANGLE_QUARTER_SAMPLES + offset / 2]) >> 14);
                set_node_position(r_u32(object + 44u), position, time);
                sine = angle_sine_q14[offset / 2];
                SCENE_VELOCITY velocity = {
                    (uint32)((-5000 * sine) >> 14), 0,
                    (uint32)((-5000 * (sint32)angle_sine_q14[ANGLE_QUARTER_SAMPLES + offset / 2]) >> 14)};
                set_node_velocity(r_u32(object + 44u), velocity);
                child = r_u32(object + 136u);
                if (child != 0u) set_node_velocity(r_u32(child + 44u), velocity);
                w_u16(object + 308u, 1638u);
                w_u32(object + 288u, 0u);
                w_u16(record, 0u);
                w_u16(record + 2u, 0u);
                uint32 sound = sound_play_at_node(0x8006774Cu, 0u, 256u, r_u32(object + 44u), time, 1u);
                ob_native_pump();
                w_u16(object + 306u, (uint16)sound);
                w_u8(object + 341u, 255u);
            }
        }
        sub_80029F58((uint32)(sint32)(sint16)(0u - 4u * time), matrix);
        sub_80045848(r_u32(object + 44u), matrix);
        ob_invalidate_object_matrix(r_u32(object + 44u));
        if (r_u32(r_u32(object + 48u) + 32u) != 0u)
        {
            sub_80029F58((uint32)(sint32)(sint16)(3u * time), matrix);
            sub_80045848(r_u32(r_u32(r_u32(object + 48u) + 32u) + 52u), matrix);
            ob_invalidate_object_matrix(r_u32(r_u32(r_u32(object + 48u) + 32u) + 52u));
        }
        if (r_u32(r_u32(r_u32(object + 48u) + 32u) + 32u) != 0u)
        {
            sub_80029F58((uint32)(sint32)(sint16)(20u * time), matrix);
            sub_80045848(r_u32(r_u32(r_u32(r_u32(object + 48u) + 32u) + 32u) + 52u), matrix);
            ob_invalidate_object_matrix(r_u32(r_u32(r_u32(r_u32(object + 48u) + 32u) + 32u) + 52u));
        }
    }
    ob_draft_scratch_release(storage);
finish:
    ob_game_800C0744(object, 0u, time + (uint32)(sint32)r_s16(object + 308u));
    w_u32(object + 28u, time);
    return ob_draft_unresolved_call(0x800916A0u, 2u, object, time);
}

