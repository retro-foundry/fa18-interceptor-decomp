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
    uint16_t *cursor=native_game_image.message_queue;
    unsigned code_index=0;
    uint8_t mode;
    consume(h,MENU_COLD_CLEAR_QUEUE);
    *cursor++ = 0x40;

    for(mode=3;mode<9;++mode) {
        uint8_t enabled;

        enabled=native_game_image.player_log->mode_attempts[mode];

        if(enabled) {
            /* C1017E advances only for enabled modes. Its sixth load is
             * C3ED0A, the adjacent directory's first word; preserve that
             * original case without stepping outside the typed array. */
            const unsigned codes=sizeof native_game_image.menu_available_codes/sizeof native_game_image.menu_available_codes[0];
            *cursor++ = code_index<codes?native_game_image.menu_available_codes[code_index]:
                (uint16_t)native_game_image.message_directory[0];
            ++code_index;
        }

    }

    *cursor++ = 0x806e;
    *cursor = 0;
    native_game_image.stage_callback = STAGE_C0FCB4;
}
