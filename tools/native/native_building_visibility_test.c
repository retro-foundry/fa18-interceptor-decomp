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
    uint8_t *pixels=calloc(NATIVE_WIDE_MAX_WIDTH*256,1);
    assert(g && saved && p && w && pixels);
    char error[256];assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_presentation_init(p);g->presentation=p;g->flight_cadence.enabled=1;
    native_clock_set_source(NULL,NULL);native_frontend_start_demo(g);
    amiga_runtime_memory_lock(1);
    unsigned captures=0,resets=0,checked=0,visible=0,square_visible=0;
    w->width=1002;
    for(unsigned tick=0;tick<11500;++tick) {
        native_frontend_tick(g);
        if(p->captures==captures) continue;
        const uint64_t span=p->current_us-p->previous_us;
        if(captures && tick>=6000 && p->resets==resets && span) {
            memcpy(saved,g,sizeof *g);
            const NativeClockStats clock=native_clock_stats();
            const uint16_t retained=native_model_retained_result();
            assert(native_presentation_canvas(p,g,p->current_us,w)!=g);
            /* Rendering one endpoint from either adjacent snapshot must agree:
             * rebuilding lists cannot introduce a phase-dependent disappearance. */
            assert(!memcmp(pixels,w->indices,w->width*256));
            ++checked;
            assert(!memcmp(g,saved,sizeof *g));
            const NativeClockStats after=native_clock_stats();assert(!memcmp(&clock,&after,sizeof clock));
            assert(retained==native_model_retained_result());
        }
        captures=p->captures;resets=p->resets;
        /* The banked city flyby at tick 8412 puts this source structure
         * beyond the old right edge. C203D0/C20592's corner test used to
         * terminate its stream, leaving sky/ground instead of colour 10.
         * Check its height and base in the real disk-backed scene at every
         * width, independently of the adjacent-snapshot comparison above. */
        if(p->current_us==168240000u) {
            static const unsigned widths[]={500,658,1002,1126};
            static const unsigned pixels[][2]={{364,70},{364,75},{369,75},
                {369,80},{374,80},{369,85}};
            memcpy(saved,g,sizeof *g);
            const NativeClockStats clock=native_clock_stats();
            const uint16_t retained=native_model_retained_result();
            for(unsigned i=0;i<4;++i) {
                w->width=widths[i];
                assert(native_presentation_canvas(p,g,p->current_us,w)!=g);
                const unsigned left=(w->width-320)/2;
                for(unsigned point=0;point<sizeof pixels/sizeof *pixels;++point) {
                    const unsigned x=left+pixels[point][0],y=pixels[point][1];
                    assert(x>=left+320 && x<w->width);
                    assert(w->indices[y*w->width+x]==10);
                }
                assert(w->world_passes==1 && !native_canvas_current());
                assert(!memcmp(g,saved,sizeof *g));
                const NativeClockStats after=native_clock_stats();assert(!memcmp(&clock,&after,sizeof clock));
                assert(retained==native_model_retained_result());
                ++square_visible;
            }
            w->width=1002;
        }
        /* At the recorded return flyby, a grey structure to the left of the
         * original view was suppressed by the placement prefix. The source
         * stream supplies colour 7 here; the old image was grass/water (4/6).
         * These pixels are outside the original 320 columns at every width. */
        if(p->current_us==220460000u) {
            static const unsigned widths[]={500,658,1002,1126};
            memcpy(saved,g,sizeof *g);
            for(unsigned i=0;i<4;++i) {
                w->width=widths[i];
                assert(native_presentation_canvas(p,g,p->current_us+span,w)!=g);
                const int x=(int)(w->width-320)/2-27;
                assert(x>=0);
                assert(w->indices[129*w->width+x]==7);
                assert(w->indices[132*w->width+x+4]==7);
                assert(w->world_passes==1 && !native_canvas_current());
                assert(!memcmp(g,saved,sizeof *g));
                ++visible;
            }
            w->width=1002;
        }
        assert(native_presentation_canvas(p,g,p->current_us+span,w)!=g);
        memcpy(pixels,w->indices,w->width*256);
    }
    assert(checked==739 && visible==4 && square_visible==4);
    printf("Building visibility: %u identical flyby endpoints, visible side structure at four widths, no live-state or heap changes\n",checked);
    printf("Banked city flyby: complete side structure's sampled height/base retained at four widths\n");
    assert(!amiga_runtime_memory_violations());
    amiga_runtime_memory_lock(0);native_frontend_close(g);
    free(pixels);free(w);free(p);free(saved);free(g);return 0;
}
