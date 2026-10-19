/* Small update stages. */
#include "game/stages.h"
#include "menu/menu_context_finish.h"
#include "menu/postflight_completion.h"
#include "input/command_publication.h"

#include "cockpit/cockpit.h"
#include "audio/sound.h"
#include "game/fault.h"
#include "math/fixed_math.h"
#include "game/globals.h"
#include "input/player_input.h"
#include "render/render_buffers.h"
#include "world/scene_setup.h"
#include "world/scene_dispatch.h"
#include "flight/target_heading.h"
#include "render/view.h"
#include "game/records.h"
#include "game/game_vars.h"

void initialize_scene_state(const SceneStartHooks *hooks) {
    GAME_VAR_SET(Vars_C4, scene_dispatch_limit_previous, GAME_VAR_GET(Vars_C4, scene_dispatch_limit));
    GAME_VAR_SET(Vars_C4, scene_dispatch_limit, 0);
    GAME_VAR_SET(Vars_C4, scene_pose_entry, 4);
    GAME_VAR_SET(Vars_C4, scene_pose_entry, 3);
    GAME_VAR_SET(Vars_C4, context_state, 0);
    GAME_VAR_SET(Vars_C4, pause_a, 0);
    GAME_VAR_SET(Vars_C4, schedule_blocked, 1);
    if (hooks && hooks->select_scene) hooks->select_scene(hooks->context);
    else initialize_scene_from_mode(0);
    GAME_VAR_SET(Vars_C4, mode_select, 3);
    if (hooks && hooks->reset_root) hooks->reset_root(hooks->context);
    else reset_scene_context();
    if (hooks && hooks->reset_messages) hooks->reset_messages(hooks->context);
    else reset_message_sequence();
    GAME_VAR_SET(Vars_C4, context_gate, 0);
    GAME_VAR_SET(Vars_C4, post_input_aux, 1);
    GAME_VAR_SET(Vars_C4, span_origin, 0);
    GAME_VAR_SET(Vars_C4, span_origin_y, 0);
    if (hooks && hooks->finish) hooks->finish(hooks->context);
    else finish_scene_setup();
    GAME_VAR_SET(Vars_C4, update_mask, 0xFF);
    GAME_VAR_SET(Vars_C4, post_input_countdown, 1);
}

void finish_post_input_followup(const PostInputFollowupHooks *hooks) {
    if (GAME_VAR_GET_AS(s16, Vars_C4, post_input_countdown) >= 0) {
        if (hooks && hooks->clear_buffers) hooks->clear_buffers(hooks->context);
        else clear_render_buffers();
        return;
    }
    if (hooks && hooks->start_scene) hooks->start_scene(hooks->context);
    else initialize_scene_state(0);
    GAME_VAR_SET(Vars_C4, recorder_mode, 3);
    GAME_VAR_SET(Vars_C4, context_select, 0);
    GAME_VAR_SET(Vars_C4, post_input_countdown, 2);
    GAME_VAR_SET(Vars_C4, viewport_target, 0x0F);
    GAME_VAR_SET(Vars_C4, viewport_mode, 0);
    GAME_VAR_SET(Vars_C1, stage_callback, ROUTINE_POST_INPUT_MATCH);
}

void queue_post_input_context_command(void) {
    queue_menu_context_command(0,NULL);
}

void empty_stage(void) {}

void reset_list(void) {
    GAME_VAR_SET(Vars_C4, list_count, 0);
    GAME_VAR_SET(Vars_C4, list_write, LIST_BUFFER);
}

void start_view_mode_zero(uint8_t raw_key) {
    gaddr record = CONTROL_RECORDS + (gaddr)(int32_t)GAME_VAR_GET(Vars_C4, view_record);
    GAME_VAR_SET(Vars_C4, view_mode_auxiliary, 0);
    GAME_VAR_SET(Vars_C4, view_mode, 0);
    GAME_VAR_SET(Vars_C4, redraw_first, 3);
    set_zoom_maximum();
    GAME_VAR_SET(Vars_C4, target_mark_word, 0xFFFF);
    GAME_VAR_SET(Vars_C4, update_mask, 0xFF);
    GAME_VAR_SET(Vars_C4, view_mode_companion, 0);
    GAME_VAR_SET(Vars_C4, view_refresh_request, 0xFF);
    if ((GAME_GET(ControlRecord, record, f62) & 0xF0) != 0x30) {
        int16_t origin = GAME_VAR_GET(Vars_C1, view_span_offsets);
        GAME_VAR_SET(Vars_C4, span_origin, origin);
        GAME_VAR_SET(Vars_C4, span_origin_y, (int16_t)(origin << 4));
        request_cockpit_redraw();
        GAME_VAR_SET(Vars_C4, line_last_row, 0x90);
    }
    publish_command_event(raw_key,NULL);
}

void update_view_controls(void) {
    gaddr record;
    uint8_t type;
    uint16_t command;

    if (!GAME_VAR_GET(Vars_C4, context_select) && !GAME_VAR_GET(Vars_C4, view_refresh_request))
        start_view_mode_zero(0);
    record = CONTROL_RECORDS + (gaddr)((int32_t)GAME_VAR_GET_AS(s16, Vars_C4, target_record) << 9);
    type = GAME_GET(ControlRecord, record, f62) & 0xF0;
    command = GAME_VAR_GET(Vars_C4, command_word);
    if (command & 2) {
        GAME_VAR_SET(Vars_C4, command_word, command & (uint16_t)~2u);
        GAME_VAR_SET(Vars_C4, fire_state, 0xFE);
        if (GAME_VAR_GET(Vars_C4, context_select)) {
            GAME_VAR_SET(Vars_C4, context_select, 0);
            GAME_VAR_SET(Vars_C4, span_origin, 0);
            GAME_VAR_SET(Vars_C4, track_started, 0);
            GAME_VAR_SET(Vars_C4, menu_context_saved_select_01, 1);
        } else {
            GAME_VAR_SET(Vars_C4, context_select, GAME_VAR_GET(Vars_C4, context_publish_return_mode));
            GAME_VAR_SET(Vars_C4, span_origin, 0x32);
        }
        free_voice(3);
        if (type == 0x30) GAME_VAR_SET(Vars_C4, span_origin, 0x32);
        GAME_VAR_SET(Vars_C4, span_origin_y, (uint16_t)(GAME_VAR_GET(Vars_C4, span_origin) << 4));
        set_zoom_maximum();
        GAME_VAR_SET(Vars_C4, view_mode, 0);
        GAME_VAR_SET(Vars_C4, update_mask, 0xFF);
        queue_view_key((uint8_t)GAME_VAR_GET_AS(u16, Vars_C4, span_origin_y));
        if (type == 0x30 || GAME_VAR_GET(Vars_C4, context_select)) {
            GAME_VAR_SET(Vars_C4, line_last_row, GAME_VAR_GET(Vars_C4, pause_a) ? 0xB3 : 0xA7);
        }
    }
    if (type == 0x30 && GAME_VAR_GET(Vars_C4, span_origin) == 0) {
        GAME_VAR_SET(Vars_C4, span_origin, 0x32);
        GAME_VAR_SET(Vars_C4, span_origin_y, 0x320);
        set_zoom_maximum();
        GAME_VAR_SET(Vars_C4, view_mode, 0);
        GAME_VAR_SET(Vars_C4, update_mask, 0xFF);
        queue_view_key(0);
        GAME_VAR_SET(Vars_C4, line_last_row, 0xA7);
    }
    if (!GAME_VAR_GET(Vars_C4, context_select)) return;
    if (GAME_VAR_GET(Vars_C4, command_word) & 0x10) {
        GAME_VAR_SET(Vars_C4, command_word, GAME_VAR_GET(Vars_C4, command_word) & (uint16_t)~0x10u);
        GAME_VAR_SET(Vars_C4, target_enabled, GAME_VAR_GET(Vars_C4, target_enabled) ^ 1);
    }
    if (GAME_VAR_GET(Vars_C4, context_state) == 6 && GAME_VAR_GET_AS(s32, Vars_C4, selector_origin_middle) < 0x24000 &&
        GAME_VAR_GET(Vars_C4, line_last_row) != 0xA7) {
        GAME_VAR_SET(Vars_C4, line_last_row, 0xA7);
        request_cockpit_redraw();
    }
}

void set_event_bit_and_clear_command_word_bit(void) {
    /* $C08394: BSET.B #3 and ANDI.W #$FFF7. */
    GAME_VAR_SET(Vars_C4, event_flag_byte_byte, (uint8_t)(GAME_VAR_GET(Vars_C4, event_flag_byte_byte) | 8));
    GAME_VAR_SET(Vars_C4, command_word, (uint16_t)(GAME_VAR_GET(Vars_C4, command_word) & 0xFFF7u));
}

void reset_throttle_input_state(void) {
    /* $C1B602: the three CLR stores in their original order. */
    GAME_VAR_SET(Vars_C4, function_key_level, 0);
    GAME_VAR_SET(Vars_C4, control_accumulator_y, 0);
    GAME_VAR_SET(Vars_C4, control_accumulator_companion, 0);
}

uint8_t dispatch_space_command_effect(void) {
    uint8_t command = (uint8_t)(GAME_GET(ControlRecord, CONTROL_RECORDS, f7C) & 15);
    if (command) return command;
    if (GAME_VAR_GET(Vars_C4, mode_select) == 0x7D) {
        if (GAME_VAR_GET_AS(s8, Vars_C4, command_status_byte) < 0)
            GAME_VAR_SET(Vars_C4, secondary_request_flags_byte, (uint8_t)(GAME_VAR_GET(Vars_C4, secondary_request_flags_byte) | 8));
        return command;
    }
    GAME_VAR_SET(Vars_C4, event_flag_byte_byte, (uint8_t)(GAME_VAR_GET(Vars_C4, event_flag_byte_byte) | 4));
    command = (uint8_t)(GAME_VAR_GET(Vars_C4, space_command_mode) & 0xF0);
    if (command == 0x10) GAME_VAR_SET(Vars_C4, command_word, (uint16_t)(GAME_VAR_GET(Vars_C4, command_word) | 8));
    else if (command) GAME_VAR_SET(Vars_C4, space_command_latch, 1);
    return command;
}

void queue_postflight_failure_message(void) { queue_postflight_failure(NULL); }

void restart_postflight_scene(void) { restart_postflight_completion(NULL); }

void advance_postflight_reset(void) { advance_postflight_completion(NULL); }
