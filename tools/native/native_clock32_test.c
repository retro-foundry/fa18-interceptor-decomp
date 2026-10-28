#ifdef NDEBUG
#undef NDEBUG
#endif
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
#include "game/clock.h"
#include "game/storage.h"
#include "game/globals.h"
#include "game/memory.h"
#include "platform/fixed_step.h"
#include "platform/frame_pacer.h"
#include "game/game_vars.h"
#include <assert.h>
#include <stdio.h>
#include "game/game_image.h"
static NativeTimeSample sample;
static NativeTimeSample read_sample(void *context) {(void)context;return sample;}
int main(void) {
    static NativeStorage storage;native_storage_bind(&storage);
    native_clock_set_source(read_sample,NULL);
    const uint32_t seconds[]={0,4294,4295,7200,UINT32_MAX};
    for(unsigned i=0;i<sizeof seconds/sizeof *seconds;++i) {
        sample=(NativeTimeSample){seconds[i],976083};native_clock_sample();
        assert(native_game_image.readout_sample==seconds[i] && native_game_image.sample_fraction==976083);
    }
    native_clock_set_source(NULL,NULL);native_clock_set(UINT32_MAX);native_clock_sample();
    assert(native_game_image.readout_sample==UINT32_MAX/50 && native_game_image.sample_fraction==(UINT32_MAX%50)*20000u);
    for(unsigned hz=50;hz<=60;hz+=10) {
        const uint32_t frequency=709379,start=UINT32_MAX-30000;
        FA18FixedStep step;FA18FramePacer images;
        fa18_fixed_step_init_rate(&step,start,frequency,hz);
        fa18_frame_pacer_init(&images,start,frequency);fa18_frame_pacer_rate(&images,hz);
        uint32_t now=start;unsigned pal=0;
        for(unsigned i=1;i<=hz*7200;++i) {
            now=fa18_frame_pacer_next(&images,now);
            assert(now==(uint32_t)(start+(uint64_t)i*frequency/hz));
            fa18_fixed_step_advance(&step,now);
            while(step.pending) pal+=(unsigned)fa18_fixed_step_take(&step);
        }
        assert(pal==50*7200 && step.steps==hz*7200 && !step.remainder);
        /* Every fractional position, across low-word wrap: next deadline
         * wakes once a service is due, and the preceding tick is too early. */
        for(uint32_t remainder=0;remainder<frequency;++remainder) {
            fa18_fixed_step_init_rate(&step,start,frequency,hz);step.remainder=remainder;
            const uint32_t due=fa18_fixed_step_deadline(&step);
            FA18FixedStep before=step;
            fa18_fixed_step_advance(&before,due-1);assert(!before.pending);
            fa18_fixed_step_advance(&step,due);assert(step.pending==1);
            assert(fa18_fixed_step_deadline(&step)==due);
        }
    }
    puts("Amiga 32-bit clocks: two-hour PAL/NTSC schedules, EClock wrap, and seconds/microseconds ABI pass");
    return 0;
}
