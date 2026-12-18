/* Connected source stage C0FECE and its scene constructors. */
#include "flight/flight.h"
#include "render/presentation.h"
#include "flight/demo_corrections.h"
#include "render/widescreen.h"
#include "render/chunky.h"
#include "flight/records.h"
#include "game/setup.h"
#include "world/scene.h"
#include "render/model.h"
#include "cockpit/hud.h"
#include "game/clock.h"
#include "input/input.h"
#include "cockpit/frame_tail.h"
#include "cockpit/frame_labels.h"
#include "cockpit/frame_markers.h"
#include "game/main_loop_timers.h"
#include "render/render_buffers.h"
#include "cockpit/cockpit.h"
#include "input/control_actions.h"
#include "game/globals.h"
#include "menu/menu_transition.h"
#include "world/scene_dispatch.h"
#include "world/scene_setup.h"
#include "menu/menu_cold.h"
#include "game/context_refresh.h"
#include "game/update_stage.h"
#include "world/template_placements.h"
#include "world/placement_order.h"
#include "math/fixed_math.h"
#include "game/stages.h"
#include "audio/sound.h"
#include "game/messages.h"
#include "game/notify.h"
#include "game/post_input_tick.h"
#include "game/post_input.h"
#include "world/scene_bootstrap.h"
#include "world/template_gates.h"
#include "game/selector_origin.h"
#include "flight/control_records.h"
#include "render/view.h"
#include "input/input_device_callbacks.h"
#include "menu/menu_return.h"
#include "menu/menu_followup.h"
#include "menu/menu_outcome.h"
#include "menu/menu_setup.h"
#include "menu/postflight_completion.h"
#include "menu/postflight_messages.h"
#include "platform/runtime_memory.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"

static void refresh_child(void *context,enum ContextRefreshChild child);
typedef struct {
    int all,complete_placements;
    DisplaySortResult sort;
    uint16_t template_translation_word;
    int has_template_translation;
    int retain_template_save;
} ContextSort;
static void refresh_native_context_sort(int sort_all,const uint32_t *projection_factor,int complete_placements) {
    ContextSort context={.all=sort_all,.complete_placements=complete_placements};
    /* C1C5F0/C1C5F4 leave the viewed record's masked Z in the ordinary
     * projection caller. Template rebuilding can replace it below. */
    if(projection_factor) {
        context.sort.planar_factor=*projection_factor;
        context.sort.has_factor=1;
        /* C1C5D8 publishes the ordinary caller's D5 as projection-origin Z.
         * Independent views preserve C2E5EE's signed last-row product's
         * upper word through C2E346's word-only cosine operations and
         * C1C2C8's save/restore. Two-angle coefficients and the source zoom
         * limit ($80) bound it to a signed word, retained at matrix +16. */
        context.template_translation_word=native_game_image.context_select
            ? (uint16_t)((int32_t)native_game_image.view_angle_matrix.m[2][2]>>16)
            : (uint16_t)(native_game_image.projection_origin.l[2]>>16);
        context.has_template_translation=1;
        context.retain_template_save=1;
    } else if(!native_game_image.context_select) {
        ControlRecord *const record = control_record_at((int32_t)native_game_image.view_record);
        context.sort.planar_factor=record->position[2]&0x3fffffu;
        context.sort.has_factor=1;
    }
    /* C2DACC's matrix output survives the context projection's save/restore
     * at C1C2C8/C1C406. Templates and uncached distance calls may replace it.
     * Actual C0F812 startup and the reached menu callers replace their
     * incoming factor through templates or uncached distance calls. Keep
     * an absent incoming factor distinct from a produced zero; observed
     * original-only factor probes cover those callers. */
    const ContextRefreshHooks hooks={refresh_child,&context};
    refresh_context_packet(&hooks);
}
static void refresh_native_context(const uint32_t *projection_factor) {
    /* In C0EFD4's frame, C1C870 clears -$2C and a request batch sets it
     * at C1C98A. Capture that choice before the children consume requests. */
    refresh_native_context_sort(native_game_image.update_mask!=0,projection_factor,0);
}
static void refresh_presented_context(const uint32_t *projection_factor,int complete_placements) {
    /* C1C63E's grid origin/selectors and C1C860's placement sorting belong
     * to the image pose. A captured endpoint can be across a cell boundary
     * from the interpolated records. Republish its source keys and rebuild
     * all three packs ($0B, the source geometry request), then sort every
     * list for this camera. Cached distance/visibility belongs to the source
     * endpoint too, so even unchanged cell keys need fresh image geometry. */
    publish_resolved_view_keys();
    native_game_image.update_mask = (uint8_t)(native_game_image.update_mask|0x0b);
    refresh_native_context_sort(1,projection_factor,complete_placements);
}
static void storage_child(void *context,enum SceneBootstrapChild child) {
    int32_t *position=context;
    switch(child) {
    case BOOTSTRAP_CLEAR_STARTUP: clear_scene_startup_state(); break;
    case BOOTSTRAP_ENABLE_RECORDS: enable_scene_record_updates(); break;
    case BOOTSTRAP_CLEAR_BUFFERS: clear_render_buffers(); break; /* C2FD22 work banks */
    case BOOTSTRAP_PREPARE_PLAYER: prepare_player_record(); break;
    case BOOTSTRAP_START_POSITION: start_position(position); break;
    case BOOTSTRAP_SET_OBSERVER: set_observer_position(position[0],position[1],position[2]); break;
    case BOOTSTRAP_PLACE_VIEW: reset_scene_recorder(); break;
    case BOOTSTRAP_BUILD_GATES: build_template_bit_gates(); break;
    case BOOTSTRAP_UPDATE_RECORDS: native_records_update(); break;
    case BOOTSTRAP_REFRESH_CONTEXT: refresh_native_context(NULL); break;
    case BOOTSTRAP_RUN: {
        const SceneBootstrapHooks hooks={storage_child,position};
        bootstrap_scene(&hooks);break;
    }
    case BOOTSTRAP_FREE_VOICES: free_all_voices();break;
    case BOOTSTRAP_LOAD_MENU_TABLE: load_long_table(((uint8_t *)&native_game_image.screen_palette));break;
    default: fprintf(stderr,"native storage child unavailable: %u\n",(unsigned)child); abort();
    }
}
void native_flight_initialize(NativeFrontend *game) {
    /* C11B0E clears sixteen longs through this pointer. Ordinary host
     * allocation; contents are produced by game owners, never a capture. */
    native_game_image.long_table = native_storage_buffers + 0x3000;
    int32_t position[3]={0};
    const SceneBootstrapHooks hooks={storage_child,position};
    initialize_scene_startup_defaults(); /* C0F550 -> C08EE4 */
    load_saved_scene_level(); /* C0F556 -> C08EB8 */
    if(game->observe_frame) game->observe_frame(game,NATIVE_STARTUP_SCENE_BEGIN,0,game->frame_context);
    bootstrap_scene(&hooks);
    if(game->observe_frame) game->observe_frame(game,NATIVE_STARTUP_SCENE_END,0,game->frame_context);
    game->record_updates=1;
}
/* C1DCF6/C1DCFE replace D5 with the actual signed cell translation.
 * It survives the rest of this template call and enters the next. */
static void template_cell(void *context,int32_t translation) {
    ContextSort *sort=context;
    sort->template_translation_word=(uint16_t)((uint32_t)translation>>16);
    sort->has_template_translation=1;
}
static void template_expand(void *context) {
    ContextSort *sort=context;
    if(sort->retain_template_save && sort->has_template_translation) {
        /* C1D3F4 saves D2-D5/A0-A5 before each band expansion. Saved D5's
         * upper word overlaps C1EE14's later retained model result. The
         * child restores D5, so publish the incoming translation, not its
         * internal bitset/count. This alias belongs to C0EFD4's ordinary
         * projection caller. Startup/menu frames put the save elsewhere;
         * their existing sort-output publication remains the owner. */
        native_model_retain_result(sort->template_translation_word);
    }
}
static void template_factor(void *context,int32_t planar) {
    ContextSort *sort=context;
    sort->sort.planar_factor=(uint32_t)planar;
    sort->sort.has_factor=1;
}
static void refresh_child(void *context,enum ContextRefreshChild child) {
    ContextSort *sort=context;
    switch(child) {
    case CONTEXT_REFRESH_TEMPLATES: {
        const TemplatePlacementHooks hooks={.cell=template_cell,.expand=template_expand,.factor=template_factor,.context=sort};
        refresh_template_placements_hooked(&hooks);break;
    }
    case CONTEXT_REFRESH_SORT:
        if(sort->complete_placements) retain_complete_placement_packs();
        sort_display_list_retained(sort->all,&sort->sort);
        if(sort->sort.has_output) native_model_retain_result(sort->sort.retained_word);
        break;
    case CONTEXT_REFRESH_CACHE: order_placement_cache(); break;
    case CONTEXT_REFRESH_CONDITION_A: update_condition_a(); break;
    case CONTEXT_REFRESH_CONDITION_B: update_condition_b(); break;
    default: fprintf(stderr,"native context child unavailable: %u\n",(unsigned)child); abort();
    }
}
static MenuTransitionResult transition_child(void *context,enum MenuTransitionCall child,uint32_t value,
                                             uint8_t *text,unsigned offset,unsigned width) {
    const MenuColdHooks cold={0};
    (void)text;(void)offset;(void)width;
    switch(child) {
    case MENU_STOP_ZERO: free_voice(0); break;
    case MENU_STOP_ONE: free_voice(1); break;
    case MENU_SOUND_PAIR: start_menu_alert_pair(value,&(MenuTransitionHooks){.consume=transition_child,.context=context}); break;
    case MENU_PAIR_FIRST: play_sound(35,0,40); break;
    case MENU_PAIR_SECOND: play_sound(36,1,40); break;
    case MENU_NOISE: play_noise((int32_t)value); break;
    case MENU_SCRIPTED_NOISE: play_engine(0x300,(int32_t)value); break;
    case MENU_DELAY_RESET: case MENU_MODE_NINE_RESET: reset_message_sequence(); break;
    case MENU_DELAY_ROOT: case MENU_MODE_NINE_ROOT: initialize_scene_from_mode(NULL); break;
    case MENU_DELAY_VIEWPORT: clear_long_table(); break;
    case MENU_MODE_ONE_ROOT: set_menu_position_preset(&cold,0); break;
    case MENU_MODE_TWO_ROOT: load_origin_candidate_preset(&(SelectorOriginHooks){0},((SelectorOriginTriple *)ORIGIN_ALTERNATE_PRESET)); break;
    case MENU_MODE_RESTORE: native_flight_reset_aircraft(context); break;
    case MENU_MODE_RESTORE_STATE: load_origin_candidate_preset(&(SelectorOriginHooks){0},(const SelectorOriginTriple *)&native_game_image.control[0].position[0]); break;
    case MENU_MODE_RESTORE_POSITION: set_menu_position_preset(&cold,1); break;
    case MENU_MODE_RESTORE_ROOT: initialize_scene_from_mode(NULL); break;
    case MENU_MODE_NINE_POSITION: reset_scene_context(); break; /* C0924A */
    case MENU_MODE_NINE_VIEW: finish_scene_setup(); break; /* C082B0 */
    case MENU_REFRESH:
        /* C0FECE's two-byte local frame places the sort's -$2C test in
         * its saved A4, byte 2. The reached mode-two and normal mission paths
         * leave A4 at $C29872 / $C296EE / $C296E4 / $C2968A / $C29662 / $C296DA / $C29702;
         * Demonstration's C0FECE path leaves it at $C47584. These saved
         * caller bytes are nonzero at C1E48C, including the demo's $75,
         * so C1E48C sorts all lists even without requests.
         * The ordinary C0EFD4 frame keeps its request-derived local. */
        if(native_game_image.mode_select==2 || native_game_image.mode_select==4 || native_game_image.mode_select==5 ||
           native_game_image.mode_select==6 || native_game_image.mode_select==7 || native_game_image.mode_select==8 || native_game_image.mode_select==127 ||
           (native_game_image.mode_select==3 && !native_game_image.recorder_mode)) refresh_native_context_sort(1,NULL,0);
        else refresh_native_context(NULL);
        break;
    default: fprintf(stderr,"native flight transition child unavailable: %u\n",(unsigned)child); abort();
    }
    return (MenuTransitionResult){0,NULL};
}
static void outcome_child(void *context,enum MenuOutcomeChild child,uint32_t value) {
    (void)context;
    switch(child) {
    case MO_COUNTDOWN_RESET: case MO_OUTCOME_RESET: case MO_MESSAGE_RESET:
    case MO_DELAYED_RESET: reset_message_sequence(); break;
    case MO_DELAYED_MESSAGE_DISABLED: queue_indexed_menu_message(value,1,0,NULL); break;
    case MO_DELAYED_MESSAGE_ENABLED: queue_indexed_menu_message(value,1,1,NULL); break;
    case MO_OUTCOME_MESSAGE: queue_indexed_menu_message(value,1,3,NULL); break;
    case MO_PAUSE_SCENE: native_records_select_origin(); break; /* C29368 */
    default: fprintf(stderr,"native outcome child unavailable: %u\n",(unsigned)child); abort();
    }
}
static void cockpit_child(void *context,enum MenuColdChild child) {
    NativeFrontend *game=context;
    if(child==MENU_COLD_POSITION) reset_scene_recorder();
    else if(child==MENU_COLD_UPDATE) { native_control_records_update(); ++game->record_updates; }
    else { fprintf(stderr,"native cockpit child unavailable: %u\n",(unsigned)child); abort(); }
}
void native_flight_reset_aircraft(NativeFrontend *game) {
    const MenuColdHooks hooks={cockpit_child,game};
    refresh_menu_cockpit(&hooks);
}
static uint32_t followup_child(void *context,enum MenuFollowupChild child,uint32_t value,uint8_t *address) {
    (void)context; (void)value; (void)address;
    if(child==MF_RESET) { reset_message_sequence(); return 0; }
    fprintf(stderr,"native menu-followup child unavailable: %u\n",(unsigned)child); abort();
}
static void return_child(void *context,enum MenuReturnChild child) {
    if(child==MR_CHOOSE_RESET || child==MR_LEAVE_RESET || child==MR_SELECT_RESET ||
       child==MR_MESSAGE_RESET || child==MR_CANCEL_RESET) reset_message_sequence();
    else if(child==MR_CANCEL_REFRESH) native_flight_reset_aircraft(context);
    else if(child==MR_MESSAGE_CANCEL || child==MR_CONTEXT_CANCEL ||
            child==MR_SMOOTH_CANCEL || child==MR_END_CANCEL) {
        native_flight_cancel_context(context);
    }
    else if(child==MR_SELECT_KEY) {
        const MenuReturnHooks hooks={return_child,context};
        leave_menu_return_on_key(&hooks);
    }
    else { fprintf(stderr,"native menu-return child unavailable: %u\n",(unsigned)child);abort(); }
}
void native_flight_cancel_context(NativeFrontend *game) {
    const MenuReturnHooks hooks={return_child,game};
    cancel_menu_return(&hooks);
}
static int32_t result_message_child(void *context,enum PostflightMessageChild child) {
    NativeFrontend *game=context;
    switch(child) {
    case PM_RESET_SEQUENCE: reset_message_sequence();return 0;
    case PM_INDEXED_MESSAGE:
        queue_indexed_menu_message((uint32_t)(int32_t)(int8_t)native_game_image.mode_select,0,4,NULL);return 0;
    case PM_REFRESH_OUTCOME: refresh_postflight_grade();return 0;
    case PM_RECORD_OUTCOME: {
        const PostflightMessageHooks hooks={result_message_child,game};
        record_postflight_result(&hooks);return 0;
    }
    case PM_LOAD_MODE: case PM_LOAD_OUTCOME:
        /* C1643A's 78-byte config write uses the existing native save overlay. */
        native_frontend_save_log(game);return 0;
    default: fprintf(stderr,"native result message child unavailable: %u\n",(unsigned)child);abort();
    }
}
static void grant_security_clearance(void) {
    /* Retain the native clearance enhancement, including its sequencer
     * timing. Only the in-memory message changes; its row/style and the
     * original disk remain intact. The request latch can reset per scene. */
    static const char text[]="   SECURITY CLEARANCE GRANTED   ";
    uint8_t *script=(uint8_t *)native_game_image.message_cracked_by_a_ha.line0.text;
    if(sizeof text+2>sizeof native_game_image.message_cracked_by_a_ha.line0.text) {
        fputs("Native clearance message exceeds its script storage\n",stderr);abort();
    }
    memcpy(script,text,sizeof text);
    script[sizeof text]=20;
    script[sizeof text+1]=0xff;
    native_game_image.context_request = 1;
}
static void stage(void *context,enum StageRoutine routine) {
    NativeFrontend *game=context;
    const NativeInputReturn prior=game->completed_input_return;
    int preserves_input=0;
    /* C0F5F8's prefix/tail assigns no inherited input byte. Each selected
     * stage must establish its own assignment or preservation contract. */
    game->completed_input_return.owner=NATIVE_INPUT_RETURN_UNKNOWN;
    const MenuOutcomeHooks outcome={outcome_child,game};
    const MenuFollowupHooks followup={followup_child,game};
    const MenuReturnHooks returns={return_child,game};
    if(routine==ROUTINE_END_SEQUENCE) {
        int32_t position[3]={0};
        const SceneBootstrapHooks hooks={storage_child,position};
        reset_sequence_after_bootstrap(&hooks);
        ++game->record_updates;
    } else if(routine==ROUTINE_AFTER_VIEWPORT) {
        int32_t position[3]={0};
        const SceneBootstrapHooks hooks={storage_child,position};
        begin_sequence_after_bootstrap(&hooks);
        ++game->record_updates;
        if(native_game_image.stage_callback==STAGE_C0FCB4) game->screen=NATIVE_MENU;
    } else if(routine==STAGE_FINISH_POST_INPUT_FOLLOWUP) {
        /* Both the ordinary menu and the startup shortcut enter the disk
         * recording here. A previous sentinel must not disable a new demo. */
        if(((int16_t)native_game_image.post_input_countdown)<0) native_demo_corrections_reset(game->demo_corrections);
        finish_post_input_followup(NULL);
    }
    else if(routine==ROUTINE_POST_INPUT_MATCH) await_viewport_match();
    else if(routine==ROUTINE_COMPLETE_POST_INPUT) complete_post_input();
    else if(routine==STAGE_ADVANCE_DELAYED_MENU) {
        const MenuTransitionHooks hooks={.consume=transition_child,.context=game};
        advance_delayed_menu(&hooks);
        if(native_game_image.stage_callback!=routine) {
            game->scene_selected=1;
            game->screen=NATIVE_SCENE_SETUP;
        }
    } else if(routine==STAGE_RESET_MENU_VIEWPORT_AFTER_COUNTDOWN) reset_menu_viewport_after_countdown(NULL);
    else if(routine==ROUTINE_ENTER_MODE_FOUR) enter_menu_mode_four(NULL);
    else if(routine==STAGE_LEAVE_MENU_AFTER_COUNTDOWN_C10272) leave_menu_after_countdown(&(MenuColdHooks){0},0);
    else if(routine==STAGE_POLL_MENU_VIEWPORT_C1029E) poll_menu_viewport(NULL,0);
    else if(routine==STAGE_LEAVE_MENU_AFTER_COUNTDOWN_C103E4) leave_menu_after_countdown(&(MenuColdHooks){0},1);
    else if(routine==STAGE_POLL_MENU_VIEWPORT_C10418) poll_menu_viewport(NULL,1);
    else if(routine==STAGE_FOLLOW_MENU_KEY_OR_COUNTDOWN) follow_menu_key_or_countdown(&followup);
    else if(routine==STAGE_SELECT_DELAYED_MENU_MESSAGE) select_delayed_menu_message(&outcome);
    else if(routine==STAGE_LEAVE_DELAYED_MENU_MESSAGE) leave_delayed_menu_message(&outcome);
    else if(routine==STAGE_PAUSE_MENU_AFTER_COUNTDOWN) pause_menu_after_countdown(&outcome);
    else if(routine==STAGE_START_MENU_CONTEXT_AFTER_COUNTDOWN) start_menu_context_after_countdown(&outcome);
    else if(routine==STAGE_FINISH_MENU_CONTEXT_THREE) finish_menu_context_three(&returns);
    else if(routine==STAGE_BEGIN_MENU_CONTEXT_READY) begin_menu_context_ready(NULL);
    else if(routine==STAGE_SELECT_MENU_RETURN_MESSAGE || routine==STAGE_LEAVE_MENU_RETURN_ON_KEY) {
        const MenuReturnHooks hooks={return_child,game};
        if(routine==STAGE_SELECT_MENU_RETURN_MESSAGE) select_menu_return_message(&hooks);
        else leave_menu_return_on_key(&hooks);
    }
    else if(routine==ROUTINE_MODE_FOUR) {
        advance_menu_mode_messages(NULL);
        if(native_game_image.stage_callback==ROUTINE_QUEUE_MESSAGE_FOUR) grant_security_clearance();
    }
    else if(routine==ROUTINE_QUEUE_MESSAGE_FOUR) {
        /* Message 71 now grants clearance. C1075A's ordinary success path
         * resets its sequencer and starts C1078A; never queue code-entry 4. */
        if(native_game_image.message_state_c==1) start_menu_outcome(&outcome);
    }
    else if(routine==ROUTINE_START_OUTCOME) start_menu_outcome(&outcome);
    else if(routine==ROUTINE_OUTCOME) finish_menu_outcome(&outcome);
    else if(routine==STAGE_CHOOSE_MENU_EXIT_AFTER_COUNTDOWN || routine==ROUTINE_LEAVE_ON_KEY) {
        const MenuReturnHooks hooks={return_child,game};
        if(routine==STAGE_CHOOSE_MENU_EXIT_AFTER_COUNTDOWN) choose_menu_exit_after_countdown(&hooks);
        else leave_menu_on_key_or_message(&hooks);
    }
    else if(routine==STAGE_FOLLOW_MENU_RETURN_MESSAGE) follow_menu_return_message(&returns);
    else if(routine==STAGE_START_MENU_SMOOTHING) start_menu_smoothing(&returns);
    else if(routine==STAGE_FOLLOW_MENU_RETURN_CONTEXT) follow_menu_return_context(&returns);
    else if(routine==STAGE_COMPLETE_MENU_RETURN_AFTER_COUNTDOWN) complete_menu_return_after_countdown(&returns);
    else if(routine==STAGE_QUEUE_MENU_ATTEMPTS_EXHAUSTED) queue_menu_attempts_exhausted(&outcome);
    else if(routine==STAGE_ADVANCE_POSTFLIGHT_COMPLETION) {
        ++game->postflight_callbacks;
        advance_postflight_completion(NULL);
        if(native_game_image.stage_callback!=routine) ++game->postflight_resets;
    }
    else if(routine==STAGE_RESTART_POSTFLIGHT_COMPLETION) restart_postflight_completion(NULL);
    /* The marked childless postflight callbacks use D0/D1/A0 and memory
     * stores only. Their wait/transition routes retain the prior input result. */
    else if(routine==STAGE_EXPIRE_POSTFLIGHT_COMPLETION) { expire_postflight_completion(NULL);preserves_input=1; }
    else if(routine==STAGE_QUEUE_POSTFLIGHT_FAILURE) queue_postflight_failure(NULL);
    else if(routine==ROUTINE_FAILURE_STATUS_GATE) { end_postflight_message(NULL);preserves_input=1; }
    else if(routine==STAGE_FOLLOW_POSTFLIGHT_MESSAGE) { follow_postflight_message(NULL);preserves_input=1; }
    else if(routine==STAGE_CLEAR_POSTFLIGHT_PHASE) { clear_postflight_phase(NULL);preserves_input=1; }
    else if(routine==STAGE_FOLLOW_POSTFLIGHT_MESSAGE_OR_PHASE) { follow_postflight_message_or_phase(NULL);preserves_input=1; }
    else if(routine==ROUTINE_RESTART_SEQUENCE) { restart_postflight_after_countdown(NULL);preserves_input=1; }
    else if(routine==STAGE_QUEUE_POSTFLIGHT_END) { queue_postflight_end(NULL);preserves_input=1; }
    else if(routine==ROUTINE_AWAIT_VIEWPORT) { await_postflight_viewport(NULL);preserves_input=1; }
    else if(routine==ROUTINE_VIEWPORT_READY) { mark_postflight_viewport_ready(NULL);preserves_input=1; }
    else if(routine==STAGE_RAISE_POSTFLIGHT_MESSAGE_EVENT) raise_postflight_message_event(NULL);
    else if(routine==ROUTINE_AFTER_EVENT) {
        const PostflightMessageHooks messages={result_message_child,game};
        prepare_postflight_result(&messages);
    }
    else {
        const int result=native_setup_stage(game,routine);
        if(result==NATIVE_SETUP_INPUT_PRESERVED) preserves_input=1;
        else if(result==NATIVE_SETUP_UNHANDLED) {
            fprintf(stderr,"native flight stage unavailable: %08X\n",routine);abort();
        }
    }
    if(preserves_input) game->completed_input_return=prior;
    else game->completed_input_return.owner=NATIVE_INPUT_RETURN_UNKNOWN;
}
void native_flight_start_demo(NativeFrontend *game) {
    if(native_game_image.mode_select!=127 || native_game_image.stage_callback!=STAGE_ADVANCE_DELAYED_MENU) {
        fputs("Native demo shortcut requires the original demonstration selection\n",stderr);abort();
    }
    /* C0FECE initializes the selected demo through its original transition
     * children. C0FA04 then starts the scene and disk recorder through
     * finish_post_input_followup. Only their preflight waits are skipped. */
    native_game_image.post_input_countdown = -1;stage(game,STAGE_ADVANCE_DELAYED_MENU);
    native_game_image.post_input_countdown = -1;stage(game,STAGE_FINISH_POST_INPUT_FOLLOWUP);
}
static MainTimerBounds timer_child(void *context,enum MainTimerChild child,MainTimerBounds bounds) {
    (void)context;(void)bounds;
    switch(child) {
    case MT_SAMPLE_BEGIN: native_clock_sample_begin(); break;
    case MT_SAMPLE_POLL: native_clock_sample(); break;
    case MT_COUNT_FIRST: tick_timer(&native_game_image.info_request); break;
    case MT_COUNT_SECOND: tick_timer(&native_game_image.mission_flags_b[5]); break;
    case MT_COUNT_THIRD: tick_timer(&native_game_image.tone_mute); break;
    default: fprintf(stderr,"native frame timer child unavailable: %u\n",(unsigned)child); abort();
    }
    return (MainTimerBounds){0};
}
/* C0EFD4 tests the event flag once, before its stage tick can clear it. */
static uint8_t iteration_event;
#define FRAME_EVENT() (game->flight_cadence.external?iteration_event:native_game_image.post_input_event)
static int finish_frame_clock(NativeFrontend *game) {
    const MainTimerHooks hooks={.consume=timer_child};
    /* Lockstep: the original already waited out this iteration's timers; the grant is the proof. */
    if(!poll_main_loop_timers(&hooks) && !native_simulation_time_active() && !game->flight_cadence.external) { ++game->timer_yields; return 0; }
    const uint16_t saved_tick=game->flight_saved_tick;
    if(native_simulation_source_due() && (saved_tick&7)==7) sample_main_loop_readout(&hooks);
    /* C53F9C releases graphics sprite zero. This runner never allocates
     * hardware sprites; cockpit/scenery rendering uses host plane storage. */
    if(native_simulation_source_due() && (saved_tick&31)==8)
        game->completed_input_return=(NativeInputReturn){(uint8_t)clear_page_plane_tops(),NATIVE_INPUT_RETURN_PAGE_CLEAR};
    else if(native_simulation_source_due() && !native_game_image.context_state && (saved_tick&31)==16)
        game->completed_input_return=(NativeInputReturn){(uint8_t)request_cockpit_redraw(),NATIVE_INPUT_RETURN_REDRAW};
    if(native_simulation_source_due() && !FRAME_EVENT()) native_game_image.stream_skip = (uint16_t)(native_game_image.stream_skip+1);
    game->flight_timer_pending=0;
    game->completed_input_return=native_frame_scene_labels(game->completed_input_return); /* C0F380, after the counter. */
    game->completed_input_return=native_frame_debug_overlay(game->completed_input_return);
    return 1;
}
int native_flight_enabled(const NativeFrontend *game) {
    const uint8_t mode=native_game_image.mode_select;
    return (mode==1 || mode==2 || mode==3 || mode==4 || mode==5 || mode==6 || mode==7 || mode==8 || mode==9 || mode==125 || mode==127) &&
        (game->screen==NATIVE_MODE_INTRO || game->screen==NATIVE_SCENE_SETUP);
}
static int draw_scene(NativeFrontend *game,int x,int y,int presented,int full_height) {
    const uint32_t projection_factor=presented?native_scene_project_resolved():native_scene_project();
    /* Capture the original camera's resolved endpoint before scene/HUD side
     * effects. Its tracking step must run once per original update only. */
#ifndef FA18_AMIGA
    if(!presented && game->presentation) native_presentation_capture(game->presentation,game);
#endif
    if(presented) refresh_presented_context(&projection_factor,game->chunky?1:0);
    else refresh_native_context(&projection_factor);
    if(x || y) native_widescreen_shift_view_2d(x,y);
    if(!(full_height?native_scene_draw_full(game):native_scene_draw(game,x!=0))) return NATIVE_FLIGHT_OWNER_EXIT;
    return NATIVE_FLIGHT_COMPLETE;
}
int native_flight_draw_terrain(NativeFrontend *game,NativeWidescreen *wide) {
    const uint32_t factor=native_scene_project_resolved();
    refresh_presented_context(&factor,0);
    return native_scene_draw_terrain(game,wide)?NATIVE_FLIGHT_COMPLETE:NATIVE_FLIGHT_OWNER_EXIT;
}
int native_flight_draw_canvas(NativeFrontend *game,NativeWidescreen *wide) {
    const uint32_t factor=native_scene_project_resolved();
    refresh_presented_context(&factor,1);
    return native_scene_draw_canvas(game,wide)?NATIVE_FLIGHT_COMPLETE:NATIVE_FLIGHT_OWNER_EXIT;
}
int native_flight_draw_tile(NativeFrontend *game,int offset) {return draw_scene(game,offset,0,1,0);}
int native_flight_draw_world_tile(NativeFrontend *game,int x,int y) {return draw_scene(game,x,y,1,1);}
static int draw_body(NativeFrontend *game,uint16_t saved_tick,int presented,NativePresentation *presentation) {
    /* C1CCBC builds radar-relative vectors only on its scheduled refresh,
     * unless C082B8 has requested a full instrument redraw. Presentation
     * replaces the panel, so request that redraw before building its scene
     * inputs; doing it after C1CCBC cleared every contact between refreshes. */
    if(presented) native_hud_present_redraw(1);
    if(draw_scene(game,0,0,presented,0)!=NATIVE_FLIGHT_COMPLETE) return NATIVE_FLIGHT_OWNER_EXIT;
    if(game->chunky && presented) native_game_image.line_last_row = game->chunky->canonical_last_row;
    update_message(); /* C11BFC at C0F12C, before instruments. */
    update_control_actions(NULL,NULL); /* C12950 at C0F132. */
    ++game->control_frames;
    /* Retain the resolved centre immediately before C0F138. Side cockpit
     * drawing must start from this state each time, not advance its redraw
     * counters twice or inherit an off-axis tile's projection. */
#ifndef FA18_AMIGA
    if(presentation) {
        native_presentation_copy(&presentation->hud_source,game);
        presentation->hud_retained=native_model_retained_result();
    }
#endif
    const uint8_t hud_mode=native_game_image.redraw_first;
    const int external=native_game_image.context_select && !hud_mode,panel=native_hud_panel_visible();
    /* Isolated HUD redraws use their copied fine timestep/carry too. Without
     * this binding C342D0 slews four whole source pixels on each image, while
     * the live seeker advances only a fraction of that amount. */
    NativeSimulationTime *hud_time=NULL;
    if(presented) hud_time=native_simulation_time_bind(&game->simulation_time);
#ifndef FA18_AMIGA
    if(!presented && game->presentation) native_text_coverage_begin(&game->presentation->hud_text,1);
#endif
    if(!presented)native_chunky_begin_hud(game->chunky);
    game->completed_input_return=native_hud_draw(saved_tick);
    if(presented) native_simulation_time_bind(hud_time);
    if(game->chunky && presented) native_game_image.redraw_first = (uint8_t)(panel && !external && hud_mode>0?hud_mode-1:hud_mode);
    ++game->hud_frames;
    game->completed_input_return=native_frame_selection_cleanup(game->completed_input_return);
    game->completed_input_return=native_frame_grid_and_markers(game->completed_input_return); /* C0F2F0, before the timer owner. */
    if(!presented)native_chunky_end_hud(game->chunky);
    /* C2B3C2 normally follows the live timer/counter owner. Isolated images
     * need its numbered locations too, without polling or advancing time. */
    if(presented) game->completed_input_return=native_frame_scene_labels(game->completed_input_return);
 #ifndef FA18_AMIGA
    if(!presented && game->presentation) {
        native_text_coverage_bind(NULL);native_presentation_redrawn(game->presentation,game);
    }
 #endif
    return NATIVE_FLIGHT_COMPLETE;
}
int native_flight_draw_body(NativeFrontend *game,uint16_t saved_tick) {
    return draw_body(game,saved_tick,0,NULL);
}
int native_flight_draw_presentation(NativeFrontend *game,uint16_t saved_tick,NativePresentation *presentation) {
    return draw_body(game,saved_tick,1,presentation);
}
static void demo_pose(void *context) {
    NativeFrontend *game=context;
    native_demo_corrections_after(game->demo_corrections,&game->simulation_time);
}
int native_flight_tick(NativeFrontend *game,int stage_already_ran) {
    if(!native_flight_enabled(game)) return 1;
    if(game->flight_timer_pending) {
        /* Lockstep: the original waits out an iteration's timers at its end, which is the next iteration's step. */
        if(!game->flight_cadence.external) return finish_frame_clock(game);
        const MainTimerHooks timers={.consume=timer_child};
        begin_main_loop_timers(&timers);
        finish_frame_clock(game);
    }
    const uint16_t saved_tick=native_game_image.stream_skip;
    iteration_event=native_game_image.post_input_event;
    if(!stage_already_ran) {
        /* Independent reference dumps observe C0EFD4 before input/stage.
         * Keep that boundary separate from C0EFEA frame-body fixtures. */
        if(game->observe_frame)
            game->observe_frame(game,NATIVE_FRAME_INPUT_BEGIN,saved_tick,game->frame_context);
        native_input_process(game); /* C0F3C4, before the C0F5F8 stage tick. */
        const PostInputTickHooks hooks={stage,game};
        if(native_simulation_source_due()) run_post_input_tick(&hooks);
        else {
            /* The camera advances each fine update. Its context-three/four
             * states can otherwise both pass between source stage polls,
             * permanently blocking mission entry or the result camera.
             * Poll only these state waits; countdowns and mission clocks
             * still belong to run_post_input_tick at their source cadence. */
            const enum StageRoutine routine=native_game_image.stage_callback;
            /* Selection input publishes camera gates before this stage.
             * Consume its handoff in the same fine frame: C10A24 clears
             * smoothing and leaves state five before origin projection.
             * Otherwise the direct-view arm can teleport onto the aircraft
             * while waiting for the next source-stage poll. Neither handler
             * decrements the shared countdown. */
            if(routine==STAGE_FINISH_MENU_CONTEXT_THREE || routine==STAGE_FOLLOW_MENU_RETURN_CONTEXT ||
               (native_game_image.mode_select==1 && (routine==STAGE_FOLLOW_MENU_SMOOTHING || routine==STAGE_RESTART_MENU_SMOOTHING))) stage(game,routine);
        }
    } else native_game_image.key_taken = 0; /* C0F808's tail follows C0FCB4 too. */
    if(game->observe_frame)
        game->observe_frame(game,NATIVE_FRAME_BODY_BEGIN,saved_tick,game->frame_context);
    if(native_simulation_source_due()) tick_notification_cadence(); /* C11B44 at C0EFEA. */
    /* C0EFD4 follows its stage tick with the record/context work while
     * POST_INPUT_AUX permits updates. View/control, projection, terrain and
     * the HUD/panel slice follow the record/context work. */
    if(native_game_image.post_input_aux) {
        game->completed_input_return.owner=NATIVE_INPUT_RETURN_UNKNOWN;
        update_view_controls(); /* C0F002, before the C1C63E record pass. */
#ifndef FA18_AMIGA
        NativePresentation *previous_presentation=native_records_presentation_bind(game->presentation);
#endif
        if(game->demo_corrections) native_records_update_with_pose(demo_pose,game);
        else native_records_update();
#ifndef FA18_AMIGA
        native_records_presentation_bind(previous_presentation);
#endif
        ++game->record_updates;
        if(native_flight_draw_body(game,saved_tick)!=NATIVE_FLIGHT_COMPLETE) return NATIVE_FLIGHT_OWNER_EXIT;
        /* C25312/C2548A precede C0EFD4's game counter increment. Polls
         * resume on later PAL ticks without repeating physics or drawing. */
        game->flight_saved_tick=saved_tick;
        game->flight_timer_pending=1;
        if(game->flight_cadence.external) return 1;
        const MainTimerHooks timers={.consume=timer_child};
        begin_main_loop_timers(&timers);
        return finish_frame_clock(game);
    }
    /* C11B44 uses D0 only; with POST_INPUT_AUX=0, C12950 exits at its
     * enable gate before any child or inherited-byte assignment. The
     * idle scene-label and debug gates then preserve this actual result. */
    update_control_actions(NULL,NULL); /* C12950 idle branch at C0F370. */
    ++game->control_frames;
    game->completed_input_return=native_frame_scene_labels(game->completed_input_return); /* The idle branch joins at C0F380 too. */
    game->completed_input_return=native_frame_debug_overlay(game->completed_input_return);
    return 1;
}
