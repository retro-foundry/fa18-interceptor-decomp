#ifdef NDEBUG
#undef NDEBUG
#endif
#include "flight/simulation_time.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* Independent constant-speed travel oracle, expressed in knots/metres,
 * source distance units and elapsed seconds, rather than frame counts. */
static int64_t travel(unsigned hz) {
    NativeSimulationTime *time=calloc(1,sizeof *time);assert(time);
    native_simulation_time_init(time,hz);native_simulation_time_bind(time);
    const unsigned seconds=600;int64_t distance=0,countdown=0,large=0;uint16_t angle=0;
    for(unsigned i=0;i<seconds*hz;++i) {
        native_simulation_time_step(time);
        distance+=native_simulation_delta(1,600*12*4);
        /* User-visible wall-time contract: one nautical mile at 600 knots
         * takes six seconds at either simulation rate. */
        if(i+1==6*hz) assert(llabs(distance-1852LL*256000/381)<=1);
        countdown+=native_simulation_delta(2,-1);
        angle=native_simulation_angle(3,angle,(uint16_t)((angle+80)%28800));
        large+=native_simulation_delta(4,i<hz*seconds/2?2000000000:-2000000000);
    }
    /* 600 knots for ten minutes = 100 nautical miles. Five feet per
     * 1024 position units; compare without floating-point rounding. */
    const int64_t expected=100LL*1852*256000/381;
    assert(llabs(distance-expected)<=1);
    const int64_t source_updates=600LL*74080/10287;
    assert(countdown==-source_updates && time->source_steps==source_updates);
    assert(angle==(uint16_t)((600LL*80*74080/10287)%28800));assert(!large);
    native_simulation_time_bind(NULL);free(time);return distance;
}
int main(void) {
    assert(native_simulation_delta(1,-2000000000)==-2000000000);
    assert(native_simulation_word(2,65535,0)==0);
    const int64_t pal=travel(50),ntsc=travel(60);assert(pal==ntsc);
    puts("Actual 50/60 Hz steps: equal ten-minute travel, turns, countdowns and signed long-motion precision");
    return 0;
}
