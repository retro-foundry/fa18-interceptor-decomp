#include "input/gamepad.h"
#include "flight/flight.h"
#include "game/globals.h"
#include "game/game_image.h"
#include <math.h>
#include <string.h>
static const GameAction normal[PAD_BUTTON_COUNT]={
    ACTION_FIRE,ACTION_FLARE,ACTION_TARGET_NEXT,ACTION_WEAPON_NEXT,ACTION_THROTTLE_DOWN,ACTION_THROTTLE_UP,
    ACTION_NONE,ACTION_PAUSE,ACTION_GEAR_TOGGLE,ACTION_HOOK_TOGGLE,ACTION_RADAR_RANGE,ACTION_BRAKE_TOGGLE,
    ACTION_CHAFF,ACTION_ECM_TOGGLE
};
static const GameAction modified[PAD_BUTTON_COUNT]={
    ACTION_VIEW_EXTERNAL,ACTION_RESCUE_POD,ACTION_HUD_TOGGLE,ACTION_THROTTLE_MAX,ACTION_THROTTLE_MIN,ACTION_AFTERBURNER,
    ACTION_NONE,ACTION_NONE,ACTION_NONE,ACTION_EJECT,ACTION_ZOOM_IN,ACTION_ZOOM_OUT,ACTION_NONE,ACTION_NONE
};
static const GameAction direct[DIRECT_BUTTON_COUNT]={
    ACTION_VIEW_EXTERNAL,ACTION_HUD_TOGGLE,ACTION_THROTTLE_MAX,ACTION_AFTERBURNER,
    ACTION_THROTTLE_MIN,ACTION_ZOOM_IN,ACTION_ZOOM_OUT,ACTION_RESCUE_POD,ACTION_EJECT
};
static int pulse(GameAction action,int pressed,uint64_t *deadline,uint64_t now) {
    if(pressed) {*deadline=now+350;return 1;}
    if((action==ACTION_THROTTLE_UP || action==ACTION_THROTTLE_DOWN ||
        action==ACTION_ZOOM_IN || action==ACTION_ZOOM_OUT) && *deadline && now>=*deadline) {
        /* Preserve phase after a stall without replaying missed presses. */
        *deadline+=((now-*deadline)/100+1)*100;return 1;
    }
    return 0;
}
static float clamp(float value) {return fmaxf(-1,fminf(1,value));}
void native_gamepad_release(NativeGamepad *pad,NativeFrontend *game) {
    pad->held=pad->pulses=0;pad->previous=pad->blocked=pad->previous_direct=0;
    memset(pad->repeat_at,0,sizeof pad->repeat_at);
    memset(pad->direct_repeat_at,0,sizeof pad->direct_repeat_at);
    pad->camera_latched=0;memset(&pad->flight,0,sizeof pad->flight);
    game->analog_flight=pad->flight;native_actions_controller(game,0,0);
}
static float shape(float value,float curve) {return copysignf(powf(fabsf(value),curve),value);}
void native_gamepad_update(NativeGamepad *pad,const NativeGamepadConfig *c,
                           const PhysicalGamepadState *physical,uint64_t now) {
    pad->held=pad->pulses=0;pad->raw=*physical;
    if(!c->enabled || !physical->connected) {memset(pad,0,sizeof *pad);return;}
    const uint32_t buttons=physical->buttons,changed=buttons^pad->previous,pressed=changed&buttons;
    const int modifier=(buttons&PAD_BIT(PAD_VIEW))!=0;
    if(pressed&PAD_BIT(PAD_VIEW)) {
        pad->modifier_used=0;
        /* A held normal action must be released, not reinterpreted as eject
         * or another combination when View is pressed afterwards. */
        pad->blocked|=buttons&~PAD_BIT(PAD_VIEW);
    }
    if((changed&PAD_BIT(PAD_VIEW)) && !modifier)
        pad->blocked|=buttons;
    pad->blocked&=buttons;
    float x=clamp(physical->left_x),y=clamp(physical->left_y),length=sqrtf(x*x+y*y);
    if(length<=c->deadzone) x=y=0;
    else {float gain=fminf(1,(length-c->deadzone)/(1-c->deadzone))/length;x*=gain;y*=gain;}
    pad->dead_x=x;pad->dead_y=y;
    pad->roll=shape(x,c->roll_curve);
    pad->pitch=shape(c->invert_pitch?y:-y,c->pitch_curve);
    pad->rudder=shape(clamp(physical->right_trigger-physical->left_trigger),c->rudder_curve);
    pad->flight.active=(x || y)?(1u<<NATIVE_AXIS_PITCH)|(1u<<NATIVE_AXIS_ROLL):0;
    if(pad->rudder) pad->flight.active|=1u<<NATIVE_AXIS_RUDDER;
    pad->flight.demand[NATIVE_AXIS_PITCH]=(int16_t)lroundf(pad->pitch*32767);
    pad->flight.demand[NATIVE_AXIS_ROLL]=(int16_t)lroundf(pad->roll*32767);
    pad->flight.demand[NATIVE_AXIS_RUDDER]=(int16_t)lroundf(pad->rudder*32767);
    for(unsigned b=0;b<PAD_BUTTON_COUNT;++b) {
        const uint32_t bit=PAD_BIT(b);
        if(!(buttons&bit)) {pad->repeat_at[b]=0;continue;}
        if(pad->blocked&bit) continue;
        const GameAction a=modifier?modified[b]:normal[b];
        if(a==ACTION_NONE) continue;
        if(modifier) pad->modifier_used=1;
        if(a==ACTION_FIRE) pad->held|=ACTION_BIT(a);
        else if(pulse(a,(pressed&bit)!=0,&pad->repeat_at[b],now)) pad->pulses|=ACTION_BIT(a);
    }
    const uint32_t direct_pressed=physical->direct_buttons&~pad->previous_direct;
    for(unsigned b=0;b<DIRECT_BUTTON_COUNT;++b) {
        const uint32_t bit=PAD_BIT(b);
        if(!(physical->direct_buttons&bit)) {pad->direct_repeat_at[b]=0;continue;}
        if(modifier) pad->modifier_used=1;
        if(pulse(direct[b],(direct_pressed&bit)!=0,&pad->direct_repeat_at[b],now))
            pad->pulses|=ACTION_BIT(direct[b]);
    }
    pad->previous_direct=physical->direct_buttons;
    if((changed&PAD_BIT(PAD_VIEW)) && !modifier && !pad->modifier_used) pad->pulses|=ACTION_BIT(ACTION_MAP);
    const float rx=clamp(physical->right_x),ry=clamp(physical->right_y);
    const float camera=fmaxf(fabsf(rx),fabsf(ry));
    if(camera<c->camera_release) pad->camera_latched=0;
    else if(camera>=c->camera_deadzone && !pad->camera_latched) {
        const GameAction a=fabsf(rx)>fabsf(ry)?(rx<0?ACTION_VIEW_LEFT:ACTION_VIEW_RIGHT):
            (ry<0?ACTION_VIEW_FORWARD:ACTION_VIEW_REAR);
        pad->pulses|=ACTION_BIT(a);pad->camera_latched=1;
        if(modifier) pad->modifier_used=1;
    }
    pad->previous=buttons;
}
void native_gamepad_apply(NativeGamepad *pad,NativeFrontend *game) {
    game->analog_flight=pad->flight;
    uint64_t commands=pad->pulses;
    native_storage_bind(&game->storage);
    const int piloting=native_flight_enabled(game) && native_game_image.post_input_aux && !native_game_image.recorder_mode;
    if(piloting!=pad->piloting) {pad->piloting=piloting;pad->throttle_valid=0;}
    /* Do not consume a lever movement while the original pause gate blocks the
     * request. On resume, reissue the actual lever position through C1B35A. */
    if(pad->raw.has_throttle && piloting && !native_game_image.post_input_event) {
        const int position=(int)lroundf(fmaxf(0,fminf(1,pad->raw.throttle))*120);
        const int difference=position-pad->throttle_position;
        /* Suppress a single source-count of lever jitter, without losing
         * either endpoint. Stationary hardware must not cancel a shortcut. */
        if(!pad->throttle_valid || difference>=2 || difference<=-2 ||
           (difference && (position==0 || position==120))) {
            pad->throttle_valid=1;pad->throttle_position=position;pad->afterburner=0;
            pad->normal_max=position==120 && (native_game_image.control[0].f02w&8);
            if(pad->normal_max) native_actions_throttle(game,ACTION_THROTTLE_DOWN);
            else native_game_image.function_key_level=(uint8_t)(position?position:255);
        }
    } else if(!pad->raw.has_throttle || !piloting) pad->throttle_valid=0;
    const GameAction throttle[]={ACTION_THROTTLE_UP,ACTION_THROTTLE_DOWN,ACTION_THROTTLE_MAX,ACTION_THROTTLE_MIN,ACTION_AFTERBURNER};
    for(unsigned i=0;i<sizeof throttle/sizeof *throttle;++i) if(commands&ACTION_BIT(throttle[i])) {
        pad->afterburner=throttle[i]==ACTION_AFTERBURNER;
        pad->normal_max=throttle[i]==ACTION_THROTTLE_MAX && (native_game_image.control[0].f02w&8);
        if(pad->normal_max) native_actions_throttle(game,ACTION_THROTTLE_DOWN);
        else native_actions_throttle(game,throttle[i]);
        commands&=~ACTION_BIT(throttle[i]);
    }
    native_storage_bind(&game->storage);
    if(pad->normal_max) {
        if(!pad->raw.connected || !native_flight_enabled(game) || native_game_image.recorder_mode) pad->normal_max=0;
        else if(!(native_game_image.control[0].f02w&8)) {
            native_actions_throttle(game,ACTION_THROTTLE_MAX);pad->normal_max=0;
        }
    }
    if(pad->afterburner) {
        if(!pad->raw.connected || !native_flight_enabled(game) || native_game_image.recorder_mode || (native_game_image.control[0].f02w&8)) pad->afterburner=0;
        else native_actions_throttle(game,ACTION_AFTERBURNER);
    }
    native_actions_controller(game,pad->held,commands);
}
