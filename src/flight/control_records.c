#include "math/integer.h"
/* Control records. */
#include "flight/control_records.h"

#include "audio/sound.h"
#include "game/fault.h"
#include "math/fixed_math.h"
#include "game/globals.h"
#include "game/messages.h"
#include "math/matrix.h"
#include "game/stages.h"
#include "flight/tracking.h"
#include "flight/simulation_time.h"
#include "flight/record_layouts.h"
#include "game/records.h"
#include "game/shapes.h"
#include "world/placement_records.h"
#include "game/game_vars.h"
#include "game/game_image.h"

gaddr control_record(uint16_t selector) {
    /* The original adds the doubled high-byte index as a signed word. */
    return CONTROL_RECORDS + (gaddr)(int32_t)(int16_t)((selector & 0xFF00) * 2);
}

gaddr workspace_record(uint16_t selector) {
    return WORKSPACE_RECORDS + ((selector & 0xFF00u) >> 3);
}

int32_t add_workspace_cell_steps(gaddr entry, int16_t column, int16_t row,
                                 uint32_t *x, uint32_t *z) {
    ControlRecord *record = CONTROL_RECORD(workspace_record(GAME_REF(Shape_w0, entry)->w0));
    int32_t dx = cell_step((int16_t)((record->u04.s04.u06.s06.u06.cell_x & 0xFFu) - column));
    int32_t dz = cell_step((int16_t)((record->u04.s04.u06.s06.u08.cell_z & 0xFFu) - row));
    *x += (uint32_t)dx;
    *z += (uint32_t)dz;
    return dz;
}

void read_record_fields(ControlRecord *record, int32_t *field_0c, int32_t *field_10, int32_t *field_0e) {
    *field_0c = record->u0A.s0A.x_fraction;
    *field_10 = record->height;
    *field_0e = record->z_fraction;
}

void release_lost_selection(void) {
    int16_t selected = native_game_image.page.c4.vars.selected_record;
    ControlRecord *record;

    if (selected < 0) return;
    record = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)selected);
    if ((record->u00.s00.u00.s00.flags & 0x40) && !(record->status & 0x02)) return;
    native_game_image.page.c4.vars.selected_record = 0xFFFF;
    native_game_image.page.c4.vars.selection_active = 0;
    native_game_image.page.c4.vars.u593A.s593A.selection_marker_word = 0xFFFF;
}

void settle_record(ControlRecord *record) {
    if (record->u50.s50.pending) {
        record->u50.s50.pending = 0;
        record->pending_sign = (int16_t)-record->pending_sign;
    } else {
        record->u50.s50.pending = 0;
    }
}

static int16_t magnitude(int16_t v) { return (int16_t)(v < 0 ? -v : v); }

RecordRateResult classify_record_rate(ControlRecord *record) {
    RecordRateResult result;
    int16_t a=magnitude(((int16_t)record->u56.s56.f56w));
    int16_t b=magnitude(record->u56.s56.f58);
    int16_t c=magnitude(((int16_t)record->f5A));
    result.discarded_bit=(uint8_t)(((uint16_t)c>>1)&1u);
    c=(int16_t)(c>>2);
    result.quarter_rate=c;
    result.maximum_rate=b>a?(b>c?b:c):(c>a?c:a);
    result.compared_rate=b;
    if(result.maximum_rate<=0x60) {
        int16_t orientation=((int16_t)record->f6C);
        result.compared_rate=magnitude(orientation);
        if(orientation<0) result.discarded_bit=1;
        result.class_code=result.compared_rate>0x1000?3:5;
    } else result.class_code=result.maximum_rate<=0xc0?3:1;
    native_game_image.page.c4.vars.record_rate = result.class_code;
    return result;
}

void reset_player_record(void) {
    ControlRecord *p = CONTROL_RECORD(CONTROL_RECORDS);
    p->f6C = 0;
    p->f6E = 0;
    p->f78 = 0;
    p->f3E = 0;
    p->f42 = 0;
    p->f46 = 0;
    p->u56.f56l = 0;
    p->f5A = 0;
    p->u50.pending_long = 0;
    p->pending_sign = 0;
    p->controls = 0;
    p->f2B = 9;
    p->u00.s00.u00.head = (uint16_t)(p->u00.s00.u00.head & 0x7FFF);
    native_game_image.page.c4.vars.u5B50.warning_causes = 0;
    native_game_image.page.c4.vars.u5B54.event_bits = 0;
    native_game_image.page.c4.vars.message_code = 0;
    native_game_image.page.c4.vars.message_shown = 0;
    native_game_image.page.c4.vars.message_drawn = 0xFFFF;
}

void update_record_5a(ControlRecord *r) {
    int16_t level = ((int16_t)r->f6A);
    if (level == 0) r->f5A = 0;
    else r->f5A = level > 14400 ? 0x20 : -0x20;
}

void ease_record_26(int16_t target) {
    ControlRecord *r = CONTROL_RECORD(native_game_image.page.c1.vars.current_record);
    int16_t value = ((int16_t)r->f26);
    int16_t step = (int16_t)((int16_t)(value - target) >> 3);
    r->f26 = (int16_t)(value+native_simulation_delta(CONTROL_ADDR(r)+0x26,-step));
}

void mark_record_pending(ControlRecord *record) {
    int was_pending = record->u50.s50.pending != 0;
    record->u50.s50.pending = 0xFFFF;
    if (!was_pending) record->pending_sign = (int16_t)-record->pending_sign;
}

void set_record_view(ControlRecord *record, int16_t a, int16_t b, int16_t c, int16_t d, uint32_t e) {
    record->u2C.s2C.view_a = a;
    record->u2C.s2C.view_b = b;
    record->u30.s30.view_c = c;
    record->u30.s30.view_d = d;
    record->view_e = e;
}

void flag_all_records(void) {
    int i;
    for (i = 0; i < 16; i++) {
        ControlRecord *r = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(i * CONTROL_RECORD_BYTES) + REC_FLAGS);
        r->u00.s00.u00.s00.f00b = (uint8_t)(r->u00.s00.u00.s00.f00b | 0x10);
    }
    for (i = 0; i < 16; i++) {
        gaddr w = WORKSPACE_RECORDS + (gaddr)(i * WORKSPACE_RECORD_BYTES) + 1;
        GAME_REF(Shape_b0, w)->b0 = (uint8_t)(GAME_REF(Shape_b0, w)->b0 | 0x10);
    }
}

void read_record_pair(gaddr entry, int16_t *high, int16_t *low) {
    uint16_t head = GAME_REF(PlacementEntry, entry)->head;
    if (!(head & 0x10)) {
        uint16_t pair = GAME_REF(PlacementEntry, entry)->u0C.s0C.cell;
        *low = (int16_t)(pair & 0xFF);
        *high = (int16_t)(pair >> 8);
    } else {
        ControlRecord *record = CONTROL_RECORD(control_record(head));
        *high = (int16_t)(record->u04.s04.u06.s06.u06.cell_x & 0xFF);
        *low = (int16_t)(record->u04.s04.u06.s06.u08.cell_z & 0xFF);
    }
}

/* Headings are in 1/80 degree, 0-28799. */
#define FULL_TURN 28800

void update_view_matrix(void) {
    ControlRecord *record = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)native_game_image.page.c4.vars.view_record);
    int16_t heading = ((int16_t)record->u66.s66.f68);
    y_rotation_matrix(heading ? (int16_t)(FULL_TURN - heading) : 0, VIEW_MATRIX);
}

void update_compass(void) {
    ControlRecord *record = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)native_game_image.page.c4.vars.view_record);
    uint32_t tenths = (uint32_t)((int32_t)((int16_t)record->u66.s66.f68) >> 3);
    uint16_t degrees = (uint16_t)tenths;
    int16_t tape;

    /* DIVU.W: on overflow the dividend is left in place. */
    if (tenths / 10 <= 0xFFFF) degrees = (uint16_t)(tenths / 10);
    native_game_image.page.c4.vars.compass_degrees = degrees;
    tape = (int16_t)(((uint32_t)(uint16_t)((int16_t)degrees >> 1) * 135) >> 8);
    if ((int32_t)tape - 4 < 0) tape = (int16_t)(tape - 4 + 96);
    else tape = (int16_t)(tape - 4);
    native_game_image.page.c4.vars.compass_tape = tape;
}

void nudge_outside_dead_zone(ControlRecord *record, gaddr value) {
    int16_t step = (int16_t)(((int16_t)record->f6C) >> 7);
    int16_t v = ((int16_t)GAME_REF(Shape_w0, value)->w0);
    if (v >= 0) {
        if (v < 0x500) step = 0;
        GAME_REF(Shape_w0, value)->w0 = (int16_t)(v + step);
    } else {
        if (v > -0x500) step = 0;
        GAME_REF(Shape_w0, value)->w0 = (int16_t)(v - step);
    }
}

void reset_mission_objects(void) {
    int record, i;
    CONTROL_RECORD(CONTROL_RECORDS)->f72 = 6400000;
    CONTROL_RECORD(CONTROL_RECORDS)->f5F = 0x24;
    CONTROL_RECORD(CONTROL_RECORDS)->f60 = 500;
    native_game_image.page.c4.vars.stores_redraws = 3;
    native_game_image.page.c4.vars.weapon_redraws = 3;
    native_game_image.page.c4.vars.mission_level_a = 0x10;
    native_game_image.page.c4.vars.mission_level_b = 0x10;
    native_game_image.page.c4.vars.mission_flags_a = 0;
    native_game_image.page.c4.vars.mission_flags_c = 0;
    native_game_image.page.c4.vars.mission_flags_b = 0;
    native_game_image.page.c4.vars.mission_counter = 0;
    for (record = 1; record <= 3; record++)
        for (i = 0; i < 41; i++) wr_u32(GAME_ADDR(ControlRecord, CONTROL_RECORDS, u00.f00l) + (gaddr)(record * CONTROL_RECORD_BYTES + 4 * i), 0);
}

int32_t record_6e_step(void) {
    ControlRecord *record = CONTROL_RECORD(native_game_image.page.c1.vars.current_record);
    int16_t step;
    if ((record->f62 & 0xF0) == 0x30) return 0x10;
    step = ((int16_t)record->f6E);
    if (step < 0) step = (int16_t)(0u - (uint16_t)step);
    step = (int16_t)(step >> 9);
    if (step > 0x3F) step = 0x3F;
    if (!native_game_image.page.c4.vars.context_select) step = (int16_t)(step >> 1);
    if (!step) step = 1;
    return step;
}

void begin_mission_reset(void) {
    uint8_t phase;
    post_message(0x4005);
    if (native_game_image.page.c4.vars.mode_select == 6) {
        phase = native_game_image.page.c4.vars.player_phase; /* C083FA-C08408: C45798, not attempts C45898. */
        if (phase != 1 && phase != 0xFF) native_game_image.page.c4.vars.player_phase = 0;
    }
    reset_mission_objects();
}

void prepare_player_record(void) {
    ControlRecord *p = CONTROL_RECORD(CONTROL_RECORDS);
    p->f21 = (uint8_t)(p->f21 & ~1);
    p->f63 = 0x0D;
    reset_mission_objects();
    p->u00.s00.u00.head = 0x148;
    p->u00.s00.u00.head = (uint16_t)(p->u00.s00.u00.head | 0x1080);
    p->f7E = 0x1400;
    native_game_image.page.c4.vars.player_flags_a = 0;
    native_game_image.page.c4.vars.player_flags_b = 0;
    native_game_image.page.c4.vars.player_flags_c = 0;
    native_game_image.page.c4.vars.player_flags_d = 0;
    native_game_image.page.c4.vars.player_flags_e = 0;
    native_game_image.page.c4.vars.player_flags_f = 0;
    native_game_image.page.c4.vars.player_flags_g = 0;
    native_game_image.page.c4.vars.player_limit = 0x7FFF;
    native_game_image.page.c4.vars.player_ready = 1;
    p->f71 = 0xFF;
    native_game_image.page.c4.vars.selected_record = 0xFFFF;
    native_game_image.page.c4.vars.selection_active = 0;
    if (native_game_image.page.c4.vars.player_phase) native_game_image.page.c4.vars.player_phase = 4;
}

static void ease_field(ControlRecord *record, gaddr field, int16_t target, int shift) {
    int16_t v = ((int16_t)GAME_REF(Shape_w0, field)->w0);
    GAME_REF(Shape_w0, field)->w0 = (int16_t)(v - (int16_t)((int16_t)(v - target) >> shift));
    nudge_outside_dead_zone(record, field);
    GAME_REF(Shape_w0, field)->w0 = field==CONTROL_ADDR(record)+0x5a?native_simulation_control_response(field,(uint16_t)v,GAME_REF(Shape_w0, field)->w0,(unsigned)shift):
        native_simulation_word(field,(uint16_t)v,GAME_REF(Shape_w0, field)->w0);
}

static void decay_control_response(gaddr record,gaddr field,int16_t shift) {
    const uint16_t before=GAME_REF(Shape_w0, field)->w0;
    decay_toward_zero(field,shift);
    const int16_t v=(int16_t)before;
    if(field==record+0x5a && (v>15 || v<-15))
        GAME_REF(Shape_w0, field)->w0 = native_simulation_control_response(field,before,GAME_REF(Shape_w0, field)->w0,(unsigned)shift);
    else {
        GAME_REF(Shape_w0, field)->w0 = native_simulation_word(field,before,GAME_REF(Shape_w0, field)->w0);
        if(field==record+0x5a) native_simulation_response_clear(field);
    }
}

int16_t steer_record_56(ControlRecord *r, int16_t target) {
    if (!(r->u00.s00.u02.f02w & 0x80) && r->f26 != 0 && target <= 0) return target;
    if (r->status & 0x04) target = (int16_t)(target >> 1);
    ease_field(r, CONTROL_ADDR(r) + 0x56, target, 2);
    return target;
}

int16_t steer_record_5a(ControlRecord *r, int16_t target) {
    target = five_eighths(target);
    if (r->status & 0x04) target = (int16_t)(target >> 1);
    ease_field(r, CONTROL_ADDR(r) + 0x5A, target, r->f62 == 0x14 ? 2 : 1);
    return target;
}

int paired_record_ready(ControlRecord *record) {
    int8_t partner;
    uint8_t cls;

    if (record->u00.s00.u00.head & 0x8700) return 0;
    if (record->status & 0x02) return 0;
    if (native_game_image.page.c4.vars.pair_override) goto ready;
    if (!(record->u00.s00.u00.s00.flags & 0x40)) return 0;
    partner = (int8_t)record->view_link;
    if (partner < 0) {
        ControlRecord *other = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)(int16_t)((partner & 0x7F) << 9));
        if (!(other->u00.s00.u00.s00.flags & 0x40)) return 0;
        if (other->status & 0x02) return 0;
        if (other->u00.s00.u00.s00.flags & 0x01) return 0;
    }
    if ((record->f64 & 0x60) != 0x60) return 0;
    if (!(record->u00.s00.u00.s00.flags & 0x01)) return 0;
    cls = (uint8_t)(record->f63 & 0xF0);
    if (cls != 0x20 && cls != 0x30) return 0;
ready:
    native_game_image.page.c4.vars.pair_override = 0;
    return 1;
}

int16_t attitude_term(void) {
    ControlRecord *r = CONTROL_RECORD(native_game_image.page.c1.vars.current_record);
    int16_t angle_66 = ((int16_t)r->u66.s66.f66w), angle_6a, size_56, sum;
    int32_t offset_18;

    if (angle_66 >= 0x3840) angle_66 = (int16_t)(angle_66 - 0x7080);
    angle_66 = (int16_t)(angle_66 >> 1);
    angle_6a = ((int16_t)r->f6A);
    if (angle_6a >= 0x3840) angle_6a = (int16_t)(0x7080 - angle_6a);
    if (angle_6a >= 0x1C20) angle_6a = (int16_t)(0x3840 - angle_6a);
    angle_6a = (int16_t)(angle_6a >> 3);
    size_56 = ((int16_t)r->u56.s56.f56w);
    if (size_56 < 0) size_56 = (int16_t)-size_56;
    sum = (int16_t)(size_56 * 2 + angle_6a - angle_66);
    offset_18 = ((int32_t)native_game_image.page.c4.vars.reference_18) - r->position_y;
    offset_18 >>= (r->u00.s00.u02.f02w & 0x08) ? 11 : 13;
    return (int16_t)(sum + offset_18);
}

void record_position_history(void) {
    int16_t offset = ((int16_t)native_game_image.page.c4.vars.script_record);
    gaddr record, slot;
    int copies, i;
    int8_t length;

    if (offset != ((int16_t)native_game_image.page.c4.vars.history_record)) return;
    record = CONTROL_RECORDS + (gaddr)(int32_t)offset;
    if (native_game_image.page.c4.vars.post_input_event) return;
    /* C2651E retains six original flight updates, not six fine physics
     * steps. Sampling at 60 Hz bunches the C0D04C smoke at the wreck and
     * expires its tail too soon. Keep both sampling and decay on source time. */
    if (!native_simulation_source_due()) return;

    slot = HISTORY_SLOTS + (gaddr)(int32_t)(int16_t)(((int8_t)native_game_image.page.c4.vars.history_next) * 12);
    copies = (int8_t)native_game_image.page.c4.vars.history_count < 5 ? 2 : 1;
    while (copies--)
        for (i = 0; i < 12; i += 4, slot += 4) GAME_REF(Shape_l0, slot)->l0 = rd_u32(GAME_ADDR(ControlRecord, record, u14.position_x) + (gaddr)i);
    native_game_image.page.c4.vars.history_next = (uint8_t)(native_game_image.page.c4.vars.history_next + 1);
    if ((int8_t)native_game_image.page.c4.vars.history_next > 5) native_game_image.page.c4.vars.history_next = 0;
    if ((int8_t)native_game_image.page.c4.vars.history_count < 6) native_game_image.page.c4.vars.history_count = (uint8_t)(native_game_image.page.c4.vars.history_count + 1);

    if (CONTROL_RECORD(record)->f6E && (CONTROL_RECORD(record)->u00.s00.u02.s02.f02b & 0x10)) {
        length = (int8_t)(native_game_image.page.c4.vars.history_count - 1);
        if (length >= 5) length = 4;
    } else {
        length = (int8_t)CONTROL_RECORD(record)->f3D;
        if (length == 0 || --length <= 0) {
            native_game_image.page.c4.vars.history_count = 0;
            native_game_image.page.c4.vars.history_next = 0;
        }
    }
    CONTROL_RECORD(record)->f3D = (uint8_t)length;
}

static gaddr collect_in(gaddr base, int stride, uint8_t kind, int16_t column, int16_t row,
                        int8_t level, gaddr events) {
    int i;
    for (i = 0; i < 16; i++) {
        ControlRecord *r = CONTROL_RECORD(base + (gaddr)(i * stride));
        uint8_t flags = r->u00.s00.u00.s00.flags;
        if ((flags & 0x40) && (flags & 0x10) && ((int16_t)r->u04.s04.u06.s06.u06.cell_x) == column && ((int16_t)r->u04.s04.u06.s06.u08.cell_z) == row &&
            (int8_t)r->u0A.s0A.f0Ab == level) {
            r->u00.s00.u00.s00.flags = (uint8_t)(flags & ~0x10);
            GAME_REF(Shape_b0, events++)->b0 = kind;
            GAME_REF(Shape_b0, events++)->b0 = (uint8_t)i;
            GAME_REF(Shape_b0, events)->b0 = 0xFF;
        }
    }
    return events;
}

gaddr collect_records_in_cell(int16_t column, int16_t row, int8_t level, gaddr events) {
    if (level < 0 || !native_game_image.page.c4.vars.cell_checks) return events;
    native_game_image.page.c4.vars.cell_timer = 0x50;
    events = collect_in(CONTROL_RECORDS, CONTROL_RECORD_BYTES, 0x10, column, row, level, events);
    return collect_in(WORKSPACE_RECORDS, WORKSPACE_RECORD_BYTES, 0x40, column, row, level, events);
}

void accumulate_record_position(ControlRecord *record, int shift, int32_t *x, int32_t *y, int32_t *z) {
    int32_t level = record->position_y;
    *x = (int32_t)(((uint32_t)*x << 8) + ((record->u14.position_x & 0xFFFFF) >> shift));
    *z = (int32_t)(((uint32_t)*z << 8) + ((record->position_z & 0xFFFFF) >> shift));
    *y = level >> shift;
    native_game_image.page.c4.vars.position_level = (int32_t)((uint32_t)level + native_game_image.page.c4.vars.u5A66.position_bias) >> shift;
    native_game_image.page.c4.vars.position_valid = 1;
}

/* The 2.14 sine table as 2.8: entry i and i + 1. */
static int16_t sine8(int16_t index) { return (int16_t)(rd_s16(GAME_ADDR(Vars_C3, Vars_C3_base, sine_table) + (gaddr)(int32_t)(int16_t)(index * 2)) >> 6); }

static int16_t table_by_magnitude(gaddr table, int16_t v) {
    int16_t i = (int16_t)((int16_t)(v < 0 ? -v : v) >> 7);
    if (i > 30) i = 30;
    return rd_s16(GAME_ADDR(Shape_w0, table, w0) + (gaddr)(int32_t)(int16_t)(i * 2));
}

void update_record_76_78(void) {
    ControlRecord *r = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)((int16_t)native_game_image.page.c4.vars.script_record));
    int16_t limit, angle, cosine_term, current, step, next;

    if (!native_game_image.page.c4.vars.record_updates_on) {
        r->f76 = 0;
        r->f78 = 0;
        return;
    }
    limit = table_by_magnitude(TABLE_78_LIMIT, ((int16_t)r->f6C));
    angle = (int16_t)(((int16_t)r->u66.s66.f66w) >> 3);
    if (angle <= 0x708) {
        cosine_term = (int16_t)(0x100 - sine8((int16_t)(0x384 - angle)));
    } else {
        cosine_term = (int16_t)-(int16_t)(0x100 - sine8((int16_t)(0x384 - (0xE10 - angle))));
    }
    limit = (int16_t)(((int32_t)limit * cosine_term) >> 3);

    current = ((int16_t)r->f78);
    if (r->u00.s00.u02.s02.f03 & 0x80) {
        next = 0;
    } else {
        if ((int8_t)r->f7C >= 0) limit = (int16_t)(limit - (int16_t)(limit >> 2));
        if (current <= limit) {
            next = (int16_t)(current - (int16_t)((int16_t)(current - limit) >> 5));
        } else {
            step = (int16_t)(current - limit);
            if (step > 0xFF) next = (int16_t)(current - (int16_t)(step >> 8));
            else if (current == 0) next = 0;
            else if (current < 0) next = 0;
            else next = (int16_t)(current - 1);
        }
    }
    r->f78 = (int16_t)native_simulation_word(CONTROL_ADDR(r)+0x78,(uint16_t)current,(uint16_t)next);
    r->f76 = table_by_magnitude(TABLE_76_TARGET, ((int16_t)r->f6E));
}

void update_record_56_from_66(ControlRecord *r) {
    int16_t angle = ((int16_t)r->u66.s66.f66w), target, value;
    int shift;

    if (angle <= 0) return;
    if (angle < 400) {
        uint16_t flags = r->u00.s00.u02.f02w;
        if (!(flags & 0x40)) {
            r->u00.s00.u02.f02w = (uint16_t)(flags | 0x40);
            if ((r->u00.s00.u00.head & 0x1600) == 0x1000 && !(r->u04.s04.u04.s04.state & 0x02)) play_alert_tone(15);
        }
        r->u56.s56.f56w = 0;
        return;
    }
    shift = ((int16_t)r->f6C) >= 0x6C0 ? 1 : 0;
    target = angle >= 0x3840 ? 0x40 : -0x40;
    value = ((int16_t)r->u56.s56.f56w);
    r->u56.s56.f56w = native_simulation_word(CONTROL_ADDR(r)+0x56,(uint16_t)value,
        (uint16_t)(value - (int16_t)((int16_t)(value - target) >> shift)));
}

/* File one bank; 0 when a list was full (the whole filing stops). */
static int file_bank(gaddr base, int stride, uint8_t kind, int16_t column, int16_t row, gaddr lists,
                     FilingState *s, uint16_t error) {
    s->level = -1;
    for (s->index = 0; s->index < 16; s->index++) {
        ControlRecord *r = CONTROL_RECORD(base + (gaddr)(s->index * stride));
        uint8_t flags = r->u00.s00.u00.s00.flags;
        int8_t level;
        if (!(flags & 0x40) || !(flags & 0x10) || ((int16_t)r->u04.s04.u06.s06.u06.cell_x) != column || ((int16_t)r->u04.s04.u06.s06.u08.cell_z) != row) continue;
        level = (int8_t)r->u0A.s0A.f0Ab;
        if (level != s->level) {
            gaddr end;
            s->level = level;
            if (level < 0) fatal_error(error);
            s->level_offset = (int16_t)(level * 32);
            s->level_offset_valid = 1;
            s->cursor = lists + (gaddr)(int32_t)(int16_t)(level * 96);
            end = s->cursor + 0x5D;
            native_game_image.page.c4.vars.list_end = end;
            for (;;) {
                int8_t b;
                if (s->cursor >= end) return 0;
                b = (int8_t)GAME_REF(Shape_b0_b1_b2, s->cursor)->b0;
                if (b < 0) break;
                s->cursor += (b & 0x50) ? 2 : 4;
            }
        }
        r->u00.s00.u00.s00.flags = (uint8_t)(r->u00.s00.u00.s00.flags & ~0x10);
        GAME_REF(Shape_b0_b1_b2, s->cursor)->b0 = kind;
        GAME_REF(Shape_b0_b1_b2, s->cursor)->b1 = (uint8_t)s->index;
        GAME_REF(Shape_b0_b1_b2, s->cursor)->b2 = 0xFF;
        s->cursor += 2;
    }
    return 1;
}

void file_records_by_level(int16_t column, int16_t row, gaddr lists, FilingState *state) {
    state->level_offset_valid = 0;
    if (!native_game_image.page.c4.vars.cell_checks) return;
    native_game_image.page.c4.vars.cell_timer = 0x51;
    if (!file_bank(CONTROL_RECORDS, CONTROL_RECORD_BYTES, 0x10, column, row, lists, state, 0x0E)) return;
    file_bank(WORKSPACE_RECORDS, WORKSPACE_RECORD_BYTES, 0x40, column, row, lists, state, 0x36);
}

int16_t ease_record_58(ControlRecord *r, int16_t target) {
    gaddr value = CONTROL_ADDR(r) + 0x58;
    int16_t old;

    target = five_eighths(target);
    if (r->status & 4) target = (int16_t)(target >> 1);
    old = ((int16_t)GAME_REF(Shape_w0, value)->w0);
    GAME_REF(Shape_w0, value)->w0 = (int16_t)(old - (int16_t)((int16_t)(old - target) >> 2));
    nudge_outside_dead_zone(r, value);
    GAME_REF(Shape_w0, value)->w0 = native_simulation_word(value,(uint16_t)old,GAME_REF(Shape_w0, value)->w0);
    return target;
}

static int16_t matrix_side_target(gaddr table, int16_t lane) {
    int16_t target = rd_s16(GAME_ADDR(Shape_w0, table, w0) + (gaddr)(2 * (lane < 0 ? -lane : lane)));
    return lane < 0 ? (int16_t)-target : target;
}

static void clear_matrix_side_status(void) {
    native_game_image.page.c4.vars.u5B50.s5B50.matrix_side_status = (uint8_t)(native_game_image.page.c4.vars.u5B50.s5B50.matrix_side_status & (uint8_t)~0x80u);
}

void update_matrix_side_record(void) {
    int16_t index = ((int16_t)native_game_image.page.c4.vars.u59B4.stream_mode);
    ControlRecord *record = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)(index * CONTROL_RECORD_BYTES));
    gaddr header = CONTROL_ADDR(record) + 2;
    gaddr table;
    int16_t x, y, z, target;

    native_game_image.page.c1.vars.current_record = CONTROL_ADDR(record);
    table = (index == 0 || (GAME_REF(Shape_w0, header)->w0 & 0x100))
          ? MATRIX_SIDE_ZERO_TARGETS : MATRIX_SIDE_ALT_TARGETS;
    GAME_REF(Shape_w0, header)->w0 = (uint16_t)(GAME_REF(Shape_w0, header)->w0 & 0xFFBF);

    if (!(native_game_image.page.c4.vars.u58CC.cockpit_flags & 0x40)) {
        native_game_image.page.c4.vars.u5B50.warning_causes = native_game_image.page.c4.vars.u5B50.warning_causes & 0xFFFFFFBCu;
        clear_matrix_side_status();
        return;
    }

    if (index == 0) {
        if (native_game_image.page.c4.vars.matrix_side_metric <= 0) {
            native_game_image.page.c4.vars.matrix_side_metric = 0;
            if (!(native_game_image.page.c4.vars.u5B50.s5B50.matrix_side_status & 0x40)) {
                native_game_image.page.c4.vars.u5B50.warning_causes = (native_game_image.page.c4.vars.u5B50.warning_causes & 0xFFFFFFFCu) | 0x40u;
                GAME_REF(Shape_w0, header)->w0 = (uint16_t)(GAME_REF(Shape_w0, header)->w0 & 0xFFF7);
                native_game_image.page.c4.vars.bar_redraws_a = 2;
            }
        } else if (native_game_image.page.c4.vars.matrix_side_metric < 0x70800) {
            if (!(native_game_image.page.c4.vars.u5B50.s5B50.matrix_side_status & 0x02))
                native_game_image.page.c4.vars.u5B50.warning_causes = (native_game_image.page.c4.vars.u5B50.warning_causes & 0xFFFFFFBEu) | 0x02u;
        } else if (native_game_image.page.c4.vars.matrix_side_metric < 0xBB800) {
            if (!(native_game_image.page.c4.vars.u5B50.s5B50.matrix_side_status & 0x01))
                native_game_image.page.c4.vars.u5B50.warning_causes = (native_game_image.page.c4.vars.u5B50.warning_causes & 0xFFFFFFBDu) | 0x01u;
        } else {
            native_game_image.page.c4.vars.u5B50.warning_causes = native_game_image.page.c4.vars.u5B50.warning_causes & 0xFFFFFFBCu;
        }
    }

    x = ((int8_t)record->f28);
    y = ((int8_t)record->f29);
    z = ((int8_t)record->f2A);
    if (record->u04.s04.u04.s04.state & 0x08) y = z = 0;

    if (x != 0) {
        target = matrix_side_target(table, x);
        native_game_image.page.c4.vars.matrix_side_target_x = target;
        if (!(GAME_REF(Shape_w0, header)->w0 & 0x80)) {
            steer_record_56(record, target);
        } else if (record->status & 0x01) {
            update_record_56_from_66(record);
            update_record_5a(record);
        } else if (((int16_t)record->f6C) > 0x300 &&
                   (((int16_t)record->u66.s66.f66w) == 0 || ((int16_t)record->u66.s66.f66w) > 0x6D60)) {
            if (x < 0) {
                int16_t lane = (int16_t)(-x & ~1);
                steer_record_56(record, (int16_t)-rd_s16(GAME_ADDR(Shape_w0, table, w0) + (gaddr)lane));
            } else {
                update_record_56_from_66(record);
                update_record_5a(record);
            }
        } else {
            update_record_56_from_66(record);
            update_record_5a(record);
        }
    } else {
        native_game_image.page.c4.vars.matrix_side_target_x = 0;
        if (GAME_REF(Shape_w0, header)->w0 & 0x80) {
            update_record_56_from_66(record);
        } else if (((int16_t)record->u56.s56.f56w) != 0 && ((int16_t)record->f26) == 0) {
            decay_control_response(CONTROL_ADDR(record),CONTROL_ADDR(record) + 0x56, index == 0 ? 2 : 1);
        }
    }

    if (y != 0) {
        target = matrix_side_target(table, y);
        native_game_image.page.c4.vars.matrix_side_target_y = target;
        if (!(record->u04.s04.u04.s04.state & 0x02) && ((int16_t)record->f6E) != 0)
            ease_record_58(record, target);
        else
            decay_control_response(CONTROL_ADDR(record),CONTROL_ADDR(record) + 0x58, 1);
    } else if (z == 0 || !(GAME_REF(Shape_w0, header)->w0 & 0x80)) {
        native_game_image.page.c4.vars.matrix_side_target_y = 0;
        if (record->u56.s56.f58 != 0) decay_control_response(CONTROL_ADDR(record),CONTROL_ADDR(record) + 0x58, 1);
    }

    if (z != 0) {
        if (GAME_REF(Shape_w0, header)->w0 & 0x80) {
            if (z < -10) z = -10;
            else if (z > 10) z = 10;
        }
        target = matrix_side_target(table, z);
        native_game_image.page.c4.vars.matrix_side_target_z = target;
        if (!(GAME_REF(Shape_w0, header)->w0 & 0x80)) {
            steer_record_5a(record, (int16_t)-target);
        } else if ((record->u04.s04.u04.s04.state & 0x02) || ((int16_t)record->f6E) == 0) {
            decay_control_response(CONTROL_ADDR(record),CONTROL_ADDR(record) + 0x58, 1);
            decay_control_response(CONTROL_ADDR(record),CONTROL_ADDR(record) + 0x5A, 1);
        } else {
            int16_t angle = ((int16_t)record->f6A);
            ease_record_58(record, target);
            if (angle < 0x50 || angle > 0x7030 || ((int16_t)record->f6E) <= 0x360 ||
                (angle < 0x3840 ? z >= 0 : z <= 0))
                steer_record_5a(record, (int16_t)-target);
            else
                {record->f5A = 0;native_simulation_response_clear(CONTROL_ADDR(record)+0x5a);}
        }
    } else {
        native_game_image.page.c4.vars.matrix_side_target_z = 0;
        if (GAME_REF(Shape_w0, header)->w0 & 0x80) update_record_5a(record);
        if (((int16_t)record->f5A) != 0) decay_control_response(CONTROL_ADDR(record),CONTROL_ADDR(record) + 0x5A, 1);
    }

    if (index != 0) return;
    if ((native_game_image.page.c4.vars.u58CC.cockpit_flags & 0x40) && native_game_image.page.c4.vars.matrix_side_metric != 0 &&
        (record->status & 0x04) && !(GAME_REF(Shape_w0, header)->w0 & 0x80)) {
        if (!(native_game_image.page.c4.vars.u5B50.s5B50.matrix_side_status & 0x80)) {
            native_game_image.page.c4.vars.u5B50.s5B50.matrix_side_status = (uint8_t)(native_game_image.page.c4.vars.u5B50.s5B50.matrix_side_status | 0x80);
            native_game_image.page.c4.vars.u5B54.s5B54.matrix_side_event_status = (uint8_t)(native_game_image.page.c4.vars.u5B54.s5B54.matrix_side_event_status | 0x20);
        } else if (((int16_t)native_game_image.page.c4.vars.matrix_side_response) < 0) {
            native_game_image.page.c4.vars.matrix_side_response = 2;
        }
    } else {
        clear_matrix_side_status();
    }
}

/* A record's control byte +$65: bits 0-1 throttle (kept), 2-3 stick X,
 * 4-5 stick Y, 6-7 the rudder. */
#define REC_CONTROLS 0x65

static void set_controls(ControlRecord *record, uint8_t value) {
    record->controls = (uint8_t)((record->controls & 3) | value);
}

static uint8_t roll_toward(int16_t turn) { return turn == 0 ? 0 : turn < 0 ? 0x04 : 0x08; }

void steer_record_neutral(ControlRecord *record) { set_controls(record, 0); }

void steer_record_roll(ControlRecord *record, int16_t turn) { set_controls(record, roll_toward(turn)); }

void steer_record_turn(ControlRecord *record, int16_t turn) {
    uint8_t flags = record->f64;
    int16_t heading = ((int16_t)record->f6A);
    uint8_t value;

    if ((flags & 0x60) == 0x60) {
        /* Rudder toward the turn beyond +$58, with the roll that the bank
         * (+$6A, a half turn either way) still allows. */
        if (turn == 0) { set_controls(record, 0); return; }
        if (turn > 0 ? turn <= record->u56.s56.f58 : turn >= record->u56.s56.f58) { set_controls(record, 0); return; }
        value = turn > 0 ? 0x80 : 0x40;
        if (heading > 0x3840) { if (heading <= 0x7030) value |= 0x08; }
        else if (heading > 0x50) value |= 0x04;
        set_controls(record, value);
        return;
    }
    if (flags & 0x80) {
        if (heading > 0x3840) {
            if (heading <= 0x6EF0) { set_controls(record, 0x08); return; }
        } else if (heading >= 0x190) {
            set_controls(record, 0x04);
            return;
        }
    }
    set_controls(record, roll_toward(turn));
}

void steer_record_pitch(ControlRecord *record, int16_t climb) {
    int16_t limit = ((int16_t)record->u56.s56.f56w);
    uint8_t value = 0;
    if (climb >= 0 ? climb > limit : climb < limit) value = climb >= 0 ? 0x10 : 0x20;
    set_controls(record, value);
}

/* The true sign of a + b + c as the 68000 sees it after two ADD.L (the last
 * one's N xor V). */
static int true_sum_negative(int32_t a, int32_t b, int32_t c) {
    int32_t first = (int32_t)((uint32_t)a + (uint32_t)b);
    return native_add_sign32(first,c) < 0;
}

static int32_t column_dot(gaddr record, const int16_t v[3]) {
    int k;
    uint32_t sum = 0;
    for (k = 0; k < 3; k++) sum += (uint32_t)((int32_t)rd_s16(GAME_ADDR(ControlRecord, record, f96) + (gaddr)(6 * k)) * v[k]);
    return (int32_t)sum;
}

void update_in_sight(ControlRecord *target, ControlRecord *viewer) {
    int16_t n[3], axis[3];
    int32_t d[3], facing, along;
    int k;

    if ((target->f39 & 0xF0) != 0x10) return;
    if (viewer->f4A <= 0x3000) {
        for (k = 0; k < 3; k++)
            d[k] = (int32_t)(rd_u32(GAME_ADDR(ControlRecord, CONTROL_ADDR(viewer), u14.position_x) + (gaddr)(4 * k)) - rd_u32(GAME_ADDR(ControlRecord, CONTROL_ADDR(target), u14.position_x) + (gaddr)(4 * k))) >> 8;
        normalize_vector(0xC0, d[0], d[1], d[2]);
        for (k = 0; k < 3; k++) {
            n[k] = rd_s16(GAME_ADDR(Point3, NORMALIZED, u00.s00.x) + (gaddr)(2 * k));
            axis[k] = rd_s16(GAME_ADDR(ControlRecord, CONTROL_ADDR(target), f96) + (gaddr)(6 * k));
        }
        facing = column_dot(CONTROL_ADDR(viewer), n);
        if (true_sum_negative((int32_t)viewer->fA2 * n[2], (int32_t)viewer->f96 * n[0],
                              (int32_t)viewer->f9C * n[1]) && facing <= -0x2C0000) {
            along = column_dot(CONTROL_ADDR(viewer), axis);
            if (!true_sum_negative((int32_t)viewer->fA2 * axis[2], (int32_t)viewer->f96 * axis[0],
                                   (int32_t)viewer->f9C * axis[1]) && along >= 0xD000000) {
                target->u04.s04.u04.s04.state = (uint8_t)(target->u04.s04.u04.s04.state | 0x20);
                return;
            }
        }
    }
    target->u04.s04.u04.s04.state = (uint8_t)(target->u04.s04.u04.s04.state & ~0x20);
}

#define ZONE_AREAS  0xC29720u /* per zone: a pointer to its box and exits */
#define ZONE_VIEWS  0xC295E0u /* word offsets from here to five view words */

void check_zone_exit(void) {
    int16_t index = ((int16_t)native_game_image.page.c4.vars.u59B4.stream_mode), x, y, left, right, top, bottom, exits;
    uint16_t offset = (uint16_t)(index << 9);
    gaddr record, area;
    int8_t zone;

    if (!offset) return;
    record = CONTROL_RECORDS + (gaddr)(int32_t)(int16_t)offset;
    if ((CONTROL_RECORD(record)->f62 & 0xF0) != 0x10 || CONTROL_RECORD(record)->u04.s04.u04.s04.kind == 8) return;
    zone = (int8_t)CONTROL_RECORD(record)->zone;
    if (zone < 0) return;
    if (--zone < 0) {
        native_game_image.page.c4.vars.error_code = 0x1E;
        fault_hook();
        return;
    }
    area = rd_u32(GAME_ADDR(Vars_C2, Vars_C2_base, u9720.zone_areas) + (gaddr)(4 * zone));
    x = ((int16_t)CONTROL_RECORD(record)->u04.s04.u06.s06.u06.cell_x);
    y = ((int16_t)CONTROL_RECORD(record)->u04.s04.u06.s06.u08.cell_z);
    left = GAME_REF(ZoneEntry, area)->f00;
    right = GAME_REF(ZoneEntry, area)->f02;
    top = ((int16_t)GAME_REF(ZoneEntry, area)->f04);
    bottom = GAME_REF(ZoneEntry, area)->f06;
    if (x >= left && x <= right && y >= top && y <= bottom) return;
    exits = GAME_REF(ZoneEntry, area)->f08;
    for (area += 10; exits-- > 0; area += 10) {
        gaddr view;
        if ((((int16_t)GAME_REF(ZoneEntry, area)->f04) & 0x7F) != index) continue;
        view = ZONE_VIEWS + (gaddr)(int32_t)rd_s16(GAME_ADDR(Vars_C2, Vars_C2_base, view_parameter_table) + (gaddr)(int32_t)GAME_REF(ZoneEntry, area)->f06);
        if (CONTROL_RECORD(record)->f7A == 3 || CONTROL_RECORD(record)->f7A == 4) CONTROL_RECORD(record)->f7A = 5;
        CONTROL_RECORD(record)->u00.s00.u00.head = (uint16_t)(CONTROL_RECORD(record)->u00.s00.u00.head & 0xFFFE);
        set_record_view(CONTROL_RECORD(record), GAME_REF(ViewParams, view)->u00.s00.a, GAME_REF(ViewParams, view)->u00.s00.b, GAME_REF(ViewParams, view)->u04.s04.c, GAME_REF(ViewParams, view)->u04.s04.d, (uint32_t)(int32_t)GAME_REF(ViewParams, view)->e);
        CONTROL_RECORD(record)->view_link = 0xFF;
        return;
    }
}

/* Byte pairs a flagged template entry expands to, indexed by the record
 * header's high nibble ($C1D8B6). */
#define TEMPLATE_PAIRS 0xC1D8B6u
#define LEVEL_LIST_BYTES 0x5D
#define LEVEL_LIST_STRIDE 96

void expand_cell_templates(int16_t row, int16_t column, gaddr templates, gaddr bitmap,
                           gaddr lists, gaddr cursor, FilingState *state) {
    gaddr cell = templates + (gaddr)(int32_t)rd_s16(GAME_ADDR(Shape_w0, templates, w0) + (gaddr)(int32_t)(int16_t)(2 * row));
    int16_t word = (int16_t)(4 * (int16_t)(column >> 5) + (int16_t)(16 * row));

    if (((int16_t)GAME_REF(Shape_w0, cell)->w0) >= 0 && (rd_u32(GAME_ADDR(Shape_l0, bitmap, l0) + (gaddr)(int32_t)word) >> (column & 0x1F)) & 1) {
        gaddr entries = cell + (gaddr)(int32_t)((int16_t)GAME_REF(Shape_w0, cell)->w0) + 2;
        gaddr stream = rd_u32(GAME_ADDR(Shape_l0, entries, l0) + (gaddr)(int32_t)(int16_t)(4 * find_sorted_word(cell, column)));
        uint8_t previous = 0xFF;
        int left = 0;

        for (;;) {
            uint8_t header = GAME_REF(Shape_b0_l0, stream++)->u00.b0, level, flags;

            if (header == 0xFF) break;
            level = (uint8_t)(header & 0x0F);
            if (level != previous) {
                cursor = collect_records_in_cell(column, row, (int8_t)previous, cursor);
                left = 0x10;
                previous = level;
                cursor = lists + (gaddr)(LEVEL_LIST_STRIDE * level);
                native_game_image.page.c4.vars.list_end = cursor + LEVEL_LIST_BYTES;
            }
            if (--left < 0) fatal_error(0x38);
            if (cursor >= native_game_image.page.c4.vars.list_end) break;
            flags = GAME_REF(Shape_b0_l0, stream++)->u00.b0;
            GAME_REF(Shape_b0_w0_l0, cursor++)->u00.s00.u00.b0 = (uint8_t)(flags & 0x80);
            GAME_REF(Shape_b0_w0_l0, cursor++)->u00.s00.u00.b0 = (uint8_t)(flags & 0x7F);
            if (flags & 0x80) {
                gaddr pair = TEMPLATE_PAIRS + (gaddr)(2 * ((header >> 4) & 0x0F));
                int16_t first = (int16_t)(int8_t)GAME_REF(TemplatePair, pair)->first;
                GAME_REF(Shape_b0_w0_l0, cursor)->u00.s00.u00.w0 = (uint16_t)first;
                cursor += 2;
                GAME_REF(Shape_b0_w0_l0, cursor)->u00.s00.u00.w0 = (uint16_t)((first & 0xFF00) | GAME_REF(TemplatePair, pair)->second);
                cursor += 2;
            } else {
                GAME_REF(Shape_b0_w0_l0, cursor)->u00.l0 = GAME_REF(Shape_b0_l0, stream)->u00.l0;
                stream += 4;
                cursor += 4;
            }
            GAME_REF(Shape_b0_w0_l0, cursor)->u00.s00.u00.b0 = 0xFF;
        }
        cursor = collect_records_in_cell(column, row, (int8_t)previous, cursor);
    }
    state->cursor = cursor;
    file_records_by_level(column, row, lists, state);
}

/* MOVEM.W sign-extends into the long, and SWAP then leaves that sign in
 * the low word. */
static int32_t swapped_word(int16_t v) {
    return (int32_t)(((uint32_t)(uint16_t)v << 16) | (uint16_t)(v < 0 ? 0xFFFF : 0));
}

void refresh_record_view_from_table(ControlRecord *record) {
    gaddr entry;
    uint16_t flags;

    if (native_game_image.page.c4.vars.post_input_event || record->u04.s04.u04.s04.kind != 8 ||
        (record->u00.s00.u02.s02.f02b & 1u) || record->f4A > 0x480)
        return;

    entry = VIEW_PARAMETER_TABLE +
            (gaddr)(int32_t)rd_s16(GAME_ADDR(Vars_C2, Vars_C2_base, view_parameter_table) + (gaddr)(record->f3A * 2u));
    while (GAME_REF(ViewParams, entry)->u00.pair_ab != record->u2C.view_pair_ab ||
           GAME_REF(ViewParams, entry)->u04.pair_cd != record->u30.view_pair_cd) {
        entry += 10;
        if (GAME_REF(ViewParams, entry)->u00.s00.a < 0) {
            native_game_image.page.c4.vars.error_code = 0x35;
            fault_hook();
            return;
        }
    }

    if (rd_s16(GAME_ADDR(ViewParams, entry, u00.s00.a) + 10) >= 0) {
        set_record_view(record, rd_s16(GAME_ADDR(ViewParams, entry, u00.s00.a) + 10), rd_s16(GAME_ADDR(ViewParams, entry, u00.s00.b) + 10), rd_s16(GAME_ADDR(ViewParams, entry, u04.s04.c) + 10), rd_s16(GAME_ADDR(ViewParams, entry, u04.s04.d) + 10), (uint32_t)(int32_t)rd_s16(GAME_ADDR(ViewParams, entry, e) + 10));
        record->f4A = 0x7FFF;
        return;
    }
    flags = record->u00.s00.u00.head;
    record->u00.s00.u00.s00.flags = (uint8_t)(record->u00.s00.u00.s00.flags & ~0x80u);
    if ((flags & 0x80u) && record->f62 == 0x15)
        record->u00.s00.u00.head = record->u00.s00.u00.head | 0x0200u;
}

void update_linked_record_view(ControlRecord *record) {
    int16_t selected = native_game_image.page.c4.vars.selected_record;
    uint16_t angle;

    record->u00.s00.u00.head = record->u00.s00.u00.head & 0xFFFEu;
    if (record->u00.s00.u00.s00.flags & 0x08u) {
        if (selected == -1 || selected == ((int16_t)native_game_image.page.c4.vars.script_record)) goto ease_angle;
        {
            ControlRecord *source = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)selected);
            set_record_view(record, ((int16_t)source->u04.s04.u06.s06.u06.cell_x), ((int16_t)source->u04.s04.u06.s06.u08.cell_z), source->u0A.s0A.x_fraction, source->z_fraction, ((uint32_t)source->height));
            record->view_link = (uint8_t)(((uint16_t)selected >> 9) | 0x80u);
        }
        return;
    }
    return;

ease_angle:
    record->view_e = 0;
    angle = record->f6C;
    if ((int16_t)angle <= 0x4200) {
        angle = (uint16_t)(angle + 0x240u);
        if ((int16_t)angle > 0x4200) angle = 0x4200;
    } else {
        angle = (uint16_t)(angle - 0x240u);
        if ((int16_t)angle < 0x4200) angle = 0x4200;
    }
    record->f6C = angle;
    record->f6E = angle;
}

void resolve_record_zone_view(ControlRecord *record) {
    gaddr list;
    uint8_t zone;

    if (!(record->u00.s00.u00.s00.f00b & 0x10u)) goto done;
    list = native_game_image.page.c4.vars.post_input_record_list;
    for (;;) {
        while (GAME_REF(ZoneEntry, list)->f00 >= 0) {
            if ((GAME_REF(ZoneEntry, list)->f04 & 0xFFu) == native_game_image.page.c4.vars.u59B4.stream_mode) {
                gaddr view = VIEW_PARAMETER_TABLE +
                             (gaddr)(int32_t)rd_s16(GAME_ADDR(Vars_C2, Vars_C2_base, view_parameter_table) + (gaddr)(int32_t)GAME_REF(ZoneEntry, list)->f06);
                set_record_view(record, GAME_REF(ViewParams, view)->u00.s00.a, GAME_REF(ViewParams, view)->u00.s00.b, GAME_REF(ViewParams, view)->u04.s04.c, GAME_REF(ViewParams, view)->u04.s04.d, (uint32_t)(int32_t)GAME_REF(ViewParams, view)->e);
                record->view_link = 0xFF;
                record->u00.s00.u00.s00.flags = (uint8_t)(record->u00.s00.u00.s00.flags & ~1u);
                goto done;
            }
            list += 10;
        }
        zone = record->zone;
        if ((int8_t)zone <= 0) {
            native_game_image.page.c4.vars.error_code = 0x34;
            fault_hook();
            goto done;
        }
        list = rd_u32(GAME_ADDR(Vars_C2, Vars_C2_base, u9720.zone_areas) + (gaddr)((zone - 1u) * 4u)) + 10;
    }
done:
    native_game_image.page.c4.vars.fire_record_pending = 0;
}

void finish_record_view_status(ControlRecord *record, ControlRecord *viewer) {
    gaddr table = 0xC2BB98u;
    int16_t range = viewer->f4A;
    uint8_t kind;
    int16_t row;

    if (record->status & 2u) goto done;
    update_in_sight(record, viewer);
    kind = record->u04.s04.u04.s04.kind;
    if (kind == 6) goto done;
    if (kind == 8 && (native_game_image.page.c4.vars.mode_select != 5 || !native_game_image.page.c4.vars.fire_record_pending))
        goto done;
    if (!(record->u04.s04.u04.s04.state & 0x20u)) goto done;

    if (range <= 0x300) {
        int16_t difference = (int16_t)(record->f6C - viewer->f6C);
        int negative = difference < 0;
        if (negative) difference = (int16_t)(0u - (uint16_t)difference);
        if (difference >= 0xC0) table += negative ? 0x20u : 0x40u;
    } else {
        table += 0x60;
        if (range > 0xC00) {
            table += 0x60;
            if (range > 0x1E00) {
                table += 0x60;
                goto select_row;
            }
        }
        {
            int16_t difference = (int16_t)(record->f6C - viewer->f6C);
            int negative = difference < 0;
            if (negative) difference = (int16_t)(0u - (uint16_t)difference);
            if (difference >= 0xC0) table += negative ? 0x20u : 0x40u;
        }
        if (native_game_image.page.c4.vars.selected_record >= 0 &&
            native_game_image.page.c4.vars.selected_record == ((int16_t)native_game_image.page.c4.vars.script_record) &&
            native_game_image.page.c4.vars.fire_record_pending) {
            native_game_image.page.c4.vars.fire_record_pending = 0;
            table += 0x10;
        }
    }

select_row:
    row = ((int8_t)native_game_image.page.c4.vars.scene_dispatch_limit);
    if (row > 3) row = 3;
    table += (gaddr)(int32_t)(int16_t)(row * 4);
    record->f4C = GAME_REF(StatusRow, table)->word;
    kind = GAME_REF(StatusRow, table)->kind;
    if (record->u04.s04.u04.s04.kind == 8 && (record->u00.s00.u00.s00.flags & 8u)) {
        record->u00.s00.u00.s00.flags = (uint8_t)(record->u00.s00.u00.s00.flags & ~8u);
        native_game_image.page.c4.vars.scene_dispatch_created = (uint8_t)(native_game_image.page.c4.vars.scene_dispatch_created + 1u);
        native_game_image.page.c4.vars.scene_dispatch_admitted = (uint8_t)(native_game_image.page.c4.vars.scene_dispatch_admitted + 1u);
    }
    record->u04.s04.u04.s04.kind = kind;
done:
    native_game_image.page.c4.vars.fire_record_pending = 0;
}

int prepare_record_viewer(ControlRecord *record, ControlRecord *viewer, uint32_t *d4_state) {
    int32_t limit;
    int i;

    if (record->f7A == 5) record->f7A = 3;
    if (!(viewer->u00.s00.u00.s00.flags & 0x40u)) return 0;
    record->u00.s00.u00.head = record->u00.s00.u00.head | 1u;
    if (CONTROL_ADDR(viewer) == CONTROL_RECORDS || record->u04.s04.u04.s04.kind == 8) return 1;

    if (d4_state) *d4_state = ((uint32_t)CONTROL_RECORD(CONTROL_RECORDS)->position_y);

    if (((int8_t)native_game_image.page.c4.vars.scene_dispatch_limit) >= 3) limit = 0x300000;
    else if (((int8_t)native_game_image.page.c4.vars.scene_dispatch_limit) >= 2) limit = 0x240000;
    else limit = 0x180000;
    for (i = 0; i < 3; ++i) {
        uint32_t difference = rd_u32(GAME_ADDR(ControlRecord, CONTROL_RECORDS, u14.position_x) + (gaddr)(4 * i)) -
                              rd_u32(GAME_ADDR(ControlRecord, CONTROL_ADDR(record), u14.position_x) + (gaddr)(4 * i));
        if ((int32_t)difference < 0) difference = 0u - difference;
        if (i == 1 && d4_state) *d4_state = difference;
        if ((int32_t)difference > limit) return 1;
    }
    record->view_link = 0x80;
    return 1;
}

void place_record_view_point(ControlRecord *record, ControlRecord *viewer, uint32_t d4_state, RecordViewPointWork *work) {
    if (record->u00.s00.u02.s02.f02b & 1u) {
        uint8_t control = record->f64;
        if (control & 1u) {
            work->local[0] = 0;
            work->local[1] = (control & 2u) ? 0x60 : -0x60;
        } else {
            work->local[0] = (control & 2u) ? 0xA8 : -0x60;
            work->local[1] = 0;
        }
        work->local[2] = -0x30;
    } else {
        if (!(native_game_image.page.c4.vars.u58DA.stream_skip & 0xFFu)) {
            uint8_t first = viewer->f28;
            uint16_t d4_word;
            if ((int8_t)first < 0) first = (uint8_t)(0u - first);
            d4_word = (uint16_t)((d4_state & 0xFF00u) | first);
            if ((int16_t)d4_word > 0x14) {
                native_game_image.page.c4.vars.record_view_flag = (uint8_t)(viewer->u14.s14.f16 & 4u);
            } else {
                uint8_t second = viewer->f2A;
                if ((int8_t)second < 0) second = (uint8_t)(0u - second);
                if ((int8_t)second > 0x14)
                    native_game_image.page.c4.vars.record_view_flag = (uint8_t)(viewer->u14.s14.f16 & 4u);
            }
        }
        work->local[0] = 0;
        work->local[1] = 0;
        work->local[2] = -0x24;
    }

    local_to_world(CONTROL_ADDR(viewer), CONTROL_ADDR(viewer) + RECORD_INVERSE,
                   work->local[0], work->local[1], work->local[2], work->world);
    record->u2C.s2C.view_a = (uint16_t)((int16_t)(work->world[0] >> 16) >> 6);
    record->u2C.s2C.view_b = (uint16_t)((int16_t)(work->world[2] >> 16) >> 6);
    record->u30.s30.view_c = (uint16_t)((uint32_t)(work->world[0] >> 8) & 0x3FFFu);
    record->u30.s30.view_d = (uint16_t)((uint32_t)(work->world[2] >> 8) & 0x3FFFu);
    record->view_e = work->world[1] >> 8;
}

int update_record_view(ControlRecord *record, ControlRecord *incoming_viewer, uint32_t incoming_d4, RecordViewUpdateWork *work) {
    uint8_t selector;

    work->record = record;
    work->viewer = CONTROL_ADDR(incoming_viewer);
    work->d4_state = incoming_d4;
    work->dispatch_valid = 0;
    work->route = RECORD_VIEW_UPDATE_EARLY;
    if (native_game_image.page.c4.vars.post_input_event) return 1;

    refresh_record_view_from_table(record);
    if (record->u04.s04.u04.s04.kind == 8) {
        work->route = RECORD_VIEW_UPDATE_MODE_EIGHT;
        finish_record_view_status(record, incoming_viewer);
        return 1;
    }
    work->dispatch_d1 = record->u00.s00.u00.head;
    work->dispatch_valid = 1;
    if (record->u00.s00.u00.head & 8u) {
        work->dispatch_d1 &= 2u;
        if (record->u00.s00.u00.head & 2u) {
            work->route = RECORD_VIEW_UPDATE_LINKED;
            update_linked_record_view(record);
        }
        return 1;
    }

    selector = record->view_link;
    work->viewer = CONTROL_RECORDS;
    if (selector != 0xFFu)
        work->viewer += (gaddr)((selector & 0x7Fu) << 9);
    if (!prepare_record_viewer(record, CONTROL_RECORD(work->viewer), &work->d4_state)) {
        work->route = RECORD_VIEW_UPDATE_ZONE;
        resolve_record_zone_view(record);
        return 1;
    }
    work->route = RECORD_VIEW_UPDATE_PLACED;
    place_record_view_point(record, CONTROL_RECORD(work->viewer), work->d4_state, &work->point);
    finish_record_view_status(record, CONTROL_RECORD(work->viewer));
    return 1;
}

void aim_record_at_view(ControlRecord *record, ControlRecord *source) {
    int16_t select = ((int16_t)source->u04.s04.u04.f04w);
    int32_t elevation = 0, azimuth = 0, x, z;

    if (select < 0) {
        int16_t at = (int16_t)(select & 0x7F00), v[5];
        gaddr entry;
        int k;

        if (!at) return;
        entry = VIEW_PARAMETER_TABLE
              + (gaddr)(int32_t)rd_s16(GAME_ADDR(Vars_C2, Vars_C2_base, view_parameter_table) + (gaddr)(int32_t)(int16_t)(at >> 7));
        for (k = 0; k < 5; k++) v[k] = rd_s16(GAME_ADDR(Shape_w0, entry, w0) + (gaddr)(2 * k));
        set_record_view(record, v[0], v[1], v[2], v[3], (uint32_t)(int32_t)v[4]);
        record->view_link = 0xFF;
        x = (int32_t)((uint32_t)swapped_word(v[0]) << 6) + (int32_t)((uint32_t)(int32_t)v[2] << 8);
        z = (int32_t)((uint32_t)swapped_word(v[1]) << 6) + (int32_t)((uint32_t)(int32_t)v[3] << 8);
    } else {
        uint16_t index = (uint16_t)(select & 0xFF00);
        ControlRecord *other = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)(int16_t)(index * 2));

        if (!(other->u00.s00.u00.head & 0x40)) return;
        set_record_view(record, ((int16_t)other->u04.s04.u06.s06.u06.cell_x), ((int16_t)other->u04.s04.u06.s06.u08.cell_z), other->u0A.s0A.x_fraction, other->z_fraction, ((uint32_t)other->height));
        record->view_link = (uint8_t)((index >> 8) | 0x80);
        x = ((int32_t)other->u14.position_x);
        z = ((int32_t)other->position_z);
    }
    x -= ((int32_t)record->u14.position_x);
    z -= ((int32_t)record->position_z);
    track_direction(&elevation, &azimuth, x, 0, z, -1);
    set_record_orientation(record, 0, native_game_image.page.c4.vars.tracked_heading, 0);
}
