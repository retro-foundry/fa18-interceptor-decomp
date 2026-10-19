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
#include "game/game_image.h"

void initialize_scene_state(const SceneStartHooks *hooks) {
    native_game_image.page.c4.vars.scene_dispatch_limit_previous = native_game_image.page.c4.vars.scene_dispatch_limit;
    native_game_image.page.c4.vars.scene_dispatch_limit = 0;
    native_game_image.page.c4.vars.scene_pose_entry = 4;
    native_game_image.page.c4.vars.scene_pose_entry = 3;
    native_game_image.page.c4.vars.context_state = 0;
    native_game_image.page.c4.vars.pause_a = 0;
    native_game_image.page.c4.vars.schedule_blocked = 1;
    if (hooks && hooks->select_scene) hooks->select_scene(hooks->context);
    else initialize_scene_from_mode(0);
    native_game_image.page.c4.vars.mode_select = 3;
    if (hooks && hooks->reset_root) hooks->reset_root(hooks->context);
    else reset_scene_context();
    if (hooks && hooks->reset_messages) hooks->reset_messages(hooks->context);
    else reset_message_sequence();
    native_game_image.page.c4.vars.context_gate = 0;
    native_game_image.page.c4.vars.post_input_aux = 1;
    native_game_image.page.c4.vars.span_origin = 0;
    native_game_image.page.c4.vars.span_origin_y = 0;
    if (hooks && hooks->finish) hooks->finish(hooks->context);
    else finish_scene_setup();
    native_game_image.page.c4.vars.update_mask = 0xFF;
    native_game_image.page.c4.vars.post_input_countdown = 1;
}

void finish_post_input_followup(const PostInputFollowupHooks *hooks) {
    if (((int16_t)native_game_image.page.c4.vars.post_input_countdown) >= 0) {
        if (hooks && hooks->clear_buffers) hooks->clear_buffers(hooks->context);
        else clear_render_buffers();
        return;
    }
    if (hooks && hooks->start_scene) hooks->start_scene(hooks->context);
    else initialize_scene_state(0);
    native_game_image.page.c4.vars.recorder_mode = 3;
    native_game_image.page.c4.vars.context_select = 0;
    native_game_image.page.c4.vars.post_input_countdown = 2;
    native_game_image.page.c4.vars.viewport_target = 0x0F;
    native_game_image.page.c4.vars.viewport_mode = 0;
    native_game_image.page.c1.vars.stage_callback = ROUTINE_POST_INPUT_MATCH;
}

void queue_post_input_context_command(void) {
    queue_menu_context_command(0,NULL);
}

void empty_stage(void) {}

void reset_list(void) {
    native_game_image.page.c4.vars.list_count = 0;
    native_game_image.page.c4.vars.list_write = LIST_BUFFER;
}

void start_view_mode_zero(uint8_t raw_key) {
    ControlRecord *record = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)native_game_image.page.c4.vars.view_record);
    native_game_image.page.c4.vars.view_mode_auxiliary = 0;
    native_game_image.page.c4.vars.view_mode = 0;
    native_game_image.page.c4.vars.redraw_first = 3;
    set_zoom_maximum();
    native_game_image.page.c4.vars.u5936.target_mark_word = 0xFFFF;
    native_game_image.page.c4.vars.update_mask = 0xFF;
    native_game_image.page.c4.vars.view_mode_companion = 0;
    native_game_image.page.c4.vars.view_refresh_request = 0xFF;
    if ((record->f62 & 0xF0) != 0x30) {
        int16_t origin = native_game_image.page.c1.vars.view_span_offsets;
        native_game_image.page.c4.vars.span_origin = origin;
        native_game_image.page.c4.vars.span_origin_y = (int16_t)(origin << 4);
        request_cockpit_redraw();
        native_game_image.page.c4.vars.line_last_row = 0x90;
    }
    publish_command_event(raw_key,NULL);
}

void update_view_controls(void) {
    ControlRecord *record;
    uint8_t type;
    uint16_t command;

    if (!native_game_image.page.c4.vars.context_select && !native_game_image.page.c4.vars.view_refresh_request)
        start_view_mode_zero(0);
    record = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)((int32_t)((int16_t)native_game_image.page.c4.vars.target_record) << 9));
    type = record->f62 & 0xF0;
    command = native_game_image.page.c4.vars.command_word;
    if (command & 2) {
        native_game_image.page.c4.vars.command_word = command & (uint16_t)~2u;
        native_game_image.page.c4.vars.fire_state = 0xFE;
        if (native_game_image.page.c4.vars.context_select) {
            native_game_image.page.c4.vars.context_select = 0;
            native_game_image.page.c4.vars.span_origin = 0;
            native_game_image.page.c4.vars.track_started = 0;
            native_game_image.page.c4.vars.menu_context_saved_select_01 = 1;
        } else {
            native_game_image.page.c4.vars.context_select = native_game_image.page.c4.vars.context_publish_return_mode;
            native_game_image.page.c4.vars.span_origin = 0x32;
        }
        free_voice(3);
        if (type == 0x30) native_game_image.page.c4.vars.span_origin = 0x32;
        native_game_image.page.c4.vars.span_origin_y = (uint16_t)(native_game_image.page.c4.vars.span_origin << 4);
        set_zoom_maximum();
        native_game_image.page.c4.vars.view_mode = 0;
        native_game_image.page.c4.vars.update_mask = 0xFF;
        queue_view_key((uint8_t)((uint16_t)native_game_image.page.c4.vars.span_origin_y));
        if (type == 0x30 || native_game_image.page.c4.vars.context_select) {
            native_game_image.page.c4.vars.line_last_row = native_game_image.page.c4.vars.pause_a ? 0xB3 : 0xA7;
        }
    }
    if (type == 0x30 && native_game_image.page.c4.vars.span_origin == 0) {
        native_game_image.page.c4.vars.span_origin = 0x32;
        native_game_image.page.c4.vars.span_origin_y = 0x320;
        set_zoom_maximum();
        native_game_image.page.c4.vars.view_mode = 0;
        native_game_image.page.c4.vars.update_mask = 0xFF;
        queue_view_key(0);
        native_game_image.page.c4.vars.line_last_row = 0xA7;
    }
    if (!native_game_image.page.c4.vars.context_select) return;
    if (native_game_image.page.c4.vars.command_word & 0x10) {
        native_game_image.page.c4.vars.command_word = native_game_image.page.c4.vars.command_word & (uint16_t)~0x10u;
        native_game_image.page.c4.vars.target_enabled = native_game_image.page.c4.vars.target_enabled ^ 1;
    }
    if (native_game_image.page.c4.vars.context_state == 6 && ((int32_t)native_game_image.page.c4.vars.selector_origin_middle) < 0x24000 &&
        native_game_image.page.c4.vars.line_last_row != 0xA7) {
        native_game_image.page.c4.vars.line_last_row = 0xA7;
        request_cockpit_redraw();
    }
}

void set_event_bit_and_clear_command_word_bit(void) {
    /* $C08394: BSET.B #3 and ANDI.W #$FFF7. */
    native_game_image.page.c4.vars.u599A.event_flag_byte_byte = (uint8_t)(native_game_image.page.c4.vars.u599A.event_flag_byte_byte | 8);
    native_game_image.page.c4.vars.command_word = (uint16_t)(native_game_image.page.c4.vars.command_word & 0xFFF7u);
}

void reset_throttle_input_state(void) {
    /* $C1B602: the three CLR stores in their original order. */
    native_game_image.page.c4.vars.function_key_level = 0;
    native_game_image.page.c4.vars.control_accumulator_y = 0;
    native_game_image.page.c4.vars.control_accumulator_companion = 0;
}

uint8_t dispatch_space_command_effect(void) {
    uint8_t command = (uint8_t)(CONTROL_RECORD(CONTROL_RECORDS)->f7C & 15);
    if (command) return command;
    if (native_game_image.page.c4.vars.mode_select == 0x7D) {
        if (((int8_t)native_game_image.page.c4.vars.command_status_byte) < 0)
            native_game_image.page.c4.vars.u6986.secondary_request_flags_byte = (uint8_t)(native_game_image.page.c4.vars.u6986.secondary_request_flags_byte | 8);
        return command;
    }
    native_game_image.page.c4.vars.u599A.event_flag_byte_byte = (uint8_t)(native_game_image.page.c4.vars.u599A.event_flag_byte_byte | 4);
    command = (uint8_t)(native_game_image.page.c4.vars.space_command_mode & 0xF0);
    if (command == 0x10) native_game_image.page.c4.vars.command_word = (uint16_t)(native_game_image.page.c4.vars.command_word | 8);
    else if (command) native_game_image.page.c4.vars.space_command_latch = 1;
    return command;
}

void queue_postflight_failure_message(void) { queue_postflight_failure(NULL); }

void restart_postflight_scene(void) { restart_postflight_completion(NULL); }

void advance_postflight_reset(void) { advance_postflight_completion(NULL); }
