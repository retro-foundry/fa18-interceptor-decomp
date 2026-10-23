#include "flight/attitude.h"

#include "game/globals.h"
#include "game/game_vars.h"
#include "game/game_image.h"

void attitude_angles(int16_t *a, int16_t *b) {
    if (native_game_image.page.c4.vars.context_select) {
        *a = (int16_t)(((int16_t)native_game_image.page.c4.vars.view_pan) >> 3);
        *b = 0;
    } else {
        *a = (int16_t)(native_game_image.page.c4.vars.u5A88.attitude_a >> 3);
        *b = (int16_t)(native_game_image.page.c4.vars.u5A88.v.u5A90.attitude_b >> 3);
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
        if (!native_game_image.page.c4.vars.attitude_latch) {
            native_game_image.page.c4.vars.attitude_latch = 1;
            native_game_image.page.c4.vars.update_mask = (uint8_t)(native_game_image.page.c4.vars.update_mask | 0x0B);
            native_game_image.page.c4.vars.attitude_band = 3;
        }
    } else {
        if (native_game_image.page.c4.vars.attitude_latch) {
            native_game_image.page.c4.vars.attitude_latch = 0;
            native_game_image.page.c4.vars.update_mask = (uint8_t)(native_game_image.page.c4.vars.update_mask | 0x0B);
        }
        if (a > 450 && a < 3200) {
            native_game_image.page.c4.vars.attitude_near = 1;
        } else {
            native_game_image.page.c4.vars.attitude_near = 0;
            if (a >= 3200) native_game_image.page.c4.vars.attitude_band = 0;
            else if (a > 300) native_game_image.page.c4.vars.attitude_band = 2;
            else if (a > 100) native_game_image.page.c4.vars.attitude_band = 1;
            else native_game_image.page.c4.vars.attitude_band = 0;
        }
    }

    native_game_image.page.c4.vars.status_ca = (uint16_t)(native_game_image.page.c4.vars.status_ca & ~0x0002);
    /* B's test is inclusive of 2700 when A is not past vertical. */
    if (past_vertical(a)) inverted = !past_vertical(b);
    else inverted = b >= 900 && b <= 2700;
    if (inverted) native_game_image.page.c4.vars.status_ca = (uint16_t)(native_game_image.page.c4.vars.status_ca | 0x0002);
}
