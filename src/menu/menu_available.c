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

        if(enabled && code_index<sizeof native_game_image.menu_available_codes/sizeof native_game_image.menu_available_codes[0]) {
            /* F1 belongs to heading 0x40. Only five optional labels exist;
             * C1017E's sixth load crosses into the message directory and
             * queues 0x0424, which is not a text selector. A completed pilot
             * can set all six bytes; keep its return prompt after F6. */
            *cursor++ = native_game_image.menu_available_codes[code_index];
            ++code_index;
        }

    }

    *cursor++ = 0x806e;
    *cursor = 0;
    native_game_image.stage_callback = STAGE_C0FCB4;
}
