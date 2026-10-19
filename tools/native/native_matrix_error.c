/* Isolate C2D496's timestep mapping from identical real coarse-demo entries.
 * Diagnostic copies and virtual clocks belong only to this desktop tool. */
#include "game/frontend.h"
#include "game/clock.h"
#include "game/globals.h"
#include "flight/record_matrix_update.h"
#include "platform/runtime_memory.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"

typedef struct {
    NativeFrontend *game;
    NativeStorage entry,scratch;
    NativeAudio audio;
    NativeSimulationTime fine;
    uint8_t before[164],expected[164],lower[164],upper[164];
    RecordMatrixRun input;
    gaddr record;
    FILE *out;
    unsigned cases,errors,rate,steps;
} MatrixProbe;

static void core(uint8_t out[164],gaddr record) {
    memcpy(out,native_storage_range(record,164),164);
}
static void hex(FILE *out,const uint8_t r[164]) {
    fputc('"',out);for(unsigned i=0;i<164;++i) fprintf(out,"%02x",r[i]);fputc('"',out);
}
static void observe(void *context,gaddr record,const RecordMatrixRun *input,int completed) {
    MatrixProbe *p=context;
    const unsigned slot=(record-CONTROL_RECORDS)/512;
    if(slot!=0 && slot!=1 && slot!=10) return;
    if(!completed) {
        if(p->record) {++p->errors;return;}
        p->record=record;p->input=*input;core(p->before,record);
        memcpy(&p->entry,&p->game->storage,sizeof p->entry);
        native_matrix_observer(NULL,NULL);
        memcpy(&p->scratch,&p->entry,sizeof p->scratch);p->audio=p->game->audio;
        native_storage_bind(&p->scratch);native_audio_bind(&p->audio);
        NativeSimulationTime *saved=native_simulation_time_bind(NULL);
        RecordMatrixRun source=p->input;
        update_record_nonclass_matrix(record,&source,NULL,NULL);core(p->expected,record);
        memcpy(&p->scratch,&p->entry,sizeof p->scratch);p->audio=p->game->audio;
        native_simulation_time_init(&p->fine,p->rate);native_simulation_time_bind(&p->fine);
        p->steps=0;
        do {
            core(p->lower,record);RecordMatrixRun fine=p->input;
            native_simulation_time_step(&p->fine);
            update_record_nonclass_matrix(record,&fine,NULL,NULL);++p->steps;
        } while(!p->fine.source_due);
        core(p->upper,record);
        native_simulation_time_bind(saved);
        native_storage_bind(&p->game->storage);native_audio_bind(&p->game->audio);
        native_matrix_observer(observe,p);
    } else {
        uint8_t actual[164];core(actual,record);
        if(p->record!=record || memcmp(actual,p->expected,164)) ++p->errors;
        const uint32_t cursor=native_game_image.page.c4.vars.playback_bytes,start=native_game_image.page.c4.vars.recorder_start;
        fprintf(p->out,"{\"sample\":%u,\"slot\":%u,\"tick\":%u,\"steps\":%u,"
            "\"numerator\":%u,\"denominator\":%u,\"before\":",
            cursor>=start?cursor-start:0,slot,p->game->ticks,p->steps,
            p->fine.numerator,p->fine.denominator);
        hex(p->out,p->before);fputs(",\"source\":",p->out);hex(p->out,actual);
        fputs(",\"lower\":",p->out);hex(p->out,p->lower);
        fputs(",\"upper\":",p->out);hex(p->out,p->upper);fputs("}\n",p->out);
        p->record=0;++p->cases;
    }
}
int main(int argc,char **argv) {
    if(argc!=6) {puts("native_matrix_error ADF SAVES RATE(50|60) MAX-SECONDS OUTPUT");return 1;}
    char *end;const unsigned rate=(unsigned)strtoul(argv[3],&end,10);
    if(*end || (rate!=50 && rate!=60)) return 1;
    const unsigned seconds=(unsigned)strtoul(argv[4],&end,10);
    if(*end || !seconds || seconds>600) return 1;
    MatrixProbe *p=calloc(1,sizeof *p);NativeFrontend *g=calloc(1,sizeof *g);
    if(!p || !g) return 1;
    p->game=g;p->rate=rate;p->out=fopen(argv[5],"wb");if(!p->out) return 1;
    char error[256];
    if(!native_frontend_open(g,argv[1],argv[2],error,sizeof error)) {puts(error);return 1;}
    g->flight_cadence.enabled=1;g->simulation_draw=1;
    native_frontend_start_demo(g);native_clock_set_source(NULL,NULL);
    fprintf(p->out,"{\"format\":\"FA18_MATRIX_ERROR_V1\",\"rate\":%u,\"boundary\":\"C2D496\"}\n",rate);
    native_matrix_observer(observe,p);amiga_runtime_memory_lock(1);
    for(unsigned step=0;step<seconds*50;++step) {
        native_frontend_step(g,1,(uint64_t)(step+1)*20000);
        native_audio_advance(&g->audio,960,48000);
        if(ferror(p->out) || ftell(p->out)>512L*1024*1024) {++p->errors;break;}
    }
    fprintf(p->out,"{\"finished\":true,\"cases\":%u,\"source_replay_errors\":%u,\"violations\":%zu}\n",
        p->cases,p->errors,amiga_runtime_memory_violations());
    printf("cases=%u source_replay_errors=%u violations=%zu\n",p->cases,p->errors,amiga_runtime_memory_violations());
    native_matrix_observer(NULL,NULL);amiga_runtime_memory_lock(0);
    native_frontend_close(g);free(g);const int failed=p->errors || fclose(p->out);free(p);return failed;
}
