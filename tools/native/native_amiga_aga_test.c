/* Run on the selected AGA CPU: compare real assembly with the portable C oracle,
 * then exercise native screen flips, palette changes and resource release. */
#include "platform/amiga.h"
#include "platform/amiga_os.h"
#include "platform/aga_video.h"
#include "platform/kalms_c2p/kalms_c2p.h"
#include <exec/memory.h>
#include <graphics/gfxbase.h>
#include <intuition/intuitionbase.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <stdio.h>
#include <string.h>

enum { PIXELS=64000, PLANE=8000, GUARD=64 };
static int check_guards(const uint8_t *buffer,unsigned written) {
    for(unsigned i=0;i<GUARD;++i)
        if(buffer[i]!=0xa5 || buffer[GUARD+written+i]!=0xa5) return 0;
    return 1;
}
int main(void) {
    uint8_t *src=AllocVec(PIXELS+GUARD,MEMF_FAST);
    uint8_t *actual=AllocVec(PIXELS+2*GUARD,MEMF_CHIP);
    uint8_t *expected=AllocVec(PIXELS,MEMF_FAST);
    NativeAmigaVideo video={0};int result=20;
    const ULONG chip_before=AvailMem(MEMF_CHIP);
    if(!src || !actual || !expected) goto done;
#ifdef FA18_AMIGA_AGA040
    if(!(SysBase->AttnFlags&AFF_68040)) {puts("68040 required");goto done;}
#else
    if(!(SysBase->AttnFlags&AFF_68060)) {puts("68060 required");goto done;}
#endif
    c2p1x1_4_c5_gen_init(320,200,0);
    native_amiga_c2p_original_init(320,200,PLANE);
    c2p1x1_8_c5_040_init(320,200,0,PLANE);
    const unsigned depths[3]={4,NATIVE_AMIGA_C2P_ORIGINAL_PLANES,8};
    for(unsigned which=0;which<3;++which) for(unsigned pattern=0;pattern<4;++pattern) {
        const unsigned depth=depths[which];
        uint32_t random=0x91820374;const unsigned mask=(1u<<depth)-1;
        for(unsigned i=0;i<PIXELS;++i) {
            random=random*1664525u+1013904223u;
            src[i]=(pattern==0?0:pattern==1?mask:pattern==2?i:random>>24)&mask;
        }
        memset(actual,0xa5,PIXELS+2*GUARD);memset(expected,0,PIXELS);
        NativeAgaPlane planes[8];
        for(unsigned p=0;p<8;++p) {
            planes[p].data=expected+p*PLANE;planes[p].bytes=PLANE;planes[p].row_stride=40;
        }
        if(!native_aga_c2p(src,PIXELS,320,200,320,planes)) goto done;
        if(depth==4) c2p1x1_4_c5_gen(src,actual+GUARD);
        else if(depth!=8) native_amiga_c2p_original(src,actual+GUARD);
        else c2p1x1_8_c5_040(src,actual+GUARD);
        if(memcmp(expected,actual+GUARD,PLANE*depth) || !check_guards(actual,PLANE*depth)) {
            printf("C2P mismatch/guard overwrite: depth %u pattern %u\n",depth,pattern);goto done;
        }
    }
    puts("C2P: twelve full-frame comparisons and guards passed");fflush(stdout);
    for(unsigned cycle=0;cycle<3;++cycle) {
        char error[256];
        if(!native_amiga_video_open(&video,error,sizeof error)) {puts(error);goto done;}
        for(unsigned frame=0;frame<120;++frame) {
            const unsigned mode=(frame/15)%3;const int fog=mode==2;
            uint32_t colours[256]={0};
            for(unsigned i=0;i<(fog?256:32);++i)
                colours[i]=(i*19u%256u<<16)|(i*43u%256u<<8)|(i*73u%256u);
            for(unsigned i=0;i<PIXELS;++i) src[i]=((i/320)/10+(i%320)/10+frame)&(fog?255:mode==0?15:31);
            /* A single high bit in the last byte must choose the base 32-colour path. */
            if(mode==0 && frame%15==14) src[PIXELS-1]=16;
            if(!native_amiga_video_present(&video,src,colours,fog)) goto done;
            /* Inspect the OS screen bitmap after DMA has switched, including
             * high-plane clearing when fog is turned off on either buffer. */
            WaitTOF();WaitTOF();
            struct BitMap *bitmap=video.screen->RastPort.BitMap;
            for(unsigned y=0;y<200;y+=17) for(unsigned x=0;x<320;x+=13) {
                unsigned pixel=0;
                for(unsigned p=0;p<8;++p)
                    pixel|=((bitmap->Planes[p][y*40+x/8]>>(7-(x&7)))&1)<<p;
                if(pixel!=src[y*320+x]) {puts("AGA screen pixel mismatch");goto done;}
            }
            {
                unsigned last=0;
                for(unsigned p=0;p<8;++p) last|=(bitmap->Planes[p][PLANE-1]&1u)<<p;
                if(last!=src[PIXELS-1]) {puts("AGA tail/classifier pixel mismatch");goto done;}
            }
            const unsigned transfers=video.transfers,loads=video.palette_loads;
            colours[1]^=0x010101u;
            if(!native_amiga_video_present(&video,NULL,colours,fog) ||
               !native_amiga_video_present(&video,NULL,colours,fog) ||
               !native_amiga_video_present(&video,NULL,NULL,fog) ||
               video.transfers!=transfers || video.palette_loads!=loads+1 ||
               video.screen->RastPort.BitMap!=bitmap) {
                puts("Palette-only update converted/flipped pixels or reloaded an unchanged palette");goto done;
            }
        }
        native_amiga_video_close(&video);
        printf("AGA close cycle %u: Chip %lu bytes\n",cycle+1,(ULONG)AvailMem(MEMF_CHIP));fflush(stdout);
    }
    printf("AGA: 360 flips, 16/32/256-colour transitions and tail detection and three open/close cycles passed; Chip before %lu after %lu\n",
        chip_before,(ULONG)AvailMem(MEMF_CHIP));
    result=0;
done:
    native_amiga_video_close(&video);
    if(src) FreeVec(src);if(actual) FreeVec(actual);if(expected) FreeVec(expected);
    printf("AGA check result: %d\n",result);return result;
}
