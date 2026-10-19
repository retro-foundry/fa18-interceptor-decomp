#ifndef FA18_PIXEL_SCALE_H
#define FA18_PIXEL_SCALE_H
#include <SDL3/SDL.h>

enum { NATIVE_SCALE_LEVELS=16 };
typedef struct {
    SDL_Renderer *renderer;
    SDL_Texture *levels[NATIVE_SCALE_LEVELS];
    int width,height,factor,count,integral_level;
} NativePixelScale;

/* ZXSC-style nearest supersampling followed by trilinear mip resampling.
 * All textures and render paths are reserved before the gameplay heap lock. */
int native_pixel_scale_open(NativePixelScale *scale,SDL_Renderer *renderer,
                            SDL_Texture *source,int width,int height);
int native_pixel_scale_draw(NativePixelScale *scale,SDL_Texture *source,int width);
void native_pixel_scale_close(NativePixelScale *scale);
#endif
