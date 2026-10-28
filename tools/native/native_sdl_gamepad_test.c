#ifdef NDEBUG
#undef NDEBUG
#endif
#include "platform/sdl_gamepad.h"
#include "platform/sdl_memory.h"
#include "platform/runtime_memory.h"
#include "game/globals.h"
#include "game/game_image.h"
#include <SDL3/SDL_main.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static void events(NativeSdlGamepad *host,NativeFrontend *g) {
    SDL_Event e;while(SDL_PollEvent(&e)) native_sdl_gamepad_event(host,g,&e);
}
static SDL_JoystickID device(int gamepad) {
    SDL_VirtualJoystickDesc d;SDL_INIT_INTERFACE(&d);
    d.type=gamepad?SDL_JOYSTICK_TYPE_GAMEPAD:SDL_JOYSTICK_TYPE_FLIGHT_STICK;
    d.name=gamepad?"Virtual Xbox test":"Virtual flight stick test";
    d.naxes=6;d.nbuttons=16;d.nhats=1;d.axis_mask=63;d.button_mask=0xffff;
    SDL_JoystickID id=SDL_AttachVirtualJoystick(&d);assert(id);return id;
}
int main(void) {
    assert(amiga_sdl_memory_install());SDL_SetMainReady();
    /* Attached physical controllers must not become the test's primary.
     * The virtual descriptors above leave VID/PID at zero. */
    assert(SDL_SetHint(SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT,"0x0000/0x0000"));
    assert(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMEPAD));
    NativeFrontend *g=calloc(1,sizeof *g);assert(g);g->screen=NATIVE_SCENE_SETUP;
    native_storage_bind(&g->storage);native_game_image.stage_callback=(enum StageRoutine)0xc10dae;
    native_game_image.mode_select=1;native_game_image.control[0].throttle_level=60;
    NativeGamepadConfig c;native_gamepad_defaults(&c);NativeSdlGamepad host;
    SDL_JoystickID first=device(1);assert(native_sdl_gamepad_open(&host,&c)==0);
    assert(host.id==first && host.gamepad);
    SDL_Joystick *inject=SDL_OpenJoystick(first);assert(inject);
    /* SDL's virtual trigger axes start at their signed lower endpoint. */
    assert(SDL_SetJoystickVirtualAxis(inject,4,-32768));assert(SDL_SetJoystickVirtualAxis(inject,5,-32768));
    assert(SDL_SetJoystickVirtualAxis(inject,0,16384));
    assert(SDL_SetJoystickVirtualButton(inject,SDL_GAMEPAD_BUTTON_SOUTH,true));
    SDL_UpdateJoysticks();events(&host,g);host.focused=1;
    amiga_runtime_memory_lock(1);
    assert(!native_sdl_gamepad_poll(&host,g,0));
    assert(g->analog_flight.demand[NATIVE_AXIS_ROLL]>0 && g->analog_flight.demand[NATIVE_AXIS_ROLL]<32767);
    assert(g->controller_actions&ACTION_BIT(ACTION_FIRE));
    native_actions_keyboard(g,' ',1);
    assert(!native_sdl_gamepad_poll(&host,g,1));
    assert(SDL_SetJoystickVirtualButton(inject,SDL_GAMEPAD_BUTTON_SOUTH,false));
    assert(SDL_SetJoystickVirtualButton(inject,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,true));
    SDL_UpdateJoysticks();assert(!native_sdl_gamepad_poll(&host,g,2));
    assert(host.input.raw.buttons==PAD_BIT(PAD_RB));
    assert(host.input.pulses==ACTION_BIT(ACTION_THROTTLE_UP));
    assert(native_game_image.function_key_level==72);
    assert(SDL_SetJoystickVirtualButton(inject,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,false));
    assert(SDL_SetJoystickVirtualButton(inject,SDL_GAMEPAD_BUTTON_START,true));
    SDL_UpdateJoysticks();assert(!native_sdl_gamepad_poll(&host,g,3));
    assert(host.input.raw.buttons==PAD_BIT(PAD_START));
    assert(host.input.pulses==ACTION_BIT(ACTION_PAUSE));
    assert(g->input_count>=2 && g->input_keys[g->input_count-2]==0x19);
    assert(SDL_SetJoystickVirtualButton(inject,SDL_GAMEPAD_BUTTON_START,false));
    SDL_UpdateJoysticks();assert(!native_sdl_gamepad_poll(&host,g,4));
    amiga_runtime_memory_lock(0);
    SDL_JoystickID second=device(0);events(&host,g);assert(!native_sdl_gamepad_poll(&host,g,2));assert(host.id==first);
    SDL_CloseJoystick(inject);assert(SDL_DetachVirtualJoystick(first));events(&host,g);
    assert(!native_sdl_gamepad_poll(&host,g,3));
    assert(!g->analog_flight.active && !g->controller_actions && (g->keyboard_actions&ACTION_BIT(ACTION_FIRE)));
    assert(!native_sdl_gamepad_poll(&host,g,4));assert(host.id==second && !host.gamepad);
    inject=SDL_OpenJoystick(second);assert(inject);
    assert(SDL_SetJoystickVirtualAxis(inject,0,-32768));assert(SDL_SetJoystickVirtualAxis(inject,1,32767));
    assert(SDL_SetJoystickVirtualAxis(inject,2,16384));assert(SDL_SetJoystickVirtualHat(inject,0,SDL_HAT_LEFT));
    SDL_UpdateJoysticks();assert(!native_sdl_gamepad_poll(&host,g,5));
    assert(g->analog_flight.demand[NATIVE_AXIS_ROLL]<0 && g->analog_flight.demand[NATIVE_AXIS_PITCH]<0);
    assert(g->analog_flight.demand[NATIVE_AXIS_RUDDER]>0);
    assert(host.input.pulses&ACTION_BIT(ACTION_VIEW_LEFT));
    host.config.stick_throttle_axis=3;
    assert(SDL_SetJoystickVirtualAxis(inject,2,50));assert(SDL_SetJoystickVirtualAxis(inject,3,16384));
    SDL_UpdateJoysticks();assert(!native_sdl_gamepad_poll(&host,g,6));
    assert(!(g->analog_flight.active&(1u<<NATIVE_AXIS_RUDDER)));
    assert(host.input.raw.has_throttle && host.input.raw.throttle>.24f && host.input.raw.throttle<.26f);
    /* Opening an editor releases inputs, preserves lever history and blocks
     * a held button/hat until it is physically released. */
    assert(SDL_SetJoystickVirtualButton(inject,0,true));
    SDL_UpdateJoysticks();assert(!native_sdl_gamepad_poll(&host,g,7));
    host.input.throttle_valid=1;host.input.throttle_position=30;host.input.piloting=1;
    native_sdl_gamepad_release(&host,g);
    assert(!g->controller_actions && !g->analog_flight.active);
    assert(host.input.throttle_valid && host.input.throttle_position==30);
    assert(!native_sdl_gamepad_poll(&host,g,8));assert(!host.input.held && !host.input.pulses);
    assert(SDL_SetJoystickVirtualButton(inject,0,false));assert(SDL_SetJoystickVirtualHat(inject,0,SDL_HAT_CENTERED));
    SDL_UpdateJoysticks();assert(!native_sdl_gamepad_poll(&host,g,9));
    assert(SDL_SetJoystickVirtualButton(inject,0,true));
    SDL_UpdateJoysticks();assert(!native_sdl_gamepad_poll(&host,g,10));
    assert(host.input.held==ACTION_BIT(ACTION_FIRE));
    SDL_Event lost={0};lost.type=SDL_EVENT_WINDOW_FOCUS_LOST;native_sdl_gamepad_event(&host,g,&lost);
    assert(!g->controller_actions && !g->keyboard_actions && !g->analog_flight.active);
    SDL_CloseJoystick(inject);assert(SDL_DetachVirtualJoystick(second));events(&host,g);
    assert(!native_sdl_gamepad_poll(&host,g,6));
    SDL_JoystickID third=device(1);events(&host,g);
    assert(!native_sdl_gamepad_poll(&host,g,7));assert(host.id==third);
    assert(!amiga_runtime_memory_violations() && !amiga_sdl_memory_stats().failures);
    native_sdl_gamepad_close(&host,g);assert(SDL_DetachVirtualJoystick(third));SDL_Quit();free(g);
    puts("SDL virtual gamepad/stick: startup, axes, hats, fire, RB throttle/Menu pause, hot plug, stable primary, disconnect neutralization, keyboard coexistence, focus loss and reconnect pass; zero project heap violations");
    return 0;
}
