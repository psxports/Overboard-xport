#ifndef SCENE_MATRICES_H
#define SCENE_MATRICES_H

#include "psx.h"
#include "fixed_angles.h"
#include "heap_blocks.h"
#include "xport.h"

typedef struct
{
    const uint8 *data;
    uint32 remaining;
} SCENE_TREE_CURSOR;

typedef struct
{
    uint32 identifier, children;
    uint16 reserved;
    sint16 basis[3][3];
    uint32 x, y, z;
} NODE_FILE_RECORD;

typedef struct
{
    uint32 identifier, children, node_id, model, attachment;
} SHAPE_FILE_RECORD;

typedef char CHECK_NODE_RECORD[(sizeof(NODE_FILE_RECORD) == 40) ? 1 : -1];
typedef char CHECK_SHAPE_RECORD[(sizeof(SHAPE_FILE_RECORD) == 20) ? 1 : -1];

typedef struct
{
    SHORT_VECTOR vertical, horizontal, inverse_scale;
    sint16 half_width, half_height;
    uint32 view_width, view_height, focal_length;
    uint16 scaled_focal_length, center_x, center_y;
    uint32 screen_left, screen_top, screen_right, screen_bottom;
    uint32 base_near_z, base_far_z;
    uint32 near_z, far_z, scaled_far_z, projection_z;
    uint32 horizontal_margin, vertical_margin, depth_margin;
    uint32 object_xy_limit, object_z_limit;
    uint16 right, left, positive_y, negative_y;
    uint16 near_distance, far_distance, projection_distance;
    uint32 grid_tests, nesting;
    uint16 plane_index, next_plane, vertex_count;
} SCENE_CLIP;

typedef struct
{
    uint32 u, v;
    SVECTOR color;
} MESH_ATTRIBUTE;

typedef struct
{
    uint32 xy, mask;
    sint16 camera[3];
    uint16 status;
    uint8 needs_projection;
    float local[3];
} CLIP_POINT;

extern CLIP_POINT grid_bounds[3][8];
uint32 classify_view_points(CLIP_POINT *vertices, uint32 count);
uint32 reserve_clipped_geometry(uint32 callbacks, uint32 attributes, uint32 attribute_count);

typedef struct MESH_EDGE
{
    struct MESH_EDGE *next;
    CLIP_POINT *first, *second;
    MESH_ATTRIBUTE *start, *end;
    uint32 both, either, pending;
    sint16 numerator, denominator;
    uint16 direction, changed;
} MESH_EDGE;

typedef uint32 (*CLIP_INTERSECTION)(MESH_EDGE *edge, CLIP_POINT *point);

typedef struct
{
    uint32 mask;
    CLIP_INTERSECTION intersect;
} CLIP_OPERATION;

typedef struct
{
    sint32 distance;
    uint32 xy;
    uint16 z;
    uint8 inverse;
} OBJECT_PLANE;

uint32 object_plane_projection(const OBJECT_PLANE *plane, const CLIP_POINT *vertex);
void shift_object_planes(uint32 shift);

typedef struct
{
    OBJECT_PLANE planes[24];
    uint16 object_count, view_count;
    CLIP_OPERATION operations[24 + 6];
} CLIP_QUEUE;

typedef struct
{
    uint16 vertex_count, edge_count, polygon_count, stream_count;
    uint16 indexed_attributes;
    uint16 object_flags, set_flags, keep_flags;
} MESH_STATE;

enum
{
    MESH_VERTEX_CAPACITY = 399,
    MESH_STREAM_CAPACITY = 343,
    MESH_ORDER_CAPACITY = 343 + 3 * 5
};

typedef struct
{
    SVECTOR vertices[MESH_VERTEX_CAPACITY];
    CLIP_POINT points[MESH_VERTEX_CAPACITY];
    uint32 xy[MESH_VERTEX_CAPACITY];
    uint8 visible[MESH_STREAM_CAPACITY];
    uint16 order[MESH_ORDER_CAPACITY];
} MESH_SEQUENCE;

typedef struct
{
    uint16 callbacks, flags, mode, edge_flags;
    uint16 scale, vertices, edges, polygons, planes, normals, max_corners, radius;
    uint32 color, reserved;
    uint32 vertex_offset, edge_offset, face_offset, plane_offset, normal_offset, table_offset, tree_offset;
    sint16 minimum[3], maximum[3];
    uint32 lod, distance;
} MODEL_HEADER;

typedef struct
{
    SVECTOR normal;
    sint32 distance;
} MODEL_PLANE;

typedef struct
{
    uint32 color, page;
    uint16 uv[4], weights[4], normals[4];
    PSX_RECT window;
} FACE_MATERIAL;

typedef struct
{
    uint16 flags, count;
    uint16 edges[4], vertices[4];
    FACE_MATERIAL material;
} MESH_FACE;

typedef struct MODEL_BRANCH
{
    struct MODEL_BRANCH *left, *right;
    const uint16 *leaf;
    uint16 index, argument;
    uint8 callback;
} MODEL_BRANCH;

typedef struct MODEL_RESOURCE
{
    MODEL_HEADER header;
    uint8 perimeter[8];
    const SVECTOR *vertices;
    const uint16 (*edges)[2];
    MODEL_BRANCH *tree;
    MODEL_PLANE *planes;
    SVECTOR *normals;
    uint32 branch_count;
    MESH_FACE *faces;
    uint8 *stream_present;
} MODEL_RESOURCE;

typedef char CHECK_MODEL_HEADER[(sizeof(MODEL_HEADER) == 80) ? 1 : -1];
typedef char CHECK_MODEL_PLANE[(sizeof(MODEL_PLANE) == 12) ? 1 : -1];
MODEL_RESOURCE *decode_geometry(RESOURCE_SLOT *slot);

typedef struct
{
    const MODEL_RESOURCE *descriptor;
    MESH_SEQUENCE sequence;
} MESH_BUFFERS;

extern MESH_BUFFERS mesh_buffers;
void show_mesh_faces(const MODEL_RESOURCE *model);
int load_visible_face(uint32 index, MESH_FACE *face);
uint32 mesh_texture_window(PSX_RECT window);
void load_model_vertices(const MODEL_RESOURCE *model);
void load_gte_vertex(uint32 slot, const SVECTOR *vertex);

typedef struct
{
    MESH_STATE mesh;
    const MODEL_RESOURCE *descriptor;
    MESH_SEQUENCE sequence;
    uint32 scratch_remaining;
    uint32 heap_mark;
    uint16 right, left, positive_y, negative_y;
    uint16 near_distance, far_distance, projection_distance;
    MATRIX lighting, projection;
    CLIP_QUEUE queue;
} SAVED_RENDER_STATE;

typedef union
{
    struct
    {
        uint32 x, y, z;
    };

    uint32 axis[3];
} SCENE_VECTOR;

typedef SCENE_VECTOR SCENE_POSITION;
typedef SCENE_VECTOR SCENE_VELOCITY;

typedef struct SCENE_NODE
{
    struct SCENE_NODE *parent, *child, *next;
    uint32 handle;
    MATRIX local_basis, world_basis;
    SCENE_POSITION local, precise, world, world_precise;
    SCENE_VELOCITY velocity;
    uint32 time, advanced, sampled, flags;
} SCENE_NODE;

typedef enum
{
    SCENE_ACTOR,
    SCENE_GROUP,
    SCENE_TRANSFORM,
    SCENE_GEOMETRY,
    SCENE_COLLISION,
    SCENE_TERRAIN,
    SCENE_GRID_EFFECT,
    SCENE_SKELETON,
    SCENE_PROJECTILE,
    SCENE_PARTICLE
} SCENE_KIND;

typedef struct
{
    MATRIX basis;
    SCENE_POSITION position, origin;
    uint32 flags;
    uint16 scale;
} SHAPE_TRANSFORM;

typedef struct
{
    uint32 parent, child, next;
    uint32 model, attachment, node_id, node, polygon_index;
    uint16 flags, draw_flags, options, scale;
    SCENE_POSITION origin;
    SHAPE_TRANSFORM transform;
    uint32 generation;
    uint32 pickup_start, pickup_scale;
    float pickup_heading, pickup_rate;
    uint32 beacon_time, beacon_phase;
    float beacon_gain;
    uint16 beacon_heading;
} SCENE_SHAPE;

SCENE_SHAPE *scene_shape(uint32 handle);
void reset_shape_transform(SHAPE_TRANSFORM *record);

typedef struct SCENE_OBJECT
{
    struct SCENE_OBJECT *parent, *first, *sibling, *bucket_next;
    struct SCENE_ENTRY *entry;
    SCENE_NODE *motion;
    SCENE_SHAPE *geometry;
    uint32 handle, identifier, collision_index;
    SCENE_KIND kind;
} SCENE_OBJECT;

SCENE_OBJECT *scene_object(uint32 handle);
uint32 scene_parent(uint32 handle);
SCENE_OBJECT *create_scene_record(uint32 handle, uint32 identifier);
void free_scene_record(SCENE_OBJECT *record);
void reset_scene_objects(uint32 keep);
void link_scene_object(SCENE_OBJECT *parent, SCENE_OBJECT *child);
void detach_scene_object(SCENE_OBJECT *child);
void clear_scene_record(SCENE_OBJECT *record);
uint32 match_scene_part(SCENE_OBJECT *object, uint32 identifier);
uint32 first_scene_child(uint32 parent, SCENE_KIND kind);
uint32 find_typed_part(uint32 parent, SCENE_KIND kind, uint32 identifier);
uint32 find_scene_part(uint32 parent, uint32 identifier);
uint32 init_scene_object(uint32 object, uint32 parent, uint32 identifier);
uint32 unlink_scene_object(uint32 object);
void resolve_shape_links(uint32 root);
uint32 next_owned_shape(uint32 root, uint32 object);
SCENE_OBJECT *allocate_scene_record(uint32 handle);

SCENE_NODE *register_scene_node(uint32 handle);
SCENE_NODE *scene_node(uint32 handle);
void unregister_scene_node(uint32 handle);
SCENE_POSITION *world_position_ref(SCENE_NODE *node, uint32 time);
SCENE_POSITION *local_position_ref(SCENE_NODE *node, uint32 time);
uint32 advance_node_motion(SCENE_NODE *node, uint32 time, uint32 incoming_result);

typedef struct
{
    SCENE_POSITION position;
    VECTOR rotated;
    uint32 shift;
} MODEL_VIEW;

MODEL_VIEW model_view_position(SCENE_POSITION point);
XY project_world_point(SCENE_POSITION point);

SCENE_VECTOR inverse_transform_vector_q14(SCENE_VECTOR vector, const MATRIX *matrix);
SCENE_POSITION advance_node_position(uint32 node, uint32 time);
uint32 set_node_position(uint32 node, SCENE_POSITION position, uint32 time);
MATRIX roll_basis(uint16 angle);
void append_x_rotation(MATRIX *basis, uint16 angle);
void append_y_rotation(MATRIX *basis, uint16 angle);
void append_z_rotation(MATRIX *basis, uint16 angle);
uint32 create_node_tree(uint32 owner, RESOURCE_SLOT *slot, uint32 time);
uint32 create_default_node(uint32 owner, uint32 time);
uint32 init_node_tree(uint32 node, uint32 owner, SCENE_TREE_CURSOR *cursor, uint32 time);
MATRIX compose_basis(const MATRIX *local, const MATRIX *parent);
void update_node_basis(SCENE_NODE *node);
MATRIX node_local_basis(uint32 node);
MATRIX node_world_basis(SCENE_NODE *node);
void store_node_basis(uint32 node, const MATRIX *basis);
sint32 set_node_basis(uint32 node, const MATRIX *basis);
SCENE_POSITION node_world_position(uint32 node, uint32 time);
uint32 update_node_position(SCENE_NODE *node, uint32 time);
SCENE_VELOCITY rotate_velocity_y(SCENE_VELOCITY velocity, uint32 angle);
SCENE_VELOCITY node_velocity(uint32 node);
uint32 update_velocity_flags(uint32 node);
SCENE_VELOCITY scale_direction_q14(SHORT_VECTOR direction, uint32 scale);
void store_node_velocity(uint32 node, SCENE_VELOCITY velocity);
uint32 set_node_velocity(uint32 node, SCENE_VELOCITY velocity);

uint32 update_geometry_dimensions(void);
sint32 update_clip_normals(void);
uint32 update_inverse_scale(SHORT_VECTOR scale);

typedef struct
{
    uint16 yaw, pitch, roll;
} ROTATION_ANGLES;

uint32 rotate_short_vector(SHORT_VECTOR vector, ROTATION_ANGLES angles, SHORT_VECTOR *out);

typedef struct
{
    MATRIX basis;
    SCENE_POSITION position;
    uint32 flags;
} SCENE_CAMERA;

extern SCENE_CAMERA scene_camera;
ROTATION_ANGLES view_angles(void);
uint32 transpose_basis(MATRIX *basis);
uint32 transpose_view(void);
MATRIX compose_geometry(const MATRIX *model, uint32 flags);
uint16 clamp_model_scale(uint32 scale);
MATRIX project_model_transform(MATRIX *basis, SCENE_POSITION translation);
extern const MATRIX identity_q14;

typedef enum
{
    ROTATE_X,
    ROTATE_Y,
    ROTATE_Z
} ROTATION_AXIS;

MATRIX basis_from_direction(SHORT_VECTOR direction);
uint32 rotate_basis(MATRIX *basis, ROTATION_AXIS axis, uint16 angle);
uint32 grid_view_direction(void);
uint32 update_scene_camera(uint32 time);
uint32 set_geometry_basis(SHAPE_TRANSFORM *geometry, const MATRIX *basis);
sint32 set_scene_view(SCENE_POSITION position, const MATRIX *rotation, uint32 time);
uint32 set_geometry_translation(SHAPE_TRANSFORM *geometry, SCENE_POSITION position);

extern uint32 grid_sample_time, view_sample_time;
extern MESH_STATE mesh_state;
extern uint32 geometry_scratch_remaining;
extern uint16 active_polygon_flags;
extern uint32 active_polygon_index, polygon_texture_page;
void mesh_light_color(const SVECTOR *normal, uint32 color);
uint32 mesh_draw_outline(const uint32 xy[4], uint32 color);
uint32 mesh_draw_indexed(const uint32 xy[4], const FACE_MATERIAL *stream, int single_polygon);
uint32 mesh_wire_color(const FACE_MATERIAL *stream);
uint32 mesh_prepare_attributes(const FACE_MATERIAL *stream, MESH_EDGE *first, MESH_EDGE *last, MESH_ATTRIBUTE *attributes);
void mesh_draw_edges(MESH_EDGE *node, uint32 color);

enum
{
    CLIPPED_VERTEX_CAPACITY = 4 + 24 + 6
};

typedef struct
{
    uint32 xy, rgb;
    uint16 uv;
    float local[3];
} PROJECTED_VERTEX;

void mesh_draw_clipped(uint32 pose, const PROJECTED_VERTEX *vertices, MESH_EDGE *first, uint32 color, const FACE_MATERIAL *material);

enum
{
    CLIP_SLOT_COUNT = 24
};

typedef struct
{
    uint32 position[3];
    SHORT_VECTOR normal;
    uint16 inverse;
} MODEL_CLIP_PLANE;

typedef struct
{
    uint16 active, depth, inherited, batch_used, total;
    uint16 free_slots[CLIP_SLOT_COUNT];
    uint8 occupied[CLIP_SLOT_COUNT];
    MODEL_CLIP_PLANE slots[CLIP_SLOT_COUNT];
    MODEL_CLIP_PLANE planes[2 * CLIP_SLOT_COUNT];
} CLIP_SOURCES;

typedef struct
{
    SCENE_POSITION position;
    const MATRIX *rotation;
    void (*draw_effects)(void);
} CELL_MODEL;

sint32 draw_cell_model(const CELL_MODEL *cell, uint32 handle);

typedef struct
{
    uint8 mode;
    uint16 flags, order_slot, plane_count;
    uint32 position[3];
    const MODEL_RESOURCE *model;
    uint32 shape, polygon_index;
    const CELL_MODEL *cell;
    MODEL_CLIP_PLANE planes[CLIP_SLOT_COUNT];
} MODEL_DRAW;

typedef struct MODEL_NODE
{
    uint32 model_id;
    MODEL_DRAW draw;
    sint32 distance;
    struct MODEL_NODE *nearer, *farther;
} MODEL_NODE;

enum
{
    MODEL_QUEUE_CAPACITY = (1 + 51200 / 5600) * (5600 / 56)
};

typedef struct
{
    uint32 remaining, count;
    MODEL_NODE nodes[MODEL_QUEUE_CAPACITY];
    MODEL_NODE *root;
} MODEL_QUEUE;

typedef struct
{
    uint32 shape, handle, polygon_index;
    uint16 flags;
} MODEL_SUBMISSION;

uint32 draw_shape(uint32 shape, uint32 flags, uint32 options);
uint32 submit_shape(uint32 shape, uint32 flags, uint32 options);
void draw_shape_children(uint32 shape, uint32 attachment, uint32 flags);
uint32 model_enqueue(const MODEL_SUBMISSION *submission, uint32 cull, uint32 partial_mode);
uint32 model_draw_immediate(const MODEL_SUBMISSION *submission, uint32 cull, uint32 partial_mode);
uint32 clip_planes_copy(MODEL_CLIP_PLANE *output);
uint32 build_object_planes(const MODEL_DRAW *draw, SCENE_POSITION origin, uint32 scale);
void insert_depth_node(MODEL_NODE *root, MODEL_NODE *inserted);
sint32 model_tree_draw(MODEL_NODE *node);
void draw_model_record(MODEL_DRAW *draw);
uint32 draw_projected_model(const MODEL_DRAW *draw);
sint32 draw_model_variant(const MODEL_DRAW *draw);
sint32 draw_ordered_mesh(const MODEL_RESOURCE *model, const MODEL_DRAW *draw);
sint32 draw_mesh_polygons(const MODEL_DRAW *draw);
uint32 draw_clipped_mesh(const MODEL_RESOURCE *descriptor, const MODEL_DRAW *draw);
uint32 draw_indexed_model(const MODEL_DRAW *draw);
uint32 mesh_draw_view_clipped(const MODEL_RESOURCE *object, const MODEL_DRAW *draw);
uint32 mesh_draw_object_clipped(const MODEL_RESOURCE *object, const MODEL_DRAW *draw);

extern MODEL_QUEUE model_queue;
extern SHORT_VECTOR viewport_scale, terrain_scale;
extern const SHORT_VECTOR *projection_scale;
extern CLIP_SOURCES clip_sources;
extern CLIP_QUEUE clip_queue;
extern SCENE_CLIP scene_clip;
extern MATRIX model_projection, scene_identity;
extern MATRIX terrain_basis, terrain_rotation;
MATRIX scale_view_transform(const MATRIX *source, SCENE_POSITION translation);
MATRIX scaled_view_basis(const MATRIX *source, SHORT_VECTOR factors);
SCENE_VECTOR rotate_translation_q14(SCENE_VECTOR vector, const MATRIX *basis);
sint32 classify_grid_region(SCENE_POSITION center, uint32 level);
extern SCENE_POSITION model_translation;
void mesh_filter_streams(const MODEL_RESOURCE *model, uint32 flags, SHORT_VECTOR eye, uint32 shift);
uint32 projection_fit_translation(MATRIX *matrix);
uint32 model_prepare_projection(const MATRIX *transform);
extern MATRIX view_rotation;
extern MATRIX scaled_view_rotation;
extern MATRIX light_directions;
const MATRIX *scene_light_colors(void);
extern MATRIX model_lighting;
extern uint32 scene_light_count;

sint32 scene_prepare_view(const MATRIX *scaled);
sint32 scene_reset_lights(uint32 red, uint32 green, uint32 blue);
extern sint16 menu_light[3], menu_fill_light[3];
extern const sint16 loading_light[3];
uint32 scene_add_light(const sint16 direction[3], uint32 intensity, uint32 kind, uint32 red, uint32 green, uint32 blue);
uint32 render_save_state(SAVED_RENDER_STATE *parent);
void render_restore_state(uint32 saved, SAVED_RENDER_STATE *parent);

uint32 invalidate_object_position(uint32 object);
uint32 invalidate_object_matrix(uint32 object);
uint32 set_object_time(uint32 object, uint32 time);
uint32 tick_node_rotations(uint32 time);

uint32 unsigned_bit_length(uint32 value);
MATRIX heading_basis(uint16 angle);

#endif
