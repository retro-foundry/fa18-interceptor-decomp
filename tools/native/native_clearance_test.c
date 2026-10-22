/* Exercise the protection-passed / context-request-cleared boundary using
 * ordinary pilot/flight keys, through desktop events and Amiga RAWKEY. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/globals.h"
#include "game/clock.h"
#include "platform/host_keys.h"
#include "platform/file_io.h"
#include "render/chunky.h"
#include "render/widescreen.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"
#include "tool_memory.h"

static unsigned now_us,phase,pal_phase,hz,rate,raw_input;
static const char *capture;
static void capture_clearance(NativeFrontend *g) {
    if(!capture || native_game_image.page.c1.vars.stage_callback!=ROUTINE_QUEUE_MESSAGE_FOUR) return;
    const gaddr directory=0xc3ed0au;
    const gaddr message=directory+(int32_t)rd_s16(GAME_ADDR(Shape_w0, directory, w0) + 2u*70u);
    /* C32CEE's active byte and live text cursor. */
    if(!native_game_image.page.c4.vars.message_state_b || native_game_image.page.c4.vars.message_live_cursor_04<message+4u+32u) return;
    FILE *file=fopen(capture,"wb");assert(file);fputs("P6\n320 200\n255\n",file);
    const uint8_t *indices=g->chunky?g->chunky->pages[g->displayed_page]:g->indices;
    for(unsigned i=0;i<320u*200u;++i) {
        const unsigned rgb=g->palette[indices[i]&31u];
        const uint8_t pixel[3]={(uint8_t)(((rgb>>8)&15u)*17u),(uint8_t)(((rgb>>4)&15u)*17u),(uint8_t)((rgb&15u)*17u)};
        assert(fwrite(pixel,1,3,file)==3);
    }
    assert(!fclose(file));capture=NULL;
}
#ifdef FA18_AMIGA
static NativeTimeSample clock_read(void *context) {
    (void)context;return (NativeTimeSample){now_us/1000000u,now_us%1000000u};
}
#else
static uint64_t clock_read(void *context) {(void)context;return now_us;}
#endif
static void step(NativeFrontend *g) {
    now_us+=1000000u/hz;
    pal_phase+=50;const int pal=pal_phase>=hz;if(pal) pal_phase-=hz;
    phase+=rate;const int due=phase>=hz;if(due) phase-=hz;
    native_frontend_service(g,pal,due,now_us);
    if(pal) native_audio_advance(&g->audio,960,48000);
}
static void ticks(NativeFrontend *g,unsigned n) {while(n--) step(g);}
static void event(NativeFrontend *g,int key,int down) {
    if(raw_input) {
        const int raw=amiga_host_raw_key(key);assert(raw>=0);
        native_frontend_raw_event(g,(uint8_t)raw,down);
    } else native_frontend_event(g,key,down);
}
static void key(NativeFrontend *g,int code) {
    event(g,code,1);ticks(g,2);event(g,code,0);ticks(g,12);
}
static int screen(NativeFrontend *g,enum NativeScreen wanted) {
    for(unsigned i=0;i<5000;++i) {if(g->screen==wanted) return 1;step(g);}
    fprintf(stderr,"Clearance: waiting for screen %u, got %s at %u\n",(unsigned)wanted,native_frontend_screen(g),g->ticks);return 0;
}
static int stage(NativeFrontend *g,unsigned wanted) {
    for(unsigned i=0;i<5000;++i) {
        if(native_game_image.page.c1.vars.stage_callback==wanted) return 1;
        if(native_game_image.page.c4.vars.message_state_c==3) {
            fprintf(stderr,"Clearance blocked on typed code, stage %06lX, tick %u, raw %u, rate %u\n",
                (unsigned long)native_game_image.page.c1.vars.stage_callback,g->ticks,raw_input,rate);return 0;
        }
        capture_clearance(g);
        step(g);
    }
    fprintf(stderr,"Clearance: waiting for stage %06X, got %06lX at %u\n",wanted,(unsigned long)native_game_image.page.c1.vars.stage_callback,g->ticks);return 0;
}
int main(int argc,char **argv) {
    if(argc<5 || argc>7) {fputs("clearance ADF SAVES RATE(25|30|50|60) RAW(0|1) [DIGIT(2|5) [PPM]]\n",stderr);return 2;}
    rate=(unsigned)atoi(argv[3]);raw_input=(unsigned)atoi(argv[4]);
    if((rate!=25 && rate!=30 && rate!=50 && rate!=60) || raw_input>1) return 2;
    hz=rate==30 || rate==60?60:50;
    const unsigned digit=argc>=6?(unsigned)atoi(argv[5]):5;
    capture=argc==7?argv[6]:NULL;
    if(digit!=2 && digit!=5) return 2;
    char config[4096];const uint8_t blank_log[78]={0};
    if(snprintf(config,sizeof config,"%s/config",argv[2])>=(int)sizeof config ||
       !native_file_mkdir(argv[2]) || !native_file_missing(config)) {
        fputs("Clearance test requires a fresh saves directory\n",stderr);return 2;
    }
    FILE *file=fopen(config,"wb");assert(file);
    assert(fwrite(blank_log,1,sizeof blank_log,file)==sizeof blank_log);assert(!fclose(file));
    for(unsigned reload=0;reload<2;++reload) {
        NativeFrontend *g=calloc(1,sizeof *g);char error[256];
        if(!g || !native_frontend_open(g,argv[1],argv[2],error,sizeof error)) {
            fprintf(stderr,"Clearance startup: %s\n",g?error:"allocation failed");return 1;
        }
        NativeChunky *output=calloc(1,sizeof *output);NativeWidescreen *canvas=calloc(1,sizeof *canvas);
        assert(output && canvas);g->fog_enabled=0;
        native_chunky_attach(g,output,canvas,g);output->defer_publication=1;
        now_us=phase=pal_phase=0;
        native_clock_set_source(clock_read,NULL);native_simulation_time_init(&g->simulation_time,rate);
        key(g,32);if(!screen(g,NATIVE_CREDITS)) return 1;key(g,32);
        if(!screen(g,reload?NATIVE_MENU:NATIVE_CALLSIGN)) return 1;
        if(!reload) {
            ticks(g,30);
            for(const char *p="PILOT";*p;++p) key(g,*p);
            key(g,13);if(!screen(g,NATIVE_MENU)) return 1;
        }
        ticks(g,1000);
        /* CONTEXT_REQUEST is also reset by ordinary context transitions. A
         * cleared request must not revoke the independent protection bypass. */
        assert(native_game_image.page.c2.vars.var_C25273==1);native_game_image.page.c4.vars.context_request = 0;
        key(g,'0'+digit);
        /* No Return/key is supplied to acknowledge clearance. */
        if(digit==2) {
            if(!stage(g,STAGE_FOLLOW_MENU_SMOOTHING)) return 1;
            for(unsigned i=0;i<1000 && native_game_image.page.c4.vars.context_state!=5;++i) step(g);
            assert(native_game_image.page.c4.vars.context_state==5 && native_game_image.page.c4.vars.context_request==1);
            key(g,'2');if(!stage(g,STAGE_RESTART_MENU_SMOOTHING)) return 1;
            key(g,'1');
        }
        if(!stage(g,STAGE_AFTER_EXPIRY)) return 1;
        assert(!capture);
        const gaddr directory=0xc3ed0au;
        const gaddr message=directory+(int32_t)rd_s16(GAME_ADDR(Shape_w0, directory, w0) + 2u*70u);
        assert(!strcmp((const char *)native_storage_range(message+4u,33),"   SECURITY CLEARANCE GRANTED   "));
        assert(g->scene_frames && native_game_image.page.c4.vars.message_state_c!=3);
        assert(!output->plane_accesses);
        native_frontend_close(g);native_chunky_detach(output);free(canvas);free(output);free(g);
        native_clock_set_source(NULL,NULL);
        printf("Clearance: %u Hz %s %s reaches flight without code/acknowledgement\n",rate,raw_input?"raw":"host",reload?"reloaded pilot":"new pilot");
    }
    return 0;
}
