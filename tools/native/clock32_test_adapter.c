/* Link the actual Amiga timer callback ABI next to the host runtime oracle. */
#define FA18_AMIGA
#define native_clock_set_source native_clock_set_source_clock32
#define native_clock_stats native_clock_stats_clock32
#define native_clock_set native_clock_set_clock32
#define native_clock_set_base native_clock_set_base_clock32
#define native_clock_set_now native_clock_set_now_clock32
#define native_clock_set_begin native_clock_set_begin_clock32
#define native_clock_sample_begin native_clock_sample_begin_clock32
#define native_clock_request native_clock_request_clock32
#define native_clock_sample native_clock_sample_clock32
#include "game/clock.c"
