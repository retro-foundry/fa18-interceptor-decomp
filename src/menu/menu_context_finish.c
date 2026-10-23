#include "menu/menu_context_finish.h"
#include "game/globals.h"
#include "audio/sound.h"
#include "flight/target_heading.h"
#include "game/shapes.h"
#include "menu/frame_layouts.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"

static int32_t consume(const MenuContextHooks *h,enum MenuContextChild child) {
    if(h && h->consume) return h->consume(h->context,child);
    if(child==MC_HEADING) return refresh_post_input_heading();
    if(child==MC_EXPIRY_TONE) { play_tone_2(); return 0; }
    abort();
}
static void byte(const MenuContextHooks *h,uint8_t *address,uint8_t value) { *address = value; }
static void word(const MenuContextHooks *h,uint16_t *address,uint16_t value) { *address = value; }
static void longword(const MenuContextHooks *h,uint32_t *address,uint32_t value) { *address = value; }
static uint8_t read_byte(const MenuContextHooks *h,const uint8_t *address) { return *address; }
static uint16_t read_word(const MenuContextHooks *h,const uint16_t *address) { return *address; }
static uint8_t subtract(const MenuContextHooks *h,uint8_t value,uint8_t amount) {
return (uint8_t)(value-amount);
}
static int test_byte(const MenuContextHooks *h,const uint8_t *address) { return *address!=0; }
static int expired(const MenuContextHooks *h) {
    uint16_t value=((uint16_t)native_game_image.page.c4.vars.post_input_countdown);
return (int16_t)value<0;
}
static void callback(const MenuContextHooks *h,enum StageRoutine entry) {
    native_game_image.page.c1.vars.stage_callback = entry;
}
static uint16_t mask_word(const MenuContextHooks *h,uint16_t *address,uint16_t mask,int set) {
    uint16_t value=read_word(h,address);

    value=set?(uint16_t)(value|mask):(uint16_t)(value&mask);
    word(h,address,value); return value;
}
void follow_menu_smoothing(const MenuContextHooks *h) {
    if(!subtract(h,((uint8_t)native_game_image.page.c4.vars.key_taken),2)) { consume(h,MC_CANCEL); return; }
    if(!(native_game_image.page.c4.vars.context_smooth != 0)) {
        if(!subtract(h,((uint8_t)native_game_image.page.c4.vars.message_state_c),1)) native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1);
        return;
    }
    native_game_image.page.c4.vars.context_smooth = (uint8_t)(0); consume(h,MC_SMOOTH_RESET);
native_game_image.page.c4.vars.pause_a = (uint8_t)(0);
native_game_image.page.c4.vars.redraw_first = (uint8_t)(3);
native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1); native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(2);
    if(subtract(h,((uint8_t)native_game_image.page.c4.vars.scene_pose_entry),3)) {
        callback(h,STAGE_QUEUE_MENU_SMOOTHING_MESSAGE); native_game_image.page.c4.vars.command_enable_gate = (uint8_t)(1);
        native_game_image.page.c4.vars.menu_transition_flag = (uint8_t)(0); native_game_image.page.c4.vars.context_state = (uint8_t)(6);
    } else callback(h,STAGE_RESET_MENU_SMOOTHING_VIEW);
}
void queue_menu_smoothing_message(const MenuContextHooks *h) {
native_game_image.page.c4.vars.context_smooth = (uint8_t)(0);
    if(!expired(h)) return;
native_game_image.page.c4.vars.post_input_aux = (uint8_t)(0);
    native_game_image.page.c4.vars.u574A.words[0] = (uint16_t)(0x4b); native_game_image.page.c4.vars.message_state_b = (uint8_t)(0); callback(h,STAGE_RESTART_MENU_SMOOTHING);
}
void restart_menu_smoothing(const MenuContextHooks *h) {
    uint8_t gate=((uint8_t)native_game_image.page.c4.vars.command_enable_gate);
    if(gate) return;
    native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(2); native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1); consume(h,MC_RESTART_RESET);
native_game_image.page.c4.vars.menu_transition_flag = (uint8_t)(1); native_game_image.page.c4.vars.context_gate = (uint8_t)(1); callback(h,STAGE_RESET_MENU_SMOOTHING_VIEW);
}
void reset_menu_smoothing_view(const MenuContextHooks *h) {
    uint8_t mode,flags;
    if(!expired(h)) return;
    native_game_image.page.c4.vars.context_smooth = (uint8_t)(1); consume(h,MC_REFRESH_VIEW); consume(h,MC_PRESET_POSITION);
native_game_image.page.c4.vars.origin_adjustment_mode = (uint8_t)(0);
    native_game_image.page.c4.vars.context_state = (uint8_t)(6); native_game_image.page.c4.vars.context_gate = (uint8_t)(0); mode=((uint8_t)native_game_image.page.c4.vars.mode_select);

    if((int8_t)mode>=3) {

        if((int8_t)mode<=8) {
            flags=native_game_image.page.c4.vars.u5B58.s5B58.sound_flags;
consume(h,(flags&16)?MC_NOISE:MC_ENGINE);
        }
    }
    callback(h,ROUTINE_AFTER_POST_INPUT);
}
void begin_menu_context(const MenuContextHooks *h) {
    uint8_t selected=((uint8_t)native_game_image.page.c4.vars.context_select);
    if(!selected) {
        native_game_image.page.c4.vars.context_started = (uint8_t)(1);
        native_game_image.page.c4.vars.context_state = (uint8_t)(0); native_game_image.page.c4.vars.context_gate = (uint8_t)(0); native_game_image.page.c4.vars.context_aux = (uint8_t)(0);
        native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(5); callback(h,ROUTINE_CONTEXT_STAGE);
    } else {
        uint8_t event=((uint8_t)native_game_image.page.c4.vars.post_input_event);
        if((int8_t)event<0) {
            native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(2); native_game_image.page.c4.vars.viewport_target = (uint8_t)(10);
            native_game_image.page.c1.vars.stage_callback = (uint32_t)(ROUTINE_VIEWPORT_CHANGE);
        }
    }
}
/* The queue cursor and the mode are plain locals (the original kept them in the caller's frame,
 * which setup.c never supplied). */
typedef struct { uint16_t *cursor; uint8_t mode; } QueueLocals;
static void queue_word(QueueLocals *local,const MenuContextHooks *h,uint16_t code,int advance) {
    *local->cursor = code;
    if(advance) ++local->cursor;
}
void queue_menu_context_command(const MenuContextHooks *h) {
    QueueLocals local={native_game_image.page.c4.vars.u574A.words,0}; uint8_t mode,flags; int32_t result;
    if(!expired(h)) return;
    mode=((uint8_t)native_game_image.page.c4.vars.mode_select); native_game_image.page.c4.vars.post_input_aux = (uint8_t)(0);
    local.mode=mode;

    if((int8_t)mode>=3) {

        if((int8_t)mode<=8) {
            result=consume(h,MC_HEADING);
            if(result>=0) queue_word(&local,h,0x58,1);
        }
    }
    mode=local.mode;
    if(mode==2) native_game_image.page.c4.vars.message_state_c = (uint8_t)(0xff);
    else {
        flags=read_byte(h,(uint8_t *)player_record()+4);
        queue_word(&local,h,(flags&8)?0x5a:0x59,1);
    }
    queue_word(&local,h,0,0); callback(h,STAGE_FINISH_MENU_CONTEXT_MESSAGE);
}
void finish_menu_context_message(const MenuContextHooks *h) {
    uint8_t state=((uint8_t)native_game_image.page.c4.vars.message_state_c);
    if((int8_t)state>=0) return;
native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1);
    mask_word(h,&native_game_image.page.c4.vars.u58CC.cockpit_flags,0x40,1); mask_word(h,&native_game_image.page.c4.vars.message_state,0x100,1);
    mask_word(h,&native_game_image.page.c4.vars.update_display_flags,2,1);
    if(!subtract(h,((uint8_t)native_game_image.page.c4.vars.mode_select),2)) native_game_image.page.c4.vars.text_always = (uint8_t)(1);
    consume(h,MC_MESSAGE_TIME); native_game_image.page.c4.vars.menu_time_saved = (uint32_t)(((uint32_t)native_game_image.page.c4.vars.readout_sample));
    native_game_image.page.c4.vars.menu_time_optional = (uint32_t)(native_game_image.page.c4.vars.readout_sample);
    native_game_image.page.c4.vars.u58DA.stream_skip = (uint16_t)(0); native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(3); callback(h,STAGE_EXPIRE_MENU_CONTEXT);
}
void expire_menu_context(const MenuContextHooks *h) {
    if(!expired(h)) return;
    native_game_image.page.c4.vars.post_input_expired = (uint8_t)(1); consume(h,MC_EXPIRY_TONE); callback(h,STAGE_AFTER_EXPIRY);
}
void queue_menu_viewport_message(const MenuContextHooks *h) {
    uint8_t mode,target;
    native_game_image.page.c4.vars.post_input_aux = (uint8_t)(0); mode=native_game_image.page.c4.vars.viewport_mode; target=native_game_image.page.c4.vars.viewport_target;
if(mode!=target) return;
    native_game_image.page.c4.vars.u574A.words[0] = (uint16_t)(0x26); callback(h,STAGE_FINISH_MENU_VIEWPORT_MESSAGE);
}
void finish_menu_viewport_message(const MenuContextHooks *h) {
    uint8_t event=((uint8_t)native_game_image.page.c4.vars.post_input_event); uint32_t previous,sample,delta,total;
if((int8_t)event<0) return;
    native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1); consume(h,MC_VIEWPORT_RESET); native_game_image.page.c4.vars.viewport_target = (uint8_t)(15);
    if(!subtract(h,((uint8_t)native_game_image.page.c4.vars.context_state),6)) { native_game_image.page.c1.vars.stage_callback = (uint32_t)(ROUTINE_AFTER_POST_INPUT); return; }
    consume(h,MC_VIEWPORT_TIME); previous=((uint32_t)native_game_image.page.c4.vars.menu_time_pending);
    sample=native_game_image.page.c4.vars.readout_sample;
    delta=sample-previous;
    native_game_image.page.c4.vars.menu_time_pending = (uint32_t)(delta); total=native_game_image.page.c4.vars.menu_time_total+delta;
native_game_image.page.c4.vars.menu_time_total = total;
    total=native_game_image.page.c4.vars.menu_time_optional;
    if(total) {
        delta=((uint32_t)native_game_image.page.c4.vars.menu_time_pending);
        native_game_image.page.c4.vars.menu_time_optional = total+delta;
    }
    native_game_image.page.c4.vars.menu_time_pending = (uint32_t)(0); native_game_image.page.c1.vars.stage_callback = (uint32_t)(STAGE_AFTER_EXPIRY);
}
void load_menu_position_preset(const MenuContextHooks *h) {
    uint32_t result[3]; unsigned i;
consume(h,MC_POSITION_TRANSFORM);
    if(!h || !h->position_result) abort(); h->position_result(h->context,result);
    for(i=0;i<3;++i) native_game_image.page.c4.vars.origin_candidate_triple[i] = result[i];
}
void read_menu_time_sample(const MenuContextHooks *h) {
    byte(h,((uint8_t *)((uint8_t *)((uint8_t *)&native_game_image.page.c1.vars.menu_time_request) + 8)),5); byte(h,((uint8_t *)((uint8_t *)((uint8_t *)&native_game_image.page.c1.vars.menu_time_request) + 9)),0);
longword(h,((uint32_t *)((uint8_t *)((uint8_t *)&native_game_image.page.c1.vars.menu_time_request) + 10)),0);
    longword(h,((uint32_t *)((uint8_t *)((uint8_t *)&native_game_image.page.c1.vars.menu_time_request) + 14)),0); word(h,((uint16_t *)((uint8_t *)((uint8_t *)&native_game_image.page.c1.vars.menu_time_request) + 28)),10);
    consume(h,MC_TIMER_REQUEST); native_game_image.page.c4.vars.readout_sample = (uint32_t)(native_game_image.page.c1.vars.menu_time_request_20);
    longword(h,(uint32_t *)&native_game_image.page.c4.vars.u5AF6.sample_fraction,native_game_image.page.c1.vars.menu_time_request_24);
}
void update_menu_context(const MenuContextHooks *h) {
    uint8_t phase=native_game_image.page.c4.vars.player_phase,value,selected; uint16_t status,offset;
    uint8_t saved=phase;
    status=((uint16_t)native_game_image.page.c4.vars.control_records);
    if(status&0x200) {
        value=((uint8_t)native_game_image.page.c4.vars.command_block_flags); value&=15;

        if(!value) {
            if(test_byte(h,&native_game_image.page.c4.vars.menu_context_flag)) {
                uint8_t *table=native_game_image.page.c1.vars.mode_table;
                offset=*(uint16_t *)(table + 16);
offset=(uint16_t)(offset+1);
                word(h,(uint16_t *)(table+0x10),offset);
native_game_image.page.c4.vars.mode_table_changed = (uint8_t)(1);
                mask_word(h,&native_game_image.page.c4.vars.status_ca,0xfeff,0); mask_word(h,&native_game_image.page.c4.vars.u58CC.cockpit_flags,0xffbf,0);
                mask_word(h,(uint16_t *)player_record(),0xfdff,0);
                selected=((uint8_t)native_game_image.page.c4.vars.context_select);
                if(!selected) {
                    native_game_image.page.c4.vars.player_flags_b = (uint8_t)(1); player_record()->f42 = (uint32_t)(0); native_game_image.page.c4.vars.player_flags_a = (uint8_t)(0x28);
                    consume(h,MC_STAGE_SETUP); consume(h,MC_STAGE_SOUND);
                }
                native_game_image.page.c1.vars.stage_callback = (uint32_t)(STAGE_ADVANCE_POSTFLIGHT_COMPLETION); return;
            }
            mask_word(h,(uint16_t *)player_record(),0xfdff,0); consume(h,MC_STAGE_COMMAND); return;
        }
    }
    value=((uint8_t)native_game_image.page.c4.vars.post_input_event);
    if((int8_t)value<0) {
        native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(2); native_game_image.page.c4.vars.viewport_target = (uint8_t)(10); consume(h,MC_STAGE_TIME);
        native_game_image.page.c4.vars.menu_time_pending = (uint32_t)(native_game_image.page.c4.vars.readout_sample); native_game_image.page.c1.vars.stage_callback = (uint32_t)(ROUTINE_VIEWPORT_CHANGE); return;
    }
    phase=saved;
    if((int8_t)phase<=-1) {

        if((int8_t)phase>=-4 && (native_game_image.page.c4.vars.message_state_b != 0) && (native_game_image.page.c4.vars.message_state_c != 0)) {

            if(phase==0xff) native_game_image.page.c4.vars.player_phase = (uint8_t)(1);
            else {

                if(phase==0xfe) native_game_image.page.c4.vars.player_phase = (uint8_t)(2);
                else { if(phase==0xfc) native_game_image.page.c4.vars.player_phase = (uint8_t)(4); }
            }
            native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1); consume(h,MC_STAGE_RESET);
native_game_image.page.c4.vars.context_gate = (uint8_t)(0); native_game_image.page.c4.vars.fire_state = (uint8_t)(0xfe);
            native_game_image.page.c4.vars.update_mask = (uint8_t)(0xff); native_game_image.page.c4.vars.post_input_event = (uint8_t)(0);
            offset=native_game_image.page.c4.vars.target_record; if(!offset) return;
native_game_image.page.c4.vars.target_record = (uint16_t)(0); native_game_image.page.c4.vars.view_record = (int16_t)(0);
            selected=read_byte(h,MENU_CONTEXT_SAVED_SELECT); native_game_image.page.c4.vars.context_select = (uint8_t)(selected);

            if(selected) { native_game_image.page.c4.vars.span_origin = (uint16_t)(0x32); native_game_image.page.c4.vars.line_last_row = (uint16_t)(0xa7); }
            else { native_game_image.page.c4.vars.span_origin = (uint16_t)(0); native_game_image.page.c4.vars.line_last_row = (uint16_t)(0x90); }
            native_game_image.page.c4.vars.view_mode = (uint8_t)(0); offset=((uint16_t)native_game_image.page.c4.vars.span_origin);
native_game_image.page.c4.vars.span_origin_y = (int16_t)((uint16_t)(offset<<4));
            consume(h,MC_STAGE_FINISH); value=((uint8_t)native_game_image.page.c4.vars.schedule_saved_view); value&=0x7f;
native_game_image.page.c4.vars.view_side = (uint8_t)(value); return;
        }
    }
    value=((uint8_t)native_game_image.page.c4.vars.sequence_phase);
    if(value==0xff) {
        native_game_image.page.c4.vars.sequence_phase = (uint8_t)(0); native_game_image.page.c4.vars.message_state_c = (uint8_t)(0xff); native_game_image.page.c1.vars.stage_callback = (uint32_t)(STAGE_FOLLOW_POSTFLIGHT_MESSAGE); return;
    }
    phase=saved;
    if(phase==0xf0) { native_game_image.page.c1.vars.stage_callback = (uint32_t)(STAGE_FOLLOW_POSTFLIGHT_MESSAGE); return; }

    if(phase==0xef) { native_game_image.page.c1.vars.stage_callback = (uint32_t)(STAGE_FOLLOW_POSTFLIGHT_MESSAGE_OR_PHASE); return; }
    offset=((uint16_t)native_game_image.page.c4.vars.view_record);
    if(!offset) {
        selected=((uint8_t)native_game_image.page.c4.vars.context_select);
        if(!selected) {
            value=((uint8_t)native_game_image.page.c4.vars.player_flags_e);
            if((int8_t)value>5) { native_game_image.page.c4.vars.viewport_target = (uint8_t)(2); return; }
        }
    }
    native_game_image.page.c4.vars.viewport_target = (uint8_t)(15);
}
