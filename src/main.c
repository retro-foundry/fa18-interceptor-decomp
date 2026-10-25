#include "game/frontend.h"
#include "diagnostics/lockstep_dump.h"
#include "render/chunky.h"
#include "render/display.h"
#include "flight/flight.h"
#include "flight/demo_corrections.h"
#include "menu/menu.h"
#include "game/clock.h"
#include "game/globals.h"
#include "game/memory.h"
#include "platform/frame_pacer.h"
#include "platform/display_timing.h"
#include "platform/fixed_step.h"
#include "render/widescreen.h"
#include "cockpit/cockpit_assets.h"
#include "diagnostics/replay.h"
#include "diagnostics/practice_bot.h"
#include "diagnostics/frame_capture.h"
#include "diagnostics/flight_trace.h"
#include "diagnostics/frame_delta.h"
#include "diagnostics/audio_trace.h"
#include "platform/host_input.h"
#include "platform/window.h"
#include "platform/pixel_scale.h"
#include "platform/pcm_output.h"
#include "platform/sdl_memory.h"
#include "game/game_vars.h"
#ifdef __EMSCRIPTEN__
#include "platform/browser.h"
#endif
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdio.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#define native_fd_dup _dup
#define native_fd_dup2 _dup2
#define native_fd_open _fdopen
#else
#include <unistd.h>
#define native_fd_dup dup
#define native_fd_dup2 dup2
#define native_fd_open fdopen
#endif
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"
#include "diagnostics/read_trap.h"
typedef struct { unsigned frame; char kind; int a,b,c,d; } HostEvent;
typedef struct { uint64_t origin,frequency; } HostClock;
static uint64_t host_microseconds(void *context) {
    const HostClock *clock=context;
    const uint64_t elapsed=SDL_GetPerformanceCounter()-clock->origin;
    return (elapsed/clock->frequency)*1000000u+
        (elapsed%clock->frequency)*1000000u/clock->frequency;
}
static uint64_t simulation_microseconds(void *context) {
    return ((const NativeFrontend *)context)->simulation_us;
}
static uint64_t service_microseconds(const FA18FixedStep *fixed,unsigned denominator) {
    return (fixed->steps/fixed->rate)*1000000u*denominator+
           (fixed->steps%fixed->rate)*1000000u*denominator/fixed->rate;
}
typedef struct {
    NativeFrameCapture *capture;
    NativeReplay *replay;
    FA18FlightTrace *trace;
    FA18FrameDelta *delta;
    unsigned delta_first,delta_count;
    unsigned delta_completed,delta_phase;
    uint16_t delta_saved_tick;
} FrameDiagnostics;
static const uint8_t *trace_bytes(void *context,uint32_t address,size_t size) {
    NativeStorage *storage=context;
    if(address<0x80000u && size<=0x80000u-address) return storage->buffers+address;
    if(address>=0xc00000u && address<0xc80000u && size<=0xc80000u-address)
        return storage->source+address-0xc00000u;
    return NULL;
}
static void observe_frame(NativeFrontend *game,enum NativeFrameBoundary boundary,
                          uint16_t saved_tick,void *context) {
    FrameDiagnostics *diagnostics=context;
    const unsigned iteration=diagnostics->replay?diagnostics->replay->iteration:game->update_iterations;
    if(diagnostics->delta && iteration>=diagnostics->delta_first &&
       iteration-diagnostics->delta_first<diagnostics->delta_count &&
       (boundary==NATIVE_FRAME_INPUT_BEGIN || boundary==NATIVE_FRAME_BODY_BEGIN ||
        boundary==NATIVE_FRAME_BODY_END || boundary==NATIVE_FRAME_OWNER_EXIT))
    {
        const int expected=iteration==diagnostics->delta_first+diagnostics->delta_completed &&
            ((diagnostics->delta_phase==0 && boundary==NATIVE_FRAME_INPUT_BEGIN) ||
             (diagnostics->delta_phase==1 && boundary==NATIVE_FRAME_BODY_BEGIN) ||
             (diagnostics->delta_phase==2 && (boundary==NATIVE_FRAME_BODY_END || boundary==NATIVE_FRAME_OWNER_EXIT)));
        if(!expected) {
            fputs("Frame delta requires consecutive complete flight bodies\n",stderr);diagnostics->delta->failed=1;
        } else {
            if(boundary==NATIVE_FRAME_BODY_BEGIN) diagnostics->delta_saved_tick=saved_tick;
            const uint16_t stamp=diagnostics->delta_phase==2?diagnostics->delta_saved_tick:saved_tick;
            if(fa18_frame_delta_write(diagnostics->delta,iteration,game->ticks,(unsigned)boundary,
                                     stamp,trace_bytes,&game->storage)) {
                if(++diagnostics->delta_phase==3) {
                    diagnostics->delta_phase=0;++diagnostics->delta_completed;
                }
            }
        }
    }
    if(diagnostics->capture) native_frame_capture(game,boundary,saved_tick,diagnostics->capture);
    if(diagnostics->trace && !diagnostics->trace->failed && boundary==NATIVE_FRAME_INPUT_BEGIN) {
        /* frontend.c PLANE_BYTES/display.c own the host's 320x200 bitmap;
         * the native runtime does not allocate an Amiga ViewPort structure. */
        if(iteration) fa18_flight_trace_write(diagnostics->trace,iteration,game->ticks,
            320,200,trace_bytes,&game->storage);
    }
}
static void deliver_event(NativeFrontend *game,const HostEvent *event) {
    if(event->kind=='K') native_frontend_event(game,event->a,event->d);
    else if(event->kind=='m') native_frontend_mouse(game,event->b,event->c);
    else native_frontend_button(game,(unsigned)event->b,event->c);
}
static int write_ppm(const char *path,NativeFrontend *game) {
    FILE *file=fopen(path,"wb"); if(!file) return 0;
    fprintf(file,"P6\n320 256\n255\n");
    for(unsigned i=0;i<320*256;++i) { uint16_t c=game->palette[game->indices[i]]; uint8_t rgb[3]={(uint8_t)(((c>>8)&15)*17),(uint8_t)(((c>>4)&15)*17),(uint8_t)((c&15)*17)}; if(fwrite(rgb,1,3,file)!=3) { fclose(file); return 0; } }
    return fclose(file)==0;
}
/* SDL_GetDisplayForWindow rewrites a window property, which is an SDL pool
 * request on every call. Cache the id and refresh it on display changes. */
static int monitor_render_rate(SDL_DisplayID display,unsigned *rate) {
    const SDL_DisplayMode *mode=display?SDL_GetCurrentDisplayMode(display):NULL;
    if(!mode) return 0;
    *rate=native_display_render_rate((int)(mode->refresh_rate+0.5f));return 1;
}
/* --lockstep: a peer drives the port frame by frame. Commands arrive on stdin, one per line:
 *   key CODE DOWN | mouse DX DY | button B DOWN   input for the next step (CODE is the native key code)
 *   step                                          run one original tick; its image is sent before the next command
 *   image                                         send the current image now
 *   ram ADDRESS LENGTH                            the line "ram ADDRESS LENGTH" and LENGTH bytes of the original address space
 *   stage N | update N | inject OFFSET HEX | mem OFFSET LENGTH | delay N   as the Amiberry peer receives them (stage routine,
 *                                                 flight updates the original made, bytes of its memory, a dump range)
 *   quit
 * A frame is the line "frame TICKS WIDTH HEIGHT SCREEN GLYPHS" followed by WIDTH*HEIGHT*3 bytes of RGB; GLYPHS lists
 * the screen rows (scanlines) of the glyphs written since the previous frame, in order and comma-separated, or "-". The protocol owns the
 * original stdout; everything else the program prints goes to stderr. */
static FILE *lockstep_out;
extern uint8_t native_lockstep_shown[];extern int native_lockstep_shown_valid,native_lockstep_hold,native_exact_raster;extern unsigned native_lockstep_latency;extern uint8_t native_lockstep_snaps[][320*200];extern unsigned native_lockstep_snap_count;
extern uint8_t native_lockstep_pages[];extern int native_lockstep_pages_pending;
extern uint16_t native_lockstep_palette[];extern int native_lockstep_palette_pending;
static uint32_t lockstep_stage_value,lockstep_flights;   /* the original's stage routine and the main-loop updates it has made */
static int hex_digit(int c) {return c<='9'?c-'0':(c|32)-'a'+10;}
/* An "inject OFFSET HEX" line: bytes of the original's memory for the next step. The top offsets are not memory: they
 * release the held first frames, set the colour registers and give the two bitmap pages (as the RTG build's driver does). */
static void lockstep_inject(NativeFrontend *game,const char *text) {
    uint32_t offset=0;
    while(*text && *text!=' ' && *text!='\n') offset=offset*16+(uint32_t)hex_digit(*text++);
    if(*text==' ') ++text;
    if(offset==0xffffffdu) {native_lockstep_hold=0;return;}
    if(offset==0xffffffeu) {
        unsigned at=0;
        while(text[0] && text[1] && text[2] && text[3] && text[0]!='\n' && at<32) {
            uint16_t value=0;
            for(unsigned d=0;d<4;++d) value=(uint16_t)(value*16+hex_digit(text[d]));
            text+=4;native_lockstep_palette[at++]=value;
        }
        native_lockstep_palette_pending=1;return;
    }
    if(offset==0xfffffffu) {
        unsigned at=0;
        while(text[0] && text[1] && text[0]!='\n' && at<64000u) {native_lockstep_pages[at++]=(uint8_t)(hex_digit(text[0])*16+hex_digit(text[1]));text+=2;}
        native_lockstep_pages_pending=1;return;
    }
    uint8_t bytes[0x80000];uint32_t length=0;
    while(text[0] && text[1] && text[0]!='\n' && length<sizeof bytes) {bytes[length++]=(uint8_t)(hex_digit(text[0])*16+hex_digit(text[1]));text+=2;}
    native_storage_bind(&game->storage);
    native_lockstep_inject(offset,bytes,length);
}
/* The original's two bitmap pages at the start of the lockstep become the build's pages. */
static void lockstep_pages(NativeFrontend *game) {
    if(!native_lockstep_pages_pending) return;
    native_lockstep_pages_pending=0;
    if(!game->chunky) {   /* planar pages: the original's bitplanes go to the build's */
        native_storage_bind(&game->storage);
        for(unsigned slot=0;slot<2;++slot) {
            const PlaneTable *table=(const PlaneTable *)((const uint8_t *)&native_game_image+(PAGE0_PLANE_TABLE-0xC00000u)+16u*(game->displayed_page^slot));
            for(unsigned c=0;c<4;++c) memcpy(table->plane[c],native_lockstep_pages+(slot*4+c)*8000u,8000u);
        }
        native_display_read_pixels(game);memcpy(native_lockstep_shown,game->indices,320*200);native_lockstep_shown_valid=1;
        native_lockstep_hold=1;return;
    }
    for(unsigned slot=0;slot<2;++slot) for(unsigned y=0;y<200;++y) for(unsigned x=0;x<320;++x) {
        const unsigned page=game->displayed_page^slot;
        unsigned index=0;
        for(unsigned c=0;c<4;++c)
            if(native_lockstep_pages[(slot*4+c)*8000u+y*40u+(x>>3)]&(0x80u>>(x&7))) index|=1u<<(3-c);
        game->chunky->pages[page][y*320u+x]=(uint8_t)index;game->chunky->materials[page][y*320u+x]=(uint8_t)index;
    }
    native_chunky_changed(game->chunky,0);native_chunky_changed(game->chunky,1);
    memcpy(native_lockstep_shown,game->chunky->pages[game->displayed_page],320*200);native_lockstep_shown_valid=1;
    native_lockstep_hold=1;   /* until the driver says the first frames are over */
}
static const char *lockstep_mem_path;static uint32_t lockstep_mem_offset,lockstep_mem_length;   /* mem OFFSET LENGTH: dump this range of the game image with each frame */
static uint8_t lockstep_ring[16][320*256*3];   /* the last frames: a later "delay" answers with an earlier picture */
static unsigned lockstep_count,lockstep_delay,lockstep_want;static int lockstep_want_valid;
static uint32_t crc32_of(const uint8_t *p,size_t n) {static uint32_t table[256];if(!table[1]) for(unsigned i=0;i<256;++i){uint32_t c=i;for(int k=0;k<8;++k)c=c&1?0xEDB88320u^(c>>1):c>>1;table[i]=c;}uint32_t c=0xFFFFFFFFu;while(n--)c=table[(c^*p++)&255]^(c>>8);return c^0xFFFFFFFFu;}
static void lockstep_emit(const NativeFrontend *game) {
    if(getenv("LSDBG")) fprintf(stderr,"LS vol %08x %u glyphs %u screen %s stage %x granted %u mode %u cd %d\n",native_game_image.master_volume,lockstep_count,game->glyphs,native_frontend_screen(game),(unsigned)native_game_image.stage_callback,game->flight_cadence.granted,native_game_image.mode_select,(int16_t)native_game_image.post_input_countdown);
    fprintf(lockstep_out,"frame %u 320 256 %s ",game->ticks,native_frontend_screen(game));
    /* the scanlines (offset / 40) of the glyphs written since the last frame, or "-" */
    for(unsigned i=0;i<game->glyph_log_count;++i) fprintf(lockstep_out,"%s%u.%02u",i?",":"",game->glyph_log[i]/40,game->glyph_chars[i]%100u);
    if(!game->glyph_log_count) fputc('-',lockstep_out);
    fputc('\n',lockstep_out);
    ((NativeFrontend *)game)->glyph_log_count=0;
    static int palette_loaded;   /* the original's colour registers are zero until the driver's first palette: its first picture is black */
    const int palette_given=native_lockstep_palette_pending;   /* the driver's registers of this step are the picture's own */
    if(native_lockstep_palette_pending) {native_lockstep_palette_pending=0;palette_loaded=1;for(unsigned i=0;i<32;++i) ((NativeFrontend *)game)->palette[i]=native_lockstep_palette[i];}
#ifdef FA18_COMPACT_VIDEO
    const int fog=game->chunky && game->chunky->canvas && game->chunky->canvas->atmosphere.active && native_flight_enabled(game);
#endif
    /* The original's colour registers are read before this step's palette load lands: use the previous step's. */
    static uint16_t palette_before[32],palette_now[32];const int lockstep_palette_late=lockstep_count>100 && !palette_given;
    memcpy(palette_before,palette_now,sizeof palette_before);memcpy(palette_now,game->palette,sizeof palette_now);
    uint8_t *frame=lockstep_ring[lockstep_count&15];
    for(unsigned i=0;i<320*256;++i) {
        /* the picture on show is the one before the last update (frontend.c); the 200 lines are rows 0-199 */
        const uint8_t index=i>=320*200?0:native_lockstep_shown_valid?native_lockstep_shown[i]:game->chunky?game->chunky->pages[game->displayed_page][i]:game->indices[i];
        const uint16_t c=!palette_loaded?0:lockstep_palette_late?palette_before[index]:game->palette[index];
        uint8_t *rgb=frame+3*i;
        rgb[0]=(uint8_t)(((c>>8)&15)*17);rgb[1]=(uint8_t)(((c>>4)&15)*17);rgb[2]=(uint8_t)((c&15)*17);
#ifdef FA18_COMPACT_VIDEO
        if(fog) {   /* the atmosphere palette carries the sky gradient the original's copper list makes */
            const uint32_t a=game->chunky->canvas->atmosphere.palette[index];
            rgb[0]=(uint8_t)(a>>16);rgb[1]=(uint8_t)(a>>8);rgb[2]=(uint8_t)a;
        }
#endif
    }
    /* "delay N": the picture N steps earlier, as the Amiberry peer answers (the original shows an update a frame late) */
    const unsigned back=lockstep_delay<lockstep_count?(lockstep_delay<15?lockstep_delay:15u):0u;
    const uint8_t *out=lockstep_ring[(lockstep_count-back)&15];
    if(lockstep_want_valid && native_lockstep_snap_count && crc32_of(out,320*256*3)!=lockstep_want) {
        /* --match-partial: the original may show the page part way through a long iteration; use the build's own snapshot of it that equals the original's frame */
        static uint8_t candidate[320*256*3];
        for(unsigned k=0;k<native_lockstep_snap_count;++k) {
            for(unsigned i=0;i<320*256;++i) {
                const uint8_t index=i>=320*200?0:native_lockstep_snaps[k][i];
                const uint16_t c=!palette_loaded?0:lockstep_palette_late?palette_before[index]:game->palette[index];
                uint8_t *rgb=candidate+3*i;
                rgb[0]=(uint8_t)(((c>>8)&15)*17);rgb[1]=(uint8_t)(((c>>4)&15)*17);rgb[2]=(uint8_t)((c&15)*17);
            }
            if(crc32_of(candidate,sizeof candidate)==lockstep_want) {out=candidate;break;}
        }
    }
    lockstep_want_valid=0;
    fwrite(out,1,320*256*3,lockstep_out);
    ++lockstep_count;
    fflush(lockstep_out);
    if(lockstep_mem_length && lockstep_mem_path) native_lockstep_write_dump(lockstep_mem_path,lockstep_mem_offset,lockstep_mem_length);
}
/* Returns 1 when a step was requested, 0 on quit or end of input. */
static int lockstep_commands(NativeFrontend *game,int *emit_pending) {
    if(*emit_pending) {lockstep_emit(game);*emit_pending=0;}
    static char line[0x200000];   /* an inject line can carry the whole 512 KB image as hex */
    while(fgets(line,sizeof line,stdin)) {
        unsigned code;int a,b;
        if(!strncmp(line,"step",4)) {
            game->lockstep_stage=lockstep_stage_value;game->flight_cadence.granted=lockstep_flights;lockstep_pages(game);
            *emit_pending=1;return 1;
        }
        if(sscanf(line,"key %u %d",&code,&a)==2) native_frontend_event(game,(int)code,a!=0);
        else if(sscanf(line,"mouse %d %d",&a,&b)==2) native_frontend_mouse(game,a,b);
        else if(sscanf(line,"button %d %d",&a,&b)==2) native_frontend_button(game,(unsigned)a,b!=0);
        else if(!strncmp(line,"image",5)) {lockstep_pages(game);lockstep_emit(game);}
        else if(sscanf(line,"ram %x %u",&code,&b)==2) { /* ram ADDRESS LENGTH: the bytes of the original address space */
            native_storage_bind(&game->storage);
            fprintf(lockstep_out,"ram %x %u\n",code,(unsigned)b);
            fwrite(native_storage_range(code,(size_t)b),1,(size_t)b,lockstep_out);
            fflush(lockstep_out);
        }
        else if(sscanf(line,"mem %x %x",&code,&b)==2) {lockstep_mem_offset=code;lockstep_mem_length=(unsigned)b;}
        else if(sscanf(line,"stage %u",&code)==1) lockstep_stage_value=code;
        else if(sscanf(line,"delay %u",&code)==1) lockstep_delay=code;
        else if(sscanf(line,"want %x",&code)==1) {lockstep_want=code;lockstep_want_valid=1;}
        else if(sscanf(line,"latency %u",&code)==1) native_lockstep_latency=code<2u?code:2u;
        else if(sscanf(line,"clock %u %u",&code,&b)==2) native_clock_set_base((uint64_t)code*1000000u+(unsigned)b);   /* the original's time at tick 0 */
        else if(sscanf(line,"clockbegin %u %u",&code,&b)==2) native_clock_set_begin(code,b);
        else if(sscanf(line,"clocknow %u %u",&code,&b)==2) native_clock_set_now(code,b);   /* the original's reading at this step */
        else if(sscanf(line,"update %u",&code)==1) lockstep_flights+=code;
        else if(!strncmp(line,"inject ",7)) lockstep_inject(game,line+7);
        else if(!strncmp(line,"quit",4)) return 0;
    }
    return 0;
}
int main(int argc,char **argv) {
    if(!amiga_sdl_memory_install()) {fputs("Cannot install fixed SDL memory arena before startup\n",stderr);return 1;}
    const char *adf="local/media/fa18.adf",*save_dir="saves-native",*ppm=NULL,*replay=NULL,*data_out=NULL; int headless=0,running=1,result=1,lockstep=0,lockstep_emit_pending=0;
    unsigned frames=0,iterations=0,presentation_frames=0;int start_demo=0,start_menu=0;
    size_t events=0,next=0,event_capacity=0; HostEvent *host_events=NULL; char error[256];
    const char *input=NULL;NativeReplay loop={0};
    const char *input_anchors=NULL,*input_anchor_report=NULL;
    const char *clock_mode=NULL,*clock_report=NULL;
    HostClock host_clock={0};
    const char *timing_mode=NULL;unsigned render_hz=60;int fixed_timing=0,render_hz_given=0,auto_render_hz=0;
    unsigned simulation_rate=50,simulation_numerator=50,simulation_denominator=1;
    /* The original's own iteration cadence is the default: 60 Hz fine steps drift away from it (the player closes on the enemy early). */
    int source_x7=0,source_original=1,assist_demo=1,simulation_rate_given=0;
    NativeDemoCorrections demo_corrections={0};demo_corrections.stride=1;
    const char *aspect=NULL;
    int atmosphere=-1;
    unsigned view_width=320,texture_width=320;
    unsigned pixel_x=1,pixel_y=1,physical_height=256;
    const char *wave=NULL;AmigaPcmOutput audio_output={0};int16_t samples[960*2];
    unsigned audio_rate=48000;
    const char *frame_times=NULL;FILE *timing=NULL;int hidden=0,recorded_input_only=0,bot=0;
    char timing_buffer[4096];
    const char *memory_report=NULL;AmigaSdlMemoryStats startup_memory={0},gameplay_memory={0};
    const char *renderer_name=NULL;uint64_t previous_frame_start=0;
    NativeFrameCapture capture={0};capture.replay=&loop;capture.count=1;
    const char *flight_trace=NULL;FA18FlightTrace trace={0};FrameDiagnostics diagnostics={0};
    const char *delta_path=NULL;FA18FrameDelta *delta=NULL;
    const char *audio_trace_path=NULL;NativeAudioTrace audio_trace={0};
    unsigned capture_budget_mib=512;
    NativeFrontend *game=calloc(1,sizeof *game); SDL_Window *window=NULL; SDL_DisplayID display=0; SDL_Renderer *renderer=NULL; SDL_Texture *texture=NULL; uint32_t pixels[320*256]; NativePixelScale pixel_scale={0};
    for(int i=1;i<argc;++i) {
        if(!strcmp(argv[i],"--headless")) headless=1;
        else if(!strcmp(argv[i],"--lockstep")) {lockstep=1;headless=1;}
        else if(i+1<argc && !strcmp(argv[i],"--mem-path")) lockstep_mem_path=argv[++i];
        else if(!strcmp(argv[i],"--demo")) start_demo=1;
        else if(!strcmp(argv[i],"--menu")) start_menu=1;
        else if(!strcmp(argv[i],"--help")) { puts("fa18_native [--adf PATH] [--lockstep (headless; a peer drives it over stdin/stdout, see main.c)] [--demo (start directly in the recorded flight)] [--save-dir PATH] [--headless --frames N] [--replay E9K] [--input FA18_LOOP_INPUT_V1|FA18_GAME_INPUT_V1 --iterations N] [--input-anchors FILE --input-anchors-out PATH (diagnostics)] [--timing fixed|original (window default fixed; headless default original)] [--simulation-hz original|50|60|x7 (original ~7.2 Hz; default original; selects fixed timing)] [--demo-corrections on|off (default on; original disk demo only)] [--render-hz N (window default monitor refresh; headless default 60; 0 uncapped window)] [--aspect original|amiga (amiga: 320x256 at 4:3; default original)] [--atmosphere on|off (overrides saved fog at startup; default off)] [--presentation-ppm PATH] [--clock host|pal (fixed requires pal)] [--clock-report PATH] [--ppm PATH] [--data-out PATH] [--wav PATH] [--audio-rate 44100|48000 (startup; default 48000)] [--frame-times PATH] [--memory-report PATH] [--hidden (window diagnostics)] [--recorded-input-only (replay diagnostics)] [--bot (flies practice option 4 by itself)] [--frame-capture FIRST[+COUNT] PREFIX] [--frame-capture-entry-only] [--flight-trace PATH] [--frame-delta FIRST[+COUNT] PATH] [--audio-trace PATH] [--capture-budget-mib N (default 512)]"); free(game); return 0; }
        else if(i+1<argc && !strcmp(argv[i],"--adf")) adf=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--save-dir")) save_dir=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--frames")) { char *end; unsigned long n=strtoul(argv[++i],&end,10); if(*end || n>10000000) { fputs("Invalid frame count\n",stderr); goto done; } frames=(unsigned)n; }
        else if(i+1<argc && !strcmp(argv[i],"--ppm")) ppm=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--replay")) replay=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--input")) input=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--input-anchors")) input_anchors=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--input-anchors-out")) input_anchor_report=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--timing")) timing_mode=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--simulation-hz")) {
            simulation_rate_given=1;
            const char *value=argv[++i];
            if(!strcmp(value,"original")) {
                /* PAL services continue at 50 Hz. The existing cadence owner
                 * gates unscaled flight updates at 74080/10287 Hz. */
                source_original=1;source_x7=0;simulation_rate=50;
                simulation_numerator=50;simulation_denominator=1;
            } else if(!strcmp(value,"x7")) {
                source_original=0;source_x7=1;simulation_rate=50;
                simulation_numerator=NATIVE_SIMULATION_X7_HZ_NUMERATOR;
                simulation_denominator=NATIVE_SIMULATION_X7_HZ_DENOMINATOR;
            } else if(!strcmp(value,"50") || !strcmp(value,"60")) {
                source_original=0;source_x7=0;simulation_rate=(unsigned)strtoul(value,NULL,10);
                simulation_numerator=simulation_rate;simulation_denominator=1;
            } else {fputs("Simulation rate must be original, 50, 60 or x7\n",stderr);goto done;}
        }
        else if(i+1<argc && !strcmp(argv[i],"--demo-corrections")) {
            const char *value=argv[++i];
            if(!strcmp(value,"on")) assist_demo=1;
            else if(!strcmp(value,"off")) assist_demo=0;
            else {fputs("Demo corrections must be on or off\n",stderr);goto done;}
        }
        else if(i+1<argc && !strcmp(argv[i],"--aspect")) aspect=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--atmosphere")) {
            const char *value=argv[++i];
            if(!strcmp(value,"on")) atmosphere=1;
            else if(!strcmp(value,"off")) atmosphere=0;
            else {fputs("Atmosphere must be on or off\n",stderr);goto done;}
        }
        else if(i+1<argc && !strcmp(argv[i],"--render-hz")) {
            char *end;unsigned long n=strtoul(argv[++i],&end,10);
            if(*end || n>1000) {fputs("Render rate must be 0..1000 Hz\n",stderr);goto done;}
            render_hz=(unsigned)n;render_hz_given=1;
        }
        else if(i+1<argc && !strcmp(argv[i],"--clock")) clock_mode=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--clock-report")) clock_report=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--iterations")) { char *end;unsigned long n=strtoul(argv[++i],&end,10);if(*end || !n || n>10000000) { fputs("Invalid iteration limit\n",stderr);goto done; } iterations=(unsigned)n; }
        else if(i+1<argc && !strcmp(argv[i],"--data-out")) data_out=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--wav")) wave=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--audio-rate")) {
            const char *rate=argv[++i];
            if(!strcmp(rate,"44100")) audio_rate=44100;
            else if(!strcmp(rate,"48000")) audio_rate=48000;
            else {fputs("Audio rate must be 44100 or 48000\n",stderr);goto done;}
        }
        else if(i+1<argc && !strcmp(argv[i],"--frame-times")) frame_times=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--memory-report")) memory_report=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--flight-trace")) flight_trace=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--audio-trace")) audio_trace_path=argv[++i];
        else if(i+2<argc && !strcmp(argv[i],"--frame-delta")) {
            char *end;unsigned long n=strtoul(argv[++i],&end,10),count=1;
            if(*end=='+') count=strtoul(end+1,&end,10);
            if(*end || !n || !count || n>10000000 || count>10000000-n+1) {
                fputs("Invalid frame delta range (FIRST[+COUNT])\n",stderr);goto done;
            }
            diagnostics.delta_first=(unsigned)n;diagnostics.delta_count=(unsigned)count;delta_path=argv[++i];
        }
        else if(!strcmp(argv[i],"--hidden")) hidden=1;
        else if(!strcmp(argv[i],"--recorded-input-only")) recorded_input_only=1;
        else if(!strcmp(argv[i],"--bot")) bot=1;
        else if(!strcmp(argv[i],"--frame-capture-entry-only")) capture.entry_only=1;
        else if(i+1<argc && !strcmp(argv[i],"--capture-budget-mib")) {
            char *end;unsigned long n=strtoul(argv[++i],&end,10);
            if(*end || !n || n>10000000 || n>SIZE_MAX/1024/1024) {fputs("Invalid capture budget\n",stderr);goto done;}
            capture_budget_mib=(unsigned)n;
        }
        else if(i+2<argc && !strcmp(argv[i],"--frame-capture")) {
            char *end;unsigned long n=strtoul(argv[++i],&end,10);
            unsigned long count=1;
            if(*end=='+') count=strtoul(end+1,&end,10);
            if(*end || !n || !count || n>10000000 || count>10000000-n+1) {
                fputs("Invalid frame capture iteration/range (FIRST[+COUNT])\n",stderr);goto done;
            }
            capture.count=(unsigned)count;
            capture.iteration=(unsigned)n;capture.prefix=argv[++i];
        }
        else { fprintf(stderr,"Unknown/incomplete option: %s\n",argv[i]); goto done; }
    }
    if(headless && !frames && !lockstep) { fputs("Headless runs require --frames N\n",stderr); goto done; }
    if(!aspect) aspect="original";
    const int amiga_aspect=!strcmp(aspect,"amiga");
    /* 320x256 PAL raster displayed on a 4:3 screen: pixel aspect 16:15.
     * Only SDL presentation changes; bitmap dimensions remain untouched. */
    if(amiga_aspect) {pixel_x=16;pixel_y=15;physical_height=240;}
    else if(strcmp(aspect,"original")) {
        fputs("Aspect must be amiga or original\n",stderr);goto done;
    }
    if(!timing_mode) timing_mode=simulation_rate_given?"fixed":headless?"original":"fixed";
    if(strcmp(timing_mode,"fixed") && strcmp(timing_mode,"original")) {
        fputs("Timing must be fixed or original\n",stderr);goto done;
    }
    fixed_timing=!strcmp(timing_mode,"fixed");
    if(simulation_rate_given && !fixed_timing) {
        fputs("Simulation rate selection requires --timing fixed\n",stderr);goto done;
    }
    auto_render_hz=!headless && fixed_timing && !render_hz_given;
    if(fixed_timing && headless && !render_hz) {fputs("Headless fixed timing requires a nonzero render rate\n",stderr);goto done;}
    if(!clock_mode) clock_mode=(headless || fixed_timing)?"pal":"host";
    if(fixed_timing && strcmp(clock_mode,"pal")) {
        fputs("Fixed timing requires --clock pal; use --timing original for host-clock diagnostics\n",stderr);goto done;
    }
    if(strcmp(clock_mode,"pal") && strcmp(clock_mode,"host")) {
        fputs("Clock must be host (microsecond acquisition) or pal (deterministic diagnostics)\n",stderr);goto done;
    }
    if(hidden && headless) {fputs("Hidden window diagnostics require window presentation\n",stderr);goto done;}
    if(recorded_input_only && !input && !replay) {fputs("Recorded-input-only diagnostics require --input or --replay\n",stderr);goto done;}
    if(iterations && !input) { fputs("Iteration limit requires --input\n",stderr);goto done; }
    if((input_anchors && (!input || !input_anchor_report)) || (input_anchor_report && !input_anchors)) {
        fputs("Input anchors require --input, --input-anchors and --input-anchors-out together\n",stderr);goto done;
    }
    if(capture.prefix && !input) {fputs("Frame capture requires recorded --input\n",stderr);goto done;}
    if(delta_path && (!input || flight_trace || capture.prefix)) {
        fputs("Frame delta requires --input and a separate capture budget from flight/RAM traces\n",stderr);goto done;
    }
    if(audio_trace_path && (flight_trace || capture.prefix || delta_path)) {
        fputs("Audio trace uses its own capture budget; run separately from flight/RAM captures\n",stderr);goto done;
    }
    if(capture.entry_only && !capture.prefix) {fputs("Entry-only capture requires --frame-capture\n",stderr);goto done;}
    if(capture.prefix && capture.count>capture_budget_mib/(capture.entry_only?1u:3u)) {
        fputs("Frame capture exceeds --capture-budget-mib (default 512); use a smaller range or an explicit budget\n",stderr);goto done;
    }
    if(input && !native_replay_load(&loop,input,error,sizeof error)) { fputs(error,stderr);goto done; }
    if(input && !iterations) iterations=loop.end;
    if(input && iterations>loop.end) { fputs("Iteration limit exceeds recorded end\n",stderr);goto done; }
    if(input_anchors) {
        if(iterations!=loop.end) {fputs("Anchored replay requires the complete recorded source end\n",stderr);goto done;}
        if(!native_replay_load_anchors(&loop,input_anchors,error,sizeof error)) {fputs(error,stderr);goto done;}
    }
    if(delta_path && (diagnostics.delta_first>iterations || diagnostics.delta_count>iterations-diagnostics.delta_first+1)) {
        fputs("Frame delta range exceeds the recorded iteration limit\n",stderr);goto done;
    }
    if(replay) {
        FILE *file=fopen(replay,"r"); char line[128];
        if(!file) { fprintf(stderr,"Cannot open replay: %s\n",replay); goto done; }
        if(!fgets(line,sizeof line,file) || strncmp(line,"E9K_INPUT_V1",12)) { fclose(file); fputs("Invalid replay header\n",stderr); goto done; }
        while(fgets(line,sizeof line,file)) {
            HostEvent event;char extra;
            if(sscanf(line,"F %u %c %d %d %d %d %c",&event.frame,&event.kind,
                &event.a,&event.b,&event.c,&event.d,&extra)!=6 ||
                (events && event.frame<host_events[events-1].frame) ||
                (event.kind!='K' && event.kind!='m' && event.kind!='b') ||
                (event.kind=='K' && event.d!=0 && event.d!=1) ||
                (event.kind!='K' && event.a!=0 && event.a!=4) ||
                (event.kind=='b' && ((event.b!=0 && event.b!=1) || (event.c!=0 && event.c!=1)))) {
                fclose(file);fputs("Invalid/unsupported replay row\n",stderr);goto done;
            }
            if(events==event_capacity) {
                if(event_capacity>SIZE_MAX/2/sizeof *host_events) {
                    fclose(file);fputs("Replay event storage exceeds host size limit\n",stderr);goto done;
                }
                const size_t capacity=event_capacity?event_capacity*2:1024;
                HostEvent *grown=realloc(host_events,capacity*sizeof *host_events);
                if(!grown) {
                    fclose(file);fputs("Cannot allocate replay event storage\n",stderr);goto done;
                }
                host_events=grown;event_capacity=capacity;
            }
            host_events[events++]=event;
        }
        const int read_error=ferror(file),close_error=fclose(file);
        if(read_error || close_error) {fputs("Cannot finish reading replay\n",stderr);goto done;}
    }
    if(!game || !native_frontend_open(game,adf,save_dir,error,sizeof error)) { fprintf(stderr,"%s\n",game?error:"Allocation failed"); goto done; }
    if(atmosphere>=0) game->fog_enabled=atmosphere;
    native_read_trap_start();
    if(!native_pcm_filter_begin(&game->audio.output_filter,audio_rate)) {
        fputs("Cannot configure native A500 PCM output filter\n",stderr);goto done;
    }
    if(input) { game->begin_update=native_replay_update;game->update_context=&loop; }
    if(audio_trace_path) {
        if(!native_audio_trace_open(&audio_trace,audio_trace_path,(size_t)capture_budget_mib*1024*1024)) goto done;
        game->audio.observe=native_audio_trace_event;game->audio.observe_context=&audio_trace;
    }
    const size_t reserved_capture=capture.prefix?(size_t)capture.count*(capture.entry_only?1u:3u)*1024*1024:0;
    if(delta_path) {
        delta=calloc(1,sizeof *delta);
        if(!delta || !fa18_frame_delta_open(delta,delta_path,(size_t)capture_budget_mib*1024*1024)) goto done;
        diagnostics.delta=delta;
    }
    if(flight_trace && !fa18_flight_trace_open(&trace,flight_trace,
        (size_t)capture_budget_mib*1024*1024-reserved_capture)) goto done;
    if(capture.prefix || flight_trace || delta_path) {
        diagnostics.capture=capture.prefix?&capture:NULL;diagnostics.replay=input?&loop:NULL;
        diagnostics.trace=flight_trace?&trace:NULL;
        game->observe_frame=observe_frame;game->frame_context=&diagnostics;
    }
    if(!headless) {
        SDL_SetMainReady(); if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS)) goto sdl_error;
        window=SDL_CreateWindow("F/A-18 Interceptor - native intro/menu",(int)view_width*3,(int)physical_height*3,
            /* Not resizable: tiling compositors float fixed-size windows. */
            (hidden?SDL_WINDOW_HIDDEN:0)
#ifndef __EMSCRIPTEN__
            |SDL_WINDOW_HIGH_PIXEL_DENSITY
#endif
            );
        if(!window) goto sdl_error;
        if(native_window_prepare(window)) goto sdl_error;
        renderer=SDL_CreateRenderer(window,NULL); if(!renderer) goto sdl_error;
#ifdef __EMSCRIPTEN__
        /* Keep screen-selected geometry; the display surface follows physical
         * browser pixels so there is no second CSS resampling pass. */
        if(native_browser_prepare_window(window,(int)(view_width*pixel_x),(int)(256*pixel_y))) goto sdl_error;
#endif
        renderer_name=SDL_GetRendererName(renderer); if(!renderer_name) goto sdl_error;
        if(!display) display=SDL_GetDisplayForWindow(window);
        if(auto_render_hz && !monitor_render_rate(display,&render_hz)) goto sdl_error;
        if(!SDL_SetRenderLogicalPresentation(renderer,(int)(view_width*pixel_x),(int)(256*pixel_y),SDL_LOGICAL_PRESENTATION_LETTERBOX)) goto sdl_error;
        texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,(int)texture_width,256); if(!texture) goto sdl_error;
    }
    if(fixed_timing) {
        if(!source_original) native_simulation_time_init(&game->simulation_time,simulation_rate);
        if(source_x7) native_simulation_time_init_source_x7(&game->simulation_time);
        if(assist_demo && !source_original) game->demo_corrections=&demo_corrections;
        game->simulation_draw=1;
    }
    if(start_demo) native_frontend_start_demo(game);
    else if(start_menu) {   /* --menu: the main menu, its startup pause over (lockstep from a snapshot taken there) */
        native_storage_bind(&game->storage);native_audio_bind(&game->audio);
        native_frontend_start_menu(game);
        native_menu_resume(&game->menu_setup,game->menu_setup.ready_tick);
        native_menu_tick(game);
    }
    /* C0F992's mode-three branch, which the demo shortcut skips, sets the event flag that holds the frame counter (at zero) until C0FA80. */
    if(lockstep && start_demo) {native_game_image.post_input_event=1;native_game_image.stream_skip=0;}
    game->flight_cadence.enabled=fixed_timing;
    const uint64_t frequency=SDL_GetPerformanceFrequency();
    if(!frequency || frequency>UINT64_MAX/1000000u) {fputs("Unsupported host counter frequency\n",stderr);goto done;}
    if(frequency>UINT64_MAX/simulation_numerator/simulation_denominator ||
       frequency>UINT64_MAX/1000000u/simulation_denominator) {
        fputs("Host counter frequency exceeds the rational simulation clock\n",stderr);goto done;
    }
    const double microseconds_per_tick=1000000.0/(double)frequency;
    FA18FramePacer pacer;
    if(!amiga_pcm_open(&audio_output,audio_rate,!headless,wave,error,sizeof error)) {
        fputs(error,stderr);goto done;
    }
    if(frame_times) {
        timing=fopen(frame_times,"w");
        if(!timing) {fprintf(stderr,"Cannot create native frame timing report: %s\n",frame_times);goto done;}
        if(setvbuf(timing,timing_buffer,_IOFBF,sizeof timing_buffer)) goto timing_error;
        if(fputs("frame,iteration,mode,stage,view,scene_updated,presented,input_us,game_us,audio_us,render_us,convert_us,present_us,wait_us,work_us,total_us,start_interval_us,renderer,presentation,fixed_steps,scene_updates,interpolated,render_hz\n",timing)==EOF) goto timing_error;
    }
    startup_memory=amiga_sdl_memory_stats();
    if(!headless) {
        /* Populate SDL's reusable render-command/vertex and initial event
         * caches before gameplay. Pending real events remain queued. Flush
         * executes the normal pipeline without presenting an extra frame. */
        /* Polling also creates the event queue's sentinel entry.
         * NULL warms that path while preserving every queued real event. */
        SDL_PollEvent(NULL);
        for(unsigned i=0;i<320*256;++i) {uint16_t c=game->palette[game->indices[i]];pixels[i]=0xff000000u|(((c>>8)&15)*17u<<16)|(((c>>4)&15)*17u<<8)|((c&15)*17u);}
        if(!SDL_UpdateTexture(texture,NULL,pixels,(int)texture_width*sizeof *pixels) ||
           native_window_prepare_renderer(renderer,texture) ||
           !native_pixel_scale_open(&pixel_scale,renderer,texture,(int)texture_width,256)) goto sdl_error;
        startup_memory=amiga_sdl_memory_stats();
    }
    host_clock=(HostClock){SDL_GetPerformanceCounter(),frequency};
    amiga_pcm_start(&audio_output);
    /* Device callbacks and renderer/event cache initialization are startup.
     * Begin the presentation deadlines with the gameplay clock, so that work
     * cannot create pacing debt before the first game frame. */
    fa18_frame_pacer_init(&pacer,host_clock.origin,frequency);
    if(fixed_timing && render_hz) fa18_frame_pacer_rate(&pacer,render_hz);
    FA18FixedStep fixed;fa18_fixed_step_init_fraction(&fixed,host_clock.origin,frequency,
                                                    simulation_numerator,simulation_denominator);
    FA18FramePacer virtual_pacer;fa18_frame_pacer_init(&virtual_pacer,host_clock.origin,frequency);
    if(render_hz) fa18_frame_pacer_rate(&virtual_pacer,render_hz);
    uint64_t virtual_now=host_clock.origin;
    if(fixed_timing) native_clock_set_source(simulation_microseconds,game);
    else native_clock_set_source(!strcmp(clock_mode,"host")?host_microseconds:NULL,&host_clock);
    if(lockstep) {
        const int protocol=native_fd_dup(1);
#ifdef _WIN32
        /* _fdopen does not change an existing descriptor's translation mode.
         * Protocol headers, RGB frames and RAM must retain their exact bytes. */
        if(protocol>=0 && _setmode(protocol,_O_BINARY)<0) {fputs("Cannot set binary lockstep output\n",stderr);goto done;}
#endif
        if(protocol<0 || native_fd_dup2(2,1)<0 || !(lockstep_out=native_fd_open(protocol,"wb"))) {fputs("Cannot set up the lockstep protocol\n",stderr);goto done;}
    }
#ifdef FA18_COMPACT_VIDEO
    if(lockstep) {   /* the indexed pages and canvas the RTG build draws terrain, sky and models into */
        NativeWidescreen *canvas=calloc(1,sizeof *canvas);NativeChunky *chunky=calloc(1,sizeof *chunky);
        if(!canvas || !chunky) {fputs("Cannot reserve the lockstep indexed pages\n",stderr);goto done;}
        native_chunky_attach(game,chunky,canvas,game);
        chunky->defer_publication=1;
        const unsigned title_page=game->displayed_page;
        memcpy(chunky->pages[title_page],game->indices,NATIVE_CHUNKY_BYTES);
        memcpy(chunky->materials[title_page],game->indices,NATIVE_CHUNKY_BYTES);
        native_chunky_changed(chunky,title_page);
    }
#endif
    if(lockstep) {game->flight_cadence.external=1;game->flight_cadence.enabled=1;native_exact_raster=1;}
    amiga_runtime_memory_lock(1);
    while(running && (!frames || game->ticks<frames) &&
          (loop.anchor_count?(!loop.anchor_complete && !loop.anchor_failed):(!iterations || loop.iteration<iterations))) {
        if(lockstep && !lockstep_commands(game,&lockstep_emit_pending)) break;
        uint64_t times[8]={0};int presented=0;
        const unsigned previous_scene=game->scene_frames;
        if(timing) times[0]=SDL_GetPerformanceCounter();

        if(!headless) {
#ifdef __EMSCRIPTEN__
            /* Yield the existing synchronous loop to the browser compositor.
             * Fixed service/game/audio clocks keep their native ownership. */
            native_browser_wait_frame();
            if(native_browser_update_window(window)) goto sdl_error;
#endif
            SDL_Event event;
            while(SDL_PollEvent(&event)) {
                if(event.type==SDL_EVENT_WINDOW_DISPLAY_CHANGED && event.window.windowID==SDL_GetWindowID(window)) {
                    display=SDL_GetDisplayForWindow(window);
                    if(!display) goto sdl_error;
                }
                const int handled=native_window_event(window,&event);
                if(handled<0) goto sdl_error;
                if(!handled && !native_host_event(game,&event,recorded_input_only)) running=0;
            }
        }
        if(timing) times[1]=SDL_GetPerformanceCounter();
        if(fixed_timing) {
            if(headless) virtual_now=fa18_frame_pacer_next(&virtual_pacer,virtual_now);
            fa18_fixed_step_advance(&fixed,headless?virtual_now:SDL_GetPerformanceCounter());
        }
        uint64_t audio_cost=0;
        /* A bounded batch retains all debt. Rendering and event polling run
         * between batches, even after a long host stall. */
        for(unsigned service=0;service<(fixed_timing?8u:1u);++service) {
            int pal_due=1;
            if(fixed_timing) {
                if(!fixed.pending) break;
                /* A host stall can create more PCM than the fixed ring holds.
                 * Keep simulation debt until its next complete audio block
                 * fits; the callback drains it while we poll/draw normally.
                 * Browser playback timestamps blocks on a fixed device clock;
                 * only samples past their playback deadline are retired. */
                if(fixed.pal_phase+fixed.pal_step>=fixed.rate && !amiga_pcm_can_write(&audio_output,audio_rate/50)) break;
                pal_due=fa18_fixed_step_take(&fixed);
            }
            if((frames && game->ticks>=frames) ||
               (loop.anchor_count?(loop.anchor_complete || loop.anchor_failed):(iterations && loop.iteration>=iterations))) break;
            while(next<events && host_events[next].frame<=game->ticks) {deliver_event(game,&host_events[next]);++next;}
            if(fixed_timing)
                native_frontend_step(game,pal_due,service_microseconds(&fixed,simulation_denominator));
            else if(lockstep) native_frontend_service(game,1,1,20000);
            else native_frontend_tick(game);
            if(bot) native_practice_bot_update(game);
            if(amiga_runtime_memory_violations()) goto memory_error;
            if(trace.failed || (delta && delta->failed)) goto done;
            if(!pal_due) continue;
            const uint64_t audio_begin=timing?SDL_GetPerformanceCounter():0;
            /* Audio advances with the original 20 ms owner, never with an
             * extra interpolated image. Both configured rates are integral. */
            const unsigned audio_frames=audio_rate/50;
            native_audio_render(&game->audio,samples,audio_frames,audio_rate);
            if(audio_trace.failed || (audio_trace_path && !native_audio_trace_boundary(&audio_trace,game,loop.iteration))) goto done;
            if(!amiga_pcm_write(&audio_output,samples,audio_frames)) {
                fprintf(stderr,"Cannot publish native PCM audio: %s\n",audio_output.error?audio_output.error:SDL_GetError());goto done;
            }
            if(timing) audio_cost+=SDL_GetPerformanceCounter()-audio_begin;
        }
        if(timing) {times[3]=SDL_GetPerformanceCounter();times[2]=times[3]-audio_cost;}
        const NativeFrontend *image=game;
        uint64_t simulation_us=(uint64_t)game->ticks*20000u;
        if(fixed_timing) {
            simulation_us=service_microseconds(&fixed,simulation_denominator)+
                (fixed.remainder*1000000u/fixed.frequency)*simulation_denominator/simulation_numerator;
        }
        if(timing) times[4]=times[5]=times[6]=SDL_GetPerformanceCounter();
        if(!headless) {
            uint32_t *output=pixels;
            const uint8_t *indices=image->indices;
            const uint16_t *palette=image->palette;
            for(unsigned i=0;i<view_width*256;++i) {
                const uint16_t c=palette[indices[i]];output[i]=0xff000000u|(((c>>8)&15)*17u<<16)|(((c>>4)&15)*17u<<8)|((c&15)*17u);
            }
            if(timing) times[5]=SDL_GetPerformanceCounter();
            const SDL_Rect source={0,0,(int)view_width,256};
            if(!SDL_SetRenderLogicalPresentation(renderer,(int)(view_width*pixel_x),(int)(256*pixel_y),SDL_LOGICAL_PRESENTATION_LETTERBOX) ||
               !SDL_UpdateTexture(texture,&source,output,(int)view_width*sizeof *pixels) ||
               !native_pixel_scale_draw(&pixel_scale,texture,(int)view_width)) goto sdl_error;
            SDL_RenderPresent(renderer);presented=1;
            if(timing) times[6]=SDL_GetPerformanceCounter();
            if(auto_render_hz) {
                if(!monitor_render_rate(display,&render_hz)) goto sdl_error;
                fa18_frame_pacer_retime(&pacer,SDL_GetPerformanceCounter(),render_hz);
            }
#ifndef __EMSCRIPTEN__
            if(!fixed_timing || render_hz) {
                uint64_t now=SDL_GetPerformanceCounter(),deadline=fa18_frame_pacer_next(&pacer,now);
                if(deadline>now) SDL_Delay((uint32_t)((deadline-now)*1000/frequency));
            }
#endif
        }
        ++presentation_frames;
        if(start_demo && presentation_frames%1000==0) {   /* --demo: report the position in the run every 1000 frames, to note what to capture */
            fprintf(stderr,"demo frame %u  update %u  game tick %u\n",presentation_frames,game->update_iterations,(unsigned)native_game_image.stream_skip);
            fflush(stderr);
        }
        if(timing) {
            times[7]=SDL_GetPerformanceCounter();
            if(fprintf(timing,"%u,%u,%u,%06X,%u,%u,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%s,%u,%llu,%u,%d,%u\n",
                game->ticks,game->update_iterations,native_menu_selected_mode(game),native_game_image.stage_callback,native_game_image.view_mode,
                game->scene_frames!=previous_scene,presented,
                (times[1]-times[0])*microseconds_per_tick,(times[2]-times[1])*microseconds_per_tick,
                (times[3]-times[2])*microseconds_per_tick,(times[4]-times[3])*microseconds_per_tick,
                (times[5]-times[4])*microseconds_per_tick,(times[6]-times[5])*microseconds_per_tick,
                (times[7]-times[6])*microseconds_per_tick,
                (times[6]-times[0])*microseconds_per_tick,(times[7]-times[0])*microseconds_per_tick,
                previous_frame_start?(times[0]-previous_frame_start)*microseconds_per_tick:0.0,
                renderer_name?renderer_name:"headless",presentation_frames,
                (unsigned long long)(fixed_timing?fixed.steps:0),game->scene_frames-previous_scene,0,fixed_timing?render_hz:pacer.rate)<0) goto timing_error;
            previous_frame_start=times[0];
        }
        if(amiga_runtime_memory_violations()) goto memory_error;
    }
    const uint64_t wall_elapsed_us=host_microseconds(&host_clock);
    amiga_runtime_memory_lock(0);gameplay_memory=amiga_sdl_memory_stats();
    if(clock_report) {
        const NativeClockStats stats=native_clock_stats();
        FILE *file=fopen(clock_report,"w");
        if(!file) {fprintf(stderr,"Cannot create clock report: %s\n",clock_report);goto done;}
        const int written=fprintf(file,"{\"clock\":\"%s\",\"counter_frequency\":%llu,\"requests\":%u,\"low_bits_seen\":%u,\"last_microseconds\":%llu}\n",
            clock_mode,(unsigned long long)frequency,stats.requests,stats.low_bits_seen,
            (unsigned long long)stats.last_microseconds)>=0;
        if(fclose(file) || !written) {fprintf(stderr,"Cannot finish clock report: %s\n",clock_report);goto done;}
    }
    if(input_anchor_report && !native_replay_write_anchors(&loop,input_anchor_report)) {
        fprintf(stderr,"Cannot write native input anchor report: %s\n",input_anchor_report);goto done;
    }
    if(ppm && !write_ppm(ppm,game)) { fprintf(stderr,"Cannot write PPM: %s\n",ppm); goto done; }
    if(data_out) {
        FILE *file=fopen(data_out,"wb");
        if(!file) { perror(data_out); goto done; }
        int written=fwrite(game->storage.buffers,1,sizeof game->storage.buffers,file)==sizeof game->storage.buffers
            && fwrite(game->storage.source,1,sizeof game->storage.source,file)==sizeof game->storage.source;
        if(fclose(file) || !written) { fprintf(stderr,"Cannot write native data: %s\n",data_out); goto done; }
    }
    putchar('{');
    if(!headless) printf("\"wall_elapsed_us\":%llu,",(unsigned long long)wall_elapsed_us);
    if(game->simulation_time.rate)
        printf("\"simulation_hz\":%.17g,\"simulation_steps\":%u,\"simulation_us\":%llu,\"interpolation_enabled\":%s,",
            (double)simulation_numerator/simulation_denominator,game->simulation_time.steps,(unsigned long long)game->simulation_us,
            "false");
    else if(source_original)
        printf("\"simulation_hz\":%.17g,\"simulation_us\":%llu,\"interpolation_enabled\":%s,",
            74080.0/10287.0,(unsigned long long)game->simulation_us,
            "false");
    printf("\"frame_owner_exit\":%s,\"frames\":%u,\"screen\":\"%s\",\"mode\":%u,\"glyphs\":%u,\"record_updates\":%u,\"scene_frames\":%u,\"terrain_polygons\":%u,\"model_calls\":%u,\"hud_frames\":%u,\"control_frames\":%u,\"scene_selected\":%s,\"stage\":\"%06X\",\"game_tick\":%u,\"timer_pending\":%s,\"timer_yields\":%u,\"display_publications\":%u,\"display_yields\":%u,\"display_pending\":%s,\"displayed_page\":%u,\"postflight_callbacks\":%u,\"postflight_resets\":%u,\"input_passes\":%u,\"input_events\":%u,\"input_queued\":%u,\"update_iterations\":%u,\"replay_iterations\":%u,\"replay_events\":%zu,\"host_replay_events\":%zu,\"host_replay_pending\":%zu,\"replay_started\":%s,\"voice_ticks\":%u,\"voice_publications\":%u,\"voice_levels\":[[%d,%d],[%d,%d],[%d,%d],[%d,%d]],\"sample_requests\":%u,\"sample_frames\":%u,\"nonzero_sample_frames\":%u,\"audio_device\":%s,\"frame_capture_complete\":%s,\"frame_before_tick\":%u,\"frame_after_tick\":%u,\"frame_saved_tick\":%u,\"cpu_emulation\":false,\"chipset_emulation\":false}\n",capture.owner_exit?"true":"false",game->ticks,native_frontend_screen(game),native_menu_selected_mode(game),game->glyphs,game->record_updates,game->scene_frames,game->terrain_polygons,game->model_calls,game->hud_frames,game->control_frames,game->scene_selected?"true":"false",native_game_image.stage_callback,native_game_image.stream_skip,game->flight_timer_pending?"true":"false",game->timer_yields,game->display_publications,game->display_yields,game->display_pending?"true":"false",game->displayed_page,game->postflight_callbacks,game->postflight_resets,game->input_passes,game->input_events,game->input_count,game->update_iterations,loop.iteration,loop.next,next,events-next,loop.started?"true":"false",game->audio.ticks,game->audio.publications,game->audio.channels[0].period,game->audio.channels[0].volume,game->audio.channels[1].period,game->audio.channels[1].volume,game->audio.channels[2].period,game->audio.channels[2].volume,game->audio.channels[3].period,game->audio.channels[3].volume,game->audio.sample_requests,game->audio.sample_frames,game->audio.nonzero_frames,amiga_pcm_active(&audio_output)?"true":"false",capture.complete?"true":"false",capture.before_tick,capture.after_tick,capture.saved_tick);
    if(running && loop.anchor_count && !loop.anchor_complete) {
        fprintf(stderr,"Native anchored input incomplete at native update %u, source position %u: %s\n",
            loop.iteration,loop.source_iteration,loop.anchor_failed?"declared event skipped a key or invalid source position":"--frames limit reached before all declared events");goto done;
    }
    if(running && !loop.anchor_count && iterations && loop.iteration<iterations) {
        fprintf(stderr,"Native input stopped at iteration %u of %u: --frames limit reached%s\n",
                loop.iteration,iterations,loop.started?"":" before main-menu anchor");goto done;
    }
    if(capture.prefix && !capture.complete) {
        fprintf(stderr,"Native frame capture %u did not complete (%u/%u captured)%s\n",capture.iteration,
                capture.captured,capture.count,
                capture.begun?" before the run ended":" on a connected flight frame");goto done;
    }
    if(delta_path && (diagnostics.delta_completed!=diagnostics.delta_count || diagnostics.delta_phase)) {
        fprintf(stderr,"Frame delta did not capture every requested body (%u/%u)\n",
                diagnostics.delta_completed,diagnostics.delta_count);goto done;
    }
    result=0; goto done;
timing_error:
    fprintf(stderr,"Cannot write native frame timing report: %s\n",frame_times);
    goto done;
memory_error:
    fputs("Project heap allocation/free rejected during gameplay\n",stderr);
    goto done;
sdl_error:
    fprintf(stderr,"SDL: %s\n",SDL_GetError());
done:
    amiga_runtime_memory_lock(0);
    native_clock_set_source(NULL,NULL);
    if(amiga_runtime_memory_violations()) result=1;
    free(host_events);
    if(!fa18_flight_trace_close(&trace)) result=1;
    if(!fa18_frame_delta_close(delta)) result=1;
    free(delta);
    if(!native_audio_trace_close(&audio_trace)) result=1;
    if(timing && fclose(timing)) {fprintf(stderr,"Cannot finish native frame timing report: %s\n",frame_times);result=1;}
    if(!amiga_pcm_close(&audio_output)) {fputs("Cannot finish native WAV capture\n",stderr);result=1;}
    native_replay_close(&loop);
    native_pixel_scale_close(&pixel_scale);
    SDL_DestroyTexture(texture); SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window); SDL_Quit();
    if(amiga_sdl_memory_stats().failures) {
        fputs("Fixed SDL memory arena exhausted; no host heap fallback is allowed\n",stderr);result=1;
    }
    if(memory_report) {
        const AmigaSdlMemoryStats final_memory=amiga_sdl_memory_stats();
        FILE *file=fopen(memory_report,"w");
        if(!file) {fprintf(stderr,"Cannot write memory report: %s\n",memory_report);result=1;}
        else {
            int failed=fprintf(file,"{\"sdl_arena_bytes\":%u,\"sdl_startup_bytes\":%zu,\"sdl_peak_bytes\":%zu,\"sdl_gameplay_pool_requests\":%zu,\"sdl_gameplay_growth_bytes\":%zu,\"sdl_failures\":%zu,\"project_gameplay_heap_violations\":%zu,\"pcm_ring_frames\":%u,\"presentation_storage_bytes\":%zu,\"widescreen_storage_bytes\":%zu,\"display_width\":%u,\"display_height\":256,\"display_pixel_aspect\":[%u,%u],\"os_driver_allocations_observed\":false}\n",
                AMIGA_SDL_MEMORY_BYTES,startup_memory.used,final_memory.peak,
                gameplay_memory.requests>=startup_memory.requests?gameplay_memory.requests-startup_memory.requests:0,
                gameplay_memory.used>startup_memory.used?gameplay_memory.used-startup_memory.used:0,
                final_memory.failures,amiga_runtime_memory_violations(),AMIGA_PCM_RING_FRAMES,
                (size_t)0,(size_t)0,view_width,pixel_x,pixel_y)<0;
            if(fclose(file) || failed) result=1;
        }
    }
    if(game) { native_frontend_close(game); free(game); } return result;
}
