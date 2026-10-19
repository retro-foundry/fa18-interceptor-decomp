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

enum { ASSET_FIRST=0x64000,ASSET_END=0x68000,
       INSTRUMENT_OBJECT=0xc1ab08,INSTRUMENT_HEADER=0xc1ab0c,INSTRUMENT_PLANES=0xc1ab20,
       FRAME_OBJECT=0xc1ab38,FRAME_HEADER=0xc1ab3c,FRAME_PLANES=0xc1ab50,
       PANEL_MASK=0xc1ab34,PANEL_WORKSPACE=0xc1ab60,PANEL_SUBIMAGES=0xc1ab64 };
static uint8_t indexed_instruments[320*55],indexed_frame[288*12];
static gaddr indexed_sources[2][4];
static unsigned indexed_strides[2],indexed_sizes[2];
static gaddr indexed_frame_mask;
static gaddr reserve(gaddr *cursor,size_t bytes) {
    gaddr result=*cursor;
    if(bytes>ASSET_END-result) abort();
    *cursor+=(gaddr)((bytes+1)&~(size_t)1);
    memset(native_storage_range(result,bytes),0,bytes);
    return result;
}
static int load_bitmap(const AmigaOfs *disk,const char *path,gaddr slot,gaddr header,
                       gaddr *cursor,char *error,size_t capacity) {
    size_t size=0;uint8_t *bytes=amiga_ofs_read(disk,path,&size);AmigaIlbm image={0};
    if(!bytes) { if(capacity) snprintf(error,capacity,"missing cockpit asset %s",path);return 0; }
    int ok=amiga_ilbm_decode(&image,bytes,size,error,capacity);free(bytes);
    if(!ok) return 0;
    unsigned expected_width=slot==INSTRUMENT_OBJECT?320:288;
    unsigned expected_height=slot==INSTRUMENT_OBJECT?55:12;
    if(image.width!=expected_width || image.height!=expected_height || image.planes!=5) {
        if(capacity) snprintf(error,capacity,"unexpected cockpit geometry in %s",path);
        amiga_ilbm_free(&image);return 0;
    }
    gaddr object=reserve(cursor,40);
    unsigned row_bytes=((image.width+15)/16)*2,plane_bytes=row_bytes*image.height;
    const unsigned asset=slot==INSTRUMENT_OBJECT?0:1;
    uint8_t *indexed=asset?indexed_frame:indexed_instruments;
    /* These indexed caches replace the four-plane cockpit blits. Retain
     * the ILBM's fifth plane in source storage below, and mask its cached
     * four-plane pixels once so opaque redraws can use bulk copies. */
    for(unsigned i=0;i<image.width*image.height;++i) indexed[i]=image.indices[i]&15u;
    indexed_strides[asset]=row_bytes;indexed_sizes[asset]=plane_bytes;
    GAME_SET(Shape_l0, slot, l0, object);GAME_SET(Shape_w0_w2_b5_l8, object, w0, (uint16_t)row_bytes);
    GAME_SET(Shape_w0_w2_b5_l8, object, w2, (uint16_t)image.height);GAME_SET(Shape_w0_w2_b5_l8, object, b5, (uint8_t)image.planes);
    memcpy(native_storage_range(header,20),image.header,20);
    for(unsigned p=0;p<image.planes;++p) {
        gaddr plane=reserve(cursor,plane_bytes);GAME_SET_OFF(u32, Shape_w0_w2_b5_l8, object, l8, 4*p, plane);
        if(p<4) indexed_sources[asset][3-p]=plane;
        uint8_t *pixels=native_storage_range(plane,plane_bytes);
        for(unsigned y=0;y<image.height;++y) for(unsigned x=0;x<image.width;++x)
            if(image.indices[y*image.width+x]&(1u<<p)) pixels[y*row_bytes+x/8]|=(uint8_t)(0x80u>>(x&7));
    }
    for(unsigned i=0;i<32;++i) GAME_VAR_SET_OFF(u16, Vars_C1, var_C1AA9C, 2*i, image.palette[i]);
    amiga_ilbm_free(&image);return 1;
}
int native_cockpit_indexed_image(const gaddr sources[4],const uint8_t **pixels,
    unsigned *stride,unsigned *offset,unsigned *bytes) {
    for(unsigned asset=0;asset<2;++asset) {
        if(sources[0]<indexed_sources[asset][0]) continue;
        const unsigned delta=sources[0]-indexed_sources[asset][0];
        int same=delta<indexed_sizes[asset];
        for(unsigned c=1;c<4;++c) same&=sources[c]==indexed_sources[asset][c]+delta;
        if(!same) continue;
        *pixels=asset?indexed_frame:indexed_instruments;*stride=indexed_strides[asset];
        *offset=delta;*bytes=indexed_sizes[asset];return 1;
    }
    return 0;
}
int native_cockpit_indexed_panel(const gaddr sources[4],gaddr mask,const uint8_t **pixels,
    unsigned *stride,unsigned *offset,unsigned *bytes) {
    if(!indexed_frame_mask || sources[0]<indexed_sources[1][0]) return 0;
    const unsigned delta=sources[0]-indexed_sources[1][0];
    if(delta>=indexed_sizes[1] || mask!=indexed_frame_mask+delta) return 0;
    for(unsigned c=1;c<4;++c) if(sources[c]!=indexed_sources[1][c]+delta) return 0;
    *pixels=indexed_frame;*stride=indexed_strides[1];*offset=delta;*bytes=indexed_sizes[1];return 1;
}
void native_cockpit_prepare(gaddr workspace,gaddr mask) {
    /* C16982..C16ACC: source cache offsets and four-plane mask composition.
     * C168E0 releases the unused fifth planes in the original allocator;
     * host asset storage retains them outside all writable render buffers. */
    for(unsigned p=0;p<4;++p) {
        gaddr plane=GAME_GET_OFF(u32, Shape_l8, GAME_VAR_GET(Vars_C1, instrument_object), l8, 4*p);
        GAME_VAR_SET_OFF(u32, Vars_C1, instrument_planes, 4*p, plane);GAME_VAR_SET_OFF(u32, Vars_C1, panel_subimages, 4*p, plane+0x2d0);
        GAME_VAR_SET_OFF(u32, Vars_C1, frame_planes, 4*p, GAME_GET_OFF(u32, Shape_l8, GAME_VAR_GET(Vars_C1, frame_object), l8, 4*p));
    }
    GAME_VAR_SET(Vars_C1, panel_workspace, workspace);GAME_VAR_SET(Vars_C1, panel_mask, mask);
    unsigned bytes=(unsigned)GAME_VAR_GET(Vars_C1, frame_header)*GAME_VAR_GET(Vars_C1, frame_header_02)>>3;
    for(unsigned i=0;i<bytes;++i) {
        uint8_t bits=0;
        for(unsigned p=0;p<4;++p) bits|=GAME_GET_OFF(u8, Shape_b0, GAME_VAR_GET_OFF(u32, Vars_C1, frame_planes, 4*p), b0, i);
        GAME_SET_OFF(u8, Shape_b0, mask, b0, i, bits); /* C16B2A copies plane zero; C16B58 ORs the rest. */
    }
    indexed_frame_mask=mask;
}
int native_cockpit_load(const AmigaOfs *disk,char *error,size_t capacity) {
    indexed_frame_mask=0;
    gaddr cursor=ASSET_FIRST;
    if(!load_bitmap(disk,"pix/inst5",INSTRUMENT_OBJECT,INSTRUMENT_HEADER,&cursor,error,capacity) ||
       !load_bitmap(disk,"pix/frnt5",FRAME_OBJECT,FRAME_HEADER,&cursor,error,capacity)) return 0;
    gaddr workspace=reserve(&cursor,32);
    unsigned bytes=(unsigned)GAME_VAR_GET(Vars_C1, frame_header)*GAME_VAR_GET(Vars_C1, frame_header_02)>>3;
    gaddr mask=reserve(&cursor,bytes);
    native_cockpit_prepare(workspace,mask);return 1;
}
int native_cockpit_pixel_aspect(unsigned *x,unsigned *y) {
    *x=GAME_VAR_GET(Vars_C1, instrument_header_0e);*y=GAME_VAR_GET(Vars_C1, instrument_header_0f);
    return *x && *y;
}
static uint8_t panel_pixel(unsigned x,unsigned y) {
    uint8_t colour=0;
    const gaddr object=GAME_VAR_GET(Vars_C1, instrument_object);
    for(unsigned p=0;p<4;++p)
        if(GAME_GET_OFF(u8, Shape_b0, GAME_GET_OFF(u32, Shape_w0_w2_b5_l8, object, l8, 4*p), b0, y*40 + x/8)&(0x80u>>(x&7)))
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
