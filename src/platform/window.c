#include "platform/window.h"

static int SDLCALL keep_real_event(void *context,SDL_Event *event) {
    return event->type!=*(const Uint32 *)context;
}
int native_window_prepare(void) {
    /* SDL recycles event entries. Reserve a resize/focus/key burst up front,
     * without changing window state or dropping real pending input. */
    SDL_Event reserve[32]={0};
    const Uint32 type=SDL_RegisterEvents(1);
    if(type==(Uint32)-1) return SDL_SetError("Cannot reserve fullscreen event type");
    for(unsigned i=0;i<32;++i) reserve[i].type=type;
    const int count=SDL_PeepEvents(reserve,32,SDL_ADDEVENT,0,0);
    SDL_FilterEvents(keep_real_event,(void *)&type);
    return count==32?0:SDL_SetError("Cannot reserve fullscreen event storage");
}
int native_window_fullscreen_key(SDL_Keycode key) {
    /* Same native shortcuts as Alien Breed 3D: F12, with F11 as an alias. */
    return key==SDLK_F12 || key==SDLK_F11;
}
int native_window_prepare_renderer(SDL_Renderer *renderer,SDL_Texture *texture) {
    /* A resize may enqueue a viewport command before the next image's copy.
     * Reserve an extra command upfront; both copies target the same image,
     * and flushing warms the pipeline without presenting a startup frame. */
    if(SDL_RenderClear(renderer) || SDL_RenderCopy(renderer,texture,NULL,NULL) ||
       SDL_RenderCopy(renderer,texture,NULL,NULL) || SDL_RenderFlush(renderer)) return -1;
    return 0;
}
int native_window_event(SDL_Window *window,const SDL_Event *event) {
    if(!window || (event->type!=SDL_KEYDOWN && event->type!=SDL_KEYUP) ||
       !native_window_fullscreen_key(event->key.keysym.sym) ||
       event->key.windowID!=SDL_GetWindowID(window)) return 0;
    if(event->type==SDL_KEYUP || event->key.repeat) return 1;
    const Uint32 target=SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN?
        0:SDL_WINDOW_FULLSCREEN_DESKTOP;
    if(SDL_SetWindowFullscreen(window,target)) return -1;
    return 1;
}
