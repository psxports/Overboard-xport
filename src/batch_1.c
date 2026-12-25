#include "sound.h"
#include "scene_matrices.h"
#include "actor_slots.h"
#include "fixed_angles.h"
#include "navigation.h"
#include "game_random.h"
#include "profiler.h"
#include "psx.h"
#include "game_signatures.h"
#include "draft_signatures.h"
#include "native_extra_signatures.h"
#include "native_runtime.h"
#include "decomp_208_signatures.h"

uint32 ob_game_800B03D4(uint32 object, uint32 target, uint32 time)
{
    FUNCTION_MARKER(0x800B03D4, "GAME.BIN");
    ob_set_object_time(r_u32(target + 44), time);
    SCENE_POSITION snapshot = node_world_position(r_u32(target + 44), time);
    w_u32(0x800CBA3C + r_s16(object + 326) * 104, snapshot.x);
    uint32 result = r_s16(object + 326) * 104;
    w_u32(0x800CBA40 + result, snapshot.z);
    return result;
}

uint32 ob_game_8009C65C(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x8009C65C, "GAME.BIN");
    ob_set_object_time(r_u32(object + 44), time);
    uint32 interval = 300;
    switch (r_u32(object + 288))
    {
    case 3:
        if (r_s32(object + 316) < (sint32)time)
        {
            if (!r_u32(object + 132)) ob_game_800A2C8C(object);
            ob_main_8004E66C(r_u32(object + 60)); sub_80046544(r_u32(object + 52));
            w_u32(object + 288, 29);
            return 29;
        }
        else
        {
            sint32 progress = (sint32)(1500 - (r_u32(object + 316) - time));
            sint32 size = (sint32)(((sint64)progress * 0x2AAAAAAB) >> 32) - (progress >> 31);
            if (size < 30) size = 30;
            ob_game_800A2558(r_u32(object + 44), time, 1, 50, (uint16)(progress / 3), (sint16)size);
            sound_play_at_node(0x800666C0, 128, 256, r_u32(object + 44), time, 0);
        }
        break;
    case 4:
        if (r_s32(r_u32(object + 44) + 84) >= 0)
        {
            w_u8(r_u32(object + 60) + 54, 6); w_u32(object + 288, 7); w_u32(object + 316, time + 500);
            set_node_velocity(r_u32(object + 44), (SCENE_VELOCITY){0});
        }
        break;
    case 21:
        ob_game_80092408(r_u32(0x80083E34), 0x800C84F8, time, 6);
        if (r_s32(object + 316) < (sint32)time)
        {
            w_u32(r_u32(object + 132) + 288, 7); w_u32(r_u32(object + 132) + 316, time + 500);
        }
        break;
    case 7:
        if (!r_u32(object + 132))
        {
            uint32 node = sub_800437C4(r_u32(r_u32(object + 44) + 12), 66074);
            SCENE_POSITION world_position = node_world_position(node, time);
            w_u32(0x800C5268, world_position.x);
            w_u32(0x800C5268 + 4, world_position.y);
            w_u32(0x800C5268 + 8, world_position.z);
            uint32 slot = actor_spawn(0x800C5268);
            if (slot >= ACTOR_SLOT_COUNT) break;
            uint32 child = r_u32(0x800CBA50 + slot * 104);
            if (!child) break;
            w_u32(object + 132, child); w_u32(child + 132, object);
            w_u32(r_u32(object + 132) + 316, time + 500); w_u32(r_u32(object + 132) + 288, 7);
            w_u8(0x800C8554, 0); ob_game_8009DAE0(r_u32(object + 132));
            sub_800440B8(r_u32(r_u32(r_u32(object + 132) + 136) + 48), 8);
            ob_main_8004E66C(r_u32(r_u32(object + 132) + 60));
            ob_main_8004E66C(r_u32(r_u32(r_u32(object + 132) + 136) + 60));
            ob_game_8009D81C(object, time);
        }
        /* Fall through */
    case 23:
        if (r_u8(0x800C8554))
        {
            w_u16(0x800C8552, 100); w_u16(0x800C854E, 100); w_u16(0x800C8550, 300);
            ob_game_80092408(r_u32(0x80083E34), 0x800C84F8, time, 6);
        }
        interval = 50;
        break;
    case 22:
        if (r_u8(0x800C8554)) ob_game_80092408(r_u32(0x80083E34), 0x800C84F8, time, 6);
        interval = 50;
        break;
    }
    w_u32(object + 28, time);
    return ob_game_800BCB90(object, 0, time + interval);
}

static sint32 ob_boss_remainder(sint32 value, sint32 divisor)
{
    if (!divisor) ob_native_guest_break(0x8009CEB4, 7);
    if (divisor == -1 && value == (-2147483647 - 1)) ob_native_guest_break(0x8009CEB4, 6);
    return value % divisor;
}

uint32 ob_game_8009CEB4(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x8009CEB4, "GAME.BIN");
    uint32 local = ob_draft_scratch_acquire(128), interval = 300, data;
    POLAR_VECTOR polar = {0};
    sint32 particles = 0;
    ob_set_object_time(r_u32(object + 44), time);
    data = r_u32(object + 108);
    if (r_u32(object + 288) != 7)
    {
        uint32 position = sub_80045464(r_u32(object + 44), time);
        uint32 player = sub_80045464(r_u32(r_u32(0x8006C134) + 44), time);
        polar = vector_polar(r_u32(position + 8) - r_u32(player + 8), r_u32(position) - r_u32(player));
        w_u16(0x800CBA30 + r_s16(object + 326) * 104, polar.angle);
        uint32 matrix = ob_game_800AD6E0(local, (sint16)polar.angle);
        sub_80045848(r_u32(object + 44), matrix); ob_invalidate_object_matrix(r_u32(object + 44));
        matrix = ob_game_800AD6E0(local, (sint16)polar.angle);
        sub_80045848(r_u32(r_u32(object + 136) + 44), matrix); ob_invalidate_object_matrix(r_u32(r_u32(object + 136) + 44));
    }
    switch (r_u32(object + 288))
    {
    case 7:
        if (r_s32(object + 316) < (sint32)time)
        {
            w_u32(object + 316, time + 1000); w_u32(object + 288, 23);
            ob_main_8004E680(r_u32(r_u32(object + 136) + 60));
            uint32 other = r_u32(object + 132), state = r_u32(other + 288);
            if (state != 29 && state != 3) w_u32(other + 288, 23);
            w_u16(object + 306, sound_play_at_node(0x8006A988, 128, 128, r_u32(object + 44), time, 1));
        }
        interval = 50;
        break;
    case 23:
        if ((sint32)time < r_s32(object + 316))
        {
            uint32 remaining = r_u32(object + 316) - time;
            particles = (sint32)(1000 - remaining); interval = 50;
            sub_800440B8(r_u32(r_u32(object + 136) + 48), (sint16)(256 - (sint32)(remaining * 248) / 1000));
            sound_adjust_pitch(r_s16(object + 306), r_s32(object + 316) < (sint32)time ? 1512 : 1128);
        }
        else
        {
            uint32 other = r_u32(object + 132);
            w_u32(object + 288, 0); w_u32(object + 316, time + 3000);
            uint32 state = r_u32(other + 288);
            if (state != 29 && state != 3) w_u32(other + 288, 0);
            ob_game_8009DB04(object, time);
            ob_main_8004E66C(r_u32(r_u32(object + 136) + 60)); ob_main_8004E680(r_u32(object + 60));
            sound_stop_voice(r_s16(object + 306));
        }
        break;
    case 0:
        if ((sint32)time < r_s32(object + 316)) ob_game_8009D9D4(object, time);
        else if (ob_game_800A2C80(data))
        {
            if (polar.distance < 8000)
            {
                ob_game_800B7DA8(r_u32(object + 120), 18);
                w_u32(object + 288, 30); w_u32(object + 316, time + 3000);
                ob_game_800A1CA8(object, 1, time);
                ob_game_800A1BD4(object, 2); ob_game_800A1BD4(object, 10); ob_game_800A1BD4(object, 4);
                ob_game_800A1BD4(object, 9); ob_game_800A1BD4(object, 11);
            }
            else
            {
                w_u32(object + 288, 31); w_u32(object + 316, time + 999999);
                ob_game_800A1CA8(object, 12, time);
                ob_game_800A1BD4(object, 4); ob_game_800A1BD4(object, 11); ob_game_800A1BD4(object, 9); ob_game_800A1BD4(object, 3);
            }
        }
        else { w_u32(object + 288, 31); w_u32(object + 316, time); }
        break;
    case 30:
        if (r_s16(data + 32) == 2 || (uint16)(r_u16(data + 32) - 6) < 3)
        { interval = 150; ob_game_8009DB74(object, polar.distance, time); }
        break;
    case 31:
        if ((sint32)time < r_s32(object + 316)) ob_game_8009D9D4(object, time);
        else
        {
            uint32 other = r_u32(object + 132), state = r_u32(other + 288);
            if (state == 29 || state == 3) { w_u32(object + 288, 0); w_u32(object + 316, time + 3000); }
            else
            {
                w_u32(other + 288, 22); w_u32(r_u32(object + 132) + 316, time + 1000);
                w_u32(object + 316, time + 1000); w_u32(object + 288, 22);
                uint32 x = 0 - r_u32(0x800C8518), z = 0 - r_u32(0x800C8520);
                w_u32(0x800C8518, x); w_u32(0x800C8520, z);
                SCENE_POSITION first_position = node_world_position(r_u32(object + 44), time);
                w_u32(0x800C84F8, first_position.x);
                w_u32(0x800C84F8 + 4, first_position.y);
                w_u32(0x800C84F8 + 8, first_position.z);
                SCENE_POSITION world_position = node_world_position(r_u32(r_u32(object + 136) + 44), time);
                w_u32(0x800C84F8, world_position.x);
                w_u32(0x800C84F8 + 4, world_position.y);
                w_u32(0x800C84F8 + 8, world_position.z);
                ob_game_8009DAE0(object);
                ob_main_8004E66C(r_u32(object + 60)); ob_main_8004E680(r_u32(r_u32(object + 136) + 60));
                sub_800440B8(r_u32(r_u32(object + 136) + 48), 256);
                w_u16(0x800C8552, 300); w_u16(0x800C8550, 300); w_u16(0x800C854E, 100);
                w_u16(object + 306, sound_play_at_node(0x8006A988, 128, 512, r_u32(object + 44), time, 1));
            }
        }
        break;
    case 22:
        if ((sint32)time < r_s32(object + 316))
        {
            interval = 50;
            sint32 scale = (sint32)((r_u32(object + 316) - time) * 248) / 1000;
            sub_800440B8(r_u32(r_u32(object + 136) + 48), (sint16)(scale + 8));
            sound_update_at_node(r_s16(object + 306), r_u32(object + 44), 128, time);
            sound_adjust_pitch(r_s16(object + 306), r_s32(object + 316) < (sint32)time ? 1512 : 1128);
        }
        else
        {
            ob_main_8004E66C(r_u32(r_u32(object + 136) + 60));
            uint32 other = r_u32(object + 132), state = r_u32(other + 288);
            if (state == 29 || state == 3) { w_u32(object + 288, 23); w_u32(object + 316, time + 1000); }
            else
            {
                ob_game_8009D81C(other, time); w_u32(r_u32(object + 132) + 288, 23);
                w_u32(r_u32(object + 132) + 316, time + r_u32(0x800C8530));
                w_u32(object + 288, 7); w_u32(object + 316, time + r_u32(0x800C8530));
            }
            ob_game_8009DAE0(object);
            sub_800440B8(r_u32(r_u32(object + 136) + 48), 8);
            sound_stop_voice(r_s16(object + 306));
        }
        break;
    case 3:
        if (r_s32(object + 316) < (sint32)time)
        {
            uint32 other = r_u32(object + 132);
            if (r_u32(other + 288) == 29) ob_game_800A2C8C(other);
            else
            {
                w_u32(other + 132, 0); w_u32(r_u32(object + 132) + 288, 7); w_u32(r_u32(object + 132) + 316, time + 500);
            }
            uint32 result = ob_game_800BCAA0(object);
            ob_draft_scratch_release(local); return result;
        }
        else
        {
            sint32 remaining = (sint32)(r_u32(object + 316) - time);
            uint32 dying = r_u32(r_u32(object + 132) + 288) == 29;
            sint32 progress = (sint32)((dying ? 11000 : 2500) - (uint32)remaining), volume = progress / 2;
            sint32 size = progress / (dying ? 10 : 4), minimum = dying ? 60 : 20;
            if (size < minimum) size = minimum;
            ob_game_800A2558(r_u32(object + 44), time, 1, 50, (uint16)volume, (sint16)size);
            sound_play_at_node(0x800666C0, volume >= 251 ? 250 : volume, 256, r_u32(object + 44), time, 0);
        }
        break;
    }
    if (particles)
    {
        uint32 effect = local + 32;
        ob_game_800B8E40(r_u32(object + 44), effect, time);
        w_u8(effect + 92, 12); w_u32(effect + 44, 0x800C48E4); w_u32(effect + 56, 1500);
        w_u16(effect + 86, 100); w_u16(effect + 90, 100);
        w_u16(effect + 88, ob_boss_remainder(scene_random15(), particles) + particles);
        sint32 half = particles / 2, quarter = particles / 4;
        w_u32(effect + 32, ob_boss_remainder(scene_random15(), half) - quarter);
        w_u32(effect + 36, ob_boss_remainder(scene_random15(), particles) + 100);
        w_u32(effect + 40, ob_boss_remainder(scene_random15(), half) - quarter);
        w_u8(effect + 93, 4); ob_game_80092408(r_u32(0x80083E34), effect, time, 6);
    }
    w_u32(object + 28, time);
    uint32 result = ob_game_800BCB90(object, 0, time + interval);
    ob_draft_scratch_release(local);
    return result;
}

uint32 ob_game_8009E8FC(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x8009E8FC, "GAME.BIN");
    if (time == r_u32(object + 28)) return time;
    uint32 data = r_u32(object + 108), local = ob_draft_scratch_acquire(160);
    uint32 state = r_u32(object + 288);
    w_u32(object + 28, time);
    if (state != 3)
    {
        sint32 speed = ((sint32)(time - r_u32(object + 332)) >> 8) + 200;
        if (speed >= 1801) speed = 1800;
        ob_game_800A9E30(r_u32(data), 0, speed, 0, 1);
    }
    if ((sint32)time >= r_s32(object + 316))
    {
        uint32 node = sub_800437C4(r_u32(r_u32(object + 44) + 12), 65846);
        ob_set_object_time(node, time);
        state = r_u32(object + 288);
        switch (state)
        {
        case 3:
        {
            sint32 height = (sint32)node_world_position(node, time).y;
            if (height >= 10001 || !r_u32(data))
            {
                sound_play_resource(0x800666C4, 255, 15, 15, 256, 0, 0);
                uint32 shape = sub_800437C4(object, 65842);
                ob_main_80044080(shape, 0x800662CC);
                w_u32(object + 288, 20);
                uint32 result = ob_game_800A2C8C(object);
                ob_draft_scratch_release(local); return result;
            }
            sint32 count = height >> 11;
            if (count <= 0) count = 1;
            ob_game_800A2558(node, time, count, 100, (uint16)height, 450);
            uint32 pitch = (scene_random15() & 127) + 64;
            sound_play_at_node(0x800666C0, 128, pitch, r_u32(object + 44), time, 0);
            SCENE_POSITION world_position = node_world_position(r_u32(object + 44), time);
            w_u32(local + 16, world_position.x);
            w_u32(local + 20, world_position.y);
            w_u32(local + 24, world_position.z);
            ob_main_800452A4(r_u32(object + 44), time, local + 28);
            SCENE_VELOCITY launch_velocity = node_velocity(r_u32(object + 44));
            w_u32(local + 48, launch_velocity.x);
            w_u32(local + 52, launch_velocity.y);
            w_u32(local + 56, launch_velocity.z);
            w_u32(local + 20, 7000);
            ob_game_8009F360(r_u32(object + 104), local + 16, object, time);
            w_u32(object + 316, time + 200);
            break;
        }
        case 13:
            w_u32(object + 316, time + 2000); w_u32(object + 288, 14);
            set_node_velocity(node, (SCENE_VELOCITY){.y = (uint32)-150});
            if (r_s16(object + 306) == -1) w_u16(object + 306, sound_play_at_node(0x80069138, 255, 128, r_u32(object + 44), time, 1));
            break;
        case 14:
        case 15:
            w_u32(object + 316, time + (state == 14 ? 3000 : 3750)); w_u32(object + 288, state == 14 ? 18 : 13);
            set_node_velocity(node, (SCENE_VELOCITY){0}); sound_stop_voice(r_s16(object + 306)); w_u16(object + 306, -1);
            break;
        case 18:
            if ((sint32)(time - r_u32(object + 332)) <= 57600)
            {
                uint32 position = sub_80045464(r_u32(object + 44), time);
                uint32 player = sub_80045464(r_u32(r_u32(0x8006C134) + 44), time);
                (void)vector_polar(r_u32(player + 8) - r_u32(position + 8), r_u32(player) - r_u32(position));
                w_u32(object + 288, 12); w_u32(object + 316, time + 3000);
            }
            else
            {
                w_u32(object + 316, time + 2000); w_u32(object + 288, 15);
                if (r_s16(object + 306) == -1) w_u16(object + 306, sound_play_at_node(0x80069138, 255, 128, r_u32(object + 44), time, 1));
                set_node_velocity(node, (SCENE_VELOCITY){.y = 150});
            }
            break;
        case 20:
            break;
        default:
            w_u32(object + 316, time + 2000); w_u32(object + 288, 15);
            if (r_s16(object + 306) == -1) w_u16(object + 306, sound_play_at_node(0x80069138, 255, 128, r_u32(object + 44), time, 1));
            uint32 animation = r_u32(object + 120);
            w_u16(animation + 130, r_u16(animation + 130) | 0x4000);
            ob_game_800B5CB4(object, 0, r_s16(r_u32(data) + 26), time);
            set_node_velocity(node, (SCENE_VELOCITY){.y = 150});
            break;
        }
    }
    state = r_u32(object + 288);
    if (state != 3)
    {
        uint32 threshold = r_u16(object + 320), angle = r_u16(r_u32(data) + 26);
        if ((sint16)(angle - threshold) >= 0 && (sint16)(threshold - r_u16(object + 298)) >= 0)
        {
            ob_game_800B7C7C(r_u32(object + 120), 9, 1);
            for (uint32 i = 0; i < 4; ++i)
            {
                if (i) w_u8(r_u32(object + 120) + 113, i);
                ob_game_800B5CB4(object, 1, (sint16)(r_u16(r_u32(data) + 26) - 1536), time);
                ob_game_800B5CB4(object, 1, (sint16)(r_u16(r_u32(data) + 26) + 1536), time);
            }
            ob_game_800B7DA8(r_u32(object + 120), 6);
            w_u16(object + 320, r_u16(object + 320) + 0x2000);
        }
        w_u16(object + 298, r_u16(r_u32(data) + 26)); state = r_u32(object + 288);
    }
    uint32 result = 20;
    if (state == 12) ob_game_800B5CB4(object, 0, r_s16(r_u32(data) + 26), time);
    if (state != 20) result = ob_game_800BCB90(object, 0, time + 300);
    ob_draft_scratch_release(local);
    return result;
}

uint32 ob_game_8009FA5C(uint32 object, uint32 contact)
{
    FUNCTION_MARKER(0x8009FA5C, "GAME.BIN");
    sub_800465E8(r_u32(object + 52), r_u32(contact + 48));
    return sub_80047FF0(contact);
}

uint32 ob_game_800B75F0(uint32 object, uint32 contact)
{
    FUNCTION_MARKER(0x800B75F0, "GAME.BIN");
    sub_800465E8(r_u32(contact + 8), r_u32(contact + 48));
    return sub_80047FF0(contact);
}

uint32 ob_game_800B5B48(uint32 object, uint32 contact, uint32 time)
{
    FUNCTION_MARKER(0x800B5B48, "GAME.BIN");
    sound_play_at_node(0x800666C0, 128, 128, r_u32(object + 44), time, 0);
    ob_game_800B8D40(r_u32(object + 44), 0, time);
    ob_game_800B982C(r_u32(object + 44), 250, 6, time);
    sub_80047FF0(contact);
    return ob_game_800B6C38(object);
}

uint32 ob_game_8009A3C4(uint32 object, uint32 contact, uint32 time)
{
    FUNCTION_MARKER(0x8009A3C4, "GAME.BIN");
    if (r_u32(contact + 28) & 0x8020)
    {
        uint32 target = r_u32(contact + 52);
        sound_play_at_node(0x800666C0, 128, 256, r_u32(object + 44), time, 0);
        ob_game_8009A4A8(target, time);
        sub_800465E8(r_u32(object + 52), r_u32(contact + 48));
        return sub_80047FF0(contact);
    }
    sound_play_at_node(0x800666C0, 128, 256, r_u32(object + 44), time, 0);
    ob_game_800B7EEC(r_u32(object + 44), 0, time);
    sub_80047FF0(contact);
    return ob_game_800B6C38(object);
}

uint32 ob_game_800B7418(uint32 object, uint32 contact, uint32 time)
{
    FUNCTION_MARKER(0x800B7418, "GAME.BIN");
    uint32 target = r_u32(contact + 52);
    if (r_u32(target + 292) != 224) sub_800465E8(r_u32(contact + 8), r_u32(contact + 48));
    if (r_u32(object + 104))
    {
        if (!(r_u32(contact + 28) & 0x10804400) || r_s16(target + 132) != 5)
        {
            uint32 flags = r_u16(object + 142);
            w_u32(object + 128, time - 1); w_u16(object + 142, (flags & 0xFFF) | 0x3000);
        }
        w_u32(object + 104, 0);
    }
    else
    {
        if (r_u32(contact + 28) & 0x10804400)
        {
            sint32 damage = r_s16(target + 138);
            if (damage < 0) damage = (sint16)ob_game_800B8F08(r_u32(object + 44), r_u32(object + 44), r_s16(object + 140), (sint16)(0 - damage));
            sint32 health = r_s16(object + 144);
            if (health - damage > 0) w_u16(object + 144, health - damage);
            else if (health)
            {
                uint32 flags = r_u16(object + 142);
                w_u32(object + 128, time + 100000); w_u16(object + 144, 0); w_u16(object + 142, (flags & 0xFFF) | 0x1000);
            }
        }
        if ((r_u16(object + 142) & 0x3000) == 0x1000 && (r_u32(contact + 28) & 0x8020) &&
            (sint16)approximate_distance_xz(r_u32(r_u32(object + 44) + 108), r_u32(r_u32(object + 44) + 116),
                r_u32(r_u32(target + 44) + 108), r_u32(r_u32(target + 44) + 116)) < r_s16(object + 140) / 2)
            ob_game_8009A4A8(r_u32(contact + 52), time);
    }
    return sub_80047FF0(contact);
}

uint32 ob_game_8009F360(uint32 owner, uint32 descriptor, uint32 parent, uint32 time)
{
    FUNCTION_MARKER(0x8009F360, "GAME.BIN");
    uint32 local = ob_draft_scratch_acquire(8);
    w_u32(local, 0); sub_800262CC(local, 160);
    uint32 object = r_u32(local);
    if (object) ob_game_8009F3DC(object, owner, descriptor, parent, time);
    uint32 result = r_u32(local);
    ob_draft_scratch_release(local); return result;
}

uint32 ob_game_8009DB60(uint32 object)
{
    FUNCTION_MARKER(0x8009DB60, "GAME.BIN");
    w_u32(r_u32(object + 108) + 4, 0x800C510C);
    return 0x800C510C;
}

uint32 ob_game_8009DB04(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009DB04, "GAME.BIN");
    ob_game_8009DB60(object); ob_game_800A1CA8(object, 0, time); ob_game_800A1BD4(object, 3);
    return ob_game_800A1D74(object, time);
}

uint32 ob_game_8009DAE0(uint32 object)
{
    FUNCTION_MARKER(0x8009DAE0, "GAME.BIN");
    ob_game_800A2C78(r_u32(object + 108));
    return 0;
}

uint32 ob_game_8009DB74(uint32 object, uint32 distance, uint32 time)
{
    FUNCTION_MARKER(0x8009DB74, "GAME.BIN");
    uint32 animation = r_u32(object + 120);
    if (r_s8(animation + 135) != 6) ob_game_800B7C7C(animation, 6, 0);
    uint32 child = ob_game_800B5CB4(object, 0, 0, time);
    if (child) sub_800465E8(r_u32(child + 52), r_u32(object + 52));
    uint32 result = ob_game_800B5CB4(object, 1, 0, time);
    if (result) return sub_800465E8(r_u32(result + 52), r_u32(object + 52));
    return result;
}

uint32 ob_game_8009D9D4(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009D9D4, "GAME.BIN");
    if (r_u32(r_u32(object + 132) + 288) != 29) return 29;
    uint32 position = sub_80045464(r_u32(object + 44), time);
    uint32 player = sub_80045464(r_u32(r_u32(0x8006C134) + 44), time);
    POLAR_VECTOR polar = vector_polar(r_u32(player + 8) - r_u32(position + 8), r_u32(player) - r_u32(position));
    uint32 distance = polar.distance;
    SCENE_VELOCITY velocity = {0};
    if (distance - 5001 >= 999)
    {
        sint32 angle = (sint16)polar.angle;
        if (distance < 5000) angle = (sint16)(polar.angle ^ 0x8000);
        velocity = rotate_velocity_y((SCENE_VELOCITY){.z = 800}, (uint32)angle);
    }
    uint32 result = set_node_velocity(r_u32(object + 44), velocity);
    return result;
}

uint32 ob_game_8009D81C(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009D81C, "GAME.BIN");
    uint32 node = sub_800437C4(r_u32(r_u32(object + 44) + 12), 66074);
    uint32 position = sub_80045464(node, time), row = 0x800CBA20 + r_s16(r_u32(object + 132) + 326) * 104;
    uint32 random = scene_random15();
    w_u32(row, r_u32(position) - 0x3FFF + (random & 0x7FFF)); w_u32(row + 4, r_u32(position + 4));
    random = scene_random15(); w_u32(row + 8, r_u32(position + 8) - 0x3FFF + (random & 0x7FFF));
    set_node_position(r_u32(r_u32(object + 132) + 44), (SCENE_POSITION){r_u32(row), r_u32(row + 4), r_u32(row + 8)}, time);
    set_node_position(r_u32(r_u32(r_u32(object + 132) + 136) + 44), (SCENE_POSITION){r_u32(row), r_u32(row + 4), r_u32(row + 8)}, time);
    ob_game_800B8E40(node, 0x800C84F8, time);
    w_u8(0x800C8554, 8); w_u32(0x800C8524, 0x800C48E4); w_u8(0x800C8555, 4);
    POLAR_VECTOR polar = vector_polar(r_u32(row + 8) - r_u32(position + 8), r_u32(row) - r_u32(position));
    SCENE_VELOCITY velocity = rotate_velocity_y((SCENE_VELOCITY){.z = 4500}, polar.angle);
    w_u32(0x800C8518, velocity.x);
    w_u32(0x800C851C, velocity.y);
    w_u32(0x800C8520, velocity.z);
    uint32 result = (polar.distance << 8) / 4500;
    w_u32(0x800C8530, result); return result;
}

uint32 ob_game_800B8D40(uint32 node, uint32 unused, uint32 time)
{
    FUNCTION_MARKER(0x800B8D40, "GAME.BIN");
    uint32 local = ob_draft_scratch_acquire(96);
    ob_game_800B8E40(node, local, time);
    w_u32(local + 44, 0x800C48C4); w_u32(local + 56, 900);
    w_u16(local + 88, 250); w_u8(local + 92, 8); w_u16(local + 86, 125); w_u16(local + 90, 125); w_u8(local + 93, 4);
    uint32 result = ob_game_80092408(r_u32(0x80083E34), local, time, 1);
    ob_draft_scratch_release(local); return result;
}

uint32 ob_game_8009F3DC(uint32 object, uint32 owner, uint32 descriptor, uint32 parent, uint32 time)
{
    FUNCTION_MARKER(0x8009F3DC, "GAME.BIN");
    uint32 local = ob_draft_scratch_acquire(88);
    w_u32(descriptor + 64, 0x8006912C); w_u32(descriptor + 68, local); w_u32(descriptor + 72, 0);
    w_u16(descriptor + 60, (scene_random15() & 511) + 200); w_u32(descriptor + 80, 6);
    w_u32(descriptor + 32, (scene_random15() & 2047) - 1024);
    w_u32(descriptor + 36, 988 - (scene_random15() & 1023));
    w_u32(descriptor + 40, (scene_random15() & 2047) - 1024); w_u32(descriptor + 44, 0); w_u16(descriptor + 86, 0);
    w_u32(descriptor + 96, 0x800CBA00 + r_s16(parent + 326) * 104);
    ob_game_800B66C4(object, owner, descriptor, time);
    w_u32(object + 52, 0); w_u32(object + 100, 0x8009F544); w_u32(object + 92, time + 100);
    sub_80045EF4(object + 64); ob_invalidate_object_matrix(r_u32(object + 44));
    uint32 x = (scene_random15() & 0x3FFF) - 0x2000, y = (scene_random15() & 0x3FFF) - 0x2000;
    uint32 z = (scene_random15() & 0x3FFF) - 0x2000;
    w_u32(object + 108, ob_game_800A9D9C(r_u32(object + 44), x, y, z));
    ob_draft_scratch_release(local); return object;
}

uint32 ob_game_8009F544(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x8009F544, "GAME.BIN");
    ob_set_object_time(r_u32(object + 44), time);
    uint32 node = r_u32(object + 44), elapsed = time - r_u32(object + 28);
    w_u32(node + 136, r_u32(node + 136) - elapsed);
    update_velocity_flags(r_u32(object + 44)); ob_invalidate_object_matrix(r_u32(object + 44));
    w_u32(object + 28, time); w_u32(object + 92, time + 100);
    return sub_80045EF4(object + 64);
}
