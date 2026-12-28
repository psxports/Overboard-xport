#ifndef ACTORS_H
#define ACTORS_H

#include "actor_slots.h"
#include "heap_blocks.h"
#include "xport.h"
#include "collision_slots.h"
#include "scene_matrices.h"
#include "world_grid.h"
#include "weapons.h"

typedef struct
{
    uint16 speed, acceleration, turn_rate, orbit_rate;
} ACTOR_MOTION;

typedef struct ACTOR_MODEL
{
    const ACTOR_MOTION *motion;
    uint32 resources[4];
    const uint32 *muzzle_ids[2];
    uint16 *angles[2];
    uint8 point_count[2], mass, damping;
} ACTOR_MODEL;

typedef enum
{
    HEADING_NONE,
    HEADING_PLAYER,
    HEADING_DRIVE,
    HEADING_BODY
} HEADING_SOURCE;

typedef struct
{
    SCENE_POSITION position;
    MATRIX basis;
    SCENE_VELOCITY velocity;
    uint32 speed, category, duration, source_type;
    uint32 muzzle, heading_owner;
    HEADING_SOURCE heading_source;
    uint16 pitch, heading, scale, magnitude, kind, secondary;
    uint16 heading_offset, serial;
    uint8 side;
    ACTOR_SLOT *shooter;
} PROJECTILE_LAUNCH;

typedef uint32 (*SCENE_DESTRUCTOR)(uint32 object);

typedef struct EFFECT_FRAMES
{
    const uint32 *handles;
    uint32 count;
} EFFECT_FRAMES;

extern const EFFECT_FRAMES effect_frames_450;
extern const EFFECT_FRAMES effect_frames_1363;
extern const EFFECT_FRAMES effect_frames_607;
extern const EFFECT_FRAMES effect_frames_466;
extern const EFFECT_FRAMES effect_frames_1161;
extern const EFFECT_FRAMES effect_frames_1173;
extern const EFFECT_FRAMES effect_frames_418;
extern const EFFECT_FRAMES effect_frames_442;
extern const EFFECT_FRAMES effect_frames_554;
extern const EFFECT_FRAMES effect_frames_560;
extern const EFFECT_FRAMES effect_frames_42;
extern const EFFECT_FRAMES effect_frames_563;
extern const EFFECT_FRAMES effect_frames_483;
extern const EFFECT_FRAMES effect_frames_1183;
extern const EFFECT_FRAMES effect_frames_1188;
extern const EFFECT_FRAMES effect_frames_489;
extern const EFFECT_FRAMES effect_frames_490;
extern const EFFECT_FRAMES effect_frames_530;
extern const EFFECT_FRAMES effect_frames_538;
extern const EFFECT_FRAMES effect_frames_491;
extern const EFFECT_FRAMES effect_frames_507;
extern const EFFECT_FRAMES effect_frames_525;
extern const EFFECT_FRAMES effect_frames_546;
extern const EFFECT_FRAMES effect_frames_579;
extern const EFFECT_FRAMES effect_frames_593;
extern const EFFECT_FRAMES effect_frames_1207;
extern const EFFECT_FRAMES effect_frames_450_short;
extern const EFFECT_FRAMES effect_frames_451;
extern const EFFECT_FRAMES effect_frames_596;

typedef struct EFFECT_REQUEST
{
    SCENE_POSITION position;
    SCENE_VELOCITY velocity;
    MATRIX basis;
    EFFECT_FRAMES textures;
    uint32 attachment, shape, duration, pause;
    uint32 dx, dy, dz, repeats;
    uint16 x, y, z, initial, final, angle;
    uint8 frame_count, mode, flags, pause_mode;
} EFFECT_REQUEST;

typedef struct SCENE_EFFECT
{
    struct SCENE_EFFECT *next;
    EFFECT_FRAMES textures;
    struct SCENE_ENTRY *display_owner;
    uint32 shape;
    uint8 attached;
    uint32 object, start, lifetime, duration, half_duration;
    uint32 pause, pause_start, pause_end, repeats;
    uint16 x, dx, y, dy, z, dz;
    uint16 initial, final, base, reverse_base, angle;
    uint8 frame_count, frame, mode, direction;
} SCENE_EFFECT;

typedef struct
{
    ACTOR_SLOT *shooter;
    ACTOR_SLOT *excluded;
    uint32 created, expires, projection, effect;
    uint16 kind, subtype, damage, size;
    uint16 excluded_serial, phase, voice, oil_health;
    uint8 airborne;
    uint32 speed, muzzle, heading_owner;
    HEADING_SOURCE heading_source;
    uint16 pitch, heading, heading_offset, serial;
} PROJECTILE;

typedef struct NODE_ROTATION
{
    struct NODE_ROTATION *next;
    struct NODE_ROTATION **owner;
    uint32 node, enabled;
    uint32 rate_x, rate_y, rate_z;
    uint16 x, y, z;
} NODE_ROTATION;

typedef struct
{
    uint32 last_time, action_time;
    uint16 serial, other_serial;
} ACTOR_CONTACT;

typedef struct
{
    uint32 roll, pitch, phase, half_cycle, strength;
} ACTOR_ROCKING;

typedef struct
{
    SCENE_POSITION position;
    uint32 deadline, player_distance, far_range, near_range, orbit_minimum, orbit_outer;
    uint16 player_angle, aim_tolerance, body_aim;
    sint16 in_range, action_delay, repeat_delay;
    uint8 mode, previous_mode, next_mode, depth, history[8];
    uint8 cycles, cycle_limit, shot_limit, shots, terrain_hit;
} ACTOR_AI;

enum
{
    FORMATION_CAPACITY = 4
};

typedef struct
{
    ACTOR_SLOT *slot;
    SCENE_POSITION position;
    uint32 child, radius, frame_time;
    uint16 angle, frame, last_frame;
} FORMATION_MEMBER;

typedef struct
{
    FORMATION_MEMBER members[FORMATION_CAPACITY];
    uint8 count, active, options;
} ACTOR_FORMATION;

typedef struct
{
    uint32 active, phase_time, projectile_time, smoke_time;
} ACTOR_EMITTER;

typedef struct
{
    uint32 sink_deadline, last_sink_step, next_wake;
    uint16 sink_heading;
    sint16 pitch_rate;
    uint8 front_model, diagonal_model, side_model;
} SHIP_BEHAVIOR;

typedef struct
{
    uint8 active, muzzle, reverse, decay;
    uint32 decay_time, phase_end, direction, interval, active_time, pause_time;
} EMPLACEMENT;

typedef struct
{
    uint16 stationary_samples, pickup_count, flags;
    sint16 voice;
    uint32 pickup;
} PICKUP_TRACKER;

typedef struct
{
    uint32 active, deadline;
    uint16 scale, peak;
} SCALE_PULSE;

typedef struct
{
    uint16 serial, health;
    uint8 index;
} ACTOR_CHILD;

typedef struct
{
    uint32 index, sink_deadline, sink_step;
    uint16 sink_angle, sink_rate, treasure;
    uint32 power_remaining, power_deadline;
    uint8 lives_or_wins, transition, power, requested_power;
    uint16 heading, drift, drift_rate, tilt[2], tilt_rate[2];
    uint32 velocity[3], recoil[3], next_wake;
    uint32 surface_actor, overhead_actor, engine_sound, weapon_sound_state;
    uint16 weapon_voice, passage_motion, passage_slot, passage_active, display_health;
    uint8 marked_group;
    uint32 collision_time;
} PLAYER_STATE;

typedef struct
{
    PLAYER_STATE player;
    ACTOR_CHILD children[2];
    uint32 child_parent, child_time, extra_collision;
    uint32 approach_end, approach_start;
    PLAYER_INVENTORY inventory;
    PICKUP_TRACKER tracker;
    SCALE_PULSE pulse;
    uint16 air_attack_delay;
    sint16 scale_step, full_scale;
    EMPLACEMENT emplacement;
    SHIP_BEHAVIOR ship;
    uint32 spawn_owner, peer, offset_child;
    sint16 gate_angle;
    uint16 trigger_angle;
    uint32 rotation_deadline, treasure_phase;
    uint16 pickup_mode;
    uint32 pickup_expiry;
    ACTOR_EMITTER emitter;
    ACTOR_FORMATION formation;
    ACTOR_AI ai;
    ACTOR_ROCKING rocking;
    uint32 type, flags, state, timer;
    uint32 behavior_time;
    uint16 body_heading, aim_angle, behavior_flags, angle_parameter, frame, roll;
    sint16 voice, update_period, mode, turn_delay;
    uint8 action_mode, link_flags, parameter, path_attempts, volume;
    ACTOR_CONTACT contact;
    ACTOR_HEADING heading;
    uint32 attachments[3];
} ACTOR_PARTS;

typedef struct
{
    uint32 pool_charge, expires, next_particle, next_pickup;
    uint32 shapes[2], effects[2];
} ACTOR_FIRE;

typedef struct SCENE_ENTRY
{
    struct SCENE_ENTRY *next;
    uint32 object;
    SCENE_EVENT event;
    uint32 scene_data, last_update;
    uint32 node, shape, collision, terrain;
    SCENE_DESTRUCTOR destroy;
    ACTOR_PLACEMENT initial_placement;
    PROJECTILE projectile;
    GRID_EFFECT grid_effect;
    ACTOR_WEAPON weapon;
    ACTOR_PARTS parts;
    ACTOR_FIRE fire;
    ACTOR_SLOT *slot;
    ACTOR_MODEL *model;
    NODE_ROTATION *rotation, *secondary_rotation;
} SCENE_ENTRY;

typedef uint32 (*CLIP_EVENT)(uint32 object, uint32 time);

typedef struct
{
    uint32 handle;
    CLIP_EVENT start, marker, end;
    uint32 sound;
    uint16 marker_frame;
} ACTOR_CLIP;

extern const ACTOR_CLIP actor_33_clips[5];
extern const ACTOR_CLIP actor_36_clips[9];
extern const ACTOR_CLIP actor_41_clips[14];

typedef struct
{
    uint8 states[32], read, write;
    uint16 current, marker;
} CLIP_QUEUE_STATE;

typedef struct ACTOR_ANIMATION
{
    struct ACTOR_ANIMATION *next;
    const ACTOR_CLIP *clips;
    CLIP_QUEUE_STATE queue;
    uint32 pool_charge, actor, node, skeleton;
    RESOURCE_SLOT *clip_slot;
    const uint32 *translations;
    const uint16 *rotations;
    uint32 start_time;
    uint32 node_charge, bound_count, skeleton_node, root_node;
    uint32 part_nodes[20];
    uint32 last_x, last_z, last_height;
    uint16 frames, part_count;
} ACTOR_ANIMATION;

typedef struct
{
    SCENE_ENTRY *first_object, *last_object;
    ACTOR_ANIMATION *animation_head;
    SCENE_EFFECT *effect_head;
    EFFECT_REQUEST actor_41_effect;
    uint32 offset_child, attack_sequence;
    uint16 attack_particles;
} SCENE_LISTS;

extern SCENE_LISTS scene_lists;
extern uint32 last_light_tick_ms;

typedef struct
{
    uint32 far_range, near_range, action_delay;
    uint16 health, repeat_delay;
} ACTOR_DEFAULTS;

typedef struct
{
    ACTOR_MODEL *model;
    uint32 scene_data;
    sint16 effect_kind, effect_flags, activation_flags, update_period;
    uint32 initial_state, creation_flags;
    EVENT_HANDLER event_handler;
    uint16 part_count;
    uint8 weapon_mode, weapon_index, model_flags;
    const ACTOR_DEFAULTS *defaults;
} ACTOR_DEFINITION;

extern const ACTOR_DEFINITION actor_definitions[];

typedef struct
{
    uint16 parameter;
    uint32 category, secondary_mask, primary_mask;
} COLLISION_PRESET;

extern const COLLISION_PRESET preset_player;
extern const COLLISION_PRESET preset_player_172;
extern const COLLISION_PRESET preset_player_180;
extern const COLLISION_PRESET preset_type_6;
extern const COLLISION_PRESET preset_type_239;
extern const COLLISION_PRESET preset_type_33;
extern const COLLISION_PRESET preset_child_33;
extern const COLLISION_PRESET preset_type_36;
extern const COLLISION_PRESET preset_child_36;
extern const COLLISION_PRESET preset_type_10;
extern const COLLISION_PRESET preset_type_37;
extern const COLLISION_PRESET preset_type_32;
extern const COLLISION_PRESET preset_type_39;
extern const COLLISION_PRESET preset_type_2;
extern const COLLISION_PRESET preset_type_8;
extern const COLLISION_PRESET preset_type_3;
extern const COLLISION_PRESET preset_type_15;
extern const COLLISION_PRESET preset_type_224;
extern const COLLISION_PRESET preset_type_241;
extern const COLLISION_PRESET preset_type_157;
extern const COLLISION_PRESET preset_type_160;
extern const COLLISION_PRESET preset_type_13;
extern const COLLISION_PRESET preset_type_231_wide;
extern const COLLISION_PRESET preset_type_175;
extern const COLLISION_PRESET preset_type_159;
extern const COLLISION_PRESET preset_child_159;
extern const COLLISION_PRESET preset_type_161;
extern const COLLISION_PRESET preset_type_171;
extern const COLLISION_PRESET preset_mode_25;

extern const COLLISION_PRESET *child_collision_preset;
extern uint32 child_246_extents[3];

typedef struct
{
    uint32 shape_resource, sound_resource, behavior;
    COLLISION_SETUP *geometry_template;
} PROJECTILE_SETUP;

typedef struct
{
    sint16 width, height;
} MODEL_EXTENTS;

enum
{
    PICKUP_MODE_COUNT = 26
};

#endif
