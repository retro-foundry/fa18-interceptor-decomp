/* Current-record matrix, angle and velocity update ($C2D408-$C2D99A). */
#include "flight/record_matrix_update.h"

#include "game/globals.h"
#include "math/matrix.h"
#include "flight/tracking.h"
#include "flight/control_records.h"
#include "flight/simulation_time.h"
#include "math/integer.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"

#ifndef FA18_AMIGA
static NativeMatrixObserver matrix_observer;
static void *matrix_context;
void native_matrix_observer(NativeMatrixObserver observer,void *context) {
    matrix_observer=observer;matrix_context=context;
}
#endif

void update_record_matrix(const RecordMatrixInput *input, RecordMatrixResult *result,
                          RecordMatrixSideHook side_hook, void *context) {
    gaddr record = input->record;
    int i;
    result->class30 = (GAME_GET(ControlRecord, record, f62) & 0xF0u) == 0x30;
    if (result->class30) {
        result->tracked = GAME_GET_AS(s16, ControlRecord, record, f4C) > 0 && !GAME_VAR_GET(Vars_C4, post_input_event);
        result->old_azimuth = GAME_GET_AS(s16, ControlRecord, record, f68);
        result->x = GAME_GET(ControlRecord, record, f3E);
        result->y = GAME_GET_AS(s32, ControlRecord, record, f42);
        result->z = GAME_GET_AS(s32, ControlRecord, record, f46);
        result->snap = !(GAME_VAR_GET(Vars_C4, context_state) | GAME_VAR_GET(Vars_C4, track_started));
        update_record_class30_matrix(record);
    } else {
        for (i = 0; i < 8; ++i) result->run.d[i] = input->working[i];
        update_record_nonclass_matrix(record, &result->run, side_hook, context);
    }
}

static int16_t sw(uint16_t value) { return (int16_t)value; }
static uint32_t low_word(uint32_t old, uint16_t value) {
    return (old & 0xFFFF0000u) | value;
}
static uint32_t low_byte(uint32_t old, uint8_t value) {
    return (old & 0xFFFFFF00u) | value;
}
static uint32_t signed_word(uint16_t value) {
    return (uint32_t)(int32_t)(int16_t)value;
}

static uint32_t halve_sum_word(uint32_t lhs, uint32_t rhs) {
    int16_t sum = (int16_t)((uint16_t)lhs + (uint16_t)rhs);
    return low_word(lhs, (uint16_t)(sum >> 1));
}

/* Source branch $C2D4B2-$C2D5F6. Returns 1 for the direct smoothing branch,
 * 2 for the default record velocity inputs, 0 for the zero-angle transform. */
static int choose_record_motion(gaddr record, uint32_t d[8]) {
    int bit0;
    uint8_t controls;
    int16_t angle;
    uint8_t state;

    d[0] = 0;
    d[2] = low_word(d[2], 0);
    d[4] = low_word(d[4], 0);
    if (!GAME_VAR_GET(Vars_C4, stream_mode)) return GAME_VAR_GET(Vars_C4, post_input_event) ? 0 : 2;

    bit0 = (GAME_GET(ControlRecord, record, f02b) & 1) != 0;
    if (!bit0) {
        d[1] = low_byte(d[1], GAME_GET(ControlRecord, record, f64));
        d[3] = low_byte(d[3], (uint8_t)d[1] & 0x10u);
        if (!((uint8_t)d[3])) {
            GAME_SET(ControlRecord, record, controls, GAME_GET(ControlRecord, record, controls) & 0xC3u);
            return 2;
        }
    }
    state = GAME_GET(ControlRecord, record, kind);
    if (state != 6 && state != 10) {
        if (bit0) return 2;
        controls = (uint8_t)d[1];
        d[3] = low_byte(d[3], controls & 0x08u);
        if (controls & 0x08) {
            d[3] = low_byte(d[3], controls & 0x04u);
            if (!(controls & 0x04)) {
                GAME_SET(ControlRecord, record, head, GAME_GET(ControlRecord, record, head) & 0xDFFFu);
                d[3] = low_byte(d[3], controls & 0x40u);
                if (!(controls & 0x40)) return 2;
            }
            d[3] = low_byte(d[3], controls & 0x20u);
            if (!(controls & 0x20)) return 2;
        } else {
            d[3] = low_byte(d[3], controls & 0x02u);
            if (!(controls & 0x02)) {
                GAME_SET(ControlRecord, record, head, GAME_GET(ControlRecord, record, head) & 0xDFFFu);
                d[3] = low_byte(d[3], controls & 0x20u);
                if (!(controls & 0x20)) return 2;
            }
            d[3] = low_byte(d[3], controls & 0x40u);
            if (!(controls & 0x40)) return 2;
        }
        d[0] = low_byte(d[0], GAME_GET(ControlRecord, record, f62) & 0xF0u);
        if (((uint8_t)d[0]) != 0x10) {
            d[4] = low_word(d[4], 0xFC40u);
            angle = GAME_GET_AS(s16, ControlRecord, record, f6A);
            d[3] = low_word(d[3], (uint16_t)angle);
            if (angle > 0x3840) {
                d[4] = low_word(d[4], (uint16_t)-(int16_t)d[4]);
                if (angle >= 0x6F68) d[4] = low_word(d[4], 0);
            } else if (angle <= 0x118) d[4] = low_word(d[4], 0);
            return 1;
        }
        d[0] = low_byte(d[0], state);
        if (state != 0 && state != 1 && state != 8) return 2;
        if (state == 0 || state == 1) {
            GAME_SET(ControlRecord, record, kind, 6);
            GAME_SET(ControlRecord, record, f4C, 0x1E);
        }
    }

    GAME_SET(ControlRecord, record, head, GAME_GET(ControlRecord, record, head) | 0x2000u);
    angle = GAME_GET_AS(s16, ControlRecord, record, f6C);
    d[4] = low_word(d[4], angle < 0x1000 ? 0xFD80u : angle < 0x2000 ? 0xFCE0u : 0xFBF0u);
    angle = GAME_GET_AS(s16, ControlRecord, record, f6A);
    d[3] = low_word(d[3], (uint16_t)angle);
    if (angle > 0x3840) {
        d[4] = low_word(d[4], (uint16_t)-(int16_t)d[4]);
        d[2] = 8;
        if (angle >= 0x6F68) d[2] = 0;
    } else {
        d[2] = 4;
        if (angle <= 0x118) d[2] = 0;
    }
    d[1] = low_byte(d[1], GAME_GET(ControlRecord, record, controls) & 3u);
    d[1] = low_byte(d[1], (uint8_t)d[1] | (uint8_t)d[2]);
    GAME_SET(ControlRecord, record, controls, (uint8_t)d[1]);
    d[1] = low_byte(d[1], GAME_GET(ControlRecord, record, f64) & 6u);
    if ((uint8_t)d[1] == 6) GAME_SET(ControlRecord, record, f03, GAME_GET(ControlRecord, record, f03) | 0x10u);
    return 2;
}

static void smooth_record_velocity(gaddr record, uint32_t d[8]) {
    int i;
    for (i = 0; i < 3; i++) {
        int lane = i * 2;
        const gaddr at=record+0x56+(gaddr)lane;const uint16_t before=GAME_GET(Shape_w0, at, w0);
        d[5 + i] = signed_word(before);
        d[5 + i] = halve_sum_word(d[5 + i], d[lane]);
        d[lane] = halve_sum_word(d[lane], d[5 + i]);
        uint16_t motion;
        GAME_SET(Shape_w0, at, w0, native_simulation_rotation_response(at,before,(uint16_t)d[lane],&motion));
        d[lane]=low_word(d[lane],motion);
    }
}

static void load_record_velocity(gaddr record, uint32_t d[8],
                                 RecordMatrixSideHook side_hook, void *context,
                                 RecordMatrixRun *run) {
    int i;
    if ((GAME_GET(ControlRecord, record, f62) & 0xF0u) == 0x10) {
        d[0] = low_byte(d[0], 0x10);
        d[0] = low_word(d[0], GAME_VAR_GET(Vars_C4, cockpit_flags) & 0x40u);
        if ((uint16_t)d[0]) {
            run->used_matrix_side = 1;
            if (side_hook) side_hook(context, RECORD_MATRIX_SIDE_BEFORE, d);
            update_matrix_side_record();
            if (side_hook) side_hook(context, RECORD_MATRIX_SIDE_AFTER, d);
        }
        for(i=0;i<3;i++) {
            const gaddr at=record+0x56+2*i;
            d[2*i]=low_word(d[2*i],i==2?native_simulation_control_motion(at,GAME_GET(Shape_w0, at, w0)):GAME_GET(Shape_w0, at, w0));
        }
        return;
    }

    for (i = 0; i < 3; i++) d[2 * i] = low_word(d[2 * i], GAME_GET_OFF(u16, ControlRecord, record, pending, (gaddr)(2 * i)));
    if (GAME_GET(ControlRecord, record, status) & 0x20) d[3] = 10;
    else {
        int8_t selector = GAME_GET_AS(s8, ControlRecord, record, view_link);
        d[3] = low_byte(d[3], (uint8_t)selector);
        if (selector < 0 && selector != -1) {
            d[3] = low_word(d[3], (uint16_t)d[3] & 0x7Fu);
            if ((int16_t)d[3] == 0) {
                d[3] = low_word(d[3], (uint16_t)d[3] << 8);
                d[3] = low_word(d[3], (uint16_t)d[3] + (uint16_t)d[3]);
                if (GAME_VAR_GET(Vars_C4, player_flags_g) && GAME_GET(ControlRecord, record, f62) != 1) {
                    d[3] = 5;
                    goto divide;
                }
            }
        }
        d[3] = low_word(d[3], GAME_GET(ControlRecord, record, f26));
        /* C2D496 divides by the post-decrement launch response countdown.
         * Its fine stored word truncates the negative carried fraction.
         * Select the lower integer divisor for that fractional countdown;
         * the stored timer/lifetime and every guidance update are retained. */
        if((GAME_GET(ControlRecord, record, f62)&0xf0u)==0)
            d[3]=low_word(d[3],(uint16_t)native_simulation_countdown_floor(record+0x26,(int16_t)d[3]));
        if ((int16_t)d[3] <= 0) goto smoothing;
        if ((int16_t)d[3] > 15) d[3] = 15;
    }
divide:
    for (i = 0; i < 3; i++) d[2 * i] = native_divs_small_word((int16_t)d[2 * i], (uint16_t)d[3]);
smoothing:
    smooth_record_velocity(record, d);
}

void update_record_nonclass_matrix(gaddr record, RecordMatrixRun *run,
                                   RecordMatrixSideHook side_hook, void *context) {
#ifndef FA18_AMIGA
    if(matrix_observer) matrix_observer(matrix_context,record,run,0);
#endif
    uint32_t *d = run->d;
    int path = choose_record_motion(record, d);
    int i;

    run->used_matrix_side = run->used_depth = 0;
    if (path == 2) load_record_velocity(record, d, side_hook, context, run);
    else if (path == 1) smooth_record_velocity(record, d);

    if (path != 0) {
        d[7] = low_byte(d[7], GAME_VAR_GET(Vars_C4, post_input_event_01));
        d[7] = low_byte(d[7], (uint8_t)d[7] | GAME_VAR_GET(Vars_C4, post_input_event));
        if ((uint8_t)d[7]) {
            d[0] = low_word(d[0], 0);
            d[2] = low_word(d[2], 0);
            d[4] = low_word(d[4], 0);
        } else {
            d[3] = low_byte(d[3], GAME_GET(ControlRecord, record, f62) & 0xF0u);
            if ((uint8_t)d[3] == 0x10 && (GAME_VAR_GET(Vars_C4, stream_mode) || GAME_VAR_GET(Vars_C4, menu_context_flag_03))) {
                MatrixDepthAdjustment depth;
                run->used_depth = 1;
                d[7] = low_word(d[7], GAME_GET(ControlRecord, record, f6A));
                adjust_matrix_record_depth(record, d[3], d[5], d[6], d[7], &depth);
                d[0] = low_word(d[0], (uint16_t)((int16_t)d[0] + (int16_t)depth.d3));
                d[2] = low_word(d[2], (uint16_t)((int16_t)d[2] + (int16_t)depth.d5));
                d[3] = depth.d3;
                d[5] = depth.d5;
                d[6] = depth.d6;
                d[7] = depth.d7;
            }
        }
    }

    int16_t baseline[3];
    if(native_simulation_time_active()) {
        /* Extracting the quantized matrix is not an angular velocity. Remove
         * its identity round-trip error before integrating a source rotation. */
        for(unsigned at=0;at<9;++at)
            GAME_SET_OFF(u32, Matrix3L, MATRIX_TRANSFORM_PRODUCT, m00, 4*at, (uint32_t)((int32_t)GAME_GET_OFF(s16, ControlRecord, record, f80, 2*at)*16384));
        extract_transform_angles(baseline,NULL);
    }
    run->last_term = build_transform_product(record + 0x80, (uint16_t)d[0],
                                              (uint16_t)d[2], (uint16_t)d[4]);
    extract_transform_angles(run->transformed_angles, &run->transform);
    for (i = 0; i < 3; i++) {
        int angle=run->transformed_angles[i];
        if(native_simulation_time_active()) {
            angle+=GAME_GET_OFF(u16, ControlRecord, record, f66w, 2*i)-baseline[i];
            if(angle<0) angle+=28800;
            if(angle>=28800) angle-=28800;
        }
        run->angles[i]=(uint16_t)angle;
    }
    run->orientation_written = finish_record_matrix_angles(record, run->angles);
#ifndef FA18_AMIGA
    if(matrix_observer) matrix_observer(matrix_context,record,run,1);
#endif
}

int update_record_class30_matrix(gaddr record) {
    uint16_t angle = GAME_GET(ControlRecord, record, f6A);
    const uint16_t before=angle;
    int tracked = GAME_GET_AS(s16, ControlRecord, record, f4C) > 0 && !GAME_VAR_GET(Vars_C4, post_input_event);

    if (tracked) {
        int32_t elevation = GAME_GET_AS(s16, ControlRecord, record, f66w);
        int32_t azimuth = GAME_GET_AS(s16, ControlRecord, record, f68);
        if (!GAME_VAR_GET(Vars_C4, context_select)) {
            if (sw(angle) <= 0x3840) {
                angle = (uint16_t)(angle - 0x7D0);
                if (sw(angle) < 0) angle = 0;
            } else {
                angle = (uint16_t)(angle + 0x7D0);
                if (sw(angle) >= 0x7080) angle = 0;
            }
        } else {
            angle = 0;
        }
        angle=native_simulation_angle(record+0x6a,before,angle);
        GAME_SET(ControlRecord, record, f6A, angle);
        track_direction(&elevation, &azimuth, GAME_GET(ControlRecord, record, f3E),
                        GAME_GET_AS(s32, ControlRecord, record, f42), GAME_GET_AS(s32, ControlRecord, record, f46), 0x7D0);
        set_record_orientation(record, GAME_VAR_GET(Vars_C4, tracked_pitch), GAME_VAR_GET(Vars_C4, tracked_heading), angle);
    } else {
        set_record_orientation(record, GAME_GET(ControlRecord, record, f66w),
                               GAME_GET(ControlRecord, record, f68), angle);
    }
    return tracked;
}

static uint16_t half_capped_step(uint16_t distance) {
    int16_t step = sw(distance);
    if (step > 1) {
        step = (int16_t)(step >> 1);
        if (step > 0x50) step = 0x50;
    }
    return (uint16_t)step;
}

/* Bit 4 of the record's third byte asks the source to move its third angle
 * toward the nearest end of the half-turn interval. */
static uint16_t settle_third_angle(gaddr record, uint16_t angle) {
    uint8_t flags = GAME_GET(ControlRecord, record, f03);
    GAME_SET(ControlRecord, record, f03, (uint8_t)(flags & ~0x10u));
    if (!(flags & 0x10)) return angle;
    /* C2D70C replaces the extracted angle with the record's previous roll
     * before settling it. The unrequested path retains the extracted angle. */
    angle = GAME_GET(ControlRecord, record, f6A);
    if (angle == 0x3840) return angle;

    if (sw(angle) > 0x3840) {
        if (sw(angle) < 0x5460)
            angle = (uint16_t)(angle - half_capped_step((uint16_t)(angle - 0x3840)));
        else {
            angle = (uint16_t)(angle + half_capped_step((uint16_t)(0x7080 - angle)));
            if (sw(angle) >= 0x7080) angle = 0;
        }
    } else {
        if (sw(angle) > 0x1C20)
            angle = (uint16_t)(angle + half_capped_step((uint16_t)(0x3840 - angle)));
        else {
            angle = (uint16_t)(angle - half_capped_step(angle));
            if (sw(angle) < 0) angle = 0;
        }
    }
    return angle;
}

static uint16_t move_first_angle(uint16_t angle, uint16_t step) {
    if (sw(angle) > 0x3840) {
        angle = (uint16_t)(angle + step);
        if (sw(angle) >= 0x7080) angle = 0;
    } else {
        angle = (uint16_t)(angle - step);
        if (sw(angle) <= 0) angle = 0;
    }
    return angle;
}

static int16_t abs_word(int16_t value) {
    return value < 0 ? (int16_t)-value : value;
}

static void add_response_to_velocity(gaddr record) {
    uint8_t old = GAME_GET(ControlRecord, record, f03);
    gaddr velocity;
    int16_t delta;

    GAME_SET(ControlRecord, record, f03, (uint8_t)(old | 0x04u));
    if (!(old & 0x04u) && !GAME_GET(ControlRecord, record, f28)) return;
    velocity = record + ((old & 0x04u) ? 0x58 : 0x56);
    delta = GAME_VAR_GET(Vars_C3, matrix_side_zero_targets_0c);
    if (GAME_GET_AS(s16, Shape_w0, velocity, w0) < 0) delta = (int16_t)-delta;
    GAME_SET(Shape_w0, velocity, w0, (uint16_t)(GAME_GET(Shape_w0, velocity, w0) + native_simulation_delta(velocity,delta)));
}

static uint16_t speed_adjusted_first_angle(gaddr record, uint16_t old_first) {
    uint16_t speed = (uint16_t)(GAME_GET(ControlRecord, record, f26) +
                      (uint16_t)((int16_t)(0x50 - GAME_GET_AS(s16, ControlRecord, record, f26)) >> 2));
    uint16_t angle = (uint16_t)(old_first + speed);
    GAME_SET(ControlRecord, record, f56w, 0);
    speed=native_simulation_word(record+0x26,GAME_GET(ControlRecord, record, f26),speed);
    GAME_SET(ControlRecord, record, f26, speed);
    if (sw(angle) >= 0x7080) angle = 0;
    else if (sw(angle) < 0x3840 && sw(angle) > 0x12C0)
        angle = (uint16_t)(angle - 0x50);
    return angle;
}

int finish_record_matrix_angles(gaddr record, uint16_t angles[3]) {
    uint16_t old_first = GAME_GET(ControlRecord, record, f66w);
    uint8_t state = GAME_GET(ControlRecord, record, kind);
    uint8_t flags = GAME_GET(ControlRecord, record, f03);

    angles[2] = settle_third_angle(record, angles[2]);
    if (state == 10) angles[0] = move_first_angle(old_first, 0x50);
    else if (flags & 0x40) angles[0] = move_first_angle(old_first, 0xA0);
    else {
        if (GAME_VAR_GET(Vars_C4, record_updates_on) && !GAME_VAR_GET(Vars_C4, stream_mode) &&
            (GAME_GET(ControlRecord, record, status) & 0x02)) {
            angles[0] = speed_adjusted_first_angle(record, old_first);
            goto write_orientation;
        }
        if (GAME_VAR_GET(Vars_C4, record_updates_on) && !(flags & 0x80) &&
            (GAME_GET(ControlRecord, record, f62) & 0xF0) == 0x10) {
            int16_t half = (int16_t)(sw(old_first) >> 1);
            int16_t threshold;
            if (half < 0x1C20) {
                if (half > 0xE10) half = 0xE10;
                half = (int16_t)(half + 0x3840);
            }
            threshold = (int16_t)(0x4650 - half);
            threshold = (int16_t)(((uint32_t)(uint16_t)threshold * 0x6Cu) >> 8);
            threshold = (int16_t)(threshold + (int16_t)(((uint32_t)(uint16_t)(GAME_GET(ControlRecord, record, f22) >> 8) *
                                                        (uint16_t)threshold) >> 6));
            if (threshold < GAME_GET_AS(s16, ControlRecord, record, f6E)) {
                GAME_SET(ControlRecord, record, f26, 0);
                GAME_SET(ControlRecord, record, status, (uint8_t)(GAME_GET(ControlRecord, record, status) & ~0x04u));
            } else {
                GAME_SET(ControlRecord, record, status, (uint8_t)(GAME_GET(ControlRecord, record, status) | 0x04u));
                if (!(GAME_GET(ControlRecord, record, f56w) | GAME_GET_AS(u16, ControlRecord, record, f58) | GAME_GET(ControlRecord, record, f5A)) ||
                    (int16_t)(threshold >> 1) >= GAME_GET_AS(s16, ControlRecord, record, f6E)) {
                    angles[0] = speed_adjusted_first_angle(record, old_first);
                    goto write_orientation;
                }
            }
        }
        if (sw(old_first) > 0x1770 && sw(old_first) < 0x5910) {
            int16_t yaw_distance = abs_word((int16_t)(angles[1] - GAME_GET(ControlRecord, record, f68)));
            int yaw_far = yaw_distance > 0x4B0 && yaw_distance < 0x6BD0;
            int16_t roll_distance = abs_word((int16_t)(angles[2] - GAME_GET(ControlRecord, record, f6A)));
            if (yaw_far) yaw_distance = abs_word((int16_t)(yaw_distance - 0x3840));
            if (roll_distance > 0x4B0 && roll_distance < 0x6BD0) {
                roll_distance = abs_word((int16_t)(roll_distance - 0x3840));
                if (abs_word((int16_t)(roll_distance - yaw_distance)) >= 0x320) {
                    add_response_to_velocity(record);
                    return 0;
                }
            } else if (yaw_far) {
                add_response_to_velocity(record);
                return 0;
            }
        }
        GAME_SET(ControlRecord, record, f03, (uint8_t)(GAME_GET(ControlRecord, record, f03) & ~0x04u));
    }

write_orientation:
    for(unsigned i=0;i<3;++i) {
        const gaddr at=record+0x66+2*i;
        angles[i]=native_simulation_angle(at,GAME_GET(Shape_w0, at, w0),angles[i]);
    }
    set_record_orientation(record, angles[0], angles[1], angles[2]);
    return 1;
}
