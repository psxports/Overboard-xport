#ifndef FIXED_ANGLES_H
#define FIXED_ANGLES_H

#include "xport.h"

/* one turn plus a quarter turn for cosine, including the rounded endpoint */
enum
{
    ANGLE_QUARTER_SAMPLES = 1024
};

extern const sint16 angle_sine_q14[5121];

typedef struct
{
    sint16 x, y, z;
} SHORT_VECTOR;

sint32 normalize_polar_q14(SHORT_VECTOR vector, SHORT_VECTOR *output);
sint32 dot_product_q14(SHORT_VECTOR first, SHORT_VECTOR second, sint16 *output);
sint32 normalized_dot_q14(SHORT_VECTOR first, SHORT_VECTOR second, sint16 *output);

typedef struct
{
    uint16 angle;
    uint32 distance;
} POLAR_VECTOR;

POLAR_VECTOR vector_polar(sint32 x, sint32 y);
uint32 angle_atan2(uint32 x, uint32 y);
sint32 angle_acos(uint32 cosine_q14);

uint32 estimate_sqrt(uint32 value);
uint32 refined_sqrt(uint32 value);
uint32 vector_length(SHORT_VECTOR v);
uint32 estimate_vector_length(SHORT_VECTOR v);
uint32 wrapped_vector_length(uint32 x, uint32 y, uint32 z);
uint32 wide_vector_length(uint32 x, uint32 y, uint32 z);
uint32 vector_direction_q14(uint32 x, uint32 y, uint32 z, SHORT_VECTOR *out);
uint32 normalized_vector_copy(SHORT_VECTOR source, SHORT_VECTOR *out);
sint32 heading_from_forward(SHORT_VECTOR forward);
uint32 rebuild_axis_x(SHORT_VECTOR rows[3]);
uint32 rebuild_axis_y(SHORT_VECTOR rows[3]);
uint32 rebuild_axis_z(SHORT_VECTOR rows[3]);
uint32 normalize_forward_basis(SHORT_VECTOR rows[3]);
sint32 short_dot_q14(SHORT_VECTOR a, SHORT_VECTOR b);

#endif
