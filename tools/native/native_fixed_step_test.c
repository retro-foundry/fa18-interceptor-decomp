#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include "platform/fixed_step.h"
#include "platform/frame_pacer.h"

int main(void) {
#ifndef FA18_AMIGA
    /* The requested source multiple has a rational rate. Jittered host
     * arrivals and catch-up keep exact step/PAL counters at every boundary. */
    FA18FixedStep rational;fa18_fixed_step_init_fraction(&rational,37,10000003,518560,10287);
    uint64_t elapsed=0;unsigned rational_pal=0;
    for(unsigned frame=0;frame<30000;++frame) {
        elapsed+=frame%17==0?2000003:70001;
        fa18_fixed_step_advance(&rational,37+elapsed);
        const uint64_t expected=elapsed*518560/(UINT64_C(10000003)*10287);
        assert(rational.steps+rational.pending==expected);
        while(rational.pending) rational_pal+=(unsigned)fa18_fixed_step_take(&rational);
        assert(rational_pal==rational.steps*50*10287/518560);
    }
#endif
    /* Ten wall-clock seconds: PAL AGA has 500 service steps, NTSC/RTG 600,
     * while both advance exactly 500 original game/audio ticks. */
    for(unsigned hz=50;hz<=60;hz+=10) {
        FA18FixedStep clock;fa18_fixed_step_init_rate(&clock,37,10000003,hz);
        unsigned ticks=0;
        for(unsigned frame=1;frame<=hz*10;++frame) {
            fa18_fixed_step_advance(&clock,37+(uint64_t)frame*10000003/hz);
            while(clock.pending) ticks+=(unsigned)fa18_fixed_step_take(&clock);
        }
        assert(clock.steps==hz*10 && ticks==500 && !clock.remainder && !clock.pal_phase);
    }
    const unsigned rates[]={30,60,75,120,144,240,1000};
    for(unsigned rate=0;rate<sizeof rates/sizeof *rates;++rate) {
        FA18FixedStep step;FA18FramePacer display;
        fa18_fixed_step_init(&step,37,10000003);
        fa18_frame_pacer_init(&display,37,10000003);fa18_frame_pacer_rate(&display,rates[rate]);
        uint64_t now=37;unsigned pal=0;
        for(unsigned frame=0;frame<rates[rate]*10;++frame) {
            now=fa18_frame_pacer_next(&display,now);fa18_fixed_step_advance(&step,now);
            while(step.pending) pal+=(unsigned)fa18_fixed_step_take(&step);
        }
        assert(now==37+UINT64_C(100000030));
        assert(pal==500 && step.steps==600 && !step.remainder && !step.pal_phase);
    }
    /* Moving displays changes presentation deadlines alone: three exact
     * seconds at different monitor rates retain 180 service/150 PAL ticks. */
    FA18FixedStep moving;FA18FramePacer display;
    fa18_fixed_step_init(&moving,37,10000003);
    fa18_frame_pacer_init(&display,37,10000003);
    uint64_t now=37;unsigned callbacks=0;
    const unsigned monitors[]={120,144,60};
    for(unsigned monitor=0;monitor<3;++monitor) {
        fa18_frame_pacer_retime(&display,now,monitors[monitor]);
        for(unsigned frame=0;frame<monitors[monitor];++frame) {
            now=fa18_frame_pacer_next(&display,now);fa18_fixed_step_advance(&moving,now);
            while(moving.pending) callbacks+=(unsigned)fa18_fixed_step_take(&moving);
        }
    }
    assert(now==37+UINT64_C(30000009) && moving.steps==180 && callbacks==150 && !moving.remainder);
    FA18FixedStep step;fa18_fixed_step_init(&step,0,1000000);
    fa18_fixed_step_advance(&step,3000000);assert(step.pending==180);
    unsigned pal=0;
    for(unsigned i=0;i<8;++i) pal+=(unsigned)fa18_fixed_step_take(&step);
    assert(step.pending==172); /* no dropped simulation after a host stall */
    fa18_fixed_step_advance(&step,3000001);
    while(step.pending) pal+=(unsigned)fa18_fixed_step_take(&step);
    assert(pal==150 && step.steps==180 && step.remainder==60);
    puts("50/60 Hz service with equal game time, seven render rates and retained stall debt pass");
    return 0;
}
