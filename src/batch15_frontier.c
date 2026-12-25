#include "scene_matrices.h"
#include "session.h"
#include "controls.h"
#include "psx.h"
#include "batch15_frontier.h"
#include "batch5_frontier.h"

uint32 ob_init_scene_geometry(void)
{
    FUNCTION_MARKER(0x80044D50u, "SLES_008.65");
    view_sample_time = 0u;
    view_position = (SCENE_POSITION){0};
    ob_identity_matrix14(0x80084388u);
    return ob_reset_geometry_record(0x80086B70u);
}

uint32 ob_identity_matrix14(uint32 matrix)
{
    FUNCTION_MARKER(0x80029E54u, "SLES_008.65");
    w_u16(matrix, 0x4000u);
    w_u16(matrix + 2u, 0u);
    w_u16(matrix + 4u, 0u);
    w_u16(matrix + 6u, 0u);
    w_u16(matrix + 8u, 0x4000u);
    w_u16(matrix + 10u, 0u);
    w_u16(matrix + 12u, 0u);
    w_u16(matrix + 14u, 0u);
    w_u16(matrix + 16u, 0x4000u);
    return 0x4000u;
}

uint32 ob_copy_vector_words(uint32 source, uint32 destination)
{
    FUNCTION_MARKER(0x80029E30u, "SLES_008.65");
    uint32 result = 0u;
    for (uint32 offset = 0u; offset < 12u; offset += 4u)
    {
        result = r_u32(source + offset);
        w_u32(destination + offset, result);
    }
    return result;
}

uint32 ob_copy_matrix_halfwords(uint32 source, uint32 destination)
{
    FUNCTION_MARKER(0x8002B7FCu, "SLES_008.65");
    uint32 result = 0u;
    for (uint32 offset = 0u; offset < 18u; offset += 2u)
    {
        result = r_u16(source + offset);
        w_u16(destination + offset, result);
    }
    return result;
}

uint32 ob_transpose_matrix(uint32 matrix)
{
    FUNCTION_MARKER(0x8002F560u, "SLES_008.65");
    uint32 first = r_u16(matrix + 2u);
    uint32 second = r_u16(matrix + 4u);
    uint32 third = r_u16(matrix + 6u);
    uint32 fourth = r_u16(matrix + 10u);
    uint32 fifth = r_u16(matrix + 12u);
    uint32 sixth = r_u16(matrix + 14u);
    w_u16(matrix + 6u, first);
    w_u16(matrix + 12u, second);
    w_u16(matrix + 2u, third);
    w_u16(matrix + 14u, fourth);
    w_u16(matrix + 4u, fifth);
    w_u16(matrix + 10u, sixth);
    return first;
}
