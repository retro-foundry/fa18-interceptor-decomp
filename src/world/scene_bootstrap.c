/* C08F26-C090C0, C0F920-C0F944, C0F992-C0FA02. */
#include "world/scene_bootstrap.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/game_vars.h"
#include "game/shapes.h"
#include <stdlib.h>
#include "game/game_image.h"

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
    native_game_image.page.c5.vars.var_C50412 = 0xfffc;
    native_game_image.page.c4.vars.table_clear_mode = 0;
    native_game_image.page.c4.vars.command_event_counter = 0;
    native_game_image.page.c4.vars.viewport_mode = 15; native_game_image.page.c4.vars.viewport_target = 15;
    native_game_image.page.c4.vars.context_gate = 1; native_game_image.page.c4.vars.command_return_state_01 = 1;
    native_game_image.page.c4.vars.postflight_failure_input = 0x11;
}
void load_saved_scene_level(void) {
    /* C08EB8 follows C08EE4: retain the saved word's low byte in both
     * selectors. Subsequent bootstrap restores the previous selector. */
    uint8_t level=(uint8_t)GAME_REF(Shape_w2, native_game_image.page.c1.vars.mode_table)->w2;
    native_game_image.page.c4.vars.scene_dispatch_limit = level;
    native_game_image.page.c4.vars.scene_dispatch_limit_previous = level;
}
void prepare_scene_storage(const SceneBootstrapHooks *hooks) {
    unsigned slot,i;
    require_hooks(hooks);
    hooks->consume(hooks->context,BOOTSTRAP_CLEAR_STARTUP);
    hooks->consume(hooks->context,BOOTSTRAP_ENABLE_RECORDS);
    native_game_image.page.c4.vars.scene_dispatch_limit = native_game_image.page.c4.vars.scene_dispatch_limit_previous;
    native_game_image.page.c4.vars.menu_return_word = 0; native_game_image.page.c4.vars.classified_count_42 = 0; native_game_image.page.c4.vars.u574A.message_queue = 0;
    native_game_image.page.c4.vars.update_mask = 0xff; native_game_image.page.c4.vars.message_state_c = 0xff; native_game_image.page.c4.vars.context_state = 0xff;
    native_game_image.page.c4.vars.post_input_countdown = 5; native_game_image.page.c4.vars.message_timer = 0x1b8;
    observe(hooks,BOOTSTRAP_BUFFERS,0);
    hooks->consume(hooks->context,BOOTSTRAP_CLEAR_BUFFERS);
    /* Source clears 41 longs per 512-byte control slot, then every long
     * of sixteen 32-byte workspace records. Preserve the control padding. */
    for(slot=0;slot<16;++slot)
        for(i=0;i<41;++i) wr_u32(GAME_ADDR(ControlRecord, CONTROL_RECORDS, u00.f00l) + slot*512u + i*4u, 0);
    for(slot=0;slot<16;++slot)
        for(i=0;i<8;++i) wr_u32(GAME_ADDR(Vars_C4, Vars_C4_base, u8184.workspace_records) + slot*32u + i*4u, 0);
    observe(hooks,BOOTSTRAP_RECORDS_CLEARED,0);
    hooks->consume(hooks->context,BOOTSTRAP_PREPARE_PLAYER);
    native_game_image.page.c4.vars.gauge_shown_02 = 0x140; native_game_image.page.c4.vars.gauge_shown_04 = 0x140;
    native_game_image.page.c4.vars.scene_pose_entry = 0; native_game_image.page.c4.vars.menu_transition_flag = 1; native_game_image.page.c4.vars.history_record = 0x800;
    observe(hooks,BOOTSTRAP_POSITION,0);
    hooks->consume(hooks->context,BOOTSTRAP_START_POSITION);
    hooks->consume(hooks->context,BOOTSTRAP_SET_OBSERVER);
    native_game_image.page.c4.vars.context_map_middle_cache = 0x03000000u;
    native_game_image.page.c4.vars.origin_smoothed_delta = 0; native_game_image.page.c4.vars.origin_auxiliary_delta = 0; native_game_image.page.c4.vars.origin_auxiliary_delta_04 = 0;
    native_game_image.page.c4.vars.view_pan = 0x1c20; native_game_image.page.c4.vars.view_rotate = 0;
    native_game_image.page.c4.vars.line_last_row = 0xa7; native_game_image.page.c4.vars.span_origin = 0x32; native_game_image.page.c4.vars.span_origin_y = 0x320;
    native_game_image.page.c4.vars.readout_source_valid = 0xffffffffu; native_game_image.page.c4.vars.previous_seconds = 0xffffffffu;
    native_game_image.page.c4.vars.view_octant_01 = 0xff; native_game_image.page.c4.vars.visit_clock_01 = 15; native_game_image.page.c4.vars.readout_minimum = 0x7fff;
    native_game_image.page.c4.vars.reference_18 = 0x00800000u;
    native_game_image.page.c4.vars.matrix_row_scales = 0xa8; native_game_image.page.c4.vars.matrix_row_scales_02 = 0xfc; native_game_image.page.c4.vars.zoom_scale = 0x80;
    native_game_image.page.c4.vars.zoom_flags = 0x80;
    for(i=0;i<22;++i) wr_u16(GAME_ADDR(Vars_C4, Vars_C4_base, depth_values) + i*2u, (uint16_t)i);
    for(i=0;i<48;++i) wr_u8(GAME_ADDR(Vars_C4, Vars_C4_base, text_line) + i, 0x30);
    for(i=0;i<28;++i) wr_u8(GAME_ADDR(Vars_C4, Vars_C4_base, message_line) + i, 0x20);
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
    native_game_image.page.c4.vars.context_request = 0; native_game_image.page.c4.vars.mode_select = 0; native_game_image.page.c4.vars.recorder_mode = 0;
    native_game_image.page.c1.vars.stage_callback = 0xc0fbe0u;
    observe(hooks,BOOTSTRAP_RESET_CALLBACK,0xc0fbe0u);
}
void begin_sequence_after_bootstrap(const SceneBootstrapHooks *hooks) {
    uint8_t mode;
    gaddr callback;
    require_hooks(hooks);
    hooks->consume(hooks->context,BOOTSTRAP_FREE_VOICES);
    hooks->consume(hooks->context,BOOTSTRAP_RUN);
    if(native_game_image.page.c4.vars.mode_select==2) native_game_image.page.c4.vars.mode_select = 0x7d;
    mode=native_game_image.page.c4.vars.recorder_mode;
    observe(hooks,BOOTSTRAP_FOLLOWUP_MODE,mode);
    if(mode==3) {
        native_game_image.page.c4.vars.post_input_event = 1; native_game_image.page.c4.vars.post_input_countdown = 2;
        native_game_image.page.c4.vars.viewport_target = 0; native_game_image.page.c4.vars.mode_select = 0x7f; callback=0xc0fa04u;
    } else {
        native_game_image.page.c4.vars.recorder_mode = 0;
        hooks->consume(hooks->context,BOOTSTRAP_LOAD_MENU_TABLE); callback=0xc0fcb4u;
    }
    native_game_image.page.c1.vars.stage_callback = callback;
    observe(hooks,BOOTSTRAP_FOLLOWUP_CALLBACK,callback);
}
