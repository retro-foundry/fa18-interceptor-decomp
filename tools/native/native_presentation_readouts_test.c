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
#include "render/display.h"
#include "render/extended.h"
#include "render/model.h"
#include "platform/runtime_memory.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

/* Independent source-font/layout expectation, including every blank cell.
 * C31EB6/C31F4C/C3201A supply the fields; C327xx supplies the 3x5 font. */
static void field(const char *text,gaddr layout,unsigned rows,uint8_t *ink,uint8_t *cells) {
    for(unsigned c=0;text[c];++c) {
        const int x=((int)(rows%40)+rd_s16(GAME_ADDR(Shape_w0, layout, w0) + 4*c))*8+(rd_u16(GAME_ADDR(Shape_w0, layout, w0) + 4*c + 2)>>12);
        const unsigned y=rows/40;
        const gaddr glyph=SMALL_GLYPHS+(gaddr)(int32_t)rd_s16(GAME_ADDR(Vars_C3, Vars_C3_base, small_glyphs) + 2u*((uint8_t)text[c]-32u));
        assert(x>=0 && x+3<=320 && y+5<=200);
        for(unsigned row=0;row<5;++row) for(unsigned bit=0;bit<3;++bit) {
            const unsigned at=(y+row)*320+(unsigned)x+bit;
            cells[at]=1;ink[at]=(rd_u8(GAME_ADDR(Shape_b0, glyph, b0) + row)&(0x80u>>bit))!=0;
        }
    }
}

int main(int argc,char **argv) {
    assert(argc==3);
    NativeFrontend *g=calloc(1,sizeof *g),*before=calloc(1,sizeof *before);
    NativePresentation *p=calloc(1,sizeof *p);
    NativeWidescreen *wide=calloc(1,sizeof *wide);assert(wide);
    uint8_t *composed=calloc(NATIVE_WIDE_MAX_WIDTH*256,1);
    uint8_t *ink=calloc(320*200,1),*cells=calloc(320*200,1);
    assert(composed && ink && cells);
    assert(g && before && p);char error[256];
    assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_extended_prepare(wide);
    native_presentation_init(p);g->presentation=p;g->flight_cadence.enabled=1;
    native_clock_set_source(NULL,NULL);native_frontend_start_demo(g);
    unsigned last=0,seen=0,blank_pixels=0,ink_pixels=0,colour_backgrounds=0;
    static const unsigned widths[]={450,500,658};
    amiga_runtime_memory_lock(1);
    for(unsigned tick=0;tick<12000;++tick) {
        native_frontend_tick(g);
        if(last==p->captures) continue;last=p->captures;
        if(last%40) continue;
        if(!native_game_image.page.c4.vars.context_select || native_game_image.page.c4.vars.redraw_first || !native_game_image.page.c4.vars.context_select ||
           !native_game_image.page.c4.vars.context_readouts || !(native_game_image.page.c4.vars.u58CC.cockpit_flags&0x40) || !native_game_image.page.c4.vars.post_input_aux) continue;
        memcpy(before,g,sizeof *g);
        const NativeClockStats clock=native_clock_stats();const uint16_t retained=native_model_retained_result();
        const uint64_t span=p->current_us-p->previous_us;
        for(unsigned fog=0;fog<2;++fog) for(unsigned w=0;w<3;++w) for(unsigned fraction=0;fraction<=4;++fraction) {
            const uint64_t time=p->current_us+span*fraction/4;const unsigned width=widths[w],left=(width-320)/2;
            const NativeFrontend *image=native_presentation_draw(p,g,time);assert(image!=g);
            wide->atmosphere.enabled=(int)fog;
            native_extended_draw(wide,p,g,image,time,width);assert(wide->world_passes==1);
            memcpy(composed,wide->indices,width*256);
            memset(ink,0,320*200);memset(cells,0,320*200);
            native_storage_bind(&p->hud_source.storage);
            const gaddr r=CONTROL_RECORDS+(gaddr)(int32_t)native_game_image.page.c4.vars.view_record;
            int speed=GAME_REF(Shape_b0_l18_w68_w6E, r)->b0&0x80?0:GAME_REF(Shape_b0_l18_w68_w6E, r)->w6E;if(speed<0) speed=-speed;
            long altitude=native_game_image.page.c4.vars.fixed_readouts?native_game_image.page.c4.vars.fixed_altitude:(GAME_REF(Shape_b0_l18_w68_w6E, r)->l18>>10)*5;
            if(native_game_image.page.c4.vars.fixed_readouts && altitude>99999) altitude=99999;
            char text[32];
            assert(snprintf(text,sizeof text,"HDG%03u",(unsigned)(GAME_REF(Shape_b0_l18_w68_w6E, r)->w68>>3)/10)==6);
            field(text,0xc31974,0x1cca,ink,cells);
            assert(snprintf(text,sizeof text,"%4uKTS",(unsigned)speed/12)==7);
            field(text,0xc31958,0x1cd2,ink,cells);
            assert(snprintf(text,sizeof text,"%6ldFT",altitude)==8);
            field(text,0xc31928,0x1cda,ink,cells);
            native_storage_bind(&g->storage);
            assert(native_presentation_canvas(p,g,time,wide)!=g);
            for(unsigned y=0;y<200;++y) for(unsigned x=0;x<320;++x) if(cells[y*320+x]) {
                const unsigned at=(y+56)*width+left+x;
                if(ink[y*320+x]) {assert(composed[at]==8);++ink_pixels;}
                else {assert(composed[at]==wide->indices[at]);++blank_pixels;colour_backgrounds+=wide->indices[at]!=0;}
            }
            assert(!memcmp(before,g,sizeof *g));
            const NativeClockStats after=native_clock_stats();assert(!memcmp(&clock,&after,sizeof clock));
            assert(retained==native_model_retained_result() && !amiga_runtime_memory_violations());
            ++seen;
        }
    }
    amiga_runtime_memory_lock(0);
    assert(seen>100 && blank_pixels>10000 && ink_pixels>10000 && colour_backgrounds>10000);
    printf("External readouts: %u images, %u source glyph pixels, %u transparent cell pixels (%u over coloured scenery); live RAM, clock and audio unchanged\n",
        seen,ink_pixels,blank_pixels,colour_backgrounds);
    native_frontend_close(g);free(cells);free(ink);free(composed);free(wide);free(p);free(before);free(g);return 0;
}
