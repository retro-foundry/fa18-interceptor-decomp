/* Selected-fire record initialization ($C2374C-$C23A24). */
#include "flight/selected_fire.h"

#include "math/fixed_math.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

static uint32_t transformed(gaddr selected, gaddr table, int row) {
    uint32_t sum = 0;
    int column;
    for (column = 0; column < 3; ++column)
        sum += (uint32_t)((int32_t)rd_s16(GAME_ADDR(Shape_w0, table, w0) + (gaddr)(2 * column))
             * rd_s16(GAME_ADDR(ControlRecord, selected, f92) + (gaddr)(6 * row + 2 * column)));
    return (uint32_t)((int32_t)sum >> 6);
}

void consume_selected_fire_request(ControlRecord *destination, ControlRecord *selected) {
    gaddr mode = native_game_image.page.c1.vars.mode_table;
    gaddr pointer_source;
    gaddr pointer_target;
    gaddr offset_table;
    uint8_t record_class = selected->f63 & 0xF0u;
    uint8_t remaining = selected->f5F;
    uint8_t used, selector;
    int i;

    native_game_image.page.c4.vars.space_command_latch = 0;
    native_game_image.page.c4.vars.fire_record_pending = 1;
    if (native_game_image.page.c4.vars.u5B50.warning_causes & 0x4000u) {
        native_game_image.page.c4.vars.u5B50.warning_causes = native_game_image.page.c4.vars.u5B50.warning_causes & ~0x4000u;
        native_game_image.page.c4.vars.u5B54.event_bits = native_game_image.page.c4.vars.u5B54.event_bits | 8u;
    }
    used = record_class == 0x30u ? remaining & 15u : remaining & 0xF0u;
    if (!used) {
        destination->u00.s00.u00.s00.flags = destination->u00.s00.u00.s00.flags & (uint8_t)~0x40u;
        return;
    }
    if ((uint16_t)(CONTROL_ADDR(selected) - CONTROL_RECORDS) == ((uint16_t)native_game_image.page.c4.vars.view_record)) {
        native_game_image.page.c4.vars.fire_alert_countdown = 8;
        native_game_image.page.c4.vars.fire_state = 0xFB;
    }
    for (i = 0; i < 41; ++i) wr_u32(GAME_ADDR(ControlRecord, CONTROL_ADDR(destination), u00.f00l) + (gaddr)(4 * i), rd_u32(GAME_ADDR(ControlRecord, CONTROL_ADDR(selected), u00.f00l) + (gaddr)(4 * i)));
    destination->u04.s04.u04.s04.kind = 0;

    if (record_class == 0x30u) {
        destination->f62 = 1;
        pointer_source = SCENE_POINTER_TABLE + 0x14u;
        if (CONTROL_ADDR(selected) == CONTROL_RECORDS) {
            Shape_w3E_w42 *mode_ref = GAME_REF(Shape_w3E_w42, mode);
        mode_ref->w3E = (uint16_t)(mode_ref->w3E + 1);
            native_game_image.page.c4.vars.mode_table_changed = 1;
        }
        selector = (uint8_t)((remaining & 15u) - 1u);
        used = (uint8_t)(selector + 2u);
        remaining = (remaining & 0xF0u) | selector;
    } else {
        destination->f62 = 0;
        pointer_source = SCENE_POINTER_TABLE;
        if (CONTROL_ADDR(selected) == CONTROL_RECORDS) {
            Shape_w3E_w42 *mode_ref2 = GAME_REF(Shape_w3E_w42, mode);
        mode_ref2->w42 = (uint16_t)(mode_ref2->w42 + 1);
            native_game_image.page.c4.vars.mode_table_changed = 1;
        }
        selector = (uint8_t)((remaining & 0xF0u) - 0x10u);
        used = selector >> 4;
        remaining = (remaining & 15u) | selector;
    }
    pointer_target = SCENE_POINTERS + (gaddr)(int32_t)(int16_t)(((int16_t)native_game_image.page.c4.vars.u59B4.stream_mode) * 20);
    for (i = 0; i < 5; ++i)
        wr_u32(GAME_ADDR(Shape_l0, pointer_target, l0) + (gaddr)(4 * i), rd_u32(GAME_ADDR(Shape_l0, pointer_source, l0) + (gaddr)(4 * i)));
    destination->u56.s56.f56w = 0;
    destination->u56.s56.f58 = 0;
    destination->f5A = 0;
    destination->f64 = 0;
    destination->u00.s00.u02.s02.f03 = destination->u00.s00.u02.s02.f03 & (uint8_t)~4u;
    selected->f5F = remaining;
    native_game_image.page.c4.vars.stores_redraws = 3;
    native_game_image.page.c4.vars.weapon_redraws = 3;

    offset_table = selected->f62 == 0x10u ? 0xC23A32u : 0xC23A56u;
    offset_table += (gaddr)(6u * used);
    destination->u14.position_x = destination->u14.position_x + transformed(CONTROL_ADDR(selected), offset_table, 0);
    destination->position_y = ((uint32_t)destination->position_y) + transformed(CONTROL_ADDR(selected), offset_table, 1);
    destination->position_z = destination->position_z + transformed(CONTROL_ADDR(selected), offset_table, 2);
    destination->f4C = destination->f62 ? 0xC8u : 0x96u;
    destination->f26 = 0x14;
    destination->u00.s00.u00.head = destination->u00.s00.u00.head | 0x11C2u;
    destination->f76 = 0;
    if (destination->u00.s00.u02.f02w & 0x80u) destination->f42 = 0;
    destination->u00.s00.u02.f02w = destination->u00.s00.u02.f02w & (uint16_t)~0x80u;
    destination->u2C.s2C.view_a = 0xFFFFu;
    native_game_image.page.c4.vars.update_mask = 0x8Cu;
    destination->view_link = selected->view_link;

    if ((destination->f62 & 0xF0u) == 0x30u) {
        int16_t x = ((int16_t)selected->f94) >> 2;
        int16_t y = ((int16_t)selected->f9A) >> 2;
        int16_t z = ((int16_t)selected->fA0) >> 2;
        if (destination->f62 != 0x30u) {
            x = (int16_t)-x;
            y = (int16_t)-y;
            z = (int16_t)-z;
        }
        normalize_vector(0x3C0, x, y, z);
        destination->f3E = ((uint32_t)destination->f3E) + (int32_t)native_game_image.normalized.value.u00.s00.x;
        destination->f42 = destination->f42 + (int32_t)native_game_image.normalized.value.u00.s00.y;
        destination->f46 = destination->f46 + (int32_t)native_game_image.normalized.value.z;
        destination->f4C = 0xFFECu;
    }
}
