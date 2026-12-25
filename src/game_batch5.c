#include "sound.h"
#include "actor_slots.h"
#include "world_grid.h"
#include "boss_turrets.h"
#include "scene_matrices.h"
#include "game_random.h"
#include "session.h"
#include "native_runtime.h"
#include "game_clock.h"
#include "controls.h"
#include "frame.h"
#include "fixed_angles.h"
#include "xport.h"
#include "psx.h"
#include "game_signatures.h"
#include "native_extra_signatures.h"
#include "draft_signatures.h"

uint32 ob_game_8009C9E0(uint32 object, uint32 record, uint32 time)
{
    FUNCTION_MARKER(0x8009C9E0, "GAME.BIN");
    uint32 source = r_u32(record + 52);
    ob_set_object_time(r_u32(object + 44), time);
    uint32 flags = r_u32(record + 28);
    if (flags & 0x10804400)
    {
        sound_play_at_node(0x80066304, 128, 256, r_u32(object + 44), time, 0);
        if (r_u32(object + 288) == 6) w_u32(object + 288, 4);
        if (r_u32(object + 132))
        {
            uint32 slot = (uint32)(sint32)r_s16(object + 326);
            if (actor_slot_at(slot)->health)
            {
                uint32 rate = ob_game_800B8FBC(object, r_u32(record + 52));
                if (ob_game_800A52C4(object, (uint32)(sint32)(sint16)rate, 0xFFFFFFFF))
                {
                    uint32 parent = r_u32(object + 132);
                    w_u32(object + 288, 3);
                    w_u32(object + 316, time + 1500);
                    uint32 health = ob_game_800901A8(r_u32(parent + 292));
                    parent = r_u32(object + 132);
                    health &= 0xFFFF;
                    level_hud.maximum_health = health;
                    level_hud.health = health;
                    slot = (uint32)(sint32)r_s16(parent + 326);
                    actor_slot_at(slot)->health = (uint16)(health * 2);
                }
            }
        }
        return (uint32)sub_80047FF0(record);
    }
    if (!(flags & 0x8020)) return (uint32)sub_80047FF0(record);
    uint32 slot = (uint32)(sint32)r_s16(object + 326);
    if (actor_slot_at(slot)->health)
    {
        ob_game_800A2AEC(object, source, 1500, time);
        w_u32(r_u32(source + 124) + 8, time + 500);
    }
    else
    {
        ob_game_800A2AEC(object, source, 500, time);
        w_u32(r_u32(source + 124) + 8, time + 100);
    }
    slot = (uint32)(sint32)r_s16(object + 326);
    if (actor_slot_at(slot)->health)
    {
        slot = (uint32)(sint32)r_s16(source + 326);
        if (actor_slot_at(slot)->health) ob_game_800A52C4(source, 64, 0xFFFFFFFF);
    }
    sub_80047FF0(record);
    return set_node_velocity(r_u32(object + 44), (SCENE_VELOCITY){0});
}

uint32 ob_game_800A7440(uint32 object, uint32 record, uint32 time)
{
    FUNCTION_MARKER(0x800A7440, "GAME.BIN");
    uint32 flags = r_u32(record + 28);
    uint32 source = r_u32(record + 52);
    if (flags & 0x8000)
    {
        sub_80047FF0(record);
        uint32 slot = (uint32)(sint32)r_s16(source + 326);
        if (actor_slot_at(slot)->health) ob_game_800A52C4(source, 64, 0xFFFFFFFF);
        sound_play_at_node(0x800663DC, 128, 256, r_u32(object + 44), time, 0);
        slot = (uint32)(sint32)r_s16(source + 326);
        if (actor_slot_at(slot)->health)
        {
            ob_set_object_time(r_u32(object + 44), time);
            uint32 first = sub_80045464(r_u32(source + 44), time);
            uint32 second = sub_80045464(r_u32(object + 44), time);
            uint32 first_z = r_u32(first + 8);
            uint32 second_z = r_u32(second + 8);
            uint32 first_x = r_u32(first);
            uint32 second_x = r_u32(second);
            POLAR_VECTOR polar = vector_polar((sint32)(first_z - second_z), (sint32)(first_x - second_x));
            if ((sint32)time < (sint32)(r_u32(source + 280) + 250) && r_u16(source + 300) == r_u16(object + 302))
            {
                uint32 data = r_u32(source + 124);
                w_u32(data, r_u32(data) + 1000);
                set_node_velocity(r_u32(object + 44), (SCENE_VELOCITY){0});
            }
            else
            {
                uint32 data = r_u32(source + 124);
                sint32 angle = (sint16)polar.angle;
                sint32 previous = r_s16(data + 4);
                uint32 difference = (uint32)(angle - previous < 0 ? previous - angle : angle - previous) & 0xFFFF;
                if (difference < 0x4000)
                {
                    data = r_u32(source + 124);
                    w_u16(data + 4, polar.angle);
                    w_u32(r_u32(source + 124), 5000);
                }
                else
                {
                    uint32 heading = polar.angle;
                    data = r_u32(source + 124);
                    w_u16(data + 4, heading - 0x8000);
                    w_u32(r_u32(source + 124), (uint32)-5000);
                }
            }
        }
        uint32 result = time + 250;
        w_u32(r_u32(source + 124) + 8, result);
        return result;
    }
    if (flags & 0x20)
    {
        sub_80047FF0(record);
        sound_play_at_node(0x800663DC, 128, 256, r_u32(object + 44), time, 0);
        w_u32(object + 280, time);
        uint32 result = r_u16(source + 302);
        w_u16(object + 300, result);
        return result;
    }
    return (uint32)sub_80047FF0(record);
}


uint32 ob_game_800966EC(uint32 object, uint32 requested, uint32 time)
{
    FUNCTION_MARKER(0x800966EC, "GAME.BIN");
    uint32 previous = r_u32(object + 288);
    uint32 data = r_u32(object + 108);
    if (previous == requested) return previous;
    if (requested != 14 && requested != 15) return 15;
    if (requested == 14)
    {
        uint32 slot = (uint32)(sint32)r_s16(object + 326);
        w_u16(0x800CBA32 + slot * 104, 1);
        w_u8(0x800D6492, 1);
        if (r_u32(object + 288) == 12) return 25;
        uint32 active = r_u32(object + 64);
        w_u16(object + 308, 25);
        if (active) sub_80045F20(object + 64);
        ob_game_800C0744(object, 0, time);
        w_u32(object + 288, requested);
        return sound_play_at_node(0x8006649C, 128, 256, r_u32(object + 44), time, 0);
    }
    uint32 parent = r_u32(data);
    uint32 position = sub_80045464(r_u32(parent + 44), time);
    uint32 bounds = ob_draft_scratch_acquire(32);
    w_u32(bounds, r_u32(position) - 4500);
    w_u32(bounds + 4, r_u32(position + 4) - 100);
    w_u32(bounds + 8, r_u32(position + 8) - 4500);
    w_u32(bounds + 16, r_u32(position) + 4500);
    w_u32(bounds + 20, r_u32(position + 4) + 100);
    w_u32(bounds + 24, r_u32(position + 8) + 4500);
    /* TODO Bind the missing box query adapter */
    uint32 hit = ob_draft_unresolved_call(0x80049FCC, 4, bounds, bounds + 16, 0x400080A0, time);
    ob_draft_scratch_release(bounds);
    uint32 slot = (uint32)(sint32)r_s16(object + 326);
    w_u16(0x800CBA32 + slot * 104, 0);
    w_u8(0x800D6492, 1);
    if (!hit)
    {
        if (r_u32(object + 288) != 13)
        {
            uint32 shape = r_u32(parent + 52);
            if (r_u32(shape + 28)) ob_main_8004659C(shape, time);
            uint32 active = r_u32(object + 64);
            w_u16(object + 308, 25);
            if (active) sub_80045F20(object + 64);
            ob_game_800C0744(object, 0, time);
            w_u32(object + 288, requested);
        }
        return sound_play_at_node(0x8006649C, 128, 256, r_u32(object + 44), time, 0);
    }
    uint32 active = r_u32(object + 64);
    w_u16(object + 308, 25);
    if (active) sub_80045F20(object + 64);
    ob_game_800C0744(object, 0, time + 25);
    w_u32(object + 288, 38);
    return 38;
}


static uint32 ob_batch5_rotate_pair(uint32 first, uint32 second, uint32 first_scale, uint32 second_scale)
{
    return (first * first_scale + second * second_scale) >> 14;
}

uint32 ob_main_8002DF2C(uint32 matrix, uint32 angles, uint32 local)
{
    FUNCTION_MARKER(0x8002DF2C, "SLES_008.65");
    uint32 index = (r_u16(angles) + 8) >> 4;
    uint32 a = (uint32)(sint32)r_s16(matrix);
    uint32 cosine = (uint32)(sint32)angle_sine_q14[ANGLE_QUARTER_SAMPLES + index];
    uint32 b;
    uint32 sine;
    uint32 c;
    uint32 d;
    uint32 e;
    uint32 f;
    uint32 result;
    if (local)
    {
        sine = (uint32)(sint32)angle_sine_q14[index];
        b = (uint32)(sint32)r_s16(matrix + 12);
        c = (uint32)(sint32)r_s16(matrix + 2);
        d = (uint32)(sint32)r_s16(matrix + 14);
        e = (uint32)(sint32)r_s16(matrix + 4);
        f = (uint32)(sint32)r_s16(matrix + 16);
        w_u16(matrix, ob_batch5_rotate_pair(a, b, cosine, 0 - sine));
        w_u16(matrix + 2, ob_batch5_rotate_pair(c, d, cosine, 0 - sine));
        w_u16(matrix + 4, ob_batch5_rotate_pair(e, f, cosine, 0 - sine));
        w_u16(matrix + 12, ob_batch5_rotate_pair(a, b, sine, cosine));
        w_u16(matrix + 14, ob_batch5_rotate_pair(c, d, sine, cosine));
        result = ob_batch5_rotate_pair(e, f, sine, cosine);
    }
    else
    {
        b = (uint32)(sint32)r_s16(matrix + 4);
        sine = (uint32)(sint32)angle_sine_q14[index];
        c = (uint32)(sint32)r_s16(matrix + 6);
        d = (uint32)(sint32)r_s16(matrix + 10);
        e = (uint32)(sint32)r_s16(matrix + 12);
        f = (uint32)(sint32)r_s16(matrix + 16);
        w_u16(matrix + 10, ob_batch5_rotate_pair(c, d, 0 - sine, cosine));
        w_u16(matrix, ob_batch5_rotate_pair(a, b, cosine, sine));
        w_u16(matrix + 4, ob_batch5_rotate_pair(a, b, 0 - sine, cosine));
        w_u16(matrix + 6, ob_batch5_rotate_pair(c, d, cosine, sine));
        w_u16(matrix + 12, ob_batch5_rotate_pair(e, f, cosine, sine));
        result = ob_batch5_rotate_pair(e, f, 0 - sine, cosine);
    }
    w_u16(matrix + 16, result);
    return result;
}

uint32 ob_main_8002E2BC(uint32 matrix, uint32 angles, uint32 local)
{
    FUNCTION_MARKER(0x8002E2BC, "SLES_008.65");
    uint32 index = (r_u16(angles + 2) + 8) >> 4;
    uint32 result;
    if (local)
    {
        uint32 a = (uint32)(sint32)r_s16(matrix + 6);
        uint32 cosine = (uint32)(sint32)angle_sine_q14[ANGLE_QUARTER_SAMPLES + index];
        uint32 b = (uint32)(sint32)r_s16(matrix + 12);
        uint32 sine = (uint32)(sint32)angle_sine_q14[index];
        uint32 c = (uint32)(sint32)r_s16(matrix + 8);
        uint32 d = (uint32)(sint32)r_s16(matrix + 14);
        uint32 e = (uint32)(sint32)r_s16(matrix + 10);
        uint32 f = (uint32)(sint32)r_s16(matrix + 16);
        w_u16(matrix + 8, ob_batch5_rotate_pair(c, d, cosine, sine));
        w_u16(matrix + 10, ob_batch5_rotate_pair(e, f, cosine, sine));
        w_u16(matrix + 14, ob_batch5_rotate_pair(c, d, 0 - sine, cosine));
        w_u16(matrix + 6, ob_batch5_rotate_pair(a, b, cosine, sine));
        w_u16(matrix + 12, ob_batch5_rotate_pair(a, b, 0 - sine, cosine));
        result = ob_batch5_rotate_pair(e, f, 0 - sine, cosine);
    }
    else
    {
        uint32 a = (uint32)(sint32)r_s16(matrix + 2);
        uint32 cosine = (uint32)(sint32)angle_sine_q14[ANGLE_QUARTER_SAMPLES + index];
        uint32 sine = (uint32)(sint32)angle_sine_q14[index];
        uint32 b = (uint32)(sint32)r_s16(matrix + 4);
        uint32 c = (uint32)(sint32)r_s16(matrix + 8);
        uint32 d = (uint32)(sint32)r_s16(matrix + 10);
        uint32 e = (uint32)(sint32)r_s16(matrix + 14);
        uint32 f = (uint32)(sint32)r_s16(matrix + 16);
        w_u16(matrix + 4, ob_batch5_rotate_pair(a, b, sine, cosine));
        w_u16(matrix + 2, ob_batch5_rotate_pair(a, b, cosine, 0 - sine));
        w_u16(matrix + 8, ob_batch5_rotate_pair(c, d, cosine, 0 - sine));
        w_u16(matrix + 10, ob_batch5_rotate_pair(c, d, sine, cosine));
        w_u16(matrix + 14, ob_batch5_rotate_pair(e, f, cosine, 0 - sine));
        result = ob_batch5_rotate_pair(e, f, sine, cosine);
    }
    w_u16(matrix + 16, result);
    return result;
}

uint32 ob_game_8009C018(uint32 object, uint32 record, uint32 time)
{
    FUNCTION_MARKER(0x8009C018, "GAME.BIN");
    uint32 source = r_u32(record + 52);
    ob_set_object_time(r_u32(object + 44), time);
    uint32 flags = r_u32(record + 28);
    if (flags & 0x10904400)
    {
        uint32 slot = (uint32)(sint32)r_s16(object + 326);
        if (!actor_slot_at(slot)->health) return (uint32)sub_80047FF0(record);
        if (boss_turrets_alive()) return (uint32)sub_80047FF0(record);
        source = r_u32(record + 52);
        sint32 rate = (sint16)ob_game_800B8FBC(object, source);
        sint32 kind = r_s16(source + 132);
        if (kind == 5) rate /= 8;
        else if (kind == 4) rate /= 4;
        ob_game_800A52C4(object, (uint32)(sint32)(sint16)rate, 0xFFFFFFFF);
        slot = (uint32)(sint32)r_s16(object + 326);
        uint32 total = level_hud.health;
        uint32 health = actor_slot_at(slot)->health;
        level_hud.health = total - ((uint32)rate << 6);
        if (!health)
        {
            uint32 x = r_u32(0x8008D874);
            uint32 y = r_u32(0x8008D878);
            uint32 z = r_u32(0x8008D87C);
            uint32 vector = ob_draft_scratch_acquire(16);
            w_u32(vector, x);
            w_u32(vector + 4, y);
            w_u32(vector + 8, z);
            set_node_velocity(r_u32(object + 44), (SCENE_VELOCITY){0});
            uint32 node = (uint32)sub_800437C4(r_u32(r_u32(object + 44) + 12), 66002);
            ob_set_object_time(node, time);
            set_node_velocity(node, (SCENE_VELOCITY){r_u32(vector), r_u32(vector + 4), r_u32(vector + 8)});
            ob_draft_scratch_release(vector);
            sound_play_at_node(0x800666C4, 255, 256, r_u32(object + 44), time, 0);
            w_u32(object + 288, 3);
            w_u32(object + 316, time + 2666);
        }
        return (uint32)sub_80047FF0(record);
    }
    if (flags & 0x8020)
    {
        uint32 slot = (uint32)(sint32)r_s16(object + 326);
        if (actor_slot_at(slot)->health)
        {
            slot = (uint32)(sint32)r_s16(source + 326);
            if (actor_slot_at(slot)->health) ob_game_800A52C4(source, 10, 0xFFFFFFFF);
        }
    }
    return (uint32)sub_80047FF0(record);
}

uint32 ob_game_800AA390(uint32 object, uint32 record, uint32 time)
{
    FUNCTION_MARKER(0x800AA390, "GAME.BIN");
    uint32 flags = r_u32(record + 28);
    uint32 data = r_u32(object + 108);
    uint32 source = r_u32(record + 52);
    uint32 parent = r_u32(data);
    if (flags & 0x8020)
    {
        ob_set_object_time(r_u32(source + 44), time);
        ob_set_object_time(r_u32(object + 44), time);
        w_u32(object + 280, time);
        w_u16(object + 300, r_u16(source + 302));
        if ((sint32)time < (sint32)(r_u32(source + 280) + 50))
        {
            w_u32(r_u32(source + 124), 0);
            uint32 slot = (uint32)(sint32)r_s16(parent + 326);
            if (!actor_slot_at(slot)->health) sub_80046544(r_u32(object + 52));
        }
        else
        {
            uint32 slot = (uint32)(sint32)r_s16(parent + 326);
            if (actor_slot_at(slot)->health)
            {
                slot = (uint32)(sint32)r_s16(source + 326);
                if (actor_slot_at(slot)->health) ob_game_800A52C4(source, 8, 0xFFFFFFFF);
            }
            else
            {
                ob_game_800A2AEC(object, source, 500, time);
                w_u32(r_u32(source + 124) + 8, time + 100);
            }
        }
        w_u32(source + 280, time);
        w_u16(source + 300, r_u16(object + 302));
        sub_80047FF0(record);
        return set_node_velocity(r_u32(object + 44), (SCENE_VELOCITY){0});
    }
    if (!(flags & 0x10804400)) return (uint32)sub_80047FF0(record);
    sub_80047FF0(record);
    uint32 slot = (uint32)(sint32)r_s16(parent + 326);
    uint32 health = actor_slot_at(slot)->health;
    if (!health) return health;
    /* Original reads the collision record again after releasing it */
    sint32 rate = (sint16)ob_game_800B8FBC(object, r_u32(record + 52));
    level_hud.health = level_hud.health - ((uint32)rate << 6);
    if (ob_game_800A52C4(parent, (uint32)rate, 0xFFFFFFFF)) return ob_game_800AAC34(parent, time);
    if (rate < 36) return 1;
    return sound_play_at_node(0x800698C0, 255, 256, r_u32(object + 44), time, 0);
}


uint32 ob_game_800AB640(uint32 object, uint32 unused, uint32 time)
{
    FUNCTION_MARKER(0x800AB640, "GAME.BIN");
    uint32 data = r_u32(object + 108);
    ob_set_object_time(r_u32(object + 44), time);
    uint32 locals = ob_draft_scratch_acquire(64);
    uint32 result;
    if ((sint32)time < r_s32(data + 4))
    {
        uint32 speed = 0 - (uint32)(sint32)r_s16(data + 14);
        uint32 elapsed = r_u32(data + 8) - time;
        sint32 rotation = (sint32)(speed * elapsed) / 1000;
        uint32 state = r_u32(object + 124);
        uint32 heading = r_u16(data + 12) - r_u16(state + 4);
        uint32 matrix = ob_draft_unresolved_call(0x8004545C, 2, r_u32(object + 44), time);
        sub_8002ADFC(matrix, (uint32)(sint32)(sint16)heading, locals);
        sub_8002A870(locals, (uint32)(sint32)(sint16)rotation, locals + 24);
        sub_8002ADFC(locals + 24, (uint32)(sint32)(sint16)(0 - heading), locals);
        sub_80045848(r_u32(object + 44), locals);
        ob_invalidate_object_matrix(r_u32(object + 44));
        uint32 remaining = r_u32(data + 4) - time;
        sint32 velocity = (sint32)(0 - (1000 - remaining) * 500) / 1000;
        set_node_velocity(r_u32(object + 44), (SCENE_VELOCITY){.y = (uint32)velocity});
        w_u32(data + 8, time);
        w_u32(object + 100, 0x800AB640);
        w_u32(object + 92, time + 50);
        result = sub_80045EF4(object + 64);
    }
    else
    {
        ob_game_8009A704(object);
        w_u8(r_u32(object + 60) + 54, 1);
        uint32 child = r_u32(object + 136);
        if (child) ob_main_8004E66C(r_u32(child + 60));
        set_node_velocity(r_u32(object + 44), (SCENE_VELOCITY){.y = (uint32)-1000});
        SCENE_POSITION position = advance_node_position(r_u32(object + 44), time);
        uint32 x = position.x;
        uint32 z = position.z;
        sint32 classification = (sint16)terrain_above_depth_limit(x, z);
        uint32 slot = (uint32)(sint32)r_s16(object + 326);
        w_u8(0x800CBA5D + slot * 104, (uint32)classification);
        w_u16(object + 308, classification ? 1500 : 3000);
        ob_game_800AC338(object);
        uint32 duration = (uint32)(sint32)r_s16(object + 308);
        w_u32(object + 100, 0x800AB8BC);
        w_u32(object + 92, time + duration);
        sub_80045EF4(object + 64);
        result = ob_draft_unresolved_call(0x800B83FC, 4, r_u32(object + 44), 10, 300, time);
    }
    ob_draft_scratch_release(locals);
    return result;
}

uint32 ob_main_8002E64C(uint32 matrix, uint32 angles, uint32 local)
{
    FUNCTION_MARKER(0x8002E64C, "SLES_008.65");
    uint32 index = (r_u16(angles + 4) + 8) >> 4;
    uint32 a = (uint32)(sint32)r_s16(matrix);
    uint32 cosine = (uint32)(sint32)angle_sine_q14[ANGLE_QUARTER_SAMPLES + index];
    uint32 result;
    if (local)
    {
        uint32 b = (uint32)(sint32)r_s16(matrix + 6);
        uint32 sine = (uint32)(sint32)angle_sine_q14[index];
        uint32 c = (uint32)(sint32)r_s16(matrix + 2);
        uint32 d = (uint32)(sint32)r_s16(matrix + 8);
        uint32 e = (uint32)(sint32)r_s16(matrix + 4);
        uint32 f = (uint32)(sint32)r_s16(matrix + 10);
        w_u16(matrix, ob_batch5_rotate_pair(a, b, cosine, sine));
        w_u16(matrix + 2, ob_batch5_rotate_pair(c, d, cosine, sine));
        w_u16(matrix + 6, ob_batch5_rotate_pair(a, b, 0 - sine, cosine));
        w_u16(matrix + 4, ob_batch5_rotate_pair(e, f, cosine, sine));
        w_u16(matrix + 8, ob_batch5_rotate_pair(c, d, 0 - sine, cosine));
        result = ob_batch5_rotate_pair(e, f, 0 - sine, cosine);
        w_u16(matrix + 10, result);
    }
    else
    {
        uint32 sine = (uint32)(sint32)angle_sine_q14[index];
        uint32 b = (uint32)(sint32)r_s16(matrix + 2);
        uint32 c = (uint32)(sint32)r_s16(matrix + 6);
        uint32 d = (uint32)(sint32)r_s16(matrix + 8);
        uint32 e = (uint32)(sint32)r_s16(matrix + 12);
        uint32 f = (uint32)(sint32)r_s16(matrix + 14);
        w_u16(matrix + 12, ob_batch5_rotate_pair(e, f, cosine, 0 - sine));
        w_u16(matrix, ob_batch5_rotate_pair(a, b, cosine, 0 - sine));
        w_u16(matrix + 2, ob_batch5_rotate_pair(a, b, sine, cosine));
        w_u16(matrix + 6, ob_batch5_rotate_pair(c, d, cosine, 0 - sine));
        w_u16(matrix + 8, ob_batch5_rotate_pair(c, d, sine, cosine));
        result = ob_batch5_rotate_pair(e, f, sine, cosine);
        w_u16(matrix + 14, result);
    }
    return result;
}

uint32 ob_main_80018190(uint32 kind, uint32 text, uint32 submenu, uint32 selection, uint32 height)
{
    FUNCTION_MARKER(0x80018190, "SLES_008.65");
    uint32 center = (uint32)((sint32)(256 - height) / 2);
    ob_game_800BA1C8();
    draw_game_hud(simulation_ms);
    sub_8002192C(0);
    sub_80020A70(0, 0, 384, 256, 80, 60, 44, 1);
    sub_8002192C(2);
    sub_80020A70(0, 0, 384, 256, 12, 20, 36, 1);
    /* TODO Bind the missing panel helper */
    ob_draft_unresolved_call(0x800176C8, 4, 87, center, 210, height);
    if (kind == 1)
    {
        ob_main_800175A8(0x80010298, center + 26, 1);
        if (!submenu)
        {
            ob_main_800175A8(0x800102AC, center + 61, selection == 0);
            ob_main_800175A8(0x800102B4, center + 72, selection == 1);
            ob_main_800175A8(0x800102C0, center + 83, selection == 2);
        }
        else if (submenu == 2)
        {
            ob_main_800175A8(0x800102C8, center + 61, 1);
            ob_main_800175A8(0x800102D0, center + 83, selection == 13);
            ob_main_800175A8(0x800102DC, center + 83, selection == 14);
        }
    }
    else if (kind == 5)
    {
        ob_main_800175A8(0x800102E8, center + 26, 1);
        uint32 name = ob_draft_scratch_acquire(16);
        for (uint32 index = 0; index < 10; ++index)
        {
            ob_draft_unresolved_call(0x80064028, 3, name, 0x80010300, index + 1);
            uint32 style = (sint8)arena_options.arena == (sint32)index ? 2 : index == selection - 3;
            ob_main_800175A8(name, center + 52 + index * 10, style);
        }
        ob_draft_scratch_release(name);
    }
    if (kind == 7 && text) ob_main_800175A8(text, 124, 1);
    sub_8004C944(simulation_ms);
    uint32 primitive = frame_page ? 0x8008C6C8 : 0x8008CF70;
    return ob_draft_unresolved_call(0x8005B994, 2, drawing_frame->order_table_dma, primitive);
}

uint32 ob_game_800A1D74(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A1D74, "GAME.BIN");
    uint32 data = r_u32(object + 108);
    uint32 animation = r_u32(data);
    uint32 frame;
    for (;;)
    {
        frame = (uint32)((sint32)(time - r_u32(animation + 40)) / 40);
        sint32 narrow = (sint16)frame;
        if (r_s16(data + 34) < narrow)
        {
            uint32 index = (uint32)(sint32)r_s16(data + 32);
            uint32 table = r_u32(data + 4);
            uint32 callback = r_u32(table + index * 24 + 8);
            ob_draft_unresolved_call(callback, 2, object, time);
            if (r_s16(data + 34) < narrow) w_u16(data + 34, 255);
        }
        if ((sint16)frame < r_s16(animation + 44)) break;
        uint32 index = (uint32)(sint32)r_s16(data + 32);
        uint32 table = r_u32(data + 4);
        uint32 callback = r_u32(table + index * 24 + 12);
        ob_draft_unresolved_call(callback, 2, object, time);
        sint32 frames = r_s16(animation + 44);
        uint32 start = r_u32(animation + 40) + (uint32)frames * 40;
        ob_game_800ADDA8(animation, (uint32)frames, time);
        uint32 first = r_u8(data + 78);
        uint32 second = r_u8(data + 79);
        sint32 elapsed = (sint32)(time - start);
        if (first == second)
        {
            sint32 divisor = r_s16(animation + 44);
            if (!divisor) return ob_native_missing_value(0x800A1D74, "BREAK 7 signed remainder by zero");
            if (divisor == -1 && elapsed == (sint32)0x80000000)
                return ob_native_missing_value(0x800A1D74, "BREAK 6 signed remainder overflow");
            sint32 remainder = elapsed % divisor;
            w_u32(animation + 60, 0);
            w_u32(animation + 56, 0);
            w_u32(animation + 52, 0);
            w_u32(animation + 40, time - (uint32)remainder);
        }
        else
        {
            ob_game_800ADD1C(animation);
            uint32 selected = ob_game_800A1C68(object) & 0xFF;
            w_u16(data + 32, selected);
            table = r_u32(data + 4);
            ob_game_800ADC1C(animation, r_u32(table + selected * 24), start);
        }
        uint32 elapsed_now = time - r_u32(animation + 40);
        index = (uint32)(sint32)r_s16(data + 32);
        table = r_u32(data + 4);
        uint32 marker = r_u16(table + index * 24 + 20);
        index = (uint32)(sint32)r_s16(data + 32);
        w_u16(data + 34, marker);
        table = r_u32(data + 4);
        callback = r_u32(table + index * 24 + 4);
        frame = (uint32)((sint32)elapsed_now / 40);
        ob_draft_unresolved_call(callback, 2, object, time);
        if ((sint16)frame < r_s16(animation + 44)) break;
    }
    uint32 result = ob_game_800A2C80(data);
    if (result)
    {
        ob_game_800ADD44(animation, (uint32)(sint32)(sint16)frame, time);
        result = ob_game_800A200C(object, time);
    }
    return result;
}


uint32 ob_game_8009F090(uint32 object, uint32 record, uint32 time)
{
    FUNCTION_MARKER(0x8009F090, "GAME.BIN");
    ob_set_object_time(r_u32(object + 44), time);
    uint32 flags = r_u32(record + 28);
    if (flags & 0x10804400)
    {
        uint32 source = r_u32(record + 52);
        if (r_s16(source + 134) == 9)
        {
            uint32 slot = (uint32)(sint32)r_s16(object + 326);
            if (actor_slot_at(slot)->health)
            {
                uint32 data = r_u32(object + 108);
                uint32 heading = r_u16(r_u32(data) + 26);
                ob_set_object_time(r_u32(source + 44), time);
                sint32 half = r_s16(source + 138) / 2;
                sint32 angle = (sint16)(r_u16(source + 146) - (heading - 0x8000));
                if (angle < 0) angle = -angle;
                uint32 rate = (uint32)half;
                if (angle > 4096) rate = (uint32)(half < 0 ? half + 3 : half) >> 2;
                sound_play_at_node(0x8006913C, 255, 256, r_u32(object + 44), time, 0);
                sint32 narrow = (sint16)rate;
                if (narrow >= 0)
                {
                    level_hud.health = level_hud.health - ((uint32)narrow << 6);
                    if (ob_game_800A52C4(object, (uint32)narrow, 0xFFFFFFFF))
                    {
                        sound_stop_voice((uint32)(sint32)r_s16(object + 306));
                        slot = (uint32)(sint32)r_s16(object + 326);
                        w_u32(object + 288, 3);
                        w_u16(0x800CBA32 + slot * 104, 1);
                        ob_game_800A9E30(r_u32(data), 0, 0, 0, 1);
                        uint32 node = (uint32)sub_800437C4(r_u32(r_u32(object + 44) + 12), 65846);
                        ob_set_object_time(node, time);
                        set_node_position(node, (SCENE_POSITION){.y = (uint32)-1000}, time);
                        set_node_velocity(node, (SCENE_VELOCITY){.y = 200});
                        sub_80045F20(object + 64);
                        ob_game_800BCB90(object, 0, time + 50);
                    }
                }
            }
        }
    }
    else if (flags & 0x8020)
    {
        uint32 source = r_u32(record + 52);
        w_u32(object + 280, time);
        w_u16(object + 300, r_u16(source + 302));
        ob_game_800AC640(object, 2);
    }
    return (uint32)sub_80047FF0(record);
}

uint32 ob_game_800BADAC(uint32 input, uint32 time)
{
    FUNCTION_MARKER(0x800BADAC, "GAME.BIN");
    uint32 group = r_u8(input + 12);
    uint32 node = r_u32(r_u32(0x8007719C) + group * 4);
    uint32 head;
    do
    {
        uint32 object = r_u32(node + 80);
        if (object)
        {
            uint32 kind = r_u32(object + 292);
            if (kind == 48 || kind == 58) ob_game_800A8CE0(object, time);
            else if (kind >= 50 && kind <= 72 && !(kind & 1)) ob_game_800A8CE0(r_u32(node + 80), time);
            else if (kind == 157 || kind == 158) ob_game_80094CC0(object, time);
            else if (kind == 240) ob_game_800BC3C4(object);
            else if (kind == 33) ob_game_800A1AF8(object, time);
            else if (kind >= 20 && kind < 32) ob_game_800AB4E4(object, time);
            else if (kind == 11) ob_game_800BCAA0(object);
        }
        else
        {
            for (uint32 index = 0; index < 400; ++index)
            {
                uint32 identifier = r_u16(0x800CBA44 + index * 104);
                if (identifier == r_u16(node + 68))
                {
                    uint32 kind = r_u32(node + 44);
                    if (kind >= 48 && kind <= 72 && !(kind & 1))
                        w_u32(node + 44, r_u32(node + 44) + 1);
                    else ob_game_800A0B6C(index);
                }
            }
        }
        uint32 table = r_u32(0x8007719C);
        node = r_u32(node + 72);
        head = r_u32(table + group * 4);
    } while (node != head);
    return head;
}

uint32 ob_game_800BB07C(uint32 input, uint32 time)
{
    FUNCTION_MARKER(0x800BB07C, "GAME.BIN");
    uint32 group = r_u8(input + 12);
    uint32 node = r_u32(r_u32(0x8007719C) + group * 4);
    uint32 marker = 0;
    uint32 marker_known = 0;
    uint32 head;
    do
    {
        uint32 kind = r_u32(node + 96);
        if (kind == 149 || kind == 153) ob_game_800BB9E8(input, node, time);
        else if (kind == 235)
        {
            uint32 object = r_u32(node + 80);
            if (object)
            {
                w_u32(r_u32(object + 108), 1);
                ob_game_800BB630(r_u32(node + 80), 0, time);
            }
            ob_draft_unresolved_call(0x8001A4A0, 2, r_u32(node + 32), r_u32(node + 40));
            marker = r_u16(node + 52);
            marker_known = 1;
            w_u32(node + 100, 17);
            w_u16(node + 50, 1);
        }
        uint32 table = r_u32(0x8007719C);
        node = r_u32(node + 72);
        head = r_u32(table + group * 4);
    } while (node != head);
    uint32 count = r_u16(r_u32(0x80077190));
    if (!count) return count;
    uint32 index = 0;
    uint32 offset = 0;
    do
    {
        uint32 record = r_u32(0x80077194) + offset;
        if (r_u16(record + 22) == group)
        {
            uint32 kind = r_u32(record + 12);
            if (kind >= 229 && kind < 231)
            {
                /* Without a marker, retain the descriptor's existing marker value */
                if (marker_known) w_u16(record + 20, marker);
                uint32 mode = game_options.difficulty;
                if ((mode != 0 || (r_u8(record + 24) & 1))
                    && (mode != 1 || (r_u8(record + 24) & 2))
                    && (mode != 2 || (r_u8(record + 24) & 4)))
                {
                    uint32 metadata = r_u32(0x80077190);
                    uint32 limit = r_u8(record + 25);
                    uint32 level = r_u8(metadata + 42);
                    if (level < limit)
                    {
                        sint32 slot = (sint16)actor_spawn(record);
                        if ((uint32)slot < ACTOR_SLOT_COUNT)
                        {
                            uint32 base = r_u32(0x80077194);
                            record = base + offset;
                            uint32 record_group = r_u16(record + 22);
                            uint32 table = r_u32(0x8007719C);
                            head = r_u32(table + record_group * 4);
                            uint32 entry = 0x800CBA00 + (uint32)slot * 104;
                            if (!head)
                            {
                                w_u32(entry + 72, entry);
                                record_group = r_u16(record + 22);
                                w_u32(table + record_group * 4, entry);
                            }
                            else
                            {
                                uint32 last = head;
                                while (r_u32(last + 72) != head) last = r_u32(last + 72);
                                base = r_u32(0x80077194);
                                w_u32(last + 72, entry);
                                record_group = r_u16(base + offset + 22);
                                table = r_u32(0x8007719C);
                                w_u32(entry + 72, r_u32(table + record_group * 4));
                            }
                            w_u16(0x800CBA58 + (uint32)slot * 104, index);
                        }
                    }
                }
            }
        }
        count = r_u16(r_u32(0x80077190));
        ++index;
        offset += 28;
    } while (index < count);
    return 0;
}

uint32 ob_main_8002EF88(uint32 first, uint32 second, uint32 output)
{
    FUNCTION_MARKER(0x8002EF88, "SLES_008.65");
    uint32 a[9];
    uint32 b[9];
    a[0] = (uint32)(sint32)r_s16(first);
    b[0] = (uint32)(sint32)r_s16(second);
    a[1] = (uint32)(sint32)r_s16(first + 2);
    b[3] = (uint32)(sint32)r_s16(second + 6);
    a[2] = (uint32)(sint32)r_s16(first + 4);
    b[6] = (uint32)(sint32)r_s16(second + 12);
    b[1] = (uint32)(sint32)r_s16(second + 2);
    b[4] = (uint32)(sint32)r_s16(second + 8);
    b[7] = (uint32)(sint32)r_s16(second + 14);
    b[2] = (uint32)(sint32)r_s16(second + 4);
    b[5] = (uint32)(sint32)r_s16(second + 10);
    b[8] = (uint32)(sint32)r_s16(second + 16);
    a[3] = (uint32)(sint32)r_s16(first + 6);
    a[4] = (uint32)(sint32)r_s16(first + 8);
    a[5] = (uint32)(sint32)r_s16(first + 10);
    a[6] = (uint32)(sint32)r_s16(first + 12);
    a[7] = (uint32)(sint32)r_s16(first + 14);
    a[8] = (uint32)(sint32)r_s16(first + 16);
    uint32 result[9];
    for (uint32 row = 0; row < 3; ++row)
        for (uint32 column = 0; column < 3; ++column)
            result[row * 3 + column] = (a[row * 3] * b[column] + a[row * 3 + 1] * b[3 + column] + a[row * 3 + 2] * b[6 + column]) >> 14;
    w_u16(output, result[0]);
    w_u16(output + 6, result[3]);
    w_u16(output + 12, result[6]);
    w_u16(output + 2, result[1]);
    w_u16(output + 8, result[4]);
    w_u16(output + 14, result[7]);
    w_u16(output + 4, result[2]);
    w_u16(output + 10, result[5]);
    w_u16(output + 16, result[8]);
    return result[6];
}


uint32 ob_main_8004492C(uint32 object, uint32 chain, uint32 draw, uint32 flags, uint32 options)
{
    FUNCTION_MARKER(0x8004492C, "SLES_008.65");
    options &= 0xFFFF;
    if (r_u32(object + 28) || r_u32(object + 32))
    {
        uint32 node = r_u32(object + 48);
        if (node)
        {
            sub_800454BC(node);
            uint32 position = sub_80045464(r_u32(object + 48), view_sample_time);
            node = r_u32(object + 48);
            uint32 plane = ob_main_80032058(position, node + 66);
            uint32 child_offset;
            if (r_u32(object + 28))
            {
                if (r_u32(object + 32))
                {
                    uint32 vector = ob_draft_scratch_acquire(16);
                    uint32 value = r_u32(position);
                    uint32 camera = view_position.x;
                    w_u32(vector, value - camera);
                    value = r_u32(position + 4);
                    camera = view_position.y;
                    w_u32(vector + 4, value - camera);
                    value = r_u32(position + 8);
                    camera = view_position.z;
                    w_u32(vector + 8, value - camera);
                    ob_main_80029384(vector, vector);
                    uint32 x = (uint32)(sint32)r_s16(node + 66);
                    uint32 vx = r_u32(vector);
                    uint32 y = (uint32)(sint32)r_s16(node + 68);
                    uint32 vy = r_u32(vector + 4);
                    uint32 z = (uint32)(sint32)r_s16(node + 70);
                    uint32 vz = r_u32(vector + 8);
                    uint32 dot = x * vx + y * vy + z * vz;
                    ob_draft_scratch_release(vector);
                    uint32 first = (sint32)dot < 0 ? 0 : 1;
                    uint32 token = ob_main_800320F8(plane, first);
                    ob_main_8004492C(r_u32(object + 28 + first * 4), chain, draw, flags & 0xFFFF, options);
                    ob_main_80032148((uint32)(sint32)(sint16)token);
                    child_offset = first ? 28 : 32;
                    token = ob_main_800320F8(plane, first ^ 1);
                    ob_main_8004492C(r_u32(object + child_offset), chain, draw, flags & 0xFFFF, options);
                    return ob_main_80032148((uint32)(sint32)(sint16)token);
                }
                child_offset = 28;
            }
            else child_offset = 32;
            uint32 token = ob_main_800320F8(plane, child_offset == 32);
            ob_main_8004492C(r_u32(object + child_offset), chain, draw, flags & 0xFFFF, options);
            return ob_main_80032148((uint32)(sint32)(sint16)token);
        }
        if (r_u32(object + 32)) ob_main_8004492C(r_u32(object + 32), chain, draw, flags & 0xFFFF, options);
        uint32 child = r_u32(object + 28);
        if (child) return ob_main_8004492C(r_u32(object + 28), chain, draw, flags & 0xFFFF, options);
        return child;
    }
    flags |= r_u16(object + 52);
    if (chain) return ob_main_8004492C(chain, r_u32(chain + 40), draw, flags & 0xFFFF, options);
    return sub_8004434C(draw, flags & 0xFFFF, options);
}

uint32 ob_game_800963B4(uint32 object, uint32 record, uint32 time)
{
    FUNCTION_MARKER(0x800963B4, "GAME.BIN");
    uint32 flags = r_u32(record + 28);
    uint32 source = r_u32(record + 52);
    if (!(flags & 0x400180A0)) return (uint32)sub_80047FF0(record);
    uint32 kind = r_u32(object + 292);
    uint32 special = kind == 13;
    if (!special)
    {
        uint32 parent = r_u32(object + 132);
        if (parent) special = r_u32(parent + 292) == 174;
    }
    if (special)
    {
        if (flags & 0x20)
        {
            uint32 damage = r_u8(r_u32(source + 108) + 46) == 3 ? 3 : 24;
            if (ob_game_800A52C4(source, damage, 0xFFFFFFFF)) ob_game_800B3210(source, time);
        }
        else if (flags & 0x80)
        {
            if (ob_game_800A52C4(source, 24, 0xFFFFFFFF)) ob_game_800AFE94(source, time);
        }
        else if (flags & 0x8000)
        {
            if (ob_game_800A52C4(source, 24, 0xFFFFFFFF)) ob_game_800AB4E4(source, time);
        }
        if (r_u32(object + 292) == 13) sound_play_at_node(0x8006860C, 128, 256, r_u32(object + 44), time, 0);
    }
    sub_80047FF0(record);
    if (r_u32(object + 292) == 255) return 255;
    ob_set_object_time(r_u32(object + 44), time);
    SCENE_VELOCITY impact = node_velocity(r_u32(object + 44));
    ob_set_object_time(r_u32(source + 44), time);
    SCENE_VELOCITY response = node_velocity(r_u32(source + 44));
    /* original reads normals after releasing the collision record */
    if (!impact.x && r_s16(record + 16))
        response.x = 0u - response.x;
    else if (!impact.z && r_s16(record + 20))
        response.z = 0u - response.z;
    else
    {
        response.z = impact.z << 2;
        response.x = impact.x << 2;
    }
    uint32 first = sub_80045464(r_u32(object + 44), time);
    uint32 second = sub_80045464(r_u32(source + 44), time);
    sint32 first_x = r_s32(first);
    sint32 second_x = r_s32(second);
    if (second_x < first_x && (sint32)response.x > 0) response.x = 0;
    if (first_x < second_x && (sint32)response.x < 0) response.x = 0;
    sint32 first_z = r_s32(first + 8);
    sint32 second_z = r_s32(second + 8);
    if (second_z < first_z && (sint32)response.z > 0) response.z = 0;
    if (first_z < second_z && (sint32)response.z < 0) response.z = 0;
    set_node_velocity(r_u32(source + 44), response);
    uint32 data = r_u32(source + 124);
    w_u32(data, (uint32)(r_s32(data) / 2));
    w_u32(r_u32(source + 124) + 8, time + 50);
    w_u32(object + 280, time);
    uint32 result = r_u16(source + 302);
    w_u16(object + 300, result);
    return result;
}



uint32 ob_game_800B372C(uint32 object, uint32 target, uint32 time)
{
    FUNCTION_MARKER(0x800B372C, "GAME.BIN");
    if (r_u32(object + 292) == 171)
    {
        ob_set_object_time(r_u32(object + 44), time);
        set_node_velocity(r_u32(object + 44), (SCENE_VELOCITY){0});
        ob_set_object_time(r_u32(object + 44), time);
        uint32 resource = r_u32(object + 112);
        uint32 attributes = r_u32(object + 120);
        ob_game_800B5BD8(0, attributes, r_u8(resource + 40), time);
        uint32 result = ob_game_800B5C50(0, r_u32(object + 120), time);
        if (result) result = ob_game_800B5CB4(object, 0, 0, time);
        return result;
    }
    uint32 data = r_u32(object + 108);
    uint32 kind = r_u32(data + 4);
    uint32 target_data = r_u32(target + 108);
    if (kind >= 26) return 20;
    if (kind != 20 && kind != 22)
    {
        sound_play_resource(0x800660AC, 128, 15, 15, 256, 2, 0);
        kind = r_u32(data + 4);
    }
    if (kind >= 26) return 0;
    if (kind < 8) return ob_game_800B4068(target, kind);
    if (kind < 13) return ob_game_800B4164(target_data, kind - 8);
    switch (kind)
    {
    case 13: return ob_game_800B3EF0(target, 2, time);
    case 14: return ob_game_800B3EF0(target, 1, time);
    case 15: return ob_game_800B3EF0(target, 3, time);
    case 16: return ob_game_800A52C4(target, (uint32)-63, 0xFFFFFFFF);
    case 17:
        ob_game_800A52C4(target, (uint32)-15, 0xFFFFFFFF);
        return sound_play_resource(0x800660C0, 128, 15, 15, 256, 0, 0);
    case 18:
    {
        uint32 result = r_u16(target_data + 32) + 1;
        w_u16(target_data + 32, result);
        return result;
    }
    case 21:
        w_u8(target_data + 44, r_u8(target_data + 44) + 1);
        return sound_play_resource(0x800660B0, 128, 15, 15, 256, 2, 0);
    case 22:
    {
        uint32 slot = (uint32)(sint32)r_s16(object + 326);
        w_u8(target_data + 178, r_u16(0x800CBA36 + slot * 104));
        return sound_play_resource(0x800660B4, 128, 15, 15, 256, 0, 0);
    }
    case 23: return ob_game_800B3EF0(target, 4, time);
    default: return 0x800B3A6C;
    }
}

static uint32 ob_batch5_round_product14(uint32 first, uint32 second)
{
    uint32 product = first * second;
    uint32 adjustment = (sint32)(first ^ second) < 0 ? 0 - 8192 : 8192;
    return (product + adjustment) >> 14;
}

uint32 build_rotation_matrix(uint32 matrix, ROTATION_ANGLES angles)
{
    FUNCTION_MARKER(0x8002F5FC, "SLES_008.65");
    uint32 angle = angles.yaw;
    if ((sint16)angle)
    {
        uint32 value = (uint16)angle_sine_q14[ANGLE_QUARTER_SAMPLES + ((angle + 8) >> 4)];
        w_u16(matrix + 2, 0);
        w_u16(matrix, value);
        uint32 index = ((angles.yaw + 8) >> 4) * 2;
        value = (uint16)angle_sine_q14[index / 2];
        w_u16(matrix + 6, 0);
        w_u16(matrix + 8, 0x4000);
        w_u16(matrix + 10, 0);
        w_u16(matrix + 4, 0 - value);
        index = ((angles.yaw + 8) >> 4) * 2;
        value = (uint16)angle_sine_q14[index / 2];
        w_u16(matrix + 14, 0);
        w_u16(matrix + 12, value);
        index = ((angles.yaw + 8) >> 4) * 2;
        w_u16(matrix + 16, (uint16)angle_sine_q14[ANGLE_QUARTER_SAMPLES + index / 2]);
    }
    else
    {
        w_u16(matrix, 0x4000);
        w_u16(matrix + 2, 0);
        w_u16(matrix + 4, 0);
        w_u16(matrix + 6, 0);
        w_u16(matrix + 8, 0x4000);
        w_u16(matrix + 10, 0);
        w_u16(matrix + 12, 0);
        w_u16(matrix + 14, 0);
        w_u16(matrix + 16, 0x4000);
    }
    angle = angles.pitch;
    if ((sint16)angle)
    {
        uint32 index = ((angle + 8) >> 4) * 2;
        uint32 a = (uint32)(sint32)r_s16(matrix + 12);
        uint32 sine = (uint32)(sint32)angle_sine_q14[index / 2];
        uint32 first = ob_batch5_round_product14(a, sine);
        index = ((angles.pitch + 8) >> 4) * 2;
        uint32 b = (uint32)(sint32)r_s16(matrix + 16);
        sine = (uint32)(sint32)angle_sine_q14[index / 2];
        uint32 cosine_word = (uint16)angle_sine_q14[ANGLE_QUARTER_SAMPLES + index / 2];
        uint32 second = ob_batch5_round_product14(b, sine);
        index = ((angles.pitch + 8) >> 4) * 2;
        a = (uint32)(sint32)r_s16(matrix + 12);
        uint32 cosine = (uint32)(sint32)angle_sine_q14[ANGLE_QUARTER_SAMPLES + index / 2];
        uint32 third = ob_batch5_round_product14(a, cosine);
        index = ((angles.pitch + 8) >> 4) * 2;
        b = (uint32)(sint32)r_s16(matrix + 16);
        cosine = (uint32)(sint32)angle_sine_q14[ANGLE_QUARTER_SAMPLES + index / 2];
        uint32 sine_word = (uint16)angle_sine_q14[index / 2];
        uint32 fourth = ob_batch5_round_product14(b, cosine);
        w_u16(matrix + 6, first);
        w_u16(matrix + 8, cosine_word);
        w_u16(matrix + 10, second);
        w_u16(matrix + 12, third);
        w_u16(matrix + 14, 0 - sine_word);
        w_u16(matrix + 16, fourth);
    }
    angle = angles.roll;
    if (!(sint16)angle) return 0;
    uint32 index = ((angle + 8) >> 4) * 2;
    uint32 a = (uint32)(sint32)r_s16(matrix);
    uint32 cosine = (uint32)(sint32)angle_sine_q14[ANGLE_QUARTER_SAMPLES + index / 2];
    uint32 b = (uint32)(sint32)r_s16(matrix + 6);
    uint32 sine = (uint32)(sint32)angle_sine_q14[index / 2];
    uint32 center = (uint32)(sint32)r_s16(matrix + 8);
    uint32 first = ob_batch5_rotate_pair(a, b, cosine, sine);
    uint32 second = ob_batch5_round_product14(center, sine);
    index = ((angles.roll + 8) >> 4) * 2;
    uint32 c = (uint32)(sint32)r_s16(matrix + 4);
    cosine = (uint32)(sint32)angle_sine_q14[ANGLE_QUARTER_SAMPLES + index / 2];
    sine = (uint32)(sint32)angle_sine_q14[index / 2];
    uint32 d = (uint32)(sint32)r_s16(matrix + 10);
    uint32 third = ob_batch5_rotate_pair(c, d, cosine, sine);
    a = (uint32)(sint32)r_s16(matrix);
    b = (uint32)(sint32)r_s16(matrix + 6);
    uint32 fourth = ob_batch5_rotate_pair(a, b, 0 - sine, cosine);
    center = (uint32)(sint32)r_s16(matrix + 8);
    uint32 fifth = ob_batch5_round_product14(center, cosine);
    index = ((angles.roll + 8) >> 4) * 2;
    sine = (uint32)(sint32)angle_sine_q14[index / 2];
    c = (uint32)(sint32)r_s16(matrix + 4);
    cosine = (uint32)(sint32)angle_sine_q14[ANGLE_QUARTER_SAMPLES + index / 2];
    d = (uint32)(sint32)r_s16(matrix + 10);
    uint32 result = c * (0 - sine) + d * cosine;
    w_u16(matrix, first);
    w_u16(matrix + 2, second);
    w_u16(matrix + 4, third);
    w_u16(matrix + 6, fourth);
    w_u16(matrix + 8, fifth);
    w_u16(matrix + 10, result >> 14);
    return result;
}

uint32 ob_game_8009E3B0(uint32 object, uint32 reference, uint32 time)
{
    FUNCTION_MARKER(0x8009E3B0, "GAME.BIN");
    uint32 locals = ob_draft_scratch_acquire(104);
    uint32 matrix = locals + 48;
    uint32 attributes = locals + 72;
    ob_game_800B979C(r_u32(object + 44), (uint32)(sint32)r_s16(r_u32(object + 48) + 160), 6, time);
    sound_play_at_node(0x800666C4, 128, 320, r_u32(object + 44), time, 0);
    uint32 slot = (uint32)(sint32)r_s16(object + 326);
    ob_game_800C1030(attributes, 0x800CBA20 + slot * 104, 28);
    for (uint32 index = 0; index < 2; ++index)
    {
        SCENE_POSITION world_position = node_world_position(r_u32(object + 44), time);
        w_u32(attributes, world_position.x);
        w_u32(attributes + 4, world_position.y);
        w_u32(attributes + 8, world_position.z);
        SCENE_VELOCITY velocity = node_velocity(r_u32(object + 44));
        SCENE_VELOCITY launch;
        uint32 size = (uint32)(sint32)r_s16(r_u32(object + 48) + 160);
        if (!index)
        {
            w_u32(attributes, r_u32(attributes) - size);
            size = (uint32)(sint32)r_s16(r_u32(object + 48) + 160);
            w_u32(attributes + 8, r_u32(attributes + 8) + size);
            uint32 random = scene_random15();
            ob_native_pump();
            launch.x = velocity.x * 2 - ((uint32)((sint32)random >> 8) + 20);
            launch.y = velocity.y;
            random = scene_random15();
            ob_native_pump();
            launch.z = velocity.z * 2 + (uint32)((sint32)random >> 8) + 60;
        }
        else
        {
            w_u32(attributes, r_u32(attributes) + size);
            size = (uint32)(sint32)r_s16(r_u32(object + 48) + 160);
            w_u32(attributes + 8, r_u32(attributes + 8) - size);
            uint32 random = scene_random15();
            ob_native_pump();
            launch.x = velocity.x * 2 + (uint32)((sint32)random >> 8) + 80;
            launch.y = velocity.y;
            random = scene_random15();
            ob_native_pump();
            launch.z = velocity.z * 2 - (uint32)((sint32)random >> 8);
        }
        uint32 angle = angle_atan2(launch.z, launch.x);
        w_u16(attributes + 16, angle);
        sint32 allocated_slot = (sint16)actor_spawn(attributes);
        uint32 child = actor_activate_last(time);
        if (child) w_u16(r_u32(child + 124) + 4, r_u16(attributes + 16));
        uint32 random = scene_random15();
        ob_native_pump();
        if (!child || (uint32)allocated_slot >= ACTOR_SLOT_COUNT) continue;
        sub_80029F58((uint32)(sint32)(sint16)random, matrix);
        set_node_velocity(r_u32(child + 44), rotate_velocity_y(launch, random));
        sub_80045848(r_u32(child + 44), matrix);
        sint32 half_size = r_s16(r_u32(object + 48) + 160) / 2;
        ob_game_8009E750(child, (uint32)half_size, time);
        if (reference) sub_800465E8(r_u32(child + 52), reference);
        uint32 group = r_u16(attributes + 22);
        uint32 table = r_u32(0x8007719C);
        uint32 head = r_u32(table + group * 4);
        uint32 entry = 0x800CBA00 + (uint32)allocated_slot * 104;
        if (!head)
        {
            w_u32(entry + 72, entry);
            group = r_u16(attributes + 22);
            w_u32(table + group * 4, entry);
        }
        else
        {
            uint32 last = head;
            while (r_u32(last + 72) != head) last = r_u32(last + 72);
            w_u32(last + 72, entry);
            group = r_u16(attributes + 22);
            table = r_u32(0x8007719C);
            w_u32(entry + 72, r_u32(table + group * 4));
        }
    }
    ob_draft_scratch_release(locals);
    return 0;
}

static sint32 ob_batch5_cull_extent(uint32 product)
{
    uint32 doubled = (uint32)((sint32)product >> 14) << 1;
    uint32 scaled = (uint32)(sint32)(sint16)doubled * 11585;
    scaled += ((doubled ^ 0x2D41) & 0x8000) ? 0 - 8192 : 8192;
    return (sint32)scaled >> 14;
}

static void append_view_plane(CLIP_OPERATION **next, uint32 mask, CLIP_INTERSECTION intersect,
                              uint16 *threshold, uint32 delta)
{
    (*next)->mask = mask;
    (*next)->intersect = intersect;
    *threshold = (uint16)delta;
    ++clip_queue.view_count;
    ++*next;
}

uint32 build_view_planes(uint32 object)
{
    FUNCTION_MARKER(0x8003A064, "SLES_008.65");
    uint32 matrix = r_u32(0x80077590);
    uint32 product = (uint32)(sint32)r_s16(object + 22) * (uint32)(sint32)r_s16(matrix);
    CLIP_OPERATION *next = clip_queue.operations + clip_queue.object_count;
    sint32 x = ob_batch5_cull_extent(product);
    matrix = r_u32(0x80077590);
    product = (uint32)(sint32)r_s16(object + 22) * (uint32)(sint32)r_s16(matrix + 8);
    sint32 y = ob_batch5_cull_extent(product);
    matrix = r_u32(0x80077590);
    product = (uint32)(sint32)r_s16(object + 22) * (uint32)(sint32)r_s16(matrix + 16);
    sint32 z = ob_batch5_cull_extent(product);
    uint32 base = r_u32(0x80077500);
    uint32 other = r_u32(0x800774FC);
    w_u16(0x800773C6, 0);
    w_u16(0x800773B0, 0);
    uint32 delta = base - other;
    if (y < (sint32)delta) scene_clip.positive_y = 32760;
    else
    {
        if ((sint32)(base + (uint32)y) < (sint32)other) return 1;
        append_view_plane(&next, 4, clip_positive_y, &scene_clip.positive_y, delta);
    }
    base = r_u32(0x80077500);
    other = r_u32(0x800774FC);
    delta = base + other;
    if (y < (sint32)delta) scene_clip.negative_y = 32760;
    else
    {
        if ((sint32)other < (sint32)(0 - base - (uint32)y)) return 1;
        append_view_plane(&next, 8, clip_negative_y, &scene_clip.negative_y, delta);
    }
    base = r_u32(0x80077500);
    other = r_u32(0x800774F8);
    delta = base - other;
    if (x < (sint32)delta) scene_clip.right = 32760;
    else
    {
        if ((sint32)(base + (uint32)x) < (sint32)other) return 1;
        append_view_plane(&next, 1, clip_right, &scene_clip.right, delta);
    }
    base = r_u32(0x80077500);
    other = r_u32(0x800774F8);
    delta = base + other;
    if (x < (sint32)delta) scene_clip.left = 32760;
    else
    {
        if ((sint32)other < (sint32)(0 - base - (uint32)x)) return 1;
        append_view_plane(&next, 2, clip_left, &scene_clip.left, delta);
    }
    uint32 distance = scene_clip.scaled_far_z;
    base = r_u32(0x80077500);
    delta = distance - base;
    if ((sint32)delta >= z) scene_clip.far_distance = 32760;
    else
    {
        if ((sint32)(distance + (uint32)z) < (sint32)base) return 1;
        append_view_plane(&next, 16, clip_far_depth, &scene_clip.far_distance, delta);
    }
    base = r_u32(0x80077500);
    uint32 near_distance = scene_clip.projection_z;
    delta = base - near_distance;
    if ((sint32)delta >= z)
    {
        scene_clip.near_distance = 32760;
        return 0;
    }
    uint32 far_distance = scene_clip.near_z;
    if ((sint32)base < (sint32)(far_distance - (uint32)z)) return 1;
    next->mask = 32;
    next->intersect = clip_near_depth;
    scene_clip.projection_distance = (uint16)(delta);
    base = r_u32(0x80077500);
    far_distance = scene_clip.near_z;
    ++clip_queue.view_count;
    scene_clip.near_distance = (uint16)(base - far_distance);
    return 0;
}

uint32 ob_game_800AB120(uint32 object, uint32 record, uint32 time)
{
    FUNCTION_MARKER(0x800AB120, "GAME.BIN");
    uint32 slot = (uint32)(sint32)r_s16(object + 326);
    if (ob_game_800C1944(0x800CBA00 + slot * 104) == 1)
    {
        slot = (uint32)(sint32)r_s16(object + 326);
        ob_game_800C191C(0x800CBA00 + slot * 104);
        if (!r_u32(object + 64))
            ob_game_800C0744(object, 0, time + (uint32)(sint32)r_s16(object + 308));
    }
    uint32 flags = r_u32(record + 28);
    uint32 source = r_u32(record + 52);
    if (flags & 0x10904400)
    {
        uint32 state = r_u32(object + 116);
        uint32 kind = r_u8(state);
        if (kind == 4)
        {
            w_u32(state + 12, time + 5000);
            state = r_u32(object + 116);
            kind = r_u8(state);
        }
        if (kind == 5) w_u32(state + 12, r_u32(state + 12) - 500);
        if (r_u32(object + 292) == 6) goto release_record;
        slot = (uint32)(sint32)r_s16(object + 326);
        if (!actor_slot_at(slot)->health) goto release_record;
        uint32 damage = ob_game_800B8FBC(object, source);
        if (!ob_game_800A52C4(object, (uint32)(sint32)(sint16)damage, 0xFFFFFFFF)) goto release_record;
        ob_game_800B9584(r_u32(object + 44), 600, 6, time);
        sound_play_at_node(0x800666C0, 255, 256, r_u32(object + 44), time, 0);
        goto release_record;
    }
    if (flags & 0x20040000)
    {
        w_u32(object + 280, time);
        w_u16(object + 300, r_u16(source + 302));
        goto release_record;
    }
    if (flags & 0x18024)
    {
        if (r_u32(object + 292) == 11)
        {
            sound_play_at_node(0x800660BC, 128, 256, r_u32(object + 44), time, 0);
            goto release_record;
        }
        if (flags & 0x10000)
        {
            ob_set_object_time(r_u32(object + 44), time);
            w_u32(r_u32(object + 124), 0);
            set_node_velocity(r_u32(object + 44), (SCENE_VELOCITY){0});
            goto release_record;
        }
        ob_set_object_time(r_u32(object + 44), time);
        ob_game_800AC640(object, 1);
        sub_80047FF0(record);
        ob_draft_unresolved_call(0x800AC6F8, 2, object, time);
        if (r_u32(object + 128) && !r_u32(source + 128)) ob_game_8009A4A8(source, time);
        goto record_contact;
    }
    if (flags & 2)
    {
        ob_set_object_time(r_u32(object + 44), time);
        ob_game_800AC640(object, 1);
        sub_80047FF0(record);
        ob_draft_unresolved_call(0x800AC6F8, 2, object, time);
        goto record_contact;
    }
    if (!(flags & 0x200)) goto release_record;
    ob_set_object_time(r_u32(object + 44), time);
    sub_80047FF0(record);
    slot = (uint32)(sint32)r_s16(object + 326);
    if (actor_slot_at(slot)->health)
    {
        uint32 angles = r_u32(object + 124);
        uint32 node = r_u32(object + 44);
        ob_game_800BA108(object, angles + 4, r_u32(angles), node);
    }
    else sub_80046544(r_u32(object + 52));
record_contact:
    w_u32(object + 280, time);
    w_u16(object + 300, r_u16(source + 302));
    goto finish;
release_record:
    sub_80047FF0(record);
finish:
    slot = (uint32)(sint32)r_s16(object + 326);
    uint32 result = actor_slot_at(slot)->health;
    if (!result) return ob_game_800AB4E4(object, time);
    return result;
}

uint32 ob_game_800A0278(uint32 object, uint32 record, uint32 time)
{
    FUNCTION_MARKER(0x800A0278, "GAME.BIN");
    uint32 flags = r_u32(record + 28);
    uint32 source = r_u32(record + 52);
    uint32 owner = r_u32(r_u32(object + 108));
    if (flags & 0x8020)
    {
        ob_set_object_time(r_u32(source + 44), time);
        ob_set_object_time(r_u32(object + 44), time);
        w_u32(object + 280, time);
        w_u16(object + 300, r_u16(source + 302));
        if ((sint32)time < (sint32)(r_u32(source + 280) + 50)) w_u32(r_u32(source + 124), 0);
        else
        {
            uint32 slot = (uint32)(sint32)r_s16(source + 326);
            if (actor_slot_at(slot)->health) ob_game_800A52C4(source, 16, 0xFFFFFFFF);
        }
        w_u32(source + 280, time);
        uint32 contact = r_u16(object + 302);
        uint32 data = r_u32(source + 124);
        w_u16(source + 300, contact);
        w_u32(data + 8, time + 300);
        ob_game_80097FC4(r_u32(owner + 116), 5);
        w_u32(r_u32(owner + 116) + 12, time + 1000);
        w_u8(r_u32(owner + 116) + 16, 3);
        sub_80047FF0(record);
        set_node_velocity(r_u32(object + 44), (SCENE_VELOCITY){0});
        ob_game_800A1CA8(owner, 2, time);
        ob_game_800A1BD4(owner, 3);
        return ob_game_800A1BD4(owner, 0);
    }
    if (!(flags & 0x10804400)) return (uint32)sub_80047FF0(record);
    if (r_s16(source + 134) == 9)
    {
        sub_800465E8(r_u32(source + 52), r_u32(object + 52));
        return (uint32)sub_80047FF0(record);
    }
    uint32 damage = ob_game_800B8FBC(object, source) << 5;
    sub_80047FF0(record);
    uint32 holder = r_u32(object + 108);
    uint32 current_owner = r_u32(holder);
    uint32 data = r_u32(current_owner + 108);
    uint32 field;
    uint32 shape;
    uint32 effect;
    uint32 flag;
    if (r_u16(object + 302) == r_u16(data + 36))
    {
        field = 0;
        shape = (uint32)sub_800437C4(current_owner, 0x100D2);
        flag = 1;
    }
    else
    {
        field = 2;
        shape = (uint32)sub_800437C4(current_owner, 0x100D7);
        flag = 2;
    }
    sint32 amount = (sint16)damage;
    if (amount < r_u16(data + 40 + field))
    {
        w_u16(data + 40 + field, r_u16(data + 40 + field) - damage);
        uint32 result = level_hud.health - (uint32)amount;
        w_u16(shape + 56, r_u16(shape + 56) | 0x4000);
        level_hud.health = result;
        return result;
    }
    w_u16(data + 36 + field, 0xFFFF);
    w_u16(data + 40 + field, 0);
    w_u8(data + 44 + field / 2, 0xFF);
    effect = (uint32)sub_800437C4(r_u32(holder), field ? 0x100C3 : 0x100BF);
    uint32 slot = (uint32)(sint32)r_s16(owner + 326);
    w_u8(0x800CBA5D + slot * 104, r_u8(0x800CBA5D + slot * 104) | flag);
    uint32 index = r_u8(data + 44 + field / 2);
    w_u32(0x800D5C98 + index * 4, 0);
    sound_play_at_node(0x800687C8, 191, 256, r_u32(object + 44), time, 0);
    uint32 result = ob_game_800BCAA0(object);
    if (shape)
    {
        ob_main_80044080(shape, 0x800662CC);
        return ob_game_800A2558(effect, time, 10, 100, 1024, 225);
    }
    return result;
}
