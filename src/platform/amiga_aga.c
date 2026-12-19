/* OS-owned AGA screen; Fast chunky rendering, bounded Chip display pool. */
#include "platform/amiga.h"
#include "platform/amiga_os.h"
#include "platform/aga_video.h"
#include "platform/cooperative.h"
#include "platform/kalms_c2p/kalms_c2p.h"
#include <exec/memory.h>
#include <graphics/gfxbase.h>
#include <graphics/displayinfo.h>
#include <graphics/modeid.h>
#include <intuition/intuitionbase.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <stdio.h>
#include <string.h>

struct GfxBase *GfxBase;
struct IntuitionBase *IntuitionBase;
enum { PLANE_BYTES=320*200/8, FRAME_BYTES=PLANE_BYTES*8, DISPLAY_POOL_BYTES=FRAME_BYTES*2 };
enum { FLIP_SAFE=1,FLIP_DISPLAYED=2 };
typedef struct {
    struct BitMap bitmap[2];
    struct ScreenBuffer *buffer[2];
    struct MsgPort *replies;
    uint8_t *chip_pool;
    unsigned front,pending;
    unsigned written_planes[2];
} AgaDisplay;

static void finish_flip(AgaDisplay *a,unsigned required) {
    /* SafeMessage releases the old bitmap for writing. DispMessage releases
     * the next swap. Conversion can run between these two VBlank replies;
     * waiting for both before writing serializes an extra display period. */
    while(a->pending&required) {
        native_cooperative_poll();
        WaitPort(a->replies);
        struct Message *message;
        while((message=GetMsg(a->replies))) {
            struct DBufInfo *info=a->buffer[a->front]->sb_DBufInfo;
            if(message==&info->dbi_SafeMessage) a->pending&=~FLIP_SAFE;
            if(message==&info->dbi_DispMessage) a->pending&=~FLIP_DISPLAYED;
        }
    }
}
static int palette(NativeAmigaVideo *v,const uint32_t colours[256]) {
    if(!colours)return v->palette_valid;
    if(!v->palette_valid || memcmp(colours,v->colours,sizeof v->colours)) {
        memcpy(v->colours,colours,sizeof v->colours);v->palette_valid=1;
        if(!native_aga_palette_packet(colours,0,256,v->packet,770)) return 0;
        LoadRGB32(&v->screen->ViewPort,(ULONG *)v->packet);++v->palette_loads;
    }
    return 1;
}
int native_amiga_video_open(NativeAmigaVideo *v,char *error,size_t capacity) {
    GfxBase=(struct GfxBase *)OpenLibrary("graphics.library",39);
    IntuitionBase=(struct IntuitionBase *)OpenLibrary("intuition.library",39);
    if(!GfxBase || !IntuitionBase || !(GfxBase->ChipRevBits0&GFXF_AA_LISA)) {
        snprintf(error,capacity,"AGA requires AmigaOS 3.0+ and an AGA chipset");return 0;
    }
    AgaDisplay *a=AllocVec(sizeof *a,MEMF_FAST|MEMF_CLEAR);v->backend=a;
    if(!a) {snprintf(error,capacity,"Cannot reserve AGA display state in Fast RAM");return 0;}
    a->chip_pool=AllocVec(DISPLAY_POOL_BYTES,MEMF_CHIP|MEMF_CLEAR);
    a->replies=CreateMsgPort();
    if(!a->chip_pool || !a->replies) {
        snprintf(error,capacity,"Cannot reserve AGA display pool (128000 Chip bytes) and reply port");return 0;
    }
    for(unsigned page=0;page<2;++page) {
        InitBitMap(&a->bitmap[page],8,320,200);
        for(unsigned plane=0;plane<8;++plane)
            a->bitmap[page].Planes[plane]=a->chip_pool+page*FRAME_BYTES+plane*PLANE_BYTES;
    }
    /* Fixed low-resolution, noninterlaced 320x200 screen on PAL or NTSC.
     * Intuition owns the copper list and preserves Workbench/multitasking. */
    const ULONG mode=(GfxBase->DisplayFlags&PAL)?PAL_MONITOR_ID:NTSC_MONITOR_ID;
    v->service_hz=(GfxBase->DisplayFlags&PAL)?50:60;
    v->screen=OpenScreenTags(NULL,SA_DisplayID,mode,SA_Width,320,SA_Height,200,
        SA_Depth,8,SA_BitMap,(ULONG)&a->bitmap[0],SA_Type,CUSTOMSCREEN,
        SA_Title,(ULONG)"F/A-18 Interceptor " NATIVE_AMIGA_LABEL,SA_Quiet,TRUE,SA_ShowTitle,FALSE,
        SA_Draggable,FALSE,SA_AutoScroll,FALSE,TAG_DONE);
    if(!v->screen) {snprintf(error,capacity,"Cannot open 320x200 256-colour AGA screen");return 0;}
    v->width=v->screen->Width;v->height=v->screen->Height;
    if(v->width!=320 || v->height!=200 || v->screen->RastPort.BitMap->BytesPerRow!=40) {
        snprintf(error,capacity,"AGA screen does not have the required 320x200 planar layout");return 0;
    }
    for(unsigned page=0;page<2;++page) {
        a->buffer[page]=AllocScreenBuffer(v->screen,&a->bitmap[page],0);
        if(!a->buffer[page]) {snprintf(error,capacity,"Cannot allocate AGA screen buffer");return 0;}
        a->buffer[page]->sb_DBufInfo->dbi_SafeMessage.mn_ReplyPort=a->replies;
        a->buffer[page]->sb_DBufInfo->dbi_DispMessage.mn_ReplyPort=a->replies;
    }
    v->window=OpenWindowTags(NULL,WA_CustomScreen,(ULONG)v->screen,WA_Left,0,WA_Top,0,
        WA_Width,320,WA_Height,200,WA_Borderless,TRUE,WA_Activate,TRUE,WA_RMBTrap,TRUE,
        WA_ReportMouse,TRUE,WA_MouseQueue,32,WA_RptQueue,0,
        WA_IDCMP,IDCMP_RAWKEY|IDCMP_MOUSEMOVE|IDCMP_MOUSEBUTTONS|IDCMP_CLOSEWINDOW|IDCMP_DELTAMOVE,TAG_DONE);
    if(!v->window) {snprintf(error,capacity,"Cannot open AGA input window");return 0;}
    c2p1x1_4_c5_gen_init(320,200,0);
    native_amiga_c2p_original_init(320,200,PLANE_BYTES);
    c2p1x1_8_c5_040_init(320,200,0,PLANE_BYTES);
    return 1;
}
/* A base image may still use all 32 original colours. Check the complete
 * byte range before using the four-plane kernel; sparse high bits in menus
 * or retained image edges must select the original converter too. */
static int four_colour_bits(const uint8_t *src) {
    for(unsigned i=0;i<320u*200u;i+=32) {
        const uint32_t bits=native_storage_load32(src+i)|native_storage_load32(src+i+4)|
            native_storage_load32(src+i+8)|native_storage_load32(src+i+12)|
            native_storage_load32(src+i+16)|native_storage_load32(src+i+20)|
            native_storage_load32(src+i+24)|native_storage_load32(src+i+28);
        if(bits&0xf0f0f0f0u) return 0;
    }
    return 1;
}
int native_amiga_video_present(NativeAmigaVideo *v,const uint8_t *indices,const uint32_t colours[256],int extended_palette) {
    AgaDisplay *a=v->backend;
    if(!indices) return palette(v,colours);
    finish_flip(a,FLIP_SAFE);
    const unsigned back=a->front^1;
    uint8_t *planes=a->chip_pool+back*FRAME_BYTES;
    const unsigned depth=extended_palette?8:four_colour_bits(indices)?4:NATIVE_AMIGA_C2P_ORIGINAL_PLANES;
    if(a->written_planes[back]>depth)
        memset(planes+depth*PLANE_BYTES,0,(a->written_planes[back]-depth)*PLANE_BYTES);
    if(depth==8) c2p1x1_8_c5_040(indices,planes);
    else if(depth==4) c2p1x1_4_c5_gen(indices,planes);
    else native_amiga_c2p_original(indices,planes);
    a->written_planes[back]=depth;
    finish_flip(a,FLIP_DISPLAYED);
    if(!palette(v,colours)) return 0;
    while(!ChangeScreenBuffer(v->screen,a->buffer[back])) {
        native_cooperative_poll();WaitTOF();
    }
    a->pending=FLIP_SAFE|FLIP_DISPLAYED;a->front=back;++v->transfers;
    return 1;
}
void native_amiga_video_close(NativeAmigaVideo *v) {
    AgaDisplay *a=v->backend;
    if(a && a->pending) finish_flip(a,FLIP_SAFE|FLIP_DISPLAYED);
    if(v->window) {CloseWindow(v->window);v->window=NULL;}
    if(a) for(unsigned page=0;page<2;++page) if(a->buffer[page]) {
        a->buffer[page]->sb_DBufInfo->dbi_SafeMessage.mn_ReplyPort=NULL;
        a->buffer[page]->sb_DBufInfo->dbi_DispMessage.mn_ReplyPort=NULL;
        FreeScreenBuffer(v->screen,a->buffer[page]);
    }
    if(v->screen) {CloseScreen(v->screen);v->screen=NULL;}
    if(a) {
        if(a->replies) DeleteMsgPort(a->replies);
        if(a->chip_pool) FreeVec(a->chip_pool);
        FreeVec(a);v->backend=NULL;
    }
    if(IntuitionBase) {CloseLibrary((struct Library *)IntuitionBase);IntuitionBase=NULL;}
    if(GfxBase) {CloseLibrary((struct Library *)GfxBase);GfxBase=NULL;}
}
