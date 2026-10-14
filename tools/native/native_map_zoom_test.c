/* Normal-key free-flight selection: full camera animation at real time.
 * Original model runs separately; no reference state enters a fine run. */
#include "game/frontend.h"
#include "game/globals.h"
#include "game/clock.h"
#include "render/presentation.h"
#include "platform/runtime_memory.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint64_t now;
static uint64_t clock_read(void *context) {(void)context;return now;}
static int32_t position(const NativeFrontend *g,unsigned axis) {
    const uint8_t *b=g->storage.source+SELECTOR_ORIGIN+4*axis-0xc00000u;
    return (int32_t)((uint32_t)b[0]<<24|(uint32_t)b[1]<<16|(uint32_t)b[2]<<8|b[3]);
}
int main(int argc,char **argv) {
    if(argc!=5) return 2;
    const int legacy=!strcmp(argv[3],"legacy"),x7=!strcmp(argv[3],"x7");
    const unsigned rate=legacy?0:x7?50:(unsigned)atoi(argv[3]);
    if(!legacy && rate!=50 && rate!=60) return 2;
    NativeFrontend *g=calloc(1,sizeof *g);NativePresentation *p=calloc(1,sizeof *p);
    NativeStorage *saved=malloc(sizeof *saved);unsigned midpoints=0;int presentation_failed=0;
    FILE *out=fopen(argv[4],"wb");char error[256];if(!g || !p || !out || !saved) return 1;
    if(!native_frontend_open(g,argv[1],argv[2],error,sizeof error)) {puts(error);return 1;}
    g->flight_cadence.enabled=1;g->simulation_draw=1;
    native_presentation_init(p);g->presentation=p;
    if(rate) native_simulation_time_init(&g->simulation_time,rate);
    if(x7) native_simulation_time_init_source_x7(&g->simulation_time);
    native_clock_set_source(rate?clock_read:NULL,NULL);
    const unsigned numerator=x7?NATIVE_SIMULATION_X7_HZ_NUMERATOR:rate?rate:50;
    const unsigned denominator=x7?NATIVE_SIMULATION_X7_HZ_DENOMINATOR:1;
    const unsigned times[]={1800,3000,4100,5000,5400};
    const int keys[]={32,50,13,50,49};
    unsigned pal_phase=0,last_tick=~0u;
    amiga_runtime_memory_lock(1);
    for(unsigned step=0;step<(uint64_t)200*numerator/denominator;++step) {
        if(g->ticks!=last_tick) {
            last_tick=g->ticks;
            for(unsigned i=0;i<5;++i) {
                if(g->ticks==times[i]) native_frontend_event(g,keys[i],1);
                if(g->ticks==times[i]+2) native_frontend_event(g,keys[i],0);
            }
        }
        now=(uint64_t)(step+1)*1000000*denominator/numerator;
        pal_phase+=50*denominator;const int pal=pal_phase>=numerator;if(pal) pal_phase-=numerator;
        const unsigned before=g->record_updates;
        native_frontend_step(g,pal,now);if(pal) native_audio_advance(&g->audio,960,48000);
        if(g->record_updates==before) continue;
        if(rate && step%30==0 && rd_u32(STAGE_CALLBACK)==0xc10c08 && rd_u8(CONTEXT_STATE)==6 &&
           p->captures>1 && p->current_us>p->previous_us && !p->reset_pending) {
            memcpy(saved,&g->storage,sizeof *saved);
            const NativeFrontend *image=native_presentation_draw(p,g,p->current_us+(p->current_us-p->previous_us)/2);
            int moved=0;
            if(image!=g) for(unsigned axis=0;axis<3;++axis) {
                const int32_t a=position(p->previous,axis),b=position(p->current,axis);
                const uint64_t span=p->current_us-p->previous_us;
                const int64_t delta=(int64_t)b-a;
                const int32_t wanted=a+(int32_t)(delta*(int64_t)(span/2)/(int64_t)span);
                /* Requested time is integer microseconds, and the renderer
                 * has Q16 alpha precision; compare to the exact clock ratio. */
                if(llabs((int64_t)position(image,axis)-wanted)>(llabs(delta)+65535)/65536+1)
                    presentation_failed=1;
                moved|=a!=b;
            }
            midpoints+=image!=g && moved;
            if(memcmp(saved,&g->storage,sizeof *saved)) presentation_failed=1;
        }
        fprintf(out,"{\"us\":%llu,\"tick\":%u,\"stage\":%u,\"state\":%u,\"adjust\":%u,\"counter\":%u,\"position\":[%d,%d,%d],\"velocity\":[%d,%d,%d],\"angles\":[%u,%u]}\n",
            now,g->ticks,rd_u32(STAGE_CALLBACK),rd_u8(CONTEXT_STATE),rd_u8(ORIGIN_ADJUSTMENT_MODE),rd_u8(ORIGIN_DETAIL_COUNTER),
            rd_s32(SELECTOR_ORIGIN),rd_s32(SELECTOR_ORIGIN+4),rd_s32(SELECTOR_ORIGIN+8),
            rd_s32(ORIGIN_SMOOTHED_DELTA),rd_s32(ORIGIN_SMOOTHED_DELTA+4),rd_s32(ORIGIN_SMOOTHED_DELTA+8),
            rd_u16(VIEW_PAN),rd_u16(VIEW_ROTATE));
        if(pal && rd_u32(STAGE_CALLBACK)==0xc10dae && rd_u8(CONTEXT_STATE)==0 && g->ticks>5500) break;
    }
    const int passed=rd_u8(MODE_SELECT)==1 && rd_u32(STAGE_CALLBACK)==0xc10dae && !rd_u8(CONTEXT_STATE) &&
        !amiga_runtime_memory_violations() && !presentation_failed && (!rate || midpoints>10);
    fprintf(out,"{\"finished\":true,\"passed\":%s,\"us\":%llu,\"tick\":%u,\"midpoint_checks\":%u,\"presentation_failed\":%u,\"violations\":%zu}\n",
        passed?"true":"false",now,g->ticks,midpoints,presentation_failed,amiga_runtime_memory_violations());
    amiga_runtime_memory_lock(0);
    char path[4096];if(snprintf(path,sizeof path,"%s.dat",argv[4])>=(int)sizeof path) return 1;
    FILE *ram=fopen(path,"wb");if(!ram) return 1;
    const int written=fwrite(g->storage.buffers,1,sizeof g->storage.buffers,ram)==sizeof g->storage.buffers &&
        fwrite(g->storage.source,1,sizeof g->storage.source,ram)==sizeof g->storage.source;
    if(fclose(ram) || !written) return 1;
    native_frontend_close(g);native_clock_set_source(NULL,NULL);free(p);free(g);free(saved);
    return fclose(out) || !passed;
}
