#include "game/clock.h"
#include "game/globals.h"
#include "menu/menu_context_finish.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"

static unsigned clock_ticks;
#ifdef FA18_AMIGA
static NativeTimeSample clock_base;
void native_clock_set_base(uint32_t seconds,uint32_t microseconds) {
    clock_base=(NativeTimeSample){seconds+microseconds/1000000u,microseconds%1000000u};
}
static NativeTimeSample pal_time(void) {
    NativeTimeSample sample={clock_base.seconds+clock_ticks/50u,
                            clock_base.microseconds+(clock_ticks%50u)*20000u};
    if(sample.microseconds>=1000000u) {++sample.seconds;sample.microseconds-=1000000u;}
    return sample;
}
#else
static uint64_t clock_base;   /* lockstep: the original's time at tick 0, in microseconds */
void native_clock_set_base(uint64_t microseconds) { clock_base=microseconds; }
#endif
static uint32_t clock_now_seconds,clock_now_fraction;static int clock_now_valid;   /* lockstep: the original's own reading (its raw fields), until the next one */
void native_clock_set_now(uint32_t seconds,uint32_t fraction) { clock_now_seconds=seconds;clock_now_fraction=fraction;clock_now_valid=1; }
/* The reading the original's timer pass began with (the main-loop timers sample once before waiting and again while waiting). */
static uint32_t clock_begin_seconds,clock_begin_fraction;static int clock_begin_valid,clock_in_begin;
void native_clock_set_begin(uint32_t seconds,uint32_t fraction) { clock_begin_seconds=seconds;clock_begin_fraction=fraction;clock_begin_valid=1; }
static NativeClockRead clock_read;
static void *clock_context;
static NativeClockStats clock_stats;
void native_clock_set_source(NativeClockRead read,void *context) {
    clock_read=read;clock_context=context;clock_stats=(NativeClockStats){0};
}
NativeClockStats native_clock_stats(void) { return clock_stats; }
void native_clock_set(unsigned pal_ticks) { clock_ticks=pal_ticks; }
void native_clock_request(void) {
#ifdef FA18_AMIGA
    const NativeTimeSample sample=(clock_in_begin&&clock_begin_valid)?(NativeTimeSample){clock_begin_seconds,clock_begin_fraction}:clock_now_valid?(NativeTimeSample){clock_now_seconds,clock_now_fraction}:clock_read?clock_read(clock_context):
        pal_time();
    native_game_image.menu_time_request_20 = sample.seconds;
    native_game_image.menu_time_request_24 = sample.microseconds;
    const uint32_t micros=sample.seconds*1000000u+sample.microseconds;
    ++clock_stats.requests;clock_stats.last_microseconds=micros;
    clock_stats.low_bits_seen|=(uint32_t)1u<<(micros&31u);
#else
    const uint64_t sample=clock_read?clock_read(clock_context):(uint64_t)clock_ticks*20000u+clock_base;
    native_game_image.menu_time_request_20 = (clock_in_begin&&clock_begin_valid)?clock_begin_seconds:clock_now_valid?clock_now_seconds:(uint32_t)(sample/1000000u);
    native_game_image.menu_time_request_24 = (clock_in_begin&&clock_begin_valid)?clock_begin_fraction:clock_now_valid?clock_now_fraction:(uint32_t)(sample%1000000u);
    ++clock_stats.requests;clock_stats.last_microseconds=sample;
    clock_stats.low_bits_seen|=(uint32_t)1u<<(sample&31u);
#endif
}
static int32_t request(void *context,enum MenuContextChild child) {
    (void)context;
    if(child!=MC_TIMER_REQUEST) abort();
    native_clock_request(); return 0;
}
void native_clock_sample(void) {
    const MenuContextHooks hooks={.consume=request};
    read_menu_time_sample(&hooks); /* C16D04, including request/result stores. */
}

void native_clock_sample_begin(void) { clock_in_begin=1;native_clock_sample();clock_in_begin=0; }
