#include "menu/menu_outcome.h"
#include "menu/menu_setup.h"
#include "game/globals.h"
#include "game/stages.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"
/* Source-owned delayed menu selection and outcome callbacks. CPU adaptation
 * and resumable instruction timing are separate from these game decisions. */
static void consume(const MenuOutcomeHooks *h,enum MenuOutcomeChild child,uint32_t value) {
    if(!h || !h->consume) abort();
    h->consume(h->context,child,value);
}
static void word(const MenuOutcomeHooks *h,gaddr address,uint16_t value) {
    GAME_WORD(address) = value;
}
static void callback(const MenuOutcomeHooks *h,gaddr value) {
    native_game_image.page.c1.vars.stage_callback = value;
}
static int expired(const MenuOutcomeHooks *h) {
    uint16_t count=native_game_image.page.c4.vars.post_input_countdown;
return (int16_t)count<0;
}
static void latch(const MenuOutcomeHooks *h) {
    uint8_t off=native_game_image.page.c4.vars.mode_messages_off,key=native_game_image.page.c4.vars.key_taken;
    off|=key; native_game_image.page.c4.vars.mode_messages_off = off;
}
static void countdown_outputs(void *context,enum MenuSetupPhase phase,uint32_t value,gaddr address) {
    const MenuOutcomeHooks *h=context;
    if(phase==MENU_SETUP_BYTE_STORE) ((void)0);
    else if(phase==MENU_SETUP_WORD_STORE) ((void)0);
    else if(phase==MENU_SETUP_TAIL_CALLBACK) ((void)0);
}
void select_delayed_menu_message(const MenuOutcomeHooks *h) {
    uint8_t sequence,key,enabled; uint16_t mode;
native_game_image.page.c4.vars.post_input_event = (uint8_t)(0); latch(h);
    sequence=native_game_image.page.c4.vars.sequence_flag;
    if(!sequence) {
        key=native_game_image.page.c4.vars.key_taken;
        if(key) {
            native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1); consume(h,MO_DELAYED_RESET,0);
            native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(0xffff); callback(h,0xc105f4); return;
        }
    }
    if(!expired(h)) return;
    native_game_image.page.c4.vars.post_input_aux = (uint8_t)(0);
    mode=(uint16_t)(int16_t)(int8_t)native_game_image.page.c4.vars.mode_select;

    if(mode>=3) {

        if(mode<=8) {
            native_game_image.page.c4.vars.u574A.words[0] = (uint16_t)(0x5b);
            enabled=(*(uint8_t *)((uint8_t *)&GAME_PTR(Shape_b12, native_game_image.page.c1.vars.mode_table)->b12 + (mode)));

            consume(h,enabled?MO_DELAYED_MESSAGE_ENABLED:MO_DELAYED_MESSAGE_DISABLED,mode);
        }
    }
    callback(h,0xc105a6);
}
void pause_menu_after_countdown(const MenuOutcomeHooks *h) {
    if(!expired(h)) return;
native_game_image.page.c4.vars.pause_a = (uint8_t)(1); native_game_image.page.c4.vars.menu_transition_flag = (uint8_t)(1);
    native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(1); consume(h,MO_PAUSE_SCENE,0); callback(h,0xc10626);
}
void finish_menu_outcome(const MenuOutcomeHooks *h) {
    uint16_t mode; uint8_t request;
    if(!expired(h)) return;
    mode=(uint16_t)(int16_t)(int8_t)native_game_image.page.c4.vars.mode_select;
    request=native_game_image.page.c4.vars.context_request;
    if((int8_t)request>0) {
        callback(h,0xc10900);
        if(mode>=3) {

            if(mode<=8) {
                uint16_t count; gaddr table;
                native_game_image.page.c4.vars.u574A.words[0] = (uint16_t)(0x5d); consume(h,MO_OUTCOME_MESSAGE,mode);
                /* The actual message child may replace the mode-table pointer. */
                table=native_game_image.page.c1.vars.mode_table; count=((uint16_t)stream_word((table) + 54u));

                table=native_game_image.page.c1.vars.mode_table;
                word(h,table+0x36,(uint16_t)(count+1u)); native_game_image.page.c4.vars.mode_table_changed = (uint8_t)(1); return;
            }
        }
        /* Read and search the original keys in reverse, as the source does.
         * The sealed branch instruction for each record determines its arm. */
        ((void)0);
        for(int index=24;;index-=8) {
            uint32_t key;
if(index<0) return;
            key=(*(uint32_t *)((uint8_t *)&native_game_image.page.c1.vars.menu_outcome_case_table + (int32_t)index));
if(key!=mode) continue;
            if(index==24) callback(h,0xc10970);
            else if(index) callback(h,0xc102d8);
            else {
                MenuSetupHooks countdown={NULL,countdown_outputs,(void *)h};
                begin_menu_countdown(&countdown);
            }
            return;
        }
    }
    request=native_game_image.page.c4.vars.context_request;
    if((int8_t)request>=0) return;
    native_game_image.page.c4.vars.context_request = (uint8_t)(0); native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1); consume(h,MO_OUTCOME_RESET,0);
    native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(3);
    request=native_game_image.page.c4.vars.attempts_left;
request=(uint8_t)(request-1u);
    native_game_image.page.c4.vars.attempts_left = (uint8_t)(request);
    callback(h,(int8_t)request<0?0xc108da:ROUTINE_MODE_FOUR);
}
void leave_delayed_menu_message(const MenuOutcomeHooks *h) {
    uint8_t state=native_game_image.page.c4.vars.message_state_c,key;

    if((int8_t)state>=0) {
        key=native_game_image.page.c4.vars.key_taken; if(!key) return;
    }
    latch(h); native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1); consume(h,MO_MESSAGE_RESET,0);
    native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(0xffff); native_game_image.page.c4.vars.redraw_first = (uint8_t)(3); callback(h,0xc105f4);
}
void start_menu_context_after_countdown(const MenuOutcomeHooks *h) {
    if(!expired(h)) return;
    native_game_image.page.c4.vars.context_state = (uint8_t)(2); native_game_image.page.c4.vars.context_smooth = (uint8_t)(1); callback(h,0xc1064c);
}
void start_menu_outcome(const MenuOutcomeHooks *h) {
    uint8_t request=native_game_image.page.c4.vars.context_request,selected;
if(!request) return;
    selected=native_game_image.page.c4.vars.context_select;
    if(selected) native_game_image.page.c4.vars.context_gate = (uint8_t)(2);
    if(h) consume(h,MO_COUNTDOWN_RESET,0); else reset_message_sequence();
    native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(3); callback(h,ROUTINE_OUTCOME);
}
void queue_menu_attempts_exhausted(const MenuOutcomeHooks *h) {
    if(!expired(h)) return;
    native_game_image.page.c4.vars.post_input_aux = (uint8_t)(0); native_game_image.page.c4.vars.u574A.words[0] = (uint16_t)(0x43); callback(h,0xc108fe);
}
