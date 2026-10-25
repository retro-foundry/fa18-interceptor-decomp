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
    w->x=sign_word((uint16_t)a_ref->u00.s00.x); w->y=sign_word((uint16_t)a_ref->u00.s00.y); w->z=sign_word((uint16_t)a_ref->z);

}
static void load_vector(MotionState *w,const void *a,const MotionHooks *h) {
    const Point3 *a_ref = a;
    w->nx=sign_word((uint16_t)a_ref->u00.s00.x); w->ny=sign_word((uint16_t)a_ref->u00.s00.y); w->nz=sign_word((uint16_t)a_ref->z);

}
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
    { uint16_t n_=(uint16_t)(w.y); w.value=(uint32_t)((int32_t)(int16_t)w.value*(int32_t)(int16_t)n_); } { uint16_t n_=(uint16_t)(w.y); w.x=(uint32_t)((int32_t)(int16_t)w.x*(int32_t)(int16_t)n_); } w.value=asr_long(w.value,4); w.x=asr_long(w.x,4); return w;
}
MotionState project_record_motion(MotionState w,const MotionHooks *h) {
    w.value=(uint32_t)(w.nx); w.selector=(uint32_t)(w.ny); w.x=(uint32_t)(w.nz); w.selector=asr_long(w.selector,8);
    if(!w.selector) return w;
    w.y=(uint32_t)((uint32_t)w.record->position_y); w.y=asr_long(w.y,8); w.y=low_word(w.y,(uint16_t)(0u-w.y)); w.value<<=(4); w.x<<=(4);
    w=divide_projection(w,0,h);
    add_projection(h,((uint32_t *)((uint8_t *)w.record+20)),w.value); store_long(h,((uint32_t *)((uint8_t *)w.record+24)),0); add_projection(h,((uint32_t *)((uint8_t *)w.record+28)),w.x);
    return w;
}
void project_scene_motion(MotionState w, ProjectSceneMotionFrame *frame, const MotionHooks *h) {
    w.value=(uint32_t)(frame->f08); w.value=low_word(w.value,(uint16_t)(w.value<<(6))); w.scene=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.slot_table))); w.scene+=(int32_t)sign_word(w.value);
    const uint8_t *scene_ref = w.scene;
    w.value=((uint32_t)long_ref(scene_ref + 12)); w.selector=((uint32_t)long_ref(scene_ref + 16)); w.x=((uint32_t)long_ref(scene_ref + 20));
w.selector=asr_long(w.selector,8);
    if(w.selector) {
        w.y=(uint32_t)(((uint32_t)long_ref(scene_ref + 4))); w.y=asr_long(w.y,8); w.y=low_word(w.y,(uint16_t)(0u-w.y)); w.value<<=(4); w.x<<=(4);
        w=divide_projection(w,2,h);
        add_projection(h,((uint32_t *)w.scene),w.value); store_long(h,((uint32_t *)(w.scene+4)),0); add_projection(h,((uint32_t *)(w.scene+8)),w.x);
        w.value=asr_long(w.value,8); w.x=asr_long(w.x,8);
    }
    w.value=0;
}
void publish_motion_slot(MotionState w,const MotionHooks *h) {
    unsigned slot;
    w.table=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.u8184.workspace_records_word))); w.value=15;
    for(slot=0;slot<16;++slot) {
        uint8_t flags=((uint8_t)w.table[1]);
        if(!(flags&64)) {
            uint32_t values[8]; unsigned i;
            for(i=0;i<8;++i) values[i]=((LongTable *)w.record)->l[i];
            w.x=values[0]; w.y=values[1]; w.z=values[2]; w.nx=values[3]; w.ny=values[4]; w.nz=values[5]; w.root=((uint8_t *)(uintptr_t)(values[6])); w.face=(Point3 *)(uintptr_t)values[7];

            for(i=0;i<8;++i) (*(GameLong *)(w.table + (4*i)) = (values[i]));
            store_word(h,((uint16_t *)(w.table)),64); store_word(h,((uint16_t *)(w.table+4)),127);

            if(!(uint16_t)w.selector) {
                w.selector=18;
                if(w.value&1) w.selector=19;
            }
            store_word(h,((uint16_t *)(w.table+2)),(uint16_t)w.selector); store_byte(h,&native_game_image.update_mask,255); return;
        }
        w.table+=32; w.value=low_word(w.value,(uint16_t)(w.value-1));

    }
}
static MotionState component_table(MotionState w,uint8_t *address,const MotionHooks *h) {
    w.table=address; w.face=((Point3 *)(uintptr_t)(*(uint32_t *)w.table)); w.table+=4;
    w.nz=low_word(w.nz,(uint16_t)((uint16_t)w.face->u00.s00.y)); { uint16_t n_=164; w.nz=low_word(w.nz,(uint16_t)(w.nz+n_)); } return w;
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
    w.x>>=(8); w.y>>=(8); w.z>>=(8);
    w.ref_x=(int32_t)sign_word(w.x); w.ref_y=(int32_t)w.y; eye_z=(uint16_t)w.z;
    w.scene=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.control[0]))); w.value=low_word(w.value,(uint16_t)(native_game_image.script_record_02)); w.value=low_word(w.value,(uint16_t)(w.value<<(8))); { uint16_t n_=(uint16_t)(w.value); w.value=low_word(w.value,(uint16_t)(w.value+n_)); } w.scene+=(int32_t)sign_word(w.value);
    code=((ControlRecord *)w.scene)->object_type;
    w=component_table(w,((code==32) ? MODEL_AT(0xC39168) : MODEL_AT(0xC39E48)),h);
    w.x=low_byte(w.x,(uint8_t)(((ControlRecord *)w.scene)->detail_shift)); w.x=low_word(w.x,(uint16_t)(w.x&(15))); shift=(uint16_t)w.x;
    w.z=low_word(w.z,(uint16_t)(word_ref(indexed(w.scene+2,w.nz)))); { unsigned n_=(unsigned)(w.x); w.z=low_word(w.z,asr_word(w.z,n_)); } 
    if((int16_t)w.y<(int16_t)w.z) {
        for(;;) {
            uint16_t marker=word_ref(w.table); if((int16_t)marker<0) break;
            w=component_faces(w,(int16_t)shift,(int16_t)eye_z,h,0);
            if(!w.child_equal) { hit=1; break; }
        }
    } else {
        code=((ControlRecord *)w.scene)->object_type;
        w=component_table(w,((code==32) ? MODEL_AT(0xC391E4) : MODEL_AT(0xC39E68)),h);
        w.z=low_word(w.z,(uint16_t)(word_ref(indexed(w.scene+2,w.nz)))); w.z=sign_word(w.z); 
        if((int32_t)w.z<w.ref_y) {
            w.table+=18; w.face=((Point3 *)(uintptr_t)(long_ref(w.table))); w.table+=4;
            w.nz=low_word(w.nz,(uint16_t)((uint16_t)w.face->u00.s00.y)); { uint16_t n_=164; w.nz=low_word(w.nz,(uint16_t)(w.nz+n_)); }
            w.z=low_word(w.z,(uint16_t)(word_ref(indexed(w.scene+2,w.nz)))); w.z=sign_word(w.z); 
            if((int32_t)w.z<w.ref_y) goto done;
        }
        w=component_faces(w,(int16_t)shift,(int16_t)eye_z,h,1); hit=!w.child_equal;
    }
done:
    w.nz=(uint32_t)(hit);
    w.scene=saved_scene;w.face=saved_face;return w;
}
MotionState test_face_motion(MotionState w,const MotionHooks *h) {
    uint32_t old; int hit=0; int32_t signed_sum; uint16_t shift;
    uint8_t *const saved_scene=w.scene;
    Point3 *const saved_face=w.face;
load_position(&w,w.scene,h);
    w.x>>=(8); w.y>>=(8); w.z>>=(8);
    w.ref_x=(int32_t)sign_word(w.x); w.ref_y=(int32_t)w.y; w.ref_z=(int32_t)sign_word(w.z);
    w.root=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.control[0]))); w.value=low_word(w.value,(uint16_t)(native_game_image.script_record_02)); w.value=low_word(w.value,(uint16_t)(w.value<<(8))); { uint16_t n_=(uint16_t)(w.value); w.value=low_word(w.value,(uint16_t)(w.value+n_)); } w.root=indexed(w.root,w.value);
    w.scene=((uint8_t *)(uintptr_t)(MODEL_AT(0xC38B34))); w.value=low_byte(w.value,(uint8_t)(((ControlRecord *)w.root)->f7B)); if((int8_t)w.value<0) goto done;
    w.x=low_byte(w.x,(uint8_t)(((ControlRecord *)w.root)->detail_shift)); w.x=low_word(w.x,(uint16_t)(w.x&(15)));
    w.value=low_byte(w.value,(uint8_t)w.value>>4); w.value=low_word(w.value,(uint16_t)(w.value&(15)));
    old=w.x; { uint16_t n_=(uint16_t)(w.value); w.x=low_word(w.x,(uint16_t)(w.x-n_)); } if((int16_t)old<(int16_t)w.value) w.x=0;
    shift=(uint16_t)w.x;
    w.value=low_byte(w.value,(uint8_t)(((ControlRecord *)w.root)->f7B)); w.value=low_word(w.value,(uint16_t)(w.value&(15))); w.value=low_word(w.value,(uint16_t)(int16_t)(int8_t)w.value); { uint16_t n_=(uint16_t)(w.value); w.value=low_word(w.value,(uint16_t)(w.value+n_)); } { uint16_t n_=(uint16_t)(w.value); w.value=low_word(w.value,(uint16_t)(w.value+n_)); }
    w.scene=((uint8_t *)(uintptr_t)(long_ref(indexed(w.scene,w.value))));
    for(;;) {
        uint8_t *a=w.scene; load_normal(&w,a,h); w.scene=a+6;
        old=w.x; w.x&=~0x8000u;
        if(old&0x8000u) { hit=1; break; }
        w.value=low_word(w.value,164); { uint16_t n_=(uint16_t)(w.value); w.x=low_word(w.x,(uint16_t)(w.x+n_)); } { uint16_t n_=(uint16_t)(w.value); w.y=low_word(w.y,(uint16_t)(w.y+n_)); } { uint16_t n_=(uint16_t)(w.value); w.z=low_word(w.z,(uint16_t)(w.z+n_)); }
        old=w.x; w.x&=~0x4000u;
        w.face=(Point3 *)indexed(w.root,w.x);
        if(!(old&0x4000u)) {
            load_vector(&w,indexed(w.root,w.z),h);
            const Point3 *normal=(const Point3 *)indexed(w.root,w.y);
            { uint16_t n_=(uint16_t)(normal->u00.s00.x); w.nx=low_word(w.nx,(uint16_t)(w.nx-n_)); } { uint16_t n_=(uint16_t)(normal->u00.s00.y); w.ny=low_word(w.ny,(uint16_t)(w.ny-n_)); } { uint16_t n_=(uint16_t)(normal->z); w.nz=low_word(w.nz,(uint16_t)(w.nz-n_)); }
        } else {
            /* load_normal and load_vector only write the x/y/z and nx/ny/nz registers, so w.face holds still */
            const Point3 *face=w.face;
            w.value=low_word(w.value,(uint16_t)(w.z)); load_normal(&w,indexed(w.root,w.y),h);
            { uint16_t n_=(uint16_t)((uint16_t)face->u00.s00.x); w.x=low_word(w.x,(uint16_t)(w.x-n_)); } { uint16_t n_=(uint16_t)((uint16_t)face->u00.s00.y); w.y=low_word(w.y,(uint16_t)(w.y-n_)); } { uint16_t n_=(uint16_t)((uint16_t)face->z); w.z=low_word(w.z,(uint16_t)(w.z-n_)); }
            load_vector(&w,indexed(w.root,w.value),h);
            { uint16_t n_=(uint16_t)((uint16_t)face->u00.s00.x); w.nx=low_word(w.nx,(uint16_t)(w.nx-n_)); } { uint16_t n_=(uint16_t)((uint16_t)face->u00.s00.y); w.ny=low_word(w.ny,(uint16_t)(w.ny-n_)); } { uint16_t n_=(uint16_t)((uint16_t)face->z); w.nz=low_word(w.nz,(uint16_t)(w.nz-n_)); }
            w.value=low_word(w.value,(uint16_t)(w.z)); w.selector=low_word(w.selector,(uint16_t)(w.nz));
            { uint16_t n_=(uint16_t)(w.y); w.nz=(uint32_t)((int32_t)(int16_t)w.nz*(int32_t)(int16_t)n_); } { uint16_t n_=(uint16_t)(w.ny); w.z=(uint32_t)((int32_t)(int16_t)w.z*(int32_t)(int16_t)n_); } { uint32_t n_=(uint32_t)(w.z); w.nz-=n_; } w.nz>>=(4);
            { uint16_t n_=(uint16_t)(w.nx); w.value=(uint32_t)((int32_t)(int16_t)w.value*(int32_t)(int16_t)n_); } { uint16_t n_=(uint16_t)(w.x); w.selector=(uint32_t)((int32_t)(int16_t)w.selector*(int32_t)(int16_t)n_); } { uint32_t n_=(uint32_t)(w.selector); w.value-=n_; } w.value>>=(4);
            { uint16_t n_=(uint16_t)(w.x); w.ny=(uint32_t)((int32_t)(int16_t)w.ny*(int32_t)(int16_t)n_); } { uint16_t n_=(uint16_t)(w.y); w.nx=(uint32_t)((int32_t)(int16_t)w.nx*(int32_t)(int16_t)n_); } { uint32_t n_=(uint32_t)(w.nx); w.ny-=n_; } w.ny>>=(4);
            w.nx=low_word(w.nx,(uint16_t)(w.nz)); w.nz=low_word(w.nz,(uint16_t)(w.ny)); w.ny=low_word(w.ny,(uint16_t)(w.value));
        }
        load_normal(&w,w.face,h); w.value=low_word(w.value,(uint16_t)(shift));
        { unsigned n_=(unsigned)(w.value); w.x=low_word(w.x,asr_word(w.x,n_)); } { unsigned n_=(unsigned)(w.value); w.y=low_word(w.y,asr_word(w.y,n_)); } { unsigned n_=(unsigned)(w.value); w.z=low_word(w.z,asr_word(w.z,n_)); } w.y=sign_word(w.y);
        { uint16_t n_=(uint16_t)(((uint16_t)((ControlRecord *)w.root)->u0A.s0A.x_fraction)); w.x=low_word(w.x,(uint16_t)(w.x+n_)); } { uint32_t n_=(uint32_t)(((uint32_t)((ControlRecord *)w.root)->height)); w.y+=n_; } { uint16_t n_=(uint16_t)(((uint16_t)((ControlRecord *)w.root)->z_fraction)); w.z=low_word(w.z,(uint16_t)(w.z+n_)); }
        { uint16_t n_=(uint16_t)(w.ref_x); w.x=low_word(w.x,(uint16_t)(w.x-n_)); } { uint32_t n_=(uint32_t)(w.ref_y); w.y-=n_; } { uint16_t n_=(uint16_t)(w.ref_z); w.z=low_word(w.z,(uint16_t)(w.z-n_)); } w.x=low_word(w.x,(uint16_t)(0u-w.x)); w.y=low_word(w.y,(uint16_t)(0u-w.y)); w.z=low_word(w.z,(uint16_t)(0u-w.z));
        { uint16_t n_=(uint16_t)(w.x); w.nx=(uint32_t)((int32_t)(int16_t)w.nx*(int32_t)(int16_t)n_); } { uint16_t n_=(uint16_t)(w.y); w.ny=(uint32_t)((int32_t)(int16_t)w.ny*(int32_t)(int16_t)n_); } { uint16_t n_=(uint16_t)(w.z); w.nz=(uint32_t)((int32_t)(int16_t)w.nz*(int32_t)(int16_t)n_); } { uint32_t n_=(uint32_t)(w.nx); w.nz+=n_; }
        /* BGE consumes N xor V from the last signed ADD, including overflow. */
        signed_sum=native_add_sign32((int32_t)w.nz,(int32_t)w.ny); { uint32_t n_=(uint32_t)(w.ny); w.nz+=n_; }
        if(signed_sum<0) break;
    }
done:
    w.nz=(uint32_t)(hit);
    w.scene=saved_scene;w.face=saved_face;return w;
}
