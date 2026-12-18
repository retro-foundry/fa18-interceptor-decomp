/* Deterministic RTG core benchmark: identical 60 Hz steps and image schedule.
 * Run on an isolated AmigaOS/WinUAE setup; no JIT or wall-clock audio drift. */
#include "platform/amiga.h"
#include "render/chunky.h"
#include "render/widescreen.h"
#include "game/clock.h"
#include "game/image_pointers.h"
#include "flight/demo_corrections.h"
#include "assets/sha256.h"
#include "math/integer.h"
#include "platform/runtime_memory.h"
#include "platform/amiga_memory.h"
#include <exec/memory.h>
#include <proto/exec.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
long __stack=262144;
static NativeTimeSample simulation_time;
static NativeTimeSample clock_read(void *context) {(void)context;return simulation_time;}
static uint32_t microseconds(uint32_t ticks,const NativeAmigaClock *clock) {
    const uint32_t seconds=ticks/clock->frequency,remainder=ticks%clock->frequency;
    return seconds*1000000u+((remainder*clock->us_per_tick_q12)>>12);
}
static int benchmark_main(int argc,char **argv) {
    if(argc<4 || argc>7) {puts("RTG-Bench ADF SAVE-DIRECTORY DRAW-INTERVAL (1 or 8) [STATE-DUMP [PAL-TICKS [ASSISTED]]]");return 20;}
    char *end;unsigned interval=(unsigned)strtoul(argv[3],&end,10);
    if(!*argv[3] || *end || (interval!=1 && interval!=8)) return 20;
    unsigned pal_ticks=1000,assisted=0;
    if(argc>=6) {
        pal_ticks=(unsigned)strtoul(argv[5],&end,10);
        if(!*argv[5] || *end || !pal_ticks || pal_ticks>15000u)return 20;
    }
    if(argc==7) {
        if(strcmp(argv[6],"0") && strcmp(argv[6],"1"))return 20;
        assisted=argv[6][0]=='1';
    }
    NativeDemoCorrections corrections={0};
    int opened=0,attached=0,result=20;
    NativeFrontend *g=AllocVec(sizeof *g,MEMF_FAST|MEMF_CLEAR);
    NativeChunky *o=AllocVec(sizeof *o,MEMF_FAST|MEMF_CLEAR);
    NativeWidescreen *w=AllocVec(sizeof *w,MEMF_FAST|MEMF_CLEAR);
    uint8_t *snapshot=AllocVec(0x100000u,MEMF_FAST);
    NativeAmigaClock clock={0};char error[256];
    if(!g || !o || !w || !snapshot || !native_amiga_clock_open(&clock)) goto done;
    if(!native_frontend_open(g,argv[1],argv[2],error,sizeof error)) {puts(error);goto done;}
    opened=1;
    native_chunky_attach(g,o,w,g);attached=1;o->defer_publication=1;g->flight_cadence.enabled=1;
    if(assisted)g->demo_corrections=&corrections;
    native_simulation_time_init(&g->simulation_time,60);native_frontend_start_demo(g);
    native_clock_set_source(clock_read,NULL);amiga_runtime_memory_lock(1);
    unsigned phase=0,time_phase=0;uint32_t simulation_us=0,cost=0,max=0,draw_cost=0,skip_cost=0;
    unsigned draws=0,skips=0;
    const unsigned services=(pal_ticks*6u+4u)/5u;
    for(unsigned step=0;step<services;++step) {
        uint32_t delta=16666u;time_phase+=40u;
        if(time_phase>=60u) {time_phase-=60u;++delta;}
        simulation_us+=delta;simulation_time.microseconds+=delta;
        if(simulation_time.microseconds>=1000000u) {
            simulation_time.microseconds-=1000000u;++simulation_time.seconds;
        }
        phase+=50;const int pal=phase>=60;if(pal) phase-=60;
        g->simulation_draw=step%interval==interval-1;
        const unsigned worlds=o->worlds;
        const uint32_t start=native_amiga_clock_now();
        native_frontend_step(g,pal,simulation_us);
        const uint32_t elapsed=native_amiga_clock_now()-start;
        cost+=elapsed;if(elapsed>max) max=elapsed;
        if(o->worlds!=worlds) {draw_cost+=elapsed;++draws;}
        else if(g->simulation_time.steps) {skip_cost+=elapsed;++skips;}
        if(pal) native_audio_advance(&g->audio,960,48000);
    }
    amiga_runtime_memory_lock(0); /* All measured gameplay work is complete. */
    /* The typed image is a separate owner. Do not hash just its pointer and
     * low buffers, or omit half of the game state from the retained result. */
    memcpy(snapshot,g->storage.buffers,0x80000u);memcpy(snapshot+0x80000u,g->storage.source,0x80000u);
    char ram[65],normalized[65],pixels[65];amiga_sha256_hex(snapshot,0x100000u,ram);
    if(argc>=5) {
        const uint32_t bases[]={ (uint32_t)(uintptr_t)g->storage.buffers,(uint32_t)(uintptr_t)g->storage.source };
        FILE *state=fopen(argv[4],"wb");
        if(!state)goto done;
        const int saved=fwrite(bases,sizeof bases,1,state)==1 && fwrite(snapshot,0x100000u,1,state)==1;
        if(fclose(state) || !saved)goto done;
    }
    /* This diagnostic converts the known source pointer fields. Full state
     * verification also compares relocated words in the low buffer bank. */
    native_image_pointers_to_original(snapshot+0x80000u,0,0x80000u);
    amiga_sha256_hex(snapshot,0x100000u,normalized);
    amiga_sha256_hex(o->pages,sizeof o->pages,pixels);
    printf("fog=%d interval=%u pal=%u physics=%u worlds=%u us=%lu draw_mean_us=%lu skip_mean_us=%lu max_us=%lu eclock_hz=%lu cost_ticks=%lu ram=%s normalized_ram=%s pixels=%s violations=%lu planes=%u assisted=%u\n",
        g->fog_enabled,interval,g->ticks,g->simulation_time.steps,o->worlds,
        (unsigned long)microseconds(cost,&clock),
        (unsigned long)(draws?microseconds(draw_cost,&clock)/draws:0),
        (unsigned long)(skips?microseconds(skip_cost,&clock)/skips:0),
        (unsigned long)microseconds(max,&clock),(unsigned long)clock.frequency,(unsigned long)cost,ram,normalized,pixels,
        (unsigned long)amiga_runtime_memory_violations(),o->plane_accesses,assisted);
    /* Startup now follows the reconstructed frontend. Report its active-step
     * count rather than asserting the previous frontend's 752-step delay. */
    result=g->ticks==pal_ticks && g->simulation_time.steps && draws &&
        !amiga_runtime_memory_violations() && !o->plane_accesses?0:20;
done:
    amiga_runtime_memory_lock(0);native_clock_set_source(NULL,NULL);
    if(opened) native_frontend_close(g);if(attached) native_chunky_detach(o);
    native_storage_bind(NULL);native_amiga_clock_close(&clock);
    if(snapshot) FreeVec(snapshot);if(w) FreeVec(w);if(o) FreeVec(o);if(g) FreeVec(g);return result;
}

int main(int argc,char **argv) {return native_amiga_fast_main(benchmark_main,argc,argv);}
