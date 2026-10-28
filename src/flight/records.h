#ifndef FA18_NATIVE_RECORDS_H
#define FA18_NATIVE_RECORDS_H
#include <stdint.h>
#include "game/records.h"
void native_records_update(void);
/* Optional demo pose publication after dynamics/collisions and before the
 * camera origin consumes those records. No second pass over the records. */
void native_records_update_with_pose(void (*pose)(void *),void *context);
/* C22C80 full/packed coordinates for a supplied pose; no physics or flags. */
void native_record_pose_position(ControlRecord *record,int32_t x,int32_t y,int32_t z);
#ifndef FA18_AMIGA
struct NativePresentation;
struct NativePresentation *native_records_presentation_bind(struct NativePresentation *presentation);
typedef void (*NativeRecordsObserver)(void *context,int completed);
void native_records_observer(NativeRecordsObserver observer,void *context);
#endif
void native_control_records_update(void);
void native_records_select_origin(void);
#endif
