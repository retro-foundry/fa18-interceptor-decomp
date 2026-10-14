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
#include "cockpit/hud_marks.h"
#include "cockpit/postflight_hud.h"
#include "render/presentation.h"
#include "render/extended.h"
#include "platform/runtime_memory.h"

static int word(const NativeFrontend *g,gaddr at) {
    const uint8_t *p=g->storage.source+at-0xc00000u;
    return (int16_t)((unsigned)p[0]*256+p[1]);
}
static void target(int x,int y) {wr_s16(TARGET_MARK,(int16_t)x);wr_s16(TARGET_MARK+2,(int16_t)y);}
int main(int argc,char **argv) {
    assert(argc==3);
    NativeFrontend *g=calloc(1,sizeof *g),*saved=calloc(1,sizeof *saved);
    NativeStorage *entry=malloc(sizeof *entry);
    NativePresentation *p=calloc(1,sizeof *p);
    NativeWidescreen *wide=calloc(1,sizeof *wide);
    assert(g && saved && entry && p && wide);
    char error[256];assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_clock_set_source(NULL,NULL);g->flight_cadence.enabled=1;
    native_frontend_start_demo(g);
    /* Obtain an actual projected, selected missile target from the original
     * demo before applying controlled stationary tracking/range inputs. */
    for(unsigned tick=0;tick<6000;++tick) {
        native_frontend_tick(g);
        const gaddr r=CONTROL_RECORDS+(gaddr)(int32_t)rd_s16(VIEW_RECORD);
        if(!rd_u8(CONTEXT_SELECT) && rd_s16(SELECTED_RECORD)>=0 &&
           (rd_u8(r+0x63)&0xf0)>=0x20 && rd_s16(SELECTION_MARKER)>110 &&
           rd_s16(SELECTION_MARKER)<208 && rd_s16(SELECTION_MARKER+2)>60 &&
           rd_s16(SELECTION_MARKER+2)<120 && rd_s16(SEEKER_MARK)>0) break;
    }
    assert(g->ticks<6000 && rd_s16(SELECTION_MARKER)>0);
    printf("Real demo HUD: tick=%u kind=%u target=%d,%d seeker=%d,%d\n",g->ticks,
        rd_u8(CONTROL_RECORDS+rd_u16(VIEW_RECORD)+0x63)&0xf0,
        rd_s16(SELECTION_MARKER),rd_s16(SELECTION_MARKER+2),rd_s16(SEEKER_MARK),rd_s16(SEEKER_MARK+2));
    *entry=g->storage;
    const int tx=rd_s16(SELECTION_MARKER),ty=rd_s16(SELECTION_MARKER+2);
    unsigned cases=0;
    amiga_runtime_memory_lock(1);
    for(unsigned fast=0;fast<2;++fast) for(unsigned direction=0;direction<2;++direction) {
        const int start=tx+(direction?40:-40);
        g->storage=*entry;native_storage_bind(&g->storage);
        wr_u8(POST_INPUT_EVENT,0);wr_s16(SEEKER_MARK,(int16_t)start);wr_s16(SEEKER_MARK+2,(int16_t)ty);
        wr_u32(WARNING_CAUSES,fast?0x4000:0);
        for(unsigned i=0;i<5;++i) {target(tx,ty);draw_target_box();}
        const int source=rd_s16(SEEKER_MARK);
        for(unsigned rate=50;rate<=60;rate+=10) {
            g->storage=*entry;native_storage_bind(&g->storage);
            NativeSimulationTime t;native_simulation_time_init(&t,rate);
            NativeSimulationTime *previous=native_simulation_time_bind(&t);
            wr_u8(POST_INPUT_EVENT,0);wr_s16(SEEKER_MARK,(int16_t)start);wr_s16(SEEKER_MARK+2,(int16_t)ty);
            wr_u32(WARNING_CAUSES,fast?0x4000:0);
            while(t.source_steps<5) {native_simulation_time_step(&t);target(tx,ty);draw_target_box();}
            const int fine=rd_s16(SEEKER_MARK);
            printf("Seek %u Hz fast=%u direction=%u: source=%d fine=%d\n",rate,fast,direction,source,fine);
            assert(abs(fine-source)<=2);
            native_simulation_time_bind(previous);++cases;
        }
    }
    /* Known source-unit range ramp, delivered at the fine timestep. The
     * displayed closing speed must not shrink by the fine/source rate ratio. */
    for(unsigned rate=50;rate<=60;rate+=10) {
        g->storage=*entry;native_storage_bind(&g->storage);
        NativeSimulationTime t;native_simulation_time_init(&t,rate);
        NativeSimulationTime *previous=native_simulation_time_bind(&t);
        const gaddr r=CONTROL_RECORDS+(gaddr)(int32_t)rd_s16(VIEW_RECORD);
        int range=0x2200;wr_s16(r+0x4a,(int16_t)range);wr_s16(POSTFLIGHT_RANGE_LAST,(int16_t)range);
        wr_s16(SEEKER_MARK,(int16_t)tx);wr_s16(SEEKER_MARK+2,(int16_t)ty);
        wr_s16(SELECTION_MARKER,(int16_t)tx);wr_s16(SELECTION_MARKER+2,(int16_t)ty);
        wr_u8(POST_INPUT_EVENT,0);wr_s16(RANGE_RATE,0);wr_u16(ZOOM_SCALE,0x80);
        unsigned samples=0;
        while(t.source_steps<8) {
            native_simulation_time_step(&t);
            range+=native_simulation_delta(r+0x4a,-690);wr_s16(r+0x4a,(int16_t)range);
            wr_u8(r+4,rd_u8(r+4)|1);draw_postflight_variant();
            if(t.source_due) {
                printf("Range %u Hz: source quantum=%u rate=%d\n",rate,t.source_steps,rd_s16(RANGE_RATE));
                assert(abs(rd_s16(RANGE_RATE)+690)<=(samples?2:120));++samples;
            }
            update_missile_cue();
            if(samples>=2) assert(rd_u8(SHOOT_CUE)==2);
        }
        assert(samples==8);native_simulation_time_bind(previous);
    }
    /* Actual fine-rate projected frames and their HUD overlays must agree on
     * seeker/cue state. Repeated Boolean basis draws must not touch live RAM
     * or consume live simulation carries. */
    g->storage=*entry;native_storage_bind(&g->storage);
    native_simulation_time_init(&g->simulation_time,60);g->simulation_draw=1;
    native_presentation_init(p);g->presentation=p;
    unsigned phase=0,images=0,projected_boxes=0;
    for(unsigned i=0;i<180;++i) {
        phase+=50;const int pal=phase>=60;if(pal) phase-=60;
        native_frontend_step(g,pal,(uint64_t)(i+1)*1000000/60);
        *saved=*g;
        const uint64_t time=p->current_us+(p->current_us-p->previous_us)/2;
        const NativeFrontend *image=native_presentation_draw(p,g,time);
        if(image==g || !p->hud_valid) continue;
        const int sx=word(image,SEEKER_MARK),sy=word(image,SEEKER_MARK+2),cue=image->storage.source[SHOOT_CUE-0xc00000u];
        const int box_x=word(image,SELECTION_MARKER),box_y=word(image,SELECTION_MARKER+2);
        for(unsigned pass=0;pass<2;++pass) {
            const NativeFrontend *overlay=native_presentation_overlay(p,g,pass?15:0,NATIVE_HUD_ORIGINAL);
            assert(word(overlay,SEEKER_MARK)==sx && word(overlay,SEEKER_MARK+2)==sy);
            assert(overlay->storage.source[SHOOT_CUE-0xc00000u]==cue);
            assert(!memcmp(saved,g,sizeof *g));++images;
        }
        if(i%10==0 && !saved->storage.source[CONTEXT_SELECT-0xc00000u] &&
           !(saved->storage.source[ORIGIN_ENABLE-0xc00000u] && !saved->storage.source[UPDATE_HUD_MODE-0xc00000u])) {
            wide->width=658;
            const NativeFrontend *world=native_presentation_canvas(p,g,time,wide);
            printf("Projected box step=%u centre=%d,%d world=%d,%d\n",i,box_x,box_y,
                word(world,TARGET_MARK),word(world,TARGET_MARK+2));
            assert(word(world,TARGET_MARK)==box_x && word(world,TARGET_MARK+2)==box_y);
            ++projected_boxes;
            assert(!memcmp(saved,g,sizeof *g));
        }
    }
    assert(images>200 && projected_boxes>=10 && !amiga_runtime_memory_violations());
    amiga_runtime_memory_lock(0);
    printf("%u source/fine seeker cases, 16 range samples, %u isolated overlay and %u projected box comparisons pass\n",cases,images,projected_boxes);
    native_frontend_close(g);free(wide);free(p);free(entry);free(saved);free(g);return 0;
}
