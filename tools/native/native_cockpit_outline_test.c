#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/frontend.h"
#include "game/globals.h"
#include "game/clock.h"
#include "cockpit/hud_bars.h"
#include "cockpit/panel_extension.h"
#include "render/display.h"
#include "render/extended.h"
#include "platform/runtime_memory.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

static void check_side_backing(NativeFrontend *g,const NativeFrontend *seed) {
    static const int origins[]={-20,-14,-4,4,14,20},lifts[]={-12,0,12};
    uint8_t extended[320*200];unsigned cases=0,removed=0;
    amiga_runtime_memory_lock(1);
    for(unsigned i=0;i<6;++i) for(unsigned j=0;j<3;++j) {
        for(unsigned original=0;original<2;++original) {
            memcpy(g,seed,sizeof *g);native_storage_bind(&g->storage);
            const gaddr table=native_game_image.page.c4.vars.page_plane_table;
            for(unsigned p=0;p<4;++p)
                memset(native_storage_range(rd_u32(GAME_ADDR(Shape_l0, table, l0) + 4*p),40*200),
                    (6&(1u<<(3-p)))?255:0,40*200);
            native_game_image.page.c4.vars.span_origin = (int16_t)origins[i];native_game_image.page.c4.vars.span_origin_y = (int16_t)(origins[i]*16);
            native_game_image.page.c4.vars.redraw_state_word = (int16_t)lifts[j];native_game_image.page.c4.vars.redraw_state_long = lifts[j]*40;
            native_game_image.page.c4.vars.line_last_row = (int16_t)(144+lifts[j]);native_game_image.page.c4.vars.redraw_first = 1;
            if(original) draw_panel_frame();else draw_panel_frame_extended();
            assert(!native_game_image.page.c4.vars.redraw_first);
            g->displayed_page=native_game_image.page.c4.vars.draw_page;native_display_read_pixels(g);
            if(!original) {memcpy(extended,g->indices,sizeof extended);continue;}
            unsigned changed=0;
            for(unsigned y=0;y<200;++y) for(unsigned x=0;x<320;++x) {
                const unsigned at=y*320+x;
                const int panel_x=(int)x-origins[i]*16;
                if(g->indices[at]==extended[at]) continue;
                /* The source bitmap must be identical. Only its vacated
                 * columns may differ: source backing versus visible world. */
                assert(panel_x<0 || panel_x>=320);
                assert(g->indices[at]==3 && extended[at]==6);++changed;
            }
            assert(changed>0);removed+=changed;
            if(lifts[j]<0) {
                /* The original strip extends below the lifted panel, beyond
                 * the old 55-row corner mask. It must remain scenery too. */
                const unsigned at=199*320+(origins[i]>0?0:319);
                assert(g->indices[at]==3 && extended[at]==6);
            }
        }
        assert(!amiga_runtime_memory_violations());++cases;
    }
    memcpy(g,seed,sizeof *g);native_storage_bind(&g->storage);
    amiga_runtime_memory_lock(0);
    printf("Panned panel: %u source-backed pan/slide cases; %u filler pixels removed, original bitmap/countdown retained, zero heap violations\n",cases,removed);
}

static void check_extended_hud(NativeFrontend *g,NativeFrontend *before,NativePresentation *p) {
    g->presentation=p;g->flight_cadence.enabled=1;native_clock_set_source(NULL,NULL);
    native_frontend_start_demo(g);
    amiga_runtime_memory_lock(1);
    for(unsigned tick=0;tick<3360;++tick) native_frontend_tick(g);
    const uint64_t time=p->current_us+(p->current_us-p->previous_us)/2;
    assert(native_presentation_draw(p,g,time)!=g && p->hud_valid);
    memcpy(before,g,sizeof *g);
    const NativeClockStats clock=native_clock_stats();
    static const int origins[]={-20,-14,-4,4,14,20};
    for(unsigned i=0;i<6;++i) {
        /* Replay a lifted panel's source state through the complete overlay
         * owner, before the corner mask. Its lower vacated columns must be
         * identity operations, even where the old strip outlived the bitmap. */
        native_storage_bind(&p->hud_source.storage);
        native_game_image.page.c4.vars.span_origin = (int16_t)origins[i];native_game_image.page.c4.vars.span_origin_y = (int16_t)(origins[i]*16);
        native_game_image.page.c4.vars.redraw_state_word = -12;native_game_image.page.c4.vars.redraw_state_long = -480;native_game_image.page.c4.vars.line_last_row = 132;
        native_storage_bind(&g->storage);
        const unsigned at=199*320+(origins[i]>0?0:319);
        for(unsigned pass=0;pass<2;++pass) {
            const unsigned background=pass?15:0;
            const NativeFrontend *hud=native_presentation_overlay(p,g,background,NATIVE_HUD_EXTENDED);
            assert(hud!=g && hud->indices[at]==background);
            hud=native_presentation_overlay(p,g,background,NATIVE_HUD_ORIGINAL);
            assert(hud!=g && hud->indices[at]==3);
        }
        assert(!memcmp(before,g,sizeof *g));assert(!amiga_runtime_memory_violations());
        const NativeClockStats after=native_clock_stats();assert(!memcmp(&clock,&after,sizeof clock));
    }
    amiga_runtime_memory_lock(0);g->presentation=NULL;
    printf("Demo HUD: 12 lifted/panned overlays retain scenery before masking; original side backing, live state and clock preserved\n");
}

int main(int argc,char **argv) {
    assert(argc==3);
    NativeFrontend *g=calloc(1,sizeof *g),*before=calloc(1,sizeof *before);
    NativeWidescreen *w=calloc(1,sizeof *w);
    NativePresentation *p=calloc(1,sizeof *p);
    assert(g && before && w && p);native_presentation_init(p);
    char error[256];assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    memcpy(before,g,sizeof *g);native_extended_prepare(w);
    assert(!memcmp(before,g,sizeof *g));
    check_side_backing(g,before);
    /* Independently observed inst5 silhouette; distinguish exterior backing
     * from the same palette index inside the panel and black instruments. */
    assert(w->panel.background==3 && w->panel.left[0]==18 && w->panel.right[0]==297);
    static const unsigned widths[]={500,658,1002,1126};
    static const int shifts[]={0,-150,150,-320,320},lifts[]={0,-55,20};
    unsigned cases=0;
    amiga_runtime_memory_lock(1);
    for(unsigned i=0;i<4;++i) for(unsigned s=0;s<5;++s) for(unsigned t=0;t<3;++t) {
        w->width=widths[i];const int shift=shifts[s],top=145+lifts[t];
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
        assert(!memcmp(before,g,sizeof *g));assert(!amiga_runtime_memory_violations());++cases;
    }
    amiga_runtime_memory_lock(0);
    printf("Cockpit outline: %u aspect/pan/slide cases; corner transparency and opaque HUD; live RAM unchanged, zero heap violations\n",cases);
    check_extended_hud(g,before,p);
    native_frontend_close(g);free(p);free(w);free(before);free(g);return 0;
}
