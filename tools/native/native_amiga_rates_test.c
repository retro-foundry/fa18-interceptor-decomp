#ifdef NDEBUG
#undef NDEBUG
#endif
#include "platform/amiga.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    assert(NATIVE_AMIGA_SIMULATION_HZ(50)==50);
    assert(NATIVE_AMIGA_SIMULATION_HZ(60)==60);
    puts(NATIVE_AMIGA_LABEL " cadence policy passed");
    return 0;
}
