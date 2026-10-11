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
#include "flight/flight.h"
#include "render/extended.h"
#include "render/model.h"
#include "platform/runtime_memory.h"

static void first_glyph(const NativePresentation *p) {
    /* The disk sequence's first character is Y at observed bitmap (71,26).
     * Independently decode its source font in pixel coordinates, rather
     * than the presentation observer's four-byte mask/shift operations. */
    uint8_t expected[40*200]={0};
    const unsigned x=71,y=26;
    const gaddr table=0xc3d8fc,glyph=table+(gaddr)(int32_t)rd_s16(table+('Y'-32)*2);
    for(unsigned row=0;row<7;++row) for(unsigned bit=0;bit<8;++bit)
        if(rd_u8(glyph+row)&(0x80u>>bit)) {
            assert(x+bit<320 && y+row<200);
            expected[(y+row)*40+(x+bit)/8]|=(uint8_t)(0x80u>>((x+bit)&7));
        }
    const unsigned page=(rd_u32(PAGE_PLANE_TABLE)-PAGE0_PLANE_TABLE)/16;
    assert(page<2 && !memcmp(expected,p->text_mask[page],sizeof expected));
}

int main(int argc,char **argv) {
    assert(argc==3);
    NativeFrontend *g=calloc(1,sizeof *g),*before=calloc(1,sizeof *before);
    NativePresentation *p=calloc(1,sizeof *p);NativeWidescreen *w=calloc(1,sizeof *w);
    uint8_t *pixels=calloc(NATIVE_WIDE_MAX_WIDTH*256,1);
    assert(g && before && p && w && pixels);native_presentation_init(p);
    char error[256];assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_extended_prepare(w);g->presentation=p;g->flight_cadence.enabled=1;
    native_clock_set_source(NULL,NULL);native_frontend_start_demo(g);
    unsigned checked=0,last_glyphs=0,pages=0,text_pixels=0,last_capture=0,resumed=0;
    static const unsigned widths[]={500,658,1002,1126};
    amiga_runtime_memory_lock(1);
    for(unsigned tick=0;tick<2000;++tick) {
        native_frontend_tick(g);
        if(checked && rd_u8(POST_INPUT_AUX) && p->captures!=last_capture) {
            if(!resumed) assert(p->previous_us==p->current_us);
            ++resumed;
            if(resumed==2) for(unsigned page=0;page<2;++page)
                for(unsigned i=0;i<sizeof p->text_mask[page];++i) assert(!p->text_mask[page][i]);
        }
        last_capture=p->captures;
        if(!p->captures || !native_flight_enabled(g) || rd_u8(POST_INPUT_AUX) ||
           g->glyphs==last_glyphs) continue;
        last_glyphs=g->glyphs;
        if(g->glyphs==4) first_glyph(p);
        memcpy(before,g,sizeof *g);const NativeClockStats clock=native_clock_stats();
        const uint16_t retained=native_model_retained_result();
        for(unsigned i=0;i<4;++i) {
            const uint64_t time=(uint64_t)g->ticks*20000u;
            const NativeFrontend *image=native_presentation_draw(p,g,time);
            assert(image==g); /* Faithful original-aspect held bitmap. */
            native_extended_draw(w,p,g,image,time,widths[i]);
            assert(w->world_passes==1 && w->tiles==0 && w->indices[0]==5 && w->indices[w->width-1]==5);
            const unsigned left=(w->width-320)/2;
            for(unsigned y=0;y<200;++y) for(unsigned x=0;x<320;++x)
                if(p->text_mask[g->displayed_page][y*40+x/8]&(0x80u>>(x&7))) {
                    assert(w->indices[(y+56)*w->width+left+x]==g->indices[y*320+x]);
                    ++text_pixels;pages|=1u<<g->displayed_page;
                }
            for(unsigned slot=0;slot<16;++slot) {
                const unsigned at=CONTROL_RECORDS-0xc00000u+512*slot+20;
                assert(!memcmp(p->work.storage.source+at,p->current->storage.source+at,12));
            }
            memcpy(pixels,w->indices,(size_t)w->width*256);
            image=native_presentation_draw(p,g,time+17000);
            native_extended_draw(w,p,g,image,time+17000,widths[i]);
            assert(!memcmp(pixels,w->indices,(size_t)w->width*256));
            ++checked;
        }
        assert(!memcmp(before,g,sizeof *g));
        const NativeClockStats after=native_clock_stats();assert(!memcmp(&clock,&after,sizeof clock));
        assert(native_model_retained_result()==retained && !amiga_runtime_memory_violations());
    }
    amiga_runtime_memory_lock(0);assert(checked && text_pixels>1000 && pages==3 && resumed>=2);
    native_frontend_start_menu(g);
    assert(!p->captures && !p->hud_valid && p->reset_pending);
    for(unsigned page=0;page<2;++page) for(unsigned i=0;i<sizeof p->text_mask[page];++i)
        assert(!p->text_mask[page][i]);
    printf("Paused flight messages: %u frozen aspect draws, %u original text pixels on both pages; font shape, resumed history/clear, live state and clock preserved, zero heap violations\n",checked,text_pixels);
    native_frontend_close(g);free(pixels);free(w);free(p);free(before);free(g);return 0;
}
