/* SDL keyboard boundary shared by the playable entry and integration check. */
#include "platform/host_input.h"
#include "platform/window.h"
#include "input/actions.h"
int native_host_event(NativeFrontend *game,const SDL_Event *event,int recorded_input_only) {
    if(event->type==SDL_EVENT_QUIT) return 0;
    if(recorded_input_only) return 1;
    if(event->type==SDL_EVENT_MOUSE_MOTION) native_frontend_mouse(game,(int)event->motion.xrel,(int)event->motion.yrel);
    if((event->type==SDL_EVENT_MOUSE_BUTTON_DOWN || event->type==SDL_EVENT_MOUSE_BUTTON_UP) &&
       (event->button.button==SDL_BUTTON_LEFT || event->button.button==SDL_BUTTON_RIGHT))
        native_frontend_button(game,event->button.button==SDL_BUTTON_LEFT?0:1,event->type==SDL_EVENT_MOUSE_BUTTON_DOWN);
    if(event->type==SDL_EVENT_KEY_DOWN || event->type==SDL_EVENT_KEY_UP)
        native_host_keyboard_event(game,&event->key);
    return 1;
}
void native_host_keyboard_event(NativeFrontend *game,const SDL_KeyboardEvent *event) {
    if((event->type!=SDL_EVENT_KEY_DOWN && event->type!=SDL_EVENT_KEY_UP) || event->repeat) return;
    int key=event->key;
    if(native_window_fullscreen_key(key)) return;
    if(key>='a' && key<='z') key-=32;
    if(key==SDLK_RETURN) key='\r';
    if(key==SDLK_BACKSPACE) key='\b';
    if(key>=SDLK_F1 && key<=SDLK_F10) key=282+key-SDLK_F1;
    if(key==SDLK_UP) key=273;
    if(key==SDLK_DOWN) key=274;
    if(key==SDLK_RIGHT) key=275;
    if(key==SDLK_LEFT) key=276;
    if(key==SDLK_LSHIFT) key=304;
    if(key==SDLK_RSHIFT) key=303;
    native_actions_keyboard(game,key,event->type==SDL_EVENT_KEY_DOWN);
}
