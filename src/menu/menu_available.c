/* C1017E: selectable mission queue; separated from scene placement. */
#include "menu/menu_cold.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
static void consume(const MenuColdHooks *h,enum MenuColdChild child) {
    if(!h || !h->consume) abort();
    h->consume(h->context,child);
}

void queue_available_menu_modes(const MenuColdHooks *h) {
    gaddr cursor=MESSAGE_QUEUE,code_cursor=MENU_AVAILABLE_CODES;
    uint8_t mode;
    consume(h,MENU_COLD_CLEAR_QUEUE);
    GAME_REF(Shape_w0, cursor)->w0 = 0x40; cursor+=2;

    for(mode=3;mode<9;++mode) {
        uint8_t enabled;

        enabled=rd_u8(GAME_ADDR(Shape_b12, native_game_image.page.c1.vars.mode_table, b12) + mode);

        if(enabled) {
            uint16_t code=GAME_REF(Shape_w0, code_cursor)->w0;
            GAME_REF(Shape_w0, cursor)->w0 = code;
            code_cursor+=2; cursor+=2;
        }

    }

    GAME_REF(Shape_w0, cursor)->w0 = 0x806e;
    cursor+=2;
    GAME_REF(Shape_w0, cursor)->w0 = 0;
    native_game_image.page.c1.vars.stage_callback = 0xc0fcb4;
}
