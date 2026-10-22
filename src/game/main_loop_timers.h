#ifndef FA18_MAIN_LOOP_TIMERS_H
#define FA18_MAIN_LOOP_TIMERS_H
#include "game/memory.h"
enum MainTimerChild { MT_SCALE_BOUNDS,MT_SAMPLE_BEGIN,MT_COUNT_FIRST,MT_COUNT_SECOND,MT_COUNT_THIRD,MT_SAMPLE_POLL };
typedef struct { int16_t width,height; gaddr cursor,record; } MainTimerBounds;
typedef struct {
    MainTimerBounds (*consume)(void *context,enum MainTimerChild child,MainTimerBounds bounds);
    uint32_t (*divide_zero)(void *context);
    void *context;
} MainTimerHooks;
void prepare_setup_bounds(const MainTimerHooks *h);
/* Native runners yield between clock polls; the source accumulator and
 * one-second counters must execute only once per game update. */
void begin_main_loop_timers(const MainTimerHooks *h);
int poll_main_loop_timers(const MainTimerHooks *h);
void sample_main_loop_readout(const MainTimerHooks *h);
#endif
