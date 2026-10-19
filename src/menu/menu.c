/* Native menu composition: C1AD74 -> C1BC72/C1BD78 -> C0FCB4.
 * C1017E publishes available missions; C24E8A formats the pilot log.
 * No source instruction, CPU adapter or device register is executed. */
#include "menu/menu.h"
#include "render/viewport.h"
#include "game/fault.h"
#include "game/globals.h"
#include "input/command_selection.h"
#include "input/command_publication.h"
#include "game/context_publication.h"
#include "input/context_commands.h"
#include "audio/sound.h"
#include "input/indexed_commands.h"
#include "menu/menu_transition.h"
#include "menu/menu_cold.h"
#include "cockpit/numbers.h"
#include "game/stages.h"
#include "input/flight_commands.h"
#include "input/player_input.h"
#include "input/command_dispatch.h"
#include "render/view.h"
#include "math/matrix.h"
#include "cockpit/cockpit.h"
#include "game/messages.h"
#include "platform/host_keys.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <stdlib.h>
#include "game/game_image.h"

void native_menu_initialize(void) {
    /* C0EE5C uses half of available memory, capped at $1E848, then /16.
     * Host storage can satisfy the cap. C09266 initializes playback cursors.
     * These are ordinary host buffers, not captured recorder contents. */
    const unsigned capacity=0x1e848u>>4;
    native_game_image.page.c4.vars.recorder_start = 0x20000; native_game_image.page.c4.vars.recorder_size = capacity;
    native_game_image.page.c4.vars.recorder_words = 0x28000;
    native_game_image.page.c4.vars.recorder_cursor = native_game_image.page.c4.vars.recorder_start;
    native_game_image.page.c4.vars.recorder_word_cursor = native_game_image.page.c4.vars.recorder_words;
    native_game_image.page.c4.vars.playback_bytes = native_game_image.page.c4.vars.recorder_start;
    native_game_image.page.c4.vars.playback_words = native_game_image.page.c4.vars.recorder_words+4;
    /* Source startup's command mode gate permits indexed menu selection. */
    native_game_image.page.c4.vars.command_mode_gate = 1;
}
static uint32_t mode_changed(void *context) {
    (void)context;
    play_status_tone(); /* C3318E, including its TONE_MUTE/source voice gates. */
    return 2; /* C3318E publishes tone kind 2 in D0 before its mute gates. */
}
unsigned native_menu_selected_mode(const NativeFrontend *game) {
    (void)game; return native_game_image.page.c4.vars.mode_select;
}
static ContextCommandResult context_child(void *context,enum ContextCommandChild which,const ContextCommandInput *input) {
    (void)context;
    if(which==CONTEXT_COMMAND_LOCAL_TO_WORLD) {
        ContextCommandResult result={0};
        local_to_world(CONTROL_ADDR(input->record),CONTROL_ADDR(input->record)+RECORD_INVERSE,
            input->local[0],input->local[1],input->local[2],result.position);
        result.event=(uint32_t)result.position[0];return result;
    }
    if(which==CONTEXT_COMMAND_SET_OBSERVER) {
        set_observer_position(input->position[0],input->position[1],input->position[2]);
        /* C0915A returns the masked/negated observer X used by publication. */
        return (ContextCommandResult){((uint32_t)native_game_image.observer.value.offset_x),
            {native_game_image.observer.value.offset_x,native_game_image.observer.value.offset_y,native_game_image.observer.value.offset_z}};
    }
    /* Both source call sites invoke C0F4A6; map entry uses the same owner
     * as the already-connected request command. */
    if(which==CONTEXT_COMMAND_REQUEST_VOICES || which==CONTEXT_COMMAND_MAP_VOICES) {
        free_voice(0); free_voice(1); free_voice(2); free_voice(3);
        return (ContextCommandResult){12,{0,0,0}};
    }
    fprintf(stderr,"native input context child unavailable: %u\n",(unsigned)which); abort();
}
static void callback_reset_child(NativeFrontend *game,enum CommandDispatchChild child) {
    /* C1C2B8 -> C06BF0 removes the PAL callback, calls the release build's
     * empty C06C02, then reinstalls it. Do not reset mouse counters/bounds. */
    switch(child) {
    case COMMAND_RESET_BEGIN: native_viewport_remove_callback(game);break;
    case COMMAND_RESET_FAULT: case COMMAND_INVALID_INPUT_FAULT: fault_hook();break;
    case COMMAND_RESET_FINISH: native_viewport_install_callback(game);break;
    default: abort();
    }
}
typedef struct {
    CommandRequest request;
    int16_t carried_event;
} NativeFlightCommand;
static FlightCommandResult flight_key_child(void *context,enum FlightCommandChild child) {
    const NativeFlightCommand *command=context;
    const CommandRequest *request=&command->request;
    switch(child) {
    case FLIGHT_EJECT_TOGGLE: {
        const ContextPublicationHooks hooks={0};
        const CommandPublicationResult publication=publish_context_toggle_command_result(
            (uint8_t)request->raw_event,BAR_E_FLAG,&hooks);
        const FlightActionOutput output=publication.queued
            ?(FlightActionOutput){.kind=FLIGHT_ACTION_QUEUE_INDEX,.queue_index=publication.translated_index}
            :(FlightActionOutput){.kind=FLIGHT_ACTION_PRESERVE};
        return (FlightCommandResult){(request->raw_event&0xffffff00u)|publication.event,
            command->carried_event,output};
    }
    case FLIGHT_Y_UP: set_stick_y(STICK_UP);break;
    case FLIGHT_Y_DOWN: set_stick_y(STICK_DOWN);break;
    case FLIGHT_Y_RELEASE: set_stick_y(0);break;
    /* Historical child names: C1B558 supplies $08; C1B55C supplies $04. */
    case FLIGHT_X_RIGHT: set_stick_x(STICK_LEFT);break;
    case FLIGHT_X_LEFT: set_stick_x(STICK_RIGHT);break;
    case FLIGHT_X_RELEASE: set_stick_x(0);break;
    case FLIGHT_THROTTLE_RELEASE: case FLIGHT_THROTTLE_MODE_RELEASE:
        reset_throttle_input_state();break;
    case FLIGHT_SPACE_PRESS: {
        const uint8_t selection=dispatch_space_command_effect();
        return (FlightCommandResult){.event=request->raw_event,
            .output={.kind=FLIGHT_ACTION_FIRE_SELECTION,.fire_selection=selection}};
    }
    case FLIGHT_SPACE_RELEASE: set_event_bit_and_clear_command_word_bit();break;
    case FLIGHT_THROTTLE_MODE: case FLIGHT_HOOK: case FLIGHT_WEAPON_ENABLE:
    case FLIGHT_WEAPON_MODE: case FLIGHT_GEAR: case FLIGHT_NEXT_TARGET:
    case FLIGHT_RADAR_RANGE: case FLIGHT_TARGET: case FLIGHT_ECM:
        play_status_tone_outside_context();
        return (FlightCommandResult){native_game_image.page.c4.vars.context_select?request->raw_event:2,0};
    case FLIGHT_HOOK_SOUND: case FLIGHT_WEAPON_SOUND:
        post_message((uint16_t)request->raw_event);
        return (FlightCommandResult){request->raw_event&0xffffff00u,0};
    case FLIGHT_FLARE_SOUND: case FLIGHT_CHAFF_SOUND:
        /* C25704 masks the event's low byte and preserves the word saved
         * at C1C0FC/C1C18A. These children post messages, not direct tones. */
        post_message((uint16_t)request->raw_event);
        return (FlightCommandResult){request->raw_event&0xffffff00u,command->carried_event,
            {.kind=FLIGHT_ACTION_PRESERVE}};
    case FLIGHT_FLARE_SPAWN:
        /* C1C164 -> C17F8C: SHIFT-F in mode 6 starts sound 6. */
        start_sound_6(0x1c,0x30);
        return (FlightCommandResult){.event=request->raw_event,
            .output={.kind=FLIGHT_ACTION_PRESERVE}};
    default: fprintf(stderr,"native flight key child unavailable: %u\n",(unsigned)child);abort();
    }
    return (FlightCommandResult){request->raw_event,0};
}
static void flight_arguments(void *context,enum FlightCommandPhase phase,
                             uint32_t value,uint32_t limit,gaddr address) {
    NativeFlightCommand *command=context;
    CommandRequest *arguments=&command->request;
    (void)limit;(void)address;
    if(phase==FLIGHT_SOUND_SWAP) arguments->raw_event=value;
    else if(phase==FLIGHT_SOUND_WORD)
        arguments->raw_event=(arguments->raw_event&0xffff0000u)|(uint16_t)value;
    else if(phase==FLIGHT_SOUND_CARRY) command->carried_event=(int16_t)value;
}
unsigned native_menu_raw_key(int key,int down) {
    /* Host/replay keys identify physical keys. C331CE translates raw events
     * for typed text and deliberately omits rudder and other control keys. */
    const int raw=key>=256 && key<0x40000000
        ?amiga_host_legacy_raw_key(key):amiga_host_raw_key(key);
    return raw<0?0xffu:(unsigned)raw|(down?0u:0x80u);
}
void native_menu_key(NativeFrontend *game,int key,int down) {
    unsigned raw=native_menu_raw_key(key,down);
    if(raw==0xff) return;
    if(native_frontend_graphics_key(game,(uint8_t)raw)) return;
    CommandRequest request=select_keyboard_command(raw,NULL);
    uint32_t event=request.raw_event;
    if(is_indexed_command(request.action)) {
        const IndexedCommandHooks hooks={mode_changed,NULL,game};
        event=execute_indexed_command(&request,0,&hooks);
    } else if(request.action==COMMAND_SIGN_INPUT) {
        /* C1C224, same store as execute_flight_command. */
        native_game_image.page.c4.vars.sequence_phase = request.modifier?0xff:1;
    } else if(is_flight_command(request.action)) {
        NativeFlightCommand arguments={request,0};
        const FlightCommandHooks hooks={flight_key_child,flight_arguments,&arguments};
        event=execute_flight_command(&request,0,&hooks);
    } else if(is_context_command(request.action)) {
        const ContextCommandHooks hooks={context_child,NULL,game};
        event=execute_context_command(&request,&hooks);
    } else if(request.action==COMMAND_RESET_CONTEXT) {
        callback_reset_child(game,COMMAND_RESET_BEGIN);
        callback_reset_child(game,COMMAND_RESET_FAULT);
        callback_reset_child(game,COMMAND_RESET_FINISH);
        return;
    } else if(request.action!=COMMAND_QUEUE_ONLY && request.action!=COMMAND_COUNTER_WAIT && request.action!=COMMAND_FINISH_EVENT) {
        fprintf(stderr,"native key action unavailable: %u\n",(unsigned)request.action); abort();
    }
    /* C1AD72 and C1C2B6 return without queue publication. Other connected
     * action bodies flow through C1C23C, the queue publication owner. */
    if(request.action==COMMAND_COUNTER_WAIT) return;
    if(request.action==COMMAND_FINISH_EVENT) return;
    if(game->screen==NATIVE_SCENE_SETUP || game->screen==NATIVE_MODE_INTRO)
        publish_command_event((uint8_t)event,NULL);
}

typedef struct {
    NativeFrontend *game;
    NativeFlightCommand flight;
    int selection_known;
} NativeCommand;
static void prepare_action(void *context,const CommandRequest *request) {
    ((NativeCommand *)context)->flight.request=*request;
}
static void selection_value(void *context,enum CommandSelectionPhase phase,uint32_t value,uint32_t limit) {
    NativeCommand *command=context;
    (void)limit;
    if(phase==COMMAND_READ_BLOCK) {
        /* C1AE02/C1AE08 load and mask the blocked-command byte before
         * direct keys. A selected flare/chaff therefore carries low byte 0.
         * Only that byte can reach C1C23C's queue; the high byte is dead. */
        command->flight.carried_event=(int16_t)value;
        command->selection_known=1;
    }
}
static int16_t carried_selection(void *context) {
    NativeCommand *command=context;
    const CommandRequest *r=&command->flight.request;
    if(r->action==COMMAND_CHAFF || (r->action==COMMAND_FLARE && !r->modifier)) {
        const gaddr stock=r->action==COMMAND_CHAFF?MISSION_LEVEL_A:MISSION_LEVEL_B;
        /* A successful pending action saves its own event (0) before the
         * child. Once C1C23C's KEY_TAKEN gate is set, the inherited event
         * is dead: publication skips both its release test and queue writes.
         * C25704 still owns the stock message and the exit clears modifiers. */
        if(command->selection_known) return command->flight.carried_event;
        if(((int8_t)GAME_REF(Shape_b0, stock)->b0)>1) return 0;
        if(native_game_image.page.c4.vars.key_taken) return 0;
        if(command->game->completed_input_return.owner!=NATIVE_INPUT_RETURN_UNKNOWN) {
            command->flight.carried_event=command->game->completed_input_return.value;
            return command->flight.carried_event;
        }
        fputs("native input missing depleted recorder countermeasure carry\n",stderr);abort();
    }
    /* C1BCEE's inherited selection is dead to this action's RAM/queue
     * behavior. Its actual relative change is exposed separately and
     * composed with prior output below; other arms assign their selection. */
    return 0;
}
static uint32_t view_child(void *context,enum ViewCommandChild child) {
    const NativeCommand *command=context;
    if(child==VIEW_COMMAND_ZOOM_MAXIMUM) set_zoom_maximum();
    else if(child==VIEW_COMMAND_REDRAW) request_cockpit_redraw();
    else abort();
    /* C08324/C082B8 preserve the event in D0. */
    return command->flight.request.raw_event;
}
static void dispatch_child(void *context,enum CommandDispatchChild child) {
    NativeCommand *command=context;
    callback_reset_child(command->game,child);
}
static NativeInputReturn view_return(ViewActionOutput output) {
    uint8_t value;
    switch(output.kind) {
    case VIEW_ACTION_DETAIL: value=output.detail;break;
    case VIEW_ACTION_ORIGIN_LEVEL: value=output.origin_level;break;
    case VIEW_ACTION_RECORD_TYPE: value=output.record_type;break;
    case VIEW_ACTION_MODE: value=output.mode;break;
    case VIEW_ACTION_ZOOM_FLAGS: value=output.zoom_flags;break;
    default: abort();
    }
    return (NativeInputReturn){value,NATIVE_INPUT_RETURN_VIEW_ACTION};
}
static NativeInputReturn flight_return(FlightActionOutput output) {
    uint8_t value;
    switch(output.kind) {
    case FLIGHT_ACTION_HUD_MODE: value=output.hud_mode;break;
    case FLIGHT_ACTION_GEAR_GATE: value=(uint8_t)output.gear_gate;break;
    case FLIGHT_ACTION_RADAR_RANGE: value=output.radar_range;break;
    case FLIGHT_ACTION_WEAPON_BLOCK: value=output.weapon_block;break;
    case FLIGHT_ACTION_WEAPON_MODE: value=output.weapon_mode;break;
    case FLIGHT_ACTION_FIRE_SELECTION: value=output.fire_selection;break;
    case FLIGHT_ACTION_COUNTERMEASURE_EVENT: value=(uint8_t)output.countermeasure_event;break;
    case FLIGHT_ACTION_QUEUE_INDEX:
        return (NativeInputReturn){(uint8_t)output.queue_index,NATIVE_INPUT_RETURN_COMMAND_QUEUE};
    default: abort();
    }
    return (NativeInputReturn){value,NATIVE_INPUT_RETURN_FLIGHT_ACTION};
}
static NativeInputReturn indexed_return(IndexedActionOutput output,NativeInputReturn prior) {
    uint8_t value;
    switch(output.kind) {
    case INDEXED_ACTION_SELECTION: value=(uint8_t)output.selection;break;
    case INDEXED_ACTION_THROTTLE_LEVEL: value=output.throttle_level;break;
    case INDEXED_ACTION_THROTTLE_ACCUMULATOR: value=(uint8_t)output.throttle_accumulator;break;
    case INDEXED_ACTION_RECORDER_LEVEL_CHANGE:
        if(prior.owner==NATIVE_INPUT_RETURN_UNKNOWN) return prior;
        value=(uint8_t)(prior.value+(uint16_t)output.recorder_level_change);break;
    default: abort();
    }
    return (NativeInputReturn){value,NATIVE_INPUT_RETURN_INDEXED_ACTION};
}
static NativeInputReturn context_return(ContextActionOutput output) {
    uint8_t value;
    switch(output.kind) {
    case CONTEXT_ACTION_VIEW_RECORD: value=(uint8_t)output.view_record;break;
    case CONTEXT_ACTION_LOCAL_HEIGHT: value=(uint8_t)output.local_height;break;
    case CONTEXT_ACTION_PRESET_X_DISPLACEMENT: value=(uint8_t)output.preset_x_displacement;break;
    case CONTEXT_ACTION_MAP_ORIGIN_X: value=(uint8_t)output.map_origin_x;break;
    default: abort();
    }
    return (NativeInputReturn){value,NATIVE_INPUT_RETURN_CONTEXT_ACTION};
}
static void dispatch(NativeFrontend *game,uint8_t raw,int pending) {
    NativeCommand command={.game=game};
    const CommandSelectionHooks selection={selection_value,&command};
    const CommandPublicationHooks publication={0};
    const FlightCommandHooks flight={flight_key_child,flight_arguments,&command.flight};
    const ViewCommandHooks view={view_child,NULL,&command};
    const IndexedCommandHooks indexed={mode_changed,NULL,game};
    const ContextCommandHooks actions={context_child,NULL,game};
    const CommandDispatchHooks hooks={&selection,&publication,&flight,&view,&indexed,&actions,
        carried_selection,dispatch_child,NULL,&command,prepare_action};
    const CommandDispatchResult result=pending?dispatch_pending_command_result(&hooks):
        dispatch_keyboard_command_result(raw,&hooks);
    if(result.publication_ran && result.publication.queued) {
        game->completed_input_return=(NativeInputReturn){(uint8_t)result.publication.translated_index,
            NATIVE_INPUT_RETURN_COMMAND_QUEUE};
    } else if(result.view_output.kind!=VIEW_ACTION_UNRESOLVED && result.view_output.kind!=VIEW_ACTION_PRESERVE) {
        game->completed_input_return=view_return(result.view_output);
    } else if(result.flight_output.kind!=FLIGHT_ACTION_UNRESOLVED && result.flight_output.kind!=FLIGHT_ACTION_PRESERVE) {
        game->completed_input_return=flight_return(result.flight_output);
    } else if(result.indexed_output.kind!=INDEXED_ACTION_UNRESOLVED && result.indexed_output.kind!=INDEXED_ACTION_PRESERVE) {
        const NativeInputReturn prior=command.selection_known
            ?(NativeInputReturn){(uint8_t)command.flight.carried_event,NATIVE_INPUT_RETURN_COMMAND_SELECTION}
            :game->completed_input_return;
        game->completed_input_return=indexed_return(result.indexed_output,prior);
    } else if(result.context_output.kind!=CONTEXT_ACTION_UNRESOLVED && result.context_output.kind!=CONTEXT_ACTION_PRESERVE) {
        game->completed_input_return=context_return(result.context_output);
    } else if(result.flight_output.kind==FLIGHT_ACTION_PRESERVE || result.view_output.kind==VIEW_ACTION_PRESERVE ||
              result.indexed_output.kind==INDEXED_ACTION_PRESERVE ||
              result.context_output.kind==CONTEXT_ACTION_PRESERVE ||
              result.action==COMMAND_PENDING_EMPTY || result.action==COMMAND_COUNTER_WAIT ||
              result.action==COMMAND_FINISH_EVENT || result.action==COMMAND_QUEUE_ONLY) {
        /* C1AD72/C1AD70/C1C2B6 and queue-only skips assign no action output.
         * C1AE02/C1AE08's actual masked block load can still supersede prior. */
        if(command.selection_known)
            game->completed_input_return=(NativeInputReturn){(uint8_t)command.flight.carried_event,
                NATIVE_INPUT_RETURN_COMMAND_SELECTION};
    } else game->completed_input_return.owner=NATIVE_INPUT_RETURN_UNKNOWN;
}
void native_menu_dispatch_raw(NativeFrontend *game,uint8_t raw) {
    if(!native_frontend_graphics_key(game,raw)) dispatch(game,raw,0);
}
void native_menu_dispatch_pending(NativeFrontend *game) { dispatch(game,0,1); }
typedef struct { NativeFrontend *game; gaddr field; unsigned offset,width; } MenuContext;
static void observe(void *context,enum MenuTransitionPhase phase,uint32_t value,uint32_t extra,gaddr address) {
    MenuContext *menu=context;
    (void)value;
    if(phase==MENU_FORMAT_FIELD) { menu->field=address; menu->offset=extra>>8; menu->width=extra&255; }
}
static MenuTransitionResult consume(void *context,enum MenuTransitionCall call,uint32_t value) {
    MenuContext *menu=context;
    switch(call) {
    case MENU_PHASE_RESET: case MENU_POSITIVE_RESET: case MENU_NEGATIVE_RESET:
        reset_message_sequence(); break;
    case MENU_POSITIVE_CLEAR: case MENU_NEGATIVE_CLEAR: case MENU_OTHER_CLEAR:
        native_frontend_clear_text(); break;
    case MENU_SUMMARY: {
        const MenuTransitionHooks hooks={consume,observe,menu};
        format_menu_summary(&hooks); break;
    }
    default:
        if(call>=MENU_FIELD_FIRST && call<=MENU_FIELD_LAST)
            print_number(menu->field,(int16_t)menu->offset,value,(int8_t)menu->width);
        else { fprintf(stderr,"native menu child unavailable: %u\n",(unsigned)call); abort(); }
        break;
    }
    /* C24F76 resets the primary value and reloads the pilot-record pointer. */
    return (MenuTransitionResult){0,native_game_image.page.c1.vars.mode_table};
}
static void available_child(void *context,enum MenuColdChild child) {
    (void)context;
    if(child==MENU_COLD_CLEAR_QUEUE) native_frontend_clear_text();
    else { fprintf(stderr,"native mission menu child unavailable: %u\n",(unsigned)child); abort(); }
}
static void table_child(void *context,enum MenuColdChild child) {
    NativeFrontend *game=context;
    switch(child) {
    case MENU_COLD_LOAD: native_frontend_save_log(game); break;
    case MENU_COLD_CLEAR_TABLE: {
        const MenuColdHooks hooks={table_child,NULL,game};
        clear_menu_mode_table(&hooks); break;
    }
    case MENU_COLD_RESET: reset_message_sequence(); break;
    case MENU_COLD_CLEAR_SUMMARY: native_frontend_clear_text(); break;
    case MENU_COLD_SUMMARY: {
        MenuContext menu={game,0,0,0};
        const MenuTransitionHooks hooks={consume,observe,&menu};
        format_menu_summary(&hooks); break;
    }
    default: fprintf(stderr,"native pilot log child unavailable: %u\n",(unsigned)child); abort();
    }
}
void native_menu_tick(NativeFrontend *game) {
    if(game->screen!=NATIVE_MENU && game->screen!=NATIVE_MISSIONS && game->screen!=NATIVE_PILOT_LOG) return;
    if(game->screen==NATIVE_PILOT_LOG) {
        const MenuColdHooks hooks={table_child,NULL,game};
        consume_menu_table_action(&hooks);
        if(native_game_image.page.c1.vars.stage_callback==0xc0fbe0) {
            native_game_image.page.c4.vars.sequence_phase = 0; native_frontend_start_menu(game);
        } else if(native_game_image.page.c1.vars.stage_callback==0xc114d2) native_frontend_enlist(game);
        return;
    }
    MenuContext context={game,0,0,0};
    const MenuTransitionHooks hooks={consume,NULL,&context};
    follow_top_level_menu(&hooks);
    uint32_t next=native_game_image.page.c1.vars.stage_callback;
    if(next==0xc0fbe0) {
        native_frontend_start_menu(game);
        /* Measured on the emulated original: C0FBE0 takes 33 frames, the menu's own pause here 23 */
        game->menu_setup.ready_tick+=10;
        game->menu_updates=3; /* and it types the menu in 89 frames here, against about 65 at 4 per tick */
        return;
    }
    if(next==0xc1017e) {
        const MenuColdHooks available={available_child,NULL,game};
        queue_available_menu_modes(&available);
        game->screen=NATIVE_MISSIONS; game->screen_ticks=0;
    } else if(next==0xc0fe36) {
        game->screen=NATIVE_PILOT_LOG; game->screen_ticks=0;
        game->menu_updates=3; /* the original types the pilot log page in 90 frames, 60 at 4 per tick */
    }
    else if(next==0xc0fece) {
        game->screen=NATIVE_MODE_INTRO; game->screen_ticks=0;
        game->scene_selected=0;
    }
}
