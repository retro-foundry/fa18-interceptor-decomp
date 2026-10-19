#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "game/frontend.h"
#include "game/globals.h"
#include "game/clock.h"
#include "render/extended.h"
#include "platform/runtime_memory.h"

typedef struct {
    NativeFrontend game;
    NativePresentation presentation;
    NativeWidescreen wide;
    unsigned frames,initializations;
} Run;
static void observe(NativeFrontend *game,enum NativeFrameBoundary boundary,uint16_t saved_tick,void *context) {
    Run *r=context;(void)game;(void)saved_tick;
    if(boundary==NATIVE_FRAME_INPUT_BEGIN && rd_u32(STAGE_CALLBACK)==0xc10b1e) {
        /* C10B1E's C10B90 initialization is one original update, not an
         * elapsed flight interval. Raw disk angles are legal at this entry. */
        assert(!native_simulation_time_active());++r->initializations;
    }
}
static void tick(Run *r) {
    const uint64_t time=(uint64_t)(r->frames+1)*1000000u/60;
    const unsigned rate=r->game.simulation_time.rate;
    native_frontend_service(&r->game,(r->frames+1)*50/60>r->frames*50/60,
        (r->frames+1)*rate/60>r->frames*rate/60,time);
    const NativeFrontend *image=native_presentation_draw(&r->presentation,&r->game,time);
    native_extended_draw(&r->wide,&r->presentation,&r->game,image,time,500);
    ++r->frames;
}
static void key(Run *r,int value) {
    native_frontend_event(&r->game,value,1);
    for(unsigned i=0;i<2;++i) tick(r);
    native_frontend_event(&r->game,value,0);
    for(unsigned i=0;i<12;++i) tick(r);
}
static void stage(Run *r,gaddr entry) {
    for(unsigned i=0;i<5000 && rd_u32(STAGE_CALLBACK)!=entry;++i) tick(r);
    assert(rd_u32(STAGE_CALLBACK)==entry);
}
int main(int argc,char **argv) {
    assert(argc==3 || argc==6);
    const unsigned location=argc==6?(unsigned)atoi(argv[3]):0;
    const unsigned aircraft=argc==6?(unsigned)atoi(argv[4]):1;
    const unsigned rate=argc==6?(unsigned)atoi(argv[5]):60;
    assert(location<=4 && (aircraft==1 || aircraft==2) && (rate==50 || rate==60));
    Run *r=calloc(1,sizeof *r);assert(r);
    char error[256];assert(native_frontend_open(&r->game,argv[1],argv[2],error,sizeof error));
    native_presentation_init(&r->presentation);r->game.presentation=&r->presentation;
    native_simulation_time_init(&r->game.simulation_time,rate);
    r->game.observe_frame=observe;r->game.frame_context=r;
    r->game.flight_cadence.enabled=1;r->game.fog_enabled=1;
    native_extended_prepare(&r->wide);r->wide.atmosphere.enabled=1;
    native_clock_set_source(NULL,NULL);native_frontend_start_menu(&r->game);
    amiga_runtime_memory_lock(1);
    for(unsigned i=0;i<1000;++i) tick(r);
    key(r,'2');stage(r,0xc10a24);
    for(unsigned i=0;i<1000 && rd_u8(CONTEXT_STATE)!=5;++i) tick(r);
    assert(rd_u8(CONTEXT_STATE)==5);
    key(r,'0'+location);
    for(unsigned i=0;i<300;++i) tick(r);
    assert(rd_u8(SCENE_POSE_ENTRY)==(location?location-1:9));
    /* The carrier preset (4) follows C10A24's direct C10B1E branch and
     * deliberately skips the aircraft-choice prompt. */
    if(location!=4) {stage(r,0xc10ae6);key(r,'0'+aircraft);}
    stage(r,0xc10dae);
    for(unsigned i=0;i<300;++i) tick(r);
    assert(r->initializations && rd_u8(SCENE_POSE_ENTRY)==(location?location-1:9));
    for(unsigned axis=0;axis<3;++axis) assert(rd_u16(CONTROL_RECORDS+0x66+2*axis)<28800);
    assert(!amiga_runtime_memory_violations());amiga_runtime_memory_lock(0);
    printf("Free Flight: location %u, aircraft %u, %u Hz; %u original initialization(s), %u rendered frames, zero heap violations\n",
        location,aircraft,rate,r->initializations,r->frames);
    native_frontend_close(&r->game);free(r);return 0;
}
