/* The head-up display's fixed marks (see hud_marks.h). */
#include "cockpit/hud_marks.h"

#include "game/globals.h"
#include "cockpit/hud_readouts.h"
#include "game/memory.h"
#include "render/plot.h"
#include "render/render_line.h"
#include "render/chunky.h"
#include "render/canvas.h"
#include "cockpit/view_marks.h"
#include "flight/simulation_time.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include <string.h>

#define HUD_COLOUR  10
#define HUD_FRAME_LINES 5
#define HUD_FRAME_POINTS  0xC34560u /* word x, y per corner */
#define HUD_FRAME_COLOURS 0xC34578u /* word per line, 4 bytes apart */

static int16_t across(int16_t x) {
    return (int16_t)(x + native_game_image.span_origin_y);
}

static int16_t down(int16_t y) {
    return (int16_t)(y + native_game_image.redraw_state_word);
}

/* A 5-pixel dash at column x (moved) unless it leaves columns first..$13F. */
static void dash(int16_t x, int16_t y, int16_t first) {
    int16_t left = across(x);
    if (left < first || (int16_t)(left + 4) > 0x13B) return;
    draw_line(left, down(y), (int16_t)(left + 4), down(y));
}

/* A frame line from corner i to i + 1, its columns clamped to the screen
 * (one wholly off it is skipped). */
static int frame_segment(int i,LineSegment *segment) {
    uint8_t *p = (uint8_t *)native_game_image.hud_frame_points[i];
    LineSegment *p_ref = ((LineSegment *)p);
    int16_t x0 = p_ref->x0, y0 = p_ref->y0, x1 = p_ref->x1, y1 = p_ref->y1;
    int16_t origin = native_game_image.span_origin_y;
    int32_t left = (int32_t)x0 + origin, right = (int32_t)x1 + origin;

    x0 = (int16_t)left;
    x1 = (int16_t)right;
    if (left < 0) {
        x0 = 0;
        if (right < 0) return 0;
        if (x1 > 0x13F) x1 = 0x13F;
    } else if (x0 > 0x13F) {
        x0 = 0x13F;
        if (x1 > 0x13F) return 0;
    } else {
        if (right < 0) x1 = 0;
        if (x1 > 0x13F) x1 = 0x13F;
    }
    *segment=(LineSegment){x0,down(y0),x1,down(y1)};
    return 1;
}
static void frame_line(int i) {
    native_game_image.current_colour=native_game_image.hud_frame_colours[2*i];
    LineSegment segment;
    if(frame_segment(i,&segment))draw_line(segment.x0,segment.y0,segment.x1,segment.y1);
}

/* A level, centred cockpit has a fixed HUD frame. Cache its original
 * Bresenham positions, including the blitter's below-vertex first row. */
enum { HUD_FRAME_CAPACITY=5*321+32 };
typedef struct {
    int16_t corners[6][2],last_row,origin;
    uint16_t colours[10],positions[HUD_FRAME_CAPACITY];
    NativeHudStroke strokes[HUD_FRAME_LINES+1];
    unsigned count,basic_extent,extent,valid,basic_line,frame_line;
    uint16_t last_line_colour;
} HudFrameCache;
static int cache_frame_line(HudFrameCache *cache,int16_t x0,int16_t y0,int16_t x1,int16_t y1) {
    LineSetup line={0};
    if((unsigned)x0>=320 || (unsigned)x1>=320 || (unsigned)y0>=145 || (unsigned)y1>=145 ||
       !setup_line(x0,y0,x1,y1,cache->last_row,1,0,&line))return 0;
    const unsigned dots=line.size>>6;
    if(!dots || dots>HUD_FRAME_CAPACITY-cache->count)return 0;
    const int direction=(line.con1&(line.x_major?4u:8u))?-1:1;
    int at=(line.offset&~1)*8+(line.x&15),negative=(line.con1&0x40u)!=0;
    int16_t error=line.error;
    for(unsigned dot=0;dot<dots;++dot) {
        if((unsigned)at>=320u*145u)return 0;
        cache->positions[cache->count++]=(uint16_t)at;
        if((unsigned)at>=cache->extent)cache->extent=(unsigned)at+1u;
        at+=line.x_major?direction:320;
        if(!negative)at+=line.x_major?320:direction;
        error=(int16_t)(error+(negative?line.step_minor:line.step_both));negative=error<0;
    }
    return 1;
}
static int cache_dash(HudFrameCache *cache,int16_t x,int16_t y,int16_t first) {
    const int16_t left=across(x);
    if(left<first || (int16_t)(left+4)>0x13b)return 1;
    cache->basic_line=1;
    return cache_frame_line(cache,left,down(y),(int16_t)(left+4),down(y));
}
static int cache_hud_frame(HudFrameCache *cache) {
    cache->valid=0;cache->count=0;cache->extent=0;cache->basic_line=cache->frame_line=0;
    cache->last_row=native_game_image.line_last_row;
    cache->origin=native_game_image.span_origin_y;
    memcpy(cache->corners,native_game_image.hud_frame_points,sizeof cache->corners);
    memcpy(cache->colours,native_game_image.hud_frame_colours,sizeof cache->colours);
    const int32_t centre=0x9f+cache->origin;
    if(centre>=0 && (int16_t)centre<320) {
        if((unsigned)centre>=320)return 0;
        cache->positions[cache->count++]=(uint16_t)(320*0x47+centre);
        cache->positions[cache->count++]=(uint16_t)(320*0x48+centre);
        cache->positions[cache->count++]=(uint16_t)(320*0x4a+centre);
        cache->positions[cache->count++]=(uint16_t)(320*0x4b+centre);
        cache->extent=320*0x4b+centre+1;
        if(!cache_dash(cache,0x9d,0x48,4))return 0;
    }
    if(!cache_dash(cache,0x8d,0x5a,5) || !cache_dash(cache,0xad,0x5a,5))return 0;
    cache->strokes[0]=(NativeHudStroke){0,cache->count,HUD_COLOUR};
    cache->basic_extent=cache->extent;
    for(unsigned i=0;i<HUD_FRAME_LINES;++i) {
        const unsigned first=cache->count;
        LineSegment segment;
        if(frame_segment((int)i,&segment)) {
            if(!cache_frame_line(cache,segment.x0,segment.y0,segment.x1,segment.y1))return 0;
            cache->frame_line=1;cache->last_line_colour=cache->colours[2*i];
        }
        cache->strokes[i+1]=(NativeHudStroke){first,cache->count-first,(uint8_t)cache->colours[2*i]};
    }
    cache->valid=1;return 1;
}
static int draw_cached_hud_frame(void) {
    NativeChunky *chunky=native_chunky_current();
    if(!chunky || !chunky->hud_plane_table || native_canvas_current() || native_game_image.redraw_state_word)return 0;
    static HudFrameCache cache;
    if(!cache.valid || cache.last_row!=native_game_image.line_last_row || cache.origin!=native_game_image.span_origin_y ||
       memcmp(cache.corners,native_game_image.hud_frame_points,sizeof cache.corners) ||
       memcmp(cache.colours,native_game_image.hud_frame_colours,sizeof cache.colours))
        if(!cache_hud_frame(&cache))return 0;
    const uint8_t type=control_record_at((int32_t)native_game_image.view_record)->object_type;
    const int frame=type==0x10 || type==0x11 || type==0x12;
    if(!native_chunky_hud_strokes(cache.positions,cache.strokes,frame?HUD_FRAME_LINES+1:1,
        frame?cache.extent:cache.basic_extent))return 0;
    native_game_image.current_colour=frame?cache.colours[2*(HUD_FRAME_LINES-1)]:HUD_COLOUR;
    if(frame && cache.frame_line)native_game_image.poly_plane_bits=cache.last_line_colour;
    else if(cache.basic_line)native_game_image.poly_plane_bits=HUD_COLOUR;
    if(frame)native_game_image.hud_line_index=4*HUD_FRAME_LINES;
    return 1;
}

void draw_hud_marks(void) {
    int32_t centre = (int32_t)0x9F + native_game_image.span_origin_y;
    uint8_t type;
    int i;

    native_game_image.line_style = 0xFFFFF;
    native_game_image.current_colour = HUD_COLOUR;
    if(draw_cached_hud_frame())return;
    if (centre >= 0 && (int16_t)centre < 0x140) {
        int16_t x = (int16_t)centre, y = down(0x47);
        plot_pixel(x, y);
        plot_pixel(x, (int16_t)(y + 1));
        plot_pixel(x, (int16_t)(y + 3));
        plot_pixel(x, (int16_t)(y + 4));
        dash(0x9D, 0x48, 4);
    }
    native_game_image.current_colour = HUD_COLOUR;
    dash(0x8D, 0x5A, 5);
    dash(0xAD, 0x5A, 5);
    type = control_record_at((int32_t)native_game_image.view_record)->object_type;
    if (type != 0x10 && type != 0x11 && type != 0x12) return;
    for (i = 0; i < HUD_FRAME_LINES; i++) {
        native_game_image.hud_line_index = (uint16_t)(4 * i);
        frame_line(i);
    }
    native_game_image.hud_line_index = 4 * HUD_FRAME_LINES;
}

static void tick(int16_t x, int16_t y, int k) {
    plot_pixel(x, y);
    if (k == 1 || k == 3) plot_pixel(x, (int16_t)(y - 1));
}

static int draw_tick_row_batch(int16_t centre,int16_t y) {
    NativeChunky *chunky=native_chunky_current();
    const int origin=native_game_image.span_origin_y,middle=centre+origin;
    if(!chunky || !chunky->hud_plane_table || native_canvas_current() || origin<-320 || origin>320 ||
       native_game_image.redraw_state_word || centre<0x85 || centre>0xb9 || y<2 || y>=145)return 0;
    if(native_chunky_hud_hidden())return 1;
    uint16_t positions[16];unsigned count=0;
    const unsigned row=320u*(unsigned)y;
    if((unsigned)middle<320) {
        positions[count++]=(uint16_t)(row+middle);positions[count++]=(uint16_t)(row-320u+middle);
    }
    int x=middle;
    for(unsigned k=0;;++k) {
        x+=10;
        if(x<0 || x>319 || x>=0xb9+origin)break;
        positions[count++]=(uint16_t)(row+x);
        if(k==1 || k==3)positions[count++]=(uint16_t)(row-320u+x);
    }
    x=middle;
    for(unsigned k=0;;++k) {
        x-=10;
        if(x<0 || x>319 || x<=0x85+origin)break;
        positions[count++]=(uint16_t)(row+x);
        if(k==1 || k==3)positions[count++]=(uint16_t)(row-320u+x);
    }
    const uint8_t colour=(uint8_t)native_game_image.current_colour;
    if(native_chunky_hud_shape(positions,count,0,145u*320u,colour))return 1;
    return native_chunky_hud_pixels(positions,count,colour);
}

void draw_tick_row(int16_t y) {
    int16_t centre = native_game_image.hud_centre_x, x;
    int32_t middle = (int32_t)centre + native_game_image.span_origin_y;
    int k;

    if(draw_tick_row_batch(centre,y))return;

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
    uint8_t kind = control_record_at((int32_t)native_game_image.view_record)->weapon_state & 0xF0;
    int16_t sx = native_game_image.seeker_mark.x, sy = native_game_image.seeker_mark.y;
    int fast = (native_game_image.warning_causes & 0x4000) != 0;

#ifndef FA18_AMIGA
    if(presented_seeker && kind && tx>0) {
        native_game_image.seeker_mark.x = presented_seeker[0];native_game_image.seeker_mark.y = presented_seeker[1];
        return;
    }
#endif
    if (!kind || tx <= 0) {
        if(sx>0) native_simulation_time_reset(((uint8_t *)&native_game_image.seeker_mark),4);
        native_game_image.seeker_mark.x = 0xFFFF;
        native_game_image.seeker_mark.y = (uint16_t)sx; /* the old x, as the original stores it */
    } else if (sx <= 0) {
        native_simulation_time_reset(((uint8_t *)&native_game_image.seeker_mark),4);
        native_game_image.seeker_mark.x = 0x9F;
        native_game_image.seeker_mark.y = 0x5B;
    } else {
        /* C342D0 makes four capped pixel steps per original update.
         * Retain its nonlinear seek and signed rounding, but integrate those
         * increments over the selected fine timestep (including subpixels). */
        native_game_image.seeker_mark.x = native_simulation_word(((uint8_t *)&native_game_image.seeker_mark),(uint16_t)sx,(uint16_t)seek(sx, tx, fast));
        native_game_image.seeker_mark.y = native_simulation_word(((uint8_t *)&native_game_image.seeker_mark.y),(uint16_t)sy,(uint16_t)seek(sy, ty, fast));
    }
}

static int16_t clamp_column(int32_t x) {
    if (x < 0) return 0;
    return (int16_t)x > 0x13F ? 0x13F : (int16_t)x;
}

/* One side of the box around (x, y), clipped to the HUD frame's inside; a
 * side lying wholly outside it is skipped. */
static void box_side(int i, int16_t x, int16_t y) {
    /* Each side is four words; consecutive sides overlap by one pair. */
    LineSegment *c_ref = (LineSegment *)&native_game_image.box_corners[i];
    int16_t dx0 = c_ref->x0, dy0 = c_ref->y0, origin = native_game_image.span_origin_y;
    int16_t x0 = clamp_column((int32_t)x + dx0), x1 = clamp_column((int32_t)x + c_ref->x1);
    int16_t y0 = down((int16_t)(y + dy0)), y1 = down((int16_t)(y + c_ref->y1));
    int16_t left = (int16_t)(native_game_image.hud_frame_points[0][0] + 1 + origin);
    int32_t right = (int32_t)(int16_t)(native_game_image.hud_frame_points[4][0] - 1) + origin;
    int16_t top = down(native_game_image.hud_frame_points[1][1]), bottom = down(native_game_image.hud_frame_points[0][1]);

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

#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__)
/* The ordinary target square has two 16-dot vertical sides and two
 * 19-dot horizontal sides. Keep the blitter's y+1 horizontal rule and
 * the original duplicate corner dots. A clipped/sliding square uses the
 * ordinary side owner. */
static int draw_fresh_target_box(void) {
    static const int16_t corners[]={-9,8,-9,-8,9,-8,9,8,-9,8};
    static const uint16_t positions[]={
        0, 320, 640, 960, 1280, 1600, 1920, 2240, 2560, 2880,
        3200, 3520, 3840, 4160, 4480, 4800, 0, 1, 2, 3,
        4, 5, 6, 7, 8, 9, 10, 11, 12, 13,
        14, 15, 16, 17, 18, 18, 338, 658, 978, 1298,
        1618, 1938, 2258, 2578, 2898, 3218, 3538, 3858, 4178, 4498,
        4818, 5138, 5137, 5136, 5135, 5134, 5133, 5132, 5131, 5130,
        5129, 5128, 5127, 5126, 5125, 5124, 5123, 5122, 5121, 5120,
    };
    if(native_canvas_current() || native_game_image.redraw_state_word ||
       native_game_image.line_style!=0x000fffffu ||
       memcmp(native_game_image.box_corners,corners,sizeof corners))return 0;
    const int16_t tx=native_game_image.target_mark.x,ty=native_game_image.target_mark.y;
    int16_t x=tx,y=ty;
    if(player_record()->pitch_rate) {
        const OffsetPair *jitter=&native_game_image.jitter_steps[(((uint16_t)player_record()->position[0])&0x1c)>>2];
        x=(int16_t)(x+jitter->x);y=(int16_t)(y+jitter->y);
    }
    x=across(x);y=down(y);
    const int origin=native_game_image.span_origin_y;
    const int frame_left=native_game_image.hud_frame_points[0][0];
    const int frame_right=native_game_image.hud_frame_points[4][0];
    const int left=frame_left+1+origin,right=frame_right-1+origin;
    const int top=native_game_image.hud_frame_points[1][1],bottom=native_game_image.hud_frame_points[0][1];
    if(origin<-320 || origin>320 || (unsigned)frame_left>=320 || (unsigned)frame_right>=320 ||
       top<0 || bottom>=145 || top>bottom)return 0;
    if(x<9 || x>310 || y<8 || y+9>=145 || x-9<left || x+9>right ||
       y-8<top || y+8>bottom || y+9>(int16_t)native_game_image.line_last_row)return 0;
    const unsigned base=320u*(unsigned)(y-7)+(unsigned)(x-9);
    if(!native_chunky_hud_hidden() && !native_chunky_hud_shape(positions,
        sizeof positions/sizeof positions[0],base,16u*320u+19u,HUD_COLOUR))return 0;
    for(unsigned side=0;side<4;++side) {
        if(!native_game_image.post_input_event)step_seeker(tx,ty);
        native_game_image.hud_line_index=(uint16_t)(4*(side+1));
    }
    native_game_image.poly_plane_bits=HUD_COLOUR;
    native_game_image.selection_marker=native_game_image.target_mark;
    native_game_image.target_mark.x=0xffff;
    return 1;
}
#endif

void draw_target_box(void) {
    int i;

    native_game_image.hud_line_index = 0;
    native_game_image.current_colour = HUD_COLOUR;
#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__)
    if(draw_fresh_target_box())return;
#endif
    for (i = 0; i < 4; i++) {
        int16_t x = native_game_image.target_mark.x, y = native_game_image.target_mark.y;
        if (!native_game_image.post_input_event) step_seeker(x, y);
        if (player_record()->pitch_rate) {
            OffsetPair *step = &native_game_image.jitter_steps[(((uint16_t)player_record()->position[0]) & 0x1C) >> 2];
            x = (int16_t)(x + step->x);
            y = (int16_t)(y + step->y);
        }
        x = across(x);
        y = down(y);
        if (x <= 0 || y <= 0) return;
        box_side(i, x, y);
        native_game_image.hud_line_index = (uint16_t)(4 * (i + 1));
    }
    native_game_image.selection_marker = native_game_image.target_mark;
    native_game_image.target_mark.x = 0xFFFF;
}

#define LOCKED   0x4000u /* WARNING_CAUSES: the seeker is on the target */
#define RELEASED 0x0200u /* WARNING_CAUSES: it has come off it */

static void set_bits(uint32_t *at, uint32_t bits, uint32_t clear) {
    (*at) = ((*at) & ~clear) | bits;
}

/* $C33DA4. */
static void drop_lock(void) {
    if (!(native_game_image.warning_causes & (LOCKED | RELEASED))) return;
    set_bits(((uint32_t *)((uint8_t *)&native_game_image.warning_causes)), 0, LOCKED | RELEASED);
    set_bits(((uint32_t *)((uint8_t *)&native_game_image.event_bits)), 8, 0);
}

static void lose_lock(void) {
    set_bits(((uint32_t *)((uint8_t *)&native_game_image.warning_causes)), RELEASED, LOCKED);
    set_bits(((uint32_t *)((uint8_t *)&native_game_image.event_bits)), 0x100, 0);
}

static int display_step_9(void) {
    return (((uint8_t)native_game_image.stream_skip) & 0x1F) == 9;
}

static int16_t distance(int16_t a, int16_t b) {
    int16_t d = (int16_t)(a - b);
    return (int32_t)a - b < 0 ? (int16_t)-d : d;
}

void update_missile_cue(void) {
    ControlRecord *record = control_record_at((int32_t)native_game_image.view_record);
    uint8_t kind = record->weapon_state & 0xF0;
    int16_t x = native_game_image.seeker_mark.x, y = native_game_image.seeker_mark.y, reach;
    int on_target = 0;

    if (native_game_image.selected_record < 0 || kind == 0x10 || x < 0) {
        drop_lock();
        return;
    }
    if (x <= 0x60 || x >= 0xDE || y <= 0x2E || y >= 0x86) {
        drop_lock();
        native_game_image.shoot_cue = 0;
    } else if (distance(native_game_image.selection_marker.x, x) > 5 || distance(native_game_image.selection_marker.y, y) > 5) {
        uint32_t causes = native_game_image.warning_causes;
        native_game_image.shoot_cue = 0;
        if ((causes & LOCKED) || !(causes & RELEASED) || display_step_9()) lose_lock();
    } else {
        on_target = 1;
        set_bits(((uint32_t *)((uint8_t *)&native_game_image.warning_causes)), LOCKED, RELEASED);
        if (kind == 0x30) reach = 0x2700;
        else if (kind == 0x20) reach = 0x1800;
        else return;
        if (record->range >= reach || native_game_image.selected_record < 0) {
            native_game_image.shoot_cue = 0;
            if (display_step_9()) lose_lock();
        } else if (native_game_image.range_rate < -0x2A3) {
            if (native_game_image.shoot_cue != 2) {
                set_bits(((uint32_t *)((uint8_t *)&native_game_image.event_bits)), 0x10, 0);
                native_game_image.shoot_cue = 2;
            }
        } else if (native_game_image.shoot_cue != 1 || display_step_9()) {
            set_bits(((uint32_t *)((uint8_t *)&native_game_image.event_bits)), 4, 0);
            native_game_image.shoot_cue = 1;
        }
    }
    native_game_image.current_colour = HUD_COLOUR;
    plot_symbol(x, y, (int16_t)on_target);
    if (native_game_image.shoot_cue) draw_shoot_cue();
}
