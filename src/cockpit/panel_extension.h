#ifndef FA18_NATIVE_PANEL_EXTENSION_H
#define FA18_NATIVE_PANEL_EXTENSION_H
#include "render/widescreen.h"
/* Reveal scenery outside the original cockpit bitmap's rounded corners. */
void native_panel_clear_corners(NativeWidescreen *wide,int shift,int top);
#endif
