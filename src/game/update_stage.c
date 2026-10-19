#include "game/update_stage.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"

static void observe(const UpdateStageHooks *hooks,enum UpdateStagePhase phase,
                    uint32_t value,uint32_t previous,uint32_t coarse,uint32_t flags,
                    gaddr record,uint8_t requests) {
    UpdateStageEvent event={phase,value,previous,coarse,flags,record,requests};
    if(hooks->observe) hooks->observe(hooks->context,&event);
}
static void classify_stage_rate(const UpdateStageHooks *hooks, ControlRecord *record) {
    UpdateStageEvent event={0};
    event.phase=UPDATE_STAGE_CLASSIFIED_RATE; event.record= CONTROL_ADDR(record);
    event.rate=classify_record_rate(record);
    if(hooks->observe) hooks->observe(hooks->context,&event);
}
static uint8_t reverse_cell(uint16_t x,uint16_t z) {
    return (uint8_t)((3u-(x&3u))+4u*(3u-(z&3u)));
}
static int origin_request_allowed(void) {
    return native_game_image.page.c4.vars.context_state!=2 || native_game_image.page.c4.vars.projection_y>-0x1000;
}
int advance_record_update_stage(RecordUpdateStageFrame *f,const UpdateStageHooks *hooks) {
#define STAGE_WAIT(selected,next) do { f->child=selected; f->phase=next; f->requests=requests; return 0; } while(0)
    uint8_t requests=f->requests,current,previous;
    uint32_t negated,old_value,coarse;
    uint16_t old_coarse;
    if(!hooks) abort();
    switch(f->phase) {
    case RECORD_STAGE_BEGIN: requests=0; break;
    case RECORD_STAGE_AFTER_RECORDS: goto after_records;
    case RECORD_STAGE_AFTER_ORIGIN: goto after_origin;
    case RECORD_STAGE_COMPLETE: return 1;
    default: abort();
    }
    current=native_game_image.page.c4.vars.view_octant; previous=native_game_image.page.c4.vars.view_octant_01;
    if(current!=previous) {
        native_game_image.page.c4.vars.view_octant_01 = current;
        if(!native_game_image.page.c4.vars.attitude_latch) requests|=0xbu;
    }
    negated=0u-native_game_image.page.c4.vars.u5A66.position_bias; old_value=native_game_image.page.c4.vars.position_bias_08;
    if(((int32_t)negated>=0xa000)!=((int32_t)old_value>=0xa000)) requests|=0xbu;
    native_game_image.page.c4.vars.position_bias_08 = negated;
    /* CLR.W, SWAP, ASR.L #5 produces an unsigned high-word key. */
    coarse=(negated>>16)>>5; old_coarse=native_game_image.page.c4.vars.control_vector_0c;
    if((uint16_t)coarse!=old_coarse) {
        if(native_game_image.page.c4.vars.context_state!=2) requests|=0xbu;
        native_game_image.page.c4.vars.control_vector_0c = (uint16_t)coarse;
    }
    observe(hooks,UPDATE_STAGE_PREPARED,negated,old_coarse,coarse,0,0,requests);
    STAGE_WAIT(UPDATE_STAGE_RECORDS,RECORD_STAGE_AFTER_RECORDS);
after_records:
    requests=f->result.requests;
    if(!native_game_image.page.c4.vars.context_select) {
        ControlRecord *record = CONTROL_RECORD(CONTROL_RECORDS+(gaddr)(int32_t)native_game_image.page.c4.vars.view_record);
        uint16_t x,z;
        observe(hooks,UPDATE_STAGE_RECORD_ROUTE,0,0,0,0,CONTROL_ADDR(record),requests);
        classify_stage_rate(hooks, record);
        x=record->u04.s04.u06.s06.u06.cell_x; native_game_image.page.c4.vars.grid_origin_x = x;
        z=record->u04.s04.u06.s06.u08.cell_z; native_game_image.page.c4.vars.grid_origin_z = z;
        native_game_image.page.c4.vars.selector_b = record->u0A.s0A.f0Ab;
        native_game_image.page.c4.vars.condition_byte_a = reverse_cell(x,z);
        observe(hooks,UPDATE_STAGE_RECORD_KEYS,x,z,0,0,CONTROL_ADDR(record),requests);
    } else {
        uint32_t x,z;
        uint16_t coarse_x,coarse_z;
        uint8_t first,second;
        observe(hooks,UPDATE_STAGE_ORIGIN_SAVE,0,0,0,0,0,requests);
        STAGE_WAIT(UPDATE_STAGE_ORIGIN,RECORD_STAGE_AFTER_ORIGIN);
after_origin:
        requests=f->result.requests;
        observe(hooks,UPDATE_STAGE_ORIGIN_RATE,0,0,0,0,CONTROL_RECORDS,requests);
        classify_stage_rate(hooks, CONTROL_RECORD(CONTROL_RECORDS));
        x=native_game_image.page.c4.vars.selector_origin[0]&0x1fffffffu; z=native_game_image.page.c4.vars.selector_origin[2]&0x1fffffffu;
        coarse_x=(uint16_t)((x>>16)>>4); coarse_z=(uint16_t)((z>>16)>>4);
        first=reverse_cell(coarse_x,coarse_z);
        coarse_x=(uint16_t)(coarse_x>>2); coarse_z=(uint16_t)(coarse_z>>2);
        second=reverse_cell(coarse_x,coarse_z);
        observe(hooks,UPDATE_STAGE_ORIGIN_KEYS,x,z,0,0,0,requests);
        if(first!=native_game_image.page.c4.vars.selector_b) {
            if(origin_request_allowed()) { requests=0xff; observe(hooks,UPDATE_STAGE_REQUEST_ALL,0,0,0,0,0,requests); }
            native_game_image.page.c4.vars.selector_b = first;
        }
        if(second!=((uint8_t)native_game_image.page.c4.vars.condition_byte_a)) {
            if(origin_request_allowed()) { requests=0xff; observe(hooks,UPDATE_STAGE_REQUEST_ALL,0,0,0,0,0,requests); }
            native_game_image.page.c4.vars.condition_byte_a = second;
        }
        if(coarse_x!=native_game_image.page.c4.vars.grid_origin_x) {
            requests=0xff; observe(hooks,UPDATE_STAGE_REQUEST_ALL,0,0,0,0,0,requests);
            native_game_image.page.c4.vars.grid_origin_x = coarse_x;
        }
        if(coarse_z!=native_game_image.page.c4.vars.grid_origin_z) {
            requests=0xff; observe(hooks,UPDATE_STAGE_REQUEST_ALL,0,0,0,0,0,requests);
            native_game_image.page.c4.vars.grid_origin_z = coarse_z;
        }
    }
    native_game_image.page.c4.vars.update_mask = (uint8_t)(native_game_image.page.c4.vars.update_mask|requests);
    observe(hooks,UPDATE_STAGE_DONE,native_game_image.page.c4.vars.update_mask,0,0,0,0,requests);
    f->requests=requests; f->phase=RECORD_STAGE_COMPLETE; return 1;
#undef STAGE_WAIT
}
void run_record_update_stage(const UpdateStageHooks *hooks) {
    RecordUpdateStageFrame frame={0};
    if(!hooks || !hooks->consume) abort();
    while(!advance_record_update_stage(&frame,hooks))
        frame.result=hooks->consume(hooks->context,frame.child);
}
void publish_resolved_view_keys(void) {
    RecordUpdateStageFrame frame={0};
    const UpdateStageHooks hooks={0};
    frame.phase=native_game_image.page.c4.vars.context_select?RECORD_STAGE_AFTER_ORIGIN:RECORD_STAGE_AFTER_RECORDS;
    if(!advance_record_update_stage(&frame,&hooks)) abort();
}
