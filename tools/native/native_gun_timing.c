/* Actual C1518C gun entries, source replay and local fine-step comparisons.
 * Desktop observer only; copies never seed the live flight. Normal keyboard
 * controls and an ordinarily earned availability log drive the gun pass. */
#include "game/frontend.h"
#include "game/globals.h"
#include "flight/control_effects.h"
#include "render/model.h"
#include "platform/runtime_memory.h"
#include "gun_discovery.h"
#include "game/records.h"
#include "game/game_vars.h"
#include "game/shapes.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"

typedef struct {
    NativeFrontend *game;
    NativeStorage entry,scratch,expected;
    NativeAudio audio;
    NativeSimulationTime fine;
    uint8_t lower[20][64],upper[20][64];
    FILE *out;
    unsigned rate,x7,cases,errors,steps,rounds;
    unsigned lower_ammo,upper_ammo,lower_shots,upper_shots;
    uint16_t retained;
} GunProbe;
static void hex(FILE *out,const uint8_t *bytes) {
    fputc('"',out);for(unsigned i=0;i<64;++i) fprintf(out,"%02x",bytes[i]);fputc('"',out);
}
static void slots(uint8_t bytes[20][64]) {
    for(unsigned i=0;i<20;++i) memcpy(bytes[i],native_storage_range(SLOT_TABLE+64*i,64),64);
}
static void observe(void *context,int completed) {
    GunProbe *p=context;
    if(!completed) {
        memcpy(&p->entry,&p->game->storage,sizeof p->entry);
        p->retained=native_model_retained_result();native_control_effects_observer(NULL,NULL);
        memcpy(&p->scratch,&p->entry,sizeof p->scratch);p->audio=p->game->audio;p->audio.observe=NULL;
        native_storage_bind(&p->scratch);native_audio_bind(&p->audio);
        NativeSimulationTime *saved=native_simulation_time_bind(NULL);
        native_control_effects();memcpy(&p->expected,&p->scratch,sizeof p->expected);
        memcpy(&p->scratch,&p->entry,sizeof p->scratch);p->audio=p->game->audio;p->audio.observe=NULL;
        native_model_retain_result(p->retained);native_simulation_time_init(&p->fine,p->rate);
        if(p->x7) native_simulation_time_init_source_x7(&p->fine);
        p->fine.source_phase=p->fine.denominator-p->fine.numerator;
        native_simulation_time_bind(&p->fine);p->steps=0;
        do {
            p->lower_ammo=CONTROL_RECORD(CONTROL_RECORDS)->f60;p->lower_shots=GAME_REF(Shape_b19_w3A_w3C, native_game_image.page.c1.vars.mode_table)->w3A;
            slots(p->lower);native_simulation_time_step(&p->fine);
            native_control_effects();++p->steps;
        } while(p->steps*p->fine.numerator<p->fine.denominator);
        slots(p->upper);p->upper_ammo=CONTROL_RECORD(CONTROL_RECORDS)->f60;p->upper_shots=GAME_REF(Shape_b19_w3A_w3C, native_game_image.page.c1.vars.mode_table)->w3A;
        native_simulation_time_bind(saved);
        native_storage_bind(&p->game->storage);native_audio_bind(&p->game->audio);
        native_model_retain_result(p->retained);native_control_effects_observer(observe,p);
    } else {
        if(memcmp(&p->game->storage,&p->expected,sizeof p->expected)) ++p->errors;
        const unsigned ammo=CONTROL_RECORD(CONTROL_RECORDS)->f60,shots=GAME_REF(Shape_b19_w3A_w3C, native_game_image.page.c1.vars.mode_table)->w3A;
        fprintf(p->out,"{\"burst\":true,\"tick\":%u,\"ammo\":[%u,%u,%u,%u],\"shots\":[%u,%u,%u,%u]}\n",p->game->ticks,
            native_storage_span(&p->entry,CONTROL_RECORDS+96,2)[0]*256u+native_storage_span(&p->entry,CONTROL_RECORDS+96,2)[1],
            ammo,p->lower_ammo,p->upper_ammo,
            native_storage_span(&p->entry,native_game_image.page.c1.vars.mode_table+58,2)[0]*256u+native_storage_span(&p->entry,native_game_image.page.c1.vars.mode_table+58,2)[1],
            shots,p->lower_shots,p->upper_shots);
        for(unsigned i=0;i<20;i+=2) {
            const gaddr r=SLOT_TABLE+64*i;
            const uint8_t *before=native_storage_span(&p->entry,r,64);
            const unsigned flags=((unsigned)before[38]<<8)|before[39];
            if(!(flags&1) || (flags&0x3000)) continue;
            fprintf(p->out,"{\"tick\":%u,\"slot\":%u,\"steps\":%u,\"numerator\":%u,\"denominator\":%u,\"before\":",
                p->game->ticks,i,p->steps,p->fine.numerator,p->fine.denominator);
            hex(p->out,before);fputs(",\"source\":",p->out);hex(p->out,native_storage_range(r,64));
            fputs(",\"lower\":",p->out);hex(p->out,p->lower[i]);fputs(",\"upper\":",p->out);hex(p->out,p->upper[i]);
            fputs("}\n",p->out);++p->rounds;
        }
        ++p->cases;
    }
}
int main(int argc,char **argv) {
    if(argc!=5) {puts("native_gun_timing ADF SAVES RATE(50|60|x7) OUTPUT");return 1;}
    GunProbe *p=calloc(1,sizeof *p);NativeFrontend *g=calloc(1,sizeof *g);
    if(!p || !g) return 1;
    p->rate=(unsigned)atoi(argv[3]);p->x7=!strcmp(argv[3],"x7");if(p->x7) p->rate=50;
    if(p->rate!=50 && p->rate!=60) return 1;
    p->game=g;p->out=fopen(argv[4],"wb");if(!p->out) return 1;
    char error[256];if(!native_frontend_open(g,argv[1],argv[2],error,sizeof error)) {puts(error);return 1;}
    if(!GAME_REF(Shape_b19_w3A_w3C, native_game_image.page.c1.vars.mode_table)->b19) {puts("Missing earned mode-eight availability");return 1;}
    const unsigned initial_hits=GAME_REF(Shape_b19_w3A_w3C, native_game_image.page.c1.vars.mode_table)->w3C;
    const unsigned times[]={1800,3000,4500,6500,8000,10000,11500,13000};
    const int keys[]={32,54,287,13,13,61,274,116};
    const unsigned durations[]={2,2,2,2,2,10000,20,2};
    GunDiscovery pilot={0};unsigned started=0;native_control_effects_observer(observe,p);amiga_runtime_memory_lock(1);
    fprintf(p->out,"{\"format\":\"FA18_GUN_TIMING_V1\",\"rate\":\"%s\",\"boundary\":\"C1518C\",\"demo_corrections\":false}\n",argv[3]);
    while(g->ticks<20000) {
        if(g->ticks%1000==0) fprintf(p->out,"{\"flight\":true,\"tick\":%u,\"mode\":%u,\"stage\":%u,\"phase\":%u,\"weapon\":%u,\"gun\":%u,\"request\":%u,\"flags\":%u}\n",
            g->ticks,native_game_image.page.c4.vars.mode_select,native_game_image.page.c1.vars.stage_callback,native_game_image.page.c4.vars.player_phase,CONTROL_RECORD(CONTROL_RECORDS)->f63,
            CONTROL_RECORD(CONTROL_RECORDS)->f60,CONTROL_RECORD(CONTROL_RECORDS)->detail_shift,CONTROL_RECORD(CONTROL_RECORDS)->u00.s00.u00.head);
        for(unsigned i=0;i<8;++i) {
            if(g->ticks==times[i]) native_frontend_event(g,keys[i],1);
            if(g->ticks==times[i]+durations[i]) native_frontend_event(g,keys[i],0);
        }
        for(unsigned i=0;i<3;++i) {
            if(g->ticks==11000+20*i) native_frontend_event(g,13,1);
            if(g->ticks==11002+20*i) native_frontend_event(g,13,0);
        }
        if(!started && g->ticks>=10000 && native_game_image.page.c1.vars.stage_callback==STAGE_AFTER_EXPIRY) {
            native_frontend_event(g,61,0);native_frontend_event(g,61,1);started=g->ticks;
        }
        gun_discovery_tick(&pilot,g,GAME_REF(Shape_b19_w3A_w3C, native_game_image.page.c1.vars.mode_table)->w3C!=initial_hits);
        /* Sustained ordinary fire also supplies free-flight/lifetime cases
         * when the aiming pass does not put a target inside the source mesh. */
        if(g->ticks==12500) native_frontend_event(g,32,1);
        if(g->ticks==13500) native_frontend_event(g,32,0);
        native_frontend_tick(g);native_audio_advance(&g->audio,960,48000);
        if(ferror(p->out) || ftell(p->out)>32L*1024*1024) {++p->errors;break;}
    }
    const unsigned hits=(uint16_t)(GAME_REF(Shape_b19_w3A_w3C, native_game_image.page.c1.vars.mode_table)->w3C-initial_hits);
    fprintf(p->out,"{\"finished\":true,\"cases\":%u,\"round_cases\":%u,\"hits\":%u,\"source_replay_errors\":%u,\"violations\":%zu}\n",
        p->cases,p->rounds,hits,p->errors,amiga_runtime_memory_violations());
    printf("cases=%u rounds=%u hits=%u source_replay_errors=%u\n",p->cases,p->rounds,hits,p->errors);
    const int failed=p->errors || !p->rounds || amiga_runtime_memory_violations();
    native_control_effects_observer(NULL,NULL);amiga_runtime_memory_lock(0);native_frontend_close(g);free(g);
    const int closed=fclose(p->out);free(p);return failed || closed;
}
