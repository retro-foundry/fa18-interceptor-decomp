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
#include "game/game_image.h"

static int16_t record_offset(uint16_t index) {
    return (int16_t)(uint16_t)(index << 9);
}

static uint8_t template_kind(gaddr descriptor) {
    int16_t selector = GAME_REF(Shape_w0_w2_w4_b6, descriptor)->w0;
    uint16_t offset;

    if (selector >= 0) selector = (selector & 0x4000) ? GAME_REF(Shape_w0_w2_w4_b6, descriptor)->w2 : GAME_REF(Shape_w0_w2_w4_b6, descriptor)->w4;
    offset = (uint16_t)selector & 0x0FFFu;
    return rd_u8(GAME_ADDR(Shape_w0_w2_w4_b6, descriptor, b6) + offset) & 15u;
}

static int16_t adjustment(uint16_t bits, int shift, uint8_t sign_bit) {
    int16_t value = (int16_t)((bits >> shift) & 3u);
    if (native_game_image.page.c4.vars.u5AF6.s5AF6.u5AF8.s5AF8.scene_dispatch_bits_01 & sign_bit) value = (int16_t)-value;
    return value;
}

static gaddr geometry(gaddr table, uint16_t offset) {
    return table + (gaddr)(int32_t)rd_s16(GAME_ADDR(Shape_w0, table, w0) + (gaddr)(int32_t)(int16_t)offset);
}

static void record_components(ControlRecord *record, int16_t x, int16_t z, int16_t dx, int16_t dz, int32_t height) {
    uint32_t x_fixed = ((uint32_t)(int32_t)x<<22)+((uint32_t)(int32_t)dx<<8);
    uint32_t z_fixed = ((uint32_t)(int32_t)z<<22)+((uint32_t)(int32_t)dz<<8);

    record->u04.s04.u06.s06.u06.cell_x = x;
    record->u04.s04.u06.s06.u08.cell_z = z;
    record->u0A.s0A.x_fraction = dx;
    record->z_fraction = dz;
    record->height = height;
    record->u14.position_x = x_fixed;
    record->position_y = (uint32_t)height << 8;
    record->position_z = z_fixed;
}

static void create_record(ControlRecord *record, uint8_t type, uint8_t index, uint8_t kind, uint16_t source_word, uint16_t flags, gaddr parameters, int8_t previous_status) {
    int16_t x = GAME_REF(ViewParams, parameters)->u00.s00.a, z = GAME_REF(ViewParams, parameters)->u00.s00.b;
    int16_t dx = GAME_REF(ViewParams, parameters)->u04.s04.c, dz = GAME_REF(ViewParams, parameters)->u04.s04.d;
    int32_t height = GAME_REF(ViewParams, parameters)->e;
    int i;

    for (i = 0; i < 41; i++) wr_u32(GAME_ADDR(ControlRecord, CONTROL_ADDR(record), u00.f00l) + (gaddr)(4 * i), 0);
    record->detail_shift = kind;
    record->f62 = type;
    record->f5E = index;
    record->f3A = (uint8_t)((source_word >> 8) & 0x7Fu);
    if (flags & 0x8000u) record->u00.s00.u00.s00.flags = record->u00.s00.u00.s00.flags | 8u;
    else if ((type & 0xF0u) == 0x10u)
        native_game_image.page.c4.vars.scene_dispatch_created = (uint8_t)(native_game_image.page.c4.vars.scene_dispatch_created + 1);
    if (flags & 0x4000u) record->u04.s04.u04.s04.kind = 8;
    if (flags & 0x2000u) record->u00.s00.u00.s00.flags = record->u00.s00.u00.s00.flags | 1u;

    if (flags & 0x1000u) {
        int16_t add_x, add_z;
        if (native_game_image.page.c4.vars.sequence_flag) {
            add_x = native_game_image.page.c4.vars.scene_dispatch_shift_x;
            add_z = native_game_image.page.c4.vars.scene_dispatch_shift_z;
        } else {
            uint16_t bits = native_game_image.page.c4.vars.u5AF6.s5AF6.u5AF8.scene_dispatch_bits;
            add_x = adjustment(bits, 1, 0x10u);
            add_z = adjustment(bits, 2, 0x20u);
            native_game_image.page.c4.vars.scene_dispatch_shift_x = add_x;
            native_game_image.page.c4.vars.scene_dispatch_shift_z = add_z;
        }
        if (flags & 0x80u) {
            add_x = (int16_t)(add_x >> 1);
            add_z = (int16_t)(add_z >> 1);
        }
        x = (int16_t)(x + add_x);
        z = (int16_t)(z + add_z);
    }

    record->zone = (uint8_t)(previous_status + 1);
    record->f7A = 3;
    if ((type & 0xF0u) != 0x20u) record->u00.s00.u00.head = (uint16_t)(record->u00.s00.u00.head | 0x1080u);

    if ((int16_t)source_word < 0) {
        uint16_t selector = source_word & 0x7F00u;
        if (selector) {
            gaddr at = geometry(VIEW_PARAMETER_TABLE, (uint16_t)(selector >> 7));
            for (i = 0; i < 4; i++) wr_u16(GAME_ADDR(ControlRecord, CONTROL_ADDR(record), u2C.s2C.view_a) + (gaddr)(2 * i), rd_u16(GAME_ADDR(ViewParams, at, u00.s00.a) + (gaddr)(2 * i)));
            record->view_e = GAME_REF(ViewParams, at)->e;
        }
        record->view_link = 0xFF;
    } else {
        record->u2C.s2C.view_a = x;
        record->u2C.s2C.view_b = z;
        record->u30.s30.view_c = dx;
        record->u30.s30.view_d = dz;
        record->view_e = height;
        record->view_link = (uint8_t)((source_word >> 8) | 0x80u);
    }

    if (height) {
        record->f7C = (uint8_t)(record->f7C | 0xE0u);
        record->f6C = 0x2000;
        record->f6E = 0x2000;
    }
    record->u00.s00.u00.head = (uint16_t)((record->u00.s00.u00.head | 0x0140u) & 0x7FFFu);
    record->f5F = 0x44;
    record->f60 = 0x1F4;
    record->f72 = 0x0061A800u;
    record->f63 = 0x3D;
    record->f71 = 0xFF;
    record->f64 = 0x06;
    record->f64 = 0x10;
    record_components(record, x, z, dx, dz, height);
    set_record_orientation(record, 0, 0, 0);
}

int dispatch_scene_records(gaddr stream, uint16_t count, int8_t previous_status) {
    uint32_t remaining = (uint32_t)count + 1u;
    int status = previous_status;

    while (remaining--) {
        int8_t incoming_status = previous_status;
        int16_t template_offset = GAME_REF(Shape_wn4_w0_w2_w4_w8, (stream) - 4u)->w0;
        uint8_t type = (uint8_t)GAME_REF(Shape_wn4_w0_w2_w4_w8, (stream) - 4u)->w2;
        uint16_t source_word = GAME_REF(Shape_wn4_w0_w2_w4_w8, (stream) - 4u)->w4;
        uint16_t flags = GAME_REF(Shape_wn4_w0_w2_w4_w8, (stream) - 4u)->w8;
        uint8_t index = (uint8_t)(source_word & 0x7Fu);
        ControlRecord *record = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)record_offset(index));
        gaddr pointers, descriptor, parameters;
        uint8_t kind;
        int i;

        stream += 10;
        status = -1;
        previous_status = -1;
        if ((flags & 0x0F00u) && (uint8_t)((flags >> 8) & 15u) != native_game_image.page.c4.vars.mode_select) continue;
        if (record->u00.s00.u00.s00.flags & 0x40u) continue;

        pointers = SCENE_POINTERS + (gaddr)(20u * index);
        for (i = 0; i < 5; i++) wr_u32(GAME_ADDR(Shape_l0_l4, pointers, l0) + (gaddr)(4 * i), rd_u32(GAME_ADDR(Vars_C2, Vars_C2_base, scene_pointer_table) + (gaddr)(int32_t)template_offset + (gaddr)(4 * i)));
        descriptor = GAME_REF(Shape_l0_l4, pointers)->l4;
        kind = template_kind(descriptor);
        if (((int8_t)native_game_image.page.c4.vars.scene_dispatch_admitted) <= ((int8_t)native_game_image.page.c4.vars.scene_dispatch_created)) continue;
        if (record->f62 == 0x15 && record->u04.s04.u06.s06.u06.cell_x) continue;
        if (record->u00.s00.u00.s00.flags & 0x40u) continue;

        parameters = geometry(VIEW_PARAMETER_TABLE, GAME_REF(Shape_wn4_w0_w2_w4_w8, (stream) - 4u)->wn4);
        create_record(record, type, index, kind, source_word, flags, parameters, incoming_status);
        status = 0;
        previous_status = 0;
    }
    return status;
}

int initialize_scene_record(ControlRecord *stream) {
    int status = dispatch_scene_records(CONTROL_ADDR(stream), 0, -2);
    if (status >= 0) {
        uint16_t index = ((uint16_t)GAME_REF(Shape_w4, CONTROL_ADDR(stream))->w4) & 0x7Fu;
        ControlRecord *record = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)record_offset(index));
        aim_record_at_view(record, stream);
    }
    return status;
}

static void initialize_special_scene_record(void) {
    gaddr source = CONTROL_RECORDS;
    ControlRecord *record = CONTROL_RECORD(CONTROL_RECORDS + 0x800u);
    gaddr viewed = CONTROL_RECORDS + (gaddr)(int32_t)native_game_image.page.c4.vars.view_record;
    int32_t point[3];
    uint16_t x, z;
    int i;

    native_game_image.page.c4.vars.u59B4.stream_mode = 4;
    native_game_image.page.c4.vars.script_record = 0x800;
    for (i = 0; i < 64; ++i) wr_u32(GAME_ADDR(ControlRecord, CONTROL_ADDR(record), u00.f00l) + (gaddr)(4 * i), rd_u32(GAME_ADDR(Shape_l0, source, l0) + (gaddr)(4 * i)));
    for (i = 0; i < 5; ++i)
        wr_u32(GAME_ADDR(Vars_C2, Vars_C2_base, scene_pointers_50) + (gaddr)(4 * i), rd_u32(GAME_ADDR(Vars_C2, Vars_C2_base, scene_pointer_table_3c) + (gaddr)(4 * i)));
    update_view_matrix();
    local_to_world(viewed, VIEW_MATRIX, 0, 0, 0x48, point);
    record->f62 = 0x10;
    for (i = 0; i < 3; ++i) wr_s32(GAME_ADDR(ControlRecord, CONTROL_ADDR(record), u14.position_x) + (gaddr)(4 * i), point[i]);
    x = (uint16_t)((uint16_t)((uint32_t)point[0] >> 16) >> 6);
    z = (uint16_t)((uint16_t)((uint32_t)point[2] >> 16) >> 6);
    record->u04.s04.u06.s06.u06.cell_x = x;
    record->u04.s04.u06.s06.u08.cell_z = z;
    record->u0A.s0A.f0Ab = (uint8_t)((3u - (x & 3u)) + 4u * (3u - (z & 3u)));
    record->zone = 1;
    record->u2C.s2C.view_a = 0xFFFF;
    record->u04.s04.u04.s04.kind = 0;
    record->f5E = 4;
    native_game_image.page.c4.vars.history_count = 0;
    native_game_image.page.c4.vars.history_next = 0;
}

void initialize_scene_from_mode(const SceneDispatchHooks *hooks) {
    uint8_t raw_mode;
    int16_t mode, variant, entry_offset, shift;
    gaddr block, stream;
    int first = 1;

    format_date_line();
    if (hooks && hooks->after_date) hooks->after_date(hooks->context);
    native_game_image.page.c4.vars.scene_dispatch_created = 0;
    native_game_image.page.c4.vars.scene_dispatch_aux = 0;
    native_game_image.page.c4.vars.scene_dispatch_gate = 0;
    raw_mode = native_game_image.page.c4.vars.mode_select;
    if (raw_mode == 0x7Du) {
        initialize_special_scene_record();
        if (hooks && hooks->special) hooks->special(hooks->context);
        return;
    }
    mode = (raw_mode == 0x7Eu || raw_mode == 0x7Fu) ? 10 : (int8_t)raw_mode;
    if (mode > 9 && raw_mode != 0x7Eu && raw_mode != 0x7Fu) return;
    variant = native_game_image.page.c4.vars.sequence_flag ? native_game_image.page.c4.vars.scene_dispatch_variant : (native_game_image.page.c4.vars.u5AF6.s5AF6.u5AF8.scene_dispatch_bits & 3u);
    if (!native_game_image.page.c4.vars.sequence_flag && variant) {
        --variant;
        native_game_image.page.c4.vars.scene_dispatch_variant = variant;
    }
    entry_offset = (int16_t)((mode - 1) * 12 + variant * 4);
    block = SCENE_DISPATCH_TABLE + (gaddr)(int32_t)rd_s16(GAME_ADDR(Vars_C2, Vars_C2_base, u97D2.scene_dispatch_table) + (gaddr)(int32_t)entry_offset);
    native_game_image.page.c4.vars.scene_dispatch_admitted = rd_u8(GAME_ADDR(Vars_C2, Vars_C2_base, u97D2.scene_dispatch_table_byte) + (gaddr)(int32_t)entry_offset + 3);
    shift = mode_offset();
    stream = block + (gaddr)(int32_t)rd_s16(GAME_ADDR(Shape_w0, block, w0) + (gaddr)(int32_t)shift);
    native_game_image.page.c4.vars.post_input_record_list = stream;
    if (hooks && hooks->selected) hooks->selected(stream, hooks->context);

    for (;;) {
        int accepted = first || (int8_t)(GAME_REF(Shape_w0_w8, stream)->w8 & 0x7Fu) <= ((int8_t)native_game_image.page.c4.vars.scene_dispatch_limit);
        if (hooks && hooks->scan) hooks->scan(stream, accepted, first, hooks->context);
        else if (accepted) (void)initialize_scene_record(CONTROL_RECORD(stream));
        first = 0;
        stream += 10;
        if (((int16_t)GAME_REF(Shape_w0_w8, stream)->w0) < 0) break;
    }
    if (hooks && hooks->finished) hooks->finished(stream, hooks->context);
}
