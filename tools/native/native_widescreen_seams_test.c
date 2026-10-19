#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/frontend.h"
#include "game/globals.h"
#include "game/clock.h"
#include "render/presentation.h"
#include "render/extended.h"
#include "render/terrain.h"
#include "render/model.h"
#include "render/draw_stream.h"
#include "render/polygon_clip.h"
#include "render/render_line.h"
#include "render/plot.h"
#include "platform/runtime_memory.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

static void synthetic(NativeWidescreen *w) {
    w->width=500;
    for(unsigned i=0;i<9;++i) wr_s16(GAME_ADDR(Matrix3, VIEW_ANGLE_MATRIX, m00) + 2*i, i%4==0?256:0);
    native_game_image.page.c4.vars.condition_met_a = 0;
    native_terrain_background(w);
    for(unsigned y=0;y<256;++y) for(unsigned x=0;x<500;++x)
        assert(w->terrain[y*500+x]==(y<145?5:4));
    /* A water packet approaches the horizon from below at y=145.09.
     * Rounding that edge to row 145 before the source's exclusive-top fill
     * left a grass strip. Pixel-centre coverage includes that first sea row;
     * moving the edge below its centre must still leave the row uncovered. */
    static const int16_t water[4][3]={{-3000,-1,1000},{3000,-1,1000},
        {3000,-1000,100},{-3000,-1000,100}};
    GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.shift = 0;GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.count = 4;
    for(unsigned i=0;i<4;++i) for(unsigned k=0;k<3;++k)
        wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.shift) + 4 + 6*i + 2*k, water[i][k]);
    native_game_image.page.c4.vars.u56E6.s56E6.u56E6.s56E6.line_planes = 15;native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour = -1;
    native_game_image.page.c4.vars.u56EA.s56EA.u56EA.poly_complement_word = 0;native_game_image.page.c4.vars.u56EA.s56EA.poly_mask_blit = 0;native_game_image.page.c4.vars.u5954.current_colour = 6;
    native_terrain_polygon(w);
    for(unsigned x=0;x<500;++x) assert(w->terrain[145*500+x]==6);
    native_terrain_background(w);
    wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.count) + 4, -10);wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.shift) + 12, -10);
    native_terrain_polygon(w);
    for(unsigned x=0;x<500;++x) {
        assert(w->terrain[145*500+x]==4);
        assert(w->terrain[146*500+x]==6);
    }
    /* A source polygon spanning both former horizontal joins and both
     * vertical joins. Projection extends beyond the host viewport. */
    static const int16_t quad[4][3]={{-400,-400,100},{400,-400,100},
        {400,400,100},{-400,400,100}};
    GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.shift = 0;GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.count = 4;
    for(unsigned i=0;i<4;++i) for(unsigned k=0;k<3;++k)
        wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.shift) + 4 + 6*i + 2*k, quad[i][k]);
    native_game_image.page.c4.vars.u56E6.s56E6.u56E6.s56E6.line_planes = 15;native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour = -1;
    native_game_image.page.c4.vars.u56EA.s56EA.u56EA.poly_complement_word = 0;native_game_image.page.c4.vars.u56EA.s56EA.poly_mask_blit = 0;native_game_image.page.c4.vars.u5954.current_colour = 6;
    native_terrain_polygon(w);
    for(unsigned i=0;i<500*256;++i) assert(w->terrain[i]==6);
    native_game_image.page.c4.vars.u56EA.s56EA.u56EA.poly_complement_word = 1;native_terrain_polygon(w);
    for(unsigned i=0;i<500*256;++i) assert(w->terrain[i]==9);
    native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour = 2;native_game_image.page.c4.vars.u56EA.s56EA.u56EA.poly_complement_word = 4;native_game_image.page.c4.vars.u56E6.s56E6.u56E6.s56E6.line_planes = 7;
    native_terrain_polygon(w);
    for(unsigned i=0;i<500*256;++i) assert(w->terrain[i]==14);
    /* A banked horizon must pass through the same image plane at all widths. */
    for(unsigned i=0;i<9;++i) wr_s16(GAME_ADDR(Matrix3, VIEW_ANGLE_MATRIX, m00) + 2*i, 0);
    GAME_REF(Matrix3, VIEW_ANGLE_MATRIX)->m01 = 256;GAME_REF(Matrix3, VIEW_ANGLE_MATRIX)->m10 = -256;
    GAME_REF(Matrix3, VIEW_ANGLE_MATRIX)->m22 = 256;
    native_terrain_background(w);
    for(unsigned y=0;y<256;++y) for(unsigned x=0;x<500;++x)
        assert(w->terrain[y*500+x]==(x<249?5:4));
    /* Near-plane crossings must stay within startup-reserved storage. */
    memset(w->pixels,0xcc,sizeof w->pixels);
    native_game_image.page.c4.vars.u56EA.s56EA.u56EA.poly_complement_word = 0;native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour = -1;native_game_image.page.c4.vars.u56E6.s56E6.u56E6.s56E6.line_planes = 15;
    wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.shift) + 8, -1);wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.count) + 12, 1);
    native_terrain_polygon(w);
    for(unsigned i=0;i<sizeof w->pixels/sizeof *w->pixels;++i) assert(w->pixels[i]==0xccccccccu);
    for(unsigned i=0;i<500*256;++i) assert(w->terrain[i]<16);
}
static void check_seed(NativeFrontend *g,NativeWidescreen *w) {
    const int left=(int)(w->width-320)/2;
    for(int y=-90;y<=90;y+=90) for(int x=-640;x<=640;x+=320) {
        native_storage_bind(&g->storage);
        native_terrain_seed_tile(w,x,y);
        g->displayed_page=native_game_image.page.c4.vars.draw_page;
        const NativePixelRegion region={0,0,320,180};
        native_display_read_region(g,&region);
        for(int row=0;row<180;++row) for(int col=0;col<320;++col) {
            const int sx=left+x+col,sy=56+y+row;
            const unsigned expected=sx<0 || sx>=(int)w->width || sy<0 || sy>=256?
                0:w->terrain[sy*w->width+sx];
            assert(g->indices[row*320+col]==expected);
        }
    }
}
static void model_primitives(NativeWidescreen *w) {
    w->width=500;
    memset(w->indices,0,500*256);
    GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.shift = 0;GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.count = 4;
    static const int16_t quad[4][3]={{-400,-400,100},{400,-400,100},{400,400,100},{-400,400,100}};
    for(unsigned i=0;i<4;++i) for(unsigned k=0;k<3;++k)
        wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.shift) + 4 + 6*i + 2*k, quad[i][k]);
    native_game_image.page.c4.vars.u56E6.s56E6.u56E6.s56E6.line_planes = 15;native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour = -1;native_game_image.page.c4.vars.u56EA.s56EA.u56EA.poly_complement_word = 0;
    native_game_image.page.c4.vars.u56EA.s56EA.poly_mask_blit = 0;native_game_image.page.c4.vars.u5954.current_colour = 6;native_game_image.page.c4.vars.line_last_row = 179;
    uint16_t carry=0;
    native_canvas_bind(w);
    /* A wire edge spans the visible image even though both of its endpoints
     * lie outside it. Near-depth rejection remains separate from coverage. */
    static const int16_t crossing_line[]={-400,0,100,400,0,100};
    native_game_image.page.c4.vars.u5954.current_colour = 7;native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour = -1;native_game_image.page.c4.vars.u56E6.s56E6.u56E6.s56E6.line_planes = 15;
    assert(native_canvas_segment(crossing_line,0));
    for(unsigned x=0;x<500;++x) assert(w->indices[146*500+x]==7);
    static const int16_t behind_line[]={-400,0,-100,400,0,-100};
    assert(!native_canvas_segment(behind_line,0));
    memset(w->indices,0,500*256);native_game_image.page.c4.vars.u5954.current_colour = 6;
    assert(clip_and_draw_polygon_retained(&carry));
    for(unsigned i=0;i<500*256;++i) assert(w->indices[i]==6);
    assert(native_canvas_current()==w);
    /* Original collapsed-face policy must also survive outside the centre. */
    static const int16_t collapsed[3][3][2]={
        {{-100,30},{500,30},{0,30}},
        {{-20,40},{-20,40},{-20,40}},
        {{-21,50},{-20,52},{-20,50}}};
    native_game_image.page.c4.vars.u56EA.s56EA.u56EA.s56EA.point_xor_planes = 0;native_game_image.page.c4.vars.uB390.sB390.poly_vertices_word = 3;
    for(unsigned face=0;face<3;++face) {
        memset(w->indices,0,500*256);
        for(unsigned i=0;i<3;++i) for(unsigned k=0;k<2;++k)
            wr_s16(GAME_ADDR(Vars_C4, Vars_C4_base, uB390.sB390.uB392.sB392.poly_vertices_02_word) + 4*i + 2*k, collapsed[face][i][k]);
        native_canvas_polygon();
        if(!face) for(unsigned x=0;x<500;++x) assert(w->indices[87*500+x]==6);
        else if(face==1) assert(w->indices[97*500+70]==6 && !w->indices[97*500+69]);
        else for(unsigned y=107;y<=108;++y)
            assert(w->indices[y*500+69]==6 && w->indices[y*500+70]==6);
    }
    native_canvas_bind(NULL);
    const gaddr original_word=plot_pixel(20,40);
    native_canvas_bind(w);
    assert(plot_pixel(20,40)==original_word);
    assert(plot_pixel(20,0)==PIXEL_MASKS);
    native_canvas_bind(NULL);
    /* C20656's unusual blitter-stride return must survive the host path. */
    static const int16_t points[]={20,15,100,-10,-25,100};
    for(unsigned i=0;i<6;++i) wr_s16(GAME_ADDR(SegmentPoints, SEGMENT_POINTS, u00.s00.x0) + 2*i, points[i]);
    const SegmentDrawResult original=draw_clipped_segment_result();
    for(unsigned i=0;i<6;++i) wr_s16(GAME_ADDR(SegmentPoints, SEGMENT_POINTS, u00.s00.x0) + 2*i, points[i]);
    native_canvas_bind(w);
    const SegmentDrawResult shown=draw_clipped_segment_result();
    assert(shown.drawn && shown.kind==original.kind && shown.y==original.y);
    assert(shown.line.kind==original.line.kind && shown.line.size==original.line.size &&
        shown.line.step_both==original.line.step_both && shown.line.x_delta==original.line.x_delta);
    for(unsigned i=0;i<6;++i) assert(rd_s16(GAME_ADDR(SegmentPoints, SEGMENT_POINTS, u00.s00.x0) + 2*i)==points[(i+3)%6]);
    /* A line crossing both old joins retains its phase over a wider canvas. */
    uint8_t line[500];
    native_game_image.page.c4.vars.u5954.current_colour = 13;memset(w->indices,0,500*256);
    assert(native_canvas_line(-350,0,650,150));
    memcpy(line,w->indices+145*500,500);
    w->width=1002;memset(w->indices,0,1002*256);
    assert(native_canvas_line(-350,0,650,150));
    assert(!memcmp(line,w->indices+145*1002+251,500));
    native_canvas_bind(NULL);
}

static void square_origins(NativeWidescreen *w) {
    /* C203D0/C20592 use one corner as an early viewport test. Place the
     * real square commands beyond each old edge but inside the expanded
     * image, then move them across that old boundary without losing faces. */
    static const unsigned widths[]={500,658,1002,1126};
    const gaddr colours=0x5400;
    unsigned checked=0;
    GAME_REF(Shape_l0_w4, colours)->l0 = 0x00070007;GAME_REF(Shape_l0_w4, colours)->w4 = 7;
    native_game_image.page.c4.vars.bound_shift = 0;native_game_image.page.c4.vars.bound_offset_x = 0;native_game_image.page.c4.vars.bound_offset_z = 0;
    GAME_REF(Point3, PROJECTION_WORDS)->u00.s00.x = 0;GAME_REF(Point3, PROJECTION_WORDS)->z = 0;native_game_image.page.c4.vars.attitude_latch = 0;
    native_game_image.page.c4.vars.u56E6.s56E6.u56E6.s56E6.line_planes = 15;native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour = -1;native_game_image.page.c4.vars.u56EA.s56EA.u56EA.poly_complement_word = 0;
    native_game_image.page.c4.vars.u56EA.s56EA.poly_mask_blit = 0;native_game_image.page.c4.vars.line_last_row = 179;
    for(unsigned wi=0;wi<4;++wi) for(unsigned edge=0;edge<4;++edge)
        for(int origin=95;origin<=125;origin+=5) for(unsigned split=0;split<2;++split) {
            w->width=widths[wi];
            int x=edge<2?(edge?origin:-origin):0;
            int y=edge>=2?(edge==3?origin:-origin):0;
            int dy=edge==3?-10:10;
            const int16_t points[5][3]={{x-10,y,100},{x,y,100},
                {x,y+dy,100},{x,y,110},{x-10,y+dy,110}};
            for(unsigned i=0;i<5;++i) for(unsigned k=0;k<3;++k)
                wr_s16(GAME_ADDR(Vars_C4, Vars_C4_base, u8390.display_vertex_base) + 6*i + 2*k, points[i][k]);
            memset(w->indices,0,(size_t)w->width*256);
            gaddr stream=colours;native_canvas_bind(w);
            const int result=split?draw_split_square(&stream):draw_square_faces(&stream);
            native_canvas_bind(NULL);
            assert(stream==colours+(split?4:6));
            if(result<=0) fprintf(stderr,"Square rejected: width=%u edge=%u origin=%d split=%u result=%d\n",w->width,edge,origin,split,result);
            assert(result>0);
            unsigned visible=0;
            for(unsigned at=0;at<w->width*256;++at) visible+=w->indices[at]==7;
            assert(visible>0);
            /* The source bitmap keeps its original early-out and consumes
             * the same operands, even after extended drawing used its clipper. */
            if(origin>100) {
                stream=colours;
                assert((split?draw_split_square(&stream):draw_square_faces(&stream))==-1);
                assert(stream==colours+(split?4:6));
            }
            ++checked;
        }
    for(unsigned wi=0;wi<4;++wi) for(unsigned split=0;split<2;++split)
        for(unsigned behind=0;behind<2;++behind) {
            w->width=widths[wi];
            const int16_t points[5][3]={{-10,0,100},{0,0,-1},{0,10,100},
                {0,0,110},{-10,10,110}};
            for(unsigned i=0;i<5;++i) for(unsigned k=0;k<3;++k)
                wr_s16(GAME_ADDR(Vars_C4, Vars_C4_base, u8390.display_vertex_base) + 6*i + 2*k, k==2 && behind?-100:points[i][k]);
            memset(w->indices,0,(size_t)w->width*256);
            gaddr stream=colours;native_canvas_bind(w);
            const int result=split?draw_split_square(&stream):draw_square_faces(&stream);
            native_canvas_bind(NULL);
            if(!behind) assert(result>0);
            else {
                assert(result==0);
                for(unsigned at=0;at<w->width*256;++at) assert(w->indices[at]==0);
            }
            ++checked;
        }
    /* The compact indexed canvas has no added area and keeps this same
     * source rejection, including when the canvas owner is bound. */
    w->width=320;w->raster_height=200;
    native_game_image.page.c4.vars.display_vertex_base_06 = 120;native_game_image.page.c4.vars.display_vertex_base_08 = 0;native_game_image.page.c4.vars.display_vertex_base_0a = 100;
    for(unsigned split=0;split<2;++split) {
        gaddr stream=colours;native_canvas_bind(w);
        assert((split?draw_split_square(&stream):draw_square_faces(&stream))==-1);
        native_canvas_bind(NULL);
        assert(stream==colours+(split?4:6));
    }
    w->raster_height=0;
    printf("Square structures: %u boundary/near-plane command/aspect cases retain visible faces; original bitmap and compact-canvas rejection unchanged\n",checked);
}
static unsigned visibility_cache(NativePresentation *p,NativeFrontend *game,
    NativeFrontend *saved,NativeWidescreen *w,uint8_t *image,uint64_t time) {
    w->width=500;
    assert(native_presentation_canvas(p,game,time,w)!=game);
    memcpy(image,w->indices,500*256);
    memcpy(saved,p->current,sizeof *saved);
    native_storage_bind(&p->current->storage);
    unsigned rejected=0;
    /* The original primary/alternate lists cache a draw rejection at +20
     * and defer its next attempt using the signed countdown at +18. */
    static const gaddr lists[]={0xc4e9aau,0xc4f03au},offsets[]={0xc459acu,0xc459aeu};
    for(unsigned list=0;list<2;++list) {
        gaddr record=lists[list]+(gaddr)(int32_t)((int16_t)GAME_REF(Shape_w0, offsets[list])->w0);
        for(;GAME_REF(Shape_w0_b12_w14, record)->w0!=0xffffu;record+=24) {
            if(GAME_REF(Shape_w0_b12_w14, record)->w14<0) {GAME_REF(Shape_w0_b12_w14, record)->b12 = 0x80;++rejected;}
        }
    }
    native_storage_bind(&game->storage);
    assert(native_presentation_canvas(p,game,time,w)!=game);
    unsigned different=0,sides=0;
    for(unsigned y=0;y<256;++y) for(unsigned x=0;x<500;++x) {
        const unsigned changed=image[y*500+x]!=w->indices[y*500+x];
        different+=changed;sides+=changed && (x<90 || x>=410);
    }
    memcpy(p->current,saved,sizeof *saved);
    native_storage_bind(&game->storage);
    if(different) fprintf(stderr,"Visibility cache changes the same pose: tick=%u rejected=%u pixels=%u side_pixels=%u\n",
        game->ticks,rejected,different,sides);
    assert(!different);
    return rejected;
}
static void view_keys(NativePresentation *p,NativeFrontend *game) {
    native_storage_bind(&p->work.storage);
    uint32_t x,z;
    if(native_game_image.page.c4.vars.context_select) {
        x=native_game_image.page.c4.vars.selector_origin&0x1fffffffu;
        z=native_game_image.page.c4.vars.selector_origin_third&0x1fffffffu;
    } else {
        const gaddr r=CONTROL_RECORDS+(gaddr)(int32_t)native_game_image.page.c4.vars.view_record;
        x=GAME_REF(Shape_l14_l1C, r)->l14;z=GAME_REF(Shape_l14_l1C, r)->l1C;
    }
    assert(native_game_image.page.c4.vars.grid_origin_x==(uint16_t)(x>>22));
    assert(native_game_image.page.c4.vars.grid_origin_z==(uint16_t)(z>>22));
    assert(((uint8_t)native_game_image.page.c4.vars.condition_byte_a)==(3u-((x>>22)&3u))+4u*(3u-((z>>22)&3u)));
    assert(native_game_image.page.c4.vars.selector_b==(3u-((x>>20)&3u))+4u*(3u-((z>>20)&3u)));
    native_storage_bind(&game->storage);
}
int main(int argc,char **argv) {
    assert(argc==3);
    NativeFrontend *g=calloc(1,sizeof *g),*before=calloc(1,sizeof *before),*seed=calloc(1,sizeof *seed);
    NativePresentation *p=calloc(1,sizeof *p);
    NativeWidescreen *w=calloc(1,sizeof *w);
    uint8_t *centre=calloc(1,320*256),*picture=calloc(1,500*256);
    assert(g && before && seed && p && w && centre && picture);
    native_presentation_init(p);
    char error[256];assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_extended_prepare(w);
    memcpy(before,g,sizeof *g);
    amiga_runtime_memory_lock(1);synthetic(w);model_primitives(w);square_origins(w);amiga_runtime_memory_lock(0);
    memcpy(g,before,sizeof *g);
    g->presentation=p;g->flight_cadence.enabled=1;native_clock_set_source(NULL,NULL);
    native_frontend_start_demo(g);
    unsigned samples=0,cockpit=0,external=0,cached=0;
    static const unsigned widths[]={500,658,1002,1126};
    amiga_runtime_memory_lock(1);
    for(unsigned tick=0;tick<4500;++tick) {
        native_frontend_tick(g);
        if(tick<400 || tick%50) continue;
        memcpy(before,g,sizeof *g);
        const NativeClockStats clock=native_clock_stats();
        const uint16_t retained=native_model_retained_result();
        const uint64_t time=p->current_us+(p->current_us-p->previous_us)/2;
        if(native_presentation_draw(p,g,time)==g) continue;
        for(unsigned i=0;i<sizeof widths/sizeof *widths;++i) {
            w->width=widths[i];
            assert(native_presentation_terrain(p,g,time,w)!=g);
            const unsigned left=(w->width-320)/2;
            for(unsigned y=0;y<256;++y) {
                if(!i) memcpy(centre+y*320,w->terrain+y*w->width+left,320);
                else assert(!memcmp(centre+y*320,w->terrain+y*w->width+left,320));
            }
            if(!i) {memcpy(seed,&p->work,sizeof *seed);check_seed(seed,w);}
            const NativeFrontend *image=native_presentation_draw(p,g,time);
            assert(image!=g);
            native_extended_draw(w,p,g,image,time,widths[i]);
            assert(w->world_passes==1 && w->tiles==0);
            assert(!native_canvas_current());
            view_keys(p,g);
            for(unsigned y=0;y<256;++y) {
                const unsigned shared=(w->width-500)/2;
                if(!i) memcpy(picture+y*500,w->indices+y*w->width+shared,500);
                else assert(!memcmp(picture+y*500,w->indices+y*w->width+shared,500));
            }
            ++samples;
        }
        cached+=visibility_cache(p,g,seed,w,picture,time);
        native_storage_bind(&g->storage);
        cockpit+=!native_game_image.page.c4.vars.context_select;external+=native_game_image.page.c4.vars.context_select!=0;
        assert(!memcmp(before,g,sizeof *g));
        const NativeClockStats after=native_clock_stats();
        assert(!memcmp(&clock,&after,sizeof clock));
        assert(retained==native_model_retained_result());
        assert(!amiga_runtime_memory_violations());
    }
    amiga_runtime_memory_lock(0);
    assert(samples>200 && cockpit>0 && external>0 && cached>0);
    printf("Canonical world: %u demo/aspect samples, %u cockpit and %u external poses; zero model tiles, complete shared image invariant, source segment return retained, live state/clock/audio unchanged, zero heap violations\n",
        samples,cockpit,external);
    printf("%u rejected placement caches rechecked: identical current-pose world pixels with original or expired countdowns\n",cached);
    native_frontend_close(g);free(picture);free(centre);free(w);free(p);free(seed);free(before);free(g);
    return 0;
}
