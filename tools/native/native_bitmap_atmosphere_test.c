#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/clock.h"
#include "game/globals.h"
#include "render/extended.h"
#include "render/model.h"
#include "assets/sha256.h"
#include "platform/runtime_memory.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc,char **argv) {
    assert(argc==3);
    NativeFrontend *g=calloc(1,sizeof *g),*saved=calloc(1,sizeof *saved);
    NativePresentation *p=calloc(1,sizeof *p);
    NativeWidescreen *w=calloc(1,sizeof *w);
    uint8_t *original=malloc(320*200),*fogged=malloc(320*200);
    assert(g && saved && p && w && original && fogged);
    char error[256];assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_presentation_init(p);g->presentation=p;g->flight_cadence.enabled=1;
    native_clock_set_source(NULL,NULL);
    /* Use the actual Graphics Options input and persistence route. */
    native_frontend_start_menu(g);
    assert(native_frontend_graphics_key(g,9));
    assert(native_frontend_graphics_key(g,2) && g->fog_enabled);
    assert(native_frontend_graphics_key(g,1) && !g->fog_enabled);
    assert(native_frontend_graphics_key(g,0x45));
    native_frontend_start_demo(g);
    native_presentation_draw(p,g,0);
    assert(native_bitmap_draw(w,p,g,g,0)==g->indices && !w->atmosphere.active);
    static const unsigned ticks[]={80,700,3000,6000,8830,11030};
    unsigned pose=0,checked=0,changed=0,instruments=0;
    char hashes[18][65];
    amiga_runtime_memory_lock(1);
    for(unsigned tick=0;tick<11200 && pose<6;++tick) {
        native_frontend_tick(g);
        if(tick<ticks[pose] || p->captures<2) continue;
        for(unsigned fraction=0;fraction<=2;++fraction) {
            const uint64_t time=p->current_us+(p->current_us-p->previous_us)*fraction/2;
            g->fog_enabled=0;
            const NativeFrontend *centre=native_presentation_draw(p,g,time);
            if(centre==g || !p->hud_valid) break;
            memcpy(original,centre->indices,320*200);
            const uint8_t *clear=native_bitmap_draw(w,p,g,centre,time);
            assert(clear==centre->indices && !w->atmosphere.active);
            assert(!memcmp(clear,original,320*200));
            g->fog_enabled=1;memcpy(saved,g,sizeof *g);
            const NativeClockStats clock=native_clock_stats();
            const uint16_t retained=native_model_retained_result();
            const uint8_t *pixels=native_bitmap_draw(w,p,g,centre,time);
            assert(w->atmosphere.active && w->width==320 && w->world_passes==1);
            memcpy(fogged,pixels,320*200);
            assert(checked<18);amiga_sha256_hex(fogged,320*200,hashes[checked]);
            for(unsigned at=0;at<320*200;++at) {
                changed+=pixels[at]!=original[at];
                if(w->hud[0][at]==w->hud[1][at]) {
                    assert(pixels[at]==original[at]);++instruments;
                }
            }
            for(unsigned i=0;i<32;++i) {
                const unsigned c=w->palette[i];
                assert(w->atmosphere.palette[i]==((((c>>8)&15)*17u<<16)|(((c>>4)&15)*17u<<8)|((c&15)*17u)));
            }
            centre=native_presentation_draw(p,g,time);
            pixels=native_bitmap_draw(w,p,g,centre,time);
            assert(!memcmp(fogged,pixels,320*200));
            assert(!memcmp(saved,g,sizeof *g));
            const NativeClockStats after=native_clock_stats();assert(!memcmp(&clock,&after,sizeof clock));
            assert(retained==native_model_retained_result());
            g->fog_enabled=0;centre=native_presentation_draw(p,g,time);
            assert(!memcmp(native_bitmap_draw(w,p,g,centre,time),original,320*200));
            assert(!w->atmosphere.active && !amiga_runtime_memory_violations());
            ++checked;
        }
        ++pose;
    }
    amiga_runtime_memory_lock(0);
    assert(pose==6 && checked==18 && changed>10000 && instruments>10000);
    printf("320x200 fog: %u interpolated images; %u changed world pixels; %u original instrument pixels; live state/clock unchanged, zero heap violations\n",
        checked,changed,instruments);
    for(unsigned i=0;i<checked;++i) printf("image %u %s\n",i,hashes[i]);
    native_frontend_close(g);free(fogged);free(original);free(w);free(p);free(saved);free(g);return 0;
}
