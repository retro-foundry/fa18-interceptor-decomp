#include "audio_guard.h"
#include "game/globals.h"

static int arena(uint32_t at,uint32_t bytes){
    static const uint32_t first[3]={0x8000u,0xc55000u,0x68000u};
    static const uint32_t end[3]={0x12000u,0xc7e000u,0x80000u};
    for(unsigned n=0;n<3;++n)if(at>=first[n] && at<=end[n] && bytes<=end[n]-at)return 1;
    return 0;
}
static uint32_t word(const NativeStorage *s,uint32_t at){
    const uint8_t *p=at>=0xc00000u?s->source+at-0xc00000u:s->buffers+at;
    return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];
}
static int buffer(const NativeStorage *s,const NativePcmBuffer *b){
    if(!b->data)return !b->bytes;
    uintptr_t at=(uintptr_t)b->data-(uintptr_t)s;
    if(at>=sizeof *s || !b->bytes || b->bytes>sizeof *s-at)return 0;
    return arena(at<0x80000u?0xc00000u+(uint32_t)at:(uint32_t)at-0x80000u,b->bytes);
}
int mc_audio_eligible(const NativeAudio *a,const NativeStorage *s){
    if(!a || !s || !a->resolve || a->sample_context!=s || native_storage_source!=s->source)return 0;
    uint32_t visited[32];unsigned count=0;
    for(unsigned channel=0;channel<4;++channel){
        uint32_t descriptor=word(s,VOICE_TABLE+4*channel);
        if(descriptor<0xc4fe28u || descriptor>0xc51000u-24u ||
           word(s,descriptor)!=0xdff0a0u+16*channel || word(s,descriptor+4)!=VOICE_SLOTS+4*channel)return 0;
        if(!buffer(s,&a->streams[channel].current) || !buffer(s,&a->streams[channel].next))return 0;
        uint32_t voice=word(s,VOICE_SLOTS+4*channel);
        while(voice){
            unsigned n=0;while(n<count && visited[n]!=voice)++n;if(n<count)break;
            if(count==32 || !arena(voice,64) || word(s,voice+VOICE_DELAY))return 0;
            visited[count++]=voice;
            unsigned words=(word(s,voice+4)>>1)&65535u;
            if(!arena(word(s,voice)&~1u,words?words<<1:131072u))return 0;
            voice=word(s,voice+32);
        }
    }
    return 1;
}
