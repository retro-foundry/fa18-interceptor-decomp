#include "input/analog_flight.h"
#include <stddef.h>
static NativeAnalogFlight *pilot;
NativeAnalogFlight *native_analog_flight_bind(NativeAnalogFlight *input) {
    NativeAnalogFlight *previous=pilot;pilot=input;return previous;
}
int native_analog_flight_response(unsigned axis,int8_t old,int step,int limit,int8_t *result) {
    if(!pilot || !(pilot->active&(1u<<axis))) return 0;
    const int request=pilot->demand[axis];
    const int target=request<0?-((-request*limit+16383)/32767):(request*limit+16383)/32767;
    /* C1B27E's ramp: neutral clears immediately, reversing starts at one
     * signed increment. Intermediate targets retain the original slew and
     * full-deflection limits; no attitude/aerodynamic field is replaced. */
    int value=old;
    if(!target) value=0;
    else {
        if((target>0 && value<0) || (target<0 && value>0)) value=0;
        if(value<target) {value+=step;if(value>target) value=target;}
        else if(value>target) {value-=step;if(value<target) value=target;}
    }
    *result=(int8_t)value;return 1;
}
