/* C08F26-C090C0, C0F920-C0F944, C0F992-C0FA02. */
#include "world/scene_bootstrap.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/game_vars.h"
#include "game/shapes.h"
#include <stdlib.h>

static void observe(const SceneBootstrapHooks *hooks,enum SceneBootstrapPhase phase,uint32_t value) {
    SceneBootstrapEvent event={phase,value};
    if(hooks->observe) hooks->observe(hooks->context,&event);
}
static void require_hooks(const SceneBootstrapHooks *hooks) {
    if(!hooks || !hooks->consume) abort();
}
void initialize_scene_startup_defaults(void) {
    /* C0F4D8 calls C08EE4 before C0F812 builds the first scene. In
     * particular, root placement consumes the selected aircraft at C45849;
     * leaving it at the loaded hunk's zero chooses a different record kind. */
    GAME_VAR_SET(Vars_C5, var_C50412, 0xfffc);
    GAME_VAR_SET(Vars_C4, table_clear_mode, 0);
    GAME_VAR_SET(Vars_C4, command_event_counter, 0);
    GAME_VAR_SET(Vars_C4, viewport_mode, 15); GAME_VAR_SET(Vars_C4, viewport_target, 15);
    GAME_VAR_SET(Vars_C4, context_gate, 1); GAME_VAR_SET(Vars_C4, command_return_state_01, 1);
    GAME_VAR_SET(Vars_C4, postflight_failure_input, 0x11);
}
void load_saved_scene_level(void) {
    /* C08EB8 follows C08EE4: retain the saved word's low byte in both
     * selectors. Subsequent bootstrap restores the previous selector. */
    uint8_t level=(uint8_t)GAME_GET(Shape_w2, GAME_VAR_GET(Vars_C1, mode_table), w2);
    GAME_VAR_SET(Vars_C4, scene_dispatch_limit, level);
    GAME_VAR_SET(Vars_C4, scene_dispatch_limit_previous, level);
}
void prepare_scene_storage(const SceneBootstrapHooks *hooks) {
    unsigned slot,i;
    require_hooks(hooks);
    hooks->consume(hooks->context,BOOTSTRAP_CLEAR_STARTUP);
    hooks->consume(hooks->context,BOOTSTRAP_ENABLE_RECORDS);
    GAME_VAR_SET(Vars_C4, scene_dispatch_limit, GAME_VAR_GET(Vars_C4, scene_dispatch_limit_previous));
    GAME_VAR_SET(Vars_C4, menu_return_word, 0); GAME_VAR_SET(Vars_C4, classified_count_42, 0); GAME_VAR_SET(Vars_C4, message_queue, 0);
    GAME_VAR_SET(Vars_C4, update_mask, 0xff); GAME_VAR_SET(Vars_C4, message_state_c, 0xff); GAME_VAR_SET(Vars_C4, context_state, 0xff);
    GAME_VAR_SET(Vars_C4, post_input_countdown, 5); GAME_VAR_SET(Vars_C4, message_timer, 0x1b8);
    observe(hooks,BOOTSTRAP_BUFFERS,0);
    hooks->consume(hooks->context,BOOTSTRAP_CLEAR_BUFFERS);
    /* Source clears 41 longs per 512-byte control slot, then every long
     * of sixteen 32-byte workspace records. Preserve the control padding. */
    for(slot=0;slot<16;++slot)
        for(i=0;i<41;++i) GAME_SET_OFF(u32, ControlRecord, CONTROL_RECORDS, f00l, slot*512u + i*4u, 0);
    for(slot=0;slot<16;++slot)
        for(i=0;i<8;++i) GAME_VAR_SET_OFF(u32, Vars_C4, workspace_records, slot*32u + i*4u, 0);
    observe(hooks,BOOTSTRAP_RECORDS_CLEARED,0);
    hooks->consume(hooks->context,BOOTSTRAP_PREPARE_PLAYER);
    GAME_VAR_SET(Vars_C4, gauge_shown_02, 0x140); GAME_VAR_SET(Vars_C4, gauge_shown_04, 0x140);
    GAME_VAR_SET(Vars_C4, scene_pose_entry, 0); GAME_VAR_SET(Vars_C4, menu_transition_flag, 1); GAME_VAR_SET(Vars_C4, history_record, 0x800);
    observe(hooks,BOOTSTRAP_POSITION,0);
    hooks->consume(hooks->context,BOOTSTRAP_START_POSITION);
    hooks->consume(hooks->context,BOOTSTRAP_SET_OBSERVER);
    GAME_VAR_SET(Vars_C4, context_map_middle_cache, 0x03000000u);
    GAME_VAR_SET(Vars_C4, origin_smoothed_delta, 0); GAME_VAR_SET(Vars_C4, origin_auxiliary_delta, 0); GAME_VAR_SET(Vars_C4, origin_auxiliary_delta_04, 0);
    GAME_VAR_SET(Vars_C4, view_pan, 0x1c20); GAME_VAR_SET(Vars_C4, view_rotate, 0);
    GAME_VAR_SET(Vars_C4, line_last_row, 0xa7); GAME_VAR_SET(Vars_C4, span_origin, 0x32); GAME_VAR_SET(Vars_C4, span_origin_y, 0x320);
    GAME_VAR_SET(Vars_C4, readout_source_valid, 0xffffffffu); GAME_VAR_SET(Vars_C4, previous_seconds, 0xffffffffu);
    GAME_VAR_SET(Vars_C4, view_octant_01, 0xff); GAME_VAR_SET(Vars_C4, visit_clock_01, 15); GAME_VAR_SET(Vars_C4, readout_minimum, 0x7fff);
    GAME_VAR_SET(Vars_C4, reference_18, 0x00800000u);
    GAME_VAR_SET(Vars_C4, matrix_row_scales, 0xa8); GAME_VAR_SET(Vars_C4, matrix_row_scales_02, 0xfc); GAME_VAR_SET(Vars_C4, zoom_scale, 0x80);
    GAME_VAR_SET(Vars_C4, zoom_flags, 0x80);
    for(i=0;i<22;++i) GAME_VAR_SET_OFF(u16, Vars_C4, depth_values, i*2u, (uint16_t)i);
    for(i=0;i<48;++i) GAME_VAR_SET_OFF(u8, Vars_C4, text_line, i, 0x30);
    for(i=0;i<28;++i) GAME_VAR_SET_OFF(u8, Vars_C4, message_line, i, 0x20);
    observe(hooks,BOOTSTRAP_INITIALIZED,0);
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
    GAME_VAR_SET(Vars_C4, context_request, 0); GAME_VAR_SET(Vars_C4, mode_select, 0); GAME_VAR_SET(Vars_C4, recorder_mode, 0);
    GAME_VAR_SET(Vars_C1, stage_callback, 0xc0fbe0u);
    observe(hooks,BOOTSTRAP_RESET_CALLBACK,0xc0fbe0u);
}
void begin_sequence_after_bootstrap(const SceneBootstrapHooks *hooks) {
    uint8_t mode;
    gaddr callback;
    require_hooks(hooks);
    hooks->consume(hooks->context,BOOTSTRAP_FREE_VOICES);
    hooks->consume(hooks->context,BOOTSTRAP_RUN);
    if(GAME_VAR_GET(Vars_C4, mode_select)==2) GAME_VAR_SET(Vars_C4, mode_select, 0x7d);
    mode=GAME_VAR_GET(Vars_C4, recorder_mode);
    observe(hooks,BOOTSTRAP_FOLLOWUP_MODE,mode);
    if(mode==3) {
        GAME_VAR_SET(Vars_C4, post_input_event, 1); GAME_VAR_SET(Vars_C4, post_input_countdown, 2);
        GAME_VAR_SET(Vars_C4, viewport_target, 0); GAME_VAR_SET(Vars_C4, mode_select, 0x7f); callback=0xc0fa04u;
    } else {
        GAME_VAR_SET(Vars_C4, recorder_mode, 0);
        hooks->consume(hooks->context,BOOTSTRAP_LOAD_MENU_TABLE); callback=0xc0fcb4u;
    }
    GAME_VAR_SET(Vars_C1, stage_callback, callback);
    observe(hooks,BOOTSTRAP_FOLLOWUP_CALLBACK,callback);
}
