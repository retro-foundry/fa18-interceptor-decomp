#include "menu/menu_transition.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"

static MenuTransitionResult consume_field(const MenuTransitionHooks *h,enum MenuTransitionCall call,uint32_t value,
                                          uint8_t *text,unsigned offset,unsigned width) {
    if(!h->consume) abort();
    return h->consume(h->context,call,value,text,offset,width);
}
static MenuTransitionResult consume(const MenuTransitionHooks *h,enum MenuTransitionCall call,uint32_t value) {
    return consume_field(h,call,value,NULL,0,0);
}
static uint8_t test(const MenuTransitionHooks *h,const uint8_t *address) {
    uint8_t value=*address;  return value;
}
static uint8_t byte_d0(const MenuTransitionHooks *h,const uint8_t *address) {
    uint8_t value=*address;  return value;
}
static void byte(const MenuTransitionHooks *h,uint8_t *address,uint8_t value) {
    *address = value;
}
static void word(const MenuTransitionHooks *h,uint8_t *address,uint16_t value) {
    *(GameWord *)address = value;
}
static void longword(const MenuTransitionHooks *h,uint8_t *address,uint32_t value) {
    *(GameLong *)address = value;
}
static void callback(const MenuTransitionHooks *h,enum StageRoutine value) {
    native_game_image.stage_callback = value;
}
static void queue(const MenuTransitionHooks *h,uint16_t **cursor,uint16_t value,int advance) {
    **cursor = value;
    if(advance) { ++*cursor;  }
}
void follow_top_level_menu(const MenuTransitionHooks *h) {
    uint8_t mode=native_game_image.mode_select,current;
    uint16_t *cursor=native_game_image.message_queue;
    uint16_t code=0;

    if(test(h,((uint8_t *)&native_game_image.sequence_phase))) {
        native_game_image.sequence_phase = (uint8_t)(0);

        if(native_game_image.message_queue[20]==6) return;
        consume(h,MENU_PHASE_RESET,0); callback(h,STAGE_C0FBE0); return;
    }
    current=byte_d0(h,((uint8_t *)&native_game_image.mode_select));
    if((int8_t)current>0) {
        native_game_image.master_volume_target = (uint32_t)(0); consume(h,MENU_POSITIVE_RESET,0);
        consume(h,MENU_POSITIVE_CLEAR,0);

        if(mode==0x7f) code=0x65;
        else {

            if(mode==1) code=0x66;
            else {

                if(mode==2) code=0x67;
                else {

                    if(mode==0x7d) code=0x68;
                    else {

                        if(mode==9) code=0x69;
                        else if(test(h,((uint8_t *)&native_game_image.menu_table_action))) code=0x6b;
                    }
                }
            }
        }
        if(code) { queue(h,&cursor,code,1); if(code==0x6b) native_game_image.menu_table_action = (uint8_t)(0); }
        queue(h,&cursor,0,0);
        current=byte_d0(h,((uint8_t *)&native_game_image.sequence_flag));
        if(!current) {
            current=((uint8_t)native_game_image.command_gear_gate);
            native_game_image.post_input_countdown = (uint16_t)((current&0x80u)?0xd2:0x96);
        } else native_game_image.post_input_countdown = (uint16_t)(0x96);
        callback(h,STAGE_ADVANCE_DELAYED_MENU); return;
    }
    current=byte_d0(h,((uint8_t *)&native_game_image.mode_select));
    if((int8_t)current<0) {
        consume(h,MENU_NEGATIVE_RESET,0); consume(h,MENU_NEGATIVE_CLEAR,0);
        current=byte_d0(h,((uint8_t *)&native_game_image.mode_select));
        if(current==0xff) callback(h,STAGE_C1017E);
        else {
            consume(h,MENU_OTHER_CLEAR,0); consume(h,MENU_SUMMARY,0);
            queue(h,&cursor,0x57,1); queue(h,&cursor,0,0); callback(h,STAGE_C0FE36);
        }
        native_game_image.mode_select = (uint8_t)(0);
    } else native_game_image.sequence_phase = (uint8_t)(0);
}
static void refresh(const MenuTransitionHooks *h) {
    uint8_t pose=byte_d0(h,((uint8_t *)&native_game_image.scene_pose_entry));

    if(pose==3) native_game_image.postflight_failure_input = (uint8_t)(0x11);
    consume(h,MENU_REFRESH,0);
}
static void mode_nine(const MenuTransitionHooks *h) {
    native_game_image.scene_pose_entry = (uint8_t)(3);
    native_game_image.context_state = (uint8_t)(0); native_game_image.pause_a = (uint8_t)(0);
    consume(h,MENU_MODE_NINE_ROOT,0); consume(h,MENU_MODE_NINE_POSITION,0);
    consume(h,MENU_MODE_NINE_RESET,0);
    native_game_image.context_gate = (uint8_t)(1); native_game_image.post_input_aux = (uint8_t)(1);
     native_game_image.span_origin = (uint16_t)(0); native_game_image.span_origin_y = (int16_t)(0);
    consume(h,MENU_MODE_NINE_VIEW,0); native_game_image.update_mask = (uint8_t)(0xff); native_game_image.context_select = (uint8_t)(0);
    callback(h,STAGE_RESET_MENU_VIEWPORT_AFTER_COUNTDOWN);
}
static void demonstration(const MenuTransitionHooks *h) {
    native_game_image.post_input_event = (uint8_t)(1); callback(h,STAGE_FINISH_POST_INPUT_FOLLOWUP);
}
void advance_delayed_menu(const MenuTransitionHooks *h) {
    int16_t mode=(int8_t)native_game_image.mode_select,delay=((int16_t)native_game_image.post_input_countdown);
    int offset;

    if(delay>=0) return;
    native_game_image.volume_fading = (uint8_t)(0); consume(h,MENU_STOP_ZERO,0); consume(h,MENU_STOP_ONE,1);
    native_game_image.master_volume = 0x3f0000;

    if((uint16_t)mode>=3 && (uint16_t)mode<=8) consume(h,MENU_SOUND_PAIR,40);
    else {
        uint8_t sound=((uint8_t)native_game_image.command_gear_gate);
        consume(h,(sound&0x10u)?MENU_NOISE:MENU_SCRIPTED_NOISE,8);
    }
    native_game_image.line_last_row = (uint16_t)(0xb3); consume(h,MENU_DELAY_RESET,0);
    native_game_image.post_input_countdown = (uint16_t)(4); native_game_image.postflight_reset_remaining = (uint8_t)(3); native_game_image.attempts_left = (uint8_t)(2);
    consume(h,MENU_DELAY_ROOT,0); native_game_image.post_input_event = (uint8_t)(0); native_game_image.post_input_aux = (uint8_t)(1);
    native_game_image.redraw_first = (uint8_t)(3); native_game_image.viewport_target = (uint8_t)(native_game_image.viewport_mode);
    consume(h,MENU_DELAY_VIEWPORT,0); callback(h,STAGE_LEAVE_MENU_AFTER_COUNTDOWN_C103E4);
    native_game_image.scene_pose_entry = (uint8_t)(3); native_game_image.postflight_failure_input = (uint8_t)(0x11);

    /* Read all six keys from the original eight-byte key/BRA table, in the
     * source's reverse scan order. The static audit seals every arm. */
    for(offset=40;offset>=0;offset-=8)
        if(native_game_image.mode_branch[offset/8].key==(uint16_t)mode) break;
    switch(offset) {
    case 0: mode_nine(h); break;
    case 8:
        native_game_image.postflight_reset_remaining = (uint8_t)(1); native_game_image.line_last_row = (uint16_t)(0xa7);
        native_game_image.context_started = (uint8_t)(0xff); native_game_image.origin_adjustment_mode = (uint8_t)(3); native_game_image.scene_pose_entry = (uint8_t)(2);
        consume(h,MENU_MODE_RESTORE,0); consume(h,MENU_MODE_RESTORE_STATE,0);
        consume(h,MENU_MODE_RESTORE_POSITION,0); consume(h,MENU_MODE_RESTORE_ROOT,0);
        native_game_image.pause_a = (uint8_t)(0); callback(h,STAGE_LEAVE_MENU_AFTER_COUNTDOWN_C10272); break;
    case 16: native_game_image.scene_pose_entry = (uint8_t)(0); break;
    case 24:
        native_game_image.line_last_row = (uint16_t)(0xa7); native_game_image.context_started = (uint8_t)(0xff); consume(h,MENU_MODE_TWO_ROOT,0);
         native_game_image.pause_a = (uint8_t)(0);
         native_game_image.context_select = (uint8_t)(1); native_game_image.context_state = (uint8_t)(0);
        native_game_image.context_smooth = (uint8_t)(1); native_game_image.target_record = (uint16_t)(4); native_game_image.view_record = (int16_t)(0x800); native_game_image.view_side = (uint8_t)(3);
        native_game_image.control[4].f02w = (uint16_t)(native_game_image.control[4].f02w|0x100u); callback(h,STAGE_LEAVE_MENU_AFTER_COUNTDOWN_C10272); break;
    case 32:
        consume(h,MENU_MODE_ONE_ROOT,0); native_game_image.postflight_reset_remaining = (uint8_t)(5); callback(h,STAGE_RESET_MENU_VIEWPORT_AFTER_COUNTDOWN); break;
    case 40: demonstration(h); break;
    default: break;
    }
    refresh(h);
}
void start_menu_alert_pair(uint32_t argument,const MenuTransitionHooks *h) {
    uint8_t enabled=((uint8_t)(native_game_image.command_gear_gate>>8));

    if(!(enabled&4u)) return;
    consume(h,MENU_PAIR_FIRST,argument); consume(h,MENU_PAIR_SECOND,argument);
}
static uint32_t divide_word(uint32_t value,uint16_t divisor) {
    uint32_t quotient=value/divisor;
    return quotient>0xffffu?value:((value%divisor)<<16)|quotient;
}
static MenuTransitionResult field(const MenuTransitionHooks *h,enum MenuTransitionCall call,
                                  uint32_t value,uint8_t *text,unsigned offset,unsigned width) {
    return consume_field(h,call,value,text,offset,width);
}
void format_menu_summary(const MenuTransitionHooks *h) {
    const struct { unsigned record_offset; uint8_t *text; unsigned offset,width; } fields[]={
        {0x36,(uint8_t *)native_game_image.message_flight_log_statistics.line2.text,35,3},{0x38,(uint8_t *)native_game_image.message_flight_log_statistics.line3.text,35,3},
        {0x3a,(uint8_t *)native_game_image.message_flight_log_statistics.line6.text,21,5},{0x3c,(uint8_t *)native_game_image.message_flight_log_statistics.line6.text,30,4},
        {0x3e,(uint8_t *)native_game_image.message_flight_log_statistics.line7.text,21,5},{0x40,(uint8_t *)native_game_image.message_flight_log_statistics.line7.text,30,4},
        {0x42,(uint8_t *)native_game_image.message_flight_log_statistics.line8.text,21,5},{0x44,(uint8_t *)native_game_image.message_flight_log_statistics.line8.text,30,4}
    };
    MenuTransitionResult result={0,(uint8_t *)native_game_image.player_log};
    uint32_t packed;
    unsigned i;

    for(i=0;i<8;++i) {
        result.value=(result.value&0xffff0000u)|((uint16_t)*(GameWord *)(result.record + fields[i].record_offset));

        result=field(h,(enum MenuTransitionCall)(MENU_FIELD_FIRST+i),result.value,
                     fields[i].text,fields[i].offset,fields[i].width);
    }
    result.value=*(const GameLong *)(result.record + 8);
     packed=divide_word(result.value,3600);
     result.value=(uint32_t)(int32_t)(int16_t)packed;

    result=field(h,MENU_FIELD_HOURS,result.value,(uint8_t *)native_game_image.message_flight_log_statistics.line10.text,21,4);

    packed=(packed<<16)|(packed>>16);
    packed=(uint32_t)(int32_t)(int16_t)packed;
     result.value=(uint32_t)(int32_t)(int16_t)divide_word(packed,60);

    result=field(h,MENU_FIELD_MINUTES,result.value,(uint8_t *)native_game_image.message_flight_log_statistics.line10.text,31,2);
    result.value=(result.value&0xffff0000u)|(uint16_t)*(const GameWord *)(result.record + 70);

    result=field(h,MENU_FIELD_NINTH,result.value,(uint8_t *)native_game_image.message_flight_log_statistics.line11.text,21,4);
    result.value=(result.value&0xffff0000u)|(uint16_t)*(const GameWord *)(result.record + 72);

    field(h,MENU_FIELD_LAST,result.value,(uint8_t *)native_game_image.message_flight_log_statistics.line12.text,21,4);
}
