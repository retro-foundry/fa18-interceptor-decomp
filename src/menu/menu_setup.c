#include "menu/menu_setup.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"

static void observe(const MenuSetupHooks *h,enum MenuSetupPhase phase,uint32_t value,gaddr address) {
    if(h && h->observe) h->observe(h->context,phase,value,address);
}
static void consume(const MenuSetupHooks *h,enum MenuSetupCall call,uint32_t value) {
    if(!h->consume) abort();
    h->consume(h->context,call,value);
}
static void byte(const MenuSetupHooks *h,gaddr address,uint8_t value) {
    GAME_BYTE(address) = value; observe(h,MENU_SETUP_BYTE_STORE,value,address);
}
static void word(const MenuSetupHooks *h,gaddr address,uint16_t value) {
    GAME_WORD(address) = value; observe(h,MENU_SETUP_WORD_STORE,value,address);
}
static void longword(const MenuSetupHooks *h,gaddr address,uint32_t value) {
    GAME_LONG(address) = value; observe(h,MENU_SETUP_LONG_STORE,value,address);
}
void queue_top_level_menu_messages(const MenuSetupHooks *h) {
    static const uint16_t codes[]={6,100,101,102,103,104,105,106,107,108,109};
    gaddr cursor=MESSAGE_QUEUE;
    unsigned i;
    native_game_image.page.c4.vars.message_timer = (uint32_t)(0x1e0);
    for(i=0;i<sizeof codes/sizeof codes[0];++i) {
        GAME_WORD(cursor) = codes[i]; observe(h,MENU_SETUP_QUEUE_WORD,codes[i],cursor);
        cursor+=2; observe(h,MENU_SETUP_QUEUE_NEXT,cursor,0);
    }
    GAME_WORD(cursor) = 0; observe(h,MENU_SETUP_QUEUE_WORD,0,cursor);
}
void begin_top_level_menu(const MenuSetupHooks *h) {
    gaddr cursor=MESSAGE_QUEUE;
    uint8_t flags;
    observe(h,MENU_SETUP_CURSOR,cursor,0);
    native_game_image.page.c4.vars.master_volume_target = (uint32_t)(0x1f0000);
    flags=native_game_image.page.c4.vars.u5B58.s5B58.sound_flags; observe(h,MENU_SETUP_BIT_TEST,flags,7);
    if(flags&0x80u) {
        flags=native_game_image.page.c4.vars.volume_fading; observe(h,MENU_SETUP_BYTE_D0,flags,0);
        if(!flags) longword(h,MASTER_VOLUME,0x1f0000);
    }
    consume(h,MENU_SETUP_SOUND,15); native_game_image.page.c4.vars.volume_fading = (uint8_t)(1);
    consume(h,MENU_SETUP_CLEAR,0); consume(h,MENU_SETUP_RESET,0);
    consume(h,MENU_SETUP_DELAY,0xc000);
}
void finish_top_level_menu(const MenuSetupHooks *h) {
    native_game_image.page.c4.vars.context_gate = (uint8_t)(0);
    consume(h,MENU_SETUP_SCRIPT,0xc08490); queue_top_level_menu_messages(h);
    native_game_image.page.c1.vars.stage_callback = 0xc0fcb4; observe(h,MENU_SETUP_CALLBACK,0xc0fcb4,0);
}
void select_menu_sound_pair(uint32_t volume,const MenuSetupHooks *h) {
    uint8_t value=native_game_image.page.c4.vars.volume_fading;
    observe(h,MENU_SETUP_BYTE_D0,value,0);
    if(value) return;
    value=native_game_image.page.c4.vars.u5B58.s5B58.sound_flags; observe(h,MENU_SETUP_BIT_TEST,value,7);
    if(value&0x80u) {
        consume(h,MENU_SOUND_FREE_BEFORE,0);
        consume(h,MENU_SOUND_FIXED_FIRST,63); consume(h,MENU_SOUND_FIXED_SECOND,63);
    } else {
        value=native_game_image.page.c4.vars.u5B58.s5B58.command_gear_gate_02; observe(h,MENU_SETUP_BIT_TEST,value,2);
        if(!(value&4u)) { consume(h,MENU_SOUND_FREE_OTHER,0); return; }
        consume(h,MENU_SOUND_ARGUMENT_FIRST,volume); consume(h,MENU_SOUND_ARGUMENT_SECOND,volume);
    }
    native_game_image.page.c4.vars.volume_fading = (uint8_t)(2);
}
void begin_menu_countdown(const MenuSetupHooks *h) {
    native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1); native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(3);
    native_game_image.page.c1.vars.stage_callback = 0xc0fb70; observe(h,MENU_SETUP_TAIL_CALLBACK,0xc0fb70,0);
}
uint16_t filter_cockpit_message(uint16_t code,const MenuSetupHooks *h) {
    uint16_t flags=native_game_image.page.c4.vars.u58CC.cockpit_flags,state;
    observe(h,MENU_SETUP_COCKPIT_READ,flags,0);
    observe(h,MENU_SETUP_BIT_TEST,flags,8);
    if(!(flags&0x100u)) return code;
    observe(h,MENU_SETUP_MESSAGE_READ,code,0); native_game_image.page.c4.vars.message_code = (uint16_t)(code);
    flags|=1; observe(h,MENU_SETUP_COCKPIT_HELD,flags,0); word(h,COCKPIT_FLAGS,flags);
    code&=0xff00u; observe(h,MENU_SETUP_MESSAGE_MASK,code,0);
    observe(h,MENU_SETUP_MESSAGE_COMPARE,code,0x4000);
    if(code!=0x4000) observe(h,MENU_SETUP_MESSAGE_COMPARE,code,0x4800);
    if(code==0x4000 || code==0x4800) {
        state=native_game_image.page.c4.vars.message_state&0xdfffu;
        observe(h,MENU_SETUP_MESSAGE_STATE,state,0); native_game_image.page.c4.vars.message_state = (uint16_t)(state);
    }
    return code;
}
void queue_indexed_menu_message(uint32_t mode,uint32_t position,uint32_t row,const MenuSetupHooks *h) {
    uint16_t index=(uint16_t)((uint16_t)((uint16_t)mode-3u)*2u),code;
    gaddr selected;
    gaddr destination;
    observe(h,MENU_SETUP_SELECTOR_BASE,0,MENU_SELECTOR_RECORDS);
    observe(h,MENU_SETUP_SELECTOR_MODE,mode,0);
    selected=MENU_SELECTOR_RECORDS+(gaddr)(int32_t)rd_s16(GAME_ADDR(Vars_C3, Vars_C3_base, menu_selector_directory) + (gaddr)(int32_t)(int16_t)index);
    observe(h,MENU_SETUP_SELECTOR_ROW,row,selected);
    code=rd_u16(GAME_ADDR(Shape_w0, selected, w0) + (gaddr)(int32_t)(int16_t)((uint16_t)row*2u));
    observe(h,MENU_SETUP_SELECTOR_CODE,code,0);
    destination=MESSAGE_QUEUE+(gaddr)(int32_t)(int16_t)((uint16_t)position*2u);
    observe(h,MENU_SETUP_SELECTOR_DESTINATION,position,MESSAGE_QUEUE);
    word(h,destination,code); word(h,destination+2,0);
}
