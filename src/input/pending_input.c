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
    previous=native_game_image.page.c4.vars.input_state_word;
    if(value!=previous) {
        native_game_image.page.c4.vars.input_state_word = value; native_game_image.page.c4.vars.input_state_mirror = value;
h->consume(h->context,PENDING_CHANGED,0);
    }
    mode=native_game_image.page.c4.vars.recorder_mode;
    if(mode==1 || mode==2) {
        for(;;) {
            value=native_game_image.page.c4.vars.record_word_a;
            if(!value) break;
            h->consume(h->context,PENDING_WAIT_ONE,0);
        }
    } else {

        if(mode==3) for(;;) {
            value=native_game_image.page.c4.vars.record_word_a; previous=native_game_image.page.c4.vars.record_word_b;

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
        value=native_game_image.page.c4.vars.u599A.event_flag_byte; native_game_image.page.c4.vars.record_word_a = value;

        value=native_game_image.page.c4.vars.u599C.pending_command_word_b; native_game_image.page.c4.vars.record_word_b = value;

        native_game_image.page.c4.vars.u599A.event_flag_byte = 0; native_game_image.page.c4.vars.u599C.pending_command_word_b = 0;

    } else {

        if(mode==1) {
            value=native_game_image.page.c4.vars.u599C.pending_command_word_b; native_game_image.page.c4.vars.record_word_b = value;

            native_game_image.page.c4.vars.u599C.pending_command_word_b = 0;
        }
    }

}
