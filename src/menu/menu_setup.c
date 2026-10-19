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
static void byte(const MenuSetupHooks *h,gaddr address,uint8_t value) {
    GAME_REF(Shape_b0, address)->b0 = value;
}
static void word(const MenuSetupHooks *h,gaddr address,uint16_t value) {
    GAME_REF(Shape_w0, address)->w0 = value;
}
static void longword(const MenuSetupHooks *h,gaddr address,uint32_t value) {
    GAME_REF(Shape_l0, address)->l0 = value;
}
void queue_top_level_menu_messages(const MenuSetupHooks *h) {
    static const uint16_t codes[]={6,100,101,102,103,104,105,106,107,108,109};
    gaddr cursor=MESSAGE_QUEUE;
    unsigned i;
    longword(h,MESSAGE_TIMER,0x1e0);
    for(i=0;i<sizeof codes/sizeof codes[0];++i) {
        GAME_REF(Shape_w0, cursor)->w0 = codes[i];
        cursor+=2;
    }
    GAME_REF(Shape_w0, cursor)->w0 = 0;
}
void begin_top_level_menu(const MenuSetupHooks *h) {
    gaddr cursor=MESSAGE_QUEUE;
    uint8_t flags;

    longword(h,MASTER_VOLUME_TARGET,0x1f0000);
    flags=native_game_image.page.c4.vars.u5B58.s5B58.sound_flags;
    if(flags&0x80u) {
        flags=native_game_image.page.c4.vars.volume_fading;
        if(!flags) longword(h,MASTER_VOLUME,0x1f0000);
    }
    consume(h,MENU_SETUP_SOUND,15); byte(h,VOLUME_FADING,1);
    consume(h,MENU_SETUP_CLEAR,0); consume(h,MENU_SETUP_RESET,0);
    consume(h,MENU_SETUP_DELAY,0xc000);
}
void finish_top_level_menu(const MenuSetupHooks *h) {
    byte(h,CONTEXT_GATE,0);
    consume(h,MENU_SETUP_SCRIPT,0xc08490); queue_top_level_menu_messages(h);
    native_game_image.page.c1.vars.stage_callback = 0xc0fcb4;
}
void start_top_level_menu(const MenuSetupHooks *h) {
    begin_top_level_menu(h);
    finish_top_level_menu(h);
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
    byte(h,VOLUME_FADING,2);
}
void begin_menu_countdown(const MenuSetupHooks *h) {
    byte(h,POST_INPUT_AUX,1); word(h,POST_INPUT_COUNTDOWN,3);
    native_game_image.page.c1.vars.stage_callback = 0xc0fb70;
}
uint16_t filter_cockpit_message(uint16_t code,const MenuSetupHooks *h) {
    uint16_t flags=native_game_image.page.c4.vars.u58CC.cockpit_flags,state;


    if(!(flags&0x100u)) return code;
word(h,MESSAGE_CODE,code);
    flags|=1; word(h,COCKPIT_FLAGS,flags);
    code&=0xff00u;

    if(code!=0x4000) ((void)0);
    if(code==0x4000 || code==0x4800) {
        state=native_game_image.page.c4.vars.message_state&0xdfffu;
word(h,MESSAGE_STATE,state);
    }
    return code;
}
void queue_indexed_menu_message(uint32_t mode,uint32_t position,uint32_t row,const MenuSetupHooks *h) {
    uint16_t index=(uint16_t)((uint16_t)((uint16_t)mode-3u)*2u),code;
    gaddr selected,destination;


    selected=MENU_SELECTOR_RECORDS+(gaddr)(int32_t)rd_s16(GAME_ADDR(Vars_C3, Vars_C3_base, menu_selector_directory) + (gaddr)(int32_t)(int16_t)index);

    code=rd_u16(GAME_ADDR(Shape_w0, selected, w0) + (gaddr)(int32_t)(int16_t)((uint16_t)row*2u));

    destination=MESSAGE_QUEUE+(gaddr)(int32_t)(int16_t)((uint16_t)position*2u);

    word(h,destination,code); word(h,destination+2,0);
}
