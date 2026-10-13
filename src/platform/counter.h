#ifndef FA18_COUNTER_H
#define FA18_COUNTER_H
#include <stdint.h>
/* Native Amiga clocks use wrapping EClock low words. Hosts retain their
 * wider performance-counter ABI; no wide arithmetic is compiled for Amiga. */
#ifdef FA18_AMIGA
typedef uint32_t NativeCounter;
#else
typedef uint64_t NativeCounter;
#endif
static inline int native_counter_reached(NativeCounter now,NativeCounter deadline) {
#ifdef FA18_AMIGA
    return (int32_t)(now-deadline)>=0;
#else
    return now>=deadline;
#endif
}
#endif
