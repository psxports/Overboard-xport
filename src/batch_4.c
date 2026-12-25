#include "scene_matrices.h"
#include "navigation.h"
#include "game_camera.h"
#include "archive_files.h"
#include "memory_frontier.h"
#include "native_graphics.h"
#include "frame.h"
#include "world_grid.h"
#include "game_random.h"
#include "results.h"
#include "session.h"
#include "sound.h"
#include "profiler.h"
#include "game_clock.h"
#include "fixed_angles.h"
#include "psx.h"
#include "draft_signatures.h"
#include "native_extra_signatures.h"
#include "native_runtime.h"
#include "game_signatures.h"
#include "decomp_208_signatures.h"
#include "native_timers.h"

uint32 ob_main_80020BD8(uint32 texture, uint32 pixels, uint32 palette)
{
    FUNCTION_MARKER(0x80020BD8, "SLES_008.65");
    uint32 clut_handle = sub_80025874(r_u32(texture) >> 17);
    uint32 page_handle = sub_80025874((r_u32(texture) >> 2) & 32767);
    uint32 page = r_u32(page_handle), clut = r_u32(clut_handle);
    uint32 local = ob_draft_scratch_acquire(8);
    w_u16(local + 4, 4); w_u16(local + 6, 16);
    w_u16(local, (((page >> 16) & 15) << 6) + ((page >> 6) & 60));
    w_u16(local + 2, ((page >> 8) & 240) + (((page >> 16) << 4) & 256));
    ob_draft_unresolved_call(0x8005C504, 1, 0);
    ob_draft_unresolved_call(0x8005C7C8, 2, local, pixels);
    clut = (clut >> 2) << 4;
    w_u16(local, clut & 1023); w_u16(local + 2, clut >> 10);
    w_u16(local + 4, 16); w_u16(local + 6, 1);
    ob_draft_unresolved_call(0x8005C7C8, 2, local, palette);
    uint32 result = ob_draft_unresolved_call(0x8005C504, 1, 0);
    ob_draft_scratch_release(local);
    return result;
}

uint32 ob_main_8002A110(uint32 vector, uint32 output)
{
    FUNCTION_MARKER(0x8002A110, "SLES_008.65");
    sint32 x = r_s16(vector), z = r_s16(vector + 4);
    uint32 length = refined_sqrt((uint32)(x * x) + (uint32)(z * z));
    sint32 divisor = (sint16)length;
    if (divisor)
    {
        sint32 first = (sint32)((uint32)(sint32)r_s16(vector) << 14) / divisor;
        sint32 second = (sint32)((uint32)(sint32)r_s16(vector + 4) << 14) / divisor;
        w_u16(output + 2, 0);
        w_u16(output, second); w_u16(output + 4, 0 - (uint32)first);
        sint32 y = -r_s16(vector + 2);
        w_u16(output + 8, length);
        w_u16(output + 6, (y * (sint16)first) >> 14);
        y = -r_s16(vector + 2);
        w_u16(output + 10, (y * (sint16)second) >> 14);
        w_u16(output + 12, r_u16(vector));
        w_u16(output + 14, r_u16(vector + 2));
        uint32 result = r_u16(vector + 4);
        w_u16(output + 16, result);
        return result;
    }
    w_u16(output, 16384); w_u16(output + 2, 0); w_u16(output + 4, 0);
    w_u16(output + 6, 0); w_u16(output + 8, 0);
    w_u16(output + 10, r_s16(vector + 2) > 0 ? (uint32)-16384 : 16384);
    w_u16(output + 12, 0);
    sint32 result = r_s16(vector + 2);
    w_u16(output + 14, result > 0 ? 16384 : (uint32)-16384);
    w_u16(output + 16, 0);
    return (uint32)result;
}

uint32 ob_main_8001A4A0(uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x8001A4A0, "SLES_008.65");
    uint32 map = r_u32(0x80077644);
    uint32 origin = world_grid.origin_x;
    return sub_8001A4B0(x, z, origin, map);
}

uint32 ob_main_80016D24(uint32 intensity)
{
    FUNCTION_MARKER(0x80016D24, "SLES_008.65");
    return ob_main_80016d2c(intensity, gpu_packets.limit);
}

uint32 ob_main_80016d2c(uint32 intensity, uint32 end)
{
    FUNCTION_MARKER(0x80016D2C, "SLES_008.65");
    uint32 packet = gpu_packets.cursor;
    if ((sint32)(end - packet) < 12)
        return 1;
    uint32 previous = gpu_packets.tail;
    uint32 tag = r_u32(previous);
    uint32 old_tag = r_u32(previous);
    gpu_packets.cursor = packet + 36;
    gpu_packets.tail = packet;
    w_u32(previous, (tag & 0xFF000000) | (packet & 0xFFFFFF));
    POLY_G4 *polygon = (POLY_G4 *)psx_addr(packet, sizeof(POLY_G4));
    setPolyG4(polygon);
    setSemiTrans(polygon, 1);
    for (uint32 vertex = 0; vertex < 4; ++vertex)
        for (uint32 channel = 0; channel < 3; ++channel)
            w_u8(packet + 4 + vertex * 8 + channel, vertex < 2 ? intensity : 0);
    uint32 tail = gpu_packets.tail;
    w_u16(packet + 8, 0);
    w_u16(packet + 10, 0);
    w_u16(packet + 16, 384);
    w_u16(packet + 18, 0);
    w_u16(packet + 24, 0);
    w_u16(packet + 26, 256);
    w_u16(packet + 32, 384);
    w_u16(packet + 34, 256);
    uint32 result = (r_u32(tail) & 0xFF000000) | (old_tag & 0xFFFFFF);
    w_u32(tail, result);
    return result;
}

uint32 ob_main_80016E4C(uint32 mode)
{
    FUNCTION_MARKER(0x80016E4C, "SLES_008.65");
    uint32 end = gpu_packets.limit;
    uint32 packet = gpu_packets.cursor;
    uint32 previous = gpu_packets.tail;
    uint32 old_tag = r_u32(previous);
    if ((sint32)(end - packet) < 64) return 1;
    uint32 tag = r_u32(previous);
    w_u32(previous, (tag & 0xFF000000) | (packet & 0xFFFFFF));
    DRAWENV draw = drawing_frame->draw;
    gpu_packets.tail = packet;
    gpu_packets.cursor = packet + 64;
    draw.dtd = (uint8)mode;
    write_draw_environment(packet, &draw);
    ob_native_pump();
    uint32 tail = gpu_packets.tail;
    uint32 result = (r_u32(tail) & 0xFF000000) | (old_tag & 0xFFFFFF);
    w_u32(tail, result);
    return result;
}

uint32 ob_main_8002ACA8(uint32 matrix, uint32 angle, uint32 output)
{
    FUNCTION_MARKER(0x8002ACA8, "SLES_008.65");
    uint32 offset = (((angle & 65535) + 8) >> 4) * 2;
    uint32 cosine = (uint32)angle_sine_q14[ANGLE_QUARTER_SAMPLES + offset / 2];
    uint32 sine = (uint32)angle_sine_q14[offset / 2];
    uint32 x[3], y[3];
    for (uint32 row = 0; row < 3; ++row)
    {
        x[row] = (uint32)r_s16(matrix + row * 6);
        y[row] = (uint32)r_s16(matrix + row * 6 + 2);
    }
    w_u16(output + 2, (uint32)((sint32)(x[0] * sine + y[0] * cosine) >> 14));
    w_u16(output, (uint32)((sint32)(x[0] * cosine - y[0] * sine) >> 14));
    uint32 value = r_u16(matrix + 4);
    w_u16(output + 6, (uint32)((sint32)(x[1] * cosine - y[1] * sine) >> 14));
    w_u16(output + 8, (uint32)((sint32)(x[1] * sine + y[1] * cosine) >> 14));
    w_u16(output + 4, value);
    value = r_u16(matrix + 10);
    w_u16(output + 12, (uint32)((sint32)(x[2] * cosine - y[2] * sine) >> 14));
    w_u16(output + 10, value);
    w_u16(output + 14, (uint32)((sint32)(x[2] * sine + y[2] * cosine) >> 14));
    value = r_u16(matrix + 16);
    w_u16(output + 16, value);
    return value;
}

uint32 ob_main_80049318(uint32 contact)
{
    FUNCTION_MARKER(0x80049318, "SLES_008.65");
    uint32 state = r_u32(contact + 20), first = r_u32(contact + 4), second = r_u32(contact + 8);
    sub_80048994(contact);
    sint32 maximum = r_s32(contact + 76);
    sint32 value = r_s32(contact + 80);
    if (maximum < value) maximum = value;
    value = r_s32(contact + 72);
    if (value < maximum) value = maximum;
    uint32 flags = r_u32(state) & 0xFFFFFFF7;
    w_u32(state, flags);
    if (value >= 0)
    {
        w_u32(state, flags | 16);
        w_u32(first + 256, 0); w_u32(second + 256, 0);
        return 0;
    }
    w_u32(state, flags | 32);
    uint32 mask = r_u32(second + 136) & r_u32(first + 160);
    uint32 other = r_u32(first + 136);
    w_u32(first + 256, mask);
    w_u32(second + 256, other & r_u32(second + 160));
    return 8;
}

uint32 ob_main_80049CEC(uint32 contact)
{
    FUNCTION_MARKER(0x80049CEC, "SLES_008.65");
    sub_80048994(contact);
    w_u32(0x80078EE8, r_u32(contact + 72));
    w_u32(0x80078EEC, r_u32(contact + 76));
    uint32 value = r_u32(contact + 80);
    w_u16(0x80078ED8, 0); w_u16(0x80078EDA, 0); w_u16(0x80078EDC, 0);
    w_u32(0x80078EF0, value);
    uint32 state = r_u32(contact + 20), first = r_u32(contact + 4);
    uint32 flags = r_u32(state), second = r_u32(contact + 8);
    uint32 field, result;
    if (flags & 0x10000)
    {
        for (uint32 axis = 0; axis < 3; ++axis)
            if (!r_u32(contact + 72 + axis * 4))
                w_u16(0x80078ED8 + axis * 2, r_u32(contact + 48 + axis * 4) == r_u32(contact + 36 + axis * 4) ? (uint32)-16384 : 16384);
        field = 148; result = 68;
    }
    else
    {
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            if (axis) flags = r_u32(state);
            uint32 bit = 0x100 << (axis * 2);
            if (flags & (bit * 3)) w_u16(0x80078ED8 + axis * 2, flags & bit ? 16384 : (uint32)-16384);
        }
        w_u32(state, (r_u32(state) & 0xFFFFC0BF) | 16);
        field = 156; result = 2;
    }
    uint32 mask = r_u32(second + 136) & r_u32(first + field);
    uint32 other = r_u32(first + 136);
    w_u32(first + 256, mask);
    w_u32(second + 256, other & r_u32(second + field));
    return result;
}

uint32 ob_main_80049FCC(uint32 first, uint32 second, uint32 third, uint32 fourth)
{
    FUNCTION_MARKER(0x80049FCC, "SLES_008.65");
    uint32 locals = ob_draft_scratch_acquire(32);
    for (uint32 i = 0; i < 3; ++i) w_u32(locals + i * 4, r_u32(first + i * 4) << 8);
    for (uint32 i = 0; i < 3; ++i) w_u32(locals + 16 + i * 4, r_u32(second + i * 4) << 8);
    uint32 result = sub_8004A048(locals, locals + 16, (sint32)third, (sint32)fourth);
    ob_draft_scratch_release(locals);
    return result;
}

uint32 ob_main_8004BD74(uint32 state)
{
    FUNCTION_MARKER(0x8004BD74, "SLES_008.65");
    return ob_main_8004bd7c(state, r_u32(0x800665D8));
}

uint32 ob_main_8004bd7c(uint32 state, uint32 map)
{
    FUNCTION_MARKER(0x8004BD7C, "SLES_008.65");
    if (map & 3)
        map = sub_800257CC(0x800665D8);
    else
        w_u16(map - 6, r_u16(map - 6) + 1);
    uint32 indices = r_u32(state + 4);
    w_u32(0x80077644, map);
    ob_classify_effect_index(indices, map);
    uint32 cells = r_u32(state);
    uint32 current_map = r_u32(0x80077644);
    ob_classify_effect_cell(cells, current_map);
    return sub_800257A0(0x800665D8);
}

uint32 ob_main_8004BE08(uint32 position)
{
    FUNCTION_MARKER(0x8004BE08, "SLES_008.65");
    uint32 map = r_u32(0x800665D8);
    if (map & 3) map = sub_800257CC(0x800665D8);
    else w_u16(map - 6, r_u16(map - 6) + 1);
    w_u32(0x80077644, map);
    uint32 locals = ob_draft_scratch_acquire(24);
    locate_world_cell(r_u32(position), r_u32(position + 8), locals);
    uint32 cell = r_u32(locals + 8);
    uint32 value = r_u8(cell + 1);
    if (value)
    {
        uint32 original = r_u8(cell);
        uint32 count = value >> 6;
        if (value & 63)
        {
            do
            {
                cell = r_u32(locals + 8);
                w_u8(cell, r_u8(cell) + 1);
                cell = r_u32(locals + 8);
                uint32 entry = r_u8(cell);
                map = r_u32(0x80077644);
                ++count;
                if (!r_s8(r_u32(map + 24) + entry * 24 + 21)) break;
            } while (1);
        }
        ob_game_800BBA70(position, original, r_u8(r_u32(locals + 8)), simulation_ms);
        w_u8(r_u32(locals + 8) + 1, count << 6);
        ob_classify_effect_index(r_u32(locals + 4), r_u32(0x80077644));
        ob_classify_effect_cell(r_u32(locals), r_u32(0x80077644));
    }
    uint32 result = sub_800257A0(0x800665D8);
    ob_draft_scratch_release(locals);
    return result;
}

uint32 ob_main_8001DFCC(uint32 mode)
{
    FUNCTION_MARKER(0x8001DFCC, "SLES_008.65");
    uint32 result = sound_settings.enabled;
    if (result) sound_settings.playback_mode = (uint8)(mode);
    return result;
}

uint32 ob_main_80011870(uint32 mode)
{
    FUNCTION_MARKER(0x80011870, "SLES_008.65");
    ob_main_8001DFCC(mode & 255);
    sound_settings.spatial_separation = mode == 4;
    return 1;
}

uint32 ob_main_80012164(uint32 value)
{
    FUNCTION_MARKER(0x80012164, "SLES_008.65");
    return reverb_set_depth(value & 255);
}

uint32 player_defeated(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8001A690, "SLES_008.65");
    uint32 players = game_session.player_count;
    if (players < 2)
    {
        uint32 data = r_u32(object + 108);
        uint32 count = r_u8(data + 44);
        if (!count)
        {
            w_u32(object + 288, 20);
            return 20;
        }
        if (players == 1) w_u8(data + 44, count - 1);
    }
    w_u32(object + 288, 22);
    round_state.fade_intensity = 0;
    round_state.fade_time_ms = time;
    return 22;
}

uint32 ob_main_8004545C(uint32 object)
{
    FUNCTION_MARKER(0x8004545C, "SLES_008.65");
    return object + 36;
}

uint32 ob_main_80045D0C(uint32 object)
{
    FUNCTION_MARKER(0x80045D0C, "SLES_008.65");
    sub_800454BC(object);
    return ob_detach_owner_child(object);
}

uint32 ob_main_800499C0(uint32 contact)
{
    FUNCTION_MARKER(0x800499C0, "SLES_008.65");
    uint32 state = r_u32(contact + 20);
    uint32 first = r_u32(contact + 4);
    uint32 value = r_u32(state);
    uint32 second = r_u32(contact + 8);
    w_u32(state, (value & 0xFFFFFFDF) | 16);
    w_u32(first + 256, r_u32(second + 136) & r_u32(first + 168));
    w_u32(second + 256, r_u32(first + 136) & r_u32(second + 168));
    return 16;
}

uint32 ob_main_8004E680(uint32 object)
{
    FUNCTION_MARKER(0x8004E680, "SLES_008.65");
    uint32 result = r_u8(object + 52) - 1;
    w_u8(object + 52, result);
    return result;
}

uint32 ob_main_8004F9A0(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8004F9A0, "SLES_008.65");
    uint32 result = r_u32(object + 208);
    uint32 selected = time;
    if ((sint32)result >= 0)
    {
        uint32 node = r_u32(object + 24);
        result = r_u32(node + 124) + r_u32(object + 84) - r_u32(object + 200);
        if (result == r_u32(object + 72))
        {
            result = r_u32(node + 136);
            selected = result ? time + 1 : 0x7FFFFF01;
        }
    }
    w_u32(object + 160, selected);
    return result;
}

uint32 ob_main_80011F24(uint32 node, uint32 voice, uint32 pitch, uint32 time)
{
    FUNCTION_MARKER(0x80011F24, "SLES_008.65");
    uint32 position = sub_80045464(node, time), listener = r_u32(0x800D5C8C), velocity[3];
    if (game_camera.flags == 64) { velocity[0] = 0; velocity[1] = 0; velocity[2] = 0; }
    else
    {
        uint32 listener_node = r_u32(listener + 44);
        for (uint32 i = 0; i < 3; ++i) velocity[i] = r_u32(listener_node + 132 + i * 4);
    }
    uint32 relative[3];
    for (uint32 i = 0; i < 3; ++i) relative[i] = (r_s32(node + 132 + i * 4) >> 2) - ((sint32)velocity[i] >> 2);
    uint32 listener_position = sub_80045490(r_u32(listener + 44), time), separation[3];
    for (uint32 i = 0; i < 3; ++i) separation[i] = r_u32(listener_position + i * 4) - r_u32(position + i * 4);
    sint32 adjustment = 0;
    if (relative[0] | relative[1] | relative[2])
    {
        uint32 norm = relative[0] * relative[0] + relative[1] * relative[1] + relative[2] * relative[2];
        sint32 dot = (sint32)(relative[0] * separation[0] + relative[1] * separation[1] + relative[2] * separation[2]);
        if ((sint32)norm > 0x800000) norm = 0x800000;
        else if ((sint32)norm < -0x800000) norm = 0xFF800000;
        uint32 product = norm * 36;
        if (dot > 0) adjustment = (sint32)product / 0x800000;
        else if (dot < 0) adjustment = (sint32)(0 - product) / 0x800000;
    }
    return sound_adjust_pitch(voice, pitch + adjustment);
}

uint32 ob_main_80046660(uint32 first, uint32 second, uint32 time)
{
    FUNCTION_MARKER(0x80046660, "SLES_008.65");
    uint32 major = first, minor = second;
    if (r_s32(second + 24) >= r_s32(first + 24)) { major = second; minor = first; }
    uint32 record = r_u32(r_u32(0x80077148) + r_u32(major + 24) * 4) + r_u32(minor + 24) * 8;
    uint32 old = r_u32(record);
    sub_80046BE8(major, minor, record, time);
    return sub_80047450(major, minor, record, old);
}

uint32 ob_main_800452A4(uint32 node, uint32 time, uint32 output)
{
    FUNCTION_MARKER(0x800452A4, "SLES_008.65");
    sub_800454BC(node);
    uint32 words[4];
    for (uint32 i = 0; i < 4; ++i) words[i] = r_u32(node + 54 + i * 4);
    for (uint32 i = 0; i < 4; ++i) w_u32(output + i * 4, words[i]);
    uint32 result = r_s16(node + 70);
    w_u16(output + 16, result); return result;
}

uint32 ob_game_80091aa8(uint32 object)
{
    FUNCTION_MARKER(0x80091AA8, "GAME.BIN");
    return ob_game_800BCAA0(object);
}

uint32 ob_game_800bcf9c(uint32 object)
{
    FUNCTION_MARKER(0x800BCF9C, "GAME.BIN");
    return ob_game_800BCAA0(object);
}

sint32 ob_main_8001193c(void)
{
    FUNCTION_MARKER(0x8001193C, "SLES_008.65");
    return sound_shutdown();
}

uint32 ob_main_80026850(uint32 handle)
{
    FUNCTION_MARKER(0x80026850, "SLES_008.65");
    uint32 data = r_u32(handle);
    return r_u8(data - 8);
}

sint32 ob_main_8002c774(void)
{
    FUNCTION_MARKER(0x8002C774, "SLES_008.65");
    return -1;
}

void ob_main_8002da74(uint32 value)
{
    FUNCTION_MARKER(0x8002DA74, "SLES_008.65");
    w_u32(0x80077358, value);
}

uint32 ob_main_80050868(uint32 incoming_v0)
{
    FUNCTION_MARKER(0x80050868, "SLES_008.65");
    return incoming_v0;
}

sint32 ob_main_800513f0(void)
{
    FUNCTION_MARKER(0x800513F0, "SLES_008.65");
    return 0;
}

uint32 ob_game_800c1914(uint32 incoming_v0)
{
    FUNCTION_MARKER(0x800C1914, "GAME.BIN");
    return incoming_v0;
}

uint32 ob_main_8004372c(uint32 parent, uint32 type)
{
    FUNCTION_MARKER(0x8004372C, "SLES_008.65");
    return ob_find_first_typed_child(parent, type);
}

uint32 ob_main_8004374c(uint32 parent, sint32 identifier)
{
    FUNCTION_MARKER(0x8004374C, "SLES_008.65");
    return sub_800437C4(parent, identifier);
}

uint32 ob_main_8004376c(uint32 parent, uint32 type, uint32 identifier)
{
    FUNCTION_MARKER(0x8004376C, "SLES_008.65");
    return ob_find_typed_object(parent, type, identifier);
}

uint32 ob_game_800a70c8(void)
{
    FUNCTION_MARKER(0x800A70C8, "GAME.BIN");
    uint32 mask = 0;
    ob_snapshot_controller_flags();
    for (uint32 button = 0; button < 16; ++button)
    {
        if (ob_consume_button_edge(button))
            mask |= 1 << button;
    }
    return mask;
}

uint32 ob_game_800a712c(void)
{
    FUNCTION_MARKER(0x800A712C, "GAME.BIN");
    return ob_snapshot_controller_flags();
}

uint32 ob_game_800a714c(uint32 button)
{
    FUNCTION_MARKER(0x800A714C, "GAME.BIN");
    return ob_consume_button_edge(button & 255);
}

uint32 ob_game_800a71c8(void)
{
    FUNCTION_MARKER(0x800A71C8, "GAME.BIN");
    uint32 counter = ob_native_timers_get(0xF2000001);
    w_u16(0x800C82DC, counter);
    return counter;
}

uint32 ob_game_800a7284(void)
{
    FUNCTION_MARKER(0x800A7284, "GAME.BIN");
    uint32 counter = ob_native_timers_get(0xF2000001);
    w_u16(0x800C82E0, counter);
    return counter;
}

uint32 ob_game_800a72b0(void)
{
    FUNCTION_MARKER(0x800A72B0, "GAME.BIN");
    uint32 counter = ob_native_timers_get(0xF2000001);
    w_u16(0x800C82D8, counter);
    return counter;
}

uint32 ob_game_800a72dc(void)
{
    FUNCTION_MARKER(0x800A72DC, "GAME.BIN");
    uint32 counter = ob_native_timers_get(0xF2000001);
    w_u16(0x800C82D4, counter);
    return counter;
}

uint32 ob_game_800a7a60(uint32 object, uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x800A7A60, "GAME.BIN");
    w_u32(object + 100, 0x800A7700);
    return ob_game_800BCB90(object, first, second);
}

uint32 ob_game_800a7cc4(uint32 object, uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x800A7CC4, "GAME.BIN");
    w_u32(object + 100, 0x800A7C20);
    return ob_game_800BCB90(object, first, second);
}

sint32 ob_game_800a7a88(uint32 object, uint32 contact)
{
    FUNCTION_MARKER(0x800A7A88, "GAME.BIN");
    return sub_80047FF0(contact);
}

uint32 ob_game_800a991c(uint32 object, uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x800A991C, "GAME.BIN");
    w_u32(object + 100, 0x800A9950);
    w_u32(object + 96, first);
    w_u32(object + 92, second);
    return ob_register_effect_object(object + 64);
}

uint32 ob_game_800a7c20(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800A7C20, "GAME.BIN");
    ob_game_800A6C34(object, 23, time);
    uint32 interval = scene_random15() / 4;
    w_u32(object + 316, time + interval + 4000);
    sound_play_at_node(0x80067224, 128, 256, r_u32(object + 44), time, 0);
    interval = scene_random15() / 4;
    return ob_game_800a7cc4(object, 0, time + interval + 8000);
}

uint32 ob_game_800a9890(uint32 object)
{
    FUNCTION_MARKER(0x800A9890, "GAME.BIN");
    sub_8004E644(r_u32(object + 60));
    sub_8004651C(r_u32(object + 52));
    ob_free_geometry_object(r_u32(object + 48));
    sub_80045124(r_u32(object + 44));
    ob_game_800955B0(object);
    return ob_unlink_object_record(object);
}

uint32 ob_game_800a98f4(uint32 object)
{
    FUNCTION_MARKER(0x800A98F4, "GAME.BIN");
    uint32 cell = ob_draft_scratch_acquire(4);
    w_u32(cell, object);
    ob_game_800a9890(object);
    uint32 result = ob_release_pool_cell(cell);
    ob_draft_scratch_release(cell);
    return result;
}

uint32 ob_game_800a11d8(uint32 object)
{
    FUNCTION_MARKER(0x800A11D8, "GAME.BIN");
    sub_8004E644(r_u32(object + 60));
    ob_free_geometry_object(r_u32(object + 48));
    sub_80045124(r_u32(object + 44));
    ob_game_800955B0(object);
    return ob_unlink_object_record(object);
}

uint32 ob_game_800a1230(uint32 object)
{
    FUNCTION_MARKER(0x800A1230, "GAME.BIN");
    uint32 cell = ob_draft_scratch_acquire(4);
    w_u32(cell, object);
    ob_game_800a11d8(object);
    uint32 result = ob_release_pool_cell(cell);
    ob_draft_scratch_release(cell);
    return result;
}

uint32 ob_game_800a11a4(uint32 object, uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x800A11A4, "GAME.BIN");
    w_u32(object + 100, 0x800A0FE8);
    w_u32(object + 96, first);
    w_u32(object + 92, second);
    return ob_register_effect_object(object + 64);
}

uint32 ob_game_800a23d0(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A23D0, "GAME.BIN");
    uint32 data = r_u32(object + 108);
    sint32 index = r_s16(data + 32);
    uint32 records = r_u32(data + 4);
    uint32 sound = r_u32(records + index * 24 + 16);
    return sound_play_at_node(sound, 144, 64, r_u32(object + 44), time, 0);
}

sint32 ob_game_800a8ae8(uint32 first, uint32 second, uint32 time)
{
    FUNCTION_MARKER(0x800A8AE8, "GAME.BIN");
    sint32 heading = (sint16)ob_game_800A8A40(first, second, time);
    if (heading > 8192) return -9;
    if (heading < -8192) return 9;
    if (heading > 512) return -8;
    return heading < -512 ? 8 : 0;
}

uint32 ob_game_800a0d74(uint32 parent, uint32 attributes, uint32 time)
{
    FUNCTION_MARKER(0x800A0D74, "GAME.BIN");
    uint32 cell = ob_draft_scratch_acquire(4);
    w_u32(cell, 0);
    sub_800262CC(cell, 132);
    ob_game_800a0dd8(r_u32(cell), parent, attributes, time);
    uint32 result = r_u32(cell);
    ob_draft_scratch_release(cell);
    return result;
}

uint32 ob_game_800a0dd8(uint32 object, uint32 parent, uint32 attributes, uint32 time)
{
    FUNCTION_MARKER(0x800A0DD8, "GAME.BIN");
    sub_80043600(object, parent, 0);
    w_u32(object, 0x800C5334);
    ob_game_80095528(object, 1002, 0x800A1230, time);
    w_u32(object + 44, sub_80044E5C(object, 0x80073660, time));
    uint32 geometry = sub_80043E3C(object, 0x80073638);
    uint32 node = r_u32(object + 44);
    w_u32(object + 48, geometry);
    w_u32(node + 8, 0x10000001);
    w_u32(r_u32(object + 48) + 48, 0x10000001);
    if (r_s16(attributes + 52) < 2)
    {
        geometry = r_u32(object + 48);
        w_u32(geometry + 40, r_u32(attributes + 32));
        w_u32(object + 124, 0);
    }
    else
    {
        uint32 shape = r_u32(attributes + 32);
        geometry = r_u32(object + 48);
        w_u32(geometry + 40, r_u32(shape));
        w_u32(object + 124, r_u32(attributes + 32));
    }
    ob_resolve_shape_links(r_u32(object + 48));
    w_u16(r_u32(object + 48) + 56, 0);
    sub_80045848(r_u32(object + 44), attributes + 12);
    set_node_position(r_u32(object + 44), (SCENE_POSITION){r_u32(attributes), r_u32(attributes + 4), r_u32(attributes + 8)}, time);
    w_u32(r_u32(object + 44) + 132, 0);
    w_u32(r_u32(object + 44) + 136, 0);
    w_u32(r_u32(object + 44) + 140, 0);
    update_velocity_flags(r_u32(object + 44));
    uint32 local = ob_draft_scratch_acquire(8);
    w_u32(local, 0);
    w_u32(local + 4, 0);
    w_u32(object + 60, sub_8004E518(object, local, time, 6));
    w_u16(object + 112, r_u16(attributes + 44));
    w_u16(object + 114, r_u16(attributes + 46));
    uint32 data = r_u32(attributes + 36);
    sint32 animated = r_s16(object + 114);
    w_u32(object + 108, data);
    w_u32(object + 104, r_u32(attributes + 40));
    w_u16(object + 116, r_u16(attributes + 48));
    w_u16(object + 118, r_u16(attributes + 50));
    uint32 mode = r_u16(attributes + 52);
    w_u16(object + 122, 0);
    w_u16(object + 120, mode);
    if (animated)
        sub_800440B8(r_u32(object + 48), r_s16(object + 112));
    w_u16(object + 130, 0);
    uint32 result = r_u16(attributes + 54);
    data = r_u32(object + 108);
    w_u16(object + 128, result);
    if (data) result = ob_game_800a11a4(object, 0, time);
    ob_draft_scratch_release(local);
    return result;
}

uint32 ob_game_800a0fe8(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x800A0FE8, "GAME.BIN");
    uint32 previous = r_u32(object + 28);
    sint32 rotation_speed = r_s16(object + 128);
    w_u32(object + 28, time);
    uint32 elapsed = time - previous;
    if (rotation_speed)
    {
        ob_set_object_time(r_u32(object + 44), time);
        uint32 angle = r_u16(object + 130) + r_u16(object + 128);
        uint32 node = r_u32(object + 44);
        w_u16(object + 130, angle);
        uint32 matrix = ob_main_8004545C(node);
        ob_y_angle_matrix14(r_s16(object + 130), matrix);
        ob_invalidate_object_matrix(r_u32(object + 44));
    }
    uint32 lifetime = r_u32(object + 104);
    if (lifetime)
    {
        lifetime -= elapsed;
        w_u32(object + 104, lifetime);
        if ((sint32)lifetime <= 0) return ob_game_800a1230(object);
    }
    sint32 step = r_s16(object + 114);
    if (step)
    {
        uint32 angle = r_u16(object + 112) + step;
        uint32 geometry = r_u32(object + 48);
        w_u16(object + 112, angle);
        sub_800440B8(geometry, (sint16)angle);
        if (r_s16(object + 112) >= r_s16(object + 118))
            w_u16(object + 114, 0 - r_u16(object + 114));
        if (r_s16(object + 116) >= r_s16(object + 112))
            w_u16(object + 114, 0 - r_u16(object + 114));
    }
    uint32 frames = r_u32(object + 124);
    if (frames)
    {
        sint32 index = r_s16(object + 122);
        uint32 geometry = r_u32(object + 48);
        w_u32(geometry + 40, r_u32(frames + index * 4));
        sint32 next = r_s16(object + 122) + 1;
        sint32 count = r_s16(object + 120);
        if (!count) ob_native_guest_break(0x800A0FE8, 7);
        /* The signed halfword index plus one cannot reach INT32_MIN */
        w_u16(object + 122, next % count);
    }
    return ob_game_800a11a4(object, context, time + r_u32(object + 108));
}

uint32 ob_game_80094964(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x80094964, "GAME.BIN");
    uint32 attributes = r_u32(object + 56);
    ob_set_object_time(r_u32(object + 44), time);
    if (r_s16(attributes + 164))
    {
        uint32 node = r_u32(object + 44);
        w_u32(node + 132, 0 - r_u32(node + 132));
    }
    if (r_s16(attributes + 168))
    {
        uint32 node = r_u32(object + 44);
        w_u32(node + 140, 0 - r_u32(node + 140));
    }
    return update_velocity_flags(r_u32(object + 44));
}

uint32 ob_game_800974c8(uint32 descriptor, uint32 context)
{
    FUNCTION_MARKER(0x800974C8, "GAME.BIN");
    uint32 cell = ob_draft_scratch_acquire(4);
    w_u32(cell, 0);
    sub_800262CC(cell, 16);
    uint32 slot = r_u32(cell);
    if (slot) ob_game_80097524(slot, descriptor, context);
    uint32 result = r_u32(cell);
    ob_draft_scratch_release(cell);
    return result;
}

uint32 ob_game_800976e4(uint32 object, uint32 position, uint32 angle, uint32 distance, uint32 time)
{
    FUNCTION_MARKER(0x800976E4, "GAME.BIN");
    uint32 offset = (((angle & 65535) + 8) >> 4) * 2;
    uint32 dx = distance * angle_sine_q14[offset / 2];
    steering_target.x = r_u32(position) + dx;
    steering_target.y = r_u32(position + 4);
    uint32 dz = distance * angle_sine_q14[ANGLE_QUARTER_SAMPLES + offset / 2];
    steering_target.z = r_u32(position + 8) + dz;
    return actor_measure_target(object, &steering_target, time);
}

uint32 ob_game_800979f0(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800979F0, "GAME.BIN");
    uint32 previous = r_u32(object + 28);
    sint32 remaining = r_s16(object + 328);
    uint32 controller = r_u32(object + 112);
    uint32 elapsed = time - previous;
    if (remaining < 1000)
    {
        w_u16(object + 328, 4000);
        uint32 direction;
        do
        {
            direction = (scene_random15() & 7) - 3;
            w_u16(object + 320, direction);
        } while ((uint16)direction == 0);
    }
    else w_u16(object + 328, remaining - elapsed);
    uint32 scale = r_u16(r_u32(controller) + 6);
    uint32 delta = scale * elapsed * r_u16(object + 320);
    uint32 rotation = r_u32(object + 124);
    uint32 result = r_u16(rotation + 4) + delta;
    w_u16(rotation + 4, result);
    return result;
}

uint32 ob_game_80097ab4(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x80097AB4, "GAME.BIN");
    uint32 attributes = r_u32(object + 116);
    uint32 candidate = r_u16(attributes + 44);
    uint32 controller = r_u32(object + 112);
    if (((candidate + 32700) & 65535) > 0xFF78)
        candidate += 60 * ((scene_random15() & 6) - 3);
    uint32 elapsed = time - r_u32(object + 28);
    uint32 sign = 1;
    if ((sint16)candidate < 0)
    {
        sign = 0xFFFFFFFF;
        candidate = 0 - (uint32)(sint32)(sint16)candidate;
    }
    uint32 configuration = r_u32(controller);
    uint32 limit = r_u16(configuration + 4) * elapsed;
    sint32 magnitude = (sint16)candidate;
    uint32 adjustment = sign * limit;
    uint32 apply = magnitude >= (sint32)limit;
    if (!apply)
    {
        limit = r_u16(configuration + 6) * elapsed;
        adjustment = sign * limit;
        apply = (sint32)limit < magnitude;
    }
    if (apply)
    {
        uint32 rotation = r_u32(object + 124);
        w_u16(rotation + 4, r_u16(rotation + 4) + adjustment);
    }
    return (sint16)candidate != r_s16(attributes + 44);
}

uint32 count_level_treasure(uint32 count_pointer_v0)
{
    FUNCTION_MARKER(0x800A55EC, "GAME.BIN");
    uint32 count = r_u16(count_pointer_v0);
    level_hud.treasure_count = (uint16)(0);
    if (count)
    {
        uint32 mode = game_options.difficulty;
        uint32 record = r_u32(0x80077194);
        for (uint32 index = 0; index < count; ++index, record += 28)
        {
            if (mode == 0 && !(r_u8(record + 24) & 1)) continue;
            if (mode == 1 && !(r_u8(record + 24) & 2)) continue;
            if (mode == 2 && !(r_u8(record + 24) & 4)) continue;
            if (r_u32(record + 12) - 229 >= 2) continue;
            if (r_u16(record + 18) != 18) continue;
            level_hud.treasure_count = (uint16)(level_hud.treasure_count + 1);
        }
    }
    return 0;
}

uint32 ob_game_800a62b0(uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x800A62B0, "GAME.BIN");
    ob_set_object_time(r_u32(object + 44), time);
    sound_play_at_node(0x80067588, 78, 256, r_u32(object + 44), time, 0);
    uint32 node = r_u32(object + 44);
    w_u32(node + 132, r_s32(node + 132) / 4);
    w_u32(r_u32(object + 44) + 136, 0);
    node = r_u32(object + 44);
    w_u32(node + 140, r_s32(node + 140) / 4);
    uint32 result = update_velocity_flags(r_u32(object + 44));
    w_u32(object + 104, 0);
    return result;
}

static void profiler_append(uint32 object);

void profiler_sample(void)
{
    FUNCTION_MARKER(0x800A6E38, "GAME.BIN");
    uint32 record = r_u32(r_u32(0x800C5450) + 8);
    uint32 enabled = game_profiler.enabled;
    uint32 object = r_u32(record);
    if (enabled)
        profiler_append(object);
}

static void profiler_append(uint32 object_v0)
{
    FUNCTION_MARKER(0x800A6E58, "GAME.BIN");
    uint32 count = game_profiler.pending;
    uint32 value = r_u32(object_v0 + 136);
    game_profiler.last_sample = value;
    if (count < 512)
    {
        game_profiler.pending = count + 1;
        uint32 tail = game_profiler.tail;
        game_profiler.pending = count + 2;
        uint32 next = (tail + 1) & 511;
        game_profiler.samples[tail] = value;
        game_profiler.tail = next;
        uint32 second = game_profiler.flags;
        game_profiler.tail = (next + 1) & 511;
        game_profiler.samples[next] = second;
    }
    profiler_timer.pending = 0;
}

uint32 ob_game_800ac648(uint32 object, uint32 context, uint32 sequence_v1)
{
    FUNCTION_MARKER(0x800AC648, "GAME.BIN");
    uint32 destination = sequence_v1 & 1 ? 0x800D5D18 : 0x800D5DD8;
    w_u32(0x800C8330, sequence_v1 + 1);
    ob_game_800C0FC8(destination, r_u32(object + 44), 164);
    uint32 rotation = r_u32(object + 124);
    if (rotation)
        ob_game_800C0FC8(destination + 164, rotation, 16);
    else
    {
        w_u32(destination + 164, 0);
        w_u16(destination + 168, 0);
        w_u32(destination + 172, 0);
    }
    w_u32(destination + 180, r_u32(object + 112));
    uint32 result = r_u16(object + 302);
    w_u8(destination + 186, context);
    w_u16(destination + 184, result);
    return result;
}

uint32 ob_game_800ad5e8(uint32 object, uint32 node_handle, uint32 geometry_handle, uint32 time)
{
    FUNCTION_MARKER(0x800AD5E8, "GAME.BIN");
    uint32 node = r_u32(node_handle);
    if (node & 3)
        node = sub_800257CC(node_handle);
    else
    {
        w_u16(node - 6, r_u16(node - 6) + 1);
        node = r_u32(node_handle);
    }
    w_u32(object + 44, sub_80044E5C(object, node, time));
    ob_memory_release_reference(node_handle);
    uint32 geometry = r_u32(geometry_handle);
    if (geometry & 3)
        geometry = sub_800257CC(geometry_handle);
    else
    {
        w_u16(geometry - 6, r_u16(geometry - 6) + 1);
        geometry = r_u32(geometry_handle);
    }
    w_u32(object + 48, sub_80043E3C(object, geometry));
    ob_memory_release_reference(geometry_handle);
    return set_node_velocity(r_u32(object + 44), (SCENE_VELOCITY){0});
}

sint32 ob_main_800231a4(void)
{
    FUNCTION_MARKER(0x800231A4, "SLES_008.65");
    ob_main_8002D888();
    return ob_main_8002c774();
}

uint32 ob_main_8002682c(uint32 handle)
{
    FUNCTION_MARKER(0x8002682C, "SLES_008.65");
    return ob_main_8002794c(r_u32(handle) - 40);
}

uint32 ob_main_80027920(uint32 block)
{
    FUNCTION_MARKER(0x80027920, "SLES_008.65");
    uint32 next = r_u32(block + 12);
    uint32 previous = r_u32(block + 8);
    uint32 head = r_u32(0x80077228);
    w_u32(previous + 12, next);
    w_u32(next + 8, previous);
    next = r_u32(head + 12);
    w_u32(block + 8, head);
    w_u32(block + 12, next);
    w_u32(head + 12, block);
    w_u32(next + 8, block);
    return head;
}

uint32 ob_main_8002794c(uint32 block)
{
    FUNCTION_MARKER(0x8002794C, "SLES_008.65");
    uint32 previous = r_u32(block + 8);
    uint32 next = r_u32(block + 12);
    uint32 head = r_u32(0x8007722C);
    w_u32(previous + 12, next);
    w_u32(next + 8, previous);
    previous = r_u32(head + 8);
    w_u32(block + 12, head);
    w_u32(block + 8, previous);
    w_u32(head + 8, block);
    w_u32(previous + 12, block);
    return head;
}

uint32 ob_main_8002568c(uint32 identifier)
{
    FUNCTION_MARKER(0x8002568C, "SLES_008.65");
    uint32 handle = ob_memory_slot_address(identifier & 65535);
    uint32 flags = r_u32(handle) & 3;
    if (flags == 1) return load_resource_block(handle);
    return flags;
}

uint32 ob_main_8002575c(uint32 identifier)
{
    FUNCTION_MARKER(0x8002575C, "SLES_008.65");
    uint32 data = r_u32(ob_memory_slot_address(identifier & 65535));
    uint32 result = data & 3;
    if (!result)
    {
        result = r_u16(data - 6) - 1;
        w_u16(data - 6, result);
    }
    return result;
}

uint32 ob_main_80025834(uint32 handle)
{
    FUNCTION_MARKER(0x80025834, "SLES_008.65");
    uint32 data = r_u32(handle);
    uint32 flags = data & 3;
    if (flags) return flags;
    w_u16(data - 4, r_u16(data - 4) - 1);
    return ob_main_800267ec(handle);
}

uint32 ob_main_80025894(uint32 handle)
{
    FUNCTION_MARKER(0x80025894, "SLES_008.65");
    uint32 data = r_u32(handle);
    if (!data || (data & 3)) return 0;
    ob_main_800267ec(handle);
    return ob_memory_payload_size(handle);
}

uint32 ob_main_800258ec(uint32 identifier)
{
    FUNCTION_MARKER(0x800258EC, "SLES_008.65");
    uint32 handle = ob_memory_slot_address(identifier & 65535);
    uint32 data = r_u32(handle);
    uint32 flags = data & 3;
    if (data && !flags) return ob_main_8002682c(handle);
    return flags;
}

uint32 ob_main_80025930(uint32 handle)
{
    FUNCTION_MARKER(0x80025930, "SLES_008.65");
    uint32 data = r_u32(handle);
    uint32 flags = data & 3;
    if (data && !flags) return ob_main_8002682c(handle);
    return flags;
}

uint32 ob_main_80025968(uint32 identifier)
{
    FUNCTION_MARKER(0x80025968, "SLES_008.65");
    uint32 handle = ob_memory_slot_address(identifier & 65535);
    uint32 data = r_u32(handle);
    uint32 flags = data & 3;
    if (data && !flags) return sub_80026758(handle);
    return flags;
}

uint32 ob_main_800259e4(uint32 identifier)
{
    FUNCTION_MARKER(0x800259E4, "SLES_008.65");
    uint32 handle = ob_memory_slot_address(identifier & 65535);
    uint32 data = r_u32(handle);
    uint32 result = data & 3;
    if (data && !result)
    {
        result = ob_main_80026850(handle) & 8;
        if (result) return sub_800259AC(handle);
    }
    return result;
}

uint32 ob_main_80025a44(uint32 handle)
{
    FUNCTION_MARKER(0x80025A44, "SLES_008.65");
    uint32 data = r_u32(handle);
    uint32 result = data & 3;
    if (data && !result)
    {
        result = ob_main_80026850(handle) & 8;
        if (result) return sub_800259AC(handle);
    }
    return result;
}

uint32 ob_main_80026530(uint32 index)
{
    FUNCTION_MARKER(0x80026530, "SLES_008.65");
    uint32 offset = (index & 255) * 16;
    ob_main_80026bc0(r_u8(0x80078E48 + offset));
    uint32 flags = r_u8(0x80078E48 + offset);
    uint32 active = r_u8(0x80077250);
    w_u32(0x80078E54 + offset, 0);
    uint32 result = ~flags;
    w_u8(0x80077250, active & result);
    return result;
}

uint32 ob_main_8002662c(uint32 index)
{
    FUNCTION_MARKER(0x8002662C, "SLES_008.65");
    return ob_main_80026c18(r_u8(0x80078E48 + (index & 255) * 16));
}

uint32 ob_main_80026660(uint32 index)
{
    FUNCTION_MARKER(0x80026660, "SLES_008.65");
    return ob_main_80026ca4(r_u8(0x80078E48 + (index & 255) * 16));
}

uint32 ob_main_800267ec(uint32 handle)
{
    FUNCTION_MARKER(0x800267EC, "SLES_008.65");
    uint32 data = r_u32(handle);
    ob_main_80027920(data - 40);
    uint32 result = r_u8(data - 7) | r_u8(0x8007724C);
    w_u8(data - 7, result);
    return result;
}

uint32 ob_main_80026bc0(uint32 mask)
{
    FUNCTION_MARKER(0x80026BC0, "SLES_008.65");
    uint32 block = r_u32(r_u32(0x80077228) + 12);
    while (r_u32(block + 12))
    {
        uint32 flags = r_u8(block + 33);
        if (mask & flags) w_u8(block + 33, flags ^ mask);
        block = r_u32(block + 12);
    }
    return 0;
}

uint32 ob_main_80026c18(uint32 mask)
{
    FUNCTION_MARKER(0x80026C18, "SLES_008.65");
    uint32 head = r_u32(0x8007722C);
    uint32 remaining = heap_accounting.used_count - 1;
    uint32 block = r_u32(head + 8);
    uint32 next = r_u32(block + 8);
    uint32 result = 0xFFFFFFFF;
    if (remaining != 0xFFFFFFFF)
    {
        do
        {
            uint32 flags = r_u8(block + 33);
            result = flags ^ mask;
            if (mask & flags)
            {
                w_u8(block + 33, result);
                result = ob_main_80027920(block);
            }
            block = next;
            next = r_u32(next + 8);
            --remaining;
        } while (remaining != 0xFFFFFFFF);
    }
    return result;
}

uint32 ob_main_80026ca4(uint32 mask)
{
    FUNCTION_MARKER(0x80026CA4, "SLES_008.65");
    uint32 head = r_u32(0x80077228);
    uint32 remaining = heap_accounting.used_count - 1;
    uint32 block = r_u32(head + 12);
    uint32 next = r_u32(block + 8);
    uint32 result = 0xFFFFFFFF;
    if (remaining != 0xFFFFFFFF)
    {
        do
        {
            result = mask & r_u8(block + 33);
            if (result) result = ob_main_8002794c(block);
            block = next;
            next = r_u32(next + 8);
            --remaining;
        } while (remaining != 0xFFFFFFFF);
    }
    return result;
}

uint32 prefetch_directory_resources(uint32 handle)
{
    FUNCTION_MARKER(0x800252DC, "SLES_008.65");
    uint32 cell = ob_draft_scratch_acquire(4);
    w_u32(cell, 0);
    sub_800256CC(handle);
    uint32 size = ob_memory_payload_size(handle);
    sub_80026694(cell, size, 0);
    ob_draft_unresolved_call(0x80063FC8, 3, r_u32(cell), r_u32(handle), size);
    sub_80026758(handle);
    uint32 record = r_u32(cell) + 20;
    uint32 index = 1;
    while ((sint32)index < r_s32(r_u32(cell) + 8))
    {
        uint32 value = r_u32(record);
        record += 4;
        if (value != 1)
        {
            uint32 entry = ob_memory_slot_address(index & 65535);
            if (r_u32(entry) != 1) sub_800256CC(entry);
        }
        ++index;
    }
    uint32 result = sub_80026758(cell);
    ob_draft_scratch_release(cell);
    return result;
}

uint32 release_directory_resources(uint32 handle)
{
    FUNCTION_MARKER(0x800253C4, "SLES_008.65");
    sub_800256CC(handle);
    ob_memory_lock_handle(handle, 1);
    uint32 data = r_u32(handle);
    uint32 record = data + 20;
    uint32 index = 1;
    while ((sint32)index < r_s32(data + 8))
    {
        uint32 value = r_u32(record);
        record += 4;
        if (value != 1)
        {
            uint32 entry = ob_memory_slot_address(index & 65535);
            if (!(r_u32(entry) & 3)) sub_80026758(entry);
            w_u32(entry, 1);
        }
        ++index;
    }
    ob_memory_unlock_handle(handle, 1);
    return sub_80026758(handle);
}

uint32 pin_directory_resources(uint32 incoming_counter_v0)
{
    FUNCTION_MARKER(0x800254A8, "SLES_008.65");
    if (!incoming_counter_v0)
    {
        for (uint32 index = 1; index < resource_directory_count; ++index)
        {
            uint32 data = r_u32(ob_memory_slot_address(index & 65535));
            if (data && !(data & 3))
                w_u16(data - 6, r_u16(data - 6) + 1);
        }
    }
    uint32 result = resource_pin_depth + 1;
    resource_pin_depth = result;
    return result;
}

uint32 unpin_directory_resources(uint32 incoming_counter_v0)
{
    FUNCTION_MARKER(0x80025538, "SLES_008.65");
    uint32 result = incoming_counter_v0 - 1;
    resource_pin_depth = result;
    if (result) return result;
    for (uint32 index = 1; index < resource_directory_count; ++index)
    {
        uint32 data = r_u32(ob_memory_slot_address(index & 65535));
        if (data && !(data & 3))
            w_u16(data - 6, r_u16(data - 6) - 1);
    }
    return 0;
}

uint32 ob_main_80027c28(uint32 identifier)
{
    FUNCTION_MARKER(0x80027C28, "SLES_008.65");
    uint32 tables = r_u32(0x800775F4);
    uint32 table = r_u32(tables + ((identifier >> 6) & 0x3FC));
    uint32 index = identifier & 255;
    uint32 handle = r_u32(table) + index * 4;
    uint32 data = r_u32(handle);
    if (data && !(data & 1)) sub_80026758(handle);
    uint32 bitmap = table + (index >> 3);
    w_u32(handle, 0);
    w_u16(table + 4, r_u16(table + 4) + 1);
    uint32 result = ~(128 >> (index & 7));
    w_u8(bitmap + 6, r_u8(bitmap + 6) & result);
    return result;
}

uint32 ob_main_80043924(void)
{
    FUNCTION_MARKER(0x80043924, "SLES_008.65");
    uint32 cell = ob_draft_scratch_acquire(4);
    w_u32(cell, 0);
    sub_800262CC(cell, 16);
    ob_init_object_list(r_u32(cell));
    uint32 result = r_u32(cell);
    ob_draft_scratch_release(cell);
    return result;
}

uint32 ob_main_80043994(uint32 list)
{
    FUNCTION_MARKER(0x80043994, "SLES_008.65");
    uint32 cell = ob_draft_scratch_acquire(4);
    w_u32(cell, list);
    ob_clear_owner_references(list);
    uint32 result = ob_release_pool_cell(cell);
    ob_draft_scratch_release(cell);
    return result;
}

uint32 ob_main_80043e88(uint32 object, uint32 parent, uint32 data)
{
    FUNCTION_MARKER(0x80043E88, "SLES_008.65");
    uint32 cursor = ob_draft_scratch_acquire(4);
    w_u32(cursor, data);
    uint32 result = sub_80043EAC(object, parent, cursor);
    ob_draft_scratch_release(cursor);
    return result;
}

uint32 ob_main_800442b0(uint32 parent, uint32 object)
{
    FUNCTION_MARKER(0x800442B0, "SLES_008.65");
    uint32 first = r_u32(parent + 36);
    uint32 field = parent + 36;
    if (first != object)
    {
        uint32 next;
        do
        {
            uint32 node = r_u32(field);
            next = r_u32(node + 40);
            field = node + 40;
        } while (next != object);
    }
    uint32 result = r_u32(object + 40);
    w_u32(field, result);
    w_u32(object + 40, 0);
    w_u32(object + 36, 0);
    return result;
}

uint32 ob_main_800445b0(uint32 parent, uint32 data)
{
    FUNCTION_MARKER(0x800445B0, "SLES_008.65");
    uint32 local = ob_draft_scratch_acquire(8);
    w_u32(local + 4, data);
    w_u32(local, 0);
    sub_800262CC(local, 56);
    ob_main_80044620(r_u32(local), parent, local + 4);
    uint32 result = r_u32(local);
    ob_draft_scratch_release(local);
    return result;
}

uint32 ob_main_800445fc(uint32 object, uint32 parent, uint32 data)
{
    FUNCTION_MARKER(0x800445FC, "SLES_008.65");
    uint32 cursor = ob_draft_scratch_acquire(4);
    w_u32(cursor, data);
    uint32 result = ob_main_80044620(object, parent, cursor);
    ob_draft_scratch_release(cursor);
    return result;
}

uint32 ob_main_800447fc(uint32 object)
{
    FUNCTION_MARKER(0x800447FC, "SLES_008.65");
    uint32 cell = ob_draft_scratch_acquire(4);
    w_u32(cell, object);
    ob_main_8004472c(object);
    uint32 result = ob_release_pool_cell(cell);
    ob_draft_scratch_release(cell);
    return result;
}

uint32 ob_main_80044824(uint32 object)
{
    FUNCTION_MARKER(0x80044824, "SLES_008.65");
    return ob_main_80044844(object);
}

uint32 ob_main_80044844(uint32 object)
{
    FUNCTION_MARKER(0x80044844, "SLES_008.65");
    uint32 parent = r_u32(object + 24);
    uint32 result = r_u32(parent + 28);
    if (object == result) w_u32(parent + 28, 0);
    else w_u32(parent + 32, 0);
    w_u32(object + 24, 0);
    return result;
}

uint32 ob_main_80044870(uint32 object, uint32 incoming_v0)
{
    FUNCTION_MARKER(0x80044870, "SLES_008.65");
    return ob_main_80044894(object, r_u32(object + 12), incoming_v0);
}

uint32 ob_main_80044eb8(uint32 object, uint32 parent, uint32 data, uint32 time)
{
    FUNCTION_MARKER(0x80044EB8, "SLES_008.65");
    uint32 cursor = ob_draft_scratch_acquire(4);
    w_u32(cursor, data);
    uint32 result = sub_80044EDC(object, parent, cursor, time);
    ob_draft_scratch_release(cursor);
    return result;
}

uint32 ob_main_80045194(uint32 parent, uint32 object)
{
    FUNCTION_MARKER(0x80045194, "SLES_008.65");
    uint32 first = r_u32(parent + 32);
    uint32 field = parent + 32;
    if (first)
    {
        uint32 next;
        do
        {
            uint32 node = r_u32(field);
            next = r_u32(node + 28);
            field = node + 28;
        } while (next);
    }
    w_u32(field, object);
    w_u32(object + 24, parent);
    return ob_invalidate_object_matrix(object);
}

uint32 ob_main_80045804(uint32 object)
{
    FUNCTION_MARKER(0x80045804, "SLES_008.65");
    ob_identity_matrix14(object + 36);
    ob_invalidate_object_matrix(object);
    uint32 result = r_u32(object + 160) | 8;
    w_u32(object + 160, result);
    return result;
}

uint32 ob_main_80044620(uint32 object, uint32 parent, uint32 cursor)
{
    FUNCTION_MARKER(0x80044620, "SLES_008.65");
    uint32 data = r_u32(cursor);
    sub_80043600(object, parent, r_u32(data));
    w_u32(object, 0x80077110);
    w_u32(object + 24, 0);
    w_u32(object + 28, 0);
    w_u32(object + 32, 0);
    w_u32(object + 36, 0);
    w_u32(object + 40, 0);
    uint32 identifier = r_u32(data + 4);
    w_u32(object + 48, 0);
    w_u32(object + 44, identifier);
    w_u16(object + 52, r_u16(data + 8));
    w_u32(cursor, r_u32(cursor) + 20);
    uint32 cell = ob_draft_scratch_acquire(4);
    if (r_u32(data + 12))
    {
        w_u32(cell, 0);
        sub_800262CC(cell, 56);
        ob_main_80044620(r_u32(cell), object, cursor);
        uint32 child = r_u32(cell);
        w_u32(object + 28, child);
        w_u32(child + 24, object);
    }
    if (r_u32(data + 16))
    {
        w_u32(cell, 0);
        sub_800262CC(cell, 56);
        ob_main_80044620(r_u32(cell), object, cursor);
        uint32 child = r_u32(cell);
        w_u32(object + 32, child);
        w_u32(child + 24, object);
    }
    ob_draft_scratch_release(cell);
    return object;
}
