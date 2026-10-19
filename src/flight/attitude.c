#include "flight/attitude.h"

#include "game/globals.h"
#include "game/game_vars.h"

void attitude_angles(int16_t *a, int16_t *b) {
    if (GAME_VAR_GET(Vars_C4, context_select)) {
        *a = (int16_t)(GAME_VAR_GET_AS(s16, Vars_C4, view_pan) >> 3);
        *b = 0;
    } else {
        *a = (int16_t)(GAME_VAR_GET(Vars_C4, attitude_a) >> 3);
        *b = (int16_t)(GAME_VAR_GET(Vars_C4, attitude_b) >> 3);
    }
}

/* Between 90 and 270 degrees: past vertical. */
static int past_vertical(int16_t angle) {
    return angle >= 900 && angle < 2700;
}

void update_attitude_flags(void) {
    int16_t a, b;
    int inverted;

    attitude_angles(&a, &b);
    if (a > 600 && a < 3150) {
        if (!GAME_VAR_GET(Vars_C4, attitude_latch)) {
            GAME_VAR_SET(Vars_C4, attitude_latch, 1);
            GAME_VAR_SET(Vars_C4, update_mask, (uint8_t)(GAME_VAR_GET(Vars_C4, update_mask) | 0x0B));
            GAME_VAR_SET(Vars_C4, attitude_band, 3);
        }
    } else {
        if (GAME_VAR_GET(Vars_C4, attitude_latch)) {
            GAME_VAR_SET(Vars_C4, attitude_latch, 0);
            GAME_VAR_SET(Vars_C4, update_mask, (uint8_t)(GAME_VAR_GET(Vars_C4, update_mask) | 0x0B));
        }
        if (a > 450 && a < 3200) {
            GAME_VAR_SET(Vars_C4, attitude_near, 1);
        } else {
            GAME_VAR_SET(Vars_C4, attitude_near, 0);
            if (a >= 3200) GAME_VAR_SET(Vars_C4, attitude_band, 0);
            else if (a > 300) GAME_VAR_SET(Vars_C4, attitude_band, 2);
            else if (a > 100) GAME_VAR_SET(Vars_C4, attitude_band, 1);
            else GAME_VAR_SET(Vars_C4, attitude_band, 0);
        }
    }

    GAME_VAR_SET(Vars_C4, status_ca, (uint16_t)(GAME_VAR_GET(Vars_C4, status_ca) & ~0x0002));
    /* B's test is inclusive of 2700 when A is not past vertical. */
    if (past_vertical(a)) inverted = !past_vertical(b);
    else inverted = b >= 900 && b <= 2700;
    if (inverted) GAME_VAR_SET(Vars_C4, status_ca, (uint16_t)(GAME_VAR_GET(Vars_C4, status_ca) | 0x0002));
}
