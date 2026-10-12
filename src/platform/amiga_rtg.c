#include "platform/amiga_rtg.h"
#include "platform/amiga_os.h"
#include "platform/aga_video.h"
#include <exec/memory.h>
#include <graphics/gfxbase.h>
#include <intuition/intuitionbase.h>
#include <devices/inputevent.h>
#include <devices/timer.h>
#include <dos/dos.h>
#include <cybergraphx/cybergraphics.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/cybergraphics.h>
#include <proto/timer.h>
#include <string.h>
#include <stdio.h>

struct GfxBase *GfxBase;
struct IntuitionBase *IntuitionBase;
struct Library *CyberGfxBase;
struct Device *TimerBase;
int native_amiga_video_open(NativeAmigaVideo *v,char *error,size_t capacity) {
    const unsigned width=NATIVE_AMIGA_VIDEO_WIDTH,height=NATIVE_AMIGA_VIDEO_HEIGHT;
    GfxBase=(struct GfxBase *)OpenLibrary("graphics.library",39);
    IntuitionBase=(struct IntuitionBase *)OpenLibrary("intuition.library",39);
    CyberGfxBase=OpenLibrary("cybergraphics.library",40);
    if(!GfxBase || !IntuitionBase || !CyberGfxBase) {
        snprintf(error,capacity,"RTG requires AmigaOS 3.x and cybergraphics.library (Picasso96 or CyberGraphX)");return 0;
    }
    const ULONG mode=BestCModeIDTags(CYBRBIDTG_Depth,8,CYBRBIDTG_NominalWidth,width,
        CYBRBIDTG_NominalHeight,height,TAG_DONE);
    if(mode==INVALID_ID || !IsCyberModeID(mode) || GetCyberIDAttr(CYBRIDATTR_WIDTH,mode)!=width ||
        GetCyberIDAttr(CYBRIDATTR_HEIGHT,mode)!=height || GetCyberIDAttr(CYBRIDATTR_DEPTH,mode)!=8) {
        snprintf(error,capacity,"No 320x200 8-bit RTG screen mode; enable this mode in the uaegfx/RTG monitor");return 0;
    }
    v->screen=OpenScreenTags(NULL,SA_DisplayID,mode,SA_Width,width,SA_Height,height,SA_Depth,8,
        SA_Type,CUSTOMSCREEN,SA_Title,(ULONG)"F/A-18 Interceptor RTG",SA_Quiet,TRUE,
        SA_ShowTitle,FALSE,SA_Draggable,FALSE,SA_AutoScroll,FALSE,TAG_DONE);
    if(!v->screen || !GetCyberMapAttr(v->screen->RastPort.BitMap,CYBRMATTR_ISCYBERGFX)) {
        snprintf(error,capacity,"Cannot open an 8-bit RTG screen (%ux%u)",width,height);return 0;
    }
    v->width=v->screen->Width;v->height=v->screen->Height;
    if(v->width!=width || v->height!=height) {
        snprintf(error,capacity,"RTG screen is %ux%u; exact 320x200 output is required",v->width,v->height);return 0;
    }
    v->window=OpenWindowTags(NULL,WA_CustomScreen,(ULONG)v->screen,WA_Left,0,WA_Top,0,
        WA_Width,v->width,WA_Height,v->height,WA_Borderless,TRUE,WA_Activate,TRUE,
        WA_RMBTrap,TRUE,WA_ReportMouse,TRUE,WA_MouseQueue,32,WA_RptQueue,0,
        WA_IDCMP,IDCMP_RAWKEY|IDCMP_MOUSEMOVE|IDCMP_MOUSEBUTTONS|IDCMP_CLOSEWINDOW|IDCMP_DELTAMOVE,
        TAG_DONE);
    if(!v->window) {
        snprintf(error,capacity,"Cannot open the RTG input window");return 0;
    }
    return 1;
}
int native_amiga_video_events(NativeAmigaVideo *v,NativeFrontend *game) {
    struct IntuiMessage *message;int running=1;
    while((message=(struct IntuiMessage *)GetMsg(v->window->UserPort))) {
        const ULONG kind=message->Class;const UWORD code=message->Code,qualifier=message->Qualifier;
        const WORD x=message->MouseX,y=message->MouseY;ReplyMsg((struct Message *)message);
        if(kind==IDCMP_CLOSEWINDOW) running=0;
        else if(kind==IDCMP_RAWKEY) {
            const unsigned raw=code&0x7f;const int down=(code&0x80)==0;
            if(down && raw==0x33 && (qualifier&IEQUALIFIER_CONTROL)) {running=0;continue;}
            if(qualifier&IEQUALIFIER_REPEAT) continue;
            if(raw==0x60 || raw==0x61) native_frontend_event(game,raw==0x60?304:303,down);
            else native_frontend_raw_event(game,(uint8_t)raw,down);
        } else if(kind==IDCMP_MOUSEMOVE) native_frontend_mouse(game,x,y);
        else if(kind==IDCMP_MOUSEBUTTONS) {
            if(code==SELECTDOWN || code==SELECTUP) native_frontend_button(game,0,code==SELECTDOWN);
            if(code==MENUDOWN || code==MENUUP) native_frontend_button(game,1,code==MENUDOWN);
        }
    }
    return running;
}
int native_amiga_video_present(NativeAmigaVideo *v,const NativeFrontend *game) {
    uint32_t colours[256]={0};
    for(unsigned i=0;i<32;++i) {
        const unsigned c=game->palette[i];
        colours[i]=(((c>>8)&15)*17u<<16)|(((c>>4)&15)*17u<<8)|((c&15)*17u);
    }
    if(!v->palette_valid || memcmp(colours,v->colours,sizeof colours)) {
        memcpy(v->colours,colours,sizeof colours);v->palette_valid=1;
        if(!native_aga_palette_packet(colours,0,256,v->packet,770)) return 0;
        LoadRGB32(&v->screen->ViewPort,(ULONG *)v->packet);
    }
    /* native_display_read_pixels owns the original 320x200 displayed page.
     * Transfer those rows directly: no resampling, padding or extended view. */
    return WritePixelArray((APTR)game->indices,0,0,(UWORD)v->width,v->window->RPort,0,0,
        (UWORD)v->width,(UWORD)v->height,RECTFMT_LUT8)==v->width*v->height;
}
void native_amiga_video_close(NativeAmigaVideo *v) {
    if(v->window) {CloseWindow(v->window);v->window=NULL;}
    if(v->screen) {CloseScreen(v->screen);v->screen=NULL;}
    if(CyberGfxBase) {CloseLibrary(CyberGfxBase);CyberGfxBase=NULL;}
    if(IntuitionBase) {CloseLibrary((struct Library *)IntuitionBase);IntuitionBase=NULL;}
    if(GfxBase) {CloseLibrary((struct Library *)GfxBase);GfxBase=NULL;}
}
int native_amiga_clock_open(NativeAmigaClock *c) {
    c->port=CreateMsgPort();if(!c->port) return 0;
    c->request=(struct timerequest *)CreateIORequest(c->port,sizeof *c->request);
    if(!c->request || OpenDevice(TIMERNAME,UNIT_MICROHZ,(struct IORequest *)c->request,0)) return 0;
    c->opened=1;TimerBase=c->request->tr_node.io_Device;
    struct EClockVal stamp;c->frequency=ReadEClock(&stamp);return c->frequency!=0;
}
uint64_t native_amiga_clock_now(void) {
    struct EClockVal stamp;ReadEClock(&stamp);
    return ((uint64_t)stamp.ev_hi<<32)|stamp.ev_lo;
}
void native_amiga_clock_wait(NativeAmigaClock *c,unsigned microseconds,uint32_t signals) {
    c->request->tr_node.io_Command=TR_ADDREQUEST;
    c->request->tr_time.tv_secs=microseconds/1000000;c->request->tr_time.tv_micro=microseconds%1000000;
    SendIO((struct IORequest *)c->request);
    Wait((1UL<<c->port->mp_SigBit)|signals|SIGBREAKF_CTRL_C);
    if(!CheckIO((struct IORequest *)c->request)) AbortIO((struct IORequest *)c->request);
    WaitIO((struct IORequest *)c->request);
}
void native_amiga_clock_close(NativeAmigaClock *c) {
    if(c->opened) CloseDevice((struct IORequest *)c->request);
    if(c->request) DeleteIORequest((struct IORequest *)c->request);
    if(c->port) DeleteMsgPort(c->port);memset(c,0,sizeof *c);TimerBase=NULL;
}
