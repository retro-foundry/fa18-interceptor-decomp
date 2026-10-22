#include "menu/menu_followup.h"
#include "game/globals.h"
#include "menu/countercode.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
/* Original viewport/key callbacks, mode-message owner and table-file owner.
 * Hooks expose actual child calls and the CPU outputs needed by the adapters;
 * the domain decisions below follow the sealed original owner flow. */
static uint32_t consume(const MenuFollowupHooks *h,enum MenuFollowupChild child,uint32_t value,uint8_t *address) {
    if(!h || !h->consume) abort();
    return h->consume(h->context,child,value,address);
}
static void callback(const MenuFollowupHooks *h,enum StageRoutine value) {
    native_game_image.page.c1.vars.stage_callback = value;
}
void poll_menu_viewport(const MenuFollowupHooks *h,int alternate) {
    uint8_t mode=native_game_image.page.c4.vars.viewport_mode,target=native_game_image.page.c4.vars.viewport_target;

    if(mode!=target) return;
native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1); native_game_image.page.c4.vars.update_mask = (uint8_t)(0xff);
    if(alternate) { native_game_image.page.c4.vars.pause_a = (uint8_t)(1); native_game_image.page.c4.vars.menu_transition_flag = (uint8_t)(1); }
    else native_game_image.page.c4.vars.context_gate = (uint8_t)(1);
    native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(alternate?9:5);
    callback(h,alternate?STAGE_FOLLOW_MENU_KEY_OR_COUNTDOWN:ROUTINE_MODE_FOUR);
}
void follow_menu_key_or_countdown(const MenuFollowupHooks *h) {
    uint8_t off=native_game_image.page.c4.vars.mode_messages_off,key=native_game_image.page.c4.vars.key_taken,sequence;
    off|=key; native_game_image.page.c4.vars.mode_messages_off = off;
    sequence=native_game_image.page.c4.vars.sequence_flag;
    if(!sequence) {
        key=native_game_image.page.c4.vars.key_taken;
        if(key) {
            native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1); consume(h,MF_RESET,0,NULL);
            native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(0xffff); callback(h,STAGE_PAUSE_MENU_AFTER_COUNTDOWN); return;
        }
    }
    { uint16_t countdown=native_game_image.page.c4.vars.post_input_countdown;

      if((int16_t)countdown<0) {
          native_game_image.page.c4.vars.menu_transition_flag = (uint8_t)(0); native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(1); callback(h,STAGE_SELECT_DELAYED_MENU_MESSAGE);
      }
    }
}
void advance_menu_mode_messages(const MenuFollowupHooks *h) {
    uint16_t countdown=native_game_image.page.c4.vars.post_input_countdown,mode;
    uint8_t sequence,off;
    uint16_t *cursor=native_game_image.page.c4.vars.u574A.words;

    if((int16_t)countdown>=0) return;
    native_game_image.page.c4.vars.post_input_aux = (uint8_t)(0); sequence=native_game_image.page.c4.vars.sequence_flag;
    if(sequence) {
        native_game_image.page.c4.vars.context_request = (uint8_t)(1); native_game_image.page.c4.vars.context_gate = (uint8_t)(2);
        native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(3); callback(h,ROUTINE_OUTCOME); return;
    }
    mode=(uint16_t)(int16_t)(int8_t)native_game_image.page.c4.vars.mode_select;

    off=native_game_image.page.c4.vars.mode_messages_off;
    if(!off) {

        if(mode>=3) {

            if(mode<=8) {

                *cursor++=mode==3?0x5f:0x60;
            }
        }
    }
    native_game_image.page.c4.vars.mode_messages_off = (uint8_t)(0);
    generate_countercode(); /* the message 71 text holds the challenge */
    *cursor++=0x47;
    *cursor=0;
    callback(h,ROUTINE_QUEUE_MESSAGE_FOUR);
}
void write_menu_mode_file(const MenuFollowupHooks *h) {
    uint16_t status=native_game_image.page.c4.vars.menu_table_status,ready;
    uint32_t handle,written;

    if(status) return;
    consume(h,MF_FILE_RELEASE,0,NULL); native_game_image.page.c4.vars.mode_table_changed = (uint8_t)(0);
    status=(uint16_t)consume(h,MF_FILE_CHECK,0,NULL);
    native_game_image.page.c4.vars.menu_table_status = (uint16_t)(status);
    if(status) { consume(h,MF_FILE_OWN,0,NULL); return; }
    consume(h,MF_FILE_YIELD_BEFORE_OPEN,0,NULL);
    ready=native_game_image.page.c0.vars.menu_file_ready;
    if(!ready) { return; }
    handle=consume(h,MF_FILE_OPEN,0x3ed,GAME_PTR(uint8_t,MENU_FILE_NAME));
    /* Both values live in the original frame across later Delay calls. */
    ((void)0);
    consume(h,MF_FILE_YIELD_AFTER_OPEN,0,NULL);
    if((int32_t)handle<=0) {
        native_game_image.page.c0.vars.menu_file_ready = (uint16_t)(0); return;
    }
    written=consume(h,MF_FILE_WRITE,handle,game_image_ptr(native_game_image.page.c1.vars.mode_table));

    consume(h,MF_FILE_YIELD_AFTER_WRITE,0,NULL);
    consume(h,MF_FILE_CLOSE,handle,NULL); consume(h,MF_FILE_YIELD_AFTER_CLOSE,0,NULL);

    /* The original rejects only -1. Zero and short writes still take OwnBlitter. */
    if(written==0xffffffffu) { return; }
    consume(h,MF_FILE_OWN,0,NULL);
}
