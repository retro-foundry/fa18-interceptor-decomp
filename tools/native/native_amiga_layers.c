/* Platform isolation: empty task, real blank transfers, cockpit and HUD.
 * Transfer rates are not fresh world FPS. Run with hardware timing, no JIT.
 * Uses the production display backend and timer.device request lifecycle. */
#include "platform/amiga.h"
#include "platform/amiga_memory.h"
#include "platform/amiga_os.h"
/* Keep graphics.library's Text prototype distinct from cockpit/text.h. */
#define Text AmigaGraphicsText
#include <clib/graphics_protos.h>
#undef Text
#include <proto/graphics.h>
#undef Text /* The game also has a Text state type. */
#include "platform/frame_pacer.h"
#include "platform/fixed_step.h"
#include "platform/runtime_memory.h"
#include "render/chunky.h"
#include "render/widescreen.h"
#include "cockpit/hud.h"
#include "cockpit/cockpit.h"
#include "cockpit/hud_bars.h"
#include "game/clock.h"
#include "math/integer.h"
#include <exec/execbase.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <intuition/intuition.h>
#include <proto/exec.h>
#undef NOTIFY_CODE
#include "game/globals.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"

long __stack=262144;
static NativeAmigaClock clock_state;
static NativeAmigaVideo video;
static NativeFrontend *game;
static NativeChunky *output;
static NativeWidescreen *canvas;
static NativeTimeSample simulation_time;
static uint32_t simulation_us;
static unsigned time_phase,pal_phase;
static uint32_t colours[256];
static unsigned cockpit_page;
static NativeTimeSample read_time(void *context) {(void)context;return simulation_time;}
static uint32_t us(uint32_t ticks) {
    uint32_t remainder;return native_muldiv32(ticks,1000000u,clock_state.frequency,&remainder);
}
static void step_game(void) {
    uint32_t delta=16666;time_phase+=40;
    if(time_phase>=60) {time_phase-=60;++delta;}
    simulation_us+=delta;simulation_time.microseconds+=delta;
    if(simulation_time.microseconds>=1000000) {simulation_time.microseconds-=1000000;++simulation_time.seconds;}
    pal_phase+=50;const int pal=pal_phase>=60;if(pal) pal_phase-=60;
    native_frontend_step(game,pal,simulation_us);
    if(pal) native_audio_advance(&game->audio,960,48000);
}
static int layer(const char *name,unsigned frames,const uint8_t *pixels,int paced,int work) {
    FA18FramePacer images;FA18FixedStep services;
    const uint32_t start=native_amiga_clock_now();
    fa18_frame_pacer_init(&images,start,clock_state.frequency);
    fa18_frame_pacer_rate(&images,video.service_hz);
    fa18_fixed_step_init_rate(&services,start,clock_state.frequency,video.service_hz);
    uint32_t transfer=0,compute=0,max=0;unsigned waits=0,loops=0;
    const unsigned transfers=video.transfers,worlds=output->worlds;
    for(unsigned frame=0;frame<frames;) {
        ++loops;
        if(!native_amiga_video_events(&video,game)) return 0;
        if(SetSignal(0,SIGBREAKF_CTRL_C)&SIGBREAKF_CTRL_C) return 0;
        uint32_t now=native_amiga_clock_now();
        if(paced) {
            fa18_fixed_step_advance(&services,now);
            for(unsigned i=0;i<8 && services.pending;++i) (void)fa18_fixed_step_take(&services);
        }
        if(!paced || native_counter_reached(now,images.deadline)) {
            const uint32_t began=now;
            if(work==1 || work==3 || work==4) {
                /* Isolated full cockpit redraw on a frozen, reached demo pose.
                 * Source C0F138-C0F29E owners; no scene or physics advance. */
                NativeSimulationTime *previous=native_simulation_time_bind(&game->simulation_time);
                if(work==3) {request_cockpit_redraw();draw_panel_frame();draw_panel_image();}
                else {
                    if(work==4) request_cockpit_redraw();
                    (void)native_hud_draw((uint16_t)(native_game_image.page.c4.vars.u58DA.stream_skip+frame));
                }
                native_simulation_time_bind(previous);
            } else if(work==2) step_game();
            compute+=native_amiga_clock_now()-began;
            const uint32_t copying=native_amiga_clock_now();
            const uint8_t *indices=work?output->pages[work==2?game->displayed_page:cockpit_page]:pixels;
            if(!native_amiga_video_present(&video,indices,colours,0)) return 0;
            now=native_amiga_clock_now();transfer+=now-copying;
            if(now-began>max) max=now-began;
            ++frame;
            if(paced) fa18_frame_pacer_next(&images,now);
        }
        if(paced && frame<frames) {
            now=native_amiga_clock_now();
            uint32_t deadline=images.deadline;
            const uint32_t service_due=fa18_fixed_step_deadline(&services);
            if(native_counter_reached(deadline,service_due)) deadline=service_due;
            if(!native_counter_reached(now,deadline)) {
                if(native_amiga_clock_wait(&clock_state,deadline-now,
                    1UL<<video.window->UserPort->mp_SigBit)&SIGBREAKF_CTRL_C) return 0;
                ++waits;
            }
        }
    }
    const uint32_t elapsed=native_amiga_clock_now()-start;
    const unsigned rate100=elapsed/frames?clock_state.frequency*100u/(elapsed/frames):0;
    printf("layer=%s frames=%u elapsed_us=%lu rate=%u.%02u compute_us=%lu transfer_us=%lu max_us=%lu transfers=%u worlds=%u waits=%u loops=%u services=%lu\n",
        name,frames,(unsigned long)us(elapsed),rate100/100,rate100%100,
        (unsigned long)us(compute/frames),(unsigned long)us(transfer/frames),(unsigned long)us(max),
        video.transfers-transfers,output->worlds-worlds,waits,loops,(unsigned long)services.steps);
    fflush(stdout);return !amiga_runtime_memory_violations() && !output->plane_accesses;
}
static int timer_checks(void) {
    const LONG signal=AllocSignal(-1);if(signal<0) return 0;
    const uint32_t mask=1UL<<signal,ticks=clock_state.frequency/500;
    int ok=1;
    for(unsigned i=0;i<64;++i) {
        const uint32_t start=native_amiga_clock_now();
        ok&=native_amiga_clock_wait(&clock_state,ticks,mask)==0;
        ok&=native_amiga_clock_now()-start>=ticks;
        SetSignal(mask,mask);
        ok&=native_amiga_clock_wait(&clock_state,clock_state.frequency,mask)==mask;
    }
    SetSignal(SIGBREAKF_CTRL_C,SIGBREAKF_CTRL_C);
    ok&=native_amiga_clock_wait(&clock_state,clock_state.frequency,0)==SIGBREAKF_CTRL_C;
    ok&=native_amiga_clock_wait(&clock_state,0,0)==0;
    FreeSignal(signal);
    printf("timer_checks=%s completed=64 cancelled=65 zero_wait=1 break_signal=1\n",ok?"pass":"FAIL");
    fflush(stdout);return ok;
}
static int benchmark_main(int argc,char **argv) {
    if(argc!=4) {puts("DisplayLayers ADF SAVE-DIRECTORY FRAMES (60..600)");return 20;}
    char *end;const unsigned frames=(unsigned)strtoul(argv[3],&end,10);
    if(!*argv[3] || *end || frames<60 || frames>600) return 20;
    int opened=0,attached=0,result=20;char error[256];
    game=AllocVec(sizeof *game,MEMF_FAST|MEMF_CLEAR);
    output=AllocVec(sizeof *output,MEMF_FAST|MEMF_CLEAR);
    canvas=AllocVec(sizeof *canvas,MEMF_FAST|MEMF_CLEAR);
    if(!game || !output || !canvas || !native_amiga_clock_open(&clock_state)) goto done;
    printf("backend=%s eclock=%lu cache_flags=%08lx game_memory=%08lx pixels_memory=%08lx\n",
        NATIVE_AMIGA_LABEL,(unsigned long)clock_state.frequency,(unsigned long)CacheControl(0,0),
        (unsigned long)TypeOfMem(game),(unsigned long)TypeOfMem(output->pages));fflush(stdout);
    if(!native_amiga_video_open(&video,error,sizeof error)) {puts(error);goto done;}
    if(!timer_checks()) goto done;
    if(!native_frontend_open(game,argv[1],argv[2],error,sizeof error)) {puts(error);goto done;}
    opened=1;native_chunky_attach(game,output,canvas,game);attached=1;output->defer_publication=1;
    amiga_runtime_memory_lock(1);
    native_storage_bind(&game->storage);native_clock_set_source(read_time,NULL);
    colours[1]=0xffffff;
    if(!layer("empty-paced",frames,NULL,1,0) ||
       !layer("blank-raw",frames,output->pages[0],0,0) ||
       !layer("blank-paced",frames,output->pages[0],1,0)) goto done;
    uint32_t start=native_amiga_clock_now();
    for(unsigned i=0;i<frames;++i) WaitTOF();
    printf("vblank_waits=%u elapsed_us=%lu\n",frames,(unsigned long)us(native_amiga_clock_now()-start));fflush(stdout);
    game->flight_cadence.enabled=1;native_simulation_time_init(&game->simulation_time,60);
    native_frontend_start_demo(game);
    for(unsigned i=0;i<600;++i) {game->simulation_draw=1;step_game();}
    printf("pose physics=%u worlds=%u panel_visible=%d\n",game->simulation_time.steps,output->worlds,native_hud_panel_visible());fflush(stdout);
    if(!game->simulation_time.steps || !native_hud_panel_visible()) goto done;
    for(unsigned i=0;i<32;++i) {
        const unsigned c=game->palette[i];
        colours[i]=(((c>>8)&15)*17u<<16)|(((c>>4)&15)*17u<<8)|((c&15)*17u);
    }
    /* Both live pages begin empty; only source cockpit/HUD owners paint them. */
    memset(output->pages,0,sizeof output->pages);memset(output->materials,0,sizeof output->materials);
    cockpit_page=native_game_image.page.c4.vars.draw_page;
    request_cockpit_redraw();(void)native_hud_draw(native_game_image.page.c4.vars.u58DA.stream_skip);
    if(!layer("cockpit-cached-paced",frames,output->pages[cockpit_page],1,0) ||
       !layer("cockpit-art-raw",frames,NULL,0,3) ||
       !layer("cockpit-hud-raw",frames,NULL,0,1) ||
       !layer("cockpit-full-redraw-raw",frames,NULL,0,4) ||
       !layer("full-step-raw",frames,NULL,0,2)) goto done;
    result=0;
done:
    printf("result=%d violations=%lu planes=%u\n",result,(unsigned long)amiga_runtime_memory_violations(),output?output->plane_accesses:0);
    amiga_runtime_memory_lock(0);native_clock_set_source(NULL,NULL);
    if(opened) native_frontend_close(game);if(attached) native_chunky_detach(output);
    native_storage_bind(NULL);native_amiga_video_close(&video);native_amiga_clock_close(&clock_state);
    if(canvas) FreeVec(canvas);if(output) FreeVec(output);if(game) FreeVec(game);return result;
}

int main(int argc,char **argv) {return native_amiga_fast_main(benchmark_main,argc,argv);}
