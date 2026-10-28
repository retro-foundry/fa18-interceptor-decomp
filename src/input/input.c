/* C0F3C4 -> C16EAE/C16C56/C1AD74 using host events and existing game owners.
 * Native SDL/replay events replace OS keyboard descriptors, not command logic.
 * No gameport descriptor is supplied by this keyboard-only host backend. */
#include "input/input.h"
#include "menu/menu.h"
#include "input/pending_input.h"
#include "input/input_events.h"
#include "input/player_input.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"

enum { KEY_DESCRIPTOR=0x3140 };
void native_input_enqueue(NativeFrontend *game,int key,int down) {
    unsigned raw=native_menu_raw_key(key,down);
    if(raw==0xff) return;
    native_input_enqueue_raw(game,(uint8_t)raw);
}
void native_input_enqueue_raw(NativeFrontend *game,uint8_t raw) {
    if(game->input_count==sizeof game->input_keys) {
        fputs("native host keyboard queue exhausted before source input poll\n",stderr);abort();
    }
    unsigned slot=(game->input_read+game->input_count)%sizeof game->input_keys;
    game->input_keys[slot]=(uint8_t)raw;
    game->input_modifiers[slot]=0;
    ++game->input_count;
}
void native_input_enqueue_command(NativeFrontend *game,uint8_t raw,int shifted) {
    native_input_enqueue_raw(game,raw);
    game->input_modifiers[(game->input_read+game->input_count-1)%sizeof game->input_keys]=shifted?2:1;
}
static uint32_t event_child(void *context,enum InputEventChild child) {
    NativeFrontend *game=context;
    switch(child) {
    case INPUT_EXTERNAL_READ: return 0;
    case INPUT_DIRECTION_REFRESH: latch_joystick_input(game->joystick_directions);return 0;
    case INPUT_KEYBOARD_READ:
        if(!game->input_count) return 0;
        game->input_dispatch_modifier=game->input_modifiers[game->input_read];
        native_game_image.keyboard_input_descriptor = ((uint8_t *)(native_storage_buffers + KEY_DESCRIPTOR));
        *(GameWord *)(((uint8_t *)(native_storage_buffers + KEY_DESCRIPTOR)) + 6) = (int16_t)game->input_keys[game->input_read];
        game->input_read=(game->input_read+1)%sizeof game->input_keys;
        --game->input_count;++game->input_events;
        return 1;
    case INPUT_KEYBOARD_RELEASE: return 0; /* host queue entry has been consumed */
    case INPUT_RAW_SOURCE: {
        const InputEventHooks hooks={event_child,game};
        return read_keyboard_event_source(&hooks);
    }
    default:
        fprintf(stderr,"native input event child unavailable: %u\n",(unsigned)child);abort();
    }
}
static uint32_t pending_child(void *context,enum PendingInputChild child,uint8_t key) {
    NativeFrontend *game=context;
    const InputEventHooks events={event_child,game};
    switch(child) {
    case PENDING_PREPARE: consume_external_input_event(&events);break;
    case PENDING_BUTTONS: return game->mouse_buttons;
    case PENDING_CHANGED: consume_changed_buttons(&events);break;
    case PENDING_POLL_KEY: game->input_dispatch_modifier=0;return poll_raw_keyboard_event(&events);
    case PENDING_DISPATCH_KEY: {
        const uint8_t shift=native_game_image.key_state,modifier=game->input_dispatch_modifier;
        if(modifier) native_game_image.key_state=(uint8_t)(modifier==2);
        native_menu_dispatch_raw(game,key);
        if(modifier) native_game_image.key_state=shift;
        break;
    }
    case PENDING_WAIT_ONE: case PENDING_WAIT_BOTH: native_menu_dispatch_pending(game);break;
    default: abort();
    }
    return 0;
}
void native_input_process(NativeFrontend *game) {
    const PendingInputHooks hooks={pending_child,game};
    process_pending_key_events(&hooks);
    ++game->input_passes;
}
