#ifndef FA18_NATIVE_CANVAS_H
#define FA18_NATIVE_CANVAS_H
#include <stdint.h>
#include "game/memory.h"
/* POLY_VERTICES has a 0x600-byte workspace, including its count word.
 * Near clipping can emit one crossing per edge. Storage is startup-owned. */
enum { NATIVE_CANVAS_VERTICES=(0x600-2)/4,NATIVE_CANVAS_CLIPPED=2*NATIVE_CANVAS_VERTICES };
typedef struct { int32_t x,y,z; } NativeCanvasPoint;
typedef struct { int32_t x,y; } NativeCanvasScreen;
typedef struct {
    unsigned first,last;
    int32_t origin;
    uint32_t quotient,remainder,denominator,quotient_step,remainder_step;
    int negative,descending;
} NativeCanvasEdge;
typedef struct {
    NativeCanvasPoint input[NATIVE_CANVAS_VERTICES],clipped[NATIVE_CANVAS_CLIPPED];
    NativeCanvasScreen screen[NATIVE_CANVAS_CLIPPED];
    int32_t intersections[NATIVE_CANVAS_CLIPPED];
    NativeCanvasEdge edges[NATIVE_CANVAS_CLIPPED];
} NativeCanvasScratch;
struct NativeWidescreen;
/* Bound only while the isolated canonical world owner executes. */
struct NativeWidescreen *native_canvas_bind(struct NativeWidescreen *wide);
struct NativeWidescreen *native_canvas_current(void);
int native_canvas_input(struct NativeWidescreen *wide,uint8_t *pixels);
/* Map packets retain fractional projection until pixel-centre coverage. */
int native_canvas_terrain_input(struct NativeWidescreen *wide,uint8_t *pixels);
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
/* Scene map pass: material rows were initialized by native_terrain_background;
 * every intervening map operation preserves four-bit material values. */
int native_canvas_terrain_input_prepared(struct NativeWidescreen *wide,uint8_t *pixels);
#endif
void native_canvas_polygon(void);
int native_canvas_project(int16_t x,int16_t y,int16_t z,int cy,int16_t *sx,int16_t *sy);
int native_canvas_segment(const int16_t points[6],int clip);
int native_canvas_line(int32_t x0,int32_t y0,int32_t x1,int32_t y1);
void native_canvas_plot(int16_t x,int16_t y,int pair,int rows);
struct CircleTable;
void native_canvas_circle(int16_t x,int16_t y,int radius,const struct CircleTable *table);
#endif
