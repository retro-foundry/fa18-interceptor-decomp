#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <SDL3/SDL_main.h>
#include "platform/pixel_scale.h"
#include "platform/sdl_memory.h"
#include "platform/runtime_memory.h"

static unsigned red(const SDL_Surface *surface,int x,int y) {
    const uint32_t *row=(const uint32_t *)((const uint8_t *)surface->pixels+y*surface->pitch);
    const uint32_t pixel=row[x];
    assert(((pixel>>16)&255)==((pixel>>8)&255) && ((pixel>>8)&255)==(pixel&255));
    return pixel&255;
}
int main(int argc,char **argv) {
    assert(argc==1 || (argc==2 && !strcmp(argv[1],"--hidden")));
    assert(amiga_sdl_memory_install());SDL_SetMainReady();assert(SDL_Init(SDL_INIT_VIDEO));
    SDL_Window *window=SDL_CreateWindow("Pixel resampling check",32,24,SDL_WINDOW_HIDDEN);assert(window);
    SDL_Renderer *renderer=SDL_CreateRenderer(window,NULL);assert(renderer);
    SDL_Texture *source=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,8,6);assert(source);
    uint32_t pixels[8*6];
    for(int y=0;y<6;++y) for(int x=0;x<8;++x)
        pixels[y*8+x]=x<4?((x&1)?0xffffffffu:0xff000000u):0xffff00ffu;
    assert(SDL_UpdateTexture(source,NULL,pixels,8*4));
    assert(SDL_SetRenderLogicalPresentation(renderer,4,6,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    NativePixelScale scale;
    assert(native_pixel_scale_open(&scale,renderer,source,8,6));assert(scale.factor==12);
    /* Independent 12x nearest image + box mip oracle: at 2.5x output, the
     * selected levels have source-pixel widths 3 and 1.5. A boundary's
     * partial destination pixel must be grey, while interiors stay solid.
     * A plain nearest/linear replacement fails one of those assertions. */
    const int sizes[][2]={{12,18},{10,15},{24,36},{5,8},{2,3},{1,1}};
    unsigned fractional_greys=0;
    for(unsigned test=0;test<sizeof sizes/sizeof *sizes;++test) {
        assert(SDL_SetWindowSize(window,sizes[test][0],sizes[test][1]));
        SDL_PumpEvents();assert(native_pixel_scale_draw(&scale,source,4));
        /* Read the physical surface, including a subpixel letterbox at tiny
         * sizes; reading an empty logical viewport is invalid on D3D11. */
        assert(SDL_SetRenderLogicalPresentation(renderer,0,0,SDL_LOGICAL_PRESENTATION_DISABLED));
        SDL_Surface *read=SDL_RenderReadPixels(renderer,NULL);
        if(!read) fprintf(stderr,"Read case %u: %s\n",test,SDL_GetError());
        assert(read);
        SDL_Surface *image=SDL_ConvertSurface(read,SDL_PIXELFORMAT_ARGB8888);assert(image);
        if(test==0 || test==2) {
            const int repeat=test==0?3:6;
            assert(image->w==repeat*4 && image->h==repeat*6);
            for(int y=0;y<image->h;++y) for(int x=0;x<image->w;++x)
                assert(red(image,x,y)==((x/repeat)&1?255u:0u));
        } else if(test==1) {
            assert(image->w==10 && image->h==15);
            assert(red(image,0,7)==0 && red(image,4,7)>225 && red(image,5,7)<30 && red(image,9,7)==255);
            const unsigned a=red(image,2,7),b=red(image,7,7);
            assert(a>90 && a<165 && b>90 && b<165);fractional_greys+=2;
        }
        /* Spare source columns are magenta: cropping/mip edge replication
         * must never leak them, including when the output is one pixel. */
        for(int y=0;y<image->h;++y) for(int x=0;x<image->w;++x) (void)red(image,x,y);
        SDL_DestroySurface(image);SDL_DestroySurface(read);SDL_RenderPresent(renderer);
        assert(SDL_SetRenderLogicalPresentation(renderer,4,6,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    }
    /* Non-square source pixels must remain exact when their displayed width
     * and height are integral (the cockpit's original 10:11 pixel aspect). */
    for(int y=0;y<6;++y) for(int x=0;x<4;++x) pixels[y*8+x]=((x+y)&1)?0xffffffffu:0xff000000u;
    assert(SDL_UpdateTexture(source,NULL,pixels,8*4));
    assert(SDL_SetWindowSize(window,40,66));SDL_PumpEvents();
    assert(SDL_SetRenderLogicalPresentation(renderer,40,66,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    assert(native_pixel_scale_draw(&scale,source,4));
    assert(SDL_SetRenderLogicalPresentation(renderer,0,0,SDL_LOGICAL_PRESENTATION_DISABLED));
    SDL_Surface *read=SDL_RenderReadPixels(renderer,NULL);assert(read);
    SDL_Surface *image=SDL_ConvertSurface(read,SDL_PIXELFORMAT_ARGB8888);assert(image);
    assert(image->w==40 && image->h==66);
    for(int y=0;y<66;++y) for(int x=0;x<40;++x) assert(red(image,x,y)==(((x/10+y/11)&1)?255u:0u));
    SDL_DestroySurface(image);SDL_DestroySurface(read);
    assert(SDL_SetRenderLogicalPresentation(renderer,4,6,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    /* Exercise real render commands with the project heap locked. */
    assert(SDL_SetWindowSize(window,10,15));SDL_PumpEvents();
    assert(native_pixel_scale_draw(&scale,source,4) && SDL_FlushRenderer(renderer));
    const AmigaSdlMemoryStats ready=amiga_sdl_memory_stats();
    amiga_runtime_memory_lock(1);
    for(int i=0;i<60;++i) assert(native_pixel_scale_draw(&scale,source,4) && SDL_FlushRenderer(renderer));
    assert(!amiga_runtime_memory_violations());
    const AmigaSdlMemoryStats after=amiga_sdl_memory_stats();
    assert(after.used==ready.used && after.failures==ready.failures);
    amiga_runtime_memory_lock(0);
    printf("%s: exact integer pixels, %u fractional boundary greys, cropped edges, tiny outputs and allocation guards pass\n",SDL_GetRendererName(renderer),fractional_greys);
    native_pixel_scale_close(&scale);SDL_DestroyTexture(source);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();
    return 0;
}
