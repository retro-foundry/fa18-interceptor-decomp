#include "cockpit/panel_extension.h"
#include "render/extended.h"

void native_panel_clear_corners(NativeWidescreen *w,int shift,int top) {
    for(unsigned layer=0;layer<(unsigned)(shift?2:1);++layer)
        for(unsigned y=0;y<NATIVE_PANEL_HEIGHT;++y) {
            const int row=top+(int)y;
            if(row<0 || row>=NATIVE_BITMAP_HEIGHT) continue;
            for(int x=0;x<NATIVE_PANEL_WIDTH;++x) {
                const int panel_x=layer?x:x-shift;
                if(panel_x>=w->panel.left[y] && panel_x<w->panel.right[y]) continue;
                const unsigned at=(unsigned)row*NATIVE_PANEL_WIDTH+x;
                /* Remove just the exterior bitmap backing. Opaque black
                 * instruments and any HUD operations retain their ownership. */
                const uint8_t a=w->hud[layer*2][at],b=w->hud[layer*2+1][at];
                /* draw_panel_frame fills vacated columns with index 3,
                 * the same backing as the bitmap's exterior corners. */
                if(a==b && a==w->panel.background) {
                    w->hud[layer*2][at]=0;w->hud[layer*2+1][at]=15;
                }
            }
        }
}
void native_panel_extend(NativeWidescreen *w,int left,int top) {
    /* User-marked slopes: four source pixels outward per five rows downward.
     * Retain source pixel aspect at presentation; never stretch instruments. */
    for(unsigned side=0;side<2;++side) {
        const unsigned join=w->panel.join[side];
        for(unsigned y=join;y<NATIVE_PANEL_HEIGHT;++y) {
            const int row=top+(int)y;
            if(row<0 || row>=NATIVE_WIDE_HEIGHT) continue;
            const unsigned reach=(y-join)*4/5;
            const int edge=side?left+NATIVE_PANEL_WIDTH-1+(int)reach:left-(int)reach;
            for(unsigned d=0;d<reach+NATIVE_PANEL_RIM;++d) {
                const int x=edge+(side?-(int)d:(int)d);
                if(x<0 || x>=(int)w->width) continue;
                /* Only the outer bevel follows the slope. Material belongs
                 * to panel coordinates, so panning/sliding cannot shear its
                 * texture or repeat instrument details from the row edge. */
                const unsigned material_x=(unsigned)(x-left+NATIVE_PANEL_WIDTH)%NATIVE_PANEL_TEXTURE;
                w->indices[(unsigned)row*w->width+x]=d<NATIVE_PANEL_RIM?
                    w->panel.profile[side][y][d]:
                    w->panel.material[y%NATIVE_PANEL_TEXTURE][material_x];
            }
        }
    }
}
