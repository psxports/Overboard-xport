#include "terrain_collision.h"
#include "collision_slots.h"
#include "heap_blocks.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "world_grid.h"
#include "game_clock.h"
#include "native_runtime.h"
#include "psx.h"
#include "contact_response.h"

typedef struct
{
    uint32 time, remainder;
} CROSSING;

typedef struct
{
    sint32 begin, end;
} CONTACT_INTERVAL;

typedef struct
{
    uint32 index, cell, span, step, origin, stride, speed;
    CROSSING next, enter, leave, front, back, following, period;
    CONTACT_INTERVAL samples[3];
} SWEEP_AXIS;

typedef struct
{
    uint32 start, x, y, z, radius_x, radius_y, radius_z;
    uint16 velocity_x, velocity_y, velocity_z, mask;
    uint32 inside, limit, restricted, plane_x, plane_y, plane_z, plane_offset, water;
    uint32 plane_time, hit_time, hit_x, hit_y, hit_z, normal, kind, earliest;
    uint32 begin, end, fraction, scale, level, size;
    GRID_CURSOR cursor;
    uint32 current_x, current_y, current_z, current_time, cell_x, cell_z;
    SWEEP_AXIS x_axis, z_axis;
} TERRAIN_SWEEP;

static CROSSING crossing_time(uint32 start, sint32 distance, sint32 speed)
{
    if (!speed)
        return (CROSSING){2147483393u, 0};
    if (speed == -1 && (uint32)distance == 0x80000000)
        xport_mips_break(6);
    return (CROSSING){start + distance / speed, (uint32)(distance % speed)};
}

static CROSSING advance_crossing(CROSSING value, const SWEEP_AXIS *axis)
{
    value.time += axis->period.time;
    value.remainder += axis->period.remainder;
    if ((sint32)value.remainder >= (sint32)axis->speed)
    {
        value.remainder -= axis->speed;
        ++value.time;
    }
    return value;
}

static int enters_first(const SWEEP_AXIS *axis)
{
    return (sint32)axis->enter.time < (sint32)axis->leave.time || axis->enter.time == axis->leave.time && (sint32)axis->enter.remainder < (sint32)axis->leave.remainder;
}

static void init_sweep_axis(SWEEP_AXIS *axis, GRID_CURSOR *cursor, sint32 position, uint32 velocity, sint32 radius, uint32 start, uint32 size, uint32 index)
{
    FUNCTION_MARKER(0x8004FC64, "SLES_008.65");
    if (radius < 10)
        radius = 10;
    else if (radius > (sint32)world_grid.cell_size_q8 / 2)
        radius = (sint32)world_grid.cell_size_q8 / 2;
    if (!size)
        xport_mips_break(7);
    if (size == 0xFFFFFFFF && (uint32)position == 0x80000000)
        xport_mips_break(6);
    uint32 offset = position % (sint32)size;
    axis->cell = position / (sint32)size;
    axis->index = index;
    axis->step = 1;
    axis->speed = velocity;
    if ((sint32)velocity < 0)
    {
        axis->step = 0 - 1u;
        axis->speed = 0 - velocity;
        if (offset)
            offset = size - offset;
        else
            --axis->cell;
    }
    axis->stride = axis->step * size;
    axis->period = axis->speed ? crossing_time(0, (sint32)size, (sint32)axis->speed) : (CROSSING){0, 0};
    uint32 leading = offset + radius;
    axis->span = (sint32)size < (sint32)leading;
    axis->enter = crossing_time(start, (sint32)(size + axis->span * size - leading), (sint32)axis->speed);
    uint32 trailing = offset - radius;
    if ((sint32)trailing < 0)
    {
        axis->leave = crossing_time(start, (sint32)(0 - trailing), (sint32)axis->speed);
        axis->cell -= axis->step;
        step_grid_cell(cursor, index, 0 - axis->step);
        native_pump();
        ++axis->span;
    }
    else
        axis->leave = crossing_time(start, (sint32)(size - trailing), (sint32)axis->speed);
    axis->back = axis->leave;
    axis->front = axis->enter;
    axis->following = advance_crossing(axis->back, axis);
    axis->next = enters_first(axis) ? axis->enter : axis->leave;
    axis->origin = axis->cell * size;
}

static SWEEP_AXIS *select_sweep_axis(TERRAIN_SWEEP *sweep)
{
    FUNCTION_MARKER(0x80050870, "SLES_008.65");
    SWEEP_AXIS *x = &sweep->x_axis;
    SWEEP_AXIS *z = &sweep->z_axis;
    if ((sint32)x->next.time < (sint32)z->next.time || x->next.time == z->next.time && (sint32)(x->next.remainder * z->speed) <= (sint32)(z->next.remainder * x->speed))
        return x;
    return z;
}

static sint32 terrain_contact_divide(sint32 numerator, sint32 divisor)
{
    if (divisor == 0)
        return (sint32)native_missing_value(0x80050B88, "BREAK 7 signed division by zero");
    if (divisor == -1 && (uint32)numerator == 0x80000000)
        return (sint32)native_missing_value(0x80050B88, "BREAK 6 signed division overflow");
    return numerator / divisor;
}

static uint32 moving_intervals(SWEEP_AXIS *axis, uint32 cell_offset, uint32 radius, uint32 begin_time)
{
    FUNCTION_MARKER(0x80050088, "SLES_008.65");
    sint32 front_time;
    sint32 front_remainder;
    sint32 back_time;
    sint32 back_remainder;
    sint32 leading_edge;
    sint32 whole_time;
    sint32 offset_remainder;
    sint32 time_adjustment;
    sint32 adjusted_remainder;
    sint32 step_residue;
    sint32 step_time;
    sint32 step_remainder;
    sint32 first_end_remainder;
    sint32 first_end;
    sint32 middle_begin_remainder;
    sint32 middle_begin;
    sint32 middle_end_remainder;
    sint32 middle_end;
    sint32 last_begin;
    sint32 last_end_remainder;
    sint32 result;
    sint32 last_end;
    front_time = axis->front.time;
    front_remainder = axis->front.remainder;
    back_time = axis->back.time;
    back_remainder = axis->back.remainder;
    if (back_time < front_time)
    {
        back_time += axis->period.time;
        back_remainder += axis->period.remainder;
        if (back_remainder >= ((sint32)axis->speed))
        {
            back_time += 1u;
            back_remainder = (uint32)back_remainder - (uint32)((sint32)axis->speed);
        }
    }
    if (axis->step == (sint32)(0u - 1))
        cell_offset = (sint32)(((sint32)world_grid.cell_size_q8) - cell_offset);
    if (front_time != begin_time)
        cell_offset += ((sint32)(((sint32)(front_time - begin_time)) * axis->speed));
    leading_edge = cell_offset + radius;
    if (((sint32)(0u - ((sint32)axis->speed))) >= leading_edge || leading_edge > 0)
    {
        if ((sint32)axis->speed == 0)
            return native_missing_value(0x80050088, "BREAK 7 signed division by zero");
        if ((sint32)axis->speed == -1 && 0u - leading_edge == 0x80000000)
            return native_missing_value(0x80050088, "BREAK 6 signed division overflow");
        offset_remainder = ((sint32)(0u - leading_edge)) % (sint32)axis->speed;
        whole_time = ((sint32)(0u - leading_edge)) / ((sint32)axis->speed);
        time_adjustment = whole_time;
        adjusted_remainder = ((sint32)(0u - leading_edge)) % ((sint32)axis->speed);
        if (offset_remainder < 0)
        {
            time_adjustment = (uint32)whole_time - (uint32)1;
            adjusted_remainder = (uint32)offset_remainder + (uint32)((sint32)axis->speed);
        }
        front_time = (uint32)front_time + (uint32)time_adjustment;
        front_remainder = adjusted_remainder;
        back_remainder = (uint32)back_remainder + (uint32)adjusted_remainder;
        back_time = (uint32)back_time + (uint32)time_adjustment;
        if (back_remainder >= ((sint32)axis->speed))
        {
            back_time += 1u;
            back_remainder = (uint32)back_remainder - (uint32)((sint32)axis->speed);
        }
    }
    if ((sint32)axis->speed == 0)
        return native_missing_value(0x80050088, "BREAK 7 signed division by zero");
    if ((sint32)axis->speed == -1 && world_grid.third_cell_q8 == 0x80000000)
        return native_missing_value(0x80050088, "BREAK 6 signed division overflow");
    step_residue = ((sint32)world_grid.third_cell_q8) % (sint32)axis->speed;
    step_time = ((sint32)world_grid.third_cell_q8) / ((sint32)axis->speed);
    step_remainder = ((sint32)world_grid.third_cell_q8) % ((sint32)axis->speed);
    if (step_residue < 0)
    {
        step_time = (uint32)(((sint32)world_grid.third_cell_q8) / ((sint32)axis->speed)) - (uint32)1;
        step_remainder = (uint32)step_residue + (uint32)((sint32)axis->speed);
    }
    first_end_remainder = (uint32)back_remainder + (uint32)step_remainder;
    first_end = (uint32)back_time + (uint32)step_time;
    if (first_end_remainder >= ((sint32)axis->speed))
    {
        first_end += 1u;
        first_end_remainder = (uint32)first_end_remainder - (uint32)((sint32)axis->speed);
    }
    if ((sint32)begin_time >= first_end)
    {
        axis->samples[0].begin = 2147483393;
        axis->samples[0].end = 2147483393;
    }
    else
    {
        axis->samples[0].begin = front_time;
        axis->samples[0].end = first_end;
    }
    middle_begin_remainder = (uint32)front_remainder + (uint32)step_remainder;
    middle_begin = (uint32)front_time + (uint32)step_time;
    if (middle_begin_remainder >= ((sint32)axis->speed))
    {
        middle_begin += 1u;
        middle_begin_remainder = (uint32)middle_begin_remainder - (uint32)((sint32)axis->speed);
    }
    middle_end_remainder = (uint32)first_end_remainder + (uint32)step_remainder;
    middle_end = (uint32)first_end + (uint32)step_time;
    if (middle_end_remainder >= ((sint32)axis->speed))
    {
        middle_end += 1u;
        middle_end_remainder = (uint32)middle_end_remainder - (uint32)((sint32)axis->speed);
    }
    if ((sint32)begin_time >= middle_end)
    {
        axis->samples[1].begin = 2147483393;
        axis->samples[1].end = 2147483393;
    }
    else
    {
        axis->samples[1].begin = middle_begin;
        axis->samples[1].end = middle_end;
    }
    last_begin = (uint32)middle_begin + (uint32)step_time;
    if (((sint32)((uint32)middle_begin_remainder + (uint32)step_remainder)) >= ((sint32)axis->speed))
        last_begin += 1u;
    last_end_remainder = (uint32)middle_end_remainder + (uint32)step_remainder;
    result = last_end_remainder < ((sint32)axis->speed);
    last_end = (uint32)middle_end + (uint32)step_time;
    if (last_end_remainder >= ((sint32)axis->speed))
        last_end += 1u;
    axis->samples[2].begin = last_begin;
    axis->samples[2].end = last_end;
    return result;
}

static uint32 stationary_intervals(SWEEP_AXIS *axis, uint32 cell_offset, uint32 radius)
{
    FUNCTION_MARKER(0x800502ac, "SLES_008.65");
    sint32 third_cell;
    uint32 before_interval;
    sint32 result;
    axis->samples[0].end = 2147483393;
    if (((sint32)(0 - radius)) < (sint32)cell_offset && (sint32)cell_offset < ((sint32)(radius + ((sint32)world_grid.third_cell_q8))))
        axis->samples[0].begin = 0;
    else
        axis->samples[0].begin = 2147483393;
    third_cell = world_grid.third_cell_q8;
    before_interval = ((sint32)(((sint32)world_grid.third_cell_q8) - radius)) >= (sint32)cell_offset;
    axis->samples[1].end = 2147483393;
    if (before_interval || (sint32)cell_offset >= ((sint32)(radius + ((sint32)((uint32)2 * (uint32)third_cell)))))
        axis->samples[1].begin = 2147483393;
    else
        axis->samples[1].begin = 0;
    result = ((sint32)(((sint32)((uint32)2 * (uint32)((sint32)world_grid.third_cell_q8))) - radius)) < (sint32)cell_offset;
    before_interval = ((sint32)(((sint32)((uint32)2 * (uint32)((sint32)world_grid.third_cell_q8))) - radius)) >= (sint32)cell_offset;
    axis->samples[2].end = 2147483393;
    if (before_interval || (result = (sint32)cell_offset < ((sint32)(radius + ((sint32)world_grid.cell_size_q8))), ((sint32)cell_offset >= ((sint32)(radius + ((sint32)world_grid.cell_size_q8))))))
        axis->samples[2].begin = 2147483393;
    else
        axis->samples[2].begin = 0;
    return result;
}

static sint32 test_terrain_cell(const MAP_CELL *cell, TERRAIN_SWEEP *sweep)
{
    FUNCTION_MARKER(0x80050b88, "SLES_008.65");
    const MAP_SURFACE *surface;
    sint32 cell_height;
    sint32 above_cell;
    sint32 begin_time;
    sint32 end_time;
    sint32 elapsed;
    sint32 delta_x;
    sint32 delta_y;
    sint32 delta_z;
    sint32 previous_x;
    sint32 previous_z;
    sint32 current_height;
    sint32 end_height;
    sint32 entry_height;
    sint32 vertical_speed;
    sint32 result;
    sint32 surface_time;
    sint32 surface_x;
    sint32 surface_z;
    sint32 descent_speed;
    sint32 water_time;
    sint32 water_hit_time;
    sint32 water_delta_x;
    sint32 water_delta_z;
    sint32 water_origin_z;
    sint32 water_origin_x;
    uint32 sample_index;
    sint32 row_index;
    sint32 event_time;
    sint32 row_begin;
    sint32 row_end;
    sint32 i;
    sint32 column_begin;
    sint32 column_end;
    sint32 sample_height;
    sint32 row_first;
    sint32 sample_speed;
    sint32 crossing_time;
    sint32 adjusted_time;
    sint32 sample_x;
    sint32 sample_z;
    sint32 normal_code;
    sint32 overlap_begin;
    sint32 overlap_end;
    sint32 overlap_speed;
    sint32 overlap_offset;
    sint32 ends_below;
    sint32 contact_delta_x;
    sint32 contact_delta_y;
    sint32 contact_delta_z;
    sint32 contact_base_x;
    sint32 contact_base_z;
    sint32 contact_z;
    sint32 contact_max_x;
    sint32 contact_max_z;
    sint32 height_time;
    sint32 hit_offset;
    sint32 hit_delta_x;
    sint32 hit_delta_z;
    sint32 hit_base_z;
    sint32 hit_base_x;
    sint32 sample_step;
    sint32 world_hit_z;
    sint32 local_x;
    sint32 local_z;
    surface = &map_terrain.surfaces[cell->surface];
    cell_height = (sint32)((cell->elevation & 0xFFFCu) << 16) >> 14;
    cell_height = ((uint32)cell_height + ((uint32)(sint32)surface->maximum << 6)) << 8;
    if ((sint16)sweep->mask)
    {
        if (((uint8)((sint16)sweep->mask) & surface->mask) != 0)
            return 2147483393;
        above_cell = cell_height < (sint32)sweep->y;
        if (!((sint32)sweep->y <= 0))
        {
            if (above_cell)
                return 2147483393;
        }
    }
    begin_time = sweep->begin;
    end_time = sweep->end;
    elapsed = (uint32)begin_time - (uint32)((sint32)sweep->current_time);
    if (begin_time != (sint32)sweep->current_time)
    {
        delta_x = (uint32)((sint16)sweep->velocity_x) * elapsed;
        delta_y = (uint32)((sint16)sweep->velocity_y) * elapsed;
        delta_z = (uint32)((sint16)sweep->velocity_z) * elapsed;
        previous_x = sweep->current_x;
        sweep->current_time = begin_time;
        sweep->current_x = (sint32)((uint32)previous_x + (uint32)delta_x);
        previous_z = sweep->current_z;
        sweep->current_y += delta_y;
        sweep->current_z = (sint32)((uint32)previous_z + (uint32)delta_z);
    }
    local_x = sweep->current_x - sweep->cell_x;
    local_z = sweep->current_z - sweep->cell_z;
    current_height = sweep->current_y;
    if (end_time == 2147483393)
    {
        end_height = 0x1000000;
        if ((sint16)sweep->velocity_y < 0)
            end_height = 0u - 16777216;
    }
    else
    {
        end_height = (uint32)current_height + (uint32)((sint32)((uint32)((sint16)sweep->velocity_y) * ((sint32)((uint32)end_time - (uint32)begin_time))));
    }
    entry_height = sweep->current_y;
    if (end_height < current_height)
        entry_height = end_height;
    if (cell_height < entry_height && (!sweep->water || entry_height > 0 || current_height < 0 && end_height < 0))
        return 2147483393;
    vertical_speed = (sint16)sweep->velocity_y;
    if (vertical_speed <= 0)
    {
        if (vertical_speed < 0)
        {
            descent_speed = 0u - vertical_speed;
            if (current_height > 0)
            {
                water_time = terrain_contact_divide(current_height, descent_speed);
                if ((sint32)((uint32)current_height + (uint32)((sint32)(terrain_contact_divide(current_height, descent_speed) * (uint32)((sint16)sweep->velocity_y)))) < 0)
                    --water_time;
                if (water_time < 0)
                    water_time = 0;
                water_hit_time = (uint32)begin_time + (uint32)water_time;
                if ((sint32)((uint32)begin_time + (uint32)water_time) < (sint32)sweep->hit_time)
                {
                    water_delta_x = (uint32)((sint16)sweep->velocity_x) * water_time;
                    water_delta_z = (uint32)((sint16)sweep->velocity_z) * water_time;
                    sweep->earliest = water_hit_time;
                    sweep->hit_time = water_hit_time;
                    water_origin_z = sweep->current_z;
                    sweep->normal = 2;
                    sweep->kind = 2;
                    water_origin_x = sweep->current_x;
                    sweep->hit_y = 0;
                    sweep->hit_x = (sint32)((uint32)water_origin_x + (uint32)water_delta_x);
                    sweep->hit_z = (sint32)((uint32)water_origin_z + (uint32)water_delta_z);
                }
                if ((surface->mask & 0xE) != 0)
                    return (sint32)sweep->hit_time;
            }
        }
        goto LABEL_36;
    }
    if (sweep->velocity_x)
        goto LABEL_36;
    if (sweep->velocity_z)
        goto LABEL_37;
    if (current_height >= 0)
        return 2147483393;
    if ((sint32)((uint32)begin_time + (uint32)elapsed) >= (sint32)sweep->hit_time)
    {
    LABEL_36:
        if (!sweep->velocity_z)
        {
            stationary_intervals(&sweep->z_axis, local_z, sweep->radius_z);
            goto LABEL_39;
        }

    LABEL_37:
        moving_intervals(&sweep->z_axis, local_z, sweep->radius_z, begin_time);

    LABEL_39:
        if (sweep->velocity_x)
            moving_intervals(&sweep->x_axis, local_x, sweep->radius_x, begin_time);
        else
            stationary_intervals(&sweep->x_axis, local_x, sweep->radius_x);

        const uint8 *order = height_order[cell->elevation & 3];
        sample_index = 0;
        if ((sint32)sweep->x_axis.step < 0)
            sample_index += 2;
        if ((sint32)sweep->z_axis.step < 0)
            sample_index += 6;
        row_index = 0;
        event_time = event_time_ms;
        while (1)
        {
            row_begin = sweep->z_axis.samples[row_index].begin;
            row_end = sweep->z_axis.samples[row_index].end;
            for (i = 0; (i < 3); ++i)
            {
                column_begin = sweep->x_axis.samples[i].begin;
                column_end = sweep->x_axis.samples[i].end;
                sample_height = (sint32)((cell->elevation & 0xFFFCu) << 16) >> 14;
                sample_height = ((uint32)sample_height + ((uint32)(sint32)surface->height[order[sample_index]] << 6)) << 8;
                if (entry_height >= sample_height || row_begin >= column_end || column_begin >= row_end)
                    goto LABEL_95;
                if (column_begin)
                {
                    row_first = row_begin < column_begin;
                }
                else
                {
                    row_first = row_begin < 0;
                    if (!row_begin)
                    {
                        sample_speed = (sint16)sweep->velocity_y;
                        crossing_time = terrain_contact_divide((sint32)((uint32)sample_height - (uint32)current_height), sample_speed);
                        adjusted_time = terrain_contact_divide((sint32)((uint32)sample_height - (uint32)current_height), sample_speed);
                        if ((sint32)sweep->hit_time >= (sint32)((uint32)begin_time + (uint32)crossing_time))
                        {
                            if ((sint32)((uint32)begin_time + (uint32)crossing_time) < event_time)
                                adjusted_time = (uint32)event_time - (uint32)begin_time;
                            sample_x = sweep->current_x;
                            sample_z = sweep->current_z;
                            sweep->earliest = (sint32)((uint32)begin_time + (uint32)adjusted_time);
                            sweep->hit_time = (sint32)((uint32)begin_time + (uint32)adjusted_time);
                            sweep->hit_y = sample_height;
                            sweep->normal = 2;
                            sweep->kind = 0;
                            sweep->hit_x = sample_x;
                            sweep->hit_z = sample_z;
                        }
                        goto LABEL_95;
                    }
                }
                normal_code = 4;
                if (row_first)
                    normal_code = 1;
                overlap_begin = column_begin;
                overlap_end = column_end;
                if (!(column_begin >= row_begin))
                    overlap_begin = row_begin;
                if (row_end < column_end)
                    overlap_end = row_end;
                if (overlap_begin < begin_time)
                    overlap_begin = begin_time;
                overlap_speed = (sint16)sweep->velocity_y;
                overlap_offset = (uint32)overlap_begin - (uint32)begin_time;
                current_height = (uint32)((sint32)sweep->current_y) + (uint32)((sint32)((uint32)overlap_speed * (uint32)((sint32)((uint32)overlap_begin - (uint32)begin_time))));
                ends_below = (sint32)((uint32)((sint32)sweep->current_y) + (uint32)((sint32)((uint32)overlap_speed * (uint32)((sint32)((uint32)overlap_end - (uint32)begin_time))))) < sample_height;
                if (current_height >= sample_height)
                {
                    if (!!ends_below)
                    {
                        height_time = terrain_contact_divide(((sint32)((uint32)current_height - (uint32)sample_height)), overlap_speed);
                        hit_offset = (uint32)overlap_offset - (uint32)height_time;
                        if ((sint32)((uint32)overlap_offset - (uint32)height_time) < 0)
                            hit_offset = 0;
                        if ((sint32)((uint32)begin_time + (uint32)hit_offset) < (sint32)sweep->hit_time)
                        {
                            if ((sint32)((uint32)begin_time + (uint32)hit_offset) < event_time)
                                hit_offset = (uint32)event_time - (uint32)begin_time;
                            hit_delta_x = (uint32)((sint16)sweep->velocity_x) * hit_offset;
                            hit_delta_z = (uint32)((sint16)sweep->velocity_z) * hit_offset;
                            hit_base_z = sweep->current_z;
                            sweep->earliest = (sint32)((uint32)begin_time + (uint32)hit_offset);
                            sweep->hit_time = (sint32)((uint32)begin_time + (uint32)hit_offset);
                            hit_base_x = sweep->current_x;
                            sweep->hit_y = sample_height;
                            sweep->normal = 2;
                            sweep->kind = 0;
                            sweep->hit_x = (sint32)((uint32)hit_base_x + (uint32)hit_delta_x);
                            sweep->hit_z = (sint32)((uint32)hit_base_z + (uint32)hit_delta_z);
                        }
                    }
                }
                else if (overlap_begin < (sint32)sweep->hit_time)
                {
                    if (overlap_begin < event_time)
                        overlap_begin = event_time;
                    contact_delta_x = (uint32)((sint16)sweep->velocity_x) * ((sint32)((uint32)overlap_begin - (uint32)begin_time));
                    contact_delta_y = (uint32)((sint16)sweep->velocity_y) * ((sint32)((uint32)overlap_begin - (uint32)begin_time));
                    contact_delta_z = (uint32)((sint16)sweep->velocity_z) * ((sint32)((uint32)overlap_begin - (uint32)begin_time));
                    contact_base_x = sweep->current_x;
                    sweep->earliest = overlap_begin;
                    sweep->hit_time = overlap_begin;
                    sweep->hit_x = (sint32)((uint32)contact_base_x + (uint32)contact_delta_x);
                    contact_base_z = sweep->current_z;
                    sweep->hit_y = sweep->current_y + contact_delta_y;
                    contact_z = (uint32)contact_base_z + (uint32)contact_delta_z;
                    sweep->hit_z = contact_z;
                    if (normal_code == 1)
                    {
                        if ((sint16)sweep->velocity_x <= 0)
                        {
                            normal_code = 9;
                            contact_max_x = sweep->hit_x + sweep->radius_x;
                        }
                        else
                        {
                            contact_max_x = sweep->hit_x - sweep->radius_x;
                        }
                        sweep->hit_x = contact_max_x;
                    }
                    else
                    {
                        normal_code = 4;
                        if ((sint16)sweep->velocity_z <= 0)
                        {
                            normal_code = 12;
                            contact_max_z = contact_z + sweep->radius_z;
                        }
                        else
                        {
                            contact_max_z = contact_z - sweep->radius_z;
                        }
                        sweep->hit_z = contact_max_z;
                    }
                    sweep->normal = normal_code;
                    sweep->kind = 0;
                }
            LABEL_95:
                sample_step = sweep->x_axis.step;

                sample_index += sample_step;
            }

            ++row_index;
            sample_index += 3 * (sweep->z_axis.step - sample_step);
            if (row_index >= 3)
            {
                if ((sint32)sweep->hit_time != 2147483393 && (sint32)sweep->hit_time == sweep->earliest)
                {
                    if ((sint32)sweep->hit_time < (sint32)event_time_ms)
                        sweep->hit_time = (sint32)event_time_ms;
                    world_hit_z = ((sint32)world_grid.origin_z_q8) - sweep->hit_z;
                    sweep->hit_x -= ((sint32)world_grid.origin_x_q8);
                    sweep->hit_z = world_hit_z;
                }
                return (sint32)sweep->hit_time;
            }
        }
    }
    surface_time = terrain_contact_divide((sint32)(0u - current_height), vertical_speed);
    surface_x = sweep->current_x;
    sweep->normal = 10;
    sweep->hit_time = (sint32)((uint32)begin_time + (uint32)surface_time);
    result = sweep->hit_time;
    surface_z = sweep->current_z;
    sweep->hit_y = 0;
    sweep->kind = 3;
    sweep->hit_x = surface_x;
    sweep->earliest = (sint32)((uint32)begin_time + (uint32)surface_time);
    sweep->hit_z = surface_z;
    return result;
}

static uint32 scan_start_cells(TERRAIN_SWEEP *sweep)
{
    FUNCTION_MARKER(0x80050380, "SLES_008.65");
    sint32 start_time;
    sint32 x_back_time;
    sint32 x_span;
    sint32 z_back_time;
    sint32 z_span;
    sint32 terrain_mask;
    sint32 interval_end;
    sint8 cursor_level;
    start_time = sweep->start;
    sweep->fraction = 0;
    sweep->scale = 1;
    sweep->begin = start_time;
    GRID_CURSOR cursor = sweep->cursor;
    cursor.level = 2;
    x_back_time = sweep->x_axis.back.time;
    x_span = sweep->x_axis.span;
    for (sweep->cell_x = sweep->x_axis.origin; (x_span >= 0); --x_span)
    {
        z_back_time = sweep->z_axis.back.time;
        z_span = sweep->z_axis.span;
        for (sweep->cell_z = sweep->z_axis.origin; (z_span >= 0); --z_span)
        {
            terrain_mask = (sint16)sweep->mask;
            if ((terrain_mask & (sint8)cursor.flags) == 0)
            {
                if (((uint8)terrain_mask & cursor.surface->mask) != 0)
                {
                    cursor_level = 1;
                    if (((uint16)terrain_mask & *cursor.block) == 0)
                        cursor_level = 2;
                    sweep->cursor.level = cursor_level;
                }
                else
                {
                    interval_end = x_back_time;
                    if (z_back_time < x_back_time)
                        interval_end = z_back_time;
                    sweep->end = interval_end;
                    test_terrain_cell(cursor.cell, sweep);
                }
            }
            if (z_span)
            {
                z_back_time = sweep->z_axis.following.time;
                step_grid_cell(&cursor, 1, sweep->z_axis.step);
                sweep->cell_z += sweep->z_axis.stride;
            }
        }

        if (sweep->z_axis.span)
            step_grid_cell(&cursor, 1, 0 - sweep->z_axis.step);
        if (x_span)
        {
            x_back_time = sweep->x_axis.following.time;
            step_grid_cell(&cursor, 0, sweep->x_axis.step);
            sweep->cell_x += sweep->x_axis.stride;
        }
    }

    return 0;
}

static sint32 scan_x_boundary(TERRAIN_SWEEP *sweep)
{
    FUNCTION_MARKER(0x800508D0, "SLES_008.65");
    sint32 last = (sint32)sweep->z_axis.span != 0 ? (sint32)sweep->z_axis.following.time : (sint32)sweep->z_axis.back.time;
    sint32 other_end = sweep->x_axis.following.time;
    sweep->cell_x = sweep->x_axis.origin + sweep->x_axis.stride;
    GRID_CURSOR cursor = sweep->cursor;
    step_grid_cell(&cursor, 0, sweep->x_axis.step);
    uint32 coordinate = sweep->z_axis.origin;
    sint32 current = sweep->z_axis.back.time;
    sint32 result;
    for (;;)
    {
        sweep->cell_z = coordinate;
        sint32 mask = (sint16)sweep->mask;
        result = mask & (sint8)cursor.flags;
        if (result == 0)
        {
            if ((mask & cursor.surface->mask) != 0)
            {
                result = (mask & *cursor.block) != 0 ? 1 : 2;
                sweep->cursor.level = (uint8)result;
            }
            else
            {
                sweep->end = current < other_end ? current : other_end;
                result = test_terrain_cell(cursor.cell, sweep);
            }
        }
        if (current == last)
            break;
        step_grid_cell(&cursor, 1, sweep->z_axis.step);
        current = last;
        coordinate = sweep->cell_z + sweep->z_axis.stride;
    }
    return result;
}

static uint32 scan_z_boundary(TERRAIN_SWEEP *sweep)
{
    FUNCTION_MARKER(0x80050A2C, "SLES_008.65");
    sint32 last = (sint32)sweep->x_axis.span != 0 ? (sint32)sweep->x_axis.following.time : (sint32)sweep->x_axis.back.time;
    sint32 other_end = sweep->z_axis.following.time;
    sweep->cell_z = sweep->z_axis.origin + sweep->z_axis.stride;
    GRID_CURSOR cursor = sweep->cursor;
    step_grid_cell(&cursor, 1, sweep->z_axis.step);
    uint32 coordinate = sweep->x_axis.origin;
    sint32 current = sweep->x_axis.back.time;
    sint32 result;
    for (;;)
    {
        sweep->cell_x = coordinate;
        sint32 mask = (sint16)sweep->mask;
        result = mask & (sint8)cursor.flags;
        if (result == 0)
        {
            if ((mask & cursor.surface->mask) != 0)
            {
                result = (mask & *cursor.block) != 0 ? 1 : 2;
                sweep->cursor.level = (uint8)result;
            }
            else
            {
                sweep->end = current < other_end ? current : other_end;
                result = test_terrain_cell(cursor.cell, sweep);
            }
        }
        if (current == last)
            break;
        step_grid_cell(&cursor, 0, sweep->x_axis.step);
        current = last;
        coordinate = sweep->cell_x + sweep->x_axis.stride;
    }
    return result;
}

static uint32 advance_sweep(TERRAIN_SWEEP *sweep)
{
    FUNCTION_MARKER(0x80050644, "SLES_008.65");
    sint32 time = sweep->start;
    for (;;)
    {
        SWEEP_AXIS *axis = select_sweep_axis(sweep);
        native_pump();
        if (time >= (sint32)sweep->limit)
            return 0;
        time = axis->next.time;
        if ((sint32)sweep->earliest < time)
            return 2147418112;
        if (time == 2147483393)
            return 2147483393;
        if (enters_first(axis))
        {
            ++axis->span;
            if ((sint32)axis->enter.time < (sint32)sweep->hit_time)
            {
                sweep->begin = axis->enter.time;
                sweep->fraction = axis->enter.remainder;
                sweep->scale = axis->speed;
                if (axis == &sweep->x_axis)
                    scan_x_boundary(sweep);
                else
                    scan_z_boundary(sweep);
                native_pump();
            }
            axis->front = advance_crossing(axis->front, axis);
            axis->enter = axis->front;
            axis->next = axis->leave;
        }
        else
        {
            axis->cell += axis->step;
            step_grid_cell(&sweep->cursor, axis->index, axis->step);
            native_pump();
            axis->origin += axis->stride;
            axis->back = axis->following;
            axis->following = advance_crossing(axis->following, axis);
            --axis->span;
            axis->leave = axis->back;
            axis->next = axis->enter;
        }
    }
}

static uint32 trace_terrain(TERRAIN_SWEEP *sweep)
{
    FUNCTION_MARKER(0x80050550, "SLES_008.65");
    sint32 result;
    sint32 x_velocity;
    sint32 start_time;
    sint32 normal_code;
    sint32 start_x;
    sint32 grid_origin_x;
    sint32 start_y;
    sint32 start_z;
    if (!sweep->inside || scan_start_cells(sweep))
    {
        x_velocity = (sint16)sweep->velocity_x;
        start_time = sweep->start;
        sweep->hit_time = sweep->start;
        sweep->earliest = start_time;
        if (x_velocity)
        {
            normal_code = 1;
        }
        else
        {
            x_velocity = (sint16)sweep->velocity_z;
            normal_code = 4;
            if (!sweep->velocity_z)
            {
                x_velocity = (sint16)sweep->velocity_y;
                normal_code = 2;
            }
        }
        if (x_velocity < 0)
            normal_code |= 8u;
        start_x = sweep->x;
        grid_origin_x = world_grid.origin_x_q8;
        start_y = sweep->y;
        start_z = sweep->z;
        sweep->normal = normal_code;
        sweep->kind = 1;
        result = (uint32)((sint32)world_grid.origin_z_q8) - (uint32)start_z;
        sweep->hit_x = (sint32)((uint32)start_x - (uint32)grid_origin_x);
        sweep->hit_y = start_y;
        sweep->hit_z = result;
    }
    else if (sweep->restricted)
    {
        /* the original nullsub preserves this field */
        return sweep->restricted;
    }
    else
    {
        return advance_sweep(sweep);
    }
    return result;
}

static void init_terrain_sweep(TERRAIN_SWEEP *sweep, const uint32 radius[3], const uint32 position[3], SCENE_VELOCITY velocity, sint32 time_limit, sint32 start_time)
{
    FUNCTION_MARKER(0x8004fa0c, "SLES_008.65");
    sint32 grid_origin_x;
    sint32 z_velocity;
    sint32 y_velocity;
    sint16 terrain_mask;
    uint32 result;
    uint32 below_bounds;
    sint32 max_x;
    sint32 start_z;
    sint32 z_radius;
    sint32 max_z;
    sint32 initial_x;
    sint32 initial_y;
    sint32 initial_z;
    sint32 cell_extent;
    grid_origin_x = world_grid.origin_x_q8;
    sweep->start = start_time;
    sweep->x = position[0] + grid_origin_x;
    sweep->y = position[1];
    sweep->z = (sint32)(((sint32)world_grid.origin_z_q8) - position[2]);
    sweep->radius_x = radius[0];
    sweep->radius_y = radius[1];
    sweep->radius_z = radius[2];
    sweep->velocity_x = velocity.x;
    sweep->velocity_y = velocity.y;
    z_velocity = velocity.z;
    sweep->earliest = 2147483393;
    sweep->hit_time = 2147483393;
    sweep->plane_time = 2147483393;
    y_velocity = (sint16)sweep->velocity_y;
    sweep->normal = 0;
    sweep->limit = time_limit;
    sweep->velocity_z = 0 - (uint32)((sint16)z_velocity);
    if (y_velocity)
    {
        sweep->mask = 0;
    }
    else
    {
        terrain_mask = 8;
        if ((sint32)sweep->y >= -640000)
        {
            terrain_mask = 4;
            if ((sint32)sweep->y >= -12800)
            {
                terrain_mask = 1;
                if ((sint32)sweep->y <= 1638399)
                    terrain_mask = 2;
            }
        }
        sweep->mask = terrain_mask;
    }
    result = ((sint32)((uint32)(sint32)sweep->x - (uint32)(sint32)sweep->radius_x));
    below_bounds = (sint32)((uint32)((sint32)sweep->x) - (uint32)((sint32)sweep->radius_x)) < 0;
    max_x = (uint32)(sint32)sweep->x + (uint32)(sint32)sweep->radius_x;
    if (below_bounds || (result = (sint32)world_grid.width_q8 < max_x) != 0 || (start_z = sweep->z, z_radius = sweep->radius_z, result = start_z - z_radius, below_bounds = start_z - z_radius < 0, max_z = start_z + z_radius, below_bounds) || (result = (sint32)world_grid.depth_q8 < max_z) != 0)
    {
        sweep->inside = 0;
    }
    else
    {
        initial_x = sweep->x;
        initial_y = sweep->y;
        initial_z = sweep->z;
        sweep->inside = 0u - 1;
        sweep->current_time = start_time;
        sweep->current_x = initial_x;
        sweep->current_y = initial_y;
        sweep->current_z = initial_z;
        locate_grid_cell_q8(initial_x, initial_z, &sweep->cursor);
        cell_extent = world_grid.cell_size_q8;
        sweep->level = 2;
        sweep->cursor.level = (uint8)2;
        sweep->size = cell_extent;
        init_sweep_axis(&sweep->x_axis, &sweep->cursor, (sint32)sweep->x, velocity.x, (sint32)sweep->radius_x, start_time, sweep->size, 0);
        native_pump();
        init_sweep_axis(&sweep->z_axis, &sweep->cursor, (sint32)sweep->z, 0 - velocity.z, (sint32)sweep->radius_z, start_time, sweep->size, 1);
        native_pump();
    }
}

uint32 sweep_object_terrain(uint32 handle, uint32 time)
{
    FUNCTION_MARKER(0x8004F758, "SLES_008.65");
    TERRAIN_COLLIDER *entry = terrain_collider(handle);
    uint32 node = entry->observer.node;
    TERRAIN_SWEEP sweep;
    update_node_position(scene_node(node), time);
    entry->hit_time = entry->plane_time = entry->refresh_time = 0x7FFFFF01;
    if (entry->flags & 2)
    {
        update_terrain_plane_time(handle, time);
        native_pump();
    }
    if (!(scene_node(node)->flags & 0x10))
    {
        uint32 limit = time + entry->interval;
        entry->refresh_time = limit - 1;
        if ((sint32)entry->plane_time < (sint32)limit)
            limit = entry->plane_time;
        uint32 position[3];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            position[axis] = scene_node(node)->world_precise.axis[axis] + entry->offset[axis];
        }
        init_terrain_sweep(&sweep, entry->radius, position, node_velocity(node), (sint32)limit, (sint32)time);
        sweep.restricted = (entry->flags & 2) ? UINT32_MAX : 0;
        if (sweep.restricted)
        {
            sweep.plane_x = entry->plane[0];
            sweep.plane_y = entry->plane[1];
            sweep.plane_z = entry->plane[2];
            sweep.plane_offset = entry->plane_offset;
        }
        sweep.water = (entry->flags & 4) ? UINT32_MAX : 0;
        trace_terrain(&sweep);
        if ((sint32)sweep.earliest < (sint32)limit)
        {
            if (sweep.hit_time == sweep.earliest)
            {
                entry->hit_time = sweep.hit_time;
                decode_terrain_normal(sweep.normal, entry->normal);
                entry->hit[0] = sweep.hit_x;
                entry->hit[1] = sweep.hit_y;
                entry->hit[2] = sweep.hit_z;
                entry->kind = sweep.kind;
                if (sweep.inside)
                    entry->cursor = sweep.cursor;
                entry->plane_time = 0x7FFFFF01;
            }
            else
            {
                entry->hit_time = 0x7FFFFF01;
                entry->plane_time = sweep.plane_time;
            }
        }
    }
    uint32 result = update_ground_collision_time(handle);
    native_pump();
    return result;
}
