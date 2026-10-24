#ifndef FA18_BROWSER_H
#define FA18_BROWSER_H
#include <SDL3/SDL.h>
/* Browser pacing, physical display surface and optional window-following view. */
/* AudioContext seconds are monotonic and stop advancing during suspension. */
double native_browser_wait_frame(void);
double native_browser_audio_time(void);
void native_browser_stop(void);
int native_browser_take_input_reset(void);
int native_browser_prepare_window(SDL_Window *window,int width,int height);
int native_browser_update_window(SDL_Window *window);
/* Returns zero for a pinned ratio, otherwise the current visible aspect. */
int native_browser_window_aspect(unsigned *width,unsigned *height);
/* Flush completed original pilot-file writes to browser storage. */
void native_browser_sync_saves(void);
#endif
