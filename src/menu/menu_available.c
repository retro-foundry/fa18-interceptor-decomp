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
    uint16_t *cursor=native_game_image.page.c4.vars.u574A.words;
    gaddr code_cursor=MENU_AVAILABLE_CODES;
    uint8_t mode;
    consume(h,MENU_COLD_CLEAR_QUEUE);
    *cursor++ = 0x40;

    for(mode=3;mode<9;++mode) {
        uint8_t enabled;

        enabled=(*(uint8_t *)((uint8_t *)&GAME_PTR(Shape_b12, native_game_image.page.c1.vars.mode_table)->b12 + (mode)));

        if(enabled) {
            uint16_t code=GAME_WORD(code_cursor);
            *cursor++ = code;
            code_cursor+=2;
        }

    }

    *cursor++ = 0x806e;
    *cursor = 0;
    native_game_image.page.c1.vars.stage_callback = 0xc0fcb4;
}
