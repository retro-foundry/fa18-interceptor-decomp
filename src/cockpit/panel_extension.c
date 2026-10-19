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
