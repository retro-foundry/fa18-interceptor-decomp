/* C11312: shared message queue reset, independent of scene/CPU owners. */
#include "game/stages.h"
#include "game/globals.h"
#include "game/game_vars.h"

void reset_message_sequence(void) {
    GAME_VAR_SET(Vars_C4, message_queue_word, 0);
    GAME_VAR_SET(Vars_C4, message_queue_02, 0);
    GAME_VAR_SET(Vars_C4, message_timer, 0x1B8);
    GAME_VAR_SET(Vars_C4, message_state_a, 0);
    GAME_VAR_SET(Vars_C4, message_state_b, 0);
    GAME_VAR_SET(Vars_C4, message_state_c, 0);
    GAME_VAR_SET(Vars_C4, message_state_d, 0);
}
