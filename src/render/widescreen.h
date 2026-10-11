#ifndef FA18_NATIVE_WIDESCREEN_H
#define FA18_NATIVE_WIDESCREEN_H
#include "render/presentation.h"
#include "render/canvas.h"
#include "cockpit/cockpit_assets.h"
#include "render/atmosphere.h"
enum { NATIVE_WIDE_MAX_WIDTH=1152,NATIVE_WIDE_HEIGHT=256 };
/* Startup-owned output, including conversion scratch. Resizing never allocates. */
typedef struct NativeWidescreen {
    uint8_t indices[NATIVE_WIDE_MAX_WIDTH*NATIVE_WIDE_HEIGHT];
    uint8_t terrain[NATIVE_WIDE_MAX_WIDTH*NATIVE_WIDE_HEIGHT];
    uint32_t pixels[NATIVE_WIDE_MAX_WIDTH*NATIVE_WIDE_HEIGHT];
    uint16_t palette[32];
    uint8_t hud[4][320*200];
    NativeCanvasScratch scratch;
    NativePanelOutline panel;
    NativeAtmosphere atmosphere;
    uint8_t ground_fog[NATIVE_WIDE_MAX_WIDTH*NATIVE_WIDE_HEIGHT];
    unsigned width,tiles;
    unsigned world_passes,polygons,segments,points;
} NativeWidescreen;
uint32_t native_widescreen_rgb(const NativeWidescreen *wide,uint8_t index);
/* Ratios from original 320:256 through 4:1; zero reports unsupported input. */
unsigned native_widescreen_width(unsigned numerator,unsigned denominator);
int native_widescreen_ratio(const char *text,unsigned *numerator,unsigned *denominator);
/* Multiples of 320 only; caller must bind isolated presentation storage. */
void native_widescreen_shift_view(int offset);
/* X multiples of 320 and Y multiples of 90 keep source matrix shears integral. */
void native_widescreen_shift_view_2d(int x,int y);
/* Copy centre first: subsequent tiles reuse p's work frontend. */
void native_widescreen_draw(NativeWidescreen *wide,NativePresentation *p,
    NativeFrontend *game,const NativeFrontend *centre,uint64_t time_us,unsigned width);
#endif
