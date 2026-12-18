#include "render/terrain.h"
#include "render/material_phase.h"
/* Large background clears retain the measured CPU bulk-fill path. The
 * inline GCC kernel in canvas_span.h is tuned for polygon scanline spans. */
#define FA18_CANVAS_BULK_FILL 1
#include "render/canvas_span.h"
#include "render/extended.h"
#include "game/globals.h"
#include "platform/cooperative.h"
#include "math/view_matrix32.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"

/* The original per-pixel half-plane test is monotone along a row. Locate its
 * single boundary with exact integer comparisons, including height == 0 on
 * the ground side. Avoid software 64-bit arithmetic for every background pixel. */
static unsigned horizon_boundary(NativeAtmosphereValue height,NativeAtmosphereValue step,unsigned width) {
    const int sky=height>0;
    /* The span coordinates are unsigned. Convert before multiplying: on the
     * Amiga, an unsigned product would also convert negative heights before
     * the >0 test, making almost every ground sample look like sky. */
    if(!width || (height-step*(NativeAtmosphereValue)(width-1)>0)==sky) return width;
    unsigned first=1,last=width-1;
    while(first<last) {
        const unsigned middle=first+(last-first)/2;
        if((height-step*(NativeAtmosphereValue)middle>0)==sky) first=middle+1;
        else last=middle;
    }
    return first;
}

static void background_span(uint8_t *pixels,unsigned count,unsigned colour) {
    if(native_material_owner && native_material_background(pixels,count,colour))return;
    native_canvas_fill_span(pixels,count,native_canvas_byte_lanes(colour));
}
#if defined(FA18_AMIGA) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
typedef struct {
    int32_t boundary,advance,denominator,remainder,part;
} HorizonRows;
/* The sample at height zero belongs to the ground. For decreasing height
 * the first ground pixel is floor((height-1)/step)+1, and for increasing
 * height the first sky pixel is floor(-height/-step)+1. Carry the exact
 * floor quotient and nonnegative remainder down successive rows. */
static void horizon_rows_start(HorizonRows *rows,int32_t height,int32_t across,int32_t down) {
    const int32_t numerator=across>0?height-1:-height;
    const int32_t change=across>0?down:-down;
    const int32_t divisor=across>0?across:-across;
    rows->denominator=divisor;
    rows->boundary=numerator/divisor;
    rows->remainder=numerator-rows->boundary*divisor;
    if(rows->remainder<0) {--rows->boundary;rows->remainder+=divisor;}
    ++rows->boundary;
    rows->advance=change/divisor;
    rows->part=change-rows->advance*divisor;
    if(rows->part<0) {--rows->advance;rows->part+=divisor;}
}
static inline unsigned horizon_rows_boundary(const HorizonRows *rows) {
    return rows->boundary<=0?0:rows->boundary>=320?320:(unsigned)rows->boundary;
}
static inline void horizon_rows_next(HorizonRows *rows) {
    rows->boundary+=rows->advance;
    rows->remainder+=rows->part;
    if(rows->remainder>=rows->denominator) {
        rows->remainder-=rows->denominator;++rows->boundary;
    }
}
static void compact_background(NativeWidescreen *w,const NativeAtmosphereValue n[3],unsigned ground) {
    const int32_t across=n[0]*90,down=-n[1]*160;
    HorizonRows rows;
    horizon_rows_start(&rows,across*159+n[1]*160*89+n[2]*160*90,across,down);
    const unsigned left=across>0?5:ground,right=across>0?ground:5;
    const unsigned height=native_canvas_height(w);
    uint8_t *base=native_canvas_materials(w);
    for(unsigned y=0;y<height;) {
        native_cooperative_poll();
        unsigned stop=y+16;
        if(stop>height)stop=height;
        do {
            unsigned border=horizon_rows_boundary(&rows);
            if(border && border<320) {
                background_span(base+320*y,border,left);
                background_span(base+320*y+border,320-border,right);
                ++y;horizon_rows_next(&rows);
            } else {
                const unsigned first=y,colour=border?left:right;
                do {++y;horizon_rows_next(&rows);}
                while(y<stop && horizon_rows_boundary(&rows)==border);
                background_span(base+320*first,320*(y-first),colour);
            }
        } while(y<stop);
    }
}
#endif
void native_terrain_background(NativeWidescreen *w) {
    if(w->raster_suppressed) {w->atmosphere.active=0;return;}
    NativeAtmosphereValue m[9],n[3];
    for(unsigned i=0;i<9;++i) m[i]=native_game_image.view_angle_matrix.m[i/3][i%3];
#ifdef FA18_AMIGA
    int16_t small[9];for(unsigned i=0;i<9;++i) small[i]=(int16_t)m[i];
    native_view_normal32(small,n);
#else
    /* Inverse matrix's world-up row, as in display_records.c. */
    n[0]=m[5]*m[6]-m[3]*m[8];
    n[1]=m[0]*m[8]-m[2]*m[6];
    n[2]=m[2]*m[3]-m[0]*m[5];
    const int64_t determinant=m[0]*(m[4]*m[8]-m[5]*m[7])-
        m[1]*(m[3]*m[8]-m[5]*m[6])+m[2]*(m[3]*m[7]-m[4]*m[6]);
    if(determinant<0) for(unsigned i=0;i<3;++i) n[i]=-n[i];
#endif
    const int cx=(int)(w->width-320)/2+159,cy=NATIVE_VERTICAL_EXTRA+89;
    const uint8_t ground=native_game_image.condition_met_a?6:4;
    int16_t matrix[9];for(unsigned i=0;i<9;++i) matrix[i]=(int16_t)m[i];
    /* The map's context camera points straight down. Presentation rebuilds
     * ORIGIN_GATE_MODE, so use the retained view angle for both live and
     * presented maps; their land/sea colours do not take distance haze. */
    const int overhead=native_game_image.context_select && native_game_image.view_pan==0x1c20u;
    w->atmosphere.active=0;
    if(!overhead && native_atmosphere_view(&w->atmosphere,w->width,native_canvas_height(w),w->width,cx,cy,
        matrix,native_game_image.projection_origin.l[1],w->palette))
        native_atmosphere_sky(&w->atmosphere,native_canvas_pixels(w),w->ground_fog,0);
#if defined(FA18_AMIGA) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    if(native_material_owner==w && !w->atmosphere.active && cx==159 && cy==89 && n[0] &&
       n[0]>=-16384 && n[0]<=16384 && n[1]>=-16384 && n[1]<=16384 && n[2]>=-16384 && n[2]<=16384) {
        compact_background(w,n,ground);return;
    }
#endif
    for(unsigned y=0;y<native_canvas_height(w);++y) {
        if(!(y&15u)) native_cooperative_poll();
        const NativeAtmosphereValue height=n[0]*90*cx+n[1]*160*(cy-(int)y)+n[2]*160*90;
#if defined(FA18_AMIGA) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
        /* Normal components are bounded by 16384. At the compact centre,
         * all four corner heights fit int32_t, so their signs bound the
         * complete affine rectangle. Stop at the next original audio poll. */
        if(!w->atmosphere.active && w->width==320 && cx==159 && cy==89) {
            const unsigned image_height=native_canvas_height(w);
            if(image_height<=200 && y<image_height) {
                unsigned rows=16-(y&15u);
                if(rows>image_height-y)rows=image_height-y;
                uint8_t *base=native_canvas_materials(w);
                const uintptr_t output=(uintptr_t)base,owner=(uintptr_t)w;
                const int independent=base==w->terrain || base==w->indices || (output>=owner?
                    output-owner>=sizeof *w:owner-output>=320u*image_height);
                if(independent && rows>1) {
                    const NativeAtmosphereValue bottom=n[0]*90*cx+
                        n[1]*160*(cy-(int)(y+rows-1))+n[2]*160*90;
                    const NativeAtmosphereValue across=n[0]*90*319;
                    const int sky=height>0;
                    if((height-across>0)==sky && (bottom>0)==sky && (bottom-across>0)==sky) {
                        background_span(base+320*y,320*rows,sky?5:ground);
                        y+=rows-1;continue;
                    }
                }
            }
        }
#endif
        const unsigned boundary=horizon_boundary(height,n[0]*90,w->width);
        const unsigned ground_first=height>0?boundary:0;
        const unsigned ground_last=height>0?w->width:boundary;
        uint8_t *materials=native_canvas_materials(w)+y*w->width;
        if(boundary) background_span(materials,boundary,height>0?5:ground);
        if(boundary<w->width) background_span(materials+boundary,w->width-boundary,height>0?ground:5);
        if(w->atmosphere.active) for(unsigned x=ground_first;x<ground_last;++x) {
            const unsigned at=y*w->width+x;
            if(native_atmosphere_visible(&w->atmosphere,x,y))
                native_canvas_pixels(w)[at]=native_atmosphere_ground_colour(ground,w->ground_fog[at]);
        }
    }
}
void native_terrain_polygon(NativeWidescreen *w) {
    const int previous=w->atmosphere.ground_mode;
    w->atmosphere.ground_mode=1;
    native_canvas_terrain_input(w,native_canvas_materials(w));
    w->atmosphere.ground_mode=previous;
}
void native_terrain_seed_tile(const NativeWidescreen *w,int x,int y) {
    const uint8_t *materials=w->target_materials?w->target_materials:w->terrain;
    const int left=(int)(w->width-320)/2+x,top=NATIVE_VERTICAL_EXTRA+y;
    uint8_t *planes[4];
    const PlaneTable *const table=((PlaneTable *)native_game_image.page_plane_table);
    for(unsigned p=0;p<4;++p) {
        planes[p]=native_storage_range(native_address((uint32_t)(uintptr_t)table->plane[p]),40*200);
        memset(planes[p],0,40*180);
    }
    for(int row=0;row<180;++row) {
        const int sy=top+row;
        if(sy<0 || sy>=NATIVE_WIDE_HEIGHT) continue;
        for(int byte=0;byte<40;++byte) {
            uint32_t bits=0;
            const int sx=left+byte*8;
            const int first=sx<0?-sx:0,last=sx+8>(int)w->width?(int)w->width-sx:8;
            for(int bit=first;bit<last;++bit) {
                const unsigned colour=materials[sy*w->width+sx+bit];
                /* Four byte lanes, in original plane-table order. */
                const uint32_t lanes=((colour&8u)<<28)|((colour&4u)<<21)|
                    ((colour&2u)<<14)|((colour&1u)<<7);
                bits|=lanes>>bit;
            }
            planes[0][row*40+byte]=(uint8_t)(bits>>24);
            planes[1][row*40+byte]=(uint8_t)(bits>>16);
            planes[2][row*40+byte]=(uint8_t)(bits>>8);
            planes[3][row*40+byte]=(uint8_t)bits;
        }
    }
}

#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
/* The scene's background precedes every map pass; its covered material rows
 * remain four-bit throughout mapping. General canvas callers keep their API. */
void native_terrain_polygon_prepared(NativeWidescreen *w) {
    /* UPDATE_MAP ignores the host terrain raster's coverage return. On a
     * discarded world the source polygon owner still runs independently;
     * no later scene operation reads this terrain's private edge scratch.
     * Preserve the host polygon count and service audio between packets. */
    if(w->raster_suppressed && native_cooperative_nonrendering()) {
        const unsigned count=native_game_image.clip_input.count;
        const unsigned shift=native_game_image.clip_input.shift&63u;
        if(count>NATIVE_CANVAS_VERTICES)abort();
        if(count>=3 && shift<16) {
            const Point3 *points=native_game_image.clip_input.vertex;
            unsigned clipped=0;
            int previous=(int16_t)((uint32_t)(int32_t)points[count-1].z<<shift)>0;
            for(unsigned i=0;i<count;++i) {
                const int current=(int16_t)((uint32_t)(int32_t)points[i].z<<shift)>0;
                clipped+=(unsigned)current+(unsigned)(current!=previous);
                previous=current;
            }
            if(clipped>=3)++w->polygons;
        }
        native_cooperative_poll();
        return;
    }
    const int previous=w->atmosphere.ground_mode;
    w->atmosphere.ground_mode=1;
    native_canvas_terrain_input_prepared(w,native_canvas_materials(w));
    w->atmosphere.ground_mode=previous;
}
#endif
