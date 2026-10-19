/* C12950's complete control/sound-action selector. Source contract:
 * control_readouts.c and analysis/data/control_readouts_source_scope.json.
 * No CPU working state, source stack, instruction helper or frame adapter. */
#include "input/control_actions.h"
#include "game/globals.h"
#include "audio/sound.h"
#include "math/fixed_math.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"

#define ACTION_VIEW 0xc45785u
#define VIEW_FACTOR 0xc457b5u
#define ACTION_ENABLED 0xc45795u
#define SCRIPT_COUNTDOWN 0xc45885u
#define PENDING_SOUNDS 0xc45b54u
#define ACTION_DIVISOR 0xc45b42u

void consume_control_sound(const ControlSoundCall *call) {
    const int32_t *a=call->argument;
    switch(call->kind) {
    case CONTROL_SCRIPT: play_scripted_sound(a[0]); break;
    case CONTROL_STOP_SCRIPT: stop_channel_2(); break;
    case CONTROL_PROGRAM: play_programmed_sound(a); break;
    case CONTROL_FREE_VOICE: free_voice(a[0]); break;
    case CONTROL_EVENT_SIX: start_sound_6(a[0],a[1]); break;
    case CONTROL_EVENT_DISPATCH: dispatch_event_sound((int16_t)a[0],(int16_t)a[1]); break;
    case CONTROL_ENGINE: play_engine(a[0],a[1]); break;
    case CONTROL_MAIN_ENGINE: play_main_engine(a[0],a[1]); break;
    case CONTROL_ENGINE_SLIDE: slide_engine(a[0],a[1],a[2]); break;
    case CONTROL_MAIN_ENGINE_SLIDE: slide_main_engine(a[0],a[1],a[2]); break;
    case CONTROL_NOISE: play_noise(a[0]); break;
    default: abort();
    }
}
static void sound(ControlSoundSink sink,void *context,enum ControlSoundKind kind,
                  unsigned count,int32_t a,int32_t b,int32_t c) {
    const ControlSoundCall call={kind,count,{a,b,c}};
    if(sink) sink(context,&call); else consume_control_sound(&call);
}
static int16_t divided_amount(int16_t value,int16_t divisor) {
    int32_t remainder;
    return (int16_t)long_divide((int32_t)value*32,divisor,&remainder);
}
int16_t control_sound_magnitude(ControlRecord *record, int16_t value) {
    /* C131BE's zero-input return bypasses all view-factor adjustments. */
    if(!value) return (record->u00.s00.u02.f02w&0x80) && record->f6E?12:0;
    if(native_game_image.page.c4.vars.fire_alert_countdown) value=63;
    else if(value>8) value=(int16_t)(63-((int16_t)(120-value)>>2));
    else value=(int16_t)(60-((int16_t)(120-value)>>1));
    if(!native_game_image.page.c4.vars.context_select) {
        if(((int8_t)native_game_image.page.c4.vars.player_flags_e)>5) value=(int16_t)(value>>1);
        return value;
    }
    if(!value) return 0;
    if(native_game_image.page.c4.vars.context_smooth) {
        int16_t factor=((int8_t)native_game_image.page.c4.vars.view_side);
        if(factor>4) { factor=(int16_t)(8-factor); if(factor<0) factor=0; }
        switch(factor) {
        case 0: case 1: value=five_eighths(value); break;
        case 2: value=(int16_t)(value-(value>>2)); break;
        case 3: value=(int16_t)(value-(value>>3)); break;
        }
        switch((int)native_game_image.page.c4.vars.context_select-1) {
        case 0: value=(int16_t)(value-(value>>3)); break;
        case 1: value=(int16_t)(value-(value>>2)); break;
        case 2: value=five_eighths(value); break;
        case 3: value=(int16_t)(value>>1); break;
        }
    } else if(native_game_image.page.c4.vars.player_limit) {
        value=divided_amount(value,((int16_t)native_game_image.page.c4.vars.player_limit));
        if(value>84) value=84;
    }
    if(!(record->u00.s00.u02.f02w&8)) value=(int16_t)(value-(value>>2));
    return value<=0?1:value;
}
int16_t control_sound_step(ControlRecord *record) {
    if((record->f62&0xf0)==0x30) return 16;
    int16_t value=((int16_t)record->f6E);
    if(value<0) value=(int16_t)(0u-(uint16_t)value); /* -32768 remains negative. */
    value=(int16_t)(value>>9);
    if(value>63) value=63;
    if(!native_game_image.page.c4.vars.context_select) value=(int16_t)(value>>1);
    return value?value:1;
}
static void pending_sound(ControlRecord *record, ControlSoundSink sink, void *context) {
    /* Priority and nine-long programs are the original C12A56-C12C62 pushes,
     * in ordinary call argument order rather than reverse stack order. */
    static const int32_t programs[][9]={
        {160,16,8,200,16,5,3,4,4}, {324,10,8,200,10,5,3,1,4},
        {124,16,8,180,16,5,3,3,4}, {229,3,5,229,3,5,1,0,1},
        {192,4,9,200,0,3,1,0,1}, {500,15,5,500,15,5,3,1,5},
        {500,10,5,130,0,1,3,3,5}, {400,8,5,330,0,1,3,2,5},
        {500,10,5,130,0,1,3,1,5}
    };
    uint32_t flags=native_game_image.page.c4.vars.u5B54.event_bits;
    int index=-1;
    if(flags&0x40) index=0;
    else if(!(record->f7C&15)) {
        if(flags&0x80) index=1;
        else if(flags&1) index=2;
        else if(flags&4) index=3;
        else if(flags&0x100) index=4;
        else if(flags&0x10) index=5;
        else if(flags&2) index=6;
        else if(flags&0x20) index=7;
        else if(flags&0x800) index=8;
        else if(flags&8) sound(sink,context,CONTROL_FREE_VOICE,1,3,0,0);
    }
    if(index>=0) {
        ControlSoundCall call={CONTROL_PROGRAM,9,{0}};
        for(unsigned i=0;i<9;++i) call.argument[i]=programs[index][i];
        if(sink) sink(context,&call); else consume_control_sound(&call);
        if(index==2) native_game_image.page.c4.vars.tone_mute = 3;
    }
    native_game_image.page.c4.vars.u5B54.event_bits = 0;
}
static int16_t absolute_word(int16_t value) { return value<0?(int16_t)(0u-(uint16_t)value):value; }
void update_control_actions(ControlSoundSink sink,void *context) {
    ControlRecord *const record = CONTROL_RECORD(CONTROL_RECORDS+((uint32_t)(int32_t)((int16_t)native_game_image.page.c4.vars.target_record)<<9));
    const gaddr header=CONTROL_ADDR(record)+2;
    const uint8_t action=native_game_image.page.c4.vars.fire_state;
    native_game_image.page.c1.vars.current_record = CONTROL_ADDR(record);
    if(native_game_image.page.c4.vars.context_state || native_game_image.page.c4.vars.pause_a || native_game_image.page.c4.vars.post_input_event || !native_game_image.page.c4.vars.post_input_aux) return;
    if(((int8_t)native_game_image.page.c4.vars.command_gear_message)<0) {
        if(native_game_image.page.c4.vars.context_select) {
            if(native_game_image.page.c4.vars.context_smooth) sound(sink,context,CONTROL_SCRIPT,1,5,0,0);
        } else sound(sink,context,CONTROL_SCRIPT,1,10,0,0);
        native_game_image.page.c4.vars.command_gear_message = native_game_image.page.c4.vars.command_gear_message&0x7f;
    } else if((uint8_t)(native_game_image.page.c4.vars.command_gear_message-1)==0) {
        sound(sink,context,CONTROL_STOP_SCRIPT,0,0,0,0); native_game_image.page.c4.vars.command_gear_message = 0;
    }
    if(native_game_image.page.c4.vars.u5B54.event_bits && ((int8_t)native_game_image.page.c4.vars.tone_mute)<=0) pending_sound(record, sink, context);
    if(native_game_image.page.c4.vars.fire_record_pending_01) {
        uint8_t count=(uint8_t)(native_game_image.page.c4.vars.fire_record_pending_01-1); native_game_image.page.c4.vars.fire_record_pending_01 = count;
        if((int8_t)count<=0) {
            int32_t period=((int8_t)native_game_image.page.c4.vars.selection_active_02),ticks=((int8_t)native_game_image.page.c4.vars.selection_active_01);
            if(!native_game_image.page.c4.vars.context_select) period>>=1;
            sound(sink,context,CONTROL_EVENT_SIX,2,period,ticks,0);native_game_image.page.c4.vars.fire_record_pending_01 = 0;
        }
    }
    if(!action && (native_game_image.page.c4.vars.tick_clock&3)) goto countdown;
    if((record->f62&0xf0)==0x30) {
        sound(sink,context,CONTROL_NOISE,1,control_sound_step(record),0,0);goto consumed;
    }
    int16_t phase=absolute_word(((int8_t)record->f2B));
    int16_t maximum=61,magnitude=control_sound_magnitude(record, phase);
    if(!magnitude) {
        sound(sink,context,CONTROL_NOISE,1,control_sound_step(record),0,0);goto consumed;
    }
    int16_t bank=absolute_word((int16_t)(((int16_t)record->f5A)>>4));
    int16_t pitch=absolute_word((int16_t)(((int16_t)record->u56.s56.f56w)>>4));
    if(bank<pitch) bank=(int16_t)(bank+(((int16_t)record->u56.s56.f56w)>>4));
    if(phase>=120) phase=(int16_t)(phase-bank);
    else { phase=(int16_t)(phase+bank); if(phase>120) phase=120; }
    if(native_game_image.page.c4.vars.context_select) {
        magnitude=(int16_t)(magnitude-(magnitude>>2));
        if(!native_game_image.page.c4.vars.context_smooth && native_game_image.page.c4.vars.player_limit) {
            maximum=divided_amount(maximum,((int16_t)native_game_image.page.c4.vars.player_limit)); if(maximum>63) maximum=63;
        }
        const int16_t period=(int16_t)(800-(int16_t)(phase*2)-(phase>>1)-(phase>>2));
        switch(action) {
        case 0xfe: sound(sink,context,CONTROL_ENGINE,2,period,magnitude,0); break;
        case 0xfd: sound(sink,context,CONTROL_ENGINE,2,period+32,maximum,0); break;
        case 0xfc: sound(sink,context,CONTROL_ENGINE,2,period+32,magnitude,0); break;
        case 0xfb: sound(sink,context,CONTROL_EVENT_DISPATCH,2,period,maximum,0); break;
        case 0xfa: {
            int16_t twice=(int16_t)(maximum*2); if(twice>63) twice=63;
            sound(sink,context,CONTROL_ENGINE,2,period+22,twice,0);break;
        }
        default: sound(sink,context,CONTROL_ENGINE_SLIDE,3,period,magnitude,32); break;
        }
    } else {
        if(magnitude<40) magnitude=40;
        const int16_t period=(int16_t)(784-(int16_t)(phase*2)-(phase>>2));
        switch(action) {
        case 0xfe:
            if(!(GAME_REF(Shape_w0, header)->w0&8)) sound(sink,context,CONTROL_MAIN_ENGINE,2,period,magnitude,0);
            else sound(sink,context,CONTROL_ENGINE,2,period,magnitude>>2,0);
            break;
        case 0xfd: sound(sink,context,CONTROL_ENGINE,2,period+35,maximum>>1,0); break;
        case 0xfc: sound(sink,context,CONTROL_MAIN_ENGINE,2,period+32,magnitude,0); break;
        case 0xfb: sound(sink,context,CONTROL_EVENT_DISPATCH,2,period,maximum,0); break;
        case 0xfa: {
            int16_t twice=(int16_t)(maximum*2); if(twice>40) twice=40;
            sound(sink,context,CONTROL_ENGINE,2,period+22,twice,0);break;
        }
        default:
            if(native_game_image.page.c4.vars.fire_alert_countdown) magnitude=(native_game_image.page.c4.vars.u5B58.s5B58.sound_flags&1)?10:40;
            else if((GAME_REF(Shape_w0, header)->w0&8) && (native_game_image.page.c4.vars.u5B58.s5B58.sound_flags&1))
                magnitude=(int16_t)((magnitude>>2)+(magnitude>>3));
            sound(sink,context,CONTROL_MAIN_ENGINE_SLIDE,3,period,magnitude,32);break;
        }
    }
consumed:
    native_game_image.page.c4.vars.fire_state = 0;
countdown:
    if(((int8_t)native_game_image.page.c4.vars.fire_alert_countdown)>0) {
        uint8_t count=(uint8_t)(native_game_image.page.c4.vars.fire_alert_countdown-1);native_game_image.page.c4.vars.fire_alert_countdown = count;
        if(!count && !native_game_image.page.c4.vars.context_select && !(GAME_REF(Shape_w0, header)->w0&8)) native_game_image.page.c4.vars.fire_state = 0xfe;
    }
}
