#ifndef FA18_MODEL_CLIP_H
#define FA18_MODEL_CLIP_H
#include "game/records.h"

/* Optional model-space half-plane, applied before perspective division.
 * Normal world/model rendering leaves this unbound. */
typedef struct { int64_t normal[3],offset; } NativeModelClipPlane;
const NativeModelClipPlane *native_model_clip_bind(const NativeModelClipPlane *plane);
const NativeModelClipPlane *native_model_clip_current(void);
void native_model_clip_sea(NativeModelClipPlane *plane,int unit_shift);
void native_model_clip_sea_attached(NativeModelClipPlane *plane,const ControlRecord *record,int bound_shift,int view_shift);
int64_t native_model_clip_distance(const Point3 *point);
unsigned native_model_clip_polygon(Point3 *output,unsigned capacity,const Point3 *input,unsigned count);
int native_model_clip_segment(Point3 *first,Point3 *second);
#endif
