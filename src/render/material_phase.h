#ifndef FA18_MATERIAL_PHASE_H
#define FA18_MATERIAL_PHASE_H
#include <stdint.h>
struct NativeWidescreen;
/* Private scene phase: ordered complete background, then prepared OR-bit-1
 * map spans. Synchronize before another operation or any material observation.
 * Unknown services and storage aliases keep the ordinary eager renderer. */
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
extern struct NativeWidescreen *native_material_owner;
int native_material_begin(struct NativeWidescreen *wide);
int native_material_background(uint8_t *pixels,unsigned count,unsigned colour);
int native_material_map(uint8_t *pixels,unsigned count);
/* After validating a complete deferred background once, the scan converter
 * already owns clipped row coordinates. The nonrendering service contract
 * keeps this material binding stable for the whole polygon. */
int native_material_map_ready(const uint8_t *pixels,unsigned width,unsigned height);
void native_material_map_row(unsigned y,unsigned first,unsigned last);
void native_material_map_full_rows(unsigned first,unsigned last);
int native_material_map_edges(const int32_t *a,const int32_t *b,unsigned first,unsigned last);
/* Test whether bit one is already set in inclusive rows and half-open columns. */
int native_material_contains_rect(unsigned first_y,unsigned last_y,unsigned first,unsigned last);
/* Shorten inclusive row bounds around pixels that can still change. */
int native_material_uncovered_rows(int *first_y,int *last_y,unsigned first,unsigned last);
void native_material_finish(void);
int native_material_publish(struct NativeWidescreen *wide);
static inline void native_material_sync(void) {
    if(native_material_owner)native_material_finish();
}
#else
#define native_material_owner ((struct NativeWidescreen *)0)
static inline int native_material_begin(struct NativeWidescreen *w) {(void)w;return 0;}
static inline int native_material_background(uint8_t *p,unsigned n,unsigned c) {(void)p;(void)n;(void)c;return 0;}
static inline int native_material_map(uint8_t *p,unsigned n) {(void)p;(void)n;return 0;}
static inline int native_material_publish(struct NativeWidescreen *w) {(void)w;return 0;}
static inline void native_material_sync(void) {}
#endif
#endif
