#ifndef FA18_NATIVE_RECORDS_H
#define FA18_NATIVE_RECORDS_H
#include <stdint.h>
struct NativePresentation;
void native_records_update(struct NativePresentation *presentation);
#ifndef FA18_AMIGA
typedef void (*NativeRecordsObserver)(void *context,int completed);
void native_records_observer(NativeRecordsObserver observer,void *context);
/* Read-only desktop diagnostics around the actual ordered child calls. */
enum NativeFlightStage {
    NATIVE_FLIGHT_CONTROLS,NATIVE_FLIGHT_SPEED,NATIVE_FLIGHT_MATRIX,
    NATIVE_FLIGHT_ROOT,NATIVE_FLIGHT_QUERY,NATIVE_FLIGHT_STAGE_COUNT
};
typedef void (*NativeFlightStageObserver)(void *context,unsigned record,
                                         enum NativeFlightStage stage,int completed,
                                         const int32_t point[3]);
void native_records_flight_observer(NativeFlightStageObserver observer,void *context);
#endif
void native_control_records_update(struct NativePresentation *presentation);
void native_records_select_origin(void);
#endif
