#include "platform/amiga.h"
#include "platform/amiga_os.h"
#include "platform/aga_video.h"
#include <exec/memory.h>
#include <graphics/displayinfo.h>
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

typedef struct {
    unsigned depth,scale,left,top;
    uint8_t *frame,*last_indices;
    int have_indices;
} RtgPresentation;

static int rtg_mode_dimensions(ULONG mode,unsigned *width,unsigned *height,unsigned *depth) {
    if(mode==INVALID_ID || !IsCyberModeID(mode)) return 0;
    *width=GetCyberIDAttr(CYBRIDATTR_WIDTH,mode);
    *height=GetCyberIDAttr(CYBRIDATTR_HEIGHT,mode);
    *depth=GetCyberIDAttr(CYBRIDATTR_DEPTH,mode);
    return *width>=NATIVE_AMIGA_VIDEO_WIDTH && *height>=NATIVE_AMIGA_VIDEO_HEIGHT &&
        *width<=UINT16_MAX/4u && *height<=INT16_MAX &&
        (*depth==8 || *depth==15 || *depth==16 || *depth==24 || *depth==32);
}

static ULONG rtg_mode(unsigned *width,unsigned *height,unsigned *depth) {
    const ULONG original=BestCModeIDTags(CYBRBIDTG_Depth,8,
        CYBRBIDTG_NominalWidth,NATIVE_AMIGA_VIDEO_WIDTH,
        CYBRBIDTG_NominalHeight,NATIVE_AMIGA_VIDEO_HEIGHT,TAG_DONE);
    const int usable=rtg_mode_dimensions(original,width,height,depth);
    if(usable && *width==NATIVE_AMIGA_VIDEO_WIDTH && *height==NATIVE_AMIGA_VIDEO_HEIGHT && *depth==8)
        return original;

    /* VideoCore installations can expose only the user's configured P96
     * modes. Select the smallest usable RTG screen, preferring indexed colour
     * when two modes have equal dimensions. The flight raster stays 320x200. */
    ULONG best=usable?original:INVALID_ID;
    uint32_t area=usable?(uint32_t)(*width)*(*height):UINT32_MAX;
    for(ULONG id=NextDisplayInfo(INVALID_ID);id!=INVALID_ID;id=NextDisplayInfo(id)) {
        unsigned w,h,d;
        if(!rtg_mode_dimensions(id,&w,&h,&d)) continue;
        const uint32_t pixels=(uint32_t)w*h;
        if(pixels<area || (pixels==area && d<*depth)) {
            best=id;area=pixels;*width=w;*height=h;*depth=d;
        }
    }
    return best;
}

static int prepare_presentation(NativeAmigaVideo *v,unsigned depth,char *error,size_t capacity) {
    if(depth==8 && v->width==NATIVE_AMIGA_VIDEO_WIDTH && v->height==NATIVE_AMIGA_VIDEO_HEIGHT) return 1;
    const size_t source_bytes=NATIVE_AMIGA_VIDEO_WIDTH*NATIVE_AMIGA_VIDEO_HEIGHT;
    const size_t pitch=(size_t)v->width*(depth==8?1u:4u);
    const size_t retained=depth==8?0:source_bytes;
    if(v->height>(SIZE_MAX-sizeof(RtgPresentation)-retained)/pitch) {
        snprintf(error,capacity,"RTG screen is too large for the presentation buffer");return 0;
    }
    const size_t bytes=pitch*v->height;
    RtgPresentation *r=AllocVec(sizeof *r+bytes+retained,MEMF_FAST|MEMF_CLEAR);
    if(!r) {snprintf(error,capacity,"Cannot allocate RTG presentation buffer in Fast RAM");return 0;}
    r->depth=depth;
    r->scale=v->width/NATIVE_AMIGA_VIDEO_WIDTH;
    if(r->scale>v->height/NATIVE_AMIGA_VIDEO_HEIGHT) r->scale=v->height/NATIVE_AMIGA_VIDEO_HEIGHT;
    r->left=(v->width-NATIVE_AMIGA_VIDEO_WIDTH*r->scale)/2u;
    r->top=(v->height-NATIVE_AMIGA_VIDEO_HEIGHT*r->scale)/2u;
    r->frame=(uint8_t *)(r+1);
    r->last_indices=retained?r->frame+bytes:NULL;
    v->backend=r;
    return 1;
}

int native_amiga_video_open(NativeAmigaVideo *v,char *error,size_t capacity) {
    unsigned width=0,height=0,depth=0;
    GfxBase=(struct GfxBase *)OpenLibrary("graphics.library",39);
    IntuitionBase=(struct IntuitionBase *)OpenLibrary("intuition.library",39);
    CyberGfxBase=OpenLibrary("cybergraphics.library",40);
    if(!GfxBase || !IntuitionBase || !CyberGfxBase) {
        snprintf(error,capacity,"RTG requires AmigaOS 3.x and cybergraphics.library (Picasso96 or CyberGraphX)");return 0;
    }
    const ULONG mode=rtg_mode(&width,&height,&depth);
    if(mode==INVALID_ID) {
        snprintf(error,capacity,"No usable RTG screen mode; enable a 320x200 or larger indexed or high-colour mode");return 0;
    }
    v->screen=OpenScreenTags(NULL,SA_DisplayID,mode,SA_Width,width,SA_Height,height,SA_Depth,depth,
        SA_Type,CUSTOMSCREEN,SA_Title,(ULONG)"F/A-18 Interceptor RTG",SA_Quiet,TRUE,
        SA_ShowTitle,FALSE,SA_Draggable,FALSE,SA_AutoScroll,FALSE,TAG_DONE);
    if(!v->screen || !GetCyberMapAttr(v->screen->RastPort.BitMap,CYBRMATTR_ISCYBERGFX)) {
        snprintf(error,capacity,"Cannot open RTG screen (%ux%u, depth %u)",width,height,depth);return 0;
    }
    v->width=v->screen->Width;v->height=v->screen->Height;
    depth=GetCyberMapAttr(v->screen->RastPort.BitMap,CYBRMATTR_DEPTH);
    /* RTG defaults to 60 Hz independently of chipset PAL. The application
     * accepts a 50 Hz display cadence for an RTG mode configured at 50 Hz. */
    v->service_hz=60;
    if(v->width<NATIVE_AMIGA_VIDEO_WIDTH || v->height<NATIVE_AMIGA_VIDEO_HEIGHT ||
       v->width>UINT16_MAX/4u || v->height>INT16_MAX ||
       (depth!=8 && depth!=15 && depth!=16 && depth!=24 && depth!=32)) {
        snprintf(error,capacity,"Unsupported RTG screen (%ux%u, depth %u)",v->width,v->height,depth);return 0;
    }
    if(!prepare_presentation(v,depth,error,capacity)) return 0;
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

static void scale_indexed(const NativeAmigaVideo *v,RtgPresentation *r,const uint8_t *indices) {
    const unsigned scale=r->scale,columns=NATIVE_AMIGA_VIDEO_WIDTH*scale;
    uint8_t *destination=r->frame+r->top*v->width+r->left;
    for(unsigned y=0;y<NATIVE_AMIGA_VIDEO_HEIGHT;++y) {
        if(scale==1) {
            native_rtg_copy_bytes(destination,indices,NATIVE_AMIGA_VIDEO_WIDTH);
            indices+=NATIVE_AMIGA_VIDEO_WIDTH;
        } else {
            uint8_t *row=destination;
            for(unsigned x=0;x<NATIVE_AMIGA_VIDEO_WIDTH;++x) {
                const uint8_t index=*indices++;
                for(unsigned dx=0;dx<scale;++dx) *row++=index;
            }
        }
        for(unsigned dy=1;dy<scale;++dy)
            native_rtg_copy_bytes(destination+dy*v->width,destination,columns);
        destination+=scale*v->width;
    }
}

static void scale_argb(const NativeAmigaVideo *v,RtgPresentation *r,const uint8_t *indices) {
    const unsigned scale=r->scale,columns=NATIVE_AMIGA_VIDEO_WIDTH*scale;
    uint32_t *destination=(uint32_t *)r->frame+r->top*v->width+r->left;
    for(unsigned y=0;y<NATIVE_AMIGA_VIDEO_HEIGHT;++y) {
        uint32_t *row=destination;
        for(unsigned x=0;x<NATIVE_AMIGA_VIDEO_WIDTH;++x) {
            const uint32_t colour=0xff000000u|v->colours[*indices++];
            for(unsigned dx=0;dx<scale;++dx) *row++=colour;
        }
        for(unsigned dy=1;dy<scale;++dy)
            native_rtg_copy_bytes((uint8_t *)(destination+dy*v->width),
                (const uint8_t *)destination,columns*sizeof *destination);
        destination+=scale*v->width;
    }
}

static void upload_bytes(uint8_t *to,const uint8_t *from,unsigned count) {
#if defined(__GNUC__) && defined(__m68k__)
    /* The GCC upload also uses aligned longword stores. Keep this kernel at
     * the OS boundary; the profiled flight core does not depend on it. */
    while(count && ((uintptr_t)to&3u)) {*to++=*from++;--count;}
    unsigned blocks=count/32u;
    if(blocks) {
        __asm__ volatile("1: move.l (%[from])+,(%[to])+\n\t"
            "move.l (%[from])+,(%[to])+\n\tmove.l (%[from])+,(%[to])+\n\t"
            "move.l (%[from])+,(%[to])+\n\tmove.l (%[from])+,(%[to])+\n\t"
            "move.l (%[from])+,(%[to])+\n\tmove.l (%[from])+,(%[to])+\n\t"
            "move.l (%[from])+,(%[to])+\n\tsubq.l #1,%[blocks]\n\tbne.s 1b"
            : [from] "+&a"(from),[to] "+&a"(to),[blocks] "+&d"(blocks): : "cc","memory");
    }
    unsigned longs=(count&31u)/4u;
    if(longs) {
        --longs;
        __asm__ volatile("1: move.l (%[from])+,(%[to])+\n\tdbra %[longs],1b"
            : [from] "+&a"(from),[to] "+&a"(to),[longs] "+&d"(longs): : "cc","memory");
    }
    for(unsigned tail=count&3u;tail;--tail)*to++=*from++;
#else
    native_rtg_copy_bytes(to,from,count);
#endif
}

static int transfer_frame(NativeAmigaVideo *v,const uint8_t *pixels,unsigned depth) {
    const int indexed=depth==8;
    const unsigned pixel_bytes=indexed?1u:4u;
    const unsigned row_bytes=v->width*pixel_bytes;
    const ULONG source_format=indexed?PIXFMT_LUT8:PIXFMT_ARGB32;
    /* Upload completed Fast RAM frames with aligned longword copies when the
     * linear bitmap matches the source layout. The driver handles conversion,
     * banked bitmaps and unavailable locks. */
    if(GetCyberMapAttr(v->screen->RastPort.BitMap,CYBRMATTR_ISLINEARMEM) &&
       GetCyberMapAttr(v->screen->RastPort.BitMap,CYBRMATTR_PIXFMT)==source_format) {
        ULONG pitch=0,format=~0u,bytes_per_pixel=0,width=0,height=0;uint8_t *base=NULL;
        struct TagItem tags[]={{LBMI_BASEADDRESS,(ULONG)&base},{LBMI_BYTESPERROW,(ULONG)&pitch},
            {LBMI_PIXFMT,(ULONG)&format},{LBMI_BYTESPERPIX,(ULONG)&bytes_per_pixel},
            {LBMI_WIDTH,(ULONG)&width},{LBMI_HEIGHT,(ULONG)&height},{TAG_DONE,0}};
        APTR lock=LockBitMapTagList(v->screen->RastPort.BitMap,tags);
        if(lock) {
            const int valid=base && format==source_format && bytes_per_pixel==pixel_bytes &&
                width>=v->width && height>=v->height && pitch>=row_bytes;
            if(valid) {
                if(pitch==row_bytes) upload_bytes(base,pixels,row_bytes*v->height);
                else for(unsigned row=0;row<v->height;++row)
                    upload_bytes(base+row*pitch,pixels+row*row_bytes,row_bytes);
            }
            UnLockBitMap(lock);
            if(valid) {++v->transfers;return 1;}
        }
    }
    const int ok=WritePixelArray((APTR)pixels,0,0,(UWORD)row_bytes,
        v->window->RPort,0,0,(UWORD)v->width,(UWORD)v->height,
        indexed?RECTFMT_LUT8:RECTFMT_ARGB)==v->width*v->height;
    if(ok) ++v->transfers;return ok;
}

int native_amiga_video_present(NativeAmigaVideo *v,const uint8_t *indices,const uint32_t colours[256],int extended_palette) {
    (void)extended_palette;
    RtgPresentation *r=v->backend;
    const unsigned depth=r?r->depth:8;
    if(!colours && !v->palette_valid)return 0;
    const int changed=colours && (!v->palette_valid || memcmp(colours,v->colours,sizeof v->colours));
    if(changed) {
        memcpy(v->colours,colours,sizeof v->colours);v->palette_valid=1;
        if(depth==8) {
            if(!native_aga_palette_packet(colours,0,256,v->packet,770)) return 0;
            LoadRGB32(&v->screen->ViewPort,(ULONG *)v->packet);
        }
        ++v->palette_loads;
    }
    if(!indices && (depth==8 || !changed || !r->have_indices)) return 1;
    if(!r) return transfer_frame(v,indices,8);
    if(depth==8) scale_indexed(v,r,indices);
    else {
        if(indices) {
            memcpy(r->last_indices,indices,NATIVE_AMIGA_VIDEO_WIDTH*NATIVE_AMIGA_VIDEO_HEIGHT);
            r->have_indices=1;
        }
        scale_argb(v,r,r->last_indices);
    }
    return transfer_frame(v,r->frame,depth);
}

void native_amiga_video_close(NativeAmigaVideo *v) {
    if(v->window) {CloseWindow(v->window);v->window=NULL;}
    if(v->screen) {CloseScreen(v->screen);v->screen=NULL;}
    if(v->backend) {FreeVec(v->backend);v->backend=NULL;}
    if(CyberGfxBase) {CloseLibrary(CyberGfxBase);CyberGfxBase=NULL;}
    if(IntuitionBase) {CloseLibrary((struct Library *)IntuitionBase);IntuitionBase=NULL;}
    if(GfxBase) {CloseLibrary((struct Library *)GfxBase);GfxBase=NULL;}
}
