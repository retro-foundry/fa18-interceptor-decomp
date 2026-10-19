/* The cockpit's numeric readouts (see hud_readouts.h). */
#include "cockpit/hud_readouts.h"

#include "game/globals.h"
#include "cockpit/numbers.h"
#include "render/plot.h"
#include "game/stages.h"
#include "cockpit/text.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

/* Small-text modes: glyphs set, glyphs cleared on a set cell, cell cleared. */
#define SMALL_DRAW    0x0FCA
#define SMALL_INVERSE 0x0F3A
#define SMALL_CLEAR   0x0F0A

/* Character layouts (byte column, glyph shift per character) in the game. */
#define LAYOUT_ALTITUDE 0xC31928u
#define LAYOUT_SPEED    0xC31948u
#define LAYOUT_SPEED_C  0xC31958u /* in a context */
#define LAYOUT_HEADING  0xC31974u
#define LAYOUT_THREE    0xC3198Cu
#define LAYOUT_FIVE     0xC31994u
#define LAYOUT_EIGHT    0xC31998u /* 8-pixel text, one character per 8 pixels */
#define LAYOUT_ZOOM     0xC31A1Cu
#define LAYOUT_GRID_X   0xC31A24u
#define LAYOUT_GRID_Z   0xC31A38u
#define LAYOUT_LOAD     0xC31900u
#define LAYOUT_LOAD_G   0xC3190Cu /* after the "G" */
#define LAYOUT_G        0xC31918u
#define LAYOUT_STATUS   0xC3191Cu
#define TEXT_G          0xC31E5Eu /* "G" */
#define TEXT_IN_RANGE   0xC31E5Fu /* "IN RNG" */
#define TEXT_SHOOT      0xC31E65u /* " SHOOT" */

static gaddr viewed_record(void) {
    return CONTROL_RECORDS + (gaddr)(int32_t)native_game_image.page.c4.vars.view_record;
}

static void show(int32_t value) {
    native_game_image.page.c4.vars.display_value = (uint32_t)value;
    pack_display_value();
}

/* DIVU.W / DIVS.W: on overflow the dividend's low word stays. */
static int16_t divu_word(int32_t dividend, uint16_t divisor) {
    uint32_t q = (uint32_t)dividend / divisor;
    return (int16_t)(q > 0xFFFF ? (uint16_t)dividend : (uint16_t)q);
}

static int16_t divs_word(int32_t dividend, int16_t divisor) {
    int32_t q = dividend / divisor;
    return (int16_t)(q != (int16_t)q ? (uint16_t)dividend : (uint16_t)q);
}

/* In a context the readouts are drawn only while both allow it. */
static int context_allows(void) {
    return native_game_image.page.c4.vars.context_readouts && (native_game_image.page.c4.vars.u58CC.cockpit_flags & 0x40);
}

static void put(gaddr at, const char *s) {
    while (*s) GAME_REF(Shape_b0, at++)->b0 = (uint8_t)*s++;
}

/* `count` characters from `chars`, `digits` hex digits of DISPLAY_VALUE_BCD
 * ending at `end` written into them first. */
static TextDrawResult small_readout(int count, gaddr chars, gaddr end, int digits, int keep_zeros, gaddr layout, gaddr rows,
                          int16_t x_origin, int16_t plane, uint16_t mode, int in_view) {
    SmallText line = small_text_line(count, chars, layout, rows, x_origin, plane, mode, in_view);
    format_digits(end, digits, 1, keep_zeros);
    return draw_small_text(&line);
}

/* In a context: the line in plane 0 and, inverted, in plane $C. */
static TextDrawResult small_readout_twice(int count, gaddr chars, gaddr end, int digits, int keep_zeros, gaddr layout,
                                gaddr rows, int16_t x_origin) {
    small_readout(count, chars, end, digits, keep_zeros, layout, rows, x_origin, 0, SMALL_DRAW, 0);
    return small_readout(count, chars, end, digits, keep_zeros, layout, rows, x_origin, 0xC, SMALL_INVERSE, 0);
}

TextDrawResult draw_scale_readout(void) {
    uint8_t mode;

    if ((int8_t)native_game_image.page.c4.vars.scale_redraws <= 0) return (TextDrawResult){0};
    native_game_image.page.c4.vars.scale_redraws = (uint8_t)(native_game_image.page.c4.vars.scale_redraws - 1);
    mode = GAME_REF(Shape_l14_l18_l1C_and_4_more_a92fcb, viewed_record())->b63 & 15;
    show(mode == 9 ? 2 : mode == 0xB ? 10 : 40);
    return small_readout(3, TEXT_LINE, TEXT_LINE + 3, 3, 0, LAYOUT_THREE, 0x1CD2, 0x12, 4, SMALL_DRAW, 1);
}

TextDrawResult draw_zoom_readout(void) {
    int16_t zoom;
    int32_t shown;
    uint16_t mode = SMALL_DRAW, colour = 4;

    if ((int8_t)native_game_image.page.c4.vars.display_update <= 0) return (TextDrawResult){0};
    native_game_image.page.c4.vars.display_update = (uint8_t)(native_game_image.page.c4.vars.display_update - 1);
    zoom = ((int16_t)native_game_image.page.c4.vars.zoom_scale);
    if (zoom == 0x80) {
        shown = 10;
    } else {
        shown = zoom == 0x40 ? 20 : 40;
        native_game_image.page.c4.vars.display_update = 1;
        if (native_game_image.page.c4.vars.zoom_readout_flags & 1) {
            mode = SMALL_CLEAR;
            colour = 0;
        }
    }
    native_game_image.page.c4.vars.u5954.current_colour = colour;
    native_game_image.page.c4.vars.u56E6.line_style = 0xFFFFF;
    plot_pixel_in_view(0xF6, 0xBC);
    show(shown);
    return small_readout(2, TEXT_LINE, TEXT_LINE + 2, 2, 0, LAYOUT_ZOOM, 0x1CDE, 0x1E, 4, mode, 1);
}

TextDrawResult draw_speed_readout(void) {
    ControlRecord *record = CONTROL_RECORD(viewed_record());
    gaddr chars = TEXT_LINE + 5;
    int16_t speed = 0;

    if (!(record->u00.s00.u00.s00.f00b & 0x80)) {
        speed = ((int16_t)record->f6E);
        if (speed < 0) speed = (int16_t)-speed;
    }
    if (native_game_image.page.c4.vars.context_select) {
        if (!context_allows()) return (TextDrawResult){0};
        show(divu_word(speed, 12));
        put(chars + 4, "KTS");
        return small_readout_twice(7, chars, chars + 4, 7, 0, LAYOUT_SPEED_C, 0x1CD2, 0x12);
    }
    speed = display_value_to_draw(SPEED_SHOWN, speed);
    if (speed < 0) return (TextDrawResult){0};
    show(divu_word(speed, 12));
    return small_readout(4, chars, chars + 4, 4, 0, LAYOUT_SPEED, 0x1A0E, 0x1E, 4, SMALL_DRAW, 1);
}

TextDrawResult draw_altitude_readout(void) {
    gaddr chars = TEXT_LINE + 4;
    int context = native_game_image.page.c4.vars.context_select != 0, cached = !context && (int8_t)((uint8_t)native_game_image.page.c4.vars.gauge_refresh) <= 0;
    int32_t altitude;

    if (native_game_image.page.c4.vars.fixed_readouts) {
        altitude = native_game_image.page.c4.vars.fixed_altitude;
        if (altitude > 99999) altitude = 99999;
    } else {
        altitude = (int32_t)((uint32_t)(GAME_REF(Shape_l14_l18_l1C_and_4_more_a92fcb, viewed_record())->l18 >> 10) * 5);
    }
    if (context && !context_allows()) return (TextDrawResult){0};
    if (cached && ((int32_t)native_game_image.page.c4.vars.altitude_shown) < 0) {
        /* A value still to be drawn: that one, now marked drawn. */
        altitude = ((int32_t)native_game_image.page.c4.vars.altitude_shown) & 0x7FFFFFFF;
        native_game_image.page.c4.vars.altitude_shown = (uint32_t)altitude;
    } else {
        if (cached && (altitude == ((int32_t)native_game_image.page.c4.vars.altitude_shown) || (native_game_image.page.c4.vars.u58DA.s58DA.display_force & 1))) return (TextDrawResult){0};
        native_game_image.page.c4.vars.altitude_shown = (uint32_t)altitude | 0x80000000u;
    }
    show(altitude);
    if (!context) {
        return small_readout(6, chars, chars + 6, 6, 0, LAYOUT_ALTITUDE, 0x18CE, 0x1E, 4, SMALL_DRAW, 1);
    }
    put(chars + 6, "FT");
    return small_readout_twice(8, chars, chars + 6, 8, 0, LAYOUT_ALTITUDE, 0x1CDA, 0x1A);
}

void draw_record_72_readout(void) {
    int16_t value = (int16_t)(GAME_REF(Shape_l14_l18_l1C_and_4_more_a92fcb, viewed_record())->l72 >> 8);

    value = display_value_to_draw(GAUGE_SOURCE, value);
    if (value < 0) return;
    show(value);
    small_readout(5, TEXT_LINE + 1, TEXT_LINE + 6, 5, 0, LAYOUT_FIVE, 0x1CA4, 0xC, 0, SMALL_INVERSE, 1);
}

void draw_record_2b_readout(void) {
    int16_t value = (int16_t)((int8_t)GAME_REF(Shape_l14_l18_l1C_and_4_more_a92fcb, viewed_record())->b2B << 8);

    if (value < 0) value = (int16_t)-value;
    value = display_value_to_draw(BYTE_2B_SHOWN, divu_word(value, 0x133));
    if (value < 0) return;
    show(value);
    small_readout(3, TEXT_LINE, TEXT_LINE + 3, 3, 0, LAYOUT_THREE, 0x1B76, 0x1E, 4, SMALL_DRAW, 1);
}

/* A grid coordinate: redrawn for two more passes after it changes. */
static void grid_readout(int16_t value, gaddr shown, gaddr redraws, gaddr layout, gaddr rows) {
    if (value == ((int16_t)GAME_REF(Shape_w0, shown)->w0)) {
        if ((int8_t)GAME_REF(Shape_b0, redraws)->b0 <= 0) return;
        GAME_REF(Shape_b0, redraws)->b0 = (uint8_t)(GAME_REF(Shape_b0, redraws)->b0 - 1);
    } else {
        GAME_REF(Shape_w0, shown)->w0 = (uint16_t)value;
        GAME_REF(Shape_b0, redraws)->b0 = 2;
    }
    if (!native_game_image.page.c4.vars.fixed_readouts) show(value);
    small_readout(4, TEXT_LINE, TEXT_LINE + 4, 4, 0, layout, rows, 0x24, 4, SMALL_INVERSE, 1);
    small_readout(4, TEXT_LINE, TEXT_LINE + 4, 4, 0, layout, rows, 0x24, 0xC, SMALL_INVERSE, 1);
}

void draw_grid_z_readout(void) {
    int32_t z = (int32_t)(GAME_REF(Shape_l14_l18_l1C_and_4_more_a92fcb, viewed_record())->l1C - 0x10000000u) >> 8;
    grid_readout((int16_t)(divs_word(z, 0x7000) + 0x177), GRID_Z_SHOWN, GRID_Z_REDRAWS, LAYOUT_GRID_Z, 0x1C44);
}

void draw_grid_x_readout(void) {
    int32_t x = (int32_t)(GAME_REF(Shape_l14_l18_l1C_and_4_more_a92fcb, viewed_record())->l14 - 0x0F000000u) >> 8;
    grid_readout((int16_t)(divs_word(x, 0x5999) + 0x4C4), GRID_X_SHOWN, GRID_X_REDRAWS, LAYOUT_GRID_X, 0x1D84);
}

void draw_weapon_readout(void) {
    ControlRecord *record = CONTROL_RECORD(viewed_record());
    uint8_t kind = record->f63 & 0xF0, stores = record->f5F;
    Text line;

    native_game_image.page.c4.vars.u5954.current_colour = 13;
    if (!kind) return;
    if (kind == 0x10) {
        put(TEXT_LINE, "GUN ");
        show(record->f60);
        line = text_line(7, TEXT_LINE, LAYOUT_EIGHT, 0x1432, 0xA);
        print_bcd_in_view(TEXT_LINE + 7, 3, 0, &line);
        return;
    }
    put(TEXT_LINE, kind == 0x30 ? " AM " : " SW ");
    show(kind == 0x30 ? stores & 15 : stores >> 4);
    line = text_line(5, TEXT_LINE, LAYOUT_EIGHT, 0x1432, 0xA);
    print_bcd_in_view(TEXT_LINE + 5, 1, 0, &line);
}

void draw_signed_readout(int16_t value) {
    Text line = text_line(5, TEXT_LINE, LAYOUT_EIGHT, 0x134E, 0x16);

    native_game_image.page.c4.vars.u5954.current_colour = 13;
    /* The sign is shown inverted: '-' for values at or above zero. */
    native_game_image.page.c4.vars.text_line[0] = value < 0 ? ' ' : '-';
    if (value < 0) value = (int16_t)-value;
    show(value);
    print_bcd_in_view(TEXT_LINE + 5, 4, 1, &line);
}

void draw_load_readout(void) {
    ControlRecord *record = CONTROL_RECORD(viewed_record());
    gaddr layout, rows;
    int16_t load, trim = ((int16_t)native_game_image.page.c4.vars.load_trim), x_origin;
    Text line;

    native_game_image.page.c4.vars.u5954.current_colour = 13;
    native_game_image.page.c4.vars.u56E6.line_style = 0xFFFFF;
    if (record->f62 != 0x11) {
        plot_pixel_in_view(0x72, 0x41); /* the decimal point */
        layout = LAYOUT_LOAD;
        rows = 0x994;
        x_origin = 0xC;
    } else {
        line = text_line(1, TEXT_G, LAYOUT_G, 0x12F2, 0xA);
        draw_text_in_view(&line);
        plot_pixel_in_view(0x64, 0x7D);
        layout = LAYOUT_LOAD_G;
        rows = 0x12F2;
        x_origin = 0xA;
    }
    load = ((int16_t)record->u56.s56.f56w);
    load = (int16_t)(load + (load >> 3));
    if ((trim < 0 ? (int16_t)-trim : trim) > 1) load = (int16_t)(load + trim);
    load = (int16_t)(load >> 3);
    load = (int16_t)(load + ((native_game_image.page.c4.vars.status_ca & 2) ? 10 : -10));
    native_game_image.page.c4.vars.text_line[0] = load < 0 ? ' ' : '-';
    if (load < 0) load = (int16_t)-load;
    show(load);
    line = text_line(3, TEXT_LINE, layout, rows, x_origin);
    print_bcd_in_view(TEXT_LINE + 3, 2, 0, &line);
}

void draw_shoot_cue(void) {
    int gun = (GAME_REF(Shape_l14_l18_l1C_and_4_more_a92fcb, viewed_record())->b63 & 0xF0) == 0x10;
    Text line = text_line(6, gun ? TEXT_SHOOT : TEXT_IN_RANGE, LAYOUT_EIGHT, 0x1440, 0x18);

    native_game_image.page.c4.vars.u5954.current_colour = 13;
    draw_text_in_view(&line);
}

TextDrawResult draw_heading_readout(void) {
    int16_t degrees;

    if (!native_game_image.page.c4.vars.context_select || !context_allows()) return (TextDrawResult){0};
    degrees = divu_word((int32_t)GAME_REF(Shape_l14_l18_l1C_and_4_more_a92fcb, viewed_record())->w68 >> 3, 10);
    native_game_image.page.c4.vars.compass_degrees = (uint16_t)degrees;
    show(degrees);
    put(TEXT_LINE, "HDG");
    return small_readout_twice(6, TEXT_LINE, TEXT_LINE + 6, 3, 1, LAYOUT_HEADING, 0x1CCA, 0xA);
}

void draw_three_digits(gaddr layout, gaddr rows) {
    Text line = text_line(2, TEXT_LINE, layout, rows, 0x10);
    print_bcd_in_view(TEXT_LINE + 3, 3, 1, &line);
}

void draw_weapon_status(void) {
    ControlRecord *record = CONTROL_RECORD(viewed_record());
    uint8_t kind = record->f63 & 0xF0, stores = record->f5F;
    SmallText top = small_text_line(3, TEXT_LINE, LAYOUT_STATUS, 0x1CC6, 6, 4, SMALL_DRAW, 1);
    SmallText bottom = small_text_line(3, TEXT_LINE, LAYOUT_STATUS, 0x1B86, 6, 4, SMALL_DRAW, 1);
    int16_t left;

    if ((int8_t)native_game_image.page.c4.vars.weapon_redraws <= 0) return;
    native_game_image.page.c4.vars.weapon_redraws = (uint8_t)(native_game_image.page.c4.vars.weapon_redraws - 1);
    if (!kind) {
        put(TEXT_LINE, "   ");
        draw_small_text(&top);
        draw_small_text(&bottom);
        return;
    }
    if (kind == 0x10) {
        put(TEXT_LINE, "GUN");
        left = ((int16_t)record->f60);
    } else {
        put(TEXT_LINE, kind == 0x30 ? " AM" : " SW");
        left = kind == 0x30 ? stores & 15 : stores >> 4;
    }
    put(TEXT_LINE + 3, " ");
    put(TEXT_LINE + 5, "  ");
    draw_small_text(&top);
    put(TEXT_LINE, left > 0 ? "ARM" : " NO");
    draw_small_text(&bottom);
}

static void light_colour(int on, uint16_t colour) {
    native_game_image.page.c4.vars.u5954.current_colour = on ? colour : 3;
}

void draw_threat_lights(void) {
    uint8_t events = native_game_image.page.c4.vars.threat_events;
    ControlRecord *record = CONTROL_RECORD(viewed_record());
    int16_t x = (int16_t)(0x125 + native_game_image.page.c4.vars.span_origin_y), y = (int16_t)(0x9C + native_game_image.page.c4.vars.redraw_state_word);

    native_game_image.page.c4.vars.u56E6.line_style = 0xFFFFF;
    light_colour(events & 4, 1);
    if (!plot_square_in_view(0x125, 0x9C)) return;
    plot_square((int16_t)(x + 2), y);
    light_colour(events & 2, 4);
    plot_square((int16_t)(x + 5), y);
    plot_square((int16_t)(x + 7), y);
    y = (int16_t)(y + 3);
    light_colour(events & 0x10, 2);
    plot_square((int16_t)(x + 5), y);
    plot_square((int16_t)(x + 7), y);
    light_colour(events & 0x20, 2);
    plot_square(x, y);
    plot_square((int16_t)(x + 2), y);
    light_colour((record->status & 4) && (native_game_image.page.c4.vars.u58DA.s58DA.display_force & 2), 1);
    plot_square((int16_t)(x + 10), y);
    plot_square((int16_t)(x + 12), y);
}
