#ifndef FA18_DEMO_CORRECTIONS_H
#define FA18_DEMO_CORRECTIONS_H
#include "flight/simulation_time.h"
/* Assisted desktop playback. Corrections are confined to the shipped demo;
 * the ordinary flight path never allocates or binds this state. */
enum { NATIVE_DEMO_CORRECTION_FIELDS=6,NATIVE_DEMO_CORRECTION_SHIFT=4,
       NATIVE_DEMO_CORRECTION_FRAMES=1u<<NATIVE_DEMO_CORRECTION_SHIFT };
typedef struct {
    int32_t error[NATIVE_DEMO_CORRECTION_FIELDS];
    int32_t applied[NATIVE_DEMO_CORRECTION_FIELDS];
    uint8_t frames,duration,kind,damaged;
} NativeDemoActorCorrection;
typedef void (*NativeDemoCorrectionObserver)(void *,unsigned,const int32_t *,unsigned);
typedef struct NativeDemoCorrections {
    NativeDemoActorCorrection actor[3];
    unsigned initialized,checkpoint,last_cursor,stopped,stride,cooldown;
    unsigned corrections,frames,skipped;
    uint32_t maximum_error[3][NATIVE_DEMO_CORRECTION_FIELDS];
    int32_t missile_step[NATIVE_DEMO_CORRECTION_FIELDS];
    int32_t missile_start[NATIVE_DEMO_CORRECTION_FIELDS];
    /* Optional desktop diagnostics; no callback is bound in ordinary play. */
    NativeDemoCorrectionObserver observe;
    void *observe_context;
} NativeDemoCorrections;
void native_demo_corrections_before(NativeDemoCorrections *,const NativeSimulationTime *);
void native_demo_corrections_after(NativeDemoCorrections *,const NativeSimulationTime *);
void native_demo_corrections_reset(NativeDemoCorrections *);
#endif
