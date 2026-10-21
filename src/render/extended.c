#include "render/extended.h"
#include "game/globals.h"
#include "flight/flight.h"
#include "cockpit/hud.h"
#include "cockpit/panel_extension.h"
#include <string.h>

unsigned native_extended_width(unsigned n,unsigned d,unsigned px,unsigned py) {
    if(!n || !d || !px || !py) return 0;
    const uint64_t denominator=(uint64_t)d*px;
    const uint64_t width=(((uint64_t)NATIVE_WIDE_HEIGHT*n*py+denominator)/(2*denominator))*2;
    if(width>NATIVE_WIDE_MAX_WIDTH) return 0;
    return width<320?320:(unsigned)width;
}
int native_extended_logical_size(unsigned n,unsigned d,unsigned px,unsigned py,int *w,int *h) {
    if(!native_extended_width(n,d,px,py)) return 0;
    if((uint64_t)NATIVE_WIDE_HEIGHT*n*py<(uint64_t)320*d*px) {
        n=320*px;d=NATIVE_WIDE_HEIGHT*py;
    }
    unsigned a=n,b=d;
    while(b) {const unsigned remainder=a%b;a=b;b=remainder;}
    *w=(int)(n/a);*h=(int)(d/a);return 1;
}
static int16_t word(const NativeFrontend *g,gaddr at) {
    const uint8_t *v=g->storage.source+at-0xc00000u;
    return (int16_t)((unsigned)v[0]*256u+v[1]);
}
static unsigned fade_steps(void) {
    /* C1718E selects C08510+(15-VIEWPORT_MODE)*32. Original RGB4
     * channels lose one unit per step; new RGB8 colours lose 17. */
    const unsigned level=rd_u8(VIEWPORT_MODE);
    return level<15?15-level:0;
}
void native_extended_prepare(NativeWidescreen *w) { native_cockpit_outline(&w->panel); }
const uint8_t *native_bitmap_draw(NativeWidescreen *w,NativePresentation *p,
    NativeFrontend *game,const NativeFrontend *centre,uint64_t time_us) {
    w->width=320;w->world_passes=w->polygons=w->segments=w->points=0;
    w->atmosphere.active=0;w->atmosphere.enabled=game->fog_enabled;
    memcpy(w->palette,centre->palette,sizeof w->palette);
    if(!game->fog_enabled) return centre->indices;
    native_storage_bind(&game->storage);
    w->fade_steps=fade_steps();
    if(p && centre==game && native_flight_enabled(game) && !rd_u8(POST_INPUT_AUX))
        centre=native_presentation_held(p,game);
    if(!p || centre==game || !p->hud_valid) return centre->indices;
    memcpy(w->palette,centre->palette,sizeof w->palette);
    /* Subsequent draws reuse p->work, including overhead views that retain
     * original colours. Keep the completed bitmap before that owner changes. */
    memcpy(w->hud[2],centre->indices,sizeof w->hud[2]);
    /* C0F138 and its original cleanup/markers run over both Boolean basis
     * images. Retain the original panel clipping and external readout strip;
     * every opaque instrument pixel stays in the disk's first 32 colours. */
    for(unsigned pass=0;pass<2;++pass) {
        const NativeFrontend *hud=native_presentation_overlay(p,game,pass?15:0,NATIVE_HUD_ORIGINAL);
        memcpy(w->hud[pass],hud->indices,sizeof w->hud[pass]);
    }
    for(unsigned at=0;at<320*200;++at) w->hud[3][at]=w->hud[0][at]==w->hud[1][at];
    w->atmosphere.occluded=w->hud[3];w->atmosphere.occlusion_top=NATIVE_VERTICAL_EXTRA;
    const NativeFrontend *world=native_presentation_canvas(p,game,time_us,w);
    w->atmosphere.occluded=NULL;
    if(world==game || !w->atmosphere.active)
        return w->hud[2];
    uint8_t *pixels=w->indices+NATIVE_VERTICAL_EXTRA*320;
    const uint8_t *materials=w->terrain+NATIVE_VERTICAL_EXTRA*320;
    for(unsigned at=320;at<320*200;++at) { /* row 0 is the source's blank top line, see native_extended_draw */
        const unsigned a=w->hud[0][at],b=w->hud[1][at];
        if(a!=0 || b!=15) pixels[at]=(uint8_t)((materials[at]&(a^b))^a);
    }
    native_presentation_text_overlay(p,game,pixels,320,0,0);
    return pixels;
}
uint32_t native_widescreen_rgb(const NativeWidescreen *w,uint8_t index) {
    if(w->atmosphere.active) {
        const uint32_t rgb=w->atmosphere.palette[index];
        if(index<32 || !w->fade_steps) return rgb; /* Original colours are already faded. */
        uint32_t faded=0;
        const unsigned loss=w->fade_steps*17u;
        for(unsigned shift=0;shift<24;shift+=8) {
            const unsigned channel=(rgb>>shift)&255;
            if(channel>loss) faded|=(channel-loss)<<shift;
        }
        return faded;
    }
    const uint16_t c=w->palette[index&31u];
    return (((c>>8)&15)*17u<<16)|(((c>>4)&15)*17u<<8)|((c&15)*17u);
}
static void centre_bitmap(NativeWidescreen *w,const NativeFrontend *centre,int flight) {
    w->atmosphere.active=0;
    const unsigned left=(w->width-320)/2,top=flight?NATIVE_VERTICAL_EXTRA:NATIVE_VERTICAL_EXTRA/2;
    memset(w->indices,0,(size_t)w->width*NATIVE_WIDE_HEIGHT);
    for(unsigned y=0;y<NATIVE_BITMAP_HEIGHT;++y)
        memcpy(w->indices+(top+y)*w->width+left,centre->indices+y*320,320);
}
void native_extended_draw(NativeWidescreen *w,NativePresentation *p,
    NativeFrontend *game,const NativeFrontend *centre,uint64_t time_us,unsigned width) {
    if(width<320 || width>NATIVE_WIDE_MAX_WIDTH || (width&1)) width=320;
    w->width=width;w->tiles=w->world_passes=w->polygons=w->segments=w->points=0;
    w->atmosphere.active=0;
    native_storage_bind(&game->storage);
    w->fade_steps=fade_steps();
    if(p && centre==game && native_flight_enabled(game) && !rd_u8(POST_INPUT_AUX))
        centre=native_presentation_held(p,game);
    memcpy(w->palette,centre->palette,sizeof w->palette);
    const int flight=native_flight_enabled(game) && rd_u8(POST_INPUT_AUX);
    if(!p || centre==game || !p->hud_valid) {centre_bitmap(w,centre,flight);return;}
    const int left=(int)(width-320)/2;
    const int shift=word(&p->hud_source,SPAN_ORIGIN_Y);
    native_storage_bind(&p->hud_source.storage);
    /* UPDATE_HUD_MODE aliases REDRAW_FIRST: it briefly becomes nonzero on
     * external camera changes too. FIXED below clears that counter, so text
     * coverage must follow the external view owner throughout the transition. */
    const int external_readouts=rd_u8(ORIGIN_ENABLE)!=0;
    /* The source's hidden-panel sentinel becomes an on-screen coordinate on
     * triple monitors. Only real cockpit pans may add a translated layer;
     * external readouts always retain their fixed source strip and coverage. */
    const int cockpit=!external_readouts && shift!=NATIVE_HUD_HIDDEN_ORIGIN &&
        left+shift<(int)width && left+shift+320>0;
    const int panel=cockpit && native_hud_panel_visible();
    native_storage_bind(&game->storage);
    const int panel_top=145+word(&p->hud_source,REDRAW_STATE_WORD);
    /* Preserve the centre's pre-HUD state before the world reuses work. */
    for(unsigned pass=0;pass<2;++pass) {
        const NativeFrontend *hud=native_presentation_overlay(p,game,pass?15:0,
            cockpit?NATIVE_HUD_EXTENDED:NATIVE_HUD_FIXED);
        memcpy(w->hud[pass],hud->indices,sizeof w->hud[pass]);
    }
    if(cockpit && shift) for(unsigned pass=0;pass<2;++pass) {
        const NativeFrontend *hud=native_presentation_hud(p,game,pass?15:0);
        memcpy(w->hud[pass+2],hud->indices,sizeof w->hud[pass+2]);
    }
    if(panel) native_panel_clear_corners(w,shift,panel_top);
    if(native_presentation_canvas(p,game,time_us,w)==game) {centre_bitmap(w,game,flight);return;}
    /* Keep original clipped HUD projection in the centre. A target marker
     * visible after panning can lie outside the canonical 320-column HUD;
     * translating that canonical layer alone would silently lose the cue. */
    for(unsigned layer=0;layer<(unsigned)(cockpit && shift?2:1);++layer) {
        const int hud_left=left+(layer?shift:0);
        /* Row 0 of the 320x200 bitmap is the source's blank top line, black whenever the overlay was captured opaque.
         * Beside the original it is hidden by the viewport; over the extended world it would show as a black line. */
        for(unsigned y=1;y<NATIVE_BITMAP_HEIGHT;++y) for(int x=0;x<320;++x) {
            const int dest=hud_left+x;
            if(dest<0 || dest>=(int)width || (layer && dest>=left && dest<left+320)) continue;
            const unsigned source=y*320+x,target=(y+NATIVE_VERTICAL_EXTRA)*width+dest;
            const uint8_t *a=w->hud[layer*2],*b=w->hud[layer*2+1];
            if(external_readouts) {
                const unsigned offset=y*40+(unsigned)x/8;
                const uint8_t bit=(uint8_t)(0x80u>>(x&7));
                if(p->hud_text.cells[offset]&bit) {
                    /* C327xx writes complete 3x5 cells on the source's fixed
                     * dark strip. Scenery needs only the original glyph ink;
                     * spaces and cleared portions must reveal the world. */
                    if(p->hud_text.ink[offset]&bit) w->indices[target]=a[source];
                    continue;
                }
            }
            if(w->atmosphere.active) {
                /* Original overlays are four-plane Boolean operations. A
                 * transparent operation must retain the complete world index,
                 * while a drawn HUD pixel keeps its original instrument colour. */
                if(a[source]!=0 || b[source]!=15)
                    w->indices[target]=(uint8_t)((w->terrain[target]&(a[source]^b[source]))^a[source]);
            } else w->indices[target]=(uint8_t)((w->indices[target]&(a[source]^b[source]))^a[source]);
        }
    }
    native_presentation_text_overlay(p,game,w->indices,width,left,NATIVE_VERTICAL_EXTRA);
}
