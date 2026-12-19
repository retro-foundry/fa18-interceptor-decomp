/* Pixel-pair marks over the view. */
#include "cockpit/view_marks.h"

#include "game/globals.h"
#include "game/memory.h"
#include "render/plot.h"
#include "render/canvas.h"
#include "render/chunky.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"
#include <string.h>

void draw_view_marker(void) {
    int16_t x = (int16_t)(0xA0 + native_game_image.span_origin_y), y;

    if (x <= 1 || x >= 0x13D) return;
    y = (int16_t)(0x81 + native_game_image.redraw_state_word);
    native_game_image.current_colour = 8;
    if(y>0 && y+3<145) {
        /* Five original pairs, with the two lower pairs forming the
         * centre's short horizontal foot. */
        if(native_chunky_hud_hidden())return;
        const unsigned left=(unsigned)(x-1)&15u,centre=(unsigned)x&15u,right=(unsigned)(x+1)&15u;
        if((!left || native_game_image.pair_masks[left]==(0xc000u>>(left-1))) &&
           (!centre || native_game_image.pair_masks[centre]==(0xc000u>>(centre-1))) &&
           (!right || native_game_image.pair_masks[right]==(0xc000u>>(right-1)))) {
            static const uint16_t positions[]={1,2,321,322,641,642,960,961,962,963};
            if(native_chunky_hud_shape(positions,10,320u*(unsigned)y+(unsigned)(x-2),964,8))return;
        }
    }
    plot_pixel_pair(x, y);
    plot_pixel_pair(x, (int16_t)(y + 1));
    plot_pixel_pair(x, (int16_t)(y + 2));
    plot_pixel_pair((int16_t)(x - 1), (int16_t)(y + 3));
    plot_pixel_pair((int16_t)(x + 1), (int16_t)(y + 3));
}

void draw_gauge_bar(void) {
    int16_t level = (int16_t)((native_game_image.gauge_source & 0x7FFF) >> 10), x, y, row;

    if ((int8_t)((uint8_t)native_game_image.gauge_refresh) > 0) {
        native_game_image.gauge_shown = level;
    } else {
        if (level == native_game_image.gauge_shown) return;
        if (((uint8_t)native_game_image.stream_skip) & 1) native_game_image.gauge_shown = level;
    }
    x = (int16_t)(0x70 + native_game_image.span_origin_y);
    /* C30954: the original draws nothing once the bar is panned to the edge; only a widescreen canvas exposes part of it. */
    if (x <= 0 || x > 0x13C) {
        if (!native_canvas_current() || x < -2 || x > 0x140) return;
    }
    y = (int16_t)(0xB4 + native_game_image.redraw_state_word);
    for (row = 0; row < 22; row++, y--) {
        native_game_image.current_colour = level - 1 - row > 0 ? 4 : 0;
        if (x > 0 && x <= 0x13C) {
            plot_pixel_pair(x, y);
            plot_pixel_pair((int16_t)(x + 2), y);
        } else {
            /* At a panned viewport edge the artwork still exposes part of
             * the tape. Clip its four pixels instead of retaining the
             * artwork's full bar. Pair plotting at x=0 would wrap to the
             * preceding row, so keep only actual on-screen pixels. */
            for (int16_t pixel = (int16_t)(x - 1); pixel <= x + 2; ++pixel)
                if (pixel >= 0 && pixel < 0x140) plot_pixel(pixel, y);
        }
    }
}

typedef struct {
    int16_t x, y, points, shift;
    int clipped;
    const uint8_t *at;
    uint16_t *positions;
    unsigned count;
    int invalid;
} Ring;

static int ring_inside(const Ring *r, int16_t x, int16_t y) {
    return x > 14 && x < 0x132 && x > (int16_t)(0x55 + r->shift) && x < (int16_t)(0xE9 + r->shift)
        && y > 0x2D && y < 0x90;
}

/* One quarter: the pairs forward or backward to the sentinel, dx mirrored
 * by `sx`, dy by `sy` (the lift only below the centre). 0 once the points
 * run out. */
static int ring_quarter(Ring *r, int forward, int sx, int sy) {
    for (;;) {
        int8_t dx, dy;
        int16_t x, y;
        if (forward) {
            dx = (int8_t)r->at[0];
            dy = (int8_t)r->at[1];
            r->at += 2;
            if (dy < 0) return 1;
        } else {
            dy = (int8_t)r->at[-1];
            dx = (int8_t)r->at[-2];
            r->at -= 2;
            if (dx < 0) return 1;
        }
        x = (int16_t)(r->x + (int8_t)(sx < 0 ? -dx : dx));
        y = (int16_t)(r->y + (int8_t)(sy < 0 ? -dy : dy - !r->clipped));
        if (!r->clipped || ring_inside(r, x, y)) {
            if(r->positions) {
                if((unsigned)x>=320 || y<=0 || y>=200)r->invalid=1;
                else r->positions[r->count++]=(uint16_t)(320u*(unsigned)y+(unsigned)x);
            } else plot_pixel(x,y);
        }
        if (--r->points < 0) return 0;
    }
}

static void walk_ring(Ring *r) {
    if (!ring_quarter(r, 1, 1, -1)) return;   /* upper right */
    r->at -= 2;
    if (!ring_quarter(r, 0, 1, 1)) return;    /* lower right, back up the table */
    r->at += 2;
    if (!ring_quarter(r, 1, -1, 1)) return;   /* lower left */
    r->at -= 2;
    ring_quarter(r, 0, -1, -1);               /* upper left */
}
static int cached_range_ring(int16_t x,int16_t y,const uint8_t *outline) {
    static struct {
        uint8_t source[44];
        uint16_t positions[0x51];
        unsigned count,extent,valid;
    } cache;
    /* The backward walk also reads the original leading -1 sentinel. */
    if(!cache.valid || memcmp(cache.source,outline-2,sizeof cache.source)) {
        Ring shape={.x=14,.y=13,.points=0x50,.at=outline,.positions=cache.positions};
        walk_ring(&shape);
        if(shape.invalid)return 0;
        cache.count=shape.count;cache.extent=0;
        for(unsigned i=0;i<shape.count;++i)
            if(cache.positions[i]>=cache.extent)cache.extent=cache.positions[i]+1u;
        memcpy(cache.source,outline-2,sizeof cache.source);cache.valid=1;
    }
    const unsigned base=320u*(unsigned)(y-13)+(unsigned)(x-14);
    return native_chunky_hud_shape(cache.positions,cache.count,base,cache.extent,
        (uint8_t)native_game_image.current_colour);
}
void plot_ring(int16_t x, int16_t y, int16_t points, const uint8_t *outline) {
    /* C3494C's original range ring has a twelve-row radius and is
     * clipped inside the HUD. Its discarded world needs no ring walk. */
    if(outline==native_game_image.range_ring && native_chunky_hud_hidden())return;
    const int16_t shift=native_game_image.span_origin_y;
    Ring r={.x=x,.y=y,.points=points,.shift=shift,.at=outline,
        .clipped=!(x>14 && x<0x132 && x>(int16_t)(0x63+shift) && x<(int16_t)(0xDB+shift) && y>0x39 && y<0x84)};
    NativeChunky *chunky=native_chunky_current();
    if(chunky && chunky->hud_plane_table && !native_canvas_current() && points>=0 && points<=0x50) {
        if(!r.clipped && points==0x50 && outline==native_game_image.range_ring &&
           cached_range_ring(x,y,outline))return;
        uint16_t positions[0x51];
        Ring batch=r;batch.positions=positions;
        walk_ring(&batch);
        if(!batch.invalid && native_chunky_hud_pixels(positions,batch.count,(uint8_t)native_game_image.current_colour))return;
    }
    walk_ring(&r);
}

#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__)
/* The point table is walked forward and backward in four quarters. Keep
 * the exact selected offset, including the one-row lower-half adjustment,
 * for each original step. Other outlines retain the general source walk. */
static int cached_range_point(int16_t steps,const uint8_t *outline,int8_t *dx,int8_t *dy) {
    static struct {
        uint8_t source[92];
        int8_t x[180],y[180];
        unsigned count,valid;
    } cache;
    if(outline!=native_game_image.range_point || steps<0)return 0;
    if(!cache.valid || memcmp(cache.source,outline-2,sizeof cache.source)) {
        unsigned quarter=0;
        while(quarter<45 && (int8_t)outline[2*quarter+1]>=0) {
            if((int8_t)outline[2*quarter]<0)return 0;
            ++quarter;
        }
        if(quarter==45 || (int8_t)outline[-2]>=0)return 0;
        unsigned count=0;
        for(unsigned turn=0;turn<4;++turn)for(unsigned i=0;i<quarter;++i) {
            const unsigned point=turn&1u?quarter-1-i:i;
            const int x=(int8_t)outline[2*point],y=(int8_t)outline[2*point+1];
            cache.x[count]=(int8_t)(turn>=2?-x:x);
            cache.y[count++]=(int8_t)(turn==1 || turn==2?y-1:-y);
        }
        memcpy(cache.source,outline-2,sizeof cache.source);
        cache.count=count;cache.valid=1;
    }
    if((unsigned)steps>=cache.count)return 2;
    *dx=cache.x[steps];*dy=cache.y[steps];return 1;
}
#endif
void plot_ring_point(int16_t x, int16_t y, int16_t steps, const uint8_t *outline) {
    /* The original point's bottom clip is row 143, plus its second pixel row. */
    if(native_chunky_hud_hidden())return;
    int16_t shift = native_game_image.span_origin_y, px, py;
    const uint8_t *at = outline;
    int8_t dx, dy;
#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__)
    const int cached=cached_range_point(steps,outline,&dx,&dy);
    if(cached==2)return;
    if(cached==1)goto found;
#endif
    for (;;) { /* upper right */
        MarkOffset *at_ref = ((MarkOffset *)at);
    dx = (int8_t)at_ref->dx;
        dy = (int8_t)at_ref->dy;
        at += 2;
        if (dy < 0) break;
        dy = (int8_t)-dy;
        if (--steps < 0) goto found;
    }
    at -= 2;
    y = (int16_t)(y - 1);
    for (;;) { /* lower right, back up the table */
        at -= 2;
        dy = (int8_t)((MarkOffset *)at)->dy;
        dx = (int8_t)((MarkOffset *)at)->dx;
        if (dx < 0) break;
        if (--steps < 0) goto found;
    }
    at += 2;
    for (;;) { /* lower left */
        dx = (int8_t)((MarkOffset *)at)->dx;
        dy = (int8_t)((MarkOffset *)at)->dy;
        at += 2;
        if (dy < 0) break;
        dx = (int8_t)-dx;
        if (--steps < 0) goto found;
    }
    at -= 2;
    y = (int16_t)(y + 1);
    for (;;) { /* upper left */
        at -= 2;
        dy = (int8_t)((MarkOffset *)at)->dy;
        dx = (int8_t)((MarkOffset *)at)->dx;
        if (dx < 0) return;
        dx = (int8_t)-dx;
        dy = (int8_t)-dy;
        if (--steps < 0) break;
    }
found:
    px = (int16_t)(dx + x);
    py = (int16_t)(dy + y);
    if (px <= 2 || px >= 0x13E || px <= (int16_t)(0x55 + shift) || px >= (int16_t)(0xE9 + shift)) return;
    if (py <= 0x2D || py >= 0x90) return;
    plot_pixel_block(px, py);
}

void plot_symbol(int16_t x, int16_t y, int16_t large) {
    const uint8_t *shape;
    if (!large) {
        if (x <= 0x58 || x >= 0xE6 || y <= 0x27 || y >= 0x8D) return;
        shape = SYMBOL_SMALL;
    } else {
        if (!(native_game_image.stream_skip & 3) || x <= 0x60 || x >= 0xDE || y <= 0x2E || y >= 0x86) return;
        shape = SYMBOL_LARGE;
    }
    x = (int16_t)(x + native_game_image.span_origin_y);
    if (x < 10 || x > 0x136) return;
    y = (int16_t)(y + native_game_image.redraw_state_word);
    for (;; shape += 2) {
    int8_t dx = (int8_t)shape[0], dy = (int8_t)shape[1];
        if (!dx && !dy) break;
        plot_pixel((int16_t)(x + dx), (int16_t)(y + dy));
    }
}
