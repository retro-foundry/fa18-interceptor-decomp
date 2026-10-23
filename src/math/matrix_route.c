/* Selected control-record matrix route ($C2DB18). */
#include "math/matrix_route.h"

#include "math/fixed_math.h"
#include "game/globals.h"
#include "math/matrix.h"
#include "game/memory.h"

#include "render/view.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"


static void record_angles(ControlRecord *record, uint16_t tuple[3]) {
    tuple[0] = record->u66.s66.f66w;
    tuple[1] = record->u66.s66.f68;
    tuple[2] = record->f6A;
}

static void publish_angles(const uint16_t tuple[3]) {
    int i;
    for (i = 0; i < 3; ++i)
        native_game_image.page.c4.vars.u5A88.attitude[i] = (int16_t)tuple[i]; /* C2DB9E's MOVEM.W sign extends before C2DBA4's long stores. */
}

void dispatch_matrix_route(void (*view_route)(void), void (*record_route)(void)) {
    if (native_game_image.page.c4.vars.context_select) {
        if (view_route) view_route();
        else aim_view();
    } else {
        if (record_route) record_route();
        else update_control_record_matrix_route(0);
    }
}

void update_control_record_matrix_route(const MatrixRouteHooks *hooks) {
    ControlRecord *record = control_record_at((int32_t)native_game_image.page.c4.vars.view_record);
    uint16_t tuple[3] = {0, 0, 0};
    int8_t mode = ((int8_t)native_game_image.page.c4.vars.view_mode);
    uint8_t record_class = record->f62 & 0xF0u;
    int generate = 1;

    y_rotation_matrix8(((int16_t)record->u66.s66.f68), &native_game_image.list_matrix.value);
    if (!native_game_image.page.c4.vars.context_select) {
        record_angles(record, tuple);
        rotation_matrix8(tuple[0], tuple[1], tuple[2], (&native_game_image.display_candidate_matrix_wide.value));
    }
    tuple[0] = tuple[1] = tuple[2] = 0;

    if (mode == 0 && record_class != 0x30) {
        int8_t selector = native_game_image.page.c4.vars.matrix_route_selector;
        if (selector <= 1) {
            record_angles(record, tuple);
            publish_angles(tuple);
            generate = 0;
        } else {
            tuple[1] = selector == 2 ? 0x6E00 : 0x0280;
        }
    } else if (mode <= 11) {
        const WordTable *table = ((record_class == 0x30) ? (WordTable *)((uint8_t *)&native_game_image.matrix_route_special_table.at[0]) : (WordTable *)((uint8_t *)&native_game_image.matrix_route_table.at[0]));
        int16_t index = mode == 0 ? 11 : (int16_t)((int16_t)mode - 1);
        tuple[0] = (uint16_t)table->w[index * 3];
        tuple[1] = (uint16_t)table->w[index * 3 + 1];
        tuple[2] = (uint16_t)table->w[index * 3 + 2];
    } else if (record_class == 0x30) {
        int8_t shifted = (int8_t)(mode - 11);
        int16_t heading = ((int16_t)record->u66.s66.f66w);
        int in_band = heading > 0x19F0 && heading < 0x1E50;
        tuple[0] = shifted == 1 ? (in_band ? 0x3610 : 0x3840)
                                : (in_band ? 0x0230 : 0);
    } else {
        int8_t shifted = (int8_t)(mode - 11);
        int16_t heading = ((int16_t)record->u66.s66.f66w);
        int in_band = heading >= 0x0230 && heading < 0x6E50;
        tuple[0] = shifted == 1 ? (in_band ? 0x5460 : 0x5690)
                                : (in_band ? 0x1C20 : 0x19F0);
    }

    if (generate) {
        int16_t result[3];
        rotation_matrix8(tuple[0], tuple[1], tuple[2], (&native_game_image.camera_matrix.value));
        scale_matrix_rows((&native_game_image.camera_matrix.value), (const int16_t *)&native_game_image.page.c4.vars.matrix_row_scales);
        build_transform_product(&record->orientation, tuple[0], tuple[1], tuple[2]);
        extract_transform_angles(result, 0);
        if (hooks && hooks->after_transform) hooks->after_transform(hooks->context);
        native_game_image.page.c4.vars.u5A88.attitude_a = result[0];
        native_game_image.page.c4.vars.u5A88.v.u5A8C.heading_angle = result[1];
        native_game_image.page.c4.vars.u5A88.v.u5A90.attitude_b = result[2];
    }
    rotation_matrix8(native_game_image.page.c4.vars.u5A88.s5A88.display_mode_zero_threshold, native_game_image.page.c4.vars.u5A88.v.u5A8C.s5A8C.heading_angle_02, native_game_image.page.c4.vars.u5A88.v.u5A90.s5A90.display_selection_threshold, (&native_game_image.view_angle_matrix.value));
    if (hooks && hooks->before_final_scale) hooks->before_final_scale(hooks->context);
    scale_matrix_rows(&native_game_image.view_angle_matrix.value, (const int16_t *)&native_game_image.page.c4.vars.matrix_row_scales);
}
