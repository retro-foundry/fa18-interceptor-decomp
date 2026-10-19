/* Cockpit display redraw requests. */
#include "cockpit/cockpit.h"

#include "game/globals.h"
#include "game/memory.h"
#include "game/shapes.h"
#include "game/game_vars.h"

#define REDRAW_PASSES 3 /* enough for both display pages */

int request_cockpit_redraw(void) {
    static const uint8_t displays[] = {0x1, 0x0, 0x3, 0x4, 0x8, 0x9, 0xA, 0xB, 0x5, 0x7, 0xD, 0xE, 0xF, 0x6};
    unsigned i;
    for (i = 0; i < sizeof displays; i++) GAME_VAR_SET_OFF(u8, Vars_C4, redraw_first, displays[i], REDRAW_PASSES);
    if (!GAME_VAR_GET(Vars_C4, redraw_keep_state)) {
        GAME_VAR_SET(Vars_C4, redraw_state_word, 0);
        GAME_VAR_SET(Vars_C4, redraw_state_long, 0);
    }
    return REDRAW_PASSES; /* C082B8; the remaining stores preserve it. */
}

void finish_scene_setup(void) {
    GAME_VAR_SET(Vars_C4, line_last_row, 0x90);
    request_cockpit_redraw();
}

void step_cockpit_slide(void) {
    int8_t animation = (int8_t)GAME_VAR_GET(Vars_C4, redraw_keep_state);
    int16_t origin = GAME_VAR_GET_AS(s16, Vars_C4, span_origin);
    gaddr entry;

    if (!animation) return;
    if ((origin < 0 ? -origin : origin) > 14) {
        GAME_VAR_SET(Vars_C4, redraw_keep_state, 0);
        return;
    }
    entry = SLIDE_TABLE + (gaddr)(int32_t)(int16_t)((animation - 1) * 8);
    if ((int8_t)GAME_GET(Shape_b0, GAME_GET(Shape_l0_l4, entry, l0), b0) > (int8_t)GAME_VAR_GET(Vars_C4, slide_step)) {
        int16_t rows;
        if (!(GAME_VAR_GET(Vars_C4, cockpit_flags) & 0x400)) {
            GAME_VAR_SET(Vars_C4, slide_step, 0);
            GAME_VAR_SET(Vars_C4, cockpit_flags, (uint16_t)(GAME_VAR_GET(Vars_C4, cockpit_flags) | 0x400));
        }
        rows = GAME_GET_OFF(s8, Shape_b0, GAME_GET(Shape_l0_l4, entry, l4), b0, (gaddr)(int32_t)(int8_t)GAME_VAR_GET(Vars_C4, slide_step));
        GAME_VAR_SET(Vars_C4, slide_step, (uint8_t)(GAME_VAR_GET(Vars_C4, slide_step) + 1));
        GAME_VAR_SET(Vars_C4, line_last_row, (int16_t)(rows + 0x90));
        GAME_VAR_SET(Vars_C4, redraw_state_word, rows);
        GAME_VAR_SET(Vars_C4, redraw_state_long, (int16_t)(rows * 40));
    } else {
        GAME_VAR_SET(Vars_C4, redraw_keep_state, 0);
        GAME_VAR_SET(Vars_C4, slide_step, 0);
        GAME_VAR_SET(Vars_C4, cockpit_flags, (uint16_t)(GAME_VAR_GET(Vars_C4, cockpit_flags) & ~0x400));
        GAME_VAR_SET(Vars_C4, redraw_state_long, 0);
        GAME_VAR_SET(Vars_C4, line_last_row, 0x90);
    }
    request_cockpit_redraw();
}
