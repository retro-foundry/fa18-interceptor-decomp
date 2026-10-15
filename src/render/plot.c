#include "render/plot.h"

#include "game/globals.h"
#ifdef FA18_NATIVE
#include "render/canvas.h"
#include "render/chunky.h"
#endif

#define ROW_BYTES 40

/* The four plane words at (x's word, y), plane table order. */
static void plane_words(int16_t x, int16_t y, gaddr word[4]) {
    gaddr table = rd_u32(PAGE_PLANE_TABLE);
    int16_t offset = (int16_t)((int16_t)((int16_t)(x & 0xFFF0) >> 3) + (int16_t)(y * ROW_BYTES));
    int k;
    for (k = 0; k < 4; k++) word[k] = rd_u32(table + (gaddr)(4 * k)) + (gaddr)(int32_t)offset;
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
    uint16_t mask, colour = rd_u16(CURRENT_COLOUR) & 15;
    uint8_t planes = rd_u8(LINE_PLANES);
    gaddr word[4];
    int bit, row;

    if (y <= 0) return masks;
    mask = rd_u16(masks + (gaddr)(2 * (x & 15)));
    plane_words(x, y, word);
    if (rd_s16(LINE_COLOUR) >= 0) {
        uint8_t toggle = rd_u8(POINT_XOR_PLANES);
        if (toggle & 15) {
            if(native_chunky_points(word,mask,1,planes&toggle,colour,1)) return word[3];
            for (bit = 0; bit < 4; bit++) {
                gaddr w = word[3 - bit];
                if ((toggle & (1 << bit)) && (planes & (1 << bit))) {
                    uint32_t value;
                    if(!native_chunky_read(w,2,&value) || !native_chunky_span(w,mask,value^mask,2))
                        wr_u16(w,(uint16_t)(rd_u16(w)^mask));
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
                if (colour & (1 << bit)) wr_u16(w, (uint16_t)(rd_u16(w) | mask));
                else wr_u16(w, (uint16_t)(rd_u16(w) & ~mask));
            }
        }
    }
    return word[3];
}

gaddr plot_pixel(int16_t x, int16_t y) {
    return plot(x, y, PIXEL_MASKS, 1);
}

void plot_pixel_in_view(int16_t x, int16_t y) {
    int32_t across = (int32_t)x + rd_s16(SPAN_ORIGIN_Y);
    /* BLT tests the true sign of the sum; the 320 limit the wrapped word. */
    if (across < 0 || (int16_t)across >= 0x140) return;
    plot_pixel((int16_t)across, (int16_t)(y + rd_s16(REDRAW_STATE_WORD)));
}

void plot_square(int16_t x, int16_t y) {
    plot(x, y, PAIR_MASKS, 2);
}

int plot_square_in_view(int16_t x, int16_t y) {
    int32_t across = (int32_t)x + rd_s16(SPAN_ORIGIN_Y);
    if (across < 0 || (int16_t)across >= 0x13F) return 0;
    plot_square((int16_t)across, (int16_t)(y + rd_s16(REDRAW_STATE_WORD)));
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
    if (y >= rd_s16(LINE_LAST_ROW)) {
        plot_pixel_pair(x, y);
        return;
    }
    plot(x, y, PAIR_MASKS, 2);
}
