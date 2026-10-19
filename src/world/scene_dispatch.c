/* The scene template stream and its control-record creation ($C28B34). */
#include "world/scene_dispatch.h"

#include "game/globals.h"
#include "math/matrix.h"
#include "flight/control_records.h"
#include "math/fixed_math.h"
#include "cockpit/numbers.h"
#include "game/stages.h"
#include "flight/record_layouts.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"

static int16_t record_offset(uint16_t index) {
    return (int16_t)(uint16_t)(index << 9);
}

static uint8_t template_kind(gaddr descriptor) {
    int16_t selector = GAME_GET(Shape_w0_w2_w4_b6, descriptor, w0);
    uint16_t offset;

    if (selector >= 0) selector = (selector & 0x4000) ? GAME_GET(Shape_w0_w2_w4_b6, descriptor, w2) : GAME_GET(Shape_w0_w2_w4_b6, descriptor, w4);
    offset = (uint16_t)selector & 0x0FFFu;
    return GAME_GET_OFF(u8, Shape_w0_w2_w4_b6, descriptor, b6, offset) & 15u;
}

static int16_t adjustment(uint16_t bits, int shift, uint8_t sign_bit) {
    int16_t value = (int16_t)((bits >> shift) & 3u);
    if (GAME_VAR_GET(Vars_C4, scene_dispatch_bits_01) & sign_bit) value = (int16_t)-value;
    return value;
}

static gaddr geometry(gaddr table, uint16_t offset) {
    return table + (gaddr)(int32_t)GAME_GET_OFF(s16, Shape_w0, table, w0, (gaddr)(int32_t)(int16_t)offset);
}

static void record_components(gaddr record, int16_t x, int16_t z, int16_t dx, int16_t dz, int32_t height) {
    uint32_t x_fixed = ((uint32_t)(int32_t)x<<22)+((uint32_t)(int32_t)dx<<8);
    uint32_t z_fixed = ((uint32_t)(int32_t)z<<22)+((uint32_t)(int32_t)dz<<8);

    GAME_SET(ControlRecord, record, cell_x, x);
    GAME_SET(ControlRecord, record, cell_z, z);
    GAME_SET(ControlRecord, record, x_fraction, dx);
    GAME_SET(ControlRecord, record, z_fraction, dz);
    GAME_SET(ControlRecord, record, height, height);
    GAME_SET(ControlRecord, record, position_x, x_fixed);
    GAME_SET(ControlRecord, record, position_y, (uint32_t)height << 8);
    GAME_SET(ControlRecord, record, position_z, z_fixed);
}

static void create_record(gaddr record, uint8_t type, uint8_t index, uint8_t kind,
                          uint16_t source_word, uint16_t flags, gaddr parameters, int8_t previous_status) {
    int16_t x = GAME_GET(ViewParams, parameters, a), z = GAME_GET(ViewParams, parameters, b);
    int16_t dx = GAME_GET(ViewParams, parameters, c), dz = GAME_GET(ViewParams, parameters, d);
    int32_t height = GAME_GET(ViewParams, parameters, e);
    int i;

    for (i = 0; i < 41; i++) GAME_SET_OFF(u32, ControlRecord, record, f00l, (gaddr)(4 * i), 0);
    GAME_SET(ControlRecord, record, detail_shift, kind);
    GAME_SET(ControlRecord, record, f62, type);
    GAME_SET(ControlRecord, record, f5E, index);
    GAME_SET(ControlRecord, record, f3A, (uint8_t)((source_word >> 8) & 0x7Fu));
    if (flags & 0x8000u) GAME_SET(ControlRecord, record, flags, GAME_GET(ControlRecord, record, flags) | 8u);
    else if ((type & 0xF0u) == 0x10u)
        GAME_VAR_SET(Vars_C4, scene_dispatch_created, (uint8_t)(GAME_VAR_GET(Vars_C4, scene_dispatch_created) + 1));
    if (flags & 0x4000u) GAME_SET(ControlRecord, record, kind, 8);
    if (flags & 0x2000u) GAME_SET(ControlRecord, record, flags, GAME_GET(ControlRecord, record, flags) | 1u);

    if (flags & 0x1000u) {
        int16_t add_x, add_z;
        if (GAME_VAR_GET(Vars_C4, sequence_flag)) {
            add_x = GAME_VAR_GET(Vars_C4, scene_dispatch_shift_x);
            add_z = GAME_VAR_GET(Vars_C4, scene_dispatch_shift_z);
        } else {
            uint16_t bits = GAME_VAR_GET(Vars_C4, scene_dispatch_bits);
            add_x = adjustment(bits, 1, 0x10u);
            add_z = adjustment(bits, 2, 0x20u);
            GAME_VAR_SET(Vars_C4, scene_dispatch_shift_x, add_x);
            GAME_VAR_SET(Vars_C4, scene_dispatch_shift_z, add_z);
        }
        if (flags & 0x80u) {
            add_x = (int16_t)(add_x >> 1);
            add_z = (int16_t)(add_z >> 1);
        }
        x = (int16_t)(x + add_x);
        z = (int16_t)(z + add_z);
    }

    GAME_SET(ControlRecord, record, zone, (uint8_t)(previous_status + 1));
    GAME_SET(ControlRecord, record, f7A, 3);
    if ((type & 0xF0u) != 0x20u) GAME_SET(ControlRecord, record, head, (uint16_t)(GAME_GET(ControlRecord, record, head) | 0x1080u));

    if ((int16_t)source_word < 0) {
        uint16_t selector = source_word & 0x7F00u;
        if (selector) {
            gaddr at = geometry(VIEW_PARAMETER_TABLE, (uint16_t)(selector >> 7));
            for (i = 0; i < 4; i++) GAME_SET_OFF(u16, ControlRecord, record, view_a, (gaddr)(2 * i), GAME_GET_OFF(u16, ViewParams, at, a, (gaddr)(2 * i)));
            GAME_SET(ControlRecord, record, view_e, GAME_GET(ViewParams, at, e));
        }
        GAME_SET(ControlRecord, record, view_link, 0xFF);
    } else {
        GAME_SET(ControlRecord, record, view_a, x);
        GAME_SET(ControlRecord, record, view_b, z);
        GAME_SET(ControlRecord, record, view_c, dx);
        GAME_SET(ControlRecord, record, view_d, dz);
        GAME_SET(ControlRecord, record, view_e, height);
        GAME_SET(ControlRecord, record, view_link, (uint8_t)((source_word >> 8) | 0x80u));
    }

    if (height) {
        GAME_SET(ControlRecord, record, f7C, (uint8_t)(GAME_GET(ControlRecord, record, f7C) | 0xE0u));
        GAME_SET(ControlRecord, record, f6C, 0x2000);
        GAME_SET(ControlRecord, record, f6E, 0x2000);
    }
    GAME_SET(ControlRecord, record, head, (uint16_t)((GAME_GET(ControlRecord, record, head) | 0x0140u) & 0x7FFFu));
    GAME_SET(ControlRecord, record, f5F, 0x44);
    GAME_SET(ControlRecord, record, f60, 0x1F4);
    GAME_SET(ControlRecord, record, f72, 0x0061A800u);
    GAME_SET(ControlRecord, record, f63, 0x3D);
    GAME_SET(ControlRecord, record, f71, 0xFF);
    GAME_SET(ControlRecord, record, f64, 0x06);
    GAME_SET(ControlRecord, record, f64, 0x10);
    record_components(record, x, z, dx, dz, height);
    set_record_orientation(record, 0, 0, 0);
}

int dispatch_scene_records(gaddr stream, uint16_t count, int8_t previous_status) {
    uint32_t remaining = (uint32_t)count + 1u;
    int status = previous_status;

    while (remaining--) {
        int8_t incoming_status = previous_status;
        int16_t template_offset = GAME_GET(Shape_wn4_w0_w2_w4_w8, stream, w0);
        uint8_t type = (uint8_t)GAME_GET(Shape_wn4_w0_w2_w4_w8, stream, w2);
        uint16_t source_word = GAME_GET(Shape_wn4_w0_w2_w4_w8, stream, w4);
        uint16_t flags = GAME_GET(Shape_wn4_w0_w2_w4_w8, stream, w8);
        uint8_t index = (uint8_t)(source_word & 0x7Fu);
        gaddr record = CONTROL_RECORDS + (gaddr)(int32_t)record_offset(index);
        gaddr pointers, descriptor, parameters;
        uint8_t kind;
        int i;

        stream += 10;
        status = -1;
        previous_status = -1;
        if ((flags & 0x0F00u) && (uint8_t)((flags >> 8) & 15u) != GAME_VAR_GET(Vars_C4, mode_select)) continue;
        if (GAME_GET(ControlRecord, record, flags) & 0x40u) continue;

        pointers = SCENE_POINTERS + (gaddr)(20u * index);
        for (i = 0; i < 5; i++) GAME_SET_OFF(u32, Shape_l0_l4, pointers, l0, (gaddr)(4 * i), GAME_VAR_GET_OFF(u32, Vars_C2, scene_pointer_table, (gaddr)(int32_t)template_offset + (gaddr)(4 * i)));
        descriptor = GAME_GET(Shape_l0_l4, pointers, l4);
        kind = template_kind(descriptor);
        if (GAME_VAR_GET_AS(s8, Vars_C4, scene_dispatch_admitted) <= GAME_VAR_GET_AS(s8, Vars_C4, scene_dispatch_created)) continue;
        if (GAME_GET(ControlRecord, record, f62) == 0x15 && GAME_GET(ControlRecord, record, cell_x)) continue;
        if (GAME_GET(ControlRecord, record, flags) & 0x40u) continue;

        parameters = geometry(VIEW_PARAMETER_TABLE, GAME_GET(Shape_wn4_w0_w2_w4_w8, stream, wn4));
        create_record(record, type, index, kind, source_word, flags, parameters, incoming_status);
        status = 0;
        previous_status = 0;
    }
    return status;
}

int initialize_scene_record(gaddr stream) {
    int status = dispatch_scene_records(stream, 0, -2);
    if (status >= 0) {
        uint16_t index = GAME_GET_AS(u16, Shape_w4, stream, w4) & 0x7Fu;
        gaddr record = CONTROL_RECORDS + (gaddr)(int32_t)record_offset(index);
        aim_record_at_view(record, stream);
    }
    return status;
}

static void initialize_special_scene_record(void) {
    gaddr source = CONTROL_RECORDS;
    gaddr record = CONTROL_RECORDS + 0x800u;
    gaddr viewed = CONTROL_RECORDS + (gaddr)(int32_t)GAME_VAR_GET(Vars_C4, view_record);
    int32_t point[3];
    uint16_t x, z;
    int i;

    GAME_VAR_SET(Vars_C4, stream_mode, 4);
    GAME_VAR_SET(Vars_C4, script_record, 0x800);
    for (i = 0; i < 64; ++i) GAME_SET_OFF(u32, ControlRecord, record, f00l, (gaddr)(4 * i), GAME_GET_OFF(u32, Shape_l0, source, l0, (gaddr)(4 * i)));
    for (i = 0; i < 5; ++i)
        GAME_VAR_SET_OFF(u32, Vars_C2, scene_pointers_50, (gaddr)(4 * i), GAME_VAR_GET_OFF(u32, Vars_C2, scene_pointer_table_3c, (gaddr)(4 * i)));
    update_view_matrix();
    local_to_world(viewed, VIEW_MATRIX, 0, 0, 0x48, point);
    GAME_SET(ControlRecord, record, f62, 0x10);
    for (i = 0; i < 3; ++i) GAME_SET_OFF(s32, ControlRecord, record, position_x, (gaddr)(4 * i), point[i]);
    x = (uint16_t)((uint16_t)((uint32_t)point[0] >> 16) >> 6);
    z = (uint16_t)((uint16_t)((uint32_t)point[2] >> 16) >> 6);
    GAME_SET(ControlRecord, record, cell_x, x);
    GAME_SET(ControlRecord, record, cell_z, z);
    GAME_SET(ControlRecord, record, f0Ab, (uint8_t)((3u - (x & 3u)) + 4u * (3u - (z & 3u))));
    GAME_SET(ControlRecord, record, zone, 1);
    GAME_SET(ControlRecord, record, view_a, 0xFFFF);
    GAME_SET(ControlRecord, record, kind, 0);
    GAME_SET(ControlRecord, record, f5E, 4);
    GAME_VAR_SET(Vars_C4, history_count, 0);
    GAME_VAR_SET(Vars_C4, history_next, 0);
}

void initialize_scene_from_mode(const SceneDispatchHooks *hooks) {
    uint8_t raw_mode;
    int16_t mode, variant, entry_offset, shift;
    gaddr block, stream;
    int first = 1;

    format_date_line();
    if (hooks && hooks->after_date) hooks->after_date(hooks->context);
    GAME_VAR_SET(Vars_C4, scene_dispatch_created, 0);
    GAME_VAR_SET(Vars_C4, scene_dispatch_aux, 0);
    GAME_VAR_SET(Vars_C4, scene_dispatch_gate, 0);
    raw_mode = GAME_VAR_GET(Vars_C4, mode_select);
    if (raw_mode == 0x7Du) {
        initialize_special_scene_record();
        if (hooks && hooks->special) hooks->special(hooks->context);
        return;
    }
    mode = (raw_mode == 0x7Eu || raw_mode == 0x7Fu) ? 10 : (int8_t)raw_mode;
    if (mode > 9 && raw_mode != 0x7Eu && raw_mode != 0x7Fu) return;
    variant = GAME_VAR_GET(Vars_C4, sequence_flag) ? GAME_VAR_GET(Vars_C4, scene_dispatch_variant) : (GAME_VAR_GET(Vars_C4, scene_dispatch_bits) & 3u);
    if (!GAME_VAR_GET(Vars_C4, sequence_flag) && variant) {
        --variant;
        GAME_VAR_SET(Vars_C4, scene_dispatch_variant, variant);
    }
    entry_offset = (int16_t)((mode - 1) * 12 + variant * 4);
    block = SCENE_DISPATCH_TABLE + (gaddr)(int32_t)GAME_VAR_GET_OFF(s16, Vars_C2, scene_dispatch_table, (gaddr)(int32_t)entry_offset);
    GAME_VAR_SET(Vars_C4, scene_dispatch_admitted, GAME_VAR_GET_OFF(u8, Vars_C2, scene_dispatch_table_byte, (gaddr)(int32_t)entry_offset + 3));
    shift = mode_offset();
    stream = block + (gaddr)(int32_t)GAME_GET_OFF(s16, Shape_w0, block, w0, (gaddr)(int32_t)shift);
    GAME_VAR_SET(Vars_C4, post_input_record_list, stream);
    if (hooks && hooks->selected) hooks->selected(stream, hooks->context);

    for (;;) {
        int accepted = first || (int8_t)(GAME_GET(Shape_w0_w8, stream, w8) & 0x7Fu) <= GAME_VAR_GET_AS(s8, Vars_C4, scene_dispatch_limit);
        if (hooks && hooks->scan) hooks->scan(stream, accepted, first, hooks->context);
        else if (accepted) (void)initialize_scene_record(stream);
        first = 0;
        stream += 10;
        if (GAME_GET_AS(s16, Shape_w0_w8, stream, w0) < 0) break;
    }
    if (hooks && hooks->finished) hooks->finished(stream, hooks->context);
}
