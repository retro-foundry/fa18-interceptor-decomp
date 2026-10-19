#include "game/context_publication.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"

static void observe(const ContextPublicationHooks *h,enum ContextPublicationPhase phase,
                    uint32_t value,uint32_t limit,gaddr address) {
    if(h->observe) h->observe(h->context,phase,value,limit,address);
}
static ContextPublicationResult consume(const ContextPublicationHooks *h,enum ContextPublicationChild child) {
    if(!h->consume) abort();
    return h->consume(h->context,child);
}
static uint8_t test(const ContextPublicationHooks *h,gaddr address) {
    uint8_t value=GAME_REF(Shape_b0, address)->b0;
    observe(h,CONTEXT_PUBLISH_BYTE_TEST,value,0,address); return value;
}
static void byte(const ContextPublicationHooks *h,gaddr address,uint8_t value) {
    GAME_REF(Shape_b0, address)->b0 = value; observe(h,CONTEXT_PUBLISH_BYTE_STORE,value,0,address);
}
static void word(const ContextPublicationHooks *h,gaddr address,uint16_t value) {
    GAME_REF(Shape_w0, address)->w0 = value; observe(h,CONTEXT_PUBLISH_WORD_STORE,value,0,address);
}
void publish_context_detail_command(uint8_t event,const ContextPublicationHooks *h) {
    set_context_view_detail(4,h->view); publish_command_event(event,h->publication);
}
uint8_t publish_context_toggle_command(uint8_t event,gaddr flag,const ContextPublicationHooks *h) {
    return publish_context_toggle_command_result(event,flag,h).event;
}
CommandPublicationResult publish_context_toggle_command_result(uint8_t event,gaddr flag,const ContextPublicationHooks *h) {
    byte(h,flag,test(h,flag)?0:1); return publish_command_event_result(event,h->publication);
}
void publish_context_record_command(uint32_t event,int16_t index,const ContextPublicationHooks *h) {
    ContextPublicationResult child;
    ControlRecord *record;
    uint8_t type;
    byte(h,UPDATE_MASK,0xff); word(h,SELECTION_MARKER,0xffff); byte(h,FIRE_STATE,0xfe);
    word(h,TARGET_RECORD,(uint16_t)index);
    observe(h,CONTEXT_PUBLISH_INDEX_SCALE,(uint16_t)index,0,0);
    word(h,VIEW_RECORD,(uint16_t)((uint16_t)index<<9));
    child=consume(h,CONTEXT_PUBLISH_ZOOM); event=child.event;
    if(test(h,CONTEXT_SELECT)) {
        byte(h,CONTEXT_SELECT,native_game_image.page.c4.vars.context_publish_return_mode); byte(h,REDRAW_FIRST,3);
    } else {
        observe(h,CONTEXT_PUBLISH_RECORD_BASE,0,0,CONTROL_RECORDS);
        record = CONTROL_RECORD(CONTROL_RECORDS+(gaddr)(int32_t)child.record_offset);
        word(h,ORIGIN_ANGLE_HISTORY,record->u66.s66.f68);
        type=record->f62; observe(h,CONTEXT_PUBLISH_RECORD_KIND,type,0,0);
        type&=0xf0; observe(h,CONTEXT_PUBLISH_RECORD_MASK,type,0,0);
        observe(h,CONTEXT_PUBLISH_RECORD_COMPARE,type,0x30,0);
        if(type!=0x30) event=select_zero_view_mode(event,h->view);
        else {
            word(h,SPAN_ORIGIN,0x32); word(h,SPAN_ORIGIN_Y,0x320);
            native_game_image.page.c4.vars.view_mode = 0; observe(h,CONTEXT_PUBLISH_BYTE_ZERO,0,0,VIEW_MODE);
            event=consume(h,CONTEXT_PUBLISH_VIEW).event;
            /* The called C1BA86 already published once. The source still
             * reaches the queue tail again; KEY_TAKEN decides any second write. */
            word(h,LINE_LAST_ROW,0xa7);
        }
    }
    publish_command_event((uint8_t)event,h->publication);
}
void set_selected_record_request(uint8_t level,const ContextPublicationHooks *h) {
    ControlRecord *record = CONTROL_RECORD(CONTROL_RECORDS+(gaddr)(int32_t)((int16_t)native_game_image.page.c4.vars.script_record));
    uint8_t value;
    observe(h,CONTEXT_PUBLISH_SELECTED_RECORD,0,0,CONTROL_ADDR(record));
    value=record->u00.s00.u02.s02.f03; observe(h,CONTEXT_PUBLISH_BIT_TEST,value,7,CONTROL_ADDR(record)+3);
    if(value&0x80u) return;
    observe(h,CONTEXT_PUBLISH_BYTE_TEST,level,0,0);
    value=record->f7C; record->f7C = level?value|0x80u:value&0x7fu;
    observe(h,level?CONTEXT_PUBLISH_BIT_SET:CONTEXT_PUBLISH_BIT_CLEAR,value,7,CONTROL_ADDR(record)+0x7c);
}
void clear_matching_record_selection(const ContextPublicationHooks *h) {
    uint16_t selected=((uint16_t)native_game_image.page.c4.vars.selected_record),chosen;
    uint32_t causes;
    observe(h,CONTEXT_PUBLISH_SELECTED_READ,selected,0,0);
    observe(h,CONTEXT_PUBLISH_SELECTED_COMPARE,selected,0xffff,0);
    if(selected==0xffff) return;
    chosen=native_game_image.page.c4.vars.script_record; observe(h,CONTEXT_PUBLISH_CHOSEN_COMPARE,selected,chosen,0);
    if(selected!=chosen) return;
    observe(h,CONTEXT_PUBLISH_SELECTION_TONE_ID,0x4016,0,0);
    consume(h,CONTEXT_PUBLISH_SELECTION_TONE);
    word(h,SELECTED_RECORD,0xffff);
    causes=native_game_image.page.c4.vars.u5B50.warning_causes&0xffffbdffu;
    native_game_image.page.c4.vars.u5B50.warning_causes = causes; observe(h,CONTEXT_PUBLISH_WARNING_MASK,causes,0,WARNING_CAUSES);
}
