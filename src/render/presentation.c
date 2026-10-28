#include "render/presentation.h"
#include "flight/flight.h"
#include "flight/records.h"
#include "flight/demo_corrections.h"
#include "render/model.h"
#include "render/view.h"
#include "math/matrix.h"
#include "cockpit/hud.h"
#include "cockpit/hud_marks.h"
#include "cockpit/frame_tail.h"
#include "cockpit/frame_markers.h"
#include "cockpit/frame_labels.h"
#include "render/chunky.h"
#include "platform/runtime_memory.h"
#include <string.h>

enum { FULL_TURN=28800,ALPHA_ONE=65536,DRAW_HELD=5 };
static const struct GameImage *image(const NativeFrontend *game) {
    return (const struct GameImage *)game->storage.source;
}
void native_presentation_copy(NativeFrontend *to,const NativeFrontend *from) {
    uint8_t *source=to->storage.source;
    NativeChunky *chunky=to->chunky;
    amiga_runtime_copy(to,from,sizeof *to);
    to->storage.source=source;to->chunky=chunky;
    amiga_runtime_copy(source,from->storage.source,sizeof(struct GameImage));
    if(chunky) native_chunky_copy(chunky,from->chunky);
}
void native_presentation_init(NativePresentation *p) {
    memset(p,0,sizeof *p);
    NativeFrontend *owners[]={&p->snapshots[0],&p->snapshots[1],&p->work,&p->hud_source,&p->saved};
    for(unsigned i=0;i<5;++i) owners[i]->storage.source=(uint8_t *)&p->images[i];
    p->previous=&p->snapshots[0];p->current=&p->snapshots[1];
    p->interpolation_enabled=1;
}
static int32_t blend(int32_t a,int32_t b,uint32_t alpha) {
    return (int32_t)((int64_t)a+((int64_t)b-a)*alpha/ALPHA_ONE);
}
uint16_t native_presentation_angle(uint16_t a,uint16_t b,uint32_t alpha) {
    if(alpha==ALPHA_ONE || a>=FULL_TURN || b>=FULL_TURN) return b;
    int delta=(int)b-a;
    if(delta>FULL_TURN/2) delta-=FULL_TURN;
    if(delta<-FULL_TURN/2) delta+=FULL_TURN;
    int result=a+(int)((int64_t)delta*alpha/ALPHA_ONE);
    if(result<0) result+=FULL_TURN;
    if(result>=FULL_TURN) result-=FULL_TURN;
    return (uint16_t)result;
}
void native_presentation_new_screen(NativePresentation *p) {
    memset(p->text_mask,0,sizeof p->text_mask);
    p->captures=0;p->hud_valid=0;p->reset_pending=1;
    p->pending_spawn_mask=p->spawn_mask=0;
}
void native_presentation_text(NativePresentation *p,const PlaneTable *planes,unsigned offset,
                              const uint8_t *glyph,unsigned shift,int erase) {
    unsigned page=0;
    while(page<2 && planes!=(const PlaneTable *)&native_game_image.plane_table[page]) ++page;
    if(page==2) return;
    uint8_t *mask=p->text_mask[page];
    for(unsigned row=0;row<7;++row,offset+=40) {
        const uint32_t bits=((uint32_t)glyph[row]<<24)>>shift;
        for(unsigned byte=0;byte<4 && offset+byte<40*200;++byte) {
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
        if(!mask[y*40+byte]) continue;
        for(unsigned bit=0;bit<8;++bit) {
            const unsigned x=byte*8+bit;const int dest=left+(int)x;
            if(dest>=0 && dest<(int)width && (mask[y*40+byte]&(0x80u>>bit)))
                indices[(top+y)*width+dest]=game->indices[y*320+x];
        }
    }
}
void native_presentation_redrawn(NativePresentation *p,const NativeFrontend *game) {
    if(!p->captures) return;
    const unsigned page=native_game_image.draw_page!=0;
    uint8_t *mask=p->text_mask[page];
    for(unsigned offset=40*180;offset<40*200;++offset) {
        mask[offset]&=(uint8_t)~p->hud_text.cells[offset];
        uint8_t changed=0;
        for(unsigned plane=0;plane<4;++plane) {
            const uint8_t *live=native_game_image.plane_table[page][plane];
            const size_t at=(size_t)(live-game->storage.buffers)+offset;
            if(at<sizeof game->storage.buffers) changed|=p->current->storage.buffers[at]^live[offset];
        }
        mask[offset]&=(uint8_t)~changed;
    }
}
void native_presentation_spawn(NativePresentation *p,const ControlRecord *record) {
    const uintptr_t first=(uintptr_t)native_game_image.control,address=(uintptr_t)record;
    if(address>=first && address-first<sizeof native_game_image.control &&
       (address-first)%sizeof *record==0)
        p->pending_spawn_mask|=(uint16_t)(1u<<((address-first)/sizeof *record));
}
static int continuous(const NativeFrontend *a,const NativeFrontend *b) {
    const struct GameImage *x=image(a),*y=image(b);
    return a->screen==b->screen && x->stage_callback==y->stage_callback &&
        x->view_record==y->view_record && x->zoom_scale==y->zoom_scale &&
        x->mode_select==y->mode_select && x->view_mode==y->view_mode && x->view_side==y->view_side &&
        x->context_select==y->context_select && x->context_state==y->context_state &&
        x->context_started==y->context_started && x->scene_pose_entry==y->scene_pose_entry &&
        x->context_smooth==y->context_smooth &&
        x->target_enabled==y->target_enabled && x->matrix_route_selector==y->matrix_route_selector &&
        x->fixed_readouts==y->fixed_readouts && x->pause_a==y->pause_a && x->post_input_event==y->post_input_event;
}
static uint64_t magnitude(int64_t value) {return (uint64_t)(value<0?-value:value);}
static int camera_continuous(const NativeFrontend *a,const NativeFrontend *b,int fine_step) {
    const struct GameImage *x=image(a),*y=image(b);
    if(!y->context_select) return 1;
    const int slot=y->view_record/512;
    if(slot<0 || slot>=16) return 0;
    const int32_t old_position[]={x->observer.position[0],x->observer.position[1],x->observer.position[2]};
    const int32_t position[]={y->observer.position[0],y->observer.position[1],y->observer.position[2]};
    const int32_t velocity[]={y->origin_smoothed_delta,(int32_t)y->origin_auxiliary_delta,(int32_t)y->origin_auxiliary_delta_04};
    int adjusted=(int8_t)y->context_state>=2 && y->context_state!=5 && y->context_smooth && !y->post_input_event;
    for(unsigned axis=0;axis<3 && adjusted;++axis) {
        int32_t movement=velocity[axis];
        const int32_t *key=axis==0?&native_game_image.observer.position[0]:axis==1?&native_game_image.observer.position[1]:&native_game_image.observer.position[2];
        if(fine_step && y->mode_select==1)
            adjusted=native_simulation_time_applied(&b->simulation_time,key,&movement);
        adjusted=adjusted && (int64_t)position[axis]-old_position[axis]==movement;
    }
    if(adjusted) return 1;
    for(unsigned axis=0;axis<3;++axis)
        if(magnitude((int64_t)position[axis]-old_position[axis])>
           magnitude(x->control[slot].velocity[axis])+magnitude(y->control[slot].velocity[axis])+1) return 0;
    return 1;
}
void native_presentation_capture(NativePresentation *p,const NativeFrontend *game) {
    memset(p->text_mask[native_game_image.draw_page!=0],0,40*180);
    NativeFrontend *swap=p->previous;p->previous=p->current;p->current=swap;
    p->previous_us=p->current_us;
    p->current_us=game->simulation_time.rate?game->simulation_us:(uint64_t)game->ticks*20000u;
    native_presentation_copy(p->current,game);
    p->spawn_mask=p->pending_spawn_mask;p->pending_spawn_mask=0;
    p->demo_pose_mask=native_game_image.mode_select==3 && native_game_image.recorder_mode==3?
        (uint16_t)native_demo_corrections_continuity(game->demo_corrections,&game->simulation_time):0;
    if(p->current->simulation_time.steps!=p->previous->simulation_time.steps+1) p->demo_pose_mask=0;
    p->retained[p->current==&p->snapshots[1]]=native_model_retained_result();
    const struct GameImage *a=image(p->previous),*b=image(p->current);
    for(unsigned slot=0;slot<16;++slot)
        if((b->control[slot].head&0x40) && (!(a->control[slot].head&0x40) || a->control[slot].object_type!=b->control[slot].object_type))
            p->spawn_mask|=(uint16_t)(1u<<slot);
    const int view=b->view_record;
    const int birth=view>=0 && view<16*512 && !(view%512) && (p->spawn_mask&(1u<<(view/512)));
    if(!p->captures || p->reset_pending || !continuous(p->previous,p->current) || !camera_continuous(p->previous,p->current,native_simulation_time_active()) || birth) {
        native_presentation_copy(p->previous,p->current);
        p->retained[p->previous==&p->snapshots[1]]=p->retained[p->current==&p->snapshots[1]];
        p->previous_us=p->current_us;p->reset_pending=0;p->spawn_mask=p->demo_pose_mask=0;++p->resets;
    }
    for(unsigned slot=0;slot<16;++slot) if(p->spawn_mask&(1u<<slot))
        ((struct GameImage *)p->previous->storage.source)->control[slot]=b->control[slot];
    ++p->captures;
}
static void interpolate(const NativePresentation *p,uint32_t alpha) {
    const struct GameImage *a=image(p->previous),*b=image(p->current);
    for(unsigned slot=0;slot<16;++slot) {
        const ControlRecord *x=&a->control[slot],*y=&b->control[slot];
        if((p->spawn_mask&(1u<<slot)) || !(x->head&y->head&0x40) || ((x->head^y->head)&0x80c0) || x->object_type!=y->object_type) continue;
        int jump=0;
        for(unsigned axis=0;axis<3;++axis)
            if(magnitude((int64_t)y->position[axis]-x->position[axis])>magnitude(x->velocity[axis])+magnitude(y->velocity[axis])+1) jump=1;
        if(jump && !(p->demo_pose_mask&(1u<<slot))) continue;
        ControlRecord *record=&native_game_image.control[slot];
        native_record_pose_position(record,blend(x->position[0],y->position[0],alpha),blend(x->position[1],y->position[1],alpha),blend(x->position[2],y->position[2],alpha));
        set_record_orientation(record,native_presentation_angle(x->pitch,y->pitch,alpha),native_presentation_angle(x->heading,y->heading,alpha),native_presentation_angle(x->roll,y->roll,alpha));
    }
    if(b->context_select) {
        set_observer_position(blend(a->observer.position[0],b->observer.position[0],alpha),blend(a->observer.position[1],b->observer.position[1],alpha),blend(a->observer.position[2],b->observer.position[2],alpha));
        native_game_image.view_pan=native_presentation_angle(a->view_pan,b->view_pan,alpha);
        native_game_image.view_rotate=native_presentation_angle(a->view_rotate,b->view_rotate,alpha);
    }
}
static unsigned drawing_page(void) {
    for(unsigned page=0;page<2;++page) {
        unsigned plane=0;
        while(plane<4 && native_game_image.page_plane_table->plane[plane]==native_game_image.plane_table[page][plane]) ++plane;
        if(plane==4) return page;
    }
    fputs("Presentation draw table has no display page\n",stderr);abort();
}
/* Render at the original singleton addresses: native pointers remain valid,
 * including pointers embedded in low-buffer descriptors. No relocation scan. */
static uint16_t begin_draw(NativePresentation *p,NativeFrontend *game,const NativeFrontend *source) {
    native_presentation_copy(&p->saved,game);
    native_presentation_copy(game,source);
    game->presentation=NULL;game->observe_frame=NULL;game->begin_update=NULL;game->audio.observe=NULL;
    memcpy(game->palette,p->saved.palette,sizeof game->palette);
    native_storage_bind(&game->storage);native_audio_bind(&game->audio);
    return native_model_retained_result();
}
static void end_draw(NativePresentation *p,NativeFrontend *game,uint16_t retained) {
    native_presentation_copy(&p->work,game);
    native_presentation_copy(game,&p->saved);
    native_storage_bind(&game->storage);native_audio_bind(&game->audio);
    native_model_retain_result(retained);
}
static const NativeFrontend *draw(NativePresentation *p,NativeFrontend *game,uint64_t time_us,int x,int y,int world,const NativePixelRegion *region,struct NativeWidescreen *wide) {
    const int centre=!world || world==DRAW_HELD;
    if(centre) p->hud_valid=0;
    const int active=native_game_image.post_input_aux!=0;
    const int held=(world==4 || world==DRAW_HELD) && !active && game->scene_selected && p->current->screen==game->screen && image(p->current)->mode_select==native_game_image.mode_select;
    if(!p->captures || !native_flight_enabled(game) || (!active && !held) || (active && !continuous(p->current,game))) {
        p->reset_pending=1;return game;
    }
    const uint64_t span=p->current_us-p->previous_us;
    uint32_t alpha=ALPHA_ONE;
    if(!active) p->reset_pending=1;
    if(active && p->interpolation_enabled && !p->reset_pending && span) {
        const uint64_t elapsed=time_us>p->current_us?time_us-p->current_us:0;
        alpha=elapsed>=span?ALPHA_ONE:(uint32_t)(elapsed*ALPHA_ONE/span);
    }
    const uint16_t retained=begin_draw(p,game,p->current);
    native_model_retain_result(p->retained[p->current==&p->snapshots[1]]);
    game->render_hidden_records=alpha==ALPHA_ONE?0:p->spawn_mask;
    if(alpha!=ALPHA_ONE) interpolate(p,alpha);
    const ScreenPair before=image(p->current)->seeker_mark,after=image(&p->saved)->seeker_mark;
    const int tracking=before.x>0 && after.x>0;
    const int16_t seeker[]={tracking?(int16_t)blend(before.x,after.x,alpha):after.x,tracking?(int16_t)blend(before.y,after.y,alpha):after.y};
    native_game_image.seeker_mark=(ScreenPair){seeker[0],seeker[1]};
    const int16_t *old_seeker=native_hud_seeker_bind(seeker);
    const int drawn=(world==3?native_flight_draw_terrain(game,wide):world==4?native_flight_draw_canvas(game,wide):
        world==2?native_flight_draw_world_tile(game,x,y):!centre?native_flight_draw_tile(game,x):
        native_flight_draw_presentation(game,native_game_image.stream_skip,p))==NATIVE_FLIGHT_COMPLETE;
    native_hud_seeker_bind(old_seeker);
    if(drawn) {
        if(centre) p->hud_valid=1;
        game->displayed_page=drawing_page();
        if(world!=3 && world!=4) {
            if(region) native_display_read_region(game,region);else native_display_read_pixels(game);
        }
        ++p->draws;
    }
    end_draw(p,game,retained);
    if(drawn && centre) native_presentation_text_overlay(p,game,p->work.indices,320,0,0);
    return drawn?&p->work:game;
}
const NativeFrontend *native_presentation_draw(NativePresentation *p,NativeFrontend *g,uint64_t t) {return draw(p,g,t,0,0,0,NULL,NULL);}
const NativeFrontend *native_presentation_held(NativePresentation *p,NativeFrontend *g) {return draw(p,g,p->current_us,0,0,DRAW_HELD,NULL,NULL);}
const NativeFrontend *native_presentation_tile(NativePresentation *p,NativeFrontend *g,uint64_t t,int x) {return draw(p,g,t,x,0,x!=0,NULL,NULL);}
const NativeFrontend *native_presentation_world_tile(NativePresentation *p,NativeFrontend *g,uint64_t t,int x,int y,const NativePixelRegion *r) {return draw(p,g,t,x,y,2,r,NULL);}
const NativeFrontend *native_presentation_terrain(NativePresentation *p,NativeFrontend *g,uint64_t t,struct NativeWidescreen *w) {return draw(p,g,t,0,0,3,NULL,w);}
const NativeFrontend *native_presentation_canvas(NativePresentation *p,NativeFrontend *g,uint64_t t,struct NativeWidescreen *w) {return draw(p,g,t,0,0,4,NULL,w);}
const NativeFrontend *native_presentation_hud(NativePresentation *p,NativeFrontend *g,unsigned background) {return native_presentation_overlay(p,g,background,NATIVE_HUD_CANONICAL);}
void native_text_coverage_begin(NativeTextCoverage *coverage,int clear) {
    if(clear) memset(coverage,0,sizeof *coverage);
    memcpy(coverage->planes,native_game_image.page_plane_table->plane,sizeof coverage->planes);
    native_text_coverage_bind(coverage);
}
const NativeFrontend *native_presentation_overlay(NativePresentation *p,NativeFrontend *game,unsigned background,enum NativeHudOverlay mode) {
    if(!p->hud_valid) return game;
    const uint16_t retained=begin_draw(p,game,&p->hud_source);
    native_model_retain_result(p->hud_retained);
    native_hud_present_redraw(mode==NATIVE_HUD_ORIGINAL);
    if(mode==NATIVE_HUD_CANONICAL) native_game_image.span_origin=native_game_image.span_origin_y=0;
    else if(mode==NATIVE_HUD_FIXED) native_game_image.redraw_first=0;
    native_text_coverage_begin(&p->hud_text,1);
    for(unsigned plane=0;plane<4;++plane)
        memset(native_game_image.page_plane_table->plane[plane],background&(1u<<(3-plane))?0xff:0,40*200);
    const int16_t seeker[]={native_game_image.seeker_mark.x,native_game_image.seeker_mark.y};
    const int16_t *old_seeker=native_hud_seeker_bind(seeker);
    NativeSimulationTime *time=native_simulation_time_bind(&game->simulation_time);
    NativeInputReturn result=mode==NATIVE_HUD_EXTENDED?native_hud_draw_extended(native_game_image.stream_skip):native_hud_draw(native_game_image.stream_skip);
    native_simulation_time_bind(time);native_hud_seeker_bind(old_seeker);
    if(mode!=NATIVE_HUD_CANONICAL) {
        result=native_frame_selection_cleanup(result);result=native_frame_grid_and_markers(result);native_frame_scene_labels(result);
    }
    native_text_coverage_bind(NULL);
    game->displayed_page=drawing_page();native_display_read_pixels(game);
    end_draw(p,game,retained);
    return &p->work;
}
