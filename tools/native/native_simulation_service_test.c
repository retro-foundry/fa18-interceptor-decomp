/* Exercise the real frontend with independent service and simulation clocks.
 * The source speed/distance units provide an independent travel oracle. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/clock.h"
#include "game/globals.h"
#include "flight/flight.h"
#include "platform/fixed_step.h"
#include "platform/runtime_memory.h"
#include "platform/file_io.h"
#include "render/chunky.h"
#include "render/widescreen.h"
#include "assets/sha256.h"
#include "game/shapes.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tool_memory.h"
enum { SECONDS=30 };
static uint32_t now_us;
#ifdef FA18_AMIGA
static NativeTimeSample clock_read(void *context) {
    (void)context;return (NativeTimeSample){now_us/1000000u,now_us%1000000u};
}
#else
static uint64_t clock_read(void *context) {(void)context;return now_us;}
#endif
static char full_hashes[SECONDS][65];
static void run(const char *adf,const char *saves,unsigned service_hz,unsigned hz,int catchup) {
    NativeFrontend *g=calloc(1,sizeof *g);NativeChunky *o=calloc(1,sizeof *o);
    NativeWidescreen *w=calloc(1,sizeof *w);char error[256];assert(g && o && w);
    assert(native_frontend_open(g,adf,saves,error,sizeof error));
    g->fog_enabled=0;native_chunky_attach(g,o,w,g);o->defer_publication=1;
    g->flight_cadence.enabled=1;native_simulation_time_init(&g->simulation_time,hz);
    native_frontend_start_demo(g);now_us=0;native_clock_set_source(clock_read,NULL);
    FA18FixedStep services;fa18_fixed_step_init_rate(&services,37,3000000,service_hz);
    unsigned phase=0,scheduled=0,samples=0,moving=0;double distance=0,expected=0;
    const gaddr actor=CONTROL_RECORDS+512*10;
    amiga_runtime_memory_lock(1);
    for(unsigned step=1;step<=SECONDS*service_hz;++step) {
        fa18_fixed_step_advance(&services,37+step*(3000000/service_hz));
        assert(services.pending==1);const int pal=fa18_fixed_step_take(&services);
        phase+=hz;const int due=phase>=service_hz;if(due){phase-=service_hz;++scheduled;}
        now_us=(step/service_hz)*1000000u+(step%service_hz)*1000000u/service_hz;
        g->simulation_draw=!catchup || (g->simulation_time.steps+1)%8==0 || step==SECONDS*service_hz;
        int32_t before[3];for(unsigned k=0;k<3;++k)before[k]=rd_s32(GAME_ADDR(Shape_b1_l14_b62_w6E, actor, l14) + 4*k);
        const unsigned speed=GAME_REF(Shape_b1_l14_b62_w6E, actor)->w6E,kind=GAME_REF(Shape_b1_l14_b62_w6E, actor)->b62,active=GAME_REF(Shape_b1_l14_b62_w6E, actor)->b1&0x40;
        const unsigned physics=g->simulation_time.steps;
        native_frontend_service(g,pal,due,now_us);
        if(pal)native_audio_advance(&g->audio,960,48000);
        assert(g->simulation_time.steps-physics<=1);
        if(!due)assert(g->simulation_time.steps==physics);
        if(step%service_hz==0) {
            char hash[65];amiga_sha256_hex(&g->storage,sizeof g->storage,hash);
            const unsigned second=step/service_hz-1;
            if(catchup)assert(!strcmp(hash,full_hashes[second]));
            else strcpy(full_hashes[second],hash);
        }
        if(g->simulation_time.steps==physics || g->ticks<=600 || !active ||
           !(GAME_REF(Shape_b1_l14_b62_w6E, actor)->b1&0x40) || GAME_REF(Shape_b1_l14_b62_w6E, actor)->b62!=kind)continue;
        double square=0;for(unsigned k=0;k<3;++k) {
            const double delta=(int32_t)(rd_u32(GAME_ADDR(Shape_b1_l14_b62_w6E, actor, l14) + 4*k)-(uint32_t)before[k]);square+=delta*delta;
        }
        const double metres=sqrt(square)*5/1024*.3048;
        if(!speed || metres>200)continue;
        distance+=metres;expected+=(speed/12.0)*1852/3600/hz;
        ++samples;moving+=square>0;
    }
    assert(scheduled==SECONDS*hz && !phase);
    assert(g->ticks==SECONDS*50 && g->audio.ticks==SECONDS*50);
    assert(g->audio.sample_frames==SECONDS*48000);
    assert(samples>hz*10 && moving>samples*.95);
    assert(distance/expected>.98 && distance/expected<1.02);
    assert(!amiga_runtime_memory_violations() && !o->plane_accesses);
    printf("services=%u simulation=%u catchup=%d: PAL=%u audio=%u physics=%u travel_ratio=%.6f; %u moving samples\n",
        service_hz,hz,catchup,g->ticks,g->audio.ticks,g->simulation_time.steps,distance/expected,moving);
    amiga_runtime_memory_lock(0);native_clock_set_source(NULL,NULL);
    native_frontend_close(g);native_chunky_detach(o);free(w);free(o);free(g);
}
int main(int argc,char **argv) {
    assert(argc==3);assert(native_file_mkdir(argv[2]));
    const unsigned rates[][2]={{50,25},{60,30},{50,30},{50,50},{60,60}};
    for(unsigned i=0;i<sizeof rates/sizeof *rates;++i) {
        run(argv[1],argv[2],rates[i][0],rates[i][1],0);
        run(argv[1],argv[2],rates[i][0],rates[i][1],1);
    }
    puts("Independent30/50/60Hz simulation: exact PAL/audio, live travel and complete catch-up RAM samples passed");
    return 0;
}
