/* Fixed service clock (desktop/RTG 60 Hz, PAL AGA 50 Hz). Original PAL
 * owners still receive 50 ticks/s at either rate;
 * Each service step can advance time-scaled flight physics, while presentation
 * and original PAL menu/viewport/audio owners keep separate clocks. */
#ifndef FA18_FIXED_STEP_H
#define FA18_FIXED_STEP_H
#include <stdint.h>
#include "platform/counter.h"

typedef struct {
    NativeCounter frequency,last,remainder,pending,steps;
    unsigned pal_phase,rate,pal_step;
} FA18FixedStep;

static void fa18_fixed_step_init_rate(FA18FixedStep *s,NativeCounter now,NativeCounter frequency,unsigned rate) {
    *s=(FA18FixedStep){0};s->last=now;s->frequency=frequency;s->rate=rate;s->pal_step=50;
}
#ifndef FA18_AMIGA
/* Desktop experiment: the frequency ratio is exact; PAL still advances at
 * fifty ticks per second. Hardware builds retain their integer-rate path. */
static void fa18_fixed_step_init_fraction(FA18FixedStep *s,NativeCounter now,NativeCounter frequency,
                                         unsigned numerator,unsigned denominator) {
    fa18_fixed_step_init_rate(s,now,frequency*denominator,numerator);
    s->pal_step=50*denominator;
}
#endif
static void fa18_fixed_step_init(FA18FixedStep *s,NativeCounter now,NativeCounter frequency) {
    fa18_fixed_step_init_rate(s,now,frequency,60);
}
static void fa18_fixed_step_advance(FA18FixedStep *s,NativeCounter now) {
    const NativeCounter elapsed=now-s->last;
    s->last=now;
    s->pending+=(elapsed/s->frequency)*s->rate;
    const NativeCounter fraction=(elapsed%s->frequency)*s->rate+s->remainder;
    s->pending+=fraction/s->frequency;
    s->remainder=fraction%s->frequency;
}
/* Earliest counter value that produces another service. Pending work is
 * already due. Round up so fractional PAL/NTSC periods never wake early. */
static NativeCounter fa18_fixed_step_deadline(const FA18FixedStep *s) {
    return s->pending?s->last:s->last+(s->frequency-s->remainder+s->rate-1)/s->rate;
}
/* Consume one service step, returning whether its PAL owner is due.
 * Catch-up may be batched by the host, but debt is never discarded. */
static int fa18_fixed_step_take(FA18FixedStep *s) {
    --s->pending;++s->steps;
    s->pal_phase+=s->pal_step;
    if(s->pal_phase<s->rate) return 0;
    s->pal_phase-=s->rate;return 1;
}
#endif
