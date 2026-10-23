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
#include "game/game_image.h"

#define ZOOM_MAXIMUM 0x80

void set_zoom_maximum(void) {
    native_game_image.page.c4.vars.zoom_flags = (uint8_t)(native_game_image.page.c4.vars.zoom_flags | 0x80);
    native_game_image.page.c4.vars.zoom_scale = ZOOM_MAXIMUM;
    native_game_image.page.c4.vars.display_update = 3;
}

#define FULL_TURN 0x7080   /* 360 degrees in 1/80 degree */
#define HALF_TURN 0x3840
#define QUARTER_TURN 0x1C20
#define THREE_QUARTERS 0x5460
#define PAN_STEP 0x1E0     /* 6 degrees */

void pan_view_from_keys(void) {
    int16_t pan, rotate;
    uint8_t keys;

    if (native_game_image.page.c4.vars.context_select == 0 || native_game_image.page.c4.vars.pause_a || native_game_image.page.c4.vars.context_started || native_game_image.page.c4.vars.context_state)
        return;
    pan = ((int16_t)native_game_image.page.c4.vars.view_pan);
    rotate = ((int16_t)native_game_image.page.c4.vars.view_rotate);
    if ((keys = native_game_image.page.c4.vars.stick_y) != 0) {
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
        native_game_image.page.c4.vars.view_pan = (int16_t)native_simulation_angle(((uint8_t *)&native_game_image.page.c4.vars.view_pan),native_game_image.page.c4.vars.view_pan,(uint16_t)pan);
    } else if ((keys = native_game_image.page.c4.vars.stick_x) != 0) {
        if (!(keys & 0x08)) {
            rotate = (int16_t)(rotate + PAN_STEP);
            if (rotate >= FULL_TURN) rotate = (int16_t)(rotate - FULL_TURN);
        } else {
            rotate = (int16_t)(rotate - PAN_STEP);
            if (rotate < 0) rotate = (int16_t)(rotate + FULL_TURN);
        }
        native_game_image.page.c4.vars.view_rotate = (int16_t)native_simulation_angle(((uint8_t *)&native_game_image.page.c4.vars.view_rotate),native_game_image.page.c4.vars.view_rotate,(uint16_t)rotate);
    }
}

void update_view_octant(void) {
    int16_t angle = native_game_image.page.c4.vars.context_select ? ((int16_t)native_game_image.page.c4.vars.view_rotate) : (int16_t)native_game_image.page.c4.vars.u5A8C.heading_angle;
    int8_t octant = 0;
    while (octant < 7 && angle >= (int16_t)((octant + 1) * 0xE10)) octant++;
    native_game_image.page.c4.vars.view_octant = (uint8_t)octant;
}

/* The record a context view follows: the viewed record, else a flagged
 * kind-$30 context record, else the player. */
static ControlRecord *followed_record(void) {
    int16_t offset = native_game_image.page.c4.vars.view_record;
    if (offset) return control_record_at((int32_t)offset);
    offset = ((int16_t)native_game_image.page.c4.vars.context_record);
    if ((control_record_at((int32_t)offset)->u00.s00.u00.s00.flags & 0x40)
        && control_record_at((int32_t)offset)->f62 == 0x30)
        return control_record_at((int32_t)offset);
    return player_record();
}

static int32_t turn_limit(void) {
    uint16_t view;
    if ((int8_t)native_game_image.page.c4.vars.context_started < 0) return -1;
    if (native_game_image.page.c4.vars.context_state) return 0x230;
    view = (uint16_t)(((uint16_t)native_game_image.page.c4.vars.view_record) | native_game_image.page.c4.vars.view_side);
    if (view == native_game_image.page.c4.vars.tracked_view) return 0x7D0;
    native_game_image.page.c4.vars.tracked_view = view;
    return -1;
}

/* A world coordinate relative to the observer's (SUB.L wraps). */
static int32_t relative(int32_t world, const GameLong *observer) {
    return (int32_t)((uint32_t)world - *observer);
}

static void follow_record(void) {
    ControlRecord *record = followed_record();
    int16_t ahead = (record->f62 & 0xF0) == 0x30 ? -4 : native_game_image.page.c4.vars.context_state == 6 ? 5 : 1;
    int32_t world[3], limit, pan, rotate;

    local_to_world(record, &record->inverse, 0, 0, ahead, world);
    limit = turn_limit();
    if (native_game_image.page.c4.vars.post_input_event) return;
    if (!native_game_image.page.c4.vars.context_smooth) limit = -1;
    pan = ((int16_t)native_game_image.page.c4.vars.view_pan);
    rotate = ((int16_t)native_game_image.page.c4.vars.view_rotate);
    track_direction(&pan, &rotate, relative(world[0], ((GameLong *)((uint8_t *)&native_game_image.observer.value + 0xC))), relative(world[1], ((GameLong *)((uint8_t *)&native_game_image.observer.value + 0x10))),
                    relative(world[2], ((GameLong *)((uint8_t *)&native_game_image.observer.value + 0x14))), limit);
    native_game_image.page.c4.vars.view_pan = native_game_image.page.c4.vars.tracked_pitch;
    native_game_image.page.c4.vars.view_rotate = native_game_image.page.c4.vars.tracked_heading;
}

int32_t view_pose_depth_factor(void) {
    int k;
    int32_t factor;
    two_angle_matrix(native_game_image.page.c4.vars.view_pan, native_game_image.page.c4.vars.view_rotate, (&native_game_image.view_angle_matrix.value));
    factor = scale_matrix_rows(&native_game_image.view_angle_matrix.value, (const int16_t *)&native_game_image.page.c4.vars.matrix_row_scales);
    y_rotation_matrix8(((int16_t)native_game_image.page.c4.vars.view_rotate), &native_game_image.list_matrix.value);
    for (k = 0; k < 3; k++) (*(int32_t *)((uint8_t *)&native_game_image.page.c4.vars.u5A88.attitude_a + (int32_t)(4 * k))) = (*(GameWord *)((uint8_t *)&((ControlRecord *)&native_game_image.page.c4.vars.control_records)->u66.s66.f66w + ((int32_t)(2 * k))));
    return factor;
}

int32_t aim_view_depth_factor(void) {
    if (native_game_image.page.c4.vars.context_started) follow_record();
    else pan_view_from_keys();
    return view_pose_depth_factor();
}

void aim_view(void) {
    (void)aim_view_depth_factor();
}

void set_observer_position(int32_t x, int32_t y, int32_t z) {
    native_game_image.observer.value.position_x = x;
    native_game_image.observer.value.position_y = y;
    native_game_image.observer.value.position_z = z;
    native_game_image.observer.value.offset_x = -(x & 0x3FFFFF);
    native_game_image.observer.value.offset_y = (int32_t)(0u - (uint32_t)y);
    native_game_image.observer.value.offset_z = -(z & 0x3FFFFF);
}

void start_position(int32_t out[3]) {
    out[0] = 0x10C00000;
    out[1] = 0x05000000;
    out[2] = 0x11400000;
}
