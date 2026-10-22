/* Post-input stage sequence (STAGE_CALLBACK chain). */
#include "game/post_input.h"
#include "menu/menu_context_finish.h"
#include "menu/postflight_completion.h"
#include "menu/postflight_messages.h"
#include "menu/postflight_scheduler.h"
#include "menu/menu_followup.h"
#include "menu/menu_outcome.h"
#include "menu/menu_return.h"

#include "audio/sound.h"
#include "game/stages.h"

#include "game/globals.h"
#include "game/memory.h"
#include "game/game_vars.h"
#include "game/game_image.h"

void await_viewport_match(void) {
    if (((int16_t)native_game_image.page.c4.vars.post_input_countdown) >= 0) return;
    native_game_image.page.c4.vars.post_input_aux = 0;
    if (native_game_image.page.c4.vars.viewport_mode != native_game_image.page.c4.vars.viewport_target) return;
    native_game_image.page.c4.vars.post_input_countdown = 2;
    native_game_image.page.c1.vars.stage_callback = ROUTINE_COMPLETE_POST_INPUT;
}

void complete_post_input(void) {
    if (((int16_t)native_game_image.page.c4.vars.post_input_countdown) >= 0) return;
    native_game_image.page.c4.vars.post_input_event = 0;
    native_game_image.page.c4.vars.post_input_aux = 1;
    native_game_image.page.c1.vars.stage_callback = ROUTINE_AFTER_POST_INPUT;
}

/* The stages below run from STAGE_CALLBACK once per update; most wait for
 * POST_INPUT_COUNTDOWN to expire (go negative) and then install the next. */

static void next_stage(enum StageRoutine routine) { native_game_image.page.c1.vars.stage_callback = routine; }

