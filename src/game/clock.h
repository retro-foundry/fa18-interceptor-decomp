#ifndef FA18_NATIVE_CLOCK_H
#define FA18_NATIVE_CLOCK_H
#include <stdint.h>
#include "platform/counter.h"
/* C16D04's timer.device GetSysTime boundary. Interactive hosts provide their
 * actual microsecond clock; deterministic diagnostics can retain PAL time. */
#ifdef FA18_AMIGA
typedef struct { uint32_t seconds,microseconds; } NativeTimeSample;
typedef NativeTimeSample (*NativeClockRead)(void *context);
#else
typedef uint64_t (*NativeClockRead)(void *context);
#endif
typedef struct {
    unsigned requests;
    uint32_t low_bits_seen;
    NativeCounter last_microseconds;
} NativeClockStats;
void native_clock_set_source(NativeClockRead read,void *context);
#ifdef FA18_AMIGA
void native_clock_set_base(uint32_t seconds,uint32_t microseconds);
#else
void native_clock_set_base(uint64_t microseconds);
#endif
void native_clock_set_now(uint32_t seconds,uint32_t fraction);
void native_clock_set_begin(uint32_t seconds,uint32_t fraction);
void native_clock_sample_begin(void);
NativeClockStats native_clock_stats(void);
void native_clock_set(unsigned pal_ticks);
void native_clock_request(void);
void native_clock_sample(void);
#endif
