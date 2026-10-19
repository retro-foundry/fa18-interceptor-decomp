/* Cockpit panel pieces drawn with the blitter (see hud_bars.h). */
#include "cockpit/hud_bars.h"
#include "render/chunky.h"

#include "flight/control_records.h"
#include "game/globals.h"
#include "game/hardware.h"
#include "render/plot.h"
#include "render/render_line.h"
#include "render/render_polygon.h"
#include "render/render_span.h"
#include "render/render_state.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#ifdef FA18_NATIVE
#include "render/raster.h"
#include <stdlib.h>
#endif

#define ROW_BYTES 40

static gaddr viewed_record(void) {
    return CONTROL_RECORDS + (gaddr)(int32_t)GAME_VAR_GET(Vars_C4, view_record);
}

static gaddr plane_address(int16_t plane) {
    return GAME_GET_OFF(u32, Shape_l0_l4, GAME_VAR_GET(Vars_C4, page_plane_table), l0, (gaddr)(int32_t)plane);
}

/* A countdown byte: 1 (and one pass fewer) while it runs. */
static int counts_down(gaddr redraws) {
    if ((int8_t)GAME_GET(Shape_b0, redraws, b0) <= 0) return 0;
    GAME_SET(Shape_b0, redraws, b0, (uint8_t)(GAME_GET(Shape_b0, redraws, b0) - 1));
    return 1;
}

gaddr fill_bar_words(uint16_t con0, int16_t plane, uint32_t cursor, int16_t shown_right, int16_t cut_left,
                    uint16_t size, int16_t modulo, uint16_t first_mask, uint16_t last_mask) {
    gaddr dest = plane_address(plane) + cursor;
    int16_t cut = (int16_t)(shown_right + cut_left);

    /* A cut end is a whole word. */
    if (shown_right) last_mask = 0xFFFF;
    if (cut_left) first_mask = 0xFFFF;
#ifdef FA18_NATIVE
    if(con0!=BAR_CLEAR && con0!=BAR_SET) abort();
    native_raster_bar(dest,(uint16_t)(size-cut),(int16_t)(cut*2+modulo),first_mask,last_mask,con0==BAR_SET);
#else
    wait_blitter();
    custom_write(BLTCON0, con0);
    custom_write(BLTCON1, 0);
    custom_write(BLTADAT, 0xFFFF);
    custom_write(BLTAFWM, first_mask);
    custom_write(BLTALWM, last_mask);
    custom_write(BLTCMOD, (uint16_t)(cut * 2 + modulo));
    custom_write(BLTDMOD, (uint16_t)(cut * 2 + modulo));
    custom_write_ptr(BLTCPT, dest);
    custom_write_ptr(BLTDPT, dest);
    custom_write(BLTSIZE, (uint16_t)(size - cut));
#endif
    return dest;
}

BarDrawResult fill_bar_result(uint16_t con0, int16_t plane, uint32_t rows, int16_t position, int16_t words, uint16_t size,
             int16_t modulo, uint16_t first_mask, uint16_t last_mask) {
    int32_t cursor = (int32_t)(rows + GAME_VAR_GET(Vars_C4, redraw_state_long));
    int16_t shown_right = bound_span(&position, words, &cursor);

    if (shown_right < 0) return (BarDrawResult){0};
    return (BarDrawResult){BAR_DRAW_DESTINATION,
        fill_bar_words(con0, plane, (uint32_t)cursor, shown_right, position, size, modulo, first_mask, last_mask)};
}
int fill_bar(uint16_t con0, int16_t plane, uint32_t rows, int16_t position, int16_t words, uint16_t size,
             int16_t modulo, uint16_t first_mask, uint16_t last_mask) {
    return fill_bar_result(con0,plane,rows,position,words,size,modulo,first_mask,last_mask).kind==BAR_DRAW_DESTINATION;
}
static BarDrawResult last_bar(BarDrawResult prior,BarDrawResult next) {
    return next.kind==BAR_DRAW_NONE?prior:next;
}
static BarDrawResult last_line(BarDrawResult prior,LineDrawResult line) {
    return line.kind==LINE_DRAW_NONE?prior:(BarDrawResult){.kind=BAR_DRAW_MARKER_LINE,.line=line};
}

static int is_on_screen(int32_t x, int16_t last) {
    return x >= 0 && (int16_t)x <= last;
}

BarDrawResult draw_indicator_bars(void) {
    BarDrawResult result={0},bar;
    gaddr record = viewed_record();

    if (counts_down(BAR_REDRAWS_A)) {
        int32_t x = (int32_t)0xF1 + GAME_VAR_GET(Vars_C4, span_origin_y);
        if (is_on_screen(x, 0x137)) {
            int16_t y = (int16_t)(0xB4 + GAME_VAR_GET(Vars_C4, redraw_state_word));
            GAME_VAR_SET(Vars_C4, line_style, 0xFFFFF);
            GAME_VAR_SET(Vars_C4, current_colour, (GAME_GET(ControlRecord, record, f03) & 8) ? 9 : 0);
            result=last_line(result,draw_line_to_row_result((int16_t)x, y, (int16_t)(x + 9), y, 0xC7));
        }
    }
    if (counts_down(BAR_REDRAWS_B)) {
        bar=fill_bar_result(GAME_GET(ControlRecord, record, head) & 0x800 ? BAR_SET : BAR_CLEAR, 0xC, 0x1A68, 0, 3, 0x1C3, 0x23, 0x7F, 0x8000);
        result=last_bar(result,bar);
        if (bar.kind==BAR_DRAW_NONE)
            goto last;
    }
    if (counts_down(BAR_REDRAWS_C)) {
        bar=fill_bar_result(GAME_VAR_GET(Vars_C4, player_flags_g) ? BAR_SET : BAR_CLEAR, 0xC, 0x1A14, 0x12, 2, 0x1C2, 0x25, 0xFFF, 0xFC00);
        result=last_bar(result,bar);
        if (bar.kind==BAR_DRAW_DESTINATION) return result;
    }
last:
    if (counts_down(BAR_REDRAWS_E)) {
        int set = GAME_VAR_GET(Vars_C4, bar_e_flag) && (GAME_VAR_GET(Vars_C4, bar_redraws_e) & 1); /* flashing */
        result=last_bar(result,fill_bar_result(set ? BAR_SET : BAR_CLEAR, 0xC, 0x1888, 0, 2, 0x202, 0x25, 0x7F, 0xFFFF));
    }
    return result;
}

/* The panel image: a pointer to its address, and pointers to each plane's. */
#define PANEL_IMAGE        0xC309A2u
#define PANEL_PLANE_IMAGES 0xC309A6u

/* The images $C30D34 shows by the record's +$7C bits 5-6. */
#define MODE_IMAGE      0x129FCu
#define MODE_MASKS      0xC30D22u /* long[4] */

BarDrawResult draw_mode_bar(void) {
    gaddr record = viewed_record();

    BarDrawResult result=fill_bar_result((int8_t)GAME_VAR_GET(Vars_C4, bar_redraws_f) > 0 && (GAME_VAR_GET(Vars_C4, display_force) & 2) ? BAR_SET : BAR_CLEAR, 0xC, 0x1C70, 0,
             2, 0x202, 0x25, 0x3F, 0xFFFE);
    if (!counts_down(BAR_REDRAWS_D)) return result;
    {
        int index = (int8_t)(GAME_GET(ControlRecord, record, f7C) & 0x7F) >> 5;
        uint32_t mask = GAME_VAR_GET_OFF(u32, Vars_C3, mode_masks, (gaddr)(4 * index));
        int32_t cursor = (int32_t)(0x1D88 + GAME_VAR_GET(Vars_C4, redraw_state_long));
        int16_t position = 0, shown_right = bound_span(&position, 2, &cursor), cut;
        uint16_t size = 0x1C2, modulo;
        gaddr dest;
        uint32_t skip;

        if (shown_right < 0) return result;
        cut = (int16_t)(shown_right + position);
        skip = (uint32_t)(int32_t)(int16_t)(position * 2);
        size = (uint16_t)(size - cut);
        modulo = (uint16_t)(cut * 2 + 1);
        dest = plane_address(0) + (gaddr)cursor;
        result=(BarDrawResult){BAR_DRAW_DESTINATION,dest}; /* C30DEC/C30DEE */
#ifdef FA18_NATIVE
        native_raster_panel_inverted(MODE_IMAGE+skip,mask+skip,dest,size,(int16_t)modulo,(int16_t)(modulo-1+0x25));
#else
        wait_blitter();
        custom_write(BLTCON0, 0x0F3A);
        custom_write(BLTCON1, 0);
        custom_write(BLTAFWM, 0xFFFF);
        custom_write(BLTALWM, 0xFFFF);
        custom_write(BLTAMOD, modulo);
        custom_write(BLTBMOD, modulo);
        custom_write(BLTCMOD, (uint16_t)(modulo - 1 + 0x25));
        custom_write(BLTDMOD, (uint16_t)(modulo - 1 + 0x25));
        custom_write_ptr(BLTAPT, MODE_IMAGE + skip);
        custom_write_ptr(BLTBPT, mask + skip);
        custom_write_ptr(BLTCPT, dest);
        custom_write_ptr(BLTDPT, dest);
        custom_write(BLTSIZE, size);
#endif
    }
    if (GAME_GET(ControlRecord, record, f02b) & 0x80) {
        int32_t x0 = (int32_t)0xE + GAME_VAR_GET(Vars_C4, span_origin_y), x1 = (int32_t)0xC + GAME_VAR_GET(Vars_C4, span_origin_y);
        if (!is_on_screen(x0, 0x13F) || !is_on_screen(x1, 0x13F)) return result;
        GAME_VAR_SET(Vars_C4, line_style, 0xFFFFF);
        GAME_VAR_SET(Vars_C4, current_colour, 0);
        result=last_line(result,draw_line_to_row_result((int16_t)x0, (int16_t)(0xC0 + GAME_VAR_GET(Vars_C4, redraw_state_word)), (int16_t)x1,
                         (int16_t)(0xC3 + GAME_VAR_GET(Vars_C4, redraw_state_word)), 0xC7));
    }
    return result;
}

void blit_image(uint16_t con0, uint32_t mask, gaddr images, uint32_t rows, int16_t position, int16_t words, uint16_t size,
                       int16_t modulo) {
    int32_t cursor = (int32_t)(rows + GAME_VAR_GET(Vars_C4, redraw_state_long));
    int16_t shown_right = bound_span(&position, words, &cursor), cut;
    uint32_t skip;
    uint16_t source_modulo;
    int k;

    if (shown_right < 0) return;
    cut = (int16_t)(shown_right + position);
    skip = (uint32_t)(int32_t)(int16_t)(position * 2);
    size = (uint16_t)(size - cut);
    source_modulo = (uint16_t)(cut * 2 + 1);
    while (cursor < ROW_BYTES) {
        cursor += ROW_BYTES;
        skip += (uint32_t)(2 * words);
        size = (uint16_t)(size - 0x40);
        if ((int16_t)size < 0) return;
    }
    mask += skip;
#ifdef FA18_NATIVE
    {
        gaddr sources[4],destinations[4];
        if(con0!=0x0fce) abort();
        for(k=0;k<4;++k) {
            sources[k]=GAME_GET(Shape_l0, GAME_GET_OFF(u32, Shape_l0, images, l0, (gaddr)(4*k)), l0)+skip;
            destinations[k]=plane_address((int16_t)(4*k))+(gaddr)cursor;
        }
        const unsigned width=(size&63u)?size&63u:64u,height=(size>>6)?size>>6:1024u;
        const int source_stride=2*(int)width+(int16_t)(source_modulo&0xfffeu);
        const int destination_stride=2*(int)width+(int16_t)((uint16_t)(source_modulo-1+modulo)&0xfffeu);
        if(native_chunky_panel_image(mask,sources,destinations,width,height,source_stride,destination_stride)) return;
    }
#endif
    for (k = 0; k < 4; k++) {
        gaddr dest = plane_address((int16_t)(4 * k)) + (gaddr)cursor;
        uint32_t image = GAME_GET(Shape_l0, GAME_GET_OFF(u32, Shape_l0, images, l0, (gaddr)(4 * k)), l0) + skip;
#ifdef FA18_NATIVE
        if(con0!=0x0fce) abort();
        native_raster_panel_image(mask,image,dest,size,(int16_t)source_modulo,(int16_t)(source_modulo-1+modulo));
#else
        wait_blitter();
        if (k == 0) {
            custom_write(BLTCON1, 0);
            custom_write(BLTAFWM, 0xFFFF);
            custom_write(BLTALWM, 0xFFFF);
            custom_write(BLTBMOD, source_modulo);
            custom_write(BLTAMOD, source_modulo);
            custom_write(BLTCMOD, (uint16_t)(source_modulo - 1 + modulo));
            custom_write(BLTDMOD, (uint16_t)(source_modulo - 1 + modulo));
        }
        custom_write(BLTCON0, con0);
        custom_write_ptr(BLTAPT, mask);
        custom_write_ptr(BLTBPT, image);
        custom_write_ptr(BLTCPT, dest);
        custom_write_ptr(BLTDPT, dest);
        custom_write(BLTSIZE, size);
#endif
    }
}

void draw_panel_image(void) {
    blit_image(0x0FCE, GAME_GET(Shape_l0_l4, GAME_VAR_GET(Vars_C3, panel_image), l0), PANEL_PLANE_IMAGES, 0x14CA, 1, 0x12, 0x312, 5);
}

#define COMPASS_IMAGE 0x12AFCu

void draw_compass_tape(void) {
    int refresh = (int8_t)GAME_VAR_GET_AS(u8, Vars_C4, gauge_refresh) > 0;
    int16_t tape, half, position = 0xC, shown_right, cut;
    int32_t cursor, across;
    uint16_t first_mask = 0xFFFF, last_mask = 0, shift = 0;
    gaddr dest;
    uint32_t source;

    update_compass();
    tape = GAME_VAR_GET(Vars_C4, compass_tape);
    if (!refresh && GAME_VAR_GET_AS(s16, Vars_C4, tape_shown) < 0) {
        /* A position still to be drawn: that one, now marked drawn. */
        tape = (int16_t)(GAME_VAR_GET_AS(s16, Vars_C4, tape_shown) & 0x7FFF);
        GAME_VAR_SET(Vars_C4, tape_shown, (uint16_t)tape);
    } else {
        if (!refresh && (tape == GAME_VAR_GET_AS(s16, Vars_C4, tape_shown) || (GAME_VAR_GET(Vars_C4, display_force) & 1))) return;
        GAME_VAR_SET(Vars_C4, tape_shown, (uint16_t)(tape | 0x8000));
    }
    cursor = (int32_t)(0x17B0 + GAME_VAR_GET(Vars_C4, redraw_state_long));
    shown_right = bound_span(&position, 2, &cursor);
    if (shown_right < 0) return;
    cut = (int16_t)(shown_right + position);
    dest = plane_address(0xC) + (gaddr)cursor;
    half = (int16_t)(tape >> 1);
    if (half & 15) {
        /* Shifted in from the word before. */
        dest -= 2;
        first_mask = 0;
        last_mask = 0xFFFF;
        shift = (uint16_t)((16 - (half & 15)) << 12);
    }
    source = COMPASS_IMAGE + (uint32_t)((half & 0xF0) >> 3) + (uint32_t)(int32_t)(int16_t)(position * 2);
#ifdef FA18_NATIVE
    native_raster_compass(source,dest,(uint16_t)(0x1c3-cut),(int16_t)(cut*2+7),(int16_t)(cut*2+0x23),first_mask,last_mask,shift>>12);
#else
    wait_blitter();
    custom_write(BLTCON0, 0x073A);
    custom_write(BLTCON1, shift);
    custom_write(BLTADAT, 0xFFFF);
    custom_write(BLTALWM, last_mask);
    custom_write(BLTAFWM, first_mask);
    custom_write(BLTBMOD, (uint16_t)(cut * 2 + 7));
    custom_write(BLTCMOD, (uint16_t)(cut * 2 + 0x23));
    custom_write(BLTDMOD, (uint16_t)(cut * 2 + 0x23));
    custom_write_ptr(BLTBPT, source);
    custom_write_ptr(BLTCPT, dest);
    custom_write_ptr(BLTDPT, dest);
    custom_write(BLTSIZE, (uint16_t)(0x1C3 - cut));
#endif
    GAME_VAR_SET(Vars_C4, line_style, 0xFFFFF);
    across = (int32_t)0xD0 + GAME_VAR_GET(Vars_C4, span_origin_y);
    if (across < 0 || (int16_t)across >= 0x140) return;
    GAME_VAR_SET(Vars_C4, current_colour, 1);
    draw_line_to_row((int16_t)across, 0x96, (int16_t)across, 0x9D, 0xC7);
}

#define FRAME_PLANE_IMAGES 0xC30752u /* pointers to each plane's image */

static void panel_frame(int fill_sides) {
    int16_t origin, row, words, lift = GAME_VAR_GET(Vars_C4, redraw_state_word);
    uint16_t size, modulo;
    int32_t cursor;
    int k;

    if (!counts_down(REDRAW_FIRST)) return;
    {
        int16_t position = 0, height = (int16_t)(0x37 - (lift > 0 ? lift : 0)), shown_right, cut;
        uint32_t skip;
        cursor = (int32_t)(0x16A8 + GAME_VAR_GET(Vars_C4, redraw_state_long));
        shown_right = bound_span(&position, 0x14, &cursor);
        if (shown_right >= 0) {
            cut = (int16_t)(shown_right + position);
            skip = (uint32_t)(int32_t)(int16_t)(position * 2);
            size = (uint16_t)((uint16_t)(height << 6) + 0x14 - cut);
            modulo = (uint16_t)(cut * 2 + 1);
            gaddr sources[4];
            for(k=0;k<4;++k) sources[k]=GAME_GET(Shape_l0, GAME_VAR_GET_OFF(u32, Vars_C3, frame_plane_images, (gaddr)(4*k)), l0)+skip;
            const int copied=native_chunky_bitmap(sources,plane_address(0)+(gaddr)cursor,
                size&63u,size>>6,2*(int)(size&63u)+(int16_t)(modulo&0xfffeu));
            for (k = 0; !copied && k < 4; k++) {
                gaddr dest = plane_address((int16_t)(4 * k)) + (gaddr)cursor;
                uint32_t image = GAME_GET(Shape_l0, GAME_VAR_GET_OFF(u32, Vars_C3, frame_plane_images, (gaddr)(4 * k)), l0) + skip;
#ifdef FA18_NATIVE
                native_raster_panel_copy(image,dest,size,(int16_t)modulo);
#else
                wait_blitter();
                if (k == 0) {
                    custom_write(BLTCON1, 0);
                    custom_write(BLTAFWM, 0xFFFF);
                    custom_write(BLTALWM, 0xFFFF);
                    custom_write(BLTAMOD, modulo);
                    custom_write(BLTDMOD, modulo);
                }
                restart_blit_ad(0x09F0, image, dest, size);
#endif
            }
        }
    }
    if (!fill_sides) return;
    origin = GAME_VAR_GET_AS(s16, Vars_C4, span_origin);
    if (!origin) return;
    row = (int16_t)(GAME_VAR_GET_AS(s16, Vars_C4, line_last_row) - 0x90);
    cursor = 0x16A8;
    if (origin > 0) {
        words = origin >= 20 ? 20 : origin;
    } else if (origin <= -20) {
        words = 20;
    } else {
        words = (int16_t)-origin;
        cursor += (int16_t)(origin * 2 + 40);
    }
    modulo = (uint16_t)((20 - words) * 2 + 1);
    size = (uint16_t)(words + 0xDC0);
    if (lift > 0) size = (uint16_t)(size - (uint16_t)(lift << 6));
    size = (uint16_t)(size - (uint16_t)(row << 6));
    cursor += (int16_t)(row * 40);
    for (k = 0; k < 4; k++) {
        gaddr dest = plane_address((int16_t)(4 * k)) + (gaddr)cursor;
#ifdef FA18_NATIVE
        native_raster_bar(dest,size,(int16_t)modulo,0xffff,0xffff,k>=2);
#else
        wait_blitter();
        if (k == 0) {
            custom_write(BLTCON1, 0);
            custom_write(BLTADAT, 0xFFFF);
            custom_write(BLTAFWM, 0xFFFF);
            custom_write(BLTALWM, 0xFFFF);
            custom_write(BLTCMOD, modulo);
            custom_write(BLTDMOD, modulo);
        }
        restart_blit_cd(k < 2 ? BAR_CLEAR : BAR_SET, dest, size);
#endif
    }
}

void draw_panel_frame(void) { panel_frame(1); }
/* The extended world already covers columns vacated by a panned panel. */
void draw_panel_frame_extended(void) { panel_frame(0); }

/* The panel image behind the mark ($C3003A). */
#define MARK_PANEL_IMAGE 0x00012A88u
#define MARK_PANEL_ROWS  0x1990
#define MARK_PANEL_SIZE  0x0542
#define MARK_PANEL_MODULO 0x25

/* plot_pixel_in_view moves the column by SPAN_ORIGIN_Y, and the row by
 * REDRAW_STATE_WORD only while that column is in view; the marks that
 * follow step on from where it left the pen. */
static void plot_in_view_from(int16_t *x, int16_t *y) {
    int32_t across = (int32_t)*x + GAME_VAR_GET(Vars_C4, span_origin_y);

    plot_pixel_in_view(*x, *y);
    *x = (int16_t)across;
    if (across >= 0 && (int16_t)across < 0x140) *y = (int16_t)(*y + GAME_VAR_GET_AS(u16, Vars_C4, redraw_state_word));
}

void draw_panel_mark(void) {
    int16_t position = 0x0C, origin = GAME_VAR_GET_AS(s16, Vars_C4, span_origin), result, cut;
    int32_t cursor = MARK_PANEL_ROWS + GAME_VAR_GET_AS(s32, Vars_C4, redraw_state_long);
    uint16_t first_mask, last_mask;
    gaddr dest;
    int16_t x, y;

    if ((int16_t)(0x0C - origin) < 0) return;
    if ((int16_t)(6 - origin) < 0) return;
    result = bound_span(&position, 2, &cursor);
    if (result < 0) return;
    last_mask = result ? 0xFFFF : 0xFFF0;
    first_mask = position ? 0xFFFF : 0x0FFF;
    cut = (int16_t)(result + position);
    dest = GAME_GET(Shape_l0_l4, GAME_VAR_GET(Vars_C4, page_plane_table), l4) + (uint32_t)cursor;
#ifdef FA18_NATIVE
    native_raster_mark_clear(MARK_PANEL_IMAGE,dest,(uint16_t)(MARK_PANEL_SIZE-cut),(int16_t)(cut*2+MARK_PANEL_MODULO));
#else
    wait_blitter();
    custom_write(BLTCON0, 0x0722);
    custom_write(BLTCON1, 0);
    custom_write(BLTADAT, 0xFFFF);
    custom_write(BLTAFWM, first_mask);
    custom_write(BLTALWM, last_mask);
    custom_write(BLTBMOD, 1);
    custom_write(BLTCMOD, (uint16_t)(cut * 2 + MARK_PANEL_MODULO));
    custom_write(BLTDMOD, (uint16_t)(cut * 2 + MARK_PANEL_MODULO));
    custom_write_ptr(BLTBPT, MARK_PANEL_IMAGE);
    custom_write_ptr(BLTCPT, dest);
    custom_write_ptr(BLTDPT, dest);
    custom_write(BLTSIZE, (uint16_t)(MARK_PANEL_SIZE - cut));
#endif

    draw_mark_polygon();

    GAME_VAR_SET(Vars_C4, line_style, 0x0007FFFF);
    x = (int16_t)(0xCC + GAME_VAR_GET(Vars_C4, span_origin_y));
    y = (int16_t)(0xAC + GAME_VAR_GET_AS(u16, Vars_C4, redraw_state_word));
    GAME_VAR_SET(Vars_C4, current_colour, 2);
    draw_line_to_row(x, y, (int16_t)(x + 0x0A), y, 0xC7);

    x = 0xD1;
    y = 0xAB;
    plot_in_view_from(&x, &y);
    plot_pixel(x, 0xAC);

    GAME_VAR_SET(Vars_C4, current_colour, 0x0D);
    x = 0xCE;
    y = 0xA5;
    plot_in_view_from(&x, &y);
    plot_pixel(x = (int16_t)(x - 2), y = (int16_t)(y + 1));
    plot_pixel(x = (int16_t)(x - 1), y = (int16_t)(y + 1));
    plot_pixel(x = (int16_t)(x - 2), y = (int16_t)(y + 3));
    plot_pixel(x = (int16_t)(x + 0x11), y = (int16_t)(y + 1));
    plot_pixel(x, y = (int16_t)(y + 1));
    plot_pixel(x, y = (int16_t)(y + 1));
    plot_pixel(x = (int16_t)(x - 1), y = (int16_t)(y + 2));
}
