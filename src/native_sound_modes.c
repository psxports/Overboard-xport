#include "sound.h"
#include "psx.h"
#include "draft_signatures.h"
#include "native_runtime.h"

static const uint8 pan_gain[31] = {
    255, 255, 255, 255, 255, 255, 255, 255, 243, 243, 230, 230, 218, 218, 205, 179,
    167, 155, 143, 131, 119, 107, 95, 83, 71, 60, 48, 35, 23, 12, 0
};

static const uint8 surround_gain[31] = {
    255, 255, 255, 255, 255, 255, 255, 255, 243, 243, 230, 230, 218, 218, 205, 179,
    167, 167, 155, 155, 143, 143, 131, 131, 119, 119, 107, 107, 95, 95, 83
};

/* Only the volume fields selected by mask three are consumed */
static uint32 ob_sound_set_volume(uint32 voice,uint32 left,uint32 right)
{
    SpuVoiceAttr attribute = {0};
    attribute.voice = 1u << (voice & 31u);
    attribute.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
    attribute.volume.left = (sint16)left;
    attribute.volume.right = (sint16)right;
    SpuSetVoiceAttr(&attribute);
    ob_native_pump();
    return 0;
}

uint32 sound_update_mix(uint32 sound_slot)
{
    FUNCTION_MARKER(0x8001FDA4u, "SLES_008.65");
    uint32 mode = sound_settings.playback_mode;
    if (mode == 2u)
        return sound_mix_pan(sound_slot);
    if (mode == 1u || mode == 4u)
    {
        uint32 result = mode == 1u ? sound_mix_mono(sound_slot) : sound_mix_surround(sound_slot);
        ob_native_pump();
        return result;
    }
    return mode >= 3u ? 4u : 1u;
}

uint32 sound_mix_mono(uint32 sound_slot)
{
    FUNCTION_MARKER(0x8001FE3Cu,"SLES_008.65");
    SOUND_SLOT *slot = &sound_slots[sound_slot];
    uint32 voice=slot->primary;
    uint32 volume=slot->volume;
    if (voice < 24u && sound_channels[voice].slot == sound_slot)
    {
        uint32 level=volume<<6;
        sound_channels[voice].left = level;
        sound_channels[voice].right = level;
        return ob_sound_set_volume(voice,level,level);
    }
    return volume;
}

uint32 sound_mix_pan(uint32 index)
{
    FUNCTION_MARKER(0x8001FEDCu, "SLES_008.65");
    SOUND_SLOT *sound = &sound_slots[index];
    uint32 pan = sound->pan;
    XASSERT(pan <= 30u);
    if (pan > 30u) return 0;
    uint32 volume = (uint32)sound->volume << 6;
    sint32 left = (sint32)(volume * pan_gain[pan]) >> 8;
    sint32 right = (sint32)(volume * pan_gain[30 - pan]) >> 8;
    sint32 voice = sound->primary;
    if ((uint32)voice >= 24u) return 0;
    SOUND_CHANNEL *state = &sound_channels[voice];
    uint32 result = state->slot;
    if (result == index)
    {
        SpuVoiceAttr attribute = {0};
        /* Mask selects only the two original volume halfwords */
        attribute.voice = 1u << ((uint32)voice & 31u);
        attribute.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
        attribute.volume.left = (sint16)left;
        attribute.volume.right = (sint16)right;
        state->left = left;
        state->right = right;
        SpuSetVoiceAttr(&attribute);
        ob_native_pump();
        result = 0;
    }
    return result;
}

uint32 sound_mix_surround(uint32 sound_slot)
{
    FUNCTION_MARKER(0x8001FFC0u,"SLES_008.65");
    SOUND_SLOT *slot = &sound_slots[sound_slot];
    uint32 volume=slot->volume;
    uint32 flags=slot->mix_flags;
    uint32 pan=slot->pan;
    XASSERT(pan <= 30u);
    if (pan > 30u) return 0;
    uint32 separation=slot->separation;
    uint32 secondary_level=volume<<6,primary_level=secondary_level;
    if(flags&4u)
    {
        if(separation<15u)
            primary_level=(uint32)((sint32)(secondary_level*separation)/15);
        else if(separation>=16u)
            secondary_level=(uint32)((sint32)(secondary_level*(31u-separation))/15);
    }
    uint32 primary_left=(uint32)((sint32)(primary_level*pan_gain[pan])>>8);
    uint32 primary_right=(uint32)((sint32)(primary_level*pan_gain[30 - pan])>>8);
    uint32 secondary_left=(uint32)((sint32)(secondary_level*surround_gain[pan])>>8);
    uint32 secondary_right=(uint32)((sint32)(secondary_level*surround_gain[30 - pan])>>8);
    if((flags&6u)==2u&&sound_settings.playback_mode!=1u)
    {
        primary_left=secondary_left;
        primary_right=0u-secondary_right;
    }
    uint32 voice=slot->primary;
    if (voice < 24u && sound_channels[voice].slot == sound_slot)
    {
        sound_channels[voice].left = primary_left;
        sound_channels[voice].right = primary_right;
        ob_sound_set_volume(voice,primary_left,primary_right);
    }
    uint32 result=flags&4u;
    if(sound_settings.playback_mode==4u&&result)
    {
        voice=slot->secondary;
        if (voice >= 24u) return 0;
        result = sound_channels[voice].slot;
        if(result==sound_slot)
        {
            uint32 right=0u-secondary_right;
            sound_channels[voice].left = secondary_left;
            sound_channels[voice].right = right;
            return ob_sound_set_volume(voice,secondary_left,right);
        }
    }
    return result;
}
