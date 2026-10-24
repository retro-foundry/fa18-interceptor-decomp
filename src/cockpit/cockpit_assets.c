/* C0E57E/C0E59E load the immutable instrument/frame ILBMs; C16982 publishes
 * their planes and builds the panel mask. All pixels come from the ADF. */
#include "cockpit/cockpit_assets.h"
#include "game/storage.h"
#include "assets/ilbm.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"
#include "game/stream.h"

enum { ASSET_FIRST=0x64000,ASSET_END=0x68000,
       INSTRUMENT_OBJECT=0xc1ab08,INSTRUMENT_HEADER=0xc1ab0c,INSTRUMENT_PLANES=0xc1ab20,
       FRAME_OBJECT=0xc1ab38,FRAME_HEADER=0xc1ab3c,FRAME_PLANES=0xc1ab50,
       PANEL_MASK=0xc1ab34,PANEL_WORKSPACE=0xc1ab60,PANEL_SUBIMAGES=0xc1ab64 };
static uint8_t indexed_instruments[320*55],indexed_frame[288*12];
static const uint8_t *indexed_sources[2][4];
static unsigned indexed_strides[2],indexed_sizes[2];
static const uint8_t *indexed_frame_mask;
/* The load-time allocator hands out zeroed, word-aligned spans of the asset bank. */
static uint8_t *reserve(uint8_t **cursor,const uint8_t *end,size_t bytes) {
    uint8_t *result=*cursor;
    if(bytes>(size_t)(end-result)) abort();
    *cursor+=(bytes+1)&~(size_t)1;
    memset(result,0,bytes);
    return result;
}
static int load_bitmap(const AmigaOfs *disk,const char *path,unsigned asset,uint8_t **cursor,const uint8_t *end,
                       char *error,size_t capacity) {
    GameLong *const slot=((asset) ? (GameLong *)((uint8_t *)&native_game_image.frame_object) : (GameLong *)((uint8_t *)&native_game_image.instrument_object));
    IlbmHeader *const header=asset ? &native_game_image.frame_header : &native_game_image.instrument_header;
    size_t size=0;uint8_t *bytes=amiga_ofs_read(disk,path,&size);AmigaIlbm image={0};
    if(!bytes) { if(capacity) snprintf(error,capacity,"missing cockpit asset %s",path);return 0; }
    int ok=amiga_ilbm_decode(&image,bytes,size,error,capacity);free(bytes);
    if(!ok) return 0;
    unsigned expected_width=asset?288:320;
    unsigned expected_height=asset?12:55;
    if(image.width!=expected_width || image.height!=expected_height || image.planes!=5) {
        if(capacity) snprintf(error,capacity,"unexpected cockpit geometry in %s",path);
        amiga_ilbm_free(&image);return 0;
    }
    uint8_t *const object_bytes=reserve(cursor,end,40);
    unsigned row_bytes=((image.width+15)/16)*2,plane_bytes=row_bytes*image.height;
    uint8_t *indexed=asset?indexed_frame:indexed_instruments;
    /* These indexed caches replace the four-plane cockpit blits. Retain
     * the ILBM's fifth plane in source storage below, and mask its cached
     * four-plane pixels once so opaque redraws can use bulk copies. */
    for(unsigned i=0;i<image.width*image.height;++i) indexed[i]=image.indices[i]&15u;
    indexed_strides[asset]=row_bytes;indexed_sizes[asset]=plane_bytes;
    *slot = (uint32_t)(uintptr_t)object_bytes;   /* a game variable holding a native pointer (game_vars.h) */
    ((GameWord *)object_bytes)[0] = (int16_t)row_bytes;
    ((GameWord *)object_bytes)[1] = (int16_t)image.height;object_bytes[5] = (uint8_t)image.planes;
    {   /* the file's BMHD is big-endian */
        const uint8_t *h=image.header;
        header->width=(uint16_t)(h[0]<<8|h[1]);header->height=(uint16_t)(h[2]<<8|h[3]);
        header->x=(int16_t)(h[4]<<8|h[5]);header->y=(int16_t)(h[6]<<8|h[7]);
        header->planes=h[8];header->masking=h[9];header->compression=h[10];header->pad=h[11];
        header->transparent=(uint16_t)(h[12]<<8|h[13]);header->x_aspect=h[14];header->y_aspect=h[15];
        header->page_width=(int16_t)(h[16]<<8|h[17]);header->page_height=(int16_t)(h[18]<<8|h[19]);
    }
    for(unsigned p=0;p<image.planes;++p) {
        uint8_t *const pixels=reserve(cursor,end,plane_bytes);
        ((GameLong *)(object_bytes+8))[p] = (uint32_t)(uintptr_t)(pixels);
        if(p<4) indexed_sources[asset][3-p]=pixels;
        for(unsigned y=0;y<image.height;++y) for(unsigned x=0;x<image.width;++x)
            if(image.indices[y*image.width+x]&(1u<<p)) ((uint16_t *)pixels)[y*(row_bytes/2)+x/16]|=(uint16_t)(0x8000u>>(x&15)); /* plane words, read by the blits as words */
    }
    for(unsigned i=0;i<32;++i) native_game_image.var_C1AA9C[i] = image.palette[i];
    amiga_ilbm_free(&image);return 1;
}
int native_cockpit_indexed_image(const uint8_t *const sources[4],const uint8_t **pixels,
    unsigned *stride,unsigned *offset,unsigned *bytes) {
    for(unsigned asset=0;asset<2;++asset) {
        if(!indexed_sources[asset][0] || sources[0]<indexed_sources[asset][0]) continue;
        const unsigned delta=(unsigned)(sources[0]-indexed_sources[asset][0]);
        int same=delta<indexed_sizes[asset];
        for(unsigned c=1;c<4;++c) same&=sources[c]==indexed_sources[asset][c]+delta;
        if(!same) continue;
        *pixels=asset?indexed_frame:indexed_instruments;*stride=indexed_strides[asset];
        *offset=delta;*bytes=indexed_sizes[asset];return 1;
    }
    return 0;
}
int native_cockpit_indexed_panel(const uint8_t *const sources[4],const uint8_t *mask,const uint8_t **pixels,
    unsigned *stride,unsigned *offset,unsigned *bytes) {
    if(!indexed_frame_mask || sources[0]<indexed_sources[1][0]) return 0;
    const unsigned delta=(unsigned)(sources[0]-indexed_sources[1][0]);
    if(delta>=indexed_sizes[1] || mask!=indexed_frame_mask+delta) return 0;
    for(unsigned c=1;c<4;++c) if(sources[c]!=indexed_sources[1][c]+delta) return 0;
    *pixels=indexed_frame;*stride=indexed_strides[1];*offset=delta;*bytes=indexed_sizes[1];return 1;
}
void native_cockpit_prepare(uint8_t *workspace,uint8_t *mask) {
    /* C16982..C16ACC: source cache offsets and four-plane mask composition.
     * C168E0 releases the unused fifth planes in the original allocator;
     * host asset storage retains them outside all writable render buffers. */
    for(unsigned p=0;p<4;++p) {
        uint8_t *const plane=(*(GamePointer *)((uint8_t *)&((Shape_l8 *)native_game_image.instrument_object)->l8 + (4*p)));
        native_game_image.instrument_planes[p] = plane;native_game_image.panel_subimages[p] = plane+0x2d0;
        native_game_image.frame_planes[p] = (*(GamePointer *)((uint8_t *)&((Shape_l8 *)native_game_image.frame_object)->l8 + (4*p)));
    }
    native_game_image.panel_workspace = workspace;native_game_image.panel_mask = mask;
    unsigned bytes=(unsigned)native_game_image.frame_header.width*native_game_image.frame_header.height>>3;
    for(unsigned i=0;i<bytes;++i) {
        uint8_t bits=0;
        for(unsigned p=0;p<4;++p) bits|=((ByteTable *)native_game_image.frame_planes[p])->b[i];
        mask[i] = bits; /* C16B2A copies plane zero; C16B58 ORs the rest. */
    }
    indexed_frame_mask=mask;
}
int native_cockpit_load(const AmigaOfs *disk,char *error,size_t capacity) {
    indexed_frame_mask=NULL;
    uint8_t *cursor=native_storage_range(ASSET_FIRST,ASSET_END-ASSET_FIRST);
    const uint8_t *const end=cursor+(ASSET_END-ASSET_FIRST);
    if(!load_bitmap(disk,"pix/inst5",0,&cursor,end,error,capacity) ||
       !load_bitmap(disk,"pix/frnt5",1,&cursor,end,error,capacity)) return 0;
    uint8_t *const workspace=reserve(&cursor,end,32);
    unsigned bytes=(unsigned)native_game_image.frame_header.width*native_game_image.frame_header.height>>3;
    uint8_t *const mask=reserve(&cursor,end,bytes);
    native_cockpit_prepare(workspace,mask);return 1;
}
int native_cockpit_pixel_aspect(unsigned *x,unsigned *y) {
    *x=native_game_image.instrument_header.x_aspect;*y=native_game_image.instrument_header.y_aspect;
    return *x && *y;
}
static uint8_t panel_pixel(unsigned x,unsigned y) {
    uint8_t colour=0;
    const Shape_w0_w2_b5_l8 *const object=((Shape_w0_w2_b5_l8 *)native_game_image.instrument_object);
    for(unsigned p=0;p<4;++p)
        if((*(uint8_t *)((*(GamePointer *)((const uint8_t *)&object->l8 + (4*p))) + (y*40 + x/8)))&(0x80u>>(x&7)))
            /* C30752's image table reverses inst5 planes before the physical
             * display plane mapping; the resulting index retains ILBM order. */
            colour|=(uint8_t)(1u<<p);
    return colour;
}
void native_cockpit_outline(NativePanelOutline *o) {
    memset(o,0,sizeof *o);
    o->background=panel_pixel(0,0);
    for(unsigned y=0;y<NATIVE_PANEL_HEIGHT;++y) {
        unsigned l=0,r=NATIVE_PANEL_WIDTH;
        while(l<r && panel_pixel(l,y)==o->background) ++l;
        while(r>l && panel_pixel(r-1,y)==o->background) --r;
        if(l==r) abort();
        o->left[y]=(uint16_t)l;o->right[y]=(uint16_t)r;
    }
}
