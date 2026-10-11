#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include "flight/cadence.h"

int main(void) {
    NativeFlightCadence cadence={.enabled=1};
    unsigned updates=0,previous=0,short_gaps=0;
    for(unsigned tick=1;tick<=30000;++tick) {
        if(!native_flight_cadence_due(&cadence,tick,1)) continue;
        if(previous) {
            assert(tick-previous==6 || tick-previous==7);
            short_gaps+=tick-previous==6;
        }
        previous=tick;++updates;
    }
    /* Ten minutes at 100 knots: each original level-flight update moves
     * 1200 << 2 units. Check actual distance against knots and wall time,
     * independently of the scheduler's rational deadline arithmetic. */
    const double meters=(updates-1)*4800.0*5.0/1024.0*.3048;
    const double expected=(previous-1)/50.0*100.0*1852.0/3600.0;
    assert(meters<=expected && expected-meters<100.0*1852.0/3600.0*.02);
    assert(short_gaps>200);
    /* Inactive scenes and long source waits cannot bank fast-forward work. */
    assert(native_flight_cadence_due(&cadence,40000,0));
    assert(native_flight_cadence_due(&cadence,50000,1));
    assert(!native_flight_cadence_due(&cadence,50001,1));
    assert(native_flight_cadence_due(&cadence,60000,1));
    assert(!native_flight_cadence_due(&cadence,60001,1));
    NativeFlightCadence original={0};
    for(unsigned tick=1;tick<=10;++tick) assert(native_flight_cadence_due(&original,tick,1));
    puts("Original displacement matches knots over ten minutes; PAL phase and scene/wait resets pass");
    return 0;
}
