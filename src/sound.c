#include "session.h"
#include "native_heap.h"
#include "sound.h"
#include "draft_signatures.h"
#include "native_runtime.h"
#include "psx.h"
#include "psx_spu.h"
#include <string.h>

SOUND_SLOT sound_slots[24];
SOUND_CHANNEL sound_channels[24];
SOUND_SETTINGS sound_settings = {.effects_volume = 255};

uint32 reverb_init(void)
{
    FUNCTION_MARKER(0x8001DCF4u, "SLES_008.65");
    if (!sound_settings.enabled || sound_settings.reverb_reserved)
        return sound_settings.enabled;
    SpuSetReverb(1);
    ob_native_pump();
    SpuSetReverbVoice(1, 0xFFFFFFu);
    ob_native_pump();
    SpuReverbAttr attr = {0};
    attr.mask = 1;
    attr.mode = 4;
    SpuSetReverbModeParam(&attr);
    ob_native_pump();
    sint32 reserved = SpuReserveReverbWorkArea(1);
    ob_native_pump();
    if (reserved != 1)
        return 1;
    sound_settings.reverb_reserved = 1;
    sound_settings.reverb_audible = 0;
    sound_settings.reverb_depth = 64;
    SpuClearReverbWorkArea(4);
    ob_native_pump();
    uint32 result = SpuSetReverb(1);
    ob_native_pump();
    return result;
}

uint32 reverb_stop(void)
{
    FUNCTION_MARKER(0x8001DDA0u, "SLES_008.65");
    if (!sound_settings.enabled || !sound_settings.reverb_reserved)
        return 0;
    SpuSetReverb(0);
    ob_native_pump();
    uint32 result = SpuClearReverbWorkArea(4);
    ob_native_pump();
    sound_settings.reverb_reserved = 0;
    sound_settings.reverb_audible = 0;
    return result;
}

sint32 reverb_restore(void)
{
    FUNCTION_MARKER(0x8001DDF8u, "SLES_008.65");
    if (!sound_settings.enabled || !sound_settings.reverb_reserved)
        return 0;
    SpuReverbAttr attr = {0};
    attr.mask = 6;
    attr.depth.left = (sint16)(sound_settings.reverb_depth << 8);
    attr.depth.right = (sint16)-attr.depth.left;
    SpuSetReverbModeParam(&attr);
    ob_native_pump();
    sound_settings.reverb_audible = 1;
    return 1;
}

uint32 reverb_mute(void)
{
    FUNCTION_MARKER(0x8001DE60u, "SLES_008.65");
    if (!sound_settings.enabled)
        return 0;
    if (!sound_settings.reverb_reserved)
        return 6;
    SpuReverbAttr attr = {0};
    attr.mask = 6;
    uint32 result = SpuSetReverbModeParam(&attr);
    ob_native_pump();
    sound_settings.reverb_audible = 0;
    return result;
}

uint32 reverb_set_depth(uint32 depth)
{
    FUNCTION_MARKER(0x8001DEB4u, "SLES_008.65");
    if (!sound_settings.enabled)
        return 0;
    depth &= 255u;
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
    ob_native_pump();
    return result;
}

uint32 sound_set_effects_volume(uint32 volume)
{
    FUNCTION_MARKER(0x8001DF34u, "SLES_008.65");
    if (sound_settings.enabled)
        sound_settings.effects_volume = (uint8)volume;
    return sound_settings.enabled;
}

sint32 music_set_volume(uint32 volume)
{
    FUNCTION_MARKER(0x8001DF58u, "SLES_008.65");
    uint8 level = (uint8)volume / 3u;
    CdlATV mix = {level, 0, level, 0};
    sint32 result = CdMix(&mix);
    ob_native_pump();
    return result;
}

static SpuVolume paused_volumes[24];

sint32 sound_mute_voices(void)
{
    FUNCTION_MARKER(0x8001E108u, "SLES_008.65");
    for (uint32 voice = 0; voice < 24; ++voice)
    {
        SpuVoiceAttr attribute = {0};
        attribute.voice = 1u << voice;
        attribute.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
        SpuGetVoiceAttr(&attribute);
        ob_native_pump();
        paused_volumes[voice] = attribute.volume;
        attribute.volume.left = 0;
        attribute.volume.right = 0;
        sound_channels[voice].left = 0;
        sound_channels[voice].right = 0;
        SpuSetVoiceAttr(&attribute);
        ob_native_pump();
    }
    return 0;
}

uint32 sound_restore_voices(void)
{
    FUNCTION_MARKER(0x8001E1E0u, "SLES_008.65");
    for (uint32 voice = 0; voice < 24; ++voice)
    {
        SpuVoiceAttr attribute = {0};
        attribute.voice = 1u << voice;
        attribute.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
        attribute.volume = paused_volumes[voice];
        sound_channels[voice].left = attribute.volume.left;
        sound_channels[voice].right = attribute.volume.right;
        SpuSetVoiceAttr(&attribute);
        ob_native_pump();
    }
    return 0;
}

SOUND_SAMPLE sound_samples[128];
static uint32 spu_heap_records[129 * 2];

uint32 _SpuInit(uint32 mode);

uint32 sound_init(uint32 mode)
{
    FUNCTION_MARKER(0x8001DBCCu, "SLES_008.65");
    _SpuInit(0);
    ob_native_pump();
    SpuInitMalloc(128, (char *)spu_heap_records);
    ob_native_pump();
    SpuCommonAttr attr = {0};
    attr.mask = 3;
    attr.mvol.left = 16320;
    attr.mvol.right = 16320;
    SpuSetCommonAttr(&attr);
    ob_native_pump();
    SpuSetTransferMode(0);
    ob_native_pump();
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
    FUNCTION_MARKER(0x8001E298u, "SLES_008.65");
    if (!sound_settings.enabled)
        return -1;

    SOUND_SAMPLE sample = {0};
    uint32 index = 0;
    uint32 rate = 0;
    for (uint32 part = 0; part < (secondary ? 2u : 1u); ++part)
    {
        const uint8 *data = part ? secondary : primary;
        uint32 bytes = part ? secondary_bytes : primary_bytes;
        if (!data || bytes < 48u)
            ob_native_missing(0x8001E298u, 48, bytes);
        uint32 size_word, rate_word;
        memcpy(&size_word, data + 12, sizeof(size_word));
        memcpy(&rate_word, data + 16, sizeof(rate_word));
        uint32 size = ob_swap_bytes(size_word);
        uint32 frequency = ob_swap_bytes(rate_word);
        if (!size || size > bytes - 48u)
            ob_native_missing(0x8001E298u, size, bytes - 48u);

        sint32 address = SpuMalloc((sint32)size);
        ob_native_pump();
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
        ob_native_pump();
        SpuWrite(data + 48, size > 0x7EFF0u ? 0x7EFF0u : size);
        ob_native_pump();
        sint32 completed = SpuIsTransferCompleted(1);
        ob_native_pump();
        if (!completed)
            ob_native_missing(0x80062AACu, 1, 0);
    }
    return (sint32)index;
}

sint32 sound_free_sample(uint32 index, uint32 enabled)
{
    FUNCTION_MARKER(0x8001E488u, "SLES_008.65");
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
    FUNCTION_MARKER(0x80020288u, "SLES_008.65");
    for (uint32 index = 0u; index < 24u; ++index)
    {
        uint32 flags = sound_slots[index].flags;
        if ((flags & 1u) == 0u)
            return index;
    }
    return 0xFFFFFFFFu;
}

uint32 sound_find_channel(void)
{
    FUNCTION_MARKER(0x800202E8u, "SLES_008.65");
    for (uint32 index = 0u; index < 24u; ++index)
    {
        uint32 flags = sound_channels[index].flags;
        if ((flags & 1u) == 0u)
            return index;
    }
    for (uint32 index = 0u; index < 24u; ++index)
    {
        uint32 sound = sound_channels[index].slot;
        uint32 flags = sound_slots[sound].flags;
        if ((flags & 2u) == 0u)
            return index;
    }
    return 0xFFFFFFFFu;
}

sint32 sound_shutdown(void)
{
    FUNCTION_MARKER(0x8001DFF0u, "SLES_008.65");
    sint32 result = sound_settings.enabled;
    if (result != 0)
    {
        if (sound_settings.reverb_reserved != 0u)
            reverb_stop();
        SpuSetKey(0, 0xFFFFFFu);
        ob_native_pump();
        /* native SPU has no guest DMA event to detach */
        result = 1;
        ob_native_pump();
        sound_settings.enabled = (uint8)(0u);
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
        ob_native_pump();
        for (uint32 index = 0; index < 24; ++index)
        {
            sound_channels[index].flags = 0;
            sound_channels[index].key_delay = 0;
            sound_slots[index].flags = 0;
            sound_slots[index].primary = -1;
            sound_slots[index].secondary = -1;
        }
        sound_settings.effects_enabled = (uint8)(0);
        result = 0;
    }
    return result;
}

sint32 sound_tick(void)
{
    FUNCTION_MARKER(0x8001e540u, "SLES_008.65");
    if (!sound_settings.enabled)
        return 0;
    uint32 key_mask = 0;
    for (uint32 index = 0; index < 24; ++index)
    {
        SOUND_CHANNEL *channel = &sound_channels[index];
        if (channel->key_delay == 1)
            key_mask |= 1u << index;
        if ((channel->flags & 1u) && !channel->key_delay)
        {
            sint32 status = SpuGetKeyStatus(1u << index);
            ob_native_pump();
            if (status == 0 || status == 3)
            {
                uint32 owner = channel->slot;
                SOUND_SLOT *slot = &sound_slots[owner];
                if (sound_settings.voice_ended && (slot->flags & 2u))
                {
                    sound_settings.voice_ended(owner);
                    ob_native_pump();
                }
                channel->flags = 0;
                if (!(slot->flags & 2u))
                    slot->flags = 0;
                else if (slot->flags & 4u)
                {
                    SOUND_SLOT *linked = &sound_slots[slot->linked_slot];
                    if ((uint32)linked->primary < 24u)
                        sound_channels[linked->primary].flags &= ~4u;
                    if ((uint32)linked->secondary < 24u)
                        sound_channels[linked->secondary].flags &= ~4u;
                }
            }
        }
        if (channel->key_delay && !(channel->flags & 4u))
            --channel->key_delay;
    }
    if (key_mask)
    {
        uint32 result = spu_set_key(1, key_mask);
        ob_native_pump();
        return (sint32)result;
    }
    return 0;
}

uint32 sound_play_once(uint32 sample, uint32 volume, uint32 pan, uint32 separation, uint32 pitch_multiplier, uint32 flags)
{
    FUNCTION_MARKER(0x8001E7B0u, "SLES_008.65");
    uint32 enabled = sound_settings.enabled;
    if (enabled == 0u) return enabled;
    enabled = sound_settings.effects_enabled;
    if (enabled == 0u) return enabled;
    sint32 slot = (sint32)sound_find_slot();
    if (slot == -1) return (uint32)-1;
    XASSERT((uint32)sample < 128u);
    if ((uint32)sample >= 128u) return -1;
    const SOUND_SAMPLE *resource = &sound_samples[(uint32)sample];
    SOUND_SLOT *sound = &sound_slots[slot];
    uint32 frequency = resource->frequency;
    uint32 volume_product = (volume & 255u) * sound_settings.effects_volume;
    sound->flags = 1u;
    sound->pan = (uint8)(pan);
    sound->separation = (uint8)(separation);
    sound->mix_flags = flags;
    sound->frequency = frequency;
    sound->pitch_multiplier = pitch_multiplier;
    /* Original signed multiply-high correction computes unsigned byte volume / 255 */
    sound->volume = (uint8)(volume_product / 255u);
    sint32 voice = (sint32)sound_find_channel();
    if (voice == -1) return (uint32)(8u * (uint32)voice);
    SOUND_CHANNEL *voice_state = &sound_channels[voice];
    sint32 product = (sint32)((uint32)pitch_multiplier * frequency);
    uint32 rounded = (uint32)product + (product < 0 ? 255u : 0u);
    sint32 pitch = (sint32)(rounded << 8) >> 16;
    sound->primary = (sint8)voice;
    voice_state->flags = 1u;
    voice_state->key_delay = 1u;
    voice_state->pitch = pitch;
    voice_state->slot = slot;
    SpuVoiceAttr attribute = {0};
    /* Mask selects only the original pitch and sample address fields */
    attribute.voice = 1u << ((uint32)voice & 31u);
    attribute.mask = SPU_VOICE_PITCH | SPU_VOICE_WDSA;
    attribute.addr = resource->address;
    attribute.pitch = (uint16)pitch;
    SpuSetVoiceAttr(&attribute);
    ob_native_pump();
    uint32 mode = sound_settings.playback_mode;
    uint32 secondary_address = resource->second_address;
    if (mode == 3u && secondary_address != 0u)
    {
        sint32 second = (sint32)sound_find_channel();
        if (second != -1)
        {
            SOUND_CHANNEL *second_state = &sound_channels[second];
            sound->secondary = (sint8)second;
            second_state->flags = 1u;
            second_state->key_delay = 1u;
            second_state->pitch = pitch;
            second_state->slot = slot;
            attribute.voice = 1u << ((uint32)second & 31u);
            attribute.mask = SPU_VOICE_PITCH | SPU_VOICE_WDSA;
            attribute.addr = secondary_address;
            attribute.pitch = (uint16)pitch;
            SpuSetVoiceAttr(&attribute);
            ob_native_pump();
        }
    }
    else if (mode == 4u && (flags & 4u) != 0u)
    {
        voice_state->key_delay = 2u;
        sint32 second = (sint32)sound_find_channel();
        if (second != -1)
        {
            SOUND_CHANNEL *second_state = &sound_channels[second];
            sound->secondary = (sint8)second;
            second_state->flags = 1u;
            second_state->key_delay = 1u;
            second_state->pitch = pitch;
            second_state->slot = slot;
            attribute.voice = 1u << ((uint32)second & 31u);
            attribute.mask = SPU_VOICE_PITCH | SPU_VOICE_WDSA;
            attribute.addr = resource->address;
            attribute.pitch = (uint16)pitch;
            SpuSetVoiceAttr(&attribute);
            ob_native_pump();
        }
    }
    else
        sound->secondary = -1;
    uint32 result = sound_update_mix(slot);
    ob_native_pump();
    return result;
}

sint32 sound_play_tracked(sint32 sample, uint32 volume, sint32 pan, sint32 separation, sint32 pitch_multiplier, sint32 flags)
{
    FUNCTION_MARKER(0x8001EBBCu, "SLES_008.65");
    uint32 enabled = sound_settings.enabled;
    if (enabled == 0u) return enabled;
    enabled = sound_settings.effects_enabled;
    if (enabled == 0u) return enabled;
    sint32 slot = (sint32)sound_find_slot();
    if (slot == -1) return (uint32)-1;
    XASSERT((uint32)sample < 128u);
    if ((uint32)sample >= 128u) return -1;
    const SOUND_SAMPLE *resource = &sound_samples[(uint32)sample];
    SOUND_SLOT *sound = &sound_slots[slot];
    uint32 frequency = resource->frequency;
    uint32 volume_product = (volume & 255u) * sound_settings.effects_volume;
    sound->flags = 3u;
    sound->pan = (uint8)(pan);
    sound->separation = (uint8)(separation);
    sound->mix_flags = flags;
    sound->frequency = frequency;
    sound->pitch_multiplier = pitch_multiplier;
    /* Original signed multiply-high correction computes unsigned byte volume / 255 */
    sound->volume = (uint8)(volume_product / 255u);
    sint32 voice = (sint32)sound_find_channel();
    if (voice == -1) return -1;
    SOUND_CHANNEL *voice_state = &sound_channels[voice];
    sint32 product = (sint32)((uint32)pitch_multiplier * frequency);
    uint32 rounded = (uint32)product + (product < 0 ? 255u : 0u);
    sint32 pitch = (sint32)(rounded << 8) >> 16;
    sound->primary = (sint8)voice;
    voice_state->flags = 1u;
    voice_state->key_delay = 1u;
    voice_state->pitch = pitch;
    voice_state->slot = slot;
    SpuVoiceAttr attribute = {0};
    /* Mask selects only the original pitch and sample address fields */
    attribute.voice = 1u << ((uint32)voice & 31u);
    attribute.mask = SPU_VOICE_PITCH | SPU_VOICE_WDSA;
    attribute.addr = resource->address;
    attribute.pitch = (uint16)pitch;
    SpuSetVoiceAttr(&attribute);
    ob_native_pump();
    uint32 mode = sound_settings.playback_mode;
    uint32 secondary_address = resource->second_address;
    if (mode == 3u && secondary_address != 0u)
    {
        sint32 second = (sint32)sound_find_channel();
        if (second != -1)
        {
            SOUND_CHANNEL *second_state = &sound_channels[second];
            sound->secondary = (sint8)second;
            second_state->flags = 1u;
            second_state->key_delay = 1u;
            second_state->pitch = pitch;
            second_state->slot = slot;
            attribute.voice = 1u << ((uint32)second & 31u);
            attribute.mask = SPU_VOICE_PITCH | SPU_VOICE_WDSA;
            attribute.addr = secondary_address;
            attribute.pitch = (uint16)pitch;
            SpuSetVoiceAttr(&attribute);
            ob_native_pump();
        }
    }
    else if (mode == 4u && (flags & 4u) != 0u)
    {
        voice_state->key_delay = 2u;
        sint32 second = (sint32)sound_find_channel();
        if (second != -1)
        {
            SOUND_CHANNEL *second_state = &sound_channels[second];
            sound->secondary = (sint8)second;
            second_state->flags = 1u;
            second_state->key_delay = 1u;
            second_state->pitch = pitch;
            second_state->slot = slot;
            attribute.voice = 1u << ((uint32)second & 31u);
            attribute.mask = SPU_VOICE_PITCH | SPU_VOICE_WDSA;
            attribute.addr = resource->address;
            attribute.pitch = (uint16)pitch;
            SpuSetVoiceAttr(&attribute);
            ob_native_pump();
        }
    }
    else
        sound->secondary = -1;
    sound_update_mix(slot);
    ob_native_pump();
    return slot;
}

uint32 sound_play_linked(uint32 parent, uint32 sample, uint32 volume, uint32 pan,
    uint32 mode, uint32 pitch_multiplier, uint32 flags, uint32 enabled)
{
    FUNCTION_MARKER(0x8001EFEC, "SLES_008.65");
    if (!enabled)
        return enabled;
    uint32 disabled = sound_settings.effects_enabled;
    if (disabled)
        return disabled;
    XASSERT(parent < 24u);
    if (parent >= 24u) return UINT32_MAX;
    uint32 slot = sound_find_slot();
    if (slot == UINT32_MAX)
        return UINT32_MAX;
    uint32 volume_product = (volume & 255) * sound_settings.effects_volume;
    XASSERT(sample < 128u);
    if (sample >= 128u) return -1;
    const SOUND_SAMPLE *resource = &sound_samples[sample];
    SOUND_SLOT *sound = &sound_slots[slot];
    uint32 frequency = resource->frequency;
    sound->flags = 3;
    sound->pan = (uint8)(pan);
    sound->separation = (uint8)(mode);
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
    uint32 rounded = product + ((sint32)product < 0 ? 255u : 0u);
    sint32 pitch = (sint32)(rounded << 8) >> 16;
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
    else if (sound_settings.playback_mode == 4 && (flags & 4))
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
            rounded = product + ((sint32)product < 0 ? 255u : 0u);
            sint32 second_pitch = (sint32)(rounded << 8) >> 16;
            second_state->pitch = second_pitch;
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

static uint32 sound_stop_channels(uint32 voice, uint32 mask)
{
    FUNCTION_MARKER(0x8001F454u, "SLES_008.65");
    uint32 enabled = sound_settings.enabled;
    if (enabled == 0u) return enabled;
    if (voice == UINT32_MAX) return UINT32_MAX;
    if (voice >= 24u) return voice * 8u;
    SOUND_SLOT *slot = &sound_slots[voice];
    uint32 active = slot->flags & 2u;
    if (active == 0u) return active;
    sint32 first = slot->primary;
    if ((uint32)first < 24u && sound_channels[first].slot == voice)
    {
        mask = 1u << ((uint32)first & 31u);
        sound_channels[first].flags = 0;
    }
    sint32 second = slot->secondary;
    if (second >= 0)
    {
        if ((uint32)second < 24u && sound_channels[second].slot == voice)
        {
            mask |= 1u << ((uint32)second & 31u);
            sound_channels[second].flags = 0;
        }
    }
    SpuSetKey(0, mask);
    ob_native_pump();
    slot->flags = 0;
    return voice * 28u;
}

uint32 sound_stop(uint32 voice)
{
    /* A one-argument native call has no additional channels to stop */
    return sound_stop_channels(voice, 0);
}

uint32 sound_stop_with_mask(uint32 voice, uint32 mask)
{
    return sound_stop_channels(voice, mask);
}

sint32 sound_set_pan(uint32 index, sint32 pan)
{
    FUNCTION_MARKER(0x8001F56Cu, "SLES_008.65");
    sint32 result = sound_settings.enabled;
    if (result != 0)
    {
        result = index < 24u;
        if (index != 0xFFFFFFFFu)
        {
            result = (sint32)(8u * index);
            if (index < 24u)
            {
                SOUND_SLOT *slot = &sound_slots[index];
                result = slot->flags & 2u;
                if (result != 0)
                {
                    slot->pan = (uint8)pan;
                    result = (sint32)sound_update_mix(index);
                    ob_native_pump();
                    return result;
                }
            }
        }
    }
    return result;
}

uint32 sound_set_separation(uint32 index, uint32 separation)
{
    FUNCTION_MARKER(0x8001F5DCu, "SLES_008.65");
    uint32 result = sound_settings.enabled;
    if (result != 0u)
    {
        result = index < 24u;
        if (index != 0xFFFFFFFFu)
        {
            result = index * 8u;
            if (index < 24u)
            {
                SOUND_SLOT *slot = &sound_slots[index];
                result = slot->flags & 2u;
                if (result != 0u)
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
    FUNCTION_MARKER(0x8001F64Cu, "SLES_008.65");
    uint32 result = sound_settings.enabled;
    if (result != 0u)
    {
        result = index < 24u;
        if (index != 0xFFFFFFFFu)
        {
            result = index * 8u;
            if (index < 24u)
            {
                result = volume & 255u;
                SOUND_SLOT *slot = &sound_slots[index];
                if ((slot->flags & 2u) != 0u)
                {
                    uint64 scaled = 2155905153ull * result * sound_settings.effects_volume;
                    slot->volume = (uint8)(scaled >> 39);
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
    if (!result) return result;
    if (voice == UINT32_MAX) return UINT32_MAX;
    if (voice >= 24) return voice * 8;
    SOUND_SLOT *slot = &sound_slots[voice];
    result = slot->flags & 2;
    if (!result) return result;
    sint32 first = slot->primary;
    slot->pitch_multiplier = pitch;
    uint32 base = slot->frequency;
    SpuVoiceAttr attribute = {0};
    if ((uint32)first < 24u && sound_channels[first].slot == voice)
    {
        attribute.voice = 1u << ((uint32)first & 31);
        attribute.mask = SPU_VOICE_PITCH;
        uint32 value = (uint32)((sint32)(pitch * base) / 256) & 65535;
        attribute.pitch = (uint16)value;
        sound_channels[first].pitch = value;
        SpuSetVoiceAttr(&attribute);
        ob_native_pump();
    }
    sint32 second = slot->secondary;
    result = (uint32)second;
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
            ob_native_pump();
            result = 0;
        }
    }
    return result;
}

static sint32 restart_sound_mode(sint32 mode)
{
    FUNCTION_MARKER(0x800118C0u, "SLES_008.65");
    sound_shutdown();
    sound_init((uint32)mode & 255u);
    reverb_init();
    reverb_restore();
    reverb_set_depth(0u);
    ob_enable_audio_processing();
    sound_settings.spatial_separation = mode == 4;
    return 1;
}

static uint32 start_sound_mode(uint32 mode)
{
    FUNCTION_MARKER(0x800117c8u, "SLES_008.65");
    sound_settings.volume_scale = 150;
    sound_init((uint8)mode);
    reverb_init();
    reverb_restore();
    reverb_set_depth(16);
    ob_enable_audio_processing();
    ob_native_pump();
    sound_settings.spatial_separation = mode == 4;
    register_resource_load(RESOURCE_SAMPLE, upload_sound_resource);
    ob_native_pump();
    restart_sound_mode(mode);
    return 3;
}

uint32 start_configured_sound(void)
{
    FUNCTION_MARKER(0x8002439Cu, "SLES_008.65");
    uint32 mode = game_options.audio_mode;
    if (mode == 1u) return start_sound_mode(2u);
    if (mode < 2u) return mode == 0u ? start_sound_mode(1u) : 1u;
    if (mode == 2u) return start_sound_mode(4u);
    return 2u;
}

uint32 update_sound_voices(void)
{
    FUNCTION_MARKER(0x80012184u, "SLES_008.65");
    return sound_tick();
}

sint32 fade_music_volume(uint32 steps)
{
    FUNCTION_MARKER(0x80024D54u, "SLES_008.65");
    uint32 previous = game_options.music_volume;
    uint32 step = steps - 1u;
    /* No known caller consumes the unspecified result on this no-op path */
    if (steps == 1u)
        return 0;
    sint32 result;
    do
    {
        uint32 product = step * game_options.music_volume;
        if (!steps) ob_native_guest_break(0x80024D54, 7);
        uint32 volume = product / steps;
        sint32 difference = (sint32)previous - (sint32)(volume & 255u);
        result = difference < 3;
        if (difference >= 3)
        {
            result = music_set_volume(volume & 255);
            previous = volume & 255u;
        }
        --step;
    } while (step != 0u);
    return result;
}
