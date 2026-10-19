/* Bounded desktop demo observer. "legacy" runs the offline calibrated
 * oracle. Optional checkpoint assistance is explicit; no second simulation. */
#include "game/frontend.h"
#include "game/clock.h"
#include "game/globals.h"
#include "flight/records.h"
#include "flight/demo_corrections.h"
#include "render/presentation.h"
#include "platform/runtime_memory.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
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
    int recording_fingerprinted;
    uint32_t cursor,stage;
    uint16_t flags[16],headers[16],view;
    uint8_t kinds[16],states[16],damage[16],mode,recorder,side;
    unsigned samples;
    NativeFrontend *game;
    int failed;
};

static void observe(NativeFrontend *,enum NativeFrameBoundary,uint16_t,void *);

static void record(FILE *out,gaddr r) {
    fputc('"',out);
    for(unsigned i=0;i<164;++i) fprintf(out,"%02x",GAME_GET_OFF(u8, Shape_b0, r, b0, i));
    fputc('"',out);
}
static void snapshot_record(FILE *out,const NativeFrontend *game,gaddr r) {
    const uint8_t *core=game->storage.source+r-0xc00000u;
    fputc('"',out);
    for(unsigned i=0;i<164;++i) fprintf(out,"%02x",core[i]);
    fputc('"',out);
}
static void snapshot_pose(FILE *out,const NativeFrontend *game,unsigned slot) {
    const unsigned offsets[6]={20,24,28,102,104,106};
    fputc('[',out);
    for(unsigned i=0;i<6;++i) {
        const uint8_t *v=game->storage.source+CONTROL_RECORDS+512*slot+offsets[i]-0xc00000u;
        const uint32_t value=i<3?((uint32_t)v[0]<<24)|((uint32_t)v[1]<<16)|((uint32_t)v[2]<<8)|v[3]:v[0]*256u+v[1];
        fprintf(out,"%s%d",i?",":"",(int32_t)value);
    }
    fputc(']',out);
}
static void correction_step(void *context,unsigned actor,const int32_t *delta,const int32_t *reference,unsigned input,unsigned phase) {
    DemoTrace *t=context;
    fprintf(t->out,"{\"demo_correction_step\":true,\"us\":%llu,\"physics_step\":%u,\"actor\":%u,\"phase\":%u,\"delta\":[",
        now,t->game->simulation_time.steps,actor,phase);
    for(unsigned i=0;i<NATIVE_DEMO_CORRECTION_FIELDS;++i)
        fprintf(t->out,"%s%d",i?",":"",delta[i]);
    fprintf(t->out,"],\"reference_input\":%u,\"reference_denominator\":%u,\"reference\":[",input,t->game->simulation_time.denominator);
    for(unsigned i=0;i<6;++i) fprintf(t->out,"%s%d",i?",":"",reference[i]);
    fputs("],\"actual\":[",t->out);
    const unsigned slots[3]={0,1,10},offsets[6]={20,24,28,102,104,106};
    const gaddr r=CONTROL_RECORDS+512*slots[actor];
    for(unsigned i=0;i<6;++i) fprintf(t->out,"%s%d",i?",":"",i<3?GAME_GET_OFF(s32, Shape_w0_l0, r, l0, offsets[i]):GAME_GET_OFF(u16, Shape_w0_l0, r, w0, offsets[i]));
    fputs("]}\n",t->out);
}
static void flight_stage(void *context,unsigned r,enum NativeFlightStage stage,int completed,const int32_t point[3]) {
    DemoTrace *t=context;unsigned slot;
    if(r<CONTROL_RECORDS || (r-CONTROL_RECORDS)%512) abort();
    slot=(r-CONTROL_RECORDS)/512;
    if(slot!=0 && slot!=1 && slot!=10) return;
    NativeFrontend *g=t->game;
    fprintf(t->flight_stages,"{\"us\":%llu,\"iteration\":%u,\"source\":%u,\"physics_step\":%u,\"tick\":%u,\"cursor\":%u,"
        "\"source_due\":%u,\"slot\":%u,\"stage\":%u,\"completed\":%u,\"core\":",
        now,g->update_iterations,g->simulation_time.source_steps,g->simulation_time.steps,g->ticks,GAME_VAR_GET(Vars_C4, playback_bytes),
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
    const uint32_t cursor=GAME_VAR_GET(Vars_C4, playback_bytes),stage=GAME_VAR_GET(Vars_C1, stage_callback);
    const uint16_t view=GAME_VAR_GET_AS(u16, Vars_C4, view_record);
    const uint8_t mode=GAME_VAR_GET(Vars_C4, mode_select),recorder=GAME_VAR_GET(Vars_C4, recorder_mode),side=GAME_VAR_GET(Vars_C4, view_side);
    int event=!t->samples || stage!=t->stage || view!=t->view || side!=t->side || mode!=t->mode || recorder!=t->recorder;
    if(!t->recording_fingerprinted && t->cursor<=GAME_VAR_GET(Vars_C4, recorder_start) && cursor==GAME_VAR_GET(Vars_C4, recorder_start)+1 && recorder==3) {
        uint32_t fingerprint=2166136261u;
        const gaddr starts[2]={GAME_VAR_GET(Vars_C4, recorder_start),GAME_VAR_GET(Vars_C4, recorder_words)};
        const unsigned sizes[2]={2045,2045*4};
        for(unsigned lane=0;lane<2;++lane) for(unsigned i=0;i<sizes[lane];++i)
            fingerprint=(fingerprint^GAME_GET_OFF(u8, Shape_b0, starts[lane], b0, i))*16777619u;
        fprintf(t->out,"{\"demo_recording_fingerprint\":%u,\"recording_samples\":2045}\n",fingerprint);
        t->recording_fingerprinted=1;
    }
    for(unsigned slot=0;slot<16;++slot) {
        const gaddr r=CONTROL_RECORDS+512*slot;
        const uint16_t flags=GAME_GET(Shape_w0_w2_b5_b20_b62, r, w0),header=GAME_GET(Shape_w0_w2_b5_b20_b62, r, w2);
        const uint8_t kind=GAME_GET(Shape_w0_w2_b5_b20_b62, r, b62),state=GAME_GET(Shape_w0_w2_b5_b20_b62, r, b5),damage=GAME_GET(Shape_w0_w2_b5_b20_b62, r, b20);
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
            mode,stage,recorder,GAME_VAR_GET(Vars_C4, sequence_phase),GAME_VAR_GET(Vars_C4, sequence_flag),GAME_VAR_GET_AS(u8, Vars_C4, sequence_step),
            view,side,GAME_VAR_GET(Vars_C4, target_record),GAME_VAR_GET(Vars_C4, selected_record),GAME_VAR_GET_AS(s16, Vars_C4, history_record),
            GAME_VAR_GET(Vars_C4, player_stick),GAME_VAR_GET(Vars_C4, record_word_a),GAME_VAR_GET(Vars_C4, record_word_b),native_simulation_source_due());
        for(unsigned slot=0;slot<16;++slot) {if(slot) fputc(',',t->out);record(t->out,CONTROL_RECORDS+512*slot);}
        fputs("]}\n",t->out);++t->samples;
    }
    t->cursor=cursor;t->stage=stage;t->view=view;t->side=side;t->mode=mode;t->recorder=recorder;
}
int main(int argc,char **argv) {
    if(argc!=6 && argc!=8) {puts("native_demo_trace ADF SAVES RATE(0=original|legacy=pre-adapter|50|60|x7) MAX-SECONDS OUTPUT [stages STAGE-OUTPUT|correct 1|natural-missile 1]");return 1;}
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
    const int stages=argc==8 && !strcmp(argv[6],"stages");
    const int natural_missile=argc==8 && !strcmp(argv[6],"natural-missile");
    const int correct=argc==8 && (!strcmp(argv[6],"correct") || natural_missile);
    if(argc==8 && ((!stages && !correct) || (correct && !rate))) return 1;
    NativeDemoCorrections corrections={0};
    if(correct) {
        if(natural_missile) corrections.actor_mask=5;
        corrections.stride=(unsigned)strtoul(argv[7],&end,10);
        if(*end || corrections.stride!=1) {
            fputs("Current-time demo playback requires checkpoint stride 1\n",stderr);return 1;
        }
    }
    NativeFrontend *g=calloc(1,sizeof *g);NativePresentation *p=calloc(1,sizeof *p);
    DemoTrace t={0};t.out=fopen(argv[5],"wb");
    if(!g || !p || !t.out) {free(g);free(p);if(t.out) fclose(t.out);return 1;}
    char error[256];
    if(!native_frontend_open(g,argv[1],argv[2],error,sizeof error)) {puts(error);fclose(t.out);free(g);free(p);return 1;}
    native_presentation_init(p);g->presentation=(rate || legacy)?p:NULL;g->simulation_draw=1;
    g->flight_cadence.enabled=rate!=0 || legacy;if(rate) native_simulation_time_init(&g->simulation_time,rate);
    if(x7) native_simulation_time_init_source_x7(&g->simulation_time);
    if(correct) g->demo_corrections=&corrections;
    native_frontend_start_demo(g);native_clock_set_source(rate?read_clock:NULL,NULL);
    t.game=g;
    if(correct) {corrections.observe=correction_step;corrections.observe_context=&t;}
    if(stages) {
        t.flight_stages=fopen(argv[7],"wb");
        if(!t.flight_stages) {native_frontend_close(g);fclose(t.out);free(g);free(p);return 1;}
        fprintf(t.flight_stages,"{\"format\":\"FA18_LIVE_FLIGHT_STAGES_V1\",\"rate\":%.17g,\"timing\":\"%s\","
            "\"recording_start\":%u,\"record_size\":164,\"slots\":[0,1,10]}\n",
            reported_rate,timing,GAME_VAR_GET(Vars_C4, recorder_start));
        native_records_flight_observer(flight_stage,&t);
    }
    fprintf(t.out,"{\"format\":\"FA18_DESKTOP_DEMO_V2\",\"boundary\":\"C0EFD4/pre-input\","
        "\"rate\":%.17g,\"timing\":\"%s\",\"recording_start\":%u,\"recording_capacity\":%u,"
        "\"record_size\":164,\"record_count\":16",
        reported_rate,timing,GAME_VAR_GET(Vars_C4, recorder_start),GAME_VAR_GET(Vars_C4, recorder_size));
    if(x7) fprintf(t.out,",\"clock_hz_numerator\":%u,\"clock_hz_denominator\":%u,\"source_substeps\":7",
        hz_numerator,hz_denominator);
    if(correct) fprintf(t.out,",\"demo_assisted\":true,\"checkpoint_stride\":%u,\"correction_fields\":\"position/attitude\",\"demo_correction_actor_mask\":%u",
        corrections.stride,corrections.actor_mask?corrections.actor_mask:7);
    fputs("}\n",t.out);
    g->observe_frame=observe;g->frame_context=&t;
    unsigned phase=0;uint32_t cursor=GAME_VAR_GET(Vars_C4, playback_bytes);uint64_t ending=0;
    int failed=0;
    amiga_runtime_memory_lock(1);
    const unsigned max_steps=(unsigned)((uint64_t)seconds*hz_numerator/hz_denominator);
    for(unsigned step=0;step<max_steps;++step) {
        /* This host observer uses a rational wall clock; gameplay scaling
         * remains the exact 32-bit 1/7 lookup-table operation. */
        now=(uint64_t)(step+1)*1000000*hz_denominator/hz_numerator;
        phase+=50*hz_denominator;int pal=phase>=hz_numerator;if(pal) phase-=hz_numerator;
        native_frontend_step(g,pal,now);
        const int missile_pose=correct && (GAME_GET_OFF(u16, ControlRecord, CONTROL_RECORDS, head, 512)&0x40) && !(GAME_GET_OFF(u16, ControlRecord, CONTROL_RECORDS, head, 512)&0x200);
        if(correct && p->captures && (missile_pose || p->demo_pose_mask)) {
            /* Render a genuine halfway presentation, separately from the
             * pre-input physics trace. Missing interpolation is visible here
             * even when a correction-only movement check looks smooth. */
            const uint64_t span=p->current_us-p->previous_us;
            const NativeFrontend *rendered=native_presentation_draw(p,g,p->current_us+span/2);
            const NativeFrontend *poses[3]={p->previous,p->current,rendered};
            if(missile_pose) {
            fprintf(t.out,"{\"demo_missile_presentation\":true,\"physics_step\":%u,\"span_us\":%llu,\"resets\":%u,\"view\":%u,\"poses\":[",
                g->simulation_time.steps,span,p->resets,GAME_VAR_GET_AS(u16, Vars_C4, view_record));
            for(unsigned i=0;i<3;++i) {
                if(i) fputc(',',t.out);
                snapshot_record(t.out,poses[i],CONTROL_RECORDS+512);
            }
            fputs("]}\n",t.out);
            }
            if(p->demo_pose_mask && span) {
                fprintf(t.out,"{\"demo_pose_presentation\":true,\"physics_step\":%u,\"span_us\":%llu,\"mask\":%u,\"poses\":[",
                    g->simulation_time.steps,span,p->demo_pose_mask);
                const unsigned slots[3]={0,1,10};
                for(unsigned i=0;i<3;++i) {
                    if(i) fputc(',',t.out);fputc('[',t.out);
                    for(unsigned actor=0;actor<3;++actor) {if(actor) fputc(',',t.out);snapshot_pose(t.out,poses[i],slots[actor]);}
                    fputc(']',t.out);
                }
                fputs("]}\n",t.out);
            }
        }
        if(pal) native_audio_advance(&g->audio,960,48000);
        const uint32_t next=GAME_VAR_GET(Vars_C4, playback_bytes);
        if(!ending && cursor && next<cursor && GAME_VAR_GET(Vars_C4, recorder_mode)==3) {
            ending=now;
            fprintf(t.out,"{\"demo_end_us\":%llu,\"cursor_before\":%u,\"cursor_after\":%u,"
                "\"player_active\":%u,\"sequence\":%u}\n",
                now,cursor,next,(GAME_GET(ControlRecord, CONTROL_RECORDS, head)&0x40)!=0,GAME_VAR_GET(Vars_C4, sequence_phase));
        }
        const long stage_bytes=t.flight_stages?ftell(t.flight_stages):0;
        if(t.failed || ferror(t.out) || (t.flight_stages && ferror(t.flight_stages)) ||
           stage_bytes<0 || ftell(t.out)>512L*1024*1024-stage_bytes) {
            fputs("Demo trace write/budget failure\n",stderr);failed=1;break;
        }
        if(ending && (g->screen==NATIVE_MENU || now-ending>=10000000)) break;
        cursor=next;
    }
    fprintf(t.out,"{\"finished\":true,\"us\":%llu,\"demo_end_us\":%llu,\"screen\":%u,\"mode\":%u,"
        "\"stage\":%u,\"player_active\":%u,\"record_updates\":%u,\"physics_steps\":%u,\"violations\":%u,\"failed\":%s}\n",
        now,ending,g->screen,GAME_VAR_GET(Vars_C4, mode_select),GAME_VAR_GET(Vars_C1, stage_callback),(GAME_GET(ControlRecord, CONTROL_RECORDS, head)&0x40)!=0,
        g->record_updates,g->simulation_time.steps,(unsigned)amiga_runtime_memory_violations(),failed?"true":"false");
    printf("steps=%u updates=%u ticks=%u samples=%u violations=%u\n",g->simulation_time.steps,
        g->record_updates,g->ticks,t.samples,(unsigned)amiga_runtime_memory_violations());
    if(correct) {
        fprintf(t.out,"{\"demo_corrections\":true,\"checkpoints\":%u,\"actor_frames\":%u,\"skipped\":%u,\"state_bytes\":%zu,\"maximum_error\":[",
            corrections.corrections,corrections.frames,corrections.skipped,sizeof corrections);
        for(unsigned actor=0;actor<3;++actor) {
            fprintf(t.out,"%s[",actor?",":"");
            for(unsigned i=0;i<NATIVE_DEMO_CORRECTION_FIELDS;++i) fprintf(t.out,"%s%u",i?",":"",corrections.maximum_error[actor][i]);
            fputc(']',t.out);
        }
        fputs("]}\n",t.out);
    }
    amiga_runtime_memory_lock(0);native_clock_set_source(NULL,NULL);
    if(t.flight_stages) {
        native_records_flight_observer(NULL,NULL);
        fprintf(t.flight_stages,"{\"finished\":true,\"samples\":%u,\"us\":%llu,\"failed\":%s,\"violations\":%u}\n",
            t.stage_samples,now,failed?"true":"false",(unsigned)amiga_runtime_memory_violations());
        if(fclose(t.flight_stages)) failed=1;
    }
    native_frontend_close(g);
    free(p);free(g);if(fclose(t.out)) failed=1;return failed;
}
