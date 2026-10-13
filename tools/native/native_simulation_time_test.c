#ifdef NDEBUG
#undef NDEBUG
#endif
#include "flight/simulation_time.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

static void exact_fraction(unsigned hz) {
    NativeSimulationTime time;native_simulation_time_init(&time,hz);
    native_simulation_time_bind(&time);
    int64_t remainder=0;uint32_t random=0x71329a45;
    for(unsigned i=0;i<100000;++i) {
        random=random*1664525u+1013904223u;
        int32_t increment=(int32_t)random;
        if(i%3==0) increment=(int16_t)random;
        if(i%97==0) increment=INT32_MIN;
        if(i%101==0) increment=INT32_MAX;
        native_simulation_time_step(&time);
        const int64_t numerator=(int64_t)increment*74080+remainder;
        const int32_t expected=(int32_t)(numerator/(hz*10287u));
        remainder=numerator-(int64_t)expected*(hz*10287u);
        assert(native_simulation_delta(1,increment)==expected);
        assert(native_simulation_applied(1,0)==expected);
        assert(time.source_steps==(uint64_t)(i+1)*74080/(hz*10287u));
    }
    native_simulation_time_bind(NULL);
}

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
    exact_fraction(50);exact_fraction(60);
    assert(native_simulation_delta(1,-2000000000)==-2000000000);
    assert(native_simulation_word(2,65535,0)==0);
    const int64_t pal=travel(50),ntsc=travel(60);assert(pal==ntsc);
    puts("Actual 50/60 Hz steps: equal ten-minute travel, turns, countdowns and signed long-motion precision");
    return 0;
}
