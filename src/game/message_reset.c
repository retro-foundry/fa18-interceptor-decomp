/* C11312: shared message queue reset, independent of scene/CPU owners. */
#include "game/stages.h"
#include "game/globals.h"
#include "game/game_vars.h"
#include "game/game_image.h"

void reset_message_sequence(void) {
    native_game_image.page.c4.vars.u574A.s574A.message_queue_word = 0;
    native_game_image.page.c4.vars.u574A.s574A.message_queue_02 = 0;
    native_game_image.page.c4.vars.message_timer = 0x1B8;
    native_game_image.page.c4.vars.message_state_a = 0;
    native_game_image.page.c4.vars.message_state_b = 0;
    native_game_image.page.c4.vars.message_state_c = 0;
    native_game_image.page.c4.vars.message_state_d = 0;
}
