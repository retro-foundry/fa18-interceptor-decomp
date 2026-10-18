#ifndef FA18_MODEL_CACHE_EXPERIMENT_H
#define FA18_MODEL_CACHE_EXPERIMENT_H
#include "render/widescreen.h"
#include "render/chunky.h"
/* Live, bounded experiment for C1EE14's control body. Callers must establish
 * that no unrelated service runs during learning/replay. Production audio
 * admission is deliberately not inferred from geometry_stable. */
enum { MC_ENTRIES=32, MC_WORDS=2048, MC_SPANS=2048, MC_PRIVATE=4096 };
typedef struct {unsigned jobs,hits,misses,rejected,words,spans,prefix;} McStats;
void mc_reset(void);
McStats mc_stats(void);
int mc_control(unsigned parameters,unsigned frame,int (*body)(unsigned,unsigned),int eligible);
void mc_span(uint8_t *,unsigned,uint32_t,uint32_t,int);
void mc_pixel(uint8_t *,const uint8_t[16]);
void mc_line_pixel(uint8_t *,int,uint8_t,const uint8_t[16]);
void model_private_prefix_mark(unsigned,unsigned);
#endif
