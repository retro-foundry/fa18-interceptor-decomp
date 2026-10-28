/* C16D04: prepare the timer request, consume its actual clock boundary, then
 * publish the returned seconds and fraction. Shared by host and Amiga clocks. */
#include "menu/menu_context_finish.h"
#include "game/game_image.h"
#include <stdlib.h>

void read_menu_time_sample(const MenuContextHooks *h) {
    uint8_t *request=(uint8_t *)&native_game_image.menu_time_request;
    request[8]=5;request[9]=0;
    *(GameLong *)(request+10)=0;*(GameLong *)(request+14)=0;
    *(GameWord *)(request+28)=10;
    if(!h || !h->consume) abort();
    h->consume(h->context,MC_TIMER_REQUEST);
    native_game_image.readout_sample=native_game_image.menu_time_request_20;
    native_game_image.sample_fraction=native_game_image.menu_time_request_24;
}
