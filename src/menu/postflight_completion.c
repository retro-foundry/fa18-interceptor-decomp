/* Complete C11788-C119D4, C1104C and C0F946/C0F974 callback owners. */
#include "menu/postflight_completion.h"
#include "game/globals.h"
#include "game/stages.h"
#include "world/scene_setup.h"
#include "render/render_buffers.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
static void consume(const PostflightCompletionHooks *h,enum PostflightCompletionChild child) {
    if(h && h->consume) { h->consume(h->context,child); return; }
    switch(child) {
    case PFC_RESET_SCENE: case PFC_RESTART_SCENE: place_scene_root(); return;
    case PFC_CLEAR_RENDER: clear_render_buffers(); return;
    case PFC_VIEW_ZERO: start_view_mode_zero(0); return;
    case PFC_LOAD_TABLE: load_long_table(((uint8_t *)&native_game_image.page.c0.vars.max_y_2de)); return;
    }
    abort();
}
static uint16_t read_word(const PostflightCompletionHooks *h,const uint8_t *a) {
    uint16_t v=*(const GameWord *)a; return v;
}
static void word(const PostflightCompletionHooks *h,uint8_t *a,uint16_t v) { *(GameWord *)a = v; }
static void callback(const PostflightCompletionHooks *h,enum StageRoutine entry,int lea) {
    native_game_image.page.c1.vars.stage_callback = entry;
}
static int expired(const PostflightCompletionHooks *h) {
    uint16_t v=((uint16_t)native_game_image.page.c4.vars.post_input_countdown); return (int16_t)v<0;
}
static int message_finished(const PostflightCompletionHooks *h) {
    uint8_t v=((uint8_t)native_game_image.page.c4.vars.message_state_c); return (int8_t)v<0;
}
static uint16_t mask(const PostflightCompletionHooks *h,uint8_t *address,uint16_t v,uint16_t bits,int set) {
    v=set?(uint16_t)(v|bits):(uint16_t)(v&bits);
    word(h,address,v); return v;
}
static void reset_message_flags(const PostflightCompletionHooks *h,enum StageRoutine next) {
    uint16_t v=((uint16_t)native_game_image.page.c4.vars.u58CC.cockpit_flags);
    v=mask(h,GAME_PTR(uint8_t,COCKPIT_FLAGS),v,0xffbf,0); mask(h,GAME_PTR(uint8_t,COCKPIT_FLAGS),v,0x9fff,0);
    native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(0x64); callback(h,next,1);
}
void advance_postflight_completion(const PostflightCompletionHooks *h) {
    uint8_t selected=((uint8_t)native_game_image.page.c4.vars.context_select),v; uint16_t flags;

    if(!selected) {
        v=((uint8_t)native_game_image.page.c4.vars.player_flags_a);
        if(v) { selected=native_game_image.page.c4.vars.context_select; if(!selected) return; }
    } else { selected=native_game_image.page.c4.vars.context_select; if(!selected) return; }
    if(selected) { flags=((uint16_t)native_game_image.page.c4.vars.control_records); if(flags&0x400) return; }
    flags=((uint16_t)native_game_image.page.c4.vars.u58CC.cockpit_flags); flags=mask(h,GAME_PTR(uint8_t,COCKPIT_FLAGS),flags,0x9fff,0);
    mask(h,GAME_PTR(uint8_t,COCKPIT_FLAGS),flags,0xfffe,0); consume(h,PFC_RESET_SCENE);
    native_game_image.page.c4.vars.viewport_target = (uint8_t)(15); native_game_image.page.c4.vars.player_flags_e = (uint8_t)(0);
    flags=read_word(h,GAME_PTR(uint8_t,PLAYER_STATUS_D4)); mask(h,GAME_PTR(uint8_t,PLAYER_STATUS_D4),flags,0xfbff,0);
    v=((uint8_t)native_game_image.page.c4.vars.postflight_reset_remaining); v=(uint8_t)(v-1);
    native_game_image.page.c4.vars.postflight_reset_remaining = (uint8_t)(v);
    if((int8_t)v>0) callback(h,STAGE_RESTART_POSTFLIGHT_COMPLETION,1);
    else {
        consume(h,PFC_CLEAR_RENDER); native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(5); native_game_image.page.c4.vars.post_input_aux = (uint8_t)(0);
        callback(h,STAGE_QUEUE_POSTFLIGHT_FAILURE,1);
    }
}
void restart_postflight_completion(const PostflightCompletionHooks *h) {
    uint16_t flags; uint8_t selected;
native_game_image.page.c4.vars.player_flags_b = (uint8_t)(0);
    flags=read_word(h,GAME_PTR(uint8_t,CONTROL_RECORDS+2)); mask(h,GAME_PTR(uint8_t,CONTROL_RECORDS+2),flags,2,1);
    selected=((uint8_t)native_game_image.page.c4.vars.context_select);
    if(!selected) consume(h,PFC_VIEW_ZERO);
    consume(h,PFC_RESTART_SCENE); native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(5); callback(h,STAGE_EXPIRE_POSTFLIGHT_COMPLETION,1);
}
void expire_postflight_completion(const PostflightCompletionHooks *h) {
    uint16_t flags;
    if(!expired(h)) return;
    flags=((uint16_t)native_game_image.page.c4.vars.u58CC.cockpit_flags); mask(h,GAME_PTR(uint8_t,COCKPIT_FLAGS),flags,0x40,1);
    native_game_image.page.c4.vars.fire_state = (uint8_t)(0xfe); callback(h,STAGE_AFTER_EXPIRY,0);
}
void queue_postflight_failure(const PostflightCompletionHooks *h) {
    uint8_t input;
    if(!expired(h)) return;
    consume(h,PFC_LOAD_TABLE); input=((uint8_t)native_game_image.page.c4.vars.postflight_failure_input);
native_game_image.page.c4.vars.u574A.words[0] = (uint16_t)(input==0x10?0x62:0x63);
    native_game_image.page.c4.vars.sequence_flag = (uint8_t)(0); callback(h,ROUTINE_FAILURE_STATUS_GATE,1);
}
void end_postflight_message(const PostflightCompletionHooks *h) {
    if(message_finished(h)) callback(h,ROUTINE_END_SEQUENCE,0);
}
void follow_postflight_message(const PostflightCompletionHooks *h) {
    if(message_finished(h)) reset_message_flags(h,STAGE_CLEAR_POSTFLIGHT_PHASE);
}
void clear_postflight_phase(const PostflightCompletionHooks *h) {
    if(!expired(h)) return;
native_game_image.page.c4.vars.sequence_phase = (uint8_t)(0); native_game_image.page.c4.vars.player_phase = (uint8_t)(0); callback(h,ROUTINE_END_SEQUENCE,0);
}
void follow_postflight_message_or_phase(const PostflightCompletionHooks *h) {
    uint8_t phase;
    if(message_finished(h)) { reset_message_flags(h,ROUTINE_RESTART_SEQUENCE); return; }
    phase=((uint8_t)native_game_image.page.c4.vars.sequence_phase);
    if(phase==0xff) {
native_game_image.page.c4.vars.sequence_phase = (uint8_t)(0); native_game_image.page.c4.vars.sequence_flag = (uint8_t)(0); callback(h,ROUTINE_END_SEQUENCE,0); return;
    }
    phase=((uint8_t)native_game_image.page.c4.vars.sequence_phase);
    if((uint8_t)(phase-1)) return;
    native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(0xffff); callback(h,ROUTINE_RESTART_SEQUENCE,1);
}
void restart_postflight_after_countdown(const PostflightCompletionHooks *h) {
    uint8_t requested;
    if(!expired(h)) return;
native_game_image.page.c4.vars.sequence_phase = (uint8_t)(0); native_game_image.page.c4.vars.player_phase = (uint8_t)(0);
    requested=native_game_image.page.c4.vars.context_request;
    if(requested) native_game_image.page.c4.vars.sequence_flag = (uint8_t)(1);
    native_game_image.page.c4.vars.post_input_event = (uint8_t)(1); native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(3);
native_game_image.page.c4.vars.post_input_aux = (uint8_t)(0); native_game_image.page.c4.vars.viewport_target = (uint8_t)(0); callback(h,ROUTINE_AWAIT_VIEWPORT,0);
}
void queue_postflight_end(const PostflightCompletionHooks *h) {
    if(!expired(h)) return;
native_game_image.page.c4.vars.post_input_aux = (uint8_t)(0); native_game_image.page.c4.vars.u574A.words[0] = (uint16_t)(14);
    native_game_image.page.c4.vars.message_state_c = (uint8_t)(0); callback(h,STAGE_FOLLOW_POSTFLIGHT_MESSAGE,0);
}
void await_postflight_viewport(const PostflightCompletionHooks *h) {
    uint8_t mode,target;
    if(!expired(h)) return;
    mode=((uint8_t)native_game_image.page.c4.vars.viewport_mode); target=native_game_image.page.c4.vars.viewport_target;
if(mode!=target) return;
    native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(2); callback(h,ROUTINE_VIEWPORT_READY,1);
}
void mark_postflight_viewport_ready(const PostflightCompletionHooks *h) {
    if(!expired(h)) return;
    native_game_image.page.c4.vars.post_input_aux = (uint8_t)(1); callback(h,ROUTINE_AFTER_VIEWPORT,1);
}
