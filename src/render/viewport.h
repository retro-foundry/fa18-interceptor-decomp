#ifndef FA18_NATIVE_VIEWPORT_H
#define FA18_NATIVE_VIEWPORT_H
#include "game/frontend.h"
/* C17456 installs C1718E as a vertical-blank server (Exec interrupt 5).
 * Counters, bounded controls and viewport/fade run on PAL ticks, even waits. */
void native_viewport_initialize(NativeFrontend *game);
void native_viewport_tick(NativeFrontend *game);
void native_viewport_install_callback(NativeFrontend *game);
void native_viewport_remove_callback(NativeFrontend *game);
#endif
