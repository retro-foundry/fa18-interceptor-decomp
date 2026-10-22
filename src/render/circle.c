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

static void circle_spans(CircleTable *table, int16_t radius) {
    int16_t x = radius, y = 0;
    int16_t error = (int16_t)(3 - 2 * radius);
    CircleSpan *near = table->spans;
    CircleSpan *far = near + radius;

    table->radius = radius;
    while (y < x) {
        near->left = (int16_t)-y;
        near->right = y;
        far->left = (int16_t)-x;
        far->right = x;
        if (error < 0) {
            error = (int16_t)(error + 4 * y + 6);
        } else {
            error = (int16_t)(error + 4 * (y - x) + 10);
            x--;
            near++;
        }
        far--;
        y++;
    }
    if (y == x) {
        near->left = (int16_t)-y;
        near->right = y;
    }
}

void draw_filled_circle(int16_t x, int16_t y, int16_t radius) {
    CircleTable *table;
    const CircleSpan *span;
    uint8_t *row_base;
    int16_t top, rising, falling, limit;
    uint16_t colour;

    if (radius <= 0) {
        plot_pixel_pair(x, y);
        return;
    }
    table = GAME_PTR(CircleTable, native_game_image.page.c4.vars.circle_spans_ptr);
    if (radius == 1) {
        table->radius = 1;
        table->spans[0].left = -1;
        table->spans[0].right = 1;
    } else {
        if (radius > 127) radius = 127;
        circle_spans(table, radius);
    }
#ifdef FA18_NATIVE
    if(native_canvas_current()) {native_canvas_circle(x,y,radius,table);return;}
#endif
    span = table->spans;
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
        span += (uint16_t)(-top) & 0x3FFFu;        /* the byte offset (-top * 4) wrapped at 16 bits */
        top = 1;
    }
    limit = ((int16_t)native_game_image.page.c4.vars.line_last_row);
    if ((int16_t)(top + rising + falling) >= limit) {
        int16_t cut = (int16_t)(top + rising + falling - limit);
        if (top > limit) return;
        falling = (int16_t)(falling - cut);
        if (falling < 0) rising = (int16_t)(rising + falling);
    }

    row_base = game_image_ptr(*(GameLong *)(GAME_PTR(uint8_t, native_game_image.page.c4.vars.page_plane_table) + 12)) + (int16_t)(top * 40);
    colour = native_game_image.page.c4.vars.u5954.current_colour;
#ifndef FA18_NATIVE
    wait_blitter();
    custom_write(BLTCON1, 0);
    custom_write(BLTADAT, 0xFFFF);
#endif
    for (;;) {
        int16_t left = (int16_t)(span->left + x);
        int16_t right = (int16_t)(span->right + x);
        int16_t count, remainder, extra;
        uint16_t first, last, size;
        uint8_t *dest;
        int plane;

        if (left < 0) left = 0;
        if (right >= 320) right = 319;
        count = (int16_t)(right - left);
        remainder = (int16_t)(left & 15);
        dest = row_base + (int16_t)((left & (int16_t)0xFFF0) >> 3);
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
            custom_write_ptr(BLTCPT, GAME_ADDR_OF(dest) + (gaddr)(plane * 0x1F40));
            custom_write_ptr(BLTDPT, GAME_ADDR_OF(dest) + (gaddr)(plane * 0x1F40));
            custom_write(BLTSIZE, size);
        }
#else
        /* C2F3CA-C2F462 adds a fixed $1F40 per plane to the last plane's
         * pointer. Preserve those addresses even when the supplied page
         * table has a different spacing; mode two reaches this source path. */
        for(plane=0;plane<4;++plane) {
            GameWord *const target=(GameWord *)(dest+plane*0x1f40);
            unsigned words=size&63;
            for(unsigned i=0;i<words;++i) {
                uint16_t mask=0xffff;
                if(!i) mask&=first;
                if(i+1==words) mask&=last;
                if(native_chunky_span((uint8_t *)(target+i),mask,(colour&(1u<<plane))?0xffffu:0u,2)) continue;
                const uint16_t value=(uint16_t)target[i];
                target[i] = (int16_t)((colour&(1u<<plane))?(uint16_t)(value|mask):(uint16_t)(value&~mask));
            }
        }
#endif
        row_base += 40;
        if (rising >= 0) {
            span++;
            rising--;
            if (rising >= 0) continue;
        }
        span--;
        falling--;
        if (falling < 0) break;
    }
}
