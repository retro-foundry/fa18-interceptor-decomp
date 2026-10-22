/* simulation-time stubs for the main-loop flight routines: deterministic values, defined without prototypes.
 * flight_stub_reset() restarts the time-active phase so the old and the new run of a pair see the same answers. */
#include <stdint.h>
static unsigned time_phase;
void flight_stub_reset(void) { time_phase = 0; }
int native_simulation_time_active(void) { return (++time_phase >> 1) & 1; }
int32_t native_simulation_delta(const void *key, int32_t increment) { return increment * 3 + (int32_t)((uint32_t)(uintptr_t)key & 7); }
uint32_t native_simulation_long(const void *key, uint32_t old, uint32_t target) { return target ^ (old >> 5) ^ ((uint32_t)(uintptr_t)key & 3); }
int32_t native_simulation_velocity_response(const void *key, int32_t a, int32_t b, int32_t *motion) { *motion = a ^ (b >> 1); return a - b + (int32_t)(address & 15); }
int native_simulation_source_due(void) { return 1; }   /* referenced by older revisions of the routine */
