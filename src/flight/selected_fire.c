/* Selected-fire record initialization ($C2374C-$C23A24). */
#include "flight/selected_fire.h"

#include "math/fixed_math.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"

static uint32_t transformed(gaddr selected, gaddr table, int row) {
    uint32_t sum = 0;
    int column;
    for (column = 0; column < 3; ++column)
        sum += (uint32_t)((int32_t)GAME_GET_OFF(s16, Shape_w0, table, w0, (gaddr)(2 * column))
             * GAME_GET_OFF(s16, ControlRecord, selected, f92, (gaddr)(6 * row + 2 * column)));
    return (uint32_t)((int32_t)sum >> 6);
}

void consume_selected_fire_request(gaddr destination, gaddr selected) {
    gaddr mode = GAME_VAR_GET(Vars_C1, mode_table), pointer_source, pointer_target, offset_table;
    uint8_t record_class = GAME_GET(ControlRecord, selected, f63) & 0xF0u;
    uint8_t remaining = GAME_GET(ControlRecord, selected, f5F);
    uint8_t used, selector;
    int i;

    GAME_VAR_SET(Vars_C4, space_command_latch, 0);
    GAME_VAR_SET(Vars_C4, fire_record_pending, 1);
    if (GAME_VAR_GET(Vars_C4, warning_causes) & 0x4000u) {
        GAME_VAR_SET(Vars_C4, warning_causes, GAME_VAR_GET(Vars_C4, warning_causes) & ~0x4000u);
        GAME_VAR_SET(Vars_C4, event_bits, GAME_VAR_GET(Vars_C4, event_bits) | 8u);
    }
    used = record_class == 0x30u ? remaining & 15u : remaining & 0xF0u;
    if (!used) {
        GAME_SET(ControlRecord, destination, flags, GAME_GET(ControlRecord, destination, flags) & (uint8_t)~0x40u);
        return;
    }
    if ((uint16_t)(selected - CONTROL_RECORDS) == GAME_VAR_GET_AS(u16, Vars_C4, view_record)) {
        GAME_VAR_SET(Vars_C4, fire_alert_countdown, 8);
        GAME_VAR_SET(Vars_C4, fire_state, 0xFB);
    }
    for (i = 0; i < 41; ++i) GAME_SET_OFF(u32, ControlRecord, destination, f00l, (gaddr)(4 * i), GAME_GET_OFF(u32, ControlRecord, selected, f00l, (gaddr)(4 * i)));
    GAME_SET(ControlRecord, destination, kind, 0);

    if (record_class == 0x30u) {
        GAME_SET(ControlRecord, destination, f62, 1);
        pointer_source = SCENE_POINTER_TABLE + 0x14u;
        if (selected == CONTROL_RECORDS) {
            GAME_SET(Shape_w3E_w42, mode, w3E, (uint16_t)(GAME_GET(Shape_w3E_w42, mode, w3E) + 1));
            GAME_VAR_SET(Vars_C4, mode_table_changed, 1);
        }
        selector = (uint8_t)((remaining & 15u) - 1u);
        used = (uint8_t)(selector + 2u);
        remaining = (remaining & 0xF0u) | selector;
    } else {
        GAME_SET(ControlRecord, destination, f62, 0);
        pointer_source = SCENE_POINTER_TABLE;
        if (selected == CONTROL_RECORDS) {
            GAME_SET(Shape_w3E_w42, mode, w42, (uint16_t)(GAME_GET(Shape_w3E_w42, mode, w42) + 1));
            GAME_VAR_SET(Vars_C4, mode_table_changed, 1);
        }
        selector = (uint8_t)((remaining & 0xF0u) - 0x10u);
        used = selector >> 4;
        remaining = (remaining & 15u) | selector;
    }
    pointer_target = SCENE_POINTERS + (gaddr)(int32_t)(int16_t)(GAME_VAR_GET_AS(s16, Vars_C4, stream_mode) * 20);
    for (i = 0; i < 5; ++i)
        GAME_SET_OFF(u32, Shape_l0, pointer_target, l0, (gaddr)(4 * i), GAME_GET_OFF(u32, Shape_l0, pointer_source, l0, (gaddr)(4 * i)));
    GAME_SET(ControlRecord, destination, f56w, 0);
    GAME_SET(ControlRecord, destination, f58, 0);
    GAME_SET(ControlRecord, destination, f5A, 0);
    GAME_SET(ControlRecord, destination, f64, 0);
    GAME_SET(ControlRecord, destination, f03, GAME_GET(ControlRecord, destination, f03) & (uint8_t)~4u);
    GAME_SET(ControlRecord, selected, f5F, remaining);
    GAME_VAR_SET(Vars_C4, stores_redraws, 3);
    GAME_VAR_SET(Vars_C4, weapon_redraws, 3);

    offset_table = GAME_GET(ControlRecord, selected, f62) == 0x10u ? 0xC23A32u : 0xC23A56u;
    offset_table += (gaddr)(6u * used);
    GAME_SET(ControlRecord, destination, position_x, GAME_GET(ControlRecord, destination, position_x) + transformed(selected, offset_table, 0));
    GAME_SET(ControlRecord, destination, position_y, GAME_GET_AS(u32, ControlRecord, destination, position_y) + transformed(selected, offset_table, 1));
    GAME_SET(ControlRecord, destination, position_z, GAME_GET(ControlRecord, destination, position_z) + transformed(selected, offset_table, 2));
    GAME_SET(ControlRecord, destination, f4C, GAME_GET(ControlRecord, destination, f62) ? 0xC8u : 0x96u);
    GAME_SET(ControlRecord, destination, f26, 0x14);
    GAME_SET(ControlRecord, destination, head, GAME_GET(ControlRecord, destination, head) | 0x11C2u);
    GAME_SET(ControlRecord, destination, f76, 0);
    if (GAME_GET(ControlRecord, destination, f02w) & 0x80u) GAME_SET(ControlRecord, destination, f42, 0);
    GAME_SET(ControlRecord, destination, f02w, GAME_GET(ControlRecord, destination, f02w) & (uint16_t)~0x80u);
    GAME_SET(ControlRecord, destination, view_a, 0xFFFFu);
    GAME_VAR_SET(Vars_C4, update_mask, 0x8Cu);
    GAME_SET(ControlRecord, destination, view_link, GAME_GET(ControlRecord, selected, view_link));

    if ((GAME_GET(ControlRecord, destination, f62) & 0xF0u) == 0x30u) {
        int16_t x = GAME_GET_AS(s16, ControlRecord, selected, f94) >> 2;
        int16_t y = GAME_GET_AS(s16, ControlRecord, selected, f9A) >> 2;
        int16_t z = GAME_GET_AS(s16, ControlRecord, selected, fA0) >> 2;
        if (GAME_GET(ControlRecord, destination, f62) != 0x30u) {
            x = (int16_t)-x;
            y = (int16_t)-y;
            z = (int16_t)-z;
        }
        normalize_vector(0x3C0, x, y, z);
        GAME_SET(ControlRecord, destination, f3E, GAME_GET_AS(u32, ControlRecord, destination, f3E) + (int32_t)GAME_GET(Point3, NORMALIZED, x));
        GAME_SET(ControlRecord, destination, f42, GAME_GET(ControlRecord, destination, f42) + (int32_t)GAME_GET(Point3, NORMALIZED, y));
        GAME_SET(ControlRecord, destination, f46, GAME_GET(ControlRecord, destination, f46) + (int32_t)GAME_GET(Point3, NORMALIZED, z));
        GAME_SET(ControlRecord, destination, f4C, 0xFFECu);
    }
}
