#ifndef FA18_NATIVE_RECORDS_H
#define FA18_NATIVE_RECORDS_H
struct NativePresentation;
void native_records_update(struct NativePresentation *presentation);
#ifndef FA18_AMIGA
typedef void (*NativeRecordsObserver)(void *context,int completed);
void native_records_observer(NativeRecordsObserver observer,void *context);
#endif
void native_control_records_update(struct NativePresentation *presentation);
void native_records_select_origin(void);
#endif
