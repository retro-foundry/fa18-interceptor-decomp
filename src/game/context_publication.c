#include "game/context_publication.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"

static ContextPublicationResult consume(const ContextPublicationHooks *h,enum ContextPublicationChild child) {
    if(!h->consume) abort();
    return h->consume(h->context,child);
}
static uint8_t test(const ContextPublicationHooks *h,const uint8_t *address) {
    uint8_t value=*address;
return value;
}
static void byte(const ContextPublicationHooks *h,uint8_t *address,uint8_t value) {
    *address = value;
}
static void word(const ContextPublicationHooks *h,uint8_t *address,uint16_t value) {
    *(GameWord *)address = value;
}
CommandPublicationResult publish_context_toggle_command_result(uint8_t event,uint8_t *flag,const ContextPublicationHooks *h) {
    byte(h,flag,test(h,flag)?0:1); return publish_command_event_result(event,h->publication);
}
void publish_context_record_command(uint32_t event,int16_t index,const ContextPublicationHooks *h) {
    ContextPublicationResult child;
    ControlRecord *record;
    uint8_t type;
    native_game_image.page.c4.vars.update_mask = (uint8_t)(0xff); word(h,((uint8_t *)&native_game_image.page.c4.vars.u593A.selection_marker),0xffff); native_game_image.page.c4.vars.fire_state = (uint8_t)(0xfe);
    native_game_image.page.c4.vars.target_record = (uint16_t)((uint16_t)index);

    native_game_image.page.c4.vars.view_record = (int16_t)((uint16_t)((uint16_t)index<<9));
    child=consume(h,CONTEXT_PUBLISH_ZOOM); event=child.event;
    if(((uint8_t)native_game_image.page.c4.vars.context_select)) {
        native_game_image.page.c4.vars.context_select = (uint8_t)(native_game_image.page.c4.vars.context_publish_return_mode); native_game_image.page.c4.vars.redraw_first = (uint8_t)(3);
    } else {

        record = control_record_at((int32_t)child.record_offset);
        native_game_image.page.c4.vars.origin_angle_history = (uint16_t)(record->u66.s66.f68);
        type=record->f62;
        type&=0xf0;

        if(type!=0x30) event=select_zero_view_mode(event,h->view);
        else {
            native_game_image.page.c4.vars.span_origin = (uint16_t)(0x32); native_game_image.page.c4.vars.span_origin_y = (int16_t)(0x320);
            native_game_image.page.c4.vars.view_mode = 0;
            event=consume(h,CONTEXT_PUBLISH_VIEW).event;
            /* The called C1BA86 already published once. The source still
             * reaches the queue tail again; KEY_TAKEN decides any second write. */
            word(h,((uint8_t *)&native_game_image.page.c4.vars.line_last_row),0xa7);
        }
    }
    publish_command_event((uint8_t)event,h->publication);
}
void set_selected_record_request(uint8_t level,const ContextPublicationHooks *h) {
    ControlRecord *record = control_record_at((int32_t)((int32_t)((int16_t)native_game_image.page.c4.vars.script_record)));
    uint8_t value;

    value=record->u00.s00.u02.s02.f03;
    if(value&0x80u) return;

    value=record->f7C; record->f7C = level?value|0x80u:value&0x7fu;

}
void clear_matching_record_selection(const ContextPublicationHooks *h) {
    uint16_t selected=((uint16_t)native_game_image.page.c4.vars.selected_record),chosen;
    uint32_t causes;

    if(selected==0xffff) return;
    chosen=native_game_image.page.c4.vars.script_record;
    if(selected!=chosen) return;

    consume(h,CONTEXT_PUBLISH_SELECTION_TONE);
    native_game_image.page.c4.vars.selected_record = (int16_t)(0xffff);
    causes=native_game_image.page.c4.vars.u5B50.warning_causes&0xffffbdffu;
    native_game_image.page.c4.vars.u5B50.warning_causes = causes;
}
