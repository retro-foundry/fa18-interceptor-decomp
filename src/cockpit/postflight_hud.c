/* The postflight cockpit tapes and their projected target mark. */
#include "cockpit/postflight_hud.h"

#include "game/globals.h"
#include "cockpit/hud_marks.h"
#include "cockpit/hud_readouts.h"
#include "game/memory.h"
#include "cockpit/numbers.h"
#include "render/plot.h"
#include "render/projection.h"
#include "render/render_line.h"
#include "cockpit/text.h"
#include "cockpit/view_marks.h"
#include "flight/simulation_time.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

#define LAYOUT_ALTITUDE_VALUE 0xC33270u
#define LAYOUT_ALTITUDE_LABEL 0xC3328Cu
#define LAYOUT_SPEED_VALUE    0xC33294u
#define LAYOUT_SPEED_LABEL    0xC332A8u
#define LAYOUT_ALTITUDE_TICK  0xC33258u
#define LAYOUT_SPEED_TICK     0xC33264u
#define LAYOUT_HEADING_TICK   ((uint8_t *)&native_game_image.layout_heading_tick.at[0])

#define ALTITUDE_LABEL        ((uint8_t *)&native_game_image.altitude_label.at[0]) /* "FT" */
#define SPEED_LABEL           ((uint8_t *)&native_game_image.speed_label.at[0]) /* "KT" */
#define RANGE_RING            ((uint8_t *)&native_game_image.range_ring.at[0])
#define RANGE_POINT           ((uint8_t *)&native_game_image.range_point.at[0])

/* DIVU.W leaves its dividend unchanged when its quotient will not fit in a
 * word.  The callers immediately EXT.L the result word. */
static uint32_t divu_word(uint32_t dividend, uint16_t divisor) {
    uint32_t quotient = dividend / divisor;
    if (quotient > 0xFFFFu) return dividend;
    return ((dividend % divisor) << 16) | quotient;
}

static int16_t divs_word(int32_t dividend, int16_t divisor) {
    int32_t quotient = dividend / divisor;
    return quotient == (int16_t)quotient ? (int16_t)quotient : (int16_t)dividend;
}

static int16_t word_abs(int16_t value) {
    return value < 0 ? (int16_t)-value : value;
}

/* ABCD/SBCD on the three low bytes of DISPLAY_VALUE_BCD.  ADDI.W #0 before
 * each original sequence clears X, so the first byte has no carry in. */
static uint8_t bcd_add_byte(uint8_t left, uint8_t right, int *carry) {
    int lo = (left & 15) + (right & 15) + *carry;
    int hi = (left >> 4) + (right >> 4);
    if (lo > 9) {
        lo -= 10;
        hi++;
    }
    if (hi > 9) {
        hi -= 10;
        *carry = 1;
    } else {
        *carry = 0;
    }
    return (uint8_t)((hi << 4) | lo);
}

static uint8_t bcd_sub_byte(uint8_t left, uint8_t right, int *borrow) {
    int lo = (left & 15) - (right & 15) - *borrow;
    int hi = (left >> 4) - (right >> 4);
    if (lo < 0) {
        lo += 10;
        hi--;
    }
    if (hi < 0) {
        hi += 10;
        *borrow = 1;
    } else {
        *borrow = 0;
    }
    return (uint8_t)((hi << 4) | lo);
}

static void adjust_tape_bcd(int add) {
    int carry = 0, i;
    for (i = 0; i < 3; i++) {
        uint8_t *destination = DISPLAY_VALUE_BCD + 3u - i;
        const uint8_t *step = ((uint8_t *)&native_game_image.page.c4.vars.bound_offset_x) - 1u - i;
        *destination = add ? bcd_add_byte(*destination, *step, &carry)
                           : bcd_sub_byte(*destination, *step, &carry);
    }
}

static void draw_bcd_in_view(const GameWord *layout, uint32_t rows, int16_t origin, int digits, int keep_zeros) {
    Text line = text_line(digits, native_game_image.page.c4.vars.text_line, layout, rows, origin);
    print_bcd_in_view(native_game_image.page.c4.vars.text_line + digits, digits, keep_zeros, &line);
}

static void draw_altitude_tick(uint32_t rows) {
    draw_bcd_in_view(text_layout(((uint8_t *)&native_game_image.layout_altitude_tick.at[0])), rows, 0x1A, 3, 1);
}

static void draw_speed_tick(uint32_t rows) {
    draw_bcd_in_view(text_layout(((uint8_t *)&native_game_image.layout_speed_tick.at[0])), rows, 0xA, 3, 0);
}

/* $C33FB4: the two sweeps around HUD_CENTRE_X. */
static void draw_postflight_sweep(int16_t x, int16_t offset) {
    int16_t shifted = (int16_t)(x + native_game_image.page.c4.vars.span_origin_y);
    int16_t y, index;

    if (shifted <= 0 || shifted >= 0x13F) return;
    plot_pixel_pair((int16_t)(shifted + offset), native_game_image.page.c4.vars.hud_centre_x);

    y = native_game_image.page.c4.vars.hud_centre_x;
    for (index = 0;; index++) {
        y = (int16_t)(y - 3);
        if (y <= 0x47) break;
        if (index == 4 || index == 9) plot_pixel_pair((int16_t)(shifted + offset), y);
        else plot_pixel(shifted, y);
    }
    y = native_game_image.page.c4.vars.hud_centre_x;
    for (index = 0;; index++) {
        y = (int16_t)(y + 3);
        if (y >= 0x70) break;
        if (index == 4 || index == 9) plot_pixel_pair((int16_t)(shifted + offset), y);
        else plot_pixel(shifted, y);
    }
}

/* The byte-identical $C33AD6/$C33B06 entry bodies. */
static void draw_postflight_bound(int16_t x) {
    x = (int16_t)(x + native_game_image.page.c4.vars.span_origin_y);
    if (x >= 0x13B || (int16_t)(x + 4) <= 4) return;
    draw_line(x, (int16_t)(0x5A + native_game_image.page.c4.vars.redraw_state_word), (int16_t)(x + 4),
              (int16_t)(0x5A + native_game_image.page.c4.vars.redraw_state_word));
}

/* Put the selected BCD digits into the lower three bytes, preserving the
 * original high half in the same way as ANDI.W.  The returned value is the
 * decoded BCD used to place a tape's centre. */
static int32_t prepare_tape_value(int32_t value, int16_t first_limit, int16_t second_limit,
                                  int16_t middle_adjust, int16_t high_adjust) {
    uint32_t bcd, low_digits, shown;
    int16_t adjust = 0;

    native_game_image.page.c4.vars.display_value = (uint32_t)value;
    pack_display_value();
    bcd = native_game_image.page.c4.vars.u5B22.display_value_bcd;
    shown = bcd & 0xFFFF00FFu;
    low_digits = bcd & 0xFFFFFF0Fu;
    if ((int16_t)shown > first_limit) {
        if ((int16_t)shown <= second_limit) {
            low_digits |= 0x50u;
            adjust = middle_adjust;
        } else {
            adjust = high_adjust;
            native_game_image.page.c4.vars.display_value = (uint32_t)(value + 100);
            pack_display_value();
            low_digits = native_game_image.page.c4.vars.u5B22.display_value_bcd & 0xFFFFFF00u;
        }
    }
    native_game_image.page.c4.vars.u5B22.display_value_bcd = low_digits >> 4;
    bcd = native_game_image.page.c4.vars.u5B22.display_value_bcd;
    native_game_image.page.c4.vars.u5B22.display_value_bcd = shown;
    unpack_display_value();
    value = ((int32_t)native_game_image.page.c4.vars.display_value) + adjust;
    native_game_image.page.c4.vars.u5B22.display_value_bcd = bcd;
    return value;
}

static void draw_altitude_tape(int32_t altitude) {
    int16_t centre, row;
    int16_t initial_row;
    int32_t rows, initial_rows;
    uint32_t bcd;

    altitude = (int16_t)divu_word((uint32_t)altitude, 10);
    centre = divs_word(prepare_tape_value(altitude, 0x20, 0x70, -50, -100), 3);
    row = (int16_t)(centre + 0x5B + native_game_image.page.c4.vars.redraw_state_word);
    native_game_image.page.c4.vars.hud_centre_x = row;
    row = (int16_t)(row + 2);
    {
        int16_t x = (int16_t)(0xDF + native_game_image.page.c4.vars.span_origin_y);
        if (x > 0 && x < 0x13F) plot_pixel(x, row);
    }
    initial_row = row;
    rows = 0xE02 + (int16_t)(centre * 40);
    initial_rows = rows;
    draw_altitude_tick(rows);
    native_game_image.page.c4.vars.postflight_bcd_tick = 5;

    bcd = native_game_image.page.c4.vars.u5B22.display_value_bcd;
    for (rows -= 0x258u; rows >= 0xAF0u; rows -= 0x258u) {
        row = (int16_t)(row - 15);
        plot_pixel_in_view(0xDF, row);
        adjust_tape_bcd(1);
        draw_altitude_tick(rows);
    }
    native_game_image.page.c4.vars.u5B22.display_value_bcd = bcd;
    if (!bcd) goto end;
    rows = initial_rows;
    row = initial_row;
    for (rows += 0x258u; rows <= 0x1130u && native_game_image.page.c4.vars.u5B22.display_value_bcd; rows += 0x258u) {
        row = (int16_t)(row + 15);
        plot_pixel_in_view(0xDF, row);
        adjust_tape_bcd(0);
        draw_altitude_tick(rows);
    }
end:
    draw_postflight_sweep(0xD4, 1);
    draw_postflight_bound(0xCE);
}

static void draw_speed_tape(ControlRecord *record) {
    int16_t speed = 0, centre, row;
    int32_t rows, initial_rows;
    uint32_t bcd;

    if (!(record->u00.s00.u00.s00.f00b & 0x80)) {
        speed = ((int16_t)record->f6E);
        if (speed < 0) speed = (int16_t)-speed;
    }
    speed = (int16_t)divu_word((uint32_t)(int32_t)speed, 12);
    if (record->f62 != 0x10) {
        native_game_image.page.c4.vars.display_value = (uint32_t)(int32_t)speed;
        pack_display_value();
        draw_bcd_in_view(text_layout(((uint8_t *)&native_game_image.layout_speed_value.at[0])), 0xD2Au, 0xA, 4, 0);
        {
            Text label = text_line(2, SPEED_LABEL, text_layout(((uint8_t *)&native_game_image.layout_speed_label.at[0])), 0xE44u, 0xC);
            draw_text_in_view(&label);
        }
    } else {
        centre = divs_word(prepare_tape_value(speed, 0x20, 0x70, -50, -100), 3);
        row = (int16_t)(centre + 0x5B + native_game_image.page.c4.vars.redraw_state_word);
        native_game_image.page.c4.vars.hud_centre_x = row;
        rows = 0xDF2 + (int16_t)(centre * 40);
        initial_rows = rows;
        draw_speed_tick(rows);
        native_game_image.page.c4.vars.postflight_bcd_tick = 5;

        bcd = native_game_image.page.c4.vars.u5B22.display_value_bcd;
        for (rows -= 0x258u; rows >= 0xAF0u; rows -= 0x258u) {
            adjust_tape_bcd(1);
            draw_speed_tick(rows);
        }
        native_game_image.page.c4.vars.u5B22.display_value_bcd = bcd;
        if (bcd) {
            rows = initial_rows;
            for (rows += 0x258u; rows <= 0x1130u && native_game_image.page.c4.vars.u5B22.display_value_bcd; rows += 0x258u) {
                adjust_tape_bcd(0);
                draw_speed_tick(rows);
            }
        }
        draw_postflight_sweep(0x69, 0);
        draw_postflight_bound(0x6B);

        {
            int16_t x = (int16_t)(0x6E + native_game_image.page.c4.vars.span_origin_y);
            if (x > 5 && x < 0x13B) {
                int16_t y = (int16_t)(0x56 + native_game_image.page.c4.vars.redraw_state_word);
                plot_pixel_pair(x, y);
                plot_pixel_in_view(0x6C, 0x57);
                plot_pixel((int16_t)(0x6C + native_game_image.page.c4.vars.span_origin_y),
                           (int16_t)(0x58 + native_game_image.page.c4.vars.redraw_state_word));
                plot_pixel_pair(x, (int16_t)(0x59 + native_game_image.page.c4.vars.redraw_state_word));
            }
        }
    }

    {
        int16_t x = (int16_t)(0x9F + native_game_image.page.c4.vars.span_origin_y);
        int16_t y = (int16_t)(0x3F + native_game_image.page.c4.vars.redraw_state_word);
        if (x >= 0 && x < 0x140) {
            plot_pixel(x, y);
            plot_pixel(x, (int16_t)(y + 1));
            plot_pixel(x, (int16_t)(y + 2));
        }
    }
}

static void draw_heading_tape(ControlRecord *record) {
    int16_t heading, centre, offset, initial_offset;
    uint32_t bcd;

    heading = (int16_t)(((int16_t)record->u66.s66.f68) >> 3);
    centre = (int16_t)-divs_word(prepare_tape_value(heading, 0x40, 0x40, 0, -100), 5);
    if (((int32_t)native_game_image.page.c4.vars.u5B22.display_value_bcd) >= 0x360) native_game_image.page.c4.vars.u5B22.display_value_bcd = 0;
    native_game_image.page.c4.vars.hud_centre_x = (int16_t)(centre + 0x9F);
    offset = (int16_t)(centre << 3);
    initial_offset = offset;
    draw_three_digits((const GameWord *)(LAYOUT_HEADING_TICK + (int32_t)offset), 0x858u);
    native_game_image.page.c4.vars.postflight_bcd_tick = 10;

    bcd = native_game_image.page.c4.vars.u5B22.display_value_bcd;
    for (;;) {
        offset = (int16_t)(offset + 0xA0);
        if (offset > 0xB0) break;
        adjust_tape_bcd(1);
        if (((int32_t)native_game_image.page.c4.vars.u5B22.display_value_bcd) >= 0x360) native_game_image.page.c4.vars.u5B22.display_value_bcd = 0;
        draw_three_digits((const GameWord *)(LAYOUT_HEADING_TICK + (int32_t)offset), 0x858u);
    }
    native_game_image.page.c4.vars.u5B22.display_value_bcd = bcd;
    offset = initial_offset;
    for (;;) {
        if (((int32_t)native_game_image.page.c4.vars.u5B22.display_value_bcd) <= 0) native_game_image.page.c4.vars.u5B22.display_value_bcd = 0x360;
        offset = (int16_t)(offset - 0xA0);
        if (offset < -0xB0) break;
        adjust_tape_bcd(0);
        draw_three_digits((const GameWord *)(LAYOUT_HEADING_TICK + (int32_t)offset), 0x858u);
    }
    draw_tick_row((int16_t)(0x3D + native_game_image.page.c4.vars.redraw_state_word));
}

void draw_postflight_tape(void) {
    ControlRecord *record = viewed_control_record();
    int32_t altitude;

    native_game_image.page.c4.vars.u5954.current_colour = 13;
    if (native_game_image.page.c4.vars.fixed_readouts) {
        altitude = native_game_image.page.c4.vars.fixed_altitude;
        if (altitude > 99999) altitude = 99999;
    } else {
        altitude = (record->position_y >> 10) * 5;
    }
    if (record->f62 != 0x10) {
        native_game_image.page.c4.vars.display_value = (uint32_t)altitude;
        pack_display_value();
        draw_bcd_in_view(text_layout(((uint8_t *)&native_game_image.layout_altitude_value.at[0])), 0xD38u, 0x18, 6, 0);
        {
            Text label = text_line(2, ALTITUDE_LABEL, text_layout(((uint8_t *)&native_game_image.layout_altitude_label.at[0])), 0xE52u, 0x1A);
            draw_text_in_view(&label);
        }
    } else {
        draw_altitude_tape(altitude);
    }
    draw_speed_tape(record);
    draw_heading_tape(record);
}

static int16_t matrix_dot(int16_t x, int16_t y, int16_t z, MatrixRow *matrix) {
    uint32_t sum = (uint32_t)((int32_t)x * matrix->x);
    sum += (uint32_t)((int32_t)y * matrix->y);
    sum += (uint32_t)((int32_t)z * matrix->z);
    return (int16_t)((int32_t)sum >> 8);
}

void transform_postflight_record(void) {
    ControlRecord *record = viewed_control_record();
    int16_t x, y, z;
    int32_t current[3];

    x = (int16_t)((int32_t)(((uint32_t)native_game_image.postflight_vector_previous.value.x) - record->u14.position_x) >> 8);
    y = (int16_t)((int32_t)(((uint32_t)native_game_image.postflight_vector_previous.value.y) - ((uint32_t)record->position_y)) >> 8);
    z = (int16_t)((int32_t)(native_game_image.postflight_vector_previous.value.z - record->position_z) >> 8);
    {
        int16_t px = matrix_dot(x, y, z, ((MatrixRow *)&native_game_image.page.c4.vars.view_angle_matrix)), py = matrix_dot(x, y, z, ((MatrixRow *)native_game_image.view_angle_matrix.value.m[1]));
        int16_t depth = matrix_dot(x, y, z, ((MatrixRow *)native_game_image.view_angle_matrix.value.m[2]));
        if (project_view_point(px, py, depth)) {
            native_game_image.postflight_mark.value.u00.f00l = native_game_image.projected_pair.value.u00.f00l;
        } else {
            /* The projector's leftovers: x 0, y as given or, when only the
             * row limit rejected it, the screen row. */
            int16_t row = py;
            if (px < depth && py < depth && (int16_t)-px < depth && (int16_t)-py < depth && depth > 0) {
                row = (int16_t)((int32_t)py * 90 / depth + 90);
                if (row < 0) row = 0;
                else if (row >= 180) row = 179;
                row = (int16_t)(180 - row);
            }
            native_game_image.postflight_mark.value.u00.s00.x = 0;
            native_game_image.postflight_mark.value.u00.s00.y = (uint16_t)row;
        }
    }

    current[0] = ((int32_t)0x600 * ((int16_t)record->f94) + (int32_t)0x4000 * record->f96) >> 6;
    current[1] = ((int32_t)0x600 * ((int16_t)record->f9A) + (int32_t)0x4000 * record->f9C) >> 6;
    current[2] = ((int32_t)0x600 * ((int16_t)record->fA0) + (int32_t)0x4000 * record->fA2) >> 6;
    current[0] = (int32_t)((uint32_t)current[0] + record->u14.position_x);
    current[1] = (int32_t)((uint32_t)current[1] + ((uint32_t)record->position_y));
    current[2] = (int32_t)((uint32_t)current[2] + record->position_z);
    native_game_image.postflight_vector_previous.value.x = ((uint32_t)native_game_image.postflight_vector_current.value.x);
    native_game_image.postflight_vector_previous.value.y = ((uint32_t)native_game_image.postflight_vector_current.value.y);
    native_game_image.postflight_vector_previous.value.z = native_game_image.postflight_vector_current.value.z;
    native_game_image.postflight_vector_current.value.x = (uint32_t)current[0];
    native_game_image.postflight_vector_current.value.y = (uint32_t)current[1];
    native_game_image.postflight_vector_current.value.z = (uint32_t)current[2];
}

void draw_postflight_variant(void) {
    ControlRecord *record;
    int16_t x, y;

    if (((int16_t)native_game_image.page.c4.vars.zoom_scale) != 0x80) return;
    record = viewed_control_record();
    if ((record->f63 & 0xF0) != 0x10) {
        if (native_game_image.page.c4.vars.selected_record < 0) goto transform;
        if (native_game_image.page.c4.vars.u593A.s593A.selection_marker_word <= 0) native_game_image.postflight_mark.value.u00.f00l = 0x009F005Bu;
        goto display;
    }

    if (native_game_image.page.c4.vars.u593A.s593A.selection_marker_word > 0
        && word_abs((int16_t)(native_game_image.page.c4.vars.u593A.s593A.selection_marker_word - native_game_image.postflight_mark.value.u00.s00.x)) <= 8
        && word_abs((int16_t)(((int16_t)native_game_image.page.c4.vars.u593A.s593A.selection_marker_02) - native_game_image.postflight_mark.value.u00.s00.y)) <= 8
        && record->f4A <= 0x900) {
        if (!native_game_image.page.c4.vars.shoot_cue) {
            if (native_game_image.page.c4.vars.selected_record < 0) goto clear_cue;
            native_game_image.page.c4.vars.u5B54.event_bits = native_game_image.page.c4.vars.u5B54.event_bits | 4;
            native_game_image.page.c4.vars.shoot_cue = 1;
        }
        draw_shoot_cue();
        goto dot;
    }
clear_cue:
    if (native_game_image.page.c4.vars.shoot_cue) {
        native_game_image.page.c4.vars.shoot_cue = 0;
        native_game_image.page.c4.vars.u5B54.event_bits = native_game_image.page.c4.vars.u5B54.event_bits | 8;
    }
dot:
    x = native_game_image.postflight_mark.value.u00.s00.x;
    y = native_game_image.postflight_mark.value.u00.s00.y;
    if (x > 0) plot_pixel_in_view(x, y);
display:
    x = native_game_image.postflight_mark.value.u00.s00.x;
    y = native_game_image.postflight_mark.value.u00.s00.y;
    if (x <= 0) goto transform;
    y = (int16_t)(y + native_game_image.page.c4.vars.redraw_state_word);
    native_game_image.page.c4.vars.u5954.current_colour = 10;
    plot_ring(x, y, 0x50, RANGE_RING);
    if (native_game_image.page.c4.vars.selected_record < 0) goto transform;
    native_game_image.page.c4.vars.u5954.current_colour = 13;
    plot_ring_point(x, y, (int16_t)(((uint32_t)((uint16_t)record->f4A) * 0x4Cu) / 0x8CA0u), RANGE_POINT);
    if (record->f4A > 0x7F00) goto transform;
    if (native_game_image.page.c4.vars.post_input_event) {
        draw_signed_readout(native_game_image.page.c4.vars.range_rate);
    } else if (!(record->u04.s04.u04.s04.state & 1) || !native_simulation_source_due()) {
        draw_signed_readout(native_game_image.page.c4.vars.range_rate);
    } else {
        /* C33B38's closing-speed thresholds are in range per original
         * quantum, not per fine frame. Sample the live range at the original
         * elapsed cadence; keep the readout/cue units without dividing or
         * running another model. Projection and seeker movement remain fine. */
        int16_t range = record->f4A;
        record->u04.s04.u04.s04.state = (uint8_t)(record->u04.s04.u04.s04.state & ~1u);
        int16_t rate = (int16_t)(range - native_game_image.page.c4.vars.postflight_range_last);
        rate=native_simulation_range_rate(((uint8_t *)&native_game_image.page.c4.vars.postflight_range_last),rate);
        native_game_image.page.c4.vars.range_rate = rate;
        native_game_image.page.c4.vars.postflight_range_last = range;
        draw_signed_readout(rate);
    }
transform:
    if (!native_game_image.page.c4.vars.post_input_event) transform_postflight_record();
}

void draw_postflight_hud(void) {
    native_game_image.page.c4.vars.u56E6.line_style = 0xFFFFFu;
    if (native_game_image.page.c4.vars.context_select) {
        native_game_image.page.c4.vars.shoot_cue = 0;
        return;
    }
    draw_view_marker();
    draw_hud_marks();
    draw_target_box();
    update_missile_cue();
    draw_weapon_readout();
    if (!native_game_image.page.c4.vars.post_input_expired) return;
    draw_load_readout();
    draw_postflight_tape();
    draw_postflight_variant();
}
