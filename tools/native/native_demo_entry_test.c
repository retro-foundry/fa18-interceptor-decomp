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
#include "platform/runtime_memory.h"

int main(int argc,char **argv) {
    assert(argc==3);
    NativeFrontend *g=calloc(1,sizeof *g),*saved=calloc(1,sizeof *saved);
    NativePresentation *p=calloc(1,sizeof *p);
    NativeWidescreen *w=calloc(1,sizeof *w);
    assert(g && saved && p && w);
    char error[256];assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_presentation_init(p);g->presentation=p;g->flight_cadence.enabled=1;
    native_extended_prepare(w);native_clock_set_source(NULL,NULL);
    /* Use C1BC72's ordinary menu key and its complete startup stages.
     * native_frontend_start_demo skips the transition that used to crash. */
    native_frontend_start_menu(g);
    for(unsigned tick=0;tick<1000;++tick) native_frontend_tick(g);
    native_frontend_event(g,'1',1);native_frontend_event(g,'1',0);
    unsigned frames=0,startup=0,pages=0,held=0,active=0;
    amiga_runtime_memory_lock(1);
    for(unsigned tick=0;tick<1200;++tick) {
        native_frontend_tick(g);
        for(unsigned fog=0;fog<2;++fog) for(unsigned extended=0;extended<2;++extended) {
            g->fog_enabled=fog;w->atmosphere.enabled=fog;
            memcpy(saved,g,sizeof *g);
            const NativeClockStats clock=native_clock_stats();
            const uint16_t retained=native_model_retained_result();
            const uint64_t time=(uint64_t)g->ticks*20000u+10000;
            const NativeFrontend *image=native_presentation_draw(p,g,time);
            if(image!=g) {
                assert(image->displayed_page<2);
                native_storage_bind(&p->work.storage);
                const gaddr table=rd_u32(PAGE_PLANE_TABLE);
                if(table!=PAGE0_PLANE_TABLE && table!=PAGE0_PLANE_TABLE+16) ++startup;
                /* The selected page must describe all four planes actually
                 * used by the isolated draw, including the startup alias. */
                for(unsigned plane=0;plane<4;++plane)
                    assert(rd_u32(table+4*plane)==rd_u32(PAGE0_PLANE_TABLE+16*image->displayed_page+4*plane));
                pages|=1u<<image->displayed_page;
                native_storage_bind(&g->storage);
                if(rd_u8(POST_INPUT_AUX)) ++active;else ++held;
                ++frames;
            }
            if(extended) native_extended_draw(w,p,g,image,time,500);
            else (void)native_bitmap_draw(w,p,g,image,time);
            assert(!memcmp(saved,g,sizeof *g));
            const NativeClockStats after=native_clock_stats();assert(!memcmp(&clock,&after,sizeof clock));
            assert(retained==native_model_retained_result() && !amiga_runtime_memory_violations());
        }
    }
    amiga_runtime_memory_lock(0);
    assert(frames && startup && pages==3 && active);
    printf("Menu demo entry: %u bitmap/extended fog on/off frames, %u startup aliases, page mask %u, %u active/%u held; live state/clock preserved\n",
        frames,startup,pages,active,held);
    native_frontend_close(g);free(w);free(p);free(saved);free(g);return 0;
}
