/* Indexed control-record phase, signed response, and damping ($C13D84). */
#include "flight/indexed_record_update.h"

#include "game/globals.h"
#include "flight/control_records.h"
#include "math/fixed_math.h"
#include "flight/simulation_time.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"

static uint8_t phase(gaddr record) { return GAME_GET(ControlRecord, record, f2B); }
static void set_phase(gaddr record, uint8_t value) { GAME_SET(ControlRecord, record, f2B, value); }
static uint16_t header(gaddr record) { return GAME_GET(ControlRecord, record, f02w); }
static void set_header(gaddr record, uint16_t value) { GAME_SET(ControlRecord, record, f02w, value); }

/* Throttle phase and its hold counter are discrete input history. Scaling
 * both turns a one-sample pulse into a fraction of a fraction, and changes
 * when afterburner/idle flags are reached. Speed, fuel and movement below
 * still integrate at the selected physics rate. */

static void phase_rise(gaddr record, int16_t index, int16_t step) {
    int8_t value;
    set_header(record, header(record) & (uint16_t)~0x0400u);
    value = (int8_t)(phase(record) + (native_simulation_source_due()?step:0));
    set_phase(record, (uint8_t)value);
    if (value < 0x78) return;

    if (header(record) & 0x2000u) {
        if (!(header(record) & 0x0008u)) {
            set_header(record, header(record) | 0x0008u);
            GAME_VAR_SET(Vars_C4, bar_redraws_a, 2);
            if (index == GAME_VAR_GET_AS(s16, Vars_C4, target_record)) {
                GAME_VAR_SET(Vars_C4, fire_state, 0xFD);
                GAME_VAR_SET(Vars_C4, fire_alert_countdown, 6);
            }
        }
    } else {
        set_header(record, header(record) | 0x2000u);
        GAME_SET(ControlRecord, record, controls, GAME_GET(ControlRecord, record, controls) & 0xFCu);
        if (index == 0) GAME_VAR_SET(Vars_C4, function_key_level, 0);
    }
    set_phase(record, 0x78);
}

static void phase_fall(gaddr record, int16_t index, int16_t step) {
    int8_t value;
    uint16_t bits = header(record) & (uint16_t)~0x2000u;
    set_header(record, bits);
    if (bits & 0x0008u) {
        set_header(record, bits & (uint16_t)~0x0008u);
        set_phase(record, (uint8_t)(phase(record) - native_simulation_source_due()));
        GAME_VAR_SET(Vars_C4, bar_redraws_a, 2);
        if (index == GAME_VAR_GET_AS(s16, Vars_C4, target_record)) GAME_VAR_SET(Vars_C4, fire_state, 0xFC);
        return;
    }

    value = (int8_t)phase(record);
    if (value >= 0) {
        value = (int8_t)(value - (native_simulation_source_due()?4:0));
        set_phase(record, (uint8_t)value);
        if (value >= 0) return;
        if (GAME_GET(ControlRecord, record, state) & 0x08u) {
            set_phase(record, 0);
            return;
        }
        if (bits & 0x0400u) return;
        GAME_SET(ControlRecord, record, controls, GAME_GET(ControlRecord, record, controls) & 0xFCu);
        set_phase(record, 0);
        set_header(record, bits | 0x0400u);
        return;
    }

    value = (int8_t)(value - (native_simulation_source_due()?step:0));
    set_phase(record, (uint8_t)value);
    if (value < -0x20) set_phase(record, 0xE0);
}

static void publish_control_words(gaddr record, int16_t distance) {
    int16_t word = GAME_VAR_GET_AS(s16, Vars_C4, control_accumulator_y);
    if ((int8_t)GAME_VAR_GET(Vars_C4, mode_select) == 2 || !GAME_VAR_GET(Vars_C4, player_ready)) return;
    if (word < 0x3C0 && distance <= 0x10) return;

    if (word < 0) {
        GAME_VAR_SET(Vars_C4, control_accumulator_y, 0);
        GAME_VAR_SET(Vars_C4, function_key_level, 0xFF);
    } else if (header(record) & 0x0008u) {
        if (word < 0x360) GAME_VAR_SET(Vars_C4, function_key_level, (uint8_t)(word >> 3));
    } else if (word != 0) {
        if (!phase(record) && !GAME_VAR_GET(Vars_C4, target_record)) GAME_VAR_SET(Vars_C4, fire_state, 0xFE);
        GAME_VAR_SET(Vars_C4, function_key_level, (uint8_t)(word >> 3));
    }
    GAME_VAR_SET(Vars_C4, control_accumulator_companion, GAME_VAR_GET(Vars_C4, control_accumulator_y));
}

void prepare_indexed_record_context(IndexedRecordWork *work) {
    gaddr record;
    int16_t index = GAME_VAR_GET_AS(s16, Vars_C4, stream_mode);
    int16_t distance = 0;
    int16_t step = 0;
    uint8_t controls;

    record = CONTROL_RECORDS + (gaddr)(int32_t)(index * CONTROL_RECORD_BYTES);
    work->record = record;
    work->index = index;
    work->neg_word_6c = (int16_t)-GAME_GET_AS(s16, ControlRecord, record, f6C);
    GAME_VAR_SET(Vars_C1, current_record, record);

    if (!GAME_GET(ControlRecord, record, f72)) {
        set_phase(record, 0);
        if (index == 0 && GAME_VAR_GET(Vars_C4, player_ready)) {
            GAME_VAR_SET(Vars_C4, control_accumulator_companion, 0);
            GAME_VAR_SET(Vars_C4, control_accumulator_y, 0);
        }
        set_header(record, header(record) & (uint16_t)~0x0008u);
    } else if(native_simulation_source_due()) {
        if (index == 0) {
            distance = (int16_t)(GAME_VAR_GET(Vars_C4, control_accumulator_companion) -
                                 GAME_VAR_GET(Vars_C4, control_accumulator_y));
            if (distance < 0) distance = (int16_t)-distance;
        }

        controls = GAME_GET(ControlRecord, record, controls) & 3u;
        if (controls == 0) {
            GAME_SET(ControlRecord, record, f39, (GAME_GET(ControlRecord, record, f39) & 0xF0u) | 1u);
        } else {
            uint8_t count = (uint8_t)((GAME_GET(ControlRecord, record, f39) & 0x0Fu) + native_simulation_source_due());
            if (count > 8) count = 8;
            else GAME_SET(ControlRecord, record, f39, (GAME_GET(ControlRecord, record, f39) & 0xF0u) | count);
            step = (int16_t)(count >> 1);
            if (step && !phase(record) && index == GAME_VAR_GET_AS(s16, Vars_C4, target_record))
                GAME_VAR_SET(Vars_C4, fire_state, 0xFE);

            if (controls == 1) phase_rise(record, index, step);
            else if (controls == 2) phase_fall(record, index, step);

            if (index == 0) {
                int16_t clipped = GAME_GET_AS(s8, ControlRecord, record, f2B);
                if (clipped < 0) clipped = 0;
                if (GAME_VAR_GET(Vars_C4, player_ready) &&
                    (GAME_VAR_GET_AS(s16, Vars_C4, control_accumulator_y) >= 0x3C0 || distance < 0x10)) {
                    uint16_t scaled = (uint16_t)(clipped << 3);
                    GAME_VAR_SET(Vars_C4, control_accumulator_companion, scaled);
                    if (GAME_VAR_GET_AS(s16, Vars_C4, control_accumulator_y) >= 0)
                        GAME_VAR_SET(Vars_C4, control_accumulator_y, scaled);
                }
            }
        }
        if (index == 0) publish_control_words(record, distance);
    }

    work->reference_distance = distance;
    work->phase_byte_scaled = (int16_t)((uint32_t)(int32_t)GAME_GET_AS(s8, ControlRecord, record, f2B) << 8);
}

IndexedSignedRoute prepare_indexed_signed_terms(IndexedRecordWork *work) {
    gaddr record = work->record;
    int16_t current = (int16_t)-work->neg_word_6c;
    int16_t bound;

    work->current_word_6c = current;
    work->attitude_adjustment = current < 0x800 ? 0 : attitude_term();
    if (!(GAME_VAR_GET(Vars_C4, cockpit_flags) & 0x40u) || (GAME_VAR_GET(Vars_C4, message_state) & 0x4000u))
        return INDEXED_COMMON_TAIL;
    if (!work->phase_byte_scaled && !(header(record) & 0x0008u))
        return INDEXED_EMPTY_ROUTE;
    if (!GAME_GET(ControlRecord, record, f72)) return INDEXED_EMPTY_ROUTE;
    if (!(header(record) & 0x0008u)) return INDEXED_OTHER_ROUTE;

    GAME_SET(ControlRecord, record, f72, GAME_GET(ControlRecord, record, f72) + (uint32_t)native_simulation_delta(record+0x72,-0x600));
    bound = (int16_t)(0x3A98 - work->attitude_adjustment);
    if (bound > 0x4650) bound = 0x4650;
    if (!(GAME_GET(ControlRecord, record, f7C) & 0x70u)) bound = (int16_t)(bound - (bound >> 2));
    if (GAME_GET(ControlRecord, record, head) & 0x0800u) bound = (int16_t)(bound - (bound >> 2));
    work->comparison_bound = bound;

    if (current < bound) {
        if (work->neg_word_6c > 0) work->neg_word_6c = (int16_t)(work->neg_word_6c - 0x78);
        else if (!(header(record) & 0x0080u)) {
            work->neg_word_6c = (int16_t)(work->neg_word_6c -
                                        (current > 0x1D4C ? 0x2D : 0x36));
        } else {
            ease_record_26(-0x25);
            work->neg_word_6c = (int16_t)(work->neg_word_6c + GAME_GET_AS(s16, ControlRecord, record, f26));
        }
    } else if ((int32_t)current > (int32_t)bound + 0x3C) {
        work->neg_word_6c = (int16_t)(work->neg_word_6c + 0x3C);
    }
    return INDEXED_COMMON_TAIL;
}

void settle_empty_indexed_record(IndexedRecordWork *work) {
    gaddr record = work->record;
    int16_t value = work->neg_word_6c;
    int16_t current = work->current_word_6c;

    if (header(record) & 0x0080u) {
        ease_record_26(0);
        if (value > 0) value = value > 15 ? (int16_t)(value - 15) : 0;
        else value = current > 15 ? (int16_t)(value + 15) : 0;
    } else if (value > 0) {
        if (value > 0x90) value = value > 0x52 ? (int16_t)(value - 0x52) : 0;
        else value = value > 0x3C ? (int16_t)(value - 0x3C) : 0;
    } else {
        if (current > 0x1D4C) value = (int16_t)(value + 0x52);
        if (current < 0x5DC) {
            if (current > 0x1E) value = (int16_t)(value + 0x1E);
        } else {
            value = current > 0x3C ? (int16_t)(value + 0x3C) : 0;
        }
    }
    work->neg_word_6c = value;
}

static int16_t toward_bound_without_flag(IndexedRecordWork *work, int16_t bound) {
    gaddr record = work->record;
    int16_t current = work->current_word_6c;
    int16_t neg = work->neg_word_6c;

    bound = (int16_t)(bound - (bound >> 2));
    if (GAME_GET(ControlRecord, record, status) & 1u) bound = (int16_t)(bound >> 2);
    if (bound > 0x1FEF) bound = 0x1FEF;
    bound = (int16_t)(bound - work->attitude_adjustment);
    if (GAME_GET(ControlRecord, record, head) & 0x0800u) bound = (int16_t)(bound - (bound >> 2));
    if (!(GAME_GET(ControlRecord, record, f7C) & 0x70u)) bound = (int16_t)(bound - (bound >> 2));
    work->comparison_bound = bound;

    if (current < bound) {
        if (neg > 0) neg = (int16_t)(neg - 0x78);
        else neg = (int16_t)(neg - ((int32_t)bound - current < 0x150 ? 5 : 0x2A));
        if ((int16_t)-neg > bound) neg = (int16_t)-bound;
    } else if ((int32_t)current > (int32_t)bound + 0x3C) {
        if (current > 0x1D4C) neg = (int16_t)(neg + 0x52);
        else neg = (int16_t)(neg + ((int32_t)current - bound < 0x1E0 ? 7 : 0x3C));
    }
    return neg;
}

static int16_t toward_bound_with_flag(IndexedRecordWork *work, int16_t bound) {
    gaddr record = work->record;
    int16_t current = work->current_word_6c;
    int16_t delta = 0;
    uint8_t flags = GAME_GET(ControlRecord, record, state);

    bound = (int16_t)(bound - (bound >> 2));
    if (!(flags & 0x08u) && GAME_GET_AS(s8, ControlRecord, record, f2B) < 0x0C) bound = 0;
    if (!(flags & 0x44u)) bound = (int16_t)(bound >> 1);
    else if (GAME_GET(ControlRecord, record, status) & 1u) bound = 0;
    work->comparison_bound = bound;

    if (current < bound) {
        if (work->neg_word_6c > 0) delta = -0x78;
        else delta = (int16_t)-((int16_t)((int16_t)(bound - current) >> 8) +
                                 ((flags & 0x08u) ? 0x42 : 0x16));
    } else if ((int32_t)current > (int32_t)bound + 15) delta = 15;
    ease_record_26(delta);
    if (delta) work->neg_word_6c = (int16_t)(work->neg_word_6c + GAME_GET_AS(s16, ControlRecord, record, f26));
    return bound;
}

void update_indexed_other_route(IndexedRecordWork *work) {
    gaddr record = work->record;
    int16_t phase_value = work->phase_byte_scaled;
    int16_t magnitude = phase_value < 0 ? (int16_t)-phase_value : phase_value;
    int16_t reduction = (int16_t)(magnitude >> 9);
    uint16_t h = header(record);

    GAME_SET(ControlRecord, record, f72, GAME_GET(ControlRecord, record, f72) + (uint32_t)native_simulation_delta(record+0x72,-reduction));
    if (phase_value >= 0) {
        work->current_word_6c = (int16_t)-work->neg_word_6c;
        if (h & 0x0080u) {
            int16_t bound = (int16_t)(phase_value >> 3);
            toward_bound_with_flag(work, bound);
        } else {
            int16_t bound = (int16_t)(phase_value >> 1);
            bound = (int16_t)(bound - (phase_value >> 3));
            work->neg_word_6c = toward_bound_without_flag(work, bound);
        }
    } else if (!(h & 0x0080u)) {
        int16_t neg = work->neg_word_6c;
        if (neg < 0) neg = (int16_t)(neg + 0x57);
        else {
            int16_t bound = (int16_t)-phase_value;
            bound = (int16_t)(bound - (bound >> 2));
            if (neg > bound) neg = (int16_t)(neg - 0x2A);
            else if (neg < (int16_t)(bound - 0x2A)) neg = (int16_t)(neg + 0x2A);
        }
        work->neg_word_6c = neg;
    } else {
        int16_t delta = 0;
        if (work->neg_word_6c < 0) delta = 0x3C;
        else {
            int16_t bound = (int16_t)((int16_t)-phase_value >> 4);
            bound = (int16_t)(bound - (bound >> 2));
            if (!(GAME_GET(ControlRecord, record, state) & 0x04u)) bound = (int16_t)(bound >> 1);
            if (work->neg_word_6c > bound) delta = -0x16;
            else if (work->neg_word_6c < (int16_t)(bound - 0x16)) delta = 0x16;
            work->comparison_bound = bound;
        }
        ease_record_26(delta);
        if (delta) work->neg_word_6c = (int16_t)(work->neg_word_6c + GAME_GET_AS(s16, ControlRecord, record, f26));
    }
}

void update_indexed_record(IndexedRecordWork *work) {
    IndexedSignedRoute route;
    prepare_indexed_record_context(work);
    route = prepare_indexed_signed_terms(work);
    if (route == INDEXED_EMPTY_ROUTE) settle_empty_indexed_record(work);
    else if (route == INDEXED_OTHER_ROUTE) update_indexed_other_route(work);
    finish_indexed_record_update(work);
}

void finish_indexed_record_update(IndexedRecordWork *work) {
    gaddr record = work->record;
    gaddr word_6c = record + 0x6C;
    const uint16_t before=GAME_GET(Shape_w0, word_6c, w0);
    uint16_t h = header(record);
    int16_t value = (int16_t)-work->neg_word_6c;
    int use_bounded_decay = 0;

    work->current_word_6c = value;
    if (work->index == 0) {
        uint16_t flags = GAME_VAR_GET(Vars_C4, update_display_flags);
        if (value < 0x20D0) GAME_VAR_SET(Vars_C4, update_display_flags, flags & (uint16_t)~0x4000u);
        else if (!(flags & 0x4000u)) {
            GAME_VAR_SET(Vars_C4, update_display_flags, flags | 0x4000u);
            GAME_VAR_SET(Vars_C4, redraw_keep_state, 3);
            GAME_VAR_SET(Vars_C4, fire_state, 0xFA);
            GAME_VAR_SET(Vars_C4, fire_alert_countdown, 2);
        }
    }

    if ((h & 0xC000u) == 0xC000u) decay_outside_limit(word_6c, 7, 3);
    else if ((h & 0x0080u) && (GAME_GET(ControlRecord, record, head) & 0x0800u) && GAME_GET_AS(s16, Shape_w0, word_6c, w0) > 0x40)
        decay_outside_limit(word_6c, 15, 4);
    else if ((h & 0x0080u) && (GAME_GET(ControlRecord, record, f7C) & 0x80u))
        decay_outside_limit(word_6c, 31, 5);
    else if (GAME_GET(ControlRecord, record, status) & 1u) decay_outside_limit(word_6c, 3, 2);
    else if (GAME_GET(ControlRecord, record, state) & 0x08u) use_bounded_decay = 1;
    else GAME_SET(Shape_w0, word_6c, w0, (uint16_t)value);

    if (use_bounded_decay) {
        int32_t phase_value = GAME_GET_AS(s8, ControlRecord, record, f2B);
        if (phase_value < 0x6C && phase_value > -0x6C) decay_outside_limit(word_6c, 7, 3);
        else GAME_SET(Shape_w0, word_6c, w0, (uint16_t)value);
    }
    GAME_SET(Shape_w0, word_6c, w0, native_simulation_word(word_6c,before,GAME_GET(Shape_w0, word_6c, w0)));
    work->helper_record = CONTROL_RECORDS + (gaddr)(int32_t)GAME_VAR_GET_AS(s16, Vars_C4, script_record);
    work->helper_m6c = GAME_GET_AS(s16, ControlRecord, work->helper_record, f6C);
    work->helper_m6e = GAME_GET_AS(s16, ControlRecord, work->helper_record, f6E);
    work->helper_old76 = GAME_GET_AS(s16, ControlRecord, work->helper_record, f76);
    work->helper_enabled = GAME_VAR_GET(Vars_C4, record_updates_on) != 0;
    update_record_76_78();
    record = GAME_VAR_GET(Vars_C1, current_record);
    GAME_SET(ControlRecord, record, f6E, (uint16_t)(GAME_GET(ControlRecord, record, f78) + GAME_GET(ControlRecord, record, f6C)));
}
