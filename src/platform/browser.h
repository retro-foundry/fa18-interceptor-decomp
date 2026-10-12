#ifndef FA18_BROWSER_H
#define FA18_BROWSER_H
#include <SDL.h>
/* Browser compositor pacing and the shell's fixed startup buffer size. */
void native_browser_wait_frame(void);
int native_browser_prepare_window(SDL_Window *window);
/* Flush completed original pilot-file writes to browser storage. */
void native_browser_sync_saves(void);
#endif
