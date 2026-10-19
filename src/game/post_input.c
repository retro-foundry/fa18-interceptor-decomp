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

void await_viewport_match(void) {
    if (GAME_VAR_GET_AS(s16, Vars_C4, post_input_countdown) >= 0) return;
    GAME_VAR_SET(Vars_C4, post_input_aux, 0);
    if (GAME_VAR_GET(Vars_C4, viewport_mode) != GAME_VAR_GET(Vars_C4, viewport_target)) return;
    GAME_VAR_SET(Vars_C4, post_input_countdown, 2);
    GAME_VAR_SET(Vars_C1, stage_callback, ROUTINE_COMPLETE_POST_INPUT);
}

void complete_post_input(void) {
    if (GAME_VAR_GET_AS(s16, Vars_C4, post_input_countdown) >= 0) return;
    GAME_VAR_SET(Vars_C4, post_input_event, 0);
    GAME_VAR_SET(Vars_C4, post_input_aux, 1);
    GAME_VAR_SET(Vars_C1, stage_callback, ROUTINE_AFTER_POST_INPUT);
}

void start_context_stage(void) {
    begin_menu_context(NULL);
}

void check_post_input_expiry(void) {
    expire_menu_context(NULL);
}

/* The stages below run from STAGE_CALLBACK once per update; most wait for
 * POST_INPUT_COUNTDOWN to expire (go negative) and then install the next. */

static int countdown_expired(void) { return GAME_VAR_GET_AS(s16, Vars_C4, post_input_countdown) < 0; }
static void next_stage(gaddr routine) { GAME_VAR_SET(Vars_C1, stage_callback, routine); }

void await_viewport_then_ready(void) { await_postflight_viewport(NULL); }

void mark_viewport_ready(void) { mark_postflight_viewport_ready(NULL); }

void choose_after_countdown(void) {
    choose_menu_exit_after_countdown(NULL);
}

void leave_on_key_or_message(void) {
    leave_menu_on_key_or_message(NULL);
}

void reset_viewport_after_countdown(void) {
    reset_menu_viewport_after_countdown(NULL);
}

void enter_mode_four_when_ready(void) {
    enter_menu_mode_four(NULL);
}

void queue_message_four(void) {
    queue_menu_message_four(NULL);
}

void start_outcome_countdown(void) {
    start_menu_outcome(NULL);
}

void expire_to_fire_state(void) { expire_postflight_completion(NULL); }

void end_on_message(void) { end_postflight_message(NULL); }

void follow_message_or_phase(void) { follow_postflight_message_or_phase(NULL); }

void restart_after_countdown(void) { restart_postflight_after_countdown(NULL); }

void begin_phase_three(void) {
    schedule_postflight(POSTFLIGHT_MODE_NINE,0,0,NULL);
}

void raise_event_after_countdown(void) { raise_postflight_message_event(NULL); }

void queue_mode_messages(void) {
    advance_menu_mode_messages(NULL);
}
