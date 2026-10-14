#ifdef NDEBUG
#undef NDEBUG
#endif
#include "flight/simulation_time.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <math.h>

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
/* The two source half sums retain 1/4 of the old response and then rotate
 * by the new response. Check the joint map at each fine time through one source quantum.
 * A linearly scaled filter or using its final state as the motion rate
 * fails by hundreds of words here. The original table's angle unit is eight
 * words; the independent analytical tolerance is three words. */
static void rotation_response(unsigned hz,int16_t initial) {
    NativeSimulationTime time;
#ifndef FA18_AMIGA
    if(hz==7) native_simulation_time_init_source_x7(&time);
    else
#endif
        native_simulation_time_init(&time,hz);
    native_simulation_time_bind(&time);
    const double rho=(double)time.numerator/time.denominator;
    int16_t state=initial;int32_t total=0;unsigned steps=0;
    while(steps*rho<1) {
        /* Source C2D4B2 halves (old+input), then (input+that), with input=0. */
        const int16_t target=(int16_t)((state>>1)>>1);uint16_t motion;
        native_simulation_time_step(&time);
        state=(int16_t)native_simulation_rotation_response(1,(uint16_t)state,(uint16_t)target,&motion);
        total+=native_simulation_delta(2,(int16_t)motion);++steps;
        const double remaining=pow(.25,steps*rho);
        assert(fabs(state-initial*remaining)<3);
        assert(fabs(total-initial*(1-remaining)/3)<3);
    }
    native_simulation_time_reset(1,1);
    uint16_t motion;
    const uint16_t reset=native_simulation_rotation_response(1,0,0,&motion);
    assert(reset==0 && motion==0);
    native_simulation_time_bind(NULL);
    assert(native_simulation_rotation_response(1,123,456,&motion)==456 && motion==456);
}
#ifndef FA18_AMIGA
static void source_x7(void) {
    NativeSimulationTime time;native_simulation_time_init_source_x7(&time);
    native_simulation_time_bind(&time);
    int64_t remainder=0;uint32_t random=0x71329a45;
    int64_t distance=0;
    for(unsigned i=0;i<100002;++i) {
        random=random*1664525u+1013904223u;
        int32_t increment=(int32_t)random;
        if(i%3==0) increment=(int16_t)random;
        if(i%97==0) increment=INT32_MIN;
        if(i%101==0) increment=INT32_MAX;
        native_simulation_time_step(&time);
        const int64_t total=increment+remainder;
        const int32_t expected=(int32_t)(total/7);
        remainder=total-(int64_t)expected*7;
        assert(native_simulation_delta(1,increment)==expected);
        assert(native_simulation_applied(1,0)==expected);
        assert(time.source_steps==(i+1)/7 && time.source_due==((i+1)%7==0));
        distance+=native_simulation_delta(2,600*12*4);
        if((i+1)%7==0) assert(distance==(int64_t)(i+1)/7*(600*12*4));
    }
    native_simulation_time_bind(NULL);
    rotation_response(7,4000);rotation_response(7,-4000);
}
#endif
static void control_response(unsigned hz,unsigned shift,int16_t initial) {
    NativeSimulationTime time;
#ifndef FA18_AMIGA
    if(hz==7) native_simulation_time_init_source_x7(&time);
    else
#endif
        native_simulation_time_init(&time,hz);
    native_simulation_time_bind(&time);
    const double rho=(double)time.numerator/time.denominator,q=1.0-1.0/(1u<<shift);
    int16_t state=initial;int32_t total=0;unsigned steps=0;
    while(steps*rho<1) {
        const int16_t target=(int16_t)(state-(state>>shift));
        native_simulation_time_step(&time);
        state=(int16_t)native_simulation_control_response(1,(uint16_t)state,(uint16_t)target,shift);
        const int16_t motion=(int16_t)native_simulation_control_motion(1,(uint16_t)state);
        total+=native_simulation_delta(2,motion);++steps;
        const double remaining=pow(q,steps*rho);
        assert(fabs(state-initial*remaining)<3);
        assert(fabs(total-initial*q*(1-remaining)/(1-q))<3);
    }
    native_simulation_response_clear(1);
    assert(native_simulation_control_motion(1,(uint16_t)state)==(uint16_t)state);
    native_simulation_time_bind(NULL);
    assert(native_simulation_control_response(1,123,456,shift)==456);
    assert(native_simulation_control_motion(1,123)==123);
}
int main(void) {
    exact_fraction(50);exact_fraction(60);
    assert(native_simulation_delta(1,-2000000000)==-2000000000);
    assert(native_simulation_word(2,65535,0)==0);
    const int64_t pal=travel(50),ntsc=travel(60);assert(pal==ntsc);
    rotation_response(50,4000);rotation_response(50,-4000);
    rotation_response(60,4000);rotation_response(60,-4000);
#ifndef FA18_AMIGA
    source_x7();
#endif
    for(unsigned shift=1;shift<=2;++shift) for(int sign=-1;sign<=1;sign+=2) {
        control_response(50,shift,(int16_t)(sign*4000));
        control_response(60,shift,(int16_t)(sign*4000));
#ifndef FA18_AMIGA
        control_response(7,shift,(int16_t)(sign*4000));
#endif
    }
    puts("Actual 50/60 Hz steps: equal ten-minute travel, turns, countdowns and signed long-motion precision");
    return 0;
}
