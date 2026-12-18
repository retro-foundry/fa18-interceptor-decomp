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
#include <string.h>
static char test_keys[8],test_keys_large[256];
#define KEY(n) ((const void *)&test_keys[n])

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
        assert(native_simulation_delta(KEY(1),increment)==expected);
        assert(native_simulation_applied(KEY(1),0)==expected);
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
        distance+=native_simulation_delta(KEY(1),600*12*4);
        /* User-visible wall-time contract: one nautical mile at 600 knots
         * takes six seconds at either simulation rate. */
        if(i+1==6*hz) assert(llabs(distance-1852LL*256000/381)<=1);
        countdown+=native_simulation_delta(KEY(2),-1);
        angle=native_simulation_angle(KEY(3),angle,(uint16_t)((angle+80)%28800));
        large+=native_simulation_delta(KEY(4),i<hz*seconds/2?2000000000:-2000000000);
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
        state=(int16_t)native_simulation_rotation_response(KEY(1),(uint16_t)state,(uint16_t)target,&motion);
        total+=native_simulation_delta(KEY(2),(int16_t)motion);++steps;
        const double remaining=pow(.25,steps*rho);
        assert(fabs(state-initial*remaining)<3);
        assert(fabs(total-initial*(1-remaining)/3)<3);
    }
    native_simulation_time_reset(KEY(1),1);
    uint16_t motion;
    const uint16_t reset=native_simulation_rotation_response(KEY(1),0,0,&motion);
    assert(reset==0 && motion==0);
    native_simulation_time_bind(NULL);
    assert(native_simulation_rotation_response(KEY(1),123,456,&motion)==456 && motion==456);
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
        assert(native_simulation_delta(KEY(1),increment)==expected);
        assert(native_simulation_applied(KEY(1),0)==expected);
        assert(time.source_steps==(i+1)/7 && time.source_due==((i+1)%7==0));
        distance+=native_simulation_delta(KEY(2),600*12*4);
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
        state=(int16_t)native_simulation_control_response(KEY(1),(uint16_t)state,(uint16_t)target,shift);
        const int16_t motion=(int16_t)native_simulation_control_motion(KEY(1),(uint16_t)state);
        total+=native_simulation_delta(KEY(2),motion);++steps;
        const double remaining=pow(q,steps*rho);
        assert(fabs(state-initial*remaining)<3);
        assert(fabs(total-initial*q*(1-remaining)/(1-q))<3);
    }
    native_simulation_response_clear(KEY(1));
    assert(native_simulation_control_motion(KEY(1),(uint16_t)state)==(uint16_t)state);
    native_simulation_time_bind(NULL);
    assert(native_simulation_control_response(KEY(1),123,456,shift)==456);
    assert(native_simulation_control_motion(KEY(1),123)==123);
}
static void velocity_response(unsigned hz,int32_t initial) {
    NativeSimulationTime time;
#ifndef FA18_AMIGA
    if(hz==7) native_simulation_time_init_source_x7(&time);
    else
#endif
        native_simulation_time_init(&time,hz);
    native_simulation_time_bind(&time);
    const double rho=(double)time.numerator/time.denominator;
    int32_t state=initial,motion=0,total=0;
    assert(native_simulation_velocity_motion(KEY(1),initial)==initial);
    for(unsigned step=1;step<=10;++step) {
        native_simulation_time_step(&time);
        const int32_t target=state-(state>>2);
        state=native_simulation_velocity_response(KEY(1),state,target,&motion);
        assert(native_simulation_velocity_motion(KEY(1),state)==motion);
        assert(native_simulation_velocity_motion(KEY(2),123)==123);
        total+=native_simulation_delta(KEY(3),motion);
        const double remaining=pow(.75,step*rho);
        assert(fabs(state-initial*remaining)<5);
        assert(fabs(total-initial*3*(1-remaining))<5);
    }
    native_simulation_time_reset(KEY(1),3);
    assert(native_simulation_velocity_motion(KEY(1),123)==123);
    if(hz!=7) {
        const int32_t before=hz<=30?1:hz==50?5:8,target=hz<=30?-3:hz==50?-28:-52;
        const int32_t zero=native_simulation_velocity_response(KEY(4),before,target,&motion);
        assert(zero==0 && motion!=0 && native_simulation_velocity_motion(KEY(4),zero)==motion);
    }
    native_simulation_time_bind(NULL);
    assert(native_simulation_velocity_response(KEY(1),123,456,&motion)==456 && motion==456);
}
static void response_countdown(unsigned hz) {
    NativeSimulationTime time;native_simulation_time_init(&time,hz);
    native_simulation_time_bind(&time);int16_t value=20;
    for(unsigned step=1;step<=hz;++step) {
        native_simulation_time_step(&time);
        value=(int16_t)(value+native_simulation_delta(KEY(1),-1));
        const int64_t remaining=(int64_t)20*time.denominator-(int64_t)step*time.numerator;
        const int16_t lower=(int16_t)(remaining/time.denominator);
        assert(native_simulation_countdown_floor(KEY(1),value)==lower);
    }
    native_simulation_time_reset(KEY(1),1);
    assert(native_simulation_countdown_floor(KEY(1),123)==123);
    native_simulation_time_bind(NULL);
    assert(native_simulation_countdown_floor(KEY(1),123)==123);
}
static void velocity_precision(unsigned hz) {
    NativeSimulationTime time;native_simulation_time_init(&time,hz);
    native_simulation_time_bind(&time);
    const double rho=(double)time.numerator/time.denominator;
    const double response=(1-pow(.75,rho))/.25;
    const unsigned coefficients[2]={(unsigned)round(response*65536),
        (unsigned)round((rho-.75*response)/(.25*rho)*65536)};
    int64_t carry[2]={0};uint32_t random=0xabcda74;
    for(unsigned i=0;i<10000;++i) {
        random=random*1664525u+1013904223u;
        const int32_t error=i==0?INT32_MIN:i==1?INT32_MAX:(int32_t)random;
        native_simulation_time_step(&time);int32_t motion;
        const int32_t state=native_simulation_velocity_response(KEY(1),0,error,&motion);
        const int32_t actual[2]={state,motion};
        for(unsigned lane=0;lane<2;++lane) {
            const int64_t scaled=(int64_t)error*coefficients[lane]+carry[lane];
            const int32_t expected=(int32_t)(scaled/65536);
            carry[lane]=scaled-(int64_t)expected*65536;
            assert(actual[lane]==expected);
        }
    }
    native_simulation_time_bind(NULL);
}
static void range_rate_slow(unsigned hz) {
    NativeSimulationTime time;native_simulation_time_init(&time,hz);
    native_simulation_time_bind(&time);
    const int16_t differences[]={INT16_MIN,-1000,-1,0,1,1000,INT16_MAX};
    unsigned previous=0;
    for(unsigned step=1;step<=300;++step) {
        native_simulation_time_step(&time);
        if(!time.source_due) continue;
        const unsigned elapsed=step-previous;
        for(unsigned i=0;i<sizeof differences/sizeof *differences;++i) {
            const int16_t difference=differences[i];
            int16_t expected=difference;
            if(previous) {
                assert(hz==25?(elapsed==3 || elapsed==4):(elapsed==4 || elapsed==5));
                const uint32_t denominator=elapsed*time.numerator;
                const uint32_t q14=(time.denominator*16384u+denominator/2)/denominator;
                expected=(int16_t)((int64_t)difference*q14/16384);
            }
            assert(native_simulation_range_rate((const void *)&test_keys_large[i],difference)==expected);
        }
        previous=step;
    }
    /* A skipped HUD sample must keep the original accumulated difference. */
    for(unsigned i=0;i<12;++i)native_simulation_time_step(&time);
    assert(native_simulation_range_rate((const void *)&test_keys_large[0],1234)==1234);
    native_simulation_time_bind(NULL);
}
static void reset_ranges(void) {
    NativeSimulationTime *time=malloc(sizeof *time),*expected=malloc(sizeof *expected);
    assert(time && expected);
    native_simulation_time_init(time,60);
    native_simulation_time_bind(time);
    native_simulation_time_step(time);
    for(unsigned i=0;i<sizeof test_keys_large;++i)if(i%3u) {
        native_simulation_delta(&test_keys_large[i],(int32_t)i-118);
        native_simulation_control_response(&test_keys_large[i],(uint16_t)(i*13),17,1);
    }
    uint32_t random=17;
    for(unsigned trial=0;trial<256;++trial) {
        random=random*1664525u+1013904223u;
        const uintptr_t key=(uintptr_t)&test_keys_large[random>>24];
        const unsigned bytes=trial%9u?trial%9u:64u;
        for(unsigned i=0;i<NATIVE_SIMULATION_FIELDS;++i)if(time->fields[i].key) {
            NativeSimulationField *f=&time->fields[i];
            f->remainder=(int32_t)(i%100)-50;f->applied=17;
            f->rotation_remainder=5;f->rotation_motion_remainder=-3;
            f->step=f->response_step=time->steps;
        }
        memcpy(expected,time,sizeof *time);
        for(unsigned i=0;i<NATIVE_SIMULATION_FIELDS;++i) {
            NativeSimulationField *f=&expected->fields[i];
            if((uintptr_t)f->key>=key && (uintptr_t)f->key-key<bytes) {
                f->remainder=f->rotation_remainder=f->rotation_motion_remainder=0;
                f->applied=0;f->step=f->response_step=0;
            }
        }
        native_simulation_time_reset((const void *)key,bytes);
        assert(!memcmp(time,expected,sizeof *time));
    }
    for(unsigned i=0;i<NATIVE_SIMULATION_FIELDS;++i)if(time->fields[i].key) {
        NativeSimulationField *f=&time->fields[i];
        const int32_t remainder=f->remainder;
        assert(!native_simulation_delta(f->key,0));
        assert(f->remainder==remainder && !f->applied && f->step==time->steps);
    }
    native_simulation_time_bind(NULL);free(expected);free(time);
}
int main(void) {
    reset_ranges();
    exact_fraction(25);assert(travel(25)==travel(30));
    rotation_response(25,4000);rotation_response(25,-4000);
    control_response(25,1,4000);control_response(25,1,-4000);
    control_response(25,2,4000);control_response(25,2,-4000);
    velocity_response(25,90000);velocity_response(25,-90000);
    response_countdown(25);velocity_precision(25);range_rate_slow(25);
    exact_fraction(30);exact_fraction(50);exact_fraction(60);
    assert(native_simulation_delta(KEY(1),-2000000000)==-2000000000);
    assert(native_simulation_word(KEY(2),65535,0)==0);
    const int64_t slow=travel(30),pal=travel(50),ntsc=travel(60);assert(slow==pal && pal==ntsc);
    rotation_response(30,4000);rotation_response(30,-4000);
    rotation_response(50,4000);rotation_response(50,-4000);
    rotation_response(60,4000);rotation_response(60,-4000);
#ifndef FA18_AMIGA
    source_x7();
#endif
    for(unsigned shift=1;shift<=2;++shift) for(int sign=-1;sign<=1;sign+=2) {
        control_response(30,shift,(int16_t)(sign*4000));
        control_response(50,shift,(int16_t)(sign*4000));
        control_response(60,shift,(int16_t)(sign*4000));
#ifndef FA18_AMIGA
        control_response(7,shift,(int16_t)(sign*4000));
#endif
    }
    for(int sign=-1;sign<=1;sign+=2) {
        velocity_response(30,sign*90000);
        velocity_response(50,sign*90000);velocity_response(60,sign*90000);
#ifndef FA18_AMIGA
        velocity_response(7,sign*90000);
#endif
    }
    response_countdown(30);response_countdown(50);response_countdown(60);
    velocity_precision(30);velocity_precision(50);velocity_precision(60);
    range_rate_slow(30);
    puts("Actual 30/50/60 Hz steps: equal ten-minute travel, turns, countdowns and signed long-motion precision");
    return 0;
}
