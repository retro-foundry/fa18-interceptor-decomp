#include "platform/window.h"

static bool SDLCALL keep_real_event(void *context,SDL_Event *event) {
    return event->type!=*(const Uint32 *)context;
}
int native_window_prepare(SDL_Window *window) {
    /* SDL recycles event entries. Reserve a resize/focus/key burst up front,
     * without changing window state or dropping real pending input. */
    SDL_Event reserve[32]={0};
    const Uint32 type=SDL_RegisterEvents(1);
    if(!type) {SDL_SetError("Cannot reserve fullscreen event type");return -1;}
    for(unsigned i=0;i<32;++i) reserve[i].type=type;
    const int count=SDL_PeepEvents(reserve,32,SDL_ADDEVENT,0,0);
    SDL_FilterEvents(keep_real_event,(void *)&type);
    /* SDL3 lazily allocates the window's display-tracking properties on the
     * first display query, which a fullscreen change otherwise performs. */
    if(window && !SDL_GetDisplayForWindow(window)) return -1;
    if(count==32) return 0;
    SDL_SetError("Cannot reserve fullscreen event storage");return -1;
}
int native_window_fullscreen_key(SDL_Keycode key) {
    /* Same native shortcuts as Alien Breed 3D: F12, with F11 as an alias. */
    return key==SDLK_F12 || key==SDLK_F11;
}
int native_window_prepare_renderer(SDL_Renderer *renderer,SDL_Texture *texture) {
    /* A resize may enqueue a viewport command before the next image's copy.
     * Reserve an extra command upfront; both copies target the same image,
     * and flushing warms the pipeline without presenting a startup frame. */
    if(!SDL_RenderClear(renderer) || !SDL_RenderTexture(renderer,texture,NULL,NULL) ||
       !SDL_RenderTexture(renderer,texture,NULL,NULL) || !SDL_FlushRenderer(renderer)) return -1;
    return 0;
}
int native_window_event(SDL_Window *window,const SDL_Event *event) {
    if(!window || (event->type!=SDL_EVENT_KEY_DOWN && event->type!=SDL_EVENT_KEY_UP) ||
       !native_window_fullscreen_key(event->key.key) ||
       event->key.windowID!=SDL_GetWindowID(window)) return 0;
    if(event->type==SDL_EVENT_KEY_UP || event->key.repeat) return 1;
    /* With no fullscreen mode assigned, SDL3 uses borderless desktop fullscreen. */
    const bool target=!(SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN);
    if(!SDL_SetWindowFullscreen(window,target)) return -1;
    return 1;
}
