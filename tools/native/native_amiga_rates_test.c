#ifdef NDEBUG
#undef NDEBUG
#endif
#include "platform/amiga.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
#ifdef FA18_TEST_LEGACY_RTG
    assert(NATIVE_AMIGA_SIMULATION_HZ(50)==50);
    assert(NATIVE_AMIGA_SIMULATION_HZ(60)==60);
#else
    assert(NATIVE_AMIGA_SIMULATION_HZ(50)==25);
    assert(NATIVE_AMIGA_SIMULATION_HZ(60)==30);
#endif
    puts(NATIVE_AMIGA_LABEL " cadence policy passed");
    return 0;
}
