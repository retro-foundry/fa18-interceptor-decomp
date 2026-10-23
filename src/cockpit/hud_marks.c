/* The head-up display's fixed marks (see hud_marks.h). */
#include "cockpit/hud_marks.h"

#include "game/globals.h"
#include "cockpit/hud_readouts.h"
#include "game/memory.h"
#include "render/plot.h"
#include "render/render_line.h"
#include "cockpit/view_marks.h"
#include "flight/simulation_time.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

#define HUD_COLOUR  10
#define HUD_FRAME_LINES 5
#define HUD_FRAME_POINTS  0xC34560u /* word x, y per corner */
#define HUD_FRAME_COLOURS 0xC34578u /* word per line, 4 bytes apart */

static int16_t across(int16_t x) {
    return (int16_t)(x + native_game_image.page.c4.vars.span_origin_y);
}

static int16_t down(int16_t y) {
    return (int16_t)(y + native_game_image.page.c4.vars.redraw_state_word);
}

/* A 5-pixel dash at column x (moved) unless it leaves columns first..$13F. */
static void dash(int16_t x, int16_t y, int16_t first) {
    int16_t left = across(x);
    if (left < first || (int16_t)(left + 4) > 0x13B) return;
    draw_line(left, down(y), (int16_t)(left + 4), down(y));
}

/* A frame line from corner i to i + 1, its columns clamped to the screen
 * (one wholly off it is skipped). */
static void frame_line(int i) {
    uint8_t *p = (((uint8_t *)&native_game_image.page.c3.vars.hud_frame_points) + 4 * i);
    Shape_w0_w2_w4_w6 *p_ref = ((Shape_w0_w2_w4_w6 *)p);
    int16_t x0 = p_ref->w0, y0 = p_ref->w2, x1 = p_ref->w4, y1 = p_ref->w6;
    int16_t origin = native_game_image.page.c4.vars.span_origin_y;
    int32_t left = (int32_t)x0 + origin, right = (int32_t)x1 + origin;

    native_game_image.page.c4.vars.u5954.current_colour = (*(uint16_t *)((uint8_t *)native_game_image.page.c3.vars.hud_frame_colours + (int32_t)(4 * i)));
    x0 = (int16_t)left;
    x1 = (int16_t)right;
    if (left < 0) {
        x0 = 0;
        if (right < 0) return;
        if (x1 > 0x13F) x1 = 0x13F;
    } else if (x0 > 0x13F) {
        x0 = 0x13F;
        if (x1 > 0x13F) return;
    } else {
        if (right < 0) x1 = 0;
        if (x1 > 0x13F) x1 = 0x13F;
    }
    draw_line(x0, down(y0), x1, down(y1));
}

void draw_hud_marks(void) {
    int32_t centre = (int32_t)0x9F + native_game_image.page.c4.vars.span_origin_y;
    uint8_t type;
    int i;

    native_game_image.page.c4.vars.u56E6.line_style = 0xFFFFF;
    native_game_image.page.c4.vars.u5954.current_colour = HUD_COLOUR;
    if (centre >= 0 && (int16_t)centre < 0x140) {
        int16_t x = (int16_t)centre, y = down(0x47);
        plot_pixel(x, y);
        plot_pixel(x, (int16_t)(y + 1));
        plot_pixel(x, (int16_t)(y + 3));
        plot_pixel(x, (int16_t)(y + 4));
        dash(0x9D, 0x48, 4);
    }
    native_game_image.page.c4.vars.u5954.current_colour = HUD_COLOUR;
    dash(0x8D, 0x5A, 5);
    dash(0xAD, 0x5A, 5);
    type = control_record_at((int32_t)native_game_image.page.c4.vars.view_record)->f62;
    if (type != 0x10 && type != 0x11 && type != 0x12) return;
    for (i = 0; i < HUD_FRAME_LINES; i++) {
        native_game_image.page.c4.vars.hud_line_index = (uint16_t)(4 * i);
        frame_line(i);
    }
    native_game_image.page.c4.vars.hud_line_index = 4 * HUD_FRAME_LINES;
}

static void tick(int16_t x, int16_t y, int k) {
    plot_pixel(x, y);
    if (k == 1 || k == 3) plot_pixel(x, (int16_t)(y - 1));
}

void draw_tick_row(int16_t y) {
    int16_t centre = native_game_image.page.c4.vars.hud_centre_x, x;
    int32_t middle = (int32_t)centre + native_game_image.page.c4.vars.span_origin_y;
    int k;

    if (middle >= 0 && (int16_t)middle < 0x140) {
        plot_pixel((int16_t)middle, down(y));
        plot_pixel((int16_t)middle, (int16_t)(down(y) - 1));
    }
    for (x = (int16_t)middle, k = 0;; k++) {
        if ((int32_t)x + 10 < 0) break;
        x = (int16_t)(x + 10);
        if (x > 0x13F || x >= across(0xB9)) break;
        tick(x, y, k);
    }
    for (x = across(centre), k = 0;; k++) {
        if ((int32_t)x - 10 < 0) break;
        x = (int16_t)(x - 10);
        if (x > 0x13F || x <= across(0x85)) break;
        tick(x, y, k);
    }
}

#define BOX_CORNERS  0xC3458Cu /* word dx, dy per corner, the first repeated */
#define JITTER_STEPS 0xC34540u /* word dx, dy, by record 0's +$16 bits 2-4 */

#ifndef FA18_AMIGA
static const int16_t *presented_seeker;
const int16_t *native_hud_seeker_bind(const int16_t *position) {
    const int16_t *previous=presented_seeker;presented_seeker=position;return previous;
}
#endif

/* One axis of the seeker's step: a quarter (a half when fast) of the
 * distance, an eighth beyond 15, at most 1 (2) pixels. */
static int16_t seek(int16_t mark, int16_t target, int fast) {
    int16_t d = (int16_t)(mark - target), limit = fast ? 2 : 1;
    int near_shift = fast ? 1 : 2, far_shift = fast ? 2 : 4;

    if ((int32_t)mark - target >= 0) {
        d = (int16_t)(d > 15 ? d >> far_shift : d >> near_shift);
        if (d > limit) d = limit;
    } else {
        d = (int16_t)(d < -15 ? d >> far_shift : d >> near_shift);
        if (d < -limit) d = (int16_t)-limit;
    }
    return (int16_t)(mark - d);
}

static void step_seeker(int16_t tx, int16_t ty) {
    uint8_t kind = control_record_at((int32_t)native_game_image.page.c4.vars.view_record)->f63 & 0xF0;
    int16_t sx = native_game_image.seeker_mark.value.u00.s00.x, sy = native_game_image.seeker_mark.value.u00.s00.y;
    int fast = (native_game_image.page.c4.vars.u5B50.warning_causes & 0x4000) != 0;

#ifndef FA18_AMIGA
    if(presented_seeker && kind && tx>0) {
        native_game_image.seeker_mark.value.u00.s00.x = presented_seeker[0];native_game_image.seeker_mark.value.u00.s00.y = presented_seeker[1];
        return;
    }
#endif
    if (!kind || tx <= 0) {
        if(sx>0) native_simulation_time_reset(((uint8_t *)&native_game_image.seeker_mark.value),4);
        native_game_image.seeker_mark.value.u00.s00.x = 0xFFFF;
        native_game_image.seeker_mark.value.u00.s00.y = (uint16_t)sx; /* the old x, as the original stores it */
    } else if (sx <= 0) {
        native_simulation_time_reset(((uint8_t *)&native_game_image.seeker_mark.value),4);
        native_game_image.seeker_mark.value.u00.s00.x = 0x9F;
        native_game_image.seeker_mark.value.u00.s00.y = 0x5B;
    } else {
        /* C342D0 makes four capped pixel steps per original update.
         * Retain its nonlinear seek and signed rounding, but integrate those
         * increments over the selected fine timestep (including subpixels). */
        native_game_image.seeker_mark.value.u00.s00.x = native_simulation_word(((uint8_t *)&native_game_image.seeker_mark.value),(uint16_t)sx,(uint16_t)seek(sx, tx, fast));
        native_game_image.seeker_mark.value.u00.s00.y = native_simulation_word(((uint8_t *)&native_game_image.seeker_mark.value.u00.s00.y),(uint16_t)sy,(uint16_t)seek(sy, ty, fast));
    }
}

static int16_t clamp_column(int32_t x) {
    if (x < 0) return 0;
    return (int16_t)x > 0x13F ? 0x13F : (int16_t)x;
}

/* One side of the box around (x, y), clipped to the HUD frame's inside; a
 * side lying wholly outside it is skipped. */
static void box_side(int i, int16_t x, int16_t y) {
    uint8_t *c = (((uint8_t *)&native_game_image.box_corners.at[0]) + 4 * i);
    Shape_w0_w2_w4_w6 *c_ref = ((Shape_w0_w2_w4_w6 *)c);
    int16_t dx0 = c_ref->w0, dy0 = c_ref->w2, origin = native_game_image.page.c4.vars.span_origin_y;
    int16_t x0 = clamp_column((int32_t)x + dx0), x1 = clamp_column((int32_t)x + c_ref->w4);
    int16_t y0 = down((int16_t)(y + dy0)), y1 = down((int16_t)(y + c_ref->w6));
    int16_t left = (int16_t)(((int16_t)native_game_image.page.c3.vars.hud_frame_points) + 1 + origin);
    int32_t right = (int32_t)(int16_t)(((int16_t)native_game_image.page.c3.vars.hud_frame_points_10) - 1) + origin;
    int16_t top = down(((int16_t)native_game_image.page.c3.vars.hud_frame_points_06)), bottom = down(((int16_t)native_game_image.page.c3.vars.hud_frame_points_02));

    if (left > 0x13F) return;
    if (x0 < left) {
        if (x0 == x1 && dx0 < 0) return;
        x0 = left;
    }
    if (x1 < left) x1 = left;
    if (right < 0) return;
    if (x0 > (int16_t)right) {
        if (x0 == x1 && dx0 >= 0) return;
        x0 = (int16_t)right;
    }
    if (x1 > (int16_t)right) x1 = (int16_t)right;
    if (y0 < top) {
        if (y0 == y1 && dy0 < 0) return;
        y0 = top;
    }
    if (y1 < top) y1 = top;
    if (y0 > bottom) y0 = bottom;
    if (y1 > bottom) y1 = bottom;
    draw_line(x0, y0, x1, y1);
}

void draw_target_box(void) {
    int i;

    native_game_image.page.c4.vars.hud_line_index = 0;
    native_game_image.page.c4.vars.u5954.current_colour = HUD_COLOUR;
    for (i = 0; i < 4; i++) {
        int16_t x = native_game_image.target_mark.value.u00.s00.x, y = native_game_image.target_mark.value.u00.s00.y;
        if (!native_game_image.page.c4.vars.post_input_event) step_seeker(x, y);
        if (player_record()->u56.s56.f56w) {
            Shape_w0_w2 *step = (((Shape_w0_w2 *)(((uint8_t *)&native_game_image.jitter_steps.at[0]) + ((player_record()->u14.s14.f16 & 0x1C)))));
            x = (int16_t)(x + step->w0);
            y = (int16_t)(y + step->w2);
        }
        x = across(x);
        y = down(y);
        if (x <= 0 || y <= 0) return;
        box_side(i, x, y);
        native_game_image.page.c4.vars.hud_line_index = (uint16_t)(4 * (i + 1));
    }
    native_game_image.page.c4.vars.u593A.selection_marker = native_game_image.target_mark.value.u00.f00l;
    native_game_image.target_mark.value.u00.s00.x = 0xFFFF;
}

#define LOCKED   0x4000u /* WARNING_CAUSES: the seeker is on the target */
#define RELEASED 0x0200u /* WARNING_CAUSES: it has come off it */

static void set_bits(Shape_l0 *at, uint32_t bits, uint32_t clear) {
    at->l0 = (at->l0 & ~clear) | bits;
}

/* $C33DA4. */
static void drop_lock(void) {
    if (!(native_game_image.page.c4.vars.u5B50.warning_causes & (LOCKED | RELEASED))) return;
    set_bits(((Shape_l0 *)((uint8_t *)&native_game_image.page.c4.vars.u5B50.warning_causes)), 0, LOCKED | RELEASED);
    set_bits(((Shape_l0 *)((uint8_t *)&native_game_image.page.c4.vars.u5B54.event_bits)), 8, 0);
}

static void lose_lock(void) {
    set_bits(((Shape_l0 *)((uint8_t *)&native_game_image.page.c4.vars.u5B50.warning_causes)), RELEASED, LOCKED);
    set_bits(((Shape_l0 *)((uint8_t *)&native_game_image.page.c4.vars.u5B54.event_bits)), 0x100, 0);
}

static int display_step_9(void) {
    return (native_game_image.page.c4.vars.u58DA.s58DA.display_force & 0x1F) == 9;
}

static int16_t distance(int16_t a, int16_t b) {
    int16_t d = (int16_t)(a - b);
    return (int32_t)a - b < 0 ? (int16_t)-d : d;
}

void update_missile_cue(void) {
    ControlRecord *record = control_record_at((int32_t)native_game_image.page.c4.vars.view_record);
    uint8_t kind = record->f63 & 0xF0;
    int16_t x = native_game_image.seeker_mark.value.u00.s00.x, y = native_game_image.seeker_mark.value.u00.s00.y, reach;
    int on_target = 0;

    if (native_game_image.page.c4.vars.selected_record < 0 || kind == 0x10 || x < 0) {
        drop_lock();
        return;
    }
    if (x <= 0x60 || x >= 0xDE || y <= 0x2E || y >= 0x86) {
        drop_lock();
        native_game_image.page.c4.vars.shoot_cue = 0;
    } else if (distance(native_game_image.page.c4.vars.u593A.s593A.selection_marker_word, x) > 5 || distance(native_game_image.page.c4.vars.u593A.s593A.selection_marker_02, y) > 5) {
        uint32_t causes = native_game_image.page.c4.vars.u5B50.warning_causes;
        native_game_image.page.c4.vars.shoot_cue = 0;
        if ((causes & LOCKED) || !(causes & RELEASED) || display_step_9()) lose_lock();
    } else {
        on_target = 1;
        set_bits(((Shape_l0 *)((uint8_t *)&native_game_image.page.c4.vars.u5B50.warning_causes)), LOCKED, RELEASED);
        if (kind == 0x30) reach = 0x2700;
        else if (kind == 0x20) reach = 0x1800;
        else return;
        if (record->f4A >= reach || native_game_image.page.c4.vars.selected_record < 0) {
            native_game_image.page.c4.vars.shoot_cue = 0;
            if (display_step_9()) lose_lock();
        } else if (native_game_image.page.c4.vars.range_rate < -0x2A3) {
            if (native_game_image.page.c4.vars.shoot_cue != 2) {
                set_bits(((Shape_l0 *)((uint8_t *)&native_game_image.page.c4.vars.u5B54.event_bits)), 0x10, 0);
                native_game_image.page.c4.vars.shoot_cue = 2;
            }
        } else if (native_game_image.page.c4.vars.shoot_cue != 1 || display_step_9()) {
            set_bits(((Shape_l0 *)((uint8_t *)&native_game_image.page.c4.vars.u5B54.event_bits)), 4, 0);
            native_game_image.page.c4.vars.shoot_cue = 1;
        }
    }
    native_game_image.page.c4.vars.u5954.current_colour = HUD_COLOUR;
    plot_symbol(x, y, (int16_t)on_target);
    if (native_game_image.page.c4.vars.shoot_cue) draw_shoot_cue();
}
