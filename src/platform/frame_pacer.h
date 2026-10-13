/* Host presentation clock only: no guest cycles or game state. */
#ifndef FA18_FRAME_PACER_H
#define FA18_FRAME_PACER_H
#include <stdint.h>
#include "platform/counter.h"

typedef struct FA18FramePacer {
    NativeCounter deadline,frequency,period;
    unsigned remainder,rate,period_remainder;
} FA18FramePacer;

static void fa18_frame_pacer_init(FA18FramePacer *p, NativeCounter now, NativeCounter frequency) {
    p->deadline = now;
    p->frequency = frequency;
    p->remainder = 0;
    p->rate = 50;
    p->period=frequency/50;p->period_remainder=(unsigned)(frequency%50);
}

static void fa18_frame_pacer_rate(FA18FramePacer *p,unsigned rate) {
    p->rate=rate;p->period=rate?p->frequency/rate:0;
    p->period_remainder=rate?(unsigned)(p->frequency%rate):0;
}

/* Display changes start a fresh presentation period. Old fractional debt
 * belongs to the old rate; never carry it across a new denominator. */
static void fa18_frame_pacer_retime(FA18FramePacer *p,NativeCounter now,unsigned rate) {
    if(p->rate!=rate) {
        fa18_frame_pacer_rate(p,rate);p->deadline=now;p->remainder=0;
    }
}

/* Keep fractional ticks so the clock does not drift on unusual host clocks.
 * Drop host scheduling debt after a missed period; execute every guest frame. */
static NativeCounter fa18_frame_pacer_next(FA18FramePacer *p, NativeCounter now) {
    NativeCounter period = p->period;
    p->remainder += p->period_remainder;
    if (p->remainder >= p->rate) { ++period; p->remainder -= p->rate; }
    p->deadline += period;
    if (native_counter_reached(now,p->deadline) && now - p->deadline >= period) {
        p->deadline = now;
        p->remainder = 0;
    }
    return p->deadline;
}
#endif
