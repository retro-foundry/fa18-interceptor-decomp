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
#include "render/extended.h"
#include "render/model.h"
#include "render/viewport.h"
#include "platform/runtime_memory.h"

static uint32_t rgb4(unsigned c) {
    return (((c>>8)&15)*17u<<16)|(((c>>4)&15)*17u<<8)|((c&15)*17u);
}
static uint32_t faded(uint32_t full,unsigned steps) {
    uint32_t result=0;
    for(unsigned shift=0;shift<24;shift+=8) {
        const unsigned channel=(full>>shift)&255;
        if(channel>steps*17) result|=(channel-steps*17)<<shift;
    }
    return result;
}
int main(int argc,char **argv) {
    assert(argc==3);
    NativeFrontend *g=calloc(1,sizeof *g),*saved=calloc(1,sizeof *saved);
    NativePresentation *p=calloc(1,sizeof *p);
    NativeWidescreen *w=calloc(1,sizeof *w);
    uint8_t *reference=malloc(2*500*256);
    assert(g && saved && p && w && reference);
    char error[256];assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_presentation_init(p);g->presentation=p;g->flight_cadence.enabled=1;g->fog_enabled=1;
    native_extended_prepare(w);w->atmosphere.enabled=1;
    native_clock_set_source(NULL,NULL);native_frontend_start_demo(g);
    for(unsigned tick=0;tick<2000;++tick) {
        native_frontend_tick(g);
        if(p->captures && rd_u8(VIEWPORT_MODE)==15 && rd_u8(POST_INPUT_AUX)) break;
    }
    assert(p->captures && rd_u8(VIEWPORT_MODE)==15 && rd_u8(POST_INPUT_AUX));
    /* Freeze a real completed scene while the original C1718E palette owner
     * continues to run. A presentation snapshot must not freeze its fade. */
    native_presentation_capture(p,g);native_presentation_capture(p,g);
    uint32_t full[256];
    for(unsigned mode=0;mode<2;++mode) {
        const NativeFrontend *image=native_presentation_draw(p,g,p->current_us);
        const uint8_t *pixels;
        if(mode) {native_extended_draw(w,p,g,image,p->current_us,500);pixels=w->indices;}
        else pixels=native_bitmap_draw(w,p,g,image,p->current_us);
        assert(w->atmosphere.active);
        memcpy(reference+mode*500*256,pixels,mode?500*256:320*200);
        for(unsigned i=0;i<256;++i) full[i]=native_widescreen_rgb(w,(uint8_t)i);
    }
    unsigned frames=0,colours=0;
    amiga_runtime_memory_lock(1);
    for(unsigned direction=0;direction<2;++direction) {
        native_storage_bind(&g->storage);
        const unsigned target=direction?15:0;
        wr_u8(VIEWPORT_TARGET,(uint8_t)target);
        unsigned levels=0;
        for(unsigned tick=0;tick<100;++tick) {
            native_storage_bind(&g->storage);native_viewport_tick(g);
            const unsigned level=rd_u8(VIEWPORT_MODE);assert(level<=15);
            levels|=1u<<level;
            for(unsigned i=0;i<16;++i) {
                assert(g->palette[i]==rd_u16(0xc08510u+(15-level)*32+2*i));
                /* Check the channel rule against the original ADF table,
                 * not just against the new RGB8 implementation. */
                assert(rgb4(g->palette[i])==faded(rgb4(rd_u16(0xc08510u+2*i)),15-level));
            }
            for(unsigned active=0;active<2;++active) for(unsigned mode=0;mode<2;++mode) {
                native_storage_bind(&g->storage);wr_u8(POST_INPUT_AUX,(uint8_t)active);
                memcpy(saved,g,sizeof *g);
                const NativeClockStats clock=native_clock_stats();
                const uint16_t retained=native_model_retained_result();
                const NativeFrontend *image=native_presentation_draw(p,g,p->current_us);
                const uint8_t *pixels;
                if(mode) {native_extended_draw(w,p,g,image,p->current_us,500);pixels=w->indices;}
                else pixels=native_bitmap_draw(w,p,g,image,p->current_us);
                assert(w->atmosphere.active);
                assert(!memcmp(reference+mode*500*256,pixels,mode?500*256:320*200));
                for(unsigned i=0;i<256;++i) {
                    const uint32_t expected=i<32?rgb4(g->palette[i]):faded(full[i],15-level);
                    const uint32_t actual=native_widescreen_rgb(w,(uint8_t)i);
                    if(actual!=expected) fprintf(stderr,"Fade direction=%u level=%u active=%u mode=%u colour=%u actual=%06x expected=%06x\n",
                        direction,level,active,mode,i,actual,expected);
                    assert(actual==expected);++colours;
                }
                assert(!memcmp(saved,g,sizeof *g));
                const NativeClockStats after=native_clock_stats();assert(!memcmp(&clock,&after,sizeof clock));
                assert(retained==native_model_retained_result() && !amiga_runtime_memory_violations());
                ++frames;
            }
            if(level==target) break;
        }
        assert(levels==0xffff);
    }
    amiga_runtime_memory_lock(0);
    printf("Atmosphere fades: %u held/active bitmap/extended frames, %u palette checks; both original fade directions, stable indices, live state/clock preserved\n",frames,colours);
    native_frontend_close(g);free(reference);free(w);free(p);free(saved);free(g);return 0;
}
