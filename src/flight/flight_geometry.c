#include "math/integer.h"
/* Complete source history, zone exit, candidate scan and triangle consumers.
 * The original instructions and children, not a physics model, are authority. */
#include "flight/flight_geometry.h"
#include "flight/frame_layouts.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
static GeometryState consume(const GeometryHooks *h,enum GeometryChild child) {
    if(h && h->consume) return h->consume(h->context,child); abort();
}
static GeometryState restored(const GeometryHooks *h,GeometryState w) {
    return h && h->restored?h->restored(h->context):w;
}
static uint32_t low_word(uint32_t old,uint16_t v) { return (old&0xffff0000u)|v; }
static uint32_t low_byte(uint32_t old,uint8_t v) { return (old&0xffffff00u)|v; }
static uint32_t sign_word(uint32_t v) { return (uint32_t)(int32_t)(int16_t)v; }
static uint32_t swapped(uint32_t v) { return (v<<16)|(v>>16); }
static uint32_t asr_long(uint32_t v,unsigned n) { n&=63; return (uint32_t)((int32_t)v>>(n<32?n:31)); }
static uint16_t asr_word(uint32_t v,unsigned n) { n&=63; return (uint16_t)((int16_t)v>>(n<16?n:15)); }
static gaddr indexed(gaddr base,uint32_t offset) { return base+sign_word(offset); }
static void byte(const GeometryHooks *h,gaddr a,uint8_t v) { GAME_BYTE(a) = v; }
static void word(const GeometryHooks *h,gaddr a,uint16_t v) { GAME_WORD(a) = v; }
static void longword(const GeometryHooks *h,gaddr a,uint32_t v) { GAME_LONG(a) = v; }
static int test_byte(const GeometryHooks *h,gaddr a) { uint8_t v=GAME_BYTE(a); return v!=0; }
static int test_word(const GeometryHooks *h,gaddr a) { uint16_t v=GAME_WORD(a); return v!=0; }
static int bit(const GeometryHooks *h,gaddr a,unsigned b) { uint8_t v=GAME_BYTE(a); b&=7; return (v&(1u<<b))!=0; }
static int change_bit(const GeometryHooks *h, Shape_b0 *a, unsigned b, int set) {
    uint8_t old=a->b0; b&=7; a->b0 = set?(uint8_t)(old|(1u<<b)):(uint8_t)(old&~(1u<<b));
return (old&(1u<<b))!=0;
}
static void and_byte(const GeometryHooks *h,gaddr a,uint8_t mask) { byte(h,a,GAME_BYTE(a)&mask); }
static void and_word(const GeometryHooks *h,gaddr a,uint16_t mask) { word(h,a,GAME_WORD(a)&mask); }
static void or_byte(const GeometryHooks *h,gaddr a,uint8_t mask) { byte(h,a,GAME_BYTE(a)|mask); }
static void or_word(const GeometryHooks *h,gaddr a,uint16_t mask) { word(h,a,GAME_WORD(a)|mask); }
static void or_long(const GeometryHooks *h,gaddr a,uint32_t mask) { longword(h,a,GAME_LONG(a)|mask); }
static void add_byte(const GeometryHooks *h,gaddr a,uint8_t v) { uint8_t old=GAME_BYTE(a); GAME_BYTE(a) = (uint8_t)(old+v); }
static void add_word(const GeometryHooks *h,gaddr a,uint16_t v) { uint16_t old=GAME_WORD(a); GAME_WORD(a) = (uint16_t)(old+v); }
static void add_long(const GeometryHooks *h,gaddr a,uint32_t v) { uint32_t old=GAME_LONG(a); GAME_LONG(a) = old+v; }
static int32_t sub_word(const GeometryHooks *h,gaddr a,uint16_t v) { uint16_t old=GAME_WORD(a); GAME_WORD(a) = (uint16_t)(old-v); return (int32_t)(int16_t)old-(int16_t)v; }
static void sub_long(const GeometryHooks *h,gaddr a,uint32_t v) { uint32_t old=GAME_LONG(a); GAME_LONG(a) = old-v; }
#define B(f,id,v) do { w.f=low_byte(w.f,(uint8_t)(v)); } while(0)
#define W(f,id,v) do { w.f=low_word(w.f,(uint16_t)(v)); } while(0)
#define L(f,id,v) do { w.f=(uint32_t)(v); } while(0)
#define P(f,id,v) do { w.f=(gaddr)(v); } while(0)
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
static int decrement(uint32_t *v,enum GeometryValue id,const GeometryHooks *h) {
    *v=low_word(*v,(uint16_t)(*v-1)); return (uint16_t)*v!=0xffff;
}
static void load_words(GeometryState *w,gaddr a,uint16_t mask,int advance,const GeometryHooks *h) {
    uint32_t *values[]={&w->primary,&w->detail,&w->x,&w->y,&w->z,&w->rate_x,&w->rate_y,&w->rate_z};
    unsigned i; gaddr next=a;
    for(i=0;i<8;++i) if(mask&(1u<<i)) { *values[i]=sign_word(GAME_WORD(next)); next+=2; }

    if(advance==2) w->geometry=next; else if(advance==4) w->table=next;
    if(advance>=0) ((void)0);
}
static void load_longs(GeometryState *w,gaddr a,uint16_t mask,const GeometryHooks *h) {
    uint32_t *values[]={&w->primary,&w->detail,&w->x,&w->y,&w->z,&w->rate_x,&w->rate_y,&w->rate_z}; unsigned i; gaddr next=a;
    for(i=0;i<8;++i) if(mask&(1u<<i)) { *values[i]=GAME_LONG(next); next+=4; }
}
static void store_values(GeometryState w,gaddr a,uint16_t mask,int wide,const GeometryHooks *h) {
    uint32_t values[]={w.primary,w.detail,w.x,w.y,w.z,w.rate_x,w.rate_y,w.rate_z}; unsigned i; gaddr next=a;
    for(i=0;i<8;++i) if(mask&(1u<<i)) {
        Shape_w0_l0 *next_ref = GAME_REF(Shape_w0_l0, next);
        if(wide) next_ref->u00.l0 = values[i]; else next_ref->u00.w0 = (uint16_t)values[i]; next+=wide?4:2; }

}

#define NEGB(f,id) do { w.f=low_byte(w.f,(uint8_t)(0u-w.f)); } while(0)

int advance_record_zone_exit(ZoneExitFrame *f,const GeometryHooks *h) {
    GeometryState w=f->work;
    if(f->phase==ZONE_AFTER_FAULT || f->phase==ZONE_COMPLETE) goto finished;
    if(f->phase==ZONE_AFTER_PLACE) { byte(h,w.root+56,255); goto finished; }
    int outside;
    P(root,FG_ROOT,0xc46184u); W(primary,FG_PRIMARY,native_game_image.page.c4.vars.u59B4.stream_mode); ALW(primary,FG_PRIMARY,8); AW(primary,FG_PRIMARY,w.primary);
    if(!(uint16_t)w.primary) goto finished;
    P(root,FG_ROOT,indexed(w.root,w.primary)); B(rate_x,FG_RATE_X,CONTROL_RECORD(w.root)->f62); AND_B(rate_x,FG_RATE_X,240); CB(w.rate_x,16);
    if((uint8_t)w.rate_x!=16) goto finished; CB(CONTROL_RECORD(w.root)->u04.s04.u04.s04.kind,8); if(CONTROL_RECORD(w.root)->u04.s04.u04.s04.kind==8) goto finished;
    B(primary,FG_PRIMARY,CONTROL_RECORD(w.root)->zone); if((int8_t)w.primary<0) goto finished;
    { int32_t zone=(int8_t)w.primary-1; SB(primary,FG_PRIMARY,1); if(zone<0) { word(h,0xc4599eu,30); f->work=w; f->phase=ZONE_AFTER_FAULT; return 0; } }
    EW(primary,FG_PRIMARY); AW(primary,FG_PRIMARY,w.primary); AW(primary,FG_PRIMARY,w.primary);
    W(rate_x,FG_RATE_X,CONTROL_RECORD(w.root)->u04.s04.u06.s06.u06.cell_x); W(rate_y,FG_RATE_Y,CONTROL_RECORD(w.root)->u04.s04.u06.s06.u08.cell_z);
    P(scene,FG_SCENE,indexed(0xc29720u,w.primary)); P(scene,FG_SCENE,GAME_REF(ControlRecord, w.scene)->u00.f00l); load_words(&w,w.scene,0x1e,-1,h); P(scene,FG_SCENE,w.scene+8);
    CW(w.rate_x,w.detail); outside=(int16_t)w.rate_x<(int16_t)w.detail;
    if(!outside) { CW(w.rate_x,w.x); outside=(int16_t)w.rate_x>(int16_t)w.x; }
    if(!outside) { CW(w.rate_y,w.y); outside=(int16_t)w.rate_y<(int16_t)w.y; }
    if(!outside) { CW(w.rate_y,w.z); outside=(int16_t)w.rate_y>(int16_t)w.z; }
    if(!outside) { CB(CONTROL_RECORD(w.root)->f7A,5); if(CONTROL_RECORD(w.root)->f7A!=5) goto finished; }
    W(primary,FG_PRIMARY,GAME_REF(ControlRecord, w.scene)->u00.s00.u00.head); P(scene,FG_SCENE,w.scene+2);
    { int32_t count=(int16_t)w.primary-1; SW(primary,FG_PRIMARY,1); if(count<0) goto finished; }
    do {
        P(scene,FG_SCENE,w.scene+4); W(detail,FG_DETAIL,GAME_REF(ControlRecord, w.scene)->u00.s00.u00.head); P(scene,FG_SCENE,w.scene+2);
        W(x,FG_X,GAME_REF(ControlRecord, w.scene)->u00.s00.u00.head); P(scene,FG_SCENE,w.scene+4);
        P(table,FG_TABLE,0xc295e0u); P(table,FG_TABLE,indexed(w.table,GAME_REF(Shape_b0_w0_l0, indexed(w.table,w.x))->u00.s00.u00.w0));
        load_words(&w,w.table,0x7c,4,h); AND_W(detail,FG_DETAIL,127); CW(w.detail,native_game_image.page.c4.vars.u59B4.stream_mode);
        if((uint16_t)w.detail!=native_game_image.page.c4.vars.u59B4.stream_mode) continue;
        if(!outside) goto finished;
        CB(CONTROL_RECORD(w.root)->f7A,3);
        if(CONTROL_RECORD(w.root)->f7A==3) byte(h,w.root+122,5);
        else { CB(CONTROL_RECORD(w.root)->f7A,4); if(CONTROL_RECORD(w.root)->f7A==4) byte(h,w.root+122,5); }
        and_word(h,w.root,0xfffe); f->work=w; f->phase=ZONE_AFTER_PLACE; return 0;
    } while(decrement(&w.primary,FG_PRIMARY,h));
finished:
    f->work=w; f->phase=ZONE_COMPLETE; return 1;
}

/* Each cube component uses the source's SUB/BLT absolute-value route, including
 * signed overflow. Later components remain untouched when an earlier one exits. */
static GeometryState candidate_cube(GeometryState w,uint32_t bound,const GeometryHooks *h) {
    int32_t difference;
    difference=native_sub_sign32((int32_t)w.rate_x,(int32_t)w.x); SL(rate_x,FG_RATE_X,w.x); if(difference<0) NEGL(rate_x,FG_RATE_X);
    CL(w.rate_x,bound); if((int32_t)w.rate_x>(int32_t)bound) { w.child_equal=0; return w; }
    difference=native_sub_sign32((int32_t)w.rate_y,(int32_t)w.y); SL(rate_y,FG_RATE_Y,w.y); if(difference<0) NEGL(rate_y,FG_RATE_Y);
    CL(w.rate_y,bound); if((int32_t)w.rate_y>(int32_t)bound) { w.child_equal=0; return w; }
    difference=native_sub_sign32((int32_t)w.rate_z,(int32_t)w.z); SL(rate_z,FG_RATE_Z,w.z); if(difference<0) NEGL(rate_z,FG_RATE_Z);
    CL(w.rate_z,bound); w.child_equal=(int32_t)w.rate_z<=(int32_t)bound; return w;
}
static GeometryState candidate_edge_line(GeometryState w,const GeometryHooks *h) {
    W(rate_y,FG_RATE_Y,GAME_REF(Shape_b0_w0_l0, indexed(w.scene,w.primary))->u00.s00.u00.w0); W(rate_z,FG_RATE_Z,GAME_REF(Shape_b0_w0_l0, indexed(w.scene+4,w.primary))->u00.s00.u00.w0);
    SW(rate_y,FG_RATE_Y,GAME_REF(Shape_b0_w0_l0, indexed(w.scene,w.detail))->u00.s00.u00.w0); SW(rate_z,FG_RATE_Z,GAME_REF(Shape_b0_w0_l0, indexed(w.scene+4,w.detail))->u00.s00.u00.w0); NEGW(rate_z,FG_RATE_Z);
    W(x,FG_X,w.rate_y); W(y,FG_Y,w.rate_z); return w;
}
static GeometryState candidate_relative_edge_point(GeometryState w,gaddr frame,const GeometryHooks *h) {
    CandidateRelativeEdgePointFrame *frame_ref = GAME_REF(CandidateRelativeEdgePointFrame, (frame) - 90u);
    W(detail,FG_DETAIL,frame_ref->l5A); ASW(z,FG_Z,w.detail); ASW(rate_x,FG_RATE_X,w.detail);
    ControlRecord *scene_ref = GAME_REF(ControlRecord, w.scene);
    AW(z,FG_Z,((uint16_t)scene_ref->u0A.s0A.x_fraction)); AW(rate_x,FG_RATE_X,((uint16_t)scene_ref->z_fraction));
    SW(z,FG_Z,w.geometry); SW(rate_x,FG_RATE_X,frame_ref->l42); return w;
}
static GeometryState candidate_plane_dot(GeometryState w,const GeometryHooks *h) {
    int32_t sum;
    P(root,FG_ROOT,w.root+6); L(y,FG_Y,w.primary); L(z,FG_Z,w.detail); L(rate_x,FG_RATE_X,w.x);
    W(rate_y,FG_RATE_Y,GAME_WORD(CONTROL_ADDR(w.record))); PR(FG_RECORD,CONTROL_ADDR(w.record)+2); EL(rate_y,FG_RATE_Y); SL(y,FG_Y,w.rate_y);
    SW(z,FG_Z,GAME_WORD(CONTROL_ADDR(w.record))); PR(FG_RECORD,CONTROL_ADDR(w.record)+2); W(rate_y,FG_RATE_Y,GAME_WORD(CONTROL_ADDR(w.record))); PR(FG_RECORD,CONTROL_ADDR(w.record)+2); EL(rate_y,FG_RATE_Y); SL(rate_x,FG_RATE_X,w.rate_y);
    load_words(&w,w.root,0xc0,-1,h); P(root,FG_ROOT,w.root+4); MUL(rate_y,FG_RATE_Y,w.y); MUL(rate_z,FG_RATE_Z,w.z); AL(rate_z,FG_RATE_Z,w.rate_y);
    W(rate_y,FG_RATE_Y,GAME_WORD(w.root)); P(root,FG_ROOT,w.root+2); MUL(rate_y,FG_RATE_Y,w.rate_x);
    sum=native_add_sign32((int32_t)w.rate_z,(int32_t)w.rate_y); AL(rate_z,FG_RATE_Z,w.rate_y); w.child_equal=sum>=0; return w;
}
static GeometryState candidate_plane_run(GeometryState w,gaddr frame,const GeometryHooks *h) {
    for(;;) {
        int32_t remaining;
        w=candidate_plane_dot(w,h); if(w.child_equal) return w;
        remaining=sub_word(h,frame-30,1); if(remaining<=0 || !GAME_REF(CandidatePlaneRunFrame, (frame) - 30u)->l1E) return w;
    }
}
static GeometryState candidate_special_point(GeometryState w,gaddr frame,gaddr offset,const GeometryHooks *h) {
    CandidateSpecialPointFrame *frame_ref = GAME_REF(CandidateSpecialPointFrame, (frame) - 60u);
    P(root,FG_ROOT,w.geometry+14); PR(FG_RECORD,w.table+14); word(h,frame-30,GAME_WORD(w.root)); P(root,FG_ROOT,w.root+2);
    B(y,FG_Y,CONTROL_RECORD(w.scene)->detail_shift); AND_W(y,FG_Y,15);
    W(primary,FG_PRIMARY,rd_u16(GAME_ADDR(ControlRecord, w.scene, u00.s00.u00.head) + offset)); W(detail,FG_DETAIL,rd_u16(GAME_ADDR(ControlRecord, w.scene, u00.s00.u00.head) + offset + 2)); W(x,FG_X,rd_u16(GAME_ADDR(ControlRecord, w.scene, u00.s00.u00.head) + offset + 4));
    ASW(primary,FG_PRIMARY,w.y); ASW(detail,FG_DETAIL,w.y); ASW(x,FG_X,w.y); EL(detail,FG_DETAIL);
    AW(primary,FG_PRIMARY,((uint16_t)CONTROL_RECORD(w.scene)->u0A.s0A.x_fraction)); AL(detail,FG_DETAIL,((uint32_t)CONTROL_RECORD(w.scene)->height)); AW(x,FG_X,((uint16_t)CONTROL_RECORD(w.scene)->z_fraction));
    EL(primary,FG_PRIMARY); EL(x,FG_X); AL(primary,FG_PRIMARY,frame_ref->l38); AL(x,FG_X,frame_ref->l3C); return candidate_plane_run(w,frame,h);
}

