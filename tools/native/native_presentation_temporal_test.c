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
#include "render/model.h"
#include "platform/runtime_memory.h"
#include "game/game_vars.h"
#include "game/game_image.h"

static uint16_t word(const NativeFrontend *g,gaddr at) {
    const uint8_t *v=g->storage.source+at-0xc00000u;
    return (uint16_t)(v[0]*256u+v[1]);
}
static void advance(NativeFrontend *g,unsigned tick) {
    while(g->ticks<tick) native_frontend_tick(g);
}
static void canvas(NativePresentation *p,NativeFrontend *g,NativeWidescreen *w,
    NativeFrontend *saved,uint64_t time,unsigned width) {
    memcpy(saved,g,sizeof *g);
    const NativeClockStats clock=native_clock_stats();
    const uint16_t retained=native_model_retained_result();
    w->width=width;
    const NativeFrontend *image=native_presentation_canvas(p,g,time,w);
    assert(image!=g && w->world_passes==1 && !native_canvas_current());
    /* C1C63E's origin must qualify the image record, not the future endpoint. */
    assert(word(image,GRID_ORIGIN_X)==word(image,CONTROL_RECORDS+6));
    assert(word(image,GRID_ORIGIN_Z)==word(image,CONTROL_RECORDS+8));
    assert(image->storage.source[0xc45851u-0xc00000u]==
        image->storage.source[CONTROL_RECORDS+10-0xc00000u]);
    assert(!memcmp(saved,g,sizeof *g));
    const NativeClockStats after=native_clock_stats();
    assert(!memcmp(&clock,&after,sizeof clock));
    assert(retained==native_model_retained_result());
}
int main(int argc,char **argv) {
    assert(argc==3);
    NativeFrontend *g=calloc(1,sizeof *g),*saved=calloc(1,sizeof *saved);
    NativePresentation *p=calloc(1,sizeof *p);
    NativeWidescreen *w=calloc(1,sizeof *w);
    static const unsigned widths[]={500,658,1002,1126};
    uint8_t *pictures=calloc(4,NATIVE_WIDE_MAX_WIDTH*NATIVE_WIDE_HEIGHT);
    assert(g && saved && p && w && pictures);
    char error[256];assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_presentation_init(p);assert(p->interpolation_enabled);
    g->presentation=p;g->flight_cadence.enabled=1;
    native_clock_set_source(NULL,NULL);native_frontend_start_demo(g);
    amiga_runtime_memory_lock(1);
    /* The recorded return flight crosses a coarse X cell at PAL tick 7232.
     * The previous endpoint rendered from the new snapshot used to substitute
     * a huge nearby city for the bridge: 33,400 changed pixels at 16:9. */
    advance(g,7225);
    assert(!native_game_image.page.c4.vars.context_select);
    const uint16_t old_cell=word(p->current,CONTROL_RECORDS+6);
    const uint64_t old_time=p->current_us;
    const unsigned captures=p->captures,resets=p->resets;
    for(unsigned i=0;i<4;++i) {
        canvas(p,g,w,saved,p->current_us+p->current_us-p->previous_us,widths[i]);
        memcpy(pictures+i*NATIVE_WIDE_MAX_WIDTH*NATIVE_WIDE_HEIGHT,w->indices,widths[i]*256);
    }
    advance(g,7232);
    assert(p->captures==captures+1 && p->resets==resets);
    assert(p->previous_us==old_time && p->current_us>old_time);
    assert(word(p->current,CONTROL_RECORDS+6)!=old_cell);
    for(unsigned i=0;i<4;++i) {
        canvas(p,g,w,saved,p->current_us,widths[i]);
        const uint8_t *expected=pictures+i*NATIVE_WIDE_MAX_WIDTH*NATIVE_WIDE_HEIGHT;
        unsigned changed=0;
        for(unsigned px=0;px<widths[i]*256;++px) changed+=expected[px]!=w->indices[px];
        if(changed) fprintf(stderr,"Same demo pose across cell boundary: width=%u changed=%u\n",widths[i],changed);
        assert(!changed);
    }
    /* Turning blending off must display the new endpoint even at the start
     * and middle of its render interval, in every widescreen canvas. */
    p->interpolation_enabled=0;
    for(unsigned i=0;i<4;++i) {
        const uint64_t span=p->current_us-p->previous_us;
        canvas(p,g,w,saved,p->current_us+span,widths[i]);
        uint8_t *endpoint=pictures+i*NATIVE_WIDE_MAX_WIDTH*NATIVE_WIDE_HEIGHT;
        memcpy(endpoint,w->indices,widths[i]*256);
        for(unsigned phase=0;phase<2;++phase) {
            canvas(p,g,w,saved,p->current_us+phase*span/2,widths[i]);
            assert(!memcmp(endpoint,w->indices,widths[i]*256));
        }
    }
    p->interpolation_enabled=1;
    /* Exercise actual 120 Hz images on both sides of the interpolated crossing,
     * including the former second jump inside the same snapshot interval. */
    unsigned images=0;
    for(unsigned frame=17357;frame<=17500;++frame) {
        const uint64_t time=(uint64_t)frame*1000000/120;
        advance(g,(unsigned)(time/20000));
        for(unsigned i=0;i<4;++i) {canvas(p,g,w,saved,time,widths[i]);++images;}
    }
    amiga_runtime_memory_lock(0);
    assert(!amiga_runtime_memory_violations());
    printf("Temporal scenery: four identical endpoint images, eight unblended endpoint images, %u interpolated images, no live-state or allocation changes\n",images);
    native_frontend_close(g);free(pictures);free(w);free(p);free(saved);free(g);return 0;
}
