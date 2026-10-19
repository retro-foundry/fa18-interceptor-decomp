/* Actual disk-demo physics, not a scheduler-only Hz check. Compare travel
 * with independently integrated displayed knots, and preserve PAL audio. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/clock.h"
#include "game/globals.h"
#include "flight/flight.h"
#include "render/chunky.h"
#include "render/widescreen.h"
#include "render/presentation.h"
#include "cockpit/cockpit.h"
#include "cockpit/hud.h"
#include "platform/runtime_memory.h"
#include "assets/sha256.h"
#include "platform/file_io.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"
static uint64_t now;
static uint64_t clock_read(void *context) {(void)context;return now;}
static char full_hashes[2][30][65];
static int32_t image_position(NativeFrontend *g,uint32_t address) {
    const uint8_t *p=native_storage_span(&g->storage,address,4);
    return (int32_t)((uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3]);
}
static void interpolated(const char *adf,const char *saves) {
    NativeFrontend *g=calloc(1,sizeof *g);NativePresentation *p=calloc(1,sizeof *p);
    char error[256];assert(g && p);assert(native_frontend_open(g,adf,saves,error,sizeof error));
    native_presentation_init(p);g->presentation=p;g->simulation_draw=1;
    native_simulation_time_init(&g->simulation_time,60);
    native_frontend_start_demo(g);native_clock_set_source(clock_read,NULL);
    unsigned phase=0,blends=0,samples=0,moving=0;double distance=0,expected=0;
    const uint32_t actor=CONTROL_RECORDS+512*10;
    amiga_runtime_memory_lock(1);
    for(unsigned step=0;step<1800;++step) {
        now=(uint64_t)(step+1)*1000000/60;phase+=50;const int pal=phase>=60;if(pal) phase-=60;
        int32_t before[3];for(unsigned k=0;k<3;++k) before[k]=rd_s32(GAME_ADDR(Shape_b1_l14_b62_w6E, actor, l14) + 4*k);
        const unsigned speed=GAME_REF(Shape_b1_l14_b62_w6E, actor)->w6E;
        native_frontend_step(g,pal,now);if(pal) native_audio_advance(&g->audio,960,48000);
        if(step>720 && speed && (GAME_REF(Shape_b1_l14_b62_w6E, actor)->b1&0x40)) {
            double square=0;for(unsigned k=0;k<3;++k) {
                const double delta=(int32_t)(rd_u32(GAME_ADDR(Shape_b1_l14_b62_w6E, actor, l14) + 4*k)-(uint32_t)before[k]);square+=delta*delta;
            }
            const double metres=sqrt(square)*5/1024*.3048;
            if(metres<=200) {distance+=metres;expected+=speed/12.0*1852/3600/60;++samples;moving+=square>0;}
        }
        if(p->current_us!=now || p->previous_us==p->current_us) continue;
        const uint64_t span=p->current_us-p->previous_us;assert(span==16666 || span==16667);
        if(p->spawn_mask&(1u<<10)) continue;
        char prior[65],after[65];amiga_sha256_hex(&g->storage,sizeof g->storage,prior);
        const unsigned physics=g->simulation_time.steps,audio=g->audio.ticks;
        const NativeFrontend *frame=native_presentation_draw(p,g,now+span/2);assert(frame!=g);
        const uint32_t alpha=(uint32_t)((span/2)*65536/span);
        for(unsigned k=0;k<3;++k) {
            const int32_t a=image_position(p->previous,actor+20+4*k),b=image_position(p->current,actor+20+4*k);
            const int32_t target=(int32_t)((int64_t)a+((int64_t)b-a)*alpha/65536);
            assert(image_position((NativeFrontend *)frame,actor+20+4*k)==target);
        }
        amiga_sha256_hex(&g->storage,sizeof g->storage,after);
        assert(!strcmp(prior,after) && physics==g->simulation_time.steps && audio==g->audio.ticks);++blends;
    }
    assert(blends>300 && samples>1000 && moving==samples && fabs(distance/expected-1)<.001);
    assert(g->ticks==1500 && g->audio.ticks==1500 && g->audio.sample_frames==1440000);
    assert(!amiga_runtime_memory_violations());
    amiga_runtime_memory_lock(0);native_clock_set_source(NULL,NULL);
    native_frontend_close(g);free(p);free(g);
    printf("Desktop/browser: 60 Hz moving steps, %u interpolated poses at 16.667 ms boundaries; travel ratio %.6f; live state/audio unchanged\n",blends,distance/expected);
}
static void cockpit(const char *adf,const char *saves,int fog) {
    NativeFrontend *g=calloc(1,sizeof *g);NativeChunky *o=calloc(1,sizeof *o);
    NativeWidescreen *w=calloc(1,sizeof *w);char error[256];assert(g && o && w);
    assert(native_frontend_open(g,adf,saves,error,sizeof error));
    native_chunky_attach(g,o,w,g);g->flight_cadence.enabled=1;g->fog_enabled=fog;
    native_frontend_start_demo(g);
    for(unsigned i=0;i<500;++i) native_frontend_tick(g);
    /* Fix the renderer to an aircraft's front cockpit, without executing the
     * demo's later automatic camera cuts. Exercise persistent live pages. */
    native_game_image.page.c4.vars.context_select = 0;native_game_image.page.c4.vars.context_select = 0;native_game_image.page.c4.vars.view_mode = 0;
    native_game_image.page.c4.vars.view_record = 512*10;native_game_image.page.c4.vars.target_record = 10;native_game_image.page.c4.vars.redraw_first = 0;
    native_game_image.page.c4.vars.span_origin = 0;native_game_image.page.c4.vars.span_origin_y = 0;native_game_image.page.c4.vars.redraw_keep_state = 0;
    native_game_image.page.c4.vars.redraw_state_word = 0;native_game_image.page.c4.vars.redraw_state_long = 0;finish_scene_setup();
    uint8_t panel[2][320*55];
    native_simulation_time_init(&g->simulation_time,50);
    native_simulation_time_bind(&g->simulation_time);
    amiga_runtime_memory_lock(1);
    for(unsigned i=0;i<64;++i) {
        const unsigned page=i&1;
        native_game_image.page.c4.vars.draw_page = page;native_game_image.page.c4.vars.page_plane_table = PAGE0_PLANE_TABLE+16*page;
        g->simulation_draw=i<32 || (i%8==7);
        native_simulation_time_step(&g->simulation_time);
        assert(native_flight_draw_body(g,0)==NATIVE_FLIGHT_COMPLETE);
        assert(w->raster_height==145 && native_hud_panel_visible());
        if(i==30 || i==31) memcpy(panel[page],o->pages[page]+320*145,320*55);
        if(i>=32) assert(!memcmp(panel[page],o->pages[page]+320*145,320*55));
    }
    assert(!o->plane_accesses && !amiga_runtime_memory_violations());
    amiga_runtime_memory_lock(0);native_simulation_time_bind(NULL);
    /* A reviewable image from the actual indexed owner. */
    char path[1024];snprintf(path,sizeof path,"%s/cockpit-%d.ppm",saves,fog);
    FILE *f=fopen(path,"wb");assert(f);fprintf(f,"P6\n320 200\n255\n");
    for(unsigned at=0;at<320*200;++at) {
        const unsigned index=o->pages[1][at];
        uint32_t colour=w->atmosphere.palette[index];
        if(!fog || index<32) {
            const unsigned c=g->palette[index&31u];
            colour=(((c>>8)&15)*17u<<16)|(((c>>4)&15)*17u<<8)|((c&15)*17u);
        }
        const uint8_t rgb[3]={colour>>16,colour>>8,colour};assert(fwrite(rgb,1,3,f)==3);
    }
    assert(!fclose(f));
    native_frontend_close(g);native_chunky_detach(o);free(w);free(o);free(g);
    printf("Live cockpit fog %d: both 320x55 panels retained through 64 world/HUD and catch-up frames\n",fog);
}
static void run(const char *adf,const char *saves,unsigned hz,int timed,int catchup) {
    NativeFrontend *g=calloc(1,sizeof *g);NativeChunky *o=calloc(1,sizeof *o);
    NativeWidescreen *w=calloc(1,sizeof *w);char error[256];assert(g && o && w);
    assert(native_frontend_open(g,adf,saves,error,sizeof error));
    native_chunky_attach(g,o,w,g);g->flight_cadence.enabled=1;g->simulation_draw=1;
    o->defer_publication=catchup;
    if(timed) native_simulation_time_init(&g->simulation_time,hz);
    native_frontend_start_demo(g);native_clock_set_source(timed?clock_read:NULL,NULL);
    unsigned phase=0,samples=0,moving=0,physics=0;double distance=0,expected=0;
    const gaddr actor=CONTROL_RECORDS+512*10;now=0;
    amiga_runtime_memory_lock(1);
    for(unsigned step=0;step<hz*30;++step) {
        g->simulation_draw=!catchup || step%8==7;
        now=(uint64_t)(step+1)*1000000/hz;phase+=50;const int pal=phase>=hz;
        if(pal) phase-=hz;
        const int flight=native_flight_enabled(g) && native_game_image.page.c4.vars.post_input_aux;
        int32_t before[3];for(unsigned k=0;k<3;++k) before[k]=rd_s32(GAME_ADDR(Shape_b1_l14_b62_w6E, actor, l14) + 4*k);
        const unsigned speed=GAME_REF(Shape_b1_l14_b62_w6E, actor)->w6E,kind=GAME_REF(Shape_b1_l14_b62_w6E, actor)->b62,active=GAME_REF(Shape_b1_l14_b62_w6E, actor)->b1&0x40;
        native_frontend_step(g,pal,now);physics+=timed && flight;
        if(pal) native_audio_advance(&g->audio,960,48000);
        if(timed && (step+1)%hz==0) {
            char hash[65];amiga_sha256_hex(&g->storage,sizeof g->storage,hash);
            const unsigned second=(step+1)/hz-1,index=hz==60;
            if(catchup) assert(!strcmp(hash,full_hashes[index][second]));
            else strcpy(full_hashes[index][second],hash);
        }
        if(!flight || g->ticks<=600 || !active || !(GAME_REF(Shape_b1_l14_b62_w6E, actor)->b1&0x40) || GAME_REF(Shape_b1_l14_b62_w6E, actor)->b62!=kind) continue;
        if(!timed && !pal) continue;
        double square=0;for(unsigned k=0;k<3;++k) {
            const double delta=(int32_t)(rd_u32(GAME_ADDR(Shape_b1_l14_b62_w6E, actor, l14) + 4*k)-(uint32_t)before[k]);square+=delta*delta;
        }
        const double metres=sqrt(square)*5/1024*.3048;
        if(!speed || metres>200) continue;
        distance+=metres;expected+=(speed/12.0)*1852/3600/(timed?hz:50);
        ++samples;moving+=square>0;
    }
    assert(g->ticks==1500 && g->audio.ticks==1500 && g->audio.sample_frames==1440000);
    assert(!amiga_runtime_memory_violations() && !o->plane_accesses);
    if(catchup) {
        assert(o->publishes==0);native_chunky_publish(g);assert(o->publishes==1);
        assert(!memcmp(g->indices,o->pages[g->displayed_page],320*200));
    }
    printf("%s %u Hz: physics %u, record updates %u, samples %u, moving %u, metres %.6f, knots integral %.6f, ratio %.6f\n",
        catchup?"catch-up":timed?"timed":"legacy reference",hz,physics,g->record_updates,samples,moving,distance,expected,distance/expected);
    if(timed) {
        assert(physics==g->simulation_time.steps);
        assert(samples>500 && moving>samples*.95);
        assert(distance/expected>.98 && distance/expected<1.02);
    }
    amiga_runtime_memory_lock(0);native_frontend_close(g);native_chunky_detach(o);
    native_clock_set_source(NULL,NULL);free(w);free(o);free(g);
}
int main(int argc,char **argv) {
    assert(argc==3);assert(native_file_mkdir(argv[2]));
    char path[1024];assert(snprintf(path,sizeof path,"%s/graphics",argv[2])<(int)sizeof path);
    for(unsigned fog=0;fog<2;++fog) {
    FILE *f=fopen(path,"wb");assert(f);assert(fputc('0'+fog,f)!=EOF && !fclose(f));
    run(argv[1],argv[2],60,0,0);run(argv[1],argv[2],50,1,0);run(argv[1],argv[2],60,1,0);
    run(argv[1],argv[2],50,1,1);run(argv[1],argv[2],60,1,1);
    cockpit(argv[1],argv[2],fog);
    interpolated(argv[1],argv[2]);
    }
    return 0;
}
