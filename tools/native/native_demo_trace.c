/* Read-only, bounded desktop demo observer. Rate zero follows the unchanged
 * source timer/display waits, matching --timing original. No Amiga backend. */
#include "game/frontend.h"
#include "game/clock.h"
#include "game/globals.h"
#include "render/presentation.h"
#include "platform/runtime_memory.h"
#include <stdio.h>
#include <stdlib.h>

static uint64_t now;
static uint64_t read_clock(void *context) {(void)context;return now;}
typedef struct {
    FILE *out;
    uint32_t cursor,stage;
    uint16_t flags[16],headers[16],view;
    uint8_t kinds[16],states[16],damage[16],mode,recorder,side;
    unsigned samples;
} DemoTrace;

static void record(FILE *out,gaddr r) {
    fputc('"',out);
    for(unsigned i=0;i<164;++i) fprintf(out,"%02x",rd_u8(r+i));
    fputc('"',out);
}
static void observe(NativeFrontend *g,enum NativeFrameBoundary boundary,
                    uint16_t saved_tick,void *context) {
    (void)saved_tick;
    if(boundary!=NATIVE_FRAME_INPUT_BEGIN || !g->update_iterations) return;
    DemoTrace *t=context;
    const uint32_t cursor=rd_u32(PLAYBACK_BYTES),stage=rd_u32(STAGE_CALLBACK);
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
    if(cursor!=t->cursor || event) {
        fprintf(t->out,"{\"us\":%llu,\"iteration\":%u,\"source\":%u,\"tick\":%u,\"cursor\":%u,"
            "\"screen\":%u,\"mode\":%u,\"stage\":%u,\"recorder\":%u,\"sequence\":[%u,%u,%u],"
            "\"view\":%u,\"side\":%u,\"target\":%u,\"selected\":%d,\"missile\":%d,\"input\":[%u,%u,%u],\"records\":[",
            now,g->update_iterations,g->simulation_time.source_steps,g->ticks,cursor,g->screen,
            mode,stage,recorder,rd_u8(SEQUENCE_PHASE),rd_u8(SEQUENCE_FLAG),rd_u8(SEQUENCE_STEP),
            view,side,rd_u16(TARGET_RECORD),rd_s16(SELECTED_RECORD),rd_s16(0xc4fdd2u),
            rd_u8(PLAYER_STICK),rd_u16(RECORD_WORD_A),rd_u16(RECORD_WORD_B));
        for(unsigned slot=0;slot<16;++slot) {if(slot) fputc(',',t->out);record(t->out,CONTROL_RECORDS+512*slot);}
        fputs("]}\n",t->out);++t->samples;
    }
    t->cursor=cursor;t->stage=stage;t->view=view;t->side=side;t->mode=mode;t->recorder=recorder;
}
int main(int argc,char **argv) {
    if(argc!=6) {puts("native_demo_trace ADF SAVES RATE(0=original|60=fixed) MAX-SECONDS OUTPUT");return 1;}
    char *end;
    const unsigned rate=(unsigned)strtoul(argv[3],&end,10);
    if(*end || (rate && rate!=60)) return 1;
    const unsigned seconds=(unsigned)strtoul(argv[4],&end,10),hz=rate?rate:50;
    if(*end || !seconds || seconds>600) return 1;
    NativeFrontend *g=calloc(1,sizeof *g);NativePresentation *p=calloc(1,sizeof *p);
    DemoTrace t={0};t.out=fopen(argv[5],"wb");
    if(!g || !p || !t.out) {free(g);free(p);if(t.out) fclose(t.out);return 1;}
    char error[256];
    if(!native_frontend_open(g,argv[1],argv[2],error,sizeof error)) {puts(error);fclose(t.out);free(g);free(p);return 1;}
    native_presentation_init(p);g->presentation=rate?p:NULL;g->simulation_draw=1;
    g->flight_cadence.enabled=rate!=0;if(rate) native_simulation_time_init(&g->simulation_time,rate);
    native_frontend_start_demo(g);native_clock_set_source(rate?read_clock:NULL,NULL);
    fprintf(t.out,"{\"format\":\"FA18_DESKTOP_DEMO_V2\",\"boundary\":\"C0EFD4/pre-input\","
        "\"rate\":%u,\"timing\":\"%s\",\"recording_start\":%u,\"recording_capacity\":%u,"
        "\"record_size\":164,\"record_count\":16}\n",
        rate,rate?"fixed":"original",rd_u32(RECORDER_START),rd_u32(RECORDER_SIZE));
    g->observe_frame=observe;g->frame_context=&t;
    unsigned phase=0;uint32_t cursor=rd_u32(PLAYBACK_BYTES);uint64_t ending=0;
    int failed=0;
    amiga_runtime_memory_lock(1);
    for(unsigned step=0;step<hz*seconds;++step) {
        now=(uint64_t)(step+1)*1000000/hz;phase+=50;int pal=phase>=hz;if(pal) phase-=hz;
        native_frontend_step(g,pal,now);
        if(pal) native_audio_advance(&g->audio,960,48000);
        const uint32_t next=rd_u32(PLAYBACK_BYTES);
        if(!ending && cursor && next<cursor && rd_u8(RECORDER_MODE)==3) {
            ending=now;
            fprintf(t.out,"{\"demo_end_us\":%llu,\"cursor_before\":%u,\"cursor_after\":%u,"
                "\"player_active\":%u,\"sequence\":%u}\n",
                now,cursor,next,(rd_u16(CONTROL_RECORDS)&0x40)!=0,rd_u8(SEQUENCE_PHASE));
        }
        if(ferror(t.out) || ftell(t.out)>512L*1024*1024) {fputs("Demo trace write/budget failure\n",stderr);failed=1;break;}
        if(ending && (g->screen==NATIVE_MENU || now-ending>=10000000)) break;
        cursor=next;
    }
    fprintf(t.out,"{\"finished\":true,\"us\":%llu,\"demo_end_us\":%llu,\"screen\":%u,\"mode\":%u,"
        "\"stage\":%u,\"player_active\":%u,\"record_updates\":%u,\"violations\":%u,\"failed\":%s}\n",
        now,ending,g->screen,rd_u8(MODE_SELECT),rd_u32(STAGE_CALLBACK),(rd_u16(CONTROL_RECORDS)&0x40)!=0,
        g->record_updates,(unsigned)amiga_runtime_memory_violations(),failed?"true":"false");
    printf("steps=%u updates=%u ticks=%u samples=%u violations=%u\n",g->simulation_time.steps,
        g->record_updates,g->ticks,t.samples,(unsigned)amiga_runtime_memory_violations());
    amiga_runtime_memory_lock(0);native_clock_set_source(NULL,NULL);native_frontend_close(g);
    free(p);free(g);if(fclose(t.out)) failed=1;return failed;
}
