#ifndef SOUND_H
#define SOUND_H

#include "xport.h"
#include "heap_blocks.h"

typedef struct
{
    uint32 volume_scale;
    uint8 spatial_separation;
    uint8 enabled;
    uint8 reverb_reserved;
    uint8 reverb_audible;
    void (*voice_ended)(uint32 slot);
    uint8 effects_volume;
    uint8 effects_enabled;
    uint8 reverb_depth;
    uint8 playback_mode;
} SOUND_SETTINGS;

typedef struct
{
    uint32 frequency;
    uint32 flags;
    uint32 mix_flags;
    uint32 pitch_multiplier;
    uint32 linked_slot;
    sint8 primary;
    sint8 secondary;
    uint8 volume;
    uint8 pan;
    uint8 separation;
} SOUND_SLOT;

typedef struct
{
    uint32 flags;
    uint32 key_delay;
    uint32 left;
    uint32 right;
    uint32 pitch;
    uint32 slot;
} SOUND_CHANNEL;

typedef struct
{
    uint32 address;
    uint32 size;
    uint32 second_address;
    uint32 second_size;
    uint32 frequency;
} SOUND_SAMPLE;

extern SOUND_SAMPLE sound_samples[128];
extern SOUND_SLOT sound_slots[24];
extern SOUND_CHANNEL sound_channels[24];
extern SOUND_SETTINGS sound_settings;

uint32 reverb_init(void);
uint32 reverb_stop(void);
sint32 reverb_restore(void);
uint32 reverb_mute(void);
uint32 reverb_set_depth(uint32 depth);
uint32 sound_set_effects_volume(uint32 volume);
sint32 music_set_volume(uint32 volume);

sint32 sound_mute_voices(void);
uint32 sound_restore_voices(void);

uint32 sound_init(uint32 mode);
sint32 sound_load_sample(const uint8 *primary, uint32 primary_bytes, const uint8 *secondary, uint32 secondary_bytes);
sint32 sound_free_sample(uint32 index, uint32 enabled);

uint32 sound_find_slot(void);
uint32 sound_find_channel(void);
sint32 sound_shutdown(void);
uint32 sound_stop_all(void);
sint32 sound_tick(void);
uint32 sound_stop_voice(uint32 voice);
uint32 sound_play_resource(uint32 handle, uint32 level, uint32 pan, uint32 separation, uint32 pitch, uint32 flags, uint32 tracked);
uint32 sound_adjust_pitch(uint32 voice, uint32 pitch);
sint32 sound_adjust_volume(uint32 voice, sint32 multiplier);
uint32 sound_play_at_node(uint32 sound, uint32 volume, uint32 pitch, uint32 node, uint32 time, uint32 flags);
void sound_update_at_node(uint32 voice, uint32 node, uint32 volume, uint32 time);
uint32 sound_play_once(uint32 sample, uint32 volume, uint32 pan, uint32 separation, uint32 pitch_multiplier, uint32 flags);
sint32 sound_play_tracked(sint32 sample, uint32 volume, sint32 pan, sint32 separation, sint32 pitch_multiplier, sint32 flags);
uint32 sound_play_linked(uint32 parent, uint32 sample, uint32 volume, uint32 pan, uint32 mode, uint32 pitch_multiplier, uint32 flags, uint32 enabled);
uint32 sound_stop(uint32 voice);
sint32 sound_set_pan(uint32 index, sint32 pan);
uint32 sound_set_separation(uint32 index, uint32 separation);
uint32 sound_set_volume(uint32 index, uint32 volume);
uint32 sound_set_pitch(uint32 voice, uint32 pitch);
uint32 sound_update_mix(uint32 sound_slot);
uint32 sound_mix_mono(uint32 sound_slot);
uint32 sound_mix_pan(uint32 index);
uint32 sound_mix_surround(uint32 sound_slot);
uint32 start_configured_sound(void);
uint32 update_sound_voices(void);
sint32 fade_music_volume(uint32 steps);

uint32 enable_audio_processing(void);
uint32 apply_sound_mode(uint32 mode);
uint32 set_reverb_depth_byte(uint32 value);
uint32 upload_sound_resource(RESOURCE_SLOT *resource);
uint32 reset_sound_processing(void);

#endif
