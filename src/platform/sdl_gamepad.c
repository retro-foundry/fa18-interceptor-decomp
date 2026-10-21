#include "platform/sdl_gamepad.h"
#include "game/globals.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#ifdef __EMSCRIPTEN__
#include "platform/browser_flightstick.h"
#endif
static void close_device(NativeSdlGamepad *h) {
    if(h->gamepad) SDL_CloseGamepad(h->gamepad);
    else if(h->stick) SDL_CloseJoystick(h->stick);
    h->gamepad=NULL;h->stick=NULL;h->id=0;h->name[0]=0;
}
static bool prepare_mapping(SDL_JoystickID id) {
#ifdef __EMSCRIPTEN__
    /* SDL's Emscripten database only ships a generic Xbox layout. Windows
     * raw SN30 Pro USB reports use b7 for RB, not Menu. Match the unmapped
     * Windows subtype from SDL_sysjoystick.c; browser-standard reports have
     * bit 7 set and must keep their already-normalized Xbox mapping.
     * Bindings: SDL_gamepad_db.h, Windows SN30 Pro USB firmware v2.00. */
    const SDL_GUID guid=SDL_GetJoystickGUIDForID(id);
    if(guid.data[15]==5 && SDL_GetJoystickVendorForID(id)==0x2dc8 &&
       SDL_GetJoystickProductForID(id)==0x6001) {
        return SDL_SetGamepadMapping(id,
            "*,8BitDo SN30 Pro,a:b1,b:b0,x:b4,y:b3,back:b10,start:b11,guide:b12,"
            "leftshoulder:b6,rightshoulder:b7,leftstick:b13,rightstick:b14,"
            "lefttrigger:b8,righttrigger:b9,leftx:a0,lefty:a1,rightx:a2,righty:a3,"
            "dpup:h0.1,dpdown:h0.4,dpleft:h0.8,dpright:h0.2,");
    }
#else
    (void)id;
#endif
    return true;
}
static int select_device(NativeSdlGamepad *h) {
    int count=0;SDL_JoystickID *ids=SDL_GetJoysticks(&count);
    if(!ids) return -1;
    for(int i=0;i<count;++i) {
        if(!prepare_mapping(ids[i])) {SDL_free(ids);return -1;}
        if(SDL_IsGamepad(ids[i])) {
            h->gamepad=SDL_OpenGamepad(ids[i]);
            if(!h->gamepad) {SDL_free(ids);return -1;}
            h->stick=SDL_GetGamepadJoystick(h->gamepad);
            h->id=ids[i];break;
        }
        if(SDL_GetJoystickTypeForID(ids[i])==SDL_JOYSTICK_TYPE_FLIGHT_STICK ||
           SDL_GetJoystickTypeForID(ids[i])==SDL_JOYSTICK_TYPE_UNKNOWN) {
            SDL_Joystick *stick=SDL_OpenJoystick(ids[i]);
            if(!stick) {SDL_free(ids);return -1;}
            const int axes=SDL_GetNumJoystickAxes(stick);
            if(axes>h->config.stick_roll_axis && axes>h->config.stick_pitch_axis) {
                h->stick=stick;h->id=ids[i];break;
            }
            SDL_CloseJoystick(stick);
        }
    }
    SDL_free(ids);h->rescan=0;
    if(h->id) {
        snprintf(h->name,sizeof h->name,"%s",SDL_GetJoystickName(h->stick));
        if(h->config.debug) {
            char guid[33];SDL_GUIDToString(SDL_GetJoystickGUID(h->stick),guid,sizeof guid);
            char *mapping=h->gamepad?SDL_GetGamepadMapping(h->gamepad):NULL;
            printf("Controller: %s; GUID %s; mapping %s\n",h->name,guid,mapping?mapping:"raw joystick");
            SDL_free(mapping);
        }
    }
    return 0;
}
int native_sdl_gamepad_open(NativeSdlGamepad *h,const NativeGamepadConfig *config) {
    memset(h,0,sizeof *h);h->config=*config;h->focused=1;
    if(!config->enabled) return 0;
    if(!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) return -1;
    h->enabled=1;h->rescan=1;
#ifdef __EMSCRIPTEN__
    h->browser_flight=native_browser_flightstick_configured();
    h->browser_revision=native_browser_flightstick_revision();
    if(h->browser_flight) return 0;
#endif
    return select_device(h);
}
void native_sdl_gamepad_event(NativeSdlGamepad *h,NativeFrontend *game,const SDL_Event *event) {
    if(event->type==SDL_EVENT_JOYSTICK_ADDED || event->type==SDL_EVENT_GAMEPAD_ADDED ||
       event->type==SDL_EVENT_GAMEPAD_REMAPPED) h->rescan=1;
    if(event->type==SDL_EVENT_WINDOW_FOCUS_LOST) {
        h->focused=0;native_actions_release_keyboard(game);
        const PhysicalGamepadState neutral={0};native_gamepad_update(&h->input,&h->config,&neutral,0);
        native_gamepad_apply(&h->input,game);
    } else if(event->type==SDL_EVENT_WINDOW_FOCUS_GAINED) h->focused=1;
}
static float signed_axis(Sint16 value) {return value<0?value/32768.0f:value/32767.0f;}
static float stick_axis(NativeSdlGamepad *h,int axis) {
    return axis>=0 && axis<SDL_GetNumJoystickAxes(h->stick)?signed_axis(SDL_GetJoystickAxis(h->stick,axis)):0;
}
static float rudder_deadzone(float value,float deadzone) {
    return fabsf(value)<=deadzone?0:copysignf((fabsf(value)-deadzone)/(1-deadzone),value);
}
void native_sdl_gamepad_release(NativeSdlGamepad *h,NativeFrontend *game) {
    native_gamepad_release(&h->input,game);h->capture_buttons=1;
    h->blocked_buttons=h->blocked_direct=0;h->blocked_camera=0;
}
static void filter_resumed_buttons(NativeSdlGamepad *h,PhysicalGamepadState *raw) {
    if(!raw->connected) return;
    if(h->capture_buttons) {
        h->blocked_buttons=raw->buttons;h->blocked_direct=raw->direct_buttons;
        h->blocked_camera=raw->right_x!=0 || raw->right_y!=0;h->capture_buttons=0;
    }
    h->blocked_buttons&=raw->buttons;raw->buttons&=~h->blocked_buttons;
    h->blocked_direct&=raw->direct_buttons;raw->direct_buttons&=~h->blocked_direct;
    if(h->blocked_camera) {
        if(fmaxf(fabsf(raw->right_x),fabsf(raw->right_y))<h->config.camera_release) h->blocked_camera=0;
        raw->right_x=raw->right_y=0;
    }
}
int native_sdl_gamepad_poll(NativeSdlGamepad *h,NativeFrontend *game,uint64_t now) {
    PhysicalGamepadState raw={0};
#ifdef __EMSCRIPTEN__
    const int configured=native_browser_flightstick_configured(),revision=native_browser_flightstick_revision();
    if(configured!=h->browser_flight || revision!=h->browser_revision) {
        native_sdl_gamepad_release(h,game);
        if(configured!=h->browser_flight) {close_device(h);h->rescan=1;}
        h->browser_flight=configured;h->browser_revision=revision;
    }
    if(h->browser_flight) {
        if(h->focused) {
            native_browser_flightstick_read(&raw,h->name,sizeof h->name);
            const float rudder=rudder_deadzone(raw.right_trigger-raw.left_trigger,h->config.deadzone);
            raw.left_trigger=fmaxf(0,-rudder);raw.right_trigger=fmaxf(0,rudder);
        }
        filter_resumed_buttons(h,&raw);
        native_gamepad_update(&h->input,&h->config,&raw,now);
        native_gamepad_apply(&h->input,game);return 0;
    }
#endif
    if(h->enabled && h->stick && !SDL_JoystickConnected(h->stick)) {
        close_device(h);h->rescan=1;
        /* Publish a neutral interval before another primary can take over. */
        native_gamepad_update(&h->input,&h->config,&raw,now);native_gamepad_apply(&h->input,game);return 0;
    }
    if(h->enabled && !h->id && h->rescan && select_device(h)) return -1;
    if(h->id && h->focused) {
        raw.connected=1;
        if(h->gamepad) {
            raw.left_x=signed_axis(SDL_GetGamepadAxis(h->gamepad,SDL_GAMEPAD_AXIS_LEFTX));
            raw.left_y=signed_axis(SDL_GetGamepadAxis(h->gamepad,SDL_GAMEPAD_AXIS_LEFTY));
            raw.right_x=signed_axis(SDL_GetGamepadAxis(h->gamepad,SDL_GAMEPAD_AXIS_RIGHTX));
            raw.right_y=signed_axis(SDL_GetGamepadAxis(h->gamepad,SDL_GAMEPAD_AXIS_RIGHTY));
            raw.left_trigger=fmaxf(0,SDL_GetGamepadAxis(h->gamepad,SDL_GAMEPAD_AXIS_LEFT_TRIGGER)/32767.0f);
            raw.right_trigger=fmaxf(0,SDL_GetGamepadAxis(h->gamepad,SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)/32767.0f);
            static const SDL_GamepadButton buttons[PAD_BUTTON_COUNT]={SDL_GAMEPAD_BUTTON_SOUTH,SDL_GAMEPAD_BUTTON_EAST,
                SDL_GAMEPAD_BUTTON_WEST,SDL_GAMEPAD_BUTTON_NORTH,SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,
                SDL_GAMEPAD_BUTTON_BACK,SDL_GAMEPAD_BUTTON_START,SDL_GAMEPAD_BUTTON_LEFT_STICK,SDL_GAMEPAD_BUTTON_RIGHT_STICK,
                SDL_GAMEPAD_BUTTON_DPAD_UP,SDL_GAMEPAD_BUTTON_DPAD_DOWN,SDL_GAMEPAD_BUTTON_DPAD_LEFT,SDL_GAMEPAD_BUTTON_DPAD_RIGHT};
            for(unsigned b=0;b<PAD_BUTTON_COUNT;++b) if(SDL_GetGamepadButton(h->gamepad,buttons[b])) raw.buttons|=PAD_BIT(b);
        } else {
            raw.left_x=stick_axis(h,h->config.stick_roll_axis);raw.left_y=stick_axis(h,h->config.stick_pitch_axis);
            raw.right_x=stick_axis(h,h->config.stick_look_x_axis);raw.right_y=stick_axis(h,h->config.stick_look_y_axis);
            float rudder=stick_axis(h,h->config.stick_rudder_axis);
            /* A centred twist axis may jitter. Retain original keyboard
             * rudder ownership inside the configured stick deadzone. */
            rudder=rudder_deadzone(rudder,h->config.deadzone);
            raw.left_trigger=fmaxf(0,-rudder);raw.right_trigger=fmaxf(0,rudder);
            if(h->config.stick_throttle_axis>=0 && h->config.stick_throttle_axis<SDL_GetNumJoystickAxes(h->stick)) {
                const float throttle=stick_axis(h,h->config.stick_throttle_axis);
                raw.throttle=(1+(h->config.stick_throttle_invert?-throttle:throttle))*.5f;raw.has_throttle=1;
            }
            const int count=SDL_GetNumJoystickButtons(h->stick);
            for(unsigned b=0;b<PAD_BUTTON_COUNT;++b) {
                const int button=h->config.stick_buttons[b];
                if(button>=0 && button<count && SDL_GetJoystickButton(h->stick,button)) raw.buttons|=PAD_BIT(b);
            }
            if(SDL_GetNumJoystickHats(h->stick)>0) {
                const Uint8 hat=SDL_GetJoystickHat(h->stick,0);
                if(h->config.stick_hat_camera) {
                    raw.right_x=(hat&SDL_HAT_LEFT)?-1:(hat&SDL_HAT_RIGHT)?1:0;
                    raw.right_y=(hat&SDL_HAT_UP)?-1:(hat&SDL_HAT_DOWN)?1:0;
                } else {
                if(hat&SDL_HAT_UP) raw.buttons|=PAD_BIT(PAD_UP);
                if(hat&SDL_HAT_DOWN) raw.buttons|=PAD_BIT(PAD_DOWN);
                if(hat&SDL_HAT_LEFT) raw.buttons|=PAD_BIT(PAD_LEFT);
                if(hat&SDL_HAT_RIGHT) raw.buttons|=PAD_BIT(PAD_RIGHT);
                }
            }
        }
    }
    filter_resumed_buttons(h,&raw);
    native_gamepad_update(&h->input,&h->config,&raw,now);native_gamepad_apply(&h->input,game);return 0;
}
void native_sdl_gamepad_close(NativeSdlGamepad *h,NativeFrontend *game) {
    close_device(h);
    memset(&h->input,0,sizeof h->input);if(game) native_gamepad_apply(&h->input,game);
    if(h->enabled) SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
    h->enabled=0;
}
int native_sdl_gamepad_overlay(const NativeSdlGamepad *h,SDL_Renderer *renderer,const NativeFrontend *game) {
    if(!h->config.debug) return 0;
    const NativeGamepad *p=&h->input;
    const uint8_t *response=game->storage.source+CONTROL_RECORDS+0x28-0xc00000u;
    char text[1100];int length=snprintf(text,sizeof text,
        "Controller: %.80s\nLX %+.3f LY %+.3f RX %+.3f RY %+.3f LT %.3f RT %.3f\n"
        "Deadzone X %+.3f Y %+.3f\nPitch %+.3f Roll %+.3f Rudder %+.3f\n"
        "Demand Q15: pitch %d roll %d rudder %d\nResponse: pitch %d/20 roll %d/60 rudder %d/20\nView modifier: %s\n",
        p->raw.connected?h->name:"disconnected",p->raw.left_x,p->raw.left_y,p->raw.right_x,p->raw.right_y,
        p->raw.left_trigger,p->raw.right_trigger,p->dead_x,p->dead_y,p->pitch,p->roll,p->rudder,
        p->flight.demand[0],p->flight.demand[2],p->flight.demand[1],
        (int8_t)response[0],(int8_t)response[2],(int8_t)response[1],p->previous&PAD_BIT(PAD_VIEW)?"ON":"OFF");
    for(unsigned a=1;a<ACTION_COUNT && length>0 && length<(int)sizeof text;++a)
        if((p->held|p->pulses)&ACTION_BIT(a)) length+=snprintf(text+length,sizeof text-(size_t)length,"%s ",native_action_name((GameAction)a));
    if(!SDL_SetRenderLogicalPresentation(renderer,0,0,SDL_LOGICAL_PRESENTATION_DISABLED)) return -1;
    const SDL_FRect background={8,8,760,150};
    if(!SDL_SetRenderDrawColor(renderer,0,0,0,220) || !SDL_RenderFillRect(renderer,&background) ||
       !SDL_SetRenderDrawColor(renderer,255,255,255,255)) return -1;
    /* SDL 3.2 debug text skips control characters rather than laying out
     * multiline text. Keep each diagnostic line in physical screen pixels. */
    float y=12;
    for(char *line=text;*line;) {
        char *end=strchr(line,'\n');if(end) *end=0;
        if(!SDL_RenderDebugText(renderer,12,y,line)) return -1;
        y+=12;if(!end) break;line=end+1;
    }
    return SDL_SetRenderDrawColor(renderer,0,0,0,255)?0:-1;
}
