#include <string.h>
#include "input/pending_input.h"
#include "game/globals.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
void process_pending_key_events(const PendingInputHooks *h) {
    uint16_t value,previous; uint8_t mode;
    if(!h || !h->consume) abort();

    h->consume(h->context,PENDING_PREPARE,0);
    value=(uint16_t)h->consume(h->context,PENDING_BUTTONS,0);
    previous=native_game_image.input_state_word;
    if(value!=previous) {
        native_game_image.input_state_word = value; native_game_image.input_state_mirror = value;
h->consume(h->context,PENDING_CHANGED,0);
    }
    mode=native_game_image.recorder_mode;
    if(mode==1 || mode==2) {
        for(;;) {
            value=native_game_image.record_word_a;
            if(!value) break;
            h->consume(h->context,PENDING_WAIT_ONE,0);
        }
    } else {

        if(mode==3) for(;;) {
            value=native_game_image.record_word_a; previous=native_game_image.record_word_b;

            if(!(value|previous)) break;
            h->consume(h->context,PENDING_WAIT_BOTH,0);
        }
    }
    for(;;) {
        uint8_t key=(uint8_t)h->consume(h->context,PENDING_POLL_KEY,0);

        if(key==0xff) break;
h->consume(h->context,PENDING_DISPATCH_KEY,key);

    }

    if(!mode) {
        value=(uint16_t)(native_game_image.event_flag_bytes[0]<<8|native_game_image.event_flag_bytes[1]); native_game_image.record_word_a = value;

        value=(uint16_t)(native_game_image.pending_command_bytes[0]<<8|native_game_image.pending_command_bytes[1]); native_game_image.record_word_b = value;

        memset(native_game_image.event_flag_bytes,0,2); memset(native_game_image.pending_command_bytes,0,2);

    } else {

        if(mode==1) {
            value=(uint16_t)(native_game_image.pending_command_bytes[0]<<8|native_game_image.pending_command_bytes[1]); native_game_image.record_word_b = value;

            memset(native_game_image.pending_command_bytes,0,2);
        }
    }

}
