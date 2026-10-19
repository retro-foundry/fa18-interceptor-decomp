/* Full disk recording through the live indexed renderer and independent
 * Amiga service/flight clocks. C2377E launches; C22C80 owns collisions;
 * the demo pose track never writes damage, lifetime or mission outcomes. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/globals.h"
#include "game/clock.h"
#include "flight/demo_corrections.h"
#include "platform/file_io.h"
#include "platform/runtime_memory.h"
#include "render/chunky.h"
#include "render/widescreen.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "game/game_image.h"

static uint32_t now_us;
#ifdef FA18_AMIGA
static NativeTimeSample clock_read(void *context) {
    (void)context;return (NativeTimeSample){now_us/1000000u,now_us%1000000u};
}
#else
static uint64_t clock_read(void *context) {(void)context;return now_us;}
#endif
static void run(const char *adf,const char *saves,unsigned services,unsigned hz,int catchup,int assisted) {
    NativeFrontend *g=calloc(1,sizeof *g);NativeChunky *o=calloc(1,sizeof *o);
    NativeWidescreen *w=calloc(1,sizeof *w);NativeDemoCorrections corrections={0};
    char error[256];assert(g && o && w);
    assert(native_frontend_open(g,adf,saves,error,sizeof error));
    g->fog_enabled=0;native_chunky_attach(g,o,w,g);o->defer_publication=1;
    g->flight_cadence.enabled=1;native_simulation_time_init(&g->simulation_time,hz);
    if(assisted) g->demo_corrections=&corrections;
    native_frontend_start_demo(g);now_us=0;native_clock_set_source(clock_read,NULL);
    unsigned phase=0,pal_phase=0,last_cursor=0,maximum=0,launched=0,hit=0,removed=0,landed=0,stopped=0,ended=0;
    const gaddr player=CONTROL_RECORDS,missile=CONTROL_RECORDS+512,enemy=CONTROL_RECORDS+512*10;
    amiga_runtime_memory_lock(1);
    for(unsigned step=1;step<=305*services;++step) {
        now_us=(step/services)*1000000u+(step%services)*1000000u/services;
        phase+=hz;const int due=phase>=services;if(due)phase-=services;
        pal_phase+=50;const int pal=pal_phase>=services;if(pal)pal_phase-=services;
        g->simulation_draw=!catchup || (g->simulation_time.steps+1)%8==0;
        const unsigned old_enemy=((uint16_t)GAME_REF(Shape_w0_w2, enemy)->w0),old_ground=GAME_REF(Shape_w0_b3_b20_w6E, player)->b3&128;
        native_frontend_service(g,pal,due,now_us);
        if(pal)native_audio_advance(&g->audio,960,48000);
        const unsigned cursor=native_game_image.page.c4.vars.playback_bytes-native_game_image.page.c4.vars.recorder_start;
        if(cursor<=2045 && cursor>maximum)maximum=cursor;
        if(GAME_REF(Shape_w0, missile)->w0&0x40)launched=1;
        if(((uint16_t)GAME_REF(Shape_w0_w2, enemy)->w2)&0x1000)hit=1;
        if(hit && (old_enemy&0x40) && !(((uint16_t)GAME_REF(Shape_w0_w2, enemy)->w0)&0x40))removed=1;
        if(cursor>1500 && cursor<=2045) {
            if(!old_ground && (GAME_REF(Shape_w0_b3_b20_w6E, player)->b3&128)) {
                assert((GAME_REF(Shape_w0_b3_b20_w6E, player)->w0&0x40) && !(GAME_REF(Shape_w0_b3_b20_w6E, player)->w0&0x200) && !(GAME_REF(Shape_w0_b3_b20_w6E, player)->b20&2));
                landed=1;
            }
            if(landed && !GAME_REF(Shape_w0_b3_b20_w6E, player)->w6E) {
                assert((GAME_REF(Shape_w0_b3_b20_w6E, player)->w0&0x40) && !(GAME_REF(Shape_w0_b3_b20_w6E, player)->w0&0x200) && !(GAME_REF(Shape_w0_b3_b20_w6E, player)->b20&2));
                stopped=1;
            }
        }
        if(last_cursor==2045 && cursor<last_cursor)ended=1;
        last_cursor=cursor;
    }
    printf("services=%u flight=%u catchup=%d assisted=%d: samples=%u launch=%u hit=%u removed=%u landed=%u stopped=%u end=%u corrections=%u PAL=%u audio=%u violations=%u\n",
        services,hz,catchup,assisted,maximum,launched,hit,removed,landed,stopped,ended,corrections.corrections,
        g->ticks,g->audio.ticks,(unsigned)amiga_runtime_memory_violations());fflush(stdout);
    assert(maximum==2045 && launched && hit && removed && landed && stopped && ended);
    assert((GAME_REF(Shape_w0_b3_b20_w6E, player)->w0&0x40) && !(GAME_REF(Shape_w0_b3_b20_w6E, player)->w0&0x200) && !(GAME_REF(Shape_w0_b3_b20_w6E, player)->b20&2));
    assert(g->ticks==305*50 && g->audio.ticks==305*50);
    assert(!amiga_runtime_memory_violations() && !o->plane_accesses);
    /* The ordinary demo stage can already have begun its next recording. */
    if(assisted)assert(corrections.corrections && ended);
    amiga_runtime_memory_lock(0);native_clock_set_source(NULL,NULL);
    native_frontend_close(g);native_chunky_detach(o);free(w);free(o);free(g);
}
int main(int argc,char **argv) {
    assert((argc==3 || argc==6) && native_file_mkdir(argv[2]));
    if(argc==6)run(argv[1],argv[2],(unsigned)atoi(argv[3]),(unsigned)atoi(argv[4]),0,atoi(argv[5]));
    else {
        const unsigned rates[][2]={{50,25},{60,30},{50,50},{60,60}};
        for(unsigned i=0;i<4;++i)for(int catchup=0;catchup<2;++catchup)
            run(argv[1],argv[2],rates[i][0],rates[i][1],catchup,1);
    }
    return 0;
}
