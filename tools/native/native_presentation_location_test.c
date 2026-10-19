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
#include "render/view.h"
#include "platform/runtime_memory.h"
#include "game/records.h"
#include "game/game_vars.h"
#include "game/game_image.h"

static uint32_t image_long(const NativeFrontend *g,gaddr at) {
    const uint8_t *v=g->storage.source+at-0xc00000u;
    return (uint32_t)v[0]<<24|(uint32_t)v[1]<<16|(uint32_t)v[2]<<8|v[3];
}
static void key(NativeFrontend *g,unsigned tick) {
    /* Existing original Free Flight checkpoint: acknowledge the title,
     * select Free Flight, accept the code, select location 2 and aircraft 1. */
    static const unsigned times[]={1800,1802,3000,3002,4100,4102,5000,5002,5400,5402};
    static const int keys[]={32,32,'2','2',13,13,'2','2','1','1'};
    for(unsigned i=0;i<sizeof times/sizeof times[0];++i)
        if(tick==times[i]) native_frontend_event(g,keys[i],!(i&1));
}
static void preserved(const NativeFrontend *g,const NativeFrontend *before,
    NativeClockStats clock,uint16_t retained) {
    assert(!memcmp(g,before,sizeof *g));
    const NativeClockStats after=native_clock_stats();assert(!memcmp(&clock,&after,sizeof clock));
    assert(native_model_retained_result()==retained && !amiga_runtime_memory_violations());
}
int main(int argc,char **argv) {
    assert(argc==3);
    NativeFrontend *g=calloc(1,sizeof *g),*before=calloc(1,sizeof *before),*endpoint=calloc(1,sizeof *endpoint);
    NativePresentation *p=calloc(1,sizeof *p);NativeWidescreen *w=calloc(1,sizeof *w);
    uint8_t *pixels=calloc(NATIVE_WIDE_MAX_WIDTH*256,1);
    assert(g && before && endpoint && p && w && pixels);native_presentation_init(p);
    char error[256];assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_extended_prepare(w);g->presentation=p;g->flight_cadence.enabled=1;
    native_clock_set_source(NULL,NULL);
    amiga_runtime_memory_lock(1);
    for(unsigned tick=0;tick<5000;++tick) {key(g,tick);native_frontend_tick(g);}
    assert(native_game_image.page.c4.vars.mode_select==1 && native_game_image.page.c1.vars.stage_callback==0xc10a24 && native_game_image.page.c4.vars.context_state==5);
    static const unsigned widths[]={320,500,658,1002,1126};
    unsigned labels=0,prompt=0;
    memcpy(before,g,sizeof *g);NativeClockStats clock=native_clock_stats();uint16_t retained=native_model_retained_result();
    for(unsigned i=0;i<sizeof widths/sizeof widths[0];++i) {
        const uint64_t time=p->current_us+p->current_us-p->previous_us;
        const NativeFrontend *image=native_presentation_draw(p,g,time);
        assert(image!=g);native_extended_draw(w,p,g,image,time,widths[i]);
        const unsigned left=(w->width-320)/2;
        for(unsigned y=0;y<200;++y) for(unsigned x=0;x<320;++x) {
            /* Palette 9 identifies the source C2B3C2 numbered locations.
             * Below row 180, the original retained bitmap owns the prompt. */
            const uint8_t colour=g->indices[y*320+x];
            if((y<180 && colour==9) || (y>=180 && colour!=g->indices[180*320])) {
                if(w->indices[(y+56)*w->width+left+x]!=colour) {
                    fprintf(stderr,"Location overlay missing at %u,%u, width %u: wanted %u, got %u\n",
                        x,y,w->width,colour,w->indices[(y+56)*w->width+left+x]);
                    abort();
                }
                if(y<180) ++labels;else ++prompt;
            }
        }
        preserved(g,before,clock,retained);
    }
    assert(labels && prompt);
    memcpy(endpoint,p->current,sizeof *endpoint);
    unsigned last=p->captures,smooth=0,moving=0,cuts=0,source_steps=0,erased=0;
    for(unsigned tick=5000;tick<13000;++tick) {
        key(g,tick);
        native_frontend_tick(g);
        if(tick==5050) {
            /* The source redraw has removed the old location prompt. Its
             * glyph history must also disappear, revealing extended scenery. */
            const uint8_t background=g->indices[180*320];
            for(unsigned y=180;y<200;++y) for(unsigned x=0;x<320;++x) {
                assert(g->indices[y*320+x]==background);
                assert(!(p->text_mask[g->displayed_page][y*40+x/8]&(0x80u>>(x&7))));
                ++erased;
            }
        }
        if(p->captures==last) continue;
        last=p->captures;
        int step=1,changed=0;
        for(unsigned axis=0;axis<3;++axis) {
            const int64_t delta=(int64_t)(int32_t)image_long(p->current,OBSERVER+12+4*axis)-
                (int32_t)image_long(endpoint,OBSERVER+12+4*axis);
            step&=delta==(int32_t)image_long(p->current,ORIGIN_SMOOTHED_DELTA+4*axis);
            changed|=delta!=0;
        }
        const int source=step && changed && p->current->storage.source[CONTEXT_STATE-0xc00000u]==6 &&
            p->current->storage.source[CONTEXT_SMOOTH-0xc00000u];
        source_steps+=source;
        const uint64_t span=p->current_us-p->previous_us;
        if(!span) ++cuts;
        if(source && span) {
            memcpy(before,g,sizeof *g);clock=native_clock_stats();retained=native_model_retained_result();
            for(unsigned fraction=0;fraction<=4;++fraction) {
                const uint64_t time=p->current_us+span*fraction/4;
                const NativeFrontend *image=native_presentation_draw(p,g,time);assert(image!=g);
                for(unsigned axis=0;axis<3;++axis) {
                    const gaddr at=OBSERVER+12+4*axis;
                    const int32_t a=(int32_t)image_long(p->previous,at),b=(int32_t)image_long(p->current,at);
                    assert((int32_t)image_long(image,at)==a+((int64_t)b-a)*fraction/4);
                }
                native_extended_draw(w,p,g,image,time,658);
                if(fraction) moving+=memcmp(pixels,w->indices,(size_t)w->width*256)!=0;
                memcpy(pixels,w->indices,(size_t)w->width*256);
                preserved(g,before,clock,retained);
            }
            ++smooth;
        }
        memcpy(endpoint,p->current,sizeof *endpoint);
        if(smooth>=32) break;
    }
    printf("Free Flight: %u label pixels, %u prompt pixels, %u source camera steps, %u interpolated intervals, %u changing images, %u cuts\n",
        labels,prompt,source_steps,smooth,moving,cuts);
    assert(source_steps>=32 && smooth>=32 && moving>=32 && erased==320*20);
    assert(native_game_image.page.c4.vars.scene_pose_entry==1 && CONTROL_RECORD(CONTROL_RECORDS)->f62==0x11);
    /* A reset remains a cut even with a stale nonzero smoothing velocity. */
    const int32_t x=GAME_REF(Observer, OBSERVER)->position_x,y=GAME_REF(Observer, OBSERVER)->position_y,z=GAME_REF(Observer, OBSERVER)->position_z;
    set_observer_position(x+native_game_image.page.c4.vars.origin_smoothed_delta+0x10000,y,z);
    native_presentation_capture(p,g);assert(p->previous_us==p->current_us);
    amiga_runtime_memory_lock(0);native_frontend_close(g);
    free(pixels);free(w);free(p);free(endpoint);free(before);free(g);return 0;
}
