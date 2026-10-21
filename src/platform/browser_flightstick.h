#ifndef FA18_BROWSER_FLIGHTSTICK_H
#define FA18_BROWSER_FLIGHTSTICK_H
#include "input/gamepad.h"
int native_browser_flightstick_configured(void);
int native_browser_flightstick_revision(void);
void native_browser_flightstick_read(PhysicalGamepadState *raw,char *name,unsigned capacity);
#endif
