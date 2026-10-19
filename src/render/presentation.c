#include "render/presentation.h"
#include "flight/flight.h"
#include "flight/records.h"
#include "flight/demo_corrections.h"
#include "render/display.h"
#include "render/model.h"
#include "render/view.h"
#include "math/matrix.h"
#include "game/globals.h"
#include "cockpit/cockpit.h"
#include "cockpit/hud.h"
#include "cockpit/hud_marks.h"
#include "cockpit/frame_tail.h"
#include "cockpit/frame_markers.h"
#include "cockpit/frame_labels.h"
#include "platform/runtime_memory.h"
#include "render/chunky.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"

enum { FULL_TURN=0x7080,ALPHA_ONE=65536,DRAW_HELD=5 };
static int continuous(const NativeFrontend *a,const NativeFrontend *b);
static int camera_continuous(const NativeFrontend *a,const NativeFrontend *b,int fine_step);
static void copy_frontend(NativeFrontend *to,const NativeFrontend *from) {
    NativeChunky *indexed=to->chunky;
    amiga_runtime_copy(to,from,sizeof *to);to->chunky=indexed;
    if(indexed) native_chunky_copy(indexed,from->chunky);
}
static uint16_t word(const NativeFrontend *g,gaddr address) {
    const uint8_t *p=g->storage.source+address-0xc00000u;
    return (uint16_t)(p[0]*256u+p[1]);
}
static unsigned drawing_page(void) {
    /* A held C32CEE message can follow the page swap: DRAW_PAGE already
     * names the next page while the plane table still selects the completed
     * one. Startup also uses a separate table at $1000 that aliases page 0
     * (native_frontend_open). Identify the actual four-plane destination;
     * the table's address alone does not identify a page. */
    const gaddr table=rd_u32(PAGE_PLANE_TABLE);
    for(unsigned page=0;page<2;++page) {
        unsigned plane=0;
        while(plane<4 && rd_u32(table+4*plane)==rd_u32(PAGE0_PLANE_TABLE+16*page+4*plane)) ++plane;
        if(plane==4) return page;
    }
    fprintf(stderr,"presentation draw table has no display page: %08X\n",table);abort();
}
static uint32_t longword(const NativeFrontend *g,gaddr address) {
    return (uint32_t)word(g,address)*65536u+word(g,address+2);
}
static int same_byte(const NativeFrontend *a,const NativeFrontend *b,gaddr address) {
    return a->storage.source[address-0xc00000u]==b->storage.source[address-0xc00000u];
}
static int32_t blend(int32_t a,int32_t b,uint32_t alpha) {
    return (int32_t)((int64_t)a+((int64_t)b-a)*alpha/ALPHA_ONE);
}
uint16_t native_presentation_angle(uint16_t a,uint16_t b,uint32_t alpha) {
    if(alpha==ALPHA_ONE || a>=FULL_TURN || b>=FULL_TURN) return b;
    int difference=(int)b-a;
    if(difference>FULL_TURN/2) difference-=FULL_TURN;
    if(difference<-FULL_TURN/2) difference+=FULL_TURN;
    int result=(int)a+(int)((int64_t)difference*alpha/ALPHA_ONE);
    if(result<0) result+=FULL_TURN;
    if(result>=FULL_TURN) result-=FULL_TURN;
    return (uint16_t)result;
}
void native_presentation_init(NativePresentation *p) {
    memset(p,0,sizeof *p);
    p->interpolation_enabled=1;
    p->previous=&p->snapshots[0];p->current=&p->snapshots[1];
}
void native_presentation_new_screen(NativePresentation *p) {
    memset(p->text_mask,0,sizeof p->text_mask);
    p->captures=0;p->hud_valid=0;p->reset_pending=1;
    p->pending_spawn_mask=p->spawn_mask=0;
}
void native_presentation_text(NativePresentation *p,gaddr planes,gaddr offset,gaddr glyph,unsigned shift,int erase) {
    if(planes!=PAGE0_PLANE_TABLE && planes!=PAGE0_PLANE_TABLE+16) return;
    uint8_t *mask=p->text_mask[(planes-PAGE0_PLANE_TABLE)/16];
    /* The same bits are set/cleared in all four planes by C330FE. Track
     * their footprint once, retaining the original glyph/shift/row stride. */
    for(unsigned row=0;row<(450>>6);++row,offset+=40) {
        const uint32_t bits=((uint32_t)rd_u8(GAME_ADDR(Shape_b0, glyph, b0) + row)<<24)>>shift;
        for(unsigned byte=0;byte<4;++byte) if(offset+byte<40*200) {
            const uint8_t pixels=(uint8_t)(bits>>(24-8*byte));
            if(erase) mask[offset+byte]&=(uint8_t)~pixels;
            else mask[offset+byte]|=pixels;
        }
    }
}
void native_presentation_text_overlay(const NativePresentation *p,const NativeFrontend *game,
    uint8_t *indices,unsigned width,int left,unsigned top) {
    const uint8_t *mask=p->text_mask[game->displayed_page];
    for(unsigned y=0;y<200 && top+y<256;++y) for(unsigned byte=0;byte<40;++byte) {
        const uint8_t bits=mask[y*40+byte];
        if(!bits) continue;
        for(unsigned bit=0;bit<8;++bit) {
            const unsigned x=byte*8+bit;
            const int dest=left+(int)x;
            if(dest>=0 && dest<(int)width && (bits&(0x80u>>bit)))
                indices[(top+y)*width+dest]=game->indices[y*320+x];
        }
    }
}
void native_presentation_redrawn(NativePresentation *p,const NativeFrontend *game) {
    if(!p->captures) return;
    const unsigned page=word(game,DRAW_PAGE)!=0;
    uint8_t *mask=p->text_mask[page];
    if(game->chunky) {
        const uint8_t *before=p->current->chunky->materials[page],*after=game->chunky->materials[page];
        for(unsigned offset=40*180;offset<40*200;++offset) if(mask[offset]) {
            for(unsigned bit=0;bit<8;++bit) if(before[offset*8+bit]!=after[offset*8+bit])
                mask[offset]&=(uint8_t)~(0x80u>>bit);
        }
        return;
    }
    for(unsigned offset=40*180;offset<40*200;++offset) {
        if(!mask[offset]) continue;
        uint8_t changed=0;
        for(unsigned plane=0;plane<4;++plane) {
            const gaddr at=rd_u32(GAME_ADDR(Vars_C4, Vars_C4_base, page0_plane_table) + 16*page + 4*plane)+offset;
            const uint8_t *before=native_storage_span(&p->current->storage,at,1);
            changed|=*before^GAME_REF(Shape_b0, at)->b0;
        }
        mask[offset]&=(uint8_t)~changed;
    }
}
void native_presentation_spawn(NativePresentation *p,gaddr record) {
    if(record<CONTROL_RECORDS || record>=CONTROL_RECORDS+16*512u ||
       (record-CONTROL_RECORDS)%512u) return;
    p->pending_spawn_mask|=(uint16_t)(1u<<((record-CONTROL_RECORDS)/512u));
}
void native_presentation_capture(NativePresentation *p,const NativeFrontend *game) {
    /* The scene replaces the viewport, but retains the bottom twenty rows
     * containing C32CEE's location/aircraft prompts. Keep their glyph history
     * until their original text owner erases them or a new screen starts. */
    memset(p->text_mask[word(game,DRAW_PAGE)!=0],0,40*180);
    NativeFrontend *swap=p->previous;p->previous=p->current;p->current=swap;
    p->previous_us=p->current_us;
    p->current_us=game->simulation_time.rate?game->simulation_us:(uint64_t)game->ticks*20000u;
    copy_frontend(p->current,game);
    p->spawn_mask=p->pending_spawn_mask;p->pending_spawn_mask=0;
    p->demo_pose_mask=game->storage.source[MODE_SELECT-0xc00000u]==3 && game->storage.source[RECORDER_MODE-0xc00000u]==3?
        (uint16_t)native_demo_corrections_continuity(game->demo_corrections,&game->simulation_time):0;
    if(p->current->simulation_time.steps!=p->previous->simulation_time.steps+1) p->demo_pose_mask=0;
    p->retained[p->current==&p->snapshots[1]]=native_model_retained_result();
    for(unsigned slot=0;slot<16;++slot) {
        const gaddr r=CONTROL_RECORDS+512u*slot;
        /* Detect other source activation/type changes too. An explicit birth
         * event also covers replacement by the same type with matching flags. */
        if((word(p->current,r)&0x40u) &&
           (!(word(p->previous,r)&0x40u) || !same_byte(p->previous,p->current,r+0x62)))
            p->spawn_mask|=(uint16_t)(1u<<slot);
    }
    const uint16_t view=word(p->current,VIEW_RECORD);
    const int new_view=view<16*512u && !(view%512u) &&
        (p->spawn_mask&(1u<<(view/512u)));
    if(!p->captures || p->reset_pending || !continuous(p->previous,p->current) ||
       !camera_continuous(p->previous,p->current,native_simulation_time_active()) || new_view) {
        /* A cut starts a fresh interval for the whole pose. Reusing a pre-cut
         * endpoint can pull the next frame back toward the old camera. */
        copy_frontend(p->previous,p->current);
        p->retained[p->previous==&p->snapshots[1]]=p->retained[p->current==&p->snapshots[1]];
        p->previous_us=p->current_us;
        p->reset_pending=0;
        p->spawn_mask=0;
        p->demo_pose_mask=0;
        ++p->resets;
    }
    for(unsigned slot=0;slot<16;++slot) {
        const gaddr r=CONTROL_RECORDS+512u*slot;
        /* Seed the complete new record, including packed position/matrices.
         * The next interval can then move smoothly from this same lifetime. */
        if(p->spawn_mask&(1u<<slot))
            memcpy(p->previous->storage.source+r-0xc00000u,
                p->current->storage.source+r-0xc00000u,512);
    }
    ++p->captures;
}
static int continuous(const NativeFrontend *a,const NativeFrontend *b) {
    return a->screen==b->screen &&
        longword(a,STAGE_CALLBACK)==longword(b,STAGE_CALLBACK) &&
        word(a,VIEW_RECORD)==word(b,VIEW_RECORD) &&
        word(a,ZOOM_SCALE)==word(b,ZOOM_SCALE) &&
        same_byte(a,b,MODE_SELECT) && same_byte(a,b,VIEW_MODE) &&
        same_byte(a,b,VIEW_SIDE) && same_byte(a,b,CONTEXT_SELECT) &&
        same_byte(a,b,CONTEXT_STATE) && same_byte(a,b,CONTEXT_STARTED) &&
        same_byte(a,b,SCENE_POSE_ENTRY) && same_byte(a,b,ORIGIN_GATE_MODE) &&
        same_byte(a,b,CONTEXT_SMOOTH) && same_byte(a,b,TARGET_ENABLED) &&
        same_byte(a,b,MATRIX_ROUTE_SELECTOR) &&
        same_byte(a,b,ORIGIN_DETAIL_MODE) && same_byte(a,b,FIXED_READOUTS) &&
        same_byte(a,b,PAUSE_A) && same_byte(a,b,POST_INPUT_EVENT);
}
static uint64_t magnitude(int64_t x) { return (uint64_t)(x<0?-x:x); }
static void interpolate_records(const NativePresentation *p,uint32_t alpha) {
    const NativeFrontend *a=p->previous,*b=p->current;
    /* C1C63E visits sixteen 512-byte records. Never interpolate slot reuse,
     * destruction/type changes, or a displacement beyond both endpoint rates. */
    for(unsigned slot=0;slot<16;++slot) {
        ControlRecord *const r = CONTROL_RECORD(CONTROL_RECORDS+512u*slot);
        if((p->spawn_mask&(1u<<slot)) || !(word(a,CONTROL_ADDR(r))&word(b,CONTROL_ADDR(r))&0x40u) ||
            ((word(a,CONTROL_ADDR(r))^word(b,CONTROL_ADDR(r)))&0x80c0u) || !same_byte(a,b,CONTROL_ADDR(r)+0x62)) continue;
        int jump=0;
        for(unsigned axis=0;axis<3;++axis) {
            const int64_t delta=(int64_t)(int32_t)longword(b,CONTROL_ADDR(r)+20+4*axis)-(int32_t)longword(a,CONTROL_ADDR(r)+20+4*axis);
            const uint64_t bound=magnitude((int32_t)longword(a,CONTROL_ADDR(r)+62+4*axis))+
                magnitude((int32_t)longword(b,CONTROL_ADDR(r)+62+4*axis));
            if(magnitude(delta)>bound+1) jump=1;
        }
        /* Consecutive validated demo poses follow the offline trajectory.
         * Their live velocity is deliberately not overwritten and therefore
         * cannot serve as its displacement bound. Birth/type/camera guards
         * above still apply; ordinary records retain the velocity bound. */
        if(jump && !(p->demo_pose_mask&(1u<<slot))) continue;
        int32_t position[3];
        for(unsigned axis=0;axis<3;++axis)
            position[axis]=blend((int32_t)longword(a,CONTROL_ADDR(r)+20+4*axis),(int32_t)longword(b,CONTROL_ADDR(r)+20+4*axis),alpha);
        native_record_pose_position(CONTROL_ADDR(r),position[0],position[1],position[2]);
        uint16_t angles[3];
        for(unsigned axis=0;axis<3;++axis)
            angles[axis]=native_presentation_angle(word(a,CONTROL_ADDR(r)+0x66+2*axis),word(b,CONTROL_ADDR(r)+0x66+2*axis),alpha);
        set_record_orientation(r, angles[0], angles[1], angles[2]);
    }
}
static int camera_continuous(const NativeFrontend *a,const NativeFrontend *b,int fine_step) {
    /* C2D99C's independent camera has its own observer position and angle
     * words. A reset exceeding the viewed aircraft's two endpoint rates is
     * a cut, just as it is for aircraft records. */
    if(!b->storage.source[CONTEXT_SELECT-0xc00000u]) return 1;
    /* C29042's adjustment route (detail >=2, except 5) moves the observer
     * through C29548-C295D0, independently of the aircraft. Its published
     * C45C4A velocity must explain the complete three-axis displacement;
     * stale velocity or a preset/teleport still starts a new history. */
    const int8_t detail=(int8_t)b->storage.source[ORIGIN_DETAIL_MODE-0xc00000u];
    int adjusted=detail>=2 && detail!=5 &&
        b->storage.source[CONTEXT_SMOOTH-0xc00000u] &&
        !b->storage.source[ORIGIN_GATE_A-0xc00000u];
    for(unsigned axis=0;axis<3 && adjusted;++axis) {
        const gaddr at=OBSERVER+12+4*axis;
        const int64_t delta=(int64_t)(int32_t)longword(b,at)-(int32_t)longword(a,at);
        /* Fine displacement must match its actual completed accumulator,
         * rather than the larger source-unit camera velocity. A held frame
         * has no applied increment. Presets/stale velocities remain cuts. */
        int32_t movement=(int32_t)longword(b,ORIGIN_SMOOTHED_DELTA+4*axis);
        /* Setup stages retain source-paced camera updates even when flight
         * is configured for 50/60 Hz. Only an actually timed capture owns a
         * fine-step accumulator; otherwise C45C4A is the applied movement. */
        if(fine_step && b->storage.source[MODE_SELECT-0xc00000u]==1)
            adjusted=native_simulation_time_applied(&b->simulation_time,SELECTOR_ORIGIN+4*axis,&movement);
        adjusted=adjusted && delta==movement;
    }
    if(adjusted) return 1;
    const gaddr r=CONTROL_RECORDS+(gaddr)(int32_t)(int16_t)word(b,VIEW_RECORD);
    for(unsigned axis=0;axis<3;++axis) {
        const gaddr at=OBSERVER+12+4*axis;
        const int64_t delta=(int64_t)(int32_t)longword(b,at)-(int32_t)longword(a,at);
        const uint64_t bound=magnitude((int32_t)longword(a,r+62+4*axis))+
            magnitude((int32_t)longword(b,r+62+4*axis));
        if(magnitude(delta)>bound+1) return 0;
    }
    return 1;
}
static void interpolate_camera(const NativeFrontend *a,const NativeFrontend *b,uint32_t alpha) {
    if(!native_game_image.page.c4.vars.context_select) return;
    int32_t position[3];
    for(unsigned axis=0;axis<3;++axis) {
        const gaddr at=OBSERVER+12+4*axis;
        position[axis]=blend((int32_t)longword(a,at),(int32_t)longword(b,at),alpha);
    }
    /* C29042/set_observer_position also publish masked negative coordinates.
     * seed_projection consumes those companions when constructing TARGET_POINT. */
    set_observer_position(position[0],position[1],position[2]);
    native_game_image.page.c4.vars.view_pan = native_presentation_angle(word(a,VIEW_PAN),word(b,VIEW_PAN),alpha);
    native_game_image.page.c4.vars.view_rotate = native_presentation_angle(word(a,VIEW_ROTATE),word(b,VIEW_ROTATE),alpha);
}
static const NativeFrontend *draw(NativePresentation *p,NativeFrontend *game,uint64_t time_us,int x,int y,int world,const NativePixelRegion *region,struct NativeWidescreen *wide) {
    const int centre=!world || world==DRAW_HELD;
    if(centre) p->hud_valid=0;
    native_storage_bind(&game->storage);
    const int active=native_game_image.page.c4.vars.post_input_aux!=0;
    /* C10CFE pauses world updates while C32CEE types flight messages. The
     * captured scene still exists: redraw its exact endpoint, without motion
     * interpolation or running the live stage/message sequence again. */
    const int held=(world==4 || world==DRAW_HELD) && !active && game->scene_selected &&
        p->current->screen==game->screen && same_byte(p->current,game,MODE_SELECT);
    if(!p->captures || !native_flight_enabled(game) ||
       (!active && !held) || (active && !continuous(p->current,game))) {
        p->reset_pending=1;
        return game;
    }
    const uint64_t span=p->current_us-p->previous_us;
    uint32_t alpha=ALPHA_ONE;
    if(!active) p->reset_pending=1;
    if(active && p->interpolation_enabled && !p->reset_pending && span) {
        const uint64_t elapsed=time_us>p->current_us?time_us-p->current_us:0;
        alpha=elapsed>=span?ALPHA_ONE:(uint32_t)(elapsed*ALPHA_ONE/span);
    }
    copy_frontend(&p->work,p->current);
    NativeFrontend *work=&p->work;
    /* Palette fades belong to the current PAL display owner, even when the
     * pose is an older/interpolated snapshot or a held message scene. */
    memcpy(work->palette,game->palette,sizeof work->palette);
    work->render_hidden_records=alpha==ALPHA_ONE?0:p->spawn_mask;
    work->presentation=NULL;work->observe_frame=NULL;work->begin_update=NULL;
    work->audio.observe=NULL;
    native_storage_bind(&work->storage);native_audio_bind(&work->audio);
    const uint16_t retained=native_model_retained_result();
    native_model_retain_result(p->retained[p->current==&p->snapshots[1]]);
    if(alpha!=ALPHA_ONE) {
        interpolate_records(p,alpha);
        interpolate_camera(p->previous,p->current,alpha);
    }
    /* Capture precedes C342D0: its saved seeker is the previous completed
     * endpoint, while game owns the completed current one. Match the world's
     * interval rather than slewing a whole fine step on every image. An
     * invalid endpoint is a loss/acquisition, never a screen coordinate. */
    int16_t seeker[2];
    const int tracking=(int16_t)word(p->current,SEEKER_MARK)>0 && (int16_t)word(game,SEEKER_MARK)>0;
    for(unsigned axis=0;axis<2;++axis) {
        const gaddr at=SEEKER_MARK+2*axis;
        seeker[axis]=(int16_t)(tracking?blend((int16_t)word(p->current,at),(int16_t)word(game,at),alpha):(int16_t)word(game,at));
        GAME_REF(Shape_w0, at)->w0 = seeker[axis];
    }
    const int16_t *old_seeker=native_hud_seeker_bind(seeker);
    const int drawn=(world==3?native_flight_draw_terrain(work,wide):
        world==4?native_flight_draw_canvas(work,wide):
        world==2?native_flight_draw_world_tile(work,x,y):!centre?native_flight_draw_tile(work,x):
        native_flight_draw_presentation(work,native_game_image.page.c4.vars.u58DA.stream_skip,p))==NATIVE_FLIGHT_COMPLETE;
    native_hud_seeker_bind(old_seeker);
    if(drawn) {
        if(centre) p->hud_valid=1;
        /* This page is complete synchronously. Original WaitBOVP/page flips
         * remain exclusively with the live game's display owner. */
        work->displayed_page=drawing_page();
        if(world!=3 && world!=4) {
            if(!work->chunky) {
                if(region) native_display_read_region(work,region);
                else native_display_read_pixels(work);
            }
        }
        ++p->draws;
    }
    native_model_retain_result(retained);
    native_storage_bind(&game->storage);native_audio_bind(&game->audio);
    if(drawn && centre) native_presentation_text_overlay(p,game,
        work->chunky?work->chunky->pages[work->displayed_page]:work->indices,320,0,0);
    return drawn?work:game;
}
const NativeFrontend *native_presentation_draw(NativePresentation *p,NativeFrontend *game,uint64_t time_us) {
    return draw(p,game,time_us,0,0,game->chunky?DRAW_HELD:0,NULL,NULL);
}
const NativeFrontend *native_presentation_held(NativePresentation *p,NativeFrontend *game) {
    return draw(p,game,p->current_us,0,0,DRAW_HELD,NULL,NULL);
}
const NativeFrontend *native_presentation_tile(NativePresentation *p,NativeFrontend *game,uint64_t time_us,int offset) {
    return draw(p,game,time_us,offset,0,offset!=0,NULL,NULL);
}
const NativeFrontend *native_presentation_world_tile(NativePresentation *p,NativeFrontend *game,uint64_t time_us,int x,int y,const NativePixelRegion *region) {
    return draw(p,game,time_us,x,y,2,region,NULL);
}
const NativeFrontend *native_presentation_terrain(NativePresentation *p,NativeFrontend *game,uint64_t time_us,struct NativeWidescreen *wide) {
    return draw(p,game,time_us,0,0,3,NULL,wide);
}
const NativeFrontend *native_presentation_canvas(NativePresentation *p,NativeFrontend *game,uint64_t time_us,struct NativeWidescreen *wide) {
    return draw(p,game,time_us,0,0,4,NULL,wide);
}
const NativeFrontend *native_presentation_hud(NativePresentation *p,NativeFrontend *game,unsigned background) {
    return native_presentation_overlay(p,game,background,NATIVE_HUD_CANONICAL);
}
const NativeFrontend *native_presentation_overlay(NativePresentation *p,NativeFrontend *game,unsigned background,enum NativeHudOverlay mode) {
    if(!p->hud_valid) return game;
    NativeFrontend *work=&p->work;
    copy_frontend(work,&p->hud_source);
    native_storage_bind(&work->storage);native_audio_bind(&work->audio);
    const uint16_t retained=native_model_retained_result();
    native_model_retain_result(p->hud_retained);
    /* C082B8 requests a complete panel/instrument redraw. Retain the source's
     * vertical slide while removing only its 320-column horizontal clipping.
     * All redraw flags, instrument caches and audio effects are isolated. */
    native_hud_present_redraw(mode==NATIVE_HUD_ORIGINAL);
    /* draw_indicator_bars tests the decremented flashing counter's parity. Force a redraw
     * without changing the visible flash phase of an already active lamp. */
    if(mode==NATIVE_HUD_CANONICAL) {native_game_image.page.c4.vars.span_origin = 0;native_game_image.page.c4.vars.span_origin_y = 0;}
    else if(mode==NATIVE_HUD_FIXED) native_game_image.page.c4.vars.redraw_first = 0;
    const gaddr table=native_game_image.page.c4.vars.page_plane_table;
    memset(&p->hud_text,0,sizeof p->hud_text);
    for(unsigned plane=0;plane<4;++plane) {
        const gaddr address=rd_u32(GAME_ADDR(Shape_l0, table, l0) + 4*plane);
        p->hud_text.planes[plane]=address;
        memset(native_storage_range(address,40*200),(background&(1u<<(3-plane)))?0xff:0,40*200);
    }
    native_text_coverage_bind(&p->hud_text);
    const int16_t seeker[2]={native_game_image.seeker_mark.value.u00.s00.x,native_game_image.seeker_mark.value.u00.s00.y};
    const int16_t *old_seeker=native_hud_seeker_bind(seeker);
    NativeSimulationTime *hud_time=native_simulation_time_bind(&work->simulation_time);
    NativeInputReturn result=mode==NATIVE_HUD_EXTENDED?
        native_hud_draw_extended(native_game_image.page.c4.vars.u58DA.stream_skip):native_hud_draw(native_game_image.page.c4.vars.u58DA.stream_skip);
    native_simulation_time_bind(hud_time);
    native_hud_seeker_bind(old_seeker);
    if(mode!=NATIVE_HUD_CANONICAL) {
        result=native_frame_selection_cleanup(result);
        result=native_frame_grid_and_markers(result);
        native_frame_scene_labels(result);
    }
    native_text_coverage_bind(NULL);
    work->displayed_page=drawing_page();
    native_display_read_pixels(work);
    native_model_retain_result(retained);
    native_storage_bind(&game->storage);native_audio_bind(&game->audio);
    return work;
}
