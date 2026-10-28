#ifndef FA18_SIMULATION_TIME_H
#define FA18_SIMULATION_TIME_H
#include <stdint.h>

/* C149BE/C14B16 movement and C31F4C/C3201A speed/distance scales establish
 * 10287/74080 seconds per unscaled source increment. The Amiga adapter
 * integrates those increments at its selected 30/50/60 Hz simulation rate.
 * Remainders retain sub-unit motion/control/countdown precision. */
enum { NATIVE_SIMULATION_FIELDS=1024 };
typedef struct {
    const void *key;
    int32_t remainder;
    int32_t applied;
    int32_t rotation_remainder,rotation_motion_remainder;
    unsigned step,response_step;
    uint16_t response_state,response_motion;
} NativeSimulationField;
typedef struct {
    unsigned rate,steps,source_steps;
    uint32_t numerator,denominator,source_phase;
    const uint32_t (*whole)[256];
    const uint16_t (*remainder)[256];
    int source_due;
    NativeSimulationField fields[NATIVE_SIMULATION_FIELDS];
} NativeSimulationTime;
void native_simulation_time_init(NativeSimulationTime *time,unsigned rate);
#ifndef FA18_AMIGA
enum { NATIVE_SIMULATION_X7_HZ_NUMERATOR=518560, NATIVE_SIMULATION_X7_HZ_DENOMINATOR=10287 };
/* Desktop qualification of seven equal steps per calibrated source interval.
 * The internal rate flag stays 50; the diagnostic clock supplies the exact
 * 518560/10287 Hz timestamps. This does not select a shipping timing policy. */
void native_simulation_time_init_source_x7(NativeSimulationTime *time);
#endif
NativeSimulationTime *native_simulation_time_bind(NativeSimulationTime *time);
void native_simulation_time_step(NativeSimulationTime *time);
int native_simulation_time_active(void);
int native_simulation_source_due(void);
/* The key identifies the original numeric accumulator (a pointer to its field); calls are made at
 * time-dependent arithmetic, never at pointers, flags, teleports or setup. */
int32_t native_simulation_delta(const void *key,int32_t source_increment);
int32_t native_simulation_applied(const void *key,int32_t source_increment);
int native_simulation_time_applied(const NativeSimulationTime *time,const void *key,int32_t *result);
/* C33B38 range sample: retain source units despite alternating fine interval
 * lengths. A first/discontinuous sample keeps its original difference. */
int16_t native_simulation_range_rate(const void *key,int16_t difference);
uint16_t native_simulation_word(const void *key,uint16_t old,uint16_t target);
/* C2D4B2 retains a quarter of the response and applies the new response to
 * rotation. Return its fine state and the jointly retimed rotation input. */
uint16_t native_simulation_rotation_response(const void *key,uint16_t old,uint16_t source_target,uint16_t *motion);
/* C13A's roll filter and its following angular displacement form one map.
 * shift=1/2 describes source retention 1/2 or 3/4 respectively. */
uint16_t native_simulation_control_response(const void *key,uint16_t old,uint16_t source_target,unsigned shift);
uint16_t native_simulation_control_motion(const void *key,uint16_t state);
void native_simulation_response_clear(const void *key);
uint32_t native_simulation_long(const void *key,uint32_t old,uint32_t target);
/* C149BE's airborne attenuator retains 3/4 of world velocity, then moves
 * with its new value. Retiming state and displacement together preserves
 * that order. These long fields have their own existing accumulator slots. */
int32_t native_simulation_velocity_response(const void *key,int32_t old,int32_t target,int32_t *motion);
int32_t native_simulation_velocity_motion(const void *key,int32_t state);
/* Read the lower integer bound of a countdown with a carried fraction.
 * Used for C2D496's missile response divisor, never for lifetime events. */
int16_t native_simulation_countdown_floor(const void *key,int16_t state);
uint16_t native_simulation_angle(const void *key,uint16_t old,uint16_t target);
void native_simulation_time_reset(const void *key,uint32_t bytes);
#endif
