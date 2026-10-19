/* Periodic notification cadence. */
#include "game/notify.h"

#include "game/globals.h"
#include "game/memory.h"
#include "game/game_vars.h"
#include "game/game_image.h"

#define CADENCE_STEPS 8

void tick_notification_cadence(void) {
    int8_t step = (int8_t)(native_game_image.page.c4.vars.mission_flags_b[4] - 1);

    native_game_image.page.c4.vars.mission_flags_b[4] = (uint8_t)step;
    if (step <= 0) {
        native_game_image.page.c4.vars.mission_flags_b[4] = CADENCE_STEPS;
        native_game_image.page.c4.vars.mission_flags_b[2] = 0x86;
    } else if (step == 4) {
        native_game_image.page.c4.vars.mission_flags_b[2] = 0x06;
    } else if ((step & 3) == 2) {
        native_game_image.page.c4.vars.mission_flags_b[2] = 0x04;
    } else if (step > CADENCE_STEPS) {
        native_game_image.page.c4.vars.mission_flags_b[4] = CADENCE_STEPS;
        native_game_image.page.c4.vars.mission_flags_b[2] = 0;
    }
}
