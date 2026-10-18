#ifndef FA18_DEMO_CORRECTIONS_H
#define FA18_DEMO_CORRECTIONS_H
#include "flight/simulation_time.h"
/* Assisted recorded playback. Corrections are confined to the shipped demo;
 * the ordinary flight path never allocates or binds this state. */
enum { NATIVE_DEMO_CORRECTION_FIELDS=6 };
typedef void (*NativeDemoCorrectionObserver)(void *,unsigned,const int32_t *,const int32_t *,unsigned,unsigned);
typedef struct NativeDemoCorrections {
    unsigned initialized,last_cursor,stopped,stride;
    unsigned corrections,frames,skipped;
    unsigned pose_step[3],last_step,continuous_mask;
    unsigned actor_mask; /* Desktop diagnostic subset; zero guides all three. */
    uint32_t maximum_error[3][NATIVE_DEMO_CORRECTION_FIELDS];
    /* Optional desktop diagnostics; no callback is bound in ordinary play. */
    NativeDemoCorrectionObserver observe;
    void *observe_context;
} NativeDemoCorrections;
void native_demo_corrections_after(NativeDemoCorrections *,const NativeSimulationTime *);
unsigned native_demo_corrections_continuity(const NativeDemoCorrections *,const NativeSimulationTime *);
void native_demo_corrections_reset(NativeDemoCorrections *);
#endif
