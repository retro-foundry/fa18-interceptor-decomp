/* Run against the production RTG backend: read displayed pen indices via
 * graphics.library, independently of the game's indexed framebuffer hash. */
#include "platform/amiga.h"
#include "platform/amiga_os.h"
#include <cybergraphx/cybergraphics.h>
#include <proto/cybergraphics.h>
#include <proto/graphics.h>
#include <intuition/intuitionbase.h>
#include <stdio.h>
#include <stdlib.h>
extern struct Library *CyberGfxBase;
long __stack=262144;
static NativeAmigaVideo video;
static NativeAmigaClock clock_state;
static uint8_t *pixels;
static void cleanup(void) {
    native_amiga_video_close(&video);native_amiga_clock_close(&clock_state);free(pixels);
}
/* A 15/16-bit RTG driver may either zero-fill or replicate low component
 * bits when expanding to RGB888. Compare at the precision of the actual
 * framebuffer, including PC-order RGB565. */
static int same_pixel(unsigned depth,uint32_t actual,uint32_t expected) {
    if(depth==8 || depth>=24) return actual==expected;
    const uint32_t mask=depth==16?0xf8fcf8u:0xf8f8f8u;
    return (actual&mask)==(expected&mask);
}
int main(void) {
    char error[256];uint32_t colours[256];
    atexit(cleanup);pixels=malloc(64003);
    if(!pixels || !native_amiga_clock_open(&clock_state)) {puts("RTG check allocation/clock failed");return 20;}
    if(!native_amiga_video_open(&video,error,sizeof error)) {puts(error);return 20;}
    const unsigned depth=GetCyberMapAttr(video.screen->RastPort.BitMap,CYBRMATTR_DEPTH);
    unsigned scale=video.width/320;
    if(scale>video.height/200) scale=video.height/200;
    const unsigned left=(video.width-320*scale)/2,top=(video.height-200*scale)/2;
    printf("RTG mode %ux%u depth %u, integer scale %u, linear bitmap %lu\n",
        video.width,video.height,depth,scale,(unsigned long)GetCyberMapAttr(video.screen->RastPort.BitMap,CYBRMATTR_ISLINEARMEM));
    fflush(stdout);
    for(unsigned i=0;i<256;++i) colours[i]=depth==8?i*0x010101u:
        ((i&1u)?0xff0000u:0)|((i&2u)?0xff00u:0)|((i&4u)?0xffu:0);
    for(unsigned frame=0;frame<3;++frame) {
        uint8_t *source=pixels+frame;
        for(unsigned y=0;y<200;++y) for(unsigned x=0;x<320;++x)
            source[y*320+x]=(uint8_t)(x*37u+y*73u+frame*91u);
        if(!native_amiga_video_present(&video,source,colours,1)) {puts("RTG present failed");return 20;}
        for(unsigned y=0;y<200;++y) for(unsigned x=0;x<320;++x) {
            unsigned dx=left+x*scale,dy=top+y*scale;
            uint32_t expected=depth==8?source[y*320+x]:colours[source[y*320+x]];
            uint32_t actual=depth==8?(unsigned)ReadPixel(video.window->RPort,dx,dy):
                ReadRGBPixel(video.window->RPort,dx,dy)&0xffffffu;
            if(!same_pixel(depth,actual,expected)) {
                printf("RTG readback mismatch frame %u x %u y %u: %06lx expected %06lx\n",frame,x,y,
                    (unsigned long)actual,(unsigned long)expected);return 20;
            }
            if(scale>1) {
                dx+=scale-1;dy+=scale-1;
                actual=depth==8?(unsigned)ReadPixel(video.window->RPort,dx,dy):
                    ReadRGBPixel(video.window->RPort,dx,dy)&0xffffffu;
                if(!same_pixel(depth,actual,expected)) {puts("RTG integer scaling mismatch");return 20;}
            }
        }
    }
    if(depth!=8) {
        for(unsigned i=0;i<256;++i) colours[i]^=0xffffffu;
        unsigned transfers=video.transfers;
        if(!native_amiga_video_present(&video,NULL,colours,1) || video.transfers!=transfers+1 ||
           !same_pixel(depth,ReadRGBPixel(video.window->RPort,left,top)&0xffffffu,colours[pixels[2]])) {
            puts("High-colour palette-only update failed");return 20;
        }
        puts("High-colour palette-only update passed");
    }
    const uint32_t start=native_amiga_clock_now();
    for(unsigned frame=0;frame<120;++frame)
        if(!native_amiga_video_present(&video,pixels,colours,1)) return 20;
    const unsigned transfers=video.transfers,loads=video.palette_loads;
    if(!native_amiga_video_present(&video,NULL,NULL,1) ||
       video.transfers!=transfers || video.palette_loads!=loads) {
        puts("Retained RTG palette unexpectedly transferred pixels or reloaded");return 20;
    }
    const uint32_t elapsed=native_amiga_clock_now()-start;
    printf("RTG copy: 192000 driver pixel readbacks match; 120 transfers in %lu ticks at %lu Hz; transfers %u palettes %u\n",
        (unsigned long)elapsed,(unsigned long)clock_state.frequency,video.transfers,video.palette_loads);
    return 0;
}
