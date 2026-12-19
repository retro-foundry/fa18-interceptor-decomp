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
#ifdef FA18_AMIGA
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
    if((uint32_t)change<(uint32_t)divisor) {
        rows->advance=0;rows->part=change;
    } else if(change<0 && change>=-divisor) {
        rows->advance=-1;rows->part=change+divisor;
    } else {
        rows->advance=change/divisor;
        rows->part=change-rows->advance*divisor;
        if(rows->part<0) {--rows->advance;rows->part+=divisor;}
    }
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
#endif
#if defined(FA18_AMIGA) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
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
#ifdef FA18_AMIGA
/* A finite water packet can end a sample or two short of the analytic
 * horizon. Extend a continuous sea surface across that narrow grass
 * fringe, without modifying other coastline spans or model pixels. */
static inline void repair_sea_fringe(uint8_t *material,uint8_t *display,
    int stride,unsigned available) {
    if(available<4 || material[0]!=4 || material[-stride]!=5)return;
    unsigned gap=1;
    if(material[stride]==4) {
        if(available<5)return;
        gap=2;
    }
    const uint8_t *sea=material+(int)gap*stride;
    if(sea[0]!=6 || sea[stride]!=6 || sea[2*stride]!=6)return;
    material[0]=6;if(display)display[0]=6;
    if(gap==2) {material[stride]=6;if(display)display[stride]=6;}
}
/* Inspect a run with the same first ground row. Four contiguous columns
 * can be rejected at once when none has a clear water bit in the grass
 * sample and a set water bit in the third sample below it. */
static inline void repair_sea_run(uint8_t *material,uint8_t *display,
    unsigned count,int stride,unsigned available) {
    if(available<4)return;
    while(count && ((uintptr_t)material&3u)) {
        repair_sea_fringe(material++,display,stride,available);
        if(display)++display;
        --count;
    }
    while(count>=4) {
        uint32_t grass,sea;
        memcpy(&grass,material,4);
        memcpy(&sea,material+3*stride,4);
        if((~grass&sea)&UINT32_C(0x02020202)) {
            for(unsigned i=0;i<4;++i)
                repair_sea_fringe(material+i,display?display+i:NULL,stride,available);
        }
        material+=4;if(display)display+=4;count-=4;
    }
    while(count--) {
        repair_sea_fringe(material++,display,stride,available);
        if(display)++display;
    }
}
static void repair_horizon_band(uint8_t *material,uint8_t *display,unsigned height,
    int32_t across,int32_t vertical,int32_t origin) {
    const unsigned abs_x=(unsigned)(across<0?-across:across);
    const unsigned abs_y=(unsigned)(vertical<0?-vertical:vertical);
    if(!(abs_x|abs_y))return;
    const int32_t right=origin-319*across,bottom=origin-(int32_t)(height-1)*vertical;
    const int sky=origin>0;
    if((right>0)==sky && (bottom>0)==sky && (right-(int32_t)(height-1)*vertical>0)==sky)return;
    /* Walk along the dominant horizon normal. The same integer boundary
     * recurrence as the terrain background identifies the first ground
     * sample, including the source's height-zero boundary. */
    const int columns=abs_y>=abs_x;
    const int32_t normal=columns?vertical:across;
    const int32_t tangent=columns?-across:-vertical;
    const unsigned extent=columns?height:320u,cross=columns?320u:height;
    const int direction=normal>0?1:-1;
    HorizonRows rows;
    horizon_rows_start(&rows,origin,normal,tangent);
    if(columns && abs_x<=abs_y/4u) {
        unsigned x=0;
        while(x<320) {
            const int border=rows.boundary;
            unsigned run=1;
            if(!rows.advance) {
                run=rows.part?(unsigned)((rows.denominator-1-rows.remainder)/rows.part)+1u:320u;
            } else if(rows.advance==-1) {
                run=(unsigned)(rows.remainder/(rows.denominator-rows.part))+1u;
            }
            if(run>320-x)run=320-x;
            if(border>0 && (unsigned)border<height) {
                const unsigned ground=direction>0?(unsigned)border:(unsigned)border-1u;
                const unsigned available=direction>0?height-ground:ground+1u;
                const unsigned at=x+ground*320u;
                repair_sea_run(material+at,display?display+at:NULL,run,direction*320,available);
            }
            /* All but the final step keep the same boundary. */
            if(run>1) {
                if(rows.advance==-1)rows.remainder-=(int32_t)(run-1)*(rows.denominator-rows.part);
                else rows.remainder+=(int32_t)(run-1)*rows.part;
            }
            horizon_rows_next(&rows);
            x+=run;
        }
    } else if(columns) {
        /* Steep horizons rarely repeat the ground row. Advance the linear
         * pixel address with the quotient/remainder instead of dividing
         * for hundreds of one- and two-column spans. */
        int32_t offset=(rows.boundary-(direction<0))*320;
        const int32_t step=1+rows.advance*320;
        for(unsigned x=0;x<320;++x) {
            const int border=rows.boundary;
            if(border>0 && (unsigned)border<height) {
                const unsigned ground=(unsigned)(border-(direction<0));
                const unsigned available=direction>0?height-ground:ground+1u;
                repair_sea_fringe(material+offset,display?display+offset:NULL,direction*320,available);
            }
            offset+=step;
            rows.boundary+=rows.advance;rows.remainder+=rows.part;
            if(rows.remainder>=rows.denominator) {
                rows.remainder-=rows.denominator;++rows.boundary;offset+=320;
            }
        }
    } else {
        for(unsigned y=0;y<cross;++y) {
            const int border=rows.boundary;
            if(border>0 && (unsigned)border<extent) {
                const unsigned ground=direction>0?(unsigned)border:(unsigned)border-1u;
                const unsigned available=direction>0?extent-ground:ground+1u;
                repair_sea_fringe(material+ground,display?display+ground:NULL,direction,available);
            }
            material+=320;if(display)display+=320;
            horizon_rows_next(&rows);
        }
    }
}
void native_terrain_repair_horizon(NativeWidescreen *w,int display_ready) {
    const unsigned height=native_canvas_height(w);
    if(w->width!=320 || !height || height>200 || w->raster_suppressed ||
       w->atmosphere.active || native_game_image.condition_met_a)return;
    uint8_t *material=native_canvas_materials(w);
    uint8_t *display=display_ready?native_canvas_pixels(w):NULL;
    repair_horizon_band(material,display==material?NULL:display,height,
        w->horizon_across,w->horizon_vertical,w->horizon_origin);
}
#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__)
int native_terrain_horizon_repair_check(void) {
    const unsigned height=145,bytes=320*height;
    uint8_t *material=malloc(bytes),*display=malloc(bytes),*expected=malloc(bytes);
    if(!material || !display || !expected) {free(material);free(display);free(expected);return 0;}
    const int32_t planes[][3]={{0,4,240},{2,4,560},{4,2,760},{-4,-2,-760},
        {4,-2,520},{0,-4,-240},{1,23,1040},{-1,23,1040},{23,23,4000},
        {-23,-23,-4000},{1,-23,-1040},{-1,-23,-1040},{0,4,-20},{0,4,800}};
    int good=1;
    for(unsigned trial=0;trial<sizeof planes/sizeof planes[0] && good;++trial) {
        const int32_t across=planes[trial][0],vertical=planes[trial][1],origin=planes[trial][2];
        for(unsigned y=0;y<height;++y)for(unsigned x=0;x<320;++x)
            material[y*320+x]=origin-across*(int32_t)x-vertical*(int32_t)y>0?5:4;
        const int columns=abs(vertical)>=abs(across);
        const unsigned cross=columns?320u:height,extent=columns?height:320u;
        const unsigned lane=columns?320u:1u,step=columns?1u:320u;
        const int direction=(columns?vertical:across)>0?1:-1;
        memcpy(expected,material,bytes);
        for(unsigned i=0;i<cross;++i) {
            unsigned border=0;
            const uint8_t first=material[i*step];
            while(border<extent && material[i*step+border*lane]==first)++border;
            if(!border || border>=extent)continue;
            const unsigned ground=direction>0?border:border-1u;
            const unsigned available=direction>0?extent-ground:ground+1u;
            const unsigned gap=i%5u,sea=i%7u==0?2u:5u;
            if(available<gap+sea)continue;
            const int at=(int)(i*step+ground*lane),stride=direction*(int)lane;
            for(unsigned k=gap;k<gap+sea;++k)
                expected[at+(int)k*stride]=material[at+(int)k*stride]=6;
            const int covered_sky=i%11u==0,interrupted=i%13u==0;
            if(covered_sky)expected[at-stride]=material[at-stride]=7;
            if(interrupted && sea>=3) {
                const int hole=at+(int)(gap+1)*stride;
                expected[hole]=material[hole]=4;
            }
            if(gap<=2 && sea>=3 && !covered_sky && !interrupted)
                for(unsigned k=0;k<gap;++k)expected[at+(int)k*stride]=6;
        }
        memcpy(display,material,bytes);
        repair_horizon_band(material,display,height,across,vertical,origin);
        good=!memcmp(material,expected,bytes) && !memcmp(display,expected,bytes);
    }
    free(expected);free(display);free(material);return good;
}
#endif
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
#ifdef FA18_AMIGA
    w->horizon_across=n[0]*90;
    w->horizon_vertical=n[1]*160;
    w->horizon_origin=w->horizon_across*cx+w->horizon_vertical*cy+n[2]*160*90;
#endif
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
