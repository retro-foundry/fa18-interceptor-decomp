/* Source player control state and command publication; no device I/O. */
#include "input/player_input.h"
#include "input/command_publication.h"
#include "cockpit/cockpit.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_vars.h"

static uint16_t last_row_for_mode(int8_t mode) {
    if (mode < 3 || mode == 10 || mode == 11) return 0x90;
    if (mode >= 5 && mode <= 7) return 0xB3;
    return 0xA7;
}

void queue_view_key(uint8_t raw) {
    queue_view_key_result(raw);
}
ViewKeyResult queue_view_key_result(uint8_t raw) {
    request_cockpit_redraw();
    const uint8_t mode=GAME_VAR_GET(Vars_C4, view_mode); /* C1BA8C, before publication. */
    GAME_VAR_SET(Vars_C4, line_last_row, last_row_for_mode((int8_t)mode));
    const CommandPublicationResult publication=publish_command_event_result(raw,NULL);
    return (ViewKeyResult){mode,publication.queued,publication.translated_index};
}

int drop_lost_selection(void) {
    return drop_lost_selection_result().published;
}
SelectionCleanupResult drop_lost_selection_result(void) {
    gaddr record;
    if (!GAME_VAR_GET(Vars_C4, target_record)) return (SelectionCleanupResult){0};
    record = CONTROL_RECORDS + (gaddr)((uint32_t)(int32_t)GAME_VAR_GET_AS(s16, Vars_C4, target_record) << 9);
    if (GAME_GET(Shape_w0, record, w0) & 0x40) return (SelectionCleanupResult){0};
    GAME_VAR_SET(Vars_C4, target_record, 0);
    GAME_VAR_SET(Vars_C4, view_record, 0);
    GAME_VAR_SET(Vars_C4, update_mask, 0xFF);
    if (GAME_VAR_GET(Vars_C4, context_select)) return (SelectionCleanupResult){0};
    GAME_VAR_SET(Vars_C4, view_mode, 0);
    GAME_VAR_SET(Vars_C4, span_origin, 0);
    GAME_VAR_SET(Vars_C4, span_origin_y, 0);
    return (SelectionCleanupResult){.published=1,.view=queue_view_key_result(0)};
}

/* PLAYER_STICK fields: bits 0-1 throttle, 2-3 stick X, 4-5 stick Y. */
static void set_stick_bits(uint8_t keep, uint8_t value) {
    GAME_VAR_SET(Vars_C4, player_stick, (uint8_t)((GAME_VAR_GET(Vars_C4, player_stick) & keep) | value));
}

void set_throttle_input(uint8_t value) { set_stick_bits(0xFC, value); }

void release_throttle_keys(void) {
    GAME_VAR_SET(Vars_C4, function_key_level, 0);
    set_throttle_input(THROTTLE_HOLD);
}

void set_stick_y(uint8_t value) {
    GAME_VAR_SET(Vars_C4, stick_y, value);
    if (GAME_VAR_GET(Vars_C4, pause_a) || GAME_VAR_GET(Vars_C4, context_started)) set_stick_bits(0xCF, value);
}

void set_stick_x(uint8_t value) {
    GAME_VAR_SET(Vars_C4, stick_x, value);
    if (GAME_VAR_GET(Vars_C4, pause_a) || GAME_VAR_GET(Vars_C4, context_started)) set_stick_bits(0xF3, value);
}

void check_typed_code(void) {
    gaddr expected = EXPECTED_CODE, typed = KEY_TRANSLATED;
    int16_t left = (int16_t)(GAME_VAR_GET(Vars_C1, expected_length) + 2);
    do {
        int8_t want = (int8_t)GAME_GET(Shape_b0, expected++, b0);
        if (want <= 0) break;
        if ((uint8_t)want != GAME_GET(Shape_b0, typed++, b0)) {
            GAME_VAR_SET(Vars_C4, context_request, 0xFF);
            return;
        }
    } while (left-- != 0);
    GAME_VAR_SET(Vars_C4, context_request, 1);
}
