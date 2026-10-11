#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "platform/window.h"
#include "platform/host_input.h"
#include "platform/sdl_memory.h"
#include "platform/runtime_memory.h"

static void drain(void) { SDL_Event event;while(SDL_PollEvent(&event)) {} }
static void draw(SDL_Renderer *renderer,SDL_Texture *texture) {
    if(!renderer) return;
    assert(!SDL_RenderClear(renderer) && !SDL_RenderCopy(renderer,texture,NULL,NULL) &&
        !SDL_RenderFlush(renderer));
}
static void mode_unchanged(int display,const SDL_DisplayMode *original) {
    SDL_DisplayMode now;assert(!SDL_GetCurrentDisplayMode(display,&now));
    assert(now.w==original->w && now.h==original->h && now.format==original->format &&
        now.refresh_rate==original->refresh_rate);
}
int main(int argc,char **argv) {
    const int hidden=argc==2 && !strcmp(argv[1],"--hidden");
    assert(argc==1 || hidden);
    assert(amiga_sdl_memory_install());SDL_SetMainReady();
    assert(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS));
    SDL_Window *window=SDL_CreateWindow("FA18 fullscreen check",37,53,480,360,
        SDL_WINDOW_RESIZABLE|(hidden?SDL_WINDOW_HIDDEN:0));assert(window);
    SDL_Event event={0};event.type=SDL_KEYDOWN;event.key.windowID=SDL_GetWindowID(window);
    event.key.keysym.sym=SDLK_F11;
    /* Reserving entries must preserve actual input already in the queue. */
    assert(SDL_PushEvent(&event)==1);assert(!native_window_prepare());
    SDL_Event queued;
    assert(SDL_PeepEvents(&queued,1,SDL_GETEVENT,SDL_KEYDOWN,SDL_KEYDOWN)==1);
    assert(queued.key.keysym.sym==SDLK_F11);drain();
    /* The real backend additionally exercises streaming-texture reuse and
     * renderer resets. Dummy video verifies the window/input policy alone. */
    SDL_Renderer *renderer=NULL;SDL_Texture *texture=NULL;
    uint32_t *pixels=NULL;
    if(strcmp(SDL_GetCurrentVideoDriver(),"dummy")) {
        renderer=SDL_CreateRenderer(window,-1,0);assert(renderer);
        texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,1152,256);
        pixels=calloc(1152*256,sizeof *pixels);assert(texture && pixels);
        assert(!SDL_UpdateTexture(texture,NULL,pixels,1152*sizeof *pixels));
        assert(!native_window_prepare_renderer(renderer,texture));
    }
    NativeFrontend *game=calloc(1,sizeof *game),*before=calloc(1,sizeof *before);
    assert(game && before);memcpy(before,game,sizeof *game);
    const int display=SDL_GetWindowDisplayIndex(window);assert(display>=0);
    SDL_DisplayMode desktop;assert(!SDL_GetCurrentDisplayMode(display,&desktop));
    int x,y,width,height;SDL_GetWindowPosition(window,&x,&y);SDL_GetWindowSize(window,&width,&height);
    const AmigaSdlMemoryStats ready=amiga_sdl_memory_stats();
    SDL_RendererInfo info={0};if(renderer) assert(!SDL_GetRendererInfo(renderer,&info));
    amiga_runtime_memory_lock(1);
    for(unsigned cycle=0;cycle<8;++cycle) {
        event.type=SDL_KEYDOWN;event.key.repeat=0;event.key.keysym.sym=SDLK_F11;
        assert(native_window_event(window,&event)==1);
        assert((SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN_DESKTOP)==SDL_WINDOW_FULLSCREEN_DESKTOP);
        draw(renderer,texture);
        mode_unchanged(display,&desktop);
        if(!hidden) {int w,h;SDL_GetWindowSize(window,&w,&h);assert(w==desktop.w && h==desktop.h);}
        event.key.repeat=1;assert(native_window_event(window,&event)==1);
        assert(SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN);
        event.type=SDL_KEYUP;assert(native_window_event(window,&event)==1);
        assert(SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN);drain();
        /* Host shortcuts never alter the recorded or physical game stream. */
        for(unsigned recorded=0;recorded<2;++recorded)
            assert(native_host_event(game,&event,(int)recorded) && !memcmp(before,game,sizeof *game));
        event.type=SDL_KEYDOWN;event.key.repeat=0;event.key.keysym.sym=SDLK_F12;
        assert(native_window_event(window,&event)==1);
        assert(!(SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN));
        draw(renderer,texture);
        mode_unchanged(display,&desktop);
        int rx,ry,rw,rh;SDL_GetWindowPosition(window,&rx,&ry);SDL_GetWindowSize(window,&rw,&rh);
        assert(rx==x && ry==y && rw==width && rh==height);drain();
        assert(native_host_event(game,&event,0) && !memcmp(before,game,sizeof *game));
    }
    event.key.windowID=SDL_GetWindowID(window)+1;assert(!native_window_event(window,&event));
    assert(!native_window_event(NULL,&event));
    event.key.keysym.sym=SDLK_F1;assert(!native_window_event(window,&event));
    assert(!amiga_runtime_memory_violations());
    const AmigaSdlMemoryStats after=amiga_sdl_memory_stats();
    assert(after.requests==ready.requests && after.failures==ready.failures);
    amiga_runtime_memory_lock(0);free(before);free(game);free(pixels);
    SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();
    printf("F11/F12: eight desktop-fullscreen round trips at %dx%d@%d (%s); repeats/releases consumed, mode/window/game state preserved, zero gameplay allocations\n",
        desktop.w,desktop.h,desktop.refresh_rate,info.name?info.name:"dummy video");
    return 0;
}
