/* Real keyboard-driven Free Flight, sharing every runtime object with the
 * playable runner. Capture launch and expiry bodies for original comparison. */
#include "game/frontend.h"
#include "flight/control_effects.h"
#include "input/input.h"
#include "diagnostics/frame_capture.h"
#include "game/globals.h"
#include "menu/menu_setup.h"
#include "game/stages.h"
#include "render/view.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    NativeFrameCapture capture;
    NativeReplay clock;
    const char *prefix;
    char path[4096];
    unsigned captures,launches,expiry;
    int message_sampling;
    unsigned message_case;
    int clear_sampling;
    unsigned clear_case;
    int hud_sampling;
    unsigned hud_case;
    int debug_sampling;
    unsigned debug_case;
    int label_sampling;
    unsigned label_case;
    int marker_sampling;
    unsigned marker_case;
    int grid_sampling;
    unsigned grid_case;
    int cleanup_sampling;
    unsigned cleanup_case;
    gaddr setup_stage;
    NativeInputReturn setup_output;
    NativeFrameCapture idle_stage;
} CountermeasureFixture;
static int pending_input(NativeFrontend *game,CountermeasureFixture *fixture,unsigned variant) {
    const unsigned settings=variant%12,mode=1+settings/4;
    const int chain=variant>=12 && variant<24;
    const int message=variant>=24;
    GAME_VAR_SET(Vars_C4, recorder_mode, (uint8_t)mode);GAME_VAR_SET(Vars_C4, mode_select, 1);
    GAME_VAR_SET(Vars_C4, record_word_a, chain?6:(settings&2)?4:2);GAME_VAR_SET(Vars_C4, record_word_b, 0);
    GAME_VAR_SET(Vars_C4, event_flag_byte, 0);GAME_VAR_SET(Vars_C4, pending_command_word_b, 0);
    GAME_VAR_SET(Vars_C4, mission_level_a, chain?(settings&1):(settings&1)?0x80:1);
    GAME_VAR_SET(Vars_C4, mission_level_b, chain?2:(settings&1)?0x80:1);
    GAME_VAR_SET(Vars_C4, key_taken, chain || message?0:1);GAME_VAR_SET(Vars_C4, key_count, 0);
    GAME_VAR_SET(Vars_C4, key_write, (settings&2)?9:0);GAME_VAR_SET(Vars_C4, key_translated_write, (settings&2)?7:0);
    GAME_VAR_SET(Vars_C4, key_state, 0);GAME_VAR_SET(Vars_C4, key_state_01, 0);GAME_VAR_SET(Vars_C4, key_state_02, 0);
    GAME_VAR_SET(Vars_C1, external_input_handle, 0x6400);GAME_VAR_SET(Vars_C0, keyboard_input_handle, 0x6500);
    game->joystick_directions=0;game->mouse_buttons=0;
    snprintf(fixture->path,sizeof fixture->path,"%s.pending.%u",fixture->prefix,variant);
    NativeFrameCapture capture={.replay=&fixture->clock,.prefix=fixture->path,
        .iteration=fixture->clock.iteration,.count=1};
    /* Controlled C0F3C4 parents after ordinary disk/input startup. Chain
     * cases establish KEY_TAKEN through a real successful flare publication. */
    native_frame_capture(game,NATIVE_FRAME_BODY_BEGIN,0,&capture);
    native_input_process(game);
    native_frame_capture(game,NATIVE_FRAME_BODY_END,0,&capture);
    printf("{\"pending_input\":%u,\"recorder_mode\":%u,\"chain\":%s}\n",variant,mode,chain?"true":"false");
    return capture.complete && !GAME_VAR_GET(Vars_C4, record_word_a) && !GAME_VAR_GET(Vars_C4, record_word_b) &&
        !game->input_count && (!chain || GAME_VAR_GET(Vars_C4, key_taken)==1);
}
static int fd_input(NativeFrontend *game,CountermeasureFixture *fixture,unsigned variant) {
    const uint8_t raw=(uint8_t)(0x50+variant*9);
    GAME_VAR_SET(Vars_C4, recorder_mode, 0xfd);GAME_VAR_SET(Vars_C4, mode_select, 1);
    GAME_VAR_SET(Vars_C4, context_state, 0);GAME_VAR_SET(Vars_C4, command_event_counter, 1);
    GAME_VAR_SET(Vars_C4, key_state, 0);GAME_VAR_SET(Vars_C4, key_state_01, 0);GAME_VAR_SET(Vars_C4, key_taken, 0);
    GAME_VAR_SET(Vars_C1, external_input_handle, 0x6400);GAME_VAR_SET(Vars_C0, keyboard_input_handle, 0x6500);
    game->joystick_directions=0;game->mouse_buttons=0;
    snprintf(fixture->path,sizeof fixture->path,"%s.fd.%u",fixture->prefix,variant);
    NativeFrameCapture capture={.replay=&fixture->clock,.prefix=fixture->path,
        .iteration=fixture->clock.iteration,.count=1};
    /* These files bracket C0F3C4 alone, with a controlled recorder mode. */
    native_frame_capture(game,NATIVE_FRAME_BODY_BEGIN,0,&capture);
    native_input_enqueue_raw(game,raw);native_input_process(game);
    native_frame_capture(game,NATIVE_FRAME_BODY_END,0,&capture);
    printf("{\"fd_input\":%u,\"raw\":%u}\n",variant,raw);
    return capture.complete && game->input_count==0;
}
static int interposed_input(NativeFrontend *game,CountermeasureFixture *fixture,unsigned variant) {
    const uint8_t keys[]={0x60,0xe0,0x66,0xe6,0x67,0xe7,0x70,0xf0,0x4c,0x4e,0x4c,0x4e,
        0x4c,0x4d,0x4e,0x4f,0xcc,0xce,0x38,0xb8,0x0c,0x8c,0x25,0x24,
        0x3e,0x1e,0x2d,0x2f,0x3d,0x1d,0x3f,0x1f,0x3c,0x1b,0x1a,0x9a,
        0x13,0x13,0x13,0x44,0x44,0x44,0x44,0x14,0x0d,0x20,0x21,0x26,
        0x40,0xc0,0x40,0x40,0x23,0x23,0x33,0x33,0x12,0x12,0x12,0x23,
        0x01,0x02,0x09,0x03,0x50,0x59,0x50,0x59,0x50,0x59,0x50,0x59,
        0x43,0x43,0x43,0x43,0x43,0x37,0x37,0x37,0x19,0x19,0x43,0x43};
    const uint8_t raw=keys[variant];
    GAME_VAR_SET(Vars_C4, recorder_mode, 0);GAME_VAR_SET(Vars_C4, record_word_a, 0);GAME_VAR_SET(Vars_C4, record_word_b, 0);
    GAME_VAR_SET(Vars_C4, event_flag_byte, 0);GAME_VAR_SET(Vars_C4, pending_command_word_b, 0);
    const int controls=variant>=12;
    GAME_VAR_SET(Vars_C4, context_state, controls?(variant==16 || variant==17 || variant==19 || variant==21?3:0):(variant&1?3:0));
    GAME_VAR_SET(Vars_C4, key_taken, 0);GAME_VAR_SET(Vars_C4, key_count, controls?10:0);GAME_VAR_SET(Vars_C4, key_write, 0);
    GAME_VAR_SET(Vars_C4, key_translated_write, variant==11?255:7);
    GAME_VAR_SET(Vars_C4, key_state, 0);GAME_VAR_SET(Vars_C4, key_state_01, 0);GAME_VAR_SET(Vars_C4, key_state_02, 0);
    GAME_VAR_SET(Vars_C4, command_event_counter, variant==8?254:variant==9?128:1);
    if(variant==22) GAME_VAR_SET(Vars_C4, post_input_expired, 127); /* Actual signed wrap result. */
    if(variant==23) {
        GAME_SET(ControlRecord, CONTROL_RECORDS, f03, GAME_GET(ControlRecord, CONTROL_RECORDS, f03)&0x7f);
        GAME_VAR_SET(Vars_C4, command_gear_gate, 0x40);
    }
    if(variant>=24) {
        GAME_VAR_SET(Vars_C4, context_state, 0);GAME_VAR_SET(Vars_C4, context_select, variant>=31 && variant<=34?3:0);
        GAME_VAR_SET(Vars_C4, view_mode, variant==27?11:0);
        GAME_VAR_SET(Vars_C4, context_smooth, variant>=33 && variant<=34);
        GAME_VAR_SET(Vars_C4, pause_a, variant>=33 && variant<=34);
        GAME_VAR_SET(Vars_C4, selector_origin_middle, 0x04000000);
    }
    if(variant>=36 && variant<48) {
        GAME_VAR_SET(Vars_C4, mode_select, 1);GAME_VAR_SET(Vars_C4, view_record, 0);GAME_VAR_SET(Vars_C4, command_block_flags, variant==42?1:0);
        GAME_SET(ControlRecord, CONTROL_RECORDS, f62, 0x11);
        GAME_SET(ControlRecord, CONTROL_RECORDS, f63, (uint8_t[]){0x09,0x0b,0x0d,0x80,0,0x30,0x10,0x19,0x10,0x10,0x10,0x10}[variant-36]);
    }
    if(variant>=48 && variant<60) {
        GAME_VAR_SET(Vars_C4, mode_select, variant==59?6:1);GAME_VAR_SET(Vars_C4, command_block_flags, 0);
        GAME_SET(ControlRecord, CONTROL_RECORDS, f63, variant==50?0x10:0x30);
        GAME_VAR_SET(Vars_C4, command_status_byte, 0);
        if(variant==51) GAME_VAR_SET(Vars_C4, key_state, 1); /* Modified space preserves output. */
        GAME_VAR_SET(Vars_C4, mission_level_b, variant==52?2:1);GAME_VAR_SET(Vars_C4, mission_level_a, variant==54?2:0x80);
        GAME_VAR_SET(Vars_C4, post_input_event, variant==57?1:0);
        if(variant>=57) GAME_VAR_SET(Vars_C4, key_state, 1);
        if(variant==58) {GAME_VAR_SET(Vars_C4, key_count, 0);GAME_VAR_SET(Vars_C4, key_translated_write, 255);}
        if(variant==59) {
            GAME_VAR_SET(Vars_C4, mission_counter, 0);
            GAME_SET_OFF(u8, ControlRecord, CONTROL_RECORDS, flags, 512, GAME_GET_OFF(u8, ControlRecord, CONTROL_RECORDS, flags, 512)&~0x40);
        }
    }
    if(variant>=60 && variant<72) {
        GAME_VAR_SET(Vars_C4, mode_select, 1);GAME_VAR_SET(Vars_C4, command_block_flags, 0);
        GAME_VAR_SET(Vars_C4, command_enable_gate, variant==60 || variant==61);
        GAME_VAR_SET(Vars_C4, command_mode_gate, variant==62?0:1);
        GAME_VAR_SET(Vars_C4, cockpit_flags_byte, (GAME_VAR_GET(Vars_C4, cockpit_flags_byte)&~8)|(variant==63?8:0));
        GAME_VAR_SET(Vars_C4, player_ready, variant==64 || variant==67?0:1);
        GAME_VAR_SET(Vars_C4, function_key_level, variant==66?12:0);GAME_SET(ControlRecord, CONTROL_RECORDS, f2B, 0);
        GAME_VAR_SET(Vars_C4, post_input_event, variant==68 || variant==69);
        if(variant>=70) GAME_VAR_SET(Vars_C4, recorder_mode, 0xfd);
    }
    if(variant>=72) {
        GAME_VAR_SET(Vars_C4, mode_select, 1);GAME_VAR_SET(Vars_C4, command_block_flags, 0);
        GAME_VAR_SET(Vars_C4, command_enable_gate, 0);GAME_VAR_SET(Vars_C4, command_mode_gate, 1);
        GAME_VAR_SET(Vars_C4, cockpit_flags_byte, GAME_VAR_GET(Vars_C4, cockpit_flags_byte)&~8);
        GAME_VAR_SET(Vars_C4, context_select, variant==73 || variant==74 || variant==76 || variant==78 || variant==80 || variant>=82?3:0);
        GAME_VAR_SET(Vars_C4, pause_a, variant==79);GAME_VAR_SET(Vars_C4, post_input_event, variant==81);
        GAME_VAR_SET(Vars_C4, view_record, 512);
        GAME_VAR_SET(Vars_C4, key_state, variant==73 || variant==74 || variant==75 || variant==76 || variant==83);
        /* These are existing disk pose/preset rows. Record 14 is the real
         * aircraft from the collision fixture; record 15 is inactive. */
        GAME_VAR_SET(Vars_C4, scene_pose_entry, variant==73 || variant==75?3:variant==74?4:variant==83?1:0);
    }
    snprintf(fixture->path,sizeof fixture->path,"%s.interposed.%u",fixture->prefix,variant);
    NativeFrameCapture capture={.replay=&fixture->clock,.prefix=fixture->path,
        .iteration=fixture->clock.iteration,.count=1};
    native_frame_capture(game,NATIVE_FRAME_BODY_BEGIN,0,&capture);
    native_input_enqueue_raw(game,raw);native_input_process(game);
    native_frame_capture(game,NATIVE_FRAME_BODY_END,0,&capture);
    printf("{\"interposed_input\":%u,\"raw\":%u,\"return_owner\":%u,\"input_byte\":%u}\n",
        variant,raw,game->completed_input_return.owner,game->completed_input_return.value);
    if(variant>=36 && variant<60) {
        const unsigned owners[]={13,13,13,13,13,13,13,11,11,11,11,11,
            13,11,13,11,13,11,13,11,11,11,12,11};
        const uint8_t values[]={13,9,11,0x30,0x30,0x20,1,0,0,0,0,0,
            0x30,0,0x10,0,0x23,0,0x33,0,0,0,255,0};
        if(game->completed_input_return.owner!=owners[variant-36] ||
           game->completed_input_return.value!=values[variant-36]) {
            fprintf(stderr,"Interposed action %u returned owner %u value %u\n",variant,
                game->completed_input_return.owner,game->completed_input_return.value);return 0;
        }
    }
    if(variant>=60 && variant<72) {
        const unsigned owners[]={15,15,15,15,15,15,15,15,11,11,15,15};
        const uint8_t values[]={17,16,9,3,12,192,1,121,0,0,187,187};
        if(game->completed_input_return.owner!=owners[variant-60] ||
           game->completed_input_return.value!=values[variant-60]) {
            fprintf(stderr,"Indexed action %u returned owner %u value %u\n",variant,
                game->completed_input_return.owner,game->completed_input_return.value);return 0;
        }
        /* Next controlled recorder parent resumes ordinary Free Flight
         * readiness; it retains the actual command output just captured. */
        GAME_VAR_SET(Vars_C4, player_ready, 1);
    }
    if(variant>=72) {
        const unsigned owners[]={16,16,16,16,16,16,16,16,11,11,16,16};
        const uint8_t values[]={0,47,20,0,0,0,0,0,0,0,0,0};
        if(game->completed_input_return.owner!=owners[variant-72] ||
           game->completed_input_return.value!=values[variant-72]) {
            fprintf(stderr,"Context action %u returned owner %u value %u\n",variant,
                game->completed_input_return.owner,game->completed_input_return.value);return 0;
        }
    }
    return capture.complete && game->completed_input_return.owner!=NATIVE_INPUT_RETURN_UNKNOWN;
}
static int collision_parent(NativeFrontend *game,CountermeasureFixture *fixture,unsigned variant) {
    const gaddr record=0xc45c72u,target=CONTROL_RECORDS+14*512;
    for(unsigned i=0;i<0x500;++i) GAME_SET_OFF(u8, Shape_b0_l0_l4_and_5_more_9fd2a3, record, b0, i, 0);
    GAME_VAR_SET(Vars_C4, mission_flags_a, 0);GAME_VAR_SET(Vars_C4, control_request, 0);
    GAME_VAR_SET(Vars_C4, pair_override_01, 0);GAME_VAR_SET(Vars_C4, post_input_event, 0);
    GAME_VAR_SET(Vars_C4, emitted_count, 1);GAME_VAR_SET(Vars_C4, last_placement, 0x6500);
    GAME_VAR_SET(Vars_00, var_006500, 0x0e10);GAME_VAR_SET(Vars_00, var_006502, 0x6600);GAME_VAR_SET(Vars_00, var_006604, 0x6700);
    GAME_VAR_SET(Vars_00, var_006700, 0);GAME_VAR_SET(Vars_00, var_006707, variant&1?16:0);
    GAME_SET(Shape_w0_w6_w8_and_4_more_72db24, target, w0, GAME_GET(Shape_w0_w6_w8_and_4_more_72db24, target, w0)|0x40);GAME_SET(Shape_w0_w6_w8_and_4_more_72db24, target, b7B, 0);
    GAME_SET(Shape_b0_l0_l4_and_5_more_9fd2a3, record, w30, GAME_GET(Shape_w0_w6_w8_and_4_more_72db24, target, w6));GAME_SET(Shape_b0_l0_l4_and_5_more_9fd2a3, record, w32, GAME_GET(Shape_w0_w6_w8_and_4_more_72db24, target, w8));
    GAME_SET(Shape_b0_l0_l4_and_5_more_9fd2a3, record, l0, (uint32_t)(int32_t)GAME_GET(Shape_w0_w6_w8_and_4_more_72db24, target, wC)<<8);
    GAME_SET(Shape_b0_l0_l4_and_5_more_9fd2a3, record, l4, (GAME_GET(Shape_w0_w6_w8_and_4_more_72db24, target, l10)<<8)+(variant>=2?0x10000:0));
    GAME_SET(Shape_b0_l0_l4_and_5_more_9fd2a3, record, l8, (uint32_t)(int32_t)GAME_GET(Shape_w0_w6_w8_and_4_more_72db24, target, wE)<<8);
    GAME_SET(Shape_b0_l0_l4_and_5_more_9fd2a3, record, w26, 0x401);GAME_SET(Shape_b0_l0_l4_and_5_more_9fd2a3, record, w28, 10);
    snprintf(fixture->path,sizeof fixture->path,"%s.collision.%u",fixture->prefix,variant);
    NativeFrameCapture capture={.replay=&fixture->clock,.prefix=fixture->path,
        .iteration=fixture->clock.iteration,.count=1};
    /* These files bracket C1518C alone; they are not complete frame bodies. */
    native_frame_capture(game,NATIVE_FRAME_BODY_BEGIN,0,&capture);
    native_control_effects();
    native_frame_capture(game,NATIVE_FRAME_BODY_END,0,&capture);
    printf("{\"control_parent\":%u,\"collision_hit\":%s}\n",variant,
           GAME_GET(Shape_b0_l0_l4_and_5_more_9fd2a3, record, w26)&0x10?"true":"false");
    return capture.complete;
}
static void observe(NativeFrontend *game,enum NativeFrameBoundary boundary,uint16_t saved_tick,void *context) {
    CountermeasureFixture *fixture=context;
    fixture->clock.iteration=game->update_iterations;
    if(fixture->cleanup_sampling) {
        if(fixture->cleanup_case>=96) {
            if(boundary==NATIVE_FRAME_INPUT_BEGIN) {
                fixture->setup_stage=GAME_VAR_GET(Vars_C1, stage_callback);
                if(game->input_count || GAME_VAR_GET(Vars_C4, recorder_mode) || GAME_VAR_GET(Vars_C0, raw_key_latch) ||
                   GAME_VAR_GET(Vars_C4, record_word_a) || GAME_VAR_GET(Vars_C4, record_word_b)) {
                    fputs("Idle stage fixture has unexpected pending input\n",stderr);abort();
                }
                snprintf(fixture->path,sizeof fixture->path,"%s.stage.%u",fixture->prefix,fixture->cleanup_case);
                fixture->idle_stage=(NativeFrameCapture){.replay=&fixture->clock,.prefix=fixture->path,
                    .iteration=game->update_iterations,.count=1};
                native_frame_capture(game,NATIVE_FRAME_BODY_BEGIN,saved_tick,&fixture->idle_stage);
            } else if(boundary==NATIVE_FRAME_BODY_BEGIN) {
                /* Before the controlled body gates below: actual input/stage
                 * stores, bracketed separately from notification/drawing. */
                native_frame_capture(game,NATIVE_FRAME_BODY_END,saved_tick,&fixture->idle_stage);
                fixture->setup_output=game->completed_input_return;
            }
        }
        if(boundary==NATIVE_FRAME_BODY_BEGIN && (saved_tick&31)!=8 && (saved_tick&31)!=16) {
            /* New setup parents can enable record work. Bracket their real
             * input/stage stores first, then select a separate source idle
             * body so its result feeds recorder input without drawing. */
            if(fixture->cleanup_case>=108) GAME_VAR_SET(Vars_C4, post_input_aux, 0);
            /* Select a lost target and queue gates; the actual source cleanup
             * resets the view and computes publication. No output is seeded. */
            GAME_VAR_SET(Vars_C4, target_record, 15);GAME_SET_OFF(u16, ControlRecord, CONTROL_RECORDS, head, 15*512, 0);
            GAME_VAR_SET(Vars_C4, context_select, 0);GAME_VAR_SET(Vars_C4, context_select, 0);GAME_VAR_SET(Vars_C4, pause_a, 0);
            GAME_VAR_SET(Vars_C4, context_state, 0);GAME_VAR_SET(Vars_C4, update_tail_condition, 0);
            GAME_VAR_SET(Vars_C4, key_taken, fixture->cleanup_case%3==1);
            GAME_VAR_SET(Vars_C4, key_count, fixture->cleanup_case%3==2?10:0);GAME_VAR_SET(Vars_C4, key_write, 0);
            GAME_VAR_SET(Vars_C4, key_translated_write, (uint8_t[]){0,7,9,255}[(fixture->cleanup_case/3)%4]);
            snprintf(fixture->path,sizeof fixture->path,"%s.cleanup.%u",fixture->prefix,fixture->cleanup_case);
            fixture->capture=(NativeFrameCapture){.replay=&fixture->clock,.prefix=fixture->path,
                .iteration=game->update_iterations,.count=1};
        }
        if(fixture->capture.prefix) native_frame_capture(game,boundary,saved_tick,&fixture->capture);
        if(boundary==NATIVE_FRAME_BODY_END && fixture->capture.complete)
            printf("{\"cleanup_body\":%u,\"before_tick\":%u,\"after_tick\":%u,\"saved_tick\":%u,\"return_owner\":%u,\"input_byte\":%u,\"active\":%s,\"stage\":\"%06X\",\"stage_return_owner\":%u,\"stage_input_byte\":%u}\n",
                fixture->cleanup_case,fixture->capture.before_tick,fixture->capture.after_tick,
                fixture->capture.saved_tick,game->completed_input_return.owner,game->completed_input_return.value,
                GAME_VAR_GET(Vars_C4, post_input_aux)?"true":"false",fixture->setup_stage,
                fixture->setup_output.owner,fixture->setup_output.value);
        return;
    }
    if(fixture->grid_sampling) {
        if(boundary==NATIVE_FRAME_BODY_BEGIN && (saved_tick&31)!=8 && (saved_tick&31)!=16) {
            /* Validation-only grid selection on ordinary Free Flight state;
             * source owners still compute observer, matrices, depth and lines. */
            GAME_VAR_SET(Vars_C4, context_select, 1);GAME_VAR_SET(Vars_C4, pause_a, 1);
            GAME_VAR_SET(Vars_C4, context_state, 0);GAME_VAR_SET(Vars_C4, post_input_event, 0);
            snprintf(fixture->path,sizeof fixture->path,"%s.grid.%u",fixture->prefix,fixture->grid_case);
            fixture->capture=(NativeFrameCapture){.replay=&fixture->clock,.prefix=fixture->path,
                .iteration=game->update_iterations,.count=1};
        }
        if(fixture->capture.prefix)
            native_frame_capture(game,boundary,saved_tick,&fixture->capture);
        if(boundary==NATIVE_FRAME_BODY_END && fixture->capture.complete)
            printf("{\"grid_body\":%u,\"before_tick\":%u,\"after_tick\":%u,\"saved_tick\":%u,\"return_owner\":%u,\"input_byte\":%u}\n",
                fixture->grid_case,fixture->capture.before_tick,fixture->capture.after_tick,
                fixture->capture.saved_tick,game->completed_input_return.owner,game->completed_input_return.value);
        return;
    }
    if(fixture->marker_sampling) {
        if(boundary==NATIVE_FRAME_BODY_BEGIN && (saved_tick&31)!=8 && (saved_tick&31)!=16) {
            /* Controlled indicator-line redraw after normal Free Flight startup;
             * later bar gates skip, leaving the actual horizontal line result. */
            GAME_VAR_SET(Vars_C4, bar_redraws_a, 3);GAME_VAR_SET(Vars_C4, bar_redraws_b, 0);
            GAME_VAR_SET(Vars_C4, bar_redraws_c, 0);GAME_VAR_SET(Vars_C4, bar_redraws_e, 0);
            snprintf(fixture->path,sizeof fixture->path,"%s.marker.%u",fixture->prefix,fixture->marker_case);
            fixture->capture=(NativeFrameCapture){.replay=&fixture->clock,.prefix=fixture->path,
                .iteration=game->update_iterations,.count=1};
        }
        if(fixture->capture.prefix)
            native_frame_capture(game,boundary,saved_tick,&fixture->capture);
        if(boundary==NATIVE_FRAME_BODY_END && fixture->capture.complete)
            printf("{\"marker_body\":%u,\"before_tick\":%u,\"after_tick\":%u,\"saved_tick\":%u,\"return_owner\":%u,\"input_byte\":%u}\n",
                fixture->marker_case,fixture->capture.before_tick,fixture->capture.after_tick,
                fixture->capture.saved_tick,game->completed_input_return.owner,game->completed_input_return.value);
        return;
    }
    if(fixture->label_sampling) {
        if(boundary==NATIVE_FRAME_BODY_BEGIN) {
            /* Validation-only map/view selection after ordinary startup.
             * Observer height comes from the actual source start-position owner. */
            int32_t position[3];start_position(position);
            set_observer_position(position[0],position[1],position[2]);
            GAME_SET(ControlRecord, CONTROL_RECORDS, position_y, position[1]);
            GAME_SET(ControlRecord, CONTROL_RECORDS, height, position[1]>>8);
            GAME_VAR_SET(Vars_C4, context_select, 1);GAME_VAR_SET(Vars_C4, pause_a, 0);
            GAME_VAR_SET(Vars_C4, context_state, (uint8_t)(5+fixture->label_case%3));
            GAME_VAR_SET(Vars_C4, origin_detail_counter, 5); /* Source detail hold while adjustment runs. */
            GAME_VAR_SET(Vars_C4, post_input_event, (uint8_t)((fixture->label_case>>2)&1));
            GAME_VAR_SET(Vars_C4, scene_pose_entry, (uint8_t)(fixture->label_case%5));GAME_VAR_SET(Vars_C4, menu_transition_flag, 0);
            snprintf(fixture->path,sizeof fixture->path,"%s.label.%u",fixture->prefix,fixture->label_case);
            fixture->capture=(NativeFrameCapture){.replay=&fixture->clock,.prefix=fixture->path,
                .iteration=game->update_iterations,.count=1};
        }
        if(fixture->capture.prefix)
            native_frame_capture(game,boundary,saved_tick,&fixture->capture);
        if(boundary==NATIVE_FRAME_BODY_END && fixture->capture.complete)
            printf("{\"label_body\":%u,\"before_tick\":%u,\"after_tick\":%u,\"saved_tick\":%u,\"return_owner\":%u,\"input_byte\":%u,\"detail_mode\":%u,\"position_bias\":%d,\"label_row\":%u}\n",
                fixture->label_case,fixture->capture.before_tick,fixture->capture.after_tick,
                fixture->capture.saved_tick,game->completed_input_return.owner,game->completed_input_return.value,
                GAME_VAR_GET(Vars_C4, context_state),GAME_VAR_GET_AS(s32, Vars_C4, position_bias),GAME_VAR_GET(Vars_C4, hud_line_index));
        return;
    }
    if(fixture->debug_sampling) {
        if(boundary==NATIVE_FRAME_BODY_BEGIN) {
            /* Controlled debug selection after ordinary startup; retain
             * normal page, update counter and flight drawing order. */
            GAME_VAR_SET(Vars_C4, update_tail_condition, 1);GAME_VAR_SET(Vars_C4, update_tail_condition_01, (uint8_t)(fixture->debug_case&1));
            snprintf(fixture->path,sizeof fixture->path,"%s.debug.%u",fixture->prefix,fixture->debug_case);
            fixture->capture=(NativeFrameCapture){.replay=&fixture->clock,.prefix=fixture->path,
                .iteration=game->update_iterations,.count=1};
        }
        if(fixture->capture.prefix)
            native_frame_capture(game,boundary,saved_tick,&fixture->capture);
        if(boundary==NATIVE_FRAME_BODY_END && fixture->capture.complete)
            printf("{\"debug_body\":%u,\"before_tick\":%u,\"after_tick\":%u,\"saved_tick\":%u,\"return_owner\":%u,\"input_byte\":%u}\n",
                fixture->debug_case,fixture->capture.before_tick,fixture->capture.after_tick,
                fixture->capture.saved_tick,game->completed_input_return.owner,game->completed_input_return.value);
        return;
    }
    if(fixture->hud_sampling) {
        if(boundary==NATIVE_FRAME_BODY_BEGIN && (saved_tick&31)!=8) {
            snprintf(fixture->path,sizeof fixture->path,"%s.hud.%u",fixture->prefix,fixture->hud_case);
            fixture->capture=(NativeFrameCapture){.replay=&fixture->clock,.prefix=fixture->path,
                .iteration=game->update_iterations,.count=1};
        }
        if(fixture->capture.prefix)
            native_frame_capture(game,boundary,saved_tick,&fixture->capture);
        if(boundary==NATIVE_FRAME_BODY_END && fixture->capture.complete)
            printf("{\"hud_body\":%u,\"before_tick\":%u,\"after_tick\":%u,\"saved_tick\":%u,\"return_owner\":%u,\"input_byte\":%u}\n",
                fixture->hud_case,fixture->capture.before_tick,fixture->capture.after_tick,
                fixture->capture.saved_tick,game->completed_input_return.owner,game->completed_input_return.value);
        return;
    }
    if(fixture->clear_sampling) {
        if(boundary==NATIVE_FRAME_BODY_BEGIN && (saved_tick&31)==8) {
            snprintf(fixture->path,sizeof fixture->path,"%s.clear.%u",fixture->prefix,fixture->clear_case);
            fixture->capture=(NativeFrameCapture){.replay=&fixture->clock,.prefix=fixture->path,
                .iteration=game->update_iterations,.count=1};
        }
        if(fixture->capture.prefix)
            native_frame_capture(game,boundary,saved_tick,&fixture->capture);
        if(boundary==NATIVE_FRAME_BODY_END && fixture->capture.complete)
            printf("{\"clear_body\":%u,\"before_tick\":%u,\"after_tick\":%u,\"saved_tick\":%u,\"return_owner\":%u,\"input_byte\":%u}\n",
                fixture->clear_case,fixture->capture.before_tick,fixture->capture.after_tick,
                fixture->capture.saved_tick,game->completed_input_return.owner,game->completed_input_return.value);
        return;
    }
    if(fixture->message_sampling) {
        native_frame_capture(game,boundary,saved_tick,&fixture->capture);
        if(boundary==NATIVE_FRAME_BODY_END && fixture->capture.complete)
            printf("{\"message_body\":%u,\"before_tick\":%u,\"after_tick\":%u,\"saved_tick\":%u,\"assigned\":%s,\"input_byte\":%u}\n",
                fixture->message_case,fixture->capture.before_tick,fixture->capture.after_tick,
                fixture->capture.saved_tick,(game->completed_input_return.owner==NATIVE_INPUT_RETURN_MESSAGE)?"true":"false",game->completed_input_return.value);
        return;
    }
    if(boundary==NATIVE_FRAME_BODY_BEGIN && (!fixture->capture.begun)) {
        int16_t timer=-1;
        for(unsigned i=0;i<10;++i) {
            const gaddr record=0xc45c72u+128*i;
            if(GAME_GET(Shape_b0_l0_l4_and_5_more_9fd2a3, record, w26)&1) timer=GAME_GET_AS(s16, Shape_b0_l0_l4_and_5_more_9fd2a3, record, w28);
        }
        const int launch=GAME_VAR_GET(Vars_C4, mission_flags_a)!=0;
        const int expiry=timer==1;
        if((launch || expiry) && fixture->captures<4) {
            snprintf(fixture->path,sizeof fixture->path,"%s.%u",fixture->prefix,fixture->captures);
            fixture->capture=(NativeFrameCapture){.replay=&fixture->clock,.prefix=fixture->path,
                .iteration=game->update_iterations,.count=1};
            fixture->launches+=launch;fixture->expiry+=expiry;
        }
    }
    if(!fixture->capture.prefix || fixture->capture.complete) return;
    native_frame_capture(game,boundary,saved_tick,&fixture->capture);
    if(fixture->capture.complete) {
        printf("{\"capture\":%u,\"before_tick\":%u,\"after_tick\":%u,\"saved_tick\":%u}\n",
            fixture->captures,fixture->capture.before_tick,fixture->capture.after_tick,fixture->capture.saved_tick);
        ++fixture->captures;
    }
}
int main(int argc,char **argv) {
    if(argc!=4) return 1;
    setvbuf(stdout,NULL,_IONBF,0);
    NativeFrontend *game=calloc(1,sizeof *game);char error[256];int result=1;
    CountermeasureFixture fixture={.prefix=argv[3]};
    if(!game) return 1;
    if(!native_frontend_open(game,argv[1],argv[2],error,sizeof error)) {fprintf(stderr,"%s\n",error);goto done;}
    game->observe_frame=observe;game->frame_context=&fixture;
    const unsigned times[]={1800,3000,4100,5000,5400,6200,6900};
    const int keys[]={32,50,13,50,49,'F','C'};
    while(game->ticks<7800) {
        for(unsigned i=0;i<sizeof times/sizeof times[0];++i) {
            if(game->ticks==times[i]) native_frontend_event(game,keys[i],1);
            if(game->ticks==times[i]+2) native_frontend_event(game,keys[i],0);
        }
        native_frontend_tick(game);
    }
    if(fixture.captures!=4 || fixture.launches!=2 || fixture.expiry!=2 ||
       GAME_VAR_GET(Vars_C4, mission_level_a)!=15 || GAME_VAR_GET(Vars_C4, mission_level_b)!=15 || GAME_VAR_GET(Vars_C1, stage_callback)!=0xc10dae) {
        fprintf(stderr,"Countermeasure integration failed: captures=%u launch=%u expiry=%u stocks=%u/%u\n",
            fixture.captures,fixture.launches,fixture.expiry,GAME_VAR_GET(Vars_C4, mission_level_a),GAME_VAR_GET(Vars_C4, mission_level_b));goto done;
    }
    /* Existing source message 6 is a controlled input after ordinary startup.
     * Capture its real final renderer and consume the returned byte in the
     * next first depleted pending command; no captured register is seeded. */
    reset_message_sequence();queue_top_level_menu_messages(NULL);GAME_VAR_SET(Vars_C4, message_state_c, 0);
    fixture.message_sampling=1;
    for(unsigned i=0;i<15;++i) {
        if(i==13) GAME_VAR_SET(Vars_C4, message_queue, 0); /* No selector preserves body carry. */
        if(i==14) GAME_VAR_SET(Vars_C4, message_state_d, 1); /* Disabled final renderer also preserves. */
        fixture.message_case=i;
        snprintf(fixture.path,sizeof fixture.path,"%s.message.%u",fixture.prefix,i);
        fixture.capture=(NativeFrameCapture){.replay=&fixture.clock,.prefix=fixture.path,
            .iteration=game->update_iterations+1,.count=1};
        unsigned limit=game->ticks+100;
        while(!fixture.capture.complete && game->ticks<limit) native_frontend_tick(game);
        if(!fixture.capture.complete || (game->completed_input_return.owner==NATIVE_INPUT_RETURN_MESSAGE)!=(i<13) ||
           (i<12 && !pending_input(game,&fixture,24+i))) {
            fprintf(stderr,"Message carry integration failed at case %u\n",i);goto done;
        }
    }
    GAME_VAR_SET(Vars_C4, message_state_d, 0);
    fixture.message_sampling=0;
    fixture.clear_sampling=1;
    for(unsigned i=0;i<12;++i) {
        fixture.clear_case=i;fixture.capture=(NativeFrameCapture){0};
        /* Let the original counter reach its periodic clear; do not seed
         * UPDATE_TICK or import any original capture into native gameplay. */
        GAME_VAR_SET(Vars_C4, recorder_mode, 0);
        unsigned limit=game->ticks+200;
        while(!fixture.capture.complete && game->ticks<limit) native_frontend_tick(game);
        if(!fixture.capture.complete || game->completed_input_return.owner!=NATIVE_INPUT_RETURN_PAGE_CLEAR ||
           game->completed_input_return.value || !pending_input(game,&fixture,36+i)) {
            fprintf(stderr,"Page clear carry integration failed at case %u\n",i);goto done;
        }
    }
    fixture.clear_sampling=0;
    fixture.hud_sampling=1;
    for(unsigned i=0;i<12;++i) {
        fixture.hud_case=i;fixture.capture=(NativeFrameCapture){0};
        GAME_VAR_SET(Vars_C4, recorder_mode, 0);
        unsigned limit=game->ticks+100;
        while(!fixture.capture.complete && game->ticks<limit) native_frontend_tick(game);
        if(!fixture.capture.complete ||
           (game->completed_input_return.owner!=NATIVE_INPUT_RETURN_HUD_BAR &&
            game->completed_input_return.owner!=NATIVE_INPUT_RETURN_HUD_TEXT &&
            game->completed_input_return.owner!=NATIVE_INPUT_RETURN_REDRAW) ||
           !pending_input(game,&fixture,48+i)) {
            fprintf(stderr,"HUD carry integration failed at case %u\n",i);goto done;
        }
    }
    fixture.hud_sampling=0;
    const uint8_t previous_debug=GAME_VAR_GET(Vars_C4, update_tail_condition),previous_fields=GAME_VAR_GET(Vars_C4, update_tail_condition_01);
    fixture.debug_sampling=1;
    for(unsigned i=0;i<12;++i) {
        fixture.debug_case=i;fixture.capture=(NativeFrameCapture){0};
        GAME_VAR_SET(Vars_C4, recorder_mode, 0);
        unsigned limit=game->ticks+100;
        while(!fixture.capture.complete && game->ticks<limit) native_frontend_tick(game);
        if(!fixture.capture.complete || game->completed_input_return.owner!=NATIVE_INPUT_RETURN_DEBUG_TEXT ||
           !pending_input(game,&fixture,60+i)) {
            fprintf(stderr,"Debug text carry integration failed at case %u\n",i);goto done;
        }
    }
    fixture.debug_sampling=0;
    GAME_VAR_SET(Vars_C4, update_tail_condition, previous_debug);GAME_VAR_SET(Vars_C4, update_tail_condition_01, previous_fields);
    const uint8_t previous_map=GAME_VAR_GET(Vars_C4, context_select),previous_grid=GAME_VAR_GET(Vars_C4, pause_a),
        previous_detail=GAME_VAR_GET(Vars_C4, context_state),previous_detail_count=GAME_VAR_GET(Vars_C4, origin_detail_counter),previous_gate=GAME_VAR_GET(Vars_C4, post_input_event),
        previous_row=GAME_VAR_GET(Vars_C4, scene_pose_entry),previous_blink=GAME_VAR_GET(Vars_C4, menu_transition_flag);
    uint32_t previous_observer[6];
    const uint32_t previous_player_y=GAME_GET_AS(u32, ControlRecord, CONTROL_RECORDS, position_y),previous_player_height=GAME_GET_AS(u32, ControlRecord, CONTROL_RECORDS, height);
    for(unsigned i=0;i<6;++i) previous_observer[i]=GAME_GET_OFF(u32, Observer, OBSERVER, offset_x, 4*i);
    fixture.label_sampling=1;
    for(unsigned i=0;i<12;++i) {
        fixture.label_case=i;fixture.capture=(NativeFrameCapture){0};
        GAME_VAR_SET(Vars_C4, recorder_mode, 0);
        unsigned limit=game->ticks+100;
        while(!fixture.capture.complete && game->ticks<limit) native_frontend_tick(game);
        if(!fixture.capture.complete ||
           (game->completed_input_return.owner!=NATIVE_INPUT_RETURN_SCENE_LABEL &&
            game->completed_input_return.owner!=NATIVE_INPUT_RETURN_HUD_TEXT) ||
           !pending_input(game,&fixture,72+i)) {
            fprintf(stderr,"Scene-label carry integration failed at case %u\n",i);goto done;
        }
    }
    fixture.label_sampling=0;
    GAME_VAR_SET(Vars_C4, context_select, previous_map);GAME_VAR_SET(Vars_C4, pause_a, previous_grid);
    GAME_VAR_SET(Vars_C4, context_state, previous_detail);GAME_VAR_SET(Vars_C4, post_input_event, previous_gate);
    GAME_VAR_SET(Vars_C4, origin_detail_counter, previous_detail_count);
    GAME_VAR_SET(Vars_C4, scene_pose_entry, previous_row);GAME_VAR_SET(Vars_C4, menu_transition_flag, previous_blink);
    for(unsigned i=0;i<6;++i) GAME_SET_OFF(u32, Observer, OBSERVER, offset_x, 4*i, previous_observer[i]);
    GAME_SET(ControlRecord, CONTROL_RECORDS, position_y, previous_player_y);GAME_SET(ControlRecord, CONTROL_RECORDS, height, previous_player_height);
    for(unsigned i=0;i<24;++i) if(!pending_input(game,&fixture,i)) goto done;
    for(unsigned i=0;i<2;++i) if(!fd_input(game,&fixture,i)) goto done;
    for(unsigned i=0;i<4;++i) if(!collision_parent(game,&fixture,i)) goto done;
    /* Marker frames get their own ordinary disk/key startup, independent of
     * the preceding controlled map views and collision parent state. */
    native_frontend_close(game);memset(game,0,sizeof *game);
    if(!native_frontend_open(game,argv[1],argv[2],error,sizeof error)) {fprintf(stderr,"%s\n",error);goto done;}
    while(game->ticks<7800) {
        for(unsigned i=0;i<5;++i) {
            if(game->ticks==times[i]) native_frontend_event(game,keys[i],1);
            if(game->ticks==times[i]+2) native_frontend_event(game,keys[i],0);
        }
        native_frontend_tick(game);
    }
    fixture.capture=(NativeFrameCapture){0};fixture.marker_sampling=1;
    game->observe_frame=observe;game->frame_context=&fixture;
    for(unsigned i=0;i<12;++i) {
        fixture.marker_case=i;fixture.capture=(NativeFrameCapture){0};
        GAME_VAR_SET(Vars_C4, recorder_mode, 0);
        unsigned limit=game->ticks+100;
        while(!fixture.capture.complete && game->ticks<limit) native_frontend_tick(game);
        if(!fixture.capture.complete || game->completed_input_return.owner!=NATIVE_INPUT_RETURN_HUD_LINE ||
           !pending_input(game,&fixture,84+i)) {
            fprintf(stderr,"Marker-line carry integration failed at case %u: span=%d row=%d bars=%u/%u/%u/%u map=%u hud=%u\n",i,
                GAME_VAR_GET(Vars_C4, span_origin_y),GAME_VAR_GET(Vars_C4, redraw_state_word),GAME_VAR_GET(Vars_C4, bar_redraws_a),GAME_VAR_GET(Vars_C4, bar_redraws_b),
                GAME_VAR_GET(Vars_C4, bar_redraws_c),GAME_VAR_GET(Vars_C4, bar_redraws_e),GAME_VAR_GET(Vars_C4, context_select),GAME_VAR_GET(Vars_C4, redraw_first));goto done;
        }
    }
    fixture.marker_sampling=0;
    fixture.grid_sampling=1;
    for(unsigned i=0;i<12;++i) {
        fixture.grid_case=i;fixture.capture=(NativeFrameCapture){0};
        GAME_VAR_SET(Vars_C4, recorder_mode, 0);
        unsigned limit=game->ticks+100;
        while(!fixture.capture.complete && game->ticks<limit) native_frontend_tick(game);
        if(!fixture.capture.complete || game->completed_input_return.owner!=NATIVE_INPUT_RETURN_GRID_MARKER ||
           !pending_input(game,&fixture,96+i)) {
            fprintf(stderr,"Grid-marker carry integration failed at case %u: owner=%u grid=%u map=%u detail=%u\n",i,
                game->completed_input_return.owner,GAME_VAR_GET(Vars_C4, pause_a),GAME_VAR_GET(Vars_C4, context_select),GAME_VAR_GET(Vars_C4, context_state));goto done;
        }
    }
    fixture.grid_sampling=0;
    fixture.cleanup_sampling=1;
    for(unsigned i=0;i<96;++i) {
        fixture.cleanup_case=i;fixture.capture=(NativeFrameCapture){0};
        GAME_VAR_SET(Vars_C4, recorder_mode, 0);
        unsigned limit=game->ticks+100;
        while(!fixture.capture.complete && game->ticks<limit) native_frontend_tick(game);
        /* A context request can stop flight updates. The viewport stage and
         * idle body preserve the real preceding input output. */
        if(!fixture.capture.complete || (i<84?game->completed_input_return.owner!=NATIVE_INPUT_RETURN_VIEW_KEY:
                game->completed_input_return.owner==NATIVE_INPUT_RETURN_UNKNOWN) ||
           (GAME_VAR_GET(Vars_C4, post_input_aux) && GAME_VAR_GET(Vars_C4, target_record)) || (i>=12 && !interposed_input(game,&fixture,i-12)) ||
           !pending_input(game,&fixture,108+i)) {
            fprintf(stderr,"Selection-cleanup carry integration failed at case %u: owner=%u target=%u\n",
                i,game->completed_input_return.owner,GAME_VAR_GET(Vars_C4, target_record));goto done;
        }
    }
    /* Consume idle output directly, without an intervening command assigning
     * a new result. The preceding recorder parent supplies the actual output;
     * only source viewport-stage gates are controlled in this fixture. */
    for(unsigned i=96;i<108;++i) {
        fixture.cleanup_case=i;fixture.capture=(NativeFrameCapture){0};
        GAME_VAR_SET(Vars_C4, recorder_mode, 0);GAME_VAR_SET(Vars_C1, stage_callback, ROUTINE_VIEWPORT_CHANGE);
        GAME_VAR_SET(Vars_C4, viewport_mode, 0);GAME_VAR_SET(Vars_C4, viewport_target, 15);
        unsigned limit=game->ticks+100;
        while(!fixture.capture.complete && game->ticks<limit) native_frontend_tick(game);
        if(!fixture.capture.complete || GAME_VAR_GET(Vars_C4, post_input_aux) ||
           game->completed_input_return.owner==NATIVE_INPUT_RETURN_UNKNOWN ||
           !pending_input(game,&fixture,108+i)) {
            fprintf(stderr,"Idle input preservation failed at case %u: owner=%u active=%u\n",
                i,game->completed_input_return.owner,GAME_VAR_GET(Vars_C4, post_input_aux));goto done;
        }
    }
    /* Each callback inherits a real preceding recorder output. These source
     * conditions exercise wait, publication, reset and clock branches only
     * in the validation entry; no output value/owner is supplied. */
    for(unsigned i=108;i<156;++i) {
        const unsigned family=(i-108)/12,variant=(i-108)%12;
        fixture.cleanup_case=i;fixture.capture=(NativeFrameCapture){0};
        GAME_VAR_SET(Vars_C4, recorder_mode, 0);GAME_VAR_SET(Vars_C4, post_input_aux, 0);
        GAME_VAR_SET(Vars_C4, key_taken, 0);GAME_VAR_SET(Vars_C4, sequence_phase, 0);
        GAME_VAR_SET(Vars_C1, stage_callback, (gaddr[]){0xc10ab2,0xc10ae6,0xc10c08,0xc11a50}[family]);
        if(family==0) GAME_VAR_SET(Vars_C4, post_input_countdown, (variant&1)?1:0);
        else if(family==1) GAME_VAR_SET(Vars_C4, command_enable_gate, (variant&1)?1:0);
        else if(family==2) {
            GAME_VAR_SET(Vars_C4, context_select, variant%3!=0);
            GAME_VAR_SET(Vars_C4, post_input_event, variant%3==2?0xff:0);
        } else {
            GAME_VAR_SET(Vars_C4, post_input_event, variant%3==0?0xff:0);
            GAME_VAR_SET(Vars_C4, context_state, variant%3==1?6:0);
            GAME_VAR_SET(Vars_C4, menu_time_pending, variant&1?0xffffffffu:0);
            GAME_VAR_SET(Vars_C4, menu_time_optional, variant&1?1:0);
        }
        unsigned limit=game->ticks+100;
        while(!fixture.capture.complete && game->ticks<limit) native_frontend_tick(game);
        if(!fixture.capture.complete || !fixture.idle_stage.complete || GAME_VAR_GET(Vars_C4, post_input_aux) ||
           game->completed_input_return.owner==NATIVE_INPUT_RETURN_UNKNOWN ||
           !pending_input(game,&fixture,108+i)) {
            fprintf(stderr,"Setup stage input preservation failed at case %u: owner=%u stage=%06X\n",
                i,game->completed_input_return.owner,fixture.setup_stage);goto done;
        }
    }
    /* Childless postflight callbacks retain the preceding input result.
     * Negative player phase lets C11958's own sequence tests run without
     * C0F5F8's earlier positive-player phase selector replacing the callback. */
    static const gaddr postflight_stages[]={0xc11872,0xc118e6,0xc118fc,0xc11934,
        0xc11958,0xc119d4,0xc1104c,0xc0f946,0xc0f974};
    for(unsigned i=156;i<264;++i) {
        const unsigned family=(i-156)/12,variant=(i-156)%12;
        fixture.cleanup_case=i;fixture.capture=(NativeFrameCapture){0};
        GAME_VAR_SET(Vars_C4, recorder_mode, 0);GAME_VAR_SET(Vars_C4, post_input_aux, 0);GAME_VAR_SET(Vars_C4, key_taken, 0);
        GAME_VAR_SET(Vars_C4, player_phase, 0xf0);GAME_VAR_SET(Vars_C4, sequence_phase, 0);
        GAME_VAR_SET(Vars_C1, stage_callback, postflight_stages[family]);
        GAME_VAR_SET(Vars_C4, post_input_countdown, (variant&1)?1:0);
        if(family==1 || family==2) GAME_VAR_SET(Vars_C4, message_state_c, (variant&1)?0:0xff);
        else if(family==4) {
            GAME_VAR_SET(Vars_C4, message_state_c, variant%4==0?0xff:0);
            GAME_VAR_SET(Vars_C4, sequence_phase, (uint8_t[]){0,0xff,1,0}[variant%4]);
            GAME_VAR_SET(Vars_C4, sequence_flag, 1);
        } else if(family==5) GAME_VAR_SET(Vars_C4, context_request, (variant/2)&1);
        else if(family==7) {
            GAME_VAR_SET(Vars_C4, post_input_countdown, variant%3==2?1:0);
            GAME_VAR_SET(Vars_C4, viewport_mode, 0);GAME_VAR_SET(Vars_C4, viewport_target, variant%3==0?0:15);
        }
        unsigned limit=game->ticks+100;
        while(!fixture.capture.complete && game->ticks<limit) native_frontend_tick(game);
        if(!fixture.capture.complete || !fixture.idle_stage.complete || GAME_VAR_GET(Vars_C4, post_input_aux) ||
           fixture.setup_output.owner==NATIVE_INPUT_RETURN_UNKNOWN ||
           game->completed_input_return.owner==NATIVE_INPUT_RETURN_UNKNOWN ||
           !pending_input(game,&fixture,108+i)) {
            fprintf(stderr,"Postflight stage input preservation failed at case %u: owner=%u stage=%06X\n",
                i,fixture.setup_output.owner,fixture.setup_stage);goto done;
        }
    }
    fixture.cleanup_sampling=0;
    result=0;
done:
    if(game) {native_frontend_close(game);free(game);}return result;
}
