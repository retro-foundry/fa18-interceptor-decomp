/* the externals the dynamics routines call. The simulation-time ones return deterministic values
 * (defined without prototypes, so any signature links); the rest are not on the paths exercised. */
#include <stdint.h>
void advance_record_zone_exit(void) {} void normalize_record_vector(void) {} void select_record_neutral(void) {}
void select_record_pitch(void) {} void select_record_pitch_branch(void) {} void select_record_pitch_preserving_controls(void) {} void select_record_roll(void) {}
void select_record_turn(void) {} void update_flight_input(void) {} void update_indexed_record(void) {} void update_record_matrix(void) {}
int native_simulation_time_active(void) { static unsigned n; return (++n >> 2) & 1; }
int32_t native_simulation_delta(const void *key, int32_t increment) { return increment * 3 + (int32_t)((uint32_t)(uintptr_t)key & 7); }
int32_t native_simulation_applied(const void *key, int32_t increment) { return increment - (int32_t)((uint32_t)(uintptr_t)key & 3); }
uint16_t native_simulation_word(const void *key, uint16_t old, uint16_t target) { return (uint16_t)(target ^ (old >> 3) ^ ((uint32_t)(uintptr_t)key & 1)); }
uint32_t native_simulation_long(const void *key, uint32_t old, uint32_t target) { return target ^ (old >> 5) ^ ((uint32_t)(uintptr_t)key & 3); }
int32_t native_simulation_velocity_motion(const void *key, int32_t state) { return state + (int32_t)((uint32_t)(uintptr_t)key & 15); }
