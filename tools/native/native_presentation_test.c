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
#include "render/presentation.h"
#include "render/widescreen.h"
#include "render/extended.h"
#include "cockpit/cockpit_assets.h"
#include "cockpit/hud.h"
#include "render/model.h"
#include "platform/runtime_memory.h"

static uint32_t image_long(const NativeFrontend *image,gaddr address) {
    const uint8_t *v=image->storage.source+address-0xc00000u;
    return (uint32_t)v[0]<<24|(uint32_t)v[1]<<16|(uint32_t)v[2]<<8|v[3];
}
static uint16_t image_word(const NativeFrontend *image,gaddr address) {
    const uint8_t *v=image->storage.source+address-0xc00000u;
    return (uint16_t)(v[0]*256u+v[1]);
}
static void check_render_pose(const NativeFrontend *image,gaddr record) {
    assert(image_word(image,record+6)==(uint16_t)((int32_t)image_long(image,record+20)>>22));
    assert(image_word(image,record+8)==(uint16_t)((int32_t)image_long(image,record+28)>>22));
    assert(image->storage.source[record+10-0xc00000u]==
        (3u-((image_long(image,record+20)>>20)&3u))+4u*(3u-((image_long(image,record+28)>>20)&3u)));
    assert(image_word(image,record+12)==((image_long(image,record+20)&0x3fffffu)>>8));
    assert(image_word(image,record+14)==((image_long(image,record+28)&0x3fffffu)>>8));
    assert(image_long(image,record+16)==(uint32_t)((int32_t)image_long(image,record+24)>>8));
    if(image->storage.source[CONTEXT_SELECT-0xc00000u]) {
        for(unsigned axis=0;axis<3;++axis) {
            const uint32_t position=image_long(image,OBSERVER+12+4*axis);
            assert(image_long(image,OBSERVER+4*axis)==0u-(position&(axis==1?UINT32_MAX:0x3fffffu)));
        }
    }
}
static uint64_t absolute(int64_t value) { return (uint64_t)(value<0?-value:value); }
static int camera_jump(const NativeFrontend *a,const NativeFrontend *b,gaddr record) {
    if(!b->storage.source[CONTEXT_SELECT-0xc00000u]) return 0;
    for(unsigned axis=0;axis<3;++axis) {
        const int64_t delta=(int64_t)(int32_t)image_long(b,OBSERVER+12+4*axis)-
            (int32_t)image_long(a,OBSERVER+12+4*axis);
        const uint64_t rates=absolute((int32_t)image_long(a,record+62+4*axis))+
            absolute((int32_t)image_long(b,record+62+4*axis));
        if(absolute(delta)>rates+1) return 1;
    }
    return 0;
}

/* Check real update boundaries, rather than repeatedly drawing one pair of
 * snapshots at synthetic times. The demo supplies all camera changes. */
static void check_transitions(NativeFrontend *game,NativeFrontend *before,NativePresentation *p) {
    native_frontend_start_demo(game);
    unsigned last=0,views=0,moving=0,cuts=0,jumps=0,resets=0;
    uint16_t last_pan=0,last_rotate=0;
    amiga_runtime_memory_lock(1);
    for(unsigned tick=0;tick<3000;++tick) {
        native_frontend_tick(game);
        if(p->captures==last) continue;
        const gaddr record=CONTROL_RECORDS+(gaddr)(int32_t)rd_s16(VIEW_RECORD);
        if(last && camera_jump(before,game,record)) {
            ++jumps;
            assert(p->previous_us==p->current_us);
        }
        if(p->resets!=resets) {
            ++cuts;
            assert(p->previous_us==p->current_us);
            assert(!memcmp(p->previous,p->current,sizeof *p->current));
            resets=p->resets;
        } else {
            /* The first interpolated frame after a cut starts at its new
             * endpoint, never at a camera from before the cut. */
            assert(image_word(p->previous,VIEW_PAN)==last_pan);
            assert(image_word(p->previous,VIEW_ROTATE)==last_rotate);
        }
        last=p->captures;
        last_pan=rd_u16(VIEW_PAN);last_rotate=rd_u16(VIEW_ROTATE);
        memcpy(before,game,sizeof *game);
        const NativeClockStats clock=native_clock_stats();
        const uint16_t retained=native_model_retained_result();
        /* Camera endpoints must be the angles actually used by the live frame,
         * after its original tracking step, not the preceding frame's angles. */
        assert(image_word(p->current,VIEW_PAN)==rd_u16(VIEW_PAN));
        assert(image_word(p->current,VIEW_ROTATE)==rd_u16(VIEW_ROTATE));
        const uint64_t span=p->current_us-p->previous_us;
        for(unsigned fraction=0;fraction<=4;++fraction) {
            const NativeFrontend *image=native_presentation_draw(p,game,p->current_us+span*fraction/4);
            assert(image!=game);
            if(!span) {
                for(unsigned slot=0;slot<16;++slot) for(unsigned axis=0;axis<3;++axis)
                    assert(image_long(image,CONTROL_RECORDS+512*slot+20+4*axis)==
                        image_long(p->current,CONTROL_RECORDS+512*slot+20+4*axis));
                for(unsigned axis=0;axis<3;++axis)
                    assert(image_long(image,OBSERVER+12+4*axis)==image_long(p->current,OBSERVER+12+4*axis));
            }
            if(p->current->storage.source[CONTEXT_SELECT-0xc00000u]) {
                for(unsigned axis=0;axis<2;++axis) {
                    const gaddr at=VIEW_PAN+2*axis;
                    const uint16_t expected=span?native_presentation_angle(image_word(p->previous,at),
                        image_word(p->current,at),fraction*16384u):image_word(p->current,at);
                    assert(image_word(image,at)==expected);
                    moving+=image_word(image,at)!=image_word(p->current,at);
                }
                ++views;
            }
            assert(!memcmp(before,game,sizeof *game));
            const NativeClockStats after=native_clock_stats();
            assert(!memcmp(&clock,&after,sizeof clock));
            assert(retained==native_model_retained_result());
            assert(!amiga_runtime_memory_violations());
        }
    }
    amiga_runtime_memory_lock(0);
    assert(views>20 && moving>20 && cuts>1 && jumps>0);
    printf("Demo transitions: %u captures, %u camera frames, %u interpolated angles, %u history resets, %u camera jumps; live state/clock/audio unchanged\n",
           last,views,moving,cuts,jumps);
}

static void check_wide_artifacts(NativeFrontend *game,NativeFrontend *before,
    NativePresentation *p,NativeWidescreen *wide,int vertical) {
    static const unsigned ratios[][2]={{16,10},{16,9},{21,9},{43,18},{64,27},{32,10},{32,9},{4,1},{48,9}};
    native_frontend_start_demo(game);
    unsigned checked=0;
    unsigned px,py;assert(native_cockpit_pixel_aspect(&px,&py));
    amiga_runtime_memory_lock(1);
    for(unsigned tick=0;tick<1002;++tick) {
        native_frontend_tick(game);
        if(tick<997) continue;
        memcpy(before,game,sizeof *game);
        const NativeClockStats clock=native_clock_stats();
        const uint16_t retained=native_model_retained_result();
        for(unsigned i=0;i<sizeof ratios/sizeof *ratios;++i) {
            const uint64_t time_us=(uint64_t)game->ticks*20000u;
            const NativeFrontend *image=native_presentation_draw(p,game,time_us);
            assert(image!=game);
            uint8_t centre[320*256];memcpy(centre,image->indices,sizeof centre);
            const unsigned width=vertical?native_extended_width(ratios[i][0],ratios[i][1],px,py):
                native_widescreen_width(ratios[i][0],ratios[i][1]);
            if(vertical) native_extended_draw(wide,p,game,image,time_us,width);
            else native_widescreen_draw(wide,p,game,image,time_us,width);
            assert(vertical?(wide->world_passes==1 && wide->tiles==0):wide->tiles>=2);
            const unsigned left=(width-320)/2;
            for(unsigned y=0;!vertical && y<256;++y)
                assert(!memcmp(centre+y*320,wide->indices+y*width+left,320));
            /* The disk demo's banked view at this boundary has sky at the
             * right edge, with no objects in the top outer strip. Previously
             * that side tile flashed the ground colour instead. */
            for(unsigned y=1;y<=40;++y) for(unsigned x=width-16;x<width;++x)
                assert(wide->indices[y*width+x]==5);
            ++checked;
            assert(!memcmp(before,game,sizeof *game));
            const NativeClockStats after=native_clock_stats();
            assert(!memcmp(&clock,&after,sizeof clock));
            assert(retained==native_model_retained_result());
            assert(!amiga_runtime_memory_violations());
        }
    }
    amiga_runtime_memory_lock(0);
    assert(checked==5*(sizeof ratios/sizeof *ratios));
    printf("%s banked demo: %u consecutive-frame/aspect checks; sky stable, live state/clock/audio unchanged, zero heap violations\n",vertical?"Full-height":"Widescreen",checked);
}

static void cockpit_key(NativeFrontend *game,int key) {
    native_frontend_event(game,key,1);
    for(unsigned i=0;i<2;++i) native_frontend_tick(game);
    native_frontend_event(game,key,0);
    for(unsigned i=0;i<12;++i) native_frontend_tick(game);
}
static void cockpit_stage(NativeFrontend *game,gaddr stage) {
    for(unsigned i=0;i<5000 && rd_u32(STAGE_CALLBACK)!=stage;++i)
        native_frontend_tick(game);
    assert(rd_u32(STAGE_CALLBACK)==stage);
}
static void cockpit_start_flight(NativeFrontend *game) {
    /* Fresh test directories need ordinary callsign input. Follow the current
     * automatic clearance flow instead of relying on timed menu keystrokes. */
    cockpit_key(game,32);
    for(unsigned i=0;i<5000 && game->screen!=NATIVE_CREDITS;++i) native_frontend_tick(game);
    assert(game->screen==NATIVE_CREDITS);cockpit_key(game,32);
    for(unsigned i=0;i<5000 && game->screen!=NATIVE_MENU && game->screen!=NATIVE_CALLSIGN;++i)
        native_frontend_tick(game);
    if(game->screen==NATIVE_CALLSIGN) {
        for(unsigned i=0;i<30;++i) native_frontend_tick(game);
        for(const char *p="COCKPIT";*p;++p) cockpit_key(game,*p);
        cockpit_key(game,13);
    }
    for(unsigned i=0;i<5000 && game->screen!=NATIVE_MENU;++i) native_frontend_tick(game);
    assert(game->screen==NATIVE_MENU);
    for(unsigned i=0;i<1000;++i) native_frontend_tick(game);
    cockpit_key(game,'2');cockpit_stage(game,0xc10a24);
    for(unsigned i=0;i<1000 && rd_u8(CONTEXT_STATE)!=5;++i) native_frontend_tick(game);
    assert(rd_u8(CONTEXT_STATE)==5);
    cockpit_key(game,'2');cockpit_stage(game,0xc10ae6);
    cockpit_key(game,'1');cockpit_stage(game,0xc10dae);
}

static void check_external_views(NativeFrontend *game,NativeFrontend *before,
    NativePresentation *p,NativeWidescreen *wide,uint8_t *composed) {
    /* Both full forward-panel redraws have replaced the completed location
     * prompts, including any pixels whose source colour happened to match. */
    for(unsigned page=0;page<2;++page) for(unsigned byte=40*180;byte<40*200;++byte)
        assert(!p->text_mask[page][byte]);
    unsigned checked=0,last=0;
    const unsigned width=1520,left=(width-320)/2;
    uint8_t glyphs[320*200];NativeTextCoverage text;
    for(unsigned tick=0;tick<360;++tick) {
        static const unsigned times[]={0,40,80,120,160,200,240,280,320};
        static const int keys[]={271,264,262,262,262,264,260,260,260};
        for(unsigned k=0;k<sizeof times/sizeof *times;++k) {
            if(tick==times[k]) native_frontend_event(game,keys[k],1);
            if(tick==times[k]+2) native_frontend_event(game,keys[k],0);
        }
        native_frontend_tick(game);
        if(last==p->captures) continue;last=p->captures;
        if(!rd_u8(ORIGIN_ENABLE) || !rd_u8(POST_INPUT_AUX)) continue;
        memcpy(before,game,sizeof *game);
        const NativeClockStats clock=native_clock_stats();
        const uint16_t retained=native_model_retained_result();
        const uint64_t time=p->current_us;
        const NativeFrontend *image=native_presentation_draw(p,game,time);assert(image!=game);
        native_extended_draw(wide,p,game,image,time,width);
        memcpy(composed,wide->indices,width*256);
        const NativeFrontend *hud=native_presentation_overlay(p,game,0,NATIVE_HUD_FIXED);
        memcpy(glyphs,hud->indices,sizeof glyphs);memcpy(&text,&p->hud_text,sizeof text);
        assert(native_presentation_canvas(p,game,time,wide)!=game);
        for(unsigned y=180;y<200;++y) for(unsigned x=0;x<320;++x) {
            const unsigned byte=y*40+x/8,bit=0x80u>>(x&7),at=(y+56)*width+left+x;
            if(!(text.cells[byte]&bit)) continue;
            const unsigned expected=text.ink[byte]&bit?glyphs[y*320+x]:wide->indices[at];
            if(composed[at]!=expected) {
                fprintf(stderr,"External transition tick=%u view=%u hud=%u x=%u y=%u got=%u expected=%u message_mask=%02x\n",
                    tick,game->storage.source[VIEW_MODE-0xc00000u],p->hud_source.storage.source[UPDATE_HUD_MODE-0xc00000u],
                    x,y,composed[at],expected,p->text_mask[game->displayed_page][byte]);
                assert(composed[at]==expected);
            }
        }
        assert(!memcmp(before,game,sizeof *game));
        const NativeClockStats after=native_clock_stats();assert(!memcmp(&clock,&after,sizeof clock));
        assert(retained==native_model_retained_result() && !amiga_runtime_memory_violations());++checked;
    }
    assert(checked>20);printf("External view transitions: %u frames, fixed glyph ink/padding preserved after Free Flight prompts\n",checked);
}

static void check_wide_cockpit(NativeFrontend *game,NativeFrontend *before,
    NativePresentation *p,NativeWidescreen *wide,int demo,int vertical) {
    static const unsigned ratios[][2]={{16,10},{16,9},{21,9},{43,18},{64,27},{32,10},{32,9},{4,1},{48,9},{5826,1079},{10,1}};
    unsigned views[12]={0},first_tick[12]={0},checked=0,asset_pixels=0,last=0;
    unsigned last_view=255,samples=0;
    uint8_t *composed=malloc(NATIVE_WIDE_MAX_WIDTH*256);assert(composed);
    unsigned px,py;assert(native_cockpit_pixel_aspect(&px,&py));
    if(demo) native_frontend_start_demo(game);else cockpit_start_flight(game);
    amiga_runtime_memory_lock(1);
    for(unsigned tick=0;tick<(demo?4500u:1100u);++tick) {
        if(!demo) {
            static const unsigned times[]={100,150,200,250,300,350,400,450,500};
            static const int keys[]={264,262,262,264,260,260,264,258,264};
            for(unsigned k=0;k<sizeof keys/sizeof *keys;++k) {
                if(tick==times[k]) native_frontend_event(game,keys[k],1);
                if(tick==times[k]+10) native_frontend_event(game,keys[k],0);
            }
        }
        native_frontend_tick(game);
        if(last==p->captures) continue;
        last=p->captures;
        const unsigned view=rd_u8(VIEW_MODE);
        if(view!=last_view) {last_view=view;samples=0;}
        const int shift=rd_s16(SPAN_ORIGIN_Y);
        const int hidden=shift==NATIVE_HUD_HIDDEN_ORIGIN;
        if(view>=12 || (view!=0 && view!=1 && view!=2 && view!=6 && view!=10 && view!=11) ||
           samples>=3 || (demo && (view!=1 || views[1]>=3)) || (!demo && tick<100) ||
           rd_s16(REDRAW_STATE_WORD) || rd_u8(CONTEXT_SELECT)) continue;
        memcpy(before,game,sizeof *game);
        if(!views[view]) first_tick[view]=game->ticks;
        const NativeClockStats clock=native_clock_stats();
        const uint16_t retained=native_model_retained_result();
        /* pix/inst5's first panel row is static artwork, before the original
         * instrument windows. It must continue through the centre boundary
         * when the recorded view moves it left or right. Read the ADF-loaded
         * planes directly, independently of the new HUD compositor. */
        uint8_t panel[320]={0};
        for(unsigned plane=0;plane<4;++plane) {
            const gaddr image=rd_u32(rd_u32(0xc30752u+4*plane));
            for(unsigned x=0;x<320;++x)
                if(rd_u8(image+x/8)&(0x80u>>(x&7))) panel[x]|=(uint8_t)(1u<<(3-plane));
        }
        for(unsigned i=0;i<sizeof ratios/sizeof *ratios;++i) {
            const uint64_t time=p->current_us+(p->current_us-p->previous_us)/2;
            const NativeFrontend *image=native_presentation_draw(p,game,time);
            assert(image!=game);
            uint8_t centre[320*256];memcpy(centre,image->indices,sizeof centre);
            const unsigned width=vertical?native_extended_width(ratios[i][0],ratios[i][1],px,py):
                native_widescreen_width(ratios[i][0],ratios[i][1]);
            if(vertical) native_extended_draw(wide,p,game,image,time,width);
            else native_widescreen_draw(wide,p,game,image,time,width);
            const int left=(int)(width-320)/2;
            const gaddr fuel_record=CONTROL_RECORDS+(gaddr)(int32_t)(int16_t)image_word(&p->hud_source,VIEW_RECORD);
            const unsigned fuel=image_long(&p->hud_source,fuel_record+0x72)>>8;
            for(int row=0;!hidden && row<22;++row) for(int col=0;col<4;++col) {
                const int x=left+shift+111+col;
                if(x<0 || x>=(int)width) continue;
                const unsigned expected=(int)(fuel>>10)-1-row>0?4:0;
                const unsigned got=wide->indices[(180-row+(vertical?56:0))*width+x];
                if(got!=expected) {
                    fprintf(stderr,"fuel cockpit tick=%u view=%u shift=%d fuel=%u row=%d col=%d got=%u expected=%u\n",
                        tick,view,shift,fuel,row,col,got,expected);
                    assert(got==expected);
                }
            }
            for(unsigned y=0;!vertical && y<256;++y)
                assert(!memcmp(centre+y*320,wide->indices+y*width+left,320));
            for(int x=0;shift && !hidden && x<320;++x) {
                const int dest=left+shift+x;
                if(dest<0 || dest>=(int)width || (!vertical && dest>=left && dest<left+320)) continue;
                if(vertical && (x<wide->panel.left[0] || x>=wide->panel.right[0])) continue;
                assert(wide->indices[(145+(vertical?NATIVE_VERTICAL_EXTRA:0))*width+dest]==panel[x]);
                ++asset_pixels;
            }
            if(!vertical && (!shift || shift>=800 || shift<=-800))
                for(unsigned y=180;y<256;++y) for(unsigned x=0;x<width;++x)
                    if((int)x<left || (int)x>=left+320) assert(!wide->indices[y*width+x]);
            if(vertical) {
                unsigned top=0,bottom=0;
                for(unsigned x=0;x<width;++x) {
                    top+=wide->indices[x]!=0;
                    bottom+=wide->indices[255*width+x]!=0;
                }
                assert(wide->world_passes==1 && wide->tiles==0 && top>width/2);
                if(view==6) assert(bottom>width/2);
                /* Colour 10 is also used by world geometry. Check the actual
                 * original HUD bit operations over the canonical world instead
                 * of treating every old colour-10 world pixel as a HUD cue. */
                memcpy(composed,wide->indices,width*256);
                assert(native_presentation_canvas(p,game,time,wide)!=game);
                if(hidden) for(unsigned y=0;y<256;++y) for(unsigned x=0;x<width;++x)
                    if((int)x<left || (int)x>=left+320)
                        assert(composed[y*width+x]==wide->indices[y*width+x]);
                for(unsigned y=0;y<200;++y) for(unsigned x=0;x<320;++x) {
                    const unsigned source=y*320+x,target=(y+56)*width+left+x;
                    const uint8_t a=wide->hud[0][source],b=wide->hud[1][source];
                    uint8_t expected=(wide->indices[target]&(a^b))^a;
                    assert(composed[(y+56)*width+left+x]==expected);
                }
            }
            ++checked;
            assert(!memcmp(before,game,sizeof *game));
            const NativeClockStats after=native_clock_stats();
            assert(!memcmp(&clock,&after,sizeof clock));
            assert(retained==native_model_retained_result());
            assert(!amiga_runtime_memory_violations());
        }
        ++views[view];
        ++samples;
    }
    if(!demo && vertical) check_external_views(game,before,p,wide,composed);
    amiga_runtime_memory_lock(0);
    free(composed);
    fprintf(stderr,"cockpit views 1/2/10/11=%u/%u/%u/%u checks=%u asset pixels=%u\n",
        views[1],views[2],views[10],views[11],checked,asset_pixels);
    fprintf(stderr,"first side cockpit PAL ticks=%u/%u/%u/%u\n",
        first_tick[1],first_tick[2],first_tick[10],first_tick[11]);
    assert(views[1] && asset_pixels>1000);
    assert(demo || (views[0] && views[2] && views[6] && views[10] && views[11]));
    printf("%s cockpit: %u %s view/aspect checks, %u original asset pixels; live state/clock/audio unchanged, zero heap violations\n",vertical?"Full-height":"Widescreen",checked,demo?"demo":"keypad",asset_pixels);
}

/* The original edge guard left pix/inst5's painted full tape visible when
 * x=112+pan reached 0 or 320. Test real ADF artwork with independently
 * selected fuel quantities, both Boolean backgrounds and complete images. */
static void check_fuel_pan(NativeFrontend *game,NativeFrontend *before,
    NativePresentation *p,NativeWidescreen *wide) {
    cockpit_start_flight(game);
    for(unsigned tick=0;tick<200;++tick) native_frontend_tick(game);
    assert(native_presentation_draw(p,game,p->current_us)!=game && p->hud_valid);
    memcpy(before,game,sizeof *game);
    const NativeClockStats clock=native_clock_stats();
    const uint16_t retained=native_model_retained_result();
    amiga_runtime_memory_lock(1);
    static const unsigned fuels[]={0,1024,2048,11510,22528,24000};
    unsigned errors=0,checks=0;
    for(unsigned f=0;f<sizeof fuels/sizeof *fuels;++f) {
        native_storage_bind(&p->hud_source.storage);
        const gaddr record=CONTROL_RECORDS+(gaddr)(int32_t)rd_s16(VIEW_RECORD);
        wr_u32(record+0x72,fuels[f]<<8);
        for(int origin=-8;origin<=14;++origin) {
            native_storage_bind(&p->hud_source.storage);
            wr_s16(SPAN_ORIGIN,(int16_t)origin);wr_s16(SPAN_ORIGIN_Y,(int16_t)(origin*16));
            for(unsigned basis=0;basis<4;++basis) {
                const NativeFrontend *image=native_presentation_overlay(p,game,basis&1?15:0,
                    basis<2?NATIVE_HUD_ORIGINAL:NATIVE_HUD_EXTENDED);
                for(int row=0;row<22;++row) for(int col=0;col<4;++col) {
                    const int x=111+origin*16+col;
                    if(x<0 || x>=320) continue;
                    const unsigned expected=(int)(fuels[f]>>10)-1-row>0?4:0;
                    const unsigned got=image->indices[(180-row)*320+x];
                    if(got!=expected) {
                        if(errors<12) fprintf(stderr,"fuel=%u pan=%d basis=%u row=%d col=%d got=%u expected=%u cache=%u\n",
                            fuels[f],origin,basis,row,col,got,expected,image_word(image,GAUGE_SOURCE));
                        ++errors;
                    }
                    ++checks;
                }
            }
            static const unsigned widths[]={500,1000};
            for(unsigned i=0;i<sizeof widths/sizeof *widths;++i) {
                const unsigned width=widths[i];
                native_extended_draw(wide,p,game,&p->work,p->current_us,width);
                for(int row=0;row<22;++row) for(int col=0;col<4;++col) {
                    const int x=(int)(width-320)/2+111+origin*16+col;
                    const unsigned expected=(int)(fuels[f]>>10)-1-row>0?4:0;
                    assert(wide->indices[(180-row+56)*width+x]==expected);
                    ++checks;
                }
            }
        }
    }
    native_storage_bind(&game->storage);
    assert(!memcmp(before,game,sizeof *game));
    const NativeClockStats after=native_clock_stats();
    assert(!memcmp(&clock,&after,sizeof clock));
    assert(retained==native_model_retained_result());
    assert(!amiga_runtime_memory_violations());
    amiga_runtime_memory_lock(0);
    fprintf(stderr,"fuel pan pixels: %u checks, %u errors\n",checks,errors);
    assert(!errors);
}

int main(int argc,char **argv) {
    assert(argc>=3 && argc<=8);
    const unsigned mode=argc>=4?(unsigned)atoi(argv[3]):1;
    int test_wide=0,test_demo=0,test_transitions=0,test_artifacts=0,test_cadence=0,test_cockpit=0,test_vertical=0,test_canvas=0,test_fuel=0;
    for(int i=4;i<argc;++i) {
        if(!strcmp(argv[i],"--fuel")) test_fuel=test_wide=1;
        else if(!strcmp(argv[i],"--wide")) test_wide=1;
        else if(!strcmp(argv[i],"--canvas")) test_canvas=test_wide=1;
        else if(!strcmp(argv[i],"--transitions")) test_transitions=1;
        else if(!strcmp(argv[i],"--artifacts")) test_artifacts=test_wide=1;
        else if(!strcmp(argv[i],"--cadence")) test_cadence=1;
        else if(!strcmp(argv[i],"--cockpit")) test_cockpit=test_wide=1;
        else if(!strcmp(argv[i],"--vertical")) test_vertical=test_cockpit=test_wide=1;
        else { assert(!strcmp(argv[i],"--demo"));test_demo=1; }
    }
    assert(mode==1 || (mode>=3 && mode<=8));
    NativeFrontend *game=calloc(1,sizeof *game),*before=calloc(1,sizeof *before);
    NativePresentation *p=calloc(1,sizeof *p);assert(game && before && p);
    native_presentation_init(p);
    NativeWidescreen *wide=test_wide?calloc(1,sizeof *wide):NULL;
    assert(!test_wide || wide);
    assert(native_widescreen_width(16,9)==456);
    assert(native_widescreen_width(32,9)==910);
    assert(!native_widescreen_width(0,9) && !native_widescreen_width(100,1));
    unsigned n=0,d=0;assert(native_widescreen_ratio("43:18",&n,&d) && n==43 && d==18);
    assert(!native_widescreen_ratio("16:0",&n,&d) && !native_widescreen_ratio("16:9x",&n,&d));
    char error[256];assert(native_frontend_open(game,argv[1],argv[2],error,sizeof error));
    if(wide) native_extended_prepare(wide);
    unsigned pixel_x=0,pixel_y=0;
    if(test_canvas) assert(native_cockpit_pixel_aspect(&pixel_x,&pixel_y));
    game->presentation=p;
    game->flight_cadence.enabled=test_cadence;
    native_clock_set_source(NULL,NULL);
    if(test_fuel) {
        check_fuel_pan(game,before,p,wide);
        native_frontend_close(game);free(wide);free(p);free(before);free(game);
        return 0;
    }
    if(test_cockpit && !test_artifacts) {
        check_wide_cockpit(game,before,p,wide,test_demo,test_vertical);
        native_frontend_close(game);free(wide);free(p);free(before);free(game);
        return 0;
    }
    if(test_artifacts) {
        check_wide_artifacts(game,before,p,wide,test_vertical);
        native_frontend_close(game);free(wide);free(p);free(before);free(game);
        return 0;
    }
    if(test_transitions) {
        check_transitions(game,before,p);
        native_frontend_close(game);free(wide);free(p);free(before);free(game);
        return 0;
    }
    assert(native_presentation_angle(28720,80,32768)==0);
    assert(native_presentation_angle(80,28720,32768)==0);
    assert(native_presentation_angle(100,500,0)==100);
    assert(native_presentation_angle(100,500,65536)==500);
    unsigned seen=0,changed=0,pose_changed=0,wide_seen=0,side_changed=0;
    unsigned camera_moving=0,camera_cuts=0,last_cut_capture=0;
    amiga_runtime_memory_lock(1);
    const unsigned limit=mode==1?9000:mode==3?18000:12000;
    for(unsigned tick=0;tick<limit;++tick) {
        static const unsigned startup[]={1800,3000,4100,5000,5400,6100};
        static const int keys[]={32,50,13,50,49,13};
        static const unsigned mission_ticks[]={1800,3000,4500,6500,8000,14500};
        const int mission_keys[]={32,54,282+(int)mode-3,13,13,49};
        const unsigned *times=mode==1?startup:mission_ticks;
        const int demo_keys[]={32,49};
        const int *input=test_demo?demo_keys:mode==1?keys:mission_keys;
        const unsigned count=test_demo?2:mode==1 || mode==3?6:5;
        for(unsigned i=0;i<count;++i) {
            if(tick==times[i]) native_frontend_event(game,input[i],1);
            if(tick==times[i]+2) native_frontend_event(game,input[i],0);
        }
        if(mode==1 && !test_demo) {
            if(tick==6250) native_frontend_event(game,'=',1);
            if(tick==8000) native_frontend_event(game,'=',0);
            if(tick==6450) native_frontend_event(game,'p',1);
            if(tick==6452) native_frontend_event(game,'p',0);
            if(tick==6550) native_frontend_event(game,'p',1);
            if(tick==6552) native_frontend_event(game,'p',0);
            if(tick==6700) native_frontend_event(game,'2',1);
            if(tick==6702) native_frontend_event(game,'2',0);
        }
        native_frontend_tick(game);
        if(p->captures<2 || tick<(test_demo?3100u:6200u) || tick%5) continue;
        memcpy(before,game,sizeof *game);
        const uint16_t retained=native_model_retained_result();
        const NativeClockStats clock=native_clock_stats();
        const uint64_t span=p->current_us-p->previous_us;
        const NativeFrontend *image=native_presentation_draw(p,game,p->current_us+span/4);
        if(image!=game) {
            ++seen;
            const gaddr record=CONTROL_RECORDS+(gaddr)(int32_t)rd_s16(VIEW_RECORD);
            const int cut=test_demo && !span;
            if(test_demo) {
                check_render_pose(image,record);
                if(rd_u8(CONTEXT_SELECT)) {
                    for(unsigned axis=0;axis<3;++axis)
                        camera_moving+=image_long(image,OBSERVER+12+4*axis)!=image_long(p->current,OBSERVER+12+4*axis);
                }
                if(cut) {
                    if(last_cut_capture!=p->captures) {++camera_cuts;last_cut_capture=p->captures;}
                    for(unsigned slot=0;slot<16;++slot) for(unsigned axis=0;axis<3;++axis)
                        assert(image_long(image,CONTROL_RECORDS+512*slot+20+4*axis)==
                            image_long(p->current,CONTROL_RECORDS+512*slot+20+4*axis));
                    for(unsigned axis=0;axis<3;++axis)
                        assert(image_long(image,OBSERVER+12+4*axis)==image_long(p->current,OBSERVER+12+4*axis));
                }
            }
            const int32_t x=rd_s32(CONTROL_RECORDS+20);
            const uint8_t *v=image->storage.source+CONTROL_RECORDS+20-0xc00000u;
            const uint32_t render_x=(uint32_t)v[0]<<24|(uint32_t)v[1]<<16|(uint32_t)v[2]<<8|v[3];
            pose_changed+=(uint32_t)x!=render_x;
            uint8_t pixels[320*256];memcpy(pixels,image->indices,sizeof pixels);
            if(test_wide && tick%50==0) {
                static const unsigned ratios[][2]={{16,10},{16,9},{21,9},{43,18},{64,27},{32,10},{32,9},{4,1},{48,9}};
                const unsigned *ratio=ratios[wide_seen%(sizeof ratios/sizeof *ratios)];
                const unsigned width=test_canvas?native_extended_width(ratio[0],ratio[1],pixel_x,pixel_y):
                    native_widescreen_width(ratio[0],ratio[1]);
                if(test_canvas) native_extended_draw(wide,p,game,image,p->current_us+span/4,width);
                else native_widescreen_draw(wide,p,game,image,p->current_us+span/4,width);
                const unsigned left=(width-320)/2;
                for(unsigned y=0;!test_canvas && y<256;++y)
                    assert(!memcmp(pixels+y*320,wide->indices+y*width+left,320));
                assert(test_canvas?(wide->tiles==0 && wide->world_passes==1):wide->tiles>=2);++wide_seen;
                for(unsigned y=1;y<(test_canvas?256u:100u);++y) for(unsigned x=1;x<left;++x)
                    side_changed+=wide->indices[y*width+x]!=wide->indices[y*width+x-1];
            }
            image=native_presentation_draw(p,game,p->current_us+3*span/4);
            changed+=memcmp(pixels,image->indices,sizeof pixels)!=0;
            if(test_demo) check_render_pose(image,record);
            if(cut) assert(!memcmp(pixels,image->indices,sizeof pixels));
        }
        assert(!memcmp(before,game,sizeof *game));
        assert(retained==native_model_retained_result());
        const NativeClockStats after=native_clock_stats();assert(!memcmp(&clock,&after,sizeof clock));
        assert(!amiga_runtime_memory_violations());
    }
    amiga_runtime_memory_lock(0);
    fprintf(stderr,"seen=%u changed=%u pose=%u captures=%u draws=%u stage=%06x screen=%u mode=%u cameras=%u cuts=%u\n",seen,changed,pose_changed,p->captures,p->draws,rd_u32(STAGE_CALLBACK),game->screen,rd_u8(MODE_SELECT),camera_moving,camera_cuts);
    assert(seen>20 && (mode!=1 || (changed>0 && pose_changed>0)));
    /* The disk demonstration selected with 1 advances into its mode-3 flight. */
    assert(rd_u8(MODE_SELECT)==(test_demo?3:mode));
    assert(!test_demo || (camera_moving>20 && camera_cuts>0));
    assert(!test_wide || (wide_seen>=8 && side_changed));
    printf("%u isolated renders; %u moving poses; %u distinct intermediate images; live state/clock/audio unchanged, zero heap violations\n",seen,pose_changed,changed);
    if(test_demo) printf("Demo: %u interpolated camera components, %u atomic camera cuts; packed model positions and observer companions consistent\n",camera_moving,camera_cuts);
    native_frontend_close(game);free(wide);free(p);free(before);free(game);
    return 0;
}
