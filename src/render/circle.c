/* Filled circle's symmetric span table and four-plane blit ($C2F1C0). */
#include "render/plane_bits.h"
#include "render/circle.h"
#include "render/chunky.h"

#include "game/globals.h"
#include "game/memory.h"
#include "render/plot.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "render/canvas.h"
#include "game/game_image.h"
#include "game/stream.h"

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

int native_circle_clipped_rows(const CircleTable *table,int16_t y,int16_t radius,int16_t last_row,CircleRows *rows) {
    const CircleSpan *span=table->spans;
    int16_t top=(int16_t)(y-(radius-1)),rising=(int16_t)(radius-1),falling=radius;
    if(top<1) {
        --top;
        rising=(int16_t)(rising+top);
        if(rising<0) {
            falling=(int16_t)(falling+rising);
            if(falling<=0)return 0;
        }
        span+=(uint16_t)(-top)&0x3fffu;
        top=1;
    }
    if((int16_t)(top+rising+falling)>=last_row) {
        const int16_t cut=(int16_t)(top+rising+falling-last_row);
        if(top>last_row)return 0;
        falling=(int16_t)(falling-cut);
        if(falling<0)rising=(int16_t)(rising+falling);
    }
    *rows=(CircleRows){span,top,rising,falling};
    return 1;
}

void draw_filled_circle(int16_t x, int16_t y, int16_t radius) {
    CircleTable *table;
    const CircleSpan *span;
    uint8_t *row_base;
    int16_t top, rising, falling;
    uint16_t colour;

    if (radius <= 0) {
        plot_pixel_pair(x, y);
        return;
    }
    table = ((CircleTable *)native_game_image.circle_spans_ptr);
    if (radius == 1) {
        table->radius = 1;
        table->spans[0].left = -1;
        table->spans[0].right = 1;
    } else {
        if (radius > 127) radius = 127;
        circle_spans(table, radius);
    }
    if(native_canvas_current()) {native_canvas_circle(x,y,radius,table);return;}
    CircleRows rows;
    if(!native_circle_clipped_rows(table,y,radius,(int16_t)native_game_image.line_last_row,&rows))return;
    span=rows.span;top=rows.row;rising=rows.rising;falling=rows.falling;

    row_base = (*(GamePointer *)(((uint8_t *)native_game_image.page_plane_table) + 12)) + (int16_t)(top * 40);
    colour = native_game_image.current_colour;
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
        first = native_game_image.span_start_masks[first];
        first = (uint16_t)((first >> remainder) | (first << (16 - remainder)));
        size = 0x41;
        if (extra >= 15) {
            int16_t words = (int16_t)((extra + 1) & (int16_t)0xFFF0);
            extra = (int16_t)(extra - words);
            size = (uint16_t)(size + (words >> 4));
        }
        if (extra >= 0) {
            size++;
            last = native_game_image.span_end_masks[extra];
        } else {
            last = 0xFFFF;
        }
        /* C2F3CA-C2F462 adds a fixed $1F40 per plane to the last plane's
         * pointer. Preserve those addresses even when the supplied page
         * table has a different spacing; mode two reaches this source path. */
        for(plane=0;plane<4;++plane) {
            uint8_t *const target=dest+plane*0x1f40;
            unsigned words=size&63;
            for(unsigned i=0;i<words;++i) {
                uint16_t mask=0xffff;
                if(!i) mask&=first;
                if(i+1==words) mask&=last;
                if(native_chunky_span(target+2*i,mask,(colour&(1u<<plane))?0xffffu:0u,2)) continue;
                const uint16_t value=plane_load(target+2*i);
                plane_store(target+2*i,(uint16_t)((colour&(1u<<plane))?(uint16_t)(value|mask):(uint16_t)(value&~mask)));
            }
        }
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
