/* View zoom, panning and aiming. */
#include "render/view.h"

#include "math/fixed_math.h"
#include "game/globals.h"
#include "math/matrix.h"
#include "game/memory.h"
#include "flight/tracking.h"
#include "flight/simulation_time.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"

#define ZOOM_MAXIMUM 0x80

void set_zoom_maximum(void) {
    GAME_VAR_SET(Vars_C4, zoom_flags, (uint8_t)(GAME_VAR_GET(Vars_C4, zoom_flags) | 0x80));
    GAME_VAR_SET(Vars_C4, zoom_scale, ZOOM_MAXIMUM);
    GAME_VAR_SET(Vars_C4, display_update, 3);
}

#define FULL_TURN 0x7080   /* 360 degrees in 1/80 degree */
#define HALF_TURN 0x3840
#define QUARTER_TURN 0x1C20
#define THREE_QUARTERS 0x5460
#define PAN_STEP 0x1E0     /* 6 degrees */

void pan_view_from_keys(void) {
    int16_t pan, rotate;
    uint8_t keys;

    if (GAME_VAR_GET(Vars_C4, context_select) == 0 || GAME_VAR_GET(Vars_C4, pause_a) || GAME_VAR_GET(Vars_C4, context_started) || GAME_VAR_GET(Vars_C4, context_state))
        return;
    pan = GAME_VAR_GET_AS(s16, Vars_C4, view_pan);
    rotate = GAME_VAR_GET_AS(s16, Vars_C4, view_rotate);
    if ((keys = GAME_VAR_GET(Vars_C4, stick_y)) != 0) {
        if (!(keys & 0x20)) {
            if (pan >= HALF_TURN) {
                pan = (int16_t)(pan + PAN_STEP);
                if (pan >= FULL_TURN) pan = (int16_t)(pan - FULL_TURN);
            } else {
                pan = (int16_t)(pan + PAN_STEP);
                if (pan >= QUARTER_TURN) return;
            }
        } else {
            if (pan >= HALF_TURN) {
                pan = (int16_t)(pan - PAN_STEP);
                if (pan <= THREE_QUARTERS) return;
            } else {
                pan = (int16_t)(pan - PAN_STEP);
                if (pan < 0) pan = (int16_t)(pan + FULL_TURN);
            }
        }
        GAME_VAR_SET(Vars_C4, view_pan, (int16_t)native_simulation_angle(VIEW_PAN,GAME_VAR_GET(Vars_C4, view_pan),(uint16_t)pan));
    } else if ((keys = GAME_VAR_GET(Vars_C4, stick_x)) != 0) {
        if (!(keys & 0x08)) {
            rotate = (int16_t)(rotate + PAN_STEP);
            if (rotate >= FULL_TURN) rotate = (int16_t)(rotate - FULL_TURN);
        } else {
            rotate = (int16_t)(rotate - PAN_STEP);
            if (rotate < 0) rotate = (int16_t)(rotate + FULL_TURN);
        }
        GAME_VAR_SET(Vars_C4, view_rotate, (int16_t)native_simulation_angle(VIEW_ROTATE,GAME_VAR_GET(Vars_C4, view_rotate),(uint16_t)rotate));
    }
}

void update_view_octant(void) {
    int16_t angle = GAME_VAR_GET(Vars_C4, context_select) ? GAME_VAR_GET_AS(s16, Vars_C4, view_rotate) : (int16_t)GAME_VAR_GET(Vars_C4, heading_angle);
    int8_t octant = 0;
    while (octant < 7 && angle >= (int16_t)((octant + 1) * 0xE10)) octant++;
    GAME_VAR_SET(Vars_C4, view_octant, (uint8_t)octant);
}

/* The record a context view follows: the viewed record, else a flagged
 * kind-$30 context record, else the player. */
static gaddr followed_record(void) {
    int16_t offset = GAME_VAR_GET(Vars_C4, view_record);
    if (offset) return CONTROL_RECORDS + (gaddr)(int32_t)offset;
    offset = GAME_VAR_GET_AS(s16, Vars_C4, context_record);
    if ((GAME_GET_OFF(u8, ControlRecord, CONTROL_RECORDS, f00b, (gaddr)(int32_t)offset + 1) & 0x40)
        && GAME_GET_OFF(u8, ControlRecord, CONTROL_RECORDS, f00b, (gaddr)(int32_t)offset + 0x62) == 0x30)
        return CONTROL_RECORDS + (gaddr)(int32_t)offset;
    return CONTROL_RECORDS;
}

static int32_t turn_limit(void) {
    uint16_t view;
    if ((int8_t)GAME_VAR_GET(Vars_C4, context_started) < 0) return -1;
    if (GAME_VAR_GET(Vars_C4, context_state)) return 0x230;
    view = (uint16_t)(GAME_VAR_GET_AS(u16, Vars_C4, view_record) | GAME_VAR_GET(Vars_C4, view_side));
    if (view == GAME_VAR_GET(Vars_C4, tracked_view)) return 0x7D0;
    GAME_VAR_SET(Vars_C4, tracked_view, view);
    return -1;
}

/* A world coordinate relative to the observer's (SUB.L wraps). */
static int32_t relative(int32_t world, gaddr observer) {
    return (int32_t)((uint32_t)world - GAME_GET(Shape_l0, observer, l0));
}

static void follow_record(void) {
    gaddr record = followed_record();
    int16_t ahead = (GAME_GET(ControlRecord, record, f62) & 0xF0) == 0x30 ? -4 : GAME_VAR_GET(Vars_C4, context_state) == 6 ? 5 : 1;
    int32_t world[3], limit, pan, rotate;

    local_to_world(record, record + RECORD_INVERSE, 0, 0, ahead, world);
    limit = turn_limit();
    if (GAME_VAR_GET(Vars_C4, post_input_event)) return;
    if (!GAME_VAR_GET(Vars_C4, context_smooth)) limit = -1;
    pan = GAME_VAR_GET_AS(s16, Vars_C4, view_pan);
    rotate = GAME_VAR_GET_AS(s16, Vars_C4, view_rotate);
    track_direction(&pan, &rotate, relative(world[0], OBSERVER + 0xC), relative(world[1], OBSERVER + 0x10),
                    relative(world[2], OBSERVER + 0x14), limit);
    GAME_VAR_SET(Vars_C4, view_pan, GAME_VAR_GET(Vars_C4, tracked_pitch));
    GAME_VAR_SET(Vars_C4, view_rotate, GAME_VAR_GET(Vars_C4, tracked_heading));
}

int32_t view_pose_depth_factor(void) {
    int k;
    int32_t factor;
    two_angle_matrix(GAME_VAR_GET(Vars_C4, view_pan), GAME_VAR_GET(Vars_C4, view_rotate), VIEW_ANGLE_MATRIX);
    factor = scale_matrix_rows(VIEW_ANGLE_MATRIX, MATRIX_ROW_SCALES);
    y_rotation_matrix8(GAME_VAR_GET_AS(s16, Vars_C4, view_rotate), LIST_MATRIX);
    for (k = 0; k < 3; k++) GAME_VAR_SET_OFF(s32, Vars_C4, attitude_a, (gaddr)(4 * k), GAME_GET_OFF(s16, ControlRecord, CONTROL_RECORDS, f66w, (gaddr)(2 * k)));
    return factor;
}

int32_t aim_view_depth_factor(void) {
    if (GAME_VAR_GET(Vars_C4, context_started)) follow_record();
    else pan_view_from_keys();
    return view_pose_depth_factor();
}

void aim_view(void) {
    (void)aim_view_depth_factor();
}

void set_observer_position(int32_t x, int32_t y, int32_t z) {
    GAME_SET(Observer, OBSERVER, position_x, x);
    GAME_SET(Observer, OBSERVER, position_y, y);
    GAME_SET(Observer, OBSERVER, position_z, z);
    GAME_SET(Observer, OBSERVER, offset_x, -(x & 0x3FFFFF));
    GAME_SET(Observer, OBSERVER, offset_y, (int32_t)(0u - (uint32_t)y));
    GAME_SET(Observer, OBSERVER, offset_z, -(z & 0x3FFFFF));
}

void start_position(int32_t out[3]) {
    out[0] = 0x10C00000;
    out[1] = 0x05000000;
    out[2] = 0x11400000;
}
