/* Full disk recording through the live indexed renderer and independent
 * Amiga service/flight clocks. C2377E launches; C22C80 owns collisions;
 * the demo pose track never writes damage, lifetime or mission outcomes. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/globals.h"
#include "game/clock.h"
#include "cockpit/text.h"
#include "cockpit/hud_bars.h"
#include "cockpit/hud_marks.h"
#include "cockpit/hud_readouts.h"
#include "cockpit/view_marks.h"
#include "flight/simulation_time.h"
#include "flight/demo_corrections.h"
#include "platform/file_io.h"
#include "platform/runtime_memory.h"
#include "render/chunky.h"
#include "render/render_polygon.h"
#include "render/widescreen.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"

static uint32_t now_us;
#ifdef FA18_AMIGA
static NativeTimeSample clock_read(void *context) {
    (void)context;return (NativeTimeSample){now_us/1000000u,now_us%1000000u};
}
#else
static uint64_t clock_read(void *context) {(void)context;return now_us;}
#endif
static uint8_t component_pattern(unsigned page,unsigned component,unsigned offset) {
    return (uint8_t)(offset*37u+page*53u+component*17u);
}
/* Both the initial fused draw and its retained repeat must preserve the
 * source and indexed owners for signed, whole-word cockpit pans. */
enum { MARK_BANK_BYTES=0x80000u,MARK_STATE_BYTES=2*MARK_BANK_BYTES+2*NATIVE_CHUNKY_BYTES };
static void mark_state_save(uint8_t *state,const NativeFrontend *g,const NativeChunky *o) {
    memcpy(state,g->storage.buffers,MARK_BANK_BYTES);
    memcpy(state+MARK_BANK_BYTES,g->storage.source,MARK_BANK_BYTES);
    memcpy(state+2*MARK_BANK_BYTES,o->pages[0],NATIVE_CHUNKY_BYTES);
    memcpy(state+2*MARK_BANK_BYTES+NATIVE_CHUNKY_BYTES,o->materials[0],NATIVE_CHUNKY_BYTES);
}
static void mark_state_restore(const uint8_t *state,NativeFrontend *g,NativeChunky *o) {
    memcpy(g->storage.buffers,state,MARK_BANK_BYTES);
    memcpy(g->storage.source,state+MARK_BANK_BYTES,MARK_BANK_BYTES);
    memcpy(o->pages[0],state+2*MARK_BANK_BYTES,NATIVE_CHUNKY_BYTES);
    memcpy(o->materials[0],state+2*MARK_BANK_BYTES+NATIVE_CHUNKY_BYTES,NATIVE_CHUNKY_BYTES);
}
static void mark_state_equal(const uint8_t *state,const NativeFrontend *g,const NativeChunky *o) {
    assert(!memcmp(state,g->storage.buffers,MARK_BANK_BYTES));
    assert(!memcmp(state+MARK_BANK_BYTES,g->storage.source,MARK_BANK_BYTES));
    assert(!memcmp(state+2*MARK_BANK_BYTES,o->pages[0],NATIVE_CHUNKY_BYTES));
    assert(!memcmp(state+2*MARK_BANK_BYTES+NATIVE_CHUNKY_BYTES,o->materials[0],NATIVE_CHUNKY_BYTES));
}
#if defined(FA18_AMIGA_RTG060)
static void check_inside_segments(NativeFrontend *g,NativeChunky *o) {
    uint8_t *before=malloc(MARK_STATE_BYTES),*reference=malloc(MARK_STATE_BYTES);
    assert(before && reference);
    NativeWidescreen *w=o->canvas,*previous=native_canvas_bind(w);
    const int was_live=o->live,was_presented=o->presented,was_suppressed=w->raster_suppressed;
    w->width=320;w->raster_height=145;w->atmosphere.active=0;
    w->target_indices=o->pages[0];w->target_materials=o->materials[0];
    o->presented=1;native_game_image.draw_page=0;
    native_game_image.page_plane_table=(const PlaneTable *)native_game_image.plane_table[0];
    native_game_image.line_last_row=144;
    uint32_t random=0xd2af75c1u;
    for(unsigned trial=0;trial<128;++trial) {
        Point3 points[2];
        for(unsigned i=0;i<2;++i) {
            random=random*1664525u+1013904223u;
            const int z=1+(int)((random>>16)&0x3fffu);
            random=random*1664525u+1013904223u;
            const int x=(int)(random%(2u*(unsigned)z-1u))-z+1;
            random=random*1664525u+1013904223u;
            const int y=(int)(random%(2u*(unsigned)z-1u))-z+1;
            points[i]=(Point3){(int16_t)x,(int16_t)y,(int16_t)z};
        }
        if(!(trial&7u))points[1]=points[0];
        memcpy(&native_game_image.segment_points,points,sizeof points);
        native_game_image.current_colour=(uint16_t)(trial&15u);
        native_game_image.line_style=trial&4u?0x000fffffu:0x000a0007u;
        w->raster_suppressed=trial&1u;
        mark_state_save(before,g,o);
        o->live=0;
        extern void native_segment_result_words(uint32_t words[7]);
        uint32_t expected[7],actual[7];
        native_segment_result_words(expected);
        mark_state_save(reference,g,o);
        mark_state_restore(before,g,o);
        o->live=1;
        native_segment_result_words(actual);
        if(memcmp(actual,expected,sizeof actual)) {
            printf("Segment trial %u points %d,%d,%d %d,%d,%d suppressed %d\n",trial,
                points[0].x,points[0].y,points[0].z,points[1].x,points[1].y,points[1].z,w->raster_suppressed);
            printf("Expected:");
            for(unsigned i=0;i<7;++i)printf(" %ld",(long)(int32_t)expected[i]);
            printf("\nActual:");
            for(unsigned i=0;i<7;++i)printf(" %ld",(long)(int32_t)actual[i]);
            puts("");assert(0);
        }
        mark_state_equal(reference,g,o);
    }
    native_canvas_bind(previous);o->live=was_live;o->presented=was_presented;
    w->raster_suppressed=was_suppressed;
    free(reference);free(before);
    puts("Interior segments: 128 complete source, output and line-return comparisons passed");
}
#endif
static void check_panned_mark(NativeFrontend *g,NativeChunky *o) {
    uint8_t *before=malloc(MARK_STATE_BYTES),*reference=malloc(MARK_STATE_BYTES);
    assert(before && reference);
    const int pans[]={-12,-7,-1,0,6};
    const int16_t triangle[]={32,32,224,64,64,224};
    unsigned cases=0;
    native_game_image.draw_page=0;
    native_game_image.page_plane_table=(const PlaneTable *)native_game_image.plane_table[0];
    native_game_image.context_select=0;
    native_game_image.redraw_state_word=native_game_image.redraw_state_long=0;
    native_game_image.redraw_first=native_game_image.redraw_keep_state=0;
    native_game_image.line_last_row=144;
    native_game_image.render_buffers_b[4]=g->storage.buffers+0x20000u;
    native_chunky_begin_hud(o);
    assert(o->hud_plane_table==native_game_image.page_plane_table);
    for(unsigned p=0;p<sizeof pans/sizeof pans[0];++p)for(unsigned shape=0;shape<2;++shape) {
        native_game_image.span_origin=(uint16_t)pans[p];
        native_game_image.span_origin_y=(int16_t)(16*pans[p]);
        native_game_image.display_secondary_record=shape?3:0;
        memcpy(native_game_image.display_secondary_record_02,triangle,sizeof triangle);
        memset(native_game_image.render_buffers_b[4],0,8000);
        for(unsigned at=0;at<NATIVE_CHUNKY_BYTES;++at) {
            o->materials[0][at]=(uint8_t)(at*3u&15u);
            o->pages[0][at]=(uint8_t)((at*7u+1u)&15u);
        }
        o->mark[0].valid=0;
        mark_state_save(before,g,o);
        o->presented=0;draw_panel_mark();
        mark_state_save(reference,g,o);
        mark_state_restore(before,g,o);
        o->presented=1;draw_panel_mark();
        mark_state_equal(reference,g,o);
        assert(o->mark[0].valid);
        mark_state_save(before,g,o);
        o->presented=0;draw_panel_mark();
        mark_state_save(reference,g,o);
        mark_state_restore(before,g,o);
        const unsigned reuses=o->mark_reuses;
        o->presented=1;draw_panel_mark();
        mark_state_equal(reference,g,o);
        assert(o->mark_reuses==reuses+1);
        ++cases;
    }
    native_chunky_end_hud(o);
    free(reference);free(before);
    printf("Retained cockpit mark: %u signed-pan empty and filled cases passed\n",cases);
}
#if defined(FA18_AMIGA_RTG060)
static void check_semantic_polygon(NativeFrontend *g,NativeChunky *o) {
    uint8_t *before=malloc(MARK_STATE_BYTES),*reference=malloc(MARK_STATE_BYTES);
    assert(before && reference && o->disjoint_components && o->live);
    native_game_image.draw_page=0;
    native_game_image.page_plane_table=(const PlaneTable *)native_game_image.plane_table[0];
    native_game_image.render_buffers_b[4]=g->storage.buffers+0x20000u;
    native_game_image.redraw_state_word=native_game_image.redraw_state_long=0;
    uint32_t random=0x6f42a9b7u;
    ++o->semantic_only;
    o->presented=1;
    for(unsigned trial=0;trial<48;++trial) {
        const unsigned count=3+trial%10;
        native_game_image.poly_vertex_words[0]=(uint16_t)count;
        native_game_image.line_last_row=(uint16_t)(20+(trial*29u)%160u);
        native_game_image.current_colour=(uint16_t)(trial&15u);
        native_game_image.line_style=((trial&15u)<<16)|((trial&1u)?0xffffu:trial&15u);
        native_game_image.poly_complement=((trial&15u)<<16)|(trial%3u==0);
        native_game_image.keep_line_style=trial&1u;
        for(unsigned i=0;i<count;++i) {
            random=random*1664525u+1013904223u;
            unsigned x=(random>>16)%320u;
            random=random*1664525u+1013904223u;
            unsigned y=(random>>16)%180u;
            switch(trial&7u) {
            case 0:x=32;y=20;break;
            case 1:x=160;break;
            case 2:y=20;break;
            case 3:x=8+(i&1u);y=10+i%3u;break;
            case 4:y=179;break;
            default:break;
            }
            native_game_image.poly_vertex_words[1+2*i]=(uint16_t)x;
            native_game_image.poly_vertex_words[2+2*i]=(uint16_t)y;
        }
        mark_state_save(before,g,o);
        draw_polygon();
        mark_state_save(reference,g,o);
        mark_state_restore(before,g,o);
        native_draw_clipped_polygon();
        mark_state_equal(reference,g,o);
    }
    --o->semantic_only;
    free(reference);free(before);
    puts("Canonical clipped polygon: 48 complete source-state and page comparisons passed");
}
static void check_target_box(NativeFrontend *g,NativeChunky *o) {
    uint8_t *before=malloc(MARK_STATE_BYTES),*reference=malloc(MARK_STATE_BYTES);
    NativeSimulationTime *before_time=malloc(sizeof *before_time),*reference_time=malloc(sizeof *reference_time);
    assert(before && reference && before_time && reference_time);
    NativeSimulationTime *previous=native_simulation_time_bind(&g->simulation_time);
    const int pans[]={-7,0,6};
    unsigned cases=0;
    native_game_image.draw_page=0;
    native_game_image.page_plane_table=(const PlaneTable *)native_game_image.plane_table[0];
    native_game_image.context_select=0;
    native_game_image.redraw_state_word=native_game_image.redraw_state_long=0;
    native_game_image.line_last_row=144;
    native_game_image.view_record=0;
    native_game_image.control[0].weapon_state=0x10;
    o->fresh_material_page=1;o->fresh_material_bytes=145u*320u;
    native_chunky_begin_hud(o);
    for(unsigned p=0;p<sizeof pans/sizeof pans[0];++p)for(unsigned mode=0;mode<4;++mode) {
        native_simulation_time_init(&g->simulation_time,60);
        native_simulation_time_step(&g->simulation_time);
        native_game_image.span_origin=(uint16_t)pans[p];
        native_game_image.span_origin_y=(int16_t)(16*pans[p]);
        native_game_image.line_style=0x000fffffu;
        native_game_image.target_mark.x=mode&1u?85:159;native_game_image.target_mark.y=90;
        native_game_image.seeker_mark.x=104;native_game_image.seeker_mark.y=75;
        native_game_image.control[0].pitch_rate=mode&2u?1:0;
        native_game_image.control[0].position[0]=16;
        native_game_image.warning_causes=mode&2u?0x4000u:0;
        native_game_image.post_input_event=0;
        for(unsigned at=0;at<NATIVE_CHUNKY_BYTES;++at) {
            o->materials[0][at]=(uint8_t)(at*3u&15u);
            o->pages[0][at]=(uint8_t)((at*7u+1u)&15u);
        }
        mark_state_save(before,g,o);memcpy(before_time,&g->simulation_time,sizeof *before_time);
        o->presented=0;draw_target_box();
        mark_state_save(reference,g,o);memcpy(reference_time,&g->simulation_time,sizeof *reference_time);
        mark_state_restore(before,g,o);memcpy(&g->simulation_time,before_time,sizeof *before_time);
        o->presented=1;draw_target_box();
        mark_state_equal(reference,g,o);
        assert(!memcmp(reference_time,&g->simulation_time,sizeof *reference_time));
        ++cases;
    }
    native_chunky_end_hud(o);native_simulation_time_bind(previous);
    free(reference_time);free(before_time);free(reference);free(before);
    printf("Target square: %u clipped and fresh signed-pan cases with 60 Hz seeker state passed\n",cases);
}
#endif
#if defined(FA18_AMIGA_RTG060)
static void check_threat_lights(NativeFrontend *g,NativeChunky *o) {
    uint8_t *before=malloc(MARK_STATE_BYTES),*reference=malloc(MARK_STATE_BYTES);
    assert(before && reference);
    const int pans[]={-12,-7,-1,0,1};
    unsigned cases=0;
    native_game_image.draw_page=0;
    native_game_image.page_plane_table=(const PlaneTable *)native_game_image.plane_table[0];
    native_game_image.context_select=0;native_game_image.redraw_state_word=0;
    native_game_image.view_record=0;
    native_chunky_begin_hud(o);
    for(unsigned p=0;p<sizeof pans/sizeof pans[0];++p)for(unsigned mode=0;mode<4;++mode) {
        native_game_image.span_origin=(uint16_t)pans[p];
        native_game_image.span_origin_y=(int16_t)(16*pans[p]);
        native_game_image.threat_events=(uint8_t)(mode*0x12u);
        native_game_image.control[0].status=(uint8_t)(mode&1u?4:0);
        native_game_image.stream_skip=(uint8_t)(mode&2u?2:0);
        for(unsigned at=0;at<NATIVE_CHUNKY_BYTES;++at) {
            o->materials[0][at]=(uint8_t)(at*3u);
            o->pages[0][at]=(uint8_t)(at*7u+1u);
        }
        mark_state_save(before,g,o);
        o->presented=0;draw_threat_lights();
        mark_state_save(reference,g,o);mark_state_restore(before,g,o);
        o->presented=1;draw_threat_lights();
        mark_state_equal(reference,g,o);
        mark_state_save(reference,g,o);draw_threat_lights();
        mark_state_equal(reference,g,o);
        ++cases;
    }
    native_chunky_end_hud(o);free(reference);free(before);
    printf("Threat lights: %u panned dirty and retained panel cases passed\n",cases);
}
#endif
#if defined(FA18_AMIGA_RTG060)
static void check_fresh_text_run(NativeFrontend *g,NativeChunky *o) {
    uint8_t *before=malloc(MARK_STATE_BYTES),*reference=malloc(MARK_STATE_BYTES);
    assert(before && reference);
    const GameWord layout[]={0,0,0,0x4000,0,0x80f0,0,(GameWord)0xc000,2,0,2,0x4000};
    const uint8_t chars[]="123 56";
    const int pans[]={-7,-1,0,6};
    unsigned cases=0;
    native_game_image.draw_page=0;
    native_game_image.page_plane_table=(const PlaneTable *)native_game_image.plane_table[0];
    native_game_image.context_select=0;native_game_image.redraw_state_long=0;
    native_game_image.current_colour=13;
    o->fresh_material_page=1;o->fresh_material_bytes=145u*320u;
    native_chunky_begin_hud(o);
    for(unsigned p=0;p<sizeof pans/sizeof pans[0];++p)for(unsigned mode=0;mode<3;++mode) {
        native_game_image.span_origin=(uint16_t)pans[p];
        const uint32_t rows=60u*40u+(mode==1?1u:0u);
        const int16_t origin=mode==2?1:20;
        for(unsigned at=0;at<NATIVE_CHUNKY_BYTES;++at) {
            o->materials[0][at]=(uint8_t)(at*3u&15u);
            o->pages[0][at]=(uint8_t)((at*7u+1u)&15u);
        }
        mark_state_save(before,g,o);
        Text line={.count=6,.chars=chars,.layout=layout,.rows=rows,.x_origin=origin};
        o->presented=0;draw_text_in_view(&line);
        mark_state_save(reference,g,o);mark_state_restore(before,g,o);
        line=(Text){.count=6,.chars=chars,.layout=layout,.rows=rows,.x_origin=origin};
        o->presented=1;draw_text_in_view(&line);
        mark_state_equal(reference,g,o);
        ++cases;
    }
    /* Repeated numeric runs reuse the same positions, then change an
     * individual source glyph, the layout, colour and clipping policy. */
    GameWord numbers[]={0,0,0,0x4000,0,(GameWord)0x8000};
    uint8_t digits[]="125";
    uint8_t *glyph=(uint8_t *)native_game_image.small_glyphs+
        (int32_t)native_game_image.small_glyphs['2'-0x20];
    const uint8_t saved=*glyph;
    native_game_image.span_origin=0;
    for(unsigned trial=0;trial<14;++trial) {
        if(trial==3)*glyph^=0x80;
        if(trial==5)*glyph=saved;
        if(trial==6)numbers[3]=0x5000;
        if(trial==8)digits[1]=' ';
        if(trial==10)native_game_image.current_colour=10;
        if(trial==12)native_game_image.span_origin=(uint16_t)-2;
        for(unsigned at=0;at<NATIVE_CHUNKY_BYTES;++at) {
            o->materials[0][at]=(uint8_t)(at*11u&15u);
            o->pages[0][at]=(uint8_t)((at*7u+trial)&15u);
        }
        mark_state_save(before,g,o);
        Text line={.count=3,.chars=digits,.layout=numbers,.rows=60u*40u,.x_origin=20};
        o->presented=0;draw_text_in_view(&line);
        mark_state_save(reference,g,o);mark_state_restore(before,g,o);
        line=(Text){.count=3,.chars=digits,.layout=numbers,.rows=60u*40u,.x_origin=20};
        o->presented=1;draw_text_in_view(&line);
        mark_state_equal(reference,g,o);
        ++cases;
    }
    *glyph=saved;
    native_chunky_end_hud(o);free(reference);free(before);
    printf("Fresh text runs: %u panned, clipped, numeric reuse and odd-window cases passed\n",cases);
}
#endif
#if defined(FA18_AMIGA_RTG060)
static void check_range_point(NativeFrontend *g,NativeChunky *o) {
    uint8_t source[92];
    memcpy(source,native_game_image.range_point-2,sizeof source);
    unsigned quarter=0;
    while(quarter<45 && (int8_t)source[2*quarter+3]>=0)++quarter;
    assert(quarter && quarter<45);
    const int16_t steps[]={0,1,(int16_t)(quarter-1),(int16_t)quarter,(int16_t)(quarter+1),
        (int16_t)(2*quarter-1),(int16_t)(2*quarter),(int16_t)(3*quarter-1),
        (int16_t)(3*quarter),(int16_t)(4*quarter-1),(int16_t)(4*quarter)};
    uint8_t *before=malloc(MARK_STATE_BYTES),*reference=malloc(MARK_STATE_BYTES);
    assert(before && reference);
    native_game_image.draw_page=0;
    native_game_image.page_plane_table=(const PlaneTable *)native_game_image.plane_table[0];
    native_game_image.context_select=0;native_game_image.line_last_row=144;
    native_game_image.span_origin=0;native_game_image.span_origin_y=0;
    native_game_image.line_style=0x000fffffu;native_game_image.current_colour=13;
    o->fresh_material_page=1;o->fresh_material_bytes=145u*320u;o->presented=1;
    native_chunky_begin_hud(o);
    for(unsigned i=0;i<sizeof steps/sizeof steps[0];++i) {
        for(unsigned at=0;at<NATIVE_CHUNKY_BYTES;++at) {
            o->materials[0][at]=(uint8_t)(at*3u&15u);
            o->pages[0][at]=(uint8_t)((at*7u+1u)&15u);
        }
        mark_state_save(before,g,o);
        plot_ring_point(159,89,steps[i],source+2);
        mark_state_save(reference,g,o);mark_state_restore(before,g,o);
        plot_ring_point(159,89,steps[i],native_game_image.range_point);
        mark_state_equal(reference,g,o);
    }
    native_chunky_end_hud(o);free(reference);free(before);
    puts("Range point: original quadrant boundaries and terminator match");
}
#endif
static void indexed_check(const char *adf,const char *saves) {
    NativeFrontend *g=calloc(1,sizeof *g);NativeChunky *o=calloc(1,sizeof *o);
    NativeWidescreen *w=calloc(1,sizeof *w);uint8_t *expected=malloc(NATIVE_CHUNKY_BYTES);
    char error[256];assert(g && o && w && expected);
    assert(native_frontend_open(g,adf,saves,error,sizeof error));
    native_chunky_attach(g,o,w,g);native_storage_bind(&g->storage);
    native_chunky_clear();
    /* Exercise every address, including both sides of each lookup block
     * boundary, against an independent indexed-colour oracle. */
    for(unsigned p=0;p<2;++p)for(unsigned c=0;c<4;++c) {
        uint8_t *base=g->storage.buffers+o->components[p][c];
        for(unsigned offset=0;offset<8000;++offset) {
            uint32_t actual;
            const uint8_t value=component_pattern(p,c,offset);
            assert(native_chunky_span(base+offset,255,value,1));
            assert(native_chunky_read(base+offset,1,&actual) && actual==value);
        }
    }
    for(unsigned p=0;p<2;++p)for(unsigned offset=0;offset<8000;++offset)
        for(unsigned x=0;x<8;++x) {
            unsigned value=0;
            for(unsigned c=0;c<4;++c)
                if(component_pattern(p,c,offset)&(0x80u>>x))value|=8u>>c;
            assert(o->pages[p][8*offset+x]==value && o->materials[p][8*offset+x]==value);
        }
    uint8_t *planes[4];
    for(unsigned c=0;c<4;++c)planes[c]=g->storage.buffers+o->components[0][c];
    /* Every nonempty source word, including disjoint multi-pixel masks. */
    uint8_t *words[4];for(unsigned c=0;c<4;++c)words[c]=planes[c]+254;
    for(unsigned mask=1;mask<=65535u;++mask) {
        for(unsigned row=0;row<2;++row) {
            memset(o->materials[0]+(254+40*row)*8,0,16);
            memset(o->pages[0]+(254+40*row)*8,0,16);
        }
        assert(native_chunky_points(words,(uint16_t)mask,2,15,13,0));
        for(unsigned row=0;row<2;++row)for(unsigned x=0;x<16;++x) {
            const unsigned value=(mask&(0x8000u>>x))?13:0;
            const unsigned at=(254+40*row)*8+x;
            assert(o->materials[0][at]==value && o->pages[0][at]==value);
        }
    }
    memset(expected,0,NATIVE_CHUNKY_BYTES);native_chunky_clear();
    /* Compare the bounded pointer walk with the original signed-error,
     * integer-address recurrence, including deliberately unusual setups. */
    unsigned checked=0;
    for(unsigned fresh=0;fresh<2;++fresh) {
        uint32_t random=123+fresh;
        if(fresh) {
            memset(expected,0,NATIVE_CHUNKY_BYTES);native_chunky_clear();
            native_game_image.page_plane_table=(const PlaneTable *)native_game_image.plane_table[0];
            native_game_image.draw_page=0;o->presented=1;w->raster_suppressed=0;
            o->fresh_material_page=1;o->fresh_material_bytes=145u*320u;
            native_chunky_begin_hud(o);
            assert(o->hud_plane_table==native_game_image.page_plane_table);
        }
        for(unsigned trial=0;trial<512;++trial) {
            int16_t xy[4];
            for(unsigned i=0;i<4;++i) {
                random=random*1664525u+1013904223u;
                xy[i]=(int16_t)((random>>16)%(i&1u?(fresh?144u:180u):320u));
            }
            LineSetup line={0};
            if(!setup_line(xy[0],xy[1],xy[2],xy[3],179,1,0,&line))continue;
            if(trial&8u) {
                line.size=(uint16_t)((400u<<6)|2u);
                line.error=(int16_t)random;line.step_minor=(int16_t)(random>>16);
            }
            unsigned dots=line.size>>6;if(!dots)dots=1024;
            const int direction=(line.con1&(line.x_major?4u:8u))?-1:1;
            int at=(int)((uint32_t)line.offset&~1u)*8+(line.x&15);
            const int start=at;
            int16_t term=line.error;int negative=(line.con1&0x40u)!=0;
            int valid=1;
            for(unsigned dot=0;dot<dots;++dot) {
                if((unsigned)at>=NATIVE_CHUNKY_BYTES) {valid=0;break;}
                term=(int16_t)(term+(negative?line.step_minor:line.step_both));
                at+=line.x_major?direction:320;
                if(!negative)at+=line.x_major?320:direction;
                negative=term<0;
            }
            const unsigned colour=trial&15u;
            assert(native_chunky_line(planes,&line,15,(uint8_t)colour)==valid);
            if(valid) {
                at=start;term=line.error;negative=(line.con1&0x40u)!=0;
                for(unsigned dot=0;dot<dots;++dot) {
                    expected[at]=(uint8_t)colour;
                    term=(int16_t)(term+(negative?line.step_minor:line.step_both));
                    at+=line.x_major?direction:320;
                    if(!negative)at+=line.x_major?320:direction;
                    negative=term<0;
                }
            }
            assert(!memcmp(expected,o->materials[0],NATIVE_CHUNKY_BYTES));
            assert(!memcmp(expected,o->pages[0],NATIVE_CHUNKY_BYTES));++checked;
        }
    }
    native_chunky_end_hud(o);o->fresh_material_bytes=0;o->fresh_material_page=0;o->presented=0;
    /* Four-component HUD text must produce the same low-nibble colour as
     * the four original plane writes, even over a shaded/high-bit display.
     * Repeating the same glyph must leave its page publication token clean. */
    native_game_image.page_plane_table=(const PlaneTable *)native_game_image.plane_table[0];
    native_game_image.span_origin=0;
    native_game_image.redraw_state_long=0;
    const uint8_t character='8';
    const uint8_t *glyph=(const uint8_t *)native_game_image.small_glyphs+
        native_game_image.small_glyphs[character-0x20];
    const unsigned offset=6000;
    unsigned glyphs=0;
    for(unsigned shift=0;shift<16;++shift)for(unsigned colour=0;colour<16;++colour)
        for(unsigned all=0;all<2;++all) {
            for(unsigned row=0;row<5;++row)for(unsigned x=0;x<32;++x) {
                const unsigned at=(offset+40*row)*8+x;
                const uint8_t prior=(uint8_t)(x*7u+row*29u+shift);
                o->materials[0][at]=prior;o->pages[0][at]=(uint8_t)~prior;
            }
            const GameWord layout[2]={0,(GameWord)((shift<<12)|(all?0x20:0))};
            Text line={.count=1,.chars=&character,.layout=layout,.rows=offset};
            native_game_image.current_colour=(uint16_t)colour;
            draw_text_in_view(&line);
            for(unsigned row=0;row<5;++row)for(unsigned x=0;x<32;++x) {
                const unsigned at=(offset+40*row)*8+x;
                const uint8_t prior=(uint8_t)(x*7u+row*29u+shift);
                const int covered=x>=shift && x<shift+8 && (glyph[row]&(0x80u>>(x-shift)));
                const uint8_t material=covered?(uint8_t)((prior&0xf0u)|(all?15u:colour)):prior;
                const uint8_t display=covered?material:(uint8_t)~prior;
                assert(o->materials[0][at]==material && o->pages[0][at]==display);
            }
            const uint32_t revision=o->revision[0];
            draw_text_in_view(&line);
            assert(o->revision[0]==revision);
            ++glyphs;
        }
    /* The fresh-world writer may discard the read/modify/write only where
     * the background has initialized all material bytes to four-bit indices.
     * Exercise every source glyph and shift over independently shaded output,
     * then repeat outside that guarantee with high material bits present. */
    native_game_image.draw_page=0;o->presented=1;w->raster_suppressed=0;o->fresh_material_page=1;
    native_chunky_begin_hud(o);
    assert(o->hud_plane_table==native_game_image.page_plane_table);
    const unsigned world_offset=2400;
    unsigned fresh_glyphs=0;
    for(unsigned fresh=0;fresh<2;++fresh) {
        o->fresh_material_bytes=fresh?145u*320u:0;
        for(unsigned code=0;code<64;++code)for(unsigned shift=0;shift<16;++shift) {
            const uint8_t ch=(uint8_t)(0x20+code),ink=(uint8_t)((code+shift)&15u);
            const uint8_t *source=(const uint8_t *)native_game_image.small_glyphs+native_game_image.small_glyphs[code];
            for(unsigned row=0;row<5;++row)for(unsigned x=0;x<32;++x) {
                const unsigned at=(world_offset+40*row)*8+x;
                const uint8_t prior=(uint8_t)(x*7u+row*29u+shift);
                o->materials[0][at]=fresh?prior&15u:prior;o->pages[0][at]=(uint8_t)~prior;
            }
            const GameWord layout[2]={0,(GameWord)(shift<<12)};
            Text line={.count=1,.chars=&ch,.layout=layout,.rows=world_offset};
            native_game_image.current_colour=ink;draw_text_in_view(&line);
            for(unsigned row=0;row<5;++row)for(unsigned x=0;x<32;++x) {
                const unsigned at=(world_offset+40*row)*8+x;
                const uint8_t prior=(uint8_t)(x*7u+row*29u+shift),before=fresh?prior&15u:prior;
                const int covered=ch!=' ' && x>=shift && x<shift+8 && (source[row]&(0x80u>>(x-shift)));
                const uint8_t material=covered?(uint8_t)((before&0xf0u)|ink):before;
                assert(o->materials[0][at]==material && o->pages[0][at]==(covered?material:(uint8_t)~prior));
            }
            ++fresh_glyphs;
        }
    }
    const uint16_t shape[]={0,2,320,350,640};
    const unsigned base=40000;
    memset(o->materials[0]+base,7,641);memset(o->pages[0]+base,0x93,641);
    native_game_image.line_style=0x000fffffu;
    assert(native_chunky_hud_shape(shape,5,base,641,12));
    for(unsigned at=0;at<641;++at) {
        int covered=0;for(unsigned i=0;i<5;++i)covered|=at==shape[i];
        assert(o->materials[0][base+at]==(covered?12:7) && o->pages[0][base+at]==(covered?12:0x93));
    }
    /* The fused message must reproduce the source's draw/clear/clear
     * sequence, including the last glyph on partially clipped panned lines. */
    uint8_t message[26],message_material[5*320],message_pixels[5*320];
    for(unsigned i=0;i<26;++i)message[i]=(uint8_t)(0x20+((13*i)&63u));
    const unsigned message_base=192*320;
    const int16_t first_planes[]={0,4,12};
    unsigned messages=0;
    for(unsigned kind=0;kind<3;++kind)for(int pan=-20;pan<=20;++pan) {
        const int16_t first=first_planes[kind],second=kind<2?12:4,third=kind==0?4:0;
        SmallText line={.count=26,.layout=(const GameWord *)native_game_image.layout_eight,
            .chars=message,.plane_offset=first,.mode=0x0fca,.column=(int16_t)pan,.x_origin=12,.rows=0x1e0c};
        for(unsigned i=0;i<sizeof message_material;++i) {
            o->materials[0][message_base+i]=(uint8_t)(i*17u+kind);
            o->pages[0][message_base+i]=(uint8_t)(i*31u+pan);
        }
        const int16_t reference_planes[]={first,second,third};
        for(unsigned plane=0;plane<3;++plane)for(unsigned i=0;i<26;++i) {
            const int at=line.layout[2*i],left=12+2*pan+at;
            if(left<0 || left>=40)continue;
            const uint8_t *source=(const uint8_t *)native_game_image.small_glyphs+
                native_game_image.small_glyphs[message[i]-0x20];
            plot_glyph3(source,planes[reference_planes[plane]/4]+0x1e0c+2*pan+at,
                ((uint16_t)line.layout[2*i+1]>>12)&15,5,plane?GLYPH_CLEAR:GLYPH_DRAW);
        }
        /* The vbcc test calls the GCC core through scalar/void interfaces.
         * Derive the final source result independently of its struct-return ABI. */
        TextDrawResult reference={TEXT_DRAW_CHARACTER,message[25],NULL,0};
        const int left=12+2*pan+line.layout[50];
        if(left>=0 && left<40) {
            reference.kind=TEXT_DRAW_GLYPH;
            reference.glyph=(const uint8_t *)native_game_image.small_glyphs+
                native_game_image.small_glyphs[message[25]-0x20];
        }
        memcpy(message_material,o->materials[0]+message_base,sizeof message_material);
        memcpy(message_pixels,o->pages[0]+message_base,sizeof message_pixels);
        for(unsigned i=0;i<sizeof message_material;++i) {
            o->materials[0][message_base+i]=(uint8_t)(i*17u+kind);
            o->pages[0][message_base+i]=(uint8_t)(i*31u+pan);
        }
        TextDrawResult actual;
        assert(draw_message_cells(&line,&actual));
        if(actual.kind!=reference.kind || actual.character!=reference.character || actual.glyph!=reference.glyph)
            printf("Message result at pan %d colour %u: %d/%u/%p expected %d/%u/%p\n",pan,kind,
                actual.kind,actual.character,actual.glyph,reference.kind,reference.character,reference.glyph);
        assert(actual.kind==reference.kind && actual.character==reference.character &&
               actual.glyph==reference.glyph);
        assert(!memcmp(message_material,o->materials[0]+message_base,sizeof message_material));
        assert(!memcmp(message_pixels,o->pages[0]+message_base,sizeof message_pixels));
        ++messages;
    }
    native_chunky_end_hud(o);
    printf("Indexed address lookup: 64000 component bytes, 65535 masks, %u line walks and %u dirty colour glyphs passed\n",checked,glyphs);
    printf("Fresh and retained HUD colour glyphs: %u cases and sparse shape passed\n",fresh_glyphs);
    printf("Fused small message cells: %u panned colour cases passed\n",messages);
    puts("Begin check_panned_mark");
    check_panned_mark(g,o);
#if defined(FA18_AMIGA_RTG060)
    puts("Begin check_target_box");
    check_target_box(g,o);
    puts("Begin check_threat_lights");
    check_threat_lights(g,o);
    puts("Begin check_fresh_text_run");
    check_fresh_text_run(g,o);
    puts("Begin check_range_point");
    check_range_point(g,o);
    puts("Begin check_semantic_polygon");
    check_semantic_polygon(g,o);
    puts("Begin check_inside_segments");
    check_inside_segments(g,o);
    extern int native_map_live_check(void);
    assert(native_map_live_check());
    puts("Live map walker: 60 normal/wide complete state and polygon stream comparisons passed");
#endif
    assert(!o->plane_accesses);native_chunky_detach(o);native_frontend_close(g);
    free(expected);free(w);free(o);free(g);
}
static void run(const char *adf,const char *saves,unsigned services,unsigned hz,int catchup,int assisted) {
    NativeFrontend *g=calloc(1,sizeof *g);NativeChunky *o=calloc(1,sizeof *o);
    NativeWidescreen *w=calloc(1,sizeof *w);NativeDemoCorrections corrections={0};
    char error[256];assert(g && o && w);
    assert(native_frontend_open(g,adf,saves,error,sizeof error));
    g->fog_enabled=0;native_chunky_attach(g,o,w,g);o->defer_publication=1;
    g->flight_cadence.enabled=1;native_simulation_time_init(&g->simulation_time,hz);
    if(assisted) g->demo_corrections=&corrections;
    native_frontend_start_demo(g);now_us=0;native_clock_set_source(clock_read,NULL);
    unsigned phase=0,pal_phase=0,last_cursor=0,maximum=0,launched=0,hit=0,removed=0,landed=0,stopped=0,ended=0;
    const ControlRecord *player=&native_game_image.control[0],*missile=&native_game_image.control[1],*enemy=&native_game_image.control[10];
    amiga_runtime_memory_lock(1);
    for(unsigned step=1;step<=305*services;++step) {
        now_us=(step/services)*1000000u+(step%services)*1000000u/services;
        phase+=hz;const int due=phase>=services;if(due)phase-=services;
        pal_phase+=50;const int pal=pal_phase>=services;if(pal)pal_phase-=services;
        g->simulation_draw=!catchup || (g->simulation_time.steps+1)%8==0;
        const unsigned old_enemy=((uint16_t)enemy->head),old_ground=player->f02w&128;
        native_frontend_service(g,pal,due,now_us);
        if(pal)native_audio_advance(&g->audio,960,48000);
        const unsigned cursor=native_game_image.playback_bytes-native_game_image.recorder_start;
        if(cursor<=2045 && cursor>maximum)maximum=cursor;
        if(missile->head&0x40)launched=1;
        if(((uint16_t)enemy->f02w)&0x1000)hit=1;
        if(hit && (old_enemy&0x40) && !(((uint16_t)enemy->head)&0x40))removed=1;
        if(cursor>1500 && cursor<=2045) {
            if(!old_ground && (player->f02w&128)) {
                assert((player->head&0x40) && !(player->head&0x200) && !(player->status&2));
                landed=1;
            }
            if(landed && !player->speed) {
                assert((player->head&0x40) && !(player->head&0x200) && !(player->status&2));
                stopped=1;
            }
        }
        if(last_cursor==2045 && cursor<last_cursor)ended=1;
        last_cursor=cursor;
    }
    printf("services=%u flight=%u catchup=%d assisted=%d: samples=%u launch=%u hit=%u removed=%u landed=%u stopped=%u end=%u corrections=%u PAL=%u audio=%u violations=%u\n",
        services,hz,catchup,assisted,maximum,launched,hit,removed,landed,stopped,ended,corrections.corrections,
        g->ticks,g->audio.ticks,(unsigned)amiga_runtime_memory_violations());fflush(stdout);
    assert(maximum==2045 && launched && hit && removed && landed && stopped && ended);
    assert((player->head&0x40) && !(player->head&0x200) && !(player->status&2));
    assert(g->ticks==305*50 && g->audio.ticks==305*50);
    assert(!amiga_runtime_memory_violations() && !o->plane_accesses);
    /* The ordinary demo stage can already have begun its next recording. */
    if(assisted)assert(corrections.corrections && ended);
    amiga_runtime_memory_lock(0);native_clock_set_source(NULL,NULL);
    native_frontend_close(g);native_chunky_detach(o);free(w);free(o);free(g);
}
int main(int argc,char **argv) {
    setvbuf(stdout,NULL,_IONBF,0);
    if(argc==4 && !strcmp(argv[3],"--indexed-check")) {
        assert(native_file_mkdir(argv[2]));indexed_check(argv[1],argv[2]);return 0;
    }
    if(argc!=6 && argc!=7) {
        puts("DemoCheck ADF SAVES SERVICE_HZ FLIGHT_HZ ASSISTED [CATCHUP]\nDemoCheck ADF SAVES --indexed-check");return 20;
    }
    assert(native_file_mkdir(argv[2]));
    run(argv[1],argv[2],(unsigned)atoi(argv[3]),(unsigned)atoi(argv[4]),argc==7?atoi(argv[6]):0,atoi(argv[5]));
    return 0;
}
