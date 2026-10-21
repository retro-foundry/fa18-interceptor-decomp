#include "menu/menu_transition.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"

static void observe(const MenuTransitionHooks *h,enum MenuTransitionPhase phase,
                    uint32_t value,uint32_t extra,gaddr address) {
    if(h->observe) h->observe(h->context,phase,value,extra,address);
}
static MenuTransitionResult consume(const MenuTransitionHooks *h,enum MenuTransitionCall call,uint32_t value) {
    if(!h->consume) abort();
    return h->consume(h->context,call,value);
}
static uint8_t test(const MenuTransitionHooks *h,gaddr address) {
    uint8_t value=GAME_BYTE(address); observe(h,MENU_BYTE_TEST,value,0,address); return value;
}
static uint8_t byte_d0(const MenuTransitionHooks *h,gaddr address) {
    uint8_t value=GAME_BYTE(address); observe(h,MENU_BYTE_D0,value,0,address); return value;
}
static void byte(const MenuTransitionHooks *h,gaddr address,uint8_t value) {
    GAME_BYTE(address) = value; observe(h,MENU_BYTE_STORE,value,0,address);
}
static void word(const MenuTransitionHooks *h,gaddr address,uint16_t value) {
    GAME_WORD(address) = value; observe(h,MENU_WORD_STORE,value,0,address);
}
static void longword(const MenuTransitionHooks *h,gaddr address,uint32_t value) {
    GAME_LONG(address) = value; observe(h,MENU_LONG_STORE,value,0,address);
}
static void callback(const MenuTransitionHooks *h,gaddr value) {
    native_game_image.page.c1.vars.stage_callback = value; observe(h,MENU_CALLBACK,value,0,STAGE_CALLBACK);
}
static void queue(const MenuTransitionHooks *h,uint16_t **cursor,uint16_t value,int advance) {
    **cursor = value; observe(h,MENU_QUEUE_WORD,value,0,GAME_ADDR_OF(*cursor));
    if(advance) { ++*cursor; observe(h,MENU_QUEUE_ADVANCE,GAME_ADDR_OF(*cursor),0,0); }
}
void follow_top_level_menu(const MenuTransitionHooks *h) {
    uint8_t mode=native_game_image.page.c4.vars.mode_select,current;
    uint16_t *cursor=native_game_image.page.c4.vars.u574A.words;
    uint16_t code=0;
    observe(h,MENU_FOLLOW_LOCALS,mode,0,GAME_ADDR_OF(cursor));
    if(test(h,SEQUENCE_PHASE)) {
        native_game_image.page.c4.vars.sequence_phase = (uint8_t)(0);
        observe(h,MENU_PHASE_SUBTRACT,native_game_image.page.c4.vars.u574A.words[20],0,0);
        if(native_game_image.page.c4.vars.u574A.words[20]==6) return;
        consume(h,MENU_PHASE_RESET,0); callback(h,0xc0fbe0u); return;
    }
    current=byte_d0(h,MODE_SELECT);
    if((int8_t)current>0) {
        native_game_image.page.c4.vars.master_volume_target = (uint32_t)(0); consume(h,MENU_POSITIVE_RESET,0);
        consume(h,MENU_POSITIVE_CLEAR,0);
        observe(h,MENU_COMPARE_BYTE,mode,0x7f,0);
        if(mode==0x7f) code=0x65;
        else {
            observe(h,MENU_COMPARE_BYTE,mode,1,0);
            if(mode==1) code=0x66;
            else {
                observe(h,MENU_COMPARE_BYTE,mode,2,0);
                if(mode==2) code=0x67;
                else {
                    observe(h,MENU_COMPARE_BYTE,mode,0x7d,0);
                    if(mode==0x7d) code=0x68;
                    else {
                        observe(h,MENU_COMPARE_BYTE,mode,9,0);
                        if(mode==9) code=0x69;
                        else if(test(h,0xc45792u)) code=0x6b;
                    }
                }
            }
        }
        if(code) { queue(h,&cursor,code,1); if(code==0x6b) native_game_image.page.c4.vars.menu_table_action = (uint8_t)(0); }
        queue(h,&cursor,0,0);
        current=byte_d0(h,SEQUENCE_FLAG);
        if(!current) {
            current=native_game_image.page.c4.vars.u5B58.s5B58.sound_flags; observe(h,MENU_BIT_TEST,current,7,0);
            native_game_image.page.c4.vars.post_input_countdown = (uint16_t)((current&0x80u)?0xd2:0x96);
        } else native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(0x96);
        callback(h,0xc0feceu); return;
    }
    current=byte_d0(h,MODE_SELECT);
    if((int8_t)current<0) {
        consume(h,MENU_NEGATIVE_RESET,0); consume(h,MENU_NEGATIVE_CLEAR,0);
        current=byte_d0(h,MODE_SELECT); observe(h,MENU_COMPARE_BYTE,current,0xff,0);
        if(current==0xff) callback(h,0xc1017eu);
        else {
            consume(h,MENU_OTHER_CLEAR,0); consume(h,MENU_SUMMARY,0);
            queue(h,&cursor,0x57,1); queue(h,&cursor,0,0); callback(h,0xc0fe36u);
        }
        native_game_image.page.c4.vars.mode_select = (uint8_t)(0);
    } else native_game_image.page.c4.vars.sequence_phase = (uint8_t)(0);
}
static void refresh(const MenuTransitionHooks *h) {
    uint8_t pose=byte_d0(h,SCENE_POSE_ENTRY);
    observe(h,MENU_POSE_SUBTRACT,pose,0,0);
    if(pose==3) native_game_image.page.c4.vars.postflight_failure_input = (uint8_t)(0x11);
    consume(h,MENU_REFRESH,0);
}
static void mode_nine(const MenuTransitionHooks *h) {
    native_game_image.page.c4.vars.scene_pose_entry = (uint8_t)(3); observe(h,MENU_FULL_D0,0,0,0);
    native_game_image.page.c4.vars.context_state = (uint8_t)(0); native_game_image.page.c4.vars.pause_a = (uint8_t)(0);
    consume(h,MENU_MODE_NINE_ROOT,0); consume(h,MENU_MODE_NINE_POSITION,0);
    consume(h,MENU_MODE_NINE_RESET,0); observe(h,MENU_FULL_D0,1,0,0);
    native_game_image.page.c4.vars.context_gate = (uint8_t)(1); native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1);
    observe(h,MENU_FULL_D0,0,0,0); native_game_image.page.c4.vars.span_origin = (uint16_t)(0); native_game_image.page.c4.vars.span_origin_y = (int16_t)(0);
    consume(h,MENU_MODE_NINE_VIEW,0); native_game_image.page.c4.vars.update_mask = (uint8_t)(0xff); native_game_image.page.c4.vars.context_select = (uint8_t)(0);
    callback(h,0xc101fcu);
}
static void demonstration(const MenuTransitionHooks *h) {
    native_game_image.page.c4.vars.post_input_event = (uint8_t)(1); callback(h,0xc0fa04u);
}
void advance_delayed_menu(const MenuTransitionHooks *h) {
    int16_t mode=(int8_t)native_game_image.page.c4.vars.mode_select,delay=((int16_t)native_game_image.page.c4.vars.post_input_countdown);
    int offset;
    uint16_t request;
    observe(h,MENU_DELAY_LOCALS,(uint16_t)mode,(uint16_t)delay,0);
    if(delay>=0) return;
    native_game_image.page.c4.vars.volume_fading = (uint8_t)(0); consume(h,MENU_STOP_ZERO,0); consume(h,MENU_STOP_ONE,1);
    longword(h,MASTER_VOLUME,0x3f0000);
    observe(h,MENU_WORD_D0,(uint16_t)mode,0,0);
    observe(h,MENU_COMPARE_WORD,(uint16_t)mode,3,0);
    if((uint16_t)mode>=3) observe(h,MENU_COMPARE_WORD,(uint16_t)mode,8,0);
    if((uint16_t)mode>=3 && (uint16_t)mode<=8) consume(h,MENU_SOUND_PAIR,40);
    else {
        uint8_t sound=native_game_image.page.c4.vars.u5B58.s5B58.sound_flags; observe(h,MENU_BIT_TEST,sound,4,0);
        consume(h,(sound&0x10u)?MENU_NOISE:MENU_SCRIPTED_NOISE,8);
    }
    native_game_image.page.c4.vars.line_last_row = (uint16_t)(0xb3); consume(h,MENU_DELAY_RESET,0);
    native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(4); native_game_image.page.c4.vars.postflight_reset_remaining = (uint8_t)(3); native_game_image.page.c4.vars.attempts_left = (uint8_t)(2);
    consume(h,MENU_DELAY_ROOT,0); native_game_image.page.c4.vars.post_input_event = (uint8_t)(0); native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1);
    native_game_image.page.c4.vars.redraw_first = (uint8_t)(3); native_game_image.page.c4.vars.viewport_target = (uint8_t)(native_game_image.page.c4.vars.viewport_mode);
    consume(h,MENU_DELAY_VIEWPORT,0); callback(h,0xc103e4u);
    native_game_image.page.c4.vars.scene_pose_entry = (uint8_t)(3); native_game_image.page.c4.vars.postflight_failure_input = (uint8_t)(0x11);
    observe(h,MENU_TABLE_BEGIN,(uint16_t)mode,0,0);
    /* Read all six keys from the original eight-byte key/BRA table, in the
     * source's reverse scan order. The static audit seals every arm. */
    for(offset=40;offset>=0;offset-=8) {
        uint32_t key=(*(uint32_t *)((uint8_t *)&native_game_image.page.c0.vars.var_C0FFDE + (int32_t)offset));
        observe(h,MENU_TABLE_NEXT,(uint32_t)offset,0,0);
        observe(h,MENU_TABLE_COMPARE,(uint16_t)mode,key,0);
        if(key==(uint16_t)mode) break;
    }
    if(offset<0) observe(h,MENU_TABLE_NEXT,(uint32_t)offset,0,0);
    switch(offset) {
    case 0: mode_nine(h); break;
    case 8:
        native_game_image.page.c4.vars.postflight_reset_remaining = (uint8_t)(1); native_game_image.page.c4.vars.line_last_row = (uint16_t)(0xa7);
        native_game_image.page.c4.vars.context_started = (uint8_t)(0xff); native_game_image.page.c4.vars.origin_adjustment_mode = (uint8_t)(3); native_game_image.page.c4.vars.scene_pose_entry = (uint8_t)(2);
        consume(h,MENU_MODE_RESTORE,0); consume(h,MENU_MODE_RESTORE_STATE,0);
        consume(h,MENU_MODE_RESTORE_POSITION,0); consume(h,MENU_MODE_RESTORE_ROOT,0);
        native_game_image.page.c4.vars.pause_a = (uint8_t)(0); callback(h,0xc10272u); break;
    case 16: native_game_image.page.c4.vars.scene_pose_entry = (uint8_t)(0); break;
    case 24:
        native_game_image.page.c4.vars.line_last_row = (uint16_t)(0xa7); native_game_image.page.c4.vars.context_started = (uint8_t)(0xff); consume(h,MENU_MODE_TWO_ROOT,0);
        observe(h,MENU_FULL_D0,0,0,0); native_game_image.page.c4.vars.pause_a = (uint8_t)(0);
        observe(h,MENU_FULL_D0,1,0,0); native_game_image.page.c4.vars.context_select = (uint8_t)(1); native_game_image.page.c4.vars.context_state = (uint8_t)(0);
        native_game_image.page.c4.vars.context_smooth = (uint8_t)(1); native_game_image.page.c4.vars.target_record = (uint16_t)(4); native_game_image.page.c4.vars.view_record = (int16_t)(0x800); native_game_image.page.c4.vars.view_side = (uint8_t)(3);
        request=native_game_image.page.c4.vars.u6986.secondary_request_flags|0x100u;
        observe(h,MENU_REQUEST_WORD,native_game_image.page.c4.vars.u6986.secondary_request_flags,0,0);
        word(h,SECONDARY_REQUEST_FLAGS,request); callback(h,0xc10272u); break;
    case 32:
        consume(h,MENU_MODE_ONE_ROOT,0); native_game_image.page.c4.vars.postflight_reset_remaining = (uint8_t)(5); callback(h,0xc101fcu); break;
    case 40: demonstration(h); break;
    default: break;
    }
    refresh(h);
}
void start_menu_alert_pair(uint32_t argument,const MenuTransitionHooks *h) {
    uint8_t enabled=native_game_image.page.c4.vars.u5B58.s5B58.command_gear_gate_02;
    observe(h,MENU_BIT_TEST,enabled,2,0);
    if(!(enabled&4u)) return;
    consume(h,MENU_PAIR_FIRST,argument); consume(h,MENU_PAIR_SECOND,argument);
}
static uint32_t divide_word(uint32_t value,uint16_t divisor) {
    uint32_t quotient=value/divisor;
    return quotient>0xffffu?value:((value%divisor)<<16)|quotient;
}
static MenuTransitionResult field(const MenuTransitionHooks *h,enum MenuTransitionCall call,
                                  uint32_t value,gaddr text,unsigned offset,unsigned width) {
    observe(h,MENU_FORMAT_FIELD,value,(offset<<8)|width,text); return consume(h,call,value);
}
void format_menu_summary(const MenuTransitionHooks *h) {
    static const struct { unsigned record_offset; gaddr text; unsigned offset,width; } fields[]={
        {0x36,0xc3f558u,0x25,3},{0x38,0xc3f583u,0x25,3},
        {0x3a,0xc3f5d9u,0x17,5},{0x3c,0xc3f5d9u,0x20,4},
        {0x3e,0xc3f601u,0x17,5},{0x40,0xc3f601u,0x20,4},
        {0x42,0xc3f629u,0x17,5},{0x44,0xc3f629u,0x20,4}
    };
    MenuTransitionResult result={0,native_game_image.page.c1.vars.mode_table};
    uint32_t packed;
    unsigned i;
    observe(h,MENU_FORMAT_BEGIN,0,0,result.record);
    for(i=0;i<8;++i) {
        result.value=(result.value&0xffff0000u)|((uint16_t)*(GameWord *)(GAME_PTR(uint8_t, result.record) + (fields[i].record_offset)));
        observe(h,MENU_WORD_D0,result.value,0,0);
        result=field(h,(enum MenuTransitionCall)(MENU_FIELD_FIRST+i),result.value,
                     fields[i].text,fields[i].offset,fields[i].width);
    }
    result.value=((uint32_t)stream_long((result.record) + 8u)); observe(h,MENU_LONG_D0,result.value,0,0);
    observe(h,MENU_DIVIDE,3600,0,0); packed=divide_word(result.value,3600);
    observe(h,MENU_SAVE_TIME,packed,0,0); result.value=(uint32_t)(int32_t)(int16_t)packed;
    observe(h,MENU_EXTEND_TIME,result.value,0,0);
    result=field(h,MENU_FIELD_HOURS,result.value,0xc3f655u,0x17,4);
    observe(h,MENU_RESTORE_TIME,packed,0,0);
    packed=(packed<<16)|(packed>>16); observe(h,MENU_SWAP_TIME,packed,0,0);
    packed=(uint32_t)(int32_t)(int16_t)packed; observe(h,MENU_EXTEND_TIME,packed,0,0);
    observe(h,MENU_DIVIDE,60,0,0); result.value=(uint32_t)(int32_t)(int16_t)divide_word(packed,60);
    observe(h,MENU_EXTEND_TIME,result.value,0,0);
    result=field(h,MENU_FIELD_MINUTES,result.value,0xc3f655u,0x21,2);
    result.value=(result.value&0xffff0000u)|((uint16_t)stream_word((result.record) + 70u));
    observe(h,MENU_WORD_D0,result.value,0,0);
    result=field(h,MENU_FIELD_NINTH,result.value,0xc3f67fu,0x17,4);
    result.value=(result.value&0xffff0000u)|((uint16_t)stream_word((result.record) + 72u));
    observe(h,MENU_WORD_D0,result.value,0,0);
    field(h,MENU_FIELD_LAST,result.value,0xc3f69du,0x17,4);
}
