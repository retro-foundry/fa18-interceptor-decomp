/* Wall-time budget for the original, unscaled aircraft update.
 * C3201A: 1024 position units = 5 feet. C31F4C: speed / 12 = knots.
 * C149BE/C14B16: normalized speed components << 2 become displacement.
 * The same orthonormal record matrix rotates all three position axes.
 * Thus one ordinary update represents (4*5*12/1024) feet per knot,
 * or 10287/74080 seconds, using 1 foot = .3048 m and 1 knot = 1852 m/h.
 * The original 67 ms cap alone cannot supply that budget on a fast host. */
#ifndef FA18_FLIGHT_CADENCE_H
#define FA18_FLIGHT_CADENCE_H
#include <stdint.h>
#include "platform/counter.h"

typedef struct {
    NativeCounter deadline;
    int enabled,active;
    /* external: an outside driver (lockstep) grants every source update, one per iteration of the original's main loop;
     * an update runs only while grants are outstanding */
    int external;unsigned granted,consumed;
} NativeFlightCadence;

/* PAL ticks expressed in the exact denominator of the update period:
 * 50 * 10287/74080 = 51435/7408. No rounding or frame-rate feedback. */
static int native_flight_cadence_due(NativeFlightCadence *cadence,unsigned tick,int flight) {
    if(cadence->external) { /* lockstep: every source update, on any screen, is one the driver granted */
        if(cadence->consumed==cadence->granted) return 0;
        ++cadence->consumed;return 1;
    }
    if(!cadence->enabled) return 1;
    if(!flight) { cadence->active=0;return 1; }
    const NativeCounter now=(NativeCounter)tick*7408u;
    if(!cadence->active) {
        cadence->active=1;cadence->deadline=now+51435u;return 1;
    }
    if(!native_counter_reached(now,cadence->deadline)) return 0;
    /* A scene pause/slow source owner must not bank a burst of flight work.
     * Keep fractional phase during ordinary PAL quantization (6/7 ticks). */
    if(now-cadence->deadline>=51435u) cadence->deadline=now;
    cadence->deadline+=51435u;
    return 1;
}
#endif
