#include "math/integer.h"
/* Original motion projection, slot publication and collision helpers.
 * Source: sealed C26322/C26352/C26C72/C26CC0/C26D8A owners. */
#include "flight/flight_motion_helpers.h"
#include "render/plane_tests.h"
#include "flight/simulation_time.h"
#include "flight/frame_layouts.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"
static uint32_t low_word(uint32_t old,uint16_t v) { return (old&0xffff0000u)|v; }
static uint32_t low_byte(uint32_t old,uint8_t v) { return (old&0xffffff00u)|v; }
static uint32_t sign_word(uint32_t v) { return (uint32_t)(int32_t)(int16_t)v; }
static uint32_t asr_long(uint32_t v,unsigned n) { n&=63; return (uint32_t)((int32_t)v>>(n<32?n:31)); }
static uint16_t asr_word(uint32_t v,unsigned n) { n&=63; return (uint16_t)((int16_t)v>>(n<16?n:15)); }
static uint8_t *indexed(const uint8_t *base,uint32_t offset) { return (uint8_t *)base+(int32_t)sign_word(offset); }
static uint16_t word_ref(const uint8_t *at) { return (uint16_t)*(const GameWord *)at; }
static uint32_t long_ref(const uint8_t *at) { return *(const GameLong *)at; }
static void store_byte(const MotionHooks *h,uint8_t *a,uint8_t v) { *a = v; }
static void store_word(const MotionHooks *h,uint16_t *a,uint16_t v) { *a = v; }
static void store_long(const MotionHooks *h,uint32_t *a,uint32_t v) { *a = v; }
/* C26322/C26C72 project points onto a collision plane. Corrections are
 * geometric offsets, not rates to multiply by the timestep. */
static void add_projection(const MotionHooks *h,uint32_t *a,uint32_t v) {
    *a += v;
}
static void load_position(MotionState *w,const void *a,const MotionHooks *h) {
    const Point3L *a_ref = a;
    w->x=a_ref->x; w->y=a_ref->y; w->z=a_ref->z;
}
static void load_normal(MotionState *w,const void *a,const MotionHooks *h) {
    const Point3 *a_ref = a;
    w->x=sign_word(((uint16_t)a_ref->u00.s00.x)); w->y=sign_word(((uint16_t)a_ref->u00.s00.y)); w->z=sign_word(((uint16_t)a_ref->z));

}
static void load_vector(MotionState *w,const void *a,const MotionHooks *h) {
    const Point3 *a_ref = a;
    w->nx=sign_word(((uint16_t)a_ref->u00.s00.x)); w->ny=sign_word(((uint16_t)a_ref->u00.s00.y)); w->nz=sign_word(((uint16_t)a_ref->z));

}
#define B(f,id,v) do { w.f=low_byte(w.f,(uint8_t)(v)); } while(0)
#define W(f,id,v) do { w.f=low_word(w.f,(uint16_t)(v)); } while(0)
#define L(f,id,v) do { w.f=(uint32_t)(v); } while(0)
#define PT(f,id,v) do { w.f=((uint8_t *)(uintptr_t)(v)); } while(0)
#define PTB(f,id,v) do { w.f=((uint8_t *)(uintptr_t)(v)); } while(0)
#define PS(f,id,v) do { w.f=((uint8_t *)(uintptr_t)(v)); } while(0)
#define PF(f,id,v) do { w.f=((Point3 *)(uintptr_t)(v)); } while(0)
#define AW(f,id,v) do { uint16_t n_=(uint16_t)(v); w.f=low_word(w.f,(uint16_t)(w.f+n_)); } while(0)
#define AL(f,id,v) do { uint32_t n_=(uint32_t)(v); w.f+=n_; } while(0)
#define SW(f,id,v) do { uint16_t n_=(uint16_t)(v); w.f=low_word(w.f,(uint16_t)(w.f-n_)); } while(0)
#define SL(f,id,v) do { uint32_t n_=(uint32_t)(v); w.f-=n_; } while(0)
#define ANDW(f,id,v) do { w.f=low_word(w.f,(uint16_t)(w.f&(v))); } while(0)
#define EW(f,id) do { w.f=low_word(w.f,(uint16_t)(int16_t)(int8_t)w.f); } while(0)
#define EL(f,id) do { w.f=sign_word(w.f); } while(0)
#define ASW(f,id,n) do { unsigned n_=(unsigned)(n); w.f=low_word(w.f,asr_word(w.f,n_)); } while(0)
#define ASL(f,id,n) do { w.f=asr_long(w.f,n); } while(0)
#define ALW(f,id,n) do { w.f=low_word(w.f,(uint16_t)(w.f<<(n))); } while(0)
#define ALL(f,id,n) do { w.f<<=(n); } while(0)
#define LSL(f,id,n) do { w.f>>=(n); } while(0)
#define NEG(f,id) do { w.f=low_word(w.f,(uint16_t)(0u-w.f)); } while(0)
#define MUL(f,id,v) do { uint16_t n_=(uint16_t)(v); w.f=(uint32_t)((int32_t)(int16_t)w.f*(int32_t)(int16_t)n_); } while(0)
#define CW(a,b) ((void)0)
#define CL(a,b) ((void)0)
static uint32_t divided(uint32_t value,int16_t divisor) {
    int32_t quotient,remainder;
    if(value==0x80000000u && divisor==-1) return 0;
    quotient=(int32_t)value/divisor; remainder=(int32_t)value%divisor;
    return quotient==(int16_t)quotient?((uint32_t)(uint16_t)remainder<<16)|(uint16_t)quotient:value;
}
static MotionState divide_projection(MotionState w,unsigned first_site,const MotionHooks *h) {
    if(!(uint16_t)w.selector) {
        if(!h || !h->divide_exception) abort(); w=h->divide_exception(h->context,first_site);
    } else {
        uint16_t divisor=(uint16_t)w.selector; w.value=divided(w.value,(int16_t)divisor);

    }
    if(!(uint16_t)w.selector) {
        if(!h || !h->divide_exception) abort(); w=h->divide_exception(h->context,first_site+1);
    } else {
        uint16_t divisor=(uint16_t)w.selector; w.x=divided(w.x,(int16_t)divisor);

    }
    MUL(value,MH_VALUE,w.y); MUL(x,MH_X,w.y); ASL(value,MH_VALUE,4); ASL(x,MH_X,4); return w;
}
MotionState project_record_motion(MotionState w,const MotionHooks *h) {
    L(value,MH_VALUE,w.nx); L(selector,MH_SELECTOR,w.ny); L(x,MH_X,w.nz); ASL(selector,MH_SELECTOR,8);
    if(!w.selector) return w;
    L(y,MH_Y,((uint32_t)w.record->position_y)); ASL(y,MH_Y,8); NEG(y,MH_Y); ALL(value,MH_VALUE,4); ALL(x,MH_X,4);
    w=divide_projection(w,0,h);
    add_projection(h,((uint32_t *)((uint8_t *)w.record+20)),w.value); store_long(h,((uint32_t *)((uint8_t *)w.record+24)),0); add_projection(h,((uint32_t *)((uint8_t *)w.record+28)),w.x);
    return w;
}
void project_scene_motion(MotionState w, ProjectSceneMotionFrame *frame, const MotionHooks *h) {
    L(value,MH_VALUE,frame->f08); ALW(value,MH_VALUE,6); PS(scene,MH_SCENE,((uint8_t *)&native_game_image.page.c4.vars.slot_table)); w.scene+=(int32_t)sign_word(w.value);
    const uint8_t *scene_ref = w.scene;
    w.value=((uint32_t)long_ref(scene_ref + 12)); w.selector=((uint32_t)long_ref(scene_ref + 16)); w.x=((uint32_t)long_ref(scene_ref + 20));
ASL(selector,MH_SELECTOR,8);
    if(w.selector) {
        L(y,MH_Y,((uint32_t)long_ref(scene_ref + 4))); ASL(y,MH_Y,8); NEG(y,MH_Y); ALL(value,MH_VALUE,4); ALL(x,MH_X,4);
        w=divide_projection(w,2,h);
        add_projection(h,((uint32_t *)w.scene),w.value); store_long(h,((uint32_t *)(w.scene+4)),0); add_projection(h,((uint32_t *)(w.scene+8)),w.x);
        ASL(value,MH_VALUE,8); ASL(x,MH_X,8);
    }
    L(value,MH_VALUE,0);
}
void publish_motion_slot(MotionState w,const MotionHooks *h) {
    unsigned slot;
    PTB(table,MH_TABLE,((uint8_t *)&native_game_image.page.c4.vars.u8184.workspace_records_word)); L(value,MH_VALUE,15);
    for(slot=0;slot<16;++slot) {
        uint8_t flags=((uint8_t)w.table[1]);
        if(!(flags&64)) {
            uint32_t values[8]; unsigned i;
            for(i=0;i<8;++i) values[i]=((LongTable *)w.record)->l[i];
            w.x=values[0]; w.y=values[1]; w.z=values[2]; w.nx=values[3]; w.ny=values[4]; w.nz=values[5]; w.root=((uint8_t *)(uintptr_t)(values[6])); w.face=(Point3 *)(uintptr_t)values[7];

            for(i=0;i<8;++i) (*(GameLong *)(w.table + (4*i)) = (values[i]));
            store_word(h,((uint16_t *)(w.table)),64); store_word(h,((uint16_t *)(w.table+4)),127);

            if(!(uint16_t)w.selector) {
                L(selector,MH_SELECTOR,18);
                if(w.value&1) L(selector,MH_SELECTOR,19);
            }
            store_word(h,((uint16_t *)(w.table+2)),(uint16_t)w.selector); store_byte(h,&native_game_image.page.c4.vars.update_mask,255); return;
        }
        w.table+=32; w.value=low_word(w.value,(uint16_t)(w.value-1));

    }
}
static MotionState component_table(MotionState w,uint8_t *address,const MotionHooks *h) {
    w.table=address; PF(face,MH_FACE,*(uint32_t *)w.table); w.table+=4;
    W(nz,MH_NZ,((uint16_t)w.face->u00.s00.y)); AW(nz,MH_NZ,164); return w;
}
/* The detail shift and the eye height the original kept in its frame (-90 and -66). */
static MotionState component_faces(MotionState w,int16_t shift,int16_t eye_z,const MotionHooks *h,int upper) {
    if(h && h->consume_face) return h->consume_face(h->context,upper);
    /* C27456: consume the actual pointer stream and original plane-side
     * predicate. Only its result and stream cursor are live on return here. */
    StreamPtr faces=w.table;
    w.nz=(uint32_t)faces_all_behind(&faces, ((ControlRecord *)w.scene), shift, (int16_t)w.ref_x, (int32_t)w.ref_y, eye_z);
    w.table=(uint8_t *)faces;
    w.child_equal=w.nz==0;return w;
}
MotionState test_component_motion(MotionState w,const MotionHooks *h) {
    uint8_t code; int hit=0; uint16_t shift,eye_z;
    uint8_t *const saved_scene=w.scene;
    Point3 *const saved_face=w.face;
load_position(&w,w.scene,h);
    LSL(x,MH_X,8); LSL(y,MH_Y,8); LSL(z,MH_Z,8);
    w.ref_x=(int32_t)sign_word(w.x); w.ref_y=(int32_t)w.y; eye_z=(uint16_t)w.z;
    PS(scene,MH_SCENE,((uint8_t *)&native_game_image.page.c4.vars.control_records)); W(value,MH_VALUE,native_game_image.page.c4.vars.script_record_02); ALW(value,MH_VALUE,8); AW(value,MH_VALUE,w.value); w.scene+=(int32_t)sign_word(w.value);
    code=((ControlRecord *)w.scene)->f62;
    w=component_table(w,((code==32) ? (uint8_t *)((uint8_t *)&native_game_image.at_C39168.at[0]) : (uint8_t *)((uint8_t *)&native_game_image.at_C39E48.at[0])),h);
    B(x,MH_X,((ControlRecord *)w.scene)->detail_shift); ANDW(x,MH_X,15); shift=(uint16_t)w.x;
    W(z,MH_Z,word_ref(indexed(w.scene+2,w.nz))); ASW(z,MH_Z,w.x); CW(w.y,w.z);
    if((int16_t)w.y<(int16_t)w.z) {
        for(;;) {
            uint16_t marker=word_ref(w.table); if((int16_t)marker<0) break;
            w=component_faces(w,(int16_t)shift,(int16_t)eye_z,h,0);
            if(!w.child_equal) { hit=1; break; }
        }
    } else {
        code=((ControlRecord *)w.scene)->f62;
        w=component_table(w,((code==32) ? (uint8_t *)((uint8_t *)&native_game_image.at_C391E4.at[0]) : (uint8_t *)((uint8_t *)&native_game_image.at_C39E68.at[0])),h);
        W(z,MH_Z,word_ref(indexed(w.scene+2,w.nz))); EL(z,MH_Z); CL(w.z,w.ref_y);
        if((int32_t)w.z<w.ref_y) {
            w.table+=18; PF(face,MH_FACE,long_ref(w.table)); w.table+=4;
            W(nz,MH_NZ,((uint16_t)w.face->u00.s00.y)); AW(nz,MH_NZ,164);
            W(z,MH_Z,word_ref(indexed(w.scene+2,w.nz))); EL(z,MH_Z); CL(w.z,w.ref_y);
            if((int32_t)w.z<w.ref_y) goto done;
        }
        w=component_faces(w,(int16_t)shift,(int16_t)eye_z,h,1); hit=!w.child_equal;
    }
done:
    L(nz,MH_NZ,hit);
    w.scene=saved_scene;w.face=saved_face;return w;
}
MotionState test_face_motion(MotionState w,const MotionHooks *h) {
    uint32_t old; int hit=0; int32_t signed_sum; uint16_t shift;
    uint8_t *const saved_scene=w.scene;
    Point3 *const saved_face=w.face;
load_position(&w,w.scene,h);
    LSL(x,MH_X,8); LSL(y,MH_Y,8); LSL(z,MH_Z,8);
    w.ref_x=(int32_t)sign_word(w.x); w.ref_y=(int32_t)w.y; w.ref_z=(int32_t)sign_word(w.z);
    PT(root,MH_ROOT,((uint8_t *)&native_game_image.page.c4.vars.control_records)); W(value,MH_VALUE,native_game_image.page.c4.vars.script_record_02); ALW(value,MH_VALUE,8); AW(value,MH_VALUE,w.value); w.root=indexed(w.root,w.value);
    PS(scene,MH_SCENE,((uint8_t *)&native_game_image.at_C38B34.at[0])); B(value,MH_VALUE,((ControlRecord *)w.root)->f7B); if((int8_t)w.value<0) goto done;
    B(x,MH_X,((ControlRecord *)w.root)->detail_shift); ANDW(x,MH_X,15);
    w.value=low_byte(w.value,(uint8_t)w.value>>4); ANDW(value,MH_VALUE,15);
    old=w.x; SW(x,MH_X,w.value); if((int16_t)old<(int16_t)w.value) L(x,MH_X,0);
    shift=(uint16_t)w.x;
    B(value,MH_VALUE,((ControlRecord *)w.root)->f7B); ANDW(value,MH_VALUE,15); EW(value,MH_VALUE); AW(value,MH_VALUE,w.value); AW(value,MH_VALUE,w.value);
    PS(scene,MH_SCENE,long_ref(indexed(w.scene,w.value)));
    for(;;) {
        uint8_t *a=w.scene; load_normal(&w,a,h); w.scene=a+6;
        old=w.x; w.x&=~0x8000u;
        if(old&0x8000u) { hit=1; break; }
        W(value,MH_VALUE,164); AW(x,MH_X,w.value); AW(y,MH_Y,w.value); AW(z,MH_Z,w.value);
        old=w.x; w.x&=~0x4000u;
        w.face=(Point3 *)indexed(w.root,w.x);
        if(!(old&0x4000u)) {
            load_vector(&w,indexed(w.root,w.z),h);
            const Point3 *normal=(const Point3 *)indexed(w.root,w.y);
            SW(nx,MH_NX,normal->u00.s00.x); SW(ny,MH_NY,normal->u00.s00.y); SW(nz,MH_NZ,normal->z);
        } else {
            /* load_normal and load_vector only write the x/y/z and nx/ny/nz registers, so w.face holds still */
            const Point3 *face=w.face;
            W(value,MH_VALUE,w.z); load_normal(&w,indexed(w.root,w.y),h);
            SW(x,MH_X,((uint16_t)face->u00.s00.x)); SW(y,MH_Y,((uint16_t)face->u00.s00.y)); SW(z,MH_Z,((uint16_t)face->z));
            load_vector(&w,indexed(w.root,w.value),h);
            SW(nx,MH_NX,((uint16_t)face->u00.s00.x)); SW(ny,MH_NY,((uint16_t)face->u00.s00.y)); SW(nz,MH_NZ,((uint16_t)face->z));
            W(value,MH_VALUE,w.z); W(selector,MH_SELECTOR,w.nz);
            MUL(nz,MH_NZ,w.y); MUL(z,MH_Z,w.ny); SL(nz,MH_NZ,w.z); LSL(nz,MH_NZ,4);
            MUL(value,MH_VALUE,w.nx); MUL(selector,MH_SELECTOR,w.x); SL(value,MH_VALUE,w.selector); LSL(value,MH_VALUE,4);
            MUL(ny,MH_NY,w.x); MUL(nx,MH_NX,w.y); SL(ny,MH_NY,w.nx); LSL(ny,MH_NY,4);
            W(nx,MH_NX,w.nz); W(nz,MH_NZ,w.ny); W(ny,MH_NY,w.value);
        }
        load_normal(&w,w.face,h); W(value,MH_VALUE,shift);
        ASW(x,MH_X,w.value); ASW(y,MH_Y,w.value); ASW(z,MH_Z,w.value); EL(y,MH_Y);
        AW(x,MH_X,((uint16_t)((ControlRecord *)w.root)->u0A.s0A.x_fraction)); AL(y,MH_Y,((uint32_t)((ControlRecord *)w.root)->height)); AW(z,MH_Z,((uint16_t)((ControlRecord *)w.root)->z_fraction));
        SW(x,MH_X,w.ref_x); SL(y,MH_Y,w.ref_y); SW(z,MH_Z,w.ref_z); NEG(x,MH_X); NEG(y,MH_Y); NEG(z,MH_Z);
        MUL(nx,MH_NX,w.x); MUL(ny,MH_NY,w.y); MUL(nz,MH_NZ,w.z); AL(nz,MH_NZ,w.nx);
        /* BGE consumes N xor V from the last signed ADD, including overflow. */
        signed_sum=native_add_sign32((int32_t)w.nz,(int32_t)w.ny); AL(nz,MH_NZ,w.ny);
        if(signed_sum<0) break;
    }
done:
    L(nz,MH_NZ,hit);
    w.scene=saved_scene;w.face=saved_face;return w;
}
