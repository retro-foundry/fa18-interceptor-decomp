/* C0FE36/C16406: pilot-log actions, independent of scene placement. */
#include "menu/menu_cold.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
static void observe(const MenuColdHooks *h,enum MenuColdPhase phase,uint32_t value,gaddr address) {
    if(h && h->observe) h->observe(h->context,phase,value,address);
}
static void consume(const MenuColdHooks *h,enum MenuColdChild child) {
    if(!h || !h->consume) abort();
    h->consume(h->context,child);
}
static void byte(const MenuColdHooks *h,gaddr address,uint8_t value) {
    GAME_REF(Shape_b0, address)->b0 = value; observe(h,MC_BYTE_STORE,value,address);
}
static void callback(const MenuColdHooks *h,gaddr value,int lea) {
    native_game_image.page.c1.vars.stage_callback = value; observe(h,MC_CALLBACK,value,(gaddr)lea);
}

void consume_menu_table_action(const MenuColdHooks *h) {
    uint8_t action=native_game_image.page.c4.vars.menu_table_action,changed;
    uint16_t value;
    observe(h,MC_BYTE_TEST,action,0);
    if(action) {
        action=native_game_image.page.c4.vars.menu_table_action; observe(h,MC_BYTE_D0_SUBTRACT,action,1);
        if(action==1) {
            changed=native_game_image.page.c4.vars.mode_table_changed; observe(h,MC_BYTE_TEST,changed,0);
            if(changed) {
                value=native_game_image.page.c4.vars.menu_table_status; observe(h,MC_WORD_D0,value,0);
                if(!value) {
                    consume(h,MENU_COLD_LOAD); byte(h,COMMAND_EVENT_COUNTER,0xff);
                    value=((uint16_t)GAME_REF(Shape_w4, native_game_image.page.c1.vars.mode_table)->w4);
                    observe(h,MC_WORD_D0,value,native_game_image.page.c1.vars.mode_table);
                    observe(h,MC_WORD_COMPARE,value,1);
                    if(value<=1) callback(h,0xc114d2,0);
                }
            }
        } else {
            action=native_game_image.page.c4.vars.menu_table_action; observe(h,MC_BYTE_D0_SUBTRACT,action,2);
            if(action==2) {
                consume(h,MENU_COLD_CLEAR_TABLE); consume(h,MENU_COLD_RESET);
                consume(h,MENU_COLD_CLEAR_SUMMARY); consume(h,MENU_COLD_SUMMARY);
                native_game_image.page.c4.vars.u574A.s574A.message_queue_word = 0x57; observe(h,MC_WORD_STORE,0x57,MESSAGE_QUEUE);
            }
        }
        byte(h,MENU_TABLE_ACTION,0);
    } else {
        action=native_game_image.page.c4.vars.sequence_phase; observe(h,MC_BYTE_TEST,action,0);
        if(action) callback(h,0xc0fbe0,1);
    }
    byte(h,MODE_SELECT,0);
}

void clear_menu_mode_table(const MenuColdHooks *h) {
    gaddr cursor=native_game_image.page.c1.vars.mode_table;
    unsigned count;
    observe(h,MC_TABLE_START,cursor,0);
    for(count=0;count<39;++count) {
        GAME_REF(Shape_w0, cursor)->w0 = 0; observe(h,MC_TABLE_WORD,0,cursor); cursor+=2;
        observe(h,MC_TABLE_NEXT,count+1u,cursor);
    }
    observe(h,MC_TABLE_END,39,0); byte(h,MODE_TABLE_CHANGED,1);
}
