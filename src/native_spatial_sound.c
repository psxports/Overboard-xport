#include "fixed_angles.h"
#include "game_camera.h"
#include "session.h"
#include "sound.h"
#include "psx.h"
#include "draft_signatures.h"
#include "game_signatures.h"
#include "native_extra_signatures.h"

uint32 sound_stop_voice(uint32 voice)
{
    FUNCTION_MARKER(0x8001195Cu, "SLES_008.65");
    return voice != UINT32_MAX ? sound_stop(voice) : UINT32_MAX;
}

uint32 sound_stop_voice_masked(uint32 voice, uint32 mask)
{
    return voice != UINT32_MAX ? sound_stop_with_mask(voice, mask) : UINT32_MAX;
}

uint32 sound_play_resource(uint32 handle, uint32 level, uint32 pan, uint32 separation, uint32 pitch, uint32 flags, uint32 tracked)
{
    FUNCTION_MARKER(0x80011984u, "SLES_008.65");
    sint32 resource = (sint32)r_u32(handle) / 4;
    uint32 product = level * sound_settings.volume_scale;
    if ((sint32)product < 0)
        product += 255u;
    uint32 volume = (uint32)((sint32)product >> 8) & 255u;
    if (resource < 0)
    {
        /* TODO: Original negative-resource return is unspecified; native ABI chooses the negative ID, without original-value equivalence */
        return (uint32)resource;
    }
    if (tracked)
        return (uint32)sound_play_tracked(resource, volume, (sint32)(pan & 255u),
            (sint32)(separation & 255u), (sint32)pitch, (sint32)flags);
    sound_play_once((uint32)resource, volume, pan & 255u, separation & 255u, pitch, flags);
    return 0xFFFFFFFFu;
}

uint32 sound_adjust_pitch(uint32 voice, uint32 pitch)
{
    FUNCTION_MARKER(0x80011D80, "SLES_008.65");
    return sound_set_pitch(voice, pitch);
}

static sint32 sound_adjust_pan(sint32 voice, uint32 pan)
{
    FUNCTION_MARKER(0x80011DA0u, "SLES_008.65");
    return sound_set_pan((uint32)voice, (sint32)(pan & 255u));
}

static uint32 sound_adjust_separation(uint32 voice, uint32 separation)
{
    FUNCTION_MARKER(0x80011DC0u, "SLES_008.65");
    return sound_set_separation(voice, separation & 255u);
}

static uint32 sound_apply_volume_product(uint32 voice, uint32 product_low)
{
    FUNCTION_MARKER(0x80011DF0u, "SLES_008.65");
    if ((sint32)product_low < 0) product_low += 255u;
    return sound_set_volume(voice, (product_low >> 8) & 255u);
}

sint32 sound_adjust_volume(uint32 voice, sint32 multiplier)
{
    FUNCTION_MARKER(0x80011DE0u, "SLES_008.65");
    uint32 product_low = (uint32)multiplier * sound_settings.volume_scale;
    return (sint32)sound_apply_volume_product(voice, product_low);
}

static uint32 sound_distance(SCENE_POSITION position)
{
    FUNCTION_MARKER(0x80094524u, "GAME.BIN");
    uint32 dx = (uint32)((sint32)(position.x - game_camera.target_x) >> 8);
    uint32 x_squared = dx * dx;
    uint32 dz = (uint32)((sint32)(position.z - game_camera.target_z) >> 8);
    uint32 squared = x_squared + dz * dz;
    if ((sint32)squared > 65535) return 0xFFFFFFFFu;
    return (refined_sqrt(squared) & 65535u) << 8;
}

static uint32 ob_sound_direction_level(SCENE_POSITION position, uint32 direction, sint32 divisor)
{
    SHORT_VECTOR compact;
    vector_direction_q14(position.x - game_camera.target_x,
        position.y - game_camera.target_y, position.z - game_camera.target_z, &compact);
    SHORT_VECTOR axis = {r_s16(direction), r_s16(direction + 2u), r_s16(direction + 4u)};
    sint32 level = short_dot_q14(axis, compact) / divisor + 16;
    if (level < 0) level = 0;
    if (level >= 31) level = 30;
    return (uint32)level;
}

static uint32 sound_pan(SCENE_POSITION position)
{
    FUNCTION_MARKER(0x8009459Cu, "GAME.BIN");
    return ob_sound_direction_level(position, 0x800D64A0u, 512);
}

static uint32 sound_separation(SCENE_POSITION position)
{
    FUNCTION_MARKER(0x8009464Cu, "GAME.BIN");
    return ob_sound_direction_level(position, 0x800D64ACu, 1024);
}

void sound_update_at_node(uint32 voice, uint32 node, uint32 volume, uint32 time)
{
    FUNCTION_MARKER(0x80011E20u, "SLES_008.65");
    if ((sint32)voice < 0) return;
    SCENE_POSITION position = node_world_position(node, time);
    uint32 distance = sound_distance(position);
    uint32 level = 0u;
    if (distance < 20000u)
    {
        uint32 attenuation = ((20000u - distance) * 255u) / 20000u;
        level = (uint32)((sint32)(attenuation * volume) >> 8);
        uint32 pan = sound_pan(position);
        uint32 separation = sound_settings.spatial_separation ? sound_separation(position) : 15u;
        sound_adjust_pan((sint32)voice, pan);
        sound_adjust_separation(voice, separation);
    }
    sound_adjust_volume(voice, (sint32)level);
}

uint32 sound_play_at_node(uint32 sound, uint32 volume, uint32 pitch, uint32 node, uint32 time, uint32 flags)
{
    FUNCTION_MARKER(0x80011A24u, "SLES_008.65");
    sint32 index = (sint32)r_u32(sound) / 4;
    if (index < 0) return 0xFFFFFFFFu;
    SCENE_POSITION position = node_world_position(node, time);
    uint32 distance = sound_distance(position);
    if (game_session.level < 20u && distance >= 20000u)
    {
        distance = 20000u;
        if ((flags & 1u) == 0u) return 0u;
    }
    static uint32 last_played[128];
    XASSERT(index < 128);
    if (index >= 128) return UINT32_MAX;
    uint32 previous = last_played[index];
    if (previous != 0xFFFFFFFFu && (flags & 3u) == 0u && (sint32)time >= (sint32)previous)
        if ((sint32)(time - previous) < 100) return 0xFFFFFFFFu;
    last_played[index] = time;
    uint32 level = volume;
    if (game_session.level < 20u)
    {
        uint32 attenuation = ((20000u - distance) * 255u) / 20000u;
        level = (uint32)((sint32)(attenuation * volume) / 256);
    }
    uint32 pan = sound_pan(position);
    uint32 separation = sound_settings.spatial_separation ? sound_separation(position) : 15u;
    return sound_play_resource(sound, level, pan, separation, pitch, 4u, flags & 1u);
}
