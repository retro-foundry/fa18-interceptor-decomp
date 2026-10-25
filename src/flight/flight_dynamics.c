#include "math/integer.h"
/* Complete indexed record dynamics, scene motion and region dispatch owners.
 * The original instructions and children, not a physics model, are authority. */
#include "flight/flight_dynamics.h"
#include "flight/flight_recorder.h"
#include "flight/record_steering.h"
#include "math/fixed_math.h"
#include "flight/simulation_time.h"
#include "flight/frame_layouts.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"
#include "flight/autopilot_targets.h"
#include "render/plane_tests.h"
#include "game/stream.h"
#include "world/placement_records.h"
void update_dynamics_record_matrix(const RecordMatrixInput *input, RecordMatrixResult *result,
                                   RecordMatrixSideHook side_hook, void *context) {
    update_record_matrix(input, result, side_hook, context);
}
void update_dynamics_record_input(ControlRecord *record, uint32_t incoming) {
    update_flight_input(record, incoming);
}
void update_dynamics_selected_record(IndexedRecordWork *work) {
    update_indexed_record(work);
}
static DynamicsState consume(const DynamicsHooks *h,enum DynamicsChild child,DynamicsState work) {
    if(h && h->consume_values) return h->consume_values(h->context,child,work);
    if(h && h->consume) return h->consume(h->context,child); abort();
}
static DynamicsState restored(const DynamicsHooks *h,DynamicsState w) {
    return h && h->restored?h->restored(h->context):w;
}
static uint32_t low_word(uint32_t old,uint16_t v) { return (old&0xffff0000u)|v; }
static uint32_t low_byte(uint32_t old,uint8_t v) { return (old&0xffffff00u)|v; }
static uint32_t sign_word(uint32_t v) { return (uint32_t)(int32_t)(int16_t)v; }
static uint32_t swapped(uint32_t v) { return (v<<16)|(v>>16); }
static uint32_t asr_long(uint32_t v,unsigned n) { n&=63; return (uint32_t)((int32_t)v>>(n<32?n:31)); }
static uint16_t asr_word(uint32_t v,unsigned n) { n&=63; return (uint16_t)((int16_t)v>>(n<16?n:15)); }
static uint8_t *indexed(const uint8_t *base,uint32_t offset) { return (uint8_t *)base+(int32_t)sign_word(offset); }
/* A word of one of the rate tables: `root` is a table's address, `offset` the byte offset (a signed word) into it. */
static int16_t turn_rate_at(const uint8_t *root,uint32_t offset) {
    return ((const GameWord *)root)[(int16_t)offset/2];
}
/* An entry of the action table, by the signed byte offset the source computes (it has no bounds clamp). */
static uint32_t action_target_at(const uint8_t *root,uint32_t offset) {
    return ((const GameLong *)root)[(int16_t)offset/4];
}
/* A packet pointer, by the signed byte offset (a multiple of four) the source computes; the root is $C4D790. */
static uint32_t descriptor_pointer_at(uint32_t offset) { return (uint32_t)(uintptr_t)native_game_image.descriptor_pointers[(int16_t)offset/4]; }
static void word(const DynamicsHooks *h,uint16_t *a,uint16_t v) { *a = v; }
static void longword(const DynamicsHooks *h,uint32_t *a,uint32_t v) { *a = v; }
static int test_byte(const DynamicsHooks *h,const uint8_t *a) { return *a!=0; }
static int test_word(const DynamicsHooks *h,const uint16_t *a) { return *a!=0; }
static int bit(const DynamicsHooks *h,const uint8_t *a,unsigned b) { b&=7; return (*a&(1u<<b))!=0; }
static int change_bit(const DynamicsHooks *h,uint8_t *a,unsigned b,int set) {
    uint8_t old=*a; b&=7; *a=(uint8_t)(set?(uint8_t)(old|(1u<<b)):(uint8_t)(old&~(1u<<b)));
    return (old&(1u<<b))!=0;
}
static void or_word(const DynamicsHooks *h,uint16_t *a,uint16_t mask) { *a |= mask; }
static void or_long(const DynamicsHooks *h,uint32_t *a,uint32_t mask) { *a |= mask; }
static void add_byte(const DynamicsHooks *h,uint8_t *a,uint8_t v) { *a = (uint8_t)(*a+v); }
static void add_word(const DynamicsHooks *h,uint16_t *a,uint16_t v) { *a = (uint16_t)(*a+v); }
static void add_long(const DynamicsHooks *h,uint32_t *a,uint32_t v) { *a += v; }
static int32_t sub_word(const DynamicsHooks *h,uint16_t *a,uint16_t v) { uint16_t old=*a; *a = (uint16_t)(old-v); return (int32_t)(int16_t)old-(int16_t)v; }
static void sub_long(const DynamicsHooks *h,uint32_t *a,uint32_t v) { *a -= v; }
static void undo_record_motion(const DynamicsHooks *h,uint32_t *a,uint32_t v) {
    *a -= (uint32_t)native_simulation_applied(a,(int32_t)v);
}
static int decrement(uint32_t *v,enum DynamicsValue id,const DynamicsHooks *h) {
    *v=low_word(*v,(uint16_t)(*v-1)); return (uint16_t)*v!=0xffff;
}
static void load_words(DynamicsState *w,uint8_t *a,uint16_t mask,int advance,const DynamicsHooks *h) {
    uint32_t *values[]={&w->primary,&w->detail,&w->x,&w->y,&w->z,&w->rate_x,&w->rate_y,&w->rate_z};
    unsigned i; const uint8_t *next=a;
    for(i=0;i<8;++i) if(mask&(1u<<i)) { *values[i]=sign_word(*(const uint16_t *)next); next+=2; }

    if(advance==2) w->geometry=(uint8_t *)next; else if(advance==4) w->table=(uint8_t *)next;
}
static void load_longs(DynamicsState *w,uint8_t *a,uint16_t mask,const DynamicsHooks *h) {
    uint32_t *values[]={&w->primary,&w->detail,&w->x,&w->y,&w->z,&w->rate_x,&w->rate_y,&w->rate_z}; unsigned i; const uint8_t *next=a;
    for(i=0;i<8;++i) if(mask&(1u<<i)) { *values[i]=*(const uint32_t *)next; next+=4; }
}
static void store_values(DynamicsState w,uint8_t *a,uint16_t mask,int wide,const DynamicsHooks *h) {
    uint32_t values[]={w.primary,w.detail,w.x,w.y,w.z,w.rate_x,w.rate_y,w.rate_z}; unsigned i; uint8_t *next=a;
    for(i=0;i<8;++i) if(mask&(1u<<i)) {
        if(wide) *(uint32_t *)next=values[i]; else *(uint16_t *)next=(uint16_t)values[i]; next+=wide?4:2; }

}
static DynamicsState geometry_table(DynamicsState w,uint32_t offset,const DynamicsHooks *h) {
    w.table=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.view_parameter_table))); w.table=indexed(w.table,view_parameter_word((int16_t)offset)); return w;
}
static DynamicsState restore_rates(DynamicsState w,DynamicsState saved,const DynamicsHooks *h) {
w.rate_x=saved.rate_x; w.rate_y=saved.rate_y; w.rate_z=saved.rate_z; w.record= saved.record; return restored(h,w);
}
static DynamicsState publish_record_coordinates(DynamicsState w,const DynamicsHooks *h) {
    { unsigned n_=(unsigned)(8); w.x=asr_long(w.x,n_); } { unsigned n_=(unsigned)(8); w.y=asr_long(w.y,n_); } { unsigned n_=(unsigned)(8); w.z=asr_long(w.z,n_); }
    (w.record->u0A.s0A.x_fraction = (uint16_t)w.x); (w.record->z_fraction = (uint16_t)w.z); (w.record->height = w.y); return w;
}
static DynamicsState record_cell(DynamicsState w,const DynamicsHooks *h) {
    w.x=swapped(w.x); w.x=(w.x<<(4))|(w.x>>(32-(4))); w.z=swapped(w.z); w.z=(w.z<<(4))|(w.z>>(32-(4)));
    { uint16_t n_=(uint16_t)(3); w.x=low_word(w.x,(uint16_t)(w.x-n_)); } w.x=low_word(w.x,(uint16_t)(0u-w.x)); { uint16_t n_=(uint16_t)(3); w.z=low_word(w.z,(uint16_t)(w.z-n_)); } w.z=low_word(w.z,(uint16_t)(0u-w.z)); { uint16_t n_=(uint16_t)(w.z); w.z=low_word(w.z,(uint16_t)(w.z+n_)); } { uint16_t n_=(uint16_t)(w.z); w.z=low_word(w.z,(uint16_t)(w.z+n_)); } { uint16_t n_=(uint16_t)(w.x); w.z=low_word(w.z,(uint16_t)(w.z+n_)); } return w;
}
int advance_record_dynamics(RecordDynamicsFrame *f,const DynamicsHooks *h) {
#define DYNAMICS_WAIT(selected,next) do { f->work=w; f->saved=saved; f->saved_record=saved_record; f->saved_root=saved_root; f->child=selected; f->phase=next; return 0; } while(0)

    DynamicsState w=f->work,saved=f->saved; ControlRecord *saved_record=f->saved_record;
 uint8_t *saved_root=f->saved_root; int32_t signed_value; uint8_t old_byte,code;
    switch(f->phase) {
    case DYNAMICS_BEGIN: break;
    case DYNAMICS_AFTER_CELL: goto resume_cell;
    case DYNAMICS_AFTER_ZONE: goto resume_zone;
    case DYNAMICS_AFTER_ACTION: goto resume_action;
    case DYNAMICS_AFTER_CONTROLS: goto resume_controls;
    case DYNAMICS_AFTER_DESCENT: goto resume_descent;
    case DYNAMICS_AFTER_ALERT: goto resume_alert;
    case DYNAMICS_AFTER_SELECTOR: goto resume_selector;
    case DYNAMICS_AFTER_MATRIX: goto resume_matrix;
    case DYNAMICS_AFTER_ROOT: goto resume_root;
    case DYNAMICS_AFTER_CANDIDATE: goto resume_candidate;
    case DYNAMICS_AFTER_SOUND: goto resume_sound;
    case DYNAMICS_AFTER_MESSAGE: goto resume_message;
    case DYNAMICS_AFTER_FAULT: goto resume_fault;
    case DYNAMICS_AFTER_PROJECTION: goto resume_projection;
    case DYNAMICS_AFTER_REGION: goto resume_region;
    case DYNAMICS_AFTER_SLOT: goto resume_slot;
    case DYNAMICS_AFTER_TIMER: goto resume_timer;
    case DYNAMICS_COMPLETE: return 1;
    default: abort();
    }
    w.primary=(uint32_t)(0);
    if((native_game_image.u59B4.stream_mode != 0)) {
        w.primary=low_byte(w.primary,(uint8_t)(w.primary|(native_game_image.context_aux)));
        if((uint8_t)w.primary) {
            if(!((w.record->u00.s00.u00.s00.flags & (1u << 6)) != 0)) goto complete;
            load_words(&w,(uint8_t *)w.record+102,0xe0,-1,h); saved_record=w.record; saved_root=w.root;
            DYNAMICS_WAIT(DY_CELL_MATRIX,DYNAMICS_AFTER_CELL);
resume_cell: ((void)0); w.record=saved_record; w.root=saved_root; w=restored(h,w);
            w.x=low_word(w.x,(uint16_t)(((uint16_t)w.record->u0A.s0A.x_fraction))); w.z=low_word(w.z,(uint16_t)(((uint16_t)w.record->z_fraction))); w.x=sign_word(w.x); w.z=sign_word(w.z); w=record_cell(w,h); (w.record->u0A.s0A.f0Ab = (uint8_t)w.z); goto complete;
        }
    }
    w.primary=low_byte(w.primary,(uint8_t)(w.primary|(native_game_image.post_input_event))); if((uint8_t)w.primary) goto complete;
    if((native_game_image.u59B4.stream_mode != 0)) {
        w.primary=low_word(w.primary,(uint16_t)(native_game_image.u58DA.stream_skip)); w.primary=low_word(w.primary,(uint16_t)(w.primary&(31))); 
        if((uint16_t)w.primary==native_game_image.u59B4.stream_mode) { DYNAMICS_WAIT(DY_SELECTED_RECORD,DYNAMICS_AFTER_ZONE); }
resume_zone:;
    } else if(!(native_game_image.context_select != 0)) goto control_gates;
    w.primary=low_word(w.primary,(uint16_t)(w.record->u00.s00.u00.head)); w.detail=low_word(w.detail,(uint16_t)(w.primary)); w.primary=low_word(w.primary,(uint16_t)(w.primary&(0x400)));
    if((uint16_t)w.primary) {
        uint16_t timer=w.record->maneuver_timer;
        if((int16_t)timer>0) goto clear_expiry;
        w.record->u00.s00.u00.head &= (uint16_t)(0xfbff); w.x=low_byte(w.x,(uint8_t)(w.record->object_type)); if((uint8_t)w.x==21) goto expire;
        w.x=low_byte(w.x,(uint8_t)(w.x&(240))); if(!(uint8_t)w.x) goto expire;
        if((uint8_t)w.x==16 && !((w.record->u00.s00.u00.s00.flags & (1u << 3)) != 0) && !((w.record->u00.s00.u02.s02.f03 & (1u << 7)) != 0)) add_byte(h,&native_game_image.scene_dispatch_aux,1);
        if((native_game_image.u59B4.stream_mode != 0) && !((w.record->u00.s00.u02.s02.f03 & (1u << 7)) != 0) && !(w.record->u00.s00.u00.s00.f00b & (1u << 7))) goto clear_expiry;
expire:
        w.record->u00.s00.u00.head &= (uint16_t)(0xffbf); (w.record->maneuver_timer = 20); w.record->u00.s00.u00.s00.f00b &= (uint8_t)~(1u << 6); w.record->u00.s00.u00.head &= (uint16_t)(0xdfff); goto record_timer;
clear_expiry:
        w.record->u00.s00.u00.head &= (uint16_t)(0xdfff);
    }
    w.primary=low_word(w.primary,(uint16_t)(w.detail)); w.detail=low_word(w.detail,(uint16_t)(w.detail&(0x1000))); if((uint16_t)w.detail) goto control_gates;
    w.primary=low_word(w.primary,(uint16_t)(w.primary&(0x100))); if(!(uint16_t)w.primary) goto zero_rates;
control_gates:
    if(((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0) && !(w.record->u04.s04.u04.s04.kind != 0)) { w.record->u00.s00.u02.s02.f03 |= (uint8_t)(1u << 4); goto record_controls; }
    w.primary=low_word(w.primary,(uint16_t)(native_game_image.u58CC.cockpit_flags)); w.primary=low_word(w.primary,(uint16_t)(w.primary&(64))); if(!(uint16_t)w.primary) goto matrix;
    if((native_game_image.u59B4.stream_mode != 0)) { DYNAMICS_WAIT(DY_RECORD_ACTION,DYNAMICS_AFTER_ACTION); }
resume_action:
record_controls:
    DYNAMICS_WAIT(DY_RECORD_CONTROLS,DYNAMICS_AFTER_CONTROLS);
resume_controls: if((native_game_image.u59B4.stream_mode != 0)) goto record_warning;
    w.primary=(uint32_t)(w.record->f42);
    if((int32_t)w.primary<0) {
        w.primary=0u-w.primary; if(((w.record->status & (1u << 1)) != 0)) goto action_warning;
        if(((int16_t)w.record->u66.s66.angle_x)>0x3840) goto height_warning;
        if(((int16_t)w.record->u66.s66.angle_x)<0x1e0) goto height_warning;
        w.primary<<=(4); if((int32_t)w.primary<w.record->position_y) goto height_warning;
warning_nine:
        if(((w.record->u00.s00.u02.s02.f03 & (1u << 7)) != 0)) goto record_warning;
        if(native_game_image.message_code==0x9c06) goto record_warning;
        or_long(h,&native_game_image.u5B54.event_bits,128); w.primary=low_word(w.primary,(uint16_t)(0x9c06)); goto descent_alert;
    }
height_warning:
    
    if(((int16_t)w.record->angle_z)>0x3840) { if(((int16_t)w.record->angle_z)>0x6bd0) goto record_warning; }
    else { if(((int16_t)w.record->angle_z)<0x4b0) goto record_warning; }
    if(w.record->position_y<=0x1800) goto warning_nine; goto record_warning;
action_warning:
    w.detail=low_byte(w.detail,(uint8_t)(w.record->f7C)); w.detail=low_byte(w.detail,(uint8_t)(w.detail&(15))); if((uint8_t)w.detail) goto record_warning;
    w.primary<<=(6); if((int32_t)w.primary<w.record->position_y) goto record_warning;
    if(native_game_image.message_code==0xd02a) goto record_warning;
    or_long(h,&native_game_image.u5B54.event_bits,64); w.primary=low_word(w.primary,(uint16_t)(0xd02a));
descent_alert:
    DYNAMICS_WAIT(DY_DESCENT_ALERT,DYNAMICS_AFTER_DESCENT);
resume_descent: goto matrix;
record_warning:
    w.primary=low_word(w.primary,(uint16_t)(native_game_image.u59B4.stream_mode)); 
    if((uint16_t)w.primary==native_game_image.target_record && !(native_game_image.context_select != 0) && ((w.record->u00.s00.u02.s02.f03 & (1u << 0)) != 0)) {
        
        if(native_game_image.message_code!=0xd00a) { w.primary=low_word(w.primary,(uint16_t)(0xd00a)); DYNAMICS_WAIT(DY_RECORD_ALERT,DYNAMICS_AFTER_ALERT);
resume_alert: or_long(h,&native_game_image.u5B54.event_bits,128); }
    }
    if(!((w.record->status & (1u << 1)) != 0)) {
        w.primary=low_byte(w.primary,(uint8_t)(w.record->object_type)); w.primary=low_byte(w.primary,(uint8_t)(w.primary&(240))); 
        if((uint8_t)w.primary==16 && (w.record->u00.s00.u00.s00.f00b & (1u << 4))) {
            saved_record=w.record; DYNAMICS_WAIT(DY_RECORD_SELECTOR,DYNAMICS_AFTER_SELECTOR);
resume_selector:
            ((void)0); w.record=saved_record; w=restored(h,w);
        }
    }
matrix:
    w.primary=low_byte(w.primary,(uint8_t)(w.record->object_type)); w.primary=low_byte(w.primary,(uint8_t)(w.primary&(240))); 
    if((uint8_t)w.primary==48 || !(w.record->u00.s00.u00.s00.f00b & (1u << 7))) {
        saved_record=w.record; DYNAMICS_WAIT(DY_RECORD_MATRIX,DYNAMICS_AFTER_MATRIX);
resume_matrix:
        ((void)0); w.record=saved_record; w=restored(h,w);
    }
    if(!(native_game_image.u59B4.stream_mode != 0)) goto root_flight;
    w.rate_x=low_word(w.rate_x,(uint16_t)(((uint16_t)w.record->f96))); w.rate_y=low_word(w.rate_y,(uint16_t)(((uint16_t)w.record->f9C))); w.rate_z=low_word(w.rate_z,(uint16_t)(((uint16_t)w.record->fA2))); { unsigned n_=(unsigned)(2); w.rate_x=low_word(w.rate_x,asr_word(w.rate_x,n_)); } { unsigned n_=(unsigned)(2); w.rate_y=low_word(w.rate_y,asr_word(w.rate_y,n_)); } { unsigned n_=(unsigned)(2); w.rate_z=low_word(w.rate_z,asr_word(w.rate_z,n_)); }
    w.primary=low_word(w.primary,(uint16_t)(w.record->u00.s00.u00.head)); w.primary=low_word(w.primary,(uint16_t)(w.primary&(256))); if((uint16_t)w.primary) { w.record->u00.s00.u00.head &= (uint16_t)(0xfeff); goto zero_rates; }
    w.primary=low_byte(w.primary,(uint8_t)(w.record->object_type)); w.primary=low_byte(w.primary,(uint8_t)(w.primary&(240))); if((uint8_t)w.primary!=48) goto root_flight;
    w.z=(uint32_t)(((uint32_t)w.record->position_y));
    const int32_t vertical=native_simulation_delta((uint8_t *)(w.record)+24,((int32_t)w.record->f42));
    signed_value=native_add_sign32((int32_t)w.z,vertical); { uint32_t n_=(uint32_t)((uint32_t)vertical); w.z+=n_; }
    if(signed_value<=0 || !w.z) { w.record->u00.s00.u00.s00.f00b |= (uint8_t)(1u << 7); w.z=(uint32_t)(0); }
    (w.record->position_y = w.z); load_longs(&w,(uint8_t *)w.record+62,0xe0,h); if((w.record->u00.s00.u00.s00.f00b & (1u << 7))) goto record_timer; goto integrate;
zero_rates:
    w.rate_x=(uint32_t)(0); w.rate_y=(uint32_t)(0); w.rate_z=(uint32_t)(0); goto publish;
root_flight:
    w.primary=low_word(w.primary,(uint16_t)(native_game_image.u58CC.cockpit_flags)); w.primary=low_word(w.primary,(uint16_t)(w.primary&(64)));
    if(!(uint16_t)w.primary) { w.rate_x=(uint32_t)(0); w.rate_y=(uint32_t)(0); w.rate_z=(uint32_t)(0); }
    else {
        saved_record=w.record; DYNAMICS_WAIT(DY_ROOT_FLIGHT,DYNAMICS_AFTER_ROOT);
resume_root:
        ((void)0); w.record=saved_record; w=restored(h,w); load_longs(&w,(uint8_t *)w.record+62,0xe0,h);
        if((w.record->object_type&0xf0)==0) {
            w.rate_x=(uint32_t)native_simulation_velocity_motion((uint8_t *)(w.record)+62,(int32_t)w.rate_x);
            /* A filtered velocity can cross zero in the air while its
             * jointly integrated motion is nonzero. Only ground contact
             * makes C149BE's cleared Y rate cancel that motion. */
            if(w.rate_y || !(w.record->u00.s00.u02.f02w&0x80u))
                w.rate_y=(uint32_t)native_simulation_velocity_motion((uint8_t *)(w.record)+66,(int32_t)w.rate_y);
            w.rate_z=(uint32_t)native_simulation_velocity_motion((uint8_t *)(w.record)+70,(int32_t)w.rate_z);
        }
    }
integrate:
    if(!(w.record->u00.s00.u00.s00.f00b & (1u << 4))) { saved=w; goto action_decay; }
    w.primary=(uint32_t)(0x1fffffffu); w.x=(uint32_t)(w.record->u14.position_x); w.z=(uint32_t)(w.record->position_z);
    const int32_t motion_x=native_simulation_delta((uint8_t *)(w.record)+20,(int32_t)w.rate_x);
    const int32_t motion_z=native_simulation_delta((uint8_t *)(w.record)+28,(int32_t)w.rate_z);
    signed_value=native_add_sign32((int32_t)w.x,motion_x); { uint32_t n_=(uint32_t)((uint32_t)motion_x); w.x+=n_; }
    if(signed_value<0) w.z=(uint32_t)(0); /* The source clears Z here, leaving the negative X value. */
    else { if((int32_t)w.x>(int32_t)w.primary) w.x=(uint32_t)(w.primary); }
    signed_value=native_add_sign32((int32_t)w.z,motion_z); { uint32_t n_=(uint32_t)((uint32_t)motion_z); w.z+=n_; }
    if(signed_value<0) w.z=(uint32_t)(0); else { if((int32_t)w.z>(int32_t)w.primary) w.z=(uint32_t)(w.primary); }
    (w.record->u14.position_x = w.x); (w.record->position_z = w.z); if(w.record->object_type==21) (w.record->position_y = 0xb000);
publish:
    saved=w; w.y=(uint32_t)(((uint32_t)w.record->position_y)); w.rate_y=(uint32_t)(0);
    w.primary=(uint32_t)(w.record->u14.position_x); w.x=(uint32_t)(w.primary); w.x&=(0x3fffff); w.detail=(uint32_t)(w.record->position_z); w.z=(uint32_t)(w.detail); w.z&=(0x3fffff);
    w.primary=swapped(w.primary); { unsigned n_=(unsigned)(6); w.primary=low_word(w.primary,asr_word(w.primary,n_)); } if((uint16_t)w.primary!=w.record->u04.s04.u06.s06.u06.cell_x) { (w.record->u04.s04.u06.s06.u06.cell_x = (uint16_t)w.primary); w.rate_y=(uint32_t)(0xffffffffu); }
    w.detail=swapped(w.detail); { unsigned n_=(unsigned)(6); w.detail=low_word(w.detail,asr_word(w.detail,n_)); } if((uint16_t)w.detail!=w.record->u04.s04.u06.s06.u08.cell_z) { (w.record->u04.s04.u06.s06.u08.cell_z = (uint16_t)w.detail); w.rate_y=(uint32_t)(0xffffffffu); }
if((uint8_t)w.rate_y) native_game_image.update_mask = (uint8_t)((uint8_t)w.rate_y);
    w=publish_record_coordinates(w,h); w.x=swapped(w.x); w.x=(w.x<<(4))|(w.x>>(32-(4))); w.z=swapped(w.z); w.z=(w.z<<(4))|(w.z>>(32-(4))); w.rate_x=low_word(w.rate_x,(uint16_t)(w.x)); w.rate_z=low_word(w.rate_z,(uint16_t)(w.z));
    { uint16_t n_=(uint16_t)(3); w.x=low_word(w.x,(uint16_t)(w.x-n_)); } w.x=low_word(w.x,(uint16_t)(0u-w.x)); { uint16_t n_=(uint16_t)(3); w.z=low_word(w.z,(uint16_t)(w.z-n_)); } w.z=low_word(w.z,(uint16_t)(0u-w.z)); { uint16_t n_=(uint16_t)(w.z); w.z=low_word(w.z,(uint16_t)(w.z+n_)); } { uint16_t n_=(uint16_t)(w.z); w.z=low_word(w.z,(uint16_t)(w.z+n_)); } { uint16_t n_=(uint16_t)(w.x); w.z=low_word(w.z,(uint16_t)(w.z+n_)); }
    if((uint8_t)w.z==w.record->u0A.s0A.f0Ab) goto action_decay; (w.record->u0A.s0A.f0Ab = (uint8_t)w.z);
    w.primary=low_word(w.primary,(uint16_t)(w.record->u04.s04.u06.s06.u06.cell_x)); signed_value=(int16_t)w.primary-((int16_t)native_game_image.grid_origin_x); { uint16_t n_=(uint16_t)(native_game_image.grid_origin_x); w.primary=low_word(w.primary,(uint16_t)(w.primary-n_)); } if(signed_value<0) w.primary=low_word(w.primary,(uint16_t)(0u-w.primary));
    if((int16_t)w.primary>2) goto action_decay;
    w.primary=low_word(w.primary,(uint16_t)(w.record->u04.s04.u06.s06.u08.cell_z)); signed_value=(int16_t)w.primary-((int16_t)native_game_image.grid_origin_z); { uint16_t n_=(uint16_t)(native_game_image.grid_origin_z); w.primary=low_word(w.primary,(uint16_t)(w.primary-n_)); } if(signed_value<0) w.primary=low_word(w.primary,(uint16_t)(0u-w.primary));
    if((int16_t)w.primary>2) goto action_decay;
    native_game_image.update_mask = (uint8_t)(255); w.rate_x=low_word(w.rate_x,(uint16_t)w.rate_x>>(2)); w.rate_z=low_word(w.rate_z,(uint16_t)w.rate_z>>(2)); { uint16_t n_=(uint16_t)(3); w.rate_x=low_word(w.rate_x,(uint16_t)(w.rate_x-n_)); } w.rate_x=low_word(w.rate_x,(uint16_t)(0u-w.rate_x)); { uint16_t n_=(uint16_t)(3); w.rate_z=low_word(w.rate_z,(uint16_t)(w.rate_z-n_)); } w.rate_z=low_word(w.rate_z,(uint16_t)(0u-w.rate_z)); { uint16_t n_=(uint16_t)(w.rate_z); w.rate_z=low_word(w.rate_z,(uint16_t)(w.rate_z+n_)); } { uint16_t n_=(uint16_t)(w.rate_z); w.rate_z=low_word(w.rate_z,(uint16_t)(w.rate_z+n_)); } { uint16_t n_=(uint16_t)(w.rate_x); w.rate_z=low_word(w.rate_z,(uint16_t)(w.rate_z+n_)); } (w.record->u0A.s0A.f0B = (uint8_t)w.rate_z);
action_decay:
    w.primary=low_byte(w.primary,(uint8_t)(w.record->f7C)); w.detail=low_byte(w.detail,(uint8_t)(w.primary)); w.detail=low_byte(w.detail,(uint8_t)(w.detail&(240))); w.primary=low_byte(w.primary,(uint8_t)(w.primary&(15)));
    if((uint8_t)w.primary) {
        
        if((int8_t)w.primary>6) { { uint8_t n_=(uint8_t)(1); w.primary=low_byte(w.primary,(uint8_t)(w.primary-n_)); } if((int8_t)w.primary>6) goto store_action; w.primary=(uint32_t)(0); }
        { uint8_t n_=(uint8_t)(1); w.primary=low_byte(w.primary,(uint8_t)(w.primary+n_)); } 
        if((int8_t)w.primary>6) { if(!((w.record->u00.s00.u02.s02.f03 & (1u << 5)) != 0)) { uint8_t n_=(uint8_t)(1); w.primary=low_byte(w.primary,(uint8_t)(w.primary-n_)); } else { w.primary=low_byte(w.primary,(uint8_t)(0)); (w.record->u00.s00.u02.f02w &= 0xffdf); } }
store_action:
        w.primary=low_byte(w.primary,(uint8_t)(w.primary|(w.detail))); (w.record->f7C = (uint8_t)w.primary);
    }
    w.primary=low_byte(w.primary,(uint8_t)(w.detail)); w.primary=low_byte(w.primary,(uint8_t)(w.primary&(15)));
    if((int8_t)w.detail>0) { uint8_t n_=(uint8_t)(16); w.detail=low_byte(w.detail,(uint8_t)(w.detail-n_)); }
    else if((int8_t)w.detail<0) {
        old_byte=(uint8_t)w.detail; w.detail&=~128u; if((int8_t)w.detail>=96) goto view_decay;
        { uint8_t n_=(uint8_t)(16); w.detail=low_byte(w.detail,(uint8_t)(w.detail+n_)); } old_byte=(uint8_t)w.detail; w.detail|=128;
    } else goto view_decay;
    w.detail=low_byte(w.detail,(uint8_t)(w.detail|(w.primary))); (w.record->f7C = (uint8_t)w.detail); native_game_image.bar_redraws_d = (uint8_t)(3);
view_decay:
    if(!(native_game_image.script_record != 0)) {
        w.detail=low_byte(w.detail,(uint8_t)(native_game_image.script_count));
        if((int8_t)w.detail>0) { uint8_t n_=(uint8_t)(1); w.detail=low_byte(w.detail,(uint8_t)(w.detail-n_)); }
        else if((int8_t)w.detail<0) {
            old_byte=(uint8_t)w.detail; w.detail&=~128u; if((int8_t)w.detail>=5) goto candidate;
            { uint8_t n_=(uint8_t)(1); w.detail=low_byte(w.detail,(uint8_t)(w.detail+n_)); } old_byte=(uint8_t)w.detail; w.detail|=128;
        } else goto candidate;
        native_game_image.script_count = (uint8_t)((uint8_t)w.detail);
    }
candidate:
    if((w.record->u00.s00.u00.s00.f00b & (1u << 2))) { w=restore_rates(w,saved,h); goto record_timer; }
    load_longs(&w,(uint8_t *)w.record+20,0x1c,h); w.rate_x=saved.rate_x; w.rate_y=saved.rate_y; w.rate_z=saved.rate_z; w=restored(h,w);
    /* C26322/C26EBE receives a point, rather than two segment endpoints.
     * C149BE can clamp Y and clear its stored rate after scaling an attempted
     * descent. That discarded increment must not lift the query off the deck. */
    { uint32_t n_=(uint32_t)(native_simulation_applied((uint8_t *)(w.record)+20,(int32_t)w.rate_x)); w.x-=n_; }
    { uint32_t n_=(uint32_t)(w.rate_y?native_simulation_applied((uint8_t *)(w.record)+24,(int32_t)w.rate_y):0); w.y-=n_; }
    { uint32_t n_=(uint32_t)(native_simulation_applied((uint8_t *)(w.record)+28,(int32_t)w.rate_z)); w.z-=n_; }
    DYNAMICS_WAIT(DY_MOTION_CANDIDATE,DYNAMICS_AFTER_CANDIDATE);
resume_candidate: w=restore_rates(w,saved,h);
    if(w.child_equal) goto no_collision;
    w.detail=low_word(w.detail,(uint16_t)(native_game_image.u59B4.stream_mode));
    if(w.primary&32) { (w.record->u56.f56l = 0); (w.record->f5A = 0); }
    if((uint16_t)w.primary==16) goto collision_position; if((uint16_t)w.primary!=32) goto collision_position;
    w.x=low_byte(w.x,(uint8_t)(w.record->object_type)); w.x=low_byte(w.x,(uint8_t)(w.x&(240))); if(!(uint8_t)w.x) goto collision_position;
    w.x=low_byte(w.x,(uint8_t)(w.record->object_type)); w.x=low_byte(w.x,(uint8_t)(w.x&(240))); 
    if(!(uint8_t)w.x) { w.x=(uint32_t)(w.rate_x); w.y=(uint32_t)(w.rate_y); w.z=(uint32_t)(w.rate_z); { unsigned n_=(unsigned)(2); w.x=asr_long(w.x,n_); } { unsigned n_=(unsigned)(2); w.y=asr_long(w.y,n_); } { unsigned n_=(unsigned)(2); w.z=asr_long(w.z,n_); } { uint32_t n_=(uint32_t)(w.x); w.rate_x-=n_; } { uint32_t n_=(uint32_t)(w.y); w.rate_y-=n_; } { uint32_t n_=(uint32_t)(w.z); w.rate_z-=n_; } }
    if(!((w.record->u00.s00.u02.s02.f03 & (1u << 7)) != 0)) undo_record_motion(h,(uint32_t *)((uint8_t *)w.record+24),w.rate_y);
    undo_record_motion(h,(uint32_t *)((uint8_t *)w.record+20),w.rate_x); undo_record_motion(h,(uint32_t *)((uint8_t *)w.record+28),w.rate_z);
collision_position:
    load_longs(&w,(uint8_t *)w.record+20,0x1c,h); w.x&=(0x3fffff); w.z&=(0x3fffff); w=publish_record_coordinates(w,h); w.x=low_word(w.x,(uint16_t)(w.record->speed));
if((uint16_t)w.detail) goto collision_class;
    w.y=low_byte(w.y,(uint8_t)(w.record->f7C)); w.y=low_byte(w.y,(uint8_t)(w.y&(15))); if((uint8_t)w.y) goto collision_status;
if(w.primary&16) { w.record->u00.s00.u02.s02.f03 |= (uint8_t)(1u << 7); goto collision_speed; }
    if(!test_byte(h,&native_game_image.menu_context_flag)) goto record_timer; if((int16_t)w.primary>32) goto collision_speed;
    if(change_bit(h,&w.record->u00.s00.u00.s00.f00b,7,1)) goto collision_speed; if((int16_t)w.x>960) goto collision_speed;
if(!(w.primary&32)) goto collision_speed;
    saved_record=w.record; 
    DYNAMICS_WAIT(DY_COLLISION_SOUND,DYNAMICS_AFTER_SOUND);
resume_sound: ((void)0); w.record=saved_record; w=restored(h,w);
collision_speed:
    w.record->u00.s00.u00.s00.f00b |= (uint8_t)(1u << 7); if((int16_t)w.x<=960 || (native_game_image.player_flags_b != 0)) goto record_timer;
if(!(w.primary&64)) goto collision_damage;
    if(!bit(h,&native_game_image.u58DA.s58DA.display_force,0)) {
        w.detail=low_byte(w.detail,(uint8_t)(native_game_image.command_flare_timer)); w.detail=low_byte(w.detail,(uint8_t)(w.detail|(native_game_image.command_chaff_timer))); if((int8_t)w.detail>0) goto record_timer;
        w.record->status |= (uint8_t)(1u << 1); w.detail=low_word(w.detail,(uint16_t)(0x9014)); or_word(h,&native_game_image.u58CC.cockpit_flags,256);
    } else { w.detail=low_word(w.detail,(uint16_t)(0xd00b)); if(bit(h,&native_game_image.u58DA.s58DA.display_force,1)) w.detail=low_word(w.detail,(uint16_t)(0xd00c)); }
    w.primary=swapped(w.primary); w.primary=low_word(w.primary,(uint16_t)(w.detail)); DYNAMICS_WAIT(DY_COLLISION_MESSAGE,DYNAMICS_AFTER_MESSAGE);
resume_message: w.primary=swapped(w.primary); native_game_image.redraw_keep_state = (uint8_t)(1); goto record_timer;
collision_damage:
    w.record->u00.s00.u00.head |= (uint16_t)(0x200);
    if(!(w.primary&64)) { w.root=native_game_image.mode_table; add_word(h,(uint16_t *)(w.root+70),1); native_game_image.mode_table_changed = (uint8_t)(1); native_game_image.player_phase = (uint8_t)(4); }
    if(!(native_game_image.context_select != 0)) goto record_timer;
collision_class:
    if((uint16_t)w.primary!=64) w.record->u00.s00.u00.s00.f00b |= (uint8_t)(1u << 7);
collision_status:
    if((w.record->u00.s00.u00.s00.f00b & (1u << 2))) { if(((int16_t)w.record->maneuver_timer)<=15) goto record_timer; native_game_image.error_code = (uint16_t)(58); DYNAMICS_WAIT(DY_COLLISION_FAULT,DYNAMICS_AFTER_FAULT);
resume_fault: goto record_timer; }
    w.x=low_byte(w.x,(uint8_t)(w.record->object_type)); w.x=low_byte(w.x,(uint8_t)(w.x&(240))); if((uint8_t)w.x==48 && !(w.record->u00.s00.u00.s00.f00b & (1u << 1))) goto record_timer;
    w.record->status |= (uint8_t)(1u << 1); if((uint16_t)w.primary!=64) w.record->u00.s00.u00.head &= (uint16_t)(0xefff);
    if(!(uint8_t)w.x) goto ground_collision;
    if(w.record->object_type==21) goto mark_expiry;
    if((int16_t)w.primary<64) goto mark_expiry;
    native_game_image.history_record = (uint16_t)(native_game_image.script_record); w.record->u00.s00.u02.s02.f02b |= (uint8_t)(1u << 4); w.record->status |= (uint8_t)(1u << 1); (w.record->u04.s04.u04.s04.kind = 1);
ground_collision:
    if((uint16_t)w.primary==64) { w.record->u00.s00.u00.s00.flags &= (uint8_t)~(1u << 6); native_game_image.update_mask = (uint8_t)(12); goto complete; }
choose_slot:
    w.detail=(uint32_t)(17); if((int16_t)w.primary>=32) goto motion_slot;
    DYNAMICS_WAIT(DY_GROUND_PROJECTION,DYNAMICS_AFTER_PROJECTION);
resume_projection: saved_record=w.record; DYNAMICS_WAIT(DY_REGION_PROBE,DYNAMICS_AFTER_REGION);
resume_region: ((void)0); w.record=saved_record; w=restored(h,w);
    if(((w.record->u04.s04.u04.s04.state & (1u << 1)) != 0)) goto mark_expiry; w.detail=(uint32_t)(0);
motion_slot:
    DYNAMICS_WAIT(DY_MOTION_SLOT,DYNAMICS_AFTER_SLOT);
resume_slot:
mark_expiry:
    w.record->u00.s00.u00.head |= (uint16_t)(0x400); (w.record->maneuver_timer = 15); w.record->u00.s00.u00.s00.f00b |= (uint8_t)(1u << 1); if((native_game_image.u59B4.stream_mode != 0)) w.record->u00.s00.u00.s00.f00b &= (uint8_t)~(1u << 1); goto record_timer;
no_collision:
    if(((w.record->status & (1u << 1)) != 0) && ((w.record->u00.s00.u02.s02.f03 & (1u << 7)) != 0) && !(w.record->u00.s00.u00.s00.f00b & (1u << 2))) { w.record->u00.s00.u00.head &= (uint16_t)(0xefff); goto mark_expiry; }
    w.x=low_byte(w.x,(uint8_t)(w.record->object_type)); w.x=low_byte(w.x,(uint8_t)(w.x&(240))); if((uint8_t)w.x==48) goto record_timer;
    w.record->u00.s00.u00.s00.f00b &= (uint8_t)~(1u << 7); 
    if(!(uint8_t)w.x) { w.primary=(uint32_t)(0); if((w.record->u00.s00.u00.s00.f00b & (1u << 2))) goto request_flag; if(((w.record->u00.s00.u02.s02.f03 & (1u << 7)) != 0)) goto choose_slot; }
    if((w.record->u00.s00.u00.s00.f00b & (1u << 1))) goto mark_expiry;
request_flag:
    if((native_game_image.display_selection_flag_01 != 0)) { w.record->u00.s00.u02.s02.f03 |= (uint8_t)(1u << 1); goto record_timer; }
    if(!change_bit(h,&w.record->u00.s00.u02.s02.f03,1,0)) goto record_timer;
    w.primary=low_byte(w.primary,(uint8_t)(w.record->object_type)); w.primary=low_byte(w.primary,(uint8_t)(w.primary&(240))); 
    if(!(uint8_t)w.primary) { w.record->status |= (uint8_t)(1u << 5); native_game_image.shoot_cue = (uint8_t)(0); }
record_timer:
    DYNAMICS_WAIT(DY_RECORD_TIMER,DYNAMICS_AFTER_TIMER);
resume_timer:

complete:
    f->work=w; f->phase=DYNAMICS_COMPLETE; return 1;
#undef DYNAMICS_WAIT
}
static DynamicsState scene_reference_distance(DynamicsState w,uint8_t *frame,const DynamicsHooks *h) {
    int32_t difference;
    load_longs(&w,w.scene,0x43,h); { unsigned n_=(unsigned)(8); w.primary=asr_long(w.primary,n_); }
    SceneReferenceDistanceFrame *frame_ref = (SceneReferenceDistanceFrame *)(frame - 26);
    difference=(int16_t)w.primary-((int16_t)frame_ref->l1A); { uint16_t n_=(uint16_t)(frame_ref->l1A); w.primary=low_word(w.primary,(uint16_t)(w.primary-n_)); } if(difference<0) w.primary=low_word(w.primary,(uint16_t)(0u-w.primary));
    if((int16_t)w.primary>=(int16_t)w.rate_z) { w.child_equal=0; return w; }
    { unsigned n_=(unsigned)(8); w.detail=asr_long(w.detail,n_); } difference=native_sub_sign32((int32_t)w.detail,((int32_t)frame_ref->u04.l16)); { uint32_t n_=(uint32_t)(frame_ref->u04.l16); w.detail-=n_; } if(difference<0) w.detail=0u-w.detail;
    if((int32_t)w.detail>=(int32_t)w.rate_z) { w.child_equal=0; return w; }
    { unsigned n_=(unsigned)(8); w.rate_y=asr_long(w.rate_y,n_); } difference=(int16_t)w.rate_y-((int16_t)frame_ref->u04.s04.l14); { uint16_t n_=(uint16_t)(frame_ref->u04.s04.l14); w.rate_y=low_word(w.rate_y,(uint16_t)(w.rate_y-n_)); } if(difference<0) w.rate_y=low_word(w.rate_y,(uint16_t)(0u-w.rate_y));
    w.child_equal=(int16_t)w.rate_y<(int16_t)w.rate_z; return w;
}
static DynamicsState damp_scene_velocity(DynamicsState w,uint8_t *address,uint32_t gravity,int duplicate_x,const DynamicsHooks *h) {
    load_longs(&w,address,7,h); { uint32_t n_=(uint32_t)(gravity); w.detail-=n_; } w.z=(uint32_t)(6);
    if(!bit(h,(w.scene+38),4)) {
        if(!bit(h,(w.scene+38),5)) return w;
        { uint32_t n_=(uint32_t)(gravity); w.detail+=n_; } w.z=(uint32_t)(2); w.y=(uint32_t)(w.detail); { unsigned n_=(unsigned)(w.z); w.y=asr_long(w.y,n_); } { uint32_t n_=(uint32_t)(w.y); w.detail-=n_; }
    }
    w.y=(uint32_t)(w.primary); if(duplicate_x) w.y=(uint32_t)(w.primary);
    { unsigned n_=(unsigned)(w.z); w.y=asr_long(w.y,n_); } { uint32_t n_=(uint32_t)(w.y); w.primary-=n_; } w.y=(uint32_t)(w.x); { unsigned n_=(unsigned)(w.z); w.y=asr_long(w.y,n_); } { uint32_t n_=(uint32_t)(w.y); w.x-=n_; } return w;
}
static DynamicsState step_scene_velocity(DynamicsState w,uint8_t *address,uint32_t gravity,int duplicate_x,const DynamicsHooks *h) {
    const Point3L *velocity=(const Point3L *)address;
    const uint32_t old[3]={(uint32_t)velocity->x,(uint32_t)velocity->y,velocity->z};
    w=damp_scene_velocity(w,address,gravity,duplicate_x,h);
    w.primary=native_simulation_long(address,old[0],w.primary);
    w.detail=native_simulation_long((uint8_t *)(address)+4,old[1],w.detail);
    w.x=native_simulation_long((uint8_t *)(address)+8,old[2],w.x);
    return w;
}
static void add_scene_motion(const DynamicsHooks *h,uint8_t *address,uint32_t motion) {
    add_long(h,(uint32_t *)address,(uint32_t)native_simulation_delta(address,(int32_t)motion));
}
static void subtract_scene_motion(const DynamicsHooks *h,uint8_t *address,uint32_t motion) {
    /* Collision retries undo geometric travel. Scaling the signed reverse
     * increment cancels its fractional carry as well as the integer travel. */
    const uint32_t reverse=(uint32_t)native_simulation_delta(address,(int32_t)(0u-motion));
    sub_long(h,(uint32_t *)address,0u-reverse);
}
/* The scratch the original kept on the stack; the frame base sits 60 bytes into CollideSceneMotionFrame, and the
 * record index it was handed (`index`, at frame+8) is read straight from the argument. */
#define FRAME_WORD(off) (*(uint16_t *)(frame+(off)))
#define FRAME_LONG(off) (*(uint32_t *)(frame+(off)))
#define FRAME_BYTE(off) (*(uint8_t *)(frame+(off)))
static int32_t sub_frame_word(uint8_t *frame,int off,uint16_t v) { uint16_t old=FRAME_WORD(off); FRAME_WORD(off)=(uint16_t)(old-v); return (int32_t)(int16_t)old-(int16_t)v; }
DynamicsState collide_scene_motion(DynamicsState w,int32_t index,const DynamicsHooks *h) {
    CollideSceneMotionFrame frame_local; uint8_t *frame=(uint8_t *)&frame_local+60; int32_t difference,signed_sum; uint32_t saved_scan; int component; const PlacementEntry *entry;
    w.primary=(uint32_t)(0); w.detail=low_byte(w.detail,(uint8_t)(native_game_image.pair_override_01)); w.detail=low_byte(w.detail,(uint8_t)(w.detail|(native_game_image.post_input_event))); if((uint8_t)w.detail) return w;
memset(&frame_local,0,sizeof frame_local); CollideSceneMotionFrame *frame_ref=&frame_local;
w.primary=(uint32_t)((uint32_t)index); w.primary=low_word(w.primary,(uint16_t)(w.primary<<(6))); w.scene=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.slot_table))); w.scene+=(int32_t)sign_word(w.primary);
    const ControlRecord *scene=((ControlRecord *)w.scene);   /* fixed from here on: the children hand w.scene back as they got it */
    load_longs(&w,(w.scene+12),7,h); { unsigned n_=(unsigned)(8); w.primary=asr_long(w.primary,n_); } { unsigned n_=(unsigned)(8); w.detail=asr_long(w.detail,n_); } { unsigned n_=(unsigned)(8); w.x=asr_long(w.x,n_); } store_values(w,((uint8_t *)&native_game_image.at_C46178),7,0,h);
    load_words(&w,((uint8_t *)&native_game_image.at_C46172),7,-1,h); native_game_image.script_record_02 = (uint16_t)(0);
    w.root=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.control[0]))); FRAME_WORD(-26)=((uint16_t)((ControlRecord *)w.root)->u0A.s0A.x_fraction); FRAME_LONG(-22)=((uint32_t)((ControlRecord *)w.root)->height); FRAME_WORD(-20)=((uint16_t)((ControlRecord *)w.root)->z_fraction);
    w.primary=low_byte(w.primary,(uint8_t)(native_game_image.emitted_count)); w.primary=low_word(w.primary,(uint16_t)(int16_t)(int8_t)w.primary); FRAME_WORD(-6)=(uint16_t)w.primary; FRAME_LONG(-10)=0; w.rate_x=(uint32_t)(0xffffffffu); w.face=((PlacementEntry *)native_game_image.last_placement);
scan_descriptor:
    entry=w.face;   /* the descriptor's placement: head word, descriptor pointer */
    FRAME_WORD(-2)=entry->head; w.face=(PlacementEntry *)((uint8_t *)w.face-24); FRAME_WORD(-8)=(uint16_t)(FRAME_WORD(-8)+1); if(FRAME_BYTE(-1)&(1u<<6)) goto next_descriptor;
    if(!(FRAME_BYTE(-1)&(1u<<4))) goto map_descriptor;
    if(((int16_t)frame_ref->l0A)>=6) goto next_descriptor; FRAME_WORD(-10)=(uint16_t)(FRAME_WORD(-10)+1);
    {   /* the record the descriptor's index names */
    w.primary=low_byte(w.primary,(uint8_t)(frame_ref->l02)); w.primary=low_word(w.primary,(uint16_t)(int16_t)(int8_t)w.primary); if((uint16_t)w.primary==scene->u2C.s2C.view_b) goto next_descriptor;
    w.x=low_word(w.x,(uint16_t)(w.primary)); w.primary=low_word(w.primary,(uint16_t)(w.primary<<(8))); { uint16_t n_=(uint16_t)(w.primary); w.primary=low_word(w.primary,(uint16_t)(w.primary+n_)); } w.root=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.control[0])));
    const ControlRecord *scan=(const ControlRecord *)indexed(w.root,w.primary);
    w.detail=low_word(w.detail,(uint16_t)(scan->u04.s04.u06.s06.u06.cell_x)); if((uint16_t)w.detail!=scene->u30.s30.view_c) goto next_descriptor;
    w.detail=low_word(w.detail,(uint16_t)(scan->u04.s04.u06.s06.u08.cell_z)); if((uint16_t)w.detail!=scene->u30.s30.view_d) goto next_descriptor;
    w.record=(ControlRecord *)(uintptr_t)(((uint8_t *)&native_game_image.control[0])); w.detail=low_word(w.detail,(uint16_t)(scan->u00.s00.u00.head)); w.detail=low_word(w.detail,(uint16_t)(w.detail&(64))); if(!(uint16_t)w.detail) goto next_descriptor;
    native_game_image.script_record_02 = (uint16_t)((uint16_t)w.x); w.x=low_word(w.x,(uint16_t)(scan->u0A.s0A.x_fraction)); w.y=(uint32_t)(scan->height); w.z=low_word(w.z,(uint16_t)(scan->z_fraction));
    }
    w.root=((uint8_t *)(uintptr_t)(entry->u02.descriptor)); w.root=((uint8_t *)(uintptr_t)(((ControlRecord *)w.root)->u04.f04l)); w.rate_z=low_word(w.rate_z,(uint16_t)(((ControlRecord *)w.root)->u00.s00.u00.head)); if((int16_t)w.rate_z>=0) w.rate_z=low_word(w.rate_z,(uint16_t)(((ControlRecord *)w.root)->u04.s04.u04.f04w));
    w.rate_z=low_word(w.rate_z,(uint16_t)(w.rate_z&(0x3fff))); w.rate_z=low_byte(w.rate_z,(uint8_t)(*indexed(w.root+7,w.rate_z))); FRAME_BYTE(-4)=(uint8_t)w.rate_z; w.rate_z=low_byte(w.rate_z,(uint8_t)(w.rate_z&(16)));
    if((uint8_t)w.rate_z) w.rate_z=low_word(w.rate_z,(uint16_t)(0x800)); else w.rate_z=low_word(w.rate_z,(uint16_t)(native_game_image.gauge_shown_02)); w.rate_z=sign_word(w.rate_z);
    load_longs(&w,w.scene,0x43,h); { unsigned n_=(unsigned)(8); w.primary=asr_long(w.primary,n_); } difference=(int16_t)w.x-(int16_t)w.primary; { uint16_t n_=(uint16_t)(w.primary); w.x=low_word(w.x,(uint16_t)(w.x-n_)); } if(difference<0) w.x=low_word(w.x,(uint16_t)(0u-w.x));
    if((int16_t)w.x>=(int16_t)w.rate_z) goto next_descriptor;
    { unsigned n_=(unsigned)(8); w.detail=asr_long(w.detail,n_); } difference=native_sub_sign32((int32_t)w.y,(int32_t)w.detail); { uint32_t n_=(uint32_t)(w.detail); w.y-=n_; } if(difference<0) w.y=0u-w.y;
    if((int32_t)w.y>=(int32_t)w.rate_z) goto next_descriptor;
    { unsigned n_=(unsigned)(8); w.rate_y=asr_long(w.rate_y,n_); } difference=(int16_t)w.z-(int16_t)w.rate_y; { uint16_t n_=(uint16_t)(w.rate_y); w.z=low_word(w.z,(uint16_t)(w.z-n_)); } if(difference<0) w.z=low_word(w.z,(uint16_t)(0u-w.z));
    if((int16_t)w.z>=(int16_t)w.rate_z) goto next_descriptor; goto collision_candidate;
map_descriptor:
    if((int16_t)w.rate_x>=10) goto next_descriptor; { uint16_t n_=(uint16_t)(1); w.rate_x=low_word(w.rate_x,(uint16_t)(w.rate_x+n_)); }
    w.root=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.descriptor_pointers))); w.record=(ControlRecord *)(uintptr_t)(native_game_image.descriptor_packets); w.primary=low_word(w.primary,(uint16_t)(w.rate_x)); w.primary=low_word(w.primary,(uint16_t)(w.primary<<(2))); w.detail=(uint32_t)(descriptor_pointer_at(w.primary)); if((int32_t)w.detail<0) goto next_descriptor;
    w.root=((uint8_t *)(uintptr_t)(w.detail)); w.primary=low_word(w.primary,(uint16_t)(w.primary<<(6))); w.record=(ControlRecord *)indexed((uint8_t *)w.record,w.primary); w.record=(ControlRecord *)((uint8_t *)w.record+2); w.primary=(uint32_t)(0); w.primary=low_word(w.primary,(uint16_t)(scene->u30.s30.view_c));
    w.x=low_byte(w.x,(uint8_t)(w.record->u00.s00.u00.s00.f00b)); w.record=(ControlRecord *)((uint8_t *)w.record+(1)); w.x=low_word(w.x,(uint16_t)(int16_t)(int8_t)w.x); { uint16_t n_=(uint16_t)(w.x); w.primary=low_word(w.primary,(uint16_t)(w.primary-n_)); } w.x=low_word(w.x,(uint16_t)(w.primary)); if((int16_t)w.x<0) w.x=low_word(w.x,(uint16_t)(0u-w.x));
    if((int16_t)w.x>1) goto next_descriptor;
    w.detail=low_word(w.detail,(uint16_t)(scene->u30.s30.view_d)); w.x=low_byte(w.x,(uint8_t)(w.record->u00.s00.u00.s00.f00b)); w.record=(ControlRecord *)((uint8_t *)w.record+(1)); w.x=low_word(w.x,(uint16_t)(int16_t)(int8_t)w.x); { uint16_t n_=(uint16_t)(w.x); w.detail=low_word(w.detail,(uint16_t)(w.detail-n_)); } w.x=low_word(w.x,(uint16_t)(w.detail)); if((int16_t)w.x<0) w.x=low_word(w.x,(uint16_t)(0u-w.x));
    if((int16_t)w.x>1) goto next_descriptor;
    w.primary=low_word(w.primary,(uint16_t)(int16_t)(int8_t)w.primary); w.primary=swapped(w.primary); { unsigned n_=(unsigned)(2); w.primary=asr_long(w.primary,n_); } w.detail=low_word(w.detail,(uint16_t)(int16_t)(int8_t)w.detail); w.detail=swapped(w.detail); { unsigned n_=(unsigned)(2); w.detail=asr_long(w.detail,n_); }
    FRAME_LONG(-56)=w.primary; FRAME_LONG(-60)=w.detail; load_longs(&w,w.scene,7,h); { unsigned n_=(unsigned)(8); w.detail=asr_long(w.detail,n_); } if((int32_t)w.detail>0x7fff) goto next_descriptor;
    if((int16_t)w.detail>((int16_t)w.record->u00.s00.u00.head)) goto next_descriptor;
    { unsigned n_=(unsigned)(8); w.primary=asr_long(w.primary,n_); } { uint32_t n_=(uint32_t)(frame_ref->l38); w.primary+=n_; } w.rate_y=low_word(w.rate_y,(uint16_t)(w.record->u00.s00.u02.f02w)); w.rate_y=sign_word(w.rate_y); if((int32_t)w.primary<=(int32_t)w.rate_y) goto next_descriptor;
    w.rate_y=low_word(w.rate_y,(uint16_t)(w.record->u04.s04.u04.f04w)); w.rate_y=sign_word(w.rate_y); if((int32_t)w.primary>=(int32_t)w.rate_y) goto next_descriptor;
    { unsigned n_=(unsigned)(8); w.x=asr_long(w.x,n_); } { uint32_t n_=(uint32_t)(frame_ref->l3C); w.x+=n_; } w.rate_y=low_word(w.rate_y,(uint16_t)(w.record->u04.s04.u06.s06.u06.cell_x)); w.rate_y=sign_word(w.rate_y); if((int32_t)w.x<=(int32_t)w.rate_y) goto next_descriptor;
    w.rate_y=low_word(w.rate_y,(uint16_t)(w.record->u04.s04.u06.s06.u08.cell_z)); w.rate_y=sign_word(w.rate_y); if((int32_t)w.x<(int32_t)w.rate_y) goto map_chain;
next_descriptor:
    w.primary=low_word(w.primary,(uint16_t)(frame_ref->l06)); if((int16_t)w.primary<=((int16_t)frame_ref->l08)) goto fallback_motion;
    if((int16_t)w.rate_x>=10) goto fallback_motion; if(((int16_t)frame_ref->l0A)<6) goto scan_descriptor;
fallback_motion:
    w.primary=(uint32_t)((uint32_t)index); if((int16_t)w.primary<20) goto ordinary_velocity;
    w.rate_z=low_word(w.rate_z,(uint16_t)(native_game_image.gauge_shown_02)); w.rate_z=sign_word(w.rate_z); w=scene_reference_distance(w,frame,h); if(!w.child_equal) goto ordinary_velocity;
    w.rate_x=(uint32_t)(8);
approach:
    w=step_scene_velocity(w,w.scene+24,32,0,h); store_values(w,(w.scene+24),7,1,h); add_scene_motion(h,w.scene,w.primary); add_scene_motion(h,w.scene+4,w.detail); add_scene_motion(h,w.scene+8,w.x);
    w.rate_z=low_word(w.rate_z,(uint16_t)(native_game_image.gauge_shown_04)); w.rate_z=sign_word(w.rate_z); w=scene_reference_distance(w,frame,h); if(w.child_equal) goto hit;
    { uint8_t n_=(uint8_t)(1); w.rate_x=low_byte(w.rate_x,(uint8_t)(w.rate_x-n_)); } if((int8_t)w.rate_x>0) goto approach; goto miss;
ordinary_velocity:
    w=step_scene_velocity(w,w.scene+12,256,1,h); store_values(w,(w.scene+12),7,1,h);
    if(!test_word(h,((uint16_t *)(w.scene+36)))) word(h,((uint16_t *)(w.scene+36)),1); else {
        if(native_simulation_time_active() && !(scene->f26&0x3000u)) {
            /* C266AE is v'=v-g; p'=p+v'. Its fractional affine map uses
             * v_fine - g*(1-rho)/2 for displacement, not Euler's v_fine.
             * g=256; byte tables/carry give rho*128 without a wide product. */
            w.detail-=128u-(uint32_t)native_simulation_delta(w.scene+36,128);
        }
        add_scene_motion(h,w.scene,w.primary); add_scene_motion(h,w.scene+4,w.detail); add_scene_motion(h,w.scene+8,w.x);
    }
    goto miss;
map_chain:
    w.root+=10; w.record=(ControlRecord *)((uint8_t *)w.record+(10));
chain_bounds:
    if((int16_t)w.detail>((int16_t)w.record->u00.s00.u00.head)) goto next_chain;
    w.rate_y=low_word(w.rate_y,(uint16_t)(w.record->u00.s00.u02.f02w)); w.rate_y=sign_word(w.rate_y); if((int32_t)w.primary<=(int32_t)w.rate_y) goto next_chain;
    w.rate_y=low_word(w.rate_y,(uint16_t)(w.record->u04.s04.u04.f04w)); w.rate_y=sign_word(w.rate_y); if((int32_t)w.primary>=(int32_t)w.rate_y) goto next_chain;
    w.rate_y=low_word(w.rate_y,(uint16_t)(w.record->u04.s04.u06.s06.u06.cell_x)); w.rate_y=sign_word(w.rate_y); if((int32_t)w.x<=(int32_t)w.rate_y) goto next_chain;
    w.rate_y=low_word(w.rate_y,(uint16_t)(w.record->u04.s04.u06.s06.u08.cell_z)); w.rate_y=sign_word(w.rate_y); if((int32_t)w.x<(int32_t)w.rate_y) goto collision_candidate;
next_chain:
    w.y=(uint32_t)(w.record->u0A.f0Al); if((int32_t)w.y<0) goto next_descriptor;
follow_chain:
    w.record=(ControlRecord *)(uintptr_t)(w.y); w.root=((uint8_t *)(uintptr_t)(((ControlRecord *)w.root)->u0A.f0Al)); goto chain_bounds;
collision_candidate:
    w.rate_x=swapped(w.rate_x); if(!(FRAME_BYTE(-1)&(1u<<4))) goto convex_mesh;
    w.rate_x=low_word(w.rate_x,(uint16_t)(7));
component_retry:
    load_longs(&w,(w.scene+24),7,h); add_scene_motion(h,w.scene,w.primary); add_scene_motion(h,w.scene+4,w.detail); add_scene_motion(h,w.scene+8,w.x);
    w.primary=low_byte(w.primary,(uint8_t)(frame_ref->l02)); w.primary=low_word(w.primary,(uint16_t)(int16_t)(int8_t)w.primary); native_game_image.script_record_02 = (uint16_t)((uint16_t)w.primary);
    saved_scan=w.rate_x; w.rate_z=(uint32_t)(0); w.primary=low_byte(w.primary,(uint8_t)(frame_ref->l04)); w.primary=low_byte(w.primary,(uint8_t)(w.primary&(16))); component=(uint8_t)w.primary!=0;
    w=consume(h,component?DY_COMPONENT_COLLISION:DY_FACE_COLLISION,w); w.rate_x=saved_scan; w=restored(h,w);
if((uint16_t)w.rate_z) goto component_hit;
    if(decrement(&w.rate_x,DY_RATE_X,h)) goto component_retry;
    load_longs(&w,(w.scene+12),7,h); subtract_scene_motion(h,w.scene,w.primary); subtract_scene_motion(h,w.scene+4,w.detail); subtract_scene_motion(h,w.scene+8,w.x); goto next_descriptor;
component_hit:
    w.primary=low_byte(w.primary,(uint8_t)(frame_ref->l04)); w.primary=low_byte(w.primary,(uint8_t)(w.primary&(16))); if((uint8_t)w.primary) goto hit;
    w.record=(ControlRecord *)native_game_image.mode_table; add_word(h,(uint16_t *)((uint8_t *)w.record+60),1); w.primary=low_word(w.primary,(uint16_t)(native_game_image.script_record_02)); w.primary=low_word(w.primary,(uint16_t)(w.primary<<(8))); { uint16_t n_=(uint16_t)(w.primary); w.primary=low_word(w.primary,(uint16_t)(w.primary+n_)); } w.rate_z=low_word(w.rate_z,(uint16_t)(w.primary)); w.rate_z=swapped(w.rate_z);
    w.record=(ControlRecord *)(uintptr_t)(((uint8_t *)&native_game_image.control[0])); w.record=(ControlRecord *)indexed((uint8_t *)w.record,w.primary); w.rate_z=low_byte(w.rate_z,(uint8_t)(w.record->f3C)); w.primary=low_byte(w.primary,(uint8_t)(w.rate_z)); w.rate_z=low_byte(w.rate_z,(uint8_t)(w.rate_z&(15))); { uint8_t n_=(uint8_t)(1); w.rate_z=low_byte(w.rate_z,(uint8_t)(w.rate_z+n_)); } 
    if((int8_t)w.rate_z<3) { w.primary=low_byte(w.primary,(uint8_t)(w.primary&(240))); w.primary=low_byte(w.primary,(uint8_t)(w.primary|(w.rate_z))); (w.record->f3C = (uint8_t)w.primary); goto hit; }
    w.record->u00.s00.u00.head |= (uint16_t)(0x200); w.primary=low_byte(w.primary,(uint8_t)(w.record->object_type)); if((uint8_t)w.primary==21) goto hit;
    w.primary=low_byte(w.primary,(uint8_t)(w.primary&(240))); if(!(uint8_t)w.primary) goto hit;
    w.record->status |= (uint8_t)(1u << 1); w.rate_z=swapped(w.rate_z); native_game_image.history_record = (uint16_t)((uint16_t)w.rate_z); w.rate_z=swapped(w.rate_z); w.record->u00.s00.u02.s02.f02b |= (uint8_t)(1u << 4); (w.record->u04.s04.u04.s04.kind = 1); goto hit;
convex_mesh:
    FRAME_WORD(-28)=8; w.geometry=w.root; w.table=(uint8_t *)w.record;
mesh_retry:
    load_longs(&w,(w.scene+24),7,h); add_scene_motion(h,w.scene,w.primary); add_scene_motion(h,w.scene+4,w.detail); add_scene_motion(h,w.scene+8,w.x);
    w.root=w.geometry+14; w.record=(ControlRecord *)(w.table+14); FRAME_WORD(-30)=*(const GameWord *)w.root; w.root=w.root+2;
    load_longs(&w,w.scene,7,h); { unsigned n_=(unsigned)(8); w.primary=asr_long(w.primary,n_); } { unsigned n_=(unsigned)(8); w.detail=asr_long(w.detail,n_); } { unsigned n_=(unsigned)(8); w.x=asr_long(w.x,n_); } { uint32_t n_=(uint32_t)(frame_ref->l38); w.primary+=n_; } { uint32_t n_=(uint32_t)(frame_ref->l3C); w.x+=n_; }
plane:
    w.root=w.root+6; w.y=(uint32_t)(w.primary); w.z=(uint32_t)(w.detail); w.rate_x=(uint32_t)(w.x);
    w.rate_y=low_word(w.rate_y,(uint16_t)(*(const GameWord *)w.record)); w.record=(ControlRecord *)((uint8_t *)w.record+2); w.rate_y=sign_word(w.rate_y); { uint32_t n_=(uint32_t)(w.rate_y); w.y-=n_; }
    { uint16_t n_=(uint16_t)(*(const GameWord *)w.record); w.z=low_word(w.z,(uint16_t)(w.z-n_)); } w.record=(ControlRecord *)((uint8_t *)w.record+2); w.rate_y=low_word(w.rate_y,(uint16_t)(*(const GameWord *)w.record)); w.record=(ControlRecord *)((uint8_t *)w.record+2); w.rate_y=sign_word(w.rate_y); { uint32_t n_=(uint32_t)(w.rate_y); w.rate_x-=n_; }
    load_words(&w,w.root,0xc0,-1,h); w.root=w.root+4; { uint16_t n_=(uint16_t)(w.y); w.rate_y=(uint32_t)((int32_t)(int16_t)w.rate_y*(int32_t)(int16_t)n_); } { uint16_t n_=(uint16_t)(w.z); w.rate_z=(uint32_t)((int32_t)(int16_t)w.rate_z*(int32_t)(int16_t)n_); } { uint32_t n_=(uint32_t)(w.rate_y); w.rate_z+=n_; }
    w.rate_y=low_word(w.rate_y,(uint16_t)(*(const GameWord *)w.root)); w.root=w.root+2; { uint16_t n_=(uint16_t)(w.rate_x); w.rate_y=(uint32_t)((int32_t)(int16_t)w.rate_y*(int32_t)(int16_t)n_); }
    signed_sum=native_add_sign32((int32_t)w.rate_z,(int32_t)w.rate_y); { uint32_t n_=(uint32_t)(w.rate_y); w.rate_z+=n_; }
    if(signed_sum<0) { difference=sub_frame_word(frame,-30,1); if(difference>0 && frame_ref->l1E) goto plane; goto hit; }
    difference=sub_frame_word(frame,-28,1); if(difference>0 && frame_ref->l1C) goto mesh_retry;
    w.record=(ControlRecord *)w.table; w.y=(uint32_t)(w.record->u0A.f0Al); if((int32_t)w.y<=0) goto miss;
    w.root=w.geometry; load_longs(&w,w.scene,7,h); load_longs(&w,(w.scene+12),0x70,h); { uint32_t n_=(uint32_t)(w.z); w.primary-=n_; } { uint32_t n_=(uint32_t)(w.rate_x); w.detail-=n_; } { uint32_t n_=(uint32_t)(w.rate_y); w.x-=n_; }
    store_values(w,w.scene,7,1,h); { unsigned n_=(unsigned)(8); w.primary=asr_long(w.primary,n_); } { unsigned n_=(unsigned)(8); w.detail=asr_long(w.detail,n_); } { unsigned n_=(unsigned)(8); w.x=asr_long(w.x,n_); } goto follow_chain;
hit:
    w.primary=(uint32_t)(1); return w;
miss:
    w.primary=(uint32_t)(0); return w;
}
/* One region of a scene's list (10 bytes): the template record to copy and the words that route it. The
 * routine reads them at fixed offsets from the entry while its cursor walks the same ten bytes. */
typedef struct GAME_PACKED { uint16_t f0, f1, f2, f3, f4; } RegionEntry;
GAME_RECORD_SIZE(RegionEntry, 10);

void update_scene_regions(DynamicsState w,const DynamicsHooks *h) {
    int occupied; uint8_t code;
    if((native_game_image.schedule_blocked != 0)) return;
    w.scene=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.u9720.zone_areas_word))); w.rate_z=(uint32_t)(0);
    for(;;) {
        const ControlRecord *zone=((ControlRecord *)w.scene);   /* the load_words below fill rate_x/rate_y only */
        if(FACE_LIST_END(zone)) return;   /* the list ends with a word of ones, not a pointer's high half */
        load_words(&w,((uint8_t *)&native_game_image.control[0].u04.s04.u06.s06.u06.cell_x),0x60,-1,h); occupied=bit(h,&native_game_image.command_status_byte_03,w.rate_z);
        w.geometry=((uint8_t *)(uintptr_t)(zone->u00.f00l)); load_words(&w,((uint8_t *)w.geometry),0x1e,2,h);
        if((int16_t)w.rate_x<(int16_t)w.detail) goto outside;
        if((int16_t)w.rate_x>(int16_t)w.x) goto outside;
        if((int16_t)w.rate_y<(int16_t)w.y) goto outside;
        if((int16_t)w.rate_y>(int16_t)w.z) goto outside;
        if(!occupied) { change_bit(h,&native_game_image.command_status_byte_03,w.rate_z,1); w=consume(h,DY_REGION_ENTER,w); }
        else w=consume(h,DY_REGION_ACTIVE,w);
        goto next_region;
outside:
        if(!occupied) goto next_region;
        change_bit(h,&native_game_image.command_status_byte_03,w.rate_z,0); w.primary=low_word(w.primary,(uint16_t)(((uint16_t)*(const GameWord *)w.geometry))); w.geometry+=2;
        { int32_t count=(int16_t)w.primary-1; { uint16_t n_=(uint16_t)(1); w.primary=low_word(w.primary,(uint16_t)(w.primary-n_)); } if(count<0) goto next_region; }
        do {
            const RegionEntry *e=((RegionEntry *)w.geometry);
            w.root=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.control[0]))); w.geometry+=4;
            w.detail=low_word(w.detail,(uint16_t)(e->f2)); w.geometry+=2;
            w.x=low_word(w.x,(uint16_t)(e->f3)); w.geometry+=4;
            w=geometry_table(w,w.x,h); load_words(&w,((uint8_t *)w.table),0x3c,4,h);
            w.rate_y=low_word(w.rate_y,(uint16_t)(w.detail)); w.detail=low_word(w.detail,(uint16_t)(w.detail&(127))); w.detail=low_word(w.detail,(uint16_t)(w.detail<<(8))); { uint16_t n_=(uint16_t)(w.detail); w.detail=low_word(w.detail,(uint16_t)(w.detail+n_)); } w.root=indexed(w.root,w.detail);
            w.detail=low_byte(w.detail,(uint8_t)(((ControlRecord *)w.root)->view_link));
            if((int8_t)w.detail<0) { w.detail=low_byte(w.detail,(uint8_t)(w.detail&(127))); if((uint8_t)w.detail) goto next_row; }
            w.detail=low_word(w.detail,(uint16_t)(w.rate_y)); w.detail=low_word(w.detail,(uint16_t)(w.detail&(0xff00)));
            if(!(uint16_t)w.detail) goto release;

            if((int16_t)w.rate_y<0) {
                w.rate_y=low_word(w.rate_y,(uint16_t)(w.rate_y&(0x7f00))); if(!(uint16_t)w.rate_y) goto next_row;
                { unsigned n_=(unsigned)(7); w.rate_y=low_word(w.rate_y,asr_word(w.rate_y,n_)); } w=geometry_table(w,w.rate_y,h); load_words(&w,((uint8_t *)w.table),0x7c,4,h);
                w=consume(h,DY_REGION_REPLACE,w); ((ControlRecord *)w.root)->view_link=(uint8_t)(255); ((ControlRecord *)w.root)->u00.s00.u00.head&=(uint16_t)(0xfffe); ((ControlRecord *)w.root)->f7A=(uint8_t)(3); goto next_row;
            }
            w.record=(ControlRecord *)(uintptr_t)(((uint8_t *)&native_game_image.control[0])); w.rate_y=low_word(w.rate_y,(uint16_t)(w.rate_y&(0xff00))); w.rate_x=low_word(w.rate_x,(uint16_t)(w.rate_y)); { uint16_t n_=(uint16_t)(w.rate_y); w.rate_y=low_word(w.rate_y,(uint16_t)(w.rate_y+n_)); } w.record=(ControlRecord *)indexed((uint8_t *)w.record,w.rate_y);
            w.detail=low_word(w.detail,(uint16_t)(w.record->u00.s00.u00.head)); w.detail=low_word(w.detail,(uint16_t)(w.detail&(64))); if(!(uint16_t)w.detail) goto release;
            ((ControlRecord *)w.root)->u2C.s2C.view_a=(uint16_t)(w.record->u04.s04.u06.s06.u06.cell_x); ((ControlRecord *)w.root)->u2C.s2C.view_b=(uint16_t)(w.record->u04.s04.u06.s06.u08.cell_z); ((ControlRecord *)w.root)->u30.s30.view_c=(uint16_t)(((uint16_t)w.record->u0A.s0A.x_fraction)); ((ControlRecord *)w.root)->u30.s30.view_d=(uint16_t)(((uint16_t)w.record->z_fraction)); ((ControlRecord *)w.root)->view_e=(uint32_t)(((uint32_t)w.record->height));
            ((ControlRecord *)w.root)->u00.s00.u00.head&=(uint16_t)(0xfffe); w.rate_x=low_word(w.rate_x,(uint16_t)w.rate_x>>(8)); w.rate_x=low_byte(w.rate_x,(uint8_t)(w.rate_x|(128))); ((ControlRecord *)w.root)->view_link=(uint8_t)((uint8_t)w.rate_x); ((ControlRecord *)w.root)->f7A=(uint8_t)(3); goto next_row;
release:
            code=((ControlRecord *)w.root)->f7A; if(code!=3) { if(code!=4) goto release_position; }
            ((ControlRecord *)w.root)->f7A=(uint8_t)(5);
release_position:
            w.rate_y=low_word(w.rate_y,(uint16_t)((*(uint16_t *)w.table))); w.table+=2; w.rate_y=sign_word(w.rate_y);
            w=consume(h,DY_REGION_RELEASE,w); ((ControlRecord *)w.root)->view_link=(uint8_t)(128); ((ControlRecord *)w.root)->u00.s00.u00.head&=(uint16_t)(0xfffe);
next_row:;
        } while(decrement(&w.primary,DY_PRIMARY,h));
next_region:
        w.scene+=4; { uint16_t n_=(uint16_t)(1); w.rate_z=low_word(w.rate_z,(uint16_t)(w.rate_z+n_)); } if((int16_t)w.rate_z>=8) return;
    }
}
DynamicsState spawn_region_records(DynamicsState w,const DynamicsHooks *h) {
    w.primary=low_byte(w.primary,(uint8_t)(native_game_image.mode_select)); if((int8_t)w.primary<=2) return w;
    if((uint8_t)w.primary==125) return w;
    w.geometry=((uint8_t *)(uintptr_t)(((ControlRecord *)w.scene)->u00.f00l)); w.geometry+=8; w.primary=low_word(w.primary,(uint16_t)(((uint16_t)*(const GameWord *)w.geometry))); w.geometry+=2;
    { int32_t count=(int16_t)w.primary-1; { uint16_t n_=(uint16_t)(1); w.primary=low_word(w.primary,(uint16_t)(w.primary-n_)); } if(count<0) { w.rate_z=(uint32_t)(0xffffffffu); return w; } }
    return dispatch_region_records(w,h);
}
DynamicsState dispatch_region_records(DynamicsState w,const DynamicsHooks *h) {
    uint8_t *saved_root;
    uint8_t *saved_geometry; uint32_t saved_count;
    do {
        const RegionEntry *e=((RegionEntry *)w.geometry);
        w.record=(ControlRecord *)(uintptr_t)(((uint8_t *)native_game_image.model_descriptors)); w.record=(ControlRecord *)indexed((uint8_t *)w.record,e->f0); w.geometry+=2;
        w.primary=swapped(w.primary); w.primary=low_word(w.primary,(uint16_t)(e->f1)); w.geometry+=2;
        w.y=low_word(w.y,(uint16_t)((e->f4))); w.y=low_word(w.y,(uint16_t)(w.y&(0xf00)));
        if((uint16_t)w.y) { w.y=low_word(w.y,(uint16_t)w.y>>(8)); if((uint8_t)w.y!=native_game_image.mode_select) goto skipped; }
        w.y=low_word(w.y,(uint16_t)(e->f2)); w.y=low_word(w.y,(uint16_t)(w.y&(127))); w.detail=low_word(w.detail,(uint16_t)(w.y)); w.table=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.control[0]))); w.y=low_word(w.y,(uint16_t)(w.y<<(8))); { uint16_t n_=(uint16_t)(w.y); w.y=low_word(w.y,(uint16_t)(w.y+n_)); } w.table=indexed(w.table,w.y);
        if(bit(h,w.table+1,6)) goto skipped;
        w.y=low_word(w.y,(uint16_t)(w.detail)); w.root=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.model_descriptors[16]))); { uint16_t n_=(uint16_t)(w.y); w.y=low_word(w.y,(uint16_t)(w.y+n_)); } { uint16_t n_=(uint16_t)(w.y); w.y=low_word(w.y,(uint16_t)(w.y+n_)); } w.z=low_word(w.z,(uint16_t)(w.y)); { uint16_t n_=(uint16_t)(w.y); w.y=low_word(w.y,(uint16_t)(w.y+n_)); } { uint16_t n_=(uint16_t)(w.y); w.y=low_word(w.y,(uint16_t)(w.y+n_)); } { uint16_t n_=(uint16_t)(w.z); w.y=low_word(w.y,(uint16_t)(w.y+n_)); } w.root=indexed(w.root,w.y);
        load_longs(&w,(uint8_t *)w.record,0x7c,h); store_values(w,w.root,0x7c,1,h); w.record=(ControlRecord *)(uintptr_t)(((ControlRecord *)w.root)->u04.f04l); w.x=low_word(w.x,(uint16_t)(w.record->u00.s00.u00.head));
        if((int16_t)w.x>=0) { w.x=low_word(w.x,(uint16_t)(w.x&(0x4000))); w.x=low_word(w.x,(uint16_t)((uint16_t)((uint16_t)w.x?w.record->u00.s00.u02.f02w:w.record->u04.s04.u04.f04w))); }
        w.x=low_word(w.x,(uint16_t)(w.x&(0xfff))); w.z=low_byte(w.z,(uint8_t)(*indexed((uint8_t *)w.record+6,w.x))); w.z=low_byte(w.z,(uint8_t)(w.z&(15)));
        w.root=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.control[0]))); w.y=low_word(w.y,(uint16_t)(w.detail)); w.y=low_word(w.y,(uint16_t)(w.y<<(8))); { uint16_t n_=(uint16_t)(w.y); w.y=low_word(w.y,(uint16_t)(w.y+n_)); } w.root=indexed(w.root,w.y);
        w.y=low_byte(w.y,(uint8_t)(native_game_image.scene_dispatch_admitted)); if((int8_t)w.y<=((int8_t)native_game_image.scene_dispatch_created)) goto skipped;
        if(((ControlRecord *)w.root)->object_type==21 && ((ControlRecord *)w.root)->u04.s04.u06.s06.u06.cell_x!=0) goto skipped;
        if((((ControlRecord *)w.root)->u00.s00.u00.s00.flags&(1u<<6))) goto skipped;
        w.root=w.table; w.y=(uint32_t)(40); w.record=(ControlRecord *)w.root;
        do { w.record->u00.f00l = (uint32_t)(0); w.record=(ControlRecord *)((uint8_t *)w.record+(4)); } while(decrement(&w.y,DY_Y,h));
        w.x=low_byte(w.x,(uint8_t)(((ControlRecord *)w.root)->detail_shift)); w.x=low_byte(w.x,(uint8_t)(w.x&(240))); w.x=low_byte(w.x,(uint8_t)(w.x|(w.z))); ((ControlRecord *)w.root)->detail_shift=(uint8_t)((uint8_t)w.x);
        ((ControlRecord *)w.root)->object_type=(uint8_t)((uint8_t)w.primary); w.primary=swapped(w.primary); ((ControlRecord *)w.root)->f5E=(uint8_t)((uint8_t)w.detail);
        w.detail=low_word(w.detail,(uint16_t)(e->f2)); w.geometry+=2; w.x=low_word(w.x,(uint16_t)(w.detail)); w.x=low_word(w.x,(uint16_t)(w.x&(0x7f00))); w.x=low_word(w.x,(uint16_t)w.x>>(8)); ((ControlRecord *)w.root)->f3A=(uint8_t)((uint8_t)w.x);
        w.x=low_word(w.x,(uint16_t)(e->f3)); w.geometry+=2; w=geometry_table(w,w.x,h);
        w.x=low_word(w.x,(uint16_t)(e->f4)); w.geometry+=2; w.y=low_word(w.y,(uint16_t)(w.x)); w.x=low_word(w.x,(uint16_t)(w.x&(0x8000)));
        if((uint16_t)w.x) ((ControlRecord *)w.root)->u00.s00.u00.s00.flags|=(uint8_t)(1u<<3);
        else { ((ControlRecord *)w.root)->u00.s00.u00.s00.flags&=(uint8_t)~(1u<<3); w.x=low_byte(w.x,(uint8_t)(((ControlRecord *)w.root)->object_type)); w.x=low_byte(w.x,(uint8_t)(w.x&(240))); if((uint8_t)w.x==16) add_byte(h,&native_game_image.scene_dispatch_created,1); }
        w.x=low_word(w.x,(uint16_t)(w.y)); w.y=low_word(w.y,(uint16_t)(w.y&(0x4000))); if((uint16_t)w.y) ((ControlRecord *)w.root)->u04.s04.u04.s04.kind=(uint8_t)(8);
        w.detail=swapped(w.detail); w.detail=low_word(w.detail,(uint16_t)(w.x)); w.x=low_word(w.x,(uint16_t)(w.x&(0x2000))); if((uint16_t)w.x) ((ControlRecord *)w.root)->u00.s00.u00.s00.flags|=(uint8_t)(1u<<0);
        load_words(&w,((uint8_t *)w.table),0x7c,4,h); w.primary=swapped(w.primary); w.primary=low_word(w.primary,(uint16_t)(w.detail)); w.detail=low_word(w.detail,(uint16_t)(w.detail&(0x1000)));
        if((uint16_t)w.detail) {
            if((native_game_image.sequence_flag != 0)) {
                w.z=swapped(w.z); w.z=low_word(w.z,(uint16_t)(w.primary)); w.primary=low_word(w.primary,(uint16_t)(((uint16_t)native_game_image.scene_dispatch_shift_x))); w.detail=low_word(w.detail,(uint16_t)(((uint16_t)native_game_image.scene_dispatch_shift_z))); w.z=low_word(w.z,(uint16_t)(w.z&(128)));
                if((uint16_t)w.z) { { unsigned n_=(unsigned)(1); w.primary=low_word(w.primary,asr_word(w.primary,n_)); } { unsigned n_=(unsigned)(1); w.detail=low_word(w.detail,asr_word(w.detail,n_)); } }
                { uint16_t n_=(uint16_t)(w.primary); w.x=low_word(w.x,(uint16_t)(w.x+n_)); } { uint16_t n_=(uint16_t)(w.detail); w.y=low_word(w.y,(uint16_t)(w.y+n_)); } w.z=swapped(w.z);
            } else {
                w.detail=low_word(w.detail,(uint16_t)(native_game_image.u5AF6.s5AF6.u5AF8.scene_dispatch_bits)); w.detail=low_word(w.detail,(uint16_t)w.detail>>(1)); w.detail=low_word(w.detail,(uint16_t)(w.detail&(3))); if(bit(h,((uint8_t *)&native_game_image.u5AF6.s5AF6.u5AF8.s5AF8.scene_dispatch_bits_01),4)) w.detail=low_word(w.detail,(uint16_t)(0u-w.detail));
                native_game_image.scene_dispatch_shift_x = (int16_t)((uint16_t)w.detail); w.primary=low_word(w.primary,(uint16_t)(w.primary&(128))); if((uint16_t)w.primary) { unsigned n_=(unsigned)(1); w.detail=low_word(w.detail,asr_word(w.detail,n_)); } { uint16_t n_=(uint16_t)(w.detail); w.x=low_word(w.x,(uint16_t)(w.x+n_)); }
                w.detail=low_word(w.detail,(uint16_t)(native_game_image.u5AF6.s5AF6.u5AF8.scene_dispatch_bits)); w.detail=low_word(w.detail,(uint16_t)w.detail>>(2)); w.detail=low_word(w.detail,(uint16_t)(w.detail&(3))); if(bit(h,((uint8_t *)&native_game_image.u5AF6.s5AF6.u5AF8.s5AF8.scene_dispatch_bits_01),5)) w.detail=low_word(w.detail,(uint16_t)(0u-w.detail));
                native_game_image.scene_dispatch_shift_z = (int16_t)((uint16_t)w.detail); if((uint16_t)w.primary) { unsigned n_=(unsigned)(1); w.detail=low_word(w.detail,asr_word(w.detail,n_)); } { uint16_t n_=(uint16_t)(w.detail); w.y=low_word(w.y,(uint16_t)(w.y+n_)); }
            }
        }
        w.detail=swapped(w.detail); w.primary=swapped(w.primary); { uint8_t n_=(uint8_t)(1); w.rate_z=low_byte(w.rate_z,(uint8_t)(w.rate_z+n_)); } ((ControlRecord *)w.root)->zone=(uint8_t)((uint8_t)w.rate_z); ((ControlRecord *)w.root)->f7A=(uint8_t)(3);
        w.rate_z=low_byte(w.rate_z,(uint8_t)(((ControlRecord *)w.root)->object_type)); w.rate_z=low_byte(w.rate_z,(uint8_t)(w.rate_z&(240))); if((uint8_t)w.rate_z!=32) ((ControlRecord *)w.root)->u00.s00.u00.head|=(uint16_t)(0x1080);

        if((int16_t)w.detail<0) {
            w.detail=low_word(w.detail,(uint16_t)(w.detail&(0x7f00)));
            if((uint16_t)w.detail) {
                { unsigned n_=(unsigned)(7); w.detail=low_word(w.detail,asr_word(w.detail,n_)); } w=geometry_table(w,w.detail,h);
                ((ControlRecord *)w.root)->u2C.s2C.view_a=(uint16_t)((*(uint16_t *)w.table)); w.table+=2; ((ControlRecord *)w.root)->u2C.s2C.view_b=(uint16_t)((*(uint16_t *)w.table)); w.table+=2;
                ((ControlRecord *)w.root)->u30.s30.view_c=(uint16_t)((*(uint16_t *)w.table)); w.table+=2; ((ControlRecord *)w.root)->u30.s30.view_d=(uint16_t)((*(uint16_t *)w.table)); w.table+=2;
                w.detail=low_word(w.detail,(uint16_t)((*(uint16_t *)w.table))); w.detail=sign_word(w.detail); ((ControlRecord *)w.root)->view_e=(uint32_t)(w.detail);
            }
            w.detail=low_byte(w.detail,(uint8_t)(255));
        } else { w=consume(h,DY_PLACE_RECORD,w); w.detail=low_word(w.detail,(uint16_t)w.detail>>(8)); w.detail=low_byte(w.detail,(uint8_t)(w.detail|(128))); }
        ((ControlRecord *)w.root)->view_link=(uint8_t)((uint8_t)w.detail); ((ControlRecord *)w.root)->u04.s04.u06.s06.u06.cell_x=(uint16_t)((uint16_t)w.x); ((ControlRecord *)w.root)->u04.s04.u06.s06.u08.cell_z=(uint16_t)((uint16_t)w.y); ((ControlRecord *)w.root)->u0A.s0A.x_fraction=(uint16_t)((uint16_t)w.z); ((ControlRecord *)w.root)->z_fraction=(uint16_t)((uint16_t)w.rate_x); ((ControlRecord *)w.root)->height=(uint32_t)(w.rate_y);
        w.z=sign_word(w.z); w.rate_x=sign_word(w.rate_x); w.z<<=(8); w.rate_y<<=(8); w.rate_x<<=(8);

        if(w.rate_y) { ((ControlRecord *)w.root)->f7C|=(uint8_t)(1u<<7); ((ControlRecord *)w.root)->f7C|=(uint8_t)(96); ((ControlRecord *)w.root)->f6C=(uint16_t)(0x2000); ((ControlRecord *)w.root)->speed=(uint16_t)(0x2000); }
        ((ControlRecord *)w.root)->u00.s00.u00.head|=(uint16_t)(0x140); ((ControlRecord *)w.root)->u00.s00.u00.head&=(uint16_t)(0x7fff); ((ControlRecord *)w.root)->f5F=(uint8_t)(68); ((ControlRecord *)w.root)->f60=(uint16_t)(500); ((ControlRecord *)w.root)->fuel=(uint32_t)(0x61a800);
        ((ControlRecord *)w.root)->f63=(uint8_t)(61); ((ControlRecord *)w.root)->marker_heading=(uint8_t)(255); ((ControlRecord *)w.root)->control_flags=(uint8_t)(6); ((ControlRecord *)w.root)->control_flags=(uint8_t)(16);
        w.x=sign_word(w.x); w.y=sign_word(w.y); w.x=swapped(w.x); w.y=swapped(w.y); w.x<<=(6); w.y<<=(6); { uint32_t n_=(uint32_t)(w.z); w.x+=n_; } { uint32_t n_=(uint32_t)(w.rate_x); w.y+=n_; }
        ((ControlRecord *)w.root)->u14.position_x=(uint32_t)(w.x); ((ControlRecord *)w.root)->position_y=(uint32_t)(w.rate_y); ((ControlRecord *)w.root)->position_z=(uint32_t)(w.y);
        w.z=(uint32_t)(0); w.rate_x=(uint32_t)(0); w.rate_y=(uint32_t)(0); w.record=(ControlRecord *)w.root;
        saved_count=w.primary; saved_root=w.root; saved_geometry=w.geometry;
        w=consume(h,DY_ORIENT_RECORD,w); w.primary=saved_count; w.root=saved_root; w.geometry=saved_geometry; w=restored(h,w);
        w.rate_z=(uint32_t)(0); goto next;
skipped:
        w.geometry+=6; w.primary=swapped(w.primary); w.rate_z=(uint32_t)(0xffffffffu);
next:;
    } while(decrement(&w.primary,DY_PRIMARY,h));
    return w;
}

/* Original record autopilot. The action byte names maneuver phases; targets,
 * response tables and the forty-arm dispatch are original game data. Limits
 * live in this C frame across child calls rather than in a guest local frame. */
static DynamicsState autopilot_table_term(DynamicsState w,const uint8_t *table,int term,
                                          const DynamicsHooks *h) {
    w.root=(uint8_t *)table; w.y=(uint32_t)(term);
    w.y=low_word(w.y,(uint16_t)(*(const GameWord *)indexed(w.root,w.y))); return w;
}
static void autopilot_limits(AutopilotFrame *f,const DynamicsHooks *h) {
    const int offsets[]={-4,-8,-12,-20,-16,-24,-28,-32};
    const int32_t values[]={f->positive_roll,f->positive_pitch,f->hysteresis,
        f->negative_roll,f->negative_pitch,f->negative_hysteresis,
        f->direction_limit,f->steep_limit};
    unsigned i;
    for(i=0;i<8;++i) ((void)0);
}
int advance_record_autopilot(AutopilotFrame *f,const DynamicsHooks *h) {
    DynamicsState w=f->work;
    int32_t difference;
    uint32_t old; unsigned shift;
#define AP_WAIT(next) do { f->work=w; f->phase=(next); return 0; } while(0)
    switch(f->phase) {
    case AP_BEGIN: break;
    case AP_AFTER_FAULT: goto start_level;
    case AP_AFTER_NORMALIZE: goto choose_limits;
    case AP_AFTER_TURN: goto publish_turn;
    case AP_AFTER_PITCH: goto publish_pitch;
    case AP_AFTER_SIMPLE_ROLL: goto toggle_phase;
    case AP_AFTER_WAIT_PITCH: goto toggle_phase;
    case AP_AFTER_RATE_ROLL: goto toggle_phase;
    case AP_AFTER_RATE_NEUTRAL: goto toggle_phase;
    case AP_AFTER_LOOP_PITCH: goto toggle_phase;
    case AP_AFTER_LOOP_LEVEL: goto clear_loop_stick;
    case AP_AFTER_BANK_ROLL: goto toggle_phase;
    case AP_AFTER_PITCH_ARC: goto toggle_phase;
    case AP_AFTER_LEVEL_ROLL: goto toggle_phase;
    case AP_AFTER_REVERSE_PITCH: goto toggle_phase;
    case AP_AFTER_COMBINED_ROLL: goto combined_pitch;
    case AP_AFTER_COMBINED_PITCH: goto toggle_phase;
    case AP_AFTER_REVERSE_ROLL: goto toggle_phase;
    case AP_AFTER_DIVE_PITCH: goto toggle_phase;
    case AP_AFTER_DIVE_LEVEL: goto begin_climb;
    case AP_AFTER_CLIMB_PITCH: goto toggle_phase;
    case AP_AFTER_CLIMB_LEVEL: goto finish_climb;
    case AP_ORIGINAL_TRANSFER: return 0;
    case AP_COMPLETE: return 1;
    }

    w.primary=low_byte(w.primary,(uint8_t)(w.record->object_type)); w.primary=low_byte(w.primary,(uint8_t)(w.primary&(240))); 
    if((uint8_t)w.primary==48) goto clear_control_flags;
    (w.record->f7E = 0x1400); w.primary=low_word(w.primary,(uint16_t)(w.record->u00.s00.u00.head)); w.primary=low_word(w.primary,(uint16_t)(w.primary&(128)));
    if(!(uint16_t)w.primary) goto clear_control_flags;
    w.primary=low_byte(w.primary,(uint8_t)(native_game_image.post_input_event_01)); w.primary=low_byte(w.primary,(uint8_t)(w.primary|(native_game_image.post_input_event)));
    if((uint8_t)w.primary) goto finished;
redispatch:
    w.primary=low_byte(w.primary,(uint8_t)(w.record->u04.s04.u04.s04.kind)); if(!(uint8_t)w.primary) goto active_guidance;
    if(w.record->u04.s04.u04.s04.kind==8) goto dispatch;
    if(w.record->u04.s04.u04.s04.kind==1) goto dispatch;
    if(((w.record->status & (1u << 1)) != 0) || ((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0)) goto dispatch;
    w.z=low_word(w.z,(uint16_t)(w.record->f6C)); w.z=sign_word(w.z); w.z<<=(6);
    if(((int32_t)w.record->f42)<0) {

        if((int32_t)w.z<w.record->position_y) goto dispatch;
        goto start_level;
    }

    w.z=0u-w.z; { uint32_t n_=(uint32_t)(0x800000); w.z+=n_; } 
    if((int32_t)w.z<w.record->position_y) goto start_level;
dispatch:
    if((uint8_t)w.primary==8) goto action_index;
    if(native_game_image.mode_select!=5) goto action_index;
    if(!((w.record->u00.s00.u00.s00.flags & (1u << 3)) != 0)) goto action_index;
if(((int16_t)w.record->maneuver_timer)>0) goto action_index;
    (w.record->u04.s04.u04.s04.kind = 8); w.primary=(uint32_t)(0); w.primary=low_byte(w.primary,(uint8_t)(w.record->f3A)); { uint16_t n_=(uint16_t)(w.primary); w.primary=low_word(w.primary,(uint16_t)(w.primary+n_)); }
    w=geometry_table(w,w.primary,h);
    if(((int16_t)(*(uint16_t *)w.table))<0) goto action_index;
    load_words(&w,((uint8_t *)w.table),31,-1,h); store_values(w,(uint8_t *)w.record+44,15,0,h); w.z=sign_word(w.z); (w.record->view_e = w.z); goto redispatch;
action_index: {
        uint8_t action=(uint8_t)w.primary;
        { uint16_t n_=(uint16_t)(1); w.primary=low_word(w.primary,(uint16_t)(w.primary-n_)); } w.primary=low_word(w.primary,(uint16_t)(int16_t)(int8_t)w.primary); { uint16_t n_=(uint16_t)(w.primary); w.primary=low_word(w.primary,(uint16_t)(w.primary+n_)); } { uint16_t n_=(uint16_t)(w.primary); w.primary=low_word(w.primary,(uint16_t)(w.primary+n_)); }
        w.root=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.action_table))); w.root=(uint8_t *)(uintptr_t)action_target_at(w.root,w.primary);   /* a code address: compared, never followed */
        /* The source has no bounds clamp. Unknown or modified targets retain
         * its exact signed-byte index and original transfer at the boundary. */
        if(!action || action>40 || (uint32_t)(uintptr_t)w.root!=autopilot_action_targets[action-1]) {
            f->unresolved_target=w.root; AP_WAIT(AP_ORIGINAL_TRANSFER);
        }
        switch(action) {
        case 1: case 3: case 4: case 8: goto active_guidance;
        case 2: goto simple_roll;
        case 5: w.primary=low_word(w.primary,(uint16_t)(0x460)); w.rate_x=low_word(w.rate_x,(uint16_t)(0x1e0)); goto rate_roll;
        case 6: goto countdown_guidance;
        case 7: goto wait_pitch;
        case 9: w.primary=low_word(w.primary,(uint16_t)(0x280)); w.rate_x=low_word(w.rate_x,(uint16_t)(0x140)); goto rate_roll;
        case 10: goto level_countdown;
        case 11: goto begin_bank;
        case 12: goto bank_countdown;
        case 13: goto bank_arc;
        case 14: goto begin_pitch_arc;
        case 15: goto pitch_arc_countdown;
        case 16: goto pitch_arc;
        case 17: if(w.record->position_y<=0x100000) goto reset_guidance; goto begin_level_roll;
        case 18: goto level_roll_countdown;
        case 19: goto level_roll;
        case 20: goto begin_reverse_pitch;
        case 21: goto reverse_pitch_countdown;
        case 22: goto reverse_pitch;
        case 23: goto begin_combined;
        case 24: goto combined_countdown;
        case 25: goto combined_roll;
        case 26: goto begin_reverse_roll;
        case 27: goto reverse_roll_countdown;
        case 28: goto reverse_roll;
        case 29: goto begin_dive;
        case 30: goto dive_countdown;
        case 31: goto dive;
        case 32: goto begin_climb;
        case 33: goto climb_countdown;
        case 34: goto climb;
        case 35: goto throttle_phase;
        case 36: goto loop_countdown;
        case 37: goto loop;
        case 38: goto height_phase;
        case 39: (w.record->u04.s04.u04.s04.kind = 40); (w.record->maneuver_timer = 15); goto final_countdown;
        case 40: goto final_countdown;
        }
    }
start_level:
    (w.record->u04.s04.u04.s04.kind = 1); (w.record->maneuver_timer = 30); goto active_guidance;
start_bank:
    (w.record->u04.s04.u04.s04.kind = 8); (w.record->maneuver_timer = 30);
active_guidance:
    if(((w.record->status & (1u << 1)) != 0)) {
        if(((int16_t)w.record->u66.s66.angle_x)>0x3840) goto aim_target;
        if(((int16_t)w.record->u66.s66.angle_x)<0xaf0) goto aim_target;
        goto set_countdown_phase;
    }
    if(w.record->u04.s04.u04.s04.kind!=8) {
        if(((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0)) goto aim_target;

        if(((int16_t)w.record->maneuver_timer)<0) goto reset_guidance; goto aim_target;
    }
    if(((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0)) {
if(((int8_t)native_game_image.command_status_byte)>=0) goto finished;

        if(((int16_t)w.record->maneuver_timer)<0) { (w.record->maneuver_timer = 11); goto set_countdown_phase; }
    }
    w.z=low_word(w.z,(uint16_t)(w.record->u66.s66.angle_x)); 
    if((int16_t)w.z>=0xe10) { if((int16_t)w.z<0x6270) goto aim_target; }
    w.z=low_word(w.z,(uint16_t)(w.record->angle_z)); if((int16_t)w.z<0x1c20) goto aim_target;
    if((int16_t)w.z<0x5460) { w.primary=low_word(w.primary,(uint16_t)(37)); (w.record->maneuver_timer = (uint16_t)w.primary); goto set_countdown_phase; }
aim_target:
    w.primary=low_word(w.primary,(uint16_t)(w.record->u2C.s2C.view_a)); if((int16_t)w.primary<0) goto clear_control_flags;
    w.detail=low_byte(w.detail,(uint8_t)(w.record->object_type)); w.detail=low_byte(w.detail,(uint8_t)(w.detail&(240))); 
    if(!(uint8_t)w.detail) {
        sub_word(h,(uint16_t *)((uint8_t *)w.record+38),(uint16_t)-native_simulation_delta((uint8_t *)(w.record)+38,-1)); if(((int16_t)w.record->f26)>=10) goto clear_control_flags;
    }
    { uint16_t n_=(uint16_t)(w.record->u04.s04.u06.s06.u06.cell_x); w.primary=low_word(w.primary,(uint16_t)(w.primary-n_)); } w.primary=sign_word(w.primary); w.rate_x=(uint32_t)(14); w.primary<<=(14);
    w.detail=low_word(w.detail,(uint16_t)(w.record->u2C.s2C.view_b)); { uint16_t n_=(uint16_t)(w.record->u04.s04.u06.s06.u08.cell_z); w.detail=low_word(w.detail,(uint16_t)(w.detail-n_)); } w.detail=sign_word(w.detail); w.detail<<=(14);
    w.x=low_word(w.x,(uint16_t)(((uint16_t)w.record->u0A.s0A.x_fraction))); w.rate_y=low_word(w.rate_y,(uint16_t)(((uint16_t)w.record->z_fraction))); w.x=sign_word(w.x); w.rate_y=sign_word(w.rate_y);
    load_words(&w,(uint8_t *)w.record+48,40,-1,h);
    if(((w.record->status & (1u << 1)) != 0)) goto target_height;
    w.z=low_byte(w.z,(uint8_t)(w.record->object_type)); w.z=low_byte(w.z,(uint8_t)(w.z&(240))); if(!(uint8_t)w.z) goto target_height;
    if(w.record->object_type==20) goto target_height;
    if(w.record->object_type==21) goto target_height;
    w.z=low_word(w.z,(uint16_t)(w.record->f6C)); w.z=sign_word(w.z); 
    w.z<<=(w.record->u04.s04.u04.s04.kind==8?6:7);

    if(((int32_t)w.record->f42)<0) {
        if((int32_t)w.z<w.record->position_y) goto target_height;
        if((int32_t)w.z<((int32_t)w.record->view_e)) goto target_height;
    } else {
        w.z=0u-w.z; { uint32_t n_=(uint32_t)(0x800000); w.z+=n_; } if((int32_t)w.z>w.record->position_y) goto target_height;
        if((int32_t)w.z>=(int32_t)((int32_t)w.record->view_e)) goto target_height;
    }
    goto displacement;
target_height: w.z=(uint32_t)(w.record->view_e);
displacement:
    w.y=sign_word(w.y); w.rate_x=sign_word(w.rate_x);
    if(((int8_t)w.record->view_link)>=0) {
        w.rate_z=low_byte(w.rate_z,(uint8_t)(w.record->view_link)); w.rate_z=low_word(w.rate_z,(uint16_t)(int16_t)(int8_t)w.rate_z); shift=w.rate_z&63;
        if(shift>=32) { w.y=(uint32_t)(0); w.z=(uint32_t)(0); w.rate_x=(uint32_t)(0); }
        else { w.y<<=(shift); w.z<<=(shift); w.rate_x<<=(shift); }
        w.y&=(0x3fff); w.rate_x&=(0x3fff);
    }
    { uint32_t n_=(uint32_t)(w.x); w.y-=n_; } { uint32_t n_=(uint32_t)(w.rate_y); w.rate_x-=n_; } { uint32_t n_=(uint32_t)(w.primary); w.y+=n_; } { uint32_t n_=(uint32_t)(w.detail); w.rate_x+=n_; }
    w.rate_y=(uint32_t)(((uint32_t)w.record->height)); { uint32_t n_=(uint32_t)(w.rate_y); w.z-=n_; } w.rate_z=(uint32_t)(w.rate_x); w.rate_y=(uint32_t)(w.z); w.rate_x=(uint32_t)(w.y);
    w.primary=(uint32_t)(w.rate_x); if((int32_t)w.primary<0) w.primary=0u-w.primary;
    w.detail=(uint32_t)(w.rate_y); if((int32_t)w.detail<0) w.detail=0u-w.detail;
    w.x=(uint32_t)(w.rate_z); if((int32_t)w.x<0) w.x=0u-w.x;
    
    if((int32_t)w.detail>(int32_t)w.primary) { w.y=(uint32_t)((int32_t)w.x>(int32_t)w.detail?w.x:w.detail); }
    else { w.y=(uint32_t)((int32_t)w.x>(int32_t)w.primary?w.x:w.primary); }
    for(;;) { if((int32_t)w.y<0x4800) break;
        { unsigned n_=(unsigned)(2); w.rate_x=asr_long(w.rate_x,n_); } { unsigned n_=(unsigned)(2); w.rate_y=asr_long(w.rate_y,n_); } { unsigned n_=(unsigned)(2); w.rate_z=asr_long(w.rate_z,n_); } { unsigned n_=(unsigned)(2); w.y=asr_long(w.y,n_); } }
    w.primary=low_word(w.primary,(uint16_t)(0xc0)); AP_WAIT(AP_AFTER_NORMALIZE);
choose_limits:
    
    if(w.record->u04.s04.u04.s04.kind==8) { f->positive_roll=0xc000; f->positive_pitch=0x10000; f->hysteresis=0x18000;
        f->negative_roll=-0xc000; f->negative_pitch=-0x10000; f->negative_hysteresis=-0x18000; f->direction_limit=0x30000; f->steep_limit=0x80000; }
    else {
        w.primary=low_byte(w.primary,(uint8_t)(w.record->object_type)); w.primary=low_byte(w.primary,(uint8_t)(w.primary&(240))); 
        if((uint8_t)w.primary==16) { f->positive_roll=0x30000; f->positive_pitch=0x40000; f->hysteresis=0x50000;
            f->negative_roll=-0x30000; f->negative_pitch=-0x40000; f->negative_hysteresis=-0x50000; f->direction_limit=0x80000; f->steep_limit=0x80000; }
        else { f->positive_roll=0x10000; f->positive_pitch=0x10000; f->hysteresis=0x20000;
            f->negative_roll=-0x10000; f->negative_pitch=-0x10000; f->negative_hysteresis=-0x20000; f->direction_limit=0x20000; f->steep_limit=0x20000; }
    }
    autopilot_limits(f,h); (w.record->control_flags &= 0x79);
    w.primary=low_word(w.primary,(uint16_t)(((uint16_t)w.record->f92))); w.detail=low_word(w.detail,(uint16_t)(((uint16_t)w.record->f98))); w.x=low_word(w.x,(uint16_t)(w.record->f9E));
    { uint16_t n_=(uint16_t)(w.rate_x); w.primary=(uint32_t)((int32_t)(int16_t)w.primary*(int32_t)(int16_t)n_); } { uint16_t n_=(uint16_t)(w.rate_y); w.detail=(uint32_t)((int32_t)(int16_t)w.detail*(int32_t)(int16_t)n_); } { uint16_t n_=(uint16_t)(w.rate_z); w.x=(uint32_t)((int32_t)(int16_t)w.x*(int32_t)(int16_t)n_); } { uint32_t n_=(uint32_t)(w.primary); w.x+=n_; } { uint32_t n_=(uint32_t)(w.detail); w.x+=n_; }
    w.z=(uint32_t)(w.x); if((int32_t)w.z<0) w.z=0u-w.z;
    w.primary=low_word(w.primary,(uint16_t)(w.record->f94)); w.detail=low_word(w.detail,(uint16_t)(w.record->f9A)); w.y=low_word(w.y,(uint16_t)(w.record->fA0));
    { uint16_t n_=(uint16_t)(w.rate_x); w.primary=(uint32_t)((int32_t)(int16_t)w.primary*(int32_t)(int16_t)n_); } { uint16_t n_=(uint16_t)(w.rate_y); w.detail=(uint32_t)((int32_t)(int16_t)w.detail*(int32_t)(int16_t)n_); } { uint16_t n_=(uint16_t)(w.rate_z); w.y=(uint32_t)((int32_t)(int16_t)w.y*(int32_t)(int16_t)n_); } { uint32_t n_=(uint32_t)(w.primary); w.y+=n_; } { uint32_t n_=(uint32_t)(w.detail); w.y+=n_; }
    w.primary=(uint32_t)(w.y); if((int32_t)w.primary<0) w.primary=0u-w.primary; 
    if((int32_t)w.z<=(int32_t)w.primary) { (w.record->control_flags |= 8); w.x=(uint32_t)(w.y); }
    else { (w.record->control_flags &= 0xf7); }
    w.y=(uint32_t)(w.x);
    if((int32_t)w.y<0) { (w.record->control_flags &= 0xfe); int is_roll=((w.record->control_flags & (1u << 3)) != 0);
        
        if((int32_t)w.x>=(is_roll?f->negative_roll:f->negative_pitch)) goto aligned; }
    else { (w.record->control_flags |= 1); int is_roll=((w.record->control_flags & (1u << 3)) != 0);
        
        if((int32_t)w.x<=(is_roll?f->positive_roll:f->positive_pitch)) goto aligned; }
    w.primary=low_byte(w.primary,(uint8_t)(w.record->control_flags)); w.primary=low_byte(w.primary,(uint8_t)(w.primary&(8))); if((uint8_t)w.primary) goto pitch_control;
    w.y=(uint32_t)(w.x); if((int32_t)w.y<0) w.y=0u-w.y;
    w.primary=low_byte(w.primary,(uint8_t)(w.record->control_flags)); w.primary=low_byte(w.primary,(uint8_t)(w.primary&(2)));
    if((uint8_t)w.primary) { if((int32_t)w.y<f->hysteresis) goto finished; }
    if((int32_t)w.y<f->steep_limit) (w.record->control_flags |= 128);
    if((int32_t)w.y>=f->direction_limit) goto negative_turn_direction;
    w.primary=low_word(w.primary,(uint16_t)(((uint16_t)w.record->f96))); w.detail=low_word(w.detail,(uint16_t)(((uint16_t)w.record->f9C))); w.z=low_word(w.z,(uint16_t)(((uint16_t)w.record->fA2)));
    { uint16_t n_=(uint16_t)(w.rate_x); w.primary=(uint32_t)((int32_t)(int16_t)w.primary*(int32_t)(int16_t)n_); } { uint16_t n_=(uint16_t)(w.rate_y); w.detail=(uint32_t)((int32_t)(int16_t)w.detail*(int32_t)(int16_t)n_); } { uint16_t n_=(uint16_t)(w.rate_z); w.z=(uint32_t)((int32_t)(int16_t)w.z*(int32_t)(int16_t)n_); } { uint32_t n_=(uint32_t)(w.primary); w.z+=n_; }
    difference=native_add_sign32((int32_t)w.z,(int32_t)w.detail); { uint32_t n_=(uint32_t)(w.detail); w.z+=n_; } if(difference<0) goto negative_turn_direction;
    (w.record->control_flags |= 32); goto turn_direction_ready;
negative_turn_direction: (w.record->control_flags &= 0xdf);
turn_direction_ready:
    (w.record->control_flags &= 0xfd); w.y=swapped(w.y); if((int16_t)w.y>10) w.y=(uint32_t)(10);
    w.primary=low_byte(w.primary,(uint8_t)(w.record->object_type)); w.primary=low_byte(w.primary,(uint8_t)(w.primary&(240))); 
    if((uint8_t)w.primary==16) goto aircraft_turn;
    w.root=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.turn_rate_tables))); { uint16_t n_=(uint16_t)(w.y); w.y=low_word(w.y,(uint16_t)(w.y+n_)); } w.y=low_word(w.y,(uint16_t)(turn_rate_at(w.root,w.y)));
if((int32_t)w.x>=0) w.y=low_word(w.y,(uint16_t)(0u-w.y)); goto choose_roll_input;
aircraft_turn:
    
    if(w.record->object_type==20) w.root=((uint8_t *)(uintptr_t)((uint8_t *)native_game_image.turn_rate_tables[4]));
    else { w.root=(w.record->u04.s04.u04.s04.kind==8)?(uint8_t *)native_game_image.turn_rate_tables[4]:(uint8_t *)native_game_image.turn_rate_tables[2]; }
    { uint16_t n_=(uint16_t)(w.y); w.y=low_word(w.y,(uint16_t)(w.y+n_)); } w.y=low_word(w.y,(uint16_t)(turn_rate_at(w.root,w.y))); if(((int16_t)w.record->f6C)>=0x1800) { unsigned n_=(unsigned)(1); w.y=low_word(w.y,asr_word(w.y,n_)); }
    w.primary=(uint32_t)(w.x); if((int32_t)w.primary<0) { w.y=low_word(w.y,(uint16_t)(0u-w.y)); w.primary=0u-w.primary; }
    w.z=low_word(w.z,(uint16_t)(w.record->angle_z)); 
    if((int16_t)w.z>=0x1770) { if((int16_t)w.z<=0x5910) goto choose_roll_input; }
    w.detail=low_word(w.detail,(uint16_t)(w.record->u66.s66.angle_x)); 
    if((int16_t)w.detail<=0x6a40) { if((int16_t)w.detail>0x640) goto choose_roll_input; }
    { uint16_t n_=(uint16_t)(((uint16_t)w.record->f96)); w.rate_x=(uint32_t)((int32_t)(int16_t)w.rate_x*(int32_t)(int16_t)n_); } { uint16_t n_=(uint16_t)(((uint16_t)w.record->f9C)); w.rate_y=(uint32_t)((int32_t)(int16_t)w.rate_y*(int32_t)(int16_t)n_); } { uint16_t n_=(uint16_t)(((uint16_t)w.record->fA2)); w.rate_z=(uint32_t)((int32_t)(int16_t)w.rate_z*(int32_t)(int16_t)n_); }
    { uint32_t n_=(uint32_t)(w.rate_x); w.rate_z+=n_; } difference=native_add_sign32((int32_t)w.rate_z,(int32_t)w.rate_y); { uint32_t n_=(uint32_t)(w.rate_y); w.rate_z+=n_; }
    if(difference<0) { w.detail=(uint32_t)(0x300000); w.rate_z=(uint32_t)(w.detail); { uint32_t n_=(uint32_t)(w.primary); w.detail-=n_; } { uint32_t n_=(uint32_t)(w.rate_z); w.detail+=n_; } w.primary=(uint32_t)(w.detail); }
    { unsigned n_=(unsigned)(8); w.primary=asr_long(w.primary,n_); } 
    if((int16_t)w.primary>0x3000) w.primary=low_word(w.primary,(uint16_t)(0x3000));
    else { if((int16_t)w.primary<=32) { if((int16_t)w.primary<0x1000) w.primary=low_word(w.primary,(uint16_t)(0x1000)); }
        else { if((int16_t)w.primary<0x1800) w.primary=low_word(w.primary,(uint16_t)(0x1800)); } }
    if(w.record->f7A!=3) { if(w.record->f7A!=4) goto apply_turn; }

    if((int16_t)w.y<0) {
        w.x=low_byte(w.x,(uint8_t)(w.record->control_flags)); w.x=low_byte(w.x,(uint8_t)(w.x&(96))); 
        if((uint8_t)w.x==96) { if((int16_t)w.z>=0x3840) { if((int16_t)w.z<0x6d60) goto fixed_right_turn; } }
        if((int16_t)w.z<=0x3840) goto apply_turn;
        if((int16_t)w.z>0x68b0) goto apply_turn;
        if((int16_t)w.z>0x6720) { w.y=(uint32_t)(0); goto apply_turn; }
fixed_right_turn: w.y=low_word(w.y,(uint16_t)(240)); goto apply_turn;
    } else {
        w.x=low_byte(w.x,(uint8_t)(w.record->control_flags)); w.x=low_byte(w.x,(uint8_t)(w.x&(96))); 
        if((uint8_t)w.x==96) { if((int16_t)w.z<=0x3840) { if((int16_t)w.z>0x320) goto fixed_left_turn; } }
        if((int16_t)w.z>=0x3840) goto apply_turn;
        if((int16_t)w.z<0x7d0) goto apply_turn;
        if((int16_t)w.z<0x960) { w.y=(uint32_t)(0); goto apply_turn; }
fixed_left_turn: w.y=low_word(w.y,(uint16_t)((uint16_t)-240));
    }
apply_turn:
    w.x=low_byte(w.x,(uint8_t)(w.record->u04.s04.u04.s04.kind)); if(!(uint8_t)w.x) goto turn_child;
    if((uint8_t)w.x==1) goto turn_child;
    if((uint8_t)w.x!=8) goto finished;
    w.x=low_word(w.x,(uint16_t)(w.record->u00.s00.u02.f02w)); w.x=low_word(w.x,(uint16_t)(w.x&(128))); if((uint16_t)w.x) goto finished;
turn_child: AP_WAIT(AP_AFTER_TURN);
publish_turn:
    w.detail=low_byte(w.detail,(uint8_t)(w.record->object_type)); w.detail=low_byte(w.detail,(uint8_t)(w.detail&(240))); 
    if((uint8_t)w.detail!=16) { (w.record->pending_sign = (uint16_t)w.y); (w.record->u50.s50.f52 = 0); (w.record->u50.s50.pending = 0); }
    if(w.record->u04.s04.u04.s04.kind==8) { unsigned n_=(unsigned)(1); w.primary=low_word(w.primary,asr_word(w.primary,n_)); }
    (w.record->f7E = (uint16_t)w.primary); goto finished;
choose_roll_input:
    ((void)0);
    if(!(uint16_t)w.y) w.x=(uint32_t)(0);
    else if((int16_t)w.y>0) { if((int16_t)w.y>w.record->u56.s56.f58) w.x=low_byte(w.x,(uint8_t)(128)); else w.x=(uint32_t)(0); }
    else { if((int16_t)w.y<w.record->u56.s56.f58) w.x=low_byte(w.x,(uint8_t)(64)); else w.x=(uint32_t)(0); }
    w.detail=low_byte(w.detail,(uint8_t)(w.record->controls)); w.detail=low_byte(w.detail,(uint8_t)(w.detail&(3))); w.detail=low_byte(w.detail,(uint8_t)(w.detail|(w.x))); (w.record->controls = (uint8_t)w.detail);
    w.primary=low_byte(w.primary,(uint8_t)(w.record->object_type)); w.primary=low_byte(w.primary,(uint8_t)(w.primary&(240))); if((uint8_t)w.primary==16) goto finished;
    (w.record->u50.s50.f52 = (uint16_t)w.y); (w.record->pending_sign = 0); (w.record->u50.s50.pending = 0); goto finished;
pitch_control:
    w.y=(uint32_t)(w.x); if((int32_t)w.y<0) w.y=0u-w.y;
    w.primary=low_byte(w.primary,(uint8_t)(w.record->control_flags)); w.primary=low_byte(w.primary,(uint8_t)(w.primary&(4)));
    if((uint8_t)w.primary) { if((int32_t)w.y<=f->hysteresis) goto finished; }
    if((int32_t)w.y>=f->direction_limit) goto negative_pitch_direction;
    w.primary=low_word(w.primary,(uint16_t)(((uint16_t)w.record->f96))); w.detail=low_word(w.detail,(uint16_t)(((uint16_t)w.record->f9C))); w.z=low_word(w.z,(uint16_t)(((uint16_t)w.record->fA2)));
    { uint16_t n_=(uint16_t)(w.rate_x); w.primary=(uint32_t)((int32_t)(int16_t)w.primary*(int32_t)(int16_t)n_); } { uint16_t n_=(uint16_t)(w.rate_y); w.detail=(uint32_t)((int32_t)(int16_t)w.detail*(int32_t)(int16_t)n_); } { uint16_t n_=(uint16_t)(w.rate_z); w.z=(uint32_t)((int32_t)(int16_t)w.z*(int32_t)(int16_t)n_); } { uint32_t n_=(uint32_t)(w.primary); w.z+=n_; }
    difference=native_add_sign32((int32_t)w.z,(int32_t)w.detail); { uint32_t n_=(uint32_t)(w.detail); w.z+=n_; } if(difference<0) goto negative_pitch_direction;
    (w.record->control_flags |= 64); goto pitch_direction_ready;
negative_pitch_direction: (w.record->control_flags &= 0xbf);
pitch_direction_ready:
    (w.record->control_flags &= 0xfb); w.y=swapped(w.y); if((int16_t)w.y>10) w.y=(uint32_t)(10);
    w.primary=low_byte(w.primary,(uint8_t)(w.record->object_type)); w.primary=low_byte(w.primary,(uint8_t)(w.primary&(240))); 
    if((uint8_t)w.primary!=16) w.root=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.turn_rate_tables)));
    else { w.root=(w.record->object_type==20)?(uint8_t *)native_game_image.turn_rate_tables[3]:(uint8_t *)native_game_image.turn_rate_tables[1]; }
    { uint16_t n_=(uint16_t)(w.y); w.y=low_word(w.y,(uint16_t)(w.y+n_)); } w.y=low_word(w.y,(uint16_t)(turn_rate_at(w.root,w.y))); if((int32_t)w.x>=0) w.y=low_word(w.y,(uint16_t)(0u-w.y));
    w.x=low_byte(w.x,(uint8_t)(w.record->u04.s04.u04.s04.kind)); if(!(uint8_t)w.x) goto pitch_child;
    if((uint8_t)w.x==1) goto pitch_child;
    if((uint8_t)w.x!=8) goto finished;
    w.x=low_word(w.x,(uint16_t)(w.record->u00.s00.u02.f02w)); w.x=low_word(w.x,(uint16_t)(w.x&(128))); if((uint16_t)w.x) goto finished;
pitch_child: AP_WAIT(AP_AFTER_PITCH);
publish_pitch:
    w.detail=low_byte(w.detail,(uint8_t)(w.record->object_type)); w.detail=low_byte(w.detail,(uint8_t)(w.detail&(240))); if((uint8_t)w.detail==16) goto finished;
    (w.record->u50.s50.pending = (uint16_t)w.y); (w.record->u50.s50.f52 = 0); (w.record->pending_sign = 0); goto finished;
aligned:
    w.primary=low_byte(w.primary,(uint8_t)(w.record->object_type)); w.primary=low_byte(w.primary,(uint8_t)(w.primary&(240))); 
    if((uint8_t)w.primary!=16) { (w.record->u50.s50.pending = 0); (w.record->u50.s50.f52 = 0); (w.record->pending_sign = 0); }
    w.primary=low_byte(w.primary,(uint8_t)(w.record->control_flags)); w.primary=low_byte(w.primary,(uint8_t)(w.primary&(8)));
    if(!(uint8_t)w.primary) { (w.record->control_flags |= 2); (w.record->control_flags |= 32); goto latch_phase; }
    w.primary=low_word(w.primary,(uint16_t)(((uint16_t)w.record->f96))); w.detail=low_word(w.detail,(uint16_t)(((uint16_t)w.record->f9C))); w.x=low_word(w.x,(uint16_t)(((uint16_t)w.record->fA2)));
    { uint16_t n_=(uint16_t)(w.rate_x); w.primary=(uint32_t)((int32_t)(int16_t)w.primary*(int32_t)(int16_t)n_); } { uint16_t n_=(uint16_t)(w.rate_y); w.detail=(uint32_t)((int32_t)(int16_t)w.detail*(int32_t)(int16_t)n_); } { uint16_t n_=(uint16_t)(w.rate_z); w.x=(uint32_t)((int32_t)(int16_t)w.x*(int32_t)(int16_t)n_); } { uint32_t n_=(uint32_t)(w.primary); w.x+=n_; }
    difference=native_add_sign32((int32_t)w.x,(int32_t)w.detail); { uint32_t n_=(uint32_t)(w.detail); w.x+=n_; }
    if(difference<0) { w.x=(uint32_t)(w.y); goto pitch_direction_ready; }
    (w.record->control_flags |= 4); (w.record->control_flags |= 64);
latch_phase:
    old=w.record->control_flags; w.record->control_flags = (uint8_t)(old^1);
toggle_phase:
    (w.record->control_flags |= 16); goto finished;
/* Maneuver sequence arms. Shared countdown and attitude tests retain the
 * source's signed word comparisons and overlapping record-byte flags. */
throttle_phase:
    if(((int8_t)w.record->phase_byte)<96) (w.record->controls |= 1); else (w.record->controls &= 0xfc);
    if(((int16_t)w.record->speed)>=0x840) { (w.record->u04.s04.u04.s04.kind = 36); (w.record->maneuver_timer = 60); } goto toggle_phase;
loop_countdown:
    ((void)0); if(((int16_t)w.record->maneuver_timer)>=0) goto toggle_phase;
    w.record->status &= (uint8_t)~(1u << 4); (w.record->u04.s04.u04.s04.kind = 37);
loop:
    w.root=((uint8_t *)(uintptr_t)((uint8_t *)native_game_image.turn_rate_tables[1])); w.y=(uint32_t)(-40); w.z=low_word(w.z,(uint16_t)(w.record->u66.s66.angle_x));
    if(!((w.record->status & (1u << 4)) != 0)) { if((int16_t)w.z<0x3840) AP_WAIT(AP_AFTER_LOOP_PITCH); w.record->status |= (uint8_t)(1u << 4); }
    if((int16_t)w.z>=0x68b0) AP_WAIT(AP_AFTER_LOOP_PITCH);
    w.y=(uint32_t)(0); AP_WAIT(AP_AFTER_LOOP_LEVEL);
clear_loop_stick: (w.record->controls = 0); (w.record->u04.s04.u04.s04.kind = 38);
height_phase: if(w.record->position_y>0x240000) goto reset_guidance; goto toggle_phase;
begin_bank: w.record->status &= (uint8_t)~(1u << 3); w.record->status &= (uint8_t)~(1u << 4); (w.record->u04.s04.u04.s04.kind = 12); (w.record->maneuver_timer = 15);
bank_countdown: ((void)0); if(((int16_t)w.record->maneuver_timer)>0) goto hold_maneuver;
    (w.record->u04.s04.u04.s04.kind = 13);
bank_arc:
    w=autopilot_table_term(w,(uint8_t *)native_game_image.turn_rate_tables[2],16,h); w.z=low_word(w.z,(uint16_t)(w.record->angle_z));
    if(((w.record->status & (1u << 4)) != 0)) goto bank_arc_exit;
    if(!((w.record->status & (1u << 3)) != 0)) { if((int16_t)w.z>=0x3840) AP_WAIT(AP_AFTER_BANK_ROLL); w.record->status |= (uint8_t)(1u << 3); }
    if((int16_t)w.z<0x3840) AP_WAIT(AP_AFTER_BANK_ROLL); w.record->status |= (uint8_t)(1u << 4);
bank_arc_exit:
    if((int16_t)w.z<0x320) goto reset_guidance; if((int16_t)w.z>=0x6e00) w.y=(uint32_t)(0); AP_WAIT(AP_AFTER_BANK_ROLL);
begin_pitch_arc: w.record->status &= (uint8_t)~(1u << 3); w.record->status &= (uint8_t)~(1u << 4); (w.record->u04.s04.u04.s04.kind = 15); (w.record->maneuver_timer = 15);
pitch_arc_countdown: ((void)0); if(((int16_t)w.record->maneuver_timer)>0) goto hold_maneuver; (w.record->u04.s04.u04.s04.kind = 16);
pitch_arc:
    w=autopilot_table_term(w,(uint8_t *)native_game_image.turn_rate_tables[1],12,h); w.y=low_word(w.y,(uint16_t)(0u-w.y)); w.z=low_word(w.z,(uint16_t)(w.record->u66.s66.angle_x));
    if(((w.record->status & (1u << 4)) != 0)) goto pitch_arc_exit;
    if(!((w.record->status & (1u << 3)) != 0)) { if((int16_t)w.z<=0x3840) AP_WAIT(AP_AFTER_PITCH_ARC); w.record->status |= (uint8_t)(1u << 3); }
    if((int16_t)w.z>0x3840) AP_WAIT(AP_AFTER_PITCH_ARC); w.record->status |= (uint8_t)(1u << 4);
pitch_arc_exit: if((int16_t)w.z>0x3840) goto reset_guidance; AP_WAIT(AP_AFTER_PITCH_ARC);
begin_level_roll: w.record->status &= (uint8_t)~(1u << 3); w.record->status &= (uint8_t)~(1u << 4); (w.record->u04.s04.u04.s04.kind = 18); (w.record->maneuver_timer = 15);
level_roll_countdown: ((void)0); if(((int16_t)w.record->maneuver_timer)>0) goto hold_maneuver; (w.record->u04.s04.u04.s04.kind = 19);
level_roll:
    w=autopilot_table_term(w,(uint8_t *)native_game_image.turn_rate_tables[2],16,h); w.z=low_word(w.z,(uint16_t)(w.record->angle_z));
    if(!((w.record->status & (1u << 3)) != 0)) { if((int16_t)w.z>=0x3840) AP_WAIT(AP_AFTER_LEVEL_ROLL); w.record->status |= (uint8_t)(1u << 3); }
    if((int16_t)w.z==0x3840) { (w.record->u04.s04.u04.s04.kind = 15); (w.record->maneuver_timer = 2); goto pitch_arc_countdown; }
    if((int16_t)w.z>=0x35c0) { w.record->u00.s00.u02.s02.f03 |= (uint8_t)(1u << 4); w.y=(uint32_t)(0); } AP_WAIT(AP_AFTER_LEVEL_ROLL);
begin_reverse_pitch: w.record->status &= (uint8_t)~(1u << 3); (w.record->u04.s04.u04.s04.kind = 21); (w.record->maneuver_timer = 15);
reverse_pitch_countdown: ((void)0); if(((int16_t)w.record->maneuver_timer)>0) goto hold_maneuver; (w.record->u04.s04.u04.s04.kind = 22);
reverse_pitch:
    w=autopilot_table_term(w,(uint8_t *)native_game_image.turn_rate_tables[1],12,h); w.y=low_word(w.y,(uint16_t)(0u-w.y)); w.z=low_word(w.z,(uint16_t)(w.record->u66.s66.angle_x));
    if(!((w.record->status & (1u << 3)) != 0)) { if((int16_t)w.z<=0x3840) AP_WAIT(AP_AFTER_REVERSE_PITCH); w.record->status |= (uint8_t)(1u << 3); }
    if((int16_t)w.z>0x3840) AP_WAIT(AP_AFTER_REVERSE_PITCH); (w.record->u04.s04.u04.s04.kind = 13); goto bank_arc;
begin_combined: w.record->status &= (uint8_t)~(1u << 3); w.record->status &= (uint8_t)~(1u << 4); (w.record->u04.s04.u04.s04.kind = 24); (w.record->maneuver_timer = 15);
combined_countdown: ((void)0); if(((int16_t)w.record->maneuver_timer)>0) goto hold_maneuver; (w.record->u04.s04.u04.s04.kind = 25);
combined_roll:
    w=autopilot_table_term(w,(uint8_t *)native_game_image.turn_rate_tables[2],14,h); w.z=low_word(w.z,(uint16_t)(w.record->angle_z));
    if(((w.record->status & (1u << 4)) != 0)) goto combined_exit;
    if(!((w.record->status & (1u << 3)) != 0)) { if((int16_t)w.z>=0x3840) AP_WAIT(AP_AFTER_COMBINED_ROLL); w.record->status |= (uint8_t)(1u << 3); }
    if((int16_t)w.z<0x3840) AP_WAIT(AP_AFTER_COMBINED_ROLL); w.record->status |= (uint8_t)(1u << 4);
combined_exit: if((int16_t)w.z<0x3840) goto reset_guidance; AP_WAIT(AP_AFTER_COMBINED_ROLL);
combined_pitch: w=autopilot_table_term(w,(uint8_t *)native_game_image.turn_rate_tables[1],14,h); w.y=low_word(w.y,(uint16_t)(0u-w.y)); AP_WAIT(AP_AFTER_COMBINED_PITCH);
begin_reverse_roll: w.record->status &= (uint8_t)~(1u << 3); w.record->status &= (uint8_t)~(1u << 4); (w.record->u04.s04.u04.s04.kind = 27); (w.record->maneuver_timer = 15);
reverse_roll_countdown: ((void)0); if(((int16_t)w.record->maneuver_timer)>0) goto hold_maneuver; (w.record->u04.s04.u04.s04.kind = 28);
reverse_roll:
    w=autopilot_table_term(w,(uint8_t *)native_game_image.turn_rate_tables[2],16,h); w.z=low_word(w.z,(uint16_t)(w.record->angle_z));
    if(!((w.record->status & (1u << 3)) != 0)) { if((int16_t)w.z>=0x3840) AP_WAIT(AP_AFTER_REVERSE_ROLL); w.record->status |= (uint8_t)(1u << 3); }
    if((int16_t)w.z==0x3840) goto begin_dive;
    if((int16_t)w.z>=0x35c0) { w.record->u00.s00.u02.s02.f03 |= (uint8_t)(1u << 4); w.y=(uint32_t)(0); } AP_WAIT(AP_AFTER_REVERSE_ROLL);
begin_dive: w.record->status &= (uint8_t)~(1u << 4); (w.record->u04.s04.u04.s04.kind = 30); (w.record->maneuver_timer = 10);
dive_countdown: ((void)0); if(((int16_t)w.record->maneuver_timer)>0) goto hold_maneuver; (w.record->u04.s04.u04.s04.kind = 31);
dive:
    w=autopilot_table_term(w,(uint8_t *)native_game_image.turn_rate_tables[1],8,h); w.y=low_word(w.y,(uint16_t)(0u-w.y)); w.z=low_word(w.z,(uint16_t)(w.record->u66.s66.angle_x)); w.x=low_word(w.x,(uint16_t)(w.record->angle_z));
    if((int16_t)w.x>0x5460) goto dive_upright; if((int16_t)w.x<0x1c20) goto dive_upright;
    if(!((w.record->status & (1u << 4)) != 0)) { if((int16_t)w.z>0x3840) AP_WAIT(AP_AFTER_DIVE_PITCH); w.record->status |= (uint8_t)(1u << 4); }
    if((int16_t)w.z<0x960) AP_WAIT(AP_AFTER_DIVE_PITCH); goto dive_level;
dive_upright:
    if(!((w.record->status & (1u << 4)) != 0)) { if((int16_t)w.z<0x3840) AP_WAIT(AP_AFTER_DIVE_PITCH); w.record->status |= (uint8_t)(1u << 4); }
    if((int16_t)w.z>=0x6720) AP_WAIT(AP_AFTER_DIVE_PITCH);
dive_level: w.y=(uint32_t)(0); AP_WAIT(AP_AFTER_DIVE_LEVEL);
begin_climb: w.record->status &= (uint8_t)~(1u << 4); (w.record->u04.s04.u04.s04.kind = 33); (w.record->maneuver_timer = 25);
climb_countdown: ((void)0); if(((int16_t)w.record->maneuver_timer)>0) goto hold_maneuver; (w.record->u04.s04.u04.s04.kind = 34);
climb:
    w=autopilot_table_term(w,(uint8_t *)native_game_image.turn_rate_tables[1],8,h); w.z=low_word(w.z,(uint16_t)(w.record->u66.s66.angle_x)); w.x=low_word(w.x,(uint16_t)(w.record->angle_z));
    if((int16_t)w.x>0x5460) goto climb_upright; if((int16_t)w.x<0x1c20) goto climb_upright;
    if(!((w.record->status & (1u << 4)) != 0)) { if((int16_t)w.z<0x3840) AP_WAIT(AP_AFTER_CLIMB_PITCH); w.record->status |= (uint8_t)(1u << 4); }
    if((int16_t)w.z>0x6720) AP_WAIT(AP_AFTER_CLIMB_PITCH); goto climb_level;
climb_upright:
    if(!((w.record->status & (1u << 4)) != 0)) { if((int16_t)w.z>0x3840) AP_WAIT(AP_AFTER_CLIMB_PITCH); w.record->status |= (uint8_t)(1u << 4); }
    if((int16_t)w.z<=0x960) AP_WAIT(AP_AFTER_CLIMB_PITCH);
climb_level: w.y=(uint32_t)(0); AP_WAIT(AP_AFTER_CLIMB_LEVEL);
finish_climb: w.record->status |= (uint8_t)(1u << 3); (w.record->u04.s04.u04.s04.kind = 22); goto reverse_pitch;
final_countdown: ((void)0); if(((int16_t)w.record->maneuver_timer)>0) goto hold_maneuver; (w.record->u04.s04.u04.s04.kind = 2);
simple_roll:
    w.x=(uint32_t)(0); w=autopilot_table_term(w,(uint8_t *)native_game_image.turn_rate_tables[2],16,h); w.primary=low_word(w.primary,(uint16_t)(0x1c20)); w.detail=low_word(w.detail,(uint16_t)(0x5460)); w.z=low_word(w.z,(uint16_t)(w.record->angle_z));
    if((int16_t)w.z>=0x3840) w.primary=low_word(w.primary,(uint16_t)(w.detail));
    if((int16_t)w.z>=(int16_t)w.primary) { uint16_t n_=(uint16_t)(1); w.x=low_word(w.x,(uint16_t)(w.x+n_)); }
    difference=(int16_t)w.z-(int16_t)w.primary; { uint16_t n_=(uint16_t)(w.primary); w.z=low_word(w.z,(uint16_t)(w.z-n_)); } if(difference<0) w.z=low_word(w.z,(uint16_t)(0u-w.z));
    if((int16_t)w.z<0x4b0) { (w.record->u04.s04.u04.s04.kind = 7); (w.record->maneuver_timer = 32); (w.record->controls &= 3); goto toggle_phase; }
if((uint16_t)w.x) w.y=low_word(w.y,(uint16_t)(0u-w.y)); AP_WAIT(AP_AFTER_SIMPLE_ROLL);
wait_pitch:
    ((void)0); if(((int16_t)w.record->maneuver_timer)<0) goto reset_guidance;
    w=autopilot_table_term(w,(uint8_t *)native_game_image.turn_rate_tables[1],8,h); w.y=low_word(w.y,(uint16_t)(0u-w.y)); AP_WAIT(AP_AFTER_WAIT_PITCH);
rate_roll:
    w.detail=low_word(w.detail,(uint16_t)(0x7080)); { uint16_t n_=(uint16_t)(w.primary); w.detail=low_word(w.detail,(uint16_t)(w.detail-n_)); }
if(((int16_t)w.record->maneuver_timer)<0) goto release_guidance;
    w.x=(uint32_t)(0); w=autopilot_table_term(w,(uint8_t *)native_game_image.turn_rate_tables[2],4,h); w.z=low_word(w.z,(uint16_t)(w.record->angle_z));
    if((int16_t)w.z>=0x3840) w.primary=low_word(w.primary,(uint16_t)(w.detail));
    if((int16_t)w.z>=(int16_t)w.primary) { uint16_t n_=(uint16_t)(1); w.x=low_word(w.x,(uint16_t)(w.x+n_)); }
    difference=(int16_t)w.z-(int16_t)w.primary; { uint16_t n_=(uint16_t)(w.primary); w.z=low_word(w.z,(uint16_t)(w.z-n_)); } if(difference<0) w.z=low_word(w.z,(uint16_t)(0u-w.z));
    w.primary=low_word(w.primary,(uint16_t)(0x1000)); if((int16_t)w.z<(int16_t)w.rate_x) AP_WAIT(AP_AFTER_RATE_NEUTRAL);
if((uint16_t)w.x) w.y=low_word(w.y,(uint16_t)(0u-w.y)); AP_WAIT(AP_AFTER_RATE_ROLL);
hold_maneuver: w.record->u00.s00.u02.s02.f03 |= (uint8_t)(1u << 4); goto toggle_phase;
reset_guidance:
    if(((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0)) { if(((int8_t)native_game_image.command_status_byte)>=0) goto begin_level_countdown; goto default_countdown; }
if(((int8_t)w.record->view_link)>=0) goto default_countdown;
    if(w.record->view_link==255) goto default_countdown;
    if(((int8_t)native_game_image.scene_dispatch_limit)>2) { w.primary=low_byte(w.primary,(uint8_t)(w.record->control_flags)); w.primary=low_byte(w.primary,(uint8_t)(w.primary&(96))); if((uint8_t)w.primary!=96) goto default_countdown; }
    w.primary=low_byte(w.primary,(uint8_t)(native_game_image.scene_dispatch_limit));
    if((int8_t)w.primary<=0) w.primary=low_word(w.primary,(uint16_t)(75));
    else { { uint8_t n_=(uint8_t)(1); w.primary=low_byte(w.primary,(uint8_t)(w.primary-n_)); } if(!(uint8_t)w.primary) w.primary=low_word(w.primary,(uint16_t)(37));
        else { { uint8_t n_=(uint8_t)(1); w.primary=low_byte(w.primary,(uint8_t)(w.primary-n_)); } w.primary=low_word(w.primary,(uint16_t)(!(uint8_t)w.primary?18:4)); } }
    (w.record->maneuver_timer = (uint16_t)w.primary); goto set_countdown_phase;
default_countdown: (w.record->maneuver_timer = 10);
set_countdown_phase: (w.record->u04.s04.u04.s04.kind = 6);
countdown_guidance:
    if(((w.record->status & (1u << 1)) != 0)) goto finished;
    if(((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0)) {
if(((int8_t)native_game_image.command_status_byte)<0) goto finished;
if(((int16_t)w.record->maneuver_timer)<0) goto start_bank; goto finished;
    }
if(((int16_t)w.record->maneuver_timer)<0) goto start_level;
    w.z=low_word(w.z,(uint16_t)(w.record->f6C)); w.z=sign_word(w.z); w.z<<=(6);
    if(((int32_t)w.record->f42)<0) { if((int32_t)w.z<w.record->position_y) goto finished;
        native_game_image.error_code = (uint16_t)(60); AP_WAIT(AP_AFTER_FAULT); }
    w.z=0u-w.z; { uint32_t n_=(uint32_t)(0x800000); w.z+=n_; } if((int32_t)w.z<w.record->position_y) goto start_level; goto finished;
begin_level_countdown: (w.record->u04.s04.u04.s04.kind = 10); (w.record->maneuver_timer = native_game_image.text_always?36:60);
level_countdown: ((void)0); if(((int16_t)w.record->maneuver_timer)<0) goto release_guidance; goto finished;
release_guidance: (w.record->u04.s04.u04.s04.kind = 0); (w.record->controls &= 3); goto finished;
clear_control_flags: (w.record->control_flags = 0);
finished:
    ((void)0); f->work=w; f->phase=AP_COMPLETE; return 1;
#undef AP_WAIT
}
/* The maneuver phase selects a game function. Results return as C values;
 * the caller's register state is published through the returned frame. */
static int update_autopilot_steering(AutopilotFrame *frame,const DynamicsHooks *hooks) {
    RecordSteeringState state={frame->work.detail,frame->work.x,frame->work.y,frame->work.record};
    switch(frame->phase) {
    case AP_AFTER_FAULT: case AP_AFTER_NORMALIZE: case AP_ORIGINAL_TRANSFER:
        return 0;
    case AP_AFTER_TURN:
        ((void)0);
        state=select_record_turn(state); break;
    case AP_AFTER_PITCH: case AP_AFTER_WAIT_PITCH:
        ((void)0);
        state=select_record_pitch(state); break;
    case AP_AFTER_SIMPLE_ROLL: case AP_AFTER_RATE_ROLL: case AP_AFTER_BANK_ROLL:
    case AP_AFTER_LEVEL_ROLL: case AP_AFTER_COMBINED_ROLL: case AP_AFTER_REVERSE_ROLL:
        ((void)0);
        state=select_record_roll(state); break;
    case AP_AFTER_RATE_NEUTRAL:
        ((void)0);
        state=select_record_neutral(state); break;
    case AP_AFTER_COMBINED_PITCH:
        ((void)0);
        state=select_record_pitch_preserving_controls(state); break;
    case AP_AFTER_LOOP_PITCH: case AP_AFTER_LOOP_LEVEL: case AP_AFTER_PITCH_ARC:
    case AP_AFTER_REVERSE_PITCH: case AP_AFTER_DIVE_PITCH: case AP_AFTER_DIVE_LEVEL:
    case AP_AFTER_CLIMB_PITCH: case AP_AFTER_CLIMB_LEVEL:
        ((void)0);
        state=select_record_pitch_branch(state); break;
    default: abort();
    }

    frame->work.detail=state.controls; frame->work.x=state.selection; frame->work.y=state.turn;
    return 1;
}
static void update_autopilot_direction(AutopilotFrame *frame,const DynamicsHooks *hooks) {
    DynamicsState *w=&frame->work;
    NormalizedVectorState state={w->primary,w->detail,w->x,w->y,w->z,w->rate_x,w->rate_y,w->rate_z,0,0};
    state=normalize_record_vector(state);
    w->primary=state.scale; w->detail=state.length; w->x=state.shift;
    w->y=state.planar_factor; w->z=state.height_ratio; w->rate_x=state.x; w->rate_y=state.y; w->rate_z=state.z;
}
int update_dynamics_record_action(AutopilotFrame *frame,const DynamicsHooks *hooks) {
    while(!advance_record_autopilot(frame,hooks)) {
        if(frame->phase==AP_AFTER_NORMALIZE) update_autopilot_direction(frame,hooks);
        else if(!update_autopilot_steering(frame,hooks)) return 0;
    }
    return 1;
}
int update_dynamics_record_zone_exit(ZoneExitFrame *frame,const GeometryHooks *hooks) {
    return advance_record_zone_exit(frame,hooks);
}
