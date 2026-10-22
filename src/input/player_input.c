/* Player input. */
#include "input/player_input.h"
#include "input/command_publication.h"

#include "cockpit/cockpit.h"

#include "game/globals.h"
#include "game/hardware.h"
#include "game/memory.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

#ifndef FA18_NATIVE
int read_mouse_buttons(void) {
    int buttons = 0;
    if (!(native_game_image.page.c1.vars.ciaa_port_copy & 0x40)) buttons |= MOUSE_LEFT;   /* /FIR0 low */
    if (!(custom_read(POTINP) & 0x0400)) buttons |= MOUSE_RIGHT;  /* DATLY low */
    return buttons;
}
#endif

/* Latch one axis; while paused (or a context is starting) it is also
 * mirrored into the player record under `mask`. */
static void latch_axis(uint8_t *axis, uint8_t direction, uint8_t mask) {
    *axis = direction;
    if (native_game_image.page.c4.vars.pause_a || native_game_image.page.c4.vars.context_started)
        native_game_image.page.c4.vars.player_stick = (uint8_t)((native_game_image.page.c4.vars.player_stick & ~mask) | direction);
}

void latch_joystick_input(uint16_t joy) {
    int up = ((joy >> 9) ^ (joy >> 8)) & 1, down = ((joy >> 1) ^ joy) & 1;

    native_game_image.page.c4.vars.stick_raw = joy;
    if (up) {
        latch_axis(GAME_PTR(uint8_t,STICK_Y), STICK_UP, 0x30);
        native_game_image.page.c4.vars.stick_y_held = 1;
    } else if (down) {
        latch_axis(GAME_PTR(uint8_t,STICK_Y), STICK_DOWN, 0x30);
        native_game_image.page.c4.vars.stick_y_held = 1;
    } else if (native_game_image.page.c4.vars.stick_y_held) {
        latch_axis(GAME_PTR(uint8_t,STICK_Y), 0, 0x30);
        native_game_image.page.c4.vars.stick_y_held = 0;
    }
    if (joy & 0x0200) {
        latch_axis(GAME_PTR(uint8_t,STICK_X), STICK_LEFT, 0x0C);
        native_game_image.page.c4.vars.stick_x_held = 1;
    } else if (joy & 0x0002) {
        latch_axis(GAME_PTR(uint8_t,STICK_X), STICK_RIGHT, 0x0C);
        native_game_image.page.c4.vars.stick_x_held = 1;
    } else if (native_game_image.page.c4.vars.stick_x_held) {
        latch_axis(GAME_PTR(uint8_t,STICK_X), 0, 0x0C);
        native_game_image.page.c4.vars.stick_x_held = 0;
    }
}
#ifndef FA18_NATIVE
void read_joystick(void) { latch_joystick_input(custom_read(JOY1DAT)); }
#endif
