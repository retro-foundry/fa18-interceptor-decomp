#ifndef FA18_NATIVE_WIDESCREEN_H
#define FA18_NATIVE_WIDESCREEN_H
#include "render/presentation.h"
#include "render/canvas.h"
#include "cockpit/cockpit_assets.h"
#include "render/atmosphere.h"
#ifdef FA18_COMPACT_VIDEO
/* The RTG backend reserves only its original-size indexed canvas. */
enum { NATIVE_WIDE_MAX_WIDTH=320,NATIVE_WIDE_HEIGHT=200 };
#else
enum { NATIVE_WIDE_MAX_WIDTH=ATM_MAX_WIDTH,NATIVE_WIDE_HEIGHT=256 };
#endif
/* Startup-owned output, including conversion scratch. Resizing never allocates. */
typedef struct NativeWidescreen {
    uint8_t indices[NATIVE_WIDE_MAX_WIDTH*NATIVE_WIDE_HEIGHT];
    uint8_t terrain[NATIVE_WIDE_MAX_WIDTH*NATIVE_WIDE_HEIGHT];
#ifndef FA18_COMPACT_VIDEO
    uint32_t pixels[NATIVE_WIDE_MAX_WIDTH*NATIVE_WIDE_HEIGHT];
#endif
    uint16_t palette[32];
    uint8_t hud[4][320*200];
    NativeCanvasScratch scratch;
    NativePanelOutline panel;
    NativeAtmosphere atmosphere;
    uint8_t ground_fog[NATIVE_WIDE_MAX_WIDTH*NATIVE_WIDE_HEIGHT];
    unsigned width,tiles;
    unsigned fade_steps; /* RGB4 channel reduction for added atmosphere colours; 0 is full brightness. */
    unsigned world_passes,polygons,segments,points;
    uint8_t *target_indices,*target_materials;
#ifdef FA18_AMIGA
    /* Analytic background plane for the water/horizon junction. */
    int32_t horizon_across,horizon_vertical,horizon_origin;
#endif
    unsigned raster_height;
    int raster_suppressed; /* Preserve coverage/results during simulation catch-up. */
} NativeWidescreen;
static inline uint8_t *native_canvas_pixels(NativeWidescreen *w) {return w->target_indices?w->target_indices:w->indices;}
static inline uint8_t *native_canvas_materials(NativeWidescreen *w) {return w->target_materials?w->target_materials:w->terrain;}
static inline unsigned native_canvas_height(const NativeWidescreen *w) {return w->raster_height?w->raster_height:NATIVE_WIDE_HEIGHT;}
uint32_t native_widescreen_rgb(const NativeWidescreen *wide,uint8_t index);
/* Any ratio at least 5:4 that fits the host raster; zero reports invalid input. */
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
