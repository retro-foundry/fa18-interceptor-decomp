/* Read-only, bounded desktop demo observer. Zero keeps the uncalibrated
 * source timer/display waits. "legacy" uses the pre-adapter calibrated
 * cadence; an optional parallel reference never writes to the fast model. */
#include "game/frontend.h"
#include "game/clock.h"
#include "game/globals.h"
#include "flight/records.h"
#include "render/presentation.h"
#include "render/canvas.h"
#include "render/model.h"
#include "platform/runtime_memory.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t now;
static uint64_t read_clock(void *context) {(void)context;return now;}
typedef struct DemoTrace DemoTrace;
struct DemoTrace {
    FILE *out;
    FILE *flight_stages;
    unsigned stage_samples;
    uint32_t cursor,stage;
    uint16_t flags[16],headers[16],view;
    uint8_t kinds[16],states[16],damage[16],mode,recorder,side;
    unsigned samples;
    /* Desktop experiment only. Neither frontend is copied per frame. The
     * reference owns its own RAM/audio/clock and never receives corrections. */
    DemoTrace *reference;
    NativeFrontend *game;
    uint16_t retained;
    unsigned reference_ticks;
    int failed;
};

static void observe(NativeFrontend *,enum NativeFrameBoundary,uint16_t,void *);

static void reference_step(DemoTrace *t,NativeFrontend *fine,uint32_t cursor) {
    DemoTrace *ref=t->reference;
    if(!ref || !fine->simulation_time.steps || cursor<rd_u32(RECORDER_START)) return;
    const uint64_t fine_now=now;
    const uint16_t fine_retained=native_model_retained_result();
    struct NativeWidescreen *canvas=native_canvas_bind(NULL);
    native_clock_set_source(NULL,NULL);native_model_retain_result(ref->retained);
    /* Same recorded-input cursor, never a fitted wall-clock offset. The
     * complete coarse state for this interval is computed ahead of the fine
     * path. No reference hit/damage/lifetime/AI flags are copied to it. */
    while((!ref->samples || ref->cursor<cursor) && ref->reference_ticks<30000) {
        now=(uint64_t)++ref->reference_ticks*20000;
        native_frontend_step(ref->game,1,now);
        native_audio_advance(&ref->game->audio,960,48000);
        if(ferror(ref->out) || ftell(ref->out)>512L*1024*1024) {t->failed=1;break;}
    }
    if(ref->cursor<cursor) t->failed=1;
    ref->retained=native_model_retained_result();
    native_storage_bind(&fine->storage);native_audio_bind(&fine->audio);
    native_model_retain_result(fine_retained);native_canvas_bind(canvas);
    now=fine_now;native_clock_set_source(read_clock,NULL);native_clock_set(fine->ticks);
}

static void record(FILE *out,gaddr r) {
    fputc('"',out);
    for(unsigned i=0;i<164;++i) fprintf(out,"%02x",rd_u8(r+i));
    fputc('"',out);
}
static void flight_stage(void *context,unsigned r,enum NativeFlightStage stage,int completed,const int32_t point[3]) {
    DemoTrace *t=context;unsigned slot;
    if(r<CONTROL_RECORDS || (r-CONTROL_RECORDS)%512) abort();
    slot=(r-CONTROL_RECORDS)/512;
    if(slot!=0 && slot!=1 && slot!=10) return;
    NativeFrontend *g=t->game;
    fprintf(t->flight_stages,"{\"us\":%llu,\"iteration\":%u,\"source\":%u,\"physics_step\":%u,\"tick\":%u,\"cursor\":%u,"
        "\"source_due\":%u,\"slot\":%u,\"stage\":%u,\"completed\":%u,\"core\":",
        now,g->update_iterations,g->simulation_time.source_steps,g->simulation_time.steps,g->ticks,rd_u32(PLAYBACK_BYTES),
        native_simulation_source_due(),slot,(unsigned)stage,(unsigned)completed);
    record(t->flight_stages,r);
    if(point) fprintf(t->flight_stages,",\"point\":[%d,%d,%d]",point[0],point[1],point[2]);
    fputs("}\n",t->flight_stages);++t->stage_samples;
}
static void observe(NativeFrontend *g,enum NativeFrameBoundary boundary,
                    uint16_t saved_tick,void *context) {
    (void)saved_tick;
    if(boundary!=NATIVE_FRAME_INPUT_BEGIN || !g->update_iterations) return;
    DemoTrace *t=context;
    const uint32_t cursor=rd_u32(PLAYBACK_BYTES),stage=rd_u32(STAGE_CALLBACK);
    if(t->reference) reference_step(t,g,cursor);
    const uint16_t view=rd_u16(VIEW_RECORD);
    const uint8_t mode=rd_u8(MODE_SELECT),recorder=rd_u8(RECORDER_MODE),side=rd_u8(VIEW_SIDE);
    int event=!t->samples || stage!=t->stage || view!=t->view || side!=t->side || mode!=t->mode || recorder!=t->recorder;
    for(unsigned slot=0;slot<16;++slot) {
        const gaddr r=CONTROL_RECORDS+512*slot;
        const uint16_t flags=rd_u16(r),header=rd_u16(r+2);
        const uint8_t kind=rd_u8(r+98),state=rd_u8(r+5),damage=rd_u8(r+32);
        event|=flags!=t->flags[slot] || header!=t->headers[slot] || kind!=t->kinds[slot]
            || state!=t->states[slot] || damage!=t->damage[slot];
        t->flags[slot]=flags;t->headers[slot]=header;t->kinds[slot]=kind;
        t->states[slot]=state;t->damage[slot]=damage;
    }
    /* Retain every fine physics boundary, including motion between recorded
     * input samples. Sampling only cursor changes hides banking and sweeps. */
    if(g->simulation_time.rate || cursor!=t->cursor || event) {
        fprintf(t->out,"{\"us\":%llu,\"iteration\":%u,\"source\":%u,\"physics_step\":%u,\"tick\":%u,\"cursor\":%u,"
            "\"screen\":%u,\"mode\":%u,\"stage\":%u,\"recorder\":%u,\"sequence\":[%u,%u,%u],"
            "\"view\":%u,\"side\":%u,\"target\":%u,\"selected\":%d,\"missile\":%d,\"input\":[%u,%u,%u],\"source_due\":%u,\"records\":[",
            now,g->update_iterations,g->simulation_time.source_steps,g->simulation_time.steps,g->ticks,cursor,g->screen,
            mode,stage,recorder,rd_u8(SEQUENCE_PHASE),rd_u8(SEQUENCE_FLAG),rd_u8(SEQUENCE_STEP),
            view,side,rd_u16(TARGET_RECORD),rd_s16(SELECTED_RECORD),rd_s16(0xc4fdd2u),
            rd_u8(PLAYER_STICK),rd_u16(RECORD_WORD_A),rd_u16(RECORD_WORD_B),native_simulation_source_due());
        for(unsigned slot=0;slot<16;++slot) {if(slot) fputc(',',t->out);record(t->out,CONTROL_RECORDS+512*slot);}
        fputs("]}\n",t->out);++t->samples;
    }
    t->cursor=cursor;t->stage=stage;t->view=view;t->side=side;t->mode=mode;t->recorder=recorder;
}
int main(int argc,char **argv) {
    if(argc!=6 && argc!=8) {puts("native_demo_trace ADF SAVES RATE(0=original|legacy=pre-adapter|50|60|x7) MAX-SECONDS OUTPUT [shadow REFERENCE-OUTPUT|stages STAGE-OUTPUT]");return 1;}
    char *end;
    const int legacy=!strcmp(argv[3],"legacy");
    const int x7=!strcmp(argv[3],"x7");
    const unsigned rate=legacy?0:x7?50:(unsigned)strtoul(argv[3],&end,10);
    if(!legacy && !x7 && (*end || (rate && rate!=50 && rate!=60))) return 1;
    const unsigned seconds=(unsigned)strtoul(argv[4],&end,10);
    const unsigned hz_numerator=x7?NATIVE_SIMULATION_X7_HZ_NUMERATOR:rate?rate:50;
    const unsigned hz_denominator=x7?NATIVE_SIMULATION_X7_HZ_DENOMINATOR:1;
    const double reported_rate=x7?(double)hz_numerator/hz_denominator:rate;
    const char *timing=x7?"x7":legacy?"legacy":rate?"fixed":"original";
    if(*end || !seconds || seconds>600) return 1;
    const int shadow=argc==8 && !strcmp(argv[6],"shadow");
    const int stages=argc==8 && !strcmp(argv[6],"stages");
    if(argc==8 && ((!shadow && !stages) || (shadow && (!rate || x7)))) return 1;
    NativeFrontend *g=calloc(1,sizeof *g);NativePresentation *p=calloc(1,sizeof *p);
    DemoTrace t={0};t.out=fopen(argv[5],"wb");
    if(!g || !p || !t.out) {free(g);free(p);if(t.out) fclose(t.out);return 1;}
    char error[256];
    if(!native_frontend_open(g,argv[1],argv[2],error,sizeof error)) {puts(error);fclose(t.out);free(g);free(p);return 1;}
    native_presentation_init(p);g->presentation=(rate || legacy)?p:NULL;g->simulation_draw=1;
    g->flight_cadence.enabled=rate!=0 || legacy;if(rate) native_simulation_time_init(&g->simulation_time,rate);
    if(x7) native_simulation_time_init_source_x7(&g->simulation_time);
    native_frontend_start_demo(g);native_clock_set_source(rate?read_clock:NULL,NULL);
    t.game=g;
    if(stages) {
        t.flight_stages=fopen(argv[7],"wb");
        if(!t.flight_stages) {native_frontend_close(g);fclose(t.out);free(g);free(p);return 1;}
        fprintf(t.flight_stages,"{\"format\":\"FA18_LIVE_FLIGHT_STAGES_V1\",\"rate\":%.17g,\"timing\":\"%s\","
            "\"recording_start\":%u,\"record_size\":164,\"slots\":[0,1,10]}\n",
            reported_rate,timing,rd_u32(RECORDER_START));
        native_records_flight_observer(flight_stage,&t);
    }
    DemoTrace reference={0};
    if(shadow) {
        t.reference=&reference;
        reference.game=calloc(1,sizeof *reference.game);reference.out=fopen(argv[7],"wb");
        if(!reference.game || !reference.out) {
            free(reference.game);if(reference.out) fclose(reference.out);
            native_frontend_close(g);fclose(t.out);free(g);free(p);return 1;
        }
        t.retained=native_model_retained_result();native_clock_set_source(NULL,NULL);
        if(!native_frontend_open(reference.game,argv[1],argv[2],error,sizeof error)) {
            puts(error);free(reference.game);fclose(reference.out);
            native_frontend_close(g);fclose(t.out);free(g);free(p);return 1;
        }
        reference.game->flight_cadence.enabled=1;reference.game->simulation_draw=1;
        native_frontend_start_demo(reference.game);
        reference.retained=native_model_retained_result();
        reference.game->observe_frame=observe;reference.game->frame_context=&reference;
        native_storage_bind(&g->storage);native_audio_bind(&g->audio);native_model_retain_result(t.retained);
        native_clock_set_source(read_clock,NULL);
        fprintf(reference.out,"{\"format\":\"FA18_DESKTOP_DEMO_V2\",\"boundary\":\"C0EFD4/pre-input\","
            "\"rate\":0,\"timing\":\"legacy\",\"recording_start\":%u,\"recording_capacity\":%u,"
            "\"record_size\":164,\"record_count\":16}\n",rd_u32(RECORDER_START),rd_u32(RECORDER_SIZE));
    }
    fprintf(t.out,"{\"format\":\"FA18_DESKTOP_DEMO_V2\",\"boundary\":\"C0EFD4/pre-input\","
        "\"rate\":%.17g,\"timing\":\"%s\",\"recording_start\":%u,\"recording_capacity\":%u,"
        "\"record_size\":164,\"record_count\":16",
        reported_rate,timing,rd_u32(RECORDER_START),rd_u32(RECORDER_SIZE));
    if(x7) fprintf(t.out,",\"clock_hz_numerator\":%u,\"clock_hz_denominator\":%u,\"source_substeps\":7",
        hz_numerator,hz_denominator);
    fputs("}\n",t.out);
    g->observe_frame=observe;g->frame_context=&t;
    unsigned phase=0;uint32_t cursor=rd_u32(PLAYBACK_BYTES);uint64_t ending=0;
    int failed=0;
    amiga_runtime_memory_lock(1);
    const unsigned max_steps=(unsigned)((uint64_t)seconds*hz_numerator/hz_denominator);
    for(unsigned step=0;step<max_steps;++step) {
        /* This host observer uses a rational wall clock; gameplay scaling
         * remains the exact 32-bit 1/7 lookup-table operation. */
        now=(uint64_t)(step+1)*1000000*hz_denominator/hz_numerator;
        phase+=50*hz_denominator;int pal=phase>=hz_numerator;if(pal) phase-=hz_numerator;
        native_frontend_step(g,pal,now);
        if(pal) native_audio_advance(&g->audio,960,48000);
        const uint32_t next=rd_u32(PLAYBACK_BYTES);
        if(!ending && cursor && next<cursor && rd_u8(RECORDER_MODE)==3) {
            ending=now;
            fprintf(t.out,"{\"demo_end_us\":%llu,\"cursor_before\":%u,\"cursor_after\":%u,"
                "\"player_active\":%u,\"sequence\":%u}\n",
                now,cursor,next,(rd_u16(CONTROL_RECORDS)&0x40)!=0,rd_u8(SEQUENCE_PHASE));
        }
        const long stage_bytes=t.flight_stages?ftell(t.flight_stages):0;
        if(t.failed || ferror(t.out) || (t.flight_stages && ferror(t.flight_stages)) ||
           stage_bytes<0 || ftell(t.out)>512L*1024*1024-stage_bytes) {
            fputs("Demo trace write/budget/reference failure\n",stderr);failed=1;break;
        }
        if(ending && (g->screen==NATIVE_MENU || now-ending>=10000000)) break;
        cursor=next;
    }
    fprintf(t.out,"{\"finished\":true,\"us\":%llu,\"demo_end_us\":%llu,\"screen\":%u,\"mode\":%u,"
        "\"stage\":%u,\"player_active\":%u,\"record_updates\":%u,\"physics_steps\":%u,\"violations\":%u,\"failed\":%s}\n",
        now,ending,g->screen,rd_u8(MODE_SELECT),rd_u32(STAGE_CALLBACK),(rd_u16(CONTROL_RECORDS)&0x40)!=0,
        g->record_updates,g->simulation_time.steps,(unsigned)amiga_runtime_memory_violations(),failed?"true":"false");
    printf("steps=%u updates=%u ticks=%u samples=%u violations=%u\n",g->simulation_time.steps,
        g->record_updates,g->ticks,t.samples,(unsigned)amiga_runtime_memory_violations());
    if(t.reference) {
        fprintf(t.out,"{\"reference_experiment\":true,\"reference_ticks\":%u,"
            "\"frontend_bytes\":%zu,\"writes_to_fast_model\":false}\n",
            reference.reference_ticks,sizeof *g);
        native_storage_bind(&reference.game->storage);
        fprintf(reference.out,"{\"finished\":true,\"us\":%llu,\"demo_end_us\":0,\"screen\":%u,"
            "\"mode\":%u,\"stage\":%u,\"player_active\":%u,\"violations\":%u,\"failed\":%s}\n",
            (uint64_t)reference.reference_ticks*20000,reference.game->screen,
            rd_u8(MODE_SELECT),rd_u32(STAGE_CALLBACK),
            (rd_u16(CONTROL_RECORDS)&0x40)!=0,(unsigned)amiga_runtime_memory_violations(),failed?"true":"false");
    }
    amiga_runtime_memory_lock(0);native_clock_set_source(NULL,NULL);
    if(t.flight_stages) {
        native_records_flight_observer(NULL,NULL);
        fprintf(t.flight_stages,"{\"finished\":true,\"samples\":%u,\"us\":%llu,\"failed\":%s,\"violations\":%u}\n",
            t.stage_samples,now,failed?"true":"false",(unsigned)amiga_runtime_memory_violations());
        if(fclose(t.flight_stages)) failed=1;
    }
    if(t.reference) {native_frontend_close(reference.game);free(reference.game);if(fclose(reference.out)) failed=1;}
    native_frontend_close(g);
    free(p);free(g);if(fclose(t.out)) failed=1;return failed;
}
