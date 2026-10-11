#ifndef FA18_NATIVE_PANEL_EXTENSION_H
#define FA18_NATIVE_PANEL_EXTENSION_H
#include "render/widescreen.h"
/* Presentation-only changes to the user's extended cockpit silhouette. */
void native_panel_clear_corners(NativeWidescreen *wide,int shift,int top);
void native_panel_extend(NativeWidescreen *wide,int left,int top);
#endif
