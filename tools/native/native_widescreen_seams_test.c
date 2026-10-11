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
#include "platform/runtime_memory.h"

static void synthetic(NativeWidescreen *w) {
    w->width=500;
    for(unsigned i=0;i<9;++i) wr_s16(VIEW_ANGLE_MATRIX+2*i,i%4==0?256:0);
    wr_u8(CONDITION_MET_A,0);
    native_terrain_background(w);
    for(unsigned y=0;y<256;++y) for(unsigned x=0;x<500;++x)
        assert(w->terrain[y*500+x]==(y<145?5:4));
    /* A source polygon spanning both former horizontal joins and both
     * vertical joins. Projection extends beyond the host viewport. */
    static const int16_t quad[4][3]={{-400,-400,100},{400,-400,100},
        {400,400,100},{-400,400,100}};
    wr_u16(CLIP_INPUT,0);wr_u16(CLIP_INPUT+2,4);
    for(unsigned i=0;i<4;++i) for(unsigned k=0;k<3;++k)
        wr_s16(CLIP_INPUT+4+6*i+2*k,quad[i][k]);
    wr_u8(LINE_PLANES,15);wr_s16(LINE_COLOUR,-1);
    wr_u16(POLY_COMPLEMENT,0);wr_u16(POLY_MASK_BLIT,0);wr_u16(CURRENT_COLOUR,6);
    native_terrain_polygon(w);
    for(unsigned i=0;i<500*256;++i) assert(w->terrain[i]==6);
    wr_u16(POLY_COMPLEMENT,1);native_terrain_polygon(w);
    for(unsigned i=0;i<500*256;++i) assert(w->terrain[i]==9);
    wr_s16(LINE_COLOUR,2);wr_u16(POLY_COMPLEMENT,4);wr_u8(LINE_PLANES,7);
    native_terrain_polygon(w);
    for(unsigned i=0;i<500*256;++i) assert(w->terrain[i]==14);
    /* A banked horizon must pass through the same image plane at all widths. */
    for(unsigned i=0;i<9;++i) wr_s16(VIEW_ANGLE_MATRIX+2*i,0);
    wr_s16(VIEW_ANGLE_MATRIX+2,256);wr_s16(VIEW_ANGLE_MATRIX+6,-256);
    wr_s16(VIEW_ANGLE_MATRIX+16,256);
    native_terrain_background(w);
    for(unsigned y=0;y<256;++y) for(unsigned x=0;x<500;++x)
        assert(w->terrain[y*500+x]==(x<249?5:4));
    /* Near-plane crossings must stay within startup-reserved storage. */
    memset(w->pixels,0xcc,sizeof w->pixels);
    wr_u16(POLY_COMPLEMENT,0);wr_s16(LINE_COLOUR,-1);wr_u8(LINE_PLANES,15);
    wr_s16(CLIP_INPUT+8,-1);wr_s16(CLIP_INPUT+14,1);
    native_terrain_polygon(w);
    for(unsigned i=0;i<sizeof w->pixels/sizeof *w->pixels;++i) assert(w->pixels[i]==0xccccccccu);
    for(unsigned i=0;i<500*256;++i) assert(w->terrain[i]<16);
}
static void check_seed(NativeFrontend *g,NativeWidescreen *w) {
    const int left=(int)(w->width-320)/2;
    for(int y=-90;y<=90;y+=90) for(int x=-640;x<=640;x+=320) {
        native_storage_bind(&g->storage);
        native_terrain_seed_tile(w,x,y);
        g->displayed_page=rd_u16(DRAW_PAGE);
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
int main(int argc,char **argv) {
    assert(argc==3);
    NativeFrontend *g=calloc(1,sizeof *g),*before=calloc(1,sizeof *before),*seed=calloc(1,sizeof *seed);
    NativePresentation *p=calloc(1,sizeof *p);
    NativeWidescreen *w=calloc(1,sizeof *w);
    uint8_t *centre=calloc(1,320*256),*picture=calloc(1,320*256);
    assert(g && before && seed && p && w && centre && picture);
    native_presentation_init(p);
    char error[256];assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    memcpy(before,g,sizeof *g);
    amiga_runtime_memory_lock(1);synthetic(w);amiga_runtime_memory_lock(0);
    memcpy(g,before,sizeof *g);
    g->presentation=p;g->flight_cadence.enabled=1;native_clock_set_source(NULL,NULL);
    native_frontend_start_demo(g);
    unsigned samples=0,cockpit=0,external=0;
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
            assert(w->tiles>0);
            for(unsigned y=0;y<256;++y) {
                if(!i) memcpy(picture+y*320,w->indices+y*w->width+left,320);
                else assert(!memcmp(picture+y*320,w->indices+y*w->width+left,320));
            }
            ++samples;
        }
        native_storage_bind(&g->storage);
        cockpit+=!rd_u8(CONTEXT_SELECT);external+=rd_u8(CONTEXT_SELECT)!=0;
        assert(!memcmp(before,g,sizeof *g));
        const NativeClockStats after=native_clock_stats();
        assert(!memcmp(&clock,&after,sizeof clock));
        assert(retained==native_model_retained_result());
        assert(!amiga_runtime_memory_violations());
    }
    amiga_runtime_memory_lock(0);
    assert(samples>200 && cockpit>0 && external>0);
    printf("Continuous terrain: %u demo/aspect samples, %u cockpit and %u external poses; tile seeds exact, centre invariant, live state/clock/audio unchanged, zero heap violations\n",
        samples,cockpit,external);
    native_frontend_close(g);free(picture);free(centre);free(w);free(p);free(seed);free(before);free(g);
    return 0;
}
