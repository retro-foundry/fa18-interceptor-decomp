#ifndef FA18_NATIVE_WINDOW_H
#define FA18_NATIVE_WINDOW_H
#include <SDL.h>
/* Reserve SDL event entries before gameplay, preserving queued real input. */
int native_window_prepare(void);
/* Warm reusable render commands needed after a fullscreen resize. */
int native_window_prepare_renderer(SDL_Renderer *renderer,SDL_Texture *texture);
int native_window_fullscreen_key(SDL_Keycode key);
/* 1 consumes a window shortcut, 0 leaves it to game input, -1 reports SDL error.
 * Desktop fullscreen never selects an exclusive display mode. */
int native_window_event(SDL_Window *window,const SDL_Event *event);
#endif
