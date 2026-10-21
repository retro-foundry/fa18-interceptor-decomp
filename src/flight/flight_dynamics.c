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
#include "game/stream.h"
#include "world/placement_records.h"
void update_dynamics_record_matrix(const RecordMatrixInput *input, RecordMatrixResult *result,
                                   RecordMatrixSideHook side_hook, void *context) {
    update_record_matrix(input, result, side_hook, context);
}
void update_dynamics_record_input(gaddr record, uint32_t incoming) {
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
static gaddr indexed(gaddr base,uint32_t offset) { return base+sign_word(offset); }
/* A word of one of the rate tables: `root` is a table's address, `offset` the byte offset (a signed word) into it. */
static int16_t turn_rate_at(gaddr root,uint32_t offset) {
    const int16_t *table=&native_game_image.page.c2.vars.turn_rate_tables[0][0]+(root-0xc2cc2au)/2;
    return table[(int16_t)offset/2];
}
/* An entry of the action table, by the signed byte offset the source computes (it has no bounds clamp). */
static uint32_t action_target_at(gaddr root,uint32_t offset) {
    const uint32_t *table=native_game_image.page.c2.vars.action_table+(root-0xc2baf8u)/4;
    return table[(int16_t)offset/4];
}
/* A packet pointer, by the signed byte offset (a multiple of four) the source computes; the root is $C4D790. */
static uint32_t descriptor_pointer_at(uint32_t offset) { return native_game_image.descriptor_pointers.at[(int16_t)offset/4]; }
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
    *a -= (uint32_t)native_simulation_applied(GAME_ADDR_OF(a),(int32_t)v);
}
#define B(f,id,v) do { w.f=low_byte(w.f,(uint8_t)(v)); } while(0)
#define W(f,id,v) do { w.f=low_word(w.f,(uint16_t)(v)); } while(0)
#define L(f,id,v) do { w.f=(uint32_t)(v); } while(0)
#define P(f,id,v) do { w.f=(gaddr)(v); } while(0)
#define PT(f,id,v) do { w.f=game_image_ptr((gaddr)(v)); } while(0)
#define PS(f,id,v) do { w.f=GAME_PTR(uint8_t,(v)); } while(0)
#define PR(id,v) do { w.record=CONTROL_RECORD(v); } while(0)
#define AB(f,id,v) do { uint8_t n_=(uint8_t)(v); w.f=low_byte(w.f,(uint8_t)(w.f+n_)); } while(0)
#define AW(f,id,v) do { uint16_t n_=(uint16_t)(v); w.f=low_word(w.f,(uint16_t)(w.f+n_)); } while(0)
#define AL(f,id,v) do { uint32_t n_=(uint32_t)(v); w.f+=n_; } while(0)
#define SB(f,id,v) do { uint8_t n_=(uint8_t)(v); w.f=low_byte(w.f,(uint8_t)(w.f-n_)); } while(0)
#define SW(f,id,v) do { uint16_t n_=(uint16_t)(v); w.f=low_word(w.f,(uint16_t)(w.f-n_)); } while(0)
#define SL(f,id,v) do { uint32_t n_=(uint32_t)(v); w.f-=n_; } while(0)
#define AND_B(f,id,v) do { w.f=low_byte(w.f,(uint8_t)(w.f&(v))); } while(0)
#define AND_W(f,id,v) do { w.f=low_word(w.f,(uint16_t)(w.f&(v))); } while(0)
#define AND_L(f,id,v) do { w.f&=(v); } while(0)
#define OR_B(f,id,v) do { w.f=low_byte(w.f,(uint8_t)(w.f|(v))); } while(0)
#define EW(f,id) do { w.f=low_word(w.f,(uint16_t)(int16_t)(int8_t)w.f); } while(0)
#define EL(f,id) do { w.f=sign_word(w.f); } while(0)
#define SWAP(f,id) do { w.f=swapped(w.f); } while(0)
#define ASW(f,id,n) do { unsigned n_=(unsigned)(n); w.f=low_word(w.f,asr_word(w.f,n_)); } while(0)
#define ASL(f,id,n) do { unsigned n_=(unsigned)(n); w.f=asr_long(w.f,n_); } while(0)
#define ALW(f,id,n) do { w.f=low_word(w.f,(uint16_t)(w.f<<(n))); } while(0)
#define ALL(f,id,n) do { w.f<<=(n); } while(0)
#define LSW(f,id,n) do { w.f=low_word(w.f,(uint16_t)w.f>>(n)); } while(0)
#define ROL(f,id,n) do { w.f=(w.f<<(n))|(w.f>>(32-(n))); } while(0)
#define NEGW(f,id) do { w.f=low_word(w.f,(uint16_t)(0u-w.f)); } while(0)
#define NEGL(f,id) do { w.f=0u-w.f; } while(0)
#define MUL(f,id,v) do { uint16_t n_=(uint16_t)(v); w.f=(uint32_t)((int32_t)(int16_t)w.f*(int32_t)(int16_t)n_); } while(0)
#define CB(a,b) ((void)0)
#define CW(a,b) ((void)0)
#define CL(a,b) ((void)0)
static int decrement(uint32_t *v,enum DynamicsValue id,const DynamicsHooks *h) {
    *v=low_word(*v,(uint16_t)(*v-1)); return (uint16_t)*v!=0xffff;
}
static void load_words(DynamicsState *w,uint8_t *a,uint16_t mask,int advance,const DynamicsHooks *h) {
    uint32_t *values[]={&w->primary,&w->detail,&w->x,&w->y,&w->z,&w->rate_x,&w->rate_y,&w->rate_z};
    unsigned i; const uint8_t *next=a;
    for(i=0;i<8;++i) if(mask&(1u<<i)) { *values[i]=sign_word(*(const uint16_t *)next); next+=2; }

    if(advance==2) w->geometry=GAME_ADDR_OF(next); else if(advance==4) w->table=GAME_ADDR_OF(next);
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
    P(table,DY_TABLE,0xc295e0u); P(table,DY_TABLE,indexed(w.table,view_parameter_word((int16_t)offset))); return w;
}
static DynamicsState restore_rates(DynamicsState w,DynamicsState saved,const DynamicsHooks *h) {
w.rate_x=saved.rate_x; w.rate_y=saved.rate_y; w.rate_z=saved.rate_z; w.record= saved.record; return restored(h,w);
}
static DynamicsState publish_record_coordinates(DynamicsState w,const DynamicsHooks *h) {
    ASL(x,DY_X,8); ASL(y,DY_Y,8); ASL(z,DY_Z,8);
    (w.record->u0A.s0A.x_fraction = (uint16_t)w.x); (w.record->z_fraction = (uint16_t)w.z); (w.record->height = w.y); return w;
}
static DynamicsState record_cell(DynamicsState w,const DynamicsHooks *h) {
    SWAP(x,DY_X); ROL(x,DY_X,4); SWAP(z,DY_Z); ROL(z,DY_Z,4);
    SW(x,DY_X,3); NEGW(x,DY_X); SW(z,DY_Z,3); NEGW(z,DY_Z); AW(z,DY_Z,w.z); AW(z,DY_Z,w.z); AW(z,DY_Z,w.x); return w;
}
int advance_record_dynamics(RecordDynamicsFrame *f,const DynamicsHooks *h) {
#define DYNAMICS_WAIT(selected,next) do { f->work=w; f->saved=saved; f->saved_record=saved_record; f->saved_root=saved_root; f->child=selected; f->phase=next; return 0; } while(0)

    DynamicsState w=f->work,saved=f->saved; gaddr saved_record=f->saved_record;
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
    L(primary,DY_PRIMARY,0);
    if((native_game_image.page.c4.vars.u59B4.stream_mode != 0)) {
        OR_B(primary,DY_PRIMARY,native_game_image.page.c4.vars.context_aux);
        if((uint8_t)w.primary) {
            if(!((w.record->u00.s00.u00.s00.flags & (1u << 6)) != 0)) goto complete;
            load_words(&w,(uint8_t *)w.record+102,0xe0,-1,h); saved_record=CONTROL_ADDR(w.record); saved_root=w.root;
            DYNAMICS_WAIT(DY_CELL_MATRIX,DYNAMICS_AFTER_CELL);
resume_cell: ((void)0); w.record= CONTROL_RECORD(saved_record); w.root=saved_root; w=restored(h,w);
            W(x,DY_X,((uint16_t)w.record->u0A.s0A.x_fraction)); W(z,DY_Z,((uint16_t)w.record->z_fraction)); EL(x,DY_X); EL(z,DY_Z); w=record_cell(w,h); (w.record->u0A.s0A.f0Ab = (uint8_t)w.z); goto complete;
        }
    }
    OR_B(primary,DY_PRIMARY,native_game_image.page.c4.vars.post_input_event); if((uint8_t)w.primary) goto complete;
    if((native_game_image.page.c4.vars.u59B4.stream_mode != 0)) {
        W(primary,DY_PRIMARY,native_game_image.page.c4.vars.u58DA.stream_skip); AND_W(primary,DY_PRIMARY,31); CW(w.primary,native_game_image.page.c4.vars.u59B4.stream_mode);
        if((uint16_t)w.primary==native_game_image.page.c4.vars.u59B4.stream_mode) { DYNAMICS_WAIT(DY_SELECTED_RECORD,DYNAMICS_AFTER_ZONE); }
resume_zone:;
    } else if(!(native_game_image.page.c4.vars.context_select != 0)) goto control_gates;
    W(primary,DY_PRIMARY,w.record->u00.s00.u00.head); W(detail,DY_DETAIL,w.primary); AND_W(primary,DY_PRIMARY,0x400);
    if((uint16_t)w.primary) {
        uint16_t timer=w.record->f4C;
        if((int16_t)timer>0) goto clear_expiry;
        w.record->u00.s00.u00.head &= (uint16_t)(0xfbff); B(x,DY_X,w.record->f62); CB(w.x,21); if((uint8_t)w.x==21) goto expire;
        AND_B(x,DY_X,240); CB(w.x,0); if(!(uint8_t)w.x) goto expire;
        CB(w.x,16); if((uint8_t)w.x==16 && !((w.record->u00.s00.u00.s00.flags & (1u << 3)) != 0) && !((w.record->u00.s00.u02.s02.f03 & (1u << 7)) != 0)) add_byte(h,&native_game_image.page.c4.vars.scene_dispatch_aux,1);
        if((native_game_image.page.c4.vars.u59B4.stream_mode != 0) && !((w.record->u00.s00.u02.s02.f03 & (1u << 7)) != 0) && !(w.record->u00.s00.u00.s00.f00b & (1u << 7))) goto clear_expiry;
expire:
        w.record->u00.s00.u00.head &= (uint16_t)(0xffbf); (w.record->f4C = 20); w.record->u00.s00.u00.s00.f00b &= (uint8_t)~(1u << 6); w.record->u00.s00.u00.head &= (uint16_t)(0xdfff); goto record_timer;
clear_expiry:
        w.record->u00.s00.u00.head &= (uint16_t)(0xdfff);
    }
    W(primary,DY_PRIMARY,w.detail); AND_W(detail,DY_DETAIL,0x1000); if((uint16_t)w.detail) goto control_gates;
    AND_W(primary,DY_PRIMARY,0x100); if(!(uint16_t)w.primary) goto zero_rates;
control_gates:
    if(((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0) && !(w.record->u04.s04.u04.s04.kind != 0)) { w.record->u00.s00.u02.s02.f03 |= (uint8_t)(1u << 4); goto record_controls; }
    W(primary,DY_PRIMARY,native_game_image.page.c4.vars.u58CC.cockpit_flags); AND_W(primary,DY_PRIMARY,64); if(!(uint16_t)w.primary) goto matrix;
    if((native_game_image.page.c4.vars.u59B4.stream_mode != 0)) { DYNAMICS_WAIT(DY_RECORD_ACTION,DYNAMICS_AFTER_ACTION); }
resume_action:
record_controls:
    DYNAMICS_WAIT(DY_RECORD_CONTROLS,DYNAMICS_AFTER_CONTROLS);
resume_controls: if((native_game_image.page.c4.vars.u59B4.stream_mode != 0)) goto record_warning;
    L(primary,DY_PRIMARY,w.record->f42);
    if((int32_t)w.primary<0) {
        NEGL(primary,DY_PRIMARY); if(((w.record->status & (1u << 1)) != 0)) goto action_warning;
        CW(w.record->u66.s66.f66w,0x3840); if(((int16_t)w.record->u66.s66.f66w)>0x3840) goto height_warning;
        CW(w.record->u66.s66.f66w,0x1e0); if(((int16_t)w.record->u66.s66.f66w)<0x1e0) goto height_warning;
        ALL(primary,DY_PRIMARY,4); CL(w.primary,((uint32_t)w.record->position_y)); if((int32_t)w.primary<w.record->position_y) goto height_warning;
warning_nine:
        if(((w.record->u00.s00.u02.s02.f03 & (1u << 7)) != 0)) goto record_warning;
        CW(native_game_image.page.c4.vars.message_code,0x9c06); if(native_game_image.page.c4.vars.message_code==0x9c06) goto record_warning;
        or_long(h,&native_game_image.page.c4.vars.u5B54.event_bits,128); W(primary,DY_PRIMARY,0x9c06); goto descent_alert;
    }
height_warning:
    CW(w.record->f6A,0x3840);
    if(((int16_t)w.record->f6A)>0x3840) { CW(w.record->f6A,0x6bd0); if(((int16_t)w.record->f6A)>0x6bd0) goto record_warning; }
    else { CW(w.record->f6A,0x4b0); if(((int16_t)w.record->f6A)<0x4b0) goto record_warning; }
    CL(((uint32_t)w.record->position_y),0x1800); if(w.record->position_y<=0x1800) goto warning_nine; goto record_warning;
action_warning:
    B(detail,DY_DETAIL,w.record->f7C); AND_B(detail,DY_DETAIL,15); if((uint8_t)w.detail) goto record_warning;
    ALL(primary,DY_PRIMARY,6); CL(w.primary,((uint32_t)w.record->position_y)); if((int32_t)w.primary<w.record->position_y) goto record_warning;
    CW(native_game_image.page.c4.vars.message_code,0xd02a); if(native_game_image.page.c4.vars.message_code==0xd02a) goto record_warning;
    or_long(h,&native_game_image.page.c4.vars.u5B54.event_bits,64); W(primary,DY_PRIMARY,0xd02a);
descent_alert:
    DYNAMICS_WAIT(DY_DESCENT_ALERT,DYNAMICS_AFTER_DESCENT);
resume_descent: goto matrix;
record_warning:
    W(primary,DY_PRIMARY,native_game_image.page.c4.vars.u59B4.stream_mode); CW(w.primary,native_game_image.page.c4.vars.target_record);
    if((uint16_t)w.primary==native_game_image.page.c4.vars.target_record && !(native_game_image.page.c4.vars.context_select != 0) && ((w.record->u00.s00.u02.s02.f03 & (1u << 0)) != 0)) {
        CW(native_game_image.page.c4.vars.message_code,0xd00a);
        if(native_game_image.page.c4.vars.message_code!=0xd00a) { W(primary,DY_PRIMARY,0xd00a); DYNAMICS_WAIT(DY_RECORD_ALERT,DYNAMICS_AFTER_ALERT);
resume_alert: or_long(h,&native_game_image.page.c4.vars.u5B54.event_bits,128); }
    }
    if(!((w.record->status & (1u << 1)) != 0)) {
        B(primary,DY_PRIMARY,w.record->f62); AND_B(primary,DY_PRIMARY,240); CB(w.primary,16);
        if((uint8_t)w.primary==16 && (w.record->u00.s00.u00.s00.f00b & (1u << 4))) {
            saved_record=CONTROL_ADDR(w.record); DYNAMICS_WAIT(DY_RECORD_SELECTOR,DYNAMICS_AFTER_SELECTOR);
resume_selector:
            ((void)0); w.record= CONTROL_RECORD(saved_record); w=restored(h,w);
        }
    }
matrix:
    B(primary,DY_PRIMARY,w.record->f62); AND_B(primary,DY_PRIMARY,240); CB(w.primary,48);
    if((uint8_t)w.primary==48 || !(w.record->u00.s00.u00.s00.f00b & (1u << 7))) {
        saved_record=CONTROL_ADDR(w.record); DYNAMICS_WAIT(DY_RECORD_MATRIX,DYNAMICS_AFTER_MATRIX);
resume_matrix:
        ((void)0); w.record= CONTROL_RECORD(saved_record); w=restored(h,w);
    }
    if(!(native_game_image.page.c4.vars.u59B4.stream_mode != 0)) goto root_flight;
    W(rate_x,DY_RATE_X,((uint16_t)w.record->f96)); W(rate_y,DY_RATE_Y,((uint16_t)w.record->f9C)); W(rate_z,DY_RATE_Z,((uint16_t)w.record->fA2)); ASW(rate_x,DY_RATE_X,2); ASW(rate_y,DY_RATE_Y,2); ASW(rate_z,DY_RATE_Z,2);
    W(primary,DY_PRIMARY,w.record->u00.s00.u00.head); AND_W(primary,DY_PRIMARY,256); if((uint16_t)w.primary) { w.record->u00.s00.u00.head &= (uint16_t)(0xfeff); goto zero_rates; }
    B(primary,DY_PRIMARY,w.record->f62); AND_B(primary,DY_PRIMARY,240); CB(w.primary,48); if((uint8_t)w.primary!=48) goto root_flight;
    L(z,DY_Z,((uint32_t)w.record->position_y));
    const int32_t vertical=native_simulation_delta(CONTROL_ADDR(w.record)+24,((int32_t)w.record->f42));
    signed_value=native_add_sign32((int32_t)w.z,vertical); AL(z,DY_Z,(uint32_t)vertical);
    if(signed_value<=0 || !w.z) { w.record->u00.s00.u00.s00.f00b |= (uint8_t)(1u << 7); L(z,DY_Z,0); }
    (w.record->position_y = w.z); load_longs(&w,(uint8_t *)w.record+62,0xe0,h); if((w.record->u00.s00.u00.s00.f00b & (1u << 7))) goto record_timer; goto integrate;
zero_rates:
    L(rate_x,DY_RATE_X,0); L(rate_y,DY_RATE_Y,0); L(rate_z,DY_RATE_Z,0); goto publish;
root_flight:
    W(primary,DY_PRIMARY,native_game_image.page.c4.vars.u58CC.cockpit_flags); AND_W(primary,DY_PRIMARY,64);
    if(!(uint16_t)w.primary) { L(rate_x,DY_RATE_X,0); L(rate_y,DY_RATE_Y,0); L(rate_z,DY_RATE_Z,0); }
    else {
        saved_record=CONTROL_ADDR(w.record); DYNAMICS_WAIT(DY_ROOT_FLIGHT,DYNAMICS_AFTER_ROOT);
resume_root:
        ((void)0); w.record= CONTROL_RECORD(saved_record); w=restored(h,w); load_longs(&w,(uint8_t *)w.record+62,0xe0,h);
        if((w.record->f62&0xf0)==0) {
            w.rate_x=(uint32_t)native_simulation_velocity_motion(CONTROL_ADDR(w.record)+62,(int32_t)w.rate_x);
            /* A filtered velocity can cross zero in the air while its
             * jointly integrated motion is nonzero. Only ground contact
             * makes C149BE's cleared Y rate cancel that motion. */
            if(w.rate_y || !(w.record->u00.s00.u02.f02w&0x80u))
                w.rate_y=(uint32_t)native_simulation_velocity_motion(CONTROL_ADDR(w.record)+66,(int32_t)w.rate_y);
            w.rate_z=(uint32_t)native_simulation_velocity_motion(CONTROL_ADDR(w.record)+70,(int32_t)w.rate_z);
        }
    }
integrate:
    if(!(w.record->u00.s00.u00.s00.f00b & (1u << 4))) { saved=w; goto action_decay; }
    L(primary,DY_PRIMARY,0x1fffffffu); L(x,DY_X,w.record->u14.position_x); L(z,DY_Z,w.record->position_z);
    const int32_t motion_x=native_simulation_delta(CONTROL_ADDR(w.record)+20,(int32_t)w.rate_x);
    const int32_t motion_z=native_simulation_delta(CONTROL_ADDR(w.record)+28,(int32_t)w.rate_z);
    signed_value=native_add_sign32((int32_t)w.x,motion_x); AL(x,DY_X,(uint32_t)motion_x);
    if(signed_value<0) L(z,DY_Z,0); /* The source clears Z here, leaving the negative X value. */
    else { CL(w.x,w.primary); if((int32_t)w.x>(int32_t)w.primary) L(x,DY_X,w.primary); }
    signed_value=native_add_sign32((int32_t)w.z,motion_z); AL(z,DY_Z,(uint32_t)motion_z);
    if(signed_value<0) L(z,DY_Z,0); else { CL(w.z,w.primary); if((int32_t)w.z>(int32_t)w.primary) L(z,DY_Z,w.primary); }
    (w.record->u14.position_x = w.x); (w.record->position_z = w.z); CB(w.record->f62,21); if(w.record->f62==21) (w.record->position_y = 0xb000);
publish:
    saved=w; L(y,DY_Y,((uint32_t)w.record->position_y)); L(rate_y,DY_RATE_Y,0);
    L(primary,DY_PRIMARY,w.record->u14.position_x); L(x,DY_X,w.primary); AND_L(x,DY_X,0x3fffff); L(detail,DY_DETAIL,w.record->position_z); L(z,DY_Z,w.detail); AND_L(z,DY_Z,0x3fffff);
    SWAP(primary,DY_PRIMARY); ASW(primary,DY_PRIMARY,6); CW(w.primary,w.record->u04.s04.u06.s06.u06.cell_x); if((uint16_t)w.primary!=w.record->u04.s04.u06.s06.u06.cell_x) { (w.record->u04.s04.u06.s06.u06.cell_x = (uint16_t)w.primary); L(rate_y,DY_RATE_Y,0xffffffffu); }
    SWAP(detail,DY_DETAIL); ASW(detail,DY_DETAIL,6); CW(w.detail,w.record->u04.s04.u06.s06.u08.cell_z); if((uint16_t)w.detail!=w.record->u04.s04.u06.s06.u08.cell_z) { (w.record->u04.s04.u06.s06.u08.cell_z = (uint16_t)w.detail); L(rate_y,DY_RATE_Y,0xffffffffu); }
if((uint8_t)w.rate_y) native_game_image.page.c4.vars.update_mask = (uint8_t)((uint8_t)w.rate_y);
    w=publish_record_coordinates(w,h); SWAP(x,DY_X); ROL(x,DY_X,4); SWAP(z,DY_Z); ROL(z,DY_Z,4); W(rate_x,DY_RATE_X,w.x); W(rate_z,DY_RATE_Z,w.z);
    SW(x,DY_X,3); NEGW(x,DY_X); SW(z,DY_Z,3); NEGW(z,DY_Z); AW(z,DY_Z,w.z); AW(z,DY_Z,w.z); AW(z,DY_Z,w.x);
    CB(w.z,w.record->u0A.s0A.f0Ab); if((uint8_t)w.z==w.record->u0A.s0A.f0Ab) goto action_decay; (w.record->u0A.s0A.f0Ab = (uint8_t)w.z);
    W(primary,DY_PRIMARY,w.record->u04.s04.u06.s06.u06.cell_x); signed_value=(int16_t)w.primary-((int16_t)native_game_image.page.c4.vars.grid_origin_x); SW(primary,DY_PRIMARY,native_game_image.page.c4.vars.grid_origin_x); if(signed_value<0) NEGW(primary,DY_PRIMARY);
    CW(w.primary,2); if((int16_t)w.primary>2) goto action_decay;
    W(primary,DY_PRIMARY,w.record->u04.s04.u06.s06.u08.cell_z); signed_value=(int16_t)w.primary-((int16_t)native_game_image.page.c4.vars.grid_origin_z); SW(primary,DY_PRIMARY,native_game_image.page.c4.vars.grid_origin_z); if(signed_value<0) NEGW(primary,DY_PRIMARY);
    CW(w.primary,2); if((int16_t)w.primary>2) goto action_decay;
    native_game_image.page.c4.vars.update_mask = (uint8_t)(255); LSW(rate_x,DY_RATE_X,2); LSW(rate_z,DY_RATE_Z,2); SW(rate_x,DY_RATE_X,3); NEGW(rate_x,DY_RATE_X); SW(rate_z,DY_RATE_Z,3); NEGW(rate_z,DY_RATE_Z); AW(rate_z,DY_RATE_Z,w.rate_z); AW(rate_z,DY_RATE_Z,w.rate_z); AW(rate_z,DY_RATE_Z,w.rate_x); (w.record->u0A.s0A.f0B = (uint8_t)w.rate_z);
action_decay:
    B(primary,DY_PRIMARY,w.record->f7C); B(detail,DY_DETAIL,w.primary); AND_B(detail,DY_DETAIL,240); AND_B(primary,DY_PRIMARY,15);
    if((uint8_t)w.primary) {
        CB(w.primary,6);
        if((int8_t)w.primary>6) { SB(primary,DY_PRIMARY,1); CB(w.primary,6); if((int8_t)w.primary>6) goto store_action; L(primary,DY_PRIMARY,0); }
        AB(primary,DY_PRIMARY,1); CB(w.primary,6);
        if((int8_t)w.primary>6) { if(!((w.record->u00.s00.u02.s02.f03 & (1u << 5)) != 0)) SB(primary,DY_PRIMARY,1); else { B(primary,DY_PRIMARY,0); (w.record->u00.s00.u02.f02w &= 0xffdf); } }
store_action:
        OR_B(primary,DY_PRIMARY,w.detail); (w.record->f7C = (uint8_t)w.primary);
    }
    B(primary,DY_PRIMARY,w.detail); AND_B(primary,DY_PRIMARY,15);
    if((int8_t)w.detail>0) SB(detail,DY_DETAIL,16);
    else if((int8_t)w.detail<0) {
        old_byte=(uint8_t)w.detail; w.detail&=~128u; CB(w.detail,96); if((int8_t)w.detail>=96) goto view_decay;
        AB(detail,DY_DETAIL,16); old_byte=(uint8_t)w.detail; w.detail|=128;
    } else goto view_decay;
    OR_B(detail,DY_DETAIL,w.primary); (w.record->f7C = (uint8_t)w.detail); native_game_image.page.c4.vars.bar_redraws_d = (uint8_t)(3);
view_decay:
    if(!(native_game_image.page.c4.vars.script_record != 0)) {
        B(detail,DY_DETAIL,native_game_image.page.c4.vars.script_count);
        if((int8_t)w.detail>0) SB(detail,DY_DETAIL,1);
        else if((int8_t)w.detail<0) {
            old_byte=(uint8_t)w.detail; w.detail&=~128u; CB(w.detail,5); if((int8_t)w.detail>=5) goto candidate;
            AB(detail,DY_DETAIL,1); old_byte=(uint8_t)w.detail; w.detail|=128;
        } else goto candidate;
        native_game_image.page.c4.vars.script_count = (uint8_t)((uint8_t)w.detail);
    }
candidate:
    if((w.record->u00.s00.u00.s00.f00b & (1u << 2))) { w=restore_rates(w,saved,h); goto record_timer; }
    load_longs(&w,(uint8_t *)w.record+20,0x1c,h); w.rate_x=saved.rate_x; w.rate_y=saved.rate_y; w.rate_z=saved.rate_z; w=restored(h,w);
    /* C26322/C26EBE receives a point, rather than two segment endpoints.
     * C149BE can clamp Y and clear its stored rate after scaling an attempted
     * descent. That discarded increment must not lift the query off the deck. */
    SL(x,DY_X,native_simulation_applied(CONTROL_ADDR(w.record)+20,(int32_t)w.rate_x));
    SL(y,DY_Y,w.rate_y?native_simulation_applied(CONTROL_ADDR(w.record)+24,(int32_t)w.rate_y):0);
    SL(z,DY_Z,native_simulation_applied(CONTROL_ADDR(w.record)+28,(int32_t)w.rate_z));
    DYNAMICS_WAIT(DY_MOTION_CANDIDATE,DYNAMICS_AFTER_CANDIDATE);
resume_candidate: w=restore_rates(w,saved,h);
    if(w.child_equal) goto no_collision;
    W(detail,DY_DETAIL,native_game_image.page.c4.vars.u59B4.stream_mode);
    if(w.primary&32) { (w.record->u56.f56l = 0); (w.record->f5A = 0); }
    CW(w.primary,16); if((uint16_t)w.primary==16) goto collision_position; CW(w.primary,32); if((uint16_t)w.primary!=32) goto collision_position;
    B(x,DY_X,w.record->f62); AND_B(x,DY_X,240); CB(w.x,0); if(!(uint8_t)w.x) goto collision_position;
    B(x,DY_X,w.record->f62); AND_B(x,DY_X,240); CB(w.x,0);
    if(!(uint8_t)w.x) { L(x,DY_X,w.rate_x); L(y,DY_Y,w.rate_y); L(z,DY_Z,w.rate_z); ASL(x,DY_X,2); ASL(y,DY_Y,2); ASL(z,DY_Z,2); SL(rate_x,DY_RATE_X,w.x); SL(rate_y,DY_RATE_Y,w.y); SL(rate_z,DY_RATE_Z,w.z); }
    if(!((w.record->u00.s00.u02.s02.f03 & (1u << 7)) != 0)) undo_record_motion(h,(uint32_t *)((uint8_t *)w.record+24),w.rate_y);
    undo_record_motion(h,(uint32_t *)((uint8_t *)w.record+20),w.rate_x); undo_record_motion(h,(uint32_t *)((uint8_t *)w.record+28),w.rate_z);
collision_position:
    load_longs(&w,(uint8_t *)w.record+20,0x1c,h); AND_L(x,DY_X,0x3fffff); AND_L(z,DY_Z,0x3fffff); w=publish_record_coordinates(w,h); W(x,DY_X,w.record->f6E);
if((uint16_t)w.detail) goto collision_class;
    B(y,DY_Y,w.record->f7C); AND_B(y,DY_Y,15); if((uint8_t)w.y) goto collision_status;
if(w.primary&16) { w.record->u00.s00.u02.s02.f03 |= (uint8_t)(1u << 7); goto collision_speed; }
    if(!test_byte(h,&native_game_image.page.c4.vars.menu_context_flag)) goto record_timer; CW(w.primary,32); if((int16_t)w.primary>32) goto collision_speed;
    if(change_bit(h,(uint8_t *)((uint8_t *)w.record),7,1)) goto collision_speed; CW(w.x,960); if((int16_t)w.x>960) goto collision_speed;
if(!(w.primary&32)) goto collision_speed;
    saved_record=CONTROL_ADDR(w.record); 
    DYNAMICS_WAIT(DY_COLLISION_SOUND,DYNAMICS_AFTER_SOUND);
resume_sound: ((void)0); w.record= CONTROL_RECORD(saved_record); w=restored(h,w);
collision_speed:
    w.record->u00.s00.u00.s00.f00b |= (uint8_t)(1u << 7); CW(w.x,960); if((int16_t)w.x<=960 || (native_game_image.page.c4.vars.player_flags_b != 0)) goto record_timer;
if(!(w.primary&64)) goto collision_damage;
    if(!bit(h,&native_game_image.page.c4.vars.u58DA.s58DA.display_force,0)) {
        B(detail,DY_DETAIL,native_game_image.page.c4.vars.command_flare_timer); OR_B(detail,DY_DETAIL,native_game_image.page.c4.vars.command_chaff_timer); if((int8_t)w.detail>0) goto record_timer;
        w.record->status |= (uint8_t)(1u << 1); W(detail,DY_DETAIL,0x9014); or_word(h,&native_game_image.page.c4.vars.u58CC.cockpit_flags,256);
    } else { W(detail,DY_DETAIL,0xd00b); if(bit(h,&native_game_image.page.c4.vars.u58DA.s58DA.display_force,1)) W(detail,DY_DETAIL,0xd00c); }
    SWAP(primary,DY_PRIMARY); W(primary,DY_PRIMARY,w.detail); DYNAMICS_WAIT(DY_COLLISION_MESSAGE,DYNAMICS_AFTER_MESSAGE);
resume_message: SWAP(primary,DY_PRIMARY); native_game_image.page.c4.vars.redraw_keep_state = (uint8_t)(1); goto record_timer;
collision_damage:
    w.record->u00.s00.u00.head |= (uint16_t)(0x200);
    if(!(w.primary&64)) { PT(root,DY_ROOT,native_game_image.page.c1.vars.mode_table); add_word(h,(uint16_t *)(w.root+70),1); native_game_image.page.c4.vars.mode_table_changed = (uint8_t)(1); native_game_image.page.c4.vars.player_phase = (uint8_t)(4); }
    if(!(native_game_image.page.c4.vars.context_select != 0)) goto record_timer;
collision_class:
    CW(w.primary,64); if((uint16_t)w.primary!=64) w.record->u00.s00.u00.s00.f00b |= (uint8_t)(1u << 7);
collision_status:
    if((w.record->u00.s00.u00.s00.f00b & (1u << 2))) { CW(w.record->f4C,15); if(((int16_t)w.record->f4C)<=15) goto record_timer; native_game_image.page.c4.vars.error_code = (uint16_t)(58); DYNAMICS_WAIT(DY_COLLISION_FAULT,DYNAMICS_AFTER_FAULT);
resume_fault: goto record_timer; }
    B(x,DY_X,w.record->f62); AND_B(x,DY_X,240); CB(w.x,48); if((uint8_t)w.x==48 && !(w.record->u00.s00.u00.s00.f00b & (1u << 1))) goto record_timer;
    w.record->status |= (uint8_t)(1u << 1); CW(w.primary,64); if((uint16_t)w.primary!=64) w.record->u00.s00.u00.head &= (uint16_t)(0xefff);
    CB(w.x,0); if(!(uint8_t)w.x) goto ground_collision;
    CB(w.record->f62,21); if(w.record->f62==21) goto mark_expiry;
    CW(w.primary,64); if((int16_t)w.primary<64) goto mark_expiry;
    native_game_image.page.c4.vars.history_record = (uint16_t)(native_game_image.page.c4.vars.script_record); w.record->u00.s00.u02.s02.f02b |= (uint8_t)(1u << 4); w.record->status |= (uint8_t)(1u << 1); (w.record->u04.s04.u04.s04.kind = 1);
ground_collision:
    CW(w.primary,64); if((uint16_t)w.primary==64) { w.record->u00.s00.u00.s00.flags &= (uint8_t)~(1u << 6); native_game_image.page.c4.vars.update_mask = (uint8_t)(12); goto complete; }
choose_slot:
    L(detail,DY_DETAIL,17); CW(w.primary,32); if((int16_t)w.primary>=32) goto motion_slot;
    DYNAMICS_WAIT(DY_GROUND_PROJECTION,DYNAMICS_AFTER_PROJECTION);
resume_projection: saved_record=CONTROL_ADDR(w.record); DYNAMICS_WAIT(DY_REGION_PROBE,DYNAMICS_AFTER_REGION);
resume_region: ((void)0); w.record= CONTROL_RECORD(saved_record); w=restored(h,w);
    if(((w.record->u04.s04.u04.s04.state & (1u << 1)) != 0)) goto mark_expiry; L(detail,DY_DETAIL,0);
motion_slot:
    DYNAMICS_WAIT(DY_MOTION_SLOT,DYNAMICS_AFTER_SLOT);
resume_slot:
mark_expiry:
    w.record->u00.s00.u00.head |= (uint16_t)(0x400); (w.record->f4C = 15); w.record->u00.s00.u00.s00.f00b |= (uint8_t)(1u << 1); if((native_game_image.page.c4.vars.u59B4.stream_mode != 0)) w.record->u00.s00.u00.s00.f00b &= (uint8_t)~(1u << 1); goto record_timer;
no_collision:
    if(((w.record->status & (1u << 1)) != 0) && ((w.record->u00.s00.u02.s02.f03 & (1u << 7)) != 0) && !(w.record->u00.s00.u00.s00.f00b & (1u << 2))) { w.record->u00.s00.u00.head &= (uint16_t)(0xefff); goto mark_expiry; }
    B(x,DY_X,w.record->f62); AND_B(x,DY_X,240); CB(w.x,48); if((uint8_t)w.x==48) goto record_timer;
    w.record->u00.s00.u00.s00.f00b &= (uint8_t)~(1u << 7); CB(w.x,0);
    if(!(uint8_t)w.x) { L(primary,DY_PRIMARY,0); if((w.record->u00.s00.u00.s00.f00b & (1u << 2))) goto request_flag; if(((w.record->u00.s00.u02.s02.f03 & (1u << 7)) != 0)) goto choose_slot; }
    if((w.record->u00.s00.u00.s00.f00b & (1u << 1))) goto mark_expiry;
request_flag:
    if((native_game_image.page.c4.vars.display_selection_flag_01 != 0)) { w.record->u00.s00.u02.s02.f03 |= (uint8_t)(1u << 1); goto record_timer; }
    if(!change_bit(h,(uint8_t *)((uint8_t *)w.record+3),1,0)) goto record_timer;
    B(primary,DY_PRIMARY,w.record->f62); AND_B(primary,DY_PRIMARY,240); CB(w.primary,0);
    if(!(uint8_t)w.primary) { w.record->status |= (uint8_t)(1u << 5); native_game_image.page.c4.vars.shoot_cue = (uint8_t)(0); }
record_timer:
    DYNAMICS_WAIT(DY_RECORD_TIMER,DYNAMICS_AFTER_TIMER);
resume_timer:

complete:
    f->work=w; f->phase=DYNAMICS_COMPLETE; return 1;
#undef DYNAMICS_WAIT
}
static DynamicsState scene_reference_distance(DynamicsState w,uint8_t *frame,const DynamicsHooks *h) {
    int32_t difference;
    load_longs(&w,w.scene,0x43,h); ASL(primary,DY_PRIMARY,8);
    SceneReferenceDistanceFrame *frame_ref = (SceneReferenceDistanceFrame *)(frame - 26);
    difference=(int16_t)w.primary-((int16_t)frame_ref->l1A); SW(primary,DY_PRIMARY,frame_ref->l1A); if(difference<0) NEGW(primary,DY_PRIMARY);
    CW(w.primary,w.rate_z); if((int16_t)w.primary>=(int16_t)w.rate_z) { w.child_equal=0; return w; }
    ASL(detail,DY_DETAIL,8); difference=native_sub_sign32((int32_t)w.detail,((int32_t)frame_ref->u04.l16)); SL(detail,DY_DETAIL,frame_ref->u04.l16); if(difference<0) NEGL(detail,DY_DETAIL);
    CL(w.detail,w.rate_z); if((int32_t)w.detail>=(int32_t)w.rate_z) { w.child_equal=0; return w; }
    ASL(rate_y,DY_RATE_Y,8); difference=(int16_t)w.rate_y-((int16_t)frame_ref->u04.s04.l14); SW(rate_y,DY_RATE_Y,frame_ref->u04.s04.l14); if(difference<0) NEGW(rate_y,DY_RATE_Y);
    CW(w.rate_y,w.rate_z); w.child_equal=(int16_t)w.rate_y<(int16_t)w.rate_z; return w;
}
static DynamicsState damp_scene_velocity(DynamicsState w,uint8_t *address,uint32_t gravity,int duplicate_x,const DynamicsHooks *h) {
    load_longs(&w,address,7,h); SL(detail,DY_DETAIL,gravity); L(z,DY_Z,6);
    if(!bit(h,(w.scene+38),4)) {
        if(!bit(h,(w.scene+38),5)) return w;
        AL(detail,DY_DETAIL,gravity); L(z,DY_Z,2); L(y,DY_Y,w.detail); ASL(y,DY_Y,w.z); SL(detail,DY_DETAIL,w.y);
    }
    L(y,DY_Y,w.primary); if(duplicate_x) L(y,DY_Y,w.primary);
    ASL(y,DY_Y,w.z); SL(primary,DY_PRIMARY,w.y); L(y,DY_Y,w.x); ASL(y,DY_Y,w.z); SL(x,DY_X,w.y); return w;
}
static DynamicsState step_scene_velocity(DynamicsState w,uint8_t *address,uint32_t gravity,int duplicate_x,const DynamicsHooks *h) {
    const Point3L *velocity=(const Point3L *)address;
    const uint32_t old[3]={(uint32_t)velocity->x,(uint32_t)velocity->y,velocity->z};
    w=damp_scene_velocity(w,address,gravity,duplicate_x,h);
    w.primary=native_simulation_long(GAME_ADDR_OF(address),old[0],w.primary);
    w.detail=native_simulation_long(GAME_ADDR_OF(address)+4,old[1],w.detail);
    w.x=native_simulation_long(GAME_ADDR_OF(address)+8,old[2],w.x);
    return w;
}
static void add_scene_motion(const DynamicsHooks *h,uint8_t *address,uint32_t motion) {
    add_long(h,(uint32_t *)address,(uint32_t)native_simulation_delta(GAME_ADDR_OF(address),(int32_t)motion));
}
static void subtract_scene_motion(const DynamicsHooks *h,uint8_t *address,uint32_t motion) {
    /* Collision retries undo geometric travel. Scaling the signed reverse
     * increment cancels its fractional carry as well as the integer travel. */
    const uint32_t reverse=(uint32_t)native_simulation_delta(GAME_ADDR_OF(address),(int32_t)(0u-motion));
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
    L(primary,DY_PRIMARY,0); B(detail,DY_DETAIL,native_game_image.page.c4.vars.pair_override_01); OR_B(detail,DY_DETAIL,native_game_image.page.c4.vars.post_input_event); if((uint8_t)w.detail) return w;
memset(&frame_local,0,sizeof frame_local); CollideSceneMotionFrame *frame_ref=&frame_local;
L(primary,DY_PRIMARY,(uint32_t)index); ALW(primary,DY_PRIMARY,6); PS(scene,DY_SCENE,0xc45c72u); w.scene+=(int32_t)sign_word(w.primary);
    const ControlRecord *scene=((ControlRecord *)w.scene);   /* fixed from here on: the children hand w.scene back as they got it */
    load_longs(&w,(w.scene+12),7,h); ASL(primary,DY_PRIMARY,8); ASL(detail,DY_DETAIL,8); ASL(x,DY_X,8); store_values(w,GAME_PTR(uint8_t,0xc46178u),7,0,h);
    load_words(&w,GAME_PTR(uint8_t,0xc46172u),7,-1,h); native_game_image.page.c4.vars.script_record_02 = (uint16_t)(0);
    PT(root,DY_ROOT,0xc46184u); FRAME_WORD(-26)=((uint16_t)((ControlRecord *)w.root)->u0A.s0A.x_fraction); FRAME_LONG(-22)=((uint32_t)((ControlRecord *)w.root)->height); FRAME_WORD(-20)=((uint16_t)((ControlRecord *)w.root)->z_fraction);
    B(primary,DY_PRIMARY,native_game_image.page.c4.vars.emitted_count); EW(primary,DY_PRIMARY); FRAME_WORD(-6)=(uint16_t)w.primary; FRAME_LONG(-10)=0; L(rate_x,DY_RATE_X,0xffffffffu); w.face=GAME_PTR(PlacementEntry,native_game_image.page.c4.vars.last_placement);
scan_descriptor:
    entry=w.face;   /* the descriptor's placement: head word, descriptor pointer */
    FRAME_WORD(-2)=entry->head; w.face=(PlacementEntry *)((uint8_t *)w.face-24); FRAME_WORD(-8)=(uint16_t)(FRAME_WORD(-8)+1); if(FRAME_BYTE(-1)&(1u<<6)) goto next_descriptor;
    if(!(FRAME_BYTE(-1)&(1u<<4))) goto map_descriptor;
    CW(frame_ref->l0A,6); if(((int16_t)frame_ref->l0A)>=6) goto next_descriptor; FRAME_WORD(-10)=(uint16_t)(FRAME_WORD(-10)+1);
    {   /* the record the descriptor's index names */
    B(primary,DY_PRIMARY,frame_ref->l02); EW(primary,DY_PRIMARY); CW(w.primary,scene->u2C.s2C.view_b); if((uint16_t)w.primary==scene->u2C.s2C.view_b) goto next_descriptor;
    W(x,DY_X,w.primary); ALW(primary,DY_PRIMARY,8); AW(primary,DY_PRIMARY,w.primary); PT(root,DY_ROOT,0xc46184u);
    const ControlRecord *scan=CONTROL_RECORD(indexed(GAME_ADDR_OF(w.root),w.primary));
    W(detail,DY_DETAIL,scan->u04.s04.u06.s06.u06.cell_x); CW(w.detail,scene->u30.s30.view_c); if((uint16_t)w.detail!=scene->u30.s30.view_c) goto next_descriptor;
    W(detail,DY_DETAIL,scan->u04.s04.u06.s06.u08.cell_z); CW(w.detail,scene->u30.s30.view_d); if((uint16_t)w.detail!=scene->u30.s30.view_d) goto next_descriptor;
    PR(DY_RECORD,0xc46184u); W(detail,DY_DETAIL,scan->u00.s00.u00.head); AND_W(detail,DY_DETAIL,64); if(!(uint16_t)w.detail) goto next_descriptor;
    native_game_image.page.c4.vars.script_record_02 = (uint16_t)((uint16_t)w.x); W(x,DY_X,scan->u0A.s0A.x_fraction); L(y,DY_Y,scan->height); W(z,DY_Z,scan->z_fraction);
    }
    PT(root,DY_ROOT,entry->u02.descriptor); PT(root,DY_ROOT,((ControlRecord *)GAME_ADDR_OF(w.root))->u04.f04l); W(rate_z,DY_RATE_Z,((ControlRecord *)w.root)->u00.s00.u00.head); if((int16_t)w.rate_z>=0) W(rate_z,DY_RATE_Z,((ControlRecord *)w.root)->u04.s04.u04.f04w);
    AND_W(rate_z,DY_RATE_Z,0x3fff); B(rate_z,DY_RATE_Z,stream_byte(indexed(GAME_ADDR_OF(w.root)+7,w.rate_z))); FRAME_BYTE(-4)=(uint8_t)w.rate_z; AND_B(rate_z,DY_RATE_Z,16);
    if((uint8_t)w.rate_z) W(rate_z,DY_RATE_Z,0x800); else W(rate_z,DY_RATE_Z,native_game_image.page.c4.vars.gauge_shown_02); EL(rate_z,DY_RATE_Z);
    load_longs(&w,w.scene,0x43,h); ASL(primary,DY_PRIMARY,8); difference=(int16_t)w.x-(int16_t)w.primary; SW(x,DY_X,w.primary); if(difference<0) NEGW(x,DY_X);
    CW(w.x,w.rate_z); if((int16_t)w.x>=(int16_t)w.rate_z) goto next_descriptor;
    ASL(detail,DY_DETAIL,8); difference=native_sub_sign32((int32_t)w.y,(int32_t)w.detail); SL(y,DY_Y,w.detail); if(difference<0) NEGL(y,DY_Y);
    CL(w.y,w.rate_z); if((int32_t)w.y>=(int32_t)w.rate_z) goto next_descriptor;
    ASL(rate_y,DY_RATE_Y,8); difference=(int16_t)w.z-(int16_t)w.rate_y; SW(z,DY_Z,w.rate_y); if(difference<0) NEGW(z,DY_Z);
    CW(w.z,w.rate_z); if((int16_t)w.z>=(int16_t)w.rate_z) goto next_descriptor; goto collision_candidate;
map_descriptor:
    CW(w.rate_x,10); if((int16_t)w.rate_x>=10) goto next_descriptor; AW(rate_x,DY_RATE_X,1);
    PT(root,DY_ROOT,0xc4d790u); PR(DY_RECORD,0xc4d7bcu); W(primary,DY_PRIMARY,w.rate_x); ALW(primary,DY_PRIMARY,2); L(detail,DY_DETAIL,descriptor_pointer_at(w.primary)); if((int32_t)w.detail<0) goto next_descriptor;
    PT(root,DY_ROOT,w.detail); ALW(primary,DY_PRIMARY,6); PR(DY_RECORD,indexed(CONTROL_ADDR(w.record),w.primary)); PR(DY_RECORD,CONTROL_ADDR(w.record)+2); L(primary,DY_PRIMARY,0); W(primary,DY_PRIMARY,scene->u30.s30.view_c);
    B(x,DY_X,w.record->u00.s00.u00.s00.f00b); PR(DY_RECORD,CONTROL_ADDR(w.record)+1); EW(x,DY_X); SW(primary,DY_PRIMARY,w.x); W(x,DY_X,w.primary); if((int16_t)w.x<0) NEGW(x,DY_X);
    CW(w.x,1); if((int16_t)w.x>1) goto next_descriptor;
    W(detail,DY_DETAIL,scene->u30.s30.view_d); B(x,DY_X,w.record->u00.s00.u00.s00.f00b); PR(DY_RECORD,CONTROL_ADDR(w.record)+1); EW(x,DY_X); SW(detail,DY_DETAIL,w.x); W(x,DY_X,w.detail); if((int16_t)w.x<0) NEGW(x,DY_X);
    CW(w.x,1); if((int16_t)w.x>1) goto next_descriptor;
    EW(primary,DY_PRIMARY); SWAP(primary,DY_PRIMARY); ASL(primary,DY_PRIMARY,2); EW(detail,DY_DETAIL); SWAP(detail,DY_DETAIL); ASL(detail,DY_DETAIL,2);
    FRAME_LONG(-56)=w.primary; FRAME_LONG(-60)=w.detail; load_longs(&w,w.scene,7,h); ASL(detail,DY_DETAIL,8); CL(w.detail,0x7fff); if((int32_t)w.detail>0x7fff) goto next_descriptor;
    CW(w.detail,w.record->u00.s00.u00.head); if((int16_t)w.detail>((int16_t)w.record->u00.s00.u00.head)) goto next_descriptor;
    ASL(primary,DY_PRIMARY,8); AL(primary,DY_PRIMARY,frame_ref->l38); W(rate_y,DY_RATE_Y,w.record->u00.s00.u02.f02w); EL(rate_y,DY_RATE_Y); CL(w.primary,w.rate_y); if((int32_t)w.primary<=(int32_t)w.rate_y) goto next_descriptor;
    W(rate_y,DY_RATE_Y,w.record->u04.s04.u04.f04w); EL(rate_y,DY_RATE_Y); CL(w.primary,w.rate_y); if((int32_t)w.primary>=(int32_t)w.rate_y) goto next_descriptor;
    ASL(x,DY_X,8); AL(x,DY_X,frame_ref->l3C); W(rate_y,DY_RATE_Y,w.record->u04.s04.u06.s06.u06.cell_x); EL(rate_y,DY_RATE_Y); CL(w.x,w.rate_y); if((int32_t)w.x<=(int32_t)w.rate_y) goto next_descriptor;
    W(rate_y,DY_RATE_Y,w.record->u04.s04.u06.s06.u08.cell_z); EL(rate_y,DY_RATE_Y); CL(w.x,w.rate_y); if((int32_t)w.x<(int32_t)w.rate_y) goto map_chain;
next_descriptor:
    W(primary,DY_PRIMARY,frame_ref->l06); CW(w.primary,frame_ref->l08); if((int16_t)w.primary<=((int16_t)frame_ref->l08)) goto fallback_motion;
    CW(w.rate_x,10); if((int16_t)w.rate_x>=10) goto fallback_motion; CW(frame_ref->l0A,6); if(((int16_t)frame_ref->l0A)<6) goto scan_descriptor;
fallback_motion:
    L(primary,DY_PRIMARY,(uint32_t)index); CW(w.primary,20); if((int16_t)w.primary<20) goto ordinary_velocity;
    W(rate_z,DY_RATE_Z,native_game_image.page.c4.vars.gauge_shown_02); EL(rate_z,DY_RATE_Z); w=scene_reference_distance(w,frame,h); if(!w.child_equal) goto ordinary_velocity;
    L(rate_x,DY_RATE_X,8);
approach:
    w=step_scene_velocity(w,w.scene+24,32,0,h); store_values(w,(w.scene+24),7,1,h); add_scene_motion(h,w.scene,w.primary); add_scene_motion(h,w.scene+4,w.detail); add_scene_motion(h,w.scene+8,w.x);
    W(rate_z,DY_RATE_Z,native_game_image.page.c4.vars.gauge_shown_04); EL(rate_z,DY_RATE_Z); w=scene_reference_distance(w,frame,h); if(w.child_equal) goto hit;
    SB(rate_x,DY_RATE_X,1); if((int8_t)w.rate_x>0) goto approach; goto miss;
ordinary_velocity:
    w=step_scene_velocity(w,w.scene+12,256,1,h); store_values(w,(w.scene+12),7,1,h);
    if(!test_word(h,((uint16_t *)(w.scene+36)))) word(h,((uint16_t *)(w.scene+36)),1); else {
        if(native_simulation_time_active() && !(scene->f26&0x3000u)) {
            /* C266AE is v'=v-g; p'=p+v'. Its fractional affine map uses
             * v_fine - g*(1-rho)/2 for displacement, not Euler's v_fine.
             * g=256; byte tables/carry give rho*128 without a wide product. */
            w.detail-=128u-(uint32_t)native_simulation_delta(GAME_ADDR_OF(w.scene+36),128);
        }
        add_scene_motion(h,w.scene,w.primary); add_scene_motion(h,w.scene+4,w.detail); add_scene_motion(h,w.scene+8,w.x);
    }
    goto miss;
map_chain:
    PT(root,DY_ROOT,GAME_ADDR_OF(w.root)+10); PR(DY_RECORD,CONTROL_ADDR(w.record)+10);
chain_bounds:
    CW(w.detail,w.record->u00.s00.u00.head); if((int16_t)w.detail>((int16_t)w.record->u00.s00.u00.head)) goto next_chain;
    W(rate_y,DY_RATE_Y,w.record->u00.s00.u02.f02w); EL(rate_y,DY_RATE_Y); CL(w.primary,w.rate_y); if((int32_t)w.primary<=(int32_t)w.rate_y) goto next_chain;
    W(rate_y,DY_RATE_Y,w.record->u04.s04.u04.f04w); EL(rate_y,DY_RATE_Y); CL(w.primary,w.rate_y); if((int32_t)w.primary>=(int32_t)w.rate_y) goto next_chain;
    W(rate_y,DY_RATE_Y,w.record->u04.s04.u06.s06.u06.cell_x); EL(rate_y,DY_RATE_Y); CL(w.x,w.rate_y); if((int32_t)w.x<=(int32_t)w.rate_y) goto next_chain;
    W(rate_y,DY_RATE_Y,w.record->u04.s04.u06.s06.u08.cell_z); EL(rate_y,DY_RATE_Y); CL(w.x,w.rate_y); if((int32_t)w.x<(int32_t)w.rate_y) goto collision_candidate;
next_chain:
    L(y,DY_Y,w.record->u0A.f0Al); if((int32_t)w.y<0) goto next_descriptor;
follow_chain:
    PR(DY_RECORD,w.y); PT(root,DY_ROOT,((ControlRecord *)GAME_ADDR_OF(w.root))->u0A.f0Al); goto chain_bounds;
collision_candidate:
    SWAP(rate_x,DY_RATE_X); if(!(FRAME_BYTE(-1)&(1u<<4))) goto convex_mesh;
    W(rate_x,DY_RATE_X,7);
component_retry:
    load_longs(&w,(w.scene+24),7,h); add_scene_motion(h,w.scene,w.primary); add_scene_motion(h,w.scene+4,w.detail); add_scene_motion(h,w.scene+8,w.x);
    B(primary,DY_PRIMARY,frame_ref->l02); EW(primary,DY_PRIMARY); native_game_image.page.c4.vars.script_record_02 = (uint16_t)((uint16_t)w.primary);
    saved_scan=w.rate_x; L(rate_z,DY_RATE_Z,0); B(primary,DY_PRIMARY,frame_ref->l04); AND_B(primary,DY_PRIMARY,16); component=(uint8_t)w.primary!=0;
    w=consume(h,component?DY_COMPONENT_COLLISION:DY_FACE_COLLISION,w); w.rate_x=saved_scan; w=restored(h,w);
if((uint16_t)w.rate_z) goto component_hit;
    if(decrement(&w.rate_x,DY_RATE_X,h)) goto component_retry;
    load_longs(&w,(w.scene+12),7,h); subtract_scene_motion(h,w.scene,w.primary); subtract_scene_motion(h,w.scene+4,w.detail); subtract_scene_motion(h,w.scene+8,w.x); goto next_descriptor;
component_hit:
    B(primary,DY_PRIMARY,frame_ref->l04); AND_B(primary,DY_PRIMARY,16); if((uint8_t)w.primary) goto hit;
    PR(DY_RECORD,native_game_image.page.c1.vars.mode_table); add_word(h,(uint16_t *)((uint8_t *)w.record+60),1); W(primary,DY_PRIMARY,native_game_image.page.c4.vars.script_record_02); ALW(primary,DY_PRIMARY,8); AW(primary,DY_PRIMARY,w.primary); W(rate_z,DY_RATE_Z,w.primary); SWAP(rate_z,DY_RATE_Z);
    PR(DY_RECORD,0xc46184u); PR(DY_RECORD,indexed(CONTROL_ADDR(w.record),w.primary)); B(rate_z,DY_RATE_Z,w.record->f3C); B(primary,DY_PRIMARY,w.rate_z); AND_B(rate_z,DY_RATE_Z,15); AB(rate_z,DY_RATE_Z,1); CB(w.rate_z,3);
    if((int8_t)w.rate_z<3) { AND_B(primary,DY_PRIMARY,240); OR_B(primary,DY_PRIMARY,w.rate_z); (w.record->f3C = (uint8_t)w.primary); goto hit; }
    w.record->u00.s00.u00.head |= (uint16_t)(0x200); B(primary,DY_PRIMARY,w.record->f62); CB(w.primary,21); if((uint8_t)w.primary==21) goto hit;
    AND_B(primary,DY_PRIMARY,240); CB(w.primary,0); if(!(uint8_t)w.primary) goto hit;
    w.record->status |= (uint8_t)(1u << 1); SWAP(rate_z,DY_RATE_Z); native_game_image.page.c4.vars.history_record = (uint16_t)((uint16_t)w.rate_z); SWAP(rate_z,DY_RATE_Z); w.record->u00.s00.u02.s02.f02b |= (uint8_t)(1u << 4); (w.record->u04.s04.u04.s04.kind = 1); goto hit;
convex_mesh:
    FRAME_WORD(-28)=8; P(geometry,DY_GEOMETRY,GAME_ADDR_OF(w.root)); P(table,DY_TABLE,CONTROL_ADDR(w.record));
mesh_retry:
    load_longs(&w,(w.scene+24),7,h); add_scene_motion(h,w.scene,w.primary); add_scene_motion(h,w.scene+4,w.detail); add_scene_motion(h,w.scene+8,w.x);
    PT(root,DY_ROOT,w.geometry+14); PR(DY_RECORD,w.table+14); FRAME_WORD(-30)=((ControlRecord *)w.root)->u00.s00.u00.head; PT(root,DY_ROOT,GAME_ADDR_OF(w.root)+2);
    load_longs(&w,w.scene,7,h); ASL(primary,DY_PRIMARY,8); ASL(detail,DY_DETAIL,8); ASL(x,DY_X,8); AL(primary,DY_PRIMARY,frame_ref->l38); AL(x,DY_X,frame_ref->l3C);
plane:
    PT(root,DY_ROOT,GAME_ADDR_OF(w.root)+6); L(y,DY_Y,w.primary); L(z,DY_Z,w.detail); L(rate_x,DY_RATE_X,w.x);
    W(rate_y,DY_RATE_Y,w.record->u00.s00.u00.head); PR(DY_RECORD,CONTROL_ADDR(w.record)+2); EL(rate_y,DY_RATE_Y); SL(y,DY_Y,w.rate_y);
    SW(z,DY_Z,w.record->u00.s00.u00.head); PR(DY_RECORD,CONTROL_ADDR(w.record)+2); W(rate_y,DY_RATE_Y,w.record->u00.s00.u00.head); PR(DY_RECORD,CONTROL_ADDR(w.record)+2); EL(rate_y,DY_RATE_Y); SL(rate_x,DY_RATE_X,w.rate_y);
    load_words(&w,w.root,0xc0,-1,h); PT(root,DY_ROOT,GAME_ADDR_OF(w.root)+4); MUL(rate_y,DY_RATE_Y,w.y); MUL(rate_z,DY_RATE_Z,w.z); AL(rate_z,DY_RATE_Z,w.rate_y);
    W(rate_y,DY_RATE_Y,((ControlRecord *)w.root)->u00.s00.u00.head); PT(root,DY_ROOT,GAME_ADDR_OF(w.root)+2); MUL(rate_y,DY_RATE_Y,w.rate_x);
    signed_sum=native_add_sign32((int32_t)w.rate_z,(int32_t)w.rate_y); AL(rate_z,DY_RATE_Z,w.rate_y);
    if(signed_sum<0) { difference=sub_frame_word(frame,-30,1); if(difference>0 && frame_ref->l1E) goto plane; goto hit; }
    difference=sub_frame_word(frame,-28,1); if(difference>0 && frame_ref->l1C) goto mesh_retry;
    PR(DY_RECORD,w.table); L(y,DY_Y,w.record->u0A.f0Al); if((int32_t)w.y<=0) goto miss;
    PT(root,DY_ROOT,w.geometry); load_longs(&w,w.scene,7,h); load_longs(&w,(w.scene+12),0x70,h); SL(primary,DY_PRIMARY,w.z); SL(detail,DY_DETAIL,w.rate_x); SL(x,DY_X,w.rate_y);
    store_values(w,w.scene,7,1,h); ASL(primary,DY_PRIMARY,8); ASL(detail,DY_DETAIL,8); ASL(x,DY_X,8); goto follow_chain;
hit:
    L(primary,DY_PRIMARY,1); return w;
miss:
    L(primary,DY_PRIMARY,0); return w;
}
/* One region of a scene's list (10 bytes): the template record to copy and the words that route it. The
 * routine reads them at fixed offsets from the entry while its cursor walks the same ten bytes. */
typedef struct GAME_PACKED { uint16_t f0, f1, f2, f3, f4; } RegionEntry;
GAME_RECORD_SIZE(RegionEntry, 10);

void update_scene_regions(DynamicsState w,const DynamicsHooks *h) {
    int occupied; uint8_t code;
    if((native_game_image.page.c4.vars.schedule_blocked != 0)) return;
    PS(scene,DY_SCENE,0xc29720u); L(rate_z,DY_RATE_Z,0);
    for(;;) {
        const ControlRecord *zone=((ControlRecord *)w.scene);   /* the load_words below fill rate_x/rate_y only */
        uint16_t marker=zone->u00.s00.u00.head; if((int16_t)marker<0) return;
        load_words(&w,GAME_PTR(uint8_t,0xc4618au),0x60,-1,h); occupied=bit(h,&native_game_image.page.c4.vars.command_status_byte_03,w.rate_z);
        P(geometry,DY_GEOMETRY,zone->u00.f00l); load_words(&w,GAME_PTR(uint8_t,w.geometry),0x1e,2,h);
        CW(w.rate_x,w.detail); if((int16_t)w.rate_x<(int16_t)w.detail) goto outside;
        CW(w.rate_x,w.x); if((int16_t)w.rate_x>(int16_t)w.x) goto outside;
        CW(w.rate_y,w.y); if((int16_t)w.rate_y<(int16_t)w.y) goto outside;
        CW(w.rate_y,w.z); if((int16_t)w.rate_y>(int16_t)w.z) goto outside;
        if(!occupied) { change_bit(h,&native_game_image.page.c4.vars.command_status_byte_03,w.rate_z,1); w=consume(h,DY_REGION_ENTER,w); }
        else w=consume(h,DY_REGION_ACTIVE,w);
        goto next_region;
outside:
        if(!occupied) goto next_region;
        change_bit(h,&native_game_image.page.c4.vars.command_status_byte_03,w.rate_z,0); W(primary,DY_PRIMARY,((uint16_t)stream_word(w.geometry))); P(geometry,DY_GEOMETRY,w.geometry+2);
        { int32_t count=(int16_t)w.primary-1; SW(primary,DY_PRIMARY,1); if(count<0) goto next_region; }
        do {
            const RegionEntry *e=GAME_PTR(RegionEntry,w.geometry);
            PT(root,DY_ROOT,0xc46184u); P(geometry,DY_GEOMETRY,w.geometry+4);
            W(detail,DY_DETAIL,e->f2); P(geometry,DY_GEOMETRY,w.geometry+2);
            W(x,DY_X,e->f3); P(geometry,DY_GEOMETRY,w.geometry+4);
            w=geometry_table(w,w.x,h); load_words(&w,GAME_PTR(uint8_t,w.table),0x3c,4,h);
            W(rate_y,DY_RATE_Y,w.detail); AND_W(detail,DY_DETAIL,127); ALW(detail,DY_DETAIL,8); AW(detail,DY_DETAIL,w.detail); PT(root,DY_ROOT,indexed(GAME_ADDR_OF(w.root),w.detail));
            B(detail,DY_DETAIL,((ControlRecord *)w.root)->view_link);
            if((int8_t)w.detail<0) { AND_B(detail,DY_DETAIL,127); if((uint8_t)w.detail) goto next_row; }
            W(detail,DY_DETAIL,w.rate_y); AND_W(detail,DY_DETAIL,0xff00);
            if(!(uint16_t)w.detail) goto release;

            if((int16_t)w.rate_y<0) {
                AND_W(rate_y,DY_RATE_Y,0x7f00); if(!(uint16_t)w.rate_y) goto next_row;
                ASW(rate_y,DY_RATE_Y,7); w=geometry_table(w,w.rate_y,h); load_words(&w,GAME_PTR(uint8_t,w.table),0x7c,4,h);
                w=consume(h,DY_REGION_REPLACE,w); ((ControlRecord *)w.root)->view_link=(uint8_t)(255); ((ControlRecord *)w.root)->u00.s00.u00.head&=(uint16_t)(0xfffe); ((ControlRecord *)w.root)->f7A=(uint8_t)(3); goto next_row;
            }
            PR(DY_RECORD,0xc46184u); AND_W(rate_y,DY_RATE_Y,0xff00); W(rate_x,DY_RATE_X,w.rate_y); AW(rate_y,DY_RATE_Y,w.rate_y); PR(DY_RECORD,indexed(CONTROL_ADDR(w.record),w.rate_y));
            W(detail,DY_DETAIL,w.record->u00.s00.u00.head); AND_W(detail,DY_DETAIL,64); if(!(uint16_t)w.detail) goto release;
            ((ControlRecord *)w.root)->u2C.s2C.view_a=(uint16_t)(w.record->u04.s04.u06.s06.u06.cell_x); ((ControlRecord *)w.root)->u2C.s2C.view_b=(uint16_t)(w.record->u04.s04.u06.s06.u08.cell_z); ((ControlRecord *)w.root)->u30.s30.view_c=(uint16_t)(((uint16_t)w.record->u0A.s0A.x_fraction)); ((ControlRecord *)w.root)->u30.s30.view_d=(uint16_t)(((uint16_t)w.record->z_fraction)); ((ControlRecord *)w.root)->view_e=(uint32_t)(((uint32_t)w.record->height));
            ((ControlRecord *)w.root)->u00.s00.u00.head&=(uint16_t)(0xfffe); LSW(rate_x,DY_RATE_X,8); OR_B(rate_x,DY_RATE_X,128); ((ControlRecord *)w.root)->view_link=(uint8_t)((uint8_t)w.rate_x); ((ControlRecord *)w.root)->f7A=(uint8_t)(3); goto next_row;
release:
            code=((ControlRecord *)w.root)->f7A; CB(code,3); if(code!=3) { CB(code,4); if(code!=4) goto release_position; }
            ((ControlRecord *)w.root)->f7A=(uint8_t)(5);
release_position:
            W(rate_y,DY_RATE_Y,GAME_WORD(w.table)); P(table,DY_TABLE,w.table+2); EL(rate_y,DY_RATE_Y);
            w=consume(h,DY_REGION_RELEASE,w); ((ControlRecord *)w.root)->view_link=(uint8_t)(128); ((ControlRecord *)w.root)->u00.s00.u00.head&=(uint16_t)(0xfffe);
next_row:;
        } while(decrement(&w.primary,DY_PRIMARY,h));
next_region:
        w.scene+=4; AW(rate_z,DY_RATE_Z,1); CW(w.rate_z,8); if((int16_t)w.rate_z>=8) return;
    }
}
DynamicsState spawn_region_records(DynamicsState w,const DynamicsHooks *h) {
    B(primary,DY_PRIMARY,native_game_image.page.c4.vars.mode_select); CB(w.primary,2); if((int8_t)w.primary<=2) return w;
    CB(w.primary,125); if((uint8_t)w.primary==125) return w;
    P(geometry,DY_GEOMETRY,((ControlRecord *)w.scene)->u00.f00l); P(geometry,DY_GEOMETRY,w.geometry+8); W(primary,DY_PRIMARY,((uint16_t)stream_word(w.geometry))); P(geometry,DY_GEOMETRY,w.geometry+2);
    { int32_t count=(int16_t)w.primary-1; SW(primary,DY_PRIMARY,1); if(count<0) { L(rate_z,DY_RATE_Z,0xffffffffu); return w; } }
    return dispatch_region_records(w,h);
}
DynamicsState dispatch_region_records(DynamicsState w,const DynamicsHooks *h) {
    uint8_t *saved_root;
    gaddr saved_geometry; uint32_t saved_count;
    do {
        const RegionEntry *e=GAME_PTR(RegionEntry,w.geometry);
        PR(DY_RECORD,0xc22048u); PR(DY_RECORD,indexed(CONTROL_ADDR(w.record),e->f0)); P(geometry,DY_GEOMETRY,w.geometry+2);
        SWAP(primary,DY_PRIMARY); W(primary,DY_PRIMARY,e->f1); P(geometry,DY_GEOMETRY,w.geometry+2);
        W(y,DY_Y,(e->f4)); AND_W(y,DY_Y,0xf00);
        if((uint16_t)w.y) { LSW(y,DY_Y,8); CB(w.y,native_game_image.page.c4.vars.mode_select); if((uint8_t)w.y!=native_game_image.page.c4.vars.mode_select) goto skipped; }
        W(y,DY_Y,e->f2); AND_W(y,DY_Y,127); W(detail,DY_DETAIL,w.y); P(table,DY_TABLE,0xc46184u); ALW(y,DY_Y,8); AW(y,DY_Y,w.y); P(table,DY_TABLE,indexed(w.table,w.y));
        if(bit(h,GAME_PTR(uint8_t,w.table+1),6)) goto skipped;
        W(y,DY_Y,w.detail); PT(root,DY_ROOT,0xc22188u); AW(y,DY_Y,w.y); AW(y,DY_Y,w.y); W(z,DY_Z,w.y); AW(y,DY_Y,w.y); AW(y,DY_Y,w.y); AW(y,DY_Y,w.z); PT(root,DY_ROOT,indexed(GAME_ADDR_OF(w.root),w.y));
        load_longs(&w,(uint8_t *)w.record,0x7c,h); store_values(w,w.root,0x7c,1,h); PR(DY_RECORD,((ControlRecord *)w.root)->u04.f04l); W(x,DY_X,w.record->u00.s00.u00.head);
        if((int16_t)w.x>=0) { AND_W(x,DY_X,0x4000); W(x,DY_X,((uint16_t)*(GameWord *)((uint8_t *)&w.record->u00.s00.u00.head + (((uint16_t)w.x?2:4))))); }
        AND_W(x,DY_X,0xfff); B(z,DY_Z,stream_byte(indexed(CONTROL_ADDR(w.record)+6,w.x))); AND_B(z,DY_Z,15);
        PT(root,DY_ROOT,0xc46184u); W(y,DY_Y,w.detail); ALW(y,DY_Y,8); AW(y,DY_Y,w.y); PT(root,DY_ROOT,indexed(GAME_ADDR_OF(w.root),w.y));
        B(y,DY_Y,native_game_image.page.c4.vars.scene_dispatch_admitted); CB(w.y,native_game_image.page.c4.vars.scene_dispatch_created); if((int8_t)w.y<=((int8_t)native_game_image.page.c4.vars.scene_dispatch_created)) goto skipped;
        CB(((ControlRecord *)w.root)->f62,21); if(((ControlRecord *)w.root)->f62==21 && ((ControlRecord *)w.root)->u04.s04.u06.s06.u06.cell_x!=0) goto skipped;
        if((((ControlRecord *)w.root)->u00.s00.u00.s00.flags&(1u<<6))) goto skipped;
        PT(root,DY_ROOT,w.table); L(y,DY_Y,40); w.record=(ControlRecord *)w.root;
        do { w.record->u00.f00l = (uint32_t)(0); PR(DY_RECORD,CONTROL_ADDR(w.record)+4); } while(decrement(&w.y,DY_Y,h));
        B(x,DY_X,((ControlRecord *)w.root)->detail_shift); AND_B(x,DY_X,240); OR_B(x,DY_X,w.z); ((ControlRecord *)w.root)->detail_shift=(uint8_t)((uint8_t)w.x);
        ((ControlRecord *)w.root)->f62=(uint8_t)((uint8_t)w.primary); SWAP(primary,DY_PRIMARY); ((ControlRecord *)w.root)->f5E=(uint8_t)((uint8_t)w.detail);
        W(detail,DY_DETAIL,e->f2); P(geometry,DY_GEOMETRY,w.geometry+2); W(x,DY_X,w.detail); AND_W(x,DY_X,0x7f00); LSW(x,DY_X,8); ((ControlRecord *)w.root)->f3A=(uint8_t)((uint8_t)w.x);
        W(x,DY_X,e->f3); P(geometry,DY_GEOMETRY,w.geometry+2); w=geometry_table(w,w.x,h);
        W(x,DY_X,e->f4); P(geometry,DY_GEOMETRY,w.geometry+2); W(y,DY_Y,w.x); AND_W(x,DY_X,0x8000);
        if((uint16_t)w.x) ((ControlRecord *)w.root)->u00.s00.u00.s00.flags|=(uint8_t)(1u<<3);
        else { ((ControlRecord *)w.root)->u00.s00.u00.s00.flags&=(uint8_t)~(1u<<3); B(x,DY_X,((ControlRecord *)w.root)->f62); AND_B(x,DY_X,240); CB(w.x,16); if((uint8_t)w.x==16) add_byte(h,&native_game_image.page.c4.vars.scene_dispatch_created,1); }
        W(x,DY_X,w.y); AND_W(y,DY_Y,0x4000); if((uint16_t)w.y) ((ControlRecord *)w.root)->u04.s04.u04.s04.kind=(uint8_t)(8);
        SWAP(detail,DY_DETAIL); W(detail,DY_DETAIL,w.x); AND_W(x,DY_X,0x2000); if((uint16_t)w.x) ((ControlRecord *)w.root)->u00.s00.u00.s00.flags|=(uint8_t)(1u<<0);
        load_words(&w,GAME_PTR(uint8_t,w.table),0x7c,4,h); SWAP(primary,DY_PRIMARY); W(primary,DY_PRIMARY,w.detail); AND_W(detail,DY_DETAIL,0x1000);
        if((uint16_t)w.detail) {
            if((native_game_image.page.c4.vars.sequence_flag != 0)) {
                SWAP(z,DY_Z); W(z,DY_Z,w.primary); W(primary,DY_PRIMARY,((uint16_t)native_game_image.page.c4.vars.scene_dispatch_shift_x)); W(detail,DY_DETAIL,((uint16_t)native_game_image.page.c4.vars.scene_dispatch_shift_z)); AND_W(z,DY_Z,128);
                if((uint16_t)w.z) { ASW(primary,DY_PRIMARY,1); ASW(detail,DY_DETAIL,1); }
                AW(x,DY_X,w.primary); AW(y,DY_Y,w.detail); SWAP(z,DY_Z);
            } else {
                W(detail,DY_DETAIL,native_game_image.page.c4.vars.u5AF6.s5AF6.u5AF8.scene_dispatch_bits); LSW(detail,DY_DETAIL,1); AND_W(detail,DY_DETAIL,3); if(bit(h,((uint8_t *)&native_game_image.page.c4.vars.u5AF6.s5AF6.u5AF8.scene_dispatch_bits + 1),4)) NEGW(detail,DY_DETAIL);
                native_game_image.page.c4.vars.scene_dispatch_shift_x = (int16_t)((uint16_t)w.detail); AND_W(primary,DY_PRIMARY,128); if((uint16_t)w.primary) ASW(detail,DY_DETAIL,1); AW(x,DY_X,w.detail);
                W(detail,DY_DETAIL,native_game_image.page.c4.vars.u5AF6.s5AF6.u5AF8.scene_dispatch_bits); LSW(detail,DY_DETAIL,2); AND_W(detail,DY_DETAIL,3); if(bit(h,((uint8_t *)&native_game_image.page.c4.vars.u5AF6.s5AF6.u5AF8.scene_dispatch_bits + 1),5)) NEGW(detail,DY_DETAIL);
                native_game_image.page.c4.vars.scene_dispatch_shift_z = (int16_t)((uint16_t)w.detail); if((uint16_t)w.primary) ASW(detail,DY_DETAIL,1); AW(y,DY_Y,w.detail);
            }
        }
        SWAP(detail,DY_DETAIL); SWAP(primary,DY_PRIMARY); AB(rate_z,DY_RATE_Z,1); ((ControlRecord *)w.root)->zone=(uint8_t)((uint8_t)w.rate_z); ((ControlRecord *)w.root)->f7A=(uint8_t)(3);
        B(rate_z,DY_RATE_Z,((ControlRecord *)w.root)->f62); AND_B(rate_z,DY_RATE_Z,240); CB(w.rate_z,32); if((uint8_t)w.rate_z!=32) ((ControlRecord *)w.root)->u00.s00.u00.head|=(uint16_t)(0x1080);

        if((int16_t)w.detail<0) {
            AND_W(detail,DY_DETAIL,0x7f00);
            if((uint16_t)w.detail) {
                ASW(detail,DY_DETAIL,7); w=geometry_table(w,w.detail,h);
                ((ControlRecord *)w.root)->u2C.s2C.view_a=(uint16_t)(GAME_WORD(w.table)); P(table,DY_TABLE,w.table+2); ((ControlRecord *)w.root)->u2C.s2C.view_b=(uint16_t)(GAME_WORD(w.table)); P(table,DY_TABLE,w.table+2);
                ((ControlRecord *)w.root)->u30.s30.view_c=(uint16_t)(GAME_WORD(w.table)); P(table,DY_TABLE,w.table+2); ((ControlRecord *)w.root)->u30.s30.view_d=(uint16_t)(GAME_WORD(w.table)); P(table,DY_TABLE,w.table+2);
                W(detail,DY_DETAIL,GAME_WORD(w.table)); EL(detail,DY_DETAIL); ((ControlRecord *)w.root)->view_e=(uint32_t)(w.detail);
            }
            B(detail,DY_DETAIL,255);
        } else { w=consume(h,DY_PLACE_RECORD,w); LSW(detail,DY_DETAIL,8); OR_B(detail,DY_DETAIL,128); }
        ((ControlRecord *)w.root)->view_link=(uint8_t)((uint8_t)w.detail); ((ControlRecord *)w.root)->u04.s04.u06.s06.u06.cell_x=(uint16_t)((uint16_t)w.x); ((ControlRecord *)w.root)->u04.s04.u06.s06.u08.cell_z=(uint16_t)((uint16_t)w.y); ((ControlRecord *)w.root)->u0A.s0A.x_fraction=(uint16_t)((uint16_t)w.z); ((ControlRecord *)w.root)->z_fraction=(uint16_t)((uint16_t)w.rate_x); ((ControlRecord *)w.root)->height=(uint32_t)(w.rate_y);
        EL(z,DY_Z); EL(rate_x,DY_RATE_X); ALL(z,DY_Z,8); ALL(rate_y,DY_RATE_Y,8); ALL(rate_x,DY_RATE_X,8);

        if(w.rate_y) { ((ControlRecord *)w.root)->f7C|=(uint8_t)(1u<<7); ((ControlRecord *)w.root)->f7C|=(uint8_t)(96); ((ControlRecord *)w.root)->f6C=(uint16_t)(0x2000); ((ControlRecord *)w.root)->f6E=(uint16_t)(0x2000); }
        ((ControlRecord *)w.root)->u00.s00.u00.head|=(uint16_t)(0x140); ((ControlRecord *)w.root)->u00.s00.u00.head&=(uint16_t)(0x7fff); ((ControlRecord *)w.root)->f5F=(uint8_t)(68); ((ControlRecord *)w.root)->f60=(uint16_t)(500); ((ControlRecord *)w.root)->f72=(uint32_t)(0x61a800);
        ((ControlRecord *)w.root)->f63=(uint8_t)(61); ((ControlRecord *)w.root)->f71=(uint8_t)(255); ((ControlRecord *)w.root)->f64=(uint8_t)(6); ((ControlRecord *)w.root)->f64=(uint8_t)(16);
        EL(x,DY_X); EL(y,DY_Y); SWAP(x,DY_X); SWAP(y,DY_Y); ALL(x,DY_X,6); ALL(y,DY_Y,6); AL(x,DY_X,w.z); AL(y,DY_Y,w.rate_x);
        ((ControlRecord *)w.root)->u14.position_x=(uint32_t)(w.x); ((ControlRecord *)w.root)->position_y=(uint32_t)(w.rate_y); ((ControlRecord *)w.root)->position_z=(uint32_t)(w.y);
        L(z,DY_Z,0); L(rate_x,DY_RATE_X,0); L(rate_y,DY_RATE_Y,0); w.record=(ControlRecord *)w.root;
        saved_count=w.primary; saved_root=w.root; saved_geometry=w.geometry;
        w=consume(h,DY_ORIENT_RECORD,w); w.primary=saved_count; w.root=saved_root; w.geometry=saved_geometry; w=restored(h,w);
        L(rate_z,DY_RATE_Z,0); goto next;
skipped:
        P(geometry,DY_GEOMETRY,w.geometry+6); SWAP(primary,DY_PRIMARY); L(rate_z,DY_RATE_Z,0xffffffffu);
next:;
    } while(decrement(&w.primary,DY_PRIMARY,h));
    return w;
}

/* Original record autopilot. The action byte names maneuver phases; targets,
 * response tables and the forty-arm dispatch are original game data. Limits
 * live in this C frame across child calls rather than in a guest local frame. */
static DynamicsState autopilot_table_term(DynamicsState w,gaddr table,int term,
                                          const DynamicsHooks *h) {
    PT(root,DY_ROOT,table); L(y,DY_Y,term);
    W(y,DY_Y,stream_word(indexed(GAME_ADDR_OF(w.root),w.y))); return w;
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
    static const gaddr action_targets[40]={
        0xc2c48a,0xc2c18e,0xc2c204,0xc2c208,0xc2c20c,0xc2c310,0xc2c1e6,0xc2c48a,
        0xc2c216,0xc2c28c,0xc2bd5a,0xc2bd72,0xc2bd88,0xc2bdd8,0xc2bdf0,0xc2be06,
        0xc2be50,0xc2be74,0xc2be8a,0xc2bedc,0xc2beee,0xc2bf04,0xc2bf42,0xc2bf5a,
        0xc2bf70,0xc2bfca,0xc2bfe2,0xc2bff8,0xc2c03e,0xc2c050,0xc2c066,0xc2c0d0,
        0xc2c0e2,0xc2c0f8,0xc2bcc8,0xc2bcf8,0xc2bd0c,0xc2bd4a,0xc2c16c,0xc2c178
    };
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

    B(primary,DY_PRIMARY,w.record->f62); AND_B(primary,DY_PRIMARY,240); CB(w.primary,48);
    if((uint8_t)w.primary==48) goto clear_control_flags;
    (w.record->f7E = 0x1400); W(primary,DY_PRIMARY,w.record->u00.s00.u00.head); AND_W(primary,DY_PRIMARY,128);
    if(!(uint16_t)w.primary) goto clear_control_flags;
    B(primary,DY_PRIMARY,native_game_image.page.c4.vars.post_input_event_01); OR_B(primary,DY_PRIMARY,native_game_image.page.c4.vars.post_input_event);
    if((uint8_t)w.primary) goto finished;
redispatch:
    B(primary,DY_PRIMARY,w.record->u04.s04.u04.s04.kind); if(!(uint8_t)w.primary) goto active_guidance;
    CB(w.record->u04.s04.u04.s04.kind,8); if(w.record->u04.s04.u04.s04.kind==8) goto dispatch;
    CB(w.record->u04.s04.u04.s04.kind,1); if(w.record->u04.s04.u04.s04.kind==1) goto dispatch;
    if(((w.record->status & (1u << 1)) != 0) || ((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0)) goto dispatch;
    W(z,DY_Z,w.record->f6C); EL(z,DY_Z); ALL(z,DY_Z,6);
    if(((int32_t)w.record->f42)<0) {
CL(w.z,((uint32_t)w.record->position_y));
        if((int32_t)w.z<w.record->position_y) goto dispatch;
        goto start_level;
    }

    NEGL(z,DY_Z); AL(z,DY_Z,0x800000); CL(w.z,((uint32_t)w.record->position_y));
    if((int32_t)w.z<w.record->position_y) goto start_level;
dispatch:
    CB(w.primary,8); if((uint8_t)w.primary==8) goto action_index;
    CB(native_game_image.page.c4.vars.mode_select,5); if(native_game_image.page.c4.vars.mode_select!=5) goto action_index;
    if(!((w.record->u00.s00.u00.s00.flags & (1u << 3)) != 0)) goto action_index;
if(((int16_t)w.record->f4C)>0) goto action_index;
    (w.record->u04.s04.u04.s04.kind = 8); L(primary,DY_PRIMARY,0); B(primary,DY_PRIMARY,w.record->f3A); AW(primary,DY_PRIMARY,w.primary);
    w=geometry_table(w,w.primary,h);
    if(((int16_t)GAME_WORD(w.table))<0) goto action_index;
    load_words(&w,GAME_PTR(uint8_t,w.table),31,-1,h); store_values(w,(uint8_t *)w.record+44,15,0,h); EL(z,DY_Z); (w.record->view_e = w.z); goto redispatch;
action_index: {
        uint8_t action=(uint8_t)w.primary;
        SW(primary,DY_PRIMARY,1); EW(primary,DY_PRIMARY); AW(primary,DY_PRIMARY,w.primary); AW(primary,DY_PRIMARY,w.primary);
        PT(root,DY_ROOT,0xc2baf8u); PT(root,DY_ROOT,action_target_at(GAME_ADDR_OF(w.root),w.primary));
        /* The source has no bounds clamp. Unknown or modified targets retain
         * its exact signed-byte index and original transfer at the boundary. */
        if(!action || action>40 || GAME_ADDR_OF(w.root)!=action_targets[action-1]) {
            f->unresolved_target=GAME_ADDR_OF(w.root); AP_WAIT(AP_ORIGINAL_TRANSFER);
        }
        switch(action) {
        case 1: case 3: case 4: case 8: goto active_guidance;
        case 2: goto simple_roll;
        case 5: W(primary,DY_PRIMARY,0x460); W(rate_x,DY_RATE_X,0x1e0); goto rate_roll;
        case 6: goto countdown_guidance;
        case 7: goto wait_pitch;
        case 9: W(primary,DY_PRIMARY,0x280); W(rate_x,DY_RATE_X,0x140); goto rate_roll;
        case 10: goto level_countdown;
        case 11: goto begin_bank;
        case 12: goto bank_countdown;
        case 13: goto bank_arc;
        case 14: goto begin_pitch_arc;
        case 15: goto pitch_arc_countdown;
        case 16: goto pitch_arc;
        case 17: CL(((uint32_t)w.record->position_y),0x100000); if(w.record->position_y<=0x100000) goto reset_guidance; goto begin_level_roll;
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
        case 39: (w.record->u04.s04.u04.s04.kind = 40); (w.record->f4C = 15); goto final_countdown;
        case 40: goto final_countdown;
        }
    }
start_level:
    (w.record->u04.s04.u04.s04.kind = 1); (w.record->f4C = 30); goto active_guidance;
start_bank:
    (w.record->u04.s04.u04.s04.kind = 8); (w.record->f4C = 30);
active_guidance:
    if(((w.record->status & (1u << 1)) != 0)) {
        CW(w.record->u66.s66.f66w,0x3840); if(((int16_t)w.record->u66.s66.f66w)>0x3840) goto aim_target;
        CW(w.record->u66.s66.f66w,0xaf0); if(((int16_t)w.record->u66.s66.f66w)<0xaf0) goto aim_target;
        goto set_countdown_phase;
    }
    CB(w.record->u04.s04.u04.s04.kind,8); if(w.record->u04.s04.u04.s04.kind!=8) {
        if(((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0)) goto aim_target;

        if(((int16_t)w.record->f4C)<0) goto reset_guidance; goto aim_target;
    }
    if(((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0)) {
if(((int8_t)native_game_image.page.c4.vars.command_status_byte)>=0) goto finished;

        if(((int16_t)w.record->f4C)<0) { (w.record->f4C = 11); goto set_countdown_phase; }
    }
    W(z,DY_Z,w.record->u66.s66.f66w); CW(w.z,0xe10);
    if((int16_t)w.z>=0xe10) { CW(w.z,0x6270); if((int16_t)w.z<0x6270) goto aim_target; }
    W(z,DY_Z,w.record->f6A); CW(w.z,0x1c20); if((int16_t)w.z<0x1c20) goto aim_target;
    CW(w.z,0x5460); if((int16_t)w.z<0x5460) { W(primary,DY_PRIMARY,37); (w.record->f4C = (uint16_t)w.primary); goto set_countdown_phase; }
aim_target:
    W(primary,DY_PRIMARY,w.record->u2C.s2C.view_a); if((int16_t)w.primary<0) goto clear_control_flags;
    B(detail,DY_DETAIL,w.record->f62); AND_B(detail,DY_DETAIL,240); CB(w.detail,0);
    if(!(uint8_t)w.detail) {
        sub_word(h,(uint16_t *)((uint8_t *)w.record+38),(uint16_t)-native_simulation_delta(CONTROL_ADDR(w.record)+38,-1)); CW(w.record->f26,10); if(((int16_t)w.record->f26)>=10) goto clear_control_flags;
    }
    SW(primary,DY_PRIMARY,w.record->u04.s04.u06.s06.u06.cell_x); EL(primary,DY_PRIMARY); L(rate_x,DY_RATE_X,14); ALL(primary,DY_PRIMARY,14);
    W(detail,DY_DETAIL,w.record->u2C.s2C.view_b); SW(detail,DY_DETAIL,w.record->u04.s04.u06.s06.u08.cell_z); EL(detail,DY_DETAIL); ALL(detail,DY_DETAIL,14);
    W(x,DY_X,((uint16_t)w.record->u0A.s0A.x_fraction)); W(rate_y,DY_RATE_Y,((uint16_t)w.record->z_fraction)); EL(x,DY_X); EL(rate_y,DY_RATE_Y);
    load_words(&w,(uint8_t *)w.record+48,40,-1,h);
    if(((w.record->status & (1u << 1)) != 0)) goto target_height;
    B(z,DY_Z,w.record->f62); AND_B(z,DY_Z,240); CB(w.z,0); if(!(uint8_t)w.z) goto target_height;
    CB(w.record->f62,20); if(w.record->f62==20) goto target_height;
    CB(w.record->f62,21); if(w.record->f62==21) goto target_height;
    W(z,DY_Z,w.record->f6C); EL(z,DY_Z); CB(w.record->u04.s04.u04.s04.kind,8);
    ALL(z,DY_Z,w.record->u04.s04.u04.s04.kind==8?6:7);

    if(((int32_t)w.record->f42)<0) {
        CL(w.z,((uint32_t)w.record->position_y)); if((int32_t)w.z<w.record->position_y) goto target_height;
        CL(w.z,w.record->view_e); if((int32_t)w.z<((int32_t)w.record->view_e)) goto target_height;
    } else {
        NEGL(z,DY_Z); AL(z,DY_Z,0x800000); CL(w.z,((uint32_t)w.record->position_y)); if((int32_t)w.z>w.record->position_y) goto target_height;
        CL(w.z,w.record->view_e); if((int32_t)w.z>=(int32_t)((int32_t)w.record->view_e)) goto target_height;
    }
    goto displacement;
target_height: L(z,DY_Z,w.record->view_e);
displacement:
    EL(y,DY_Y); EL(rate_x,DY_RATE_X);
    if(((int8_t)w.record->view_link)>=0) {
        B(rate_z,DY_RATE_Z,w.record->view_link); EW(rate_z,DY_RATE_Z); shift=w.rate_z&63;
        if(shift>=32) { L(y,DY_Y,0); L(z,DY_Z,0); L(rate_x,DY_RATE_X,0); }
        else { ALL(y,DY_Y,shift); ALL(z,DY_Z,shift); ALL(rate_x,DY_RATE_X,shift); }
        AND_L(y,DY_Y,0x3fff); AND_L(rate_x,DY_RATE_X,0x3fff);
    }
    SL(y,DY_Y,w.x); SL(rate_x,DY_RATE_X,w.rate_y); AL(y,DY_Y,w.primary); AL(rate_x,DY_RATE_X,w.detail);
    L(rate_y,DY_RATE_Y,((uint32_t)w.record->height)); SL(z,DY_Z,w.rate_y); L(rate_z,DY_RATE_Z,w.rate_x); L(rate_y,DY_RATE_Y,w.z); L(rate_x,DY_RATE_X,w.y);
    L(primary,DY_PRIMARY,w.rate_x); if((int32_t)w.primary<0) NEGL(primary,DY_PRIMARY);
    L(detail,DY_DETAIL,w.rate_y); if((int32_t)w.detail<0) NEGL(detail,DY_DETAIL);
    L(x,DY_X,w.rate_z); if((int32_t)w.x<0) NEGL(x,DY_X);
    CL(w.detail,w.primary);
    if((int32_t)w.detail>(int32_t)w.primary) { CL(w.x,w.detail); L(y,DY_Y,(int32_t)w.x>(int32_t)w.detail?w.x:w.detail); }
    else { CL(w.x,w.primary); L(y,DY_Y,(int32_t)w.x>(int32_t)w.primary?w.x:w.primary); }
    for(;;) { CL(w.y,0x4800); if((int32_t)w.y<0x4800) break;
        ASL(rate_x,DY_RATE_X,2); ASL(rate_y,DY_RATE_Y,2); ASL(rate_z,DY_RATE_Z,2); ASL(y,DY_Y,2); }
    W(primary,DY_PRIMARY,0xc0); AP_WAIT(AP_AFTER_NORMALIZE);
choose_limits:
    CB(w.record->u04.s04.u04.s04.kind,8);
    if(w.record->u04.s04.u04.s04.kind==8) { f->positive_roll=0xc000; f->positive_pitch=0x10000; f->hysteresis=0x18000;
        f->negative_roll=-0xc000; f->negative_pitch=-0x10000; f->negative_hysteresis=-0x18000; f->direction_limit=0x30000; f->steep_limit=0x80000; }
    else {
        B(primary,DY_PRIMARY,w.record->f62); AND_B(primary,DY_PRIMARY,240); CB(w.primary,16);
        if((uint8_t)w.primary==16) { f->positive_roll=0x30000; f->positive_pitch=0x40000; f->hysteresis=0x50000;
            f->negative_roll=-0x30000; f->negative_pitch=-0x40000; f->negative_hysteresis=-0x50000; f->direction_limit=0x80000; f->steep_limit=0x80000; }
        else { f->positive_roll=0x10000; f->positive_pitch=0x10000; f->hysteresis=0x20000;
            f->negative_roll=-0x10000; f->negative_pitch=-0x10000; f->negative_hysteresis=-0x20000; f->direction_limit=0x20000; f->steep_limit=0x20000; }
    }
    autopilot_limits(f,h); (w.record->f64 &= 0x79);
    W(primary,DY_PRIMARY,((uint16_t)w.record->f92)); W(detail,DY_DETAIL,((uint16_t)w.record->f98)); W(x,DY_X,w.record->f9E);
    MUL(primary,DY_PRIMARY,w.rate_x); MUL(detail,DY_DETAIL,w.rate_y); MUL(x,DY_X,w.rate_z); AL(x,DY_X,w.primary); AL(x,DY_X,w.detail);
    L(z,DY_Z,w.x); if((int32_t)w.z<0) NEGL(z,DY_Z);
    W(primary,DY_PRIMARY,w.record->f94); W(detail,DY_DETAIL,w.record->f9A); W(y,DY_Y,w.record->fA0);
    MUL(primary,DY_PRIMARY,w.rate_x); MUL(detail,DY_DETAIL,w.rate_y); MUL(y,DY_Y,w.rate_z); AL(y,DY_Y,w.primary); AL(y,DY_Y,w.detail);
    L(primary,DY_PRIMARY,w.y); if((int32_t)w.primary<0) NEGL(primary,DY_PRIMARY); CL(w.z,w.primary);
    if((int32_t)w.z<=(int32_t)w.primary) { (w.record->f64 |= 8); L(x,DY_X,w.y); }
    else { (w.record->f64 &= 0xf7); }
    L(y,DY_Y,w.x);
    if((int32_t)w.y<0) { (w.record->f64 &= 0xfe); int is_roll=((w.record->f64 & (1u << 3)) != 0);
        CL(w.x,is_roll?f->negative_roll:f->negative_pitch);
        if((int32_t)w.x>=(is_roll?f->negative_roll:f->negative_pitch)) goto aligned; }
    else { (w.record->f64 |= 1); int is_roll=((w.record->f64 & (1u << 3)) != 0);
        CL(w.x,is_roll?f->positive_roll:f->positive_pitch);
        if((int32_t)w.x<=(is_roll?f->positive_roll:f->positive_pitch)) goto aligned; }
    B(primary,DY_PRIMARY,w.record->f64); AND_B(primary,DY_PRIMARY,8); if((uint8_t)w.primary) goto pitch_control;
    L(y,DY_Y,w.x); if((int32_t)w.y<0) NEGL(y,DY_Y);
    B(primary,DY_PRIMARY,w.record->f64); AND_B(primary,DY_PRIMARY,2);
    if((uint8_t)w.primary) { CL(w.y,f->hysteresis); if((int32_t)w.y<f->hysteresis) goto finished; }
    CL(w.y,f->steep_limit); if((int32_t)w.y<f->steep_limit) (w.record->f64 |= 128);
    CL(w.y,f->direction_limit); if((int32_t)w.y>=f->direction_limit) goto negative_turn_direction;
    W(primary,DY_PRIMARY,((uint16_t)w.record->f96)); W(detail,DY_DETAIL,((uint16_t)w.record->f9C)); W(z,DY_Z,((uint16_t)w.record->fA2));
    MUL(primary,DY_PRIMARY,w.rate_x); MUL(detail,DY_DETAIL,w.rate_y); MUL(z,DY_Z,w.rate_z); AL(z,DY_Z,w.primary);
    difference=native_add_sign32((int32_t)w.z,(int32_t)w.detail); AL(z,DY_Z,w.detail); if(difference<0) goto negative_turn_direction;
    (w.record->f64 |= 32); goto turn_direction_ready;
negative_turn_direction: (w.record->f64 &= 0xdf);
turn_direction_ready:
    (w.record->f64 &= 0xfd); SWAP(y,DY_Y); CW(w.y,10); if((int16_t)w.y>10) L(y,DY_Y,10);
    B(primary,DY_PRIMARY,w.record->f62); AND_B(primary,DY_PRIMARY,240); CB(w.primary,16);
    if((uint8_t)w.primary==16) goto aircraft_turn;
    PT(root,DY_ROOT,0xc2cc2au); AW(y,DY_Y,w.y); W(y,DY_Y,turn_rate_at(GAME_ADDR_OF(w.root),w.y));
if((int32_t)w.x>=0) NEGW(y,DY_Y); goto choose_roll_input;
aircraft_turn:
    CB(w.record->f62,20);
    if(w.record->f62==20) PT(root,DY_ROOT,0xc2cc82u);
    else { CB(w.record->u04.s04.u04.s04.kind,8); PT(root,DY_ROOT,w.record->u04.s04.u04.s04.kind==8?0xc2cc82u:0xc2cc56u); }
    AW(y,DY_Y,w.y); W(y,DY_Y,turn_rate_at(GAME_ADDR_OF(w.root),w.y)); CW(w.record->f6C,0x1800); if(((int16_t)w.record->f6C)>=0x1800) ASW(y,DY_Y,1);
    L(primary,DY_PRIMARY,w.x); if((int32_t)w.primary<0) { NEGW(y,DY_Y); NEGL(primary,DY_PRIMARY); }
    W(z,DY_Z,w.record->f6A); CW(w.z,0x1770);
    if((int16_t)w.z>=0x1770) { CW(w.z,0x5910); if((int16_t)w.z<=0x5910) goto choose_roll_input; }
    W(detail,DY_DETAIL,w.record->u66.s66.f66w); CW(w.detail,0x6a40);
    if((int16_t)w.detail<=0x6a40) { CW(w.detail,0x640); if((int16_t)w.detail>0x640) goto choose_roll_input; }
    MUL(rate_x,DY_RATE_X,((uint16_t)w.record->f96)); MUL(rate_y,DY_RATE_Y,((uint16_t)w.record->f9C)); MUL(rate_z,DY_RATE_Z,((uint16_t)w.record->fA2));
    AL(rate_z,DY_RATE_Z,w.rate_x); difference=native_add_sign32((int32_t)w.rate_z,(int32_t)w.rate_y); AL(rate_z,DY_RATE_Z,w.rate_y);
    if(difference<0) { L(detail,DY_DETAIL,0x300000); L(rate_z,DY_RATE_Z,w.detail); SL(detail,DY_DETAIL,w.primary); AL(detail,DY_DETAIL,w.rate_z); L(primary,DY_PRIMARY,w.detail); }
    ASL(primary,DY_PRIMARY,8); CW(w.primary,0x3000);
    if((int16_t)w.primary>0x3000) W(primary,DY_PRIMARY,0x3000);
    else { CW(w.primary,32); if((int16_t)w.primary<=32) { CW(w.primary,0x1000); if((int16_t)w.primary<0x1000) W(primary,DY_PRIMARY,0x1000); }
        else { CW(w.primary,0x1800); if((int16_t)w.primary<0x1800) W(primary,DY_PRIMARY,0x1800); } }
    CB(w.record->f7A,3); if(w.record->f7A!=3) { CB(w.record->f7A,4); if(w.record->f7A!=4) goto apply_turn; }

    if((int16_t)w.y<0) {
        B(x,DY_X,w.record->f64); AND_B(x,DY_X,96); CB(w.x,96);
        if((uint8_t)w.x==96) { CW(w.z,0x3840); if((int16_t)w.z>=0x3840) { CW(w.z,0x6d60); if((int16_t)w.z<0x6d60) goto fixed_right_turn; } }
        CW(w.z,0x3840); if((int16_t)w.z<=0x3840) goto apply_turn;
        CW(w.z,0x68b0); if((int16_t)w.z>0x68b0) goto apply_turn;
        CW(w.z,0x6720); if((int16_t)w.z>0x6720) { L(y,DY_Y,0); goto apply_turn; }
fixed_right_turn: W(y,DY_Y,240); goto apply_turn;
    } else {
        B(x,DY_X,w.record->f64); AND_B(x,DY_X,96); CB(w.x,96);
        if((uint8_t)w.x==96) { CW(w.z,0x3840); if((int16_t)w.z<=0x3840) { CW(w.z,0x320); if((int16_t)w.z>0x320) goto fixed_left_turn; } }
        CW(w.z,0x3840); if((int16_t)w.z>=0x3840) goto apply_turn;
        CW(w.z,0x7d0); if((int16_t)w.z<0x7d0) goto apply_turn;
        CW(w.z,0x960); if((int16_t)w.z<0x960) { L(y,DY_Y,0); goto apply_turn; }
fixed_left_turn: W(y,DY_Y,(uint16_t)-240);
    }
apply_turn:
    B(x,DY_X,w.record->u04.s04.u04.s04.kind); if(!(uint8_t)w.x) goto turn_child;
    CB(w.x,1); if((uint8_t)w.x==1) goto turn_child;
    CB(w.x,8); if((uint8_t)w.x!=8) goto finished;
    W(x,DY_X,w.record->u00.s00.u02.f02w); AND_W(x,DY_X,128); if((uint16_t)w.x) goto finished;
turn_child: AP_WAIT(AP_AFTER_TURN);
publish_turn:
    B(detail,DY_DETAIL,w.record->f62); AND_B(detail,DY_DETAIL,240); CB(w.detail,16);
    if((uint8_t)w.detail!=16) { (w.record->pending_sign = (uint16_t)w.y); (w.record->u50.s50.f52 = 0); (w.record->u50.s50.pending = 0); }
    CB(w.record->u04.s04.u04.s04.kind,8); if(w.record->u04.s04.u04.s04.kind==8) ASW(primary,DY_PRIMARY,1);
    (w.record->f7E = (uint16_t)w.primary); goto finished;
choose_roll_input:
    ((void)0);
    if(!(uint16_t)w.y) L(x,DY_X,0);
    else if((int16_t)w.y>0) { CW(w.y,((uint16_t)w.record->u56.s56.f58)); if((int16_t)w.y>w.record->u56.s56.f58) B(x,DY_X,128); else L(x,DY_X,0); }
    else { CW(w.y,((uint16_t)w.record->u56.s56.f58)); if((int16_t)w.y<w.record->u56.s56.f58) B(x,DY_X,64); else L(x,DY_X,0); }
    B(detail,DY_DETAIL,w.record->controls); AND_B(detail,DY_DETAIL,3); OR_B(detail,DY_DETAIL,w.x); (w.record->controls = (uint8_t)w.detail);
    B(primary,DY_PRIMARY,w.record->f62); AND_B(primary,DY_PRIMARY,240); CB(w.primary,16); if((uint8_t)w.primary==16) goto finished;
    (w.record->u50.s50.f52 = (uint16_t)w.y); (w.record->pending_sign = 0); (w.record->u50.s50.pending = 0); goto finished;
pitch_control:
    L(y,DY_Y,w.x); if((int32_t)w.y<0) NEGL(y,DY_Y);
    B(primary,DY_PRIMARY,w.record->f64); AND_B(primary,DY_PRIMARY,4);
    if((uint8_t)w.primary) { CL(w.y,f->hysteresis); if((int32_t)w.y<=f->hysteresis) goto finished; }
    CL(w.y,f->direction_limit); if((int32_t)w.y>=f->direction_limit) goto negative_pitch_direction;
    W(primary,DY_PRIMARY,((uint16_t)w.record->f96)); W(detail,DY_DETAIL,((uint16_t)w.record->f9C)); W(z,DY_Z,((uint16_t)w.record->fA2));
    MUL(primary,DY_PRIMARY,w.rate_x); MUL(detail,DY_DETAIL,w.rate_y); MUL(z,DY_Z,w.rate_z); AL(z,DY_Z,w.primary);
    difference=native_add_sign32((int32_t)w.z,(int32_t)w.detail); AL(z,DY_Z,w.detail); if(difference<0) goto negative_pitch_direction;
    (w.record->f64 |= 64); goto pitch_direction_ready;
negative_pitch_direction: (w.record->f64 &= 0xbf);
pitch_direction_ready:
    (w.record->f64 &= 0xfb); SWAP(y,DY_Y); CW(w.y,10); if((int16_t)w.y>10) L(y,DY_Y,10);
    B(primary,DY_PRIMARY,w.record->f62); AND_B(primary,DY_PRIMARY,240); CB(w.primary,16);
    if((uint8_t)w.primary!=16) PT(root,DY_ROOT,0xc2cc2au);
    else { CB(w.record->f62,20); PT(root,DY_ROOT,w.record->f62==20?0xc2cc6cu:0xc2cc40u); }
    AW(y,DY_Y,w.y); W(y,DY_Y,turn_rate_at(GAME_ADDR_OF(w.root),w.y)); if((int32_t)w.x>=0) NEGW(y,DY_Y);
    B(x,DY_X,w.record->u04.s04.u04.s04.kind); if(!(uint8_t)w.x) goto pitch_child;
    CB(w.x,1); if((uint8_t)w.x==1) goto pitch_child;
    CB(w.x,8); if((uint8_t)w.x!=8) goto finished;
    W(x,DY_X,w.record->u00.s00.u02.f02w); AND_W(x,DY_X,128); if((uint16_t)w.x) goto finished;
pitch_child: AP_WAIT(AP_AFTER_PITCH);
publish_pitch:
    B(detail,DY_DETAIL,w.record->f62); AND_B(detail,DY_DETAIL,240); CB(w.detail,16); if((uint8_t)w.detail==16) goto finished;
    (w.record->u50.s50.pending = (uint16_t)w.y); (w.record->u50.s50.f52 = 0); (w.record->pending_sign = 0); goto finished;
aligned:
    B(primary,DY_PRIMARY,w.record->f62); AND_B(primary,DY_PRIMARY,240); CB(w.primary,16);
    if((uint8_t)w.primary!=16) { (w.record->u50.s50.pending = 0); (w.record->u50.s50.f52 = 0); (w.record->pending_sign = 0); }
    B(primary,DY_PRIMARY,w.record->f64); AND_B(primary,DY_PRIMARY,8);
    if(!(uint8_t)w.primary) { (w.record->f64 |= 2); (w.record->f64 |= 32); goto latch_phase; }
    W(primary,DY_PRIMARY,((uint16_t)w.record->f96)); W(detail,DY_DETAIL,((uint16_t)w.record->f9C)); W(x,DY_X,((uint16_t)w.record->fA2));
    MUL(primary,DY_PRIMARY,w.rate_x); MUL(detail,DY_DETAIL,w.rate_y); MUL(x,DY_X,w.rate_z); AL(x,DY_X,w.primary);
    difference=native_add_sign32((int32_t)w.x,(int32_t)w.detail); AL(x,DY_X,w.detail);
    if(difference<0) { L(x,DY_X,w.y); goto pitch_direction_ready; }
    (w.record->f64 |= 4); (w.record->f64 |= 64);
latch_phase:
    old=w.record->f64; w.record->f64 = (uint8_t)(old^1);
toggle_phase:
    (w.record->f64 |= 16); goto finished;
/* Maneuver sequence arms. Shared countdown and attitude tests retain the
 * source's signed word comparisons and overlapping record-byte flags. */
throttle_phase:
    CB(w.record->f2B,96); if(((int8_t)w.record->f2B)<96) (w.record->controls |= 1); else (w.record->controls &= 0xfc);
    CW(w.record->f6E,0x840); if(((int16_t)w.record->f6E)>=0x840) { (w.record->u04.s04.u04.s04.kind = 36); (w.record->f4C = 60); } goto toggle_phase;
loop_countdown:
    ((void)0); if(((int16_t)w.record->f4C)>=0) goto toggle_phase;
    w.record->status &= (uint8_t)~(1u << 4); (w.record->u04.s04.u04.s04.kind = 37);
loop:
    PT(root,DY_ROOT,0xc2cc40u); L(y,DY_Y,-40); W(z,DY_Z,w.record->u66.s66.f66w);
    if(!((w.record->status & (1u << 4)) != 0)) { CW(w.z,0x3840); if((int16_t)w.z<0x3840) AP_WAIT(AP_AFTER_LOOP_PITCH); w.record->status |= (uint8_t)(1u << 4); }
    CW(w.z,0x68b0); if((int16_t)w.z>=0x68b0) AP_WAIT(AP_AFTER_LOOP_PITCH);
    L(y,DY_Y,0); AP_WAIT(AP_AFTER_LOOP_LEVEL);
clear_loop_stick: (w.record->controls = 0); (w.record->u04.s04.u04.s04.kind = 38);
height_phase: CL(((uint32_t)w.record->position_y),0x240000); if(w.record->position_y>0x240000) goto reset_guidance; goto toggle_phase;
begin_bank: w.record->status &= (uint8_t)~(1u << 3); w.record->status &= (uint8_t)~(1u << 4); (w.record->u04.s04.u04.s04.kind = 12); (w.record->f4C = 15);
bank_countdown: ((void)0); if(((int16_t)w.record->f4C)>0) goto hold_maneuver;
    (w.record->u04.s04.u04.s04.kind = 13);
bank_arc:
    w=autopilot_table_term(w,0xc2cc56u,16,h); W(z,DY_Z,w.record->f6A);
    if(((w.record->status & (1u << 4)) != 0)) goto bank_arc_exit;
    if(!((w.record->status & (1u << 3)) != 0)) { CW(w.z,0x3840); if((int16_t)w.z>=0x3840) AP_WAIT(AP_AFTER_BANK_ROLL); w.record->status |= (uint8_t)(1u << 3); }
    CW(w.z,0x3840); if((int16_t)w.z<0x3840) AP_WAIT(AP_AFTER_BANK_ROLL); w.record->status |= (uint8_t)(1u << 4);
bank_arc_exit:
    CW(w.z,0x320); if((int16_t)w.z<0x320) goto reset_guidance; CW(w.z,0x6e00); if((int16_t)w.z>=0x6e00) L(y,DY_Y,0); AP_WAIT(AP_AFTER_BANK_ROLL);
begin_pitch_arc: w.record->status &= (uint8_t)~(1u << 3); w.record->status &= (uint8_t)~(1u << 4); (w.record->u04.s04.u04.s04.kind = 15); (w.record->f4C = 15);
pitch_arc_countdown: ((void)0); if(((int16_t)w.record->f4C)>0) goto hold_maneuver; (w.record->u04.s04.u04.s04.kind = 16);
pitch_arc:
    w=autopilot_table_term(w,0xc2cc40u,12,h); NEGW(y,DY_Y); W(z,DY_Z,w.record->u66.s66.f66w);
    if(((w.record->status & (1u << 4)) != 0)) goto pitch_arc_exit;
    if(!((w.record->status & (1u << 3)) != 0)) { CW(w.z,0x3840); if((int16_t)w.z<=0x3840) AP_WAIT(AP_AFTER_PITCH_ARC); w.record->status |= (uint8_t)(1u << 3); }
    CW(w.z,0x3840); if((int16_t)w.z>0x3840) AP_WAIT(AP_AFTER_PITCH_ARC); w.record->status |= (uint8_t)(1u << 4);
pitch_arc_exit: CW(w.z,0x3840); if((int16_t)w.z>0x3840) goto reset_guidance; AP_WAIT(AP_AFTER_PITCH_ARC);
begin_level_roll: w.record->status &= (uint8_t)~(1u << 3); w.record->status &= (uint8_t)~(1u << 4); (w.record->u04.s04.u04.s04.kind = 18); (w.record->f4C = 15);
level_roll_countdown: ((void)0); if(((int16_t)w.record->f4C)>0) goto hold_maneuver; (w.record->u04.s04.u04.s04.kind = 19);
level_roll:
    w=autopilot_table_term(w,0xc2cc56u,16,h); W(z,DY_Z,w.record->f6A);
    if(!((w.record->status & (1u << 3)) != 0)) { CW(w.z,0x3840); if((int16_t)w.z>=0x3840) AP_WAIT(AP_AFTER_LEVEL_ROLL); w.record->status |= (uint8_t)(1u << 3); }
    CW(w.z,0x3840); if((int16_t)w.z==0x3840) { (w.record->u04.s04.u04.s04.kind = 15); (w.record->f4C = 2); goto pitch_arc_countdown; }
    CW(w.z,0x35c0); if((int16_t)w.z>=0x35c0) { w.record->u00.s00.u02.s02.f03 |= (uint8_t)(1u << 4); L(y,DY_Y,0); } AP_WAIT(AP_AFTER_LEVEL_ROLL);
begin_reverse_pitch: w.record->status &= (uint8_t)~(1u << 3); (w.record->u04.s04.u04.s04.kind = 21); (w.record->f4C = 15);
reverse_pitch_countdown: ((void)0); if(((int16_t)w.record->f4C)>0) goto hold_maneuver; (w.record->u04.s04.u04.s04.kind = 22);
reverse_pitch:
    w=autopilot_table_term(w,0xc2cc40u,12,h); NEGW(y,DY_Y); W(z,DY_Z,w.record->u66.s66.f66w);
    if(!((w.record->status & (1u << 3)) != 0)) { CW(w.z,0x3840); if((int16_t)w.z<=0x3840) AP_WAIT(AP_AFTER_REVERSE_PITCH); w.record->status |= (uint8_t)(1u << 3); }
    CW(w.z,0x3840); if((int16_t)w.z>0x3840) AP_WAIT(AP_AFTER_REVERSE_PITCH); (w.record->u04.s04.u04.s04.kind = 13); goto bank_arc;
begin_combined: w.record->status &= (uint8_t)~(1u << 3); w.record->status &= (uint8_t)~(1u << 4); (w.record->u04.s04.u04.s04.kind = 24); (w.record->f4C = 15);
combined_countdown: ((void)0); if(((int16_t)w.record->f4C)>0) goto hold_maneuver; (w.record->u04.s04.u04.s04.kind = 25);
combined_roll:
    w=autopilot_table_term(w,0xc2cc56u,14,h); W(z,DY_Z,w.record->f6A);
    if(((w.record->status & (1u << 4)) != 0)) goto combined_exit;
    if(!((w.record->status & (1u << 3)) != 0)) { CW(w.z,0x3840); if((int16_t)w.z>=0x3840) AP_WAIT(AP_AFTER_COMBINED_ROLL); w.record->status |= (uint8_t)(1u << 3); }
    CW(w.z,0x3840); if((int16_t)w.z<0x3840) AP_WAIT(AP_AFTER_COMBINED_ROLL); w.record->status |= (uint8_t)(1u << 4);
combined_exit: CW(w.z,0x3840); if((int16_t)w.z<0x3840) goto reset_guidance; AP_WAIT(AP_AFTER_COMBINED_ROLL);
combined_pitch: w=autopilot_table_term(w,0xc2cc40u,14,h); NEGW(y,DY_Y); AP_WAIT(AP_AFTER_COMBINED_PITCH);
begin_reverse_roll: w.record->status &= (uint8_t)~(1u << 3); w.record->status &= (uint8_t)~(1u << 4); (w.record->u04.s04.u04.s04.kind = 27); (w.record->f4C = 15);
reverse_roll_countdown: ((void)0); if(((int16_t)w.record->f4C)>0) goto hold_maneuver; (w.record->u04.s04.u04.s04.kind = 28);
reverse_roll:
    w=autopilot_table_term(w,0xc2cc56u,16,h); W(z,DY_Z,w.record->f6A);
    if(!((w.record->status & (1u << 3)) != 0)) { CW(w.z,0x3840); if((int16_t)w.z>=0x3840) AP_WAIT(AP_AFTER_REVERSE_ROLL); w.record->status |= (uint8_t)(1u << 3); }
    CW(w.z,0x3840); if((int16_t)w.z==0x3840) goto begin_dive;
    CW(w.z,0x35c0); if((int16_t)w.z>=0x35c0) { w.record->u00.s00.u02.s02.f03 |= (uint8_t)(1u << 4); L(y,DY_Y,0); } AP_WAIT(AP_AFTER_REVERSE_ROLL);
begin_dive: w.record->status &= (uint8_t)~(1u << 4); (w.record->u04.s04.u04.s04.kind = 30); (w.record->f4C = 10);
dive_countdown: ((void)0); if(((int16_t)w.record->f4C)>0) goto hold_maneuver; (w.record->u04.s04.u04.s04.kind = 31);
dive:
    w=autopilot_table_term(w,0xc2cc40u,8,h); NEGW(y,DY_Y); W(z,DY_Z,w.record->u66.s66.f66w); W(x,DY_X,w.record->f6A);
    CW(w.x,0x5460); if((int16_t)w.x>0x5460) goto dive_upright; CW(w.x,0x1c20); if((int16_t)w.x<0x1c20) goto dive_upright;
    if(!((w.record->status & (1u << 4)) != 0)) { CW(w.z,0x3840); if((int16_t)w.z>0x3840) AP_WAIT(AP_AFTER_DIVE_PITCH); w.record->status |= (uint8_t)(1u << 4); }
    CW(w.z,0x960); if((int16_t)w.z<0x960) AP_WAIT(AP_AFTER_DIVE_PITCH); goto dive_level;
dive_upright:
    if(!((w.record->status & (1u << 4)) != 0)) { CW(w.z,0x3840); if((int16_t)w.z<0x3840) AP_WAIT(AP_AFTER_DIVE_PITCH); w.record->status |= (uint8_t)(1u << 4); }
    CW(w.z,0x6720); if((int16_t)w.z>=0x6720) AP_WAIT(AP_AFTER_DIVE_PITCH);
dive_level: L(y,DY_Y,0); AP_WAIT(AP_AFTER_DIVE_LEVEL);
begin_climb: w.record->status &= (uint8_t)~(1u << 4); (w.record->u04.s04.u04.s04.kind = 33); (w.record->f4C = 25);
climb_countdown: ((void)0); if(((int16_t)w.record->f4C)>0) goto hold_maneuver; (w.record->u04.s04.u04.s04.kind = 34);
climb:
    w=autopilot_table_term(w,0xc2cc40u,8,h); W(z,DY_Z,w.record->u66.s66.f66w); W(x,DY_X,w.record->f6A);
    CW(w.x,0x5460); if((int16_t)w.x>0x5460) goto climb_upright; CW(w.x,0x1c20); if((int16_t)w.x<0x1c20) goto climb_upright;
    if(!((w.record->status & (1u << 4)) != 0)) { CW(w.z,0x3840); if((int16_t)w.z<0x3840) AP_WAIT(AP_AFTER_CLIMB_PITCH); w.record->status |= (uint8_t)(1u << 4); }
    CW(w.z,0x6720); if((int16_t)w.z>0x6720) AP_WAIT(AP_AFTER_CLIMB_PITCH); goto climb_level;
climb_upright:
    if(!((w.record->status & (1u << 4)) != 0)) { CW(w.z,0x3840); if((int16_t)w.z>0x3840) AP_WAIT(AP_AFTER_CLIMB_PITCH); w.record->status |= (uint8_t)(1u << 4); }
    CW(w.z,0x960); if((int16_t)w.z<=0x960) AP_WAIT(AP_AFTER_CLIMB_PITCH);
climb_level: L(y,DY_Y,0); AP_WAIT(AP_AFTER_CLIMB_LEVEL);
finish_climb: w.record->status |= (uint8_t)(1u << 3); (w.record->u04.s04.u04.s04.kind = 22); goto reverse_pitch;
final_countdown: ((void)0); if(((int16_t)w.record->f4C)>0) goto hold_maneuver; (w.record->u04.s04.u04.s04.kind = 2);
simple_roll:
    L(x,DY_X,0); w=autopilot_table_term(w,0xc2cc56u,16,h); W(primary,DY_PRIMARY,0x1c20); W(detail,DY_DETAIL,0x5460); W(z,DY_Z,w.record->f6A);
    CW(w.z,0x3840); if((int16_t)w.z>=0x3840) W(primary,DY_PRIMARY,w.detail);
    CW(w.z,w.primary); if((int16_t)w.z>=(int16_t)w.primary) AW(x,DY_X,1);
    difference=(int16_t)w.z-(int16_t)w.primary; SW(z,DY_Z,w.primary); if(difference<0) NEGW(z,DY_Z);
    CW(w.z,0x4b0); if((int16_t)w.z<0x4b0) { (w.record->u04.s04.u04.s04.kind = 7); (w.record->f4C = 32); (w.record->controls &= 3); goto toggle_phase; }
if((uint16_t)w.x) NEGW(y,DY_Y); AP_WAIT(AP_AFTER_SIMPLE_ROLL);
wait_pitch:
    ((void)0); if(((int16_t)w.record->f4C)<0) goto reset_guidance;
    w=autopilot_table_term(w,0xc2cc40u,8,h); NEGW(y,DY_Y); AP_WAIT(AP_AFTER_WAIT_PITCH);
rate_roll:
    W(detail,DY_DETAIL,0x7080); SW(detail,DY_DETAIL,w.primary);
if(((int16_t)w.record->f4C)<0) goto release_guidance;
    L(x,DY_X,0); w=autopilot_table_term(w,0xc2cc56u,4,h); W(z,DY_Z,w.record->f6A);
    CW(w.z,0x3840); if((int16_t)w.z>=0x3840) W(primary,DY_PRIMARY,w.detail);
    CW(w.z,w.primary); if((int16_t)w.z>=(int16_t)w.primary) AW(x,DY_X,1);
    difference=(int16_t)w.z-(int16_t)w.primary; SW(z,DY_Z,w.primary); if(difference<0) NEGW(z,DY_Z);
    W(primary,DY_PRIMARY,0x1000); CW(w.z,w.rate_x); if((int16_t)w.z<(int16_t)w.rate_x) AP_WAIT(AP_AFTER_RATE_NEUTRAL);
if((uint16_t)w.x) NEGW(y,DY_Y); AP_WAIT(AP_AFTER_RATE_ROLL);
hold_maneuver: w.record->u00.s00.u02.s02.f03 |= (uint8_t)(1u << 4); goto toggle_phase;
reset_guidance:
    if(((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0)) { if(((int8_t)native_game_image.page.c4.vars.command_status_byte)>=0) goto begin_level_countdown; goto default_countdown; }
if(((int8_t)w.record->view_link)>=0) goto default_countdown;
    CB(w.record->view_link,255); if(w.record->view_link==255) goto default_countdown;
    CB(native_game_image.page.c4.vars.scene_dispatch_limit,2); if(((int8_t)native_game_image.page.c4.vars.scene_dispatch_limit)>2) { B(primary,DY_PRIMARY,w.record->f64); AND_B(primary,DY_PRIMARY,96); CB(w.primary,96); if((uint8_t)w.primary!=96) goto default_countdown; }
    B(primary,DY_PRIMARY,native_game_image.page.c4.vars.scene_dispatch_limit);
    if((int8_t)w.primary<=0) W(primary,DY_PRIMARY,75);
    else { SB(primary,DY_PRIMARY,1); if(!(uint8_t)w.primary) W(primary,DY_PRIMARY,37);
        else { SB(primary,DY_PRIMARY,1); W(primary,DY_PRIMARY,!(uint8_t)w.primary?18:4); } }
    (w.record->f4C = (uint16_t)w.primary); goto set_countdown_phase;
default_countdown: (w.record->f4C = 10);
set_countdown_phase: (w.record->u04.s04.u04.s04.kind = 6);
countdown_guidance:
    if(((w.record->status & (1u << 1)) != 0)) goto finished;
    if(((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0)) {
if(((int8_t)native_game_image.page.c4.vars.command_status_byte)<0) goto finished;
if(((int16_t)w.record->f4C)<0) goto start_bank; goto finished;
    }
if(((int16_t)w.record->f4C)<0) goto start_level;
    W(z,DY_Z,w.record->f6C); EL(z,DY_Z); ALL(z,DY_Z,6);
    if(((int32_t)w.record->f42)<0) { CL(w.z,((uint32_t)w.record->position_y)); if((int32_t)w.z<w.record->position_y) goto finished;
        native_game_image.page.c4.vars.error_code = (uint16_t)(60); AP_WAIT(AP_AFTER_FAULT); }
    NEGL(z,DY_Z); AL(z,DY_Z,0x800000); CL(w.z,((uint32_t)w.record->position_y)); if((int32_t)w.z<w.record->position_y) goto start_level; goto finished;
begin_level_countdown: (w.record->u04.s04.u04.s04.kind = 10); (w.record->f4C = native_game_image.page.c4.vars.text_always?36:60);
level_countdown: ((void)0); if(((int16_t)w.record->f4C)<0) goto release_guidance; goto finished;
release_guidance: (w.record->u04.s04.u04.s04.kind = 0); (w.record->controls &= 3); goto finished;
clear_control_flags: (w.record->f64 = 0);
finished:
    ((void)0); f->work=w; f->phase=AP_COMPLETE; return 1;
#undef AP_WAIT
}
static void steering_outputs(void *context,enum SteeringPhase phase,enum SteeringField field,
                             uint32_t value,uint32_t operand) {
    const DynamicsHooks *hooks=(const DynamicsHooks *)context;
    static const enum DynamicsPhase phases[]={DY_BYTE,DY_WORD,DY_LONG,DY_AND_BYTE,DY_OR_BYTE,
        DY_TEST_WORD,DY_COMPARE_BYTE,DY_COMPARE_WORD,DY_BIT_TEST,DY_STORE_BYTE};
    static const enum DynamicsValue fields[]={DY_PRIMARY,DY_DETAIL,DY_X,DY_Y};

}
/* The maneuver phase selects a game function. Results return as C values;
 * the optional observer only publishes temporary caller compatibility state. */
static int update_autopilot_steering(AutopilotFrame *frame,const DynamicsHooks *hooks) {
    RecordSteeringState state={frame->work.detail,frame->work.x,frame->work.y,frame->work.record};
    RecordSteeringHooks output={steering_outputs,(void *)hooks};
    switch(frame->phase) {
    case AP_AFTER_FAULT: case AP_AFTER_NORMALIZE: case AP_ORIGINAL_TRANSFER:
        return 0;
    case AP_AFTER_TURN:
        ((void)0);
        state=select_record_turn(state,&output); break;
    case AP_AFTER_PITCH: case AP_AFTER_WAIT_PITCH:
        ((void)0);
        state=select_record_pitch(state,&output); break;
    case AP_AFTER_SIMPLE_ROLL: case AP_AFTER_RATE_ROLL: case AP_AFTER_BANK_ROLL:
    case AP_AFTER_LEVEL_ROLL: case AP_AFTER_COMBINED_ROLL: case AP_AFTER_REVERSE_ROLL:
        ((void)0);
        state=select_record_roll(state,&output); break;
    case AP_AFTER_RATE_NEUTRAL:
        ((void)0);
        state=select_record_neutral(state,&output); break;
    case AP_AFTER_COMBINED_PITCH:
        ((void)0);
        state=select_record_pitch_preserving_controls(state,&output); break;
    case AP_AFTER_LOOP_PITCH: case AP_AFTER_LOOP_LEVEL: case AP_AFTER_PITCH_ARC:
    case AP_AFTER_REVERSE_PITCH: case AP_AFTER_DIVE_PITCH: case AP_AFTER_DIVE_LEVEL:
    case AP_AFTER_CLIMB_PITCH: case AP_AFTER_CLIMB_LEVEL:
        ((void)0);
        state=select_record_pitch_branch(state,&output); break;
    default: abort();
    }

    frame->work.detail=state.controls; frame->work.x=state.selection; frame->work.y=state.turn;
    return 1;
}
static void normalization_outputs(void *context,enum FixedNormalizationPhase phase,const NormalizedVectorState *s) {
    const DynamicsHooks *hooks=(const DynamicsHooks *)context;
    if(phase==FIXED_NORMALIZE_ENTER) ((void)0);
    else if(phase==FIXED_MAGNITUDE_ENTER) ((void)0);
    else {

        if(s->rounding_valid) ((void)0);

    }
}
static void update_autopilot_direction(AutopilotFrame *frame,const DynamicsHooks *hooks) {
    DynamicsState *w=&frame->work;
    NormalizedVectorState state={w->primary,w->detail,w->x,w->y,w->z,w->rate_x,w->rate_y,w->rate_z,0,0};
    state=normalize_record_vector(state,normalization_outputs,(void *)hooks);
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
