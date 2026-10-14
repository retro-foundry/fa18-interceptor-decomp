#ifndef FA18_NATIVE_WINDOW_H
#define FA18_NATIVE_WINDOW_H
#include <SDL3/SDL.h>
/* Reserve SDL event entries and window state before gameplay, preserving
 * queued real input. Returns 0, or -1 with the SDL error set. */
int native_window_prepare(SDL_Window *window);
/* Warm reusable render commands needed after a fullscreen resize. */
int native_window_prepare_renderer(SDL_Renderer *renderer,SDL_Texture *texture);
int native_window_fullscreen_key(SDL_Keycode key);
/* 1 consumes a window shortcut, 0 leaves it to game input, -1 reports SDL error.
 * Desktop fullscreen never selects an exclusive display mode. */
int native_window_event(SDL_Window *window,const SDL_Event *event);
#endif
