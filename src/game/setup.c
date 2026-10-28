/* Connected C10A24 location/aircraft selection sequence. */
#include "game/setup.h"
#include "game/clock.h"
#include "flight/flight.h"
#include "menu/menu_context_finish.h"
#include "math/matrix.h"
#include "audio/sound.h"
#include "game/globals.h"
#include "game/game_image.h"
#include "game/stages.h"
#include "menu/menu_setup.h"
#include "cockpit/cockpit.h"
#include "flight/target_heading.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct { NativeFrontend *game; uint32_t position[3]; } Setup;
static void position_result(void *context,uint32_t result[3]) {
    const Setup *setup=context;
    for(unsigned i=0;i<3;++i) result[i]=setup->position[i];
}
static int32_t child(void *context,enum MenuContextChild which) {
    Setup *setup=context;
    switch(which) {
    case MC_CANCEL: native_flight_cancel_context(setup->game); return 0;
    case MC_SMOOTH_RESET: case MC_RESTART_RESET: case MC_STAGE_RESET:
    case MC_VIEWPORT_RESET: reset_message_sequence(); return 0;
    case MC_REFRESH_VIEW: native_flight_reset_aircraft(setup->game); return 0;
    case MC_PRESET_POSITION: {
        const MenuContextHooks hooks={child,position_result,setup};
        load_menu_position_preset(&hooks); return 0;
    }
    case MC_POSITION_TRANSFORM: {
        /* C09194/C09196/C0919A supply (0,0,$E980) to C091E6. */
        int32_t position[3];
        local_to_world(player_record(),&player_record()->inverse,0,0,(int16_t)0xe980,position);
        for(unsigned i=0;i<3;++i) setup->position[i]=(uint32_t)position[i];
        return 0;
    }
    case MC_MESSAGE_TIME: case MC_STAGE_TIME: case MC_VIEWPORT_TIME: {
        const MenuContextHooks hooks={child,position_result,setup};
        read_menu_time_sample(&hooks); return 0;
    }
    case MC_TIMER_REQUEST:
        /* timer.device GetSysTime's complete seconds/microseconds result.
         * Acquisition belongs to the runner's active clock source. */
        native_clock_request(); return 0;
    case MC_EXPIRY_TONE: play_tone_2(); return 0;
    case MC_HEADING: return refresh_post_input_heading(); /* C25070 */
    case MC_STAGE_SETUP: free_all_voices(); return 0;
    case MC_STAGE_SOUND: start_sound_6(0x3f,0x78); return 0;
    case MC_STAGE_COMMAND: return filter_cockpit_message(0x4021,NULL);
    case MC_STAGE_FINISH: request_cockpit_redraw(); return 0;
    case MC_NOISE: play_noise(8); return 0; /* C17E4A */
    case MC_ENGINE: play_engine(0x300,8); return 0; /* C17CF6 */
    default: fprintf(stderr,"native setup child unavailable: %u\n",(unsigned)which); abort();
    }
}
int native_setup_stage(NativeFrontend *game,enum StageRoutine routine) {
    Setup setup={game,{0}};
    const MenuContextHooks hooks={child,position_result,&setup};
    switch(routine) {
    case STAGE_FOLLOW_MENU_SMOOTHING: follow_menu_smoothing(&hooks); return 1;
    /* These callbacks use D0/A0; C10AE6's only child is C11312's message
     * reset, which likewise preserves the inherited domain output. */
    case STAGE_QUEUE_MENU_SMOOTHING_MESSAGE: queue_menu_smoothing_message(&hooks); return NATIVE_SETUP_INPUT_PRESERVED;
    case STAGE_RESTART_MENU_SMOOTHING: restart_menu_smoothing(&hooks); return NATIVE_SETUP_INPUT_PRESERVED;
    case STAGE_RESET_MENU_SMOOTHING_VIEW: reset_menu_smoothing_view(&hooks); return 1;
    case ROUTINE_AFTER_POST_INPUT: begin_menu_context(&hooks); return NATIVE_SETUP_INPUT_PRESERVED;
    case ROUTINE_CONTEXT_STAGE: queue_menu_context_command(&hooks); return 1;
    case STAGE_FINISH_MENU_CONTEXT_MESSAGE: finish_menu_context_message(&hooks); return 1;
    case STAGE_EXPIRE_MENU_CONTEXT: expire_menu_context(&hooks); return 1;
    case STAGE_AFTER_EXPIRY: update_menu_context(&hooks); return 1;
    /* C11A26-C11A4E uses D0/D1/A0 only and calls no children. Its viewport
     * gate and message publication preserve the preceding domain output. */
    case ROUTINE_VIEWPORT_CHANGE: queue_menu_viewport_message(&hooks); return NATIVE_SETUP_INPUT_PRESERVED;
    /* C11A50 uses D0/D1, C11312 and the existing GetSysTime host boundary;
     * neither the wait nor either completion route assigns an input result. */
    case STAGE_FINISH_MENU_VIEWPORT_MESSAGE: finish_menu_viewport_message(&hooks); return NATIVE_SETUP_INPUT_PRESERVED;
    default: return 0;
    }
}
