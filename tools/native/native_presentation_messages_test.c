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
#include "flight/flight.h"
#include "render/extended.h"
#include "render/model.h"
#include "render/presentation.h"
#include "render/raster.h"
#include "platform/runtime_memory.h"

static void first_glyph(const NativePresentation *p) {
    /* The disk sequence's first character is Y at observed bitmap (71,26).
     * Independently decode its source font in pixel coordinates, rather
     * than the presentation observer's four-byte mask/shift operations. */
    uint8_t expected[40*200]={0};
    const unsigned x=71,y=26;
    const gaddr table=0xc3d8fc,glyph=table+(gaddr)(int32_t)rd_s16(table+('Y'-32)*2);
    for(unsigned row=0;row<7;++row) for(unsigned bit=0;bit<8;++bit)
        if(rd_u8(glyph+row)&(0x80u>>bit)) {
            assert(x+bit<320 && y+row<200);
            expected[(y+row)*40+(x+bit)/8]|=(uint8_t)(0x80u>>((x+bit)&7));
        }
    const unsigned page=(rd_u32(PAGE_PLANE_TABLE)-PAGE0_PLANE_TABLE)/16;
    assert(page<2 && !memcmp(expected,p->text_mask[page],sizeof expected));
}
static void held_pages(NativePresentation *p,NativeFrontend *g) {
    native_storage_bind(&p->hud_source.storage);
    const uint16_t draw=rd_u16(DRAW_PAGE);
    const uint32_t planes=rd_u32(PAGE_PLANE_TABLE),pointers=rd_u32(PAGE_POINTER_TABLE);
    /* Either bank may be the completed draw destination while DRAW_PAGE
     * already names its successor. Test both states independently of the
     * demo's publication cadence (which may show only one bank while typing). */
    for(unsigned page=0;page<2;++page) for(unsigned basis=0;basis<2;++basis) {
        native_storage_bind(&p->hud_source.storage);
        wr_u16(DRAW_PAGE,(uint16_t)(page^1));
        wr_u32(PAGE_PLANE_TABLE,PAGE0_PLANE_TABLE+16*page);
        wr_u32(PAGE_POINTER_TABLE,PAGE0_POINTER_TABLE+20*page);
        const unsigned background=basis?15:0;
        const NativeFrontend *image=native_presentation_overlay(p,g,background,NATIVE_HUD_EXTENDED);
        if(image->indices[320+160]!=background)
            fprintf(stderr,"Held overlay bank=%u background=%u actual=%u\n",page,background,image->indices[320+160]);
        assert(image->displayed_page==page && image->indices[320+160]==background);
    }
    native_storage_bind(&p->hud_source.storage);
    wr_u16(DRAW_PAGE,draw);wr_u32(PAGE_PLANE_TABLE,planes);wr_u32(PAGE_POINTER_TABLE,pointers);
    native_storage_bind(&g->storage);
}
static void same_colour_redraw(NativePresentation *p,NativeFrontend *g) {
    uint8_t saved[2][40*200];memcpy(saved,p->text_mask,sizeof saved);
    const unsigned page=rd_u16(DRAW_PAGE)!=0,offset=190*40;
    const gaddr at=rd_u32(rd_u32(PAGE_PLANE_TABLE))+offset;
    const uint16_t before=rd_u16(at);
    p->text_mask[page][offset]=p->text_mask[page][offset+1]=0xff;
    native_text_coverage_begin(&p->hud_text,1);
    /* A real source panel blit that writes exactly the bytes already there.
     * Value-difference retirement alone would leave all sixteen stale bits. */
    native_raster_panel_copy(at,at,0x41,38);
    native_text_coverage_bind(NULL);
    assert(rd_u16(at)==before);
    native_presentation_redrawn(p,g);
    assert(!p->text_mask[page][offset] && !p->text_mask[page][offset+1]);
    memcpy(p->text_mask,saved,sizeof saved);
}

int main(int argc,char **argv) {
    assert(argc==3 || (argc==4 && !strcmp(argv[3],"--fog")));
    const int fog=argc==4;
    NativeFrontend *g=calloc(1,sizeof *g),*before=calloc(1,sizeof *before);
    NativePresentation *p=calloc(1,sizeof *p);NativeWidescreen *w=calloc(1,sizeof *w);
    uint8_t *pixels=calloc(NATIVE_WIDE_MAX_WIDTH*256,1);
    assert(g && before && p && w && pixels);native_presentation_init(p);
    char error[256];assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_extended_prepare(w);g->presentation=p;g->flight_cadence.enabled=1;
    native_clock_set_source(NULL,NULL);native_frontend_start_demo(g);
    g->fog_enabled=fog;w->atmosphere.enabled=fog;
    unsigned checked=0,last_glyphs=0,pages=0,text_pixels=0,last_capture=0,resumed=0,redrawn_pages=0;
    static const unsigned widths[]={500,658,1002,1126,1502,1520,2816};
    amiga_runtime_memory_lock(1);
    for(unsigned tick=0;tick<2000;++tick) {
        native_frontend_tick(g);
        if(checked && rd_u8(POST_INPUT_AUX) && p->captures!=last_capture) {
            if(!resumed) assert(p->previous_us==p->current_us);
            ++resumed;
            const uint8_t *draw=p->current->storage.source+DRAW_PAGE-0xc00000u;
            redrawn_pages|=1u<<((unsigned)draw[0]*256+draw[1]);
            /* Typing/publication can revisit a page. Wait for both actual
             * source pages rather than assuming two captures redraw both. */
            if(redrawn_pages==3) for(unsigned page=0;page<2;++page)
                /* C32CEE's bottom-row prompts intentionally survive scene
                 * redraws; only the 180 viewport rows must be retired. */
                for(unsigned i=0;i<40*180;++i) assert(!p->text_mask[page][i]);
        }
        last_capture=p->captures;
        if(!p->captures || !native_flight_enabled(g) || rd_u8(POST_INPUT_AUX) ||
           g->glyphs==last_glyphs) continue;
        last_glyphs=g->glyphs;
        if(g->glyphs==4) first_glyph(p);
        memcpy(before,g,sizeof *g);const NativeClockStats clock=native_clock_stats();
        const uint16_t retained=native_model_retained_result();
        for(unsigned i=0;i<sizeof widths/sizeof *widths;++i) {
            const uint64_t time=(uint64_t)g->ticks*20000u;
            const NativeFrontend *image=native_presentation_draw(p,g,time);
            assert(image==g); /* Faithful original-aspect held bitmap. */
            native_extended_draw(w,p,g,image,time,widths[i]);
            if(!checked && i==0) {held_pages(p,g);same_colour_redraw(p,g);}
            assert(w->world_passes==1 && w->tiles==0);
            if(!fog) assert(w->indices[0]==5 && w->indices[w->width-1]==5);
            const unsigned left=(w->width-320)/2;
            if(fog) {
                assert(w->atmosphere.active);
                memcpy(pixels,w->indices,(size_t)w->width*256);
                /* Above the first glyph/HUD, composition must preserve the
                 * independently drawn fogged world, including its curved
                 * sky gradient. Comparing edge and centre colours directly
                 * would incorrectly assume that gradient is uniform. */
                assert(native_presentation_canvas(p,g,time,w)!=g);
                for(unsigned y=57;y<76;++y) for(unsigned x=left+1;x<left+319;++x) {
                    const unsigned at=y*w->width+x;
                    if(pixels[at]!=w->indices[at]) {
                        fprintf(stderr,"Fog text hold tick=%u glyphs=%u x=%u y=%u world=%u composed=%u\n",
                            g->ticks,g->glyphs,x,y,w->indices[at],pixels[at]);
                        assert(pixels[at]==w->indices[at]);
                    }
                }
                memcpy(w->indices,pixels,(size_t)w->width*256);
            }
            for(unsigned y=0;y<200;++y) for(unsigned x=0;x<320;++x)
                if(p->text_mask[g->displayed_page][y*40+x/8]&(0x80u>>(x&7))) {
                    assert(w->indices[(y+56)*w->width+left+x]==g->indices[y*320+x]);
                    ++text_pixels;pages|=1u<<g->displayed_page;
                }
            for(unsigned slot=0;slot<16;++slot) {
                const unsigned at=CONTROL_RECORDS-0xc00000u+512*slot+20;
                assert(!memcmp(p->work.storage.source+at,p->current->storage.source+at,12));
            }
            memcpy(pixels,w->indices,(size_t)w->width*256);
            image=native_presentation_draw(p,g,time+17000);
            native_extended_draw(w,p,g,image,time+17000,widths[i]);
            assert(!memcmp(pixels,w->indices,(size_t)w->width*256));
            ++checked;
        }
        assert(!memcmp(before,g,sizeof *g));
        const NativeClockStats after=native_clock_stats();assert(!memcmp(&clock,&after,sizeof clock));
        assert(native_model_retained_result()==retained && !amiga_runtime_memory_violations());
    }
    amiga_runtime_memory_lock(0);
    assert(checked && text_pixels>1000 && pages && resumed>=2 && redrawn_pages==3);
    native_frontend_start_menu(g);
    assert(!p->captures && !p->hud_valid && p->reset_pending);
    for(unsigned page=0;page<2;++page) for(unsigned i=0;i<sizeof p->text_mask[page];++i)
        assert(!p->text_mask[page][i]);
    printf("Paused flight messages: %u frozen aspect draws, %u original text pixels (published page mask %u), both draw banks; font shape, resumed history/clear, live state and clock preserved, zero heap violations\n",checked,text_pixels,pages);
    native_frontend_close(g);free(pixels);free(w);free(p);free(before);free(g);return 0;
}
