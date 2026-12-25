#ifndef SCENE_MATRICES_H
#define SCENE_MATRICES_H

#include "psx.h"
#include "fixed_angles.h"

typedef struct
{
    SHORT_VECTOR vertical, horizontal, inverse_scale;
    sint16 half_width, half_height;
    uint32 base_near_z, base_far_z;
    uint32 near_z, far_z, scaled_far_z, projection_z;
    uint32 horizontal_margin, vertical_margin, depth_margin;
    uint32 object_xy_limit, object_z_limit;
    uint16 right, left, positive_y, negative_y;
    uint16 near_distance, far_distance, projection_distance;
    uint32 grid_tests, nesting;
    uint16 plane_index, next_plane, vertex_count;
} SCENE_CLIP;

typedef uint32 (*CLIP_INTERSECTION)(uint32 edge, uint32 point);

typedef struct
{
    uint32 mask;
    CLIP_INTERSECTION intersect;
} CLIP_OPERATION;

typedef struct
{
    uint16 object_count, view_count;
    CLIP_OPERATION operations[24 + 6];
} CLIP_QUEUE;

typedef struct
{
    uint16 vertex_count, edge_count, polygon_count, stream_count;
    uint16 indexed_attributes;
    uint16 object_flags, set_flags, keep_flags;
} MESH_STATE;

typedef struct
{
    MESH_STATE mesh;
    uint32 scratch_remaining;
    uint16 right, left, positive_y, negative_y;
    uint16 near_distance, far_distance, projection_distance;
    MATRIX lighting;
    CLIP_QUEUE queue;
} SAVED_RENDER_STATE;

typedef struct
{
    uint32 x, y, z;
} SCENE_VECTOR;

typedef SCENE_VECTOR SCENE_POSITION;
typedef SCENE_VECTOR SCENE_VELOCITY;

SCENE_VECTOR transform_vector_q14(SCENE_VECTOR vector, uint32 matrix);
SCENE_VECTOR inverse_transform_vector_q14(SCENE_VECTOR vector, uint32 matrix);
SCENE_POSITION advance_node_position(uint32 node, uint32 time);
uint32 set_node_position(uint32 node, SCENE_POSITION position, uint32 time);
SCENE_POSITION node_world_position(uint32 node, uint32 time);
uint32 update_node_position(uint32 node, uint32 time);
SCENE_VELOCITY rotate_velocity_y(SCENE_VELOCITY velocity, uint32 angle);
SCENE_VELOCITY node_velocity(uint32 node);
uint32 update_velocity_flags(uint32 node);
uint32 set_node_velocity(uint32 node, SCENE_VELOCITY velocity);

uint32 update_geometry_dimensions(void);
sint32 update_clip_normals(void);
uint32 update_inverse_scale(uint32 matrix);

typedef struct
{
    uint16 yaw, pitch, roll;
} ROTATION_ANGLES;

uint32 build_rotation_matrix(uint32 matrix, ROTATION_ANGLES angles);
uint32 rotate_short_vector(SHORT_VECTOR vector, ROTATION_ANGLES angles, SHORT_VECTOR *out);
ROTATION_ANGLES extract_rotation_angles(uint32 matrix, uint32 cache);
ROTATION_ANGLES geometry_angles(uint32 matrix);
uint32 set_geometry_angles(uint32 matrix, ROTATION_ANGLES angles);
uint32 set_geometry_rotation(uint32 matrix, ROTATION_ANGLES angles);

extern SCENE_POSITION view_position;
sint32 set_scene_view(SCENE_POSITION position, uint32 rotation, uint32 time);
uint32 set_geometry_translation(uint32 geometry, SCENE_POSITION position);

extern uint32 grid_follows_camera, grid_sample_time, view_sample_time;
extern MESH_STATE mesh_state;
extern uint32 geometry_scratch_remaining;
extern uint16 active_polygon_flags;
extern CLIP_QUEUE clip_queue;
extern SCENE_CLIP scene_clip;
extern MATRIX view_rotation;
extern MATRIX scaled_view_rotation;
extern MATRIX light_directions;
extern MATRIX model_lighting;
extern uint32 scene_light_count;

sint32 scene_prepare_view(void);
sint32 scene_reset_lights(uint32 red, uint32 green, uint32 blue);
extern sint16 menu_light[3], menu_fill_light[3];
extern const sint16 loading_light[3];
uint32 scene_add_light(const sint16 direction[3], uint32 intensity, uint32 kind, uint32 red, uint32 green, uint32 blue);
uint32 render_save_state(SAVED_RENDER_STATE *parent);
void render_restore_state(uint32 saved, SAVED_RENDER_STATE *parent);

#endif
