#ifndef GAME_CAMERA_H
#define GAME_CAMERA_H

#include "scene_matrices.h"

typedef struct
{
    uint16 pitch;
    uint32 distance, secondary_distance, flags;
} CAMERA_PRESET;

typedef struct
{
    SCENE_POSITION position;
    MATRIX orientation;
    SHORT_VECTOR direction;
    uint32 target_object, heading_object;
    CAMERA_PRESET presets[4];
    uint32 target_x, target_y, target_z;
    uint32 index, flags, distance, height, time, snap;
    uint16 pitch;
    sint16 roll;
} GAME_CAMERA;

extern GAME_CAMERA game_camera;
void reset_camera_presets(void);
void set_camera_target(uint32 object, uint32 camera);
void set_camera_distance_pitch(uint32 distance, uint32 unused, uint32 pitch);
uint32 apply_camera_preset(uint32 index);
uint32 configure_camera_preset(uint32 index, uint32 distance, uint32 angle, uint32 enabled);
uint32 cycle_camera_preset(void);
uint32 cycle_camera_for_mode(uint32 demo);
uint32 update_game_camera(uint32 time);
uint32 update_camera_for_players(uint32 time, uint32 player_count);
uint32 snap_game_camera(void);

#endif
