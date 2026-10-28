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


/* Latch one axis; while paused (or a context is starting) it is also
 * mirrored into the player record under `mask`. */
static void latch_axis(uint8_t *axis, uint8_t direction, uint8_t mask) {
    *axis = direction;
    if (native_game_image.pause_a || native_game_image.context_started)
        native_game_image.control[0].controls = (uint8_t)((native_game_image.control[0].controls & ~mask) | direction);
}

void latch_joystick_input(uint16_t joy) {
    int up = ((joy >> 9) ^ (joy >> 8)) & 1, down = ((joy >> 1) ^ joy) & 1;

    native_game_image.stick_raw = joy;
    if (up) {
        latch_axis(((uint8_t *)&native_game_image.stick_y), STICK_UP, 0x30);
        native_game_image.stick_y_held = 1;
    } else if (down) {
        latch_axis(((uint8_t *)&native_game_image.stick_y), STICK_DOWN, 0x30);
        native_game_image.stick_y_held = 1;
    } else if (native_game_image.stick_y_held) {
        latch_axis(((uint8_t *)&native_game_image.stick_y), 0, 0x30);
        native_game_image.stick_y_held = 0;
    }
    if (joy & 0x0200) {
        latch_axis(((uint8_t *)&native_game_image.stick_x), STICK_LEFT, 0x0C);
        native_game_image.stick_x_held = 1;
    } else if (joy & 0x0002) {
        latch_axis(((uint8_t *)&native_game_image.stick_x), STICK_RIGHT, 0x0C);
        native_game_image.stick_x_held = 1;
    } else if (native_game_image.stick_x_held) {
        latch_axis(((uint8_t *)&native_game_image.stick_x), 0, 0x0C);
        native_game_image.stick_x_held = 0;
    }
}
