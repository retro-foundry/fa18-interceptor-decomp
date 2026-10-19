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
#include "cockpit/hud_marks.h"
#include "cockpit/postflight_hud.h"
#include "cockpit/postflight_variants.h"
#include "cockpit/hud.h"
#include "render/presentation.h"
#include "render/extended.h"
#include "platform/runtime_memory.h"
#include "flight/records.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

static int word(const NativeFrontend *g,gaddr at) {
    const uint8_t *p=g->storage.source+at-0xc00000u;
    return (int16_t)((unsigned)p[0]*256+p[1]);
}
static void target(int x,int y) {GAME_REF(ScreenPair, TARGET_MARK)->u00.s00.x = (int16_t)x;GAME_REF(ScreenPair, TARGET_MARK)->u00.s00.y = (int16_t)y;}
/* Original C31612 compares the record offset with SELECTED_RECORD before
 * applying C45883 bit 0. Ordinary contacts must survive every STREAM_SKIP
 * phase even though C1CCBC normally throttles radar-relative vectors. */
typedef struct { int x,y,pair;unsigned colour,record; } RadarPoint;
typedef struct { RadarPoint points[16];unsigned count; } RadarPoints;
static void radar_point(const PostflightVariantWork *work,int marked,void *context) {
    RadarPoints *points=context;
    (void)marked;
    if(!work->submitted_point) return;
    const unsigned record=(work->record_word&0xff00u)<<1;
    for(unsigned i=0;i<points->count;++i) if(points->points[i].record==record) return;
    assert(points->count<16);
    points->points[points->count++]=(RadarPoint){work->submit_x,work->submit_y,
        work->submit_pair,native_game_image.page.c4.vars.u5954.current_colour,record};
}
static void radar_refresh(NativeFrontend *g,NativeFrontend *saved,NativePresentation *p,
    NativeWidescreen *wide,const NativeStorage *entry) {
    g->storage=*entry;native_storage_bind(&g->storage);
    native_presentation_init(p);g->presentation=p;
    g->simulation_us=100000;native_presentation_capture(p,g);
    g->simulation_us+=20000;native_presentation_capture(p,g);
    *saved=*g;
    const NativeClockStats clock=native_clock_stats();
    const uint16_t retained=native_model_retained_result();
    amiga_runtime_memory_lock(1);
    native_storage_bind(&p->current->storage);
    /* Give the stationary demo target two separated companions in this
     * isolated fixture; the real demo initially has only one scope contact. */
    const gaddr original=CONTROL_RECORDS+((uint16_t)native_game_image.page.c4.vars.selected_record);
    for(unsigned slot=14;slot<16;++slot) {
        const gaddr clone=CONTROL_RECORDS+slot*512;
        memcpy(native_storage_range(clone,512),native_storage_range(original,512),512);
        memcpy(native_storage_range(0xc22188u+slot*20,20),
            native_storage_range(0xc22188u+((uint16_t)native_game_image.page.c4.vars.selected_record)/512*20,20),20);
        native_record_pose_position(clone,rd_s32(original+20)+(slot==14?4:-6)*524288,
            rd_s32(original+24),rd_s32(original+28));
    }
    native_game_image.page.c4.vars.gauge_refresh = 0;native_game_image.page.c4.vars.u58DA.stream_skip = 0;wr_u8(0xc45883,0);
    assert(native_presentation_draw(p,g,p->current_us)!=g && p->hud_valid);
    native_presentation_overlay(p,g,0,NATIVE_HUD_EXTENDED);
    native_storage_bind(&p->work.storage);
    native_hud_present_redraw(0);wr_u8(0xc45883,0);
    RadarPoints points={0};
    const PostflightVariantHooks hooks={.after_submit=radar_point,.context=&points};
    const PostflightDispatchHooks dispatch={.tuple_hooks=&hooks,.fixed_hooks=&hooks};
    draw_postflight_renderer_dispatch_with_hooks(&dispatch);
    const unsigned selected=((uint16_t)native_game_image.page.c4.vars.selected_record);
    unsigned ordinary=0,selected_seen=0;
    for(unsigned i=0;i<points.count;++i) {
        RadarPoint point=points.points[i];
        printf("Radar reference record=%u at %d,%d pair=%d colour=%u selected=%u\n",
            point.record,point.x,point.y,point.pair,point.colour,point.record==selected);
        if(point.record==selected) ++selected_seen;else ++ordinary;
    }
    assert(ordinary && selected_seen);
    unsigned errors=0,checks=0,lit=0,dark=0;
    const unsigned selections[]={selected,14*512,0xffff};
    for(unsigned selection=0;selection<3;++selection) for(unsigned phase=0;phase<16;++phase) {
        int visible[2]={0};
        for(unsigned blink=0;blink<2;++blink) {
            native_storage_bind(&p->current->storage);
            native_game_image.page.c4.vars.selected_record = (uint16_t)selections[selection];
            native_game_image.page.c4.vars.u58DA.stream_skip = (uint16_t)phase;wr_u8(0xc45883,(uint8_t)blink);
            const NativeFrontend *reference=native_presentation_draw(p,g,p->current_us);
            assert(reference!=g);
            int centre_visible=0;
            for(unsigned i=0;i<points.count;++i) {
                const RadarPoint point=points.points[i];
                const unsigned got=reference->indices[point.y*320+point.x];
                if(point.record==selections[selection]) centre_visible=got==point.colour;
                else assert(got==point.colour);
            }
            native_extended_draw(wide,p,g,reference,p->current_us,500);
            for(unsigned i=0;i<points.count;++i) {
                const RadarPoint point=points.points[i];
                const unsigned got=wide->indices[(point.y+56)*500+90+point.x];
                if(point.record==selections[selection]) {
                    visible[blink]=got==point.colour;
                    assert(visible[blink]==centre_visible);
                    lit+=visible[blink];dark+=!visible[blink];
                } else if(got!=point.colour) {
                    if(errors<8) fprintf(stderr,"Radar phase=%u blink=%u record=%u got=%u expected=%u gate=%u\n",
                        phase,blink,point.record,got,point.colour,p->hud_source.storage.source[0xc45838-0xc00000]);
                    ++errors;
                }
                ++checks;
            }
            assert(!memcmp(saved,g,sizeof *g));
        }
        if(selection<2) assert(visible[0]!=visible[1]);
    }
    printf("Radar: %u contact checks, %u errors; selected lit=%u dark=%u\n",checks,errors,lit,dark);
    native_storage_bind(&g->storage);
    assert(!errors && lit && dark);
    const NativeClockStats after=native_clock_stats();
    assert(!memcmp(&clock,&after,sizeof clock));
    assert(retained==native_model_retained_result());
    assert(!amiga_runtime_memory_violations());
    amiga_runtime_memory_lock(0);
}
static void seeker_transition(NativeFrontend *g,NativeFrontend *saved,NativePresentation *p,
    const NativeStorage *entry,int sx,int sy,int ex,int ey,int cut,int interpolate) {
    g->storage=*entry;native_storage_bind(&g->storage);
    native_simulation_time_init(&g->simulation_time,60);
    native_presentation_init(p);p->interpolation_enabled=interpolate;g->presentation=p;
    GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.x = (int16_t)sx;GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.y = (int16_t)sy;
    g->simulation_us=100000;native_presentation_capture(p,g);
    native_simulation_time_step(&g->simulation_time);g->simulation_us+=20000;
    p->reset_pending=cut;native_presentation_capture(p,g);
    GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.x = (int16_t)ex;GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.y = (int16_t)ey;
    *saved=*g;
    for(unsigned fraction=0;fraction<=4;++fraction) {
        const int continuous=sx>0 && ex>0 && !cut && interpolate;
        const int x=continuous?sx+(ex-sx)*(int)fraction/4:ex;
        const int y=continuous?sy+(ey-sy)*(int)fraction/4:ey;
        const NativeFrontend *image=native_presentation_draw(p,g,p->current_us+5000*fraction);
        assert(image!=g && p->hud_valid);
        assert(word(image,SEEKER_MARK)==x && word(image,SEEKER_MARK+2)==y);
        for(unsigned basis=0;basis<2;++basis) {
            image=native_presentation_overlay(p,g,basis?15:0,NATIVE_HUD_ORIGINAL);
            assert(word(image,SEEKER_MARK)==x && word(image,SEEKER_MARK+2)==y);
            assert(!memcmp(saved,g,sizeof *g));
        }
        assert(native_hud_seeker_bind(NULL)==NULL);
    }
}
int main(int argc,char **argv) {
    setvbuf(stdout,NULL,_IONBF,0);
    assert(argc==3);
    NativeFrontend *g=calloc(1,sizeof *g),*saved=calloc(1,sizeof *saved);
    NativeStorage *entry=malloc(sizeof *entry);
    NativePresentation *p=calloc(1,sizeof *p);
    NativeWidescreen *wide=calloc(1,sizeof *wide);
    assert(g && saved && entry && p && wide);
    char error[256];assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_clock_set_source(NULL,NULL);g->flight_cadence.enabled=1;
    native_frontend_start_demo(g);
    /* Obtain an actual projected, selected missile target from the original
     * demo before applying controlled stationary tracking/range inputs. */
    for(unsigned tick=0;tick<6000;++tick) {
        native_frontend_tick(g);
        const gaddr r=CONTROL_RECORDS+(gaddr)(int32_t)native_game_image.page.c4.vars.view_record;
        if(!native_game_image.page.c4.vars.context_select && native_game_image.page.c4.vars.selected_record>=0 &&
           (GAME_REF(Shape_b4_w4A_b63, r)->b63&0xf0)>=0x20 && native_game_image.page.c4.vars.u593A.s593A.selection_marker_word>110 &&
           native_game_image.page.c4.vars.u593A.s593A.selection_marker_word<208 && native_game_image.page.c4.vars.u593A.s593A.selection_marker_02>60 &&
           native_game_image.page.c4.vars.u593A.s593A.selection_marker_02<120 && GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.x>0) break;
    }
    assert(g->ticks<6000 && native_game_image.page.c4.vars.u593A.s593A.selection_marker_word>0);
    printf("Real demo HUD: tick=%u kind=%u target=%d,%d seeker=%d,%d\n",g->ticks,
        rd_u8(GAME_ADDR(ControlRecord, CONTROL_RECORDS, u00.s00.u00.s00.f00b) + ((uint16_t)native_game_image.page.c4.vars.view_record) + 0x63)&0xf0,
        native_game_image.page.c4.vars.u593A.s593A.selection_marker_word,native_game_image.page.c4.vars.u593A.s593A.selection_marker_02,GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.x,GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.y);
    *entry=g->storage;
    const int tx=native_game_image.page.c4.vars.u593A.s593A.selection_marker_word,ty=native_game_image.page.c4.vars.u593A.s593A.selection_marker_02;
    unsigned cases=0;
    radar_refresh(g,saved,p,wide,entry);
    amiga_runtime_memory_lock(1);
    const unsigned rates[]={25,30,50,60};
    for(unsigned ri=0;ri<4;++ri) {
        g->storage=*entry;native_storage_bind(&g->storage);
        NativeSimulationTime t;native_simulation_time_init(&t,rates[ri]);
        NativeSimulationTime *previous=native_simulation_time_bind(&t);
        native_simulation_time_step(&t);
        native_simulation_delta(SEEKER_MARK,1);native_simulation_delta(SEEKER_MARK+2,-1);
        native_game_image.page.c4.vars.post_input_event = 0;GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.x = -1;GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.y = 208;
        target(159,91);draw_target_box();
        assert(GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.x==159 && GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.y==91);
        target(-1,0);draw_target_box();
        assert(GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.x==-1 && GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.y==159);
        target(159,91);draw_target_box();
        assert(GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.x==159 && GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.y==91);
        native_simulation_time_bind(previous);
    }
    for(unsigned fast=0;fast<2;++fast) for(unsigned direction=0;direction<2;++direction) {
        const int start=tx+(direction?40:-40);
        g->storage=*entry;native_storage_bind(&g->storage);
        native_game_image.page.c4.vars.post_input_event = 0;GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.x = (int16_t)start;GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.y = (int16_t)ty;
        native_game_image.page.c4.vars.u5B50.warning_causes = fast?0x4000:0;
        for(unsigned i=0;i<5;++i) {target(tx,ty);draw_target_box();}
        const int source=GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.x;
        for(unsigned ri=0;ri<3;++ri) {const unsigned rate=rates[ri];
            g->storage=*entry;native_storage_bind(&g->storage);
            NativeSimulationTime t;native_simulation_time_init(&t,rate);
            NativeSimulationTime *previous=native_simulation_time_bind(&t);
            native_game_image.page.c4.vars.post_input_event = 0;GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.x = (int16_t)start;GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.y = (int16_t)ty;
            native_game_image.page.c4.vars.u5B50.warning_causes = fast?0x4000:0;
            while(t.source_steps<5) {native_simulation_time_step(&t);target(tx,ty);draw_target_box();}
            const int fine=GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.x;
            printf("Seek %u Hz fast=%u direction=%u: source=%d fine=%d\n",rate,fast,direction,source,fine);
            assert(abs(fine-source)<=2);
            native_simulation_time_bind(previous);++cases;
        }
    }
    /* Known source-unit range ramp, delivered at the fine timestep. The
     * displayed closing speed must not shrink by the fine/source rate ratio. */
    for(unsigned ri=0;ri<3;++ri) {const unsigned rate=rates[ri];
        g->storage=*entry;native_storage_bind(&g->storage);
        NativeSimulationTime t;native_simulation_time_init(&t,rate);
        NativeSimulationTime *previous=native_simulation_time_bind(&t);
        const gaddr r=CONTROL_RECORDS+(gaddr)(int32_t)native_game_image.page.c4.vars.view_record;
        int range=0x2200;GAME_REF(Shape_b4_w4A_b63, r)->w4A = (int16_t)range;native_game_image.page.c4.vars.postflight_range_last = (int16_t)range;
        GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.x = (int16_t)tx;GAME_REF(ScreenPair, SEEKER_MARK)->u00.s00.y = (int16_t)ty;
        native_game_image.page.c4.vars.u593A.s593A.selection_marker_word = (int16_t)tx;native_game_image.page.c4.vars.u593A.s593A.selection_marker_02 = (int16_t)ty;
        native_game_image.page.c4.vars.post_input_event = 0;native_game_image.page.c4.vars.range_rate = 0;native_game_image.page.c4.vars.zoom_scale = 0x80;
        unsigned samples=0;
        while(t.source_steps<8) {
            native_simulation_time_step(&t);
            range+=native_simulation_delta(r+0x4a,-690);GAME_REF(Shape_b4_w4A_b63, r)->w4A = (int16_t)range;
            GAME_REF(Shape_b4_w4A_b63, r)->b4 = GAME_REF(Shape_b4_w4A_b63, r)->b4|1;draw_postflight_variant();
            if(t.source_due) {
                printf("Range %u Hz: source quantum=%u rate=%d\n",rate,t.source_steps,native_game_image.page.c4.vars.range_rate);
                const int expected=samples?-690:(int)((int64_t)t.steps*-690*t.numerator/t.denominator);
                assert(abs(native_game_image.page.c4.vars.range_rate-expected)<=2);++samples;
            }
            update_missile_cue();
            if(samples>=2) assert(native_game_image.page.c4.vars.shoot_cue==2);
        }
        assert(samples==8);native_simulation_time_bind(previous);
    }
    /* Actual fine-rate projected frames and their HUD overlays must agree on
     * seeker/cue state. Repeated Boolean basis draws must not touch live RAM
     * or consume live simulation carries. */
    seeker_transition(g,saved,p,entry,-1,208,159,91,0,1); /* first acquisition */
    seeker_transition(g,saved,p,entry,0,INT16_MIN,159,91,0,1);
    seeker_transition(g,saved,p,entry,208,92,-1,208,0,1); /* source loss sentinel */
    seeker_transition(g,saved,p,entry,208,92,159,91,0,1);
    seeker_transition(g,saved,p,entry,208,92,159,91,1,1); /* camera/history cut */
    seeker_transition(g,saved,p,entry,208,92,159,91,0,0);
    puts("Six acquisition/loss/motion/cut/unblended transitions: 30 poses and 60 isolated overlays passed");
    g->storage=*entry;native_storage_bind(&g->storage);
    native_simulation_time_init(&g->simulation_time,60);g->simulation_draw=1;
    native_presentation_init(p);g->presentation=p;
    unsigned phase=0,images=0,projected_boxes=0;
    for(unsigned i=0;i<180;++i) {
        const int old_sx=word(g,SEEKER_MARK),old_sy=word(g,SEEKER_MARK+2);
        const unsigned captures=p->captures;
        phase+=50;const int pal=phase>=60;if(pal) phase-=60;
        native_frontend_step(g,pal,(uint64_t)(i+1)*1000000/60);
        *saved=*g;
        const uint64_t time=p->current_us+(p->current_us-p->previous_us)/2;
        const NativeFrontend *image=native_presentation_draw(p,g,time);
        if(image==g || !p->hud_valid) continue;
        const int sx=word(image,SEEKER_MARK),sy=word(image,SEEKER_MARK+2),cue=image->storage.source[SHOOT_CUE-0xc00000u];
        const int box_x=word(image,SELECTION_MARKER),box_y=word(image,SELECTION_MARKER+2);
        if(p->captures!=captures && p->current_us>p->previous_us && old_sx>0 && word(g,SEEKER_MARK)>0) {
            assert(sx==old_sx+(word(g,SEEKER_MARK)-old_sx)/2);
            assert(sy==old_sy+(word(g,SEEKER_MARK+2)-old_sy)/2);
        }
        for(unsigned pass=0;pass<2;++pass) {
            const NativeFrontend *overlay=native_presentation_overlay(p,g,pass?15:0,NATIVE_HUD_ORIGINAL);
            assert(word(overlay,SEEKER_MARK)==sx && word(overlay,SEEKER_MARK+2)==sy);
            assert(overlay->storage.source[SHOOT_CUE-0xc00000u]==cue);
            assert(!memcmp(saved,g,sizeof *g));++images;
        }
        if(i%10==0 && !saved->storage.source[CONTEXT_SELECT-0xc00000u] &&
           !(saved->storage.source[ORIGIN_ENABLE-0xc00000u] && !saved->storage.source[UPDATE_HUD_MODE-0xc00000u])) {
            wide->width=658;
            const NativeFrontend *world=native_presentation_canvas(p,g,time,wide);
            printf("Projected box step=%u centre=%d,%d world=%d,%d\n",i,box_x,box_y,
                word(world,TARGET_MARK),word(world,TARGET_MARK+2));
            assert(word(world,TARGET_MARK)==box_x && word(world,TARGET_MARK+2)==box_y);
            ++projected_boxes;
            assert(!memcmp(saved,g,sizeof *g));
        }
        const NativeFrontend *endpoint=native_presentation_draw(p,g,p->current_us+(p->current_us-p->previous_us));
        if(endpoint!=g) {
            if(word(endpoint,SEEKER_MARK)!=word(g,SEEKER_MARK) || word(endpoint,SEEKER_MARK+2)!=word(g,SEEKER_MARK+2))
                printf("Endpoint seeker step=%u live=%d,%d image=%d,%d\n",i,word(g,SEEKER_MARK),word(g,SEEKER_MARK+2),word(endpoint,SEEKER_MARK),word(endpoint,SEEKER_MARK+2));
            assert(word(endpoint,SEEKER_MARK)==word(g,SEEKER_MARK));
            assert(word(endpoint,SEEKER_MARK+2)==word(g,SEEKER_MARK+2));
            assert(!memcmp(saved,g,sizeof *g));
        }
        if(p->captures!=captures && p->current_us>p->previous_us && old_sx>0 && word(g,SEEKER_MARK)>0) {
            const NativeFrontend *left=native_presentation_draw(p,g,p->current_us);
            if(word(left,SEEKER_MARK)!=old_sx || word(left,SEEKER_MARK+2)!=old_sy)
                printf("Interval start step=%u previous=%d,%d image=%d,%d\n",i,old_sx,old_sy,word(left,SEEKER_MARK),word(left,SEEKER_MARK+2));
            assert(word(left,SEEKER_MARK)==old_sx && word(left,SEEKER_MARK+2)==old_sy);
        }
    }
    assert(images>200 && projected_boxes>=10 && !amiga_runtime_memory_violations());
    amiga_runtime_memory_lock(0);
    printf("%u source/fine seeker cases, 24 range samples, %u isolated overlay and %u projected box comparisons pass\n",cases,images,projected_boxes);
    native_frontend_close(g);free(wide);free(p);free(entry);free(saved);free(g);return 0;
}
