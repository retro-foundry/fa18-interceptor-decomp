/* Host presentation clock only: no guest cycles or game state. */
#ifndef FA18_FRAME_PACER_H
#define FA18_FRAME_PACER_H
#include <stdint.h>

typedef struct FA18FramePacer {
    uint64_t deadline, frequency;
    unsigned remainder,rate;
} FA18FramePacer;

static void fa18_frame_pacer_init(FA18FramePacer *p, uint64_t now, uint64_t frequency) {
    p->deadline = now;
    p->frequency = frequency;
    p->remainder = 0;
    p->rate = 50;
}

static void fa18_frame_pacer_rate(FA18FramePacer *p,unsigned rate) { p->rate=rate; }

/* Display changes start a fresh presentation period. Old fractional debt
 * belongs to the old rate; never carry it across a new denominator. */
static void fa18_frame_pacer_retime(FA18FramePacer *p,uint64_t now,unsigned rate) {
    if(p->rate!=rate) {
        p->rate=rate;p->deadline=now;p->remainder=0;
    }
}

/* Keep fractional ticks so the clock does not drift on unusual host clocks.
 * Drop host scheduling debt after a missed period; execute every guest frame. */
static uint64_t fa18_frame_pacer_next(FA18FramePacer *p, uint64_t now) {
    uint64_t period = p->frequency / p->rate;
    p->remainder += (unsigned)(p->frequency % p->rate);
    if (p->remainder >= p->rate) { ++period; p->remainder -= p->rate; }
    p->deadline += period;
    if (now > p->deadline && now - p->deadline >= period) {
        p->deadline = now;
        p->remainder = 0;
    }
    return p->deadline;
}
#endif
