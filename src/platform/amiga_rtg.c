#include "platform/amiga.h"
#include "platform/amiga_os.h"
#include "platform/aga_video.h"
#include <graphics/gfxbase.h>
#include <intuition/intuitionbase.h>
#include <cybergraphx/cybergraphics.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/cybergraphics.h>
#include <string.h>
#include "platform/amiga_rtg_copy.h"
#include <stdio.h>

struct GfxBase *GfxBase;
struct IntuitionBase *IntuitionBase;
struct Library *CyberGfxBase;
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
    if(!v->screen || !GetCyberMapAttr(v->screen->RastPort.BitMap,CYBRMATTR_ISCYBERGFX) ||
       GetCyberMapAttr(v->screen->RastPort.BitMap,CYBRMATTR_DEPTH)!=8) {
        snprintf(error,capacity,"Cannot open an 8-bit RTG screen (%ux%u)",width,height);return 0;
    }
    v->width=v->screen->Width;v->height=v->screen->Height;
    /* RTG defaults to 60 Hz independently of chipset PAL. The application
     * accepts a 50 Hz display cadence for an RTG mode configured at 50 Hz. */
    v->service_hz=60;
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
int native_amiga_video_present(NativeAmigaVideo *v,const uint8_t *indices,const uint32_t colours[256],int extended_palette) {
    (void)extended_palette;
    if(!colours && !v->palette_valid)return 0;
    if(colours && (!v->palette_valid || memcmp(colours,v->colours,sizeof v->colours))) {
        memcpy(v->colours,colours,sizeof v->colours);v->palette_valid=1;
        if(!native_aga_palette_packet(colours,0,256,v->packet,770)) return 0;
        LoadRGB32(&v->screen->ViewPort,(ULONG *)v->packet);++v->palette_loads;
    }
    if(!indices) return 1;
    /* A linear LUT8 display exposes CPU memory only while locked. Keep
     * the driver path for banked bitmaps. No OS calls occur inside the copy. */
    if(GetCyberMapAttr(v->screen->RastPort.BitMap,CYBRMATTR_ISLINEARMEM)) {
        ULONG pitch=0,format=~0u,bytes_per_pixel=0,width=0,height=0;uint8_t *base=NULL;
        struct TagItem tags[]={{LBMI_BASEADDRESS,(ULONG)&base},{LBMI_BYTESPERROW,(ULONG)&pitch},
            {LBMI_PIXFMT,(ULONG)&format},{LBMI_BYTESPERPIX,(ULONG)&bytes_per_pixel},
            {LBMI_WIDTH,(ULONG)&width},{LBMI_HEIGHT,(ULONG)&height},{TAG_DONE,0}};
        APTR lock=LockBitMapTagList(v->screen->RastPort.BitMap,tags);
        if(!lock) return 0;
        const int valid=base && format==PIXFMT_LUT8 && bytes_per_pixel==1 &&
            width>=v->width && height>=v->height && pitch>=v->width;
        if(valid) {
            if(pitch==v->width) native_rtg_copy_bytes(base,indices,v->width*v->height);
            else for(unsigned row=0;row<v->height;++row)
                native_rtg_copy_bytes(base+row*pitch,indices+row*v->width,v->width);
        }
        UnLockBitMap(lock);
        if(valid) ++v->transfers;return valid;
    }
    /* Original or fogged 320x200 rows, always transferred at 1:1. */
    const int ok=WritePixelArray((APTR)indices,0,0,(UWORD)v->width,v->window->RPort,0,0,
        (UWORD)v->width,(UWORD)v->height,RECTFMT_LUT8)==v->width*v->height;
    if(ok) ++v->transfers;return ok;
}
void native_amiga_video_close(NativeAmigaVideo *v) {
    if(v->window) {CloseWindow(v->window);v->window=NULL;}
    if(v->screen) {CloseScreen(v->screen);v->screen=NULL;}
    if(CyberGfxBase) {CloseLibrary(CyberGfxBase);CyberGfxBase=NULL;}
    if(IntuitionBase) {CloseLibrary((struct Library *)IntuitionBase);IntuitionBase=NULL;}
    if(GfxBase) {CloseLibrary((struct Library *)GfxBase);GfxBase=NULL;}
}
