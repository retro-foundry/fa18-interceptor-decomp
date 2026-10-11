#ifndef FA18_NATIVE_PRESENTATION_H
#define FA18_NATIVE_PRESENTATION_H
#include "game/frontend.h"

/* Three complete, upfront allocations, including plane pages and scratch.
 * The original renderer writes gameplay state as well as pixels. Reusing it
 * requires a separate storage owner, not temporarily editing the live pose. */
struct NativePresentation {
    NativeFrontend snapshots[2],work;
    NativeFrontend *previous,*current;
    uint16_t retained[2];
    unsigned captures,draws;
    unsigned resets;
    int reset_pending;
    uint64_t previous_us,current_us;
};
void native_presentation_init(NativePresentation *p);
void native_presentation_capture(NativePresentation *p,const NativeFrontend *game);
/* Time uses the fixed simulation clock, including its sub-PAL fraction.
 * A work-copy result is valid only until the next presentation/tile draw. */
const NativeFrontend *native_presentation_draw(NativePresentation *p,NativeFrontend *game,uint64_t time_us);
/* Shares the interpolated pose, but omits instruments and keeps writes isolated. */
const NativeFrontend *native_presentation_tile(NativePresentation *p,NativeFrontend *game,uint64_t time_us,int offset);
/* Original turns have 28800 units, not the full uint16_t range. */
uint16_t native_presentation_angle(uint16_t previous,uint16_t current,uint32_t alpha);
#endif
