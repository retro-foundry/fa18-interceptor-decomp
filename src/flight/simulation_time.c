#include "flight/simulation_time.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static NativeSimulationTime *active;
void native_simulation_time_init(NativeSimulationTime *time,unsigned rate) {
    if(rate!=50 && rate!=60) abort();
    memset(time,0,sizeof *time);time->rate=rate;
    /* Reduce 74080/(rate*10287) exactly. Every old accumulator remainder
     * was a multiple of this common divisor, including signed increments.
     * This keeps ordinary position deltas within the native 32-bit divide. */
    const unsigned divisor=rate==60?20:10;
    time->numerator=74080u/divisor;time->denominator=rate*10287u/divisor;
    time->narrow_limit=(INT32_MAX-(int32_t)time->denominator)/(int32_t)time->numerator;
}
NativeSimulationTime *native_simulation_time_bind(NativeSimulationTime *time) {
    NativeSimulationTime *previous=active;active=time && time->rate?time:NULL;return previous;
}
void native_simulation_time_step(NativeSimulationTime *time) {
    ++time->steps;time->source_phase+=time->numerator;
    time->source_due=time->source_phase>=time->denominator;
    if(time->source_due) {time->source_phase-=time->denominator;++time->source_steps;}
}
int native_simulation_time_active(void) {return active!=NULL;}
int native_simulation_source_due(void) {return !active || active->source_due;}
static NativeSimulationField *field(uint32_t address) {
    if(!address) abort();
    unsigned hash=(address^(address>>9)^(address>>18))&(NATIVE_SIMULATION_FIELDS-1);
    for(unsigned probe=0;probe<NATIVE_SIMULATION_FIELDS;++probe) {
        NativeSimulationField *f=&active->fields[(hash+probe)&(NATIVE_SIMULATION_FIELDS-1)];
        if(!f->address || f->address==address) {f->address=address;return f;}
    }
    fputs("Simulation time accumulator capacity exceeded\n",stderr);abort();
}
int32_t native_simulation_delta(uint32_t address,int32_t increment) {
    if(!active) return increment;
    NativeSimulationField *f=field(address);const int32_t denominator=(int32_t)active->denominator;
    /* Ordinary rates, angles and countdowns fit hardware signed DIV.L.
     * Retain full precision for larger source motion increments. */
    const int32_t limit=active->narrow_limit;
    if(increment>=-limit && increment<=limit) {
        const int32_t numerator=increment*(int32_t)active->numerator+f->remainder;
        const int32_t result=numerator/denominator;
        f->remainder=numerator-result*denominator;f->applied=result;f->step=active->steps;return result;
    }
    const int64_t numerator=(int64_t)increment*active->numerator+f->remainder;
    const int32_t result=(int32_t)(numerator/denominator);
    f->remainder=(int32_t)(numerator-(int64_t)result*denominator);f->applied=result;f->step=active->steps;return result;
}
int32_t native_simulation_applied(uint32_t address,int32_t increment) {
    if(!active) return increment;
    NativeSimulationField *f=field(address);
    return f->step==active->steps?f->applied:0;
}
uint8_t native_simulation_byte(uint32_t address,uint8_t old,uint8_t target) {
    return (uint8_t)(old+native_simulation_delta(address,(int8_t)(target-old)));
}
uint16_t native_simulation_word(uint32_t address,uint16_t old,uint16_t target) {
    return (uint16_t)(old+native_simulation_delta(address,(int16_t)(target-old)));
}
uint32_t native_simulation_long(uint32_t address,uint32_t old,uint32_t target) {
    return old+(uint32_t)native_simulation_delta(address,(int32_t)(target-old));
}
uint16_t native_simulation_angle(uint32_t address,uint16_t old,uint16_t target) {
    if(!active) return target;
    if(old>=28800 || target>=28800) abort();
    int difference=(int)target-old;
    if(difference>14400) difference-=28800;
    if(difference<-14400) difference+=28800;
    int result=old+native_simulation_delta(address,difference);
    if(result<0) result+=28800;if(result>=28800) result-=28800;
    return (uint16_t)result;
}
void native_simulation_time_reset(uint32_t address,uint32_t bytes) {
    if(!active) return;
    for(unsigned i=0;i<NATIVE_SIMULATION_FIELDS;++i) {
        NativeSimulationField *f=&active->fields[i];
        if(f->address>=address && f->address-address<bytes) {f->remainder=0;f->applied=0;f->step=0;}
    }
}
