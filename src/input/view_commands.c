/* C1B77C-C1BB76: view mode, context detail, origin range and zoom commands. */
#include "input/view_commands.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"

#define VIEW_MODE_AUXILIARY 0xc457a8u
#define VIEW_MODE_COMPANION 0xc457a9u
#define VIEW_REFRESH_REQUEST 0xc45891u
#define VIEW_SPAN_OFFSETS 0xc1bad4u

static void byte(const ViewCommandHooks *h,uint8_t *address,uint8_t value) {
    *address = value;
}
static void word(const ViewCommandHooks *h,uint8_t *address,uint16_t value) {
    *(GameWord *)address = value;
}
/* The two bytes of the pending command word (PENDING_COMMAND_WORD_B, then +1). */
#define PENDING_B0 (&native_game_image.page.c4.vars.u599C.pending_command_word_b_byte)
#define PENDING_B1 (PENDING_B0 + 1)
GAME_STATIC_CHECK(pending_command_byte_address, offsetof(union GameImage, page.c4.vars.u599C.pending_command_word_b_byte) == PENDING_COMMAND_WORD_B - 0xC00000u);
static void request(const ViewCommandHooks *h, uint8_t *address, unsigned bit) {
    uint8_t old=*address; *address = old|(1u<<bit);

}
static int compare(const ViewCommandHooks *h,uint8_t value,uint8_t limit) {
return (int8_t)value-(int8_t)limit;
}
ViewActionOutput set_context_view_detail_result(unsigned value,const ViewCommandHooks *h) {

    native_game_image.page.c4.vars.view_side = (uint8_t)((uint8_t)value); native_game_image.page.c4.vars.update_mask = (uint8_t)(0xff);
    if(!((uint8_t)native_game_image.page.c4.vars.fire_state)) native_game_image.page.c4.vars.fire_state = (uint8_t)(0xff);
    return (ViewActionOutput){.kind=VIEW_ACTION_DETAIL,.detail=(uint8_t)value};
}
static void origin_level(const ViewCommandHooks *h,uint8_t value) {
    native_game_image.page.c4.vars.context_select = (uint8_t)(value); native_game_image.page.c4.vars.update_mask = (uint8_t)(0xff);
    if(!((uint8_t)native_game_image.page.c4.vars.fire_state)) native_game_image.page.c4.vars.fire_state = (uint8_t)(0xff);
}
static ViewActionOutput origin_range(const ViewCommandHooks *h,int increase) {
    uint8_t old=native_game_image.page.c4.vars.context_select,value;
    uint32_t middle;

    if(!old || ((uint8_t)native_game_image.page.c4.vars.context_state))
        return (ViewActionOutput){.kind=VIEW_ACTION_ORIGIN_LEVEL,.origin_level=old};
    if(!increase) request(h, PENDING_B0, 3);
    if(((uint8_t)native_game_image.page.c4.vars.pause_a)) {
        middle=native_game_image.page.c4.vars.selector_origin[1];

        middle=increase?middle+0x02000000u:middle-0x02000000u;

        if(increase?(int32_t)middle>0x08000000:(int32_t)middle<0x01000000) {
            middle=increase?0x08000000u:0x01000000u;

        }
        native_game_image.page.c4.vars.selector_origin[1] = middle;

        native_game_image.page.c4.vars.update_mask = (uint8_t)(0xff);
        return (ViewActionOutput){.kind=VIEW_ACTION_ORIGIN_LEVEL,.origin_level=old};
    }
    if(increase) {
        value=(uint8_t)(old+1);
        if(!value) { value=1; }
        else {

            if((int8_t)value>=4) { value=4; }
        }
    } else {
        value=(uint8_t)(old-1);
        if((int8_t)old<=1) { value=0xff; }
    }
    origin_level(h,value);
    return (ViewActionOutput){.kind=VIEW_ACTION_ORIGIN_LEVEL,.origin_level=value};
}
static ViewCommandExecution finish_mode(uint32_t event,const ViewCommandHooks *h) {
    ControlRecord *record;
    uint8_t value,type;
    int16_t span;
    uint16_t row;
    event=h->consume(h->context,VIEW_COMMAND_ZOOM_MAXIMUM);
    word(h,((uint8_t *)&native_game_image.page.c4.vars.u5936.target_mark),0xffff); native_game_image.page.c4.vars.update_mask = (uint8_t)(0xff);
    native_game_image.page.c4.vars.view_mode_companion = (uint8_t)(0); native_game_image.page.c4.vars.mission_flags_b[5] = (uint8_t)(0xff);
    record = control_record_at((int32_t)native_game_image.page.c4.vars.view_record);

    type=record->f62;
    type&=0xf0;
    if(!compare(h,type,0x30))
        return (ViewCommandExecution){event,{.kind=VIEW_ACTION_RECORD_TYPE,.record_type=type}};
    value=native_game_image.page.c4.vars.view_mode;
    if(compare(h,value,3)>=0) {
        if(compare(h,value,9)<=0 || compare(h,value,12)>=0) {
            row=0xb3;
            if(compare(h,value,5)<0 || compare(h,value,7)>0) {
                row=0xa7;
            }

            if(row==native_game_image.page.c4.vars.line_last_row) {
                native_game_image.page.c4.vars.span_origin = (uint16_t)(0x32); native_game_image.page.c4.vars.span_origin_y = (int16_t)(0x320);
                return (ViewCommandExecution){event,{.kind=VIEW_ACTION_MODE,.mode=value}};
            }
        }
    }

    value=native_game_image.page.c4.vars.view_mode;
    span=native_game_image.page.c1.vars.view_span_offsets[(int8_t)value];

    native_game_image.page.c4.vars.span_origin = (uint16_t)((uint16_t)span);

    native_game_image.page.c4.vars.span_origin_y = (int16_t)((uint16_t)((uint16_t)span<<4));
    return finish_view_redraw_result(event,h);
}
uint32_t finish_view_redraw(uint32_t event,const ViewCommandHooks *h) {
    return finish_view_redraw_result(event,h).event;
}
ViewCommandExecution finish_view_redraw_result(uint32_t event,const ViewCommandHooks *h) {
    uint8_t value;
    uint16_t row;
    event=h->consume(h->context,VIEW_COMMAND_REDRAW);
    value=native_game_image.page.c4.vars.view_mode;
    if(compare(h,value,3)<0) row=0x90;
    else if(compare(h,value,9)<=0) goto extended_row;
    else if(compare(h,value,12)>=0) goto extended_row;
    else row=0x90;
    native_game_image.page.c4.vars.line_last_row = (uint16_t)(row);
    return (ViewCommandExecution){event,{.kind=VIEW_ACTION_MODE,.mode=value}};
extended_row:
    if(compare(h,value,4)<=0 || compare(h,value,8)>=0) row=0xa7;
    else row=0xb3;
    native_game_image.page.c4.vars.line_last_row = (uint16_t)(row);
    return (ViewCommandExecution){event,{.kind=VIEW_ACTION_MODE,.mode=value}};
}
uint32_t select_zero_view_mode(uint32_t event,const ViewCommandHooks *h) {
    return select_zero_view_mode_result(event,h).event;
}
ViewCommandExecution select_zero_view_mode_result(uint32_t event,const ViewCommandHooks *h) {
native_game_image.page.c4.vars.view_mode_auxiliary = (uint8_t)(0);
    native_game_image.page.c4.vars.view_mode = (uint8_t)(0); native_game_image.page.c4.vars.redraw_first = (uint8_t)(3); return finish_mode(event,h);
}

int is_view_command(enum CommandAction action) {
    switch(action) {
    case COMMAND_CONTEXT_VIEW_DECREMENT: case COMMAND_CONTEXT_VIEW_INCREMENT:
    case COMMAND_CONTEXT_VIEW_ALTERNATE: case COMMAND_VIEW_ZERO: case COMMAND_VIEW_ONE:
    case COMMAND_VIEW_INCREMENT: case COMMAND_VIEW_DECREMENT: case COMMAND_VIEW_TWELVE:
    case COMMAND_VIEW_THIRTEEN: case COMMAND_VIEW_THREE: case COMMAND_VIEW_NINE:
    case COMMAND_VIEW_TOGGLE: case COMMAND_VIEW_EIGHT: case COMMAND_FIRE_REQUEST:
    case COMMAND_ZOOM_OUT: case COMMAND_ZOOM_IN: return 1;
    default: return 0;
    }
}
ViewCommandExecution execute_view_command_result(const CommandRequest *r,const ViewCommandHooks *h) {
    uint32_t event=r->raw_event;
    ViewActionOutput output={.kind=VIEW_ACTION_PRESERVE};
    uint8_t value,old;
    uint16_t scale;
    unsigned mode=0;
    if(!h || !h->consume || !is_view_command(r->action)) abort();
    switch(r->action) {
    case COMMAND_CONTEXT_VIEW_DECREMENT:
        value=((uint8_t)native_game_image.page.c4.vars.context_select);
        if(value) { output=origin_range(h,0); break; }
        /* The source then loads the same byte into its detail working value. */
        value=native_game_image.page.c4.vars.context_select;
        output=(ViewActionOutput){.kind=VIEW_ACTION_ORIGIN_LEVEL,.origin_level=value};
        if(value) { request(h, PENDING_B1, 4); output=set_context_view_detail_result(8,h); }
        else { request(h, PENDING_B0, 3); native_game_image.page.c4.vars.mission_flags_b[5] = (uint8_t)(0xff); }
        break;
    case COMMAND_CONTEXT_VIEW_ALTERNATE:
        value=native_game_image.page.c4.vars.context_select;
        output=(ViewActionOutput){.kind=VIEW_ACTION_ORIGIN_LEVEL,.origin_level=value};
        if(value) { request(h, PENDING_B1, 4); output=set_context_view_detail_result(8,h); }
        else { request(h, PENDING_B0, 3); native_game_image.page.c4.vars.mission_flags_b[5] = (uint8_t)(0xff); }
        break;
    case COMMAND_CONTEXT_VIEW_INCREMENT:
        request(h, PENDING_B1, 7); output=origin_range(h,1); break;
    case COMMAND_VIEW_THREE:
        request(h, PENDING_B0, 7); output=set_context_view_detail_result(3,h); break;
    case COMMAND_VIEW_NINE:
        request(h, PENDING_B1, 5); output=set_context_view_detail_result(9,h); break;
    case COMMAND_VIEW_EIGHT:
        request(h, PENDING_B1, 4); output=set_context_view_detail_result(8,h); break;
    case COMMAND_VIEW_TOGGLE:
        request(h, PENDING_B0, 5);
        if(((uint8_t)native_game_image.page.c4.vars.context_select)) { output=set_context_view_detail_result(1,h); break; }
        goto mode_zero;
    case COMMAND_VIEW_ZERO:
        request(h, PENDING_B0, 4);

        if(r->origin_mode) { output=set_context_view_detail_result(0,h); break; }
    mode_zero:
        return select_zero_view_mode_result(event,h);
    case COMMAND_VIEW_ONE:
        request(h, PENDING_B1, 0);

        if(r->origin_mode) { output=set_context_view_detail_result(4,h); break; }
        mode=6; goto set_mode;
    case COMMAND_VIEW_INCREMENT:
        request(h, PENDING_B0, 6);

        if(r->origin_mode) { output=set_context_view_detail_result(2,h); break; }
        native_game_image.page.c4.vars.view_mode_auxiliary = (uint8_t)(0);
        old=native_game_image.page.c4.vars.view_mode; value=(uint8_t)(old+1); native_game_image.page.c4.vars.view_mode = value;

        if(compare(h,value,11)<=0) return finish_mode(event,h);
        goto mode_zero;
    case COMMAND_VIEW_DECREMENT:
        request(h, PENDING_B1, 2);

        if(r->origin_mode) { output=set_context_view_detail_result(6,h); break; }
        native_game_image.page.c4.vars.view_mode_auxiliary = (uint8_t)(0);
        old=native_game_image.page.c4.vars.view_mode; value=(uint8_t)(old-1); native_game_image.page.c4.vars.view_mode = value;

        if((int8_t)old<1) { mode=11; goto store_mode; }
        if(!value || compare(h,value,11)>=0) goto mode_zero;
        return finish_mode(event,h);
    case COMMAND_VIEW_TWELVE: case COMMAND_VIEW_THIRTEEN:
        request(h, PENDING_B1, r->action==COMMAND_VIEW_TWELVE?3:1);

        if(r->origin_mode) { output=set_context_view_detail_result(r->action==COMMAND_VIEW_TWELVE?7:5,h); break; }
        mode=r->action==COMMAND_VIEW_TWELVE?12:13;
native_game_image.page.c4.vars.view_mode_auxiliary = (uint8_t)(0);
        native_game_image.page.c4.vars.update_mask = (uint8_t)(0xff); goto store_mode;
    set_mode:
        native_game_image.page.c4.vars.view_mode_auxiliary = (uint8_t)(0);
    store_mode:
        native_game_image.page.c4.vars.view_mode = (uint8_t)((uint8_t)mode); native_game_image.page.c4.vars.redraw_first = (uint8_t)(3);
        return finish_mode(event,h);
    case COMMAND_FIRE_REQUEST:
        request(h, PENDING_B1, 6); native_game_image.page.c4.vars.mission_flags_b[5] = (uint8_t)(5); break;
    case COMMAND_ZOOM_OUT:
        ((void)0);

        if(r->origin_mode && ((uint8_t)native_game_image.page.c4.vars.context_smooth)) { output=origin_range(h,0); break; }
        scale=native_game_image.page.c4.vars.zoom_scale;
        if((int16_t)scale>0x20) {

            native_game_image.page.c4.vars.zoom_scale = (uint16_t)((int16_t)scale>>1);
        }
        goto zoom_refresh;
    case COMMAND_ZOOM_IN:
        ((void)0);
        if(r->origin_mode && ((uint8_t)native_game_image.page.c4.vars.context_smooth)) {
            request(h, PENDING_B1, 7); output=origin_range(h,1); break;
        }
        scale=native_game_image.page.c4.vars.zoom_scale;
        if((int16_t)scale<0x80) {
native_game_image.page.c4.vars.zoom_scale = (uint16_t)(scale<<1);
        }
    zoom_refresh:
        native_game_image.page.c4.vars.display_update = (uint8_t)(3); native_game_image.page.c4.vars.mission_flags_b[5] = (uint8_t)(0xff);
        value=native_game_image.page.c4.vars.zoom_flags;
        value&=0x7f;
        output=(ViewActionOutput){.kind=VIEW_ACTION_ZOOM_FLAGS,.zoom_flags=value};
        if(!value) native_game_image.page.c4.vars.update_mask = (uint8_t)(0xff);
        scale=native_game_image.page.c4.vars.zoom_scale;
        old=native_game_image.page.c4.vars.zoom_flags;
        native_game_image.page.c4.vars.zoom_flags = scale==0x80?old|0x80:old&0x7f;

        break;
    default: abort();
    }
    return (ViewCommandExecution){event,output};
}
