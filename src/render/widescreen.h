#ifndef FA18_NATIVE_WIDESCREEN_H
#define FA18_NATIVE_WIDESCREEN_H
#include "render/presentation.h"
enum { NATIVE_WIDE_MAX_WIDTH=1024,NATIVE_WIDE_HEIGHT=256 };
/* Startup-owned output, including conversion scratch. Resizing never allocates. */
typedef struct {
    uint8_t indices[NATIVE_WIDE_MAX_WIDTH*NATIVE_WIDE_HEIGHT];
    uint32_t pixels[NATIVE_WIDE_MAX_WIDTH*NATIVE_WIDE_HEIGHT];
    uint16_t palette[32];
    uint8_t hud[2][320*200];
    unsigned width,tiles;
} NativeWidescreen;
/* Ratios from original 320:256 through 4:1; zero reports unsupported input. */
unsigned native_widescreen_width(unsigned numerator,unsigned denominator);
int native_widescreen_ratio(const char *text,unsigned *numerator,unsigned *denominator);
/* Multiples of 320 only; caller must bind isolated presentation storage. */
void native_widescreen_shift_view(int offset);
/* Copy centre first: subsequent tiles reuse p's work frontend. */
void native_widescreen_draw(NativeWidescreen *wide,NativePresentation *p,
    NativeFrontend *game,const NativeFrontend *centre,uint64_t time_us,unsigned width);
#endif
