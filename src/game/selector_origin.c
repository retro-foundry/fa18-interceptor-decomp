#include "game/selector_origin.h"
#include "game/globals.h"
#include "flight/simulation_time.h"
#include "game/records.h"
#include "flight/record_layouts.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"

static SelectorOriginTriple load_triple(const SelectorOriginTriple *address) { return *address; }
static void store_triple(SelectorOriginTriple *address,SelectorOriginTriple v) { *address = v; }
static uint32_t arithmetic_right(uint32_t value,unsigned shift) {
    shift&=63u;
    return shift<32 ? (uint32_t)((int32_t)value>>shift) : (uint32_t)((int32_t)value>>31);
}
static uint32_t left(uint32_t value,unsigned shift) {
    shift&=63u; return shift<32 ? value<<shift : 0;
}
static int byte_compare(const SelectorOriginHooks *h,int8_t value,int8_t limit) {

    return value<limit ? -1 : value>limit;
}
static int threshold(const SelectorOriginHooks *h,uint32_t magnitude,uint32_t limit,
                     unsigned shift) {

    return (int32_t)magnitude>(int32_t)limit;
}
static void companion(const SelectorOriginHooks *h,SelectorOriginTriple v) {
    unsigned i;

    for(i=0;i<3;++i) v.component[i]=0u-(v.component[i]&(i==1 ? UINT32_MAX : 0x3fffffu));
    store_triple(((SelectorOriginTriple *)&native_game_image.observer.value),v);
}
static void blend(const SelectorOriginHooks *h) {
    SelectorOriginTriple v=load_triple(((SelectorOriginTriple *)native_game_image.page.c4.vars.selector_origin)),first,second,record;
    const ControlRecord *active=control_record_at((int32_t)native_game_image.page.c4.vars.view_record);
    unsigned i;

    record=load_triple((const SelectorOriginTriple *)active->position);

    for(i=0;i<3;++i) first.component[i]=arithmetic_right(v.component[i]+record.component[i],1);

    for(i=0;i<3;++i) second.component[i]=arithmetic_right(first.component[i]+(i==1?0:v.component[i]),1);

    for(i=0;i<3;++i) second.component[i]=arithmetic_right(second.component[i]+first.component[i],1);

    for(i=0;i<3;++i) first.component[i]=arithmetic_right(second.component[i]+first.component[i],1);

    for(i=0;i<3;++i) v.component[i]=arithmetic_right(first.component[i]+second.component[i],1);
    store_triple(((SelectorOriginTriple *)native_game_image.page.c4.vars.origin_candidate_triple),v);
}
void load_origin_candidate_preset(const SelectorOriginHooks *h,const SelectorOriginTriple *preset) {

    store_triple(((SelectorOriginTriple *)native_game_image.page.c4.vars.origin_candidate_triple),load_triple(preset));
}
static void small_candidate(const SelectorOriginHooks *h,int alternate) {
    SelectorOriginTriple result,input;
    int positive=native_game_image.page.c4.vars.scene_pose_entry==1 || native_game_image.page.c4.vars.scene_pose_entry==2;


    input.component[0]=positive?6:0xfffffffau;
    input.component[1]=alternate?1:4;
    input.component[2]=alternate?6:positive?3:0xfffffff7u;
    result=h->consume(h->context,ORIGIN_MATRIX_B,&input);
    store_triple(((SelectorOriginTriple *)native_game_image.page.c4.vars.origin_candidate_triple),result);

}
static void countdown(const SelectorOriginHooks *h) {
    if(native_game_image.page.c4.vars.mode_select==1 && !native_simulation_source_due()) return;
    uint8_t old=native_game_image.page.c4.vars.origin_detail_counter,value=(uint8_t)(old-1u);
    native_game_image.page.c4.vars.origin_detail_counter = value;
    /* Preserve the source's signed byte countdown, including wraparound. */
    if((int8_t)old>1) return;
    native_game_image.page.c4.vars.command_word = (uint16_t)(native_game_image.page.c4.vars.command_word|2u);

    native_game_image.page.c4.vars.context_state = (uint8_t)(0);
}
static void adjust(const SelectorOriginHooks *h,SelectorOriginTriple delta,
                   uint32_t magnitude,unsigned shift) {
    SelectorOriginTriple normalized,old,origin;
    unsigned i;
    for(;;) {

        if((int32_t)magnitude<0x4800) break;

        for(i=0;i<3;++i) delta.component[i]=arithmetic_right(delta.component[i],2);
        magnitude=arithmetic_right(magnitude,2);
    }

    normalized=h->consume(h->context,ORIGIN_NORMALIZE,&delta);

    for(i=0;i<3;++i) delta.component[i]=left((uint32_t)(int32_t)(int16_t)normalized.component[i],shift);
    old=load_triple(((SelectorOriginTriple *)&native_game_image.page.c4.vars.origin_smoothed_delta));

    if(old.component[0]|old.component[1]|old.component[2])
        for(i=0;i<3;++i) delta.component[i]=old.component[i]+arithmetic_right(delta.component[i]-old.component[i],1);
    store_triple(((SelectorOriginTriple *)&native_game_image.page.c4.vars.origin_smoothed_delta),delta);
    origin=load_triple(((SelectorOriginTriple *)native_game_image.page.c4.vars.selector_origin));

    for(i=0;i<3;++i) origin.component[i]+=native_game_image.page.c4.vars.mode_select==1
        ?(uint32_t)native_simulation_delta(((uint8_t *)&native_game_image.page.c4.vars.selector_origin[i]),(int32_t)delta.component[i]):delta.component[i];
    store_triple(((SelectorOriginTriple *)native_game_image.page.c4.vars.selector_origin),origin); companion(h,origin);
}
static void adjustment_mode(const SelectorOriginHooks *h) {
    SelectorOriginTriple delta=load_triple(((SelectorOriginTriple *)native_game_image.page.c4.vars.origin_candidate_triple)),origin=load_triple(((SelectorOriginTriple *)native_game_image.page.c4.vars.selector_origin));
    uint32_t absolute[3],magnitude;
    unsigned i,shift=0,mode=native_game_image.page.c4.vars.origin_adjustment_mode;
    enum { FINALIZE, BLEND, PRESET, SMALL, ALTERNATE, ADJUST } route=FINALIZE;
    for(i=0;i<3;++i) {
        delta.component[i]-=origin.component[i];
        absolute[i]=(int32_t)delta.component[i]<0 ? 0u-delta.component[i] : delta.component[i];
    }
    magnitude=absolute[0];
    if((int32_t)absolute[1]>(int32_t)magnitude) magnitude=absolute[1];
    if((int32_t)absolute[2]>(int32_t)magnitude) magnitude=absolute[2];
    /* Free-flight selection camera waypoints/filter/countdown retain their original
     * elapsed-time cadence. Fine frames integrate their published velocity;
     * aircraft flight calculations still run every selected simulation step. */
    if(native_game_image.page.c4.vars.mode_select==1 && native_simulation_time_active() && !native_simulation_source_due()) {
        if(mode!=6 && (int32_t)magnitude>0x240) {
            const SelectorOriginTriple velocity=load_triple(((SelectorOriginTriple *)&native_game_image.page.c4.vars.origin_smoothed_delta));
            for(i=0;i<3;++i) origin.component[i]+=(uint32_t)native_simulation_delta(((uint8_t *)&native_game_image.page.c4.vars.selector_origin[i]),(int32_t)velocity.component[i]);
            store_triple(((SelectorOriginTriple *)native_game_image.page.c4.vars.selector_origin),origin);companion(h,origin);
        }
        return;
    }

    switch(mode) {
    case 0:
        shift=13; if(threshold(h,magnitude,0x1c00000u,shift)) break;
        native_game_image.page.c4.vars.context_started = (uint8_t)(1); native_game_image.page.c4.vars.pause_a = (uint8_t)(0);
        shift=11; if(threshold(h,magnitude,0xd00000u,shift)) break;
        native_game_image.page.c4.vars.origin_adjustment_mode = (uint8_t)(1); route=BLEND; break;
    case 1:
        shift=11; if(threshold(h,magnitude,0x200000u,shift)) break;
        shift=10; if(threshold(h,magnitude,0x60000u,shift)) break;
        native_game_image.page.c4.vars.origin_adjustment_mode = (uint8_t)(2); route=BLEND; break;
    case 2:
        shift=9; route=BLEND; if(threshold(h,magnitude,0x60000u,shift)) break;
        shift=7; if(threshold(h,magnitude,0x30000u,shift)) break;
        native_game_image.page.c4.vars.origin_adjustment_mode = (uint8_t)(3); route=PRESET; break;
    case 3:
        shift=7; route=PRESET; if(threshold(h,magnitude,0x60000u,shift)) break;
        shift=6; if(threshold(h,magnitude,0x60000u,shift)) break;
        shift=5; if(threshold(h,magnitude,0xd000u,shift)) break;
        shift=3; if(threshold(h,magnitude,0x8000u,shift)) break;
        native_game_image.page.c4.vars.origin_adjustment_mode = (uint8_t)(4); route=SMALL; break;
    case 4:
        shift=2; if(threshold(h,magnitude,0x2800u,shift)) break;
        native_game_image.page.c4.vars.origin_adjustment_mode = (uint8_t)(5); route=ALTERNATE; break;
    case 5: shift=1; break;
    case 6: countdown(h); return;
    case 7:
        if((int8_t)((int)native_game_image.page.c4.vars.origin_auxiliary_flag)<=0) {
            shift=14; if(threshold(h,magnitude,0x800000u,shift)) { route=ADJUST; break; }
            shift=12;


            if(((int32_t)native_game_image.page.c4.vars.origin_auxiliary_delta)<-0x100000) {

                if((int32_t)magnitude>0x100000) { route=ADJUST; break; }
            }
        }
        native_game_image.page.c4.vars.context_state = (uint8_t)(3); native_game_image.page.c4.vars.origin_adjustment_mode = (uint8_t)(8);
        store_triple(((SelectorOriginTriple *)native_game_image.page.c4.vars.origin_candidate_triple),h->consume(h->context,ORIGIN_REGENERATE,0)); return;
    case 8:
        shift=14; if(threshold(h,magnitude,0x800000u,shift)) { route=ADJUST; break; }
        shift=12; if(threshold(h,magnitude,0x100000u,shift)) { route=ADJUST; break; }
        native_game_image.page.c4.vars.context_state = (uint8_t)(4); return;
    default: abort();
    }
    if(route==BLEND) blend(h);
    else if(route==PRESET) {

        load_origin_candidate_preset(h,(const SelectorOriginTriple *)&native_game_image.page.c4.vars.u6198.origin_root_preset);
    } else if(route==SMALL || route==ALTERNATE) small_candidate(h,route==ALTERNATE);
    if(route!=ADJUST) {

        if((int32_t)magnitude<=0x240) {
            if(byte_compare(h,native_game_image.page.c4.vars.context_state,6)<0) return;
            native_game_image.page.c4.vars.origin_adjustment_mode = (uint8_t)(6); native_game_image.page.c4.vars.origin_detail_counter = (uint8_t)(5);
            native_game_image.page.c4.vars.context_started = (uint8_t)(0); countdown(h); return;
        }
    }
    adjust(h,delta,magnitude,shift);
}
void publish_selector_origin(const SelectorOriginHooks *h) {
    SelectorOriginTriple v;
    ControlRecord *record;
    const uint8_t *table;
    uint8_t type,index; int8_t enable;
    unsigned i;
    if(!h || !h->consume) abort();
    h->consume(h->context,ORIGIN_PREPARE,0);
    if(!((int)native_game_image.page.c4.vars.context_select) || !((int)native_game_image.page.c4.vars.context_smooth) || ((int)native_game_image.page.c4.vars.post_input_event)) return;
    if(((int)native_game_image.page.c4.vars.pause_a) && !((int)native_game_image.page.c4.vars.context_state)) {
        record=control_record_at((int32_t)native_game_image.page.c4.vars.view_record);
        v=load_triple(((SelectorOriginTriple *)native_game_image.page.c4.vars.selector_origin)); v.component[0]=record->u14.position_x; v.component[2]=record->position_z;

        store_triple(((SelectorOriginTriple *)native_game_image.page.c4.vars.selector_origin),v); companion(h,v); return;
    }
    if(byte_compare(h,native_game_image.page.c4.vars.context_state,5)!=0 && byte_compare(h,native_game_image.page.c4.vars.context_state,2)>=0) { adjustment_mode(h); return; }
    record=control_record_at((int32_t)native_game_image.page.c4.vars.view_record);
    type=record->f62; index=native_game_image.page.c4.vars.view_side;
    table=ORIGIN_MATRIX_CLASS_30;
    if((type&0xf0u)!=0x30u) {
        int16_t angle=((int16_t)record->u66.s66.f68);
        int16_t previous=((int16_t)native_game_image.page.c4.vars.origin_angle_history);
        int16_t change=(int16_t)((uint16_t)previous-(uint16_t)angle);
        if(previous<angle) change=(int16_t)(0u-(uint16_t)change);

        native_game_image.page.c4.vars.origin_angle_history = (uint16_t)angle;
        if(change>=0x1c20 && change<=0x5460 && index && (int8_t)index<8 && index!=4) {
            index=(uint8_t)(index+4u); if((int8_t)index>=8) index=(uint8_t)(index-8u);
            native_game_image.page.c4.vars.view_side = index;
        }
        table=((type==0x11) ? (uint8_t *)((uint8_t *)&native_game_image.page.c2.vars.origin_matrix_class_11) : ((type==0x14) ? (uint8_t *)((uint8_t *)&native_game_image.page.c2.vars.origin_matrix_class_14) : (uint8_t *)((uint8_t *)&native_game_image.page.c2.vars.origin_matrix_table)));
    } else ((void)0);
    enable=((int8_t)native_game_image.page.c4.vars.context_select);
    /* Six-byte rows and original byte/word wrap precede the signed lookup. */
    for(i=0;i<3;++i) {
        uint16_t word=((uint16_t)*(const GameWord *)(table + ((int32_t)(int16_t)((int8_t)index*6) + 2*i)));
        if(enable>=0) {
            if(enable<=1) word=(uint16_t)(word+(uint16_t)((int16_t)word>>1));
            else { unsigned shift=(unsigned)(enable-1)&63u; word=shift<16 ? (uint16_t)(word<<shift) : 0; }
        }
        v.component[i]=(uint32_t)(int32_t)(int16_t)word;
    }


    v=h->consume(h->context,(type&0xf0u)==0x30u || (index!=0 && index!=4) ? ORIGIN_MATRIX_A : ORIGIN_MATRIX_B,&v);
    store_triple(((SelectorOriginTriple *)native_game_image.page.c4.vars.origin_candidate_triple),v);

    {
        int16_t floor=(int16_t)(((record->u04.s04.u04.s04.state&0xc0u)?record->f4E:0)+7u);
        uint32_t minimum=(uint32_t)(int32_t)floor<<8;
        if((int32_t)v.component[1]<(int32_t)minimum) v.component[1]=minimum;
    }
    store_triple(((SelectorOriginTriple *)native_game_image.page.c4.vars.selector_origin),v); companion(h,v);
}
void select_origin_control_record(const SelectorOriginHooks *h) {
    SelectorOriginTriple v;
    const ZoneEntry *list = ((ZoneEntry *)native_game_image.page.c4.vars.post_input_record_list);
    uint16_t selected=0;
    native_game_image.page.c4.vars.origin_auxiliary_flag = (uint8_t)(1); native_game_image.page.c4.vars.origin_selected_offset = (uint16_t)(0); native_game_image.page.c4.vars.origin_adjustment_mode = (uint8_t)(7);

    for(;;) {
        uint16_t offset; ControlRecord *record;

        if(list->f00<0) break;
        offset=(uint16_t)(list->f04<<9); ++list;
        record=control_record_at((int32_t)(int16_t)offset);

        if((record->f62&0xf0u)!=0x10u) continue;

        if(!(record->u00.s00.u00.s00.flags&0x40u)) continue;
        selected=offset; native_game_image.page.c4.vars.origin_selected_offset = selected;

        if(!(record->u00.s00.u00.s00.flags&8u)) goto selected_record;
    }

    if(!selected) {
        native_game_image.page.c4.vars.error_code = (uint16_t)(0x3e);
        h->consume(h->context,ORIGIN_FALLBACK,0);
        v=h->consume(h->context,ORIGIN_REGENERATE,0);
        store_triple(((SelectorOriginTriple *)native_game_image.page.c4.vars.origin_candidate_triple),v); return;
    }
selected_record:
    native_game_image.page.c4.vars.origin_auxiliary_flag = (uint8_t)(0xff);
    v.component[0]=(*(GameLong *)((uint8_t *)control_record_at(0) + ((int32_t)(int16_t)selected + 0x14u)));
    v.component[2]=(*(GameLong *)((uint8_t *)control_record_at(0) + ((int32_t)(int16_t)selected + 0x1cu)));
    v.component[1]=native_game_image.page.c4.vars.selector_origin[1];

    v.component[1]-=arithmetic_right(v.component[1],2);
    store_triple(((SelectorOriginTriple *)native_game_image.page.c4.vars.origin_candidate_triple),v);
}
