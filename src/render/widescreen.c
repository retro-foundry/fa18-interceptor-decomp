#include "render/widescreen.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_image.h"
#include <string.h>

#ifndef FA18_AMIGA
unsigned native_widescreen_width(unsigned n,unsigned d) {
    if(!n || !d || (uint64_t)n*256<(uint64_t)d*320 || (uint64_t)n>4u*(uint64_t)d) return 0;
    /* Even width keeps the original centre exactly on the same pixel pair. */
    return (unsigned)(((uint64_t)256*n+d)/(2u*(uint64_t)d))*2;
}
#endif
void native_widescreen_shift_view(int offset) {
    native_widescreen_shift_view_2d(offset,0);
}
void native_widescreen_shift_view_2d(int x,int y) {
    /* Mirrored projection is 159 - 160*x/z. A tile whose centre is
     * offset pixels to the right sees x' = x + offset*z/160. Integer
     * coefficients preserve zoom, eye position, Y and depth. */
    const gaddr matrices[]={VIEW_ANGLE_MATRIX,DISPLAY_CANDIDATE_MATRIX_WIDE,CAMERA_MATRIX};
    for(unsigned m=0;m<3;++m) for(unsigned k=0;k<3;++k) {
        (*(GameWord *)(GAME_PTR(uint8_t, matrices[m]) + (2*k)) = (int16_t)((int16_t)((*(GameWord *)(GAME_PTR(uint8_t, matrices[m]) + (2*k)))+
            x/160*(*(GameWord *)((uint8_t *)&GAME_PTR(Shape_w0_w6_wC, matrices[m])->wC + (2*k))))));
        /* C2EC90/C246A0 mirror Y with a 90-pixel focal length. */
        (*(GameWord *)((uint8_t *)&GAME_PTR(Shape_w0_w6_wC, matrices[m])->w6 + (2*k)) = (int16_t)((int16_t)((*(GameWord *)((uint8_t *)&GAME_PTR(Shape_w0_w6_wC, matrices[m])->w6 + (2*k)))+
            y/90*(*(GameWord *)((uint8_t *)&GAME_PTR(Shape_w0_w6_wC, matrices[m])->wC + (2*k))))));
    }
}
#ifndef FA18_AMIGA
int native_widescreen_ratio(const char *text,unsigned *n,unsigned *d) {
    unsigned values[2]={0,0};
    for(unsigned k=0;k<2;++k) {
        if(*text<'0' || *text>'9') return 0;
        do {
            if(values[k]>100000u) return 0;
            values[k]=values[k]*10u+(unsigned)(*text++-'0');
        } while(*text>='0' && *text<='9');
        if(!k && *text++!=':') return 0;
    }
    if(*text || !native_widescreen_width(values[0],values[1])) return 0;
    *n=values[0];*d=values[1];return 1;
}
void native_widescreen_draw(NativeWidescreen *w,NativePresentation *p,
    NativeFrontend *game,const NativeFrontend *centre,uint64_t time_us,unsigned width) {
    if(width<320 || width>NATIVE_WIDE_MAX_WIDTH || (width&1)) width=320;
    w->width=width;w->tiles=0;
    memset(w->indices,0,(size_t)width*NATIVE_WIDE_HEIGHT);
    w->atmosphere.active=0;
    memcpy(w->palette,centre->palette,sizeof w->palette);
    const int left=(int)(width-320)/2;
    for(unsigned y=0;y<NATIVE_WIDE_HEIGHT;++y)
        memcpy(w->indices+y*width+left,centre->indices+y*320,320);
    /* Menus/cuts remain centred and unscaled. No tile may masquerade as a
     * successful render when the presentation owner declined a flight view. */
    if(!p || centre==game || !left) return;
    const uint8_t *origin=p->hud_source.storage.source+SPAN_ORIGIN_Y-0xc00000u;
    const int shift=(int16_t)((unsigned)origin[0]*256u+origin[1]);
    for(int side=-1;side<=1;side+=2) for(int offset=320;offset<left+320;offset+=320) {
        const NativeFrontend *tile=native_presentation_tile(p,game,time_us,side*offset);
        if(tile==game) continue;
        ++w->tiles;
        const int start=left+side*offset;
        /* Original scene row limit preserves cockpit slide/view transitions.
         * Never expose stale panel pixels from the copied original bitmap. */
        const uint8_t *last=tile->storage.source+LINE_LAST_ROW-0xc00000u;
        unsigned rows=((unsigned)last[0]<<8)|last[1];
        if(rows>179) rows=179;
        for(unsigned y=1;y<=rows;++y) for(int x=0;x<320;++x) {
            const int dest=start+x;
            if(dest>=0 && dest<(int)width && (dest<left || dest>=left+320))
                w->indices[y*width+dest]=tile->indices[y*320+x];
        }
    }
    if(!p->hud_valid || !shift || left+shift>=(int)width || left+shift+320<=0) return;
    /* Original C30764/C309B6 panel and C34560 HUD are clipped after the view
     * translates them. Draw their complete source owners at origin zero and
     * apply the translation here, clipping only at the widened screen edge.
     * Two constant backgrounds encode each original bitplane operation:
     * f(D) = (D & (f(0) ^ f(15))) ^ f(0). This retains opaque black, masks,
     * single-plane clears/sets and XOR lines without invented cockpit art. */
    for(unsigned pass=0;pass<2;++pass) {
        const NativeFrontend *hud=native_presentation_hud(p,game,pass?15:0);
        if(hud==game) return;
        memcpy(w->hud[pass],hud->indices,sizeof w->hud[pass]);
    }
    for(unsigned y=0;y<200;++y) for(int x=0;x<320;++x) {
        const int dest=left+shift+x;
        if(dest<0 || dest>=(int)width || (dest>=left && dest<left+320)) continue;
        const unsigned source=y*320+x,target=y*width+dest;
        w->indices[target]=(uint8_t)((w->indices[target]&(w->hud[0][source]^w->hud[1][source]))^
            w->hud[0][source]);
    }
}

#endif
