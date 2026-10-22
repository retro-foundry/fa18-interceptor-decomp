#include "menu/menu_return.h"
#include "game/globals.h"
#include "game/stages.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
/* Complete source-owned menu/context return callbacks. Observer phases carry
 * CPU outputs; actual child calls retain their source entry/return contracts. */
static void consume(const MenuReturnHooks *h,enum MenuReturnChild child) {
    if(!h || !h->consume) abort();
    h->consume(h->context,child);
}
static void reset(const MenuReturnHooks *h,enum MenuReturnChild child) {
    if(h) consume(h,child); else reset_message_sequence();
}
static uint8_t subtract(const MenuReturnHooks *h,uint8_t value,uint8_t amount) {
return (uint8_t)(value-amount);
}
static void callback(const MenuReturnHooks *h,enum StageRoutine entry) {
    native_game_image.page.c1.vars.stage_callback = entry;
}
static int expired(const MenuReturnHooks *h) {
    uint16_t count=native_game_image.page.c4.vars.post_input_countdown;
return (int16_t)count<0;
}
void finish_menu_context_three(const MenuReturnHooks *h) {
    if(subtract(h,((uint8_t)native_game_image.page.c4.vars.context_state),3)) return;
native_game_image.page.c4.vars.context_smooth = (uint8_t)(0); native_game_image.page.c4.vars.menu_transition_flag = (uint8_t)(0);
    native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(2); callback(h,ROUTINE_MODE_FOUR);
}
void follow_menu_return_message(const MenuReturnHooks *h) {
    if(!subtract(h,((uint8_t)native_game_image.page.c4.vars.key_taken),2)) { consume(h,MR_MESSAGE_CANCEL); return; }
    if((int8_t)((uint8_t)native_game_image.page.c4.vars.message_state_c)>=0) return;
    native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1); consume(h,MR_MESSAGE_RESET); native_game_image.page.c4.vars.menu_transition_flag = (uint8_t)(1);
    native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(3); callback(h,STAGE_START_MENU_SMOOTHING);
}
void follow_menu_return_context(const MenuReturnHooks *h) {
    if(!subtract(h,((uint8_t)native_game_image.page.c4.vars.key_taken),2)) { consume(h,MR_CONTEXT_CANCEL); return; }
    if(subtract(h,((uint8_t)native_game_image.page.c4.vars.context_state),4)) return;
native_game_image.page.c4.vars.context_smooth = (uint8_t)(0); native_game_image.page.c4.vars.menu_transition_flag = (uint8_t)(0);
    native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(2); callback(h,STAGE_COMPLETE_MENU_RETURN_AFTER_COUNTDOWN);
}
void begin_menu_context_ready(const MenuReturnHooks *h) {
native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1); native_game_image.page.c4.vars.update_mask = (uint8_t)(0xff);
    native_game_image.page.c4.vars.context_gate = (uint8_t)(1); native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(5); callback(h,STAGE_SELECT_MENU_RETURN_MESSAGE);
}
void choose_menu_exit_after_countdown(const MenuReturnHooks *h) {
    if(!expired(h)) return;
    if(!((uint8_t)native_game_image.page.c4.vars.sequence_flag)) {
        native_game_image.page.c4.vars.post_input_aux = (uint8_t)(0); native_game_image.page.c4.vars.u574A.words[0] = (uint16_t)(0x49); callback(h,ROUTINE_LEAVE_ON_KEY);
    } else {
        native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1); reset(h,MR_CHOOSE_RESET); callback(h,ROUTINE_AFTER_POST_INPUT);
    }
}
void leave_menu_on_key_or_message(const MenuReturnHooks *h) {
    if((int8_t)((uint8_t)native_game_image.page.c4.vars.message_state_c)>=0) {
        uint8_t key=native_game_image.page.c4.vars.key_taken; if(!key) return;
    }
    native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1); reset(h,MR_LEAVE_RESET); callback(h,ROUTINE_AFTER_POST_INPUT);
}
void reset_menu_viewport_after_countdown(const MenuReturnHooks *h) {
    if(!expired(h)) return;
native_game_image.page.c4.vars.post_input_aux = (uint8_t)(0); native_game_image.page.c4.vars.viewport_target = (uint8_t)(15);
    native_game_image.page.c4.vars.viewport_mode = (uint8_t)(0); callback(h,ROUTINE_ENTER_MODE_FOUR);
}
void enter_menu_mode_four(const MenuReturnHooks *h) {
    uint8_t mode=native_game_image.page.c4.vars.viewport_mode,target=native_game_image.page.c4.vars.viewport_target;
if(mode!=target) return;
    native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(2);
    native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1); native_game_image.page.c4.vars.update_mask = (uint8_t)(0xff); native_game_image.page.c4.vars.context_state = (uint8_t)(4);
    native_game_image.page.c4.vars.context_gate = (uint8_t)(1); native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(5); callback(h,ROUTINE_MODE_FOUR);
}
void start_menu_smoothing(const MenuReturnHooks *h) {
    if(!subtract(h,((uint8_t)native_game_image.page.c4.vars.key_taken),2)) { consume(h,MR_SMOOTH_CANCEL); return; }
    if(!expired(h)) return;
    native_game_image.page.c4.vars.context_smooth = (uint8_t)(1); callback(h,STAGE_FOLLOW_MENU_RETURN_CONTEXT);
}
void complete_menu_return_after_countdown(const MenuReturnHooks *h) {
    uint8_t mode;
    if(!subtract(h,((uint8_t)native_game_image.page.c4.vars.key_taken),2)) { consume(h,MR_END_CANCEL); return; }
    if(!expired(h)) return;
    native_game_image.page.c4.vars.post_input_aux = (uint8_t)(0); mode=((uint8_t)native_game_image.page.c4.vars.mode_select);
    if((int8_t)mode>1) native_game_image.page.c4.vars.context_smooth = (uint8_t)(1);
    mode=((uint8_t)native_game_image.page.c4.vars.mode_select);

    if(mode==1) { native_game_image.page.c4.vars.u574A.words[0] = (uint16_t)(7); native_game_image.page.c4.vars.context_state = (uint8_t)(5); native_game_image.page.c4.vars.menu_transition_flag = (uint8_t)(1); }
native_game_image.page.c4.vars.context_gate = (uint8_t)(0); native_game_image.page.c4.vars.message_state_b = (uint8_t)(0); callback(h,STAGE_FOLLOW_MENU_SMOOTHING);
}
void select_menu_return_message(const MenuReturnHooks *h) {
    uint8_t key=native_game_image.page.c4.vars.key_taken,mode; uint16_t *cursor=native_game_image.page.c4.vars.u574A.words;

    if(key) { consume(h,MR_SELECT_KEY); return; }
    if(!expired(h)) return;
    native_game_image.page.c4.vars.post_input_aux = (uint8_t)(0); mode=subtract(h,((uint8_t)native_game_image.page.c4.vars.mode_select),2);
    *cursor=mode?10:9;

    if(mode) native_game_image.page.c4.vars.context_gate = (uint8_t)(0);
    callback(h,STAGE_LEAVE_MENU_RETURN_ON_KEY);
}
void cancel_menu_return(const MenuReturnHooks *h) {
    native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1); consume(h,MR_CANCEL_REFRESH);
    native_game_image.page.c4.vars.update_mask = (uint8_t)(0xff); native_game_image.page.c4.vars.context_state = (uint8_t)(0); consume(h,MR_CANCEL_RESET);
native_game_image.page.c4.vars.post_input_event = (uint8_t)(0); native_game_image.page.c4.vars.context_smooth = (uint8_t)(0);
native_game_image.page.c4.vars.menu_transition_flag = (uint8_t)(1); native_game_image.page.c4.vars.context_started = (uint8_t)(1);
native_game_image.page.c4.vars.context_gate = (uint8_t)(0); native_game_image.page.c4.vars.context_aux = (uint8_t)(0);
    native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(5); callback(h,ROUTINE_CONTEXT_STAGE);
}
void leave_menu_return_on_key(const MenuReturnHooks *h) {
    uint8_t mode;
    if((int8_t)((uint8_t)native_game_image.page.c4.vars.message_state_c)>=0) {
        uint8_t key=native_game_image.page.c4.vars.key_taken; if(!key) return;
    }
    native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1); native_game_image.page.c4.vars.update_mask = (uint8_t)(0xff); consume(h,MR_SELECT_RESET);
native_game_image.page.c4.vars.context_started = (uint8_t)(1); native_game_image.page.c4.vars.context_smooth = (uint8_t)(1);
    native_game_image.page.c4.vars.context_gate = (uint8_t)(0); mode=((uint8_t)native_game_image.page.c4.vars.mode_select);
    if(mode==0x7d) { native_game_image.page.c4.vars.context_state = (uint8_t)(6); callback(h,ROUTINE_AFTER_POST_INPUT); }
    else {
        native_game_image.page.c4.vars.redraw_first = (uint8_t)(3); native_game_image.page.c4.vars.menu_return_word = (uint16_t)(0); native_game_image.page.c4.vars.context_aux = (uint8_t)(0);
        native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(5); callback(h,ROUTINE_CONTEXT_STAGE);
    }
}
