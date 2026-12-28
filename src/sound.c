#include <string.h>
#include <stdlib.h>

#include "sound.h"
#include "session.h"
#include "native_heap.h"
#include "heap_blocks.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "psx.h"
#include "native_runtime.h"
#include "psx_spu.h"
#include "archive_files.h"
#include "fixed_angles.h"
#include "game_camera.h"
#include "actors.h"
#include "actor_slots.h"
#include "psx_gpu.h"
#include "collision_slots.h"
#include "navigation.h"
#include "frame.h"
#include "world_grid.h"
#include "results.h"
#include "profiler.h"
#include "game_clock.h"
#include "native_timers.h"
#include "native_cd_toc.h"
#include "background.h"
#include "loading.h"
#include "weapons.h"
#include "texture.h"

SOUND_SLOT sound_slots[24];
SOUND_CHANNEL sound_channels[24];
SOUND_SETTINGS sound_settings = {.effects_volume = 255};

uint32 reverb_init(void)
{
    FUNCTION_MARKER(0x8001DCF4, "SLES_008.65");
    if (!sound_settings.enabled || sound_settings.reverb_reserved)
        return sound_settings.enabled;
    SpuSetReverb(1);
    native_pump();
    SpuSetReverbVoice(1, 0xFFFFFF);
    native_pump();
    SpuReverbAttr attr = {0};
    attr.mask = 1;
    attr.mode = 4;
    SpuSetReverbModeParam(&attr);
    native_pump();
    sint32 reserved = SpuReserveReverbWorkArea(1);
    native_pump();
    if (reserved != 1)
        return 1;
    sound_settings.reverb_reserved = 1;
    sound_settings.reverb_audible = 0;
    sound_settings.reverb_depth = 64;
    SpuClearReverbWorkArea(4);
    native_pump();
    uint32 result = SpuSetReverb(1);
    native_pump();
    return result;
}

uint32 reverb_stop(void)
{
    FUNCTION_MARKER(0x8001DDA0, "SLES_008.65");
    if (!sound_settings.enabled || !sound_settings.reverb_reserved)
        return 0;
    SpuSetReverb(0);
    native_pump();
    uint32 result = SpuClearReverbWorkArea(4);
    native_pump();
    sound_settings.reverb_reserved = 0;
    sound_settings.reverb_audible = 0;
    return result;
}

sint32 reverb_restore(void)
{
    FUNCTION_MARKER(0x8001DDF8, "SLES_008.65");
    if (!sound_settings.enabled || !sound_settings.reverb_reserved)
        return 0;
    SpuReverbAttr attr = {0};
    attr.mask = 6;
    attr.depth.left = (sint16)(sound_settings.reverb_depth << 8);
    attr.depth.right = (sint16)-attr.depth.left;
    SpuSetReverbModeParam(&attr);
    native_pump();
    sound_settings.reverb_audible = 1;
    return 1;
}

uint32 reverb_mute(void)
{
    FUNCTION_MARKER(0x8001DE60, "SLES_008.65");
    if (!sound_settings.enabled)
        return 0;
    if (!sound_settings.reverb_reserved)
        return 6;
    SpuReverbAttr attr = {0};
    attr.mask = 6;
    uint32 result = SpuSetReverbModeParam(&attr);
    native_pump();
    sound_settings.reverb_audible = 0;
    return result;
}

uint32 reverb_set_depth(uint32 depth)
{
    FUNCTION_MARKER(0x8001DEB4, "SLES_008.65");
    if (!sound_settings.enabled)
        return 0;
    depth &= 255;
    if (!sound_settings.reverb_reserved)
        return depth;
    if (depth > 127)
        depth = 127;
    sound_settings.reverb_depth = (uint8)depth;
    if (!sound_settings.reverb_audible)
        return 6;
    SpuReverbAttr attr = {0};
    attr.mask = 6;
    attr.depth.left = (sint16)(depth << 8);
    attr.depth.right = (sint16)-attr.depth.left;
    uint32 result = SpuSetReverbModeParam(&attr);
    native_pump();
    return result;
}

uint32 sound_set_effects_volume(uint32 volume)
{
    FUNCTION_MARKER(0x8001DF34, "SLES_008.65");
    if (sound_settings.enabled)
        sound_settings.effects_volume = (uint8)volume;
    return sound_settings.enabled;
}

sint32 music_set_volume(uint32 volume)
{
    FUNCTION_MARKER(0x8001DF58, "SLES_008.65");
    uint8 level = (uint8)volume / 3;
    CdlATV mix = {level, 0, level, 0};
    sint32 result = CdMix(&mix);
    native_pump();
    return result;
}

static SpuVolume paused_volumes[24];

sint32 sound_mute_voices(void)
{
    FUNCTION_MARKER(0x8001E108, "SLES_008.65");
    for (uint32 voice = 0; voice < 24; ++voice)
    {
        SpuVoiceAttr attribute = {0};
        attribute.voice = 1u << voice;
        attribute.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
        SpuGetVoiceAttr(&attribute);
        native_pump();
        paused_volumes[voice] = attribute.volume;
        attribute.volume.left = 0;
        attribute.volume.right = 0;
        sound_channels[voice].left = 0;
        sound_channels[voice].right = 0;
        SpuSetVoiceAttr(&attribute);
        native_pump();
    }
    return 0;
}

uint32 sound_restore_voices(void)
{
    FUNCTION_MARKER(0x8001E1E0, "SLES_008.65");
    for (uint32 voice = 0; voice < 24; ++voice)
    {
        SpuVoiceAttr attribute = {0};
        attribute.voice = 1u << voice;
        attribute.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
        attribute.volume = paused_volumes[voice];
        sound_channels[voice].left = attribute.volume.left;
        sound_channels[voice].right = attribute.volume.right;
        SpuSetVoiceAttr(&attribute);
        native_pump();
    }
    return 0;
}

SOUND_SAMPLE sound_samples[128];
static uint32 spu_heap_records[129 * 2];

uint32 _SpuInit(uint32 mode);

uint32 sound_init(uint32 mode)
{
    FUNCTION_MARKER(0x8001DBCC, "SLES_008.65");
    _SpuInit(0);
    native_pump();
    SpuInitMalloc(128, (char *)spu_heap_records);
    native_pump();
    SpuCommonAttr attr = {0};
    attr.mask = 3;
    attr.mvol.left = 16320;
    attr.mvol.right = 16320;
    SpuSetCommonAttr(&attr);
    native_pump();
    SpuSetTransferMode(0);
    native_pump();
    for (uint32 index = 0; index < 128; ++index)
    {
        sound_samples[index].address = 0;
        sound_samples[index].size = 0;
        sound_samples[index].second_address = 0;
        sound_samples[index].second_size = 0;
    }
    for (uint32 index = 0; index < 24; ++index)
    {
        sound_channels[index].flags = 0;
        sound_channels[index].key_delay = 0;
        sound_slots[index].flags = 0;
        sound_slots[index].primary = -1;
        sound_slots[index].secondary = -1;
    }
    sound_settings.voice_ended = NULL;
    sound_settings.enabled = 1;
    sound_settings.playback_mode = (uint8)mode;
    sound_settings.reverb_reserved = 0;
    sound_settings.effects_enabled = 0;
    return 1;
}

sint32 sound_load_sample(const uint8 *primary, uint32 primary_bytes, const uint8 *secondary, uint32 secondary_bytes)
{
    FUNCTION_MARKER(0x8001E298, "SLES_008.65");
    if (!sound_settings.enabled)
        return -1;

    SOUND_SAMPLE sample = {0};
    uint32 index = 0;
    uint32 rate = 0;
    for (uint32 part = 0; part < (secondary ? 2u : 1u); ++part)
    {
        const uint8 *data = part ? secondary : primary;
        uint32 bytes = part ? secondary_bytes : primary_bytes;
        if (!data || bytes < 48)
            native_missing(0x8001E298, 48, bytes);
        uint32 size_word, rate_word;
        memcpy(&size_word, data + 12, sizeof(size_word));
        memcpy(&rate_word, data + 16, sizeof(rate_word));
        uint32 size = swap_bytes(size_word);
        uint32 frequency = swap_bytes(rate_word);
        if (!size || size > bytes - 48)
            native_missing(0x8001E298, size, bytes - 48);

        sint32 address = SpuMalloc((sint32)size);
        native_pump();
        if (address == -1)
        {
            if (part)
            {
                SpuFree(sample.address);
                memset(&sound_samples[index], 0, sizeof(sample));
            }
            return -2;
        }
        if (!part)
        {
            while (index < 128 && sound_samples[index].size)
            {
                ++index;
            }
            if (index == 128)
            {
                SpuFree(address);
                return -3;
            }
            rate = frequency;
            sample.address = address;
            sample.size = size;
            sample.frequency = (sint32)(rate << 12) / 44100;
        }
        else
        {
            if (frequency != rate)
            {
                SpuFree(address);
                SpuFree(sample.address);
                memset(&sound_samples[index], 0, sizeof(sample));
                return -4;
            }
            sample.second_address = address;
            sample.second_size = size;
        }
        sound_samples[index] = sample;
        SpuSetTransferStartAddr(address);
        native_pump();
        SpuWrite(data + 48, size > 0x7EFF0 ? 0x7EFF0 : size);
        native_pump();
        sint32 completed = SpuIsTransferCompleted(1);
        native_pump();
        if (!completed)
            native_missing(0x80062AAC, 1, 0);
    }
    return (sint32)index;
}

sint32 sound_free_sample(uint32 index, uint32 enabled)
{
    FUNCTION_MARKER(0x8001E488, "SLES_008.65");
    if (!enabled || index >= 128 || !sound_samples[index].address)
        return -1;
    SOUND_SAMPLE *sample = &sound_samples[index];
    if (sample->second_address)
        SpuFree(sample->second_address);
    SpuFree(sample->address);
    memset(sample, 0, sizeof(*sample));
    return 1;
}

uint32 sound_find_slot(void)
{
    FUNCTION_MARKER(0x80020288, "SLES_008.65");
    for (uint32 index = 0; index < 24; ++index)
    {
        if ((sound_slots[index].flags & 1) == 0)
            return index;
    }
    return 0xFFFFFFFF;
}

uint32 sound_find_channel(void)
{
    FUNCTION_MARKER(0x800202E8, "SLES_008.65");
    for (uint32 index = 0; index < 24; ++index)
    {
        if ((sound_channels[index].flags & 1) == 0)
            return index;
    }
    for (uint32 index = 0; index < 24; ++index)
    {
        if ((sound_slots[sound_channels[index].slot].flags & 2) == 0)
            return index;
    }
    return 0xFFFFFFFF;
}

sint32 sound_shutdown(void)
{
    FUNCTION_MARKER(0x8001DFF0, "SLES_008.65");
    sint32 result = sound_settings.enabled;
    if (result != 0)
    {
        if (sound_settings.reverb_reserved != 0)
            reverb_stop();
        SpuSetKey(0, 0xFFFFFF);
        native_pump();
        /* native SPU has no guest DMA event to detach */
        result = 1;
        native_pump();
        sound_settings.enabled = (uint8)0;
    }
    return result;
}

uint32 sound_stop_all(void)
{
    FUNCTION_MARKER(0x8001E074, "SLES_008.65");
    uint32 result = sound_settings.enabled;
    if (result)
    {
        SpuSetKey(0, 0xFFFFFF);
        native_pump();
        for (uint32 index = 0; index < 24; ++index)
        {
            sound_channels[index].flags = 0;
            sound_channels[index].key_delay = 0;
            sound_slots[index].flags = 0;
            sound_slots[index].primary = -1;
            sound_slots[index].secondary = -1;
        }
        sound_settings.effects_enabled = (uint8)0;
        result = 0;
    }
    return result;
}

sint32 sound_tick(void)
{
    FUNCTION_MARKER(0x8001e540, "SLES_008.65");
    if (!sound_settings.enabled)
        return 0;
    uint32 key_mask = 0;
    for (uint32 index = 0; index < 24; ++index)
    {
        SOUND_CHANNEL *channel = &sound_channels[index];
        if (channel->key_delay == 1)
            key_mask |= 1u << index;
        if (channel->flags & 1 && !channel->key_delay)
        {
            sint32 status = SpuGetKeyStatus(1u << index);
            native_pump();
            if (status == 0 || status == 3)
            {
                uint32 owner = channel->slot;
                SOUND_SLOT *slot = &sound_slots[owner];
                if (sound_settings.voice_ended && slot->flags & 2)
                {
                    sound_settings.voice_ended(owner);
                    native_pump();
                }
                channel->flags = 0;
                if (!(slot->flags & 2))
                    slot->flags = 0;
                else if (slot->flags & 4)
                {
                    SOUND_SLOT *linked = &sound_slots[slot->linked_slot];
                    if ((uint32)linked->primary < 24)
                        sound_channels[linked->primary].flags &= ~4;
                    if ((uint32)linked->secondary < 24)
                        sound_channels[linked->secondary].flags &= ~4;
                }
            }
        }
        if (channel->key_delay && !(channel->flags & 4))
            --channel->key_delay;
    }
    if (key_mask)
    {
        uint32 result = spu_set_key(1, key_mask);
        native_pump();
        return (sint32)result;
    }
    return 0;
}

uint32 sound_play_once(uint32 sample, uint32 volume, uint32 pan, uint32 separation, uint32 pitch_multiplier, uint32 flags)
{
    FUNCTION_MARKER(0x8001E7B0, "SLES_008.65");
    uint32 enabled = sound_settings.enabled;
    if (enabled == 0)
        return enabled;
    enabled = sound_settings.effects_enabled;
    if (enabled == 0)
        return enabled;
    sint32 slot = sound_find_slot();
    if (slot == -1)
        return (uint32)-1;
    XASSERT((uint32)sample < 128u);
    if (sample >= 128)
        return -1;
    const SOUND_SAMPLE *resource = &sound_samples[sample];
    SOUND_SLOT *sound = &sound_slots[slot];
    uint32 frequency = resource->frequency;
    uint32 volume_product = (volume & 255) * sound_settings.effects_volume;
    sound->flags = 1;
    sound->pan = (uint8)pan;
    sound->separation = (uint8)separation;
    sound->mix_flags = flags;
    sound->frequency = frequency;
    sound->pitch_multiplier = pitch_multiplier;
    /* Original signed multiply-high correction computes unsigned byte volume / 255 */
    sound->volume = (uint8)(volume_product / 255);
    sint32 voice = sound_find_channel();
    if (voice == -1)
        return 8u * voice;
    SOUND_CHANNEL *voice_state = &sound_channels[voice];
    sint32 product = pitch_multiplier * frequency;
    sint32 pitch = (sint32)((product + (product < 0 ? 255 : 0u)) << 8) >> 16;
    sound->primary = (sint8)voice;
    voice_state->flags = 1;
    voice_state->key_delay = 1;
    voice_state->pitch = pitch;
    voice_state->slot = slot;
    SpuVoiceAttr attribute = {0};
    /* Mask selects only the original pitch and sample address fields */
    attribute.voice = 1u << (voice & 31u);
    attribute.mask = SPU_VOICE_PITCH | SPU_VOICE_WDSA;
    attribute.addr = resource->address;
    attribute.pitch = (uint16)pitch;
    SpuSetVoiceAttr(&attribute);
    native_pump();
    uint32 secondary_address = resource->second_address;
    if ((uint32)sound_settings.playback_mode == 3 && secondary_address != 0)
    {
        sint32 second = sound_find_channel();
        if (second != -1)
        {
            SOUND_CHANNEL *second_state = &sound_channels[second];
            sound->secondary = (sint8)second;
            second_state->flags = 1;
            second_state->key_delay = 1;
            second_state->pitch = pitch;
            second_state->slot = slot;
            attribute.voice = 1u << (second & 31u);
            attribute.mask = SPU_VOICE_PITCH | SPU_VOICE_WDSA;
            attribute.addr = secondary_address;
            attribute.pitch = (uint16)pitch;
            SpuSetVoiceAttr(&attribute);
            native_pump();
        }
    }
    else if ((uint32)sound_settings.playback_mode == 4 && (flags & 4) != 0)
    {
        voice_state->key_delay = 2;
        sint32 second = sound_find_channel();
        if (second != -1)
        {
            SOUND_CHANNEL *second_state = &sound_channels[second];
            sound->secondary = (sint8)second;
            second_state->flags = 1;
            second_state->key_delay = 1;
            second_state->pitch = pitch;
            second_state->slot = slot;
            attribute.voice = 1u << (second & 31u);
            attribute.mask = SPU_VOICE_PITCH | SPU_VOICE_WDSA;
            attribute.addr = resource->address;
            attribute.pitch = (uint16)pitch;
            SpuSetVoiceAttr(&attribute);
            native_pump();
        }
    }
    else
        sound->secondary = -1;
    uint32 result = sound_update_mix(slot);
    native_pump();
    return result;
}

sint32 sound_play_tracked(sint32 sample, uint32 volume, sint32 pan, sint32 separation, sint32 pitch_multiplier, sint32 flags)
{
    FUNCTION_MARKER(0x8001EBBC, "SLES_008.65");
    uint32 enabled = sound_settings.enabled;
    if (enabled == 0)
        return enabled;
    enabled = sound_settings.effects_enabled;
    if (enabled == 0)
        return enabled;
    sint32 slot = sound_find_slot();
    if (slot == -1)
        return (uint32)-1;
    XASSERT((uint32)sample < 128u);
    if ((uint32)sample >= 128)
        return -1;
    const SOUND_SAMPLE *resource = &sound_samples[(uint32)sample];
    SOUND_SLOT *sound = &sound_slots[slot];
    uint32 frequency = resource->frequency;
    uint32 volume_product = (volume & 255) * sound_settings.effects_volume;
    sound->flags = 3;
    sound->pan = (uint8)pan;
    sound->separation = (uint8)separation;
    sound->mix_flags = flags;
    sound->frequency = frequency;
    sound->pitch_multiplier = pitch_multiplier;
    /* Original signed multiply-high correction computes unsigned byte volume / 255 */
    sound->volume = (uint8)(volume_product / 255);
    sint32 voice = sound_find_channel();
    if (voice == -1)
        return -1;
    SOUND_CHANNEL *voice_state = &sound_channels[voice];
    sint32 product = pitch_multiplier * frequency;
    sint32 pitch = (sint32)((product + (product < 0 ? 255 : 0u)) << 8) >> 16;
    sound->primary = (sint8)voice;
    voice_state->flags = 1;
    voice_state->key_delay = 1;
    voice_state->pitch = pitch;
    voice_state->slot = slot;
    SpuVoiceAttr attribute = {0};
    /* Mask selects only the original pitch and sample address fields */
    attribute.voice = 1u << (voice & 31u);
    attribute.mask = SPU_VOICE_PITCH | SPU_VOICE_WDSA;
    attribute.addr = resource->address;
    attribute.pitch = (uint16)pitch;
    SpuSetVoiceAttr(&attribute);
    native_pump();
    uint32 secondary_address = resource->second_address;
    if ((uint32)sound_settings.playback_mode == 3 && secondary_address != 0)
    {
        sint32 second = sound_find_channel();
        if (second != -1)
        {
            SOUND_CHANNEL *second_state = &sound_channels[second];
            sound->secondary = (sint8)second;
            second_state->flags = 1;
            second_state->key_delay = 1;
            second_state->pitch = pitch;
            second_state->slot = slot;
            attribute.voice = 1u << (second & 31u);
            attribute.mask = SPU_VOICE_PITCH | SPU_VOICE_WDSA;
            attribute.addr = secondary_address;
            attribute.pitch = (uint16)pitch;
            SpuSetVoiceAttr(&attribute);
            native_pump();
        }
    }
    else if ((uint32)sound_settings.playback_mode == 4 && (flags & 4u) != 0)
    {
        voice_state->key_delay = 2;
        sint32 second = sound_find_channel();
        if (second != -1)
        {
            SOUND_CHANNEL *second_state = &sound_channels[second];
            sound->secondary = (sint8)second;
            second_state->flags = 1;
            second_state->key_delay = 1;
            second_state->pitch = pitch;
            second_state->slot = slot;
            attribute.voice = 1u << (second & 31u);
            attribute.mask = SPU_VOICE_PITCH | SPU_VOICE_WDSA;
            attribute.addr = resource->address;
            attribute.pitch = (uint16)pitch;
            SpuSetVoiceAttr(&attribute);
            native_pump();
        }
    }
    else
        sound->secondary = -1;
    sound_update_mix(slot);
    native_pump();
    return slot;
}

uint32 sound_play_linked(uint32 parent, uint32 sample, uint32 volume, uint32 pan, uint32 mode, uint32 pitch_multiplier, uint32 flags, uint32 enabled)
{
    FUNCTION_MARKER(0x8001EFEC, "SLES_008.65");
    if (!enabled)
        return enabled;
    uint32 disabled = sound_settings.effects_enabled;
    if (disabled)
        return disabled;
    XASSERT(parent < 24u);
    if (parent >= 24)
        return UINT32_MAX;
    uint32 slot = sound_find_slot();
    if (slot == UINT32_MAX)
        return UINT32_MAX;
    uint32 volume_product = (volume & 255) * sound_settings.effects_volume;
    XASSERT(sample < 128u);
    if (sample >= 128)
        return -1;
    const SOUND_SAMPLE *resource = &sound_samples[sample];
    SOUND_SLOT *sound = &sound_slots[slot];
    uint32 frequency = resource->frequency;
    sound->flags = 3;
    sound->pan = (uint8)pan;
    sound->separation = (uint8)mode;
    sound->mix_flags = flags;
    sound->frequency = frequency;
    sound->pitch_multiplier = pitch_multiplier;
    sound->volume = (uint8)(volume_product / 255);
    SOUND_SLOT *parent_sound = &sound_slots[parent];
    uint32 parent_flags = parent_sound->flags;
    parent_sound->linked_slot = slot;
    parent_sound->flags = parent_flags | 4;
    uint32 voice = sound_find_channel();
    if (voice == UINT32_MAX)
        return UINT32_MAX;
    uint32 product = pitch_multiplier * frequency;
    SOUND_CHANNEL *voice_state = &sound_channels[voice];
    sound->primary = (sint8)voice;
    voice_state->flags = 5;
    voice_state->key_delay = 2;
    sint32 pitch = (sint32)((product + ((sint32)product < 0 ? 255 : 0u)) << 8) >> 16;
    voice_state->pitch = pitch;
    voice_state->slot = slot;
    SpuVoiceAttr attribute = {0};
    attribute.voice = 1u << (voice & 31);
    attribute.mask = SPU_VOICE_PITCH | SPU_VOICE_WDSA;
    attribute.addr = resource->address;
    attribute.pitch = (uint16)voice_state->pitch;
    SpuSetVoiceAttr(&attribute);
    if (sound_settings.playback_mode == 3 && resource->second_address)
    {
        uint32 second = sound_find_channel();
        if (second != UINT32_MAX)
        {
            SOUND_CHANNEL *second_state = &sound_channels[second];
            sound->secondary = (sint8)second;
            second_state->flags = 1;
            second_state->key_delay = 1;
            second_state->pitch = pitch;
            second_state->slot = slot;
            attribute.voice = 1u << (second & 31);
            attribute.mask = SPU_VOICE_PITCH | SPU_VOICE_WDSA;
            attribute.addr = resource->second_address;
            attribute.pitch = (uint16)second_state->pitch;
            SpuSetVoiceAttr(&attribute);
        }
    }
    else if (sound_settings.playback_mode == 4 && flags & 4)
    {
        voice_state->key_delay = 3;
        uint32 second = sound_find_channel();
        if (second != UINT32_MAX)
        {
            product = pitch_multiplier * frequency;
            sound->secondary = (sint8)second;
            SOUND_CHANNEL *second_state = &sound_channels[second];
            second_state->flags = 5;
            second_state->key_delay = 2;
            second_state->pitch = (sint32)((product + ((sint32)product < 0 ? 255 : 0u)) << 8) >> 16;
            second_state->slot = slot;
            attribute.voice = 1u << (second & 31);
            attribute.mask = SPU_VOICE_PITCH | SPU_VOICE_WDSA;
            attribute.addr = resource->address;
            attribute.pitch = (uint16)second_state->pitch;
            SpuSetVoiceAttr(&attribute);
        }
    }
    else
        sound->secondary = -1;
    sound_update_mix(slot);
    return slot;
}

uint32 sound_stop(uint32 voice)
{
    FUNCTION_MARKER(0x8001F454, "SLES_008.65");
    uint32 mask = 0;
    uint32 enabled = sound_settings.enabled;
    if (enabled == 0)
        return enabled;
    if (voice == UINT32_MAX)
        return UINT32_MAX;
    if (voice >= 24)
        return voice * 8;
    SOUND_SLOT *slot = &sound_slots[voice];
    uint32 active = slot->flags & 2;
    if (active == 0)
        return active;
    sint32 first = slot->primary;
    if ((uint32)first < 24 && sound_channels[first].slot == voice)
    {
        mask = 1u << (first & 31u);
        sound_channels[first].flags = 0;
    }
    sint32 second = slot->secondary;
    if (second >= 0)
    {
        if ((uint32)second < 24 && sound_channels[second].slot == voice)
        {
            mask |= 1u << (second & 31u);
            sound_channels[second].flags = 0;
        }
    }
    SpuSetKey(0, mask);
    native_pump();
    slot->flags = 0;
    return voice * 28;
}

sint32 sound_set_pan(uint32 index, sint32 pan)
{
    FUNCTION_MARKER(0x8001F56C, "SLES_008.65");
    sint32 result = sound_settings.enabled;
    if (result != 0)
    {
        result = index < 24;
        if (index != 0xFFFFFFFF)
        {
            result = 8 * index;
            if (index < 24)
            {
                SOUND_SLOT *slot = &sound_slots[index];
                result = slot->flags & 2;
                if (result != 0)
                {
                    slot->pan = (uint8)pan;
                    result = sound_update_mix(index);
                    native_pump();
                    return result;
                }
            }
        }
    }
    return result;
}

uint32 sound_set_separation(uint32 index, uint32 separation)
{
    FUNCTION_MARKER(0x8001F5DC, "SLES_008.65");
    uint32 result = sound_settings.enabled;
    if (result != 0)
    {
        result = index < 24;
        if (index != 0xFFFFFFFF)
        {
            result = index * 8;
            if (index < 24)
            {
                SOUND_SLOT *slot = &sound_slots[index];
                result = slot->flags & 2;
                if (result != 0)
                {
                    slot->separation = (uint8)separation;
                    return sound_update_mix(index);
                }
            }
        }
    }
    return result;
}

uint32 sound_set_volume(uint32 index, uint32 volume)
{
    FUNCTION_MARKER(0x8001F64C, "SLES_008.65");
    uint32 result = sound_settings.enabled;
    if (result != 0)
    {
        result = index < 24;
        if (index != 0xFFFFFFFF)
        {
            result = index * 8;
            if (index < 24)
            {
                result = volume & 255;
                SOUND_SLOT *slot = &sound_slots[index];
                if ((slot->flags & 2) != 0)
                {
                    slot->volume = (uint8)((2155905153ull * result * sound_settings.effects_volume) >> 39);
                    return sound_update_mix(index);
                }
            }
        }
    }
    return result;
}

uint32 sound_set_pitch(uint32 voice, uint32 pitch)
{
    FUNCTION_MARKER(0x8001F6E8, "SLES_008.65");
    uint32 result = sound_settings.enabled;
    if (!result)
        return result;
    if (voice == UINT32_MAX)
        return UINT32_MAX;
    if (voice >= 24)
        return voice * 8;
    SOUND_SLOT *slot = &sound_slots[voice];
    result = slot->flags & 2;
    if (!result)
        return result;
    sint32 first = slot->primary;
    slot->pitch_multiplier = pitch;
    uint32 base = slot->frequency;
    SpuVoiceAttr attribute = {0};
    if ((uint32)first < 24 && sound_channels[first].slot == voice)
    {
        attribute.voice = 1u << ((uint32)first & 31);
        attribute.mask = SPU_VOICE_PITCH;
        uint32 value = (uint32)((sint32)(pitch * base) / 256) & 65535;
        attribute.pitch = (uint16)value;
        sound_channels[first].pitch = value;
        SpuSetVoiceAttr(&attribute);
        native_pump();
    }
    sint32 second = slot->secondary;
    result = second;
    if (second > 0 && second < 24)
    {
        result = sound_channels[second].slot;
        if (result == voice)
        {
            attribute.voice = 1u << ((uint32)second & 31);
            attribute.mask = SPU_VOICE_PITCH;
            uint32 value = (uint32)((sint32)(pitch * base) / 256) & 65535;
            attribute.pitch = (uint16)value;
            sound_channels[second].pitch = value;
            SpuSetVoiceAttr(&attribute);
            native_pump();
            result = 0;
        }
    }
    return result;
}

static sint32 restart_sound_mode(sint32 mode)
{
    FUNCTION_MARKER(0x800118C0, "SLES_008.65");
    sound_shutdown();
    sound_init(mode & 255);
    reverb_init();
    reverb_restore();
    reverb_set_depth(0);
    enable_audio_processing();
    sound_settings.spatial_separation = mode == 4;
    return 1;
}

static uint32 start_sound_mode(uint32 mode)
{
    FUNCTION_MARKER(0x800117c8, "SLES_008.65");
    sound_settings.volume_scale = 150;
    sound_init((uint8)mode);
    reverb_init();
    reverb_restore();
    reverb_set_depth(16);
    enable_audio_processing();
    native_pump();
    sound_settings.spatial_separation = mode == 4;
    register_resource_load(RESOURCE_SAMPLE, upload_sound_resource);
    native_pump();
    restart_sound_mode(mode);
    return 3;
}

uint32 start_configured_sound(void)
{
    FUNCTION_MARKER(0x8002439C, "SLES_008.65");
    uint32 mode = game_options.audio_mode;
    if (mode == 1)
        return start_sound_mode(2);
    if (mode < 2)
        return mode == 0 ? start_sound_mode(1) : 1;
    if (mode == 2)
        return start_sound_mode(4);
    return 2;
}

uint32 update_sound_voices(void)
{
    FUNCTION_MARKER(0x80012184, "SLES_008.65");
    return sound_tick();
}

sint32 fade_music_volume(uint32 steps)
{
    FUNCTION_MARKER(0x80024D54, "SLES_008.65");
    uint32 previous = game_options.music_volume;
    uint32 step = steps - 1;
    /* No known caller consumes the unspecified result on this no-op path */
    if (steps == 1)
        return 0;
    sint32 result;
    do
    {
        uint32 product = step * game_options.music_volume;
        if (!steps)
            native_guest_break(0x80024D54, 7);
        uint32 volume = product / steps;
        sint32 difference = (sint32)previous - (sint32)(volume & 255);
        result = difference < 3;
        if (difference >= 3)
        {
            result = music_set_volume(volume & 255);
            previous = volume & 255;
        }
        --step;
    } while (step != 0);
    return result;
}

uint32 sound_stop_voice(uint32 voice)
{
    FUNCTION_MARKER(0x8001195C, "SLES_008.65");
    return voice != UINT32_MAX ? sound_stop(voice) : UINT32_MAX;
}

uint32 sound_play_resource(uint32 handle, uint32 level, uint32 pan, uint32 separation, uint32 pitch, uint32 flags, uint32 tracked)
{
    FUNCTION_MARKER(0x80011984, "SLES_008.65");
    sint32 resource = (sint32)resource_slot(handle)->tag / 4;
    uint32 product = level * sound_settings.volume_scale;
    if ((sint32)product < 0)
        product += 255;
    uint32 volume = (sint32)product >> 8 & 255u;
    if (resource < 0)
    {
        /* TODO: Original negative-resource return is unspecified; native ABI chooses the negative ID, without original-value equivalence */
        return resource;
    }
    if (tracked)
        return sound_play_tracked(resource, volume, pan & 255, separation & 255, (sint32)pitch, (sint32)flags);
    sound_play_once(resource, volume, pan & 255, separation & 255, pitch, flags);
    return 0xFFFFFFFF;
}

uint32 sound_adjust_pitch(uint32 voice, uint32 pitch)
{
    FUNCTION_MARKER(0x80011D80, "SLES_008.65");
    return sound_set_pitch(voice, pitch);
}

static sint32 sound_adjust_pan(sint32 voice, uint32 pan)
{
    FUNCTION_MARKER(0x80011DA0, "SLES_008.65");
    return sound_set_pan(voice, pan & 255);
}

static uint32 sound_adjust_separation(uint32 voice, uint32 separation)
{
    FUNCTION_MARKER(0x80011DC0, "SLES_008.65");
    return sound_set_separation(voice, separation & 255);
}

static uint32 sound_apply_volume_product(uint32 voice, uint32 product_low)
{
    FUNCTION_MARKER(0x80011DF0, "SLES_008.65");
    if ((sint32)product_low < 0)
        product_low += 255;
    return sound_set_volume(voice, product_low >> 8 & 255);
}

sint32 sound_adjust_volume(uint32 voice, sint32 multiplier)
{
    FUNCTION_MARKER(0x80011DE0, "SLES_008.65");
    return (sint32)sound_apply_volume_product(voice, multiplier * sound_settings.volume_scale);
}

static uint32 sound_distance(SCENE_POSITION position)
{
    FUNCTION_MARKER(0x80094524, "GAME.BIN");
    uint32 dx = (sint32)(position.x - game_camera.target_x) >> 8;
    uint32 dz = (sint32)(position.z - game_camera.target_z) >> 8;
    uint32 squared = dx * dx + dz * dz;
    if ((sint32)squared > 65535)
        return 0xFFFFFFFF;
    return (refined_sqrt(squared) & 65535) << 8;
}

static uint32 sound_direction_level(SCENE_POSITION position, const sint16 direction[3], sint32 divisor)
{
    SHORT_VECTOR compact;
    vector_direction_q14(position.x - game_camera.target_x, position.y - game_camera.target_y, position.z - game_camera.target_z, &compact);
    SHORT_VECTOR axis = {direction[0], direction[1], direction[2]};
    sint32 level = short_dot_q14(axis, compact) / divisor + 16;
    if (level < 0)
        level = 0;
    if (level >= 31)
        level = 30;
    return level;
}

static uint32 sound_pan(SCENE_POSITION position)
{
    FUNCTION_MARKER(0x8009459C, "GAME.BIN");
    return sound_direction_level(position, game_camera.orientation.m[0], 512);
}

static uint32 sound_separation(SCENE_POSITION position)
{
    FUNCTION_MARKER(0x8009464C, "GAME.BIN");
    return sound_direction_level(position, game_camera.orientation.m[2], 1024);
}

void sound_update_at_node(uint32 voice, uint32 node, uint32 volume, uint32 time)
{
    FUNCTION_MARKER(0x80011E20, "SLES_008.65");
    if ((sint32)voice < 0)
        return;
    SCENE_POSITION position = node_world_position(node, time);
    uint32 distance = sound_distance(position);
    uint32 level = 0;
    if (distance < 20000)
    {
        level = (sint32)((20000 - distance) * 255 / 20000 * volume) >> 8;
        uint32 pan = sound_pan(position);
        uint32 separation = sound_settings.spatial_separation ? sound_separation(position) : 15;
        sound_adjust_pan((sint32)voice, pan);
        sound_adjust_separation(voice, separation);
    }
    sound_adjust_volume(voice, (sint32)level);
}

uint32 sound_play_at_node(uint32 sound, uint32 volume, uint32 pitch, uint32 node, uint32 time, uint32 flags)
{
    FUNCTION_MARKER(0x80011A24, "SLES_008.65");
    sint32 index = (sint32)resource_slot(sound)->tag / 4;
    if (index < 0)
        return 0xFFFFFFFF;
    SCENE_POSITION position = node_world_position(node, time);
    uint32 distance = sound_distance(position);
    if (game_session.level < 20 && distance >= 20000)
    {
        distance = 20000;
        if ((flags & 1) == 0)
            return 0;
    }
    static uint32 last_played[128];
    XASSERT(index < 128);
    if (index >= 128)
        return UINT32_MAX;
    uint32 previous = last_played[index];
    if (previous != 0xFFFFFFFF && (flags & 3) == 0 && (sint32)time >= (sint32)previous)
        if ((sint32)(time - previous) < 100)
            return 0xFFFFFFFF;
    last_played[index] = time;
    uint32 level = volume;
    if (game_session.level < 20)
    {
        level = (sint32)((20000 - distance) * 255 / 20000 * volume) / 256;
    }
    uint32 pan = sound_pan(position);
    uint32 separation = sound_settings.spatial_separation ? sound_separation(position) : 15;
    return sound_play_resource(sound, level, pan, separation, pitch, 4, flags & 1);
}

static const uint8 pan_gain[31] = {255, 255, 255, 255, 255, 255, 255, 255, 243, 243, 230, 230, 218, 218, 205, 179, 167, 155, 143, 131, 119, 107, 95, 83, 71, 60, 48, 35, 23, 12, 0};

static const uint8 surround_gain[31] = {255, 255, 255, 255, 255, 255, 255, 255, 243, 243, 230, 230, 218, 218, 205, 179, 167, 167, 155, 155, 143, 143, 131, 131, 119, 119, 107, 107, 95, 95, 83};

/* Only the volume fields selected by mask three are consumed */
static uint32 set_spu_voice_volume(uint32 voice, uint32 left, uint32 right)
{
    SpuVoiceAttr attribute = {0};
    attribute.voice = 1u << (voice & 31);
    attribute.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
    attribute.volume.left = (sint16)left;
    attribute.volume.right = (sint16)right;
    SpuSetVoiceAttr(&attribute);
    native_pump();
    return 0;
}

uint32 sound_update_mix(uint32 sound_slot)
{
    FUNCTION_MARKER(0x8001FDA4, "SLES_008.65");
    uint32 mode = sound_settings.playback_mode;
    if (mode == 2)
        return sound_mix_pan(sound_slot);
    if (mode == 1 || mode == 4)
    {
        uint32 result = mode == 1 ? sound_mix_mono(sound_slot) : sound_mix_surround(sound_slot);
        native_pump();
        return result;
    }
    return mode >= 3 ? 4 : 1;
}

uint32 sound_mix_mono(uint32 sound_slot)
{
    FUNCTION_MARKER(0x8001FE3C, "SLES_008.65");
    SOUND_SLOT *slot = &sound_slots[sound_slot];
    uint32 voice = slot->primary;
    uint32 volume = slot->volume;
    if (voice < 24 && sound_channels[voice].slot == sound_slot)
    {
        uint32 level = volume << 6;
        sound_channels[voice].left = level;
        sound_channels[voice].right = level;
        return set_spu_voice_volume(voice, level, level);
    }
    return volume;
}

uint32 sound_mix_pan(uint32 index)
{
    FUNCTION_MARKER(0x8001FEDC, "SLES_008.65");
    SOUND_SLOT *sound = &sound_slots[index];
    uint32 pan = sound->pan;
    XASSERT(pan <= 30u);
    if (pan > 30)
        return 0;
    uint32 volume = (uint32)sound->volume << 6;
    sint32 left = (sint32)(volume * pan_gain[pan]) >> 8;
    sint32 right = (sint32)(volume * pan_gain[30 - pan]) >> 8;
    sint32 voice = sound->primary;
    if ((uint32)voice >= 24)
        return 0;
    SOUND_CHANNEL *state = &sound_channels[voice];
    uint32 result = state->slot;
    if (result == index)
    {
        SpuVoiceAttr attribute = {0};
        /* Mask selects only the two original volume halfwords */
        attribute.voice = 1u << (voice & 31u);
        attribute.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
        attribute.volume.left = (sint16)left;
        attribute.volume.right = (sint16)right;
        state->left = left;
        state->right = right;
        SpuSetVoiceAttr(&attribute);
        native_pump();
        result = 0;
    }
    return result;
}

uint32 sound_mix_surround(uint32 sound_slot)
{
    FUNCTION_MARKER(0x8001FFC0, "SLES_008.65");
    SOUND_SLOT *slot = &sound_slots[sound_slot];
    uint32 volume = slot->volume;
    uint32 flags = slot->mix_flags;
    uint32 pan = slot->pan;
    XASSERT(pan <= 30u);
    if (pan > 30)
        return 0;
    uint32 secondary_level = volume << 6, primary_level = secondary_level;
    if (flags & 4)
    {
        if ((uint32)slot->separation < 15)
            primary_level = (sint32)(secondary_level * (uint32)slot->separation) / 15;
        else if ((uint32)slot->separation >= 16)
            secondary_level = (sint32)(secondary_level * (31 - (uint32)slot->separation)) / 15;
    }
    uint32 primary_left = (sint32)(primary_level * pan_gain[pan]) >> 8;
    uint32 primary_right = (sint32)(primary_level * pan_gain[30 - pan]) >> 8;
    uint32 secondary_left = (sint32)(secondary_level * surround_gain[pan]) >> 8;
    uint32 secondary_right = (sint32)(secondary_level * surround_gain[30 - pan]) >> 8;
    if ((flags & 6) == 2 && sound_settings.playback_mode != 1)
    {
        primary_left = secondary_left;
        primary_right = 0 - secondary_right;
    }
    uint32 voice = slot->primary;
    if (voice < 24 && sound_channels[voice].slot == sound_slot)
    {
        sound_channels[voice].left = primary_left;
        sound_channels[voice].right = primary_right;
        set_spu_voice_volume(voice, primary_left, primary_right);
    }
    uint32 result = flags & 4;
    if (sound_settings.playback_mode == 4 && result)
    {
        voice = slot->secondary;
        if (voice >= 24)
            return 0;
        result = sound_channels[voice].slot;
        if (result == sound_slot)
        {
            uint32 right = 0 - secondary_right;
            sound_channels[voice].left = secondary_left;
            sound_channels[voice].right = right;
            return set_spu_voice_volume(voice, secondary_left, right);
        }
    }
    return result;
}

uint32 enable_audio_processing(void)
{
    FUNCTION_MARKER(0x8001E050, "SLES_008.65");
    if ((uint32)sound_settings.enabled != 0)
        sound_settings.effects_enabled = (uint8)1;
    return 1;
}

static uint32 set_playback_mode(uint32 mode)
{
    FUNCTION_MARKER(0x8001DFCC, "SLES_008.65");
    uint32 result = sound_settings.enabled;
    if (result)
        sound_settings.playback_mode = (uint8)mode;
    return result;
}

uint32 apply_sound_mode(uint32 mode)
{
    FUNCTION_MARKER(0x80011870, "SLES_008.65");
    set_playback_mode(mode & 255);
    sound_settings.spatial_separation = mode == 4;
    return 1;
}

uint32 set_reverb_depth_byte(uint32 value)
{
    FUNCTION_MARKER(0x80012164, "SLES_008.65");
    return reverb_set_depth(value & 255);
}

uint32 upload_sound_resource(RESOURCE_SLOT *resource)
{
    FUNCTION_MARKER(0x800121CC, "SLES_008.65");
    uint32 bytes = memory_payload_size(resource);
    const uint8 *data = resource->block->data;
    uint32 value = sound_load_sample(data, bytes, NULL, 0);
    uint32 result = release_heap_resource(resource);
    resource->tag = 4 * value + 2;
    return result;
}

uint32 reset_sound_processing(void)
{
    FUNCTION_MARKER(0x800121A4, "SLES_008.65");
    sound_stop_all();
    native_pump();
    return enable_audio_processing();
}
