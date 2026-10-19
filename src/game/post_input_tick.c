/* C0F5F8-C0F810: offset accounting, phase selection and one stage tick. */
#include "game/post_input_tick.h"
#include "game/fault.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"

#define TICK_PRIMARY_OFFSET    0xc45914u
#define TICK_SECONDARY_OFFSET  0xc45904u
#define TICK_TERTIARY_OFFSET   0xc45908u
#define TICK_FIXED_OFFSET      0xc45910u
#define TICK_EXTRA_OFFSET      0xc4590cu
#define TICK_OFFSET_TARGET     0xc1ab74u
#define TICK_CLOCK             0xc457c1u

static void observe(const PostInputTickHooks *hooks, enum PostInputTickPhase phase,
                    uint32_t offset, uint32_t term, gaddr routine, uint16_t countdown) {
    PostInputTickEvent event={phase,offset,term,routine,countdown};
    if(hooks->observe) hooks->observe(hooks->context,&event);
}
static void account_offset(const PostInputTickHooks *hooks) {
    uint32_t offset=native_game_image.page.c4.vars.readout_sample-native_game_image.page.c4.vars.menu_time_saved
                    -native_game_image.page.c4.vars.menu_time_total, term;
    observe(hooks,POST_TICK_OFFSET_BEGIN,offset,0,0,0);
    if(native_game_image.page.c4.vars.menu_time_pending) {
        term=native_game_image.page.c4.vars.readout_sample-native_game_image.page.c4.vars.menu_time_pending;
        offset-=term;
        observe(hooks,POST_TICK_OFFSET_SECONDARY,offset,term,0,0);
    }
    offset-=native_game_image.page.c4.vars.tick_fixed_offset;
    observe(hooks,POST_TICK_OFFSET_FIXED,offset,0,0,0);
    if(native_game_image.page.c4.vars.menu_time_optional) {
        term=native_game_image.page.c4.vars.readout_sample-native_game_image.page.c4.vars.menu_time_optional;
        offset-=term;
        observe(hooks,POST_TICK_OFFSET_EXTRA,offset,term,0,0);
    }
    /* The stored long is tested as signed; all preceding arithmetic wraps.
     * Source C0F69A uses hexadecimal $4650 (18,000), not decimal 4,650. */
    if((int32_t)offset<0 || (int32_t)offset>=0x4650) {
        native_game_image.page.c4.vars.error_code = 0x3f;
        fault_hook();
    } else {
        gaddr target=native_game_image.page.c1.vars.mode_table;
        observe(hooks,POST_TICK_OFFSET_ACCEPTED,offset,0,0,0);
        GAME_REF(Shape_l8, target)->l8 = GAME_REF(Shape_l8, target)->l8+offset;
        native_game_image.page.c4.vars.mode_table_changed = 1;
    }
    native_game_image.page.c4.vars.menu_time_saved = 0;
}
static void select_phase(const PostInputTickHooks *hooks) {
    uint8_t phase=native_game_image.page.c4.vars.sequence_phase;
    if(((int8_t)native_game_image.page.c4.vars.player_phase)>=0) {
        if(phase==0xff) {
            observe(hooks,POST_TICK_PHASE_RESET,0,0,0,0);
            native_game_image.page.c4.vars.sequence_phase = 0; native_game_image.page.c4.vars.sequence_flag = 0;
            native_game_image.page.c1.vars.stage_callback = ROUTINE_END_SEQUENCE;
        } else if(phase==1) {
            native_game_image.page.c4.vars.sequence_phase = 0;
            if(native_game_image.page.c4.vars.context_request) native_game_image.page.c4.vars.sequence_flag = 1;
            native_game_image.page.c4.vars.post_input_event = 1; native_game_image.page.c4.vars.post_input_countdown = 3;
            observe(hooks,POST_TICK_PHASE_RESET,0,0,0,0);
            native_game_image.page.c4.vars.post_input_aux = 0; native_game_image.page.c4.vars.viewport_target = 0;
            native_game_image.page.c1.vars.stage_callback = ROUTINE_AWAIT_VIEWPORT;
        } else if(phase==2) {
            observe(hooks,POST_TICK_PHASE_RESET,0,0,0,0);
            native_game_image.page.c4.vars.sequence_flag = 0;
            if(native_game_image.page.c4.vars.sequence_step<0) {
                native_game_image.page.c4.vars.player_phase = 0xf0; native_game_image.page.c4.vars.sequence_phase = 0;
                observe(hooks,POST_TICK_PHASE_START,0,0,0,0);
                native_game_image.page.c4.vars.context_gate = 1; native_game_image.page.c4.vars.post_input_event = 1;
                native_game_image.page.c4.vars.post_input_countdown = 6; native_game_image.page.c1.vars.stage_callback = 0xc1104cu;
            }
        }
    } else if(phase==3) {
        /* MOVEQ zero occurs even when the signed step blocks this route. */
        observe(hooks,POST_TICK_PHASE_RESET,0,0,0,0);
        native_game_image.page.c4.vars.sequence_flag = 0;
        if(native_game_image.page.c4.vars.sequence_step<0) {
            native_game_image.page.c4.vars.sequence_phase = 0;
            native_game_image.page.c4.vars.post_input_countdown = native_game_image.page.c4.vars.phase_word;
            native_game_image.page.c1.vars.stage_callback = 0xc11078u;
        }
    }
}
void run_post_input_tick(const PostInputTickHooks *hooks) {
    uint16_t countdown;
    gaddr routine;
    if(!hooks || !hooks->consume) abort();
    if(((int8_t)native_game_image.page.c4.vars.attempts_left)>=0 && ((int8_t)native_game_image.page.c4.vars.mode_select)>0) {
        if(native_game_image.page.c4.vars.sequence_phase && !native_game_image.page.c4.vars.schedule_blocked
            && native_game_image.page.c4.vars.sequence_step<0 && native_game_image.page.c4.vars.menu_time_saved)
            account_offset(hooks);
        select_phase(hooks);
    }
    if(native_game_image.page.c4.vars.sequence_step>=0)
        native_game_image.page.c4.vars.sequence_step = (uint8_t)(((uint8_t)native_game_image.page.c4.vars.sequence_step)-1u);
    native_game_image.page.c4.vars.tick_clock = (uint8_t)(native_game_image.page.c4.vars.tick_clock+1u);
    countdown=native_game_image.page.c4.vars.post_input_countdown;
    native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(countdown-1u);
    routine=native_game_image.page.c1.vars.stage_callback;
    observe(hooks,POST_TICK_DISPATCH,0,0,routine,countdown);
    hooks->consume(hooks->context,routine);
    /* The child owns any changes it made; only this final byte is cleared. */
    native_game_image.page.c4.vars.key_taken = 0;
}
