/* Source-order drawing heads of the postflight tuple and fixed-point variants. */
#include "cockpit/postflight_variants.h"

#include "game/globals.h"
#include "game/memory.h"
#include "render/plot.h"
#include "render/render_line.h"
#include "render/render_span.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

#define POSTFLIGHT_TUPLES 0xC3128Au
#define POSTFLIGHT_POINT_TABLE 0xC4E71Cu
#define POSTFLIGHT_PREFIX_GATE 0xC45838u
#define POSTFLIGHT_PREFIX_TICK 0xC45883u
#define POSTFLIGHT_PREFIX_BITS 0xC4586Du
#define POSTFLIGHT_SCAN_REQUEST 0xC457B9u

static int16_t add_word(int16_t a, int16_t b) {
    return (int16_t)((uint16_t)a + (uint16_t)b);
}

static int horizontal_visible(int16_t x) {
    return x >= 0 && x < 0x140;
}

void draw_postflight_tuple_pairs(void) {
    gaddr tuple = POSTFLIGHT_TUPLES;
    int pair;
    native_game_image.page.c4.vars.u5954.current_colour = 3;
    for (pair = 0; pair < 2; ++pair, tuple += 8) {
        int16_t x0 = add_word(GAME_REF(Shape_w0_w2_w4_w6, tuple)->w0, native_game_image.page.c4.vars.span_origin_y);
        int16_t x1 = add_word(GAME_REF(Shape_w0_w2_w4_w6, tuple)->w4, native_game_image.page.c4.vars.span_origin_y);
        int16_t y0, y1;
        if (!horizontal_visible(x0) || !horizontal_visible(x1)) continue;
        y0 = add_word(GAME_REF(Shape_w0_w2_w4_w6, tuple)->w2, native_game_image.page.c4.vars.redraw_state_word);
        y1 = add_word(GAME_REF(Shape_w0_w2_w4_w6, tuple)->w6, native_game_image.page.c4.vars.redraw_state_word);
        draw_line_to_row(x0, y0, x1, y1, 0xC7);
    }
}

void draw_postflight_fixed_quad(void) {
    int16_t x, y;
    x = add_word(0x9D, native_game_image.page.c4.vars.span_origin_y);
    if (!horizontal_visible(x)) return;
    y = add_word(0xA8, native_game_image.page.c4.vars.redraw_state_word);
    native_game_image.page.c4.vars.u5954.current_colour = 0xC;
    plot_pixel(x, y);

    x = add_word(0x9F, native_game_image.page.c4.vars.span_origin_y);
    if (!horizontal_visible(x)) return;
    y = add_word(0xA8, native_game_image.page.c4.vars.redraw_state_word);
    plot_pixel(x, y);

    x = add_word(0x9E, native_game_image.page.c4.vars.span_origin_y);
    y = add_word(0xA8, native_game_image.page.c4.vars.redraw_state_word);
    plot_pixel(x, y);
    y = add_word(0xA7, native_game_image.page.c4.vars.redraw_state_word);
    plot_pixel(x, y);
}

int begin_postflight_variant_tail(PostflightVariantWork *work) {
    gaddr cursor;
    int i;
    if (!native_game_image.page.c4.vars.postflight_prefix_gate) return 0;

    work->table = POSTFLIGHT_POINT_TABLE + (native_game_image.page.c4.vars.draw_page ? 0x28u : 0u);
    cursor = work->table;
    native_game_image.page.c4.vars.u5954.current_colour = 0;
    for (i = 0; i < 11; ++i) {
        int16_t x = ((int16_t)GAME_REF(Shape_w0, cursor)->w0);
        int16_t y;
        cursor += 2;
        if (x == -1) break;
        y = ((int16_t)GAME_REF(Shape_w0, cursor)->w0);
        cursor += 2;
        if (x < 0) plot_pixel_pair((int16_t)((uint16_t)x & 0x7FFFu), y);
        else plot_pixel(x, y);
    }
    native_game_image.page.c4.vars.postflight_prefix_tick = (uint8_t)(native_game_image.page.c4.vars.postflight_prefix_tick + 1u);
    native_game_image.page.c4.vars.postflight_prefix_bits = 0;
    work->vector_stream = LIST_BUFFER + 12;
    work->records_seen = 1;
    for (i = 0; i < 3; ++i)
        work->vector[i] = rd_s32(GAME_ADDR(Vars_C4, Vars_C4_base, uE2BC.list_buffer) + (gaddr)(4 * i));
    work->has_vector = (work->vector[0] | work->vector[1] | work->vector[2]) != 0;
    return 1;
}

static int32_t shifted_with_carry(int32_t value, int shift) {
    if (!shift) return value;
    int32_t shifted = value >> shift;
    return shifted + (((uint32_t)value >> (shift - 1)) & 1u);
}

int select_postflight_variant_record(PostflightVariantWork *work) {
    uint16_t offset;
    uint8_t flags;
    if (!work->has_vector) return 0;

    work->source_x = work->vector[0];
    work->source_z = work->vector[2];
    work->screen_x = shifted_with_carry(work->source_x, 13);
    work->screen_y = shifted_with_carry(work->source_z, 13);
    work->record_word = GAME_REF(Shape_lnC_w0, (work->vector_stream) - 12u)->w0;
    if (!(work->record_word & 0x10u)) return 0;

    offset = (uint16_t)((work->record_word & 0xFF00u) << 1);
    work->record = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)(int16_t)offset);
    flags = work->record->u00.s00.u00.s00.f00b;
    work->record_flags_before_select = flags;
    if (offset == ((uint16_t)native_game_image.page.c4.vars.view_record) || !(work->record->u00.s00.u00.s00.flags & 0x40u) ||
        (work->record->u00.s00.u02.s02.f03 & 0x80u)) goto reject;

    work->screen_x = (int32_t)(0u - (uint32_t)work->screen_x);
    if (work->screen_x > 0x1B || work->screen_x < -0x1B) goto reject;
    work->screen_y = (int32_t)(0u - (uint32_t)work->screen_y);
    if (work->screen_y >= 0x16 || work->screen_y < -0x10) goto reject;
    return 1;

reject:
    work->record->u00.s00.u00.s00.f00b = (uint8_t)(flags & (uint8_t)~0x40u);
    return 0;
}

static int32_t abs_long(int32_t value) {
    return value < 0 ? (int32_t)(0u - (uint32_t)value) : value;
}

static void set_prefix_bit(unsigned bit) {
    native_game_image.page.c4.vars.postflight_prefix_bits = (uint8_t)(native_game_image.page.c4.vars.postflight_prefix_bits | (uint8_t)(1u << bit));
}

void classify_postflight_variant_record(PostflightVariantWork *work) {
    ControlRecord *record = work->record;
    uint8_t mode = native_game_image.page.c4.vars.mode_select, category;

    if (mode != 0x7Du && mode != 2u) {
        if (abs_long(work->source_x) > 0x10000 ||
            abs_long(work->source_z) > 0x10000) {
            record->status = (uint8_t)(record->status & ~0x40u);
            goto finish;
        }
        record->status = (uint8_t)(record->status | 0x40u);
        category = record->f62 & 0xF0u;
        if (category != 0x20u) {
            if (native_game_image.page.c4.vars.selected_record >= 0 && category == 0x10u &&
                ((uint16_t)native_game_image.page.c4.vars.view_record) == 0) {
                int8_t countdown = ((int8_t)native_game_image.page.c4.vars.player_flags_f);
                if (countdown == 0) native_game_image.page.c4.vars.player_flags_f = 0x1E;
                else if (countdown > 0)
                    native_game_image.page.c4.vars.player_flags_f = (uint8_t)(countdown == 1 ? 0xFF : countdown - 1);
            }
            if (!(record->status & 2u) &&
                !(record->u00.s00.u00.head & 0x0600u) &&
                !(record->u00.s00.u02.s02.f03 & 0x80u) && category != 0x30u) {
                if (category == 0) {
                    if (!(record->u00.s00.u00.s00.flags & 8u) &&
                        (record->view_link & 0x7Fu) == native_game_image.page.c4.vars.target_record) {
                        set_prefix_bit(record->f62 == 0 ? 4 : 5);
                    }
                } else if (record->u00.s00.u00.s00.flags & 8u) {
                    set_prefix_bit(1);
                } else if (record->f62 == 0x15u) {
                    set_prefix_bit(3);
                } else {
                    set_prefix_bit(2);
                }
            }
        }
    }
finish:
    if (work->record_word & 0x10u)
        record->u00.s00.u00.s00.f00b = (uint8_t)(record->u00.s00.u00.s00.f00b | 0x40u);
}

int submit_postflight_variant_record(PostflightVariantWork *work) {
    ControlRecord *viewed = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)native_game_image.page.c4.vars.view_record);
    uint16_t viewed_shift = viewed->f63 & 15u;
    int32_t x = (int32_t)(0u - (uint32_t)shifted_with_carry(work->source_x, viewed_shift));
    int32_t y = (int32_t)(0u - (uint32_t)shifted_with_carry(work->source_z, viewed_shift));
    uint16_t offset = (uint16_t)((work->record_word & 0xFF00u) << 1);
    ControlRecord *selected = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)(int16_t)offset);
    uint8_t category;
    int pair;
    int16_t screen_x, screen_y;

    work->submitted_point = 0;

    if (x > 0x1B || x < -0x1B || y >= 0x16 || y < -0x10) return 0;
    screen_x = add_word(add_word((int16_t)x, 0x9E), native_game_image.page.c4.vars.span_origin_y);
    if (!horizontal_visible(screen_x) || !(work->record_word & 0x10u)) return 1;
    screen_y = add_word((int16_t)y, 0xA7);
    if (offset == ((uint16_t)native_game_image.page.c4.vars.selected_record) &&
        !(native_game_image.page.c4.vars.postflight_prefix_tick & 1u)) return 1;

    pair = (int32_t)(0u - (uint32_t)native_game_image.page.c4.vars.projection_y) <= selected->height;
    category = selected->f62 & 0xF0u;
    if (category == 0x20u || category == 0x30u) category = 5;
    else if (!(selected->status & 0x40u) ||
             (selected->status & 2u)) category = 8;
    else if (selected->u00.s00.u00.s00.flags & 8u) category = 4;
    else category = category == 0 ? 2 : 1;
    native_game_image.page.c4.vars.u5954.current_colour = category;

    if (work->table >= POSTFLIGHT_POINT_TABLE + (native_game_image.page.c4.vars.draw_page ? 0x50u : 0x28u))
        return 1;
    screen_y = add_word(screen_y, native_game_image.page.c4.vars.redraw_state_word);
    work->submit_x = screen_x;
    work->submit_y = screen_y;
    work->submitted_point = 1;
    work->submit_pair = pair;
    GAME_REF(Shape_w0_w2, work->table)->w0 = (uint16_t)screen_x | (pair ? 0x8000u : 0u);
    GAME_REF(Shape_w0_w2, work->table)->w2 = (uint16_t)screen_y;
    work->table += 4;
    if (pair) plot_pixel_pair(screen_x, screen_y);
    else plot_pixel(screen_x, screen_y);
    return 1;
}

void advance_postflight_variant_record(PostflightVariantWork *work, int marked) {
    int i;
    work->record_word = (uint16_t)((work->record_word & ~0x20u) |
                                    (marked ? 0x20u : 0u));
    GAME_REF(Shape_lnC_w0, (work->vector_stream) - 12u)->w0 = work->record_word;
    work->vector_stream += 16;
    work->records_seen = (uint16_t)(work->records_seen + 1u);
    for (i = 0; i < 3; ++i)
        work->vector[i] = rd_s32(GAME_ADDR(Shape_lnC_w0, (work->vector_stream) - 12u, lnC) + (gaddr)(4 * i));
    work->has_vector = (work->vector[0] | work->vector[1] | work->vector[2]) != 0;
}

static void process_postflight_variant_records_with_hooks(
    PostflightVariantWork *work, const PostflightVariantHooks *hooks) {
    while (work->has_vector) {
        int marked = 0;
        int selected = select_postflight_variant_record(work);
        if (hooks && hooks->after_select)
            hooks->after_select(work, selected, hooks->context);
        if (selected) {
            classify_postflight_variant_record(work);
            if (hooks && hooks->before_submit)
                hooks->before_submit(work, hooks->context);
            marked = submit_postflight_variant_record(work);
            if (hooks && hooks->after_submit)
                hooks->after_submit(work, marked, hooks->context);
        }
        advance_postflight_variant_record(work, marked);
        if (hooks && hooks->after_advance)
            hooks->after_advance(work, marked, hooks->context);
    }
}

void process_postflight_variant_records(PostflightVariantWork *work) {
    process_postflight_variant_records_with_hooks(work, 0);
}

static void add_postflight_event(uint32_t bits) {
    native_game_image.page.c4.vars.u5B54.event_bits = native_game_image.page.c4.vars.u5B54.event_bits | bits;
}

void resolve_postflight_variant_status(PostflightVariantWork *work) {
    uint8_t current = native_game_image.page.c4.vars.postflight_prefix_bits;
    uint8_t previous = native_game_image.page.c4.vars.threat_events;
    GAME_REF(Shape_w0, work->table)->w0 = 0xFFFFu;

    if (current & 0x10u) {
        if (!(previous & 0x10u)) add_postflight_event(1);
    } else if (current & 0x20u) {
        if (!(previous & 0x20u)) add_postflight_event(1);
    } else if (current & 8u) {
        if (!(previous & 8u)) {
            add_postflight_event(2);
            native_game_image.page.c4.vars.info_delay = 0x18;
        } else if (current & 4u) {
            if (!(previous & 4u)) {
                add_postflight_event(2);
                native_game_image.page.c4.vars.info_delay = 0x18;
            }
        } else if ((current & 2u) && !(previous & 2u) &&
                   native_game_image.page.c4.vars.mode_select != 5u) {
            add_postflight_event(0x800);
        }
    } else if (current & 4u) {
        if (!(previous & 4u)) {
            add_postflight_event(2);
            native_game_image.page.c4.vars.info_delay = 0x18;
        } else if ((current & 2u) && !(previous & 2u) &&
                   native_game_image.page.c4.vars.mode_select != 5u) {
            add_postflight_event(0x800);
        }
    } else if (!(current & 2u) || native_game_image.page.c4.vars.mode_select == 5u) {
        /* The source masks MESSAGE_CODE to one byte before comparing it
         * with $800E; no word can satisfy that comparison. */
    } else if (!(previous & 2u)) {
        add_postflight_event(0x800);
    }
    native_game_image.page.c4.vars.threat_events = current;
}

void scan_postflight_variant_records(void) {
    uint16_t offset = 0;
    if (!native_game_image.page.c4.vars.command_next_target_flag) return;
    native_game_image.page.c4.vars.command_next_target_flag = 0;

    if (native_game_image.page.c4.vars.selected_record >= 0) {
        for (;;) {
            uint16_t word = rd_u16(GAME_ADDR(Vars_C4, Vars_C4_base, uE2BC.list_buffer_word) + offset + 12u);
            uint16_t record_offset = (uint16_t)((word & 0xFF00u) << 1);
            if (record_offset == ((uint16_t)native_game_image.page.c4.vars.selected_record)) {
                offset = (uint16_t)(offset + 16u);
                break;
            }
            offset = (uint16_t)(offset + 16u);
            if (offset >= 0x460u) {
                native_game_image.page.c4.vars.message_code = 0x30u;
                offset = 0;
                break;
            }
        }
    }
    for (;;) {
        gaddr entry = LIST_BUFFER + offset;
        uint32_t combined = GAME_REF(Shape_l0_l4_l8_wC, entry)->l0 | GAME_REF(Shape_l0_l4_l8_wC, entry)->l4 | GAME_REF(Shape_l0_l4_l8_wC, entry)->l8;
        uint16_t word, record_offset;
        ControlRecord *record;
        uint8_t category;
        if (!combined) {
            native_game_image.page.c4.vars.selection_active = 0;
            native_game_image.page.c4.vars.selected_record = 0xFFFFu;
            return;
        }
        word = GAME_REF(Shape_l0_l4_l8_wC, entry)->wC;
        if ((word & 0x30u) != 0x30u) goto next;
        record_offset = (uint16_t)((word & 0xFF00u) << 1);
        record = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)(int16_t)record_offset);
        category = record->f62 & 0xF0u;
        if (category == 0 || category == 0x20u || category == 0x30u ||
            (record->status & 2u)) goto next;
        native_game_image.page.c4.vars.selected_record = record_offset;
        native_game_image.page.c4.vars.info_page = 1;
        native_game_image.page.c4.vars.info_request = 1;
        native_game_image.page.c4.vars.info_delay = 0xFFu;
        native_game_image.page.c4.vars.selection_active = (uint8_t)((offset >> 4) + 1u);
        native_game_image.page.c4.vars.message_state = (uint16_t)(native_game_image.page.c4.vars.message_state & 0xDFFFu);
        return;
next:
        offset = (uint16_t)(offset + 16u);
    }
}

static void run_postflight_variant_tail(const PostflightVariantHooks *hooks) {
    PostflightVariantWork work = {0};
    int active = begin_postflight_variant_tail(&work);
    if (hooks && hooks->after_prefix) hooks->after_prefix(&work, hooks->context);
    if (!active) return;
    process_postflight_variant_records_with_hooks(&work, hooks);
    work.previous_status = native_game_image.page.c4.vars.threat_events;
    resolve_postflight_variant_status(&work);
    if (hooks && hooks->after_resolve)
        hooks->after_resolve(&work, hooks->context);
    scan_postflight_variant_records();
}

void draw_postflight_tuple_variant_with_hooks(const PostflightVariantHooks *hooks) {
    draw_postflight_tuple_pairs();
    if (hooks && hooks->after_head) hooks->after_head(hooks->context);
    run_postflight_variant_tail(hooks);
}

void draw_postflight_fixed_variant_with_hooks(const PostflightVariantHooks *hooks) {
    draw_postflight_fixed_quad();
    if (hooks && hooks->after_head) hooks->after_head(hooks->context);
    run_postflight_variant_tail(hooks);
}

void draw_postflight_tuple_variant(void) {
    draw_postflight_tuple_variant_with_hooks(0);
}

void draw_postflight_fixed_variant(void) {
    draw_postflight_fixed_variant_with_hooks(0);
}

/* $C31226-$C31289. The positive activity route uses two BSR calls, so each
 * variant runs its complete shared tail before the next one begins. */
void draw_postflight_renderer_dispatch_with_hooks(const PostflightDispatchHooks *hooks) {
    int16_t position = 8;
    int32_t cursor = (int32_t)(0x16B8u + native_game_image.page.c4.vars.redraw_state_long);
    int16_t visible;
    native_game_image.page.c4.vars.u56E6.line_style = 0xFFFFFu;
    visible = bound_span(&position, 4, &cursor);
    if (hooks && hooks->after_bound) hooks->after_bound(hooks->context);
    if (visible < 0) return;

    if (native_game_image.page.c4.vars.gauge_refresh > 1) {
        native_game_image.page.c4.vars.postflight_point_table = 0xFFFFu;
        native_game_image.page.c4.vars.postflight_point_table_28 = 0xFFFFu;
    } else if (native_game_image.page.c4.vars.gauge_refresh < 1) {
        uint16_t route = native_game_image.page.c4.vars.u58DA.stream_skip & 0xEu;
        if (route == 0) {
            draw_postflight_tuple_variant_with_hooks(hooks ? hooks->tuple_hooks : 0);
            return;
        }
        if (route == 8) {
            draw_postflight_fixed_variant_with_hooks(hooks ? hooks->fixed_hooks : 0);
            return;
        }
        run_postflight_variant_tail(hooks ? hooks->tuple_hooks : 0);
        return;
    }
    draw_postflight_tuple_variant_with_hooks(hooks ? hooks->tuple_hooks : 0);
    draw_postflight_fixed_variant_with_hooks(hooks ? hooks->fixed_hooks : 0);
}

void draw_postflight_renderer_dispatch(void) {
    draw_postflight_renderer_dispatch_with_hooks(0);
}
