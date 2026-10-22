/* C0FE36/C16406: pilot-log actions, independent of scene placement. */
#include "menu/menu_cold.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"
static void consume(const MenuColdHooks *h,enum MenuColdChild child) {
    if(!h || !h->consume) abort();
    h->consume(h->context,child);
}
static void callback(const MenuColdHooks *h,enum StageRoutine value,int lea) {
    native_game_image.page.c1.vars.stage_callback = value;
}

void consume_menu_table_action(const MenuColdHooks *h) {
    uint8_t action=native_game_image.page.c4.vars.menu_table_action,changed;
    uint16_t value;

    if(action) {
        action=native_game_image.page.c4.vars.menu_table_action;
        if(action==1) {
            changed=native_game_image.page.c4.vars.mode_table_changed;
            if(changed) {
                value=native_game_image.page.c4.vars.menu_table_status;
                if(!value) {
                    consume(h,MENU_COLD_LOAD); native_game_image.page.c4.vars.command_event_counter = (uint8_t)(0xff);
                    value=(uint16_t)*(const GameWord *)(game_image_ptr(native_game_image.page.c1.vars.mode_table) + 4);


                    if(value<=1) callback(h,STAGE_C114D2,0);
                }
            }
        } else {
            action=native_game_image.page.c4.vars.menu_table_action;
            if(action==2) {
                consume(h,MENU_COLD_CLEAR_TABLE); consume(h,MENU_COLD_RESET);
                consume(h,MENU_COLD_CLEAR_SUMMARY); consume(h,MENU_COLD_SUMMARY);
                native_game_image.page.c4.vars.u574A.s574A.message_queue_word = 0x57;
            }
        }
        native_game_image.page.c4.vars.menu_table_action = (uint8_t)(0);
    } else {
        action=native_game_image.page.c4.vars.sequence_phase;
        if(action) callback(h,STAGE_C0FBE0,1);
    }
    native_game_image.page.c4.vars.mode_select = (uint8_t)(0);
}

void clear_menu_mode_table(const MenuColdHooks *h) {
    GameWord *cursor=(GameWord *)game_image_ptr(native_game_image.page.c1.vars.mode_table);
    unsigned count;

    for(count=0;count<39;++count) {
        *cursor++ = 0;

    }
native_game_image.page.c4.vars.mode_table_changed = (uint8_t)(1);
}
