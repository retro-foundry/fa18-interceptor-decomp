#include "game/game_image.h"
#include "menu/menu_start.h"
#include "menu/menu_setup.h"
#include "audio/sound.h"
#include "render/render_buffers.h"
#include "game/stages.h"
#include <stdio.h>
#include <stdlib.h>

static void menu_setup_child(void *context,enum MenuSetupCall call,uint32_t value) {
    NativeMenuSetup *setup=context;
    switch(call) {
    case MENU_SETUP_SOUND: start_menu_sound_pair((int32_t)value); break;
    case MENU_SETUP_CLEAR: clear_render_buffers(); break;
    case MENU_SETUP_RESET: reset_message_sequence(); break;
    case MENU_SETUP_DELAY:
        /* Nominal C0E78A conversion for the menu's short pause. No input/game
         * update runs during this host-clock pause; source CPU timing is not
         * reproduced by this conversion. */
        /* Only source delay $C000 reaches this private owner: the product fits 32 bits. */
        setup->ready_tick+=(unsigned)((value*66u*50+7093790-1)/7093790);
        setup->pending=1;
        break;
    case MENU_SETUP_SCRIPT: if(value!=0xc08490u) abort(); /* the only script the top-level menu supplies */
        load_long_table((uint8_t *)((uint8_t *)&native_game_image.page.c0.vars.max_y_2de)); break;
    default: fprintf(stderr,"native menu setup child unavailable: %u\n",(unsigned)call);abort();
    }
}
void native_menu_begin(NativeMenuSetup *setup,unsigned ticks) {
    setup->ready_tick=ticks;setup->pending=0;
    const MenuSetupHooks hooks={.consume=menu_setup_child,.context=setup};
    begin_top_level_menu(&hooks);
}
int native_menu_resume(NativeMenuSetup *setup,unsigned ticks) {
    if(!setup->pending) return 1;
    if(ticks<setup->ready_tick) return 0;
    const MenuSetupHooks hooks={.consume=menu_setup_child,.context=setup};
    finish_top_level_menu(&hooks);
    setup->pending=0;
    return 1;
}
