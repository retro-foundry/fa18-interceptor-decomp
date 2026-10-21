/* Browser flight hardware has no standard gamepad mapping. The launcher learns
 * actual controls, including independent USB throttle devices. This transport
 * supplies the same physical state as SDL; shaping, command ownership and the
 * original C1B27E/C1B35A consumers remain in the shared input layer. */
#include "platform/browser_flightstick.h"
#include <emscripten.h>
EM_JS(int,native_browser_flightstick_configured,(void),{
    return !!Module['fa18FlightInput'];
});
EM_JS(int,native_browser_flightstick_revision,(void),{
    return Module['fa18FlightRevision'] || 0;
});
EM_JS(unsigned,read_channels,(float *channels,char *name,unsigned capacity),{
    const input=Module['fa18FlightInput'];
    const state=input.sample();
    for(let i=0;i<10;++i) HEAPF32[(channels>>2)+i]=state.values[i];
    stringToUTF8(state.name,name,capacity);
    return state.direct ?? 0; // Optional controls are absent in older setups.
});
void native_browser_flightstick_read(PhysicalGamepadState *raw,char *name,unsigned capacity) {
    float values[10];raw->direct_buttons=read_channels(values,name,capacity);
    raw->connected=(int)values[0];raw->left_x=values[1];raw->left_y=values[2];
    raw->right_x=values[3];raw->right_y=values[4];
    raw->left_trigger=values[5];raw->right_trigger=values[6];
    raw->throttle=values[7];raw->has_throttle=(int)values[8];raw->buttons=(uint32_t)values[9];
}
