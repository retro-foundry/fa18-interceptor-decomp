#ifndef FA18_NATIVE_EXTENDED_H
#define FA18_NATIVE_EXTENDED_H
#include "render/widescreen.h"
enum { NATIVE_BITMAP_HEIGHT=200,NATIVE_VERTICAL_EXTRA=NATIVE_WIDE_HEIGHT-NATIVE_BITMAP_HEIGHT };
/* Physical aspect includes the original BMHD pixel width:height. Capacity
 * covers all supported ratios; neither resizing nor changing views allocates. */
unsigned native_extended_width(unsigned n,unsigned d,unsigned pixel_x,unsigned pixel_y);
/* After game assets load, before locking gameplay allocations. */
void native_extended_prepare(NativeWidescreen *wide);
void native_extended_draw(NativeWidescreen *wide,NativePresentation *p,
    NativeFrontend *game,const NativeFrontend *centre,uint64_t time_us,unsigned width);
#endif
