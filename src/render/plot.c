#include "render/plot.h"

#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#ifdef FA18_NATIVE
#include "render/canvas.h"
#include "render/chunky.h"
#include "game/game_image.h"
#endif

#define ROW_BYTES 40

/* The four plane words at (x's word, y), plane table order. */
static void plane_words(int16_t x, int16_t y, gaddr word[4]) {
    gaddr table = native_game_image.page.c4.vars.page_plane_table;
    int16_t offset = (int16_t)((int16_t)((int16_t)(x & 0xFFF0) >> 3) + (int16_t)(y * ROW_BYTES));
    int k;
    for (k = 0; k < 4; k++) word[k] = rd_u32(GAME_ADDR(Shape_l0, table, l0) + (gaddr)(4 * k)) + (gaddr)(int32_t)offset;
}

static gaddr plot(int16_t x, int16_t y, gaddr masks, int rows) {
#ifdef FA18_NATIVE
    if(native_canvas_current()) {
        native_canvas_plot(x,y,masks==PAIR_MASKS,rows);
        /* C2ECA8 returns the original last plane word, not a canvas address. */
        if(y<=0) return masks;
        gaddr word[4];plane_words(x,y,word);return word[3];
    }
#endif
    uint16_t mask, colour = native_game_image.page.c4.vars.u5954.current_colour & 15;
    uint8_t planes = native_game_image.page.c4.vars.u56E6.s56E6.u56E6.s56E6.line_planes;
    gaddr word[4];
    int bit, row;

    if (y <= 0) return masks;
    mask = rd_u16(GAME_ADDR(Shape_w0, masks, w0) + (gaddr)(2 * (x & 15)));
    plane_words(x, y, word);
    if (((int16_t)native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour) >= 0) {
        uint8_t toggle = native_game_image.page.c4.vars.u56EA.s56EA.u56EA.s56EA.point_xor_planes;
        if (toggle & 15) {
            if(native_chunky_points(word,mask,1,planes&toggle,colour,1)) return word[3];
            for (bit = 0; bit < 4; bit++) {
                gaddr w = word[3 - bit];
                if ((toggle & (1 << bit)) && (planes & (1 << bit))) {
                    uint32_t value;
                    if(!native_chunky_read(w,2,&value) || !native_chunky_span(w,mask,value^mask,2))
                        GAME_REF(Shape_w0, w)->w0 = (uint16_t)(GAME_REF(Shape_w0, w)->w0^mask);
                }
            }
            return word[3];
        }
    }
    if(native_chunky_points(word,mask,(unsigned)rows,planes,colour,0)) return word[3];
    for (bit = 0; bit < 4; bit++) {
        if (!(planes & (1 << bit))) continue;
        for (row = 0; row < rows; row++) {
            gaddr w = word[3 - bit] + (gaddr)(ROW_BYTES * row);
            if(!native_chunky_span(w,mask,colour&(1<<bit)?mask:0,2)) {
                if (colour & (1 << bit)) GAME_REF(Shape_w0, w)->w0 = (uint16_t)(GAME_REF(Shape_w0, w)->w0 | mask);
                else GAME_REF(Shape_w0, w)->w0 = (uint16_t)(GAME_REF(Shape_w0, w)->w0 & ~mask);
            }
        }
    }
    return word[3];
}

gaddr plot_pixel(int16_t x, int16_t y) {
    return plot(x, y, PIXEL_MASKS, 1);
}

void plot_pixel_in_view(int16_t x, int16_t y) {
    int32_t across = (int32_t)x + native_game_image.page.c4.vars.span_origin_y;
    /* BLT tests the true sign of the sum; the 320 limit the wrapped word. */
    if (across < 0 || (int16_t)across >= 0x140) return;
    plot_pixel((int16_t)across, (int16_t)(y + native_game_image.page.c4.vars.redraw_state_word));
}

void plot_square(int16_t x, int16_t y) {
    plot(x, y, PAIR_MASKS, 2);
}

int plot_square_in_view(int16_t x, int16_t y) {
    int32_t across = (int32_t)x + native_game_image.page.c4.vars.span_origin_y;
    if (across < 0 || (int16_t)across >= 0x13F) return 0;
    plot_square((int16_t)across, (int16_t)(y + native_game_image.page.c4.vars.redraw_state_word));
    return 1;
}

void plot_pixel_pair(int16_t x, int16_t y) {
    if ((x & 15) == 0) {
        plot_pixel(x, y);
        plot_pixel((int16_t)(x - 1), y);
        return;
    }
    plot(x, y, PAIR_MASKS, 1);
}

void plot_pixel_block(int16_t x, int16_t y) {
#ifdef FA18_NATIVE
    if(native_canvas_current()) {native_canvas_plot(x,y,1,2);return;}
#endif
    if (y >= ((int16_t)native_game_image.page.c4.vars.line_last_row)) {
        plot_pixel_pair(x, y);
        return;
    }
    plot(x, y, PAIR_MASKS, 2);
}
