#include "render/extended.h"
#include "game/globals.h"
#include "flight/flight.h"
#include <string.h>

unsigned native_extended_width(unsigned n,unsigned d,unsigned px,unsigned py) {
    if(!n || !d || !px || !py) return 0;
    if((uint64_t)n>4u*(uint64_t)d) {n=4;d=1;}
    const uint64_t denominator=(uint64_t)d*px;
    const uint64_t width=(((uint64_t)NATIVE_WIDE_HEIGHT*n*py+denominator)/(2*denominator))*2;
    if(width>NATIVE_WIDE_MAX_WIDTH) return 0;
    return width<320?320:(unsigned)width;
}
static int16_t word(const NativeFrontend *g,gaddr at) {
    const uint8_t *v=g->storage.source+at-0xc00000u;
    return (int16_t)((unsigned)v[0]*256u+v[1]);
}
static void centre_bitmap(NativeWidescreen *w,const NativeFrontend *centre,int flight) {
    const unsigned left=(w->width-320)/2,top=flight?NATIVE_VERTICAL_EXTRA:NATIVE_VERTICAL_EXTRA/2;
    memset(w->indices,0,(size_t)w->width*NATIVE_WIDE_HEIGHT);
    for(unsigned y=0;y<NATIVE_BITMAP_HEIGHT;++y)
        memcpy(w->indices+(top+y)*w->width+left,centre->indices+y*320,320);
}
static int world_visible(const NativeWidescreen *w,unsigned first,unsigned last,
    int start,int left,int shift,int cockpit) {
    if(first<NATIVE_VERTICAL_EXTRA) return 1;
    const int begin=start<0?0:start,end=start+320>(int)w->width?(int)w->width:start+320;
    for(unsigned y=first;y<=last;++y) for(int x=begin;x<end;++x) {
        unsigned layer=0;
        int source_x=x-left;
        if(source_x<0 || source_x>=320) {
            if(!cockpit || !shift) return 1;
            source_x-=shift;layer=2;
            if(source_x<0 || source_x>=320) return 1;
        }
        const unsigned source=(y-NATIVE_VERTICAL_EXTRA)*320+source_x;
        if(w->hud[layer][source]!=w->hud[layer+1][source]) return 1;
    }
    /* Every output bit is owned by the original HUD operation. Drawing world
     * here cannot change the final image; do not spend a scene on it. */
    return 0;
}
void native_extended_draw(NativeWidescreen *w,NativePresentation *p,
    NativeFrontend *game,const NativeFrontend *centre,uint64_t time_us,unsigned width) {
    if(width<320 || width>NATIVE_WIDE_MAX_WIDTH || (width&1)) width=320;
    w->width=width;w->tiles=0;
    memcpy(w->palette,centre->palette,sizeof w->palette);
    const int flight=native_flight_enabled(game) && rd_u8(POST_INPUT_AUX);
    if(!p || centre==game || !p->hud_valid) {centre_bitmap(w,centre,flight);return;}
    const int left=(int)(width-320)/2;
    const int shift=word(&p->hud_source,SPAN_ORIGIN_Y);
    const int cockpit=left+shift<(int)width && left+shift+320>0;
    /* Preserve the centre's pre-HUD state before any world tile reuses work. */
    for(unsigned pass=0;pass<2;++pass) {
        const NativeFrontend *hud=native_presentation_overlay(p,game,pass?15:0,
            cockpit?NATIVE_HUD_ORIGINAL:NATIVE_HUD_FIXED);
        memcpy(w->hud[pass],hud->indices,sizeof w->hud[pass]);
    }
    if(cockpit && shift) for(unsigned pass=0;pass<2;++pass) {
        const NativeFrontend *hud=native_presentation_hud(p,game,pass?15:0);
        memcpy(w->hud[pass+2],hud->indices,sizeof w->hud[pass+2]);
    }
    if(native_presentation_terrain(p,game,time_us,w)==game) {centre_bitmap(w,game,flight);return;}
    memcpy(w->indices,w->terrain,(size_t)width*NATIVE_WIDE_HEIGHT);
    /* C2EC90/C246A0 use 90-pixel Y projection. Overlapping +/-90 tiles
     * avoid the source's reserved row zero at band boundaries. The original
     * image plane is translated down 56 pixels, anchoring its panel at 255.
     * Its 320x200 bitmap, 40-byte rows and 180-row raster never grow. */
    for(int band=-1;band<=1;++band) {
        /* Source polygon edges omit their final raster row. Take that row
         * from the overlapping lower tile, where it is an interior row. */
        const unsigned first=band<0?0:band==0?57:235;
        const unsigned last=band<0?56:band==0?234:255;
        for(int x=-((left+319)/320)*320;x<left+320;x+=320) {
            if(!world_visible(w,first,last,left+x,left,shift,cockpit)) continue;
            const int start=left+x,top=NATIVE_VERTICAL_EXTRA+band*90;
            const int begin=start<0?-start:0;
            const int end=start+320>(int)width?(int)width-start:320;
            const NativePixelRegion region={(unsigned)begin,(unsigned)((int)first-top),
                (unsigned)(end-begin),last-first+1};
            const NativeFrontend *tile=native_presentation_over_terrain(p,game,time_us,x,band*90,&region,w);
            if(tile==game) {centre_bitmap(w,game,flight);return;}
            ++w->tiles;
            for(unsigned y=first;y<=last;++y) for(int col=begin;col<end;++col) {
                const int dest=start+col;
                w->indices[y*width+dest]=tile->indices[(unsigned)((int)y-top)*320+col];
            }
        }
    }
    /* Keep original clipped HUD projection in the centre. A target marker
     * visible after panning can lie outside the canonical 320-column HUD;
     * translating that canonical layer alone would silently lose the cue. */
    for(unsigned layer=0;layer<(unsigned)(cockpit && shift?2:1);++layer) {
        const int hud_left=left+(layer?shift:0);
        for(unsigned y=0;y<NATIVE_BITMAP_HEIGHT;++y) for(int x=0;x<320;++x) {
            const int dest=hud_left+x;
            if(dest<0 || dest>=(int)width || (layer && dest>=left && dest<left+320)) continue;
            const unsigned source=y*320+x,target=(y+NATIVE_VERTICAL_EXTRA)*width+dest;
            const uint8_t *a=w->hud[layer*2],*b=w->hud[layer*2+1];
            w->indices[target]=(uint8_t)((w->indices[target]&(a[source]^b[source]))^a[source]);
        }
    }
}
