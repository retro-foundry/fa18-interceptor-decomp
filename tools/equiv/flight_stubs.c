/* simulation-time stubs for the main-loop flight routines: deterministic values, defined without prototypes */
#include <stdint.h>
int native_simulation_time_active(void) { static unsigned n; return (++n >> 1) & 1; }
int32_t native_simulation_delta(uint32_t address, int32_t increment) { return increment * 3 + (int32_t)(address & 7); }
uint32_t native_simulation_long(uint32_t address, uint32_t old, uint32_t target) { return target ^ (old >> 5) ^ (address & 3); }
int32_t native_simulation_velocity_response(uint32_t address, int32_t a, int32_t b, unsigned c) { return a - b + (int32_t)(c & 3) + (int32_t)(address & 15); }
int native_simulation_source_due(void) { return 1; }   /* referenced by older revisions of the routine */
