/* Native AmigaOS entry. Live game rendering, hardware-selected loop cadence,
 * and ordinary Paula audio; original gameplay time remains independent of
 * PAL/NTSC/RTG display cadence. */
#include "platform/amiga.h"
#include "platform/amiga_alarm.h"
#include "platform/counter.h"
#include "platform/amiga_os.h"
#include "platform/amiga_memory.h"
#include "platform/fixed_step.h"
#include "platform/frame_pacer.h"
#include "platform/runtime_memory.h"
#include "platform/cooperative.h"
#include "game/clock.h"
#include "flight/flight.h"
#include "flight/demo_corrections.h"
#include "render/extended.h"
#include "render/chunky.h"
#include "assets/sha256.h"
#include <exec/execbase.h>
#include <exec/memory.h>
#include <dos/dosextens.h>
#include <intuition/intuition.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include "game/globals.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

long __stack=262144;
typedef struct {
    NativeFrontend *game;
    NativeDemoCorrections demo_corrections;
    NativeWidescreen *canvas;
    NativeChunky *chunky;
    NativeAmigaVideo video;
    NativeAmigaClock clock;
    NativeAmigaAlarm audio_alarm;
    NativeAmigaAudio audio;
    FILE *log;
    int game_open,console,profile;
    NativeCounter tick_cost[3],max_tick_cost;
    NativeCounter flight_started,flight_elapsed;
    unsigned flight_worlds,world_images,transferred_worlds;
    int flight_active;
    NativeCounter profile_window_start,profile_previous_image,profile_max_gap;
    unsigned profile_window_images,profile_min_images,profile_windows;
    unsigned profile_min_tick,profile_max_gap_tick;
    int profile_has_image;
    FA18FixedStep audio_step;
    NativeCounter audio_due,simulation_us;
    unsigned sound;
    uint32_t simulation_seconds,simulation_fraction,simulation_period,simulation_remainder,simulation_phase;
    unsigned flight_phase;
} AmigaApplication;
static AmigaApplication app;
enum { AMIGA_PROFILE_DETAILED=1, AMIGA_PROFILE_FPS=2 };
static void log_message(const char *format,...) {
    va_list args;
    if(app.log) {va_start(args,format);vfprintf(app.log,format,args);va_end(args);fflush(app.log);}
    if(app.console) {va_start(args,format);vfprintf(stdout,format,args);va_end(args);fflush(stdout);}
}
static void cleanup(void) {
    native_cooperative_set(NULL,NULL);
    amiga_runtime_memory_lock(0);
    native_amiga_alarm_close(&app.audio_alarm);
    native_amiga_audio_close(&app.audio);native_amiga_video_close(&app.video);native_amiga_clock_close(&app.clock);
    if(app.game_open) {native_frontend_close(app.game);app.game_open=0;}
    if(app.chunky) {native_chunky_detach(app.chunky);FreeVec(app.chunky);app.chunky=NULL;}
    if(app.game) {FreeVec(app.game);app.game=NULL;}
    if(app.canvas) {FreeVec(app.canvas);app.canvas=NULL;}
    if(app.log) {fclose(app.log);app.log=NULL;}
}
static int number(const char *text,unsigned *out,unsigned minimum,unsigned maximum) {
    char *end;const unsigned long value=strtoul(text,&end,10);
    if(!*text || *end || value<minimum || value>maximum) return 0;*out=(unsigned)value;return 1;
}
static int write_data(const char *path,const NativeFrontend *g) {
    FILE *file=fopen(path,"wb");if(!file) return 0;
    const int ok=fwrite(g->storage.buffers,1,sizeof g->storage.buffers,file)==sizeof g->storage.buffers &&
        fwrite(g->storage.source,1,0x80000,file)==0x80000;
    return fclose(file)==0 && ok;
}
static int pal_tick(int sound) {
    const NativeCounter start=app.profile==AMIGA_PROFILE_DETAILED?native_amiga_clock_now():0;
    native_frontend_tick(app.game);
    const NativeCounter frontend=app.profile==AMIGA_PROFILE_DETAILED?native_amiga_clock_now():0;
    if(sound && !native_amiga_audio_update(&app.audio,&app.game->audio)) return 0;
    const NativeCounter output=app.profile==AMIGA_PROFILE_DETAILED?native_amiga_clock_now():0;
    native_audio_advance(&app.game->audio,NATIVE_AMIGA_AUDIO_FRAMES,NATIVE_AMIGA_AUDIO_RATE);
    if(app.profile==AMIGA_PROFILE_DETAILED) {
        const NativeCounter end=native_amiga_clock_now();
        app.tick_cost[0]+=frontend-start;app.tick_cost[1]+=output-frontend;app.tick_cost[2]+=end-output;
        if(end-start>app.max_tick_cost) app.max_tick_cost=end-start;
    }
    return !app.audio.failed && !amiga_runtime_memory_violations();
}
static NativeTimeSample simulation_clock(void *context) {
    (void)context;return (NativeTimeSample){app.simulation_seconds,app.simulation_fraction};
}
static uint32_t microseconds(uint32_t ticks) {
    const uint32_t seconds=ticks/app.clock.frequency,remainder=ticks%app.clock.frequency;
    return seconds*1000000u+((remainder*app.clock.us_per_tick_q12)>>12);
}
static void profile_complete_windows(NativeCounter now) {
    while(native_counter_reached(now,app.profile_window_start+app.clock.frequency)) {
        if(!app.profile_windows || app.profile_window_images<app.profile_min_images) {
            app.profile_min_images=app.profile_window_images;
            app.profile_min_tick=app.game->ticks;
        }
        ++app.profile_windows;
        app.profile_window_images=0;
        app.profile_window_start+=app.clock.frequency;
    }
}
static void profile_world_image(NativeCounter now) {
    profile_complete_windows(now);
    ++app.profile_window_images;
    if(app.profile_has_image) {
        const NativeCounter gap=now-app.profile_previous_image;
        if(gap>app.profile_max_gap) {
            app.profile_max_gap=gap;
            app.profile_max_gap_tick=app.game->ticks;
        }
    }
    app.profile_previous_image=now;
    app.profile_has_image=1;
}
static void audio_service(void *context) {
    (void)context;
    /* Raster checkpoints test a timer reply instead of reading the CIA-backed
     * EClock. Keep audio work and its complete clock debt in task context. */
    if(app.audio.failed || !native_amiga_alarm_ready(&app.audio_alarm))return;
    const NativeCounter now=native_amiga_clock_now();
    if(!native_counter_reached(now,app.audio_due)) {
        native_amiga_alarm_arm(&app.audio_alarm,app.audio_due);return;
    }
    fa18_fixed_step_advance(&app.audio_step,now);
    /* The task keeps all music clock debt. Raster checkpoints normally service
     * one tick; a bounded batch also handles disk/debugger pauses cooperatively. */
    for(unsigned i=0;i<8 && app.audio_step.pending;++i) {
        (void)fa18_fixed_step_take(&app.audio_step);
        const NativeCounter start=app.profile==AMIGA_PROFILE_DETAILED?native_amiga_clock_now():0;
        native_audio_tick(&app.game->audio);
        if(app.sound && !native_amiga_audio_update(&app.audio,&app.game->audio)) return;
        const NativeCounter output=app.profile==AMIGA_PROFILE_DETAILED?native_amiga_clock_now():0;
        native_audio_advance(&app.game->audio,NATIVE_AMIGA_AUDIO_FRAMES,NATIVE_AMIGA_AUDIO_RATE);
        if(app.profile==AMIGA_PROFILE_DETAILED) {
            app.tick_cost[1]+=output-start;
            app.tick_cost[2]+=native_amiga_clock_now()-output;
        }
    }
    app.audio_due=app.audio_step.pending?now:
        now+(app.clock.frequency-app.audio_step.remainder+49)/50;
    if(!app.audio_step.pending)native_amiga_alarm_arm(&app.audio_alarm,app.audio_due);
}
static int game_main(int argc,char **argv) {
    const char *adf="PROGDIR:fa18.adf",*saves="PROGDIR:saves",*log=NATIVE_AMIGA_LOG,*data=NULL;
    unsigned render_hz=0,display_hz=0,frames=0;
    const char *lockstep=NULL;
    int demo=0,headless=0,sound=1,result=20;
    app.console=argc!=0;
    for(int i=1;i<argc;++i) {
        if(!strcmp(argv[i],"--demo")) demo=1;
        else if(!strcmp(argv[i],"--headless")) {headless=1;sound=0;}
        else if(!strcmp(argv[i],"--no-audio")) sound=0;
        else if(!strcmp(argv[i],"--profile")) app.profile=AMIGA_PROFILE_DETAILED;
        else if(!strcmp(argv[i],"--fps-profile")) app.profile=AMIGA_PROFILE_FPS;
        else if(!strcmp(argv[i],"--help")) {
            puts("FA18-" NATIVE_AMIGA_LABEL " [--demo] [--adf FILE] [--save-dir DIR] [--display-hz 50|60 (RTG)] [--render-hz 1..60] [--no-audio] [--profile|--fps-profile] [--frames N] [--headless --frames N] [--log FILE] [--data-out FILE]\n320x200 indexed Amiga display, original artwork at 1:1. Graphics Options enables fog. Ctrl-C exits. Original Shift-Esc/menu controls are preserved.");return 0;
        } else if(i+1<argc && !strcmp(argv[i],"--lockstep")) {lockstep=argv[++i];sound=0;}
        else if(i+1<argc && !strcmp(argv[i],"--adf")) adf=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--save-dir")) saves=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--log")) log=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--data-out")) data=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--display-hz") && number(argv[i+1],&display_hz,50,60) && (display_hz==50 || display_hz==60)) ++i;
        else if(i+1<argc && !strcmp(argv[i],"--render-hz") && number(argv[i+1],&render_hz,1,60)) ++i;
        else if(i+1<argc && !strcmp(argv[i],"--frames") && number(argv[i+1],&frames,1,10000000)) ++i;
        else {fprintf(stderr,"Invalid Amiga argument: %s\n",argv[i]);return 20;}
    }
    if(headless && !frames) {fputs("Headless diagnostics require --frames N\n",stderr);return 20;}
    if(headless && app.profile) {fputs("EClock profiling requires the display loop\n",stderr);return 20;}
#if defined(FA18_AMIGA_AGA040) || defined(FA18_AMIGA_AGA060)
    if(display_hz) {fputs("AGA uses the native PAL/NTSC display rate\n",stderr);return 20;}
#endif
    if(display_hz && (headless || lockstep)) {fputs("--display-hz requires normal RTG display timing\n",stderr);return 20;}
    atexit(cleanup);
    /* vbcc's startup owns DOSBase and closes it after C shutdown. */
    if(!DOSBase || DOSBase->dl_lib.lib_Version<37) return 20;
    app.log=fopen(log,"w");if(!app.log) {fprintf(stderr,"Cannot create Amiga log: %s\n",log);return 20;}
    log_message("F/A-18 Interceptor native Amiga " NATIVE_AMIGA_LABEL "; " NATIVE_AMIGA_CPU ", no FPU required; SDL/CPU emulation: none\n");
    const int emu68=OpenResource("devicetree.resource")!=NULL;
    if(emu68) log_message("Emu68 resource detected\n");
#if defined(FA18_AMIGA_AGA060) || defined(FA18_AMIGA_RTG060)
    if(!(SysBase->AttnFlags&AFF_68060) && !(emu68 && (SysBase->AttnFlags&AFF_68040))) {
#elif defined(FA18_AMIGA_AGA040) || defined(FA18_AMIGA_RTG040)
    if(!(SysBase->AttnFlags&AFF_68040)) {
#else
    if(!(SysBase->AttnFlags&AFF_68020)) {
#endif
        log_message("This build requires a " NATIVE_AMIGA_CPU " CPU\n");return 20;
    }
    app.game=AllocVec(sizeof *app.game,MEMF_FAST|MEMF_CLEAR);
    if(!app.game) {log_message("Cannot reserve game state in Fast RAM\n");return 20;}
    char error[512];
    if(!native_frontend_open(app.game,adf,saves,error,sizeof error)) {log_message("%s\n",error);return 20;}
    app.game_open=1;
    if(!headless) {
        app.canvas=AllocVec(sizeof *app.canvas,MEMF_FAST|MEMF_CLEAR);
        if(!app.canvas) {log_message("Cannot reserve 320x200 fog canvas in Fast RAM\n");return 20;}
        app.chunky=AllocVec(sizeof *app.chunky,MEMF_FAST|MEMF_CLEAR);
        if(!app.chunky) {log_message("Cannot reserve indexed page owner in Fast RAM\n");return 20;}
        native_chunky_attach(app.game,app.chunky,app.canvas,app.game);
        app.chunky->defer_publication=1; /* The display uses these pages directly. */
        /* The startup splash is already decoded into indices. It is not
         * drawn into the live pages by a later game tick while title-held. */
        const unsigned title_page=app.game->displayed_page;
        amiga_runtime_copy(app.chunky->pages[title_page],app.game->indices,NATIVE_CHUNKY_BYTES);
        amiga_runtime_copy(app.chunky->materials[title_page],app.game->indices,NATIVE_CHUNKY_BYTES);
        native_chunky_changed(app.chunky,title_page);
        if(!native_amiga_video_open(&app.video,error,sizeof error)) {log_message("%s\n",error);return 20;}
        if(display_hz) app.video.service_hz=display_hz;
        if(!native_amiga_clock_open(&app.clock)) {log_message("Cannot open timer.device UNIT_ECLOCK\n");return 20;}
        if(lockstep) {native_amiga_clock_lockstep(lockstep,app.clock.frequency);app.video.service_hz=50;render_hz=50;}
        if(!native_amiga_alarm_open(&app.audio_alarm)) {log_message("Cannot open timer.device audio alarm\n");return 20;}
        if(sound && !native_amiga_audio_open(&app.audio,error,sizeof error)) {log_message("%s\n",error);return 20;}
        if(sound) {app.game->audio.observe=native_amiga_audio_event;app.game->audio.observe_context=&app.audio;}
    }
    app.game->flight_cadence.enabled=!headless;
    /* Lockstep runs the original's unscaled update, once per grant from the driver (when the original completes a
     * frame), not the time-scaled flight of the shipping build. */
    if(lockstep) {char path[160];snprintf(path,sizeof path,"%s/stderr.txt",lockstep);freopen(path,"w",stderr);setvbuf(stderr,NULL,_IONBF,0);}
    extern int native_exact_raster;
    if(lockstep) {app.game->flight_cadence.external=1;native_exact_raster=1;}
    if(!headless && !lockstep) native_simulation_time_init(&app.game->simulation_time,
        NATIVE_AMIGA_SIMULATION_HZ(app.video.service_hz));
    if(!headless) app.game->demo_corrections=&app.demo_corrections;
    native_clock_set_source(NULL,NULL);
    if(demo) native_frontend_start_demo(app.game);
    const char *video_description=NATIVE_AMIGA_VIDEO_DESCRIPTION;
#if !defined(FA18_AMIGA_AGA040) && !defined(FA18_AMIGA_AGA060)
    if(app.video.backend) video_description="Fast RAM RTG presentation";
#endif
    log_message("Startup ready; game %lu bytes; indexed " NATIVE_AMIGA_LABEL " %ux%u; 320x200 artwork; %s\n",
        (unsigned long)sizeof *app.game,app.video.width,app.video.height,video_description);
    if(!headless) {
        if(!render_hz) render_hz=app.game->simulation_time.rate;
        log_message("Presentation: %u Hz, no interpolation; simulation %u Hz; PAL services/audio 50 Hz; fog canvas %lu bytes; " NATIVE_AMIGA_LABEL " 256 colours\n",
            render_hz,app.game->simulation_time.rate,(unsigned long)sizeof *app.canvas);
    }
    log_message("Starting %s; audio %s\n",demo?"demo":"menus",sound?"Paula/audio.device":"disabled explicitly/diagnostic");
    {
        int stack_probe;void *heap=malloc(16);
        const unsigned code=TypeOfMem((APTR)game_main),globals=TypeOfMem(&app),stack=TypeOfMem(&stack_probe);
        const unsigned assets=TypeOfMem(app.game->disk.image),heap_type=TypeOfMem(heap);
        const unsigned pages=app.chunky?TypeOfMem(app.chunky):MEMF_FAST;
        log_message("CPU memory: code %lx, globals %lx, stack %lx, assets %lx, heap %lx, indexed pages %lx; Fast RAM required\n",
            (unsigned long)code,(unsigned long)globals,(unsigned long)stack,(unsigned long)assets,(unsigned long)heap_type,(unsigned long)pages);
        free(heap);
        if(!(code&globals&stack&assets&heap_type&pages&MEMF_FAST)) {
            log_message("CPU memory is not entirely in Fast RAM\n");return 20;
        }
    }
    FA18FixedStep step={0};FA18FramePacer images={0};NativeCounter started=0;
    unsigned presented=0,fog_images=0,presented_worlds=0,catchup_skipped=0;int picture_fog=0;
    unsigned transferred_page=2;uint32_t transferred_revision=0;int transferred_fog=-1;
    if(app.profile==AMIGA_PROFILE_FPS)log_message("FPS-only profile: detailed CPU timers disabled\n");
    NativeCounter game_cost=0,transfer_cost=0;
    if(!headless) {
        started=native_amiga_clock_now();fa18_fixed_step_init_rate(&step,started,app.clock.frequency,app.video.service_hz);
        fa18_frame_pacer_init(&images,started,app.clock.frequency);fa18_frame_pacer_rate(&images,render_hz);
        app.sound=sound;app.game->audio.external_service=1;
        app.simulation_period=1000000u/app.video.service_hz;
        app.simulation_remainder=1000000u%app.video.service_hz;
        fa18_fixed_step_init_rate(&app.audio_step,started,app.clock.frequency,50);
        app.audio_due=started+(app.clock.frequency+49)/50;
        native_amiga_alarm_arm(&app.audio_alarm,app.audio_due);
        native_clock_set_source(simulation_clock,NULL);
        /* audio_service touches audio state, samples and timer/Paula requests;
         * it neither observes render buffers nor changes geometry/binding. */
        if(lockstep)native_cooperative_set_nonrendering(audio_service,NULL);
        else {
            struct List *replies=&app.audio_alarm.port->mp_MsgList;
            native_cooperative_set_nonrendering_timer(audio_service,NULL,&app.audio_alarm.armed,
                &replies->lh_Head,(const struct Node *)&replies->lh_Tail);
        }
    }
    /* At full RTG cadence retain a completed world until its presentation.
     * When service debt accumulates, advance intermediate physics without
     * rasterizing those states. The final step in each bounded slice draws. */
#if defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_RTG060)
    const int preserve_worlds=!headless && render_hz>=app.game->simulation_time.rate;
#else
    const int preserve_worlds=0;
#endif
    uint32_t original_palette[256]={0};
    uint16_t source_palette[32];
    int original_palette_valid=0;
    amiga_runtime_memory_lock(1);int running=1;
    while(running && ((!frames || app.game->ticks<frames) ||
          (preserve_worlds && app.chunky->worlds!=presented_worlds))) {
        if(headless) {
            if(!pal_tick(0)) {log_message("Native tick/audio or allocation guard failed\n");goto done;}
            continue;
        }
        running=native_amiga_video_events(&app.video,app.game);
        if(lockstep) {
            extern uint8_t native_lockstep_pages[];extern int native_lockstep_pages_pending;
            if(native_lockstep_pages_pending && app.chunky) {   /* the original's bitmap pages at the start of lockstep */
                extern uint8_t native_lockstep_shown[];extern int native_lockstep_shown_valid;
                native_lockstep_pages_pending=0;
                for(unsigned slot=0;slot<2;++slot) for(unsigned y=0;y<200;++y) for(unsigned x=0;x<320;++x) {
                    const unsigned page=app.game->displayed_page^slot;
                    unsigned index=0;
                    for(unsigned c=0;c<4;++c)
                        if(native_lockstep_pages[(slot*4+c)*8000u+y*40u+(x>>3)]&(0x80u>>(x&7))) index|=1u<<(3-c);
                    app.chunky->pages[page][y*320u+x]=(uint8_t)index;app.chunky->materials[page][y*320u+x]=(uint8_t)index;
                }
                native_chunky_changed(app.chunky,0);native_chunky_changed(app.chunky,1);
                memcpy(native_lockstep_shown,app.chunky->pages[app.game->displayed_page],320*200);native_lockstep_shown_valid=1;
                {extern int native_lockstep_hold;native_lockstep_hold=1;}   /* until the host says the first frames are over */
            }
        }
        if(lockstep) {app.game->lockstep_stage=native_amiga_clock_lockstep_stage();app.game->flight_cadence.granted=native_amiga_clock_lockstep_grants();native_amiga_clock_lockstep_screen(native_frontend_screen(app.game));}
        if(SetSignal(0,SIGBREAKF_CTRL_C)&SIGBREAKF_CTRL_C) running=0;
        if(!running) break;
        audio_service(NULL);
        NativeCounter now=native_amiga_clock_now();fa18_fixed_step_advance(&step,now);
        /* Retain service debt, but return to Intuition after a bounded catch-up
         * slice. An unbounded loop can monopolise the task after a debugger,
         * disk or RTG stall, making an otherwise static title unresponsive. */
        const NativeCounter game_start=app.profile==AMIGA_PROFILE_DETAILED?native_amiga_clock_now():0;
        for(unsigned service=0;service<8 && step.pending && (!frames || app.game->ticks<frames) &&
            (app.chunky->worlds==presented_worlds ||
             (!preserve_worlds && !native_counter_reached(now,images.deadline)));++service) {
            const int pal=fa18_fixed_step_take(&step);
            uint32_t delta=app.simulation_period;
            app.simulation_phase+=app.simulation_remainder;
            if(app.simulation_phase>=app.video.service_hz) {app.simulation_phase-=app.video.service_hz;++delta;}
            app.simulation_us+=delta;app.simulation_fraction+=delta;
            if(app.simulation_fraction>=1000000u) {app.simulation_fraction-=1000000u;++app.simulation_seconds;}
            /* Keep every pending step. Under overload, drawing the first
             * overdue state would spend another display period on stale work.
             * Draw the latest due state, or the last step of a bounded slice,
             * so simulation and the independent Paula clock can catch up. */
            const NativeCounter service_started=native_amiga_clock_now();
            const int last_due=!step.pending || service==1 ||
                (frames && pal && app.game->ticks+1>=frames);
            app.game->simulation_draw=last_due &&
                (preserve_worlds || native_counter_reached(service_started,images.deadline));
            /* The final pending step owns the latest available state. If no
             * further simulation service precedes the image deadline, prepare
             * it now rather than display the previous world at that deadline. */
            if(last_due && !app.game->simulation_draw && !step.pending)
                app.game->simulation_draw=native_counter_reached(fa18_fixed_step_deadline(&step),images.deadline);
            const unsigned worlds=app.chunky->worlds;
            const NativeCounter start=app.profile==AMIGA_PROFILE_DETAILED?native_amiga_clock_now():service_started;
            const unsigned physics=app.game->simulation_time.steps;
            /* PAL services keep their independent 50 Hz clock. */
            app.flight_phase+=app.game->simulation_time.rate;
            const int simulation_due=app.flight_phase>=app.video.service_hz;
            if(simulation_due) app.flight_phase-=app.video.service_hz;
            native_frontend_service(app.game,pal,simulation_due,app.simulation_us);
            if(app.profile) {
                if(app.profile==AMIGA_PROFILE_DETAILED) {
                    const NativeCounter cost=native_amiga_clock_now()-start;
                    app.tick_cost[0]+=cost;if(cost>app.max_tick_cost) app.max_tick_cost=cost;
                }
                const int active=app.game->simulation_time.steps!=physics;
                if(active && !last_due) ++catchup_skipped;
                if(active && !app.flight_active) {
                    app.flight_started=start;app.flight_active=1;app.transferred_worlds=worlds;
                    app.profile_window_start=start;app.profile_window_images=0;app.profile_has_image=0;
                }
                if(!active && app.flight_active) {
                    profile_complete_windows(start);
                    app.flight_elapsed+=start-app.flight_started;app.flight_active=0;
                }
                if(active) app.flight_worlds+=app.chunky->worlds-worlds;
            }
            if(app.chunky->worlds!=worlds) picture_fog=app.canvas->atmosphere.active!=0;
            audio_service(NULL);
            if(app.audio.failed || amiga_runtime_memory_violations()) {
                log_message("Paula I/O or project allocation guard failed\n");goto done;
            }
            /* Draining eight costly scene/HUD updates before displaying one
             * world starves presentation under sustained simulation debt. */
            if(app.chunky->worlds!=worlds) break;
        }
        now=native_amiga_clock_now();if(app.profile==AMIGA_PROFILE_DETAILED)game_cost+=now-game_start;
        if(native_counter_reached(now,images.deadline)) {
            const NativeFrontend *picture=app.game;
            const NativeCounter transfer_start=app.profile==AMIGA_PROFILE_DETAILED?native_amiga_clock_now():0;
            if(!native_flight_enabled(app.game)) picture_fog=0;
            const unsigned page=picture->displayed_page;
            const int fog=picture_fog;
            const uint32_t revision=app.chunky->revision[page];
            const int changed=transferred_page!=page || transferred_revision!=revision || transferred_fog!=fog;
            const uint8_t *indices=changed?app.chunky->pages[page]:NULL;
            /* Lockstep: the picture on show is the one before the last update (frontend.c): the original puts an update's
             * picture on its screen after the next iteration has run. */
            extern uint8_t native_lockstep_shown[];extern int native_lockstep_shown_valid;
            if(lockstep && native_lockstep_shown_valid) indices=native_lockstep_shown;
            const uint32_t *colours=app.canvas->atmosphere.palette;
            extern uint16_t native_lockstep_palette[];extern int native_lockstep_palette_pending;
            if(lockstep && native_lockstep_palette_pending) {native_lockstep_palette_pending=0;for(unsigned i=0;i<32;++i) app.game->palette[i]=native_lockstep_palette[i];}
            if(!fog) {
                if(!original_palette_valid || memcmp(source_palette,picture->palette,sizeof source_palette)) {
                    memcpy(source_palette,picture->palette,sizeof source_palette);
                    for(unsigned i=0;i<32;++i) {
                        const unsigned c=source_palette[i];
                        original_palette[i]=(((c>>8)&15)*17u<<16)|(((c>>4)&15)*17u<<8)|((c&15)*17u);
                    }
                    original_palette_valid=1;
                    colours=original_palette;
                } else if(!app.video.palette_valid || transferred_fog!=fog) {
                    colours=original_palette;
                } else colours=NULL;
            }
            if(!native_amiga_video_present(&app.video,indices,colours,fog)) {log_message("Amiga display transfer failed\n");goto done;}
            transferred_page=page;transferred_revision=revision;transferred_fog=fog;
            if(app.profile==AMIGA_PROFILE_DETAILED)transfer_cost+=native_amiga_clock_now()-transfer_start;
            fog_images+=fog;
            const NativeCounter presented_at=native_amiga_clock_now();
            if(app.profile && indices) {
                if(app.flight_active && app.chunky->worlds!=app.transferred_worlds) {
                    ++app.world_images;
                    profile_world_image(presented_at);
                }
                app.transferred_worlds=app.chunky->worlds;
            }
            /* A world prepared ahead of its image deadline must be presented
             * before another due simulation step can overwrite it. */
            presented_worlds=app.chunky->worlds;
            ++presented;
            fa18_frame_pacer_next(&images,presented_at);
            audio_service(NULL);
        }
        if(app.audio.failed || amiga_runtime_memory_violations()) {
            log_message("Paula I/O or project allocation guard failed\n");goto done;
        }
        /* Paula replies are reaped by its PAL owner. Waiting on its port here
         * wakes this task without consuming the reply and defeats the timer
         * yield. The separate audio alarm wakes us at its music deadline;
         * Intuition and Ctrl-C remain the interactive wake sources. */
        uint32_t signals=(1UL<<app.video.window->UserPort->mp_SigBit)|(1UL<<app.audio_alarm.port->mp_SigBit);
        /* Exec wakes us for Intuition, Ctrl-C or the earliest image, service
         * or music deadline. Keep overdue work running; do not arm zero-time
         * requests or poll a CIA timer every 2 ms between 50/60 Hz services. */
        NativeCounter deadline=images.deadline;
        const NativeCounter service_due=fa18_fixed_step_deadline(&step);
        if((!preserve_worlds || app.chunky->worlds==presented_worlds) &&
           native_counter_reached(deadline,service_due)) deadline=service_due;
        if(native_counter_reached(deadline,app.audio_due)) deadline=app.audio_due;
        now=native_amiga_clock_now();
        if(!native_counter_reached(now,deadline) &&
           (native_amiga_clock_wait(&app.clock,deadline-now,signals)&SIGBREAKF_CTRL_C)) running=0;
    }
    result=0;
done:
    if(app.profile && app.flight_active) {
        const NativeCounter ended=native_amiga_clock_now();
        profile_complete_windows(ended);
        app.flight_elapsed+=ended-app.flight_started;app.flight_active=0;
    }
    native_cooperative_set(NULL,NULL);native_clock_set_source(NULL,NULL);
    /* Populate the diagnostic bitmap once, rather than copying 64 KB per
     * simulation step when the display already reads the live indexed page. */
    if(app.chunky) native_chunky_publish(app.game);
    amiga_runtime_memory_lock(0);
    if(!headless) {
        const NativeCounter elapsed=native_amiga_clock_now()-started;
        const unsigned fps100=presented && elapsed/presented?(app.clock.frequency*100u)/(elapsed/presented):0;
        log_message("Presentation completed: %u deadlines, %u.%02u Hz; service steps %lu; game ticks %u; interpolation disabled\n",
            presented,fps100/100,fps100%100,(unsigned long)step.steps,app.game->ticks);
        log_message("Fog: %s; %u atmosphere images; indexed palette 256 entries\n",
            app.game->fog_enabled?"on":"off",fog_images);
        if(app.profile==AMIGA_PROFILE_DETAILED && presented) log_message("Mean presentation cost: game services/scene/HUD %lu us, " NATIVE_AMIGA_LABEL " %lu us\n",
            (unsigned long)(microseconds(game_cost/presented)),
            (unsigned long)(microseconds(transfer_cost/presented)));
        log_message(NATIVE_AMIGA_LABEL ": direct indexed pages; %u world draws; renderer bitplane accesses %u; page owner %lu bytes\n",
            app.chunky->worlds,app.chunky->plane_accesses,(unsigned long)sizeof *app.chunky);
        log_message("Display work: %u pixel transfers, %u palette loads, %u bitmap publications; unchanged images retain the displayed bitmap\n",
            app.video.transfers,app.video.palette_loads,app.chunky->publishes);
        log_message("Simulation: %u complete flight steps at %u Hz; music ticks %u at 50 Hz\n",
            app.game->simulation_time.steps,app.game->simulation_time.rate,app.game->audio.ticks);
        if(app.profile) log_message("Catch-up: %u intermediate flight rasterizations skipped\n",catchup_skipped);
        if(app.profile==AMIGA_PROFILE_DETAILED && app.game->ticks) log_message("Profile per PAL game tick: frontend %lu us, Paula controls %lu us, audio clock/requests %lu us; longest frontend step %lu us\n",
            (unsigned long)(microseconds(app.tick_cost[0]/app.game->ticks)),
            (unsigned long)(microseconds(app.tick_cost[1]/app.game->ticks)),
            (unsigned long)(microseconds(app.tick_cost[2]/app.game->ticks)),
            (unsigned long)(microseconds(app.max_tick_cost)));
    }
    if(app.profile && app.flight_elapsed && app.world_images) {
        const unsigned fps100=(app.clock.frequency*100u)/(app.flight_elapsed/app.world_images);
        log_message("Active flight: %lu us; %u complete world draws; %u world images transferred; %u.%02u full world images/s\n",
            (unsigned long)microseconds(app.flight_elapsed),app.flight_worlds,app.world_images,fps100/100,fps100%100);
        if(app.profile_windows)
            log_message("Flight lows: %u fresh images in the slowest complete second (PAL tick %u); %lu us longest fresh-image gap (PAL tick %u); %u complete seconds\n",
                app.profile_min_images,app.profile_min_tick,(unsigned long)microseconds(app.profile_max_gap),
                app.profile_max_gap_tick,app.profile_windows);
    }
    log_message("Paula: %u waveform submissions, Chip pool %p; remaining Fast %lu, Chip %lu bytes\n",
        app.audio.submissions,app.audio.chip_pool,(unsigned long)AvailMem(MEMF_FAST),(unsigned long)AvailMem(MEMF_CHIP));
    char ram[65],bitmap[65];amiga_sha256_hex(app.game->storage.source,0x80000,ram);
    amiga_sha256_hex(app.game->indices,sizeof app.game->indices,bitmap);
    log_message("{\"result\":%d,\"ticks\":%u,\"screen\":\"%s\",\"scene_frames\":%u,\"model_calls\":%u,\"ram_sha256\":\"%s\",\"bitmap_sha256\":\"%s\",\"heap_violations\":%lu}\n",
        result,app.game->ticks,native_frontend_screen(app.game),app.game->scene_frames,app.game->model_calls,ram,bitmap,
        (unsigned long)amiga_runtime_memory_violations());
    if(data && !write_data(data,app.game)) {log_message("Cannot write diagnostic state: %s\n",data);result=20;}
    return result;
}

int main(int argc,char **argv) {return native_amiga_fast_main(game_main,argc,argv);}
