/* Select the demo through its ordinary menu route and let it repeat. Guidance
 * must belong to the new recording, including after the old sentinel. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/globals.h"
#include "game/clock.h"
#include "menu/menu.h"
#include "flight/demo_corrections.h"
#include "platform/file_io.h"
#include "platform/runtime_memory.h"
#include "render/chunky.h"
#include "render/widescreen.h"
#include "game/records.h"
#include "game/game_vars.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "game/game_image.h"
#include "tool_memory.h"

static uint32_t now_us;
#ifdef FA18_AMIGA
static NativeTimeSample clock_read(void *context) {
    (void)context;return (NativeTimeSample){now_us/1000000u,now_us%1000000u};
}
#else
static uint64_t clock_read(void *context) {(void)context;return now_us;}
#endif
int main(int argc,char **argv) {
    assert(argc==3 && native_file_mkdir(argv[2]));
    NativeFrontend *g=calloc(1,sizeof *g);NativeChunky *o=calloc(1,sizeof *o);
    NativeWidescreen *w=calloc(1,sizeof *w);NativeDemoCorrections corrections={0};char error[256];
    assert(g && o && w && native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_chunky_attach(g,o,w,g);o->defer_publication=1;g->fog_enabled=0;
    g->flight_cadence.enabled=1;g->demo_corrections=&corrections;
    native_simulation_time_init(&g->simulation_time,30);native_clock_set_source(clock_read,NULL);
    native_frontend_start_menu(g);
    native_menu_resume(&g->menu_setup,g->menu_setup.ready_tick);
    native_menu_key(g,'1',1);native_menu_key(g,'1',0);native_menu_tick(g);
    for(unsigned session=0;session<2;++session) {
        unsigned phase=0,pal_phase=0,hit=0,maximum=0,started=0,ended=0;
        amiga_runtime_memory_lock(1);
        for(unsigned step=1;step<=330*60;++step) {
            now_us+=16666u+(step%3!=0);
            phase+=30;const int due=phase>=60;if(due)phase-=60;
            pal_phase+=50;const int pal=pal_phase>=60;if(pal)pal_phase-=60;
            native_frontend_service(g,pal,due,now_us);
            if(pal)native_audio_advance(&g->audio,960,48000);
            const unsigned cursor=native_game_image.page.c4.vars.playback_bytes-native_game_image.page.c4.vars.recorder_start;
            if(native_game_image.page.c1.vars.stage_callback==ROUTINE_POST_INPUT_MATCH || (cursor>1 && cursor<100 && native_game_image.page.c4.vars.recorder_mode==3))started=1;
            if(maximum<2045 && cursor>4 && cursor<100 && native_game_image.page.c4.vars.recorder_mode==3) {
                assert(corrections.initialized && !corrections.stopped);
            }
            if(started && cursor>100 && cursor<=2045 && (rd_u16(GAME_ADDR(ControlRecord, CONTROL_RECORDS, u00.s00.u00.head) + 512*10 + 2)&0x1000u))hit=1;
            if(maximum==2045 && cursor<2045) {ended=1;break;}
            if(cursor<=2045 && cursor>maximum)maximum=cursor;
        }
        amiga_runtime_memory_lock(0);
        printf("menu demo %u: samples=%u hit=%u ended=%u corrections=%u\n",
            session+1,maximum,hit,ended,corrections.corrections);fflush(stdout);
        assert(started && maximum==2045 && hit && ended && corrections.initialized && corrections.corrections);
        assert(!amiga_runtime_memory_violations() && !o->plane_accesses);
    }
    native_clock_set_source(NULL,NULL);native_frontend_close(g);native_chunky_detach(o);
    free(w);free(o);free(g);return 0;
}
