#include "menu/menu_context_finish.h"
#include "game/globals.h"
#include "audio/sound.h"
#include "flight/target_heading.h"
#include "game/shapes.h"
#include "menu/frame_layouts.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"

static int32_t consume(const MenuContextHooks *h,enum MenuContextChild child) {
    if(h && h->consume) return h->consume(h->context,child);
    if(child==MC_HEADING) return refresh_post_input_heading();
    if(child==MC_EXPIRY_TONE) { play_tone_2(); return 0; }
    abort();
}
static void byte(const MenuContextHooks *h,gaddr address,uint8_t value) {
    GAME_BYTE(address) = value;
}
static void word(const MenuContextHooks *h,gaddr address,uint16_t value) {
    GAME_WORD(address) = value;
}
static void longword(const MenuContextHooks *h,gaddr address,uint32_t value) {
    GAME_LONG(address) = value;
}
static uint8_t read_byte(const MenuContextHooks *h,gaddr address) {
    uint8_t value=GAME_BYTE(address); return value;
}
static uint16_t read_word(const MenuContextHooks *h,gaddr address) {
    uint16_t value=GAME_WORD(address); return value;
}
static uint32_t read_long(const MenuContextHooks *h,gaddr address) {
    uint32_t value=GAME_LONG(address); return value;
}
static uint8_t subtract(const MenuContextHooks *h,uint8_t value,uint8_t amount) {
return (uint8_t)(value-amount);
}
static int test_byte(const MenuContextHooks *h,gaddr address) {
    uint8_t value=GAME_BYTE(address); return value!=0;
}
static int expired(const MenuContextHooks *h) {
    uint16_t value=read_word(h,POST_INPUT_COUNTDOWN);
return (int16_t)value<0;
}
static void callback(const MenuContextHooks *h,gaddr entry) {
    native_game_image.page.c1.vars.stage_callback = entry;
}
static uint16_t mask_word(const MenuContextHooks *h,gaddr address,uint16_t mask,int set) {
    uint16_t value=read_word(h,address);

    value=set?(uint16_t)(value|mask):(uint16_t)(value&mask);
    word(h,address,value); return value;
}
void follow_menu_smoothing(const MenuContextHooks *h) {
    if(!subtract(h,read_byte(h,KEY_TAKEN),2)) { consume(h,MC_CANCEL); return; }
    if(!test_byte(h,CONTEXT_SMOOTH)) {
        if(!subtract(h,read_byte(h,MESSAGE_STATE_C),1)) byte(h,POST_INPUT_AUX,1);
        return;
    }
    byte(h,CONTEXT_SMOOTH,0); consume(h,MC_SMOOTH_RESET);
byte(h,PAUSE_A,0);
byte(h,REDRAW_FIRST,3);
byte(h,POST_INPUT_AUX,1); word(h,POST_INPUT_COUNTDOWN,2);
    if(subtract(h,read_byte(h,SCENE_POSE_ENTRY),3)) {
        callback(h,0xc10ab2); byte(h,COMMAND_ENABLE_GATE,1);
        byte(h,MENU_TRANSITION_FLAG,0); byte(h,CONTEXT_STATE,6);
    } else callback(h,0xc10b1e);
}
void queue_menu_smoothing_message(const MenuContextHooks *h) {
byte(h,CONTEXT_SMOOTH,0);
    if(!expired(h)) return;
byte(h,POST_INPUT_AUX,0);
    word(h,MESSAGE_QUEUE,0x4b); byte(h,MESSAGE_STATE_B,0); callback(h,0xc10ae6);
}
void restart_menu_smoothing(const MenuContextHooks *h) {
    uint8_t gate=read_byte(h,COMMAND_ENABLE_GATE);
    if(gate) return;
    word(h,POST_INPUT_COUNTDOWN,2); byte(h,POST_INPUT_AUX,1); consume(h,MC_RESTART_RESET);
byte(h,MENU_TRANSITION_FLAG,1); byte(h,CONTEXT_GATE,1); callback(h,0xc10b1e);
}
void reset_menu_smoothing_view(const MenuContextHooks *h) {
    uint8_t mode,flags;
    if(!expired(h)) return;
    byte(h,CONTEXT_SMOOTH,1); consume(h,MC_REFRESH_VIEW); consume(h,MC_PRESET_POSITION);
byte(h,ORIGIN_ADJUSTMENT_MODE,0);
    byte(h,CONTEXT_STATE,6); byte(h,CONTEXT_GATE,0); mode=read_byte(h,MODE_SELECT);

    if((int8_t)mode>=3) {

        if((int8_t)mode<=8) {
            flags=native_game_image.page.c4.vars.u5B58.s5B58.sound_flags;
consume(h,(flags&16)?MC_NOISE:MC_ENGINE);
        }
    }
    callback(h,ROUTINE_AFTER_POST_INPUT);
}
void begin_menu_context(const MenuContextHooks *h) {
    uint8_t selected=read_byte(h,CONTEXT_SELECT);
    if(!selected) {
        byte(h,CONTEXT_STARTED,1);
        byte(h,CONTEXT_STATE,0); byte(h,CONTEXT_GATE,0); byte(h,CONTEXT_AUX,0);
        word(h,POST_INPUT_COUNTDOWN,5); callback(h,ROUTINE_CONTEXT_STAGE);
    } else {
        uint8_t event=read_byte(h,POST_INPUT_EVENT);
        if((int8_t)event<0) {
            word(h,POST_INPUT_COUNTDOWN,2); byte(h,VIEWPORT_TARGET,10);
            longword(h,STAGE_CALLBACK,0xc11a26);
        }
    }
}
typedef struct { gaddr frame;
 gaddr cursor; uint8_t mode; } QueueLocals;
static gaddr queue_cursor(const QueueLocals *local) { return local->frame?GAME_REF(QueueCursorFrame, (local->frame) - 4u)->l04:local->cursor; }
static void queue_word(QueueLocals *local,const MenuContextHooks *h,uint16_t code,int advance) {
    uint8_t *cursor = GAME_REF(uint8_t, queue_cursor(local));
    (*((GameWord *)cursor)) = code;
    if(advance) {
local->cursor=GAME_ADDR_OF(cursor)+2;
        if(local->frame) GAME_REF(QueueWordFrame, (local->frame) - 4u)->l04 = local->cursor;
    }
}
void queue_menu_context_command(gaddr frame,const MenuContextHooks *h) {
    QueueMenuContextCommandFrame *frame_ref = frame ? GAME_REF(QueueMenuContextCommandFrame, (frame) - 5u) : NULL;   /* no frame when called from setup */
    QueueLocals local={frame,MESSAGE_QUEUE,0}; uint8_t mode,flags; int32_t result;
    if(!expired(h)) return;
    mode=read_byte(h,MODE_SELECT); byte(h,POST_INPUT_AUX,0);
    if(frame) frame_ref->l04 = local.cursor;
    local.mode=mode; if(frame) frame_ref->l05 = mode;

    if((int8_t)mode>=3) {

        if((int8_t)mode<=8) {
            result=consume(h,MC_HEADING);
            if(result>=0) queue_word(&local,h,0x58,1);
        }
    }
    mode=frame?frame_ref->l05:local.mode;
    if(mode==2) byte(h,MESSAGE_STATE_C,0xff);
    else {
        flags=read_byte(h,CONTROL_RECORDS+4);
        queue_word(&local,h,(flags&8)?0x5a:0x59,1);
    }
    queue_word(&local,h,0,0); callback(h,0xc10cfe);
}
void finish_menu_context_message(const MenuContextHooks *h) {
    uint8_t state=read_byte(h,MESSAGE_STATE_C);
    if((int8_t)state>=0) return;
byte(h,POST_INPUT_AUX,1);
    mask_word(h,COCKPIT_FLAGS,0x40,1); mask_word(h,MESSAGE_STATE,0x100,1);
    mask_word(h,UPDATE_DISPLAY_FLAGS,2,1);
    if(!subtract(h,read_byte(h,MODE_SELECT),2)) byte(h,TEXT_ALWAYS,1);
    consume(h,MC_MESSAGE_TIME); longword(h,MENU_TIME_SAVED,read_long(h,READOUT_SAMPLE));
    longword(h,MENU_TIME_OPTIONAL,native_game_image.page.c4.vars.readout_sample);
    word(h,STREAM_SKIP,0); word(h,POST_INPUT_COUNTDOWN,3); callback(h,0xc10d8a);
}
void expire_menu_context(const MenuContextHooks *h) {
    if(!expired(h)) return;
    byte(h,POST_INPUT_EXPIRED,1); consume(h,MC_EXPIRY_TONE); callback(h,STAGE_AFTER_EXPIRY);
}
void queue_menu_viewport_message(const MenuContextHooks *h) {
    uint8_t mode,target;
    byte(h,POST_INPUT_AUX,0); mode=native_game_image.page.c4.vars.viewport_mode; target=native_game_image.page.c4.vars.viewport_target;
if(mode!=target) return;
    word(h,MESSAGE_QUEUE,0x26); callback(h,0xc11a50);
}
void finish_menu_viewport_message(const MenuContextHooks *h) {
    uint8_t event=read_byte(h,POST_INPUT_EVENT); uint32_t previous,sample,delta,total;
if((int8_t)event<0) return;
    byte(h,POST_INPUT_AUX,1); consume(h,MC_VIEWPORT_RESET); byte(h,VIEWPORT_TARGET,15);
    if(!subtract(h,read_byte(h,CONTEXT_STATE),6)) { longword(h,STAGE_CALLBACK,ROUTINE_AFTER_POST_INPUT); return; }
    consume(h,MC_VIEWPORT_TIME); previous=read_long(h,MENU_TIME_PENDING);
    sample=native_game_image.page.c4.vars.readout_sample;
    delta=sample-previous;
    longword(h,MENU_TIME_PENDING,delta); total=native_game_image.page.c4.vars.menu_time_total+delta;
native_game_image.page.c4.vars.menu_time_total = total;
    total=native_game_image.page.c4.vars.menu_time_optional;
    if(total) {
        delta=read_long(h,MENU_TIME_PENDING);
        native_game_image.page.c4.vars.menu_time_optional = total+delta;
    }
    longword(h,MENU_TIME_PENDING,0); longword(h,STAGE_CALLBACK,STAGE_AFTER_EXPIRY);
}
void load_menu_position_preset(const MenuContextHooks *h) {
    uint32_t result[3]; unsigned i;
consume(h,MC_POSITION_TRANSFORM);
    if(!h || !h->position_result) abort(); h->position_result(h->context,result);
    for(i=0;i<3;++i) native_game_image.page.c4.vars.origin_candidate_triple[i] = result[i];
}
void read_menu_time_sample(const MenuContextHooks *h) {
    byte(h,MENU_TIME_REQUEST+8,5); byte(h,MENU_TIME_REQUEST+9,0);
longword(h,MENU_TIME_REQUEST+10,0);
    longword(h,MENU_TIME_REQUEST+14,0); word(h,MENU_TIME_REQUEST+28,10);
    consume(h,MC_TIMER_REQUEST); longword(h,READOUT_SAMPLE,native_game_image.page.c1.vars.menu_time_request_20);
    longword(h,READOUT_SAMPLE+4,native_game_image.page.c1.vars.menu_time_request_24);
}
void update_menu_context(gaddr frame,const MenuContextHooks *h) {
    UpdateMenuContextFrame *frame_ref = frame ? GAME_REF(UpdateMenuContextFrame, (frame) - 1u) : NULL;   /* no frame when called from setup */
    uint8_t phase=native_game_image.page.c4.vars.player_phase,value,selected; uint16_t status,offset;
    uint8_t saved=phase;
    if(frame) frame_ref->l01 = phase;
    status=read_word(h,CONTROL_RECORDS);
    if(status&0x200) {
        value=read_byte(h,COMMAND_BLOCK_FLAGS); value&=15;

        if(!value) {
            if(test_byte(h,MENU_CONTEXT_FLAG)) {
                gaddr table=native_game_image.page.c1.vars.mode_table;
                offset=((uint16_t)stream_word((table) + 16u));
offset=(uint16_t)(offset+1);
                table=native_game_image.page.c1.vars.mode_table; word(h,table+0x10,offset);
byte(h,0xc457c5,1);
                mask_word(h,STATUS_CA,0xfeff,0); mask_word(h,COCKPIT_FLAGS,0xffbf,0);
                mask_word(h,CONTROL_RECORDS,0xfdff,0);
                selected=read_byte(h,CONTEXT_SELECT);
                if(!selected) {
                    byte(h,PLAYER_FLAGS_B,1); longword(h,0xc461c6,0); byte(h,PLAYER_FLAGS_A,0x28);
                    consume(h,MC_STAGE_SETUP); consume(h,MC_STAGE_SOUND);
                }
                longword(h,STAGE_CALLBACK,0xc11788); return;
            }
            mask_word(h,CONTROL_RECORDS,0xfdff,0); consume(h,MC_STAGE_COMMAND); return;
        }
    }
    value=read_byte(h,POST_INPUT_EVENT);
    if((int8_t)value<0) {
        word(h,POST_INPUT_COUNTDOWN,2); byte(h,VIEWPORT_TARGET,10); consume(h,MC_STAGE_TIME);
        longword(h,MENU_TIME_PENDING,native_game_image.page.c4.vars.readout_sample); longword(h,STAGE_CALLBACK,0xc11a26); return;
    }
    phase=frame?frame_ref->l01:saved; 
    if((int8_t)phase<=-1) {

        if((int8_t)phase>=-4 && test_byte(h,MESSAGE_STATE_B) && test_byte(h,MESSAGE_STATE_C)) {

            if(phase==0xff) byte(h,PLAYER_PHASE,1);
            else {

                if(phase==0xfe) byte(h,PLAYER_PHASE,2);
                else { if(phase==0xfc) byte(h,PLAYER_PHASE,4); }
            }
            byte(h,POST_INPUT_AUX,1); consume(h,MC_STAGE_RESET);
byte(h,CONTEXT_GATE,0); byte(h,FIRE_STATE,0xfe);
            byte(h,UPDATE_MASK,0xff); byte(h,POST_INPUT_EVENT,0);
            offset=native_game_image.page.c4.vars.target_record; if(!offset) return;
word(h,TARGET_RECORD,0); word(h,VIEW_RECORD,0);
            selected=read_byte(h,MENU_CONTEXT_SAVED_SELECT); byte(h,CONTEXT_SELECT,selected);

            if(selected) { word(h,SPAN_ORIGIN,0x32); word(h,LINE_LAST_ROW,0xa7); }
            else { word(h,SPAN_ORIGIN,0); word(h,LINE_LAST_ROW,0x90); }
            byte(h,VIEW_MODE,0); offset=read_word(h,SPAN_ORIGIN);
word(h,SPAN_ORIGIN_Y,(uint16_t)(offset<<4));
            consume(h,MC_STAGE_FINISH); value=read_byte(h,SCHEDULE_SAVED_VIEW); value&=0x7f;
byte(h,VIEW_SIDE,value); return;
        }
    }
    value=read_byte(h,SEQUENCE_PHASE);
    if(value==0xff) {
        byte(h,SEQUENCE_PHASE,0); byte(h,MESSAGE_STATE_C,0xff); longword(h,STAGE_CALLBACK,0xc118fc); return;
    }
    phase=frame?frame_ref->l01:saved;
    if(phase==0xf0) { longword(h,STAGE_CALLBACK,0xc118fc); return; }

    if(phase==0xef) { longword(h,STAGE_CALLBACK,0xc11958); return; }
    offset=read_word(h,VIEW_RECORD);
    if(!offset) {
        selected=read_byte(h,CONTEXT_SELECT);
        if(!selected) {
            value=read_byte(h,PLAYER_FLAGS_E);
            if((int8_t)value>5) { byte(h,VIEWPORT_TARGET,2); return; }
        }
    }
    byte(h,VIEWPORT_TARGET,15);
}
