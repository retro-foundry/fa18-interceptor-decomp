/* Slot selection and point preparation of the history renderer ($C0D04C). */
#include "render/history_projection.h"

#include "game/globals.h"
#include "math/fixed_math.h"
#include "render/projection.h"
#include "render/view_transform.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

static int32_t neg_if_negative(int32_t value) {
    return value < 0 ? (int32_t)(0u - (uint32_t)value) : value;
}

int begin_history_projection(HistoryProjectionWork *work) {
    ControlRecord *record;
    int32_t velocity[3], relative[3];
    uint32_t dot;
    int i;

    work->drawn = 0;
    work->active = 0;
    work->previous_radius = -1;
    if (native_game_image.page.c4.vars.script_record != native_game_image.page.c4.vars.history_record) return 0;
    record = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)((int16_t)native_game_image.page.c4.vars.script_record));
    work->record = record;
    work->direction = -1;
    work->remaining = ((int8_t)record->f3D);
    work->slot_index = ((int8_t)native_game_image.page.c4.vars.history_count) >= 6 ? ((int8_t)native_game_image.page.c4.vars.history_next) : 0;
    if (work->remaining <= 0) return 0;
    work->active = 1;
    if (((int8_t)native_game_image.page.c4.vars.history_count) < 6)
        work->remaining = (int8_t)((uint8_t)work->remaining - 1u);

    for (i = 0; i < 3; ++i) {
        velocity[i] = rd_s32(GAME_ADDR(ControlRecord, CONTROL_ADDR(record), f3E) + (gaddr)(4 * i));
        relative[i] = (int32_t)(rd_u32(GAME_ADDR(ControlRecord, CONTROL_ADDR(record), u14.position_x) + (gaddr)(4 * i)) -
                                rd_u32(GAME_ADDR(Point3L, PROJECTION_ORIGIN, x) + (gaddr)(4 * i)));
        relative[i] >>= 8;
        if (((int16_t)record->f6E) >= 0x100) velocity[i] >>= 8;
    }
    dot = 0;
    for (i = 0; i < 3; ++i)
        dot += (uint32_t)((int32_t)(int16_t)velocity[i] * (int16_t)relative[i]);
    if ((int32_t)dot >= 0) {
        uint8_t slot = (uint8_t)(native_game_image.page.c4.vars.history_next - native_game_image.page.c4.vars.history_count);
        work->direction = 0;
        if (((int8_t)native_game_image.page.c4.vars.history_count) < 6) slot = (uint8_t)(slot - 1u);
        slot = (uint8_t)(slot + record->f3D);
        if ((int8_t)slot < 0) slot = (uint8_t)(slot + native_game_image.page.c4.vars.history_count);
        work->slot_index = (int8_t)slot;
    }
    return 1;
}

void prepare_history_projection_point(HistoryProjectionWork *work) {
    int32_t furthest = 0;
    int i;
    int alternate = !!(work->record->status & 2u);

    work->slot_address = HISTORY_SLOTS +
                         (gaddr)(int32_t)(int16_t)(work->slot_index * 12);
    for (i = 0; i < 3; ++i) {
        work->delta[i] = (int32_t)(rd_u32(GAME_ADDR(Shape_l0, work->slot_address, l0) + (gaddr)(4 * i)) -
                                   rd_u32(GAME_ADDR(Point3L, PROJECTION_ORIGIN, x) + (gaddr)(4 * i)));
        work->absolute[i] = neg_if_negative(work->delta[i]);
        if (work->absolute[i] > furthest) furthest = work->absolute[i];
    }
    work->shift = furthest <= 0x4000 ? 0 : furthest <= 0x40000 ? 4 : 8;
    for (i = 0; i < 3; ++i) {
        work->delta[i] >>= work->shift;
        work->absolute[i] >>= work->shift;
    }
    native_game_image.page.c4.vars.u5954.current_colour = (work->slot_index & 1) ?
           (alternate ? 3 : 8) : (alternate ? 12 : 10);
}

static int16_t word_asr(int16_t value, int count) {
    return (int16_t)(value >> count);
}

static int16_t word_asl(int16_t value, int count) {
    count &= 63;
    return count >= 16 ? 0 : (int16_t)((uint16_t)value << count);
}

static int16_t quarter_between(int16_t start, int16_t end, int shift) {
    int16_t difference = (int16_t)((uint16_t)end - (uint16_t)start);
    return (int16_t)((uint16_t)start + (uint16_t)word_asr(difference, shift));
}

static void record_projection(HistoryProjectionWork *work, const int16_t point[3],
                              int16_t radius) {
    int i, index = work->projection_count;
    if (index >= 512) return;
    for (i = 0; i < 3; ++i) work->projection_points[index][i] = point[i];
    work->projection_radii[index] = radius;
    work->projection_count = index + 1;
}

static void project_intermediate(HistoryProjectionWork *work,
                                 const int16_t current[3], int16_t radius,
                                 int fraction) {
    int16_t scaled[3], point[3], scaled_radius;
    int shift = (work->previous_shift - work->shift) & 63;
    int i;

    for (i = 0; i < 3; ++i) scaled[i] = word_asl(work->previous[i], shift);
    if (fraction == 3) {
        for (i = 0; i < 3; ++i)
            point[i] = quarter_between(current[i], scaled[i], 2);
        scaled_radius = quarter_between(radius, work->previous_radius, 2);
    } else {
        int right = fraction == 1 ? 2 : 1;
        for (i = 0; i < 3; ++i)
            point[i] = quarter_between(scaled[i], current[i], right);
        scaled_radius = quarter_between(work->previous_radius, radius, right);
    }
    record_projection(work, point, scaled_radius);
    work->final_intermediate_drawn = project_view_point_mode(point[0], point[1], point[2],
                                                              -4, work->previous[2], scaled_radius);
    work->drawn |= (uint16_t)work->final_intermediate_drawn;
}

uint16_t draw_history_projection(HistoryProjectionWork *work) {
    if (!begin_history_projection(work)) return 0;
    for (;;) {
        int16_t vector[3], current[3], radius, length;
        uint32_t radius_pack;
        int32_t rotated[3];
        int i;

        prepare_history_projection_point(work);
        length = (int16_t)magnitude3((int16_t)work->absolute[0],
                                     (int16_t)work->absolute[1],
                                     (int16_t)work->absolute[2]);
        length = word_asr(length, 8 - work->shift);
        for (i = 0; i < 3; ++i) vector[i] = (int16_t)work->delta[i];
        rotate_by_view_matrix(vector, rotated);
        for (i = 0; i < 3; ++i) current[i] = (int16_t)rotated[i];
        radius_pack = length > 0 ?
                      ((0x9C0u % (uint16_t)length) << 16) |
                      (0x9C0u / (uint16_t)length) : 0x7Fu;
        radius = (int16_t)radius_pack;
        if (radius > 0x7F) radius = 0x7F;
        radius_pack = (radius_pack & 0xFFFF0000u) | (uint16_t)radius;
        work->final_interpolated = work->previous_radius >= 0 &&
                                   ((int8_t)work->record->f3D) > 1;
        for (i = 0; i < 3; ++i) work->final_prior[i] = work->previous[i];
        if (work->final_interpolated) {
            int shift = (work->previous_shift - work->shift) & 63;
            work->final_shift_difference = (int16_t)(work->previous_shift - work->shift);
            work->final_interpolation_d3 = word_asr((int16_t)
                ((uint16_t)word_asl(work->previous[0], shift) - (uint16_t)current[0]), 2);
            work->final_interpolation_d4 = word_asr((int16_t)
                ((uint16_t)word_asl(work->previous[1], shift) - (uint16_t)current[1]), 2);
            work->final_interpolation_d5 = word_asr((int16_t)
                ((uint16_t)word_asl(work->previous[2], shift) - (uint16_t)current[2]), 2);
            project_intermediate(work, current, radius, 1);
            project_intermediate(work, current, radius, 2);
            project_intermediate(work, current, radius, 3);
        }
        for (i = 0; i < 3; ++i) work->previous[i] = current[i];
        work->previous_radius = radius;
        work->previous_shift = work->shift;
        if (work->remaining <= 0)
            radius = (int16_t)((uint16_t)radius -
                               (uint16_t)word_asr(radius, 3));
        for (i = 0; i < 3; ++i) work->final_vector[i] = vector[i];
        work->final_y_full = rotated[1];
        work->final_z_full = rotated[2];
        work->final_d6 = (radius_pack & 0xFFFF0000u) | (uint16_t)radius;
        record_projection(work, current, radius);
        work->final_point_drawn = project_view_point_mode(current[0], current[1],
                                                          current[2], -4, current[2], radius);
        work->drawn |= (uint16_t)work->final_point_drawn;

        if (work->direction >= 0) {
            work->slot_index = (int8_t)((uint8_t)work->slot_index - 1u);
            if (work->slot_index < 0)
                work->slot_index = (int8_t)((uint8_t)native_game_image.page.c4.vars.history_count - 1u);
        } else {
            work->slot_index = (int8_t)((uint8_t)work->slot_index + 1u);
            if (work->slot_index > (int8_t)((uint8_t)native_game_image.page.c4.vars.history_count - 1u))
                work->slot_index = 0;
        }
        work->remaining = (int8_t)((uint8_t)work->remaining - 1u);
        if (work->remaining < 0) return work->drawn;
    }
}
