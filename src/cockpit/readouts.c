/* The readout shares the complete source-backed main-loop sample owner. */
#include "cockpit/readouts.h"

#include "game/main_loop_timers.h"

void update_readout(void) {
    sample_main_loop_readout(NULL);
}
