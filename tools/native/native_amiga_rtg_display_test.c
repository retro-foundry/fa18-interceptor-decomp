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
int main(void) {
    char error[256];uint32_t colours[256];
    atexit(cleanup);pixels=malloc(64003);
    if(!pixels || !native_amiga_clock_open(&clock_state)) {puts("RTG check allocation/clock failed");return 20;}
    if(!native_amiga_video_open(&video,error,sizeof error)) {puts(error);return 20;}
    printf("Linear RTG bitmap %lu\n",(unsigned long)GetCyberMapAttr(video.screen->RastPort.BitMap,CYBRMATTR_ISLINEARMEM));
    fflush(stdout);
    for(unsigned i=0;i<256;++i) colours[i]=i*0x010101u;
    for(unsigned frame=0;frame<3;++frame) {
        uint8_t *source=pixels+frame;
        for(unsigned y=0;y<200;++y) for(unsigned x=0;x<320;++x)
            source[y*320+x]=(uint8_t)(x*37u+y*73u+frame*91u);
        if(!native_amiga_video_present(&video,source,colours,1)) {puts("RTG present failed");return 20;}
        for(unsigned y=0;y<200;++y) for(unsigned x=0;x<320;++x)
            if((unsigned)ReadPixel(video.window->RPort,x,y)!=source[y*320+x]) {
                printf("RTG readback mismatch frame %u x %u y %u\n",frame,x,y);return 20;
            }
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
