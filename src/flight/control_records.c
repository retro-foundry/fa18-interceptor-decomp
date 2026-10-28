#include <string.h>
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
#include "game/stream.h"

ControlRecord *control_record(uint16_t selector) {
    /* The original adds the doubled high-byte index as a signed word. */
    return control_record_at((int32_t)((int32_t)(int16_t)((selector & 0xFF00) * 2)));
}

ControlRecord *workspace_record(uint16_t selector) {
    return (ControlRecord *)(((uint8_t *)native_game_image.workspace_bytes) + ((selector & 0xFF00u) >> 3));
}

void read_record_fields(ControlRecord *record, int32_t *field_0c, int32_t *field_10, int32_t *field_0e) {
    *field_0c = record->x_fraction;
    *field_10 = record->height;
    *field_0e = record->z_fraction;
}

void release_lost_selection(void) {
    int16_t selected = native_game_image.selected_record;
    ControlRecord *record;

    if (selected < 0) return;
    record = control_record_at((int32_t)selected);
    if ((((uint8_t)record->head) & 0x40) && !(record->status & 0x02)) return;
    native_game_image.selected_record = 0xFFFF;
    native_game_image.selection_active = 0;
    native_game_image.selection_marker.x = 0xFFFF;
}

void settle_record(ControlRecord *record) {
    if (record->pending) {
        record->pending = 0;
        record->pending_sign = (int16_t)-record->pending_sign;
    } else {
        record->pending = 0;
    }
}

static int16_t magnitude(int16_t v) { return (int16_t)(v < 0 ? -v : v); }

RecordRateResult classify_record_rate(ControlRecord *record) {
    RecordRateResult result;
    int16_t a=magnitude(((int16_t)record->pitch_rate));
    int16_t b=magnitude(record->yaw_rate);
    int16_t c=magnitude(((int16_t)record->roll_rate));
    result.discarded_bit=(uint8_t)(((uint16_t)c>>1)&1u);
    c=(int16_t)(c>>2);
    result.quarter_rate=c;
    result.maximum_rate=b>a?(b>c?b:c):(c>a?c:a);
    result.compared_rate=b;
    if(result.maximum_rate<=0x60) {
        int16_t orientation=((int16_t)record->target_speed);
        result.compared_rate=magnitude(orientation);
        if(orientation<0) result.discarded_bit=1;
        result.class_code=result.compared_rate>0x1000?3:5;
    } else result.class_code=result.maximum_rate<=0xc0?3:1;
    native_game_image.record_rate = result.class_code;
    return result;
}

void reset_player_record(void) {
    ControlRecord *p = player_record();
    p->target_speed = 0;
    p->speed = 0;
    p->speed_offset = 0;
    p->velocity[0] = 0;
    p->velocity[1] = 0;
    p->velocity[2] = 0;
    p->pitch_rate = 0;
    p->yaw_rate = 0;
    p->roll_rate = 0;
    p->pending = 0;
    p->previous_pending = 0;
    p->pending_sign = 0;
    p->controls = 0;
    p->throttle_level = 9;
    p->head = (uint16_t)(p->head & 0x7FFF);
    native_game_image.warning_causes = 0;
    native_game_image.event_bits = 0;
    native_game_image.message_code = 0;
    native_game_image.message_shown = 0;
    native_game_image.message_drawn = 0xFFFF;
}

void update_roll_rate(ControlRecord *r) {
    int16_t level = ((int16_t)r->roll);
    if (level == 0) r->roll_rate = 0;
    else r->roll_rate = level > 14400 ? 0x20 : -0x20;
}

void ease_record_26(int16_t target) {
    ControlRecord *r = ((ControlRecord *)native_game_image.current_record);
    int16_t value = ((int16_t)r->pitch_advance);
    int16_t step = (int16_t)((int16_t)(value - target) >> 3);
    r->pitch_advance = (int16_t)(value+native_simulation_delta((uint8_t *)(r)+0x26,-step));
}

void mark_record_pending(ControlRecord *record) {
    int was_pending = record->pending != 0;
    record->pending = 0xFFFF;
    if (!was_pending) record->pending_sign = (int16_t)-record->pending_sign;
}

void set_record_view(ControlRecord *record, int16_t a, int16_t b, int16_t c, int16_t d, uint32_t e) {
    record->view_a = a;
    record->view_b = b;
    record->view_c = c;
    record->view_d = d;
    record->view_e = e;
}

void flag_all_records(void) {
    int i;
    for (i = 0; i < 16; i++) {
        ControlRecord *r = control_record_at((int32_t)(i * CONTROL_RECORD_BYTES));
        r->head = (uint16_t)((r->head & 0xFF00u) | (uint8_t)((uint8_t)(((uint8_t)r->head) | 0x10)));
    }
    for (i = 0; i < 16; i++) {
        ControlRecord *w = (ControlRecord *)((uint8_t *)native_game_image.workspace_bytes + i * WORKSPACE_RECORD_BYTES);
        w->head = (uint16_t)((w->head & 0xFF00u) | (uint8_t)((uint8_t)(((uint8_t)w->head) | 0x10)));
    }
}

void read_record_pair(PlacementEntry *entry, int16_t *high, int16_t *low) {
    uint16_t head = entry->head;
    if (!(head & 0x10)) {
        uint16_t pair = (uint16_t)entry->extra;
        *low = (int16_t)(pair & 0xFF);
        *high = (int16_t)(pair >> 8);
    } else {
        ControlRecord *record = control_record(head);
        *high = (int16_t)(record->cell_x & 0xFF);
        *low = (int16_t)(record->cell_z & 0xFF);
    }
}

/* Headings are in 1/80 degree, 0-28799. */
#define FULL_TURN 28800

void update_view_matrix(void) {
    ControlRecord *record = control_record_at((int32_t)native_game_image.view_record);
    int16_t heading = ((int16_t)record->heading);
    y_rotation_matrix(heading ? (int16_t)(FULL_TURN - heading) : 0, (&native_game_image.view_matrix));
}

void update_compass(void) {
    ControlRecord *record = control_record_at((int32_t)native_game_image.view_record);
    uint32_t tenths = (uint32_t)((int32_t)((int16_t)record->heading) >> 3);
    uint16_t degrees = (uint16_t)tenths;
    int16_t tape;

    /* DIVU.W: on overflow the dividend is left in place. */
    if (tenths / 10 <= 0xFFFF) degrees = (uint16_t)(tenths / 10);
    native_game_image.compass_degrees = degrees;
    tape = (int16_t)(((uint32_t)(uint16_t)((int16_t)degrees >> 1) * 135) >> 8);
    if ((int32_t)tape - 4 < 0) tape = (int16_t)(tape - 4 + 96);
    else tape = (int16_t)(tape - 4);
    native_game_image.compass_tape = tape;
}

void nudge_outside_dead_zone(ControlRecord *record, int16_t *value) {
    int16_t step = (int16_t)(((int16_t)record->target_speed) >> 7);
    int16_t v = *value;
    if (v >= 0) {
        if (v < 0x500) step = 0;
        *value = (int16_t)(v + step);
    } else {
        if (v > -0x500) step = 0;
        *value = (int16_t)(v - step);
    }
}

void reset_mission_objects(void) {
    int record, i;
    player_record()->fuel = 6400000;
    player_record()->stores = 0x24;
    player_record()->gun_rounds = 500;
    native_game_image.stores_redraws = 3;
    native_game_image.weapon_redraws = 3;
    native_game_image.mission_level_a = 0x10;
    native_game_image.mission_level_b = 0x10;
    native_game_image.mission_flags_a = 0;
    native_game_image.mission_flags_b[1] = 0;
    native_game_image.mission_flags_b[0] = 0;
    native_game_image.mission_counter = 0;
    for (record = 1; record <= 3; record++)
        memset(control_record_at((int32_t)(record * CONTROL_RECORD_BYTES)), 0, 41 * 4);
}

void begin_mission_reset(void) {
    uint8_t phase;
    post_message(0x4005);
    if (native_game_image.mode_select == 6) {
        phase = native_game_image.player_phase; /* C083FA-C08408: C45798, not attempts C45898. */
        if (phase != 1 && phase != 0xFF) native_game_image.player_phase = 0;
    }
    reset_mission_objects();
}

void prepare_player_record(void) {
    ControlRecord *p = player_record();
    p->status_b = (uint8_t)(p->status_b & ~1);
    p->weapon_state = 0x0D;
    reset_mission_objects();
    p->head = 0x148;
    p->head = (uint16_t)(p->head | 0x1080);
    p->turn_response_limit = 0x1400;
    native_game_image.player_flags_a = 0;
    native_game_image.player_flags_b = 0;
    native_game_image.player_flags_c = 0;
    native_game_image.player_flags_d = 0;
    native_game_image.player_flags_e = 0;
    native_game_image.player_flags_f = 0;
    native_game_image.player_flags_g = 0;
    native_game_image.player_limit = 0x7FFF;
    native_game_image.player_ready = 1;
    p->marker_heading = 0xFF;
    native_game_image.selected_record = 0xFFFF;
    native_game_image.selection_active = 0;
    if (native_game_image.player_phase) native_game_image.player_phase = 4;
}

/* The simulation clock keys its accumulators by the field's game address. */
static void ease_field(ControlRecord *record, int16_t *field, int16_t target, int shift) {
    int16_t v = *field;
    const void *const key = field;
    *field = (int16_t)(v - (int16_t)((int16_t)(v - target) >> shift));
    nudge_outside_dead_zone(record, field);
    *field = (int16_t)(field==(int16_t *)&record->roll_rate?native_simulation_control_response(key,(uint16_t)v,(uint16_t)*field,(unsigned)shift):
        native_simulation_word(key,(uint16_t)v,(uint16_t)*field));
}

static void decay_control_response(ControlRecord *record,int16_t *field,int16_t shift) {
    const uint16_t before=(uint16_t)*field;
    const void *const key = field;
    decay_toward_zero(field,shift);
    const int16_t v=(int16_t)before;
    if(field==(int16_t *)&record->roll_rate && (v>15 || v<-15))
        *field=(int16_t)native_simulation_control_response(key,before,(uint16_t)*field,(unsigned)shift);
    else {
        *field=(int16_t)native_simulation_word(key,before,(uint16_t)*field);
        if(field==(int16_t *)&record->roll_rate) native_simulation_response_clear(key);
    }
}

int16_t steer_record_56(ControlRecord *r, int16_t target) {
    if (!(r->f02w & 0x80) && r->pitch_advance != 0 && target <= 0) return target;
    if (r->status & 0x04) target = (int16_t)(target >> 1);
    ease_field(r, (int16_t *)&r->pitch_rate, target, 2);
    return target;
}

int16_t steer_record_5a(ControlRecord *r, int16_t target) {
    target = five_eighths(target);
    if (r->status & 0x04) target = (int16_t)(target >> 1);
    ease_field(r, (int16_t *)&r->roll_rate, target, r->object_type == 0x14 ? 2 : 1);
    return target;
}

int paired_record_ready(ControlRecord *record) {
    int8_t partner;
    uint8_t cls;

    if (record->head & 0x8700) return 0;
    if (record->status & 0x02) return 0;
    if (native_game_image.pair_override) goto ready;
    if (!(((uint8_t)record->head) & 0x40)) return 0;
    partner = (int8_t)record->view_link;
    if (partner < 0) {
        ControlRecord *other = control_record_at((int32_t)((int32_t)(int16_t)((partner & 0x7F) << 9)));
        if (!(((uint8_t)other->head) & 0x40)) return 0;
        if (other->status & 0x02) return 0;
        if (((uint8_t)other->head) & 0x01) return 0;
    }
    if ((record->control_flags & 0x60) != 0x60) return 0;
    if (!(((uint8_t)record->head) & 0x01)) return 0;
    cls = (uint8_t)(record->weapon_state & 0xF0);
    if (cls != 0x20 && cls != 0x30) return 0;
ready:
    native_game_image.pair_override = 0;
    return 1;
}

int16_t attitude_term(void) {
    ControlRecord *r = ((ControlRecord *)native_game_image.current_record);
    int16_t angle_66 = ((int16_t)r->pitch), angle_6a, size_56, sum;
    int32_t offset_18;

    if (angle_66 >= 0x3840) angle_66 = (int16_t)(angle_66 - 0x7080);
    angle_66 = (int16_t)(angle_66 >> 1);
    angle_6a = ((int16_t)r->roll);
    if (angle_6a >= 0x3840) angle_6a = (int16_t)(0x7080 - angle_6a);
    if (angle_6a >= 0x1C20) angle_6a = (int16_t)(0x3840 - angle_6a);
    angle_6a = (int16_t)(angle_6a >> 3);
    size_56 = ((int16_t)r->pitch_rate);
    if (size_56 < 0) size_56 = (int16_t)-size_56;
    sum = (int16_t)(size_56 * 2 + angle_6a - angle_66);
    offset_18 = ((int32_t)native_game_image.reference_18) - r->position[1];
    offset_18 >>= (r->f02w & 0x08) ? 11 : 13;
    return (int16_t)(sum + offset_18);
}

void record_position_history(void) {
    int16_t offset = ((int16_t)native_game_image.script_record);
    ControlRecord *record;
    uint32_t *slot;
    int copies, i;
    int8_t length;

    if (offset != ((int16_t)native_game_image.history_record)) return;
    record = control_record_at(offset);
    if (native_game_image.post_input_event) return;
    /* C2651E retains six original flight updates, not six fine physics
     * steps. Sampling at 60 Hz bunches the C0D04C smoke at the wreck and
     * expires its tail too soon. Keep both sampling and decay on source time. */
    if (!native_simulation_source_due()) return;

    slot = (uint32_t *)(HISTORY_SLOTS + (int16_t)(((int8_t)native_game_image.history_next) * 12));
    copies = (int8_t)native_game_image.history_count < 5 ? 2 : 1;
    while (copies--)
        for (i = 0; i < 3; i++, slot++) *slot = record->position[i];
    native_game_image.history_next = (uint8_t)(native_game_image.history_next + 1);
    if ((int8_t)native_game_image.history_next > 5) native_game_image.history_next = 0;
    if ((int8_t)native_game_image.history_count < 6) native_game_image.history_count = (uint8_t)(native_game_image.history_count + 1);

    if (record->speed && (((uint8_t)(record->f02w >> 8)) & 0x10)) {
        length = (int8_t)(native_game_image.history_count - 1);
        if (length >= 5) length = 4;
    } else {
        length = (int8_t)record->history_length;
        if (length == 0 || --length <= 0) {
            native_game_image.history_count = 0;
            native_game_image.history_next = 0;
        }
    }
    record->history_length = (uint8_t)length;
}

static uint8_t *collect_in(uint8_t *base, int stride, uint8_t kind, int16_t column, int16_t row,
                        int8_t level, uint8_t *events) {
    int i;
    for (i = 0; i < 16; i++) {
        ControlRecord *r = (ControlRecord *)(base + i * stride);
        uint8_t flags = ((uint8_t)r->head);
        if ((flags & 0x40) && (flags & 0x10) && ((int16_t)r->cell_x) == column && ((int16_t)r->cell_z) == row &&
            (int8_t)r->cell_square == level) {
            r->head = (uint16_t)((r->head & 0xFF00u) | (uint8_t)((uint8_t)(flags & ~0x10)));
            events[0] = kind;
            events[1] = (uint8_t)i;
            events[2] = 0xFF;
            events += 2;
        }
    }
    return events;
}

uint8_t *collect_records_in_cell(int16_t column, int16_t row, int8_t level, uint8_t *events) {
    if (level < 0 || !native_game_image.cell_checks) return events;
    native_game_image.cell_timer = 0x50;
    events = collect_in((uint8_t *)control_record_at(0), CONTROL_RECORD_BYTES, 0x10, column, row, level, events);
    return collect_in(((uint8_t *)native_game_image.workspace_bytes), WORKSPACE_RECORD_BYTES, 0x40, column, row, level, events);
}

void accumulate_record_position(ControlRecord *record, int shift, int32_t *x, int32_t *y, int32_t *z) {
    int32_t level = record->position[1];
    *x = (int32_t)(((uint32_t)*x << 8) + ((record->position[0] & 0xFFFFF) >> shift));
    *z = (int32_t)(((uint32_t)*z << 8) + ((record->position[2] & 0xFFFFF) >> shift));
    *y = level >> shift;
    native_game_image.position_level = (int32_t)((uint32_t)level + native_game_image.target_point.l[1]) >> shift;
    native_game_image.position_valid = 1;
}

/* The 2.14 sine table as 2.8: entry i and i + 1. */
static int16_t sine8(int16_t index) { return (int16_t)(native_game_image.sine_table[index] >> 6); }

static int16_t table_by_magnitude(const int16_t *table, int16_t v) {
    int16_t i = (int16_t)((int16_t)(v < 0 ? -v : v) >> 7);
    if (i > 30) i = 30;
    return table[i];
}

void update_record_76_78(void) {
    ControlRecord *r = control_record_at((int32_t)((int32_t)((int16_t)native_game_image.script_record)));
    int16_t limit, angle, cosine_term, current, step, next;

    if (!native_game_image.record_updates_on) {
        r->speed_offset_target = 0;
        r->speed_offset = 0;
        return;
    }
    limit = table_by_magnitude(((int16_t *)TABLE_78_LIMIT), ((int16_t)r->target_speed));
    angle = (int16_t)(((int16_t)r->pitch) >> 3);
    if (angle <= 0x708) {
        cosine_term = (int16_t)(0x100 - sine8((int16_t)(0x384 - angle)));
    } else {
        cosine_term = (int16_t)-(int16_t)(0x100 - sine8((int16_t)(0x384 - (0xE10 - angle))));
    }
    limit = (int16_t)(((int32_t)limit * cosine_term) >> 3);

    current = ((int16_t)r->speed_offset);
    if (((uint8_t)r->f02w) & 0x80) {
        next = 0;
    } else {
        if ((int8_t)r->command_flags >= 0) limit = (int16_t)(limit - (int16_t)(limit >> 2));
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
    r->speed_offset = (int16_t)native_simulation_word((uint8_t *)(r)+0x78,(uint16_t)current,(uint16_t)next);
    r->speed_offset_target = table_by_magnitude(((int16_t *)TABLE_76_TARGET), ((int16_t)r->speed));
}

void update_record_56_from_66(ControlRecord *r) {
    int16_t angle = ((int16_t)r->pitch), target, value;
    int shift;

    if (angle <= 0) return;
    if (angle < 400) {
        uint16_t flags = r->f02w;
        if (!(flags & 0x40)) {
            r->f02w = (uint16_t)(flags | 0x40);
            if ((r->head & 0x1600) == 0x1000 && !(r->state & 0x02)) play_alert_tone(15);
        }
        r->pitch_rate = 0;
        return;
    }
    shift = ((int16_t)r->target_speed) >= 0x6C0 ? 1 : 0;
    target = angle >= 0x3840 ? 0x40 : -0x40;
    value = ((int16_t)r->pitch_rate);
    r->pitch_rate = native_simulation_word((uint8_t *)(r)+0x56,(uint16_t)value,
        (uint16_t)(value - (int16_t)((int16_t)(value - target) >> shift)));
}

/* File one bank; 0 when a list was full (the whole filing stops). */
static int file_bank(ControlRecord *base, int stride, uint8_t kind, int16_t column, int16_t row, uint8_t *lists,
                     FilingState *s, uint16_t error) {
    s->level = -1;
    for (s->index = 0; s->index < 16; s->index++) {
        ControlRecord *r = (ControlRecord *)((uint8_t *)base + s->index * stride);
        uint8_t flags = ((uint8_t)r->head);
        int8_t level;
        if (!(flags & 0x40) || !(flags & 0x10) || ((int16_t)r->cell_x) != column || ((int16_t)r->cell_z) != row) continue;
        level = (int8_t)r->cell_square;
        if (level != s->level) {
            uint8_t *end;
            s->level = level;
            if (level < 0) fatal_error(error);
            s->level_offset = (int16_t)(level * 32);
            s->level_offset_valid = 1;
            s->cursor = lists + (int32_t)(int16_t)(level * 96);
            end = s->cursor + 0x5D;
            native_game_image.list_end = end;
            for (;;) {
                int8_t b;
                if (s->cursor >= end) return 0;
                b = (int8_t)*s->cursor;
                if (b < 0) break;
                s->cursor += (b & 0x50) ? 2 : 4;
            }
        }
        r->head = (uint16_t)((r->head & 0xFF00u) | (uint8_t)((uint8_t)(((uint8_t)r->head) & ~0x10)));
        s->cursor[0] = kind;
        s->cursor[1] = (uint8_t)s->index;
        s->cursor[2] = 0xFF;
        s->cursor += 2;
    }
    return 1;
}

void file_records_by_level(int16_t column, int16_t row, uint8_t *lists, FilingState *state) {
    state->level_offset_valid = 0;
    if (!native_game_image.cell_checks) return;
    native_game_image.cell_timer = 0x51;
    if (!file_bank(player_record(), CONTROL_RECORD_BYTES, 0x10, column, row, lists, state, 0x0E)) return;
    file_bank((ControlRecord *)((uint8_t *)native_game_image.workspace_bytes), WORKSPACE_RECORD_BYTES, 0x40, column, row, lists, state, 0x36);
}

int16_t ease_record_58(ControlRecord *r, int16_t target) {
    int16_t *value = &r->yaw_rate;
    int16_t old;

    target = five_eighths(target);
    if (r->status & 4) target = (int16_t)(target >> 1);
    old = ((int16_t)(*value));
    (*value) = (int16_t)(old - (int16_t)((int16_t)(old - target) >> 2));
    nudge_outside_dead_zone(r, value);
    (*value) = native_simulation_word(value,(uint16_t)old,(*value));
    return target;
}

static int16_t matrix_side_target(const int16_t *table, int16_t lane) {
    int16_t target = table[lane < 0 ? -lane : lane];
    return lane < 0 ? (int16_t)-target : target;
}

static void clear_matrix_side_status(void) {
    native_game_image.warning_causes &= ~0x80u;
}

void update_matrix_side_record(void) {
    int16_t index = ((int16_t)native_game_image.stream_mode);
    ControlRecord *record = control_record_at((int32_t)(index * CONTROL_RECORD_BYTES));
    uint16_t *header = &record->f02w;
    const int16_t *table;
    int16_t x, y, z, target;

    native_game_image.current_record = (uint8_t *)record;
    table = (((index == 0 || ((*header) & 0x100))) ? native_game_image.matrix_side_zero_targets : (int16_t *)((uint8_t *)&native_game_image.matrix_side_alt_targets));
    (*header) = (uint16_t)((*header) & 0xFFBF);

    if (!(native_game_image.cockpit_flags & 0x40)) {
        native_game_image.warning_causes = native_game_image.warning_causes & 0xFFFFFFBCu;
        clear_matrix_side_status();
        return;
    }

    if (index == 0) {
        if ((*(int32_t *)&native_game_image.control[0].fuel) <= 0) {
            (*(int32_t *)&native_game_image.control[0].fuel) = 0;
            if (!(((uint8_t)native_game_image.warning_causes) & 0x40)) {
                native_game_image.warning_causes = (native_game_image.warning_causes & 0xFFFFFFFCu) | 0x40u;
                (*header) = (uint16_t)((*header) & 0xFFF7);
                native_game_image.bar_redraws_a = 2;
            }
        } else if ((*(int32_t *)&native_game_image.control[0].fuel) < 0x70800) {
            if (!(((uint8_t)native_game_image.warning_causes) & 0x02))
                native_game_image.warning_causes = (native_game_image.warning_causes & 0xFFFFFFBEu) | 0x02u;
        } else if ((*(int32_t *)&native_game_image.control[0].fuel) < 0xBB800) {
            if (!(((uint8_t)native_game_image.warning_causes) & 0x01))
                native_game_image.warning_causes = (native_game_image.warning_causes & 0xFFFFFFBDu) | 0x01u;
        } else {
            native_game_image.warning_causes = native_game_image.warning_causes & 0xFFFFFFBCu;
        }
    }

    x = ((int8_t)record->pitch_ramp);
    y = ((int8_t)record->yaw_ramp);
    z = ((int8_t)record->roll_ramp);
    if (record->state & 0x08) y = z = 0;

    if (x != 0) {
        target = matrix_side_target(table, x);
        native_game_image.matrix_side_target_x = target;
        if (!((*header) & 0x80)) {
            steer_record_56(record, target);
        } else if (record->status & 0x01) {
            update_record_56_from_66(record);
            update_roll_rate(record);
        } else if (((int16_t)record->target_speed) > 0x300 &&
                   (((int16_t)record->pitch) == 0 || ((int16_t)record->pitch) > 0x6D60)) {
            if (x < 0) {
                int16_t lane = (int16_t)(-x & ~1);
                steer_record_56(record, (int16_t)-(*(const GameWord *)((const uint8_t *)table + (int32_t)lane)));
            } else {
                update_record_56_from_66(record);
                update_roll_rate(record);
            }
        } else {
            update_record_56_from_66(record);
            update_roll_rate(record);
        }
    } else {
        native_game_image.matrix_side_target_x = 0;
        if ((*header) & 0x80) {
            update_record_56_from_66(record);
        } else if (((int16_t)record->pitch_rate) != 0 && ((int16_t)record->pitch_advance) == 0) {
            decay_control_response(record,(int16_t *)&record->pitch_rate, index == 0 ? 2 : 1);
        }
    }

    if (y != 0) {
        target = matrix_side_target(table, y);
        native_game_image.matrix_side_target_y = target;
        if (!(record->state & 0x02) && ((int16_t)record->speed) != 0)
            ease_record_58(record, target);
        else
            decay_control_response(record,&record->yaw_rate, 1);
    } else if (z == 0 || !((*header) & 0x80)) {
        native_game_image.matrix_side_target_y = 0;
        if (record->yaw_rate != 0) decay_control_response(record,&record->yaw_rate, 1);
    }

    if (z != 0) {
        if ((*header) & 0x80) {
            if (z < -10) z = -10;
            else if (z > 10) z = 10;
        }
        target = matrix_side_target(table, z);
        native_game_image.matrix_side_target_z = target;
        if (!((*header) & 0x80)) {
            steer_record_5a(record, (int16_t)-target);
        } else if ((record->state & 0x02) || ((int16_t)record->speed) == 0) {
            decay_control_response(record,&record->yaw_rate, 1);
            decay_control_response(record,(int16_t *)&record->roll_rate, 1);
        } else {
            int16_t angle = ((int16_t)record->roll);
            ease_record_58(record, target);
            if (angle < 0x50 || angle > 0x7030 || ((int16_t)record->speed) <= 0x360 ||
                (angle < 0x3840 ? z >= 0 : z <= 0))
                steer_record_5a(record, (int16_t)-target);
            else
                {record->roll_rate = 0;native_simulation_response_clear((uint8_t *)(record)+0x5a);}
        }
    } else {
        native_game_image.matrix_side_target_z = 0;
        if ((*header) & 0x80) update_roll_rate(record);
        if (((int16_t)record->roll_rate) != 0) decay_control_response(record,(int16_t *)&record->roll_rate, 1);
    }

    if (index != 0) return;
    if ((native_game_image.cockpit_flags & 0x40) && (*(int32_t *)&native_game_image.control[0].fuel) != 0 &&
        (record->status & 0x04) && !((*header) & 0x80)) {
        if (!(((uint8_t)native_game_image.warning_causes) & 0x80)) {
            native_game_image.warning_causes |= 0x80u;
            native_game_image.event_bits |= 0x20u;
        } else if (((int16_t)native_game_image.matrix_side_response) < 0) {
            native_game_image.matrix_side_response = 2;
        }
    } else {
        clear_matrix_side_status();
    }
}

/* A record's control byte +$65: bits 0-1 throttle (kept), 2-3 stick X,
 * 4-5 stick Y, 6-7 the rudder. */
#define REC_CONTROLS 0x65

/* The true sign of a + b + c as the 68000 sees it after two ADD.L (the last
 * one's N xor V). */
static int true_sum_negative(int32_t a, int32_t b, int32_t c) {
    int32_t first = (int32_t)((uint32_t)a + (uint32_t)b);
    return native_add_sign32(first,c) < 0;
}

static int32_t column_dot(const ControlRecord *record, const int16_t v[3]) {
    int k;
    uint32_t sum = 0;
    for (k = 0; k < 3; k++) sum += (uint32_t)((int32_t)((int16_t *)&record->inverse)[2 + 3 * k] * v[k]);
    return (int32_t)sum;
}

void update_in_sight(ControlRecord *target, ControlRecord *viewer) {
    int16_t n[3], axis[3];
    int32_t d[3], facing, along;
    int k;

    if ((target->trim_period & 0xF0) != 0x10) return;
    if (viewer->range <= 0x3000) {
        for (k = 0; k < 3; k++)
            d[k] = (int32_t)((uint32_t)viewer->position[k] - (uint32_t)target->position[k]) >> 8;
        normalize_vector(0xC0, d[0], d[1], d[2]);
        for (k = 0; k < 3; k++) {
            n[k] = (uint16_t)native_game_image.normalized[k];
            axis[k] = ((int16_t *)&target->inverse)[2 + 3 * k];
        }
        facing = column_dot(viewer, n);
        if (true_sum_negative((int32_t)viewer->inverse.m[2][2] * n[2], (int32_t)viewer->inverse.m[0][2] * n[0],
                              (int32_t)viewer->inverse.m[1][2] * n[1]) && facing <= -0x2C0000) {
            along = column_dot(viewer, axis);
            if (!true_sum_negative((int32_t)viewer->inverse.m[2][2] * axis[2], (int32_t)viewer->inverse.m[0][2] * axis[0],
                                   (int32_t)viewer->inverse.m[1][2] * axis[1]) && along >= 0xD000000) {
                target->state = (uint8_t)(target->state | 0x20);
                return;
            }
        }
    }
    target->state = (uint8_t)(target->state & ~0x20);
}

#define ZONE_AREAS  0xC29720u /* per zone: a pointer to its box and exits */
#define ZONE_VIEWS  0xC295E0u /* word offsets from here to five view words */

/* Byte pairs a flagged template entry expands to, indexed by the record
 * header's high nibble ($C1D8B6). */
#define TEMPLATE_PAIRS native_game_image.template_pairs
#define LEVEL_LIST_BYTES 0x5D
#define LEVEL_LIST_STRIDE 96

void expand_cell_templates(int16_t row, int16_t column, const TemplateCellSet *const *templates, const uint8_t *bitmap, uint8_t *lists, uint8_t *cursor, FilingState *state) {
    const TemplateCellSet *cell = templates[row];
    int16_t word = (int16_t)(4 * (int16_t)(column >> 5) + (int16_t)(16 * row));

    if (cell->count >= 0 && ((*(const GameLong *)(bitmap + (int32_t)word)) >> (column & 0x1F)) & 1) {
        const int16_t index = find_sorted_key(cell, column);
        const TemplateEntry *stream = index >= 0 ? cell->streams[index] : 0;
        uint8_t previous = 0xFF;
        int left = 0;

        for (; stream;) {
            const uint8_t header = stream->header;
            uint8_t level, flags;

            if (header == 0xFF) break;
            level = (uint8_t)(header & 0x0F);
            if (level != previous) {
                cursor = collect_records_in_cell(column, row, (int8_t)previous, cursor);
                left = 0x10;
                previous = level;
                cursor = lists + LEVEL_LIST_STRIDE * level;
                native_game_image.list_end = cursor + LEVEL_LIST_BYTES;
            }
            if (--left < 0) fatal_error(0x38);
            if (cursor >= native_game_image.list_end) break;
            flags = stream->flags;
            {
                uint8_t *out = cursor;
                out[0] = (uint8_t)(flags & 0x80);
                out[1] = (uint8_t)(flags & 0x7F);
                cursor += 2;
            }
            if (flags & 0x80) {
                TemplatePair *pair = (TemplatePair *)(TEMPLATE_PAIRS + 2 * ((header >> 4) & 0x0F));
                int16_t first = (int16_t)(int8_t)pair->first;
                *(int16_t *)cursor = (int16_t)first;
                cursor += 2;
                *(int16_t *)cursor = (int16_t)((first & 0xFF00) | pair->second);
                cursor += 2;
            } else {
                memcpy(cursor, &stream->x, 4);   /* the cell-relative x and z words */
                cursor += 4;
            }
            ++stream;
            *cursor = 0xFF;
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
    Waypoint *entry;
    uint16_t flags;

    if (native_game_image.post_input_event || record->kind != 8 ||
        (((uint8_t)(record->f02w >> 8)) & 1u) || record->range > 0x480)
        return;

    entry = (((Waypoint *)(((uint8_t *)&native_game_image.view_parameter_table) + ((int32_t)native_game_image.view_parameter_table[record->view_entry]))));
    while (entry->cell_x != (int16_t)record->view_a || entry->cell_z != (int16_t)record->view_b ||
           entry->x_fraction != (int16_t)record->view_c || entry->z_fraction != (int16_t)record->view_d) {
        ++entry;
        if (entry->cell_x < 0) {
            native_game_image.error_code = 0x35;
            fault_hook();
            return;
        }
    }

    if (((int16_t)entry[1].cell_x) >= 0) {
        set_record_view(record, ((int16_t)entry[1].cell_x), ((int16_t)entry[1].cell_z), ((int16_t)entry[1].x_fraction), ((int16_t)entry[1].z_fraction), (uint32_t)(int32_t)((int16_t)entry[1].height));
        record->range = 0x7FFF;
        return;
    }
    flags = record->head;
    record->head = (uint16_t)((record->head & 0xFF00u) | (uint8_t)((uint8_t)(((uint8_t)record->head) & ~0x80u)));
    if ((flags & 0x80u) && record->object_type == 0x15)
        record->head = record->head | 0x0200u;
}

void update_linked_record_view(ControlRecord *record) {
    int16_t selected = native_game_image.selected_record;
    uint16_t angle;

    record->head = record->head & 0xFFFEu;
    if (((uint8_t)record->head) & 0x08u) {
        if (selected == -1 || selected == ((int16_t)native_game_image.script_record)) goto ease_angle;
        {
            ControlRecord *source = control_record_at((int32_t)selected);
            set_record_view(record, ((int16_t)source->cell_x), ((int16_t)source->cell_z), source->x_fraction, source->z_fraction, ((uint32_t)source->height));
            record->view_link = (uint8_t)(((uint16_t)selected >> 9) | 0x80u);
        }
        return;
    }
    return;

ease_angle:
    record->view_e = 0;
    angle = record->target_speed;
    if ((int16_t)angle <= 0x4200) {
        angle = (uint16_t)(angle + 0x240u);
        if ((int16_t)angle > 0x4200) angle = 0x4200;
    } else {
        angle = (uint16_t)(angle - 0x240u);
        if ((int16_t)angle < 0x4200) angle = 0x4200;
    }
    record->target_speed = angle;
    record->speed = angle;
}

void resolve_record_zone_view(ControlRecord *record) {
    ZoneEntry *list;
    uint8_t zone;

    if (!(((uint8_t)(record->head >> 8)) & 0x10u)) goto done;
    list = ((ZoneEntry *)native_game_image.post_input_record_list);
    for (;;) {
        while (list->marker >= 0) {
            if ((list->record_index & 0xFFu) == native_game_image.stream_mode) {
                Waypoint *view = (Waypoint *)(((uint8_t *)&native_game_image.view_parameter_table) +
                             (int32_t)native_game_image.view_parameter_table[((int32_t)list->view_offset) / 2]);
                set_record_view(record, view->cell_x, view->cell_z, view->x_fraction, view->z_fraction, (uint32_t)(int32_t)view->height);
                record->view_link = 0xFF;
                record->head = (uint16_t)((record->head & 0xFF00u) | (uint8_t)((uint8_t)(((uint8_t)record->head) & ~1u)));
                goto done;
            }
            ++list;
        }
        zone = record->zone;
        if ((int8_t)zone <= 0) {
            native_game_image.error_code = 0x34;
            fault_hook();
            goto done;
        }
        list = ((ZoneEntry *)native_game_image.zone_areas[zone - 1u]) + 1;
    }
done:
    native_game_image.fire_record_pending = 0;
}

void finish_record_view_status(ControlRecord *record, ControlRecord *viewer) {
    uint8_t *table = ((uint8_t *)&native_game_image.route_table);
    int16_t range = viewer->range;
    uint8_t kind;
    int16_t row;

    if (record->status & 2u) goto done;
    update_in_sight(record, viewer);
    kind = record->kind;
    if (kind == 6) goto done;
    if (kind == 8 && (native_game_image.mode_select != 5 || !native_game_image.fire_record_pending))
        goto done;
    if (!(record->state & 0x20u)) goto done;

    if (range <= 0x300) {
        int16_t difference = (int16_t)(record->target_speed - viewer->target_speed);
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
            int16_t difference = (int16_t)(record->target_speed - viewer->target_speed);
            int negative = difference < 0;
            if (negative) difference = (int16_t)(0u - (uint16_t)difference);
            if (difference >= 0xC0) table += negative ? 0x20u : 0x40u;
        }
        if (native_game_image.selected_record >= 0 &&
            native_game_image.selected_record == ((int16_t)native_game_image.script_record) &&
            native_game_image.fire_record_pending) {
            native_game_image.fire_record_pending = 0;
            table += 0x10;
        }
    }

select_row:
    row = ((int8_t)native_game_image.scene_dispatch_limit);
    if (row > 3) row = 3;
    table += (int32_t)(int16_t)(row * 4);
    record->maneuver_timer = ((StatusRow *)table)->word;
    kind = (uint8_t)((StatusRow *)table)->kind_word;
    if (record->kind == 8 && (((uint8_t)record->head) & 8u)) {
        record->head = (uint16_t)((record->head & 0xFF00u) | (uint8_t)((uint8_t)(((uint8_t)record->head) & ~8u)));
        native_game_image.scene_dispatch_created = (uint8_t)(native_game_image.scene_dispatch_created + 1u);
        native_game_image.scene_dispatch_admitted = (uint8_t)(native_game_image.scene_dispatch_admitted + 1u);
    }
    record->kind = kind;
done:
    native_game_image.fire_record_pending = 0;
}

int prepare_record_viewer(ControlRecord *record, ControlRecord *viewer, uint32_t *d4_state) {
    int32_t limit;
    int i;

    if (record->region_state == 5) record->region_state = 3;
    if (!(((uint8_t)viewer->head) & 0x40u)) return 0;
    record->head = record->head | 1u;
    if (viewer == player_record() || record->kind == 8) return 1;

    if (d4_state) *d4_state = ((uint32_t)player_record()->position[1]);

    if (((int8_t)native_game_image.scene_dispatch_limit) >= 3) limit = 0x300000;
    else if (((int8_t)native_game_image.scene_dispatch_limit) >= 2) limit = 0x240000;
    else limit = 0x180000;
    for (i = 0; i < 3; ++i) {
        uint32_t difference = (uint32_t)player_record()->position[i] -
                              (uint32_t)record->position[i];
        if ((int32_t)difference < 0) difference = 0u - difference;
        if (i == 1 && d4_state) *d4_state = difference;
        if ((int32_t)difference > limit) return 1;
    }
    record->view_link = 0x80;
    return 1;
}

void place_record_view_point(ControlRecord *record, ControlRecord *viewer, uint32_t d4_state, RecordViewPointWork *work) {
    if (((uint8_t)(record->f02w >> 8)) & 1u) {
        uint8_t control = record->control_flags;
        if (control & 1u) {
            work->local[0] = 0;
            work->local[1] = (control & 2u) ? 0x60 : -0x60;
        } else {
            work->local[0] = (control & 2u) ? 0xA8 : -0x60;
            work->local[1] = 0;
        }
        work->local[2] = -0x30;
    } else {
        if (!(native_game_image.stream_skip & 0xFFu)) {
            uint8_t first = viewer->pitch_ramp;
            uint16_t d4_word;
            if ((int8_t)first < 0) first = (uint8_t)(0u - first);
            d4_word = (uint16_t)((d4_state & 0xFF00u) | first);
            if ((int16_t)d4_word > 0x14) {
                native_game_image.record_view_flag = (uint8_t)(((uint16_t)viewer->position[0]) & 4u);
            } else {
                uint8_t second = viewer->roll_ramp;
                if ((int8_t)second < 0) second = (uint8_t)(0u - second);
                if ((int8_t)second > 0x14)
                    native_game_image.record_view_flag = (uint8_t)(((uint16_t)viewer->position[0]) & 4u);
            }
        }
        work->local[0] = 0;
        work->local[1] = 0;
        work->local[2] = -0x24;
    }

    local_to_world(viewer, &viewer->inverse,
                   work->local[0], work->local[1], work->local[2], work->world);
    record->view_a = (uint16_t)((int16_t)(work->world[0] >> 16) >> 6);
    record->view_b = (uint16_t)((int16_t)(work->world[2] >> 16) >> 6);
    record->view_c = (uint16_t)((uint32_t)(work->world[0] >> 8) & 0x3FFFu);
    record->view_d = (uint16_t)((uint32_t)(work->world[2] >> 8) & 0x3FFFu);
    record->view_e = work->world[1] >> 8;
}

int update_record_view(ControlRecord *record, ControlRecord *incoming_viewer, uint32_t incoming_d4, RecordViewUpdateWork *work) {
    uint8_t selector;

    work->record = record;
    work->viewer = incoming_viewer;
    work->d4_state = incoming_d4;
    work->dispatch_valid = 0;
    work->route = RECORD_VIEW_UPDATE_EARLY;
    if (native_game_image.post_input_event) return 1;

    refresh_record_view_from_table(record);
    if (record->kind == 8) {
        work->route = RECORD_VIEW_UPDATE_MODE_EIGHT;
        finish_record_view_status(record, incoming_viewer);
        return 1;
    }
    work->dispatch_d1 = record->head;
    work->dispatch_valid = 1;
    if (record->head & 8u) {
        work->dispatch_d1 &= 2u;
        if (record->head & 2u) {
            work->route = RECORD_VIEW_UPDATE_LINKED;
            update_linked_record_view(record);
        }
        return 1;
    }

    selector = record->view_link;
    work->viewer = player_record();
    if (selector != 0xFFu)
        work->viewer = control_record_at((int32_t)((selector & 0x7Fu) << 9));
    if (!prepare_record_viewer(record, work->viewer, &work->d4_state)) {
        work->route = RECORD_VIEW_UPDATE_ZONE;
        resolve_record_zone_view(record);
        return 1;
    }
    work->route = RECORD_VIEW_UPDATE_PLACED;
    place_record_view_point(record, work->viewer, work->d4_state, &work->point);
    finish_record_view_status(record, work->viewer);
    return 1;
}

void aim_record_at_view(ControlRecord *record, const SceneStreamEntry *source) {
    int16_t select = (int16_t)source->source_word;
    int32_t elevation = 0, azimuth = 0, x, z;

    if (select < 0) {
        int16_t at = (int16_t)(select & 0x7F00), v[5];
        const uint8_t *entry;
        int k;

        if (!at) return;
        entry = ((uint8_t *)&native_game_image.view_parameter_table)
              + (int32_t)native_game_image.view_parameter_table[((int32_t)(int16_t)(at >> 7)) / 2];
        for (k = 0; k < 5; k++) v[k] = ((const WordTable *)entry)->w[k];
        set_record_view(record, v[0], v[1], v[2], v[3], (uint32_t)(int32_t)v[4]);
        record->view_link = 0xFF;
        x = (int32_t)((uint32_t)swapped_word(v[0]) << 6) + (int32_t)((uint32_t)(int32_t)v[2] << 8);
        z = (int32_t)((uint32_t)swapped_word(v[1]) << 6) + (int32_t)((uint32_t)(int32_t)v[3] << 8);
    } else {
        uint16_t index = (uint16_t)(select & 0xFF00);
        ControlRecord *other = control_record_at((int32_t)(int16_t)(index * 2));

        if (!(other->head & 0x40)) return;
        set_record_view(record, ((int16_t)other->cell_x), ((int16_t)other->cell_z), other->x_fraction, other->z_fraction, ((uint32_t)other->height));
        record->view_link = (uint8_t)((index >> 8) | 0x80);
        x = ((int32_t)other->position[0]);
        z = ((int32_t)other->position[2]);
    }
    x -= ((int32_t)record->position[0]);
    z -= ((int32_t)record->position[2]);
    track_direction(&elevation, &azimuth, x, 0, z, -1);
    set_record_orientation(record, 0, native_game_image.tracked_heading, 0);
}
