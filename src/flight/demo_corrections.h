#ifndef FA18_DEMO_CORRECTIONS_H
#define FA18_DEMO_CORRECTIONS_H
#include "flight/simulation_time.h"
/* Assisted desktop playback. Corrections are confined to the shipped demo;
 * the ordinary flight path never allocates or binds this state. */
enum { NATIVE_DEMO_CORRECTION_FIELDS=6,NATIVE_DEMO_CORRECTION_SHIFT=4,
       NATIVE_DEMO_CORRECTION_FRAMES=1u<<NATIVE_DEMO_CORRECTION_SHIFT };
typedef struct {
    int32_t step[NATIVE_DEMO_CORRECTION_FIELDS];
    uint8_t remainder[NATIVE_DEMO_CORRECTION_FIELDS];
    uint8_t frames,kind,damaged;
} NativeDemoActorCorrection;
typedef struct NativeDemoCorrections {
    NativeDemoActorCorrection actor[3];
    unsigned initialized,checkpoint,last_cursor,stopped,stride,cooldown;
    unsigned corrections,frames,skipped;
    uint32_t maximum_error[3][NATIVE_DEMO_CORRECTION_FIELDS];
} NativeDemoCorrections;
void native_demo_corrections_before(NativeDemoCorrections *,const NativeSimulationTime *);
void native_demo_corrections_after(NativeDemoCorrections *,const NativeSimulationTime *);
void native_demo_corrections_reset(NativeDemoCorrections *);
#endif
