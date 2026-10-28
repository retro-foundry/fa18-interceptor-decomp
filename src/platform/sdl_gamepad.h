#ifndef FA18_SDL_GAMEPAD_H
#define FA18_SDL_GAMEPAD_H
#include "input/gamepad.h"
#include <SDL3/SDL.h>
typedef struct {
    SDL_Gamepad *gamepad;
    SDL_Joystick *stick;
    SDL_JoystickID id;
    int rescan,focused,enabled,browser_flight;
    int browser_revision,capture_buttons,blocked_camera;
    uint32_t blocked_buttons,blocked_direct;
    NativeGamepadConfig config;
    NativeGamepad input;
    char name[160];
} NativeSdlGamepad;
int native_sdl_gamepad_open(NativeSdlGamepad *host,const NativeGamepadConfig *config);
void native_sdl_gamepad_event(NativeSdlGamepad *host,NativeFrontend *game,const SDL_Event *event);
int native_sdl_gamepad_poll(NativeSdlGamepad *host,NativeFrontend *game,uint64_t now_ms);
void native_sdl_gamepad_release(NativeSdlGamepad *host,NativeFrontend *game);
void native_sdl_gamepad_close(NativeSdlGamepad *host,NativeFrontend *game);
int native_sdl_gamepad_overlay(const NativeSdlGamepad *host,SDL_Renderer *renderer,const NativeFrontend *game);
#endif
