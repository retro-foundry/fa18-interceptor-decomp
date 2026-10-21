/* Filled circle's symmetric span table and four-plane blit ($C2F1C0). */
#include "render/circle.h"
#include "render/chunky.h"

#include "game/globals.h"
#ifndef FA18_NATIVE
#include "game/hardware.h"
#endif
#include "game/memory.h"
#include "render/plot.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#ifdef FA18_NATIVE
#include "render/canvas.h"
#include "game/game_image.h"
#include "game/stream.h"
#endif

static void circle_spans(gaddr table, int16_t radius) {
    int16_t x = radius, y = 0;
    int16_t error = (int16_t)(3 - 2 * radius);
    gaddr near = table + 2;
    gaddr far = near + 4u * (gaddr)radius;      /* 4 bytes per span */

    GAME_WORD(table) = (uint16_t)radius;
    while (y < x) {
        stream_store_word(near, (uint16_t)-y);
        stream_store_word(near + 2u, (uint16_t)y);
        stream_store_word(far, (uint16_t)-x);
        stream_store_word(far + 2u, (uint16_t)x);
        if (error < 0) {
            error = (int16_t)(error + 4 * y + 6);
        } else {
            error = (int16_t)(error + 4 * (y - x) + 10);
            x--;
            near += 4;
        }
        far -= 4;
        y++;
    }
    if (y == x) {
        stream_store_word(near, (uint16_t)-y);
        stream_store_word(near + 2u, (uint16_t)y);
    }
}

void draw_filled_circle(int16_t x, int16_t y, int16_t radius) {
    gaddr table;
    gaddr span;
    gaddr row_base;
    int16_t top, rising, falling, limit;
    uint16_t colour;

    if (radius <= 0) {
        plot_pixel_pair(x, y);
        return;
    }
    table = native_game_image.page.c4.vars.circle_spans_ptr;
    if (radius == 1) {
    stream_store_word(table, (uint16_t)(1));
        stream_store_long((table) + 2u, (uint32_t)(0xFFFF0001u));
    } else {
        if (radius > 127) radius = 127;
        circle_spans(table, radius);
    }
#ifdef FA18_NATIVE
    if(native_canvas_current()) {native_canvas_circle(x,y,radius,table);return;}
#endif
    span = table + 2;
    top = (int16_t)(y - (radius - 1));
    rising = (int16_t)(radius - 1);
    falling = radius;
    if (top < 1) {
        top--;
        rising = (int16_t)(rising + top);
        if (rising < 0) {
            falling = (int16_t)(falling + rising);
            if (falling <= 0) return;
        }
        span += 4u * ((uint16_t)(-top) & 0x3FFFu);        /* the byte offset (-top * 4) wrapped at 16 bits */
        top = 1;
    }
    limit = ((int16_t)native_game_image.page.c4.vars.line_last_row);
    if ((int16_t)(top + rising + falling) >= limit) {
        int16_t cut = (int16_t)(top + rising + falling - limit);
        if (top > limit) return;
        falling = (int16_t)(falling - cut);
        if (falling < 0) rising = (int16_t)(rising + falling);
    }

    row_base = ((uint32_t)stream_long((native_game_image.page.c4.vars.page_plane_table) + 12u)) + (gaddr)(int32_t)(int16_t)(top * 40);
    colour = native_game_image.page.c4.vars.u5954.current_colour;
#ifndef FA18_NATIVE
    wait_blitter();
    custom_write(BLTCON1, 0);
    custom_write(BLTADAT, 0xFFFF);
#endif
    for (;;) {
        int16_t left = (int16_t)(((int16_t)stream_word(span)) + x);
        int16_t right = (int16_t)(((int16_t)stream_word(span + 2u)) + x);
        int16_t count, remainder, extra;
        uint16_t first, last, size;
        gaddr dest;
        int plane;

        if (left < 0) left = 0;
        if (right >= 320) right = 319;
        count = (int16_t)(right - left);
        remainder = (int16_t)(left & 15);
        dest = row_base + (gaddr)(int16_t)((left & (int16_t)0xFFF0) >> 3);
        first = (uint16_t)(16 - remainder);
        if (first > count) first = (uint16_t)(count + 1);
        extra = (int16_t)(count - first);
        first = native_game_image.page.c2.vars.var_C2F342[first];
        first = (uint16_t)((first >> remainder) | (first << (16 - remainder)));
        size = 0x41;
        if (extra >= 15) {
            int16_t words = (int16_t)((extra + 1) & (int16_t)0xFFF0);
            extra = (int16_t)(extra - words);
            size = (uint16_t)(size + (words >> 4));
        }
        if (extra >= 0) {
            size++;
            last = native_game_image.page.c2.vars.var_C2F38A[extra];
        } else {
            last = 0xFFFF;
        }
#ifndef FA18_NATIVE
        custom_write(BLTAFWM, first);
        custom_write(BLTALWM, last);
        for (plane = 0; plane < 4; plane++) {
            if (plane) wait_blitter();
            custom_write(BLTCON0, (colour & (1u << plane)) ? 0x3FA : 0x30A);
            custom_write_ptr(BLTCPT, dest + (gaddr)(plane * 0x1F40));
            custom_write_ptr(BLTDPT, dest + (gaddr)(plane * 0x1F40));
            custom_write(BLTSIZE, size);
        }
#else
        /* C2F3CA-C2F462 adds a fixed $1F40 per plane to the last plane's
         * pointer. Preserve those addresses even when the supplied page
         * table has a different spacing; mode two reaches this source path. */
        for(plane=0;plane<4;++plane) {
            gaddr target=dest+(gaddr)(plane*0x1f40);
            unsigned words=size&63;
            for(unsigned i=0;i<words;++i) {
                uint16_t mask=0xffff;
                if(!i) mask&=first;
                if(i+1==words) mask&=last;
                if(native_chunky_span(target+2*i,mask,(colour&(1u<<plane))?0xffffu:0u,2)) continue;
                uint16_t value=rd_u16(GAME_ADDR(Shape_w0, target, w0) + 2*i);
                wr_u16(GAME_ADDR(Shape_w0, target, w0) + 2*i, (colour&(1u<<plane))?(uint16_t)(value|mask):(uint16_t)(value&~mask));
            }
        }
#endif
        row_base += 40;
        if (rising >= 0) {
            span += 4;
            rising--;
            if (rising >= 0) continue;
        }
        span -= 4;
        falling--;
        if (falling < 0) break;
    }
}
