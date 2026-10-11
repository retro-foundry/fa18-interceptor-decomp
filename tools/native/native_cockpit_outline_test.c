#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/frontend.h"
#include "cockpit/panel_extension.h"
#include "render/extended.h"
#include "platform/runtime_memory.h"

int main(int argc,char **argv) {
    assert(argc==3);
    NativeFrontend *g=calloc(1,sizeof *g),*before=calloc(1,sizeof *before);
    NativeWidescreen *w=calloc(1,sizeof *w);
    assert(g && before && w);
    char error[256];assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    memcpy(before,g,sizeof *g);native_extended_prepare(w);
    assert(!memcmp(before,g,sizeof *g));
    /* Independently observed inst5 silhouette; distinguish exterior backing
     * from the same palette index inside the panel and black instruments. */
    assert(w->panel.background==3 && w->panel.left[0]==18 && w->panel.right[0]==297);
    assert(w->panel.join[0]==15 && w->panel.join[1]==21);
    assert(w->panel.profile[1][54][0]==10 && w->panel.profile[1][54][1]==2);
    static const unsigned widths[]={500,658,1002,1126};
    static const int shifts[]={0,-150,150,-320,320},lifts[]={0,-55,20};
    unsigned cases=0;
    amiga_runtime_memory_lock(1);
    for(unsigned i=0;i<4;++i) for(unsigned s=0;s<5;++s) for(unsigned t=0;t<3;++t) {
        w->width=widths[i];const int shift=shifts[s],top=145+lifts[t];
        const int left=(int)(w->width-320)/2+shift;
        memset(w->hud,3,sizeof w->hud);
        /* A black instrument and an XOR cue must remain owned by the HUD. */
        const unsigned opaque=top*320+160;
        w->hud[0][opaque]=w->hud[1][opaque]=0;
        const unsigned cue=top*320;
        w->hud[2][cue]=6;w->hud[3][cue]=9;
        native_panel_clear_corners(w,shift,top);
        assert(!w->hud[0][opaque] && !w->hud[1][opaque]);
        if(shift) assert(w->hud[2][cue]==6 && w->hud[3][cue]==9);
        for(unsigned layer=0;layer<(unsigned)(shift?2:1);++layer)
            for(unsigned y=0;y<55 && top+(int)y<200;++y) for(int x=0;x<320;++x) {
                const unsigned at=(top+y)*320+x;
                if((!layer && at==opaque) || (layer && at==cue)) continue;
                const int px=layer?x:x-shift;
                const int corner=px<w->panel.left[y] || px>=w->panel.right[y];
                assert(w->hud[layer*2][at]==(corner?0:3));
                assert(w->hud[layer*2+1][at]==(corner?15:3));
            }
        memset(w->indices,5,(size_t)w->width*256);
        native_panel_extend(w,left,top+56);
        /* Marked slope endpoints, independently fixed in source pixels.
         * Check both sides of each bevel and the untouched instrument area. */
        static const unsigned edges[][3]={{0,15,0},{0,20,4},{0,40,20},{0,54,31},
            {1,21,0},{1,26,4},{1,41,16},{1,54,26}};
        for(unsigned e=0;e<8;++e) {
            const unsigned side=edges[e][0],y=edges[e][1],reach=edges[e][2];
            const int row=top+56+(int)y;
            if(row<0 || row>=256) continue;
            const int edge=side?left+319+(int)reach:left-(int)reach;
            const int outside=edge+(side?1:-1),inside=left+(side?316:3);
            if(edge>=0 && edge<(int)w->width)
                assert(w->indices[row*w->width+edge]==w->panel.profile[side][y][0]);
            if(outside>=0 && outside<(int)w->width) assert(w->indices[row*w->width+outside]==5);
            if(inside>=0 && inside<(int)w->width) assert(w->indices[row*w->width+inside]==5);
        }
        assert(!memcmp(before,g,sizeof *g));assert(!amiga_runtime_memory_violations());++cases;
    }
    amiga_runtime_memory_lock(0);
    printf("Cockpit outline: %u aspect/pan/slide cases; corner transparency, opaque HUD, slopes and clipped edges; live RAM unchanged, zero heap violations\n",cases);
    native_frontend_close(g);free(w);free(before);free(g);return 0;
}
