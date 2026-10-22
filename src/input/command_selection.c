#include "input/command_selection.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"

static uint8_t test_byte(const uint8_t *address) {
    uint8_t value=*address;
     return value;
}
static int compare(uint8_t value,uint8_t limit) {

    return (int8_t)value-(int8_t)limit;
}
typedef struct { uint8_t code; enum CommandAction action; } KeyRoute;
static int key_route(CommandRequest *request,
                     const KeyRoute *table,unsigned count) {
    unsigned i;
    for(i=0;i<count;++i)
        if(!compare((uint8_t)request->raw_event,table[i].code)) {
            request->action=table[i].action; return 1;
        }
    return 0;
}
#define KEY_ROUTES(request,table) key_route(request,table,sizeof(table)/sizeof(table[0]))

/* C1AE28, C1AEF4, C1AFBE and C1B04A: source comparison order matters to
 * the CPU adapter, even when all failed keys have the same native result. */
static const KeyRoute direct_keys[]={
    {0x40,COMMAND_SPACE}, {0x4c,COMMAND_Y_UP}, {0x4d,COMMAND_Y_DOWN},
    {0x4f,COMMAND_X_RIGHT}, {0x4e,COMMAND_X_LEFT}, {0x38,COMMAND_TRIM_A},
    {0x39,COMMAND_TRIM_B}, {0x0c,COMMAND_THROTTLE_UP},
    {0x0b,COMMAND_THROTTLE_DOWN}, {0x0d,COMMAND_THROTTLE_MODE},
    {0x41,COMMAND_THROTTLE_MODE}, {0x12,COMMAND_EJECT},
    {0x13,COMMAND_RADAR_RANGE}, {0x24,COMMAND_GEAR}, {0x20,COMMAND_HOOK},
    {0x23,COMMAND_FLARE}, {0x33,COMMAND_CHAFF}, {0x26,COMMAND_ECM},
    {0x25,COMMAND_HUD}, {0x21,COMMAND_TARGET}, {0x14,COMMAND_NEXT_TARGET},
    {0x15,COMMAND_INFO_PAGE}, {0x37,COMMAND_MAP}
};
static const KeyRoute alternate_keys[]={
    {0x44,COMMAND_WEAPON_MODE}, {0x3e,COMMAND_VIEW_ZERO},
    {0x1e,COMMAND_VIEW_ONE}, {0x2d,COMMAND_VIEW_DECREMENT},
    {0x2f,COMMAND_VIEW_INCREMENT}, {0x3d,COMMAND_VIEW_TWELVE},
    {0x1d,COMMAND_VIEW_THIRTEEN}, {0x2e,COMMAND_CONTEXT_VIEW_ALTERNATE},
    {0x3f,COMMAND_VIEW_TOGGLE}, {0x1f,COMMAND_VIEW_THREE}, {0x3c,COMMAND_VIEW_NINE},
    {0x9e,COMMAND_FIRE_REQUEST}, {0xad,COMMAND_FIRE_REQUEST},
    {0xaf,COMMAND_FIRE_REQUEST}, {0xbd,COMMAND_FIRE_REQUEST}, {0x9d,COMMAND_FIRE_REQUEST}
};
static const uint8_t indexed_keys[]={0x1d,0x1e,0x1f,0x2d,0x2e,0x2f,0x3d,0x3e};
static const KeyRoute release_keys[]={
    {0xcc,COMMAND_Y_RELEASE}, {0xcd,COMMAND_Y_RELEASE},
    {0xcf,COMMAND_X_RELEASE}, {0xce,COMMAND_X_RELEASE},
    {0xb8,COMMAND_TRIM_RELEASE}, {0xb9,COMMAND_TRIM_RELEASE},
    {0x8c,COMMAND_THROTTLE_RELEASE}, {0x8b,COMMAND_THROTTLE_RELEASE},
    {0xc0,COMMAND_SPACE_RELEASE}
};

CommandRequest select_keyboard_command(uint32_t raw) {
    CommandRequest request={COMMAND_QUEUE_ONLY,raw,0,0,0,0};
    uint8_t value,recorder;
    unsigned i;

    value=native_game_image.page.c4.vars.command_event_counter;

    if((int8_t)value<=0) {
        uint8_t old=value;
        ++value; native_game_image.page.c4.vars.command_event_counter = value;

        if((int8_t)value<=0) { request.action=COMMAND_COUNTER_WAIT; return request; }

        request.raw_event&=~0x80u;
    }
    request.origin_mode=native_game_image.page.c4.vars.context_select;

    request.modifier=native_game_image.page.c4.vars.key_state;
#ifdef __EMSCRIPTEN__
    /* Browsers do not reliably deliver Shift+Escape. Let plain Escape take
     * C1C224's existing return-to-menu branch in the web build. */
    if((uint8_t)request.raw_event==0x45u) request.modifier=1;
#endif
    request.detail_state=native_game_image.page.c4.vars.context_state;

    if(!compare(request.detail_state,3)) goto nonzero_context;
    if(test_byte(((uint8_t *)&native_game_image.page.c4.vars.command_return_state))) goto nonzero_context;
    if(test_byte(((uint8_t *)&native_game_image.page.c4.vars.context_gate))) goto nonzero_context;
    if(test_byte(((uint8_t *)&native_game_image.page.c4.vars.command_enable_gate))) goto function_keys;
    if(!test_byte(((uint8_t *)&native_game_image.page.c4.vars.command_mode_gate))) goto function_keys;
    if(!test_byte(((uint8_t *)&native_game_image.page.c4.vars.mode_select))) goto function_keys;
    recorder=native_game_image.page.c4.vars.recorder_mode;
    if((int8_t)recorder<0) goto function_keys;
    if(!compare(recorder,3)) goto mode_key;

    if(request.detail_state) goto alternate_context;
    if(!compare(native_game_image.page.c4.vars.mode_select,2)) goto alternate_context;
    value=native_game_image.page.c4.vars.command_block_flags&0x0f;
    request.block_read=1; request.block_value=value;
    if(value) goto alternate_context;
    if(!compare(recorder,1)) goto alternate_context;
    if(!compare(recorder,2)) goto alternate_context;
    if(compare(recorder,5)>=0) goto mode_key;
    if(KEY_ROUTES(&request,direct_keys)) return request;

alternate_context:
    request.detail_state=native_game_image.page.c4.vars.context_state;

    if(request.detail_state) {
        if(compare(request.detail_state,6)) goto context_default;
    } else if(KEY_ROUTES(&request,alternate_keys)) return request;
    if(!compare((uint8_t)request.raw_event,0x43)) {
        request.action=COMMAND_CONTEXT_SPECIAL; return request;
    }
context_default:
    if(!compare((uint8_t)request.raw_event,0x45)) {
        request.action=COMMAND_SIGN_INPUT; return request;
    }
    if(!compare(native_game_image.page.c4.vars.mode_select,2)) goto fallback_keys;
    if(!compare(request.detail_state,5)) goto function_keys;
    if(!compare(request.detail_state,6)) goto function_keys;

    if((int8_t)request.detail_state>0) goto nonzero_context;
function_keys:
    value=(uint8_t)request.raw_event;
    if(compare(value,1)>=0) {
        if(compare(value,10)<=0) {
            request.action=COMMAND_LOW_INDEX; return request;
        }
        if(compare(value,0x50)>=0 &&
           compare(value,0x59)<=0) {
            request.action=COMMAND_FUNCTION_LEVEL; return request;
        }
    }
    for(i=0;i<sizeof indexed_keys;++i)
        if(!compare(value,indexed_keys[i])) {
            request.index=(int16_t)i; request.action=COMMAND_INDEXED;
             return request;
        }
fallback_keys:
    if(!compare((uint8_t)request.raw_event,0x1b)) {
        request.action=COMMAND_ZOOM_OUT; return request;
    }
    if(!compare((uint8_t)request.raw_event,0x1a)) {
        request.action=COMMAND_ZOOM_IN; return request;
    }
    if(!compare((uint8_t)request.raw_event,0x9b) ||
       !compare((uint8_t)request.raw_event,0x9a)) {
        request.action=COMMAND_FIRE_REQUEST; return request;
    }
mode_key:
    if(!compare((uint8_t)request.raw_event,0x19)) {
        request.action=COMMAND_CONTEXT_REQUEST; return request;
    }
nonzero_context:
    if(!compare(native_game_image.page.c4.vars.context_gate,2) &&
       !compare((uint8_t)request.raw_event,0x43)) {
        request.action=COMMAND_CONTEXT_SPECIAL; return request;
    }
    if(KEY_ROUTES(&request,release_keys)) return request;
    value=(uint8_t)request.raw_event;
    if(!compare(value,0x60) ||
       !compare(value,0x61)) {
        native_game_image.page.c4.vars.key_state = 1;
        request.action=COMMAND_FINISH_EVENT; return request;
    }
    if(!compare(value,0xe0) ||
       !compare(value,0xe1)) {
        request.action=COMMAND_FINISH_EVENT; return request;
    }
    if(!compare(value,0x66)) {
        native_game_image.page.c4.vars.key_state_01 = 1;
        request.action=COMMAND_FINISH_EVENT; return request;
    }
    if(!compare(value,0xe6)) {
        request.action=COMMAND_FINISH_EVENT; return request;
    }
    if(!compare(value,0x67)) {
        native_game_image.page.c4.vars.key_state_02 = 1;
        request.action=COMMAND_FINISH_EVENT; return request;
    }
    if(!compare(value,0xe7)) {
        request.action=COMMAND_FINISH_EVENT; return request;
    }
    if(compare(native_game_image.page.c4.vars.message_state_c,2) &&
       !compare(value,0x31)) {
        request.action=COMMAND_RESET_CONTEXT; return request;
    }
    if(!compare(value,0x46)) {
        request.action=COMMAND_RESET_CONTEXT; return request;
    }
    if(!compare(value,0x45)) {
        request.action=COMMAND_SIGN_INPUT; return request;
    }
    if(!compare(value,0x44)) {
        native_game_image.page.c4.vars.command_return_state = 0;
    }
    return request;
}

static const enum CommandAction first_word[]={
    COMMAND_GEAR,COMMAND_HOOK,COMMAND_SPACE,COMMAND_SPACE_RELEASE,
    COMMAND_WEAPON_MODE,COMMAND_EJECT,COMMAND_RADAR_RANGE,COMMAND_NEXT_TARGET,
    COMMAND_THROTTLE_MODE,COMMAND_FLARE,COMMAND_CHAFF,COMMAND_ECM
};
static const enum CommandAction second_word[]={
    COMMAND_MAP,COMMAND_CONTEXT_REFRESH,COMMAND_CONTEXT_CALCULATION,
    COMMAND_CONTEXT_VIEW_DECREMENT,COMMAND_VIEW_ZERO,COMMAND_VIEW_TOGGLE,
    COMMAND_VIEW_INCREMENT,COMMAND_VIEW_THREE,COMMAND_VIEW_ONE,
    COMMAND_VIEW_THIRTEEN,COMMAND_VIEW_DECREMENT,COMMAND_VIEW_TWELVE,
    COMMAND_VIEW_EIGHT,COMMAND_VIEW_NINE,COMMAND_FIRE_REQUEST,COMMAND_CONTEXT_VIEW_INCREMENT
};
static int consume_word(CommandRequest *request, uint8_t *word, const enum CommandAction *actions, unsigned count) {
    uint16_t value=*(GameWord *)word;
    unsigned i;

    if(!value) return 0;
    for(i=0;i<count;++i) {
        uint8_t *const address = word+i/8;
        uint8_t old=*address,mask=(uint8_t)(1u<<(i%8));
        *address=(uint8_t)(old&~mask);

        if(old&mask) { request->action=actions[i]; return 1; }
    }
    return 0;
}
CommandRequest select_pending_command(void) {
    CommandRequest request={COMMAND_PENDING_EMPTY,0,0,0,0,0};
    uint16_t first=native_game_image.page.c4.vars.record_word_a;

    if(first&0xf0) { request.action=COMMAND_INVALID_WORD; return request; }
    request.origin_mode=native_game_image.page.c4.vars.context_select;

    if(consume_word(&request,((uint8_t *)&native_game_image.page.c4.vars.record_word_a),first_word,sizeof first_word/sizeof first_word[0]))
        return request;
    if(!compare(native_game_image.page.c4.vars.recorder_mode,2)) return request;
    if(!compare(native_game_image.page.c4.vars.recorder_mode,1)) return request;

    if(consume_word(&request,((uint8_t *)&native_game_image.page.c4.vars.record_word_b),second_word,sizeof second_word/sizeof second_word[0]))
        return request;
    native_game_image.page.c4.vars.key_state_01 = 0;
    native_game_image.page.c4.vars.key_state_02 = 0;
    return request;
}
