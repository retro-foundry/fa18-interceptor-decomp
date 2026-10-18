/* Synthetic recorder exhaustion and real loaded-audio guard checks.
 * Called by the full-workload audit with actual attached game owners. */
#include "cache.h"
#include "audio_guard.h"
#include "game/globals.h"
#include <stdio.h>
#include <stdlib.h>
extern unsigned model_capture_active;
extern uint8_t model_capture_seen[262144];
void model_capture_first(unsigned);
static unsigned mode,completed;
static uint8_t operation_colours[16];
static void require(int ok,const char *what){if(!ok){printf("live-cache-limits failure: %s\n",what);exit(20);}}
static int exercise(unsigned parameters,unsigned frame){
    (void)parameters;(void)frame;
    if(mode==0 && model_capture_active)for(unsigned i=0;i<=MC_WORDS;++i)model_capture_first(i<<2);
    if(mode==1){uint8_t *p=native_canvas_pixels(native_canvas_current());for(unsigned i=0;i<=MC_SPANS;++i){mc_span(p,1,255,1,0);*p^=1;}}
    if(mode==2)model_private_prefix_mark(0,MC_PRIVATE+4);
    ++completed;return 7;
}
static uint8_t operation(unsigned value){
    if(mode==0)return (uint8_t)(value&15u);
    if(mode==1)return (uint8_t)(value|2u);
    if(mode==2)return 224;
    if(mode==3)return (uint8_t)((value&11u)|((value&8u)>>1));
    return operation_colours[value&15u];
}
static int paint(unsigned parameters,unsigned frame){
    (void)parameters;(void)frame;
    uint8_t *p=native_canvas_pixels(native_canvas_current());
    if(mode==0)mc_span(p,256,0x0f0f0f0fu,0,0);
    if(mode==1)mc_span(p,256,0xfdfdfdfdu,0x02020202u,0);
    if(mode==2)mc_span(p,256,0,0xe0e0e0e0u,0);
    if(mode==3)mc_span(p,256,0,0,1);
    for(unsigned i=0;i<256;++i){if(mode==4)mc_pixel(p+i,operation_colours);p[i]=operation(p[i]);}
    ++completed;return 9;
}
void mc_test_operations(void){
    uint8_t *p=native_canvas_pixels(native_canvas_current()),saved[256];
    for(unsigned i=0;i<256;++i)saved[i]=p[i];
    for(unsigned i=0;i<16;++i)operation_colours[i]=(uint8_t)((i&13u)^0xa5u^((i&8u)>>1));
    for(mode=0;mode<5;++mode){
        mc_reset();completed=0;
        for(unsigned i=0;i<256;++i)p[i]=(uint8_t)i;
        require(mc_control(0x70000000u+mode,0x4200,paint,1)==9,"byte operation learning");
        for(unsigned i=0;i<256;++i)require(p[i]==operation(i),"ordinary byte oracle");
        for(unsigned i=0;i<256;++i)p[i]=(uint8_t)(i*13u+7u);
        require(mc_control(0x70000000u+mode,0x4200,paint,1)==9,"byte operation replay");
        for(unsigned i=0;i<256;++i)require(p[i]==operation((i*13u+7u)&255u),"replay varied-byte oracle");
        McStats s=mc_stats();require(s.hits==1 && s.misses==1 && !s.rejected && completed==1,"byte operation really replays");
    }
    for(unsigned i=0;i<256;++i)p[i]=saved[i];
    mc_reset();puts("live-cache-operations 1280 varied-byte replay cases, nibble clearing, material OR, high fill and general cross map passed");
}
static int owner_body(unsigned parameters,unsigned frame){
    (void)parameters;(void)frame;++completed;return 7;
}
static void test_output_owners(void){
    NativeWidescreen *w=native_canvas_current();
    uint8_t *pixels=w->target_indices,*materials=w->target_materials;
    const uintptr_t source=(uintptr_t)native_storage_source;
    const intptr_t offsets[]={0,1,0x7ffff,0x80000,0xfffff,-1,-63999};
    mc_reset();completed=0;
    require(mc_control(0x6fffff04u,0x4200,owner_body,1)==7 && completed==1 &&
        mc_stats().jobs==1 && mc_stats().misses==1 && !mc_stats().rejected,"ordinary output owner admitted");
    for(unsigned plane=0;plane<2;++plane)for(unsigned n=0;n<sizeof offsets/sizeof offsets[0];++n){
        mc_reset();completed=0;uint8_t *alias=(uint8_t *)(source+offsets[n]);
        if(plane)w->target_materials=alias;else w->target_indices=alias;
        require(mc_control(0x6fffff04u,0x4200,owner_body,1)==7 && completed==1 &&
            !mc_stats().jobs && !mc_stats().misses && !mc_stats().hits,"source/output overlap declined");
        w->target_indices=pixels;w->target_materials=materials;
    }
    mc_reset();completed=0;
    require(mc_control(0x6fffff04u,0x4200,owner_body,1)==7 && completed==1 &&
        mc_stats().jobs==1 && mc_stats().misses==1 && !mc_stats().rejected,"output owner admission recovers");
    mc_reset();puts("live-cache-output owners: 14 overlap declines, ordinary admission and recovery passed");
}
void mc_test_limits(void){
    test_output_owners();
    NativeWidescreen *w=native_canvas_current();uint8_t *p=native_canvas_pixels(w),saved=*p;
    for(mode=0;mode<3;++mode){
        mc_reset();completed=0;
        require(mc_control(0xfffffff0u,0x4200,exercise,1)==7,"ordinary result on overflow");
        McStats s=mc_stats();require(completed==1 && s.rejected==1 && s.hits==0,"ordinary body completes on overflow");
        for(unsigned i=0;i<262144;++i)require(model_capture_seen[i]==0,"first-touch flags cleared after overflow");
        *p=saved;
    }
    mode=3;mc_reset();completed=0;
    require(mc_control(0xfffffff0u,0x4200,exercise,1)==7 && mc_control(0xfffffff0u,0x4200,exercise,1)==7,"recovery result");
    McStats s=mc_stats();require(completed==1 && s.hits==1 && s.misses==1 && s.rejected==0,"learning and hit after overflow");
    mc_reset();puts("live-cache-limits source/span/prefix overflow, complete ordinary execution, flag cleanup and recovery passed");
}
static uint32_t get(const NativeStorage *s,uint32_t at){const uint8_t *p=at>=0xc00000u?s->source+at-0xc00000u:s->buffers+at;return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];}
static void put(NativeStorage *s,uint32_t at,uint32_t v){uint8_t *p=at>=0xc00000u?s->source+at-0xc00000u:s->buffers+at;p[0]=(uint8_t)(v>>24);p[1]=(uint8_t)(v>>16);p[2]=(uint8_t)(v>>8);p[3]=(uint8_t)v;}
void mc_test_audio_guard(const NativeAudio *a,NativeStorage *s){
    require(mc_audio_eligible(a,s),"real loaded audio initially eligible");
    uint32_t descriptor=get(s,VOICE_TABLE);
    put(s,VOICE_TABLE,1);require(!mc_audio_eligible(a,s),"bad descriptor rejected");put(s,VOICE_TABLE,descriptor);
    uint32_t output=get(s,descriptor);put(s,descriptor,0);require(!mc_audio_eligible(a,s),"unknown output rejected");put(s,descriptor,output);
    uint32_t slot=get(s,descriptor+4);put(s,descriptor+4,0);require(!mc_audio_eligible(a,s),"aliased slot rejected");put(s,descriptor+4,slot);
    NativeAudio copy=*a;copy.sample_context=NULL;require(!mc_audio_eligible(&copy,s),"unknown sample owner rejected");
    copy=*a;copy.streams[0].current.data=(const int8_t *)s->source;copy.streams[0].current.bytes=1;require(!mc_audio_eligible(&copy,s),"non-audio buffer rejected");
    unsigned active=0;
    for(unsigned c=0;c<4;++c){uint32_t voice=get(s,VOICE_SLOTS+4*c);if(!voice)continue;++active;
        uint32_t delay=get(s,voice+VOICE_DELAY);put(s,voice+VOICE_DELAY,1);require(!mc_audio_eligible(a,s),"active program rejected");put(s,voice+VOICE_DELAY,delay);
        uint32_t sample=get(s,voice);put(s,voice,0);require(!mc_audio_eligible(a,s),"sample alias rejected");put(s,voice,sample);
        uint32_t next=get(s,voice+32);put(s,voice+32,1);require(!mc_audio_eligible(a,s),"unknown next voice rejected");put(s,voice+32,next);
    }
    require(active!=0 && mc_audio_eligible(a,s),"audio state restored after negatives");
    puts("live-cache-audio-guard descriptor/output/slot/owner/buffer/program/sample/link negatives passed");
}
