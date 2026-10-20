#ifndef FA18_ANALOG_FLIGHT_H
#define FA18_ANALOG_FLIGHT_H
#include <stdint.h>
/* Pilot demand only, Q15; the source's pitch/rudder/roll response remains
 * signed bytes at record +$28/$29/$2A, with limits 20/20/60. */
enum { NATIVE_AXIS_PITCH,NATIVE_AXIS_RUDDER,NATIVE_AXIS_ROLL,NATIVE_AXIS_COUNT };
typedef struct {
    int16_t demand[NATIVE_AXIS_COUNT];
    uint8_t active;
} NativeAnalogFlight;
NativeAnalogFlight *native_analog_flight_bind(NativeAnalogFlight *input);
int native_analog_flight_response(unsigned axis,int8_t old,int step,int limit,int8_t *result);
#endif
