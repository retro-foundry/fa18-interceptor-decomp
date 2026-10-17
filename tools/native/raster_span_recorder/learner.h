#ifndef RASTER_LEARNER_H
#define RASTER_LEARNER_H
#include <stdint.h>
enum {LR_WIDTH=320,LR_HEIGHT=200,LR_PIXELS=64000,LR_ROWS=400,LR_NODES=8192,LR_NONE=65535};
/* Exact four-bit maps: (x & keep) ^ flip ^ (cross ? (x & 8)>>1 : 0).
 * Cross maps have keep bit 2 clear, giving 384 canonical operations. */
typedef struct {uint16_t end,operation,next;} LrNode;
typedef struct {uint16_t at,count,operation,plane;} LrRun;
/* Zero initialize once before first use. Runs retain execution order. */
typedef struct {unsigned count,peak,failed,calls;LrRun runs[LR_NODES];} LrRecorder;
unsigned lr_compose(unsigned old,unsigned next);
void lr_begin(LrRecorder *);
int lr_span(LrRecorder *,unsigned plane,unsigned at,unsigned count,unsigned operation);
int lr_finish(LrRecorder *,LrRun *,unsigned capacity,unsigned *count);
void lr_apply(const LrRun *,unsigned count,uint8_t *pixels,uint8_t *materials);
#endif
