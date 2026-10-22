#include "menu/menu_setup.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"

static void consume(const MenuSetupHooks *h,enum MenuSetupCall call,uint32_t value) {
    if(!h->consume) abort();
    h->consume(h->context,call,value);
}
static void word(const MenuSetupHooks *h,uint8_t *address,uint16_t value) {
    *(GameWord *)address = value;
}
static void longword(const MenuSetupHooks *h,uint8_t *address,uint32_t value) {
    *(GameLong *)address = value;
}
void queue_top_level_menu_messages(const MenuSetupHooks *h) {
    static const uint16_t codes[]={6,100,101,102,103,104,105,106,107,108,109};
    uint16_t *cursor=native_game_image.page.c4.vars.u574A.words;
    unsigned i;
    native_game_image.page.c4.vars.message_timer = (uint32_t)(0x1e0);
    for(i=0;i<sizeof codes/sizeof codes[0];++i) {
        *cursor = codes[i];
        cursor++;
    }
    *cursor = 0;
}
void begin_top_level_menu(const MenuSetupHooks *h) {
    uint8_t flags;

    native_game_image.page.c4.vars.master_volume_target = (uint32_t)(0x1f0000);
    flags=native_game_image.page.c4.vars.u5B58.s5B58.sound_flags;
    if(flags&0x80u) {
        flags=native_game_image.page.c4.vars.volume_fading;
        if(!flags) longword(h,GAME_PTR(uint8_t,MASTER_VOLUME),0x1f0000);
    }
    consume(h,MENU_SETUP_SOUND,15); native_game_image.page.c4.vars.volume_fading = (uint8_t)(1);
    consume(h,MENU_SETUP_CLEAR,0); consume(h,MENU_SETUP_RESET,0);
    consume(h,MENU_SETUP_DELAY,0xc000);
}
void finish_top_level_menu(const MenuSetupHooks *h) {
    native_game_image.page.c4.vars.context_gate = (uint8_t)(0);
    consume(h,MENU_SETUP_SCRIPT,0xc08490); queue_top_level_menu_messages(h);
    native_game_image.page.c1.vars.stage_callback = STAGE_C0FCB4;
}
void select_menu_sound_pair(uint32_t volume,const MenuSetupHooks *h) {
    uint8_t value=native_game_image.page.c4.vars.volume_fading;

    if(value) return;
    value=native_game_image.page.c4.vars.u5B58.s5B58.sound_flags;
    if(value&0x80u) {
        consume(h,MENU_SOUND_FREE_BEFORE,0);
        consume(h,MENU_SOUND_FIXED_FIRST,63); consume(h,MENU_SOUND_FIXED_SECOND,63);
    } else {
        value=native_game_image.page.c4.vars.u5B58.s5B58.command_gear_gate_02;
        if(!(value&4u)) { consume(h,MENU_SOUND_FREE_OTHER,0); return; }
        consume(h,MENU_SOUND_ARGUMENT_FIRST,volume); consume(h,MENU_SOUND_ARGUMENT_SECOND,volume);
    }
    native_game_image.page.c4.vars.volume_fading = (uint8_t)(2);
}
void begin_menu_countdown(const MenuSetupHooks *h) {
    native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1); native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(3);
    native_game_image.page.c1.vars.stage_callback = STAGE_CHOOSE_MENU_EXIT_AFTER_COUNTDOWN;
}
uint16_t filter_cockpit_message(uint16_t code,const MenuSetupHooks *h) {
    uint16_t flags=native_game_image.page.c4.vars.u58CC.cockpit_flags,state;

    if(!(flags&0x100u)) return code;
     native_game_image.page.c4.vars.message_code = (uint16_t)(code);
    flags|=1;  word(h,GAME_PTR(uint8_t,COCKPIT_FLAGS),flags);
    code&=0xff00u;

    if(code==0x4000 || code==0x4800) {
        state=native_game_image.page.c4.vars.message_state&0xdfffu;
         native_game_image.page.c4.vars.message_state = (uint16_t)(state);
    }
    return code;
}
void queue_indexed_menu_message(uint32_t mode,uint32_t position,uint32_t row,const MenuSetupHooks *h) {
    uint16_t index=(uint16_t)((uint16_t)((uint16_t)mode-3u)*2u),code;
    const uint8_t *selected;
    uint8_t *destination;

    selected=GAME_PTR(uint8_t,MENU_SELECTOR_RECORDS)+(int32_t)(*(int16_t *)((uint8_t *)&native_game_image.page.c3.vars.menu_selector_directory + (int32_t)(int16_t)index));

    code=(uint16_t)*(const GameWord *)(selected + (int32_t)(int16_t)((uint16_t)row*2u));

    destination=GAME_PTR(uint8_t,MESSAGE_QUEUE)+(int32_t)(int16_t)((uint16_t)position*2u);

    word(h,destination,code); word(h,destination+2,0);
}
