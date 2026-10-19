#include "input/pending_input.h"
#include "game/globals.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
static void observe(const PendingInputHooks *h,enum PendingInputPhase phase,
                    uint32_t value,uint32_t previous) {
    PendingInputEvent event={phase,value,previous};
    if(h->observe) h->observe(h->context,&event);
}
void process_pending_key_events(const PendingInputHooks *h) {
    uint16_t value,previous; uint8_t mode;
    if(!h || !h->consume) abort();
    observe(h,PENDING_BEGIN,0,0);
    h->consume(h->context,PENDING_PREPARE,0);
    value=(uint16_t)h->consume(h->context,PENDING_BUTTONS,0);
    previous=native_game_image.page.c4.vars.input_state_word; observe(h,PENDING_INPUT_WORD,value,previous);
    if(value!=previous) {
        native_game_image.page.c4.vars.input_state_word = value; native_game_image.page.c4.vars.input_state_mirror = value;
        observe(h,PENDING_CHANGED_WORD,value,0); h->consume(h->context,PENDING_CHANGED,0);
    }
    mode=native_game_image.page.c4.vars.recorder_mode; observe(h,PENDING_MODE,mode,0);
    if(mode==1 || mode==2) {
        for(;;) {
            value=native_game_image.page.c4.vars.record_word_a; observe(h,PENDING_WORD_TEST,value,0);
            if(!value) break;
            h->consume(h->context,PENDING_WAIT_ONE,0);
        }
    } else {
        observe(h,PENDING_MODE_THREE,mode,0);
        if(mode==3) for(;;) {
            value=native_game_image.page.c4.vars.record_word_a; previous=native_game_image.page.c4.vars.record_word_b;
            observe(h,PENDING_WORD_PAIR,value,previous);
            if(!(value|previous)) break;
            h->consume(h->context,PENDING_WAIT_BOTH,0);
        }
    }
    for(;;) {
        uint8_t key=(uint8_t)h->consume(h->context,PENDING_POLL_KEY,0);
        observe(h,PENDING_KEY,key,0);
        if(key==0xff) break;
        observe(h,PENDING_ARGUMENT,key,0); h->consume(h->context,PENDING_DISPATCH_KEY,key);
        observe(h,PENDING_DROP_ARGUMENT,0,0);
    }
    observe(h,PENDING_MODE_END,mode,0);
    if(!mode) {
        value=native_game_image.page.c4.vars.u599A.event_flag_byte; native_game_image.page.c4.vars.record_word_a = value;
        observe(h,PENDING_COPY_WORD,value,0);
        value=native_game_image.page.c4.vars.u599C.pending_command_word_b; native_game_image.page.c4.vars.record_word_b = value;
        observe(h,PENDING_COPY_WORD,value,0);
        native_game_image.page.c4.vars.u599A.event_flag_byte = 0; native_game_image.page.c4.vars.u599C.pending_command_word_b = 0;
        observe(h,PENDING_CLEAR_WORDS,0,0);
    } else {
        observe(h,PENDING_MODE_ONE,mode,0);
        if(mode==1) {
            value=native_game_image.page.c4.vars.u599C.pending_command_word_b; native_game_image.page.c4.vars.record_word_b = value;
            observe(h,PENDING_COPY_WORD,value,0);
            native_game_image.page.c4.vars.u599C.pending_command_word_b = 0; observe(h,PENDING_CLEAR_SECOND,0,0);
        }
    }
    observe(h,PENDING_END,0,0);
}
