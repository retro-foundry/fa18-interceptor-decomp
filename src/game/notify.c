/* Periodic notification cadence. */
#include "game/notify.h"

#include "game/globals.h"
#include "game/memory.h"
#include "game/game_vars.h"

#define CADENCE_STEPS 8

void tick_notification_cadence(void) {
    int8_t step = (int8_t)(GAME_VAR_GET(Vars_C4, notify_countdown) - 1);

    GAME_VAR_SET(Vars_C4, notify_countdown, (uint8_t)step);
    if (step <= 0) {
        GAME_VAR_SET(Vars_C4, notify_countdown, CADENCE_STEPS);
        GAME_VAR_SET(Vars_C4, notify_code, 0x86);
    } else if (step == 4) {
        GAME_VAR_SET(Vars_C4, notify_code, 0x06);
    } else if ((step & 3) == 2) {
        GAME_VAR_SET(Vars_C4, notify_code, 0x04);
    } else if (step > CADENCE_STEPS) {
        GAME_VAR_SET(Vars_C4, notify_countdown, CADENCE_STEPS);
        GAME_VAR_SET(Vars_C4, notify_code, 0);
    }
}
