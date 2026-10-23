/* Cockpit display redraw requests. */
#include "cockpit/cockpit.h"

#include "game/globals.h"
#include "game/memory.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

#define REDRAW_PASSES 3 /* enough for both display pages */

int request_cockpit_redraw(void) {
    static const uint8_t displays[] = {0x1, 0x0, 0x3, 0x4, 0x8, 0x9, 0xA, 0xB, 0x5, 0x7, 0xD, 0xE, 0xF, 0x6};
    unsigned i;
    for (i = 0; i < sizeof displays; i++) (&native_game_image.page.c4.vars.redraw_first)[displays[i]] = REDRAW_PASSES;
    if (!native_game_image.page.c4.vars.redraw_keep_state) {
        native_game_image.page.c4.vars.redraw_state_word = 0;
        native_game_image.page.c4.vars.redraw_state_long = 0;
    }
    return REDRAW_PASSES; /* C082B8; the remaining stores preserve it. */
}

void finish_scene_setup(void) {
    native_game_image.page.c4.vars.line_last_row = 0x90;
    request_cockpit_redraw();
}

void step_cockpit_slide(void) {
    int8_t animation = (int8_t)native_game_image.page.c4.vars.redraw_keep_state;
    int16_t origin = ((int16_t)native_game_image.page.c4.vars.span_origin);
    Shape_l0_l4 *entry;

    if (!animation) return;
    if ((origin < 0 ? -origin : origin) > 14) {
        native_game_image.page.c4.vars.redraw_keep_state = 0;
        return;
    }
    entry = (((Shape_l0_l4 *)(((uint8_t *)&native_game_image.page.c2.vars.slide_table) + ((int32_t)(int16_t)((animation - 1) * 8)))));
    if (*(int8_t *)game_ptr_checked(entry->l0) > (int8_t)native_game_image.page.c4.vars.mission_flags_b[3]) {
        int16_t rows;
        if (!(native_game_image.page.c4.vars.u58CC.cockpit_flags & 0x400)) {
            native_game_image.page.c4.vars.mission_flags_b[3] = 0;
            native_game_image.page.c4.vars.u58CC.cockpit_flags = (uint16_t)(native_game_image.page.c4.vars.u58CC.cockpit_flags | 0x400);
        }
        rows = ((int8_t)*(uint8_t *)((*(GamePointer *)&entry->l4) + ((int32_t)(int8_t)native_game_image.page.c4.vars.mission_flags_b[3])));
        native_game_image.page.c4.vars.mission_flags_b[3] = (uint8_t)(native_game_image.page.c4.vars.mission_flags_b[3] + 1);
        native_game_image.page.c4.vars.line_last_row = (int16_t)(rows + 0x90);
        native_game_image.page.c4.vars.redraw_state_word = rows;
        native_game_image.page.c4.vars.redraw_state_long = (int16_t)(rows * 40);
    } else {
        native_game_image.page.c4.vars.redraw_keep_state = 0;
        native_game_image.page.c4.vars.mission_flags_b[3] = 0;
        native_game_image.page.c4.vars.u58CC.cockpit_flags = (uint16_t)(native_game_image.page.c4.vars.u58CC.cockpit_flags & ~0x400);
        native_game_image.page.c4.vars.redraw_state_long = 0;
        native_game_image.page.c4.vars.line_last_row = 0x90;
    }
    request_cockpit_redraw();
}
