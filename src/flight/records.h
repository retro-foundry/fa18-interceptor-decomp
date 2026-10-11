#ifndef FA18_NATIVE_RECORDS_H
#define FA18_NATIVE_RECORDS_H
struct NativePresentation;
void native_records_update(struct NativePresentation *presentation);
void native_control_records_update(struct NativePresentation *presentation);
void native_records_select_origin(void);
#endif
