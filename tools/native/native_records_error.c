/* Whole C1C63E/C22C80 update, replayed from each actual coarse-demo entry.
 * Desktop diagnostic snapshots never reach the live game. */
#include "game/frontend.h"
#include "game/clock.h"
#include "game/globals.h"
#include "flight/records.h"
#include "render/model.h"
#include "platform/runtime_memory.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"

typedef struct {
    uint8_t core[2][164],seen;
    int32_t point[3];
} StageSnapshot;
typedef struct {
    NativeFrontend *game;
    NativeStorage entry,scratch,expected;
    NativeAudio audio;
    NativeSimulationTime fine;
    FILE *out;
    uint8_t lower[16][164],upper[16][164];
    unsigned rate,source_x7,cases,errors,steps;
    uint16_t retained;
    /* Optional detailed capture, bounded to one source and nine fine steps.
     * These snapshots are desktop diagnostic storage only. */
    StageSnapshot stages[10][3][NATIVE_FLIGHT_STAGE_COUNT];
    unsigned capture_stages,stage_step;
} RecordsProbe;
static void flight_stage(void *context,unsigned record,enum NativeFlightStage stage,int completed,const int32_t point[3]) {
    RecordsProbe *p=context;
    if(p->stage_step>=10) abort();
    const unsigned slots[]={0,1,10};
    for(unsigned i=0;i<3;++i) if(record==CONTROL_RECORDS+512*slots[i]) {
        StageSnapshot *s=&p->stages[p->stage_step][i][stage];
        if(s->seen&(1u<<completed)) abort();
        memcpy(s->core[completed],native_storage_range(record,164),164);
        if(point && !completed) memcpy(s->point,point,sizeof s->point);
        s->seen|=1u<<completed;break;
    }
}
static void cores(uint8_t out[16][164]) {
    for(unsigned slot=0;slot<16;++slot) memcpy(out[slot],native_storage_range(CONTROL_RECORDS+512*slot,164),164);
}
static void hex(FILE *out,const uint8_t *r) {
    fputc('"',out);for(unsigned i=0;i<164;++i) fprintf(out,"%02x",r[i]);fputc('"',out);
}
static void live(NativeFrontend *g,enum NativeFrameBoundary boundary,uint16_t saved_tick,void *context) {
    (void)saved_tick;if(boundary!=NATIVE_FRAME_INPUT_BEGIN) return;
    RecordsProbe *p=context;
    fprintf(p->out,"{\"live\":true,\"iteration\":%u,\"tick\":%u,\"cursor\":%u,\"records\":[",
        g->update_iterations,g->ticks,native_game_image.page.c4.vars.playback_bytes);
    for(unsigned slot=0;slot<16;++slot) {if(slot) fputc(',',p->out);hex(p->out,native_storage_range(CONTROL_RECORDS+512*slot,164));}
    fputs("]}\n",p->out);
}
static void observe(void *context,int completed) {
    RecordsProbe *p=context;
    if(!completed) {
        if(p->capture_stages) {
            memset(p->stages,0,sizeof p->stages);p->stage_step=0;
            native_records_flight_observer(flight_stage,p);
        }
        memcpy(&p->entry,&p->game->storage,sizeof p->entry);
        p->retained=native_model_retained_result();native_records_observer(NULL,NULL);
        memcpy(&p->scratch,&p->entry,sizeof p->scratch);p->audio=p->game->audio;p->audio.observe=NULL;
        native_storage_bind(&p->scratch);native_audio_bind(&p->audio);
        NativeSimulationTime *saved=native_simulation_time_bind(NULL);
        native_records_update(NULL);memcpy(&p->expected,&p->scratch,sizeof p->expected);
        memcpy(&p->scratch,&p->entry,sizeof p->scratch);p->audio=p->game->audio;p->audio.observe=NULL;
        native_model_retain_result(p->retained);
        native_simulation_time_init(&p->fine,p->rate);
        if(p->source_x7) native_simulation_time_init_source_x7(&p->fine);
        p->fine.source_phase=p->fine.denominator-p->fine.numerator;
        native_simulation_time_bind(&p->fine);p->steps=0;
        do {
            cores(p->lower);native_simulation_time_step(&p->fine);
            p->stage_step=p->steps+1;
            native_records_update(NULL);++p->steps;
        } while(p->steps*p->fine.numerator<p->fine.denominator);
        cores(p->upper);native_simulation_time_bind(saved);
        if(p->capture_stages) native_records_flight_observer(NULL,NULL);
        native_storage_bind(&p->game->storage);native_audio_bind(&p->game->audio);
        native_model_retain_result(p->retained);native_records_observer(observe,p);
    } else {
        if(memcmp(&p->game->storage,&p->expected,sizeof p->expected)) ++p->errors;
        const uint32_t cursor=native_game_image.page.c4.vars.playback_bytes,start=native_game_image.page.c4.vars.recorder_start;
        for(unsigned slot=0;slot<16;++slot) if(slot==0 || slot==1 || slot==10) {
            const gaddr r=CONTROL_RECORDS+512*slot;
            fprintf(p->out,"{\"sample\":%u,\"slot\":%u,\"tick\":%u,\"steps\":%u,\"numerator\":%u,\"denominator\":%u,\"before\":",
                cursor>=start?cursor-start:0,slot,p->game->ticks,p->steps,p->fine.numerator,p->fine.denominator);
            hex(p->out,native_storage_span(&p->entry,r,164));fputs(",\"source\":",p->out);
            hex(p->out,native_storage_range(r,164));fputs(",\"lower\":",p->out);hex(p->out,p->lower[slot]);
            fputs(",\"upper\":",p->out);hex(p->out,p->upper[slot]);
            if(p->capture_stages) {
                const unsigned actor=slot==0?0:slot==1?1:2;
                unsigned count=0;
                for(unsigned step=0;step<=p->steps;++step) for(unsigned stage=0;stage<NATIVE_FLIGHT_STAGE_COUNT;++stage)
                    count+=p->stages[step][actor][stage].seen!=0;
                int comma=0;fprintf(p->out,",\"stage_count\":%u,\"stages\":[",count);
                for(unsigned step=0;step<=p->steps;++step) for(unsigned stage=0;stage<NATIVE_FLIGHT_STAGE_COUNT;++stage) {
                    const StageSnapshot *s=&p->stages[step][actor][stage];
                    if(!s->seen) continue;
                    if(s->seen!=3) abort();
                    if(comma++) fputc(',',p->out);
                    fprintf(p->out,"{\"step\":%u,\"stage\":%u,\"before\":",step,stage);
                    hex(p->out,s->core[0]);fputs(",\"after\":",p->out);hex(p->out,s->core[1]);
                    if(stage==NATIVE_FLIGHT_QUERY) fprintf(p->out,",\"point\":[%d,%d,%d]",s->point[0],s->point[1],s->point[2]);
                    fputc('}',p->out);
                }
                fputc(']',p->out);
            }
            fputs("}\n",p->out);
        }
        ++p->cases;
    }
}
int main(int argc,char **argv) {
    if(argc<6 || argc>7 || (argc==7 && strcmp(argv[6],"stages"))) {
        puts("native_records_error ADF SAVES RATE(50|60|x7) MAX-SECONDS OUTPUT [stages]");return 1;
    }
    const int source_x7=!strcmp(argv[3],"x7");
    char *end;const unsigned rate=source_x7?50:(unsigned)strtoul(argv[3],&end,10);
    if(!source_x7 && (*end || (rate!=50 && rate!=60))) return 1;
    const unsigned seconds=(unsigned)strtoul(argv[4],&end,10);
    if(*end || !seconds || seconds>600) return 1;
    RecordsProbe *p=calloc(1,sizeof *p);NativeFrontend *g=calloc(1,sizeof *g);
    if(!p || !g) return 1;p->game=g;p->rate=rate;p->source_x7=source_x7;p->out=fopen(argv[5],"wb");if(!p->out) return 1;
    p->capture_stages=argc==7;
    char error[256];if(!native_frontend_open(g,argv[1],argv[2],error,sizeof error)) {puts(error);return 1;}
    g->flight_cadence.enabled=1;g->simulation_draw=1;native_frontend_start_demo(g);native_clock_set_source(NULL,NULL);
    g->observe_frame=live;g->frame_context=p;
    const double reported_rate=source_x7?(double)NATIVE_SIMULATION_X7_HZ_NUMERATOR/NATIVE_SIMULATION_X7_HZ_DENOMINATOR:rate;
    fprintf(p->out,"{\"format\":\"FA18_RECORDS_ERROR_V1\",\"rate\":%.17g,\"boundary\":\"C1C63E/C22C80\",\"capture_stages\":%s",
        reported_rate,p->capture_stages?"true":"false");
    if(source_x7) fputs(",\"timing\":\"x7\",\"source_substeps\":7",p->out);
    fputs("}\n",p->out);
    native_records_observer(observe,p);amiga_runtime_memory_lock(1);
    for(unsigned step=0;step<seconds*50;++step) {
        native_frontend_step(g,1,(uint64_t)(step+1)*20000);native_audio_advance(&g->audio,960,48000);
        if(ferror(p->out) || ftell(p->out)>512L*1024*1024) {++p->errors;break;}
    }
    fprintf(p->out,"{\"finished\":true,\"cases\":%u,\"source_replay_errors\":%u,\"violations\":%zu}\n",p->cases,p->errors,amiga_runtime_memory_violations());
    printf("cases=%u source_replay_errors=%u violations=%zu\n",p->cases,p->errors,amiga_runtime_memory_violations());
    native_records_observer(NULL,NULL);amiga_runtime_memory_lock(0);native_frontend_close(g);free(g);
    const int failed=p->errors || fclose(p->out);free(p);return failed;
}
