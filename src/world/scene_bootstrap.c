/* C08F26-C090C0, C0F920-C0F944, C0F992-C0FA02. */
#include <string.h>
#include "world/scene_bootstrap.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/game_vars.h"
#include "game/shapes.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"

static void require_hooks(const SceneBootstrapHooks *hooks) {
    if(!hooks || !hooks->consume) abort();
}
void initialize_scene_startup_defaults(void) {
    /* C0F4D8 calls C08EE4 before C0F812 builds the first scene. C08EE4 first stores $FFFC into the code at
     * $C50412 (the immediate of the loader's long-alignment mask; the image already holds it), and in particular
     * sets the selected aircraft at C45849: root placement consumes it, and leaving it at the loaded hunk's zero
     * chooses a different record kind. */
    native_game_image.allocation_mask_word = 0xfffc;
    native_game_image.table_clear_mode = 0;
    native_game_image.command_event_counter = 0;
    native_game_image.viewport_mode = 15; native_game_image.viewport_target = 15;
    native_game_image.context_gate = 1; native_game_image.command_return_state_01 = 1;
    native_game_image.postflight_failure_input = 0x11;
}
void load_saved_scene_level(void) {
    /* C08EB8 follows C08EE4: retain the saved word's low byte in both
     * selectors. Subsequent bootstrap restores the previous selector. */
    uint8_t level=(uint8_t)(native_game_image.player_log->grade);
    native_game_image.scene_dispatch_limit = level;
    native_game_image.scene_dispatch_limit_previous = level;
}
void prepare_scene_storage(const SceneBootstrapHooks *hooks) {
    unsigned slot,i;
    require_hooks(hooks);
    hooks->consume(hooks->context,BOOTSTRAP_CLEAR_STARTUP);
    hooks->consume(hooks->context,BOOTSTRAP_ENABLE_RECORDS);
    native_game_image.scene_dispatch_limit = native_game_image.scene_dispatch_limit_previous;
    native_game_image.menu_return_word = 0; native_game_image.classified_count_42 = 0; native_game_image.message_queue[0] = 0; native_game_image.message_queue[1] = 0;
    native_game_image.update_mask = 0xff; native_game_image.message_state_c = 0xff; native_game_image.context_state = 0xff;
    native_game_image.post_input_countdown = 5; native_game_image.message_timer = 0x1b8;

    hooks->consume(hooks->context,BOOTSTRAP_CLEAR_BUFFERS);
    /* Source clears 41 longs per 512-byte control slot, then every long
     * of sixteen 32-byte workspace records. Preserve the control padding. */
    for(slot=0;slot<16;++slot)
        memset(control_record_at((int32_t)(slot*512u)), 0, 41 * 4);
    for(slot=0;slot<16;++slot)
        for(i=0;i<32;++i) native_game_image.workspace_bytes[slot*32u + i] = 0;

    hooks->consume(hooks->context,BOOTSTRAP_PREPARE_PLAYER);
    native_game_image.gauge_shown_02 = 0x140; native_game_image.gauge_shown_04 = 0x140;
    native_game_image.scene_pose_entry = 0; native_game_image.menu_transition_flag = 1; native_game_image.history_record = 0x800;

    hooks->consume(hooks->context,BOOTSTRAP_START_POSITION);
    hooks->consume(hooks->context,BOOTSTRAP_SET_OBSERVER);
    native_game_image.context_map_middle_cache = 0x03000000u;
    native_game_image.origin_smoothed_delta = 0; native_game_image.origin_auxiliary_delta = 0; native_game_image.origin_auxiliary_delta_04 = 0;
    native_game_image.view_pan = 0x1c20; native_game_image.view_rotate = 0;
    native_game_image.line_last_row = 0xa7; native_game_image.span_origin = 0x32; native_game_image.span_origin_y = 0x320;
    native_game_image.readout_source_valid = 0xffffffffu; native_game_image.previous_seconds = 0xffffffffu;
    native_game_image.view_octant_01 = 0xff; native_game_image.visit_clock_01 = 15; native_game_image.readout_minimum = 0x7fff;
    native_game_image.reference_18 = 0x00800000u;
    native_game_image.matrix_row_scales = 0xa8; native_game_image.matrix_row_scales_02 = 0xfc; native_game_image.zoom_scale = 0x80;
    native_game_image.zoom_flags = 0x80;
    for(i=0;i<22;++i) native_game_image.depth_values[i] = (uint16_t)i;
    /* the readout line (16) and the message line (32) that follows it */
    for(i=0;i<16;++i) native_game_image.text_line[i] = 0x30;
    for(i=0;i<32;++i) native_game_image.message_line[i] = 0x30;
    for(i=0;i<28;++i) native_game_image.message_line[i] = 0x20;

    hooks->consume(hooks->context,BOOTSTRAP_PLACE_VIEW);
    hooks->consume(hooks->context,BOOTSTRAP_BUILD_GATES);
}
void bootstrap_scene(const SceneBootstrapHooks *hooks) {
    prepare_scene_storage(hooks);
    hooks->consume(hooks->context,BOOTSTRAP_UPDATE_RECORDS);
    hooks->consume(hooks->context,BOOTSTRAP_REFRESH_CONTEXT);
}
void reset_sequence_after_bootstrap(const SceneBootstrapHooks *hooks) {
    require_hooks(hooks);
    hooks->consume(hooks->context,BOOTSTRAP_RUN);
    native_game_image.context_request = 0; native_game_image.mode_select = 0; native_game_image.recorder_mode = 0;
    native_game_image.stage_callback = STAGE_C0FBE0;

}
void begin_sequence_after_bootstrap(const SceneBootstrapHooks *hooks) {
    uint8_t mode;
    enum StageRoutine callback;
    require_hooks(hooks);
    hooks->consume(hooks->context,BOOTSTRAP_FREE_VOICES);
    hooks->consume(hooks->context,BOOTSTRAP_RUN);
    if(native_game_image.mode_select==2) native_game_image.mode_select = 0x7d;
    mode=native_game_image.recorder_mode;

    if(mode==3) {
        native_game_image.post_input_event = 1; native_game_image.post_input_countdown = 2;
        native_game_image.viewport_target = 0; native_game_image.mode_select = 0x7f; callback=STAGE_FINISH_POST_INPUT_FOLLOWUP;
    } else {
        native_game_image.recorder_mode = 0;
        hooks->consume(hooks->context,BOOTSTRAP_LOAD_MENU_TABLE); callback=STAGE_C0FCB4;
    }
    native_game_image.stage_callback = callback;

}
