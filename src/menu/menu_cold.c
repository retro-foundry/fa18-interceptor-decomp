#include "menu/menu_cold.h"
#include "game/globals.h"
#include "render/view.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
static void consume(const MenuColdHooks *h,enum MenuColdChild child) {
    if(!h->consume) abort();
    h->consume(h->context,child);
}
static void byte(const MenuColdHooks *h,gaddr address,uint8_t value) {
    GAME_REF(Shape_b0, address)->b0 = value;
}
static void callback(const MenuColdHooks *h,gaddr value,int lea) {
    native_game_image.page.c1.vars.stage_callback = value;
}

void leave_menu_after_countdown(const MenuColdHooks *h,int set_context) {
    uint16_t countdown;
    if(set_context) byte(h,CONTEXT_GATE,1);
    countdown=native_game_image.page.c4.vars.post_input_countdown;
    if((int16_t)countdown<0) {

        byte(h,POST_INPUT_AUX,0); byte(h,VIEWPORT_TARGET,15); byte(h,VIEWPORT_MODE,0);
        callback(h,set_context?0xc10418:0xc1029e,1);
    }
}
void set_menu_position_preset(const MenuColdHooks *h,int alternate) {
    uint32_t x=alternate?0x0f248000u:0x10800000u;
    uint32_t y=alternate?0x5000u:0x03000000u;
    uint32_t z=alternate?0x0fccf000u:0x10c00000u;
    set_observer_position((int32_t)x,(int32_t)y,(int32_t)z);

}
void refresh_menu_cockpit(const MenuColdHooks *h) {
    uint16_t flags;
    consume(h,MENU_COLD_POSITION);
    flags=native_game_image.page.c4.vars.u58CC.cockpit_flags|0x800u;
native_game_image.page.c4.vars.u58CC.cockpit_flags = flags;
    consume(h,MENU_COLD_UPDATE);
}
