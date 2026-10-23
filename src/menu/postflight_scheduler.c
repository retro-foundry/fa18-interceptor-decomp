#include "math/integer.h"
#include "menu/postflight_scheduler.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"

static PostflightScheduleResult consume(const PostflightScheduleHooks *h,
                                        enum PostflightScheduleChild child,ControlRecord *record) {
    if(!h || !h->consume) abort();
    return h->consume(h->context,child,record);
}
static uint16_t test_word(const PostflightScheduleHooks *h,const uint16_t *a) {
    return *a;
}
static int bit(const PostflightScheduleHooks *h,const uint8_t *a,unsigned n) {
    return (*a>>n)&1;
}
static int compare_byte(const PostflightScheduleHooks *h,uint8_t v,uint8_t n) {
return (int8_t)v-(int8_t)n;
}
static int compare_word(const PostflightScheduleHooks *h,uint16_t v,uint16_t n) {
return (int16_t)v-(int16_t)n;
}
static void store_byte(const PostflightScheduleHooks *h,uint8_t *a,uint8_t v) {
    *a = v;
}
static void store_word(const PostflightScheduleHooks *h,uint8_t *a,uint16_t v) {
    *(GameWord *)a = v;
}
static uint16_t event_byte(const PostflightScheduleHooks *h,uint16_t event,uint8_t v) {
return (event&0xff00u)|v;
}
static void phase_three(const PostflightScheduleHooks *h,uint16_t event) {
    store_word(h,((uint8_t *)&native_game_image.page.c4.vars.phase_word),event); store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.sequence_phase),3);
    store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.sequence_step),4); store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.context_gate),1);
}
static void outcome(const PostflightScheduleHooks *h,uint8_t phase,unsigned event) {
    store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.player_phase),phase);

    phase_three(h,(uint16_t)event);
}
static void existing_phase(const PostflightScheduleHooks *h,uint16_t event) {
    uint8_t value=native_game_image.page.c4.vars.player_phase;
    PostflightScheduleResult result;
    event=event_byte(h,event,value);
    if(compare_byte(h,value,0xff)) {

        if((uint8_t)(value-1)) return;
    }
    result=consume(h,SCHEDULE_READY_GATE,NULL);
    if(result.zero) outcome(h,0xfc,0);
}
static int start_or_continue(const PostflightScheduleHooks *h,uint16_t event) {
    if(!((uint8_t)native_game_image.page.c4.vars.player_phase)) return 1;
    existing_phase(h,event); return 0;
}
static uint8_t countdown(const PostflightScheduleHooks *h,unsigned initial) {
    uint8_t old=((uint8_t)native_game_image.page.c4.vars.post_input_event);
    if(!old) { old=(uint8_t)initial; store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.post_input_event),old); }
    native_game_image.page.c4.vars.post_input_event = (uint8_t)(old-1);

    return (uint8_t)(old-1);
}
static void save_view(const PostflightScheduleHooks *h, ControlRecord *record, uint8_t refresh) {
    uint8_t old;
    if(compare_byte(h,native_game_image.page.c4.vars.post_input_event,1)>0 || bit(h,((uint8_t *)&native_game_image.page.c4.vars.schedule_saved_view),7)) return;
    store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.schedule_saved_view),native_game_image.page.c4.vars.view_side);
    old=native_game_image.page.c4.vars.schedule_saved_view; native_game_image.page.c4.vars.schedule_saved_view = old|0x80;

    store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.at_C45834),native_game_image.page.c4.vars.context_select);
    if(!((record->u00.s00.u00.s00.flags & (1u << 6)) != 0)) return;
    store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.view_side),7); store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.context_smooth),1);
    store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.context_started),1); store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.pause_a),0);
    if(((uint8_t)native_game_image.page.c4.vars.context_select)) return;
    store_word(h,((uint8_t *)&native_game_image.page.c4.vars.origin_angle_history),record->u66.s66.f68);
    { uint16_t word=native_game_image.page.c4.vars.command_word; native_game_image.page.c4.vars.command_word = word|2;
}
    store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.context_publish_return_mode),refresh);
}
static void prepare_index(const PostflightScheduleHooks *h,enum PostflightScheduleChild child) {

    consume(h,child,NULL);
}
static void record_mode(const PostflightScheduleHooks *h,uint16_t event,int seven) {
    ControlRecord *record = control_record_at((int32_t)(0x800u));
    uint16_t value;
    uint8_t remaining;
    if(!start_or_continue(h,event)) return;
store_word(h,((uint8_t *)&native_game_image.page.c4.vars.u59B4.stream_mode),4);
    value=record->u04.s04.u06.s06.u06.cell_x;
    value|=((uint16_t)record->u0A.s0A.x_fraction);
    if(!value) return;
    if(((record->u00.s00.u00.s00.flags & (1u << 6)) != 0)) {
        if(seven) { if(((record->u00.s00.u00.s00.flags & (1u << 7)) != 0)) return; }
        else {
            if(!((record->u00.s00.u02.s02.f03 & (1u << 7)) != 0) || compare_word(h,record->f6C,0x320)>0 ||
               bit(h,(uint8_t *)player_record()+0x1001,6) || bit(h,(uint8_t *)player_record()+0x1401,6)) return;
        }
    }
    remaining=countdown(h,seven?2:5);
    if(remaining) { save_view(h, record, seven?3:0xff); return; }
    if(seven) {
        if(bit(h,(uint8_t *)record+0x20,1)) {
            if(compare_byte(h,native_game_image.page.c4.vars.sequence_phase,3)) outcome(h,0xff,0);
        } else {
            prepare_index(h,SCHEDULE_PREPARE_SEVEN);
            if(compare_byte(h,native_game_image.page.c4.vars.sequence_phase,3)) outcome(h,0xfe,7);
        }
    } else if(((record->u00.s00.u00.s00.flags & (1u << 6)) != 0)) {
        prepare_index(h,SCHEDULE_PREPARE_FOUR);
        if(compare_byte(h,native_game_image.page.c4.vars.sequence_phase,3)) outcome(h,0xff,4);
    } else if(compare_byte(h,native_game_image.page.c4.vars.sequence_phase,3)) {
        outcome(h,bit(h,(uint8_t *)record+0x20,7)?0xfd:0xfe,0);
    }
}
static void generic_mode(const PostflightScheduleHooks *h,uint16_t event) {
    uint8_t value=native_game_image.page.c4.vars.scene_dispatch_admitted;
    event=event_byte(h,event,value);
    if(compare_byte(h,value,native_game_image.page.c4.vars.scene_dispatch_aux)>0) return;
    if(countdown(h,2) || !compare_byte(h,native_game_image.page.c4.vars.sequence_phase,3)) return;
    /* Unlike the other modes C0A39E does not clear the event word. */
    store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.player_phase),0xff); phase_three(h,event);
}
static void mode_five(const PostflightScheduleHooks *h,uint16_t event) {
    ControlRecord *first = control_record_at((int32_t)(0x800));
    ControlRecord *second = control_record_at((int32_t)(0xc00));
    uint32_t position[3],reference[3],limit,delta;
    unsigned i;
    uint16_t gate;
    if(!start_or_continue(h,event)) return;

    if(!((first->u00.s00.u00.s00.flags & (1u << 6)) != 0)) {
        if(!((second->u00.s00.u00.s00.flags & (1u << 6)) != 0)) goto admit;
        if(!((second->u00.s00.u00.s00.flags & (1u << 3)) != 0)) goto gate_test;
        { ControlRecord *swap=first; first = second; second = swap; }

    } else if(!((first->u00.s00.u00.s00.flags & (1u << 3)) != 0)) goto gate_test;
    if(compare_word(h,first->u04.s04.u06.s06.u06.cell_x,0x70)>=0) {
        if(compare_byte(h,native_game_image.page.c4.vars.sequence_phase,3)) outcome(h,0xfe,0);
        return;
    }
    for(i=0;i<3;++i) position[i]=first->position[i];

    for(i=0;i<3;++i) reference[i]=player_record()->position[i];

    if(compare_byte(h,native_game_image.page.c4.vars.scene_dispatch_limit,3)>=0) limit=0x18000;
    else if(compare_byte(h,native_game_image.page.c4.vars.scene_dispatch_limit,2)>=0) limit=0x24000;
    else limit=0x30000;

    for(i=0;i<3;++i) {
        delta=reference[i]-position[i];

        /* SUB.L/BGE tests the unwrapped signed difference, not delta's sign. */
        if(native_sub_sign32((int32_t)reference[i],(int32_t)position[i])<0) {
            delta=0u-delta;
        }

        if((int32_t)delta>(int32_t)limit) goto reset_gate;
    }
    gate=((uint16_t)native_game_image.page.c4.vars.scene_dispatch_gate);
    if((int16_t)gate>=0) {
        native_game_image.page.c4.vars.scene_dispatch_gate = (uint16_t)(gate-1);
goto gate_test;
    }

    consume(h,SCHEDULE_RESTORE_FIRST,first);

    consume(h,SCHEDULE_RESTORE_SECOND,second);
reset_gate:
    if((int16_t)((uint16_t)native_game_image.page.c4.vars.scene_dispatch_gate)>=0) store_word(h,((uint8_t *)&native_game_image.page.c4.vars.scene_dispatch_gate),0xc8);
gate_test:
    if((int16_t)((uint16_t)native_game_image.page.c4.vars.scene_dispatch_gate)>=0) return;
admit:
    event=event_byte(h,event,native_game_image.page.c4.vars.scene_dispatch_admitted);
    if(compare_byte(h,(uint8_t)event,native_game_image.page.c4.vars.scene_dispatch_aux)>0) return;
    if(countdown(h,2) || !compare_byte(h,native_game_image.page.c4.vars.sequence_phase,3)) return;
    outcome(h,0xff,0);
}
static void mode_six(const PostflightScheduleHooks *h,uint16_t event) {
    uint16_t offset;
    uint32_t x,z,px,pz,delta;
    ControlRecord *record;
    if(!start_or_continue(h,event)) return;
    offset=native_game_image.page.c4.vars.mission_counter;
    if(!offset) return;
    record = control_record_at((int32_t)(int16_t)offset);

    if(!bit(h,(uint8_t *)record,7) || (int16_t)test_word(h,(const uint16_t *)((uint8_t *)record+0x4c))>0) return;
    x=((uint32_t)native_game_image.records.control[11].u14.position_x); z=((uint32_t)native_game_image.records.control[11].position_z);

    px=record->u14.position_x; pz=record->position_z;
    delta=x-px;
    if(native_sub_sign32((int32_t)x,(int32_t)px)<0) { delta=0u-delta; }
    x=delta;
    delta=z-pz;
    if(native_sub_sign32((int32_t)z,(int32_t)pz)<0) { delta=0u-delta; }

    if((int32_t)x>0x10000) goto outside;

    if((int32_t)delta>0x10000) goto outside;
    if(compare_byte(h,native_game_image.page.c4.vars.sequence_phase,3)) outcome(h,0xff,0);
    return;
outside:
    if(compare_byte(h,native_game_image.page.c4.vars.sequence_phase,3)) outcome(h,0xfe,0);
}
PostflightScheduleResult postflight_player_readiness(const PostflightScheduleHooks *h) {
    ControlRecord *const record = player_record();
    uint8_t value;

    if(!bit(h,(uint8_t *)record+0x21,0) || !((record->u00.s00.u02.s02.f03 & (1u << 7)) != 0)) goto not_ready;
    if(compare_byte(h,native_game_image.page.c4.vars.scene_pose_entry,3)) {
        if(!((record->u04.s04.u04.s04.state & (1u << 2)) != 0)) goto not_ready;
    } else {
        value=record->u04.s04.u04.s04.state;
        value&=0xc0;
        if(!value) goto not_ready;
    }
    if(test_word(h,(const uint16_t *)((uint8_t *)record+0x6e))) goto not_ready;
return (PostflightScheduleResult){0,1};
not_ready:
    ((void)0); return (PostflightScheduleResult){1,0};
}
void schedule_postflight(enum PostflightSchedule mode,uint16_t event,ControlRecord *record,
                        const PostflightScheduleHooks *h) {
    uint8_t value;
    uint16_t word;
    switch(mode) {
    case POSTFLIGHT_DISPATCH:
        store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.space_command_latch),0); store_byte(h,((uint8_t *)((uint8_t *)&native_game_image.page.c4.vars.space_command_latch + 1)),0);
        store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.pair_override),0);
        /* C230B0 returns the selection word in D0.w. C09E30 replaces
         * only its low byte; the counted C0A364 outcome preserves the high. */
        event=(uint16_t)consume(h,SCHEDULE_SELECTION_GATE,NULL).event;
        if(!bit(h,SCHEDULE_STATUS,6) || ((uint8_t)native_game_image.page.c4.vars.schedule_blocked)) return;
        value=native_game_image.page.c4.vars.mode_select; event=event_byte(h,event,value);
        if(compare_byte(h,value,2)<=0) return;
        { static const uint8_t modes[]={3,4,5,6,7,9,125}; unsigned i;
          for(i=0;i<7;++i) if(!compare_byte(h,value,modes[i])) {
              consume(h,(enum PostflightScheduleChild)(SCHEDULE_THREE+i),NULL); return;
          }
          consume(h,SCHEDULE_OTHER,NULL); }
        return;
    case POSTFLIGHT_MODE_THREE:
        if(!start_or_continue(h,event) || (int8_t)((uint8_t)native_game_image.page.c4.vars.player_flags_f)>=0 ||
           !compare_byte(h,native_game_image.page.c4.vars.sequence_phase,3)) return;
        outcome(h,0xff,0); return;
    case POSTFLIGHT_MODE_FOUR: record_mode(h,event,0); return;
    case POSTFLIGHT_MODE_FIVE: mode_five(h,event); return;
    case POSTFLIGHT_MODE_SIX: mode_six(h,event); return;
    case POSTFLIGHT_MODE_SEVEN: record_mode(h,event,1); return;
    case POSTFLIGHT_MODE_NINE:
        if(((uint8_t)native_game_image.page.c4.vars.player_phase)) return;
        record=(ControlRecord *)((uint8_t *)&native_game_image.page.c4.vars.control_records);
        if(!bit(h,(uint8_t *)record+1,6)) return;
        word=record->u00.s00.u02.f02w;
        word&=0xc080;
        if(compare_word(h,word,0xc080) || test_word(h,(const uint16_t *)((uint8_t *)record+0x6e)) ||
           !compare_byte(h,native_game_image.page.c4.vars.sequence_phase,3)) return;
        outcome(h,0xff,0); return;
    case POSTFLIGHT_MODE_125:
        if(((uint8_t)native_game_image.page.c4.vars.player_phase)) return;
        record=(ControlRecord *)(((uint8_t *)&native_game_image.page.c4.vars.control_records)+0x800);
        if(bit(h,(uint8_t *)record+1,6) || !compare_byte(h,native_game_image.page.c4.vars.sequence_phase,3)) return;
        outcome(h,0xfe,0); return;
    case POSTFLIGHT_MODE_OTHER:
        if(start_or_continue(h,event)) generic_mode(h,event);
        return;
    case POSTFLIGHT_RESTORE_RECORD:
        ((void)0);
        value=record->f3A;
        { const uint8_t *table=((uint8_t *)&native_game_image.page.c2.vars.view_parameter_table);
          unsigned i;
          int16_t words[5];

          table+=(int32_t)*(const GameWord *)(table + (2u*value));
          for(i=0;i<5;++i) words[i]=((const WordTable *)table)->w[i];

          for(i=0;i<4;++i) store_word(h,(uint8_t *)record+0x2c+2*i,(uint16_t)words[i]);
          record->view_e = (uint32_t)(int32_t)words[4];
}
        return;
    case POSTFLIGHT_PLAYER_READY:
        (void)postflight_player_readiness(h); return;
    }
    abort();
}
