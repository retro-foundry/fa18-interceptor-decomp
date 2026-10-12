/* Native AmigaOS entry. Same game, renderer, timing policy and mixer as the
 * desktop port; RTG/Paula replace SDL at the platform boundary. */
#include "platform/amiga_rtg.h"
#include "platform/amiga_os.h"
#include "platform/fixed_step.h"
#include "platform/frame_pacer.h"
#include "platform/runtime_memory.h"
#include "game/clock.h"
#include "flight/flight.h"
#include "render/presentation.h"
#include "assets/sha256.h"
#include <exec/execbase.h>
#include <exec/memory.h>
#include <dos/dosextens.h>
#include <intuition/intuition.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

long __stack=262144;
typedef struct {
    NativeFrontend *game;
    NativePresentation *presentation;
    NativeAmigaVideo video;
    NativeAmigaClock clock;
    NativeAmigaAudio audio;
    int16_t samples[NATIVE_AMIGA_AUDIO_FRAMES*2];
    FILE *log;
    int game_open,console;
} AmigaApplication;
static AmigaApplication app;
static void log_message(const char *format,...) {
    va_list args;
    if(app.log) {va_start(args,format);vfprintf(app.log,format,args);va_end(args);fflush(app.log);}
    if(app.console) {va_start(args,format);vfprintf(stdout,format,args);va_end(args);fflush(stdout);}
}
static void cleanup(void) {
    amiga_runtime_memory_lock(0);
    native_amiga_audio_close(&app.audio);native_amiga_video_close(&app.video);native_amiga_clock_close(&app.clock);
    if(app.game_open) {native_frontend_close(app.game);app.game_open=0;}
    if(app.game) {FreeVec(app.game);app.game=NULL;}
    if(app.presentation) {FreeVec(app.presentation);app.presentation=NULL;}
    if(app.log) {fclose(app.log);app.log=NULL;}
}
static int number(const char *text,unsigned *out,unsigned minimum,unsigned maximum) {
    char *end;const unsigned long value=strtoul(text,&end,10);
    if(!*text || *end || value<minimum || value>maximum) return 0;*out=(unsigned)value;return 1;
}
static int write_data(const char *path,const NativeFrontend *g) {
    FILE *file=fopen(path,"wb");if(!file) return 0;
    const int ok=fwrite(g->storage.buffers,1,sizeof g->storage.buffers,file)==sizeof g->storage.buffers &&
        fwrite(g->storage.source,1,sizeof g->storage.source,file)==sizeof g->storage.source;
    return fclose(file)==0 && ok;
}
static int pal_tick(int sound) {
    native_frontend_tick(app.game);
    if(sound && !native_amiga_audio_update(&app.audio,&app.game->audio)) return 0;
    if(app.game->flight_cadence.enabled)
        native_audio_advance(&app.game->audio,NATIVE_AMIGA_AUDIO_FRAMES,NATIVE_AMIGA_AUDIO_RATE);
    else native_audio_render(&app.game->audio,app.samples,NATIVE_AMIGA_AUDIO_FRAMES,NATIVE_AMIGA_AUDIO_RATE);
    return !app.audio.failed && !amiga_runtime_memory_violations();
}
int main(int argc,char **argv) {
    const char *adf="PROGDIR:fa18.adf",*saves="PROGDIR:saves",*log="PROGDIR:fa18-rtg.log",*data=NULL;
    unsigned render_hz=60,frames=0;
    int demo=0,headless=0,sound=1,result=20;
    app.console=argc!=0;
    for(int i=1;i<argc;++i) {
        if(!strcmp(argv[i],"--demo")) demo=1;
        else if(!strcmp(argv[i],"--headless")) {headless=1;sound=0;}
        else if(!strcmp(argv[i],"--no-audio")) sound=0;
        else if(!strcmp(argv[i],"--help")) {
            puts("FA18-RTG [--demo] [--adf FILE] [--save-dir DIR] [--render-hz 1..60] [--no-audio] [--frames N] [--headless --frames N] [--log FILE] [--data-out FILE]\n320x200 RTG, original bitmap at 1:1. Ctrl-C exits. Original Shift-Esc/menu controls are preserved.");return 0;
        } else if(i+1<argc && !strcmp(argv[i],"--adf")) adf=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--save-dir")) saves=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--log")) log=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--data-out")) data=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--render-hz") && number(argv[i+1],&render_hz,1,60)) ++i;
        else if(i+1<argc && !strcmp(argv[i],"--frames") && number(argv[i+1],&frames,1,10000000)) ++i;
        else {fprintf(stderr,"Invalid RTG argument: %s\n",argv[i]);return 20;}
    }
    if(headless && !frames) {fputs("Headless diagnostics require --frames N\n",stderr);return 20;}
    atexit(cleanup);
    /* vbcc's startup owns DOSBase and closes it after C shutdown. */
    if(!DOSBase || DOSBase->dl_lib.lib_Version<37) return 20;
    app.log=fopen(log,"w");if(!app.log) {fprintf(stderr,"Cannot create RTG log: %s\n",log);return 20;}
    log_message("F/A-18 Interceptor native Amiga RTG; 68020+, no FPU required; SDL/CPU emulation: none\n");
    if(!(SysBase->AttnFlags&AFF_68020)) {
        log_message("This build requires a 68020 or faster CPU\n");return 20;
    }
    app.game=AllocVec(sizeof *app.game,MEMF_FAST|MEMF_CLEAR);
    if(!app.game) {log_message("Cannot reserve game state in Fast RAM\n");return 20;}
    char error[512];
    if(!native_frontend_open(app.game,adf,saves,error,sizeof error)) {log_message("%s\n",error);return 20;}
    app.game_open=1;
    if(headless && !native_pcm_filter_begin(&app.game->audio.output_filter,NATIVE_AMIGA_AUDIO_RATE)) return 20;
    if(!headless) {
        app.presentation=AllocVec(sizeof *app.presentation,MEMF_FAST|MEMF_CLEAR);
        if(!app.presentation) {log_message("Cannot reserve interpolated presentation in Fast RAM\n");return 20;}
        native_presentation_init(app.presentation);app.game->presentation=app.presentation;
        if(!native_amiga_video_open(&app.video,error,sizeof error)) {log_message("%s\n",error);return 20;}
        if(!native_amiga_clock_open(&app.clock)) {log_message("Cannot open timer.device UNIT_MICROHZ\n");return 20;}
        if(sound && !native_amiga_audio_open(&app.audio,error,sizeof error)) {log_message("%s\n",error);return 20;}
        if(sound) {app.game->audio.observe=native_amiga_audio_event;app.game->audio.observe_context=&app.audio;}
    }
    app.game->flight_cadence.enabled=!headless;
    native_clock_set_source(NULL,NULL);
    if(demo) native_frontend_start_demo(app.game);
    log_message("Startup ready; game %lu bytes; indexed RTG %ux%u; original bitmap 320x200, direct 1:1 transfer\n",
        (unsigned long)sizeof *app.game,app.video.width,app.video.height);
    if(!headless) log_message("Presentation: %u Hz, interpolated; snapshot storage %lu bytes\n",
        render_hz,(unsigned long)sizeof *app.presentation);
    log_message("Starting %s; audio %s\n",demo?"demo":"menus",sound?"Paula/audio.device":"disabled explicitly/diagnostic");
    FA18FixedStep step={0};FA18FramePacer images={0};uint64_t started=0;
    unsigned presented=0;
    if(!headless) {
        started=native_amiga_clock_now();fa18_fixed_step_init(&step,started,app.clock.frequency);
        fa18_frame_pacer_init(&images,started,app.clock.frequency);fa18_frame_pacer_rate(&images,render_hz);
    }
    amiga_runtime_memory_lock(1);int running=1;
    while(running && (!frames || app.game->ticks<frames)) {
        if(headless) {
            if(!pal_tick(0)) {log_message("Native tick/audio or allocation guard failed\n");goto done;}
            continue;
        }
        running=native_amiga_video_events(&app.video,app.game);
        if(SetSignal(0,SIGBREAKF_CTRL_C)&SIGBREAKF_CTRL_C) running=0;
        if(!running) break;
        uint64_t now=native_amiga_clock_now();fa18_fixed_step_advance(&step,now);
        while(step.pending && (!frames || app.game->ticks<frames)) if(fa18_fixed_step_take(&step)) {
            if(!pal_tick(sound)) {log_message("Paula I/O or project allocation guard failed\n");goto done;}
        }
        now=native_amiga_clock_now();
        if(now>=images.deadline) {
            const uint64_t time_us=step.steps*1000000/60+step.remainder*1000000/step.frequency/60;
            const NativeFrontend *picture=native_presentation_draw(app.presentation,app.game,time_us);
            if(!native_amiga_video_present(&app.video,picture)) {log_message("RTG pixel transfer failed\n");goto done;}
            ++presented;
            fa18_frame_pacer_next(&images,native_amiga_clock_now());
        }
        if(amiga_runtime_memory_violations()) {log_message("Gameplay allocation guard failed\n");goto done;}
        uint32_t signals=1UL<<app.video.window->UserPort->mp_SigBit;
        if(sound) signals|=1UL<<app.audio.port->mp_SigBit;
        native_amiga_clock_wait(&app.clock,2000,signals);
    }
    result=0;
done:
    amiga_runtime_memory_lock(0);
    if(app.presentation) {
        const uint64_t elapsed=native_amiga_clock_now()-started;
        const unsigned fps100=elapsed?(unsigned)((uint64_t)presented*app.clock.frequency*100/elapsed):0;
        log_message("Presentation completed: %u images, %u.%02u fps, %u isolated draws, %u pose captures\n",
            presented,fps100/100,fps100%100,app.presentation->draws,app.presentation->captures);
    }
    log_message("Paula: %u waveform submissions, Chip pool %p; remaining Fast %lu, Chip %lu bytes\n",
        app.audio.submissions,app.audio.chip_pool,(unsigned long)AvailMem(MEMF_FAST),(unsigned long)AvailMem(MEMF_CHIP));
    char ram[65],bitmap[65];amiga_sha256_hex(&app.game->storage,sizeof app.game->storage,ram);
    amiga_sha256_hex(app.game->indices,sizeof app.game->indices,bitmap);
    log_message("{\"result\":%d,\"ticks\":%u,\"screen\":\"%s\",\"scene_frames\":%u,\"model_calls\":%u,\"ram_sha256\":\"%s\",\"bitmap_sha256\":\"%s\",\"heap_violations\":%lu}\n",
        result,app.game->ticks,native_frontend_screen(app.game),app.game->scene_frames,app.game->model_calls,ram,bitmap,
        (unsigned long)amiga_runtime_memory_violations());
    if(data && !write_data(data,app.game)) {log_message("Cannot write diagnostic state: %s\n",data);result=20;}
    return result;
}
