#ifndef FA18_BROWSER_H
#define FA18_BROWSER_H
#include <SDL3/SDL.h>
/* Browser compositor pacing and publication of SDL's fixed buffer to CSS. */
void native_browser_wait_frame(void);
int native_browser_prepare_window(SDL_Window *window,int width,int height);
/* Flush completed original pilot-file writes to browser storage. */
void native_browser_sync_saves(void);
#endif
